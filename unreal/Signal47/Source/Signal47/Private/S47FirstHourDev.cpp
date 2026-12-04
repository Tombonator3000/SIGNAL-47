// FIRSTHOUR-20261122: F10's "First hour (M1)" group (s47.loop.FirstHour, S47FirstDay.cpp): a jump to each beat of night 1 on one line.
// Each line sets the clock and the place, and says what to watch for; the beats themselves are the game's own (nothing forced past the
// burst, which F10 starts as the night would at that hour). A new game's first night only; nothing here is saved by itself.
#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47FirstHourTest.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Happenings.h"
#include "S47MissionAlderete.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Story.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

void FS47DevFreeform::AddFirstHour(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("First hour (M1)");
 // the control room, by the receiver; the first night only (night 1 runs from 08:00 on day 1 to 08:00 on day 2)
 const auto Room=[](double From,double To){FStage S;S.From=From;S.To=To;S.Area=TEXT("saro");S.Where=[]{return FVector2D(0,-1.2);};S.Yaw=UE_DOUBLE_PI;return S;};
 const auto FirstNight=[this](bool bMorning)->bool
 {
  auto* F=Session();
  if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return false;}
  if(!FS47Happenings::FirstHourOn()){Tell(false,TEXT("s47.loop.FirstHour is 0 (or s47.loop.Night1): night 1 is as before"));return false;}
  if(F->Day()>(bMorning?2:1)){Tell(false,TEXT("a new game's first night only: start a new Freeform"));return false;}
  return true;
 };
 const auto Mission=[this]()->FS47Missions*{auto* F=Session();return F&&F->Director?F->Director->Mission():nullptr;};
 E.AddFreeform(G,TEXT("Where the first hour stands"),TEXT("the beats so far, the burst's site, the mission's phase"),[this,Mission]
 {
  auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  FString Beats;for(const auto& R:F->Happenings->FirstHourBeats())Beats+=FString::Printf(TEXT("%s%s %s"),Beats.IsEmpty()?TEXT(""):TEXT(", "),*R.Id,FS47Happenings::FirstHowWord(R.How));
  const FS47Missions* X=Mission();
  Tell(true,FString::Printf(TEXT("First hour %s. Burst at the barn: %s. Mission: %s. Beats: %s"),FS47Happenings::FirstHourOn()?TEXT("on"):TEXT("off"),F->Happenings->FirstHourSite()?TEXT("yes"):TEXT("no"),X?*X->State().Phase:TEXT("-"),Beats.IsEmpty()?TEXT("none yet"):*Beats),12);
 });
 E.AddFreeform(G,TEXT("12:28 the noon slip toward the night's line"),TEXT("the control room; the printer's slip and its wedge on the map"),[this,Room,FirstNight]
 {
  if(!FirstNight(false))return;
  // (d176: as routine work nothing prints before a branch is mended, FS47Places::Gives; the day's first pulsar card is a discrepancy)
  Go(Room(12.+27./60.,13.),[this]{auto* F=Session();const bool bGave=F&&F->Places&&F->Places->AfterRegistered(true);Tell(bGave,bGave?TEXT("The noon slip prints: its bearing is the night's line (M, the map)."):TEXT("No slip: one was given today already, or the day's pointing-out is spent."));});
 });
 E.AddFreeform(G,TEXT("14:25 Dale: the west branch narrows tonight's line"),TEXT("the control room, the walkie in hand"),[this,Room,FirstNight]
 {
  if(!FirstNight(false))return;
  Go(Room(14.+24./60.,15.),[this]{Tell(true,TEXT("Dale's west branch lesson comes at 14:25: every branch back narrows tonight's line (20 degrees with none, 12 with the west)."),8);});
 });
 E.AddFreeform(G,TEXT("17:35 the drive by the Alderete barn"),TEXT("in the truck on the road by the farm; the chore is done there"),[this,FirstNight]
 {
  if(!FirstNight(false))return;
  FStage S;S.From=17.+34./60.;S.To=18.5;S.Area=TEXT("saro");
  Go(S,[this]{const bool bIn=S47FirstHourTest::BoardByFarm(M);Tell(bIn,bIn?TEXT("In the truck about 100 m from the Alderete yard: the barn by the road in daylight. The drive's chore is done here."):TEXT("No truck at SARO's ground to board."),8);});
 });
 E.AddFreeform(G,TEXT("22:00 the burst at the receiver"),TEXT("the control room: the pips, the three pulses twice, the Fix ring on the map"),[this,Room,FirstNight]
 {
  if(!FirstNight(false))return;
  Go(Room(21.+59./60.,23.),[this]
  {
   auto* F=Session();FString Why;
   const bool bWent=F&&F->Happenings&&F->Happenings->DevStart(TEXT("array_burst"),FString(),Why);
   Tell(bWent,bWent?FString::Printf(TEXT("The burst: its place is the Alderete barn (%s). M: the Fix ring at the farm; NOW: tonight's fix."),F->Happenings->FirstHourSite()?TEXT("yes"):TEXT("no, see the log")):TEXT("Refused: ")+Why,9);
  });
 });
 E.AddFreeform(G,TEXT("22:00 the burst on the truck's radio"),TEXT("in the truck by the farm: the set wakes, its dial lit, the pulses through it"),[this,FirstNight]
 {
  if(!FirstNight(false))return;
  FStage S;S.From=21.+59./60.;S.To=23.;S.Area=TEXT("saro");
  Go(S,[this]
  {
   if(!S47FirstHourTest::BoardByFarm(M)){Tell(false,TEXT("No truck at SARO's ground to board."));return;}
   WaitFor([this]{return M&&M->World&&M->World->bDriving;},12.,[this]
   {
    auto* F=Session();FString Why;
    const bool bWent=F&&F->Happenings&&F->Happenings->DevStart(TEXT("array_burst"),FString(),Why);
    Tell(bWent,bWent?TEXT("The burst on the truck's radio: the set came on by itself; the finding says so."):TEXT("Refused: ")+Why,9);
   },[this]{Tell(false,TEXT("The truck was not boarded."));});
  });
 });
 E.AddFreeform(G,TEXT("By the farm: the radio wakes and the barn answers"),TEXT("the mission at the farm (opened as the burst would), in the truck 100 m off"),[this,FirstNight,Mission]
 {
  if(!FirstNight(false))return;
  FStage S;S.From=22.+10./60.;S.To=23.5;S.Area=TEXT("saro");
  Go(S,[this,Mission]
  {
   FS47Missions* X=Mission();auto* F=Session();
   if(X&&F&&X->State().Phase.IsEmpty())X->OpenFromBurst(F->Clock());
   if(!X||X->State().Phase!=TEXT("farm")){Tell(false,TEXT("The mission is not at the farm tonight (its phase is past it, or the farm is not in)."));return;}
   const bool bIn=S47FirstHourTest::BoardByFarm(M);
   Tell(bIn,bIn?TEXT("In the truck by the farm: the radio comes on with the three pulses twice, and four seconds after the barn's hay door answers in threes (once a night)."):TEXT("No truck at SARO's ground to board."),9);
  });
 });
 E.AddFreeform(G,TEXT("At the fence: the barn's series and the hay door"),TEXT("the pasture fence, the camera up; something small in the hay door"),[this,FirstNight,Mission]
 {
  if(!FirstNight(false))return;
  FStage S;S.From=22.+15./60.;S.To=23.5;S.Area=TEXT("saro");
  S.Where=[this]{const FVector V=FS47Missions::Vantage(0);const FVector A=S47OpenLand::FromRoad(TEXT("saro"),V.X,V.Z);return FVector2D(A.X,A.Z);};
  Go(S,[this,Mission]
  {
   FS47Missions* X=Mission();auto* F=Session();
   if(X&&F&&X->State().Phase.IsEmpty())X->OpenFromBurst(F->Clock());
   const FVector L=FS47Missions::Light(0,1);const FVector A=S47OpenLand::FromRoad(TEXT("saro"),L.X,L.Z);AimAt(FVector(A.X,L.Y,A.Z));
   Tell(X&&(X->State().Phase==TEXT("farm")||X->State().Phase==TEXT("barn")),TEXT("At the pasture fence: the glimmer, the light in threes; a frame now holds something small in the hay door that only the enlarger shows (2x)."),9);
  });
 });
 E.AddFreeform(G,TEXT("00:41 the dishes turn, from the control room"),TEXT("the control room: the rack's relays, the red lamps blinking as one"),[this,Room,FirstNight]
 {
  if(!FirstNight(true))return;
  FStage S=Room(.65,1.4);
  Go(S,[this]{Tell(true,TEXT("At 00:41 every dish on remote turns to the night's line: listen for the rack's relays, look out at the dishes' red lamps."),8);});
 });
 E.AddFreeform(G,TEXT("00:37 night 2: the dishes swing out and back (N-15)"),TEXT("the control room window: owed when night 1's turn was found; s47.loop.FoundQuiet and s47.loop.TurnAgain"),[this,Room]
 {
  auto* F=Session();
  if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  const IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.TurnAgain"));
  if(!Cv||Cv->GetInt()==0){Tell(false,TEXT("s47.loop.TurnAgain is 0: nothing swings"));return;}
  FStage S=Room(37./60.,1.2);S.Day=2;
  Go(S,[this]{if(auto* G=Session();G&&G->Happenings)G->Happenings->DevOweAgain();Tell(true,TEXT("00:38 night 2: look at the dishes from the window; if night 1's turn was found (not seen) they swing 20 degrees out and back once. Log: 'again 00:38'."),9);});
 });
 E.AddFreeform(G,TEXT("08:00 the first morning"),TEXT("the control room on day 2: the slip, the telex, the case and NOW"),[this,Room,FirstNight]
 {
  if(!FirstNight(true))return;
  FStage S=Room(7.+59./60.,9.); // (on to the next 07:59: the first night is over at 08:00, so no day is added)
  Go(S,[this]{Tell(true,TEXT("08:00: the chores' pay slip (FIRST NIGHT), Ward's receipt on the telex, THE REPEATED INTERVAL open with its two tests on NOW."),9);});
 });
 E.AddFreeform(G,TEXT("Switch the first hour off / on"),TEXT("s47.loop.FirstHour (0 is night 1 exactly as before)"),[this]
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.FirstHour"));
  if(!V){Tell(false,TEXT("no s47.loop.FirstHour in this build"));return;}
  const int32 Now=V->GetInt()!=0?0:1;V->Set(Now,ECVF_SetByConsole);
  Tell(true,FString::Printf(TEXT("s47.loop.FirstHour %d: %s"),Now,Now?TEXT("night 1 on one line"):TEXT("night 1 as before")),6);
 });
}
