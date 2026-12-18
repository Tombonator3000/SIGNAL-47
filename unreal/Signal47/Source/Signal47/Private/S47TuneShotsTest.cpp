#include "S47FreeformTest.h"
#include "S47Crosstalk.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformOpsLog.h"
#include "S47HUD.h"
#include "S47Hive.h"
#include "S47HiveCore.h"
#include "S47HiveMark.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// TUNE-SHOTS-20261203, -S47TuneShots=<dir>: the Hive's mark on the SARO receiver's TUNE page and in the OPS log, week by week, shot
// unattended (a playtester could not get there by keys: focus, F10 and a 16-minute carrier window). Per stage (nights 3, 10, 17, 24, 28):
// the clock put on that night after 22:00 (TestAdvance; week 1 and night 28 at the hour the OPS log's three dots are due), one CROSSTALK
// carrier forced on the air (S47Crosstalk::ForceAirForTest: in place of tonight's, never caught), the mark forced to show on the TUNE
// zoom, the waterfall, the TUNED figure and the OPS line (S47HiveMark::SetTestChannels), the receiver opened on TUNE by its own Use with
// the job card the session has, the dial put a few kHz off the carrier (away from the card; tracked as the carrier moves), the waterfall
// left to fill, and the picture taken as the mark's fourth beat keys (week 1: as the carrier keys; night 28: on the third). Extras:
// tune_w2_off.png (s47.hive.Mark 0, the reference), tune_w3_pre.png (week 3: the spike before the monitor keys), tune_w3_digit.png
// (week 3, the dial on the carrier: the TUNED figure's false digit, a 0.07 s blink, best effort), tune_w4_dial.png (week 4: the carrier
// stood on the player's own dial as TUNE opened). Then the OPS log: ops_<tag>.png, Freeform's own OPS PC on DAILY WORK with its console
// log (OPS-FREEFORM-20261203, s47.hive.OpsFreeform 1), or the west desk's command line with SHOW LOG (0; AS47HUD::OpenOps). Every picture has a "S47: tune shots: <file>" line; the run ends "S47: tune shots: done N pictures" and quits.
// Nothing of normal play: the hooks refuse without this flag, the profile must be a /tmp UserDir.
//   -S47Freeform -S47Relaunched -S47TuneShots=/tmp/s47-tune/shots -UserDir=/tmp/s47-tune -unattended -NoCrashDialog -windowed -ResX=2560 -ResY=1440
namespace S47TuneShotsLocal
{
 struct FTsStage { int32 Night; bool bLure; ES47HivePattern Pattern; float Strength; const TCHAR* Tag; };
 const FTsStage TsStages[]={
  {3,false,ES47HivePattern::Survey,.25f,TEXT("w1")},
  {10,true,ES47HivePattern::Lure,.5f,TEXT("w2")},
  {17,false,ES47HivePattern::Sample,.7f,TEXT("w3")},
  {24,true,ES47HivePattern::Lure,.9f,TEXT("w4")},
  {28,false,ES47HivePattern::Retrieve,.9f,TEXT("n28")}};
 constexpr int32 TsStageCount=int32(UE_ARRAY_COUNT(TsStages));
 struct FTsRun
 {
  int32 Pictures=0;
  double DialOff=0;    // MHz from the carrier the dial is kept at, each frame while bTrack
  bool bTrack=false;
  double Away=1;       // the carrier's side of the card (+1 above it)
  double CardF=1420.405;
  FString Dir;
 };
 FTsRun TsRun;
 const TCHAR* TsStageWord(S47HiveMark::EStage S){return S47HiveMark::StageName(S);}
 // the mark's fourth beat (or the stage's own moment) keyed on the TUNE zoom now
 bool TsBeatNow(const S47Crosstalk::FLive& Xt)
 {
  using S47HiveMark::EStage;
  const S47HiveMark::FMark& Mk=Xt.Mark;
  if(!Mk.bShow||Mk.Stage==EStage::Three)return Xt.bKeyed;
  const bool bAhead=Mk.Stage==EStage::FourthFirst||Mk.Stage==EStage::FourthIsYou;
  const int32 Beat=S47HiveMark::BeatAt(Mk,Xt.KeyT+(bAhead?.6:0.)),Fourth=S47HiveMark::FourthOf(Mk.Stage);
  return Fourth>=0?Beat==Fourth:Beat==2;
 }
}

