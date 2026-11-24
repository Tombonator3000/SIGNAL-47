// QUICK-REPAIR-20261124 (s47.loop.QuickRepair) and ARRAY-SOUND-20261124 (s47.array.Sound): the array's repair in one go at the box, and
// the array heard where it stands. The rules and the switches are in S47ArrayWork.h; this is the world's side.
//
// The chain with the switch at 0 (playtest 0.9.198, Tom's log of 24 Nov: the west branch at S-13):
//   a dish:   the fault, the ARRAY PC (E, the grid, the dish: diagnosed), out to the dish, E opens the hatch (it names the part), E fits
//             it (the job by hand in the box: 4 to 12 presses), E shuts it and starts the test, the test, back at the ARRAY PC to sign
//             off an open work order (E, MAINTENANCE, SIGN OFF).
//   a branch: E at the junction (the panel), Open the junction box, E again (the panel), Work on..., the job by hand, back to the panel,
//             Close the box and run the movement test, the test, the panel again, Peak the branch, the peaking by hand.
// With it at 1:
//   a dish:   the fault's one line on NOW (what, where, the part, the pouch, the next step), out to the dish, E: the hatch opens and the
//             part goes in (time at the box, with the tools heard; walk off and it waits), the hatch shuts and the test runs by itself,
//             the dish reports back in service (a work order signed off by the test).
//   a branch: E at the junction: open, every part in the pouch, close, the test, in service.
// Parts, their cost, the time at the box (ARRAY-WORK's own swap times), the count in service and the records are the same calls as before
// (Consume, FinishBranch, ServiceMended, the Service stages that are saved), so the week's bill and Ward's count read them unchanged.
#include "S47FreeformWorld.h"
#include "S47ArrayWork.h"
#include "S47ArrayMini.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47Web.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47World.h"

namespace S47ArrayQuickLocal
{
 FString AqUnitItem(const FS47ArrayWear::FBranch& B,int32 Index){for(const auto& N:B.Needs){if(Index<N.Count)return N.Item;Index-=N.Count;}return FString();}
 constexpr double AqHumGain=.2,AqSlewGain=.22,AqSlewReach=70,AqClunkReach=50;
 const TCHAR* const AqHumKeys[3]={TEXT("arrayHum0"),TEXT("arrayHum1"),TEXT("arrayHum2")};
 const TCHAR* const AqSlewKeys[2]={TEXT("arraySlew0"),TEXT("arraySlew1")};
}
using namespace S47ArrayQuickLocal;

// ---- the short hand job (s47.loop.RepairSteps): a press of E for each step, the time between ----
bool FS47FreeformWorld::DishWaits() const{return bQuickWork&&QuickPressed<QuickSteps&&QuickDone>=S47ArrayWork::HandGate(QuickTotal,QuickSteps,QuickPressed)-1e-6;}
bool FS47FreeformWorld::BranchWaits() const{return !Wear.Job.IsEmpty()&&HandTotal>0&&HandPressed<HandSteps&&HandDone>=S47ArrayWork::HandGate(HandTotal,HandSteps,HandPressed)-1e-6;}
bool FS47FreeformWorld::HandWaits() const{return S47ArrayWork::QuickRepair()&&(DishWaits()||BranchWaits());}
FString FS47FreeformWorld::BranchPart(const FS47ArrayWear::FBranch& B) const{return AqUnitItem(B,FMath::Min(Wear.Swapped,FMath::Max(0,Wear.NeedUnits(B.Id)-1)));}
void FS47FreeformWorld::HandPressSound(const FVector& At,const FString& Part,int32 Index,int32 Steps)
{
 if(!S47ArrayWork::Sound()||!M||!IsValid(M->Audio)||At.IsNearlyZero())return;
 FS47Sound O;O.At=At+FVector(0,.6,0);O.Gain=.8f;O.Rate=FMath::FRandRange(.96f,1.04f);O.Dest=TEXT("outdoor");
 M->Audio->Sfx(S47ArrayMini::Synth(M->Audio.Get(),S47ArrayWork::PressSound(Part,Index,Steps)),O);
 ToolIn=S47ArrayWork::ToolBeatSeconds; // the knocks of the work go on after it
}
bool FS47FreeformWorld::HandBegin(const FS47ArrayWear::FBranch& B)
{
 // one hand job for the parts the pouch has from here on (in their order); the rest, if any, is a second job when they are brought
 TMap<FString,int32> Have;double Total=0;
 for(int32 U=Wear.Swapped;U<Wear.NeedUnits(B.Id);++U)
 {
  const FString Part=AqUnitItem(B,U);int32& H=Have.FindOrAdd(Part,-1);if(H<0)H=InventoryCount(Part);
  if(H<=0)break;--H;Total+=S47ArrayWork::SwapSeconds(Part);
 }
 if(Total<=0)return false;
 HandTotal=Total;HandDone=0;HandSteps=S47ArrayWork::RepairSteps();HandPressed=1;StepSaid.Empty();
 const FString Part=BranchPart(B);
 HandPressSound(CabinetPoint(B.Junction),Part,0,HandSteps);
 if(M&&M->UI)M->UI->Toast(HandSteps>1?FString::Printf(TEXT("%s: step 1 of %d, %s. Stay at the box."),B.Title,HandSteps,*S47ArrayWork::HandStep(Part,0,HandSteps)):FString::Printf(TEXT("%s: %s, about %.0f s. Stay at the box."),B.Title,*S47ArrayWork::HandStep(Part,0,1),Total),4);
 UE_LOG(LogTemp,Display,TEXT("S47: quick repair: %s by hand, %d presses, %.0f s of work"),B.Id,HandSteps,Total);
 return true;
}

