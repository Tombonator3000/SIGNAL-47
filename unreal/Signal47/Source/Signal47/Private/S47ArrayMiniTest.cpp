// ARRAY-MINI-20261120: -S47Freeform -S47FreeformTest -S47ArrayMiniTest. A new worn game; every repair job done by hand in its box, one
// slip in each, a job left half way with a disk restore, the peaking after the movement test, a sabotaged dish's cut feed; a picture of
// each box. The slips and the peaking's drag go in as pointer presses on the drawn box (FS47FreeformWorld::MiniClick: Slate's own hit
// testing), the rest through the game's solver, which presses the same spots (S47ArrayMini::FGame::Auto).
#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47ArrayWear.h"
#include "S47ArrayWork.h"
#include "S47ArrayMini.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47HUD.h"
#include "S47Web.h"
#include "S47Inter.h"
#include "S47Walker.h"
#include "S47Startup.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

namespace S47ArrayMiniTestLocal
{
 struct FAmtState
 {
  int32 Branch=0,Before=0,Expect=0,Group=0,Stock[3]={0,0,0};
  bool bOld=false,bLeft=false,bPeakRestored=false,bMidShot=false,bSlipped[6]={false,false,false,false,false,false};
  double DirectorQuiet=0;
 };
 FAmtState Amt;
 const TCHAR* AmtName(S47ArrayMini::EGame G)
 {
  using S47ArrayMini::EGame;
  return G==EGame::Fuse?TEXT("fuse"):G==EGame::Relay?TEXT("relay"):G==EGame::Splice?TEXT("splice"):G==EGame::Motor?TEXT("motor"):TEXT("peak");
 }
 // the first enabled button of the open panel whose text has Label
 TSharedPtr<SButton> AmtFind(US47Main* M,const FString& Label)
 {
  TSharedPtr<SButton> Found;
  TFunction<void(TSharedRef<SWidget>)> Visit=[&](TSharedRef<SWidget> X)
  {
   if(Found.IsValid())return;
   if(X->GetTypeAsString()==TEXT("SButton"))
   {
    bool bMatch=false;TFunction<void(TSharedRef<SWidget>)> Words=[&](TSharedRef<SWidget> T){if(T->GetTypeAsString()==TEXT("STextBlock")&&StaticCastSharedRef<STextBlock>(T)->GetText().ToString().Contains(Label))bMatch=true;FChildren* Ch=T->GetChildren();for(int32 I=0;Ch&&I<Ch->Num();++I)Words(Ch->GetChildAt(I));};
    Words(X);if(bMatch){Found=StaticCastSharedRef<SButton>(X);return;}
   }
   FChildren* Ch=X->GetChildren();for(int32 I=0;Ch&&I<Ch->Num();++I)Visit(Ch->GetChildAt(I));
  };
  if(const TSharedPtr<SWidget> Modal=M&&M->Hud?M->Hud->ModalWidget():nullptr)Visit(Modal.ToSharedRef());
  return Found;
 }
 bool AmtClick(US47Main* M,const FString& Label){const TSharedPtr<SButton> B=AmtFind(M,Label);if(!B.IsValid()||!B->IsEnabled())return false;B->SimulateClick();return true;}
}

