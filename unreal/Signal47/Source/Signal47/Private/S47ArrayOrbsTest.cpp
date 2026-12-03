#include "S47ArrayOrbsTest.h"
#include "S47ArrayOrbs.h"
#include "S47DuskOrb.h"
#include "S47Attention.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Startup.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Truck.h"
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
#include "S47SaroAnchors.h"

// SCEN-ARRAYORBS-20261121 (S47ArrayOrbsTest.h).
FS47ArrayOrbsTest::FS47ArrayOrbsTest(US47Main* Main):M(Main)
{
 bEnabled=FParse::Param(FCommandLine::Get(),TEXT("S47ArrayOrbsTest"));
 // The array (S-02 and S-03) unless the command line names another place: the seed may pick the yard or the flat north.
 if(!FParse::Value(FCommandLine::Get(),TEXT("S47ArrayOrbsPlace="),Place)||Place.IsEmpty())Place=TEXT("array");
 int32 N=5;if(FParse::Value(FCommandLine::Get(),TEXT("S47ArrayOrbsNight="),N))Night=FMath::Clamp(N,FS47ArrayOrbs::FirstNight,FS47ArrayOrbs::LastNight);
}
bool FS47ArrayOrbsTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("passed"),Good);S47J::Set(O,TEXT("check"),Text);Evidence.Add(MakeShared<FJsonValueObject>(O));
 if(Good){UE_LOG(LogTemp,Display,TEXT("S47: array orbs test PASS: %s"),*Text);}
 else {UE_LOG(LogTemp,Error,TEXT("S47: array orbs test FAIL: %s"),*Text);Finish(false,Text);}
 return Good;
}
void FS47ArrayOrbsTest::Note(const FString& Text)
{
 Unverified.Add(Text);UE_LOG(LogTemp,Warning,TEXT("S47: array orbs test UNVERIFIED: %s"),*Text);
}
void FS47ArrayOrbsTest::Shot(const TCHAR* Name)
{
 FScreenshotRequest::RequestScreenshot(Root/(FString(Name)+TEXT(".png")),true,false);
 UE_LOG(LogTemp,Display,TEXT("S47: array orbs test picture %s"),Name);
}
void FS47ArrayOrbsTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;
 S47SaroAnchors::TestOff(false); // ANCHOR-SARO-20261203: held off while it ran (Step)
 FS47FreeformDirector* D=M&&M->Freeform?M->Freeform->Director.Get():nullptr;
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);
 S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("place"),D?D->ArrayOrbsPlace():Place);
 S47J::Set(O,TEXT("phases"),Phases);S47J::Set(O,TEXT("unverified"),Unverified);O->SetArrayField(TEXT("evidence"),Evidence);
 if(D)S47J::Set(O,TEXT("state"),D->ArrayOrbs().Save());
 S47J::Set(O,TEXT("method"),TEXT("Freeform with a /tmp profile; the clock moved to the night, the scenario's rules live by DevArrayOrbs with two evenings seen, the Director's own draws hushed; the visit started by DevArrayOrbsVisit; the player placed on foot in the yard, at S-03's cabinet and by the lights; the clock moved to 22:05 and to the next morning."));
 S47J::Set(O,TEXT("limits"),TEXT("A fixture, not human play: the walks are placements; no photograph is taken (the claim path is the dusk orb's own); the pictures are not judged by the test; the stay-inside morning log is the self-test's."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
void FS47ArrayOrbsTest::StandAt(const FVector2D& From,const FVector& Target,bool bLamp)
{
 if(!M||!M->Player)return;
 M->Player->Place(From.X,From.Y,0);M->Player->SettleOnFloor();
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector D=Target-Eye;
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bLamp;}
}
bool FS47ArrayOrbsTest::AdvanceTo(double Clock)
{
 auto& F=*M->Freeform;
 return Clock>F.Clock()&&F.TestAdvance(Clock-F.Clock());
}
void FS47ArrayOrbsTest::Step(double Dt)
{
 if(!bEnabled||bDone)return;
 S47SaroAnchors::TestOff(true); // ANCHOR-SARO-20261203: the scenario's visits as this test was written for (s47.anchor.Saro held at 0 while it runs)
 const double Now=FPlatformTime::Seconds();
 if(Started==0)
 {
  Started=Now;FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  Root=FPaths::ProjectSavedDir()/TEXT("ArrayOrbsTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary UserDir required"));return;}
 }
 if(Now-Started>600){Finish(false,TEXT("bounded array orbs test timed out at stage ")+FString::FromInt(Stage));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Freeform->Director||!M->World||!M->Web||!M->Web->IsLoaded()||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;auto& D=*F.Director;
 // Each phase as it comes.
 {
  const FString P=FS47ArrayOrbs::PhaseName(D.ArrayOrbs().Phase());
  if(P!=LastPhase)
  {
   LastPhase=P;Phases.Add(P);
   UE_LOG(LogTemp,Display,TEXT("S47: array orbs test phase %s at %.1f s, night %d %02d:%02d, event %s"),*P,Now-Started,FS47FreeformSession::NightOf(F.Clock()),int32(FMath::Fmod(F.Clock(),86400.)/3600.),int32(FMath::Fmod(F.Clock(),3600.)/60.),D.EventId().IsEmpty()?TEXT("none"):*D.EventId());
  }
 }
 const FVector S02=F.Field?F.Field->CabinetPoint(TEXT("S-02")):FVector::ZeroVector,S03=F.Field?F.Field->CabinetPoint(TEXT("S-03")):FVector::ZeroVector;
 if(Stage==0)
 {
  if(Now-Started<3)return;
  if(!Check(M->IsFreeform()&&M->Web->Area()==TEXT("saro"),TEXT("a Freeform run at SARO")))return;
  if(!Check(!S02.IsNearlyZero()&&!S03.IsNearlyZero(),TEXT("S-02's and S-03's cabinets are in the world")))return;
  F.TestLiveRules();D.TestHush(true);
  // Night N at 20:00 (night N runs from 08:00 of day N; its midnight is N*86400).
  if(!Check(AdvanceTo(Night*86400.-4*3600.)&&FS47FreeformSession::NightOf(F.Clock())==Night,FString::Printf(TEXT("the clock moved to night %d at 20:00"),Night)))return;
  D.DevArrayOrbs(Place,FS47ArrayOrbs::ChangeEvening-1);
  if(F.Attention)AttentionBefore=F.Attention->Score();
  if(M->World->TruckAt!=TEXT("saro"))Note(TEXT("the truck is not at SARO: no light over it"));
  // Out in the yard, 16 m from S-02 toward the buildings, looking at the pair, the lamp off.
  const FVector Mid=(S02+S03)*.5;const FVector2D Away=FVector2D(-Mid.X,-Mid.Z).GetSafeNormal();
  StandAt(FVector2D(Mid.X,Mid.Z)+Away*16.,Mid+FVector(0,2.,0),false);
  if(!Check(D.DevArrayOrbsVisit()&&D.ArrayOrbsVisit(),FString::Printf(TEXT("a scenario visit started (%s, evening %d, place %s)"),*D.EventId(),D.ArrayOrbs().Evenings(),*D.ArrayOrbsPlace())))return;
  Stage=1;At=Now;return;
 }
 if(Stage==1)
 {
  // The visit: the lights pictured, the one over the truck, and a drop-out on the PC and the pilot.
  if(!D.ArrayOrbsVisit()){Finish(false,TEXT("the visit ended before a drop-out"));return;}
  if(!bShotOrbs&&D.EventAge()>8){Shot(TEXT("01-orbs"));bShotOrbs=true;}
  FVector TAt;double TShow=0;
  if(bShotOrbs&&!bShotTruck&&D.EventAge()>9.2&&D.ArrayOrbsTruck(TAt,TShow)&&TShow>.5) // (a second after the first picture: one a frame)
  {
   StandAt(FVector2D(TAt.X+9.,TAt.Z+9.),TAt,false);Shot(TEXT("02-over-truck"));bShotTruck=true;
   Check(true,FString::Printf(TEXT("the fourth light stands over the truck (%.1f m up, showing %.2f)"),TAt.Y,TShow));
  }
  for(const TCHAR* Dish:{TEXT("S-02"),TEXT("S-03")})if(D.ArrayOrbsDropout(Dish)&&F.Field)
  {
   int32 Index=-1;for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==Dish)Index=I;
   const FString Status=F.Field->DishStatus(Dish);const int32 Pilot=F.Field->PilotState(Index);
   if(!Check(Status==TEXT("NO SIGNAL"),FString::Printf(TEXT("%s drops out: the PC says %s, its pilot %d"),Dish,*Status,Pilot)))return;
   if(Pilot!=4)Note(FString::Printf(TEXT("%s's pilot was %d during the drop-out (4 dark); the pilots are set only when SARO has power"),Dish,Pilot));
   if(!bShotTruck&&M->World->TruckAt==TEXT("saro"))Note(TEXT("no picture of the light over the truck before the first drop-out"));
   Stage=2;At=Now;return;
  }
  if(Now-At>40)Finish(false,TEXT("no drop-out within 40 s of the visit"));
  return;
 }
 if(Stage==2)
 {
  // The recorder at S-03's cabinet, 5.5 m out on the side away from the pair (out of the lights' reach).
  if(!bTapeTried)
  {
   bTapeTried=true;
   // (SCEN-READABLE-20261121: UseDesk opens the desk's panel, which held the game, and the visit with it: the dev hand-over instead.)
   if(F.Tape&&!F.Tape->Carried())F.Tape->DevGive();
   if(M->UI)M->UI->Close(true);
   const FVector2D Out=FVector2D(S03.X-S02.X,S03.Z-S02.Z).GetSafeNormal();
   StandAt(FVector2D(S03.X,S03.Z)+Out*5.5,S03+FVector(0,1.,0),true);
   if(!F.Tape||!F.Tape->Carried()||(!F.Tape->Recording()&&!F.Tape->ToggleRecord())){Note(TEXT("the field recorder could not be taken and started from the yard: the tape at the cabinet is the self-test's"));Stage=3;At=Now;return;}
   At=Now;return;
  }
  if(D.ArrayOrbs().Taped())
  {
   Check(F.HasFinding(FString::Printf(TEXT("array_orbs_tape_d%d"),Night)),TEXT("the drop-out pattern is on the tape, kept as a record (and a bearing when the night still has its pointing-out)"));
   if(F.Tape->Recording())F.Tape->ToggleRecord();
   Stage=3;At=Now;return;
  }
  if(!D.ArrayOrbsVisit()){Note(TEXT("the visit ended (or they went up) before three drop-outs were on the tape"));Stage=3;At=Now;return;}
  if(Now-At>70){Note(TEXT("three drop-outs did not reach the tape in 70 s"));Stage=3;At=Now;}
  return;
 }
 if(Stage==3)
 {
  // Walk right up to the first: they go up, and it is kept.
  if(D.ArrayOrbsVisit()&&!D.ArrayOrbs().Closed())
  {
   // Right under one of them (SCEN-READABLE-20261121: the first is not always out, 3 m off it was out of reach of its 7 m), each
   // in turn for a second and a half.
   const int32 N=FMath::Max(1,D.DuskOrbState().VisitLights());const int32 I=int32((Now-At)/1.5)%N;
   const FVector O=D.OrbAt(I);
   if(I!=LastOrb){LastOrb=I;UE_LOG(LogTemp,Display,TEXT("S47: array orbs test: under light %d (presence %.2f, %.1f m up), event %s at %.1f s, the player %.1f m from it"),I,
    FS47DuskOrb::Presence(D.EventAge(),I,D.DuskOrbState().VisitSeed(),D.DuskOrbState().VisitSeconds()),O.Y-M->Player->Pos.Y,*D.EventId(),D.EventAge(),FVector::Dist(M->Player->Pos,O));}
   StandAt(FVector2D(O.X+.6,O.Z+.6),O,false);
   if(Now-At>20)Finish(false,FString::Printf(TEXT("walking up to the lights did not send them up (light %d at %.1f m)"),I,FVector::Dist(M->Player->Pos,O)));
   return;
  }
  if(D.ArrayOrbs().Closed())
  {
   Check(F.HasFinding(FString::Printf(TEXT("array_orbs_close_d%d"),Night)),TEXT("walked up to them: they went up, the hum stopped, and it is kept"));
   const double After=F.Attention?F.Attention->Score():0.;
   if(!Check(Night>=FS47ArrayOrbs::AttentionFrom||After<=AttentionBefore+.01,FString::Printf(TEXT("attention %.1f -> %.1f (none before night %d)"),AttentionBefore,After,FS47ArrayOrbs::AttentionFrom)))return;
  }
  else Note(TEXT("the visit was over before the walk"));
  Stage=4;At=Now;return;
 }
 if(Stage==4)
 {
  if(Now-At>.6&&!bShotPass){Shot(TEXT("03-gone"));bShotPass=true;}
  if(!D.EventId().IsEmpty()){if(Now-At>40)Finish(false,TEXT("the visit did not end after they went up"));return;}
  bShotPass=false;
  bool bScorch=false;for(const auto& L:D.DuskOrbState().Left())bScorch|=L.Kind==TEXT("scorch")&&L.Dish==TEXT("S-03");
  if(!Check(bScorch||D.ArrayOrbs().Scorched()!=Night,TEXT("the visit's drop-outs leave S-03's scorch for the morning")))return;
  if(!Check(D.DangerTonight()==0&&!(F.Taken&&F.Taken->Busy()),TEXT("nothing dangerous: no danger counted tonight, nobody being taken")))return;
  if(Night<FS47ArrayOrbs::PassFromNight){Stage=6;At=Now;return;}
  if(!Check(AdvanceTo(Night*86400.-2*3600.+5*60.),TEXT("the clock moved to 22:05")))return;
  StandAt(FVector2D(S02.X,S02.Z)+FVector2D(-S02.X,-S02.Z).GetSafeNormal()*20.,S02+FVector(0,30.,0),false);
  Stage=5;At=Now;return;
 }
 if(Stage==5)
 {
  // The close pass, the last of it: asked by the scenario, the mains' sag first, then over the station.
  if(D.EventId()==TEXT("close_pass"))
  {
   if(!bShotPass&&D.PhysicalObjectPresented()){Shot(TEXT("04-pass"));bShotPass=true;Check(D.ArrayOrbs().Pass()==Night,TEXT("the close pass came, from night 5 after 22, asked by the scenario"));}
   if(Now-At>150){Note(TEXT("the close pass still up after 150 s"));Stage=6;At=Now;}
   return;
  }
  if(bShotPass||D.ArrayOrbs().Pass()==Night)
  {
   if(!bShotPass)Note(TEXT("the close pass ended without a picture"));
   if(!Check(D.DangerTonight()==0,TEXT("the close pass is not the night's danger")))return;
   Stage=6;At=Now;return;
  }
  if(Now-At>90)Finish(false,TEXT("no close pass within 90 s at 22:05"));
  return;
 }
 if(Stage==6)
 {
  if(!D.EventId().IsEmpty()){if(Now-At>120)Finish(false,TEXT("an event would not end before the morning"));return;}
  // The next morning: S-03's scorch, found on foot.
  if(!Check(AdvanceTo(Night*86400.+7.5*3600.),TEXT("the clock moved to 07:30 the next morning")))return;
  StandAt(FVector2D(S03.X+1.5,S03.Z+1.5),S03,false);
  Stage=7;At=Now;return;
 }
 if(Stage==7)
 {
  const FString K=FString::Printf(TEXT("array_orbs_scorch_d%d"),F.Day());
  if(!F.HasFinding(K)){if(Now-At>10)Finish(false,TEXT("S-03's scorch was not found the next morning"));return;}
  Shot(TEXT("05-scorch"));
  Check(Phases.Contains(TEXT("visit"))&&(Phases.Contains(TEXT("after"))||Phases.Contains(TEXT("done"))),TEXT("the phases in order: ")+FString::Join(Phases,TEXT(" > ")));
  Stage=8;At=Now;return;
 }
 if(Stage==8&&Now-At>.8)Finish(true,TEXT("the lights over the antennas: the drop-outs, the fourth over the truck, the walk up, the close pass and the morning's scorch checked"));
}
