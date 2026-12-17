// FIRSTHOUR-20261122: the first night on one line, played through from a new Freeform's first day (S47FirstHourTest.h).
#include "S47FirstHourTest.h"
#include "S47Tension.h"
#include "S47CountyMap.h"
#include "S47Happenings.h"
#include "S47Mission.h"
#include "S47MissionAlderete.h"
#include "S47FarmScares.h"
#include "S47FarmWorld.h"
#include "S47FarmBuildings.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47ArrayWear.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Inter.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Json.h"
#include "S47Night.h"
#include "S47Album.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Enlarger.h"
#include "S47Darkroom.h"
#include "S47Places.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "S47Radio.h"
#include "S47Drive.h"
#include "SS47FieldMap.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "S47SaroAnchors.h"

namespace S47FirstHourLocal
{
 using EHow=FS47Happenings::EFirstHow;
 const FString Saro(TEXT("saro"));
 // The log lines the test reads back (their own words, not a state the test could set): kept on the game thread, bounded.
 class FCatch:public FOutputDevice
 {
 public:
  FCriticalSection Lock;TArray<FString> Lines;
  virtual bool CanBeUsedOnAnyThread() const override{return true;}
  virtual bool CanBeUsedOnMultipleThreads() const override{return true;}
  virtual void Serialize(const TCHAR* V,ELogVerbosity::Type,const FName&) override
  {
   if(!V)return;
   static const TCHAR* const Keep[]={TEXT("FLARES moment"),TEXT("is the photograph of"),TEXT("dishes on remote"),TEXT("happenings night 1 summary"),TEXT("S47: first hour:")};
   bool bKeep=false;for(const TCHAR* K:Keep)bKeep|=FCString::Strstr(V,K)!=nullptr;
   if(!bKeep)return;
   FScopeLock L(&Lock);if(Lines.Num()<800)Lines.Add(V);
  }
  bool Has(const TCHAR* What){FScopeLock L(&Lock);for(const FString& S:Lines)if(S.Contains(What))return true;return false;}
  FString Find(const TCHAR* What){FScopeLock L(&Lock);for(const FString& S:Lines)if(S.Contains(What))return S;return FString();}
 };
 struct FAct{FString Name;double Hour=0;TFunction<bool(US47Main*,double)> Run;double Limit=30;};
 // (Review, 22 Nov.) The routes: went out to the barn after the burst at the receiver (Out), stayed at SARO (Home), out on foot in the
 // array's field from 21:48 to 22:36 (Outside: the burst waits, the mission opens the old way at 22:30), at the wheel by the farm at the
 // burst (Radio: the burst on the truck's radio, the farm's wake not doubled), the drive skipped (NoDrive), a rest from 20:00 (Rest).
 enum class ERoute:uint8{Out,Home,Outside,Radio,NoDrive,Rest};
 struct FRun
 {
  ERoute Route=ERoute::Out;
  bool bStarted=false,bDone=false,bHome=false,bDue=false,bKeepUi=false;
  int32 Stage=0,Index=0,Passed=0,Total=0,Shots=0;
  double Began=0,At=0,StepAt=0,ShotAt=0,Hold=0,HopAt=0,UneaseAt=-1;
  FString Root,PhotoId,Enlarged;
  TArray<FString> Pending,Shot,Results;TArray<FAct> Acts;
  FCatch* Catch=nullptr;
 } S;