void FS47FreeformTest::StepArrayMini(double Dt)
{
 using namespace S47ArrayMiniTestLocal;
 using S47ArrayMini::EGame;
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>900){Finish(false,FString::Printf(TEXT("array mini journey exceeded its time bound at stage %d"),Stage));return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->Inter||!M->Hud)return;
 auto& F=*M->Freeform;if(!F.Field)return;auto& W=*F.Field;const auto& A=W.ArrayWear();
 // DECLARED fixture: the Director's own faults and events stay out of the count
 if(F.Director&&Age-Amt.DirectorQuiet>1.){Amt.DirectorQuiet=Age;F.Director->Stop();}
 static const TCHAR* Junctions[]={TEXT("S-13"),TEXT("S-16"),TEXT("S-14"),TEXT("S-17")};
 IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.MiniGames"));
 auto Approach=[&](const TCHAR* Id)
 {
  M->UI->Close(true);const FVector T=W.InteractionPoint(FString(TEXT("field:"))+Id);M->Player->Place(T.X+1.6,T.Z+.8,0);
  const FVector D=T-FVector(T.X+1.6,M->Player->FloorY+M->Player->Eye,T.Z+.8);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 };
 auto Use=[&](const TCHAR* Id)
 {
  const FString Want=FString(TEXT("field:"))+Id;const FString Pick=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
  if(!Check(Pick==Want&&bool(M->Player->OnUse),TEXT("actual physical eye-ray selects ")+Want+TEXT("; got ")+Pick))return false;
  M->Player->OnUse(Want);return true;
 };
 auto Snap=[&](const FString& Name){FScreenshotRequest::RequestScreenshot(Root/(Name+TEXT(".png")),true,false);};
 const bool bModal=M->Hud->ModalWidget().IsValid();
 S47ArrayMini::FGame* G=W.MiniGame();
 const int32 B=FMath::Clamp(Amt.Branch,0,3);const FS47ArrayWear::FBranch& Br=FS47ArrayWear::Branches()[B];const TCHAR* Jn=Junctions[B];
 // the part the branch takes next, and how many of that kind are still to fit
 const auto NextPart=[&](int32& Left)
 {
  int32 Index=A.Swapped;Left=0;
  for(const auto& N:Br.Needs){if(Index<N.Count){Left=N.Count-Index;return FString(N.Item);}Index-=N.Count;}
  return FString();
 };
 switch(Stage)
 {
 case 0:
  if(Age<3)return;M->UI->Close(true);
  W.SkipFaultToday(); // DECLARED fixture: no scheduled ordinary fault today
  if(IConsoleVariable* Q=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair")))Q->Set(0,ECVF_SetByCode); // QUICK-REPAIR-20261124: this walks the stepwise cabinet (the panels and the jobs by hand); the one-go repair is tested in S47ServiceArrayTest and the array wear journey
  if(!Check(Cv&&S47ArrayMini::On(),TEXT("s47.array.MiniGames exists and is 1 by default")))return;
  if(!Check(A.bActive&&F.AvailableDishCount()==12&&W.InventoryCount(TEXT("fuse"))>=2,TEXT("a new game starts on twelve of twenty-seven antennas, with fuses in stock")))return;
  Check(true,TEXT("DECLARED fixture: relays, splice and motor placed in stock; player placed at each junction; the shop and workshop routes are tested separately"));
  Amt=FAmtState();Amt.Stock[0]=W.InventoryCount(TEXT("relay"));Amt.Stock[1]=W.InventoryCount(TEXT("splice_kit"));Amt.Stock[2]=W.InventoryCount(TEXT("drive_motor"));
  W.AddItem(TEXT("relay"),3);W.AddItem(TEXT("splice_kit"),1);W.AddItem(TEXT("drive_motor"),1);
  Go(10,.2);return;
 case 10:Approach(Jn);Go(11,.6);return;
 case 11:if(!Use(Jn))return;Go(12,.5);return;
 case 12:
  if(!Check(AmtClick(M,TEXT("Open the junction box")),FString(TEXT("actual button opens the junction box of "))+Br.Id))return;
  Go(13,.3);return;
 case 13:
  if(A.Job!=Br.Id||A.Step!=2)return; // the box opening
  if(!bModal){if(!Use(Jn))return;Hold=.5;return;}
  if(B==0&&!Amt.bOld){Cv->Set(0);M->UI->Close(true);Go(14,.3);return;}
  Go(20,.2);return;
 // ---- the switch at 0: the timed button of before ----
 case 14:if(!Use(Jn))return;Go(15,.5);return;
 case 15:
  Amt.Before=W.InventoryCount(TEXT("fuse"));
  if(!Check(AmtFind(M,TEXT("Swap in a")).IsValid()&&!AmtFind(M,TEXT("Work on the")).IsValid(),TEXT("s47.array.MiniGames 0: the panel offers the timed swap, as before")))return;
  if(!Check(AmtClick(M,TEXT("Swap in a"))&&A.Step==3&&!W.MiniGame(),TEXT("s47.array.MiniGames 0: the swap is the timer, no box is drawn")))return;
  Go(16,.3);return;
 case 16:
  if(A.Step!=2)return;
  if(!Check(A.Swapped==1&&W.InventoryCount(TEXT("fuse"))==Amt.Before-1,TEXT("s47.array.MiniGames 0: one fuse fitted and spent by the timer")))return;
  Cv->Set(1);Amt.bOld=true;M->UI->Close(true);Go(17,.3);return;
 case 17:if(!Use(Jn))return;Go(20,.5);return;
 // ---- the parts, by hand ----
 case 20:
 {
  if(A.Swapped>=A.NeedUnits(Br.Id)){Go(40,.2);return;}
  if(!bModal){if(!Use(Jn))return;Hold=.5;return;}
  int32 Left=0;const FString Part=NextPart(Left);const EGame Want=S47ArrayMini::GameFor(Part);
  static const TCHAR* const Labels[]={TEXT(""),TEXT("Work on the control fuses"),TEXT("Work on the command relays"),TEXT("Splice the feed cable"),TEXT("Change the drive motor")};
  if(!Check(AmtClick(M,Labels[int32(Want)]),FString::Printf(TEXT("actual button \"%s\" at %s"),Labels[int32(Want)],Jn)))return;
  G=W.MiniGame();
  if(!Check(G&&W.MiniKind()==1&&G->Game==Want&&G->Units==(Want==EGame::Fuse||Want==EGame::Relay?Left:1)&&A.Step==2,FString::Printf(TEXT("the %s job opens in the box with %d to fit; nothing is spent yet"),AmtName(Want),Left)))return;
  if(!Check(G->bPhoto,TEXT("the job is on the photograph of the cabinet (s47.array.MiniLook 1, its pictures loaded from /Game/Signal47/ArrayMini)")))return;
  Amt.Before=W.InventoryCount(Part);Amt.Expect=G->Units;Amt.Group=A.Swapped;Amt.bMidShot=false;
  Go(21,.9);return;
 }
 case 21:if(!G){Finish(false,TEXT("the box closed by itself"));return;}Snap(FString(TEXT("mini-"))+AmtName(G->Game)+TEXT("-start"));Go(22,.5);return;
 case 22:
 {
  if(!G){Finish(false,TEXT("the box closed by itself"));return;}
  if(!W.MiniSettled())return; // CABINET-ZOOM-20261127: the camera still on its way to the cabinet's face
  if(Amt.bSlipped[int32(G->Game)]){Go(24,.1);return;}
  Amt.bSlipped[int32(G->Game)]=true;
  // one slip, as pointer presses on the drawn box
  bool bHit=true;const auto PressAt=[&](int32 Spot){bHit&=W.MiniClick(G->BoxOf(Spot).GetCenter());};
  int32 SlipLeft=0;const FString SlipPart=NextPart(SlipLeft);
  bool bLoud=true;const double ClockWas=F.Clock();
  if(G->Game==EGame::Fuse){int32 Good=0;for(int32 I=0;I<6;++I)if(G->Fuse[I]==0){Good=I;break;}PressAt(S47ArrayMini::FuseTester);PressAt(Good);const bool bLit=G->bLampLit;PressAt(S47ArrayMini::FuseHand);PressAt(Good);bHit&=bLit;}
  else if(G->Game==EGame::Relay)PressAt(1);
  else if(G->Game==EGame::Splice){for(int32 I=0;I<4;++I){PressAt(I);PressAt(4+I);PressAt(S47ArrayMini::SpliceJoint+I);}PressAt(S47ArrayMini::SplicePower);}
  else if(G->Game==EGame::Motor){PressAt(0);PressAt(1);bLoud=false;}
  if(!Check(bHit&&G->Fails==1&&G->Lock>.5&&(!bLoud||G->Flash>.5)&&G->Fitted==0&&W.InventoryCount(SlipPart)==Amt.Before&&A.Swapped==Amt.Group,
   FString::Printf(TEXT("%s: a slip through the pointer costs time (%.1f s) and fits nothing%s"),AmtName(G->Game),G->Lock,bLoud?TEXT("; it arcs"):TEXT("; the motor binds"))))return;
  if(!Check(F.Clock()>ClockWas+1.,FString::Printf(TEXT("%s: the slip costs the night's clock too (%.0f s of the night for %.1f s lost)"),AmtName(G->Game),F.Clock()-ClockWas,G->Lock)))return;
  Go(23,.12);return;
 }
 case 23:if(G)Snap(FString(TEXT("mini-"))+AmtName(G->Game)+TEXT("-slip"));Go(24,.5);return;
 case 24:
 {
  if(!G){Finish(false,TEXT("the box closed before the job was done"));return;}
  if(G->Lock>0||!W.MiniSettled())return;
  // a picture half way: the relay in the hand, the crank turning
  if(!Amt.bMidShot&&((G->Game==EGame::Relay&&G->bHand)||(G->Game==EGame::Motor&&G->Phase==2&&G->Held<0&&G->Shaft>250))){Amt.bMidShot=true;Snap(FString(TEXT("mini-"))+AmtName(G->Game)+TEXT("-mid"));Hold=.4;return;}
  // Round 2: a relay seated with the breaker off is not counted or spent; the breaker thrown ON (a pointer press on it) counts it
  if(B==1&&!Amt.bLeft&&G->Game==EGame::Relay&&G->Units==2&&G->Sock[0]==4&&G->Sock[1]<3&&!G->bBreaker)
  {
   const bool bWaits=G->Fitted==0&&A.Swapped==Amt.Group&&W.InventoryCount(TEXT("relay"))==Amt.Before;
   const bool bHit=W.MiniClick(G->BoxOf(S47ArrayMini::RelayBreaker).GetCenter());
   if(!Check(bWaits&&bHit&&G->bBreaker&&G->Fitted==1&&A.Swapped==Amt.Group+1&&W.InventoryCount(TEXT("relay"))==Amt.Before-1&&!G->Done(),TEXT("relay: seated with the breaker off it is not counted and not spent; the breaker ON counts it (one of two)")))return;
   Hold=.5;return;
  }
  // the east branch: one relay in, then the job is left (Close) and the game restored from disk
  if(B==1&&!Amt.bLeft&&G->Game==EGame::Relay&&G->Fitted==1&&!G->Done()){Amt.bLeft=true;M->UI->Close();Go(30,.5);return;}
  if(!G->Done()){G->Auto();Hold=G->Held>=0?.03:.12;return;}
  if(!Check(G->Fitted==Amt.Expect&&A.Swapped==Amt.Group+Amt.Expect,FString::Printf(TEXT("%s done by hand: %d fitted, each spent and counted as it went in (%d of %d)"),AmtName(G->Game),G->Fitted,A.Swapped,A.NeedUnits(Br.Id))))return;
  Go(25,.35);return;
 }
 case 25:if(G)Snap(FString(TEXT("mini-"))+AmtName(G->Game)+TEXT("-done"));Go(26,1.4);return;
 case 26:
  if(!Check(!W.MiniGame()&&bModal,TEXT("the box closes by itself when the job is done and the junction's panel is back")))return;
  Go(20,.3);return;
 case 30:
  if(!Check(!W.MiniGame()&&A.Job==Br.Id&&A.Step==2&&A.Swapped==1&&W.InventoryCount(TEXT("relay"))==Amt.Before-1,TEXT("a job left half way keeps what was fitted (one relay in, one spent) and drops the rest")))return;
  if(!Restore(TEXT("mini-left-half")))return;
  Go(31,.8);return;
 case 31:
  if(!Check(A.Job==Br.Id&&A.Step==2&&A.Swapped==1&&!W.MiniGame(),TEXT("the half-done job survives a disk restore: box open, one relay fitted")))return;
  Approach(Jn);Go(32,.6);return;
 case 32:if(!Use(Jn))return;Go(20,.5);return;
 // ---- close, the movement test, the peaking ----
 case 40:
  if(!bModal){if(!Use(Jn))return;Hold=.5;return;}
  if(!Check(AmtClick(M,TEXT("Close the box and run")),TEXT("close the box and run the movement test")))return;
  Go(41,.3);return;
 case 41:
  if(A.Step!=6)return; // closing, the dishes slewing up
  if(!Check(A.Job==Br.Id&&!A.IsRestored(Br.Id),TEXT("after the movement test the branch waits to be peaked: not in service yet")))return;
  if(B==0&&!Amt.bPeakRestored){Amt.bPeakRestored=true;if(!Restore(TEXT("mini-peaking")))return;Go(42,.8);return;}
  Go(43,.3);return;
 case 42:
  if(!Check(A.Job==Br.Id&&A.Step==6&&!A.IsRestored(Br.Id),TEXT("the peaking still to do survives a disk restore")))return;
  Approach(Jn);Go(43,.6);return;
 case 43:
  if(!bModal){if(!Use(Jn))return;Hold=.6;return;}
  if(!Check(AmtClick(M,TEXT("Peak the branch")),TEXT("actual button \"Peak the branch on the signal meter\"")))return;
  G=W.MiniGame();
  if(!Check(G&&W.MiniKind()==2&&G->Game==EGame::Peak&&!G->InBand()&&G->Signal()<.5,TEXT("the meter opens off the peak")))return;
  Go(44,.9);return;
 case 44:if(B==0)Snap(TEXT("mini-peak-start"));Go(45,.5);return;
 case 45:
  if(!G){Finish(false,TEXT("the meter closed by itself"));return;}
  if(!W.MiniSettled())return; // CABINET-ZOOM-20261127
  if(!Check(!G->Done()&&G->HoldFor==0,TEXT("off the peak nothing locks")))return;
  // the trim dragged onto the peak: a pointer press on the track where the peak is
  if(!Check(W.MiniClick(G->TrackPoint(G->Peak))&&G->InBand(),TEXT("a press on the trim's track puts it on the peak")))return;
  Go(46,.9);return;
 case 46:
  if(G&&!Check(G->HoldFor>.5&&!G->Done(),TEXT("in the green the hold fills, and one second is not enough")))return;
  if(B==0)Snap(TEXT("mini-peak-hold"));Go(47,.4);return;
 case 47:
 {
  if(!A.IsRestored(Br.Id))return; // two seconds held, the lock, the box closing
  static const int32 Expect[]={15,19,23,27};
  if(!Check(!W.MiniGame()&&A.Job.IsEmpty()&&F.AvailableDishCount()==Expect[B],FString::Printf(TEXT("%s peaked and back in service: %d antennas"),Br.Id,Expect[B])))return;
  ++Amt.Branch;Go(Amt.Branch<4?10:57,.5);return;
 }
 // ---- Round 2: the look's switch: 0 is the drawn box of round 1 (the F10 practice job, nothing spent) ----
 case 57:
 {
  IConsoleVariable* Look=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.MiniLook"));
  if(!Check(Look&&S47ArrayMini::Photo(),TEXT("s47.array.MiniLook exists and is 1 by default")))return;
  Look->Set(0);M->UI->Close(true);
  if(!Check(W.DevMini(EGame::Fuse)&&W.MiniGame()&&!W.MiniGame()->bPhoto,TEXT("s47.array.MiniLook 0: the job opens as the drawn box of round 1")))return;
  Go(58,.9);return;
 }
 case 58:Snap(TEXT("mini-look0-fuse"));Go(59,.5);return;
 case 59:
  if(IConsoleVariable* Look=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.MiniLook")))Look->Set(1);
  M->UI->Close(true);Go(60,.5);return;
 // ---- a sabotaged dish: the cut feed twisted back by hand, then its fuse ----
 case 60:
  if(!Check(A.DownCount()==0&&W.InventoryCount(TEXT("relay"))==Amt.Stock[0]&&W.InventoryCount(TEXT("splice_kit"))==Amt.Stock[1]&&W.InventoryCount(TEXT("drive_motor"))==Amt.Stock[2],FString::Printf(TEXT("the whole array is back, and exactly the parts placed in stock went into it (left: relays %d, splices %d, motors %d, as at the start)"),W.InventoryCount(TEXT("relay")),W.InventoryCount(TEXT("splice_kit")),W.InventoryCount(TEXT("drive_motor")))))return;
  W.AddItem(TEXT("fuse"),1);Amt.Before=W.InventoryCount(TEXT("fuse"));
  if(!Check(W.TriggerServiceFault(false,TEXT("S-07"),S47ArrayWork::EFault::NoPower,true)&&W.ServiceSabotaged(),TEXT("DECLARED fixture: S-07 sabotaged, its feed cut (NO POWER)")))return;
  Approach(TEXT("S-07"));Go(61,.8);return;
 case 61:
  // DECLARED: the production use callback at the cabinet, without the aim check (the forced hatch stands in the ray)
  if(M->Player->OnUse)M->Player->OnUse(TEXT("field:S-07"));
  if(!Check(W.ServiceStage()==4,FString::Printf(TEXT("the use at S-07's cabinet opens the forced hatch (stage %d)"),W.ServiceStage())))return;
  Go(62,.6);return;
 case 62:
  M->UI->Close(true);if(M->Player->OnUse)M->Player->OnUse(TEXT("field:S-07"));
  G=W.MiniGame();
  if(S47ArrayWork::Sabotage()){if(!Check(G&&W.MiniKind()==4&&G->Game==EGame::Splice&&!G->bNeedsPart,TEXT("a sabotaged feed: the cut ends are joined by hand first, and take no part")))return;}
  else if(!Check(G&&W.MiniKind()==3&&G->Game==EGame::Fuse,TEXT("a NO POWER work order: its fuse by hand")))return;
  Go(63,.9);return;
 case 63:Snap(TEXT("mini-service-cut-feed"));Go(64,.5);return;
 case 64:
  if(!G){Hold=.2;if(W.ServiceStage()==5){Go(65,.2);}return;}
  if(G->Lock>0)return;
  if(!G->Done()){G->Auto();Hold=.12;return;}
  if(W.MiniKind()==3&&!Check(W.ServiceStage()==5&&W.InventoryCount(TEXT("fuse"))==Amt.Before-1,TEXT("the work order's fuse fitted by hand and spent; the hatch is ready to close")))return;
  Hold=1.3;return; // the box closes; after the cut feed the fuse's box opens by itself
 case 65:
  if(!Check(!W.MiniGame()&&W.ServiceStage()==5&&W.InventoryCount(TEXT("fuse"))==Amt.Before-1,TEXT("the cut feed twisted back, then the fuse: one fuse spent, the work order at close-and-test")))return;
  Finish(true,TEXT("Four branches repaired by hand in their boxes (fuses, relays, splice, drive motor and its relay), a slip in each job through pointer presses, the timed button with the switch at 0, a job left half way and restored from disk, the movement test and the peaking on the meter with a restore before it, and a sabotaged dish's cut feed and fuse. Declared stock and placement; the jobs' right steps by the solver, not a human hand."));return;
 default:Finish(false,FString::Printf(TEXT("unknown stage %d"),Stage));return;
 }
}
