#include "S47FreeformTest.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47ArrayWear.h"
#include "S47ArrayWork.h"
#include "S47ArrayMini.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "S47Image.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderingThread.h"
#include "Misc/FileHelper.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "S47Flashlight.h"
#include "S47Night.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47HUD.h"
#include "S47Web.h"
#include "S47Inter.h"
#include "S47Walker.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"

// A new Freeform game on the worn station, restored branch by branch to a whole array.
void FS47FreeformTest::StepArrayWear(double Dt)
{
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(Age>780){Finish(false,TEXT("array wear journey exceeded its time bound"));return;} // ARRAY-WORK-20261120: the repairs in steps take 30 to 60 s each
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->Inter)return;
 auto& F=*M->Freeform;if(!F.Field)return;auto& W=*F.Field;const auto& A=W.ArrayWear();
 // ARRAY-WORK-20261120: DECLARED fixture: the repairs in steps take game minutes; the Director's own faults (s03_failure) stay out of the count
 static double DirectorQuiet=0;if(F.Director&&Age-DirectorQuiet>1.){DirectorQuiet=Age;F.Director->Stop();}
 auto Dish=[&](const TCHAR* Id){for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==Id)return I;return -1;};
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
 auto Click=[&](const FString& Label)
 {
  TArray<TSharedRef<SButton>> Found;
  TFunction<void(TSharedRef<SWidget>)> Visit=[&](TSharedRef<SWidget> X)
  {
   if(X->GetTypeAsString()==TEXT("SButton"))
   {
    bool Match=false;TFunction<void(TSharedRef<SWidget>)> Text=[&](TSharedRef<SWidget> T){if(T->GetTypeAsString()==TEXT("STextBlock")&&StaticCastSharedRef<STextBlock>(T)->GetText().ToString().Contains(Label))Match=true;FChildren* Ch=T->GetChildren();for(int32 I=0;Ch&&I<Ch->Num();++I)Text(Ch->GetChildAt(I));};
    Text(X);if(Match)Found.AddUnique(StaticCastSharedRef<SButton>(X));
   }
   FChildren* Ch=X->GetChildren();for(int32 I=0;Ch&&I<Ch->Num();++I)Visit(Ch->GetChildAt(I));
  };
  if(auto Modal=M->Hud?M->Hud->ModalWidget():nullptr)Visit(Modal.ToSharedRef());
  // D45-20261110: a terminal page is drawn on the CRT's glass, in its own window
  if(F.TerminalOnGlass()&&FSlateApplication::IsInitialized())FSlateApplication::Get().ForEachUser([&](FSlateUser& User)
  {auto Widget=User.GetFocusedWidget();if(!Widget)return;while(auto Parent=Widget->GetParentWidget())Widget=Parent;Visit(Widget.ToSharedRef());},true);
  if(Found.Num()<1||!Found[0]->IsEnabled())return false;Found[0]->SimulateClick();return true;
 };
 auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Root/Name,true,false);};
 static const TCHAR* Junctions[]={TEXT("S-13"),TEXT("S-16"),TEXT("S-14"),TEXT("S-17")};
 const int32 B=Stage>=100?(Stage-100)/10:0;const int32 Sub=Stage>=100?(Stage-100)%10:0;
 // QUICK-REPAIR-20261124: the west, east and centre branches walk the panels and steps (s47.loop.QuickRepair 0); the far branch is done in
 // one go when the switch was on at the start (else stepwise too)
 static bool bQuickAfter=false;static IConsoleVariable* const QuickCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair"));
 const bool bQuickLeg=bQuickAfter&&Stage>=100&&B==3;
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);
  if(QuickCv){bQuickAfter=QuickCv->GetInt()!=0;QuickCv->Set(0,ECVF_SetByCode);}
  W.SkipFaultToday(); // ARRAY-WORK-20261120: DECLARED fixture: the repairs in steps take game time; no scheduled ordinary fault today
  if(!Check(A.bActive&&F.AvailableDishCount()==12,TEXT("a new game starts on twelve of twenty-seven antennas")))return;
  if(!Check(FMath::IsNearlyEqual(F.ArrayMeasurementRate(),FS47ArrayWear::RateForCount(12))&&F.ArrayMeasurementRate()>.45&&F.ArrayMeasurementRate()<.55,TEXT("twelve antennas measure slowly but not unbearably")))return;
  if(!Check(!M->Web->DishRemoteAvailable(Dish(TEXT("S-27")))&&M->Web->DishRemoteAvailable(Dish(TEXT("S-03")))&&M->Web->DishEl(Dish(TEXT("S-27")))<15,TEXT("outer antennas are out of service and parked low; S-03 still works")))return;
  if(!Check(!W.TriggerServiceFault(false,TEXT("S-27")),TEXT("an antenna already out of service cannot take a second fault")))return;
  if(!Check(W.InventoryCount(TEXT("fuse"))==3&&W.BranchNeeds(*FS47ArrayWear::Branch(TEXT("west"))).IsEmpty(),TEXT("the first repair is possible from the station's own stock")))return;
  // ARRAY-WORK-20261120: on the worn start only the core's cone is heard; the branch sectors are deaf; the east branch hangs skewed
  if(S47ArrayWork::Sectors()&&!Check(!W.SkyHeard(270)&&!W.SkyHeard(90)&&!W.SkyHeard(180)&&W.SkyHeard(26)&&S47ArrayWork::CoreDishes().Contains(W.HeardBy(26,3)),TEXT("ARRAY-WORK: twelve antennas hear only the core's cone round 026")))return;
  if(S47ArrayWork::Faults()&&!Check(FMath::Abs(M->Web->DishEl(Dish(TEXT("S-16")))-M->Web->DishEl(Dish(TEXT("S-03"))))>=14.&&W.DishStatus(TEXT("S-16"))==TEXT("SKEWED")&&W.DishStatus(TEXT("S-17"))==TEXT("NO DRIVE")&&W.DishStatus(TEXT("S-13"))==TEXT("NO POWER")&&!W.AlarmLive(),
   TEXT("ARRAY-WORK: the east branch hangs skewed, the far branch reads NO DRIVE, the west NO POWER, and no alarm for the fifteen worn at the start")))return;
  bool Pointed=F.Jobs().Num()>0;for(const auto& J:F.Jobs())Pointed&=!F.JobLocation(J).Contains(TEXT("ARRAY STATUS"));
  if(!Check(Pointed,TEXT("working on twelve antennas does not send job locations to ARRAY STATUS")))return;
  Approach(Junctions[0]);Go(5,.8);return;
 }
 if(Stage==5){Shot(TEXT("wear-parked-antenna.png"));Go(500,.5);return;}
 // ARRAY-WORK-20261120: the east branch's skewed dishes from beside S-20, looking past it to S-16
 if(Stage==500)
 {
  // a skewed east dish (S-16) beside a healthy core one (S-09), both about 80 m off, from the side of the field
  const int32 Bd=Dish(TEXT("S-16")),Ok=Dish(TEXT("S-09"));if(Bd<0||Ok<0){Go(6,.1);return;}
  const FVector2D Mid((M->Web->DishX(Bd)+M->Web->DishX(Ok))*.5,(M->Web->DishZ(Bd)+M->Web->DishZ(Ok))*.5),Across(M->Web->DishX(Bd)-M->Web->DishX(Ok),M->Web->DishZ(Bd)-M->Web->DishZ(Ok));
  // 30 m out from S-16 on the line from S-09 through it: the skewed dish large, the healthy one behind it
  const FVector2D From=FVector2D(M->Web->DishX(Bd),M->Web->DishZ(Bd))+Across.GetSafeNormal()*30.+FVector2D(Across.Y,-Across.X).GetSafeNormal()*6.;M->Player->Place(From.X,From.Y,0);
  const FVector To((M->Web->DishX(Bd)*2+Mid.X)/3.,7.,(M->Web->DishZ(Bd)*2+Mid.Y)/3.);const FVector D=To-FVector(From.X,M->Player->FloorY+M->Player->Eye,From.Y);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());Go(501,1.0);return;
 }
 if(Stage==501){Shot(TEXT("array-skewed-east-branch.png"));Go(6,.5);return;}
 if(Stage==6){M->UI->Close(true);const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(P.X+1.,P.Z,PI/2);Go(7,.6);return;}
 if(Stage==7){if(M->Player->OnUse)M->Player->OnUse(TEXT("opsTerminal"));Go(70,2.2);return;}
 if(Stage==70){F.OpenServiceGuide();Go(71,1.0);return;}
 if(Stage==71){Shot(TEXT("wear-ops-table.png"));Go(72,.6);return;}
 // D45-20261110 (Tom: the player picks which branch is mended next): MAINTENANCE on the array PC, the station goal and the field lamps
 if(Stage==72){M->UI->Close(true);const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(P.X,P.Z+1.1,0);F.Use(TEXT("crtLeft"));Go(73,1.2);return;}
 if(Stage==73){if(!Check(Click(TEXT("MAINTENANCE")),TEXT("the array PC has a MAINTENANCE tab")))return;Go(74,.6);return;}
 if(Stage==74)
 {
  if(!Check(A.NextBranch()==FS47ArrayWear::Branch(TEXT("west"))&&A.Ordered().Num()==4,TEXT("an untouched plan is the table order: the west branch is next")))return;
  if(!Check(Click(TEXT("FAR BRANCH")),TEXT("the far branch's row can be picked on MAINTENANCE")))return;Go(75,.4);return;
 }
 if(Stage==75)
 {
  if(!Check(Click(TEXT("MAKE THIS NEXT")),TEXT("MAKE THIS NEXT on the picked branch")))return;
  if(!Check(A.NextBranch()==FS47ArrayWear::Branch(TEXT("far"))&&F.StationGoalLine().Contains(TEXT("FAR BRANCH")),TEXT("the player's pick is the station goal")))return;
  const int32 Far=Dish(TEXT("S-17")),West=Dish(TEXT("S-13")),Whole=Dish(TEXT("S-03"));
  const int32 DeadWest=S47ArrayWork::Faults()?4:1; // ARRAY-WORK-20261120: NO POWER, a dead pilot
  if(!Check(W.PilotState(Far)==3&&W.PilotState(West)==DeadWest&&W.PilotState(Whole)==0,FString::Printf(TEXT("cabinet pilots: the next one blinks red, other dead ones are red, a working one green (S-17 %d, S-13 %d, S-03 %d)"),W.PilotState(Far),W.PilotState(West),W.PilotState(Whole))))return;
  if(!Check(F.TerminalLines(0).ContainsByPredicate([](const FString& Line){return Line.StartsWith(TEXT("MAINTENANCE /"))&&Line.EndsWith(TEXT("NEXT S-17"));}),TEXT("the array PC's glass names the player's pick")))return;
  Go(76,.6);return;
 }
 if(Stage==76){Shot(TEXT("wear-maintenance.png"));if(!Restore(TEXT("wear-plan")))return;Go(77,.6);return;}
 if(Stage==77)
 {
  if(!Check(A.NextBranch()==FS47ArrayWear::Branch(TEXT("far"))&&A.Ordered().Num()==4&&A.Ordered()[1]==FS47ArrayWear::Branch(TEXT("west")),TEXT("the operator's order survives a disk restore")))return;
  Go(8,.2);return;
 }
 if(Stage==8){M->UI->Close(true);Go(100,.3);return;}
 if(Stage>=100&&B<4)
 {
  const FS47ArrayWear::FBranch& Br=FS47ArrayWear::Branches()[B];const int32 Before=27-A.DownCount();
  if(Sub==0)
  {
   if(B==1)Check(true,TEXT("DECLARED fixture: relays, splice and motor placed in stock from here; the shop and workshop routes are tested separately"));
   if(B>=1)for(const auto& N:Br.Needs)W.AddItem(N.Item,N.Count);
   if(bQuickLeg&&QuickCv)QuickCv->Set(1,ECVF_SetByCode);
   Approach(Junctions[B]);Go(Stage+1,.5);return;
  }
  if(Sub==1&&bQuickLeg)
  {
   // QUICK-REPAIR: one E at the junction opens the drawn box straight on the short job for the parts in the pouch (motor, then relay)
   if(!Use(Junctions[B]))return;
   const S47ArrayMini::FGame* Mg=W.MiniGame();
   if(!Check(A.Job==Br.Id&&Mg&&Mg->Steps==S47ArrayWork::RepairSteps()&&Mg->Game==S47ArrayMini::EGame::Motor&&W.MiniRunsClock(),TEXT("QUICK-REPAIR: one E at the far junction opens the box on the drive motor's short job, no menu before it")))return;
   Go(Stage+3,.4);return;
  }
  if(Sub==1){if(!Use(Junctions[B]))return;Go(Stage+1,.4);return;}
  if(Sub==2)
  {
   if(B==0)Shot(TEXT("wear-branch-panel.png"));Go(Stage+1,.4);return;
  }
  if(Sub==3&&S47ArrayWork::Steps())
  {
   // ARRAY-WORK-20261120: the job in steps at the cabinet: open the box, swap each part (spent as it is fitted), close, the test slew
   if(!Check(Click(TEXT("Open the junction box")),TEXT("ARRAY-WORK: actual button opens the junction box of ")+FString(Br.Id)))return;
   if(!Check(A.Job==Br.Id&&A.Step==1&&!A.IsRestored(Br.Id),TEXT("ARRAY-WORK: nothing is restored or spent when the box is opened")))return;
   if(B==0){if(!Restore(TEXT("wear-mid-repair")))return;Approach(Junctions[0]);}
   Go(Stage+2,.2);return;
  }
  if(Sub==5)
  {
   // the panel comes back as each step ends; after a restore it is opened with E at the junction
   if(A.Job!=Br.Id){Go(Stage-1,.1);return;}
   // ARRAY-MINI-20261120: a job in hand in the box is done by the game's own solver, through the same presses a pointer makes
   if(S47ArrayMini::FGame* Mg=W.MiniGame()){if(Mg->Lock<=0&&!Mg->Done())Mg->Auto();Hold=Mg->Held>=0?.03:.1;return;}
   if(A.Step!=2)return;
   if(!(M->Hud&&M->Hud->ModalWidget().IsValid())){if(!Use(Junctions[B]))return;return;}
   if(A.Swapped<A.NeedUnits(Br.Id))
   {
    const int32 Was=A.Swapped;bool bWork=false;
    if(S47ArrayMini::On()){for(const TCHAR* Work:{TEXT("Work on the control fuses"),TEXT("Work on the command relays"),TEXT("Splice the feed cable"),TEXT("Change the drive motor")})if(!bWork)bWork=Click(Work);}
    else bWork=Click(TEXT("Swap in a"));
    if(!Check(bWork&&(!S47ArrayMini::On()||W.MiniGame()),FString::Printf(TEXT("ARRAY-WORK: swap the part %d of %d at %s%s"),Was+1,A.NeedUnits(Br.Id),Br.Junction,S47ArrayMini::On()?TEXT(" (by hand in the box)"):TEXT(""))))return;
    Hold=.3;return;
   }
   static bool bOpenShot=false;if(B==0&&!bOpenShot){bOpenShot=true;Shot(TEXT("array-branch-open-box.png"));Hold=.5;return;} // the frame before the click
   if(!Check(Click(TEXT("Close the box and run")),TEXT("ARRAY-WORK: close the box and run the movement test")))return;
   Go(Stage-1,.2);return;
  }
  if(Sub==3)
  {
   if(!Check(Click(TEXT("Repair and test")),TEXT("actual repair button starts ")+FString(Br.Id)))return;
   if(!Check(!A.Job.IsEmpty()&&!A.IsRestored(Br.Id),TEXT("nothing is restored or spent until the test finishes")))return;
   if(B==0){if(!Restore(TEXT("wear-mid-repair")))return;Approach(Junctions[0]);}
   Go(Stage+1,.2);return;
  }
  if(Sub==4)
  {
   // ARRAY-MINI-20261120: after the movement test the branch is peaked on the meter at the cabinet
   if(S47ArrayMini::On()&&A.Job==Br.Id&&A.Step==6)
   {
    if(S47ArrayMini::FGame* Mg=W.MiniGame()){if(!Mg->Done())Mg->Auto();Hold=.1;return;}
    if(!(M->Hud&&M->Hud->ModalWidget().IsValid())){if(!Use(Junctions[B]))return;Hold=.5;return;}
    if(!Check(Click(TEXT("Peak the branch")),TEXT("ARRAY-MINI: the branch is peaked on the meter after the movement test")))return;
    Hold=.3;return;
   }
   if(bQuickLeg)
   {
    // QUICK-REPAIR: the steps in the box as a hand does them; the box moves on to the relay by itself; no other panel, no peaking
    if(S47ArrayMini::FGame* Mg=W.MiniGame()){if(!Check(Mg->Steps>0&&A.Step!=6,TEXT("QUICK-REPAIR: only the short job's box during the far branch's job")))return;if(!Mg->bWorking)Mg->Auto();Hold=.1;return;}
    if(W.HandWaits()){if(!Use(Junctions[B]))return;Hold=.3;return;}
    if(!A.Job.IsEmpty()){if(!Check(!(M->Hud&&M->Hud->ModalWidget().IsValid())&&A.Step!=6,TEXT("QUICK-REPAIR: no panel and no peaking after the box closes")))return;return;}
   }
   if(!A.Job.IsEmpty()){if(S47ArrayWork::Steps()&&A.Step==2)Go(Stage+1,.1);return;}
   static const int32 Expect[]={15,19,23,27};
   if(!Check(A.IsRestored(Br.Id)&&F.AvailableDishCount()==Expect[B],FString::Printf(TEXT("%s back in service: %d antennas"),Br.Id,Expect[B])))return;
   if(B==0&&!Check(W.InventoryCount(TEXT("fuse"))==1,TEXT("the repair spent exactly its two fuses, after surviving a disk restore")))return;
   if(!Check(M->Web->DishRemoteAvailable(Dish(Br.Dishes[0])),TEXT("repaired antennas answer remote control again")))return;
   Go(100+(B+1)*10,.3);if(B==3)Go(50,.3);return;
  }
 }
 if(Stage==50)
 {
  if(!Check(A.DownCount()==0&&!A.NextBranch()&&FMath::IsNearlyEqual(F.ArrayMeasurementRate(),1.)&&F.HasFinding(TEXT("service-branch-far")),TEXT("whole array measures at full rate and the repairs are on record")))return;
  if(!Check(W.SkyHeard(270)&&W.SkyHeard(90)&&W.SkyHeard(180)&&W.SkyHeard(0)&&W.RepairedDishes().Num()==15&&!W.AlarmLive(),TEXT("ARRAY-WORK: the whole array hears every sector; the fifteen are the player's; no alarm for repairs")))return;
  if(!Restore(TEXT("wear-whole")))return;Go(51,.4);return;
 }
 if(Stage==51)
 {
  if(!Check(A.bActive&&A.DownCount()==0&&F.AvailableDishCount()==27,TEXT("restored array survives a second disk restore")))return;
  Go(52,.1);return;
 }
 // ARRAY-WORK-20261120: a dish sabotaged at night: sparks and the trace, the alarm, Save/Continue, the array PC's list and its acknowledge
 if(Stage==52)
 {
  F.TestAdvance(FMath::Fmod(23*3600.-FMath::Fmod(F.Clock(),86400.)+86400.,86400.));W.SkipFaultToday();if(F.Director)F.Director->Stop(); // the night's own events stay out of this fixture
  Go(53,1.0);return;
 }
 if(Stage==53)
 {
  M->UI->Close(true);const FVector T=W.CabinetPoint(TEXT("S-07"));M->Player->Place(T.X+5.6,T.Z+4.2,0); // about 7 m off
  const FVector D=T+FVector(0,.6,0)-FVector(T.X+5.6,M->Player->FloorY+M->Player->Eye,T.Z+4.2);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(54,.8);return;
 }
 if(Stage==54)
 {
  if(!Check(W.SabotageDish(TEXT("S-07"))&&W.ServiceSabotaged()&&W.ServiceDishId()==TEXT("S-07")&&W.DishStatus(TEXT("S-07"))==(S47ArrayWork::Sabotage()?TEXT("SABOTAGE?"):TEXT("SKEWED")),TEXT("ARRAY-WORK: a hand at S-07's cabinet breaks it: SABOTAGE? on the PC")))return;
  Go(55,.3);return;
 }
 if(Stage==55){Shot(TEXT("array-sabotage-sparks-night.png"));Go(550,1.6);return;}
 if(Stage==550){Shot(TEXT("array-sabotage-sparks-repeat.png"));Go(56,.6);return;} // one of the three crackles after it
 if(Stage==56)
 {
  if(!Check(W.AlarmLive()&&W.AlarmDishes().Contains(TEXT("S-07")),TEXT("ARRAY-WORK: the array PC's alarm rings for S-07")))return;
  if(S47ArrayWork::Sabotage())
  {
   FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;FString On;
   if(!Check(W.PilotState(Dish(TEXT("S-07")))>=4&&W.SabotageTraceKind()>0&&W.SabotagePhotoBody(Box,Parts,On)&&On==TEXT("S-07")&&FS47FreeformDirector::PhotoReward(TEXT("strange.sabotage.n1.S07"),.1)>=8,
    FString::Printf(TEXT("ARRAY-WORK: the pilot flickered and popped out (%d), trace %d is drawn (%d parts) and a frame of it pays as a find ($%d)"),W.PilotState(Dish(TEXT("S-07"))),W.SabotageTraceKind(),Parts.Num(),FS47FreeformDirector::PhotoReward(TEXT("strange.sabotage.n1.S07"),.1))))return;
  }
  // close, from the side the burst picture shows the trace from (3 m), looking at the middle of the trace on the ground
  const double Yw=W.ServiceDoorYaw();const FVector Face=W.ServiceDoorFace().IsNearlyZero()?W.CabinetPoint(TEXT("S-07")):W.ServiceDoorFace();
  const FVector Out(-FMath::Cos(Yw),0,FMath::Sin(Yw));const FVector Cab=W.CabinetPoint(TEXT("S-07"));const FVector Stand=Cab+FVector(3.0,0,2.3);
  M->Player->Place(Stand.X,Stand.Z,0);const FVector T=FVector(Face.X,Cab.Y,Face.Z)+Out*1.0;
  if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bHave&&!M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle(); // as a player at night
  const FVector D=T+FVector(0,.25,0)-FVector(Stand.X,M->Player->FloorY+M->Player->Eye,Stand.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(57,1.2);return;
 }
 if(Stage==57){{const APlayerCameraManager* Cm=M->Web->GetWorld()->GetFirstPlayerController()?M->Web->GetWorld()->GetFirstPlayerController()->PlayerCameraManager:nullptr;UE_LOG(LogTemp,Display,TEXT("S47: array work: trace shot from UE %s, camera %s rot %s"),*M->Player->EyeUE().ToString(),Cm?*Cm->GetCameraLocation().ToString():TEXT("-"),Cm?*Cm->GetCameraRotation().ToString():TEXT("-"));}Shot(TEXT("array-sabotage-trace.png"));Go(570,.5);return;} // (a shot is taken at the end of the frame: a restore in the same tick would be in it)
 if(Stage==570){if(!Restore(TEXT("array-sabotage")))return;Go(58,.8);return;}
 if(Stage==58)
 {
  if(!Check(W.ServiceSabotaged()&&W.ServiceDishId()==TEXT("S-07")&&W.AlarmLive()&&(W.SabotageTraceKind()>0)==S47ArrayWork::Sabotage(),TEXT("ARRAY-WORK: the sabotage, its trace and the ringing alarm survive Save/Continue")))return;
  // the next morning, the fault and the alarm still open: the array PC in daylight (its glass is unreadable from the dark room at night in a still)
  F.TestAdvance(FMath::Fmod(9*3600.-FMath::Fmod(F.Clock(),86400.)+86400.,86400.));W.SkipFaultToday();
  if(!Check(W.AlarmLive()&&W.ServiceSabotaged(),TEXT("ARRAY-WORK: the alarm keeps ringing through the night until someone acknowledges it")))return;
  Go(581,1.0);return;
 }
 if(Stage==581)
 {
  // first the idle glass from the desk: the alarm line blinking with the faults
  M->UI->Close(true);const FVector G=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(G.X,G.Z+1.3,0);
  const FVector D=G-FVector(G.X,M->Player->FloorY+M->Player->Eye,G.Z+1.3);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(582,2.2);return;
 }
 if(Stage==582){Shot(TEXT("array-pc-glass-alarm.png"));Go(583,.6);return;}
 if(Stage==583)
 {
  M->UI->Close(true);const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(P.X,P.Z+1.1,0);F.Use(TEXT("crtLeft"));Go(59,2.5);return;
 }
 if(Stage==59){Shot(TEXT("array-pc-alarm-status.png"));Go(590,.5);return;}
 if(Stage==590){if(!Check(Click(TEXT("MAINTENANCE")),TEXT("ARRAY-WORK: the MAINTENANCE tab")))return;Go(60,3.5);return;}
 if(Stage==60)
 {
  // the terminal page is drawn in its own Slate window on the CRT: a viewport still does not have it, so that window is captured itself
  Shot(TEXT("array-pc-defect-list-viewport.png"));
  TSharedPtr<SWidget> Top;
  if(FSlateApplication::IsInitialized())FSlateApplication::Get().ForEachUser([&Top](FSlateUser& User){TSharedPtr<SWidget> Wd=User.GetFocusedWidget();if(!Wd)return;while(TSharedPtr<SWidget> P=Wd->GetParentWidget())Wd=P;Top=Wd;},true);
  // drawn again off screen with the engine's widget renderer into a render target of our own, then read back
  TArray<FColor> Px;FIntVector Size(1280,960,0);TArray64<uint8> Png;bool bGot=false;
  if(Top.IsValid())
  {
   UTextureRenderTarget2D* Rt=NewObject<UTextureRenderTarget2D>(GetTransientPackage());Rt->ClearColor=FLinearColor::Black;Rt->InitCustomFormat(Size.X,Size.Y,PF_B8G8R8A8,false);Rt->UpdateResourceImmediate(true);
   FWidgetRenderer Wr(true,false);Wr.DrawWidget(Rt,Top.ToSharedRef(),FVector2D(Size.X,Size.Y),0.f);FlushRenderingCommands();
   bGot=S47Image::ReadPixels(Rt,Px)&&Px.Num()==Size.X*Size.Y;
  }
  if(bGot){for(FColor& Cl:Px)Cl.A=255;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,TArrayView64<const FColor>(Px.GetData(),Px.Num()),Png);FFileHelper::SaveArrayToFile(Png,*(Root/TEXT("array-pc-defect-list.png")));}
  UE_LOG(LogTemp,Display,TEXT("S47: array work: terminal window captured %d (%dx%d)"),bGot?1:0,Size.X,Size.Y);
  Go(600,.5);return;
 }
 if(Stage==600)
 {
  if(!Check(Click(TEXT("ACKNOWLEDGE ALARM")),TEXT("ARRAY-WORK: ACKNOWLEDGE ALARM on the array PC")))return;
  Go(61,.4);return;
 }
 if(Stage==61)
 {
  if(!Check(!W.AlarmLive()&&W.HasArrayFault(),TEXT("ARRAY-WORK: acknowledged, the alarm is silent and the fault stays on the list")))return;
  Finish(true,TEXT("Worn start, four branch repairs in steps through physical junctions and the actual buttons, three disk restores, whole array at full rate; a night sabotage with its sparks, trace, alarm, Continue and acknowledge on the array PC. Declared stock and placement; no drive to the antennas or human pacing."));return;
 }
}
