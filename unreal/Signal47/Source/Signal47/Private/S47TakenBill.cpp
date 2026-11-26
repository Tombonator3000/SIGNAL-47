#include "S47TakenBill.h"
#include "S47Freeform.h"
#include "S47Json.h"
#include "HAL/IConsoleManager.h"

// T16-POWER-20261124: see S47TakenBill.h.
namespace S47TakenBillLocal
{
 TAutoConsoleVariable<int32> CvRepairBill(TEXT("s47.taken.RepairBill"),1,TEXT("T16-POWER-20261124 (T16-17 point 7): being taken leaves a repair bill on the next weekly sheet: the truck's battery and lamps if it was in the light, else the flashlight and the recorder; said in the morning note and the waking toast. 1 on, 0 as before (no bill)."));
 TAutoConsoleVariable<int32> CvRepairWaive(TEXT("s47.taken.RepairWaive"),1,TEXT("PROOF-W4-20261125: when the week's nights did not pay for the week's charges, Dr. Ward signs off the repairs after the lost hours on the weekly sheet (their own line), so the hours nobody can account for do not put a desk week in the red. Default 1 (Tom 26 Nov); 0 = as before (always charged)."));
}

bool S47TakenBill::On(){return S47TakenBillLocal::CvRepairBill.GetValueOnAnyThread()!=0;}
bool S47TakenBill::WaiveOn(){return S47TakenBillLocal::CvRepairWaive.GetValueOnAnyThread()!=0;}
int32 S47TakenBill::Waived(bool bOn,int32 Taken,int32 WeekPay,int32 Charges){return bOn&&Taken>0&&WeekPay<Charges?Taken:0;}
FString S47TakenBill::WaivedLine(int32 Amount)
{
 return Amount>0?FString::Printf(TEXT("\nSIGNED OFF BY DR. WARD, THE REPAIRS AFTER THE LOST HOURS -$%d: THE WEEK'S NIGHTS DID NOT PAY FOR THE WEEK"),Amount):FString();
}

int32 S47TakenBill::Fee(bool bTruck,int32 Week)
{
 const int32 W=FMath::Clamp(Week,2,4);
 return bTruck?(W==2?8:W==3?10:12):(W==2?5:W==3?6:8);
}

bool S47TakenBill::TruckInLight(bool bHome,bool bDriving,bool bTruckHere,double TruckMetres)
{
 return bHome||bDriving||(bTruckHere&&FMath::IsFinite(TruckMetres)&&TruckMetres<=TruckNearM);
}

const TCHAR* S47TakenBill::SheetWhat(bool bTruck){return bTruck?TEXT("TRUCK BATTERY AND LAMPS"):TEXT("FLASHLIGHT AND RECORDER");}

FString S47TakenBill::NoteLine(bool bTruck,int32 Fee)
{
 if(Fee<=0)return FString();
 return bTruck?FString::Printf(TEXT(" The truck's battery is flat and the lamps are burnt black in their sockets, as if the light had gone through them: $%d for the truck goes on the next weekly sheet."),Fee)
  :FString::Printf(TEXT(" The flashlight will not hold a charge and the recorder's heads hum, as if the light had gone through them: $%d for the repair goes on the next weekly sheet."),Fee);
}

FString S47TakenBill::ToastLine(int32 Fee)
{
 return Fee>0?FString::Printf(TEXT(" Repairs $%d on the next sheet."),Fee):FString();
}

FString S47TakenBill::SheetLines(int32 Total,int32 Taken,const FString& What)
{
 Total=FMath::Max(0,Total);Taken=FMath::Clamp(Taken,0,Total);
 if(Total<=0)return FString();
 if(Taken<=0)return FString::Printf(TEXT("\nREPAIRS TO GEAR DAMAGED IN THE FIELD $%d"),Total);
 FString Out=FString::Printf(TEXT("\nREPAIRS AFTER THE LOST HOURS, %s $%d"),What.IsEmpty()?TEXT("TRUCK AND GEAR"):*What,Taken);
 if(Total>Taken)Out+=FString::Printf(TEXT("\nREPAIRS TO GEAR DAMAGED IN THE FIELD $%d"),Total-Taken);
 return Out;
}