// ---- the words ----
FString FS47FreeformWorld::QuickTaskLine() const
{
 if(!S47ArrayWork::QuickRepair()||!HasArrayFault())return FString();
 const FString Part=ServicePart(),Title=SupplyTitle(Part);
 if(bQuickWork&&Service==4)
 {
  if(DishWaits())return FString::Printf(TEXT("%s / Next: E at its cabinet, %s (step %d of %d)."),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps),QuickPressed+1,QuickSteps);
  return S47ArrayWork::QuickWorkLine(ServiceTarget,S47ArrayWork::HandStep(QuickPart,QuickPressed-1,QuickSteps),QuickTotal>0?QuickDone/QuickTotal:0.);
 }
 if(Service<=4)return S47ArrayWork::QuickFaultLine(ServiceTarget,ServiceKind,bSabotaged&&S47ArrayWork::Sabotage(),Title,InventoryCount(Part));
 if(Service==5||Service==6)return TestPower()?FString::Printf(TEXT("%s / The %s is in. Its test starts by itself."),*ServiceTarget,*Title)
  :FString::Printf(TEXT("%s / The %s is in. Next: power for its test, the mains or the generator behind the control room; it then runs by itself."),*ServiceTarget,*Title);
 return FString::Printf(TEXT("%s / Test running: it turns out and back by itself and reports back in service."),*ServiceTarget);
}
FString FS47FreeformWorld::QuickLabel() const
{
 if(!S47ArrayWork::QuickRepair()||!HasArrayFault()||Service>4)return FString();
 const FString Part=ServicePart(),Title=SupplyTitle(Part);
 const FString Status=ServiceKind==S47ArrayWork::EFault::None?FString(TEXT("OFF REMOTE")):DishStatus(ServiceTarget);
 if(bQuickWork)
 {
  if(DishWaits())return FString::Printf(TEXT("%s / %s (step %d of %d)"),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps),QuickPressed+1,QuickSteps);
  return FString::Printf(TEXT("%s / %s, %d%%"),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed-1,QuickSteps),FMath::Clamp(FMath::FloorToInt32(100*(QuickTotal>0?QuickDone/QuickTotal:0.)),0,99));
 }
 return InventoryCount(Part)>0?FString::Printf(TEXT("%s / %s / fit the %s"),*ServiceTarget,*Status,*Title):FString::Printf(TEXT("%s / %s / needs a %s, none in your pouch"),*ServiceTarget,*Status,*Title);
}
FString FS47FreeformWorld::BranchWorkLine(const FS47ArrayWear::FBranch& B) const
{
 using S47ArrayWork::EStep;
 if(Wear.Job!=B.Id)return FString();
 const int32 Need=Wear.NeedUnits(B.Id);
 const FString Part=BranchPart(B);
 if(BranchWaits())return FString::Printf(TEXT("E: %s (step %d of %d)"),*S47ArrayWork::HandStep(Part,HandPressed,HandSteps),HandPressed+1,HandSteps);
 switch(EStep(Wear.Step))
 {
 case EStep::Opening:return TEXT("opening the box");
 case EStep::Open:
 {
  if(Wear.Swapped>=Need)return TEXT("closing the box");
  if(InventoryCount(Part)<=0)return FString::Printf(TEXT("box open: it needs a %s, none in your pouch"),*SupplyTitle(Part));
  return HandTotal>0?FString(TEXT("box open")):FString::Printf(TEXT("box open: E to fit the %s"),*SupplyTitle(Part));
 }
 case EStep::Swapping:
 {
  if(HandTotal>0)return FString::Printf(TEXT("%s, step %d of %d, %d%%"),*S47ArrayWork::HandStep(Part,HandPressed-1,HandSteps),HandPressed,HandSteps,FMath::Clamp(FMath::FloorToInt32(100*HandDone/HandTotal),0,99));
  const double K=FMath::Clamp(Wear.JobSeconds/FMath::Max(.1,S47ArrayWork::SwapSeconds(Part)),0.,.99);
  return FString::Printf(TEXT("fitting %s %d of %d, %d%%"),*SupplyTitle(Part),Wear.Swapped+1,Need,FMath::FloorToInt32(100*K));
 }
 case EStep::Closing:return TEXT("closing the box");
 case EStep::Testing:return TEXT("movement test: the dishes turning back up");
 case EStep::Peaking:return TEXT("peak the dishes");
 default:return FString();
 }
}
void FS47FreeformWorld::QuickSay(const FString& Line)
{
 if(Line.IsEmpty()||Line==QuickSaid)return;
 QuickSaid=Line;if(M&&M->UI)M->UI->Toast(ServiceWords(Line),4);
}
void FS47FreeformWorld::ToolKnock(double Dt,const FVector& At,const FString& Part)
{
 // ARRAY-SOUND: the hand tools of the jobs in the box (S47ArrayMini's made sounds), at the box, now and then while the work goes on
 if(!S47ArrayWork::Sound()||!M||!IsValid(M->Audio)||At.IsNearlyZero())return;
 ToolIn-=Dt;if(ToolIn>0)return;
 ToolIn=S47ArrayWork::ToolBeatSeconds*FMath::FRandRange(.8f,1.25f);
 FS47Sound O;O.At=At+FVector(0,.6,0);O.Gain=.65f;O.Rate=FMath::FRandRange(.95f,1.05f);O.Dest=TEXT("outdoor");
 M->Audio->Sfx(S47ArrayMini::Synth(M->Audio.Get(),S47ArrayWork::ToolSound(Part,ToolBeat++)),O);
}

