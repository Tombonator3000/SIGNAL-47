#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47World.h"
#include "SS47Widgets.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47HUD.h"
#include "SS47ScreenView.h"

// OPS-RECORDS-20261115 (Tom 15 November, d74 on the TV), -S47OpsRecordsTest: OPS / RECORDS on the glass with a night's worth of
// findings, for a look. Fixture: the fourth morning, 36 field and bench records over four days written into the save (the record
// texts are like the game's own); the terminal is opened by its own Use, the list moved with the pad's own keys (D-pad down, RB),
// and shot at 100 % and at 200 % text size. Pictures in Saved/FreeformTest: ops-records-findings.png, ops-records-moved.png,
// ops-records-service.png, ops-records-200.png.
void FS47FreeformTest::StepOpsRecords(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 static float WasScale=1.f;
 if(Age>120){if(Stage>=8)S47Style::SetUiScale(WasScale);Finish(false,FString::Printf(TEXT("ops records exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;
 static TWeakPtr<SS47ScreenView> Prev;
 static uint64 Draws=0;
 const auto View=[&]()->TSharedPtr<SS47ScreenView>
 {
  const auto Modal=M->Hud?M->Hud->ModalWidget():nullptr;
  return Modal&&Modal->GetTypeAsString()==TEXT("SS47ScreenView")?StaticCastSharedPtr<SS47ScreenView>(Modal):nullptr;
 };
 const auto Resize=[&](float Scale)
 {
  const auto Screen=View();Prev=Screen;Draws=Screen?Screen->RenderedFrames():0;
  S47Style::SetUiScale(Scale);F.ArchiveTab=1;F.ArchivePick.Empty();F.OpenArchive();
 };
 const auto Press=[](const FKey& K){if(FSlateApplication::IsInitialized())FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(K,FModifierKeysState(),0,false,0,0));};
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);
  for(int32 I=0;I<6&&F.Day()<4;++I)F.TestAdvance(FMath::Fmod(8.2*3600.-FMath::Fmod(F.Clock(),86400.)+86400.,86400.)+60.);
  auto Save=S47J::Read(S47J::Write(F.Save()));auto Kept=S47J::New(),Days=S47J::New();
  static const TCHAR* const Field[]={
   TEXT("At %s the walkie went to hiss, out on the open land. Nothing to say which way."),
   TEXT("A dead cow with a brand from the Alderete place, out by the fence past the turnoff. Clean cuts, no blood, no tracks."),
   TEXT("At %s a light stood low over the flat north of the station for about a minute, then went out."),
   TEXT("At the dead cow by the fence: a circle of grass pressed flat, about forty feet across."),
   TEXT("Out toward the line shack, the walkie picked up dry ticks under the hiss, about a second apart, on every channel."),
   TEXT("At %s every antenna on remote turned by itself, all together, to about 212 degrees and 9 up, low on the horizon, and stayed there."),
   TEXT("The county car went by on the highway at %s, slow, roof lights off. It did not stop."),
   TEXT("At %s a light was on in a window at the trailer past the last house, where nobody lives."),
   TEXT("Steps on the roof over the records room. Nobody was up there.")};
  static const TCHAR* const Bench[]={TEXT("Battery pack built at the SARO bench from tested donor parts. Tested on the dummy load."),TEXT("Station round. One drive relay swapped before it failed. Nothing else out of order.")};
  static const TCHAR* const Clocks[]={TEXT("21:12"),TEXT("23:40"),TEXT("01:05"),TEXT("03:47"),TEXT("22:18"),TEXT("02:30"),TEXT("20:55"),TEXT("04:10"),TEXT("00:20")};
  int32 N=0;
  for(int32 D=1;D<=4;++D)for(int32 I=0;I<9&&N<34;++I,++N)
  {
   const FString Key=FString::Printf(TEXT("fixture-%d-%d"),D,I);
   S47J::Set(Kept,*Key,FString(Field[I]).Replace(TEXT("%s"),Clocks[(I+D)%9]));S47J::Set(Days,*Key,D);
  }
  for(int32 I=0;I<2;++I){const FString Key=FString::Printf(TEXT("service-fixture-%d"),I);S47J::Set(Kept,*Key,Bench[I]);S47J::Set(Days,*Key,I+2);}
  S47J::Set(Save,TEXT("findings"),Kept);S47J::Set(Save,TEXT("findingDays"),Days);
  F.Begin(Save);if(F.Director)F.Director->Stop();
  if(!Check(F.FindingCount()==36,FString::Printf(TEXT("the fixture holds 36 records (%d)"),F.FindingCount())))return;
  if(!Check(F.Use(TEXT("opsTerminal")),TEXT("the OPS terminal opens")))return;Go(1,.6);return;
 }
 if(Stage==1)
 {
  if(!F.TerminalWindowRendered())return;
  F.ArchiveTab=1;F.ArchivePick.Empty();F.OpenArchive();
  if(!Check(F.OperationsSection()==3&&F.ArchiveTab==1&&F.TerminalOnGlass(),TEXT("FINDINGS is a tab of OPS / RECORDS on the glass")))return;Go(2,1.);return;
 }
 if(Stage==2){Shot(TEXT("ops-records-findings"));Go(3,.4);return;}
 if(Stage==3){PrinterId=F.ArchivePick;for(int32 I=0;I<4;++I)Press(EKeys::Gamepad_DPad_Down);Go(4,.5);return;}
 if(Stage==4)
 {
  if(!Check(!F.ArchivePick.IsEmpty()&&F.ArchivePick!=PrinterId&&F.ArchiveTab==1,TEXT("the D-pad moves the marker down the list, on the same tab")))return;
  Shot(TEXT("ops-records-moved"));Go(5,.4);return;
 }
 if(Stage==5){Press(EKeys::Gamepad_RightShoulder);Go(6,.6);return;}
 if(Stage==6)
 {
  if(!Check(F.ArchiveTab==2&&F.OperationsSection()==3,TEXT("RB steps to the next tab (SERVICE)")))return;
  Shot(TEXT("ops-records-service"));Go(7,.4);return;
 }
 if(Stage==7){WasScale=S47Style::UiScale();Resize(2.f);Go(8,1.);return;}
 // Optional extra scales run on the same 36-record fixture. Keep the original four pictures.
 const bool More=FParse::Param(FCommandLine::Get(),TEXT("S47OpsScaleAudit"));
 if(Stage==8||Stage==11||Stage==13)
 {
  const int32 Scale=Stage==8?200:Stage==11?125:150;
  const auto Screen=View();
  if(Screen&&Screen==Prev.Pin()&&Screen->RenderedFrames()<=Draws)return;
  const bool Ready=Screen&&Screen==Prev.Pin()&&Screen->RenderedFrames()>Draws&&F.ActiveTerminalScreen()==3
   &&F.TerminalOnGlass()&&F.TerminalWindowRendered()&&F.OperationsSection()==3&&F.ArchiveTab==1
   &&F.FindingCount()==36&&FMath::IsNearlyEqual(S47Style::UiScale(),Scale*.01f);
  if(!Check(Ready,FString::Printf(TEXT("FINDINGS remains on the rendered OPS terminal with 36 records at %d percent"),Scale)))
  {S47Style::SetUiScale(WasScale);return;}
  Shot(FString::Printf(TEXT("ops-records-%d"),Scale));
  Go(Stage==8?(More?10:9):Stage==11?12:9,.4);return;
 }
 if(Stage==10||Stage==12)
 {
  Resize(Stage==10?1.25f:1.5f);Go(Stage+1,1.);return;
 }
 if(Stage==9)
 {
  S47Style::SetUiScale(WasScale);M->UI->Close(true);
  Finish(true,TEXT("ops records: OPS / RECORDS, 36 records in a list that fills the glass, the record beside it, moved by the pad, at 100 % and 200 %."));return;
 }
}
