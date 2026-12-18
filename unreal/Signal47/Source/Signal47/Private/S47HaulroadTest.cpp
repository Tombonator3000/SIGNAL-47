#include "S47HaulroadTest.h"
#include "S47Haulroad.h"
#include "S47Attention.h"
#include "S47Drive.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTiers.h"
#include "S47OpenLand.h"
#include "S47Rhythm.h"
#include "S47RoadTerrain.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Truck.h"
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
#include "UnrealClient.h"

// SCEN-HAULROAD-20261122 (S47HaulroadTest.h).
FS47HaulroadTest::FS47HaulroadTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47HaulroadTest"));
 int32 N=36;if(FParse::Value(FCommandLine::Get(),TEXT("S47HaulroadNight="),N))Night=FMath::Clamp(N,FS47Haulroad::FirstNight,FS47Haulroad::LastNight-1);
 Path=TEXT("lift");FParse::Value(FCommandLine::Get(),TEXT("S47HaulroadPath="),Path);
 if(Path!=TEXT("lunge")&&Path!=TEXT("taken"))Path=TEXT("lift");
}
bool FS47HaulroadTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("stage"),Stage);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: haulroad test PASS: %s (stage %d)"),*Text,Stage);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: haulroad test FAIL: %s (stage %d)"),*Text,Stage);Finish(false,Text);}
 return Good;
}
void FS47HaulroadTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: haulroad test picture %s (stage %d)"),Name,Stage);
}
void FS47HaulroadTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 UE_LOG(LogTemp,Display,TEXT("S47: haulroad test %s: %s (stage %d)"),Good?TEXT("PASS"):TEXT("FAIL"),*Why,Stage);
 if(M&&M->World)M->World->TestInput=nullptr;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);S47J::Set(O,TEXT("stage"),Stage);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("path"),Path);S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 if(M&&M->Freeform&&M->Freeform->Happenings)S47J::Set(O,TEXT("state"),M->Freeform->Happenings->Haulroad().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night's 22:40, the scenario forced by DevHaulroad; the truck driven south on the highway by the test's throttle and braked short of the pull-off; out of it, the player placed, turned and walked by the test; the lamp switched by the test; the clock moved to the next morning and the next night; the pictures by the engine's screenshot request."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: driving, placing, turning and walking are scripted; the figure is Tom's static Tripo glimpse (no rig); the pictures are not judged by the test; the field recorder's TAPE is the self-test's."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47HaulroadTest::PlayerRoad(FVector2D& Out) const
{
 if(!M||!M->Web||!M->Player||!M->World)return false;
 const FS47DriveController* D=M->World->bDriving?M->World->CabDrive():nullptr;
 const FVector P=D?D->Pos:M->Player->Pos;
 double X=0,Z=0;if(!S47OpenLand::RoadOf(M->Web->Area(),P.X,P.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47HaulroadTest::Ground(double X,double Z,FVector& Out) const
{
 return M&&M->Freeform&&M->Freeform->Happenings&&M->Freeform->Happenings->DevWorldOf(X,Z,Out);
}
bool FS47HaulroadTest::StandAt(double X,double Z)
{
 if(!M||!M->Player||!M->Web||!M->World)return false;
 US47World& W=*M->World;
 if(W.bDriving){W.TestInput=nullptr;W.CabGetOut();return false;}
 const FString Area=M->Web->Area();
 if(Area!=TEXT("road")&&Area!=TEXT("diner")){W.PlaceTruck(TEXT("diner"));W.Enter(TEXT("diner"));return false;}
 if(!M->Web->IsLoaded())return false;
 const FVector Spot=S47OpenLand::FromRoad(Area,X,Z);
 AS47Walker& P=*M->Player;
 P.bHeadMotion=false;P.Place(Spot.X,Spot.Z,P.Yaw);P.SettleOnFloor();
 return true;
}
void FS47HaulroadTest::Aim(const FVector& Point)
{
 if(!M||!M->Player)return;
 AS47Walker& P=*M->Player;
 const FVector D=Point-FVector(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);
 P.Yaw=FMath::Atan2(-D.X,-D.Z);P.Pitch=FMath::Clamp(FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size()),-1.3,1.3);
}
void FS47HaulroadTest::WalkAt(const FVector2D& To,double Mps,double Dt)
{
 FVector2D Me;if(!M||!M->Player||!M->Web||!PlayerRoad(Me))return;
 const FVector2D Next=FS47Haulroad::Toward(Me,To,Mps*FMath::Clamp(Dt,0.,.1));
 const FVector Spot=S47OpenLand::FromRoad(M->Web->Area(),Next.X,Next.Y);
 AS47Walker& P=*M->Player;P.Place(Spot.X,Spot.Z,P.Yaw);P.SettleOnFloor();
 FVector Look;if(Ground(To.X,To.Y,Look))Aim(Look+FVector(0,.5,0));
}

void FS47HaulroadTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("HaulroadTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>600){Finish(false,TEXT("bounded haulroad test timed out"));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Happenings||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& H=*F.Happenings;const FS47Haulroad& S=H.Haulroad();
 {
  const FString P=FS47Haulroad::PhaseName(S.Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: haulroad test phase %s at %.1f s, night %d %02d:%02d (stage %d)"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.),Stage);
  }
 }
 // A stage's placing (StandAt) runs while its first Secs pass and for its first three frames at the least: in d173 the stage after a
 // picture first ran 0.35 s after it began (the screenshot's hitch), and the 0.3 s it stands the player in had gone before it ran once.
 if(Stage!=StageWas){StageWas=Stage;StageFrames=0;}
 ++StageFrames;
 const auto Placing=[&](double Secs){return Now-At<Secs||StageFrames<=3;};
 const auto Lamp=[&](bool bOn){if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bOn;}};
 const auto Rec=[&F](const TCHAR* What,int32 N){return F.HasFinding(FString::Printf(TEXT("haulroad_%s_d%d"),What,N));};
 const auto Danger=[&F]{return F.Director?F.Director->DangerTonight():0;};
 FVector2D Pl;
 if(!H.HaulroadAt(0,Pl)){Finish(false,TEXT("the pull-off south of Caliche is not in the catalogue of places"));return;}
 const int32 Next=Night+1;
 // ---- 0 the night, forced ----
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->Stop();
  // 22:40 of the night (night N runs from 08:00 of day N; its midnight is N*86400).
  const double Target=Night*86400.-80*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 22:40"),Night)))return;
  H.DevHaulroad(true);
  if(F.Attention){F.Attention->TestSet(5);AttentionBefore=F.Attention->Score();}
  // Southbound (+z) in its own lane, 700 m short of the pull-off, as the cattle guard's test starts its truck.
  const double X=-1.8,Z=Pl.Y-700.;
  FS47TripOpts O;O.AtPos=FVector(8000+X,S47RoadTerrain::SurfaceY(X,Z),Z);O.AtHeading=UE_DOUBLE_PI;O.Leg=TEXT("road");
  M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
  M->World->TestInput=[this]{FS47DriveIn I;const FS47DriveController* D=M&&M->World?M->World->CabDrive():nullptr;if(D)I.Throttle=bBraking?(D->Speed>.05?-1:0):(D->Speed<20?1:0);return I;};
  Lamp(false);
  UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: night %d, the pull-off at %.0f %.0f, the truck at z %.0f, path %s (stage %d)"),Night,Pl.X,Pl.Y,Z,*Path,Stage);
  Stage=1;At=Now;return;
 }
 // ---- 1 the way there: the CB, the stall, the jackrabbits; the eyes on the shoulder in the lights ----
 if(Stage==1)
 {
  const FS47DriveController* D=M->World->CabDrive();
  if(!D){if(Now-At>15)Finish(false,TEXT("the road trip did not start"));return;}
  if(F.Tape&&!F.Tape->Recording()&&Now-At>1.&&Now-At<1.2){const bool bOn=F.Tape->ToggleRecord();UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: the field recorder %s (stage %d)"),bOn?TEXT("running in the cab"):TEXT("not to hand in this run"),Stage);}
  FVector2D Tr;if(!PlayerRoad(Tr))return;
  const double Ahead=Pl.Y-Tr.Y;
  if(!bShotEyes&&S.Phase()==FS47Haulroad::EPhase::Watching&&Ahead<78){bShotEyes=true;Shot(TEXT("01-eyes-in-the-lights"));}
  if(Ahead<70&&!bBraking){bBraking=true;UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: braking %.0f m short of the pull-off at %.0f m/s (stage %d)"),Ahead,D->Speed,Stage);}
  if(bBraking&&FMath::Abs(D->Speed)<.1)
  {
   if(!Check(Rec(TEXT("engine"),Night),TEXT("on the way the engine quit at speed and caught again")))return;
   if(FS47FieldRadio::CbAtHand(M)){if(!Check(Rec(TEXT("cb"),Night),TEXT("on the way the CB keyed by itself, nobody on it")))return;}
   else UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: no CB to hand in this cab: its keying is not heard (stage %d)"),Stage);
   if(!Check(S.Active()&&Phases.Contains(TEXT("omen")),TEXT("the forewarning came, and they were on the shoulder when the truck came up: ")+FString::Join(Phases,TEXT(" > "))))return;
   UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: stopped %.0f m short of the pull-off; jackrabbits %s (stage %d)"),Ahead,Rec(TEXT("animals"),Night)?TEXT("seen"):TEXT("not seen from the cab"),Stage);
   Stage=2;At=Now;return;
  }
  if(Now-At>120)Finish(false,TEXT("no stop at the pull-off within 120 s of driving"));
  return;
 }
 // ---- 2 choice: stay in the truck. The boldest up on the hood, its eyes at the glass ----
 if(Stage==2)
 {
  if(S.Phase()==FS47Haulroad::EPhase::Hood&&S.OnHood(0)){Stage=3;At=Now;return;}
  if(!S.Active()){Finish(false,TEXT("they went before one got up on the hood"));return;}
  if(Now-At>100)Finish(false,TEXT("in the cab, stopped near them, the boldest did not get up on the hood"));
  return;
 }
 if(Stage==3)
 {
  if(Now-At<.7)return;
  if(!bShotLift){bShotLift=true;Shot(TEXT("02-on-the-hood"));Check(Danger()==0,TEXT("on the hood: nothing dangerous counted, the player safe in the cab"));return;}
  if(S.Phase()==FS47Haulroad::EPhase::Hood){if(Now-At>FS47Haulroad::HoodSeconds+6)Finish(false,TEXT("the boldest did not get down off the hood"));return;}
  bShotLift=false;
  if(!Check(S.HoodNight()==Night&&Rec(TEXT("hood"),Night),TEXT("off the hood again; the record of it kept, its prints left on the hood")))return;
  // ---- 3 choice: out with the lamp ----
  M->World->TestInput=nullptr;M->World->CabGetOut();Lamp(true);
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  if(M->World->bDriving){if(Now-At>5)Finish(false,TEXT("could not get out of the truck"));return;}
  FVector Fig;
  if(H.HaulroadFigure(0,Fig)&&S.Up(0))Aim(Fig+FVector(0,.55,0));
  if(S.FaceNight()!=Night){if(Now-At>6)Finish(false,TEXT("out with the lamp, the boldest close: its face was not seen"));return;}
  Shot(TEXT("03-the-face-in-the-lamp"));
  int32 Covered=0;for(int32 I=1;I<S.Count();++I)Covered+=S.InCover(I)?1:0;
  if(!Check(Rec(TEXT("face"),Night),FString::Printf(TEXT("out of the cab: the others went for the brush (%d of %d in it now), the boldest held its ground; its flat face in the lamp kept"),Covered,S.Count()-1)))return;
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  // The prints on the hood, by the lamp, close to the truck: where the game looks for them (on the bonnet's paint, HaulroadHood).
  const FS47Truck* T=M->World->TruckHere();
  FVector Mid;
  if(!T||!H.HaulroadHood(Mid)){Finish(false,TEXT("no truck here after getting out"));return;}
  if(Placing(.3))
  {
   // Beside the hood on the driver's side.
   const FVector Side=T->LocalToWorld(FVector(-T->HalfWidth()-.9,0,-T->HalfLength()*.5));
   double X=0,Z=0;if(S47OpenLand::RoadOf(M->Web->Area(),Side.X,Side.Z,X,Z))StandAt(X,Z);
   return;
  }
  Aim(Mid);
  if(S.HoodFound!=Night)
  {
   const AS47Walker& P=*M->Player;const FVector Eye(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);
   if(Now-At>6)Finish(false,FString::Printf(TEXT("by the lamp beside the hood, its prints were not found (the eye %.2f m from the hood's middle across, %.2f m over it)"),FVector2D::Distance(FVector2D(Eye.X,Eye.Z),FVector2D(Mid.X,Mid.Z)),Eye.Y-Mid.Y));
   return;
  }
  Shot(TEXT("04-prints-on-the-hood"));
  if(!Check(Rec(TEXT("hoodprints"),Night),TEXT("small broad bare prints on the hood, found by the lamp")))return;
  Stage=6;At=Now;return;
 }
 // ---- 4 choice: go at them. They all run, toward the wash ----
 if(Stage==6)
 {
  if(S.Phase()==FS47Haulroad::EPhase::Bolt||S.Phase()==FS47Haulroad::EPhase::Done)
  {
   // (review 22 Nov) Their run must be the walk's: begun after the walk at them, while they were watching, and by their rule of being gone
   // at (BoltScared), not the meeting running out (AfterSeconds after the hood, MeetMax) or anything else ending it.
   if(!bWalked){Finish(false,FString::Printf(TEXT("they had gone before the walk at them (%s): the meeting ran out while the lamp and the hood's prints were looked to"),S.Phase()==FS47Haulroad::EPhase::Done?FS47Haulroad::EndName(S.LastEnd()):TEXT("running already")));return;}
   if(S.Phase()!=FS47Haulroad::EPhase::Done){if(Now-At>15)Finish(false,TEXT("they ran but it did not end"));return;}
   if(!Check(bWalkWatching&&S.LastEnd()==FS47Haulroad::EEnd::Bolted&&S.BoltScared()&&S.TrailNight()==Night&&Danger()==0&&!(F.Taken&&F.Taken->Busy()),
    FString::Printf(TEXT("walked at them while they watched, they all ran toward the east wash from it (%s, %s; %.0f s of the clock after the first step); nothing dangerous counted all night, nobody taken"),
     FS47Haulroad::EndName(S.LastEnd()),S.BoltScared()?TEXT("sent by the walk"):TEXT("NOT by the walk"),F.Clock()-WalkClock)))return;
   Stage=7;At=Now;return;
  }
  FVector2D Me;if(!PlayerRoad(Me))return;
  FVector2D To=Me;double Best=1e9;
  for(int32 I=0;I<S.Count();++I){FVector2D P;if(H.HaulroadAt(10+I,P)&&FVector2D::Distance(Me,P)<Best){Best=FVector2D::Distance(Me,P);To=P;}}
  if(Best>=1e9){Finish(false,TEXT("none of them left to walk at"));return;}
  if(!bWalked)
  {
   bWalked=true;bWalkWatching=S.Phase()==FS47Haulroad::EPhase::Watching;WalkClock=F.Clock();
   UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: the walk at them begins %.1f m from the nearest, phase %s (stage %d)"),Best,FS47Haulroad::PhaseName(S.Phase()),Stage);
  }
  WalkAt(To,2.,Dt);
  if(Now-At>20)Finish(false,TEXT("walking at them, they did not run"));
  return;
 }
 // ---- 5 choice: follow the prints. The trail's end by the lamp; the bearing on the map ----
 if(Stage==7)
 {
  FVector2D End,Start;
  if(!H.HaulroadAt(2,End)){Finish(false,TEXT("no trail laid by their run"));return;}
  Start=S.TrailStart();
  const FVector2D Dir=(End-Start).GetSafeNormal();
  if(Placing(.3)){StandAt(End.X-Dir.X*2.,End.Y-Dir.Y*2.);return;}
  FVector Look;if(Ground(End.X,End.Y,Look))Aim(Look);
  if(S.TrailFound!=Night){if(Now-At>8)Finish(false,TEXT("at the trail's end by the lamp, it was not followed"));return;}
  Shot(TEXT("05-the-trail-toward-the-wash"));
  FS47MapView V;H.FillMap(V);
  const FString Label=FString::Printf(TEXT("N%d prints"),Night);
  const bool bBearing=V.Sectors.ContainsByPredicate([&Label](const FS47MapSector& Sec){return Sec.Label==Label&&Sec.bFrom;});
  if(!Check(Rec(TEXT("trail"),Night)&&bBearing,TEXT("their prints followed: the record kept and a bearing on the map toward the wash")))return;
  Stage=8;At=Now;return;
 }
 if(Stage==8)
 {
  FVector2D Spot;
  if(!H.HaulroadAt(4,Spot)){Finish(false,TEXT("no prints where they stood"));return;}
  if(Placing(.3)){StandAt(Spot.X-FS47Haulroad::SideOf(Pl)*2.2,Spot.Y);return;}
  FVector Look;if(Ground(Spot.X,Spot.Y,Look))Aim(Look);
  if(S.PrintsFound!=Night){if(Now-At>8)Finish(false,TEXT("where they stood, by the lamp, their prints were not found"));return;}
  Shot(TEXT("06-their-prints-on-the-shoulder"));
  if(!Check(Rec(TEXT("prints"),Night),TEXT("their broad bare prints on the shoulder, found by the lamp")))return;
  Stage=9;At=Now;return;
 }
 if(Stage==9)
 {
  FVector2D Post;H.HaulroadAt(3,Post);
  if(Placing(.3)){StandAt(Post.X,Post.Y-2.);return;}
  FVector Look;if(Ground(Post.X,Post.Y,Look))Aim(Look+FVector(0,.45,0));
  if(S.HairFound<=0){if(Now-At>8)Finish(false,TEXT("at the reflector post by the lamp, the hair was not found"));return;}
  Shot(TEXT("07-hair-on-the-post"));
  if(!Check(Rec(TEXT("hair"),Night),TEXT("coarse dark hair on the reflector post's bolt, found by the lamp")))return;
  // ---- the morning: their holes in the east wash, by day ----
  const double Morning=Night*86400.+9.5*3600.;
  if(!Check(Morning>F.Clock()&&F.TestAdvance(Morning-F.Clock()),TEXT("the clock moved to the next morning, 09:30")))return;
  Lamp(false);
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  FVector2D Den;H.HaulroadAt(1,Den);
  const FVector2D Way=(Pl-Den).GetSafeNormal();
  if(Placing(.5)){StandAt(Den.X+Way.X*8.,Den.Y+Way.Y*8.);return;}
  FVector Look;if(Ground(Den.X,Den.Y,Look))Aim(Look+FVector(0,.3,0));
  if(S.DenFound<=0){if(Now-At>10)Finish(false,TEXT("by day at the east wash, their holes were not found"));return;}
  Shot(TEXT("08-their-holes-in-the-wash-by-day"));
  FS47MapView V;H.FillMap(V);
  const bool bPin=V.Pins.ContainsByPredicate([](const FS47MapPin& Pin){return Pin.Label==TEXT("holes");});
  if(!Check(F.HasFinding(TEXT("haulroad_den"))&&bPin&&S.StoodNow(F.Clock())&&S.TrailNow(F.Clock()),TEXT("the next morning: their holes in the wash's bank found by day, a pin on the map; their prints still there until the evening")))return;
  // ---- the next night, on foot at the pull-off ----
  const double Late=Next*86400.-60*60.;
  if(!Check(Late>F.Clock()&&F.TestAdvance(Late-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Next,FString::Printf(TEXT("the clock moved to night %d at 23:00"),Next)))return;
  if(F.Attention){F.Attention->TestSet(Path==TEXT("taken")?FS47Attention::ProvokedAt+10:5);AttentionNext=F.Attention->Score();}
  Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  if(Placing(.3)){StandAt(Pl.X-2,Pl.Y-20);Lamp(false);return;}
  FVector Look;if(Ground(Pl.X,Pl.Y,Look))Aim(Look+FVector(0,.5,0));
  EyeBefore=M->Player->Eye;
  {
   // The Director is stopped (stage 0): its active time does not run, so a rest left from anything before would never end (TestEndRest).
   double Rest=0;
   if(F.Director){FS47RhythmNow Rn;F.Director->FillRhythm(Rn);Rest=Rn.RestLeft;F.Director->TestEndRest();}
   int32 Limit=1;
   if(F.Director&&M->Rhythm){FS47RhythmNow Rn;Rn.Day=F.Day();Rn.AssessDay=M->Rhythm->Data().AssessNow();F.Director->FillRhythm(Rn);Limit=M->Rhythm->Data().DangerLimit(Rn.Day,Rn.AssessDay);}
   const bool bTier=S47NightTiers::AllowsAt(ES47Allowed::Full,FMath::Fmod(F.Clock(),86400.)/3600.,Next,F.AwayOutdoorsNow());
   UE_LOG(LogTemp,Display,TEXT("S47: haulroad test: night %d on foot at the pull-off, still; the night's danger limit %d, %d tonight, close contact %s, the rhythm's rest %.0f s (ended for the test); attention %.1f, path %s (stage %d)"),
    Next,Limit,Danger(),bTier?TEXT("allowed"):TEXT("not allowed"),Rest,AttentionNext,*Path,Stage);
  }
  Stage=12;At=Now;return;
 }
 // ---- 6 the night after: kept still (the lift), a step at the boldest (the lunge), or provoked (the taking) ----
 if(Stage==12)
 {
  if(S.Active())bNextUp=true;
  if(!bNextUp){if(Now-At>20)Finish(false,TEXT("on the next night, on foot at the pull-off, they did not come out"));return;}
  const bool bOver=S.Phase()==FS47Haulroad::EPhase::Done;
  if(Path==TEXT("taken"))
  {
   if(S.TakenNight()==Next)
   {
    if(!Check(F.Taken&&F.Taken->Busy(),TEXT("provoked, the lift that does not let go: the taking begun through FS47Taken's gate (the small ones' terms)")))return;
    Stage=20;At=Now;return;
   }
   if(Now-At>80)Finish(false,TEXT("provoked and kept still, nobody was taken (the gate, or the night's room for a danger)"));
   return;
  }
  if(Path==TEXT("lunge"))
  {
   FVector2D Me,Bold;
   if(S.LungeNight()!=Next&&PlayerRoad(Me)&&S.Up(0)&&H.HaulroadAt(10,Bold)&&(FVector2D::Distance(Me,Bold)<=2.4||ClockNext>0)){ClockNext=1;WalkAt(Bold,1.8,Dt);}
   if(S.LungeNight()==Next&&bOver)
   {
    const double After=F.Attention?F.Attention->Score():0.;
    if(!Check(Rec(TEXT("grabbed"),Next)&&After>=AttentionNext+FS47Haulroad::LungeAttention-.01&&Danger()>=1,FString::Printf(TEXT("went for one within reach: heaved up and dropped; attention %.1f -> %.1f; the night's danger counted"),AttentionNext,After)))return;
    if(!Check(FMath::Abs(M->Player->Eye-EyeBefore)<.01&&M->Player->MoveScale>.99,TEXT("the player on his feet again (the eye and the legs as before)")))return;
    Stage=20;At=Now;return;
   }
   if(S.LiftNight()==Next){Finish(false,TEXT("the boldest took hold before the step at it"));return;}
   if(Now-At>80)Finish(false,TEXT("the step at the boldest within reach did not come to a lunge"));
   return;
  }
  // The lift (the default): kept still, the boldest comes to the leg, takes hold and lifts.
  if(S.LiftNight()==Next&&!bShotLift&&S.LiftK()>.9)
  {
   bShotLift=true;FVector Fig;if(H.HaulroadFigure(0,Fig))Aim(Fig+FVector(0,.4,0));
   Shot(TEXT("09-the-lift"));
   if(!Check(M->Player->Eye>EyeBefore+.2&&M->Player->MoveScale<.01,FString::Printf(TEXT("lifted: the eye %.2f m up, the legs held"),M->Player->Eye-EyeBefore)))return;
  }
  if(S.LiftNight()==Next&&bOver)
  {
   const double After=F.Attention?F.Attention->Score():0.;
   if(!Check(bShotLift&&Rec(TEXT("lifted"),Next)&&Danger()>=1,FString::Printf(TEXT("kept still, the boldest took hold of the leg and lifted, then let go and they ran; the night's danger counted (%d), attention %.1f -> %.1f"),Danger(),AttentionNext,After)))return;
   if(!Check(FMath::Abs(M->Player->Eye-EyeBefore)<.01&&M->Player->MoveScale>.99&&!(F.Taken&&F.Taken->Busy()),TEXT("the player on his feet again (the eye and the legs as before), nobody taken")))return;
   Stage=20;At=Now;return;
  }
  if(bOver&&S.LiftNight()!=Next)
  {
   // SCEN-N-FIX3-20261122: the rest as it is now, too (d174: a false alarm set it again just after stage 11 ended it).
   double RestNow=0;if(F.Director){FS47RhythmNow Rn;F.Director->FillRhythm(Rn);RestNow=Rn.RestLeft;}
   Finish(false,FString::Printf(TEXT("kept still, they went without taking hold (no room for a danger tonight? the rhythm's rest now %.0f s; see the log line of stage 11 and the room's log lines)"),RestNow));
   return;
  }
  if(Now-At>80)Finish(false,TEXT("kept still, the boldest never took hold"));
  return;
 }
 if(Stage==20)
 {
  if(Now-At<.6)return;
  if(!Check(Phases.Contains(TEXT("omen"))&&Phases.Contains(TEXT("watching"))&&Phases.Contains(TEXT("hood"))&&Phases.Contains(TEXT("bolt")),TEXT("the phases came: ")+FString::Join(Phases,TEXT(" > "))))return;
  Finish(true,FString::Printf(TEXT("the road for the trucks: the forewarning, the eyes in the lights, the hood, the face in the lamp, the run, the trail, the prints, the hair, the holes by day, and the %s on the next night"),*Path));
 }
}