// ---- a single dish: E at its cabinet starts the hand job, each E after it the next step ----
bool FS47FreeformWorld::QuickServiceUse()
{
 if(!S47ArrayWork::QuickRepair()||!Ready()||!HasArrayFault()||Service>4)return false;
 const FString Part=ServicePart(),Title=SupplyTitle(Part);
 const FVector At=InteractionPoint(TEXT("ff:service"));
 if(bQuickWork)
 {
  QuickSaid.Empty();
  if(DishWaits())
  {
   const FString Next=S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps);
   HandPressSound(At,QuickPart,QuickPressed,QuickSteps);++QuickPressed;
   QuickSay(FString::Printf(TEXT("%s: step %d of %d, %s."),*ServiceTarget,QuickPressed,QuickSteps,*Next));
  }
  else QuickSay(QuickTaskLine());
  return true;
 }
 const bool bSab=bSabotaged&&S47ArrayWork::Sabotage();
 const FString Trace=bSab?S47ArrayWork::TraceWords(SabTrace)+TEXT(" "):FString();
 const FString Inside=ServiceKind==S47ArrayWork::EFault::None?FString(TEXT("The command relay has failed. It needs a drive relay.")):S47ArrayWork::Inside(ServiceKind,bSab);
 if(Service<4){Service=4;if(M->Audio){FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=.7f;M->Audio->Sfx(TEXT("doorMetal"),O);}} // LOCAL and the hatch open, as before
 if(InventoryCount(Part)<=0)
 {
  Change(FString::Printf(TEXT("%s: hatch open. %s%s Your pouch has none: Caliche sells them; unpack the parcel at GARAGE RECEIVING and come back."),*ServiceTarget,*Trace,*Inside));
  return true;
 }
 bQuickWork=true;bQuickAway=false;QuickPart=Part;bQuickTwist=bSab&&ServiceKind==S47ArrayWork::EFault::NoPower&&!bMiniSpliced;
 QuickTotal=S47ArrayWork::QuickSeconds(Part,bQuickTwist);QuickDone=0;ToolBeat=0;QuickSaid.Empty();
 QuickSteps=S47ArrayWork::RepairSteps();QuickPressed=1;HandPressSound(At,Part,0,QuickSteps);
 UE_LOG(LogTemp,Display,TEXT("S47: quick repair: %s, %s in, %.0f s, %d presses%s"),*ServiceTarget,*Part,QuickTotal,QuickSteps,bQuickTwist?TEXT(" (the cut feed first)"):TEXT(""));
 const FString First=QuickSteps>1?FString::Printf(TEXT("Step 1 of %d: %s."),QuickSteps,*S47ArrayWork::HandStep(Part,0,QuickSteps)):FString::Printf(TEXT("Fitting the %s, about %.0f s."),*Title,QuickTotal);
 Change(FString::Printf(TEXT("%s: hatch open. %s%s %s%s Stay at the cabinet."),*ServiceTarget,*Trace,*Inside,bQuickTwist?TEXT("The cut feed is twisted back first. "):TEXT(""),*First));
 return true;
}
bool FS47FreeformWorld::StartQuickTest()
{
 // ServiceUse's stage 6, by itself: the five-degree out-and-back test on the dish's own encoder
 if(!HasArrayFault()||(Service!=5&&Service!=6)||!TestPower()||ServiceDishIndex()<0||!M||!M->Web)return false;
 const int32 I=ServiceDishIndex();
 ServiceAz=M->Web->DishAz(I);ServiceEl=M->Web->DishEl(I);Service=7;Settle=0;M->Web->PointDish(I,ServiceAz+5,ServiceEl,2.2,true);
 return true;
}
void FS47FreeformWorld::StepQuick(double Dt)
{
 if(!S47ArrayWork::QuickRepair()){bQuickWork=false;return;}
 if(!Ready())return;
 const double D=FMath::Min(Dt,.1);
 if(bQuickWork&&(!HasArrayFault()||Service!=4||QuickPart!=ServicePart()))bQuickWork=false; // mended some other way, or another fault
 if(bQuickWork)
 {
  const FVector At=InteractionPoint(TEXT("ff:service"));
  if(!Near(At,S47ArrayWork::QuickReach)){bQuickAway=true;QuickSay(FString::Printf(TEXT("%s: the %s is half in. Go back to its cabinet to finish."),*ServiceTarget,*SupplyTitle(QuickPart)));return;}
  if(bQuickAway){bQuickAway=false;QuickSaid.Empty();}
  if(DishWaits()){QuickSay(FString::Printf(TEXT("%s: done. Next, E: %s (step %d of %d)."),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps),QuickPressed+1,QuickSteps));return;} // the hands wait for the next press
  QuickDone=FMath::Min(QuickDone+D,S47ArrayWork::HandGate(QuickTotal,QuickSteps,QuickPressed));
  ToolKnock(D,At,bQuickTwist&&QuickDone<S47ArrayWork::QuickHatchSeconds+S47ArrayWork::QuickTwistSeconds?FString(TEXT("splice_kit")):QuickPart);
  if(bQuickTwist&&QuickDone>=S47ArrayWork::QuickHatchSeconds+S47ArrayWork::QuickTwistSeconds)bMiniSpliced=true;
  if(QuickDone<QuickTotal-1e-6)return;
  bQuickWork=false;
  const FString Part=QuickPart,Title=SupplyTitle(Part);
  if(!Consume(Part)){Change(FString::Printf(TEXT("%s: the %s is no longer in your pouch."),*ServiceTarget,*Title));return;}
  Service=5;
  UE_LOG(LogTemp,Display,TEXT("S47: quick repair: %s fitted at %s"),*Part,*ServiceTarget);
  if(M->Audio){FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=.6f;M->Audio->Sfx(TEXT("doorClose"),O);}
  if(StartQuickTest())Change(FString::Printf(TEXT("%s: the %s is in and the hatch shut. The drive runs its out-and-back test by itself."),*ServiceTarget,*Title));
  else{Service=6;Change(FString::Printf(TEXT("%s: the %s is in and the hatch shut. NO POWER for its test: restore the mains or start the generator behind the control room; the test then runs by itself."),*ServiceTarget,*Title));}
  return;
 }
 // a fitted part waiting for its test (no power then, or an older save stood there): it runs as soon as it can
 if(HasArrayFault()&&(Service==5||Service==6)&&M->Web&&M->Web->Area()==TEXT("saro")&&StartQuickTest())
  Change(FString::Printf(TEXT("%s: power for its test; the drive turns out and back by itself."),*ServiceTarget));
}
bool FS47FreeformWorld::QuickBackInService()
{
 // the dish reports itself back: no trip to a terminal; an open work order is signed off by the passed test (CompleteServiceGuide)
 if(!S47ArrayWork::QuickRepair()||!M||!M->Freeform)return false;
 Change(FString::Printf(TEXT("%s back in service: its drive passed the out-and-back test and answers remote again. ARRAY %d/27."),*ServiceTarget,M->Freeform->ArrayUpCount()));
 M->Freeform->QuickSignOff();
 return true;
}

