#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47Flow.h"
#include "S47HUD.h"
#include "S47Startup.h"
#include "S47Theme.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"

// PT160 (playtest d160, 03:40:08 to 03:40:48), -S47PauseFocusTest: pause, LOAD CASE, Enter on the tape (the load asks first), the
// question cancelled, Esc back to the pause menu; there the keyboard's own focus must be the pause menu's again, so Esc resumes. Keys go
// in as Slate keys, as the keyboard gives them. Before the run a key from a second Slate user (an Xbox pad has its own user) makes
// sure the menu's focus is set for more than one user, as in the playtest: the old check, "any user holds the menu", passed there.
void FS47FreeformTest::StepPauseFocus(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>60){Finish(false,FString::Printf(TEXT("pause focus exceeded its time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->Hud||!FSlateApplication::IsInitialized())return;
 FSlateApplication& App=FSlateApplication::Get();
 const TSharedPtr<SWidget> Modal=M->Hud->ModalWidget();
 const FString Type=Modal.IsValid()?Modal->GetType().ToString():FString(TEXT("none"));
 auto Press=[&App](const FKey& K){App.ProcessKeyDownEvent(FKeyEvent(K,FModifierKeysState(),App.GetUserIndexForKeyboard(),false,0,0));App.ProcessKeyUpEvent(FKeyEvent(K,FModifierKeysState(),App.GetUserIndexForKeyboard(),false,0,0));};
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);
  App.ProcessKeyUpEvent(FKeyEvent(EKeys::ScrollLock,FModifierKeysState(),App.GetUserIndexForKeyboard()+1,false,0,0)); // a second user, as a pad's
  UE_LOG(LogTemp,Display,TEXT("S47 pause focus: a second Slate user %s"),App.GetUser(App.GetUserIndexForKeyboard()+1).IsValid()?TEXT("is there"):TEXT("was not made (one user only)"));
  M->Flow->OpenPause();Go(1,.6);return;
 }
 if(Stage==1)
 {
  if(!Check(Type==TEXT("SS47Pause")&&S47Theme::HoldsKeys(Modal.ToSharedRef()),FString::Printf(TEXT("the pause menu opens with the keyboard's focus (%s)"),*Type)))return;
  Press(EKeys::Down);Press(EKeys::Down);Press(EKeys::Enter); // RESUME, SAVE CASE, LOAD CASE
  Go(2,.6);return;
 }
 if(Stage==2)
 {
  if(!Check(Type==TEXT("SS47SaveMenu"),FString::Printf(TEXT("LOAD CASE opens the case menu over the pause (%s)"),*Type)))return;
  Press(EKeys::Enter); // the shown tape: with a night being played the load asks first, CANCEL chosen (no tape: a line, no question)
  Go(3,.5);return;
 }
 if(Stage==3){Press(EKeys::Enter);Go(4,.5);return;} // Enter answers with CANCEL (no question: Enter again only says the line again)
 if(Stage==4)
 {
  if(!Check(Type==TEXT("SS47SaveMenu"),FString::Printf(TEXT("the question cancelled, the case menu stays (%s)"),*Type)))return;
  Press(EKeys::Escape);Go(5,.8);return;
 }
 if(Stage==5)
 {
  if(!Check(Type==TEXT("SS47Pause"),FString::Printf(TEXT("Esc goes back to the pause menu (%s)"),*Type)))return;
  if(!Check(S47Theme::HoldsKeys(Modal.ToSharedRef()),TEXT("back on the pause menu the keyboard's focus is the menu's, not the game's viewport")))return;
  Shot(TEXT("pause-after-case-menu"));
  Press(EKeys::Down);Press(EKeys::Up); // back on RESUME
  Press(EKeys::Escape);Go(6,.6);return;
 }
 if(Stage==6)
 {
  if(!Check(!M->UI->Modal()&&!M->bPausedByMenu,FString::Printf(TEXT("Esc on the pause menu resumes the game (%s, paused by menu %d)"),*Type,M->bPausedByMenu?1:0)))return;
  Finish(true,TEXT("pause -> LOAD -> Enter -> CANCEL -> Esc: the pause menu takes Esc again"));return;
 }
}