bool S47TakenBill::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s T16-POWER taken bill: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // ---- pure: the fee, what counts as the truck in the light, the words ----
 bool bRise=true;for(int32 W=2;W<4;++W)bRise&=Fee(true,W+1)>=Fee(true,W)&&Fee(false,W+1)>=Fee(false,W);
 Check(bRise&&Fee(true,1)==Fee(true,2)&&Fee(true,9)==Fee(true,4)&&Fee(true,2)>Fee(false,2)&&Fee(true,4)<=FS47FreeformSession::RepairCap&&Fee(false,2)>0,
  FString::Printf(TEXT("the fee rises with the week (truck $%d to $%d, gear $%d to $%d), the truck dearer, never over the week's repair cap ($%d)"),Fee(true,2),Fee(true,4),Fee(false,2),Fee(false,4),int32(FS47FreeformSession::RepairCap)));
 Check(TruckInLight(true,false,false,1e9)&&TruckInLight(false,true,false,1e9)&&TruckInLight(false,false,true,TruckNearM)&&!TruckInLight(false,false,true,TruckNearM+1)&&!TruckInLight(false,false,false,0),
  TEXT("the truck is in the light when driven home by it, driven, or standing within 40 m; not farther, not in another area"));
 Check(NoteLine(true,0).IsEmpty()&&ToastLine(0).IsEmpty()&&NoteLine(true,8).Contains(TEXT("$8"))&&NoteLine(false,5).Contains(TEXT("flashlight"))&&ToastLine(8)==TEXT(" Repairs $8 on the next sheet.")
  &&!NoteLine(true,8).Contains(TEXT("alien"))&&!NoteLine(false,5).Contains(TEXT("lost"))&&NoteLine(true,8).StartsWith(TEXT(" ")),
  TEXT("the note and the toast say the sum, nothing when there is none, and name no one"));
 Check(SheetLines(0,0,FString()).IsEmpty()&&SheetLines(4,0,FString())==TEXT("\nREPAIRS TO GEAR DAMAGED IN THE FIELD $4")
  &&SheetLines(12,8,SheetWhat(true))==TEXT("\nREPAIRS AFTER THE LOST HOURS, TRUCK BATTERY AND LAMPS $8\nREPAIRS TO GEAR DAMAGED IN THE FIELD $4")&&SheetLines(5,9,SheetWhat(false))==TEXT("\nREPAIRS AFTER THE LOST HOURS, FLASHLIGHT AND RECORDER $5"),
  TEXT("the sheet has a line of its own for the lost hours, the field's as before, and the old line alone when no taking is in it"));
 // ---- PROOF-W4-20261125: signed off only when the week's pay falls short of its charges, all of the taking's part, nothing else ----
 Check(Waived(true,12,153,155)==12&&Waived(true,12,175,155)==0&&Waived(true,12,155,155)==0&&Waived(true,0,10,155)==0&&Waived(false,12,0,155)==0
  &&WaivedLine(0).IsEmpty()&&WaivedLine(12).Contains(TEXT("-$12"))&&WaivedLine(12).StartsWith(TEXT("\n"))&&!WaivedLine(12).Contains(TEXT("TAKEN")),
  TEXT("RepairWaive: the lost hours' repairs signed off when the week's nights paid less than its charges (week 4 of proof30-d208: $153 against $155), never when they covered it, never the field's, its own line; off, always charged"));
 // ---- the session: into the week's repairs under the cap, on the sheet once, kept over a Continue, nothing with the switch off ----
 {
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestAdvance(86400.+20*3600.);
  const int32 A=S.TakenRepair(true,2);
  S.BreakGear(TEXT("flashlight"),4);
  const int32 B=S.TakenRepair(false,2); // the cap leaves nothing for it
  const int32 Due=S.RepairsDue(),Of=S.TakenRepairsDue();
  FS47FreeformSession Again(nullptr);Again.Begin(S47J::Read(S47J::Write(S.Save())));Again.TestLiveRules();
  const bool bKept=Again.RepairsDue()==Due&&Again.TakenRepairsDue()==Of;
  const int32 Before=Again.Budget();Again.TestAdvance(6*86400.);Again.StepWeeklyReview();
  const FString Sheet=Again.FindingText(TEXT("week-review-1"));
  Check(A==Fee(true,2)&&B==0&&Due==FS47FreeformSession::RepairCap&&Of==A&&bKept&&Sheet.Contains(TEXT("REPAIRS AFTER THE LOST HOURS, TRUCK BATTERY AND LAMPS $8"))&&Sheet.Contains(TEXT("REPAIRS TO GEAR DAMAGED IN THE FIELD $4"))
   &&Again.RepairsDue()==0&&Again.TakenRepairsDue()==0&&Again.Budget()<Before,
   FString::Printf(TEXT("a taking puts $%d on the week's repairs, under the cap with the field's; a Continue keeps it; the first sheet charges it on its own line, once"),A));
  {
   FS47FreeformSession Old(nullptr);auto Saved=S.Save();Saved->RemoveField(TEXT("takenRepairs"));Saved->RemoveField(TEXT("takenRepairWhat"));
   Old.Begin(S47J::Read(S47J::Write(Saved)));
   Check(Old.TakenRepairsDue()==0&&Old.RepairsDue()==Due,TEXT("an older save has nothing from a taking, and its repairs as they were"));
   Old.Stop();
  }
  S.Stop();Again.Stop();
 }
 {
  // PROOF-W4-20261125 (s47.taken.RepairWaive): the same week twice, the lost hours' repair on it; once the nights paid for the week, once not
  FS47FreeformSession Paid(nullptr),Short(nullptr);
  for(FS47FreeformSession* W:{&Paid,&Short}){W->Begin(nullptr);W->TestLiveRules();W->TestAdvance(86400.+20*3600.);W->Refund(500);}
  const int32 FeeP=Paid.TakenRepair(false,2),FeeS=Short.TakenRepair(false,2);
  Paid.NightPay.Night=2;Paid.NightPay.Desk=400; // the week's nights so far, as the morning sheets would count them
  const int32 B0=Paid.Budget(),B1=Short.Budget();
  for(FS47FreeformSession* W:{&Paid,&Short}){W->TestAdvance(6*86400.);W->StepWeeklyReview();}
  const FString SheetP=Paid.FindingText(TEXT("week-review-1")),SheetS=Short.FindingText(TEXT("week-review-1"));
  const int32 SpentP=B0-Paid.Budget(),SpentS=B1-Short.Budget();
  Check(FeeP>0&&FeeP==FeeS&&Paid.WeekPaid(1)==400&&Short.WeekPaid(1)==0&&!SheetP.Contains(TEXT("SIGNED OFF"))&&(S47TakenBill::WaiveOn()?SheetS.Contains(TEXT("SIGNED OFF"))&&SpentP-SpentS==FeeP:SpentP==SpentS)
   &&SheetS.Contains(TEXT("REPAIRS AFTER THE LOST HOURS")),
   FString::Printf(TEXT("RepairWaive: a week whose nights paid for it is charged the lost hours' $%d; one whose nights did not has it signed off on its own line (spent $%d against $%d)"),FeeP,SpentS,SpentP));
  Paid.Stop();Short.Stop();
 }
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.taken.RepairBill"));
  const int32 Was=Cv?Cv->GetInt():1;if(Cv)Cv->Set(0,ECVF_SetByCode);
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestAdvance(86400.+20*3600.);
  const int32 Off=S.TakenRepair(true,3);const int32 Due=S.RepairsDue();S.Stop();
  if(Cv)Cv->Set(Was,ECVF_SetByCode);
  Check(Cv&&Off==0&&Due==0,TEXT("s47.taken.RepairBill 0: a taking leaves no bill, as before"));
 }
 return OK;
}
