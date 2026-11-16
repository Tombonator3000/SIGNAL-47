#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

// TERMINAL-SHOTS-20261116, -S47TerminalShots: the four PCs of SARO (OPS, ARRAY, RECEIVER, TRACKING) opened one after the other by
// their own Use (the same way the player opens them), each given 1.8 s to be drawn and then shot for a look at the headers.
// Pictures in Saved/FreeformTest (the full path is in the log, "S47 terminal shot dir"): terminal-ops.png, terminal-array.png,
// terminal-receiver.png, terminal-tracking.png. The game quits after the last picture.
void FS47FreeformTest::StepTerminalShots(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>90){Finish(false,FString::Printf(TEXT("terminal shots exceeded the time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World)return;
 auto& F=*M->Freeform;
 static const TCHAR* const UseId[]={TEXT("opsTerminal"),TEXT("crtLeft"),TEXT("crtCenter"),TEXT("crtRight")};
 static const int32 ScreenOf[]={3,0,1,2};
 static const TCHAR* const FileOf[]={TEXT("terminal-ops"),TEXT("terminal-array"),TEXT("terminal-receiver"),TEXT("terminal-tracking")};
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);if(F.Director)F.Director->Stop();
  UE_LOG(LogTemp,Display,TEXT("S47 terminal shot dir: %s"),*FPaths::ConvertRelativePathToFull(Root));
  Go(10,.5);return;
 }
 if(Stage>=10&&Stage<50&&Stage%10==0)
 {
  const int32 I=(Stage-10)/10;
  if(!Check(F.Use(UseId[I]),FString::Printf(TEXT("%s opens"),FileOf[I])))return;
  Go(Stage+1,1.8);return;
 }
 if(Stage>=11&&Stage<51&&Stage%10==1)
 {
  const int32 I=(Stage-11)/10;
  if(!F.TerminalWindowRendered())return;
  if(!Check(F.ActiveTerminalScreen()==ScreenOf[I],FString::Printf(TEXT("%s is terminal screen %d (%d)"),FileOf[I],ScreenOf[I],F.ActiveTerminalScreen())))return;
  const FString Station=FS47FreeformSession::TerminalStation(ScreenOf[I]);
  FString Term;Station.Split(TEXT("TERM "),nullptr,&Term);Term=Term.Left(Term.Find(TEXT(" ")));
  UE_LOG(LogTemp,Display,TEXT("S47 terminal shot: %s TERM %s (%s) -> %s/%s.png"),*FS47FreeformSession::TerminalName(ScreenOf[I]),*Term,*Station,*FPaths::ConvertRelativePathToFull(Root),FileOf[I]);
  Shot(FileOf[I]);Go(Stage+1,1.);return; // the picture is written on the next frame; leave the glass up until then
 }
 if(Stage>=12&&Stage<52&&Stage%10==2)
 {
  M->UI->Close(true);
  if(Stage<42){Go(Stage+8,.5);return;}
  Finish(true,TEXT("terminal shots: OPS, ARRAY, RECEIVER and TRACKING shot, one picture each."));
  FPlatformMisc::RequestExit(false);return;
 }
}
