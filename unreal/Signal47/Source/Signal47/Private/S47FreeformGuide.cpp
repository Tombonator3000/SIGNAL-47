#include "S47Freeform.h"
#include "S47ArrayWork.h"
#include "S47FreeformWorld.h"
#include "S47FreeformTerminal.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Kit.h"
#include "S47EastWing.h"
#include "SS47FieldMap.h"
#include "S47Flow.h"
#include "HAL/IConsoleManager.h"

namespace
{
 bool AtDesk(US47Main* M,const TCHAR* Prop)
 {
  if(!M||!M->Web||!M->Player||M->Web->Area()!=TEXT("saro"))return false;
  const FVector U=M->Web->PropLocation(Prop);if(U.IsNearlyZero())return false;
  const FVector P=S47Three::ToThree(U);
  return FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<3.5&&FMath::Abs(P.Y-M->Player->FloorY)<2.5;
 }
 bool AtOperations(US47Main* M){return AtDesk(M,TEXT("opsTerminal"));}
 // D45-20261110 (Tom: maintenance is done on the array PC): work orders are issued and signed at ARRAY STATUS. Signing at OPS still
 // works for this build, so an order taken at OPS in d45 can be finished where the player expects.
 bool AtServiceDesk(US47Main* M){return AtDesk(M,TEXT("crtLeft"));}
}
bool FS47FreeformSession::StartServiceGuide(bool bSupplyTrip)
{
 if(!bActive||ServiceGuide==1||!Field)return false;
 if(!AtServiceDesk(M)){Feedback=TEXT("Work orders are issued at ARRAY (left PC), on its MAINTENANCE tab.");Changed(Feedback);UE_LOG(LogTemp,Warning,TEXT("S47 service rejected: not at ARRAY (left PC)"));return false;}
 if(!RequirePower())return false;
 if(!Field->HasArrayFault()&&!Field->TriggerServiceFault(ServiceGuide==0)){Feedback=TEXT("Service target unavailable. Restore station power and try again.");Changed(Feedback);return false;}
 GuideServiceBaseline=Field->ServiceCompletions();GuideSupplyBaseline=Field->ServiceSupplyDeliveries();
 ServiceGuide=1;bGuideSupply=bSupplyTrip;bGuideFocus=true;FieldFocus=-1;
 Feedback=FString::Printf(TEXT("WORK ORDER ISSUED / %s. Go out to its cabinet; each step shows as you go. It stays off remote until the movement test passes; then sign off here on MAINTENANCE."),*Field->ServiceDishId());Changed(Feedback);
 return true;
}
FString FS47FreeformSession::ServiceObjective()const
{
 if(ServiceGuide!=1||!Field)return FString();
 const int32 S=Field->ServiceStage();
 // ARRAY-WORK-20261120: a fault of the new kinds takes the part it shows at the dish, not always a relay
 const bool bKind=Field->HasArrayFault()&&Field->ServiceFaultKind()!=S47ArrayWork::EFault::None;
 const auto At=[this,bKind](const TCHAR* Text){FString Result=FString(Text).Replace(TEXT("S-03"),*Field->ServiceDishId());if(bKind)Result=Result.Replace(TEXT("SEAT THE COMPATIBLE REPLACEMENT RELAY"),TEXT("FIT THE PART THE FAULT SHOWS")).Replace(TEXT("RELAY HATCH"),TEXT("HATCH"));return Field->ServiceDishId()==TEXT("S-03")?Result:Result.Replace(TEXT("CABLE JUNCTION"),TEXT("AZ / EL DRIVE"));};
 // QUICK-REPAIR-20261124: the one line with its single next step (the supply route's own steps below still come first)
 const FString Quick=bGuideSupply&&Field->ServiceSupplyDeliveries()<=GuideSupplyBaseline?FString():Field->QuickTaskLine().ToUpper();
 if(!Quick.IsEmpty()&&!Field->BenchBusy())return Quick;
 if(S==1)return At(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: SWITCH TO LOCAL AND OPEN THE RELAY HATCH"));
 if(bGuideSupply&&Field->ServiceSupplyDeliveries()<=GuideSupplyBaseline)
 {
  // The receiving table is inside the garage: with the roll-up door down, that comes first.
  const bool bAtSaro=M&&M->Web&&M->Web->Area()==TEXT("saro");
  if(bAtSaro&&(Field->ParcelStage()==2||Field->ParcelStage()==3)&&M->EastWing&&M->EastWing->GarageShut())
   return TEXT("EAST-WING GARAGE: THE ROLL-UP DOOR IS DOWN. PRESS THE GREEN UP BUTTON BY THE DOOR (OR USE THE HAND CHAIN), THEN TAKE THE PARCEL TO THE RECEIVING TABLE");
  switch(Field->ParcelStage())
  {
   case 1:return TEXT("CALICHE GAS STATION: COLLECT THE PAID PARCEL");
   case 2:return M&&M->Web&&M->Web->Area()==TEXT("saro")?TEXT("GARAGE RECEIVING: CARRY THE PARCEL TO THE LABELLED TABLE INSIDE THE EAST-WING GARAGE"):TEXT("TRUCK CARGO: HOLD THE PARCEL AND USE THE PARKED TRUCK TO LOAD IT");
   case 3:return M&&M->Web&&M->Web->Area()==TEXT("saro")?TEXT("GARAGE RECEIVING: UNLOAD THE TRUCK, THEN CARRY THE PARCEL TO THE RECEIVING TABLE"):TEXT("TRUCK: DRIVE NORTH TO SARO AND UNLOAD AT THE EAST-WING GARAGE");
   case 4:return TEXT("PARCEL DROP SITE: RETRIEVE THE PARCEL WHERE YOU SET IT DOWN");
   default:return TEXT("CALICHE GAS STATION: DRIVE SOUTH; ENTER THE STORE AND BUY A RELAY OR DONOR AT THE COUNTER");
  }
 }
 if(Field->BenchBusy())return TEXT("EAST WING CALIBRATION BENCH: WAIT FOR THE AUTOMATIC CONTROLLER TEST; THE RESULT AND HARVESTED RELAY ARE RETAINED");
 // PARTS-AT-HAND-20261124 (s47.loop.PartsAtHand): a part in the parcel carried or in the truck counts; when none, the nearest real source
 if(bKind&&S==4&&Field->PartsOwned(Field->ServicePart())<=0)return S47PartsAtHand::On()?FString::Printf(TEXT("PARTS: %s NEEDS A %s AND YOU HAVE NONE / %s"),*Field->ServiceDishId(),*FS47FreeformWorld::SupplyTitle(Field->ServicePart()).ToUpper(),*Field->PartsSource(Field->ServicePart(),FString()).ToUpper())
  :FString::Printf(TEXT("PARTS: %s NEEDS A %s AND YOUR POUCH HAS NONE / CALICHE SELLS THEM, UNPACK AT GARAGE RECEIVING"),*Field->ServiceDishId(),*FS47FreeformWorld::SupplyTitle(Field->ServicePart()).ToUpper());
 if(!bKind&&S>=2&&S<=4&&Field->PartsOwned(TEXT("relay"))<=0)
  return Field->InventoryCount(TEXT("donor"))>0?TEXT("EAST WING CALIBRATION BENCH: TEST THE DONOR AND HARVEST ITS COMPATIBLE RELAY"):TEXT("PARTS STORAGE: CHECK RELAY STOCK; ENTER CALICHE'S STORE AND BUY A REPLACEMENT AT THE COUNTER IF EMPTY");
 switch(S)
 {
  case 2:return At(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: SWITCH TO LOCAL AND OPEN THE RELAY HATCH"));
  case 3:return At(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: OPEN THE RELAY HATCH"));
  case 4:return At(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: SEAT THE COMPATIBLE REPLACEMENT RELAY"));
  case 5:return At(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: CLOSE THE RELAY HATCH AND RUN THE MOVEMENT TEST"));
  case 6:return At(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: START THE FIVE-DEGREE OUT-AND-BACK TEST"));
  case 7:case 8:return At(TEXT("S-03 LOCAL BOX: WATCH THE AUTOMATIC OUT-AND-BACK TEST; WHEN COMPLETE, SIGN OFF THE WORK ORDER AT ARRAY (LEFT PC)"));
  // D45-20261110: the work order is signed off on the array PC's MAINTENANCE tab
  case 9:return TEXT("ARRAY (left PC) / MAINTENANCE: CHECK REMOTE IS BACK AND SIGN OFF THE WORK ORDER");
  default:return TEXT("ARRAY (left PC) / MAINTENANCE: SEE THE OPEN WORK ORDER");
 }
}
bool FS47FreeformSession::CanCompleteServiceGuide() const
{
 if(ServiceGuide!=1||!Field||!M||!M->Web||Field->ServiceStage()!=9||Field->ServiceCompletions()<=GuideServiceBaseline)return false;
 if(bGuideSupply&&Field->ServiceSupplyDeliveries()<=GuideSupplyBaseline)return false;
 const int32 Dish=Field->ServiceDishIndex();return Dish!=INDEX_NONE&&M->Web->DishRemoteAvailable(Dish);
}
bool FS47FreeformSession::QuickSignOff(){return S47ArrayWork::QuickRepair()&&CanCompleteServiceGuide()&&CompleteServiceGuide(true);}
bool FS47FreeformSession::CompleteServiceGuide(bool bByItself)
{
 if(ServiceGuide!=1||!Field||(!bByItself&&(!(AtServiceDesk(M)||AtOperations(M))||!RequirePower())))return false;
 if(Field->ServiceStage()!=9||Field->ServiceCompletions()<=GuideServiceBaseline)
 {Feedback=ServiceObjective();Changed(Feedback);return false;}
 if(bGuideSupply&&Field->ServiceSupplyDeliveries()<=GuideSupplyBaseline)
 {Feedback=TEXT("This route includes a new relay or donor transported in the truck and delivered at SARO. Existing stock alone does not complete that optional route.");Changed(Feedback);return false;}
 const int32 Dish=Field->ServiceDishIndex();
 if(Dish==INDEX_NONE||!M->Web->DishRemoteAvailable(Dish)){Feedback=TEXT("REMOTE is not restored. Inspect the target antenna at ARRAY (left PC).");Changed(Feedback);return false;}
 const FString Provenance=bGuideSupply?TEXT("A newly purchased relay/donor parcel was carried, secured in the truck and unpacked at SARO garage receiving during this work order."):TEXT("The local-stock route was selected; no supply trip is claimed.");
 RecordEvidence(HasFinding(TEXT("service-work-order"))?FString::Printf(TEXT("service-work-order-%d-%s"),Field->ServiceCompletions(),*Field->ServiceDishId()):FString(TEXT("service-work-order")),FString::Printf(TEXT("%s planned relay service / signed at %s.\n%s\nRelay isolated and exchanged with the cover secured. The real encoder passed the five-degree outward and return test. REMOTE restored; final AZ %.2f / EL %.2f. The original service record remains in the case archive. No observing-job payment was granted for this maintenance action."),*Field->ServiceDishId(),bByItself?TEXT("the cabinet, by its passed test"):AtServiceDesk(M)?TEXT("ARRAY STATUS"):TEXT("OPS"),*Provenance,M->Web->DishAz(Dish),M->Web->DishEl(Dish)));
 ServiceGuide=2;bGuideFocus=false;Feedback=FString::Printf(TEXT("WORK ORDER SIGNED OFF%s / %s is back on remote. The record is filed under RECORDS at OPS."),bByItself?TEXT(" BY ITS TEST"):TEXT(""),*Field->ServiceDishId());Changed(Feedback);return true;
}
// ---- PLAY2-REPAIR-20261124: the chosen repair as one row (see the header) ----
static TAutoConsoleVariable<int32> CVarRepairRow(TEXT("s47.loop.RepairRow"),1,
 TEXT("PLAY2-REPAIR: a repair chosen on the ARRAY PC (a down dish picked, its MAINTENANCE row, MAKE THIS NEXT, the alarm acknowledged) or by OPS's SHOW ON ARRAY PC is pinned as one task row with the part, where it comes from, the dish's place and the next step, until it is back in service; marked on the notebook map. 0 = as before."),ECVF_Default);
bool FS47FreeformSession::RepairRowOn(){return CVarRepairRow.GetValueOnGameThread()!=0;}
FString FS47FreeformSession::RepairPlace(double X,double Z)
{
 if(FVector2D(X,Z).Size()<30.)return TEXT("beside the station");
 double Az=FMath::RadiansToDegrees(FMath::Atan2(X,-Z));if(Az<0)Az+=360.; // x east, z south (FS47Places)
 return S47FieldMap::Compass(Az)+TEXT(" of the station");
}
FString FS47FreeformSession::RepairDish(const FString& Id) const
{
 if(Id==TEXT("relay"))return Field?Field->ServiceDishId():FString();
 const auto* B=FS47ArrayWear::Branch(Id);return B?FString(B->Junction):FString();
}
FString FS47FreeformSession::RepairForDish(const FString& Dish) const
{
 if(!Field||Dish.IsEmpty())return FString();
 if(const auto* B=Field->ArrayWear().bActive?Field->ArrayWear().BranchOfDish(Dish):nullptr;B&&!Field->ArrayWear().IsRestored(B->Id))return B->Id;
 if(Field->HasArrayFault()&&Dish==Field->ServiceDishId())return TEXT("relay");
 return FString();
}
FString FS47FreeformSession::RepairRow(const FString& Id) const
{
 if(!Field||!M||!M->Web||Id.IsEmpty())return FString();
 const FString Dish=RepairDish(Id);if(Dish.IsEmpty())return FString();
 FString Place=TEXT("out on the array");
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==Dish)Place=RepairPlace(M->Web->DishX(I),M->Web->DishZ(I));
 const TCHAR* Shop=TEXT("the Caliche gas station (parts 08:00-20:00)");
 if(Id==TEXT("relay"))
 {
  if(!Field->HasArrayFault())return FString();
  // the work under way says its own step (QUICK-REPAIR-20261124's line), after the dish
  if(Field->ServiceStage()>=4)
  {
   FString Q=Field->QuickTaskLine();if(Q.IsEmpty())Q=ServiceFaultLine();
   FString Head,Body;if(Q.Split(TEXT(" / "),&Head,&Body))return Head+TEXT(" / REPAIR: ")+Body;
   return Dish+TEXT(" / REPAIR: ")+Q;
  }
  const FString Title=FS47FreeformWorld::SupplyTitle(Field->ServicePart());
  if(Field->InventoryCount(Field->ServicePart())>0)return FString::Printf(TEXT("%s / REPAIR: the %s is in your pouch; go to its cabinet, %s, and press E there."),*Dish,*Title,*Place);
  return FString::Printf(TEXT("%s / REPAIR: it takes a %s and your pouch has none; buy one at %s, unpack it at GARAGE RECEIVING, then go to its cabinet, %s."),*Dish,*Title,Shop,*Place);
 }
 const auto* B=FS47ArrayWear::Branch(Id);
 if(!B||!Field->ArrayWear().bActive||Field->ArrayWear().IsRestored(Id))return FString();
 if(const FString InHand=S47ArrayWork::QuickRepair()?Field->BranchWorkLine(*B):FString();!InHand.IsEmpty())
  return FString::Printf(TEXT("%s / REPAIR THE %s: %s; stay at the box."),B->Junction,B->Title,*InHand);
 const FString Missing=Field->BranchNeeds(*B);
 if(Missing.IsEmpty())return FString::Printf(TEXT("%s / REPAIR THE %s: the parts are in your pouch; go to the junction box beside %s, %s, and press E there."),B->Junction,B->Title,B->Junction,*Place);
 return FString::Printf(TEXT("%s / REPAIR THE %s: it needs %s; buy them at %s, unpack them at GARAGE RECEIVING, then go to the junction box beside %s, %s."),B->Junction,B->Title,*Missing,Shop,B->Junction,*Place);
}
FString FS47FreeformSession::RepairPicked() const
{
 if(!RepairRowOn()||!bPinLive||!PinKey.StartsWith(TEXT("repair:")))return FString();
 const FString Id=PinKey.Mid(7);
 return RepairRow(Id).IsEmpty()?FString():Id;
}
bool FS47FreeformSession::ChooseRepair(const FString& Id,bool bSay)
{
 if(!bActive||!RepairRowOn())return false;
 const FString Row=RepairRow(Id);if(Row.IsEmpty())return false;
 const FString Key=TEXT("repair:")+Id;const bool bNew=PinKey!=Key||!bPinLive;
 PinKey=Key;PinText=Row;PinNight=NightOf(WorldClock);bPinLive=true;PinCheckAt=-1;
 if(!bNew)return true;
 UE_LOG(LogTemp,Display,TEXT("S47: repair chosen: %s (%s)"),*Id,*Row);
 if(bSay)Changed(TEXT("ON YOUR TASK LIST / ")+Row);else Changed();
 if(M&&M->Flow)M->Flow->RequestAutosave(false);
 return true;
}
void FS47FreeformSession::OpenServiceGuide()
{
 // D45-20261110 (Tom: OPS can point to the array PC): a summary only. Faults, their order, work orders and sign-off are on
 // ARRAY STATUS (left-hand PC), MAINTENANCE. D48-20261110: no SERVICE section in the OPS nav any more; this page hangs off
 // OVERVIEW's ARRAY PC / MAINTENANCE key and off the tests, and says where the work is done.
 if(!bActive||!M||!M->UI||!RequirePower())return;
 TArray<S47Kit::FW> Rows;
 const FString Dish=Field?Field->ServiceDishId():FString(TEXT("S-03"));
 Rows.Add(S47FreeformTerminal::Paper(ServiceGuide==1?FString::Printf(TEXT("ARRAY / MAINTENANCE / %s WORK ORDER IN PROGRESS"),*Dish):TEXT("ARRAY / MAINTENANCE / WORK ORDERS")));
 Rows.Add(S47FreeformTerminal::Text(TEXT("ARRAY MAINTENANCE IS DONE AT ARRAY (LEFT PC), ON ITS MAINTENANCE TAB. WORK ORDERS ARE ISSUED AND SIGNED THERE. THIS IS A SUMMARY."),-1));
 if(!Feedback.IsEmpty())Rows.Add(S47FreeformTerminal::Text(Feedback,1));
 if(Field&&Field->ArrayWear().bActive)
 {
  // In the operator's order: the next one first, then the rest of the open ones, then those in service.
  const auto& Wear=Field->ArrayWear();TArray<S47FreeformTerminal::FRow> Lines;const auto* Next=Wear.NextBranch();
  TArray<const FS47ArrayWear::FBranch*> Order=Wear.Ordered();for(const auto& B:FS47ArrayWear::Branches())if(Wear.IsRestored(B.Id))Order.Add(&B);
  for(const auto* B:Order)
  {
   const bool Done=Wear.IsRestored(B->Id);const FString Missing=Done?FString():Field->BranchNeeds(*B);
   Lines.Add({{FString(B->Title),FString::Printf(TEXT("%s%d AT %s"),Done?TEXT(""):TEXT("+"),B->Dishes.Num(),B->Junction),Done?TEXT("IN SERVICE"):Missing.IsEmpty()?TEXT("PARTS READY"):TEXT("NEEDS PARTS")},B==Next,nullptr,B==Next?FString(TEXT("NEXT")):FString()});
  }
  // D45-20261110: the live count (ArrayUpCount) and the branches mended, beside what the next one brings back
  Rows.Add(S47FreeformTerminal::Panel(FString::Printf(TEXT("STATION RESTORATION / ARRAY %d OF 27 / BRANCHES %d OF %d"),ArrayUpCount(),Wear.Restored.Num(),FS47ArrayWear::Branches().Num()),S47FreeformTerminal::Table({TEXT("BRANCH"),TEXT("ANTENNAS"),TEXT("STATE")},{.42f,.26f,.32f},Lines)));
 }
 if(ServiceGuide==1)Rows.Add(S47FreeformTerminal::Paper(FString::Printf(TEXT("OPEN WORK ORDER / %s / %s"),*Dish,*ServiceObjective())));
 else if(ServiceGuide==2)Rows.Add(S47FreeformTerminal::Paper(TEXT("PREVIOUS WORK ORDER VERIFIED / ORIGINAL RETAINED IN RECORDS")));
 if(ServiceGuide!=1&&Field&&Field->HasArrayFault())Rows.Add(S47FreeformTerminal::Text(FString::Printf(TEXT("%s needs a new relay. Its work order is issued at ARRAY (left PC)."),*Dish)));
 Rows.Add(S47FreeformTerminal::Button(TEXT("SHOW ON ARRAY (LEFT PC)"),[this]
 {
  StatusTab=1;Feedback=TEXT("ARRAY (left PC) is set to MAINTENANCE. Work orders are issued and signed there.");
  // PLAY2-REPAIR-20261124 (Tom: "'Show on ARRAY PC' has no function"): the next repair is marked there (the grid's dish, the
  // MAINTENANCE list's row), put on the task list, and said in one toast
  if(RepairRowOn()&&Field&&M&&M->Web)
  {
   const auto* NextB=Field->ArrayWear().bActive?Field->ArrayWear().NextBranch():nullptr;
   const FString Id=Field->HasArrayFault()?FString(TEXT("relay")):NextB?FString(NextB->Id):FString();
   const FString Dish=RepairDish(Id);
   if(!Id.IsEmpty()&&ChooseRepair(Id,false))
   {
    MaintPick=Id;for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==Dish)SelectedDish=I;
    Feedback=FString::Printf(TEXT("ARRAY (left PC, at the console) is set to MAINTENANCE: %s is marked there, and its repair is on your task list."),*Dish);
   }
   else Feedback=TEXT("ARRAY (left PC, at the console) is set to MAINTENANCE. No antenna is waiting for repair.");
  }
  Changed(Feedback);OpenServiceGuide();
 },true));
 OpenTerminal(3,TEXT("ARRAY (left PC) / MAINTENANCE"),OpsShell(0,S47Kit::Col(Rows))); // D48-20261110: under OVERVIEW
}
