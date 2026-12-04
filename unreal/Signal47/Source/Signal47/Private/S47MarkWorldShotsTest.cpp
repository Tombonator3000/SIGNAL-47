#include "S47FreeformTest.h"
#include "S47FarmSite.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47HUD.h"
#include "S47Happenings.h"
#include "S47HiveMark.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Seen.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UfoClose.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/PrimitiveComponent.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// MARK-WORLD-SHOTS-20261203, -S47MarkWorldShots=<dir>: the Hive's mark out in the world, not on screens, shot unattended for the critic
// (TuneShots has the receiver's channels; nobody had pictures of these). Two channels, the two most plainly seen by the eye, each only in
// the weeks real play shows it, at 23:30 and later, under the night's own sky and fog:
//   ground   weeks 2 and 4 (night 10, night 24): ground_w2.png, ground_w4.png (week 2 with the marks' dust settling, started 1.2 s
//            before by FS47FarmSite::TestGroundDust, GROUND-FX2-20261203). In real play the marks are asked by the carrier's catch,
//            S47CrosstalkMark2::Ground (S47Crosstalk.cpp:970, laid at S47Crosstalk.cpp:1194, :1202, :1242), through
//            S47HiveMark::ForAct (S47HiveMark.cpp:275), which asks week 2 as a lure: S47HiveMark.cpp:126 lets week 2 through, :127
//            week 3 (asked as an act) and week 4 on; week 1 never (S47HiveMark.cpp:123, and GroundSlot refuses the three at :280).
//            So ground shows in weeks 2, 3 and 4 (and 28-30). Here: ForAct, FS47FarmSite::MarkNext, then the farm armed by its own
//            ArmFarm; the player set down on foot about 5 m off with the lamp lit, looking at the first four marks. Week 4 the fourth
//            lies where the player stood (the game's own "where the player stands" when no truck is near), a step in from the middle mark.
//   lights   weeks 3 and 4 (night 17, night 24): lights_w3_beat.png, lights_w3.png, lights_w4_beat.png, lights_w4.png. The weekly
//            craft's lamps ask the mark as an act, never a lure (S47UfoClose.cpp:48 MarkPulse, :58 FourthLamp: For(Lights, .., true,
//            false)), and S47HiveMark.cpp:126 refuses every non-lure in week 2 (week 1: :123); so the craft carries the mark in weeks 3
//            and 4 (and 28-30) only, never in week 2. The craft from night 5 (S47UfoClose.h FromNight). Its lamps pulse in the mark
//            (S47HiveMark::LampPulse) with the fourth lamp (LampSlot, FourthLampPulse; week 3 the fourth first, week 4 under the middle).
//            Asked for tonight as the Hive's author asks (S47UfoClose::PlanCraft, due now) and left to start by itself over the player
//            at the farm; the view follows it (its line from the public PassAt/PassShape, the same seed rolls) and two frames are taken
//            in the motif near its nearest point: on the third of the three (_beat) and on the fourth.
// Forcing only makes a channel happen on the test's own night, in a week where the game shows it: S47HiveMark::SetTestChannels (Ground
// and Lights only) passes the night's budget and quiet nights as TuneShots does, and S47LoudSlots::SetForTest(0) opens the night's loud
// slot for the craft; the weeks are the game's own (above), and nothing is drawn by the test itself. The dishes are left out: they
// carry the mark only from week 3 (S47HiveMark::DishCount) and wait on the dread ledger's faces beat with the player away from the window.
// result.json PASS only when every PNG is on disk and, for each of its nights: the ground noted itself shown (S47HiveMark::Shown, which
// only FS47FarmSite::Arm notes for Ground); the craft came, its own lamps pulsed in the mark (S47UfoClose::PassMarkedNight, set by the
// pass alone), and no other light had carried the mark that night before it (so the pictures are of the craft's mark alone). A craft
// gone before its frames: no lights_* picture under its name, and that week's lights checks fail.
// Every picture has a "S47: mark world shots: <file>" line; the run ends "S47: mark world shots: done N pictures" and quits. Changed
// switches are given back at the end. Nothing of normal play: the hooks refuse without this flag, the profile must be a /tmp UserDir.
//   -S47Freeform -S47Relaunched -S47MarkWorldShots=/tmp/s47-markw/shots -UserDir=/tmp/s47-markw -unattended -NoCrashDialog -windowed -ResX=2560 -ResY=1440 -log
namespace S47MarkWorldShotsLocal
{
 struct FMwStage { int32 Night; const TCHAR* Tag; bool bGround; bool bLights; };
 // (the weeks each channel really shows in: the header comment)
 const FMwStage MwStages[]={{10,TEXT("w2"),true,false},{17,TEXT("w3"),false,true},{24,TEXT("w4"),true,true}};
 constexpr int32 MwStageCount=int32(UE_ARRAY_COUNT(MwStages));
 constexpr double MwHour=23.5;       // the ground's hour; the craft is asked for a few minutes on
 constexpr double MwStandM=5.;       // the ground seen from about five metres
 constexpr double MwPeriod=.55;      // the craft's pulse period (S47UfoClose's StepPass)
 constexpr double MwShootFrom=13.;   // pass seconds (4 s before it shows): near its nearest point
 constexpr double MwShootLast=18.5;
 const TCHAR* const MwCvars[]={TEXT("s47.hive.Mark"),TEXT("s47.hive.MarkWorld"),TEXT("s47.hive.MarkRest"),TEXT("s47.ufo.CraftWeekly")};
 constexpr int32 MwCvarCount=int32(UE_ARRAY_COUNT(MwCvars));
 struct FMwRun
 {
  int32 Pictures=0;
  FString Dir;
  TArray<FString> Files;
  bool bGroundShown[MwStageCount]={};
  bool bLightsShown[MwStageCount]={};
  bool bPassCame[MwStageCount]={};
  bool bLightsBefore[MwStageCount]={}; // (another light of the mark's, the sky's row or the pacer, noted it first that night)
  bool bFarmKnown=false;
  FVector FarmMid=FVector::ZeroVector,FarmStep=FVector::ZeroVector; // the first ground site's middle, and its middle mark (for week 4's own place)
  int32 Was[MwCvarCount]={};
  bool bHad[MwCvarCount]={};
  // the craft pass, as it began
  double PassT=-1,BeatShotAt=-1;
  FVector PassFeet=FVector::ZeroVector,PassFwd=FVector(0,0,-1);
 };
 FMwRun MwRun;
 // the player's view on a point (three-space)
 void MwAim(AS47Walker* P,const FVector& At)
 {
  const FVector D=At-FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
  P->Yaw=FMath::Atan2(-D.X,-D.Z);P->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 // where the craft is now, from the public line it is drawn on (S47UfoClose's StartPass and StepPass)
 FVector MwCraftAt(int32 Seed,int32 Night)
 {
  const FVector Fwd=FVector(MwRun.PassFwd.X,0,MwRun.PassFwd.Z).GetSafeNormal();
  const FVector Across(-Fwd.Z,0,Fwd.X);
  const bool bLeft=FS47NightRhythm::Roll(Seed,Night,0x55464f4cu)<.5f;
  const FVector Dir=Fwd.IsNearlyZero()?FVector(1,0,0):(bLeft?Across:-Across);
  double Side=0,Alt=0;S47UfoClose::PassShape(Seed,Night,Side,Alt);
  return S47UfoClose::PassAt(MwRun.PassFeet+Fwd*12.,Dir,Side,Alt,FMath::Max(0.,MwRun.PassT-S47UfoClose::BeforeSeconds));
 }
 // in the motif's cycle (4.4 periods) at Beat seconds, a short window after its onset
 bool MwOnBeat(double T,double Beat){const double U=FMath::Fmod(FMath::Max(0.,T),4.4*MwPeriod);return U>=Beat&&U<Beat+.07;}
}

void FS47FreeformTest::StepMarkWorldShots(double Dt)
{
 using namespace S47MarkWorldShotsLocal;
 using S47HiveMark::EChannel;
 Age+=FMath::Min(Dt,.2);
 const auto GiveBack=[&]()
 {
  S47HiveMark::SetTestChannels(0);S47LoudSlots::SetForTest(-1);S47UfoClose::ClearPlans();
  for(int32 I=0;I<MwCvarCount;++I)if(MwRun.bHad[I])if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(MwCvars[I]))Cv->Set(MwRun.Was[I],ECVF_SetByCode);
 };
 if(Age>420){GiveBack();Finish(false,FString::Printf(TEXT("mark world shots exceeded the time bound at stage %d (%d pictures)"),Stage,MwRun.Pictures));FPlatformMisc::RequestExit(false);return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Hud||!M->Freeform->FarmSite)return;
 auto& F=*M->Freeform;
 FS47FarmSite& Site=*F.FarmSite;
 AS47Walker* P=M->Player;
 // the craft's clock and the view kept on it, every frame once it has begun
 if(MwRun.PassT>=0)
 {
  MwRun.PassT+=Dt;
  if(MwRun.PassT>=S47UfoClose::BeforeSeconds)MwAim(P,MwCraftAt(F.Seed(),FS47FreeformSession::NightOf(F.Clock())));
 }
 if(Hold>0){Hold-=Dt;return;}
 const auto Lamp=[&](bool bOn){if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->Refill();M->Night->Flashlight->bOn=bOn;}};
 const auto Shoot=[&](const FString& Name,int32 Night,const FString& What)
 {
  Shot(Name);++MwRun.Pictures;MwRun.Files.Add(Name+TEXT(".png"));
  UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: %s.png night %d (%s), %s, ground shown %d, lights shown %d, lamp %d -> %s/%s.png"),
   *Name,Night,S47HiveMark::StageName(S47HiveMark::StageFor(Night)),*What,S47HiveMark::Shown(EChannel::Ground,Night)?1:0,S47HiveMark::Shown(EChannel::Lights,Night)?1:0,
   M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn?1:0,*MwRun.Dir,*Name);
  UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: %s.png: the craft's own lamps in the mark tonight %d, a craft now %d"),*Name,S47UfoClose::PassMarkedNight()==Night?1:0,S47UfoClose::CraftNow()?1:0);
 };
 const auto End=[&](bool bGood,const FString& Why)
 {
  GiveBack();
  UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: done %d pictures"),MwRun.Pictures);
  Finish(bGood,Why);FPlatformMisc::RequestExit(false);
 };
 if(Stage==0)
 {
  if(Age<4)return;
  FString Dir;FParse::Value(FCommandLine::Get(),TEXT("S47MarkWorldShots="),Dir);
  if(!Check(!Dir.IsEmpty(),TEXT("-S47MarkWorldShots=<dir> names a folder for the pictures"))){End(false,TEXT("no picture folder"));return;}
  Root=FPaths::ConvertRelativePathToFull(Dir);IFileManager::Get().MakeDirectory(*Root,true);MwRun=FMwRun();MwRun.Dir=Root;
  M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  for(int32 I=0;I<MwCvarCount;++I)if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(MwCvars[I])){MwRun.bHad[I]=true;MwRun.Was[I]=Cv->GetInt();Cv->Set(1,ECVF_SetByCode);}
  if(!Check(MwRun.bHad[0]&&MwRun.bHad[1]&&MwRun.bHad[2]&&MwRun.bHad[3],TEXT("the mark's switches and the weekly craft's exist"))){End(false,TEXT("a switch is missing"));return;}
  S47HiveMark::SetTestChannels((1u<<uint32(EChannel::Ground))|(1u<<uint32(EChannel::Lights)));
  S47LoudSlots::SetForTest(0);
  UE_LOG(LogTemp,Display,TEXT("S47 mark world shot dir: %s"),*Root);
  Go(10,.5);return;
 }
 const int32 Index=(Stage-10)/100,Sub=(Stage-10)%100;
 if(Index>=MwStageCount&&Sub==0){Go(10+MwStageCount*100+1,2.5);return;} // (the last picture written before the files are looked at)
 if(Index>=MwStageCount)
 {
  // ---- the files and what each channel said of itself (every check written, then one verdict) ----
  bool bAll=true;
  const auto Note=[&](bool bGood,const FString& Text)
  {
   ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("pass"),bGood);S47J::Set(O,TEXT("stage"),Stage);Evidence.Add(MakeShared<FJsonValueObject>(O));
   UE_LOG(LogTemp,Display,TEXT("S47 Freeform %s stage%d: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),Stage,*Text);
   bAll&=bGood;
  };
  for(int32 I=0;I<MwStageCount;++I)
  {
   const FMwStage& W=MwStages[I];
   if(W.bGround)Note(MwRun.bGroundShown[I],FString::Printf(TEXT("ground: the marks noted themselves shown as the mark on night %d (%s)"),W.Night,W.Tag));
   if(!W.bLights)continue;
   Note(MwRun.bPassCame[I],FString::Printf(TEXT("lights: the weekly craft came over the player on night %d (%s)"),W.Night,W.Tag));
   Note(!MwRun.bLightsBefore[I],FString::Printf(TEXT("lights: no other light carried the mark on night %d (%s) before the craft (it alone is in the pictures)"),W.Night,W.Tag));
   Note(MwRun.bLightsShown[I],FString::Printf(TEXT("lights: the craft's own lamps pulsed in the mark on night %d (%s; S47UfoClose::PassMarkedNight)"),W.Night,W.Tag));
  }
  int32 Want=0;
  for(const FMwStage& W:MwStages)Want+=(W.bGround?1:0)+(W.bLights?2:0);
  Note(MwRun.Files.Num()==Want,FString::Printf(TEXT("%d of %d pictures asked for"),MwRun.Files.Num(),Want));
  for(const FString& File:MwRun.Files)
  {
   const int64 Size=IFileManager::Get().FileSize(*(Root/File));
   UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: %s on disk, %lld bytes"),*File,(long long)Size);
   Note(Size>1024,FString::Printf(TEXT("the picture %s is on disk"),*File));
  }
  End(bAll,bAll?FString::Printf(TEXT("mark world shots: %d pictures of the Hive's mark on the ground and in the craft's lamps, weeks 2 and 4"),MwRun.Pictures)
   :FString::Printf(TEXT("mark world shots: a channel did not show or a picture is missing (%d pictures)"),MwRun.Pictures));
  return;
 }
 const FMwStage& S=MwStages[Index];
 const int32 Base=10+Index*100;
 const FString Tag=S.Tag;
 const int32 Night=FS47FreeformSession::NightOf(F.Clock());
 // ---- 0: the night and the hour; the marks laid as the carrier's catch lays them ----
 if(Sub==0)
 {
  M->UI->Close(true);if(M->Hud->HasModal())M->Hud->CloseModal();
  if(F.Director)F.Director->Stop();
  const double Want=double(S.Night-1)*86400.+MwHour*3600.;
  if(Want>F.Clock())F.TestAdvance(Want-F.Clock());
  const int32 Now=FS47FreeformSession::NightOf(F.Clock());
  if(!Check(Now==S.Night,FString::Printf(TEXT("the clock on night %d at %.2f h (night %d)"),S.Night,MwHour,Now))){End(false,TEXT("the clock"));return;}
  if(M->World->bDriving)M->World->StopDriving();
  if(!S.bGround){Go(Base+10,.5);return;} // (no ground this week: the craft only)
  // week 4: the player stands where the fourth will lie (a step in from the middle mark of the site laid in week 2) as the carrier is caught
  if(MwRun.bFarmKnown)
  {
   const FVector Own=MwRun.FarmMid+(MwRun.FarmStep-MwRun.FarmMid)*.45;
   P->Place(Own.X,Own.Z,P->Yaw);
  }
  // S47CrosstalkMark2::Ground: the mark asked as an act (week 2: as the honest sign), the fourth's own place the player's feet
  const S47HiveMark::FMark Mk=S47HiveMark::ForAct(EChannel::Ground,Now,F.Seed(),true);
  if(!Check(Mk.bShow,FString::Printf(TEXT("ground: the mark is asked to show on night %d (%s)"),Now,S47HiveMark::StageName(Mk.Stage)))){End(false,TEXT("the ground's mark not shown"));return;}
  Site.MarkNext(Mk,FVector(P->Pos.X,P->FloorY,P->Pos.Z),true);
  Site.SetCalm(1e12); // (nothing comes to these marks while they are photographed)
  Site.ArmFarm(F.Clock());
  MwRun.bGroundShown[Index]=S47HiveMark::Shown(EChannel::Ground,Now);
  UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d (%s), the farm armed at %s, ground shown %d"),Now,S47HiveMark::StageName(Mk.Stage),*Site.Centre().ToString(),MwRun.bGroundShown[Index]?1:0);
  Go(Base+1,.5);return;
 }
 // ---- 1: on foot, about five metres from the first four marks, the lamp lit ----
 if(Sub==1)
 {
  const TArray<UPrimitiveComponent*> Marks=Site.PhotoMarks();
  if(!Check(Marks.Num()>=4,FString::Printf(TEXT("ground: the marks are laid and shown (%d)"),Marks.Num()))){End(false,TEXT("no marks"));return;}
  const FVector Mid=Site.Centre();
  FVector Pt[4],Sum=FVector::ZeroVector;
  for(int32 I=0;I<4;++I){Pt[I]=S47Three::ToThree(Marks[I]->GetComponentLocation());Sum+=Pt[I];}
  // GROUND-FX3-20261204 (N-12): the Hive's own four where they are laid. Drawn as decals (s47.hive.GroundFx) their walls are hidden, so
  // PhotoMarks gave the ring's other marks and the lamp fell between them (d247-d249's pictures); now the lamp is on the mark itself,
  // the one of the four nearest their middle, from about five metres. None laid so (GroundReads 0): as before.
  FVector Hv[4];int32 HvN=0;
  for(int32 I=0;I<4;++I){FVector HvAt;if(Site.HiveMarkAt(I,HvAt))Hv[HvN++]=HvAt;}
  FVector Aim=FVector::ZeroVector;int32 AimI=-1;
  if(HvN>=3)
  {
   Sum=FVector::ZeroVector;for(int32 I=0;I<HvN;++I)Sum+=Hv[I];
   const FVector Hc=Sum/double(HvN);
   for(int32 I=0;I<HvN;++I)if(AimI<0||FVector::DistSquared(Hv[I],Hc)<FVector::DistSquared(Hv[AimI],Hc))AimI=I;
   Aim=Hv[AimI];
  }
  if(!MwRun.bFarmKnown){MwRun.bFarmKnown=true;MwRun.FarmMid=Mid;MwRun.FarmStep=HvN>=3?Hv[1]:Pt[1];}
  const FVector C=HvN>=3?Sum/double(HvN):Sum/4.;
  FVector Out=FVector(C.X-Mid.X,0,C.Z-Mid.Z);
  if(Out.Size()<.3)Out=FVector(Pt[1].X-Mid.X,0,Pt[1].Z-Mid.Z);
  Out=Out.GetSafeNormal();
  if(Out.IsNearlyZero())Out=FVector(1,0,0);
  const FVector Look=AimI>=0?Aim:C;
  const FVector Stand=Look+Out*MwStandM;
  P->Place(Stand.X,Stand.Z,P->Yaw);
  MwAim(P,Look);
  Lamp(true);
  if(AimI>=0){UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: the lamp on the Hive's mark %d of %d at %.2f %.2f %.2f, %.1f m from the player (GroundFx %d, GroundFx3 %d)"),
   AimI,HvN,Aim.X,Aim.Y,Aim.Z,FVector2D::Distance(FVector2D(Stand.X,Stand.Z),FVector2D(Aim.X,Aim.Z)),S47HiveMark::GroundFxOn()?1:0,S47HiveMark::GroundFx3On()?1:0);}
  else{UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: the Hive's four not laid in their line here: the lamp on the marks' middle as before"));}
  for(int32 I=0;I<HvN;++I)UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: the Hive's mark %d at %.2f %.2f %.2f, %.1f m from the player"),I,Hv[I].X,Hv[I].Y,Hv[I].Z,FVector2D::Distance(FVector2D(Stand.X,Stand.Z),FVector2D(Hv[I].X,Hv[I].Z)));
  for(int32 I=0;I<4;++I)UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: ground mark %d at %.2f %.2f %.2f, %.1f m from the player"),I,Pt[I].X,Pt[I].Y,Pt[I].Z,FVector2D::Distance(FVector2D(Stand.X,Stand.Z),FVector2D(Pt[I].X,Pt[I].Z)));
  // (the eye's exposure settled on the dark and the lamp; GROUND-FX2-20261203: week 2 the marks' dust started 1.2 s before the picture)
  if(FCString::Strcmp(S.Tag,TEXT("w2"))==0){Go(Base+3,1.8);return;}
  Go(Base+2,3.);return;
 }
 // ---- 3 (week 2 only): the dust settling over the marks as the lamp's first fall starts it in play, caught mid-way in the picture ----
 if(Sub==3)
 {
  const bool bDust=Site.TestGroundDust();
  UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d, the marks' dust %s"),Night,bDust?TEXT("settling now"):TEXT("not here (no decals or no NS_S47_Smoke)"));
  Go(Base+2,1.2);return;
 }
 if(Sub==2)
 {
  MwRun.bGroundShown[Index]|=S47HiveMark::Shown(EChannel::Ground,Night);
  Shoot(FString(TEXT("ground_"))+Tag,Night,FString::Printf(TEXT("the marks seen on foot with the lamp, noticed %d time(s)"),S47HiveMark::Noticed(EChannel::Ground)));
  Go(S.bLights?Base+10:Base+100,.5);return;
 }
 // ---- 10: the weekly craft asked for now, the player out in the open, the view held level until it comes ----
 if(Sub==10)
 {
  M->UI->Close(true);if(M->Hud->HasModal())M->Hud->CloseModal();
  if(F.Director)F.Director->Stop();
  P->Pitch=.12; // (a little above the horizon, held: the craft's line is laid across this view)
  const double Hour=FS47Happenings::NightHour(F.Clock());
  if(!Check(S47UfoClose::PlanCraft(Night,Hour),FString::Printf(TEXT("lights: a craft asked for night %d at %.2f h"),Night,Hour))){End(false,TEXT("PlanCraft refused"));return;}
  UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d, a craft asked for at %.2f h (planned %d, already now %d)"),Night,Hour,S47UfoClose::Planned(M,Night)?1:0,S47UfoClose::CraftNow()?1:0);
  MwRun.PassT=-1;MwRun.BeatShotAt=-1;
  MwRun.bLightsBefore[Index]=S47HiveMark::Shown(EChannel::Lights,Night);
  Go(Base+11,0);return;
 }
 if(Sub==11)
 {
  if(S47UfoClose::CraftNow())
  {
   MwRun.bPassCame[Index]=true;MwRun.PassT=0;
   MwRun.PassFeet=FVector(P->Pos.X,P->FloorY,P->Pos.Z);MwRun.PassFwd=FS47Cam::Of(P).Forward;
   UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d, the craft has begun over the player"),Night);
   Go(Base+12,0);return;
  }
  if(Age-At>30){UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d, no craft came in 30 s (planned %d)"),Night,S47UfoClose::Planned(M,Night)?1:0);Go(Base+100,.2);}
  return;
 }
 // ---- 12, 13: two frames in the motif near its nearest point: the third of the three, then the early fourth ----
 const S47HiveMark::FMark LightMk=S47HiveMark::For(EChannel::Lights,Night,F.Seed(),true,false);
 const auto Pulse=[&](){return FString::Printf(TEXT("pass %.2f s, lamps %.2f, fourth lamp %.2f"),MwRun.PassT,S47HiveMark::LampPulse(LightMk,MwRun.PassT,MwPeriod,-1.),S47HiveMark::FourthLampPulse(LightMk,MwRun.PassT,MwPeriod));};
 double Beats[4];float Cents[4],Lens[4];int32 BeatN=0;
 S47HiveMark::Beats(LightMk.Stage,MwPeriod,Beats,Cents,Lens,BeatN);
 const int32 Fourth=S47HiveMark::FourthOf(LightMk.Stage);
 const double ThirdAt=BeatN>=3?Beats[Fourth==0?3:2]:2.*MwPeriod,FourthAt=Fourth>=0?Beats[Fourth]:2.62*MwPeriod;
 if(Sub==12)
 {
  if(!S47UfoClose::CraftNow()){UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d, the craft was gone before its pictures"),Night);MwRun.PassT=-1;MwRun.bPassCame[Index]=false;P->Pitch=0;Go(Base+100,.2);return;}
  if(MwRun.PassT<MwShootFrom)return;
  if(!MwOnBeat(MwRun.PassT,ThirdAt)&&MwRun.PassT<MwShootLast)return;
  MwRun.bLightsShown[Index]|=S47UfoClose::PassMarkedNight()==Night;
  Shoot(FString(TEXT("lights_"))+Tag+TEXT("_beat"),Night,FString(TEXT("the third of the three, "))+Pulse());
  MwRun.BeatShotAt=MwRun.PassT;
  Go(Base+13,0);return;
 }
 if(Sub==13)
 {
  if(MwRun.PassT-MwRun.BeatShotAt<.1)return;
  // no craft (gone, or its time run out): no picture under its name; the week's lights checks fail (bPassCame)
  if(!S47UfoClose::CraftNow()||MwRun.PassT>=S47UfoClose::BeforeSeconds+S47UfoClose::PassSeconds)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: mark world shots: night %d, the craft was gone before its fourth: lights_%s not shot"),Night,*Tag);
   MwRun.PassT=-1;MwRun.bPassCame[Index]=false;P->Pitch=0;Go(Base+100,.2);return;
  }
  if(!MwOnBeat(MwRun.PassT,FourthAt)&&MwRun.PassT<MwShootLast+2.5)return;
  MwRun.bLightsShown[Index]|=S47UfoClose::PassMarkedNight()==Night;
  Shoot(FString(TEXT("lights_"))+Tag,Night,FString(TEXT("the early fourth, "))+Pulse());
  Go(Base+14,.5);return;
 }
 // ---- 14: the pass let run to its end before the next jump ----
 if(Sub==14)
 {
  MwRun.bLightsShown[Index]|=S47UfoClose::PassMarkedNight()==Night;
  if(S47UfoClose::CraftNow()&&Age-At<12)return;
  MwRun.PassT=-1;
  P->Pitch=0;
  Go(Base+100,.5);return;
 }
}