void FS47FreeformTest::StepTuneShots(double Dt)
{
 using namespace S47TuneShotsLocal;
 Age+=FMath::Min(Dt,.2);
 if(Age>420){S47Crosstalk::ClearAirForTest();S47HiveMark::SetTestChannels(0);Finish(false,FString::Printf(TEXT("tune shots exceeded the time bound at stage %d (%d pictures)"),Stage,TsRun.Pictures));FPlatformMisc::RequestExit(false);return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Story||!M->Hud)return;
 auto& F=*M->Freeform;
 FS47Rx& Rx=M->Story->Rx;
 // the dial kept where the stage wants it against the carrier, every frame (week 3's cautious mind slides it off)
 S47Crosstalk::FLive Xt;
 const bool bLive=S47Crosstalk::LiveNow(Xt)&&Xt.bHive;
 if(TsRun.bTrack&&bLive&&FMath::IsFinite(Xt.Mhz))Rx.Frequency=Xt.Mhz+TsRun.DialOff;
 if(Hold>0){Hold-=Dt;return;}
 static IConsoleVariable* const CvMark=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.Mark"));
 const auto Shoot=[&](const FString& Name)
 {
  Shot(Name);++TsRun.Pictures;
  const int32 Night=FS47FreeformSession::NightOf(F.Clock());
  UE_LOG(LogTemp,Display,TEXT("S47: tune shots: %s.png night %d week %d, mark %s shown %d, carrier live %d at %.4f MHz, dial %.4f MHz, beat now %d, keyed %d soon %d, on dial %d, false digit %d, receiver page %d -> %s/%s.png"),
   *Name,Night,S47Crosstalk::WeekOf(Night),TsStageWord(Xt.Mark.Stage),bLive&&Xt.Mark.bShow?1:0,bLive?1:0,bLive?Xt.Mhz:0.,Rx.Frequency,bLive&&TsBeatNow(Xt)?1:0,bLive&&Xt.bKeyed?1:0,bLive&&Xt.bKeyedSoon?1:0,bLive&&Xt.bOnDial?1:0,bLive&&Xt.bFalseDigit?1:0,F.ReceiverPage(),*TsRun.Dir,*Name);
 };
 const auto End=[&](bool bGood,const FString& Why)
 {
  S47Crosstalk::ClearAirForTest();S47HiveMark::SetTestChannels(0);if(CvMark)CvMark->Set(1,ECVF_SetByCode);
  UE_LOG(LogTemp,Display,TEXT("S47: tune shots: done %d pictures"),TsRun.Pictures);
  Finish(bGood,Why);FPlatformMisc::RequestExit(false);
 };
 if(Stage==0)
 {
  if(Age<4)return;
  FString Dir;FParse::Value(FCommandLine::Get(),TEXT("S47TuneShots="),Dir);
  if(!Check(!Dir.IsEmpty(),TEXT("-S47TuneShots=<dir> names a folder for the pictures"))){End(false,TEXT("no picture folder"));return;}
  Root=FPaths::ConvertRelativePathToFull(Dir);IFileManager::Get().MakeDirectory(*Root,true);TsRun=FTsRun();TsRun.Dir=Root;
  M->UI->Close(true);if(F.Director)F.Director->Stop();
  if(M->World->bDriving)M->World->StopDriving();
  if(M->World->Area!=TEXT("saro"))M->World->Enter(TEXT("saro"));
  if(!Check(CvMark!=nullptr,TEXT("s47.hive.Mark exists"))){End(false,TEXT("no s47.hive.Mark"));return;}
  CvMark->Set(1,ECVF_SetByCode);
  using S47HiveMark::EChannel;
  S47HiveMark::SetTestChannels((1u<<uint32(EChannel::TuneZoom))|(1u<<uint32(EChannel::Waterfall))|(1u<<uint32(EChannel::Readout))|(1u<<uint32(EChannel::OpsLine)));
  UE_LOG(LogTemp,Display,TEXT("S47 tune shot dir: %s"),*Root);
  Go(10,.5);return;
 }
 const int32 Index=(Stage-10)/100,Sub=(Stage-10)%100;
 if(Index<0||Index>=TsStageCount){End(true,FString::Printf(TEXT("tune shots: %d pictures of the Hive's mark on TUNE and in the OPS log, nights 3 to 28"),TsRun.Pictures));return;}
 const FTsStage& S=TsStages[Index];
 const int32 Base=10+Index*100;
 const FString Tag=S.Tag;
 // ---- 0: the night and the hour, the carrier on the air, the dial set ----
 if(Sub==0)
 {
  M->UI->Close(true);if(M->Hud->HasModal())M->Hud->CloseModal();
  TsRun.bTrack=false;
  // week 1 and night 28: the hour the OPS log's three dots are due (S47Crosstalk's StepCrosstalk: 23.2 to 25.7); else 23:30
  const S47HiveMark::EStage St=S47HiveMark::StageFor(S.Night);
  const bool bDots=St==S47HiveMark::EStage::Three||St==S47HiveMark::EStage::Missing;
  const double Hour=bDots?23.2+2.5*double(S47HiveCore::Roll(F.Seed(),S.Night,0x444f5453u))+.08:23.5;
  const double Want=double(S.Night-1)*86400.+Hour*3600.;
  if(Want>F.Clock())F.TestAdvance(Want-F.Clock());
  if(!Check(FS47FreeformSession::NightOf(F.Clock())==S.Night,FString::Printf(TEXT("the clock on night %d at %.2f h (night %d)"),S.Night,Hour,FS47FreeformSession::NightOf(F.Clock())))){End(false,TEXT("the clock"));return;}
  if(!F.CurrentJob()&&!F.Jobs().IsEmpty())F.SelectJob(0);
  const FS47Profile* Card=F.ConsoleProfile();
  if(!Check(Card!=nullptr,FString::Printf(TEXT("a job card on the receiver for night %d (%d cards)"),S.Night,F.Jobs().Num()))){End(false,TEXT("no job card"));return;}
  FS47HiveEmission E;
  E.Night=S.Night;E.Slot=S.bLure?S47HiveCore::MaxPlan:0;E.StartClock=F.Clock()-120.;E.EndClock=F.Clock()+4.*3600.;E.ActClock=F.Clock()+2.*3600.;
  E.bBearing=S.Night>=8;E.BearingDeg=212.;E.DistanceM=1800.;E.Strength=S.Strength;E.Pattern=S.Pattern;E.Tier=2;E.bLure=S.bLure;
  if(!Check(S47Crosstalk::ForceAirForTest(E),TEXT("the picture test's carrier is on the air"))){End(false,TEXT("ForceAirForTest refused"));return;}
  const double Carrier=S47Crosstalk::CarrierMhz(*Card,S.Night,E.Slot);
  TsRun.CardF=Card->F;TsRun.Away=Carrier>=Card->F?1.:-1.;
  Rx.bPowered=true;
  if(St==S47HiveMark::EStage::Three)Rx.Gain=85; // (week 1's three faint spurs show only with the GAIN over 70)
  Rx.Frequency=Carrier+TsRun.Away*.004; // (week 4: a clear place for the carrier to come to as TUNE opens)
  UE_LOG(LogTemp,Display,TEXT("S47: tune shots: night %d (%s, week %d) at %.2f h, card %.4f MHz, carrier %.4f MHz (slot %d, %s, strength %.2f), dial %.4f MHz, power %d"),
   S.Night,TsStageWord(St),S47Crosstalk::WeekOf(S.Night),Hour,Card->F,Carrier,E.Slot,S47Hive::PatternName(E.Pattern),E.Strength,Rx.Frequency,F.HasPowerForReactiveLight()?1:0);
  Go(Base+1,.6);return;
 }
 // ---- 1: the receiver opened by its own Use, on TUNE ----
 if(Sub==1)
 {
  if(!Check(F.Use(TEXT("crtCenter")),FString::Printf(TEXT("the receiver opens (night %d)"),S.Night))){End(false,TEXT("the receiver"));return;}
  F.PickReceiverTab(1);
  Go(Base+2,1.);return;
 }
 // ---- 2: TUNE drawn and the carrier live at the receiver ----
 if(Sub==2)
 {
  const bool bReady=F.TerminalWindowRendered()&&F.ReceiverPage()==1&&bLive;
  if(!bReady)
  {
   if(Age-At>15){UE_LOG(LogTemp,Display,TEXT("S47: tune shots: night %d: TUNE not ready (rendered %d, page %d, carrier live %d, power %d); shot as it is"),S.Night,F.TerminalWindowRendered()?1:0,F.ReceiverPage(),bLive?1:0,F.HasPowerForReactiveLight()?1:0);Go(Base+3,.2);}
   return;
  }
  if(Index==3){TsRun.DialOff=0;TsRun.bTrack=true;Go(Base+20,1.5);return;} // week 4: the carrier on the player's dial first
  TsRun.DialOff=TsRun.Away*.004;TsRun.bTrack=true;
  Go(Base+3,10.);return; // (the waterfall's rows filled)
 }
 // ---- 3: the main picture as the mark keys ----
 if(Sub==3)
 {
  if(!(bLive&&TsBeatNow(Xt))&&Age-At<12)return;
  Shoot(FString(TEXT("tune_"))+Tag);
  if(Index==1&&CvMark){CvMark->Set(0,ECVF_SetByCode);Go(Base+10,10.);return;} // week 2: the reference with the mark off
  if(Index==2){Go(Base+5,.5);return;}
  Go(Base+40,.5);return;
 }
 // ---- week 2: the mark off ----
 if(Sub==10)
 {
  if(!(bLive&&Xt.bKeyed)&&Age-At<12)return;
  Shoot(FString(TEXT("tune_"))+Tag+TEXT("_off"));
  if(CvMark)CvMark->Set(1,ECVF_SetByCode);
  Go(Base+40,.5);return;
 }
 // ---- week 3: the spike before the sound, then the dial on the carrier for the false digit ----
 if(Sub==5)
 {
  if(!(bLive&&Xt.bKeyedSoon&&!Xt.bKeyed)&&Age-At<12)return;
  Shoot(FString(TEXT("tune_"))+Tag+TEXT("_pre"));
  TsRun.DialOff=TsRun.Away*.001;
  Go(Base+6,2.);return;
 }
 if(Sub==6)
 {
  if(!(bLive&&Xt.bFalseDigit&&FMath::Fmod(FMath::Max(0.,Xt.KeyT),S47HiveMark::CycleS)>=S47HiveMark::CycleS-.07)&&Age-At<14)return;
  Shoot(FString(TEXT("tune_"))+Tag+TEXT("_digit"));
  TsRun.DialOff=TsRun.Away*.004;
  Go(Base+40,.5);return;
 }
 // ---- week 4: the carrier on the player's dial, then the dial moved off it ----
 if(Sub==20)
 {
  if(!(bLive&&Xt.bOnDial&&TsBeatNow(Xt))&&Age-At<10)return;
  Shoot(FString(TEXT("tune_"))+Tag+TEXT("_dial"));
  TsRun.DialOff=TsRun.Away*.004;
  Go(Base+3,6.);return;
 }
 // ---- the OPS console's log ----
 if(Sub==40)
 {
  TsRun.bTrack=false;
  M->UI->Close(true);if(M->Hud->HasModal())M->Hud->CloseModal();
  // OPS-FREEFORM-20261203: the Freeform player's own OPS PC, on DAILY WORK, where the console log now stands (s47.hive.OpsFreeform 1);
  // 0: Story's west-desk command line with SHOW LOG, as before
  if(S47FreeformOpsLog::On()){if(!Check(F.Use(TEXT("opsTerminal")),FString::Printf(TEXT("the OPS PC opens (night %d)"),S.Night))){End(false,TEXT("the OPS PC"));return;}F.OpenOperationsAt(1);}
  else M->Hud->OpenOps(TEXT("SHOW LOG"));
  Go(Base+41,1.5);return;
 }
 // HORROR-CRIT4-20261203 (s47.hive.OpsType): weeks 3-4 the foreign row types itself in on DAILY WORK: ops_<tag>_t1.png (1.5 s after the
 // page opened: not there yet), ops_<tag>_t3.png (3 s: half typed), and ops_<tag>.png when it is whole (8 s)
 const bool bTyping=S47FreeformOpsLog::On()&&S47FreeformOpsLog::InQueueOn()&&S47HiveMark::HonestNoticeOn()&&S47FreeformOpsLog::TypeOn()&&S47FreeformOpsLog::TypeNight(S.Night);
 if(Sub==41&&bTyping){Shoot(FString(TEXT("ops_"))+Tag+TEXT("_t1"));Go(Base+43,1.5);return;}
 if(Sub==43){Shoot(FString(TEXT("ops_"))+Tag+TEXT("_t3"));Go(Base+44,5.);return;}
 if(Sub==41||Sub==44)
 {
  Shoot(FString(TEXT("ops_"))+Tag);
  const TArray<FS47LogLine>& OpsLog=M->Story->Night().Log;
  int32 Foreign=0;
  for(const FS47LogLine& Ln:OpsLog)if(S47HiveMark::OpsCarries(Ln.Text)||Ln.DisplayClock.IsSet())
  {
   ++Foreign;
   UE_LOG(LogTemp,Display,TEXT("S47: tune shots: ops_%s: the foreign line \"%s\" (shown at %s)"),*Tag,*Ln.Text,Ln.DisplayClock.IsSet()?*FString::Printf(TEXT("%.0f"),Ln.DisplayClock.GetValue()):TEXT("its own stamp"));
  }
  UE_LOG(LogTemp,Display,TEXT("S47: tune shots: ops_%s: %d foreign line(s) of %d in the console log"),*Tag,Foreign,OpsLog.Num());
  if(S47FreeformOpsLog::On())
  {
   bool bCarries=false;
   const TArray<FString> OnPage=F.OpsPanelRows(bCarries); // (HORROR-CRIT3-20261203: the page's own rows, the station's around the foreign one)
   for(const FString& Row:OnPage)UE_LOG(LogTemp,Display,TEXT("S47: tune shots: ops_%s: on DAILY WORK: \"%s\""),*Tag,*Row);
   UE_LOG(LogTemp,Display,TEXT("S47: tune shots: ops_%s: OPS / DAILY WORK open %d, %d console row(s), the mark's dots %d"),*Tag,F.OperationsSection()==1&&F.TerminalOnGlass()?1:0,OnPage.Num(),bCarries?1:0);
  }
  Go(Base+42,1.);return;
 }
 if(Sub==42)
 {
  if(M->Hud->HasModal())M->Hud->CloseModal();
  M->UI->Close(true);
  Go(Base+100,.5);return;
 }
}