 FS47Missions* Mis(US47Main* M){return M&&M->Freeform&&M->Freeform->Director?M->Freeform->Director->Mission():nullptr;}
 FS47Happenings* Hap(US47Main* M){return M&&M->Freeform?M->Freeform->Happenings.Get():nullptr;}
 double Hour(US47Main* M){return M->Freeform->Clock()/3600.;}
 FString Route()
 {
  switch(S.Route)
  {
  case ERoute::Home:return TEXT("stayed home");
  case ERoute::Outside:return TEXT("out on foot at the burst's hour");
  case ERoute::Radio:return TEXT("at the wheel by the farm at the burst");
  case ERoute::NoDrive:return TEXT("stayed home, the drive skipped");
  case ERoute::Rest:return TEXT("rested from 20:00");
  default:return TEXT("went out");
  }
 }
 bool GoesOut(){return S.Route==ERoute::Out||S.Route==ERoute::Radio;}
 void Photo(const FString& Name)
 {
  FString Clean;for(const TCHAR C:Name)Clean.AppendChar(FChar::IsAlnum(C)?C:TEXT('-'));
  if(S.Pending.IsEmpty())S.ShotAt=FPlatformTime::Seconds();
  S.Pending.Add(FString::Printf(TEXT("%02d-%s"),++S.Shots,*Clean));
 }
 bool Check(US47Main* M,bool bGood,const FString& What)
 {
  ++S.Total;if(bGood)++S.Passed;
  const FS47Missions* X=Mis(M);
  const FString Line=FString::Printf(TEXT("S47 First Hour %s: %s%s"),bGood?TEXT("PASS"):TEXT("FAIL"),*What,bGood?TEXT(""):*(TEXT(" [")+(X?X->Status():FString(TEXT("no mission")))+TEXT("]")));
  UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);return bGood;
 }
 const FS47Happenings::FFirstHourRec* Beat(US47Main* M,const TCHAR* Id)
 {
  const FS47Happenings* H=Hap(M);if(!H)return nullptr;
  for(const FS47Happenings::FFirstHourRec& R:H->FirstHourBeats())if(R.Id==Id)return &R;
  return nullptr;
 }
 void PutAt(US47Main* M,const FVector& Road,double Yaw=0)
 {
  AS47Walker* P=M->Player.Get();const FVector A=S47OpenLand::FromRoad(M->Web->Area(),Road.X,Road.Z);
  P->TestMove.Reset();P->FloorY=Road.Y;P->Place(A.X,A.Z,Yaw);
 }
 // the player's eye at an area point (three metres), or a road-local one
 void AimArea(US47Main* M,const FVector& T)
 {
  const AS47Walker* P=M->Player.Get();
  const FVector D=T-FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 void Aim(US47Main* M,const FVector& Road){const FVector Flat=S47OpenLand::FromRoad(M->Web->Area(),Road.X,Road.Z);AimArea(M,FVector(Flat.X,Road.Y,Flat.Z));}
 void InRoom(US47Main* M)
 {
  const FS47Area R=M->Web->Rect(TEXT("room.bounds"));
  M->Player->TestMove.Reset();M->Player->Place((R.MinX+R.MaxX)*.5,(R.MinZ+R.MaxZ)*.5,0);
 }
 double ClockAt(double HourOfGame){return HourOfGame*3600.;} // hours from midnight before day 1 (night 1 is 8 to 32)
 // The clock: hops of at most five game minutes, none inside the windows that run at their own pace: the burst and the turn (the plan's),
 // and dusk (18:25 to 19:10), where the Director's own seconds put the dusk orb and the first evening's note (EveningGap real seconds)
 bool NoHop(double H){return (H>=18.+25./60.&&H<19.+10./60.)||(H>=21.+55./60.&&H<23.5)||(H>=24.+35./60.&&H<24.+50./60.);}
 // (d176) and none while the Director has an event on: its age is real seconds, so hops ran the dusk orb's five minutes from 18:43 to
 // 22:45 of the clock, where it held the ground over the burst (slot_taken:dusk_orb). At the night's own pace it is over by about 20:00.
 // (At most seven real minutes for one event, so that one that never ends cannot stop the clock.)
 bool EventOn(US47Main* M)
 {
  const FS47FreeformDirector* D=M->Freeform->Director.Get();
  return D&&!D->ActiveEvent().IsEmpty()&&D->EventAge()<420.;
 }
 // (d177) and none while a piece of unease runs: its age is real seconds too (FS47Happenings::StepUneasy) and the first night's script
 // waits for it as for a danger, so hops ran the night log's window (00:15 to 00:36) out from under the hum's 26 s from 23:45 ("n1_log
 // not met"), where at the night's pace it is over by 23:52. (Since: UneaseAt, kept by Update each tick; seven real minutes at most.)
 bool UneaseOn(double Now){return S.UneaseAt>=0&&Now-S.UneaseAt<420.;}
 void Hop(US47Main* M,double Target,double Now)
 {
  if(Now-S.HopAt<.5)return;
  const double H=Hour(M);if(NoHop(H)||Target<=H||EventOn(M)||UneaseOn(Now))return;
  double To=FMath::Min(Target,H+5./60.);
  for(const double A:{18.+25./60.,21.+55./60.,24.+35./60.})if(H<A&&To>A)To=A;
  if(To<=H+1e-6)return;
  M->Freeform->TestAdvance((To-H)*3600.);
  if(FS47Happenings* Hp=Hap(M))Hp->TestPaced((FS47Happenings::FirstRealMinutes(To)-FS47Happenings::FirstRealMinutes(H))*60.);
  S.HopAt=Now;
 }
 void Finish(US47Main* M,const FString& Why)
 {
  if(S.bDone)return;S.bDone=true;
  S47SaroAnchors::TestOffDish(false); // ANCHOR-SARO-MORE-20261203: the night-1 turn's anchor let go again
  if(M&&M->Player)M->Player->TestMove.Reset();
  if(!Why.IsEmpty()){++S.Total;S.Results.Add(TEXT("S47 First Hour FAIL: ")+Why);UE_LOG(LogTemp,Display,TEXT("S47 First Hour FAIL: %s"),*Why);}
  // The pass rule: the heard and seen beats from noon to the night's last word, and from 08:00 to the morning's last, each stretch at most
  // four real minutes (the rest between them is a wait, not a gap).
  double Longest=0;FString From,To;int32 Counted[2]={0,0};
  if(const FS47Happenings* H=M?Hap(M):nullptr)
  {
   double Over=26.33;for(const auto& R:H->FirstHourBeats())if(R.Id==TEXT("night_over"))Over=R.Clock/3600.;
   for(int32 Part=0;Part<2;++Part)
   {
    TArray<TPair<double,FString>> In;
    for(const auto& R:H->FirstHourBeats())
    {
     const double Hr=R.Clock/3600.;if(R.How==EHow::Text)continue;
     if(Part==0?(Hr>=12.&&Hr<=Over+1e-6):(Hr>=32.&&Hr<33.))In.Add({Hr,R.Id});
    }
    FString F2,T2;const double G=FS47Happenings::FirstHourLongest(In,F2,T2);
    if(G>Longest){Longest=G;From=F2;To=T2;}
    Counted[Part]=In.Num();
   }
  }
  // (review) the measure is 0 over nothing: too few heard or seen beats is a fail of its own (the night's, the morning's)
  const int32 NightMin=S.Route==ERoute::Rest?5:12,MorningMin=2;
  const bool bGap=Longest<=4.&&Counted[0]>=NightMin&&Counted[1]>=MorningMin;
  ++S.Total;if(bGap)++S.Passed;
  S.Results.Add(FString::Printf(TEXT("S47 First Hour %s: no stretch over 4.0 real minutes without a heard or seen beat (longest %.1f, %s to %s), over %d heard or seen beats of the night (at least %d) and %d of the morning (at least %d)"),
   bGap?TEXT("PASS"):TEXT("FAIL"),Longest,*From,*To,Counted[0],NightMin,Counted[1],MorningMin));
  const bool bAll=S.Total>0&&S.Passed==S.Total;
  auto O=S47J::New();S47J::Set(O,TEXT("status"),bAll?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("passed"),S.Passed);S47J::Set(O,TEXT("total"),S.Total);S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("route"),Route());
  S47J::Set(O,TEXT("seconds"),FPlatformTime::Seconds()-S.Began);S47J::Set(O,TEXT("results"),S.Results);S47J::Set(O,TEXT("shots"),S.Shot);S47J::Set(O,TEXT("longest"),Longest);
  TArray<FString> Beats;if(const FS47Happenings* H=M?Hap(M):nullptr)for(const auto& R:H->FirstHourBeats())Beats.Add(FString::Printf(TEXT("%s %s %s"),*R.Id,*FS47FreeformCases::Clock(FMath::Fmod(R.Clock,86400.)),FS47Happenings::FirstHowWord(R.How)));
  S47J::Set(O,TEXT("beats"),Beats);
  S47J::Set(O,TEXT("limits"),TEXT("API-driven: teleports between stops, the walkie and the camera taken by their own interactions where they lie, the truck put on the county road by the farm (the drive itself is not driven: the chore's check is met where the truck stands), the frame by the field camera's own exposure, the noon slip by the first card's registration (AfterRegistered, as a discrepancy without its packet), the clock in hops with the night's pace kept (none while a Director event or a piece of unease runs: their seconds are real). Seen beats need the thing in the middle of the picture (no wall trace); heard ones are logged where the sound is played, not measured. Not a human playtest; the pictures need a look, and nothing here hears the sound."));
  if(!S.Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(S.Root/TEXT("result.json")));
  for(const FString& L:S.Results)UE_LOG(LogTemp,Display,TEXT("%s"),*L);
  UE_LOG(LogTemp,Display,TEXT("S47 First Hour: %d/%d, longest %.1f (%s→%s), %s"),S.Passed,S.Total,Longest,*From,*To,*Route());
  if(M&&M->UI)M->UI->LogTextAuditSummary(TEXT("first_hour_test"));
  if(S.Catch&&GLog){GLog->RemoveOutputDevice(S.Catch);delete S.Catch;S.Catch=nullptr;}
  FPlatformMisc::RequestExitWithStatus(false,bAll?0:1);
 }
 // The plan, in game hours: each act runs when the clock has come to it; Run returns true when done (Since: real seconds it has waited).
 void At(double H,const TCHAR* Name,TFunction<bool(US47Main*,double)> Run,double Limit=30){S.Acts.Add({Name,H,MoveTemp(Run),Limit});}
 void Do(double H,const TCHAR* Name,TFunction<void(US47Main*)> Act){At(H,Name,[Act](US47Main* M,double){Act(M);return true;},5);}
 void MapPhoto(US47Main* M,const TCHAR* Name){if(M->UI){M->UI->NotebookAt(TEXT("map"));M->Flow->OpenNotebook();}S.bKeepUi=true;Photo(Name);}
 void ShutUi(US47Main* M){S.bKeepUi=false;if(M->UI&&M->UI->Modal())M->UI->Close(true);}

 // (review) the walkie where it lies, by its own interaction (the hall dresser or the desk), not handed over
 void TakeWalkie(US47Main* M)
 {
  if(!M->FieldRadio||M->FieldRadio->Owned())return;
  const FVector At=M->FieldRadio->RootAt();
  if(!At.IsZero()){M->Player->TestMove.Reset();M->Player->Place(At.X+.9,At.Z,0);}
  M->Inter->UseId(TEXT("saroFieldRadio"));
 }
 // On foot in the array's field: outdoors at SARO, not in its building (the burst waits there; the mission opens the old way at 22:30)
 void InField(US47Main* M)
 {
  M->Player->TestMove.Reset();
  if(M->Web->DishCount()>0)M->Player->Place(M->Web->DishX(0)+8.,M->Web->DishZ(0)+8.,0);
 }
 const FS47Happenings::FFirstHourRec* BeatAfter(US47Main* M,const TCHAR* Id,double Clock)
 {
  const FS47Happenings* H=Hap(M);if(!H)return nullptr;
  for(const FS47Happenings::FFirstHourRec& R:H->FirstHourBeats())if(R.Id==Id&&R.Clock>Clock)return &R;
  return nullptr;
 }
 void Plan()
 {
  Do(10.5,TEXT("self-tests"),[](US47Main* M)
  {
   TArray<FString> Lines;const bool bDay=FS47Happenings::FirstDaySelfTest(Lines);
   for(const FString& L:Lines)UE_LOG(LogTemp,Display,TEXT("%s"),*L);
   Check(M,bDay,TEXT("FirstDaySelfTest (with the first hour's pure rules) passes"));
   Check(M,FS47Happenings::FirstHourOn()&&FS47Happenings::Night1On(),TEXT("s47.loop.FirstHour and s47.loop.Night1 are on"));
  });
  // (review) the walkie taken where it lies, as a player takes it, not handed over by the test
  Do(10.51,TEXT("the walkie where it lies"),[](US47Main* M){TakeWalkie(M);});
  Do(10.52,TEXT("walkie in hand"),[](US47Main* M)
  {
   const bool bHave=M->FieldRadio&&M->FieldRadio->Owned();
   Check(M,bHave,FString::Printf(TEXT("the walkie taken %s by its own interaction"),M->FieldRadio?M->FieldRadio->Where():TEXT("(no set)")));
   if(!bHave&&M->FieldRadio)M->FieldRadio->Take(); // (so that the rest of the run still means something)
   InRoom(M);
  });
  // ---- the day, every route
  // (the first card's registration gives it. d176: as routine work it gave nothing, FS47Places::Gives: routine only through a mended branch,
  // and at noon none is, the west branch is 14:25's. The day's first pulsar card is a discrepancy (FirstPulseDue): registered as one,
  // without its packet, the slip goes straight to the printer.)
  Do(12.+28./60.,TEXT("noon slip"),[](US47Main* M){InRoom(M);if(M->Freeform->Places)M->Freeform->Places->AfterRegistered(true);});
  At(12.+29./60.,TEXT("noon slip checks"),[](US47Main* M,double)
  {
   if(!Beat(M,TEXT("noon_slip")))return false;
   const FS47MapView V=M->Flow->MapView();bool bWedge=false;
   for(const FS47MapSector& Sec:V.Sectors)bWedge|=!Sec.bFrom&&Sec.Label.StartsWith(TEXT("Day 1 slip"));
   Check(M,bWedge,TEXT("the noon slip's bearing is a wedge on the field map toward the night's line"));
   MapPhoto(M,TEXT("map-noon-wedge"));return true;
  },10);
  Do(12.5,TEXT("map shut"),[](US47Main* M){ShutUi(M);});
  At(16.+2./60.,TEXT("camera lesson"),[](US47Main* M,double){return M->Freeform->HasFinding(TEXT("night1-camera"));},120);
  Do(16.+3./60.,TEXT("camera from the lab"),[](US47Main* M){if(!M->FieldCamera->bHave){M->Player->Place(17.25,-1.9,0);M->Inter->UseId(TEXT("fieldCamera"));}});
  Do(16.+5./60.,TEXT("a daylight frame"),[](US47Main* M)
  {
   Check(M,M->FieldCamera->bHave,TEXT("the field camera taken from the photo lab, where it lives"));
   InRoom(M);M->FieldCamera->Raise(true);M->FieldCamera->Sync();M->Night->Album->Expose();M->FieldCamera->Raise(false);if(M->UI)M->UI->Viewfinder(false);
  });
  At(16.+6./60.,TEXT("the camera's chore held"),[](US47Main* M,double)
  {
   if(!M->Freeform->HasFinding(TEXT("night1-camera-done")))return false;
   Check(M,Hap(M)->FirstHourHeld()>=1,TEXT("the camera's chore done: its pay held for the morning's slip (with a toast that says so)"));
   return true;
  },20);
  At(17.+36./60.,TEXT("drive lesson"),[](US47Main* M,double){return M->Freeform->HasFinding(TEXT("night1-drive"));},120);
  if(S.Route!=ERoute::NoDrive)
  {
   Do(17.+37./60.,TEXT("board by the farm"),[](US47Main* M){S47FirstHourTest::BoardByFarm(M);});
   At(17.+38./60.,TEXT("driving by the farm"),[](US47Main* M,double){return M->World->bDriving;},15);
   At(17.+39./60.,TEXT("the drive's chore"),[](US47Main* M,double)
   {
    if(!M->Freeform->HasFinding(TEXT("night1-drive-done")))return false;
    Check(M,Mis(M)&&Mis(M)->NearFarm(150.),TEXT("the drive's chore is done by the Alderete place, within 150 m of its yard"));
    Photo(TEXT("farm-by-daylight"));return true;
   },15);
   Do(17.+42./60.,TEXT("out of the truck"),[](US47Main* M){M->World->GetOutHere();});
   At(17.+43./60.,TEXT("on foot"),[](US47Main* M,double){if(M->World->bDriving)return false;InRoom(M);return true;},12);
  }
  else Do(17.+42./60.,TEXT("the drive left undone"),[](US47Main* M){Check(M,!M->Freeform->HasFinding(TEXT("night1-drive-done")),TEXT("the drive not made: its chore is not done"));});
  if(S.Route==ERoute::Rest)
  {
   // ---- try to rest before the turn, then see the turn and take the morning rest
   Do(20.,TEXT("rest from 20:00"),[](US47Main* M)
   {
    InRoom(M);
    const double Before=M->Freeform->Clock();
    const bool bRested=M->Freeform->Rest();
    if(S47Tension::NightSpineOn())
     Check(M,!bRested&&M->Freeform->Clock()==Before&&M->Freeform->FeedbackText().Contains(TEXT("Not yet")),
      TEXT("off watch before the first turn is refused and the clock does not advance"));
    else Check(M,bRested,TEXT("the legacy rest route can sleep through night 1"));
   });
  }
  else
  {
   // ---- the evening: at the receiver, out in the field, or at the wheel by the farm
   Do(21.8,TEXT("at the burst's hour"),[](US47Main* M)
   {
    if(S.Route==ERoute::Outside)InField(M);
    else if(S.Route==ERoute::Radio)S47FirstHourTest::BoardByFarm(M);
    else{InRoom(M);if(M->Story)AimArea(M,M->Story->RackAt());}
    M->Freeform->Director->TestHush(true);
   });
   if(S.Route==ERoute::Outside)
   {
    At(22.+31./60.,TEXT("out on foot at 22:30"),[](US47Main* M,double Since)
    {
     const FS47Missions* X=Mis(M);
     if(!(X&&!X->State().Phase.IsEmpty())&&Since<30)return false;
     Check(M,!Beat(M,TEXT("burst"))&&!FS47FieldRadio::InSaroBuilding(M),TEXT("out on foot in the array's field the burst waits for the receiver or the truck"));
     Check(M,X&&!X->State().Phase.IsEmpty()&&X->State().Phase!=TEXT("farm"),FString::Printf(TEXT("from 22:30 the mission opens the old way for a player who is out (phase %s), not a night with nothing until 01:30"),X?*X->State().Phase:TEXT("-")));
     Check(M,Beat(M,TEXT("mission_opens"))!=nullptr,TEXT("its opening is a beat of the night (the log, Dale's line on the walkie)"));
     InRoom(M);if(M->Story)AimArea(M,M->Story->RackAt());return true;
    },60);
    At(22.+36./60.,TEXT("the burst once in"),[](US47Main* M,double)
    {
     if(!Beat(M,TEXT("burst")))return false;
     Check(M,!Hap(M)->FirstHourSite(),TEXT("in the building the burst still comes; with the mission open the old way it points at its own place, not at the barn"));
     return true;
    },300);
   }
   else
   {
    At(21.97,TEXT("the burst"),[](US47Main* M,double)
    {
     const auto* B=Beat(M,TEXT("burst"));if(!B)return false;
     const FS47Missions* X=Mis(M);FS47Happenings* H=Hap(M);
     Check(M,H&&H->FirstHourSite()&&X&&X->State().Phase==TEXT("farm"),S.Route==ERoute::Radio?TEXT("the burst on the truck's radio: its place is the Alderete barn and the mission opens there, in its farm phase"):TEXT("the burst at the receiver: its place is the Alderete barn and the mission opens there, in its farm phase"));
     if(S.Route==ERoute::Radio)Check(M,M->CarRadio.IsValid()&&M->CarRadio->bOn&&M->Freeform->FindingText(TEXT("array_burst_d1")).Contains(TEXT("truck's radio")),TEXT("at the wheel the set wakes for the burst and the record says so"));
     const FS47MapView V=M->Flow->MapView();
     const TArray<S47FieldMap::FSlipCircle> Rings=S47FieldMap::SlipCircles(V);
     int32 Fix=0,Burst=0;int32 FixAt=INDEX_NONE;
     for(int32 I=0;I<Rings.Num();++I){if(S47FieldMap::IsBurstCircle(Rings[I]))++Burst;if(Rings[I].Label.StartsWith(TEXT("Fix, "))&&!Rings[I].bChecked){++Fix;FixAt=I;}}
     Check(M,Fix==1&&Burst==0&&S47FieldMap::FramedCircle(Rings)==FixAt,FString::Printf(TEXT("the map: one Fix ring at the farm (%d), no Night 1 array circle (%d), and the map opens on the ring"),Fix,Burst));
     const FS47ArrayWear& Wear=M->Freeform->Field->ArrayWear();const int32 Mended=Wear.bActive?Wear.Restored.Num():0;
     bool bB1=false,bNoon=false;for(const FS47MapSector& Sec:V.Sectors){bB1|=Sec.Label==TEXT("B1")&&FMath::IsNearlyEqual(Sec.Spread,FS47Happenings::FirstHourSpread(Mended),.01);bNoon|=Sec.Label.StartsWith(TEXT("Day 1 slip"));}
     Check(M,bB1&&bNoon,FString::Printf(TEXT("the B1 wedge (%.0f degrees, %d branches mended) beside the noon wedge"),FS47Happenings::FirstHourSpread(Mended),Mended));
     const TArray<TPair<FString,bool>> Rows=M->Freeform->Director->MissionRows();
     Check(M,Rows.ContainsByPredicate([](const TPair<FString,bool>& R){return R.Key==FS47Missions::FirstHourRow();}),TEXT("NOW: tonight's fix is the red circle on the field map, no name"));
     Photo(S.Route==ERoute::Radio?TEXT("burst-on-the-radio"):TEXT("receiver"));return true;
    },240);
    if(S.Route==ERoute::Radio)
    {
     // by the farm at the burst: the barn answers the burst's own pulses; the farm's wake does not set the radio off a second time
     At(21.971,TEXT("the barn answers the burst"),[](US47Main* M,double Since)
     {
      const auto* B=Beat(M,TEXT("burst"));
      if(!B||(!Beat(M,TEXT("barn_answer"))&&Since<12))return false;
      Check(M,Beat(M,TEXT("barn_answer"))!=nullptr,TEXT("by the farm at the burst the barn answers in threes"));
      Check(M,!BeatAfter(M,TEXT("truck_radio"),B->Clock-1.),TEXT("the farm's wake does not set the truck's radio off again over the burst's pulses"));
      return true;
     },20);
    }
    At(21.98,TEXT("the ring"),[](US47Main* M,double){MapPhoto(M,TEXT("map-fix-ring"));return true;},5);
    At(21.99,TEXT("ring shut"),[](US47Main* M,double){ShutUi(M);return true;},5);
   }
  }
  if(GoesOut())
  {
   // ---- went out: the truck by the farm, the radio and the barn's answer, the fence, the frame, the report, the lab
   if(S.Route==ERoute::Out)
   {
    At(21.995,TEXT("board after the burst"),[](US47Main* M,double){S47FirstHourTest::BoardByFarm(M);return true;},5);
    At(21.996,TEXT("the truck's radio"),[](US47Main* M,double)
    {
     if(!Beat(M,TEXT("truck_radio")))return false;
     Check(M,M->CarRadio.IsValid()&&M->CarRadio->bOn,TEXT("by the farm the truck's radio switches itself on (its dial lit) with the same three pulses"));
     Photo(TEXT("radio-dial"));return true;
    },30);
    At(21.997,TEXT("the barn answers"),[](US47Main* M,double Since)
    {
     if(!Beat(M,TEXT("barn_answer"))||(!S.Catch->Has(TEXT("FLARES moment (kind 3"))&&Since<6))return false;
     Check(M,S.Catch->Has(TEXT("FLARES moment (kind 3")),TEXT("the barn answers in threes: the night's one FLARES hit (kind 3)")+(S.Catch->Has(TEXT("FLARES moment (kind 3"))?FString():TEXT(" [no FLARES line]")));
     return true;
    },20);
   }
   At(21.998,TEXT("out by the farm"),[](US47Main* M,double){M->World->GetOutHere();return true;},5);
   At(21.999,TEXT("to the fence"),[](US47Main* M,double)
   {
    if(M->World->bDriving)return false;
    const FS47Missions* X=Mis(M);
    PutAt(M,X?X->VantageRoad(0):FS47Missions::Vantage(0));
    Aim(M,X?X->LightRoad(0,1):FS47Missions::Light(0,1));
    return true;
   },15);
   At(22.,TEXT("the barn's series"),[](US47Main* M,double)
   {
    const FS47Missions* X=Mis(M);if(!X||X->State().Active!=TEXT("barn")||X->Series()<1||X->LightShow()<.9)return false;
    Check(M,Hap(M)->FirstHourFigureShown(),TEXT("watched from the pasture fence, something small stands in the hay door"));
    // the frame at the light's height, then the viewfinder still up for the picture
    M->FieldCamera->Raise(true);M->FieldCamera->Sync();S.PhotoId=M->Night->Album->Expose().Id;Photo(TEXT("barn-in-the-viewfinder"));return true;
   },60);
   At(22.,TEXT("the frame"),[](US47Main* M,double)
   {
    M->FieldCamera->Raise(false);if(M->UI)M->UI->Viewfinder(false);
    const FS47AlbumShot* Kept=M->Night->Album->Shots().FindByPredicate([](const FS47AlbumShot& X){return X.Id==S.PhotoId;});
    double Size=-1;
    if(Kept)for(const auto& T:Kept->Targets)if(T.Key.StartsWith(FS47FreeformDirector::SmallPrefix)&&T.Key.EndsWith(FS47Happenings::FirstHourBarnTail))
    {FString Rest=T.Key.Mid(FCString::Strlen(FS47FreeformDirector::SmallPrefix));int32 C=INDEX_NONE;if(Rest.FindChar(':',C))Size=FCString::Atoi(*Rest.Left(C))/10000.;}
    Check(M,Size>=FS47FreeformDirector::SmallSubject&&Size<.025,FString::Printf(TEXT("the fence frame %s keeps the small target strange.visor.n1.barn (size %.3f)"),*S.PhotoId,Size));
    Check(M,Beat(M,TEXT("barn_series"))&&Beat(M,TEXT("barn_series"))->How==EHow::Seen,TEXT("the barn's series is a seen beat: in the picture from the fence"));
    return true;
   },5);
   At(22.,TEXT("the series ends"),[](US47Main* M,double){const FS47Missions* X=Mis(M);return X&&X->State().Active.IsEmpty();},60);
   At(22.,TEXT("the report"),[](US47Main* M,double Since)
   {
    if(Since<.1){InRoom(M);return false;}
    if(!Beat(M,TEXT("report")))return false;
    Check(M,M->Freeform->HasFinding(TEXT("alderete-report"))||M->Freeform->HasFinding(TEXT("alderete-report-provisional")),TEXT("back in the SARO room the field report is filed"));
    return true;
   },20);
   At(22.,TEXT("the lab"),[](US47Main* M,double)
   {
    M->Player->Place(17.25,-1.9,0);
    for(int32 St=0;St<3;++St)M->Night->Album->AdvanceLabPhoto(S.PhotoId,St);
    const FString OnPrint=M->Freeform->Enlarger?M->Freeform->Enlarger->Developed(S.PhotoId):FString();
    Check(M,OnPrint.IsEmpty(),TEXT("the developing passes the hay door's figure by (Developed says nothing)")+(OnPrint.IsEmpty()?FString():TEXT(": ")+OnPrint));
    Hap(M)->FirstHourPrintCollected(S.PhotoId);
    Check(M,Beat(M,TEXT("lab_print"))!=nullptr,TEXT("at the wet bench: «Something small in the hay door.»"));
    if(M->Web)M->Web->SetDoorOpen(TEXT("lab"),false,true);
    if(M->Freeform->Darkroom)M->Freeform->Darkroom->SetSafelight(true,true);
    // the part of the frame whose middle is nearest the figure, at twice
    const FS47AlbumShot* Kept=M->Night->Album->Shots().FindByPredicate([](const FS47AlbumShot& X){return X.Id==S.PhotoId;});
    FVector2D At(.5,.5);if(Kept)for(const auto& T:Kept->Targets)if(T.Key.StartsWith(FS47FreeformDirector::SmallPrefix)&&T.Key.EndsWith(FS47Happenings::FirstHourBarnTail))At=T.Value;
    int32 Part=4;double Best=1e9;for(int32 P=0;P<9;++P){const double D=FVector2D::Distance(FS47Enlarger::PartCentre(P),At);if(D<Best){Best=D;Part=P;}}
    S.Enlarged=M->Freeform->Enlarger?M->Freeform->Enlarger->DevMake(S.PhotoId,Part,2):FString();
    return true;
   },10);
   At(22.,TEXT("the enlargement"),[](US47Main* M,double Since)
   {
    const bool bLine=S.Catch->Has(TEXT("is the photograph of strange.visor.n1.barn"));
    if(!bLine&&Since<4)return false;
    Check(M,!S.Enlarged.IsEmpty()&&bLine,FString::Printf(TEXT("the enlarger at 2x: %s is the photograph of strange.visor.n1.barn"),*S.Enlarged));
    if(M->Freeform->Enlarger)M->Freeform->Enlarger->Open(S.Enlarged.IsEmpty()?S.PhotoId:S.Enlarged);
    S.bKeepUi=true;Photo(TEXT("enlarger"));return true;
   },10);
   At(22.,TEXT("back in the room"),[](US47Main* M,double){ShutUi(M);InRoom(M);return true;},5);
  }
  if(S.Route!=ERoute::Rest||S47Tension::NightSpineOn())
  {
   // ---- 00:41, from the control room, its window toward the dishes
   Do(24.+36./60.,TEXT("the control room at night"),[](US47Main* M){InRoom(M);if(M->Web->DishCount()>0)AimArea(M,FVector(M->Web->DishX(0),9.,M->Web->DishZ(0)));});
   At(24.+41./60.,TEXT("the turn"),[](US47Main* M,double){return S.Catch->Has(TEXT("dishes on remote turn to"))&&Beat(M,TEXT("array_turn"))!=nullptr;},120);
   At(24.+41./60.,TEXT("the turn checks"),[](US47Main* M,double Since)
   {
    if(Since<2.)return false;
    const int32 Clacks=Hap(M)->FirstHourClacks();
    Check(M,Hap(M)->FirstHourBeaconsHeld()&&Clacks>=1&&Clacks<=9,FString::Printf(TEXT("at 00:41 the dishes turn: the rack's relays heard (%d), the red lamps blinking as one"),Clacks));
    Photo(TEXT("control-room-window-0042"));return true;
   },10);
   At(24.+41./60.,TEXT("the lamps seen"),[](US47Main* M,double Since)
   {
    const auto* B=Beat(M,TEXT("array_beacons"));
    if(!B&&Since<12)return false;
    Check(M,B&&B->How==EHow::Seen,TEXT("the lamps blinking as one are a seen beat: in the picture from the control room"));
    return true;
   },15);
  }
  if(S.Route==ERoute::Rest&&S47Tension::NightSpineOn())
   Do(26.,TEXT("rest after the turn"),[](US47Main* M)
   {
    const bool bKept=M->Freeform->HasFinding(FS47Happenings::FirstTurnKey);
    const bool bRested=M->Freeform->Rest();
    Check(M,bKept&&bRested,TEXT("off watch succeeds after the first turn and keeps the array's record"));
   });
  // ---- the morning
  Do(31.95,TEXT("at SARO for the morning"),[](US47Main* M){InRoom(M);});
  At(32.,TEXT("the slip"),[](US47Main* M,double)
  {
   if(!Beat(M,TEXT("morning_slip")))return false;
   const FString& Slip=M->Freeform->LastSlip;
   const bool bCamera=Slip.Contains(TEXT("the camera and the photo lab")),bDrive=Slip.Contains(TEXT("the truck and the land in daylight"));
   const bool bChores=bCamera&&(S.Route==ERoute::NoDrive?!bDrive:bDrive);
   Check(M,bChores&&Slip.Contains(TEXT("FIRST NIGHT")),FString::Printf(TEXT("at 08:00 the pay slip FIRST NIGHT lists the chores done%s: "),S.Route==ERoute::NoDrive?TEXT(" (not the drive, never made)"):TEXT(""))+Slip.Replace(TEXT("\n"),TEXT(" / ")).Left(240));
   Check(M,Hap(M)->FirstHourHeld()==0&&(Hap(M)->FirstHourMorningSteps()&FS47Happenings::FhMorningSlip),TEXT("nothing held after the slip, and the slip's step kept for a Continue"));
   Photo(TEXT("slip"));return true;
  },60);
  At(32.,TEXT("the telex and the case"),[](US47Main* M,double)
  {
   if(!Beat(M,TEXT("telex"))||!Beat(M,TEXT("case_open")))return false;
   Check(M,M->Freeform->OnTelex(TEXT("telex-firsthour-1"))||M->Freeform->InTelexTray(TEXT("telex-firsthour-1")),TEXT("Ward's receipt is on the telex (telex-firsthour-1)"));
   Check(M,M->Freeform->CaseStep(0).Step==FS47FreeformSession::ECaseStep::ChooseTest,TEXT("THE REPEATED INTERVAL is open, its first test to choose"));
   Check(M,M->Freeform->HasFinding(TEXT("firsthour-morning"))&&Hap(M)->FirstHourMorningSteps()==(FS47Happenings::FhMorningSlip|FS47Happenings::FhMorningTelex|FS47Happenings::FhMorningCase),TEXT("the morning's record kept once the case is open, each of its steps done"));
   const TArray<FS47Task> Tasks=M->Freeform->Tasks();int32 Case=0;
   for(const FS47Task& T:Tasks)Case+=T.Text.StartsWith(TEXT("CASE / THE REPEATED INTERVAL: "))?1:0;
   // (the mission's own row: the farm's on the stay-home route; a full report filed on the night itself leaves the mission done, no row;
   // a rest from 20:00 never opened it)
   const int32 Mission=M->Freeform->Director->MissionRows().Num();const bool bFiled=Mis(M)&&Mis(M)->State().Phase==TEXT("done");
   Check(M,Case==2&&(Mission>=1||(GoesOut()&&bFiled)||S.Route==ERoute::Rest),FString::Printf(TEXT("NOW has the case's two tests and the mission's own row (%d + %d%s)"),Case,Mission,bFiled?TEXT(", the mission filed in full"):TEXT("")));
   if(const FS47Obj O=M->Web->Obj(TEXT("room.objs.telex"));O.IsValid())AimArea(M,O.WorldPosition());
   Photo(TEXT("telex"));return true;
  },60);
  At(32.,TEXT("NOW"),[](US47Main* M,double){if(M->UI){M->UI->NotebookAt(TEXT("tasks"));M->Flow->OpenNotebook();}S.bKeepUi=true;Photo(TEXT("now"));return true;},5);
  At(32.,TEXT("the night's summary"),[](US47Main* M,double Since)
  {
   ShutUi(M);
   const FString Sum=S.Catch->Find(TEXT("happenings night 1 summary"));
   if(Sum.IsEmpty()&&Since<5)return false;
   int32 Ref=-1;{const int32 At=Sum.Find(TEXT(" refusals"));if(At!=INDEX_NONE){int32 B=At;while(B>0&&FChar::IsDigit(Sum[B-1]))--B;Ref=FCString::Atoi(*Sum.Mid(B,At-B));}}
   Check(M,Ref>=0&&Ref<=1,FString::Printf(TEXT("the night 1 summary has at most one refusal (%d): %s"),Ref,*Sum.Right(160)));
   // each beat of the route at its window (the out-on-foot route and the rest are the fallbacks: their own checks above)
   if(S.Route==ERoute::Outside||S.Route==ERoute::Rest)return true;
   for(const FS47Happenings::FFirstHourWant& W:FS47Happenings::FirstHourWants())
   {
    if(!(W.Routes&(GoesOut()?1:2)))continue;
    // (at the wheel by the farm at the burst the barn answers the burst's own pulses: no second wake of the set)
    if(S.Route==ERoute::Radio&&(FCString::Strcmp(W.Id,TEXT("truck_radio"))==0||FCString::Strcmp(W.Id,TEXT("radio_dial"))==0))continue;
    const auto* B=Beat(M,W.Id);const double H=B?B->Clock/3600.:-1;
    Check(M,B&&H>=W.From-1e-6&&H<=W.Until+1e-6,FString::Printf(TEXT("beat %s %s"),W.Id,B?*FString::Printf(TEXT("at %s %s (window %s to %s)"),*FS47FreeformCases::Clock(FMath::Fmod(B->Clock,86400.)),FS47Happenings::FirstHowWord(B->How),*FS47FreeformCases::Clock(FMath::Fmod(W.From*3600.,86400.)),*FS47FreeformCases::Clock(FMath::Fmod(W.Until*3600.,86400.))):TEXT("never")));
   }
   return true;
  },10);
 }
}

