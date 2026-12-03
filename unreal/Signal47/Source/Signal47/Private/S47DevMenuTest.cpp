#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47Flow.h"
#include "S47DevEvents.h"
#include "S47Startup.h"
#include "S47TvProgramme.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "SS47DevMenu.h"

// FIX10-6 (Tom, point 6), -S47DevMenuTest; DEV-MENU-20261203: F10 is a panel at the right edge with a main page of categories, their
// groups and the groups' lines; typing searches every line and shows the search, Enter starts the line found, and the panel opens
// again where it was left with what was used on the main page's first row. Escape goes back one page at a time, and out from the main page.
void FS47FreeformTest::StepDevMenu(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>60){Finish(false,FString::Printf(TEXT("dev menu exceeded its time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI)return;
 const TSharedPtr<SS47DevMenu> Menu=M->DevEvents?M->DevEvents->Menu():nullptr;
 const FString S=Menu.IsValid()?Menu->State():FString(TEXT("closed"));
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);
  if(!Check(M->DevEvents!=nullptr,TEXT("the night has its developer events")))return;
  M->DevEvents->Open();Go(1,.6);return;
 }
 if(Stage==1)
 {
  int32 HowMany=0;{const int32 Cut=S.Find(TEXT("; entries "));if(Cut>0)HowMany=FCString::Atoi(*S.Mid(Cut+10));}
  int32 Rows=0;{const int32 Cut=S.Find(TEXT("; "));if(Cut>0)Rows=FCString::Atoi(*S.Mid(Cut+2));}
  if(!Check(Menu.IsValid()&&S.StartsWith(TEXT("level 0"))&&S.Contains(TEXT("page 'Main'"))&&Rows>=8&&HowMany>=40,FString::Printf(TEXT("F10 opens on the main page of categories (%s)"),*S)))return;
  Shot(TEXT("menu-open"));Go(2,.6);return;
 }
 if(Stage==2)
 {
  if(!Check(Menu.IsValid(),TEXT("the panel is still open")))return;
  Menu->TestType(TEXT("TV signs off now"));
  const FString T=Menu->State();
  if(!Check(T.StartsWith(TEXT("level 3"))&&T.Contains(TEXT("page 'Search'"))&&T.Contains(TEXT("row 'TV: the station signs off now'"))&&T.Contains(TEXT("search 'TV signs off now'")),FString::Printf(TEXT("typing searches every line, in any case, and puts the cursor on the first found (%s)"),*T)))return;
  Go(3,.5);return;
 }
 if(Stage==3){Shot(TEXT("menu-search"));Go(4,.6);return;}
 if(Stage==4)
 {
  if(!Check(Menu.IsValid(),TEXT("the search is still up")))return;
  Menu->TestKey(EKeys::Enter);
  Go(5,1.);return;
 }
 if(Stage==5)
 {
  if(!Check(!Menu.IsValid()||!M->UI->Modal(),TEXT("Enter closes the panel")))return;
  if(!Check(FS47TvProgramme::Air()==FS47TvProgramme::EAir::SignOff,TEXT("and the line found was started: the station signs off")))return;
  M->DevEvents->Open();Go(6,.6);return;
 }
 if(Stage==6)
 {
  if(!Check(Menu.IsValid()&&S.StartsWith(TEXT("level 2"))&&S.Contains(TEXT("page 'Television (T)'"))&&S.Contains(TEXT("row 'TV: the station signs off now'")),FString::Printf(TEXT("opened again it is on the line's own group, with the cursor on it (%s)"),*S)))return;
  Menu->TestKey(EKeys::Escape);
  const FString T=Menu->State();
  if(!Check(T.StartsWith(TEXT("level 1"))&&T.Contains(TEXT("page 'Audio & Radio'"))&&T.Contains(TEXT("row 'Television (T)'")),FString::Printf(TEXT("Escape goes back one page, to the category, on the group it came from (%s)"),*T)))return;
  Go(7,.5);return;
 }
 if(Stage==7){Shot(TEXT("menu-lines"));Go(8,.6);return;}
 if(Stage==8)
 {
  if(!Check(Menu.IsValid(),TEXT("the category is still up")))return;
  Menu->TestKey(EKeys::Escape);
  const FString T=Menu->State();
  if(!Check(T.StartsWith(TEXT("level 0"))&&T.Contains(TEXT("first 'Used last'"))&&T.Contains(TEXT("row 'Audio & Radio'")),FString::Printf(TEXT("and again to the main page, with what was used on top (%s)"),*T)))return;
  Menu->TestKey(EKeys::Home);Menu->TestKey(EKeys::Enter);
  const FString R=Menu->State();
  if(!Check(R.StartsWith(TEXT("level 2"))&&R.Contains(TEXT("page 'Used last'"))&&R.Contains(TEXT("first 'TV: the station signs off now'")),FString::Printf(TEXT("Home and Enter open what was used last, newest first (%s)"),*R)))return;
  Menu->TestKey(EKeys::Escape);
  Menu->TestType(TEXT("zzqx"));
  if(!Check(Menu->State().Contains(TEXT("; 0 rows;")),TEXT("a search that finds nothing says so and starts nothing")))return;
  Go(9,.5);return;
 }
 if(Stage==9){Shot(TEXT("menu-nothing"));Go(10,.5);return;}
 if(Stage==10)
 {
  if(!Check(Menu.IsValid(),TEXT("the empty search is still up")))return;
  Menu->TestKey(EKeys::Enter);Menu->TestKey(EKeys::Escape);
  if(!Check(Menu->State().StartsWith(TEXT("level 0"))&&Menu->State().Contains(TEXT("search ''")),TEXT("Escape clears the search first, back on the page it was typed on")))return;
  Menu->TestKey(EKeys::Escape);Go(11,.5);return;
 }
 if(Stage==11)
 {
  if(!Check(!M->UI->Modal(),TEXT("and then leaves, back to the night")))return;
  Finish(true,TEXT("F10: a panel at the right edge with categories, groups and lines, a search that is shown and finds any words, Enter starts the line found, Escape goes back a page at a time, and the panel opens again where it was left."));
 }
}