// ---- a branch: E at its junction starts one hand job for the parts in the pouch, each E after it the next step ----
bool FS47FreeformWorld::QuickBranchUse(const FS47ArrayWear::FBranch& B)
{
 using S47ArrayWork::EStep;
 if(!S47ArrayWork::QuickRepair()||!S47ArrayWork::Steps()||!Ready())return false;
 const FString Id(B.Id);
 if(!Wear.Job.IsEmpty()&&Wear.Job!=Id)
 {
  const FS47ArrayWear::FBranch* Other=FS47ArrayWear::Branch(Wear.Job);
  Change(FString::Printf(TEXT("%s: another branch's box is open%s. Finish that one first."),B.Title,Other?*FString::Printf(TEXT(" (%s at %s)"),Other->Title,Other->Junction):TEXT("")));
  return true;
 }
 if(Wear.Job==Id)
 {
  // in hand: the next press, or where it is; a box that waits for parts (or, from an older save, for the peaking) goes on from here
  StepSaid.Empty();
  if(Wear.Step==int32(EStep::Peaking)){FinishBranch(Id);return true;}
  if(BranchWaits())
  {
   const FString Part=BranchPart(B);
   HandPressSound(CabinetPoint(B.Junction),Part,HandPressed,HandSteps);++HandPressed;
   if(M->UI)M->UI->Toast(FString::Printf(TEXT("%s: step %d of %d, %s."),B.Title,HandPressed,HandSteps,*S47ArrayWork::HandStep(Part,HandPressed-1,HandSteps)),4);
   return true;
  }
  if(Wear.Step==int32(EStep::Open)&&HandTotal<=0&&Wear.Swapped<Wear.NeedUnits(Id)&&Near(CabinetPoint(B.Junction),S47ArrayWork::StepReach)&&HandBegin(B))return true; // the parts brought: a second job
  if(Wear.Step==int32(EStep::Open)){QuickBranchNext(B,true);return true;}
  if(M->UI)M->UI->Toast(FString::Printf(TEXT("%s: %s."),B.Title,*BranchWorkLine(B)),4);
  return true;
 }
 // shut: it opens and the work starts only with the first part in the pouch
 const FString First=AqUnitItem(B,0);const FString Missing=BranchNeeds(B);
 if(InventoryCount(First)<=0)
 {
  const bool bSplice=First==TEXT("splice_kit");
  Change(FString::Printf(TEXT("%s: %d antennas out, %s. It takes %s. %s"),B.Title,B.Dishes.Num(),*S47ArrayWork::StatusWord(S47ArrayWork::BranchFault(Id),false),*Missing,
   bSplice?TEXT("Make up the splice at CALIBRATION / REPAIR from two good antenna leads and foil."):TEXT("Caliche sells them; unpack the parcel at GARAGE RECEIVING.")));
  return true;
 }
 if(First==TEXT("fuse")&&BranchStrandsFeeder(B,M->Freeform->PowerFault())){Change(FString(B.Title)+TEXT(": SERVICE BAY FEEDER needs your control fuse first. Restore mains, then repair this branch; the parts stay in your pouch."));return true;}
 if(BranchStep(Id,0))HandBegin(B); // the box opens (and the line says so) with the first step in hand; StepBranchJob carries on from there
 return true;
}
void FS47FreeformWorld::QuickBranchNext(const FS47ArrayWear::FBranch& B,bool bHere)
{
 using S47ArrayWork::EStep;
 if(Wear.Job!=B.Id){HandTotal=0;return;}
 if(!bHere||Wear.Step!=int32(EStep::Open)||!Near(CabinetPoint(B.Junction),S47ArrayWork::StepReach))return; // the box waits for the hands
 const FString Id(B.Id);const int32 Need=Wear.NeedUnits(Id);
 const auto Say=[this](const FString& Line){if(Line!=StepSaid){StepSaid=Line;if(M->UI)M->UI->Toast(Line,4);}};
 if(Wear.Swapped<Need)
 {
  const FString Part=AqUnitItem(B,Wear.Swapped);
  if(BranchWaits()){Say(FString::Printf(TEXT("%s: done. Next, E: %s (step %d of %d)."),B.Title,*S47ArrayWork::HandStep(Part,HandPressed,HandSteps),HandPressed+1,HandSteps));return;}
  if(HandTotal>0&&HandDone>=HandTotal-1e-6)HandTotal=0; // what the pouch had is in; the rest waits for its parts
  if(InventoryCount(Part)<=0){HandTotal=0;Say(FString::Printf(TEXT("%s: the box stays open; it needs a %s and your pouch has none. Caliche sells them; unpack the parcel at GARAGE RECEIVING."),B.Title,*SupplyTitle(Part)));return;}
  if(HandTotal<=0){Say(FString::Printf(TEXT("%s: the box is open. E to fit the %s."),B.Title,*SupplyTitle(Part)));return;}
  if(Part==TEXT("fuse")&&BranchStrandsFeeder(B,M->Freeform->PowerFault())){Say(FString(B.Title)+TEXT(": SERVICE BAY FEEDER needs your control fuse first. Restore mains, then go on here; the parts stay in your pouch."));return;}
  Wear.Step=int32(EStep::Swapping);Wear.JobSeconds=0;
  if(M->Audio&&Wear.Swapped==0){FS47Sound O;O.At=CabinetPoint(B.Junction)+FVector(0,.5,0);O.Gain=.7f;M->Audio->Sfx(TEXT("metalTap"),O);}
  return;
 }
 HandTotal=0;
 BranchStep(Id,2); // every part in: the box shuts and the movement test runs
}