namespace S47FirstHourLocal
{
 static FVector FarmParkSpot(US47Main* M)
 {
  if(M&&M->Web&&S47CountyMap::IsCountyE(M->Web->GetWorld()))
  {
   FVector2D FarmAt(98,212);
   if(const FS47Missions* X=Mis(M))X->BarnRoad(FarmAt);
   FVector P=S47OpenLand::FromRoad(TEXT("saro"),FarmAt.X-24.,FarmAt.Y);
   if(UWorld* W=M->Web->GetWorld())
   {
    FHitResult Hit;const FVector Start=S47Three::ToUE(FVector(P.X,500.,P.Z)),End=S47Three::ToUE(FVector(P.X,-500.,P.Z));
    if(W->LineTraceSingleByChannel(Hit,Start,End,ECC_WorldStatic))P.Y=Hit.ImpactPoint.Z/100.;
   }
   return P;
  }
  return S47FarmWorld::RoadToArea(TEXT("saro"),FVector(1.8,S47RoadTerrain::SurfaceY(1.8,230),230));
 }
}
bool S47FirstHourTest::ParkByFarm(US47Main* M)
{
 if(!M||!M->World||!M->Web||M->Web->Area()!=S47FirstHourLocal::Saro)return false;
 const FVector P=S47FirstHourLocal::FarmParkSpot(M);
 auto T=S47J::New();S47J::Set(T,TEXT("at"),TEXT("saro"));S47J::Set(T,TEXT("x"),P.X);S47J::Set(T,TEXT("y"),P.Y);S47J::Set(T,TEXT("z"),P.Z);S47J::Set(T,TEXT("h"),0.);S47J::Set(T,TEXT("p"),0.);S47J::Set(T,TEXT("r"),0.);
 M->World->PlaceTruck(TEXT("saro"),T);
 return true;
}
bool S47FirstHourTest::BoardByFarm(US47Main* M)
{
 if(!M||!M->World||!M->Player||!ParkByFarm(M))return false;
 const FVector P=S47FirstHourLocal::FarmParkSpot(M);
 M->Player->TestMove.Reset();M->Player->FloorY=P.Y;M->Player->Place(P.X-2.,P.Z,0);
 M->World->Roam(TEXT("saro"));
 return true;
}

