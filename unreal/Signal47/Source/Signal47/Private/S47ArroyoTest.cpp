// SCEN-ARROYO-20261121 (S47ArroyoTest.h).
#include "S47ArroyoTest.h"
#include "S47Arroyo.h"
#include "S47MissionAlderete.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47OpenLand.h"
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

FS47ArroyoTest::FS47ArroyoTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47ArroyoTest"));
 FParse::Value(FCommandLine::Get(),TEXT("S47ArroyoPlace="),Place);
 int32 N=9;if(FParse::Value(FCommandLine::Get(),TEXT("S47ArroyoNight="),N))Night=FMath::Clamp(N,5,30);
 FParse::Value(FCommandLine::Get(),TEXT("S47ArroyoWay="),Way);
}
FS47MissionArroyo* FS47ArroyoTest::Mission() const
{
 return M&&M->Freeform&&M->Freeform->Director&&M->Freeform->Director->Mission()?M->Freeform->Director->Mission()->ArroyoMission():nullptr;
}
bool FS47ArroyoTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: arroyo test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: arroyo test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47ArroyoTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 const FS47FarmSite* S=M&&M->Freeform?M->Freeform->FarmSite.Get():nullptr;
 UE_LOG(LogTemp,Display,TEXT("S47: arroyo test picture %s (body %s, %.1f m)"),Name,S&&S->BodyOut()?TEXT("out"):TEXT("not out"),S?S->VisitBodyDistance():-1.);
}
void FS47ArroyoTest::Note(const FString& P)
{
 if(P==LastPhase)return;
 LastPhase=P;Phases.Add(P);
 const double C=M&&M->Freeform?M->Freeform->Clock():0;
 UE_LOG(LogTemp,Display,TEXT("S47: arroyo test phase %s at %.1f s, night %d %02d:%02d"),*P,FPlatformTime::Seconds()-Started,FS47FreeformSession::NightOf(C),int32(FMath::Fmod(C,86400.)/3600.),int32(FMath::Fmod(C,3600.)/60.));
}
void FS47ArroyoTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("way"),Way);
 if(M&&M->Player){M->Player->TestMove.Reset();M->Player->bTestRun=false;}
 if(const FS47MissionArroyo* A=Mission()){S47J::Set(O,TEXT("place"),A->Place());S47J::Set(O,TEXT("state"),A->Save());}
 S47J::Set(O,TEXT("phases"),Phases);O->SetArrayField(TEXT("evidence"),Evidence);
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; night forced as one of the low one's (FS47MissionArroyo::TestForce), the clock moved, the player placed on foot at the place, the visit forced past the near-contact refusals only; lamp and movement input are driven by the test; the visit, chase, walker, evidence and report use game logic."));
 S47J::Set(O,TEXT("limits"),TEXT("The fixture positions the player before the encounter, on the high perch if selected, and when returning for prints and the SARO report. Escape uses the walker. Screenshots require visual review."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47ArroyoTest::StandAtRoad(double RX,double RZ)
{
 if(!M||!M->Player||!M->World)return false;
 US47World& W=*M->World;
 if(W.bDriving)W.StopDriving();
 // on foot on the land: the area of the leg that has this ground (the road's land is walked as "diner", as the land place test does)
 const FString Leg=S47OpenLand::LegFor(TEXT("road"),RX,RZ);
 const FString Want=Leg==TEXT("road")?FString(TEXT("diner")):Leg;
 if(W.Area!=Want){if(Want==TEXT("diner"))W.PlaceTruck(Want);W.Enter(Want);}
 const FVector Spot=S47OpenLand::FromRoad(Leg,RX,RZ);
 M->Player->Place(Spot.X,Spot.Z,M->Player->Yaw);M->Player->SettleOnFloor();
 return true;
}
void FS47ArroyoTest::LookAt(const FVector& T)
{
 if(!M||!M->Player)return;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector D=T-Eye;
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Clamp(FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size()),-1.2,1.2);
}
void FS47ArroyoTest::Lamp(bool bOn)
{
 if(M&&M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bOn;}
}

void FS47ArroyoTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("ArroyoTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>420){Finish(false,TEXT("bounded arroyo test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;
 FS47MissionArroyo* A=Mission();FS47FarmSite* Site=F.FarmSite.Get();
 if(!A||!Site){if(Now-Started>30)Finish(false,TEXT("no arroyo mission or site in this run"));return;}
 // Each phase as it comes: the mission's, the visit's stage, the rule's part.
 Note(TEXT("mission:")+FS47Arroyo::PhaseName(A->State().Phase)+(A->State().Active.IsEmpty()?FString():TEXT("/")+A->State().Active));
 if(Site->PlanBegun()||Site->PlanEnded()>0)
 {
  if(Site->VisitStage()!=LastVisit){LastVisit=Site->VisitStage();Note(FString::Printf(TEXT("visit:%d"),LastVisit));}
  if(int32(Site->RulePart())!=LastRule){LastRule=int32(Site->RulePart());static const TCHAR* Parts[]={TEXT("watching"),TEXT("stopped"),TEXT("turned"),TEXT("coming"),TEXT("over")};Note(FString(TEXT("rule:"))+Parts[FMath::Clamp(LastRule,0,4)]);}
 }
 FVector2D PlaceRoad;const bool bPlace=A->PlaceAt(PlaceRoad);
 const double NightStart=(Night-1)*86400.;
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(Way==TEXT("escape")||Way==TEXT("high")||Way==TEXT("still"),TEXT("supported Arroyo test route: ")+Way))return;
  if(!Check(M->IsFreeform(),TEXT("a Freeform run")))return;
  if(!Check(FS47Arroyo::Enabled(),TEXT("s47.scen.Arroyo is on")))return;
  F.TestLiveRules();
  if(F.Director)F.Director->TestHush(true); // Isolate the authored sequence from unrelated Director draws.
  A->TestForce(Night,Place,true);
  const double Target=NightStart+20*3600.+20*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock())&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 20:20"),Night)))return;
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  // the bearing
  if(A->State().Phase.IsEmpty()){if(Now-At>20)Finish(false,TEXT("the bearing did not open by 20:20 on the forced night"));return;}
  if(!Check(A->State().Phase==TEXT("signal")&&F.HasFinding(TEXT("arroyo-bearing"))&&bPlace,TEXT("the bearing: SARO LOG, the record, the place on the list: ")+A->Place()))return;
  double MX=0,MZ=0;FString MT;
  if(!Check(A->Mark(MX,MZ,MT)&&FVector2D::Distance(FVector2D(MX,MZ),PlaceRoad)<1,TEXT("the map's mark is on the place: ")+MT))return;
  // on foot 18 m from it, toward the road side, looking along it, the lamp on
  StandAtRoad(PlaceRoad.X+12,PlaceRoad.Y-13);
  LookAt(S47OpenLand::FromRoad(S47OpenLand::LegFor(TEXT("road"),PlaceRoad.X,PlaceRoad.Y),PlaceRoad.X,PlaceRoad.Y)+FVector(0,M->Player->FloorY,0));
  Lamp(true);
  Stage=2;At=Now;return;
 }
 if(Stage==2)
 {
  // the signs scene, then the watch
  if(A->State().Active==TEXT("signs")&&A->State().ActiveAge>9&&!bShotFirst){Shot(TEXT("01-signs"));bShotFirst=true;}
  if(A->State().Phase!=TEXT("watch")){if(Now-At>40)Finish(false,TEXT("the signs scene did not open the watch"));return;}
  const FString D=FString::Printf(TEXT("_d%d"),Night);
  if(!Check(F.HasFinding(TEXT("arroyo_coyotes")+D)&&F.HasFinding(TEXT("arroyo_calf")+D)&&F.HasFinding(TEXT("arroyo_counter")+D)&&F.HasFinding(TEXT("arroyo_beat")+D),TEXT("the signs: the coyotes that stop, the calf with no flies, the counter at background, the heart from the mine")))return;
  bShotFirst=false;
  const double Target=NightStart+23*3600.+50*60.;
  if(!Check(Target>F.Clock()&&F.TestAdvance(Target-F.Clock()),TEXT("the clock to 23:50")))return;
  StandAtRoad(PlaceRoad.X+8,PlaceRoad.Y-8);
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Refill();
  Lamp(true);
  Stage=3;At=Now;return;
 }
 if(Stage==3)
 {
  // the marks and the planned visit; standing near them, still, the lamp on, until it comes
  if(!Site->PlanBegun()){if(Now-At>180)Finish(false,FString::Printf(TEXT("no visit began within 180 s (the Director's rest after the signs counts here) (armed night %d; marks at %s)"),int32(A->State().Var(TEXT("armedNight"))),*Site->PlaceId()));return;}
  if(!Site->BodyOut()){if(Now-At>240)Finish(false,TEXT("the visit began but no body came out"));return;}
  if(!Check(Site->VisitKind()==1,TEXT("the low one came (kind 1)")))return;
  if(!Check(F.Taken&&!F.Taken->Busy(),TEXT("nothing is taking the player as it shows")))return;
  Stage=4;At=Now;return;
 }
 const FVector Body=Site->BodyFeetNow()+FVector(0,.5,0);
 const double Dist=Site->VisitBodyDistance();
 if(Stage==4)
 {
  // facing it as it comes, the lamp on it: first sight (within the lamp's 25 m) and close (14 m); its stages are logged in the phases
  // (d162, Tom: «noe som faktisk synes»: both pictures inside the lamp's reach, the low one plain in them)
  LookAt(Body);Lamp(true);
  if(!bShotFirst&&Site->BodyOut()&&Dist<=25){Shot(TEXT("02-first-sight"));bShotFirst=true;}
  if(!bShotClose&&Site->BodyOut()&&Dist<=14){Shot(TEXT("03-close-lit"));bShotClose=true;}
  if(bShotClose){Lamp(false);Stage=5;At=Now;return;}
  if(Site->PlanEnded()>0||Now-At>60)Finish(false,TEXT("it never came within 14 m while the lamp was on it"));
  return;
 }
 if(Stage==5)
 {
  // the lamp off, standing still, facing it: the rule does not hold for this one
  LookAt(Body);
  const FS47RuleBreak::EPart P=Site->RulePart();
  if(P==FS47RuleBreak::EPart::Stopped&&!bShotStop){Lamp(true);Shot(TEXT("04-it-stops"));bShotStop=true;return;}
  if(P==FS47RuleBreak::EPart::Turned)Lamp(false);
  if(bShotStop&&(P==FS47RuleBreak::EPart::Coming||P==FS47RuleBreak::EPart::Watching))
  {
   if(!Check(Site->PlanRuleBroke()&&F.HasFinding(TEXT("rule-pale-broken")),TEXT("standing still with the lamp off did not help: it stopped, turned and came (rule-pale-broken)")))return;
   Stage=Way==TEXT("high")?6:Way==TEXT("still")?8:12;
   const FVector Centre=Site->Centre();
   const FVector2D Middle(Centre.X,Centre.Z);
   EscapeStart=FVector2D(M->Player->Pos.X,M->Player->Pos.Z);
   EscapeTarget=Middle+(EscapeStart-Middle).GetSafeNormal()*110.;
   At=Now;return;
  }
  if(Site->PlanEnded()>0){Finish(false,FString::Printf(TEXT("the visit ended (%d) before the rule broke"),Site->PlanEnded()));return;}
  if(Now-At>45)Finish(false,TEXT("the rule did not break within 45 s of standing still in the dark"));
  return;
 }
 if(Stage==6)
 {
  // up high: the highest ground within 25 m of the player, at least HighM over its feet
  const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
  double BestY=-1e9;FVector Best=Feet;
  for(int32 R=6;R<=25;R+=3)for(int32 K=0;K<16;++K)
  {
   const double Ang=2*UE_DOUBLE_PI*K/16;const double X=Feet.X+FMath::Cos(Ang)*R,Z=Feet.Z+FMath::Sin(Ang)*R;
   M->Player->Place(X,Z,M->Player->Yaw);M->Player->SettleOnFloor();const double Y=M->Player->FloorY; // (probed where the player would stand)
   if(FMath::IsFinite(Y)&&Y>BestY&&FVector2D::Distance(FVector2D(X,Z),FVector2D(Body.X,Body.Z))>3){BestY=Y;Best=FVector(X,Y,Z);}
  }
  M->Player->Place(Feet.X,Feet.Z,M->Player->Yaw);M->Player->SettleOnFloor();
  if(!FS47Arroyo::UpHigh(BestY,Site->BodyFeetNow().Y))
  {
   Finish(false,FString::Printf(TEXT("no ground %.1f m above it within 25 m (best %.1f m)"),FS47Arroyo::HighM,BestY-Site->BodyFeetNow().Y));
   return;
  }
  M->Player->Place(Best.X,Best.Z,M->Player->Yaw);M->Player->SettleOnFloor();
  UE_LOG(LogTemp,Display,TEXT("S47: arroyo test: up high, %.1f m over it"),M->Player->FloorY-Site->BodyFeetNow().Y);
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  LookAt(Body);Lamp(true);
  if(!bShotBelow&&Site->BodyOut()&&Dist<=FS47Arroyo::HighReachM+4){Shot(TEXT("05-below"));bShotBelow=true;}
  if(Site->PlanEnded()==0){if(Now-At>50)Finish(false,TEXT("up high, it neither went nor reached the player within 50 s"));return;}
  if(!Check(Site->PlanEnded()==3||Site->PlanEnded()==1,FString::Printf(TEXT("up high it did not reach the player: it went (end %d)"),Site->PlanEnded())))return;
  Stage=9;At=Now;return;
 }
 if(Stage==8)
 {
  // standing on in the dark: it has the player, after the chase's sign (or the gate refuses and it ends as a scare)
  LookAt(Body);
  if(Site->PlanEnded()==0&&!(F.Taken&&F.Taken->Busy())){if(Now-At>60)Finish(false,TEXT("standing on, nothing came of it within 60 s"));return;}
  if(!Check(Site->PlanEnded()==2||(F.Taken&&F.Taken->Busy()),TEXT("standing still after the rule broke led to a taking")))return;
  Finish(true,TEXT("the arroyo's phases to the rule's break and standing on checked (the prints and report not reached on this way)"));
  return;
 }
 if(Stage==9)
 {
  // its prints, with the lamp
  if(Now-At<1)return;
  if(!Check(A->State().Phase==TEXT("report")&&(F.HasFinding(TEXT("arroyo-habit"))),TEXT("after: the report waits at SARO, the habit kept («Get indoors, or get up high»)")))return;
  if(!A->State().Vars.Contains(TEXT("printX"))){Finish(false,TEXT("no prints were left"));return;}
  M->Player->Place(A->State().Var(TEXT("printX"))+3,A->State().Var(TEXT("printZ"))+3,M->Player->Yaw);M->Player->SettleOnFloor();
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Refill();
  Lamp(true);
  LookAt(FVector(A->State().Var(TEXT("printX")),M->Player->FloorY,A->State().Var(TEXT("printZ"))));
  Stage=10;At=Now;return;
 }
 if(Stage==10)
 {
  if(!F.HasFinding(FString::Printf(TEXT("arroyo_prints_d%d"),Night))){if(Now-At>10)Finish(false,TEXT("the prints in fours were not found with the lamp"));return;}
  if(!Check(A->PrintsShown()==12,TEXT("three groups of four visible ground marks were placed")))return;
  Shot(TEXT("06-prints"));Stage=11;At=Now;return;
 }
 if(Stage==11)
 {
  if(Now-At<.8)return;
  if(!Check(bShotFirst&&bShotClose&&bShotStop,TEXT("pictures: first sight, close and lit, it stops")))return;
  if(!Check(F.HasFinding(FString::Printf(TEXT("arroyo_prints_d%d"),Night)),TEXT("the prints are in the notebook")))return;
  ReportBudget=F.Budget();
  M->World->PlaceTruck(TEXT("saro"));M->World->Enter(TEXT("saro"));
  Stage=13;At=Now;return;
 }
 if(Stage==12)
 {
  if((F.Taken&&F.Taken->Busy())||Site->PlanEnded()==2){Finish(false,TEXT("the player was taken while leaving the wash"));return;}
  const FVector2D Feet(M->Player->Pos.X,M->Player->Pos.Z);
  const FVector2D Gap=EscapeTarget-Feet;
  if(Site->PlanEnded()>0)
  {
   M->Player->TestMove.Reset();M->Player->bTestRun=false;
   if(!Check(Site->PlanEnded()!=4&&FVector2D::Distance(Feet,EscapeStart)>=10.,TEXT("running away on foot ended the visit after the body appeared")))return;
   Stage=9;At=Now;return;
  }
  if(Now-At>45||Gap.Size()<1.){Finish(false,TEXT("running out of the wash did not end the visit"));return;}
  M->Player->Yaw=FMath::Atan2(-Gap.X,-Gap.Y);
  M->Player->Pitch=0;M->Player->TestMove=FVector2D(0,-1);M->Player->bTestRun=true;
  return;
 }
 if(Stage==13)
 {
  if(M->Web->Area()!=TEXT("saro")){if(Now-At>30)Finish(false,TEXT("could not return to SARO"));return;}
  const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
  if(!Room.bValid){Finish(false,TEXT("no control room bounds"));return;}
  bool bPlaced=false;
  for(double K:{.5,.4,.6,.3,.7})for(double J:{.5,.4,.6,.3,.7})
  {
   if(bPlaced)break;
   const double X=FMath::Lerp(Room.MinX,Room.MaxX,K),Z=FMath::Lerp(Room.MinZ,Room.MaxZ,J);
   if(M->Player->Walkable(X,Z)){M->Player->Place(X,Z,0);M->Player->SettleOnFloor();bPlaced=true;}
  }
  if(!Check(bPlaced,TEXT("a walkable point inside the SARO control room")))return;
  Stage=14;At=Now;return;
 }
 if(Stage==14)
 {
  if(A->State().Phase!=TEXT("done")){if(Now-At>10)Finish(false,TEXT("the report did not file at SARO"));return;}
  if(!Check(F.HasFinding(TEXT("arroyo-report"))&&A->State().ReportLevel==2&&A->State().Credited.Contains(TEXT("mission.arroyo.report")),TEXT("a complete Arroyo report was filed and credited at SARO")))return;
  if(!Check(F.Budget()==ReportBudget+FS47Arroyo::ReportPay,TEXT("the report paid the published field credit")))return;
  Finish(true,TEXT("Arroyo: rule break, ")+Way+TEXT(", prints recovered, complete report filed at SARO"));
 }
}