// ---- ARRAY-SOUND: the pedestals, the turning dishes, the mesh ----
bool FS47FreeformWorld::ArrayVoiceTo(FArrayVoice& V,const FString& Key,const FString& Name,int32 Dish,const FVector& At,double Level,double Dt,double Ref,double Roll,double Far)
{
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||Name.IsEmpty())return false;
 if(V.Src.IsValid()){bool bEnded=false;{FS47AudioContext::FBatch B(*A->Ctx);bEnded=V.Src->Ended();}if(bEnded)V=FArrayVoice();} // stopped by someone else: made again
 if(!V.Src.IsValid())
 {
  if(Dish<0||Level<=0)return false;
  TSharedPtr<FS47PannerNode> Pan;
  {
   FS47AudioContext::FBatch B(*A->Ctx);
   Pan=A->Ctx->CreatePanner();
   Pan->PanningModel=TEXT("equalpower");Pan->DistanceModel=ES47DistanceModel::Inverse;Pan->RefDistance=Ref;Pan->RolloffFactor=Roll;Pan->MaxDistance=Far;
   Pan->SetPosition(At.X,At.Y,At.Z);Pan->Connect(A->OutdoorBus.IsValid()?A->OutdoorBus:A->SfxBus); // muffled from indoors, as other outdoor sounds
  }
  FS47Sound O;O.Gain=0;O.bLoop=true;O.DestNode=Pan;O.Rate=.97f+.006f*float((Dish*37)%10);O.From=FMath::FRandRange(0.f,6.f);
  const FS47Play P=A->LoopSfx(Key,Name,O);
  if(!P.IsValid()){FS47AudioContext::FBatch B(*A->Ctx);Pan->Disconnect();return false;}
  V.Pan=Pan;V.Gain=P.Gain;V.Src=P.Src;V.Dish=Dish;V.Level=0;V.Quiet=1;
 }
 double To=Level;
 if(Dish!=V.Dish)
 {
  // another dish: down to nothing where it is, then moved there and up again (no jump in the air)
  To=0;
  if(V.Quiet>.35&&Dish>=0){FS47AudioContext::FBatch B(*A->Ctx);V.Pan->SetPosition(At.X,At.Y,At.Z);V.Dish=Dish;To=Level;}
 }
 if(FMath::Abs(To-V.Level)>.004||(To<=0&&V.Level>0))
 {
  FS47AudioContext::FBatch B(*A->Ctx);V.Gain->Gain.SetTargetAtTime(To,A->Ctx->CurrentTime(),.12);V.Level=FMath::Max(0.,To);
 }
 V.Quiet=V.Level<=0?V.Quiet+Dt:0;
 return true;
}
void FS47FreeformWorld::StopArrayVoices(float Fade)
{
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->Audio)&&M->Audio->Ctx.IsValid();
 const auto StopVoice=[&](FArrayVoice& V,const TCHAR* Key)
 {
  if(!V.Src.IsValid()){V=FArrayVoice();return;}
  if(bLive){M->Audio->Stop(Key,Fade);TSharedPtr<FS47PannerNode> P=V.Pan;if(P.IsValid())M->Audio->Ctx->SetTimeout(double(Fade)+.5,[P]{P->Disconnect();});}
  V=FArrayVoice();
 };
 for(int32 K=0;K<3;++K)StopVoice(HumVoice[K],AqHumKeys[K]);
 for(int32 K=0;K<2;++K)StopVoice(SlewVoice[K],AqSlewKeys[K]);
}
void FS47FreeformWorld::StepArraySound(double Dt)
{
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 const bool bOn=S47ArrayWork::Sound()&&bActive&&A&&A->Ctx.IsValid()&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==TEXT("saro")&&M->Player&&M->Freeform;
 if(!bOn){StopArrayVoices(.4f);DishWasMoving.Reset();return;}
 ArraySoundT+=Dt;
 const int32 N=M->Web->DishCount();
 if(PedestalAt.Num()!=N){PedestalAt.Init(FVector::ZeroVector,N);HumWas.Init(0.,N);}
 const FVector2D Me(M->Player->Pos.X,M->Player->Pos.Z);
 const bool bPower=TestPower();
 struct FNear{int32 I=0;double D=0,L=0;};
 TArray<FNear> Hums,Moving;
 const auto Where=[this](int32 I){if(PedestalAt[I].IsNearlyZero())PedestalAt[I]=CabinetPoint(M->Web->DishId(I));return PedestalAt[I].IsNearlyZero()?FVector(M->Web->DishX(I),.2,M->Web->DishZ(I)):PedestalAt[I];};
 for(int32 I=0;I<N;++I)
 {
  const FString Id=M->Web->DishId(I);const FVector P=Where(I);
  const double D=FVector2D::Distance(Me,FVector2D(P.X,P.Z));
  const S47ArrayWork::EFault K=DishFault(Id);
  // the pedestal's hum, with the station's power (mains or the generator): working full, NO POWER none, NO DRIVE weak, SKEWED stuttering
  const double L=bPower?S47ArrayWork::PedestalHum(K,D,ArraySoundT,GetTypeHash(Id)):0.;
  if(K==S47ArrayWork::EFault::Skewed&&L>.5&&HumWas[I]<.1&&D<8)
  {FS47Sound O;O.At=P+FVector(0,.6,0);O.Gain=.05f;O.Rate=FMath::FRandRange(1.4f,1.8f);O.Dest=TEXT("outdoor");A->Sfx(TEXT("click"),O);} // the burnt relay's tick as it cuts back in
  HumWas[I]=L;
  if(L>0)Hums.Add({I,D,L});
  if(M->Web->DishMoving(I))Moving.Add({I,FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I))),1.});
 }
 // the three nearest pedestals that make a sound are heard (three voices moved from dish to dish as one walks)
 {
  Hums.Sort([](const FNear& X,const FNear& Y){return X.D<Y.D;});
  TArray<int32> Want;for(int32 K=0;K<Hums.Num()&&K<3;++K)Want.Add(Hums[K].I);
  int32 Take[3]={-1,-1,-1};
  for(int32 V=0;V<3;++V)if(Want.Contains(HumVoice[V].Dish)){Take[V]=HumVoice[V].Dish;Want.Remove(HumVoice[V].Dish);}
  for(int32 V=0;V<3;++V)if(Take[V]<0&&Want.Num()){Take[V]=Want[0];Want.RemoveAt(0);}
  // the transformer hum the station's cabinets have (night/hum0, CC0); looked up only when a voice is to be made
  const bool bAllMade=HumVoice[0].Src.IsValid()&&HumVoice[1].Src.IsValid()&&HumVoice[2].Src.IsValid();
  const FString Name=bAllMade?FString(TEXT("night:hum")):A->Recorded(TEXT("hum"),FString());
  for(int32 V=0;V<3;++V)
  {
   const int32 I=Take[V];double L=0;for(const FNear& H:Hums)if(H.I==I)L=H.L;
   ArrayVoiceTo(HumVoice[V],AqHumKeys[V],Name,I,I>=0?Where(I)+FVector(0,.8,0):FVector::ZeroVector,AqHumGain*L,Dt,2.,1.2,30.);
  }
 }
 // the dishes that turn, heard where they stand: the recorded slew at the two nearest (obsArraySlew), the contactor as each near one
 // starts and stops; under them the made motor bed of FS47FreeformSession::StepEquipmentFeedback, as before
 {
  Moving.Sort([](const FNear& X,const FNear& Y){return X.D<Y.D;});
  int32 Take[2]={-1,-1};TArray<int32> Want;for(int32 K=0;K<Moving.Num()&&K<2;++K)if(Moving[K].D<AqSlewReach)Want.Add(Moving[K].I);
  for(int32 V=0;V<2;++V)if(Want.Contains(SlewVoice[V].Dish)){Take[V]=SlewVoice[V].Dish;Want.Remove(SlewVoice[V].Dish);}
  for(int32 V=0;V<2;++V)if(Take[V]<0&&Want.Num()){Take[V]=Want[0];Want.RemoveAt(0);}
  for(int32 V=0;V<2;++V)
  {
   const int32 I=Take[V];
   ArrayVoiceTo(SlewVoice[V],AqSlewKeys[V],TEXT("obsArraySlew"),I,I>=0?FVector(M->Web->DishX(I),3.,M->Web->DishZ(I)):FVector::ZeroVector,I>=0?AqSlewGain:0.,Dt,6.,1.,80.);
  }
  if(DishWasMoving.Num()!=N){DishWasMoving.Init(0,N);for(int32 I=0;I<N;++I)DishWasMoving[I]=M->Web->DishMoving(I)?1:0;}
  else
  {
   TArray<FNear> Turns;
   for(int32 I=0;I<N;++I){const uint8 Now=M->Web->DishMoving(I)?1:0;if(Now!=DishWasMoving[I]){const double D=FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));if(D<AqClunkReach)Turns.Add({I,D,double(Now)});}DishWasMoving[I]=Now;}
   Turns.Sort([](const FNear& X,const FNear& Y){return X.D<Y.D;});
   for(int32 K=0;K<Turns.Num()&&K<3;++K)
   {
    const FVector P=Where(Turns[K].I)+FVector(0,.8,0);
    A->Contactor(P,Turns[K].L>0?.4f:.3f); // the drive's contactor pulling in, the brake falling as it stops
    if(Turns[K].L>0){FS47Sound O;O.At=P;O.Gain=.3f;O.Rate=FMath::FRandRange(.94f,1.06f);O.Dest=TEXT("outdoor");O.When=.08f;A->Sfx(TEXT("obsArrayDrive"),O);}
   }
  }
 }
 // the wind in the nearest reflector's mesh (ARRAY-SOUND: a named placeholder, silent until array_mesh_wind is recorded)
 WindIn-=Dt;
 if(WindIn<=0)
 {
  WindIn=FMath::FRandRange(7.f,15.f);
  int32 Best=-1;double Close=15;for(int32 I=0;I<N;++I){const double D=FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));if(D<Close){Close=D;Best=I;}}
  if(Best>=0){FS47Sound O;O.At=FVector(M->Web->DishX(Best),6.,M->Web->DishZ(Best));O.Gain=.4f;O.Dest=TEXT("outdoor");A->Sfx(S47ArrayWork::MeshWind,O);}
 }
}