namespace S47FirstHourTest
{
 void Update(AS47Web* Web)
 {
  using namespace S47FirstHourLocal;
  FString Arg;
  const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("S47FirstHourTest"))||FParse::Value(FCommandLine::Get(),TEXT("S47FirstHourTest="),Arg);
  if(!bOn||S.bDone)return;
  US47Main* M=Web?US47Main::Get(Web):nullptr;if(!M)return;
  const double Now=FPlatformTime::Seconds();
  if(S.bStarted&&Now-S.Began>1800){Finish(M,TEXT("time limit 1800 s"));return;}
  if(!M->Flow||!M->World||!M->Player||!M->Inter||!M->Web||M->Flow->bStarting||S47Startup::Blocking())return;
  if(!S.bStarted)
  {
   FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   S.bStarted=true;S.Began=Now;
   // (review) -S47FirstHourTest=home, outside, radio, nodrive or rest; nothing or anything else: went out
   S.Route=Arg.Equals(TEXT("home"),ESearchCase::IgnoreCase)?ERoute::Home:Arg.Equals(TEXT("outside"),ESearchCase::IgnoreCase)?ERoute::Outside:Arg.Equals(TEXT("radio"),ESearchCase::IgnoreCase)?ERoute::Radio
    :Arg.Equals(TEXT("nodrive"),ESearchCase::IgnoreCase)?ERoute::NoDrive:Arg.Equals(TEXT("rest"),ESearchCase::IgnoreCase)?ERoute::Rest:ERoute::Out;
   S.bHome=!GoesOut();
   S.Root=FPaths::ProjectSavedDir()/TEXT("FirstHourTest")/(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+(Arg.IsEmpty()?FString(TEXT("out")):Arg.ToLower()));IFileManager::Get().MakeDirectory(*S.Root,true);
   if(!User.StartsWith(TEXT("/tmp/"))||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Flow->bDevRun||M->Flow->CaseId!=0)
   {Finish(M,TEXT("needs -S47Freeform, a developer run of case 0 and a UserDir under /tmp"));return;}
   if(!(Mis(M)?Mis(M)->IsFarmReady():FS47Missions::FarmReady())){Finish(M,TEXT("the farm's buildings are not in (Caliche_E / S47FarmBuildings): the mission lies dormant"));return;}
   for(const TCHAR* Cv:{TEXT("s47.loop.Night1"),TEXT("s47.loop.FirstHour")})if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Cv))V->Set(1,ECVF_SetByCode);
   S47SaroAnchors::TestOffDish(true); // ANCHOR-SARO-MORE-20261203: the 00:41 turn as this test was written for (only the array's moves held off; Finish lets go)
   S.Catch=new FCatch();if(GLog)GLog->AddOutputDevice(S.Catch);
   S.Stage=0;S.At=Now;return;
  }
  if(M->World->bBusy&&S.Stage<2)return;
  if(!S.Pending.IsEmpty())
  {
   if(M->Player)M->Player->TestMove.Reset();
   if(Now-S.ShotAt<.4)return;
   FScreenshotRequest::RequestScreenshot(S.Root/(S.Pending[0]+TEXT(".png")),true,false);S.Shot.Add(S.Pending[0]);S.Pending.RemoveAt(0);S.ShotAt=Now;S.Hold=Now+.3;return;
  }
  if(Now<S.Hold)return;
  if(S.Stage==0)
  {
   if(!S47CountyMap::IsCountyE(M->Web->GetWorld())&&!S47FarmWorld::Ready(M)){if(Now-S.At>30)Finish(M,TEXT("the farm did not come ready"));return;}
   if(M->UI)M->UI->Close(true);
   // A new game's first day at 10:30, at SARO, the first shift over, no mission yet: the first hour from its first beat.
   auto Save=M->Flow->GameState();
   if(auto F=S47J::Obj(Save,TEXT("freeform")))
   {
    S47J::Set(F,TEXT("tutorial"),0);S47J::Set(F,TEXT("clock"),ClockAt(10.5));
    if(auto D=S47J::Obj(F,TEXT("director")))D->RemoveField(TEXT("missions"));
   }
   S47J::Set(Save,TEXT("area"),Saro);
   FFileHelper::SaveStringToFile(S47J::Write(Save,true),*(S.Root/TEXT("fixture-day1-1030.json")));
   US47Flow::FStart Start;Start.bDev=true;Start.State=Save;M->Flow->StartGame(Start);S.Stage=1;S.At=Now;return;
  }
  if(S.Stage==1)
  {
   if(M->Mode!=US47Main::EMode::Play||Now-S.At<2)return;
   if(M->UI)M->UI->Close(true);
   if(!M->Freeform||!M->Freeform->Director||!Mis(M)||!Hap(M)){Finish(M,TEXT("no Freeform Director, mission or happenings"));return;}
   if(M->World->Area!=Saro||M->World->bDriving){Finish(M,TEXT("the fixture does not stand on foot at SARO"));return;}
   M->Freeform->TestLiveRules();M->Freeform->TestEndFirstShift();
   ParkByFarm(M);InRoom(M); // (review: the walkie is not handed over here; the plan takes it where it lies)
   UE_LOG(LogTemp,Display,TEXT("S47 First Hour: start, %s, day %d %.2f h"),*Route(),M->Freeform->Day(),Hour(M));
   Plan();S.Stage=2;S.Index=0;S.StepAt=Now;S.bDue=false;return;
  }
  if(M->Mode!=US47Main::EMode::Play)return;
  if(!S.bKeepUi&&M->UI&&M->UI->Modal())M->UI->Close(true);
  if(FS47Missions* X=Mis(M))if(FS47FarmScares* Fs=X->Farm())Fs->TestHold(true); // (the farm's own scenes are not this test's)
  if(const FS47Happenings* Hp=Hap(M))S.UneaseAt=Hp->UneaseLive()?(S.UneaseAt<0?Now:S.UneaseAt):-1.; // (d177: Hop waits for it)
  if(S.Index>=S.Acts.Num()){Finish(M,FString());return;}
  const FAct& A=S.Acts[S.Index];
  if(Hour(M)+1e-6<A.Hour){S.bDue=false;Hop(M,A.Hour,Now);return;}
  if(!S.bDue){S.bDue=true;S.StepAt=Now;}
  const double Since=Now-S.StepAt;
  if(A.Run(M,Since)){UE_LOG(LogTemp,Display,TEXT("S47 First Hour: %s done at %s (%.1f s)"),*A.Name,*FS47FreeformCases::Clock(FMath::Fmod(M->Freeform->Clock(),86400.)),Since);++S.Index;S.bDue=false;return;}
  if(Since>A.Limit){Check(M,false,FString::Printf(TEXT("the step '%s' did not reach its mark in %.0f s"),*A.Name,A.Limit));++S.Index;S.bDue=false;}
 }
}
