#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Flow.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Audio.h"
#include "S47RoomLights.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "UnrealClient.h"

// FIX-20261110 (Tom, point 2), -S47SkyCutTest: a light that crosses over SARO takes the mains. The feeder sags first (dips, torn
// screens), then the station is dark and the night goes on; the standby generator behind the control room carries it, the line
// recorder's strip is kept as a record. FIX10-10 (12 Nov): the mains do not come back by themselves; the feeder locks out (an
// ordinary saved feeder fault), the station is dark without the generator, and the county crew restores it SkyFaultMinutes (180) game minutes on.
// POWER-RESTORE-20261115 (Tom d74): the lockout survives a save and Continue, the feeder is mended out there with the player's own fuse,
// and then the mains are on and the ceiling lights with them: the working tubes lit, SARO's power not held, the switches as they were.
// (The county's restore time is checked in the save; its line crew is FS47FreeformSession::Step's, unchanged.)
void FS47FreeformTest::StepSkyCut(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>200){Finish(false,FString::Printf(TEXT("sky cut exceeded its time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->World||!M->Story||!M->Freeform->Director||!M->Freeform->Field)return;
 auto& F=*M->Freeform;auto& D=*F.Director;
 auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Root/Name,true,false);};
 // D45-20261110: the generator is heard at the generator (start, its running loop, the stop). A run without an audio context
 // (-nosound) or without the engine clips checks the logic only.
 US47Audio* Au=M->Audio.Get();const bool bSound=Au&&Au->Ctx.IsValid()&&Au->Duration(TEXT("engineIdle"))>0&&Au->Duration(TEXT("engineStart"))>0;
 TArray<FString> Heard;TFunction<void(const FString&,const FS47Sound&)> Mic;
 // POWER-RESTORE-20261115: the room's working light: tubes 0 and 1 (never put out by a script), SARO's own power not held, the switch up.
 auto Lit=[&]{return M->Web->TubeCount()>1&&M->Web->TubeLit(0)&&M->Web->TubeLit(1)&&!M->Story->bDark&&!(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out())&&(!M->RoomLights||M->RoomLights->RoomEnabled(TEXT("control")));};
 auto Listen=[&](bool bOn){if(!bSound)return;if(bOn){Heard.Reset();Mic=Au->Tap;Au->Tap=[&Heard](const FString& Sound,const FS47Sound& Opt){if(Opt.At)Heard.Add(Sound);};}else{Au->Tap=Mic;Mic=nullptr;}};
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);
  const double Now=FMath::Fmod(F.Clock(),86400.);F.TestAdvance(FMath::Fmod(22*3600.-Now+86400.,86400.));
  F.Field->TestGeneratorFuel();
  if(!Check(F.HasPowerForReactiveLight()&&!F.SkyCutLive()&&!F.Field->GeneratorRunning(),TEXT("an ordinary evening: mains on, the generator fuelled and standing still")))return;
  RescueClock=F.Clock();D.SkyCutNext(6,12); // (12 s out: GENERATOR-20261120's start waits for its catch and its flicker)
  if(!Check(D.Force(TEXT("flyover")),TEXT("the flyover starts")))return;
  if(!Check(F.SkySagging()&&D.SkyCutHeld()&&F.HasPowerForReactiveLight(),TEXT("the feeder sags first: the light waits, the mains still hold")))return;
  Go(1,2.5);return;
 }
 if(Stage==1)
 {
  if(!Check(F.SkySagging()&&F.ScreenInterference()>.15f,FString::Printf(TEXT("the screens tear while it sags (%.2f)"),F.ScreenInterference())))return;
  Shot(TEXT("sky-cut-sag.png"));Go(2);return;
 }
 if(Stage==2){if(!F.SkyMainsOut())return;Go(3,1.);return;}
 if(Stage==3)
 {
  if(!Check(!F.HasPowerForReactiveLight()&&M->Story->bDark,TEXT("then the mains are gone and the station is dark")))return;
  if(!Check(!D.SkyCutHeld()&&D.ActiveEvent()==TEXT("flyover"),TEXT("and the light comes over in the dark")))return;
  if(!Check(F.Clock()>RescueClock+1&&!F.PowerFault(),TEXT("the night goes on: the clock runs, and the feeder has no fault to mend")))return;
  Shot(TEXT("sky-cut-dark.png"));Go(4,.8);return;
 }
 if(Stage==4)
 {
  if(!Check(bool(M->Player->OnUse),TEXT("the use callback is ready")))return;
  M->Player->Place(4.9,9.2,0);Listen(true);M->Player->OnUse(TEXT("ff:generator"));Listen(false);
  if(!Check(F.Field->GeneratorRunning(),TEXT("the standby generator behind the control room starts on its tank")))return;
  if(bSound&&!Check(Heard.Contains(TEXT("engineStart")),TEXT("it is heard cranking and catching at the generator")))return;
  Go(5,1.);return;
 }
 if(Stage==5)
 {
  // GENERATOR-20261120: the set cranks and the station stays dark until it catches; then the lights flicker back (S47GeneratorShow.cpp)
  if(FS47FreeformWorld::GenShowOn()&&!Check(F.HasPowerForReactiveLight()&&F.Field->GenFlickering()&&!M->Web->TubeLit(0)&&!M->Web->TubeLit(1),TEXT("it cranks: the station's lights wait in the dark for the catch")))return;
  Go(12,FMath::Max(.5,FS47FreeformWorld::GenCatchAt+FS47FreeformWorld::GenFlickerFor-1.+.6));return;
 }
 if(Stage==12)
 {
  if(FS47FreeformWorld::GenShowOn()&&!Check(!F.Field->GenFlickering(),TEXT("and after the catch the lights have flickered back and hold")))return;
  if(!Check(F.HasPowerForReactiveLight()&&!M->Story->bDark&&F.SkyMainsOut(),TEXT("it carries the station while the mains are still out")))return;
  if(!Check(Lit(),TEXT("and the ceiling lights are on again: the dips of the sag left no tube off")))return;
  if(bSound)
  {
   const TOptional<FS47LoopState> Run=Au->InspectLoop(TEXT("ffGenerator"));
   if(!Check(Run.IsSet()&&Run->bPlaying&&Run->bLoop&&Run->Rate<.8,TEXT("and it runs: a slow engine loop placed at the generator")))return;
  }
  M->Player->Place(0,-1.2,UE_DOUBLE_PI);Go(6,1.);return;
 }
 if(Stage==6){Shot(TEXT("sky-cut-generator.png"));Go(7);return;}
 if(Stage==7)
 {
  if(F.SkyCutLive()||D.Busy())return;
  if(!Check(F.HasFinding(TEXT("mains-ride")),TEXT("the line recorder's strip is kept as a record of the passage")))return;
  M->Player->Place(4.9,9.2,0);Listen(true);M->Player->OnUse(TEXT("ff:generator"));Listen(false);
  if(bSound&&!Check(Heard.Contains(TEXT("engineOff"))&&!Au->InspectLoop(TEXT("ffGenerator")).IsSet(),TEXT("stopping it is heard, and its running loop is gone")))return;
  if(!Check(!F.Field->GeneratorRunning()&&F.PowerFault()&&!F.HasPowerForReactiveLight(),TEXT("the mains did not come back by themselves: the feeder locked out, and with the generator stopped the station is dark")))return;
  const S47J::FObj Saved=F.Save();
  if(!Check(!Saved->HasField(TEXT("skySag"))&&!Saved->HasField(TEXT("skyOut"))&&S47J::Bool(Saved,TEXT("powerFault"))&&S47J::Num(Saved,TEXT("skyFaultUntil"))>F.Clock(),TEXT("the passage itself is not in the save; the lockout and the county's restore time are")))return;
  RescueClock=F.SkyFaultClock();
  if(!Restore(TEXT("sky-cut-lockout")))return;
  Go(8,1.);return;
 }
 if(Stage==8)
 {
  // POWER-RESTORE-20261115: Continue in the middle of it: still locked out, still dark, the county's time kept; then the fuse.
  auto& G=*M->Freeform;
  if(!Check(G.PowerFault()&&!G.HasPowerForReactiveLight()&&FMath::IsNearlyEqual(G.SkyFaultClock(),RescueClock,1.)&&G.SkyFaultClock()>G.Clock(),TEXT("after Continue the feeder is still locked out, the station dark, the county's restore time kept")))return;
  M->World->Enter(TEXT("saro"));G.Field->AddItem(TEXT("fuse"));
  const FVector P=G.Field->InteractionPoint(TEXT("ff:feeder"));M->Player->Place(P.X-1.4,P.Z,0);Go(9,.6);return;
 }
 if(Stage==9)
 {
  auto& G=*M->Freeform;
  G.Field->Use(TEXT("ff:feeder"));G.Field->Use(TEXT("ff:feeder"));G.Field->Use(TEXT("ff:feeder"));G.Field->Use(TEXT("ff:feeder"));
  if(!Check(G.Field->FeederStage()==4,TEXT("the feeder is measured, isolated, the fuse fitted, its test running")))return;
  Go(10);return;
 }
 if(Stage==10)
 {
  auto& G=*M->Freeform;
  if(G.PowerFault())return;
  if(!Check(G.HasPowerForReactiveLight()&&!G.Field->GeneratorRunning()&&G.SkyFaultClock()<=0&&!G.Save()->HasField(TEXT("skyFaultUntil")),TEXT("mended out there: the mains are back at once, without the generator and before the county")))return;
  M->Player->Place(0,-1.2,UE_DOUBLE_PI);Go(11,1.);return;
 }
 if(Stage==11)
 {
  if(!Check(Lit(),TEXT("and the ceiling lights are on with the mains, the switch where it was")))return;
  Shot(TEXT("sky-cut-mended.png"));
  Finish(true,TEXT("Sky cut: the feeder sags, the mains go under the passage, the generator cranks, catches and carries the station (the lights flicker back) and leaves a record, the feeder locks out; across Continue it is mended with a fuse and the mains and the ceiling lights come back."));return;
 }
}
