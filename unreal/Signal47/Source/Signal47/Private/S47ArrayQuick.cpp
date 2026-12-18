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
#include "S47HUD.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47IndoorAudio.h"
#include "S47Three.h"
#include "S47SoundExport.h"
#include "S47Ambience.h"
#include "S47Wind.h"

namespace S47ArrayQuickLocal
{
 FString AqUnitItem(const FS47ArrayWear::FBranch& B,int32 Index){for(const auto& N:B.Needs){if(Index<N.Count)return N.Item;Index-=N.Count;}return FString();}
 // ARRAY-SOUND4-20261124 (Tom, 0.9.201: "I do not hear the arrays moving"): the slew was 0.22 of a 60-500 Hz drone falling from 6 m
 // (within 70 m): at a dish under the idling truck and the pedestals' own hum, and from the control room (the nearest dish 40 m off)
 // 0.04 of it behind a 550 Hz low-pass. Now 0.6 falling from 8 m within 150 m (at 5 m about the standby generator at 5 m and
 // brighter with the whine; at 20 m 0.24), indoors never under AqIndoorSlew of its rank (the rumble through the wall).
 constexpr double AqHumGain=.2,AqSlewGain=.6,AqSlewRef=8,AqSlewFar=200,AqSlewReach=150,AqClunkReach=120;
 constexpr double AqIndoorSlew=.25,AqWhineGain=.3,AqWhineRate=2.3,AqDriveGain=.5,AqIndoorDrive=.2;
 // the brakes' THUNK as the last dish reaches its target: at the three nearest of those that turned (1, 0.6, 0.4), after a turn of
 // at least AqRunLeast seconds (the tracking's small corrections make none); indoors a thump through the wall
 constexpr double AqThunkGain=1.8,AqThunkRef=10,AqThunkReach=200,AqIndoorThunk=.8,AqRunLeast=1.2,AqLogGap=3;
 // TURN-ENVELOPE-20261124: a short step's end at the nearest dish that turned: the contactor's light clack and a small brake clunk
 // (thudSoft a little down), through the walls indoors as the slew (low-passed), never under their floors indoors
 constexpr double AqClackGain=.8,AqIndoorClack=.35,AqClunkGain=.9,AqIndoorClunk=.4;
 // what a voice of gain 1 comes to at Dist metres through its panner (the inverse law at roll-off 1, FS47PannerNode::DistanceGain)
 double AqFall(double Dist,double Ref){return Ref/FMath::Max(Dist,Ref);}
 // a voice's gain so that from indoors (Interior 0..1) it is heard at no less than Floor, whatever its distance
 double AqLift(double Gain,double Dist,double Ref,double Interior,double Floor)
 {
  const double Heard=Gain*AqFall(Dist,Ref),Least=FMath::Clamp(Interior,0.,1.)*Floor;
  return Heard>=Least||Heard<=1e-6?Gain:Gain*Least/Heard;
 }
 // The THUNK into Dest (a chain placed at the dish): the made clip (night/arraythunk, Scripts/make-array-sounds.py), else layered from
 // what there is: the steel door's slam an octave down, a soft thud near two octaves down under it, a second knock. False: layered.
 bool AqThunk(US47Audio* Au,const TSharedPtr<FS47AudioNode>& Dest,double Gain)
 {
  if(!Au||!Dest.IsValid()||Gain<=0)return true;
  const FString Made=Au->Recorded(TEXT("arraythunk"),FString());
  if(!Made.IsEmpty()){FS47Sound O;O.Gain=float(Gain);O.Rate=FMath::FRandRange(.95f,1.03f);O.DestNode=Dest;Au->Sfx(Made,O);return true;}
  FS47Sound Door;Door.Gain=float(.25*Gain);Door.Rate=.5f;Door.DestNode=Dest;Au->Sfx(TEXT("doorMetal"),Door);
  FS47Sound Thud;Thud.Gain=float(.3*Gain);Thud.Rate=.3f;Thud.DestNode=Dest;Au->Sfx(TEXT("thudSoft"),Thud);
  FS47Sound Knock;Knock.Gain=float(.16*Gain);Knock.Rate=.45f;Knock.When=.11f;Knock.DestNode=Dest;Au->Sfx(TEXT("thudSoft"),Knock);
  return false;
 }
 const TCHAR* const AqHumKeys[3]={TEXT("arrayHum0"),TEXT("arrayHum1"),TEXT("arrayHum2")};
 const TCHAR* const AqSlewKeys[12]={TEXT("arraySlew0"),TEXT("arraySlew1"),TEXT("arraySlew2"),TEXT("arraySlew3"),TEXT("arraySlew4"),TEXT("arraySlew5"),TEXT("arraySlew6"),TEXT("arraySlew7"),TEXT("arraySlew8"),TEXT("arraySlew9"),TEXT("arraySlew10"),TEXT("arraySlew11")};
}
using namespace S47ArrayQuickLocal;

// ---- the short hand job (s47.loop.RepairSteps): its steps done in the drawn box, the swap time running between them ----
TArray<double> FS47FreeformWorld::HandRunTimes(TArray<FString>* Items) const
{
 TArray<double> Times;if(Items)Items->Reset();
 for(int32 U=0;U<HandUnits.Num();++U)
 {
  if(U==0||HandUnits[U]!=HandUnits[U-1]){Times.Add(0);if(Items)Items->Add(HandUnits[U]);}
  Times.Last()+=S47ArrayWork::SwapSeconds(HandUnits[U]);
 }
 return Times;
}
double FS47FreeformWorld::HandGateNow() const{return S47ArrayWork::HandGateRuns(HandRunTimes(),HandSteps,HandPressed);}
bool FS47FreeformWorld::DishWaits() const{return bQuickWork&&QuickPressed<QuickSteps&&QuickDone>=S47ArrayWork::HandGate(QuickTotal,QuickSteps,QuickPressed)-1e-6;}
bool FS47FreeformWorld::BranchWaits() const{return !Wear.Job.IsEmpty()&&HandTotal>0&&HandPressed<HandSteps*HandRunTimes().Num()&&HandDone>=HandGateNow()-1e-6;}
bool FS47FreeformWorld::HandWaits() const{return S47ArrayWork::QuickRepair()&&(DishWaits()||BranchWaits());}
bool FS47FreeformWorld::MiniRunsClock() const
{
 return S47ArrayWork::QuickRepair()&&Mini.IsValid()&&Mini->Steps>0&&M&&M->Hud&&MiniPanel.IsValid()&&M->Hud->ModalWidget()==MiniPanel.Pin();
}
FString FS47FreeformWorld::BranchPart(const FS47ArrayWear::FBranch& B) const
{
 // the part the job's next (or current) step is on: the run the presses so far have reached
 if(HandTotal>0&&HandUnits.Num())
 {
  TArray<FString> Items;HandRunTimes(&Items);
  const int32 Run=FMath::Clamp((BranchWaits()?HandPressed:FMath::Max(0,HandPressed-1))/FMath::Max(1,HandSteps),0,Items.Num()-1);
  return Items[Run];
 }
 return AqUnitItem(B,FMath::Min(Wear.Swapped,FMath::Max(0,Wear.NeedUnits(B.Id)-1)));
}
void FS47FreeformWorld::HandPressSound(const FVector& At,const FString& Part,int32 Index,int32 Steps)
{
 if(!S47ArrayWork::Sound()||!M||!IsValid(M->Audio)||At.IsNearlyZero())return;
 FS47Sound O;O.At=At+FVector(0,.6,0);O.Gain=.8f;O.Rate=FMath::FRandRange(.96f,1.04f);O.Dest=TEXT("outdoor");
 M->Audio->Sfx(S47ArrayMini::Synth(M->Audio.Get(),S47ArrayWork::PressSound(Part,Index,Steps)),O);
 ToolIn=S47ArrayWork::ToolBeatSeconds;
}
bool FS47FreeformWorld::HandBegin(const FS47ArrayWear::FBranch& B)
{
 // one hand job for the parts the pouch has from here on (in their order); the rest, if any, is a second job when they are brought
 TMap<FString,int32> Have;HandUnits.Reset();
 for(int32 U=Wear.Swapped;U<Wear.NeedUnits(B.Id);++U)
 {
  const FString Part=AqUnitItem(B,U);int32& H=Have.FindOrAdd(Part,-1);if(H<0)H=PartsAtHand(Part); // PARTS-AT-HAND-20261124: the parcel at hand too
  if(H<=0)break;--H;HandUnits.Add(Part);
 }
 double Total=0;for(const double T:HandRunTimes())Total+=T;
 if(Total<=0){HandUnits.Reset();HandTotal=0;return false;}
 HandTotal=Total;HandDone=0;HandSteps=S47ArrayWork::RepairSteps();HandPressed=0;MiniRun=-1;StepSaid.Empty();
 {
  // PARTS-AT-HAND-20261124: what the job covers comes out of the parcel into the pouch now (the parts are spent as they go in, as before)
  TMap<FString,int32> Need;for(const FString& U:HandUnits)++Need.FindOrAdd(U);
  TArray<FString> Out;for(const auto& N:Need){const FString Line=PullParts(N.Key,N.Value);if(!Line.IsEmpty())Out.Add(Line);}
  if(Out.Num()&&M&&M->UI)M->UI->Toast(FString::Join(Out,TEXT(" ")),4);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: quick repair: %s by hand, %d units, %d steps each run, %.0f s of work"),B.Id,HandUnits.Num(),HandSteps,Total);
 return true;
}
bool FS47FreeformWorld::OpenQuickMini(const FS47ArrayWear::FBranch* B)
{
 // the drawn box, on the job the fault and the pouch call for, at the step the job stands at
 if(!Ready()||!M->UI)return false;
 if(B)
 {
  if(HandTotal<=0||!HandUnits.Num())return false;
  TArray<FString> Items;const TArray<double> Times=HandRunTimes(&Items);
  const int32 Run=FMath::Clamp((BranchWaits()||HandPressed==0?HandPressed:HandPressed-1)/FMath::Max(1,HandSteps),0,Items.Num()-1);
  int32 Units=0;{int32 R=-1;for(int32 U=0;U<HandUnits.Num();++U){if(U==0||HandUnits[U]!=HandUnits[U-1])++R;if(R==Run)++Units;}}
  const S47ArrayMini::EGame G=S47ArrayMini::GameFor(Items[Run]);if(G==S47ArrayMini::EGame::None)return false;
  if(!OpenMini(1,G,FMath::Max(1,Units),FString(B->Title)+TEXT(" JUNCTION / ")+S47ArrayMini::Title(G),Items[Run],B->Id,false,false,true))return false;
  Mini->BeginShort(HandSteps,FMath::Clamp(HandPressed-Run*HandSteps,0,HandSteps));MiniRun=Run;
  return true;
 }
 if(!bQuickWork)return false;
 const S47ArrayMini::EGame G=S47ArrayMini::GameFor(QuickPart);if(G==S47ArrayMini::EGame::None)return false;
 if(!OpenMini(3,G,1,ServiceTarget+TEXT(" DRIVE CABINET / ")+S47ArrayMini::Title(G),QuickPart,FString(),false,false,true))return false;
 Mini->BeginShort(QuickSteps,QuickPressed);MiniRun=0;
 return true;
}
void FS47FreeformWorld::CloseQuickMini()
{
 if(!Mini.IsValid()||Mini->Steps<=0)return;
 const bool bUp=M&&M->Hud&&MiniPanel.IsValid()&&M->Hud->ModalWidget()==MiniPanel.Pin();
 Mini.Reset();MiniFor=0;MiniRun=-1;
 if(bUp&&M->UI)M->UI->Close(true);
}
void FS47FreeformWorld::SyncQuickMini()
{
 // each frame: the box's hands held while a step's share of the time runs, and how far it is; a branch's next run of parts on the box
 if(!Mini.IsValid()||Mini->Steps<=0)return;
 if(MiniFor==3)
 {
  if(!bQuickWork){CloseQuickMini();return;}
  const double From=S47ArrayWork::HandGate(QuickTotal,QuickSteps,FMath::Max(0,QuickPressed-1)),To=S47ArrayWork::HandGate(QuickTotal,QuickSteps,QuickPressed);
  Mini->bWorking=QuickPressed>0&&!DishWaits()&&QuickDone<QuickTotal-1e-6;Mini->WorkK=To>From?(QuickDone-From)/(To-From):1.;
  return;
 }
 if(MiniFor==1)
 {
  const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(MiniBranch);
  if(!B||Wear.Job!=MiniBranch||HandTotal<=0){CloseQuickMini();return;}
  const double Gate=HandGateNow(),From=S47ArrayWork::HandGateRuns(HandRunTimes(),HandSteps,FMath::Max(0,HandPressed-1));
  const bool bWaits=BranchWaits()||HandPressed==0;
  Mini->bWorking=!bWaits&&HandDone<HandTotal-1e-6;Mini->WorkK=Gate>From?(HandDone-From)/(Gate-From):1.;
  // the steps of this run done and its time run: the next part's job on the same box
  if(bWaits&&HandPressed>0&&HandPressed%FMath::Max(1,HandSteps)==0&&HandPressed/FMath::Max(1,HandSteps)!=MiniRun)OpenQuickMini(B);
 }
}

// ---- the words ----
FString FS47FreeformWorld::QuickTaskLine() const
{
 if(!S47ArrayWork::QuickRepair()||!HasArrayFault())return FString();
 const FString Part=ServicePart(),Title=SupplyTitle(Part);
 if(bQuickWork&&Service==4)
 {
  if(DishWaits())return FString::Printf(TEXT("%s / In the open cabinet: %s (step %d of %d). E at the cabinet if the box is shut."),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps),QuickPressed+1,QuickSteps);
  return S47ArrayWork::QuickWorkLine(ServiceTarget,S47ArrayWork::HandStep(QuickPart,FMath::Max(0,QuickPressed-1),QuickSteps),QuickTotal>0?QuickDone/QuickTotal:0.);
 }
 if(Service<=4)return S47ArrayWork::QuickFaultLine(ServiceTarget,ServiceKind,bSabotaged&&S47ArrayWork::Sabotage(),Title,PartsOwned(Part),S47PartsAtHand::On()?PartsHave(Part):FString(),S47PartsAtHand::On()?PartsSource(Part,FString()):FString()); // PARTS-AT-HAND-20261124: the part's clause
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
  if(DishWaits())return FString::Printf(TEXT("%s / carry on: %s (step %d of %d)"),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps),QuickPressed+1,QuickSteps);
  return FString::Printf(TEXT("%s / %s, %d%%"),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,FMath::Max(0,QuickPressed-1),QuickSteps),FMath::Clamp(FMath::FloorToInt32(100*(QuickTotal>0?QuickDone/QuickTotal:0.)),0,99));
 }
 if(S47PartsAtHand::On()&&PartsAtHand(Part)<=0)return FString::Printf(TEXT("%s / %s / needs a %s, %s"),*ServiceTarget,*Status,*Title,*PartsHave(Part,true)); // PARTS-AT-HAND-20261124
 return PartsAtHand(Part)>0?FString::Printf(TEXT("%s / %s / fit the %s"),*ServiceTarget,*Status,*Title):FString::Printf(TEXT("%s / %s / needs a %s, none in your pouch"),*ServiceTarget,*Status,*Title);
}
FString FS47FreeformWorld::BranchWorkLine(const FS47ArrayWear::FBranch& B) const
{
 using S47ArrayWork::EStep;
 if(Wear.Job!=B.Id)return FString();
 const int32 Need=Wear.NeedUnits(B.Id);
 const FString Part=BranchPart(B);
 const int32 All=HandSteps*FMath::Max(1,HandRunTimes().Num());
 if(HandTotal>0&&(BranchWaits()||HandPressed==0))return FString::Printf(TEXT("in the box: %s (step %d of %d)"),*S47ArrayWork::HandStep(Part,HandPressed%FMath::Max(1,HandSteps),HandSteps),HandPressed+1,All);
 switch(EStep(Wear.Step))
 {
 case EStep::Opening:return TEXT("opening the box");
 case EStep::Open:
 {
  if(Wear.Swapped>=Need)return TEXT("closing the box");
  if(PartsAtHand(Part)<=0)return S47PartsAtHand::On()?FString::Printf(TEXT("box open: it needs a %s, %s"),*SupplyTitle(Part),*PartsHave(Part,true)):FString::Printf(TEXT("box open: it needs a %s, none in your pouch"),*SupplyTitle(Part)); // PARTS-AT-HAND-20261124
  return HandTotal>0?FString(TEXT("box open")):FString::Printf(TEXT("box open: E to fit the %s"),*SupplyTitle(Part));
 }
 case EStep::Swapping:
 {
  if(HandTotal>0)return FString::Printf(TEXT("%s, step %d of %d, %d%%"),*S47ArrayWork::HandStep(Part,FMath::Max(0,HandPressed-1)%FMath::Max(1,HandSteps),HandSteps),HandPressed,All,FMath::Clamp(FMath::FloorToInt32(100*HandDone/HandTotal),0,99));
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
 QuickSaid=Line;if(M&&M->UI&&!MiniRunsClock())M->UI->Toast(ServiceWords(Line),4); // (with the box up, the box says it)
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

// ---- a single dish: E at its cabinet opens the box on its short job ----
bool FS47FreeformWorld::QuickServiceUse()
{
 if(!S47ArrayWork::QuickRepair()||!Ready()||!HasArrayFault()||Service>4)return false;
 const FString Part=ServicePart(),Title=SupplyTitle(Part);
 const FVector At=InteractionPoint(TEXT("ff:service"));
 if(bQuickWork){QuickSaid.Empty();if(!OpenQuickMini(nullptr))QuickSay(QuickTaskLine());return true;} // the job in hand: the box again, where it stood
 const bool bSab=bSabotaged&&S47ArrayWork::Sabotage();
 const FString Trace=bSab?S47ArrayWork::TraceWords(SabTrace)+TEXT(" "):FString();
 const FString Inside=ServiceKind==S47ArrayWork::EFault::None?FString(TEXT("The command relay has failed. It needs a drive relay.")):S47ArrayWork::Inside(ServiceKind,bSab);
 if(Service<4){Service=4;if(M->Audio){FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=.7f;M->Audio->Sfx(TEXT("doorMetal"),O);}} // LOCAL and the hatch open, as before
 if(PartsAtHand(Part)<=0) // PARTS-AT-HAND-20261124: the pouch, the parcel carried, the truck close by
 {
  Change(S47PartsAtHand::On()?FString::Printf(TEXT("%s: hatch open. %s%s None at hand (%s). %s"),*ServiceTarget,*Trace,*Inside,*PartsHave(Part,true),*PartsSource(Part,FString(),true))
   :FString::Printf(TEXT("%s: hatch open. %s%s Your pouch has none: Caliche sells them; unpack the parcel at GARAGE RECEIVING and come back."),*ServiceTarget,*Trace,*Inside));
  return true;
 }
 const FString Pulled=PullParts(Part,1);
 bQuickWork=true;bQuickAway=false;QuickPart=Part;bQuickTwist=bSab&&ServiceKind==S47ArrayWork::EFault::NoPower&&!bMiniSpliced;
 QuickTotal=S47ArrayWork::QuickSeconds(Part,bQuickTwist);QuickDone=0;ToolBeat=0;QuickSaid.Empty();
 QuickSteps=S47ArrayWork::RepairSteps();QuickPressed=0;
 UE_LOG(LogTemp,Display,TEXT("S47: quick repair: %s, %s in, %.0f s, %d steps%s"),*ServiceTarget,*Part,QuickTotal,QuickSteps,bQuickTwist?TEXT(" (the cut feed first)"):TEXT(""));
 Change(FString::Printf(TEXT("%s: hatch open. %s%s %s%sStay at the cabinet."),*ServiceTarget,*Trace,*Inside,Pulled.IsEmpty()?TEXT(""):*(Pulled+TEXT(" ")),bQuickTwist?TEXT("The cut feed is twisted back first. "):TEXT("")));
 OpenQuickMini(nullptr);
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
 SyncQuickMini();
 if(bQuickWork)
 {
  const FVector At=InteractionPoint(TEXT("ff:service"));
  if(!Near(At,S47ArrayWork::QuickReach)){bQuickAway=true;QuickSay(FString::Printf(TEXT("%s: the %s is half in. Go back to its cabinet to finish."),*ServiceTarget,*SupplyTitle(QuickPart)));return;}
  if(bQuickAway){bQuickAway=false;QuickSaid.Empty();}
  if(QuickPressed==0||DishWaits()){if(!Mini.IsValid())QuickSay(FString::Printf(TEXT("%s: E at the cabinet to carry on: %s (step %d of %d)."),*ServiceTarget,*S47ArrayWork::HandStep(QuickPart,QuickPressed,QuickSteps),QuickPressed+1,QuickSteps));return;} // the hands wait for the next step
  QuickDone=FMath::Min(QuickDone+D,S47ArrayWork::HandGate(QuickTotal,QuickSteps,QuickPressed));
  ToolKnock(D,At,bQuickTwist&&QuickDone<S47ArrayWork::QuickHatchSeconds+S47ArrayWork::QuickTwistSeconds?FString(TEXT("splice_kit")):QuickPart);
  if(bQuickTwist&&QuickDone>=S47ArrayWork::QuickHatchSeconds+S47ArrayWork::QuickTwistSeconds)bMiniSpliced=true;
  if(QuickDone<QuickTotal-1e-6)return;
  bQuickWork=false;CloseQuickMini(); // the last step's time has run: the box closes by itself
  const FString Part=QuickPart,Title=SupplyTitle(Part);
  PullParts(Part,1); // PARTS-AT-HAND-20261124: (normally out of the parcel as the job began)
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

// ---- a branch: E at its junction opens the box on one short job for the parts in the pouch ----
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
  // in hand: the box again where it stood; a box that waits for parts (or, from an older save, for the peaking) goes on from here
  StepSaid.Empty();
  if(Wear.Step==int32(EStep::Peaking)){FinishBranch(Id);return true;}
  if(HandTotal>0&&HandDone<HandTotal-1e-6&&OpenQuickMini(&B))return true;
  if(Wear.Step==int32(EStep::Open)&&Wear.Swapped<Wear.NeedUnits(Id)&&Near(CabinetPoint(B.Junction),S47ArrayWork::StepReach)&&HandBegin(B)){OpenQuickMini(&B);return true;} // the parts brought: a second job
  if(Wear.Step==int32(EStep::Open)){QuickBranchNext(B,true);return true;}
  if(M->UI)M->UI->Toast(FString::Printf(TEXT("%s: %s."),B.Title,*BranchWorkLine(B)),4);
  return true;
 }
 // shut: it opens and the work starts only with the first part in the pouch
 const FString First=AqUnitItem(B,0);const FString Missing=BranchNeeds(B,true); // PARTS-AT-HAND-20261124: what is at hand at this box
 if(PartsAtHand(First)<=0)
 {
  const bool bSplice=First==TEXT("splice_kit");
  Change(FString::Printf(TEXT("%s: %d antennas out, %s. It takes %s. %s"),B.Title,B.Dishes.Num(),*S47ArrayWork::StatusWord(S47ArrayWork::BranchFault(Id),false),*Missing,
   bSplice?TEXT("Make up the splice at CALIBRATION / REPAIR from two good antenna leads and foil."):*PartsSource(First,TEXT("Caliche sells them; unpack the parcel at GARAGE RECEIVING."),true)));
  return true;
 }
 if(First==TEXT("fuse")&&BranchStrandsFeeder(B,M->Freeform->PowerFault())){Change(FString(B.Title)+TEXT(": SERVICE BAY FEEDER needs your control fuse first. Restore mains, then repair this branch; the parts stay in your pouch."));return true;}
 if(BranchStep(Id,0)&&HandBegin(B))OpenQuickMini(&B); // the box opens on its first step; StepBranchJob carries the time on from there
 return true;
}
void FS47FreeformWorld::QuickBranchNext(const FS47ArrayWear::FBranch& B,bool bHere)
{
 using S47ArrayWork::EStep;
 if(Wear.Job!=B.Id){HandTotal=0;HandUnits.Reset();CloseQuickMini();return;}
 SyncQuickMini();
 if(!bHere||Wear.Step!=int32(EStep::Open)||!Near(CabinetPoint(B.Junction),S47ArrayWork::StepReach))return; // the box waits for the hands
 const FString Id(B.Id);const int32 Need=Wear.NeedUnits(Id);
 const auto Say=[this](const FString& Line){if(Line!=StepSaid){StepSaid=Line;if(M->UI&&!MiniRunsClock())M->UI->Toast(Line,4);}};
 if(Wear.Swapped<Need)
 {
  const FString Part=AqUnitItem(B,Wear.Swapped);
  if(HandTotal>0&&(BranchWaits()||HandPressed==0)){if(!Mini.IsValid())Say(FString::Printf(TEXT("%s: E at the box to carry on: %s."),B.Title,*S47ArrayWork::HandStep(BranchPart(B),HandPressed%FMath::Max(1,HandSteps),HandSteps)));return;}
  if(HandTotal>0&&HandDone>=HandTotal-1e-6){HandTotal=0;HandUnits.Reset();CloseQuickMini();} // what the pouch had is in; the rest waits for its parts
  if(PartsAtHand(Part)<=0){HandTotal=0;HandUnits.Reset();CloseQuickMini();Say(S47PartsAtHand::On()?FString::Printf(TEXT("%s: the box stays open; it needs a %s (%s). %s"),B.Title,*SupplyTitle(Part),*PartsHave(Part,true),*PartsSource(Part,FString(),true)) // PARTS-AT-HAND-20261124
   :FString::Printf(TEXT("%s: the box stays open; it needs a %s and your pouch has none. Caliche sells them; unpack the parcel at GARAGE RECEIVING."),B.Title,*SupplyTitle(Part)));return;}
  if(HandTotal<=0){Say(FString::Printf(TEXT("%s: the box is open. E to fit the %s."),B.Title,*SupplyTitle(Part)));return;}
  if(Part==TEXT("fuse")&&BranchStrandsFeeder(B,M->Freeform->PowerFault())){Say(FString(B.Title)+TEXT(": SERVICE BAY FEEDER needs your control fuse first. Restore mains, then go on here; the parts stay in your pouch."));return;}
  Wear.Step=int32(EStep::Swapping);Wear.JobSeconds=0;
  return;
 }
 HandTotal=0;HandUnits.Reset();CloseQuickMini(); // every part in: the box closes by itself, the movement test runs
 BranchStep(Id,2);
}

// ---- ARRAY-SOUND: the pedestals, the turning dishes, the mesh ----
TSharedPtr<FS47AudioNode> FS47FreeformWorld::WallChain(const FVector& At,double Ref,double Roll,double Far,double Interior,TSharedPtr<FS47PannerNode>* OutPan,TSharedPtr<FS47GainNode>* OutWall,TSharedPtr<FS47BiquadFilterNode>* OutLp)
{
 // ARRAY-SOUND2: a sound of the field that comes through the walls (as the generator does, GenPlace): its low-pass and its gain by how far
 // indoors the listener is (S47ArrayWork::WallCut, WallGain), then its panner, on the effects bus (not the outdoor bus, which is shut indoors)
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||!A->SfxBus.IsValid())return nullptr;
 FS47AudioContext::FBatch B(*A->Ctx);
 auto Pan=A->Ctx->CreatePanner();
 Pan->PanningModel=TEXT("equalpower");Pan->DistanceModel=ES47DistanceModel::Inverse;Pan->RefDistance=Ref;Pan->RolloffFactor=Roll;Pan->MaxDistance=Far;
 Pan->SetPosition(At.X,At.Y,At.Z);Pan->Connect(A->SfxBus);
 auto Wall=A->Ctx->CreateGain();Wall->Gain.SetValue(S47ArrayWork::WallGain(Interior));
 auto Lp=A->Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(S47ArrayWork::WallCut(Interior));
 Lp->Connect(Wall);Wall->Connect(Pan);
 if(OutPan)*OutPan=Pan;if(OutWall)*OutWall=Wall;if(OutLp)*OutLp=Lp;
 if(!OutPan){TSharedPtr<FS47PannerNode> P=Pan;A->Ctx->SetTimeout(9.,[P]{P->Disconnect();});} // a one-shot's chain goes when it has played
 return Lp;
}
bool FS47FreeformWorld::ArrayVoiceTo(FArrayVoice& V,const FString& Key,const FString& Name,int32 Dish,const FVector& At,double Level,double Dt,double Ref,double Roll,double Far,bool bWalls,double Delay,double RateMul)
{
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||Name.IsEmpty())return false;
 if(V.Src.IsValid()){bool bEnded=false;{FS47AudioContext::FBatch B(*A->Ctx);bEnded=V.Src->Ended();}if(bEnded)V=FArrayVoice();} // stopped by someone else: made again
 const double Inside=bWalls?S47IndoorAudio::Current():0.;
 if(!V.Src.IsValid())
 {
  if(Dish<0||Level<=0)return false;
  TSharedPtr<FS47PannerNode> Pan;TSharedPtr<FS47GainNode> Wall;TSharedPtr<FS47BiquadFilterNode> Lp;TSharedPtr<FS47AudioNode> Dest;
  if(bWalls)Dest=WallChain(At,Ref,Roll,Far,Inside,&Pan,&Wall,&Lp);
  else
  {
   FS47AudioContext::FBatch B(*A->Ctx);
   Pan=A->Ctx->CreatePanner();
   Pan->PanningModel=TEXT("equalpower");Pan->DistanceModel=ES47DistanceModel::Inverse;Pan->RefDistance=Ref;Pan->RolloffFactor=Roll;Pan->MaxDistance=Far;
   Pan->SetPosition(At.X,At.Y,At.Z);Pan->Connect(A->OutdoorBus.IsValid()?A->OutdoorBus:A->SfxBus); // muffled from indoors, as other outdoor sounds
   Dest=Pan;
  }
  if(!Dest.IsValid())return false;
  FS47Sound O;O.Gain=0;O.bLoop=true;O.DestNode=Dest;O.Rate=float(RateMul)*(.97f+.006f*float((Dish*37)%10));O.From=FMath::FRandRange(0.f,6.f);
  const FS47Play P=A->LoopSfx(Key,Name,O);
  if(!P.IsValid())
  {
   // ARRAY-SOUND4: said once: a voice that cannot be made (no recording of that name loaded) is silent
   if(!(ArrayMissingSaid&1)){ArrayMissingSaid|=1;UE_LOG(LogTemp,Warning,TEXT("S47: array sound: voice %s could not start: sound id %s is not loaded (Content/Audio/Raw/index.json, or Audio/Raw/night for a night: name); it stays silent"),*Key,*Name);}
   FS47AudioContext::FBatch B(*A->Ctx);Pan->Disconnect();return false;
  }
  V.Pan=Pan;V.Wall=Wall;V.Lp=Lp;V.Gain=P.Gain;V.Src=P.Src;V.Dish=Dish;V.Level=0;V.Quiet=1;V.Interior=Inside;
 }
 double To=Level;
 if(Dish!=V.Dish)
 {
  // another dish: down to nothing where it is, then moved there and up again (no jump in the air), at its own rate
  To=0;
  if(V.Quiet>.35&&Dish>=0){FS47AudioContext::FBatch B(*A->Ctx);V.Pan->SetPosition(At.X,At.Y,At.Z);V.Src->PlaybackRate.SetValue(RateMul*(.97+.006*double((Dish*37)%10)));V.Dish=Dish;To=Level;}
 }
 if(FMath::Abs(To-V.Level)>.004||(To<=0&&V.Level>0))
 {
  // (a voice coming up from nothing waits its dish's turn: the drives start one after another, out from the control building)
  FS47AudioContext::FBatch B(*A->Ctx);V.Gain->Gain.SetTargetAtTime(To,A->Ctx->CurrentTime()+(V.Level<=0&&To>0?FMath::Max(0.,Delay):0.),.12);V.Level=FMath::Max(0.,To);
 }
 if(bWalls&&V.Wall.IsValid()&&V.Lp.IsValid()&&FMath::Abs(Inside-V.Interior)>.01)
 {
  FS47AudioContext::FBatch B(*A->Ctx);const double T=A->Ctx->CurrentTime();
  V.Wall->Gain.SetTargetAtTime(S47ArrayWork::WallGain(Inside),T,.15);V.Lp->Frequency.SetTargetAtTime(S47ArrayWork::WallCut(Inside),T,.15);V.Interior=Inside;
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
 for(int32 K=0;K<12;++K)StopVoice(SlewVoice[K],AqSlewKeys[K]);
 StopVoice(WindVoice,TEXT("arrayMeshWind"));
 StopVoice(WhineVoice,TEXT("arrayWhine"));
 ArrayCues.Reset();
}
void FS47FreeformWorld::ArrayBackSound(const TArray<FString>& Dishes)
{
 // ARRAY-SOUND2: a dish or a branch back in service: its drive's contactor and the relay's clack, at the nearest SoundDishes of them
 if(!M||!M->Web||!M->Player||!S47ArrayWork::Sound()||Dishes.IsEmpty())return;
 TArray<double> Dist;Dist.Init(-1.,M->Web->DishCount());
 for(int32 I=0;I<M->Web->DishCount();++I)if(Dishes.Contains(M->Web->DishId(I)))Dist[I]=FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));
 const TArray<int32> Heard=S47ArrayWork::SlewPick(Dist,S47ArrayWork::SoundDishes(),AqSlewReach);
 for(int32 K=0;K<Heard.Num();++K){FArrayCue Q;Q.At=ArraySoundT+.15*K;Q.Dish=Heard[K];Q.Kind=2;ArrayCues.Add(Q);}
}
void FS47FreeformWorld::StepArraySound(double Dt)
{
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 const bool bOn=S47ArrayWork::Sound()&&bActive&&A&&A->Ctx.IsValid()&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==TEXT("saro")&&M->Player&&M->Freeform;
 if(!bOn){StopArrayVoices(.4f);DishWasMoving.Reset();RunMoved.Reset();MovingWas=0;RunFor=0;bRunSaid=false;DishEnv.Reset();ArrayEnv=S47ArrayWork::FTurnEnvelope();return;}
 ArraySoundT+=Dt;
 // ARRAY-SOUND4: said once a session at SARO: what the array has to sound with (a missing id is a warning: that sound is silent)
 if(!bArraySoundSaid)
 {
  bArraySoundSaid=true;
  for(const TCHAR* Id:{TEXT("obsArraySlew"),TEXT("obsArrayDrive"),TEXT("thudSoft"),TEXT("doorMetal")})
   if(!A->Buf.Contains(FString(Id)))UE_LOG(LogTemp,Warning,TEXT("S47: array sound: sound id %s is not loaded (Content/Audio/Raw/index.json and its file under sfx/); what it plays stays silent"),Id);
  UE_LOG(LogTemp,Display,TEXT("S47: array sound: on at SARO: %d dishes, the %d nearest turning heard within %.0f m, slew gain %.2f from %.0f m, level %.2f, indoor gain %.2f; made clips: hum %s, whine %s, thunk %s"),
   M->Web->DishCount(),S47ArrayWork::SoundDishes(),AqSlewReach,AqSlewGain,AqSlewRef,S47ArrayWork::SoundLevel(),S47ArrayWork::SoundIndoorGain(),
   FS47Ambience::NightClip(TEXT("arrayhum")).IsValid()?TEXT("yes"):TEXT("no (hum0)"),FS47Ambience::NightClip(TEXT("arraywhine")).IsValid()?TEXT("yes"):TEXT("no (the slew pitched up)"),FS47Ambience::NightClip(TEXT("arraythunk")).IsValid()?TEXT("yes"):TEXT("no (layered from doorMetal and thudSoft)"));
 }
 const FVector Ear=S47Three::ToThree(M->Player->EyeUE());
 const double Lv=S47ArrayWork::SoundLevel();
 const int32 N=M->Web->DishCount();
 if(PedestalAt.Num()!=N){PedestalAt.Init(FVector::ZeroVector,N);HumWas.Init(0.,N);}
 const FVector2D Me(M->Player->Pos.X,M->Player->Pos.Z);
 const bool bPower=TestPower();
 const double Inside=S47IndoorAudio::Current();
 struct FNear{int32 I=0;double D=0,L=0;};
 TArray<FNear> Hums;TArray<double> Turning;Turning.Init(-1.,N);
 // ARRAY-SOUND3: a burnt relay's own made chatter (arraychatter), at the nearest SKEWED pedestal within 12 m; without it the old tick
 const bool bChatter=FS47Ambience::NightClip(TEXT("arraychatter")).IsValid();int32 Chattering=-1;double ChatterD=1e9;
 const auto Where=[this](int32 I){if(PedestalAt[I].IsNearlyZero())PedestalAt[I]=CabinetPoint(M->Web->DishId(I));return PedestalAt[I].IsNearlyZero()?FVector(M->Web->DishX(I),.2,M->Web->DishZ(I)):PedestalAt[I];};
 // the control building, where POINT ARRAY is pressed: the drives start one after another out from it
 const FVector Control=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));
 const auto Delay=[&](int32 I){return Control.IsNearlyZero()?0.:S47ArrayWork::StartDelay(FVector2D::Distance(FVector2D(Control.X,Control.Z),FVector2D(M->Web->DishX(I),M->Web->DishZ(I))));};
 // TURN-ENVELOPE-20261124: each dish's sound envelope, stepped by whether it turns (its drive's start delay in it): a dish is heard
 // while its envelope lives, however short its turn; DishEv says which began (1) and which reached their end (2) this frame
 if(DishEnv.Num()!=N)DishEnv.Init(S47ArrayWork::FTurnEnvelope(),N);
 TArray<int32> DishEv;DishEv.Init(0,N);
 for(int32 I=0;I<N;++I)
 {
  const FString Id=M->Web->DishId(I);const FVector P=Where(I);
  const double D=FVector2D::Distance(Me,FVector2D(P.X,P.Z));
  const S47ArrayWork::EFault K=DishFault(Id);
  // the pedestal's hum, with the station's power (mains or the generator): working full, NO POWER none, NO DRIVE weak, SKEWED stuttering
  const double L=bPower?S47ArrayWork::PedestalHum(K,D,ArraySoundT,GetTypeHash(Id)):0.;
  if(K==S47ArrayWork::EFault::Skewed&&L>.5&&HumWas[I]<.1&&D<8&&!bChatter)
  {FS47Sound O;O.At=P+FVector(0,.6,0);O.Gain=.05f;O.Rate=FMath::FRandRange(1.4f,1.8f);O.Dest=TEXT("outdoor");A->Sfx(TEXT("click"),O);} // the burnt relay's tick as it cuts back in (without the chatter)
  if(K==S47ArrayWork::EFault::Skewed&&bPower&&D<12&&D<ChatterD){Chattering=I;ChatterD=D;}
  HumWas[I]=L;
  if(L>0)Hums.Add({I,D,L});
  DishEv[I]=DishEnv[I].Step(M->Web->DishMoving(I),Dt,Delay(I));
  if(DishEnv[I].bLive)Turning[I]=FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));
 }
 // the three nearest pedestals that make a sound are heard (three voices moved from dish to dish as one walks)
 {
  Hums.Sort([](const FNear& X,const FNear& Y){return X.D<Y.D;});
  TArray<int32> Want;for(int32 K=0;K<Hums.Num()&&K<3;++K)Want.Add(Hums[K].I);
  int32 Take[3]={-1,-1,-1};
  for(int32 V=0;V<3;++V)if(Want.Contains(HumVoice[V].Dish)){Take[V]=HumVoice[V].Dish;Want.Remove(HumVoice[V].Dish);}
  for(int32 V=0;V<3;++V)if(Take[V]<0&&Want.Num()){Take[V]=Want[0];Want.RemoveAt(0);}
  // the transformer hum the station's cabinets have (night/hum0, CC0); looked up only when a voice is to be made
  // ARRAY-SOUND3: the pedestal's own made hum (arrayhum), else the transformer's as before
  const bool bAllMade=HumVoice[0].Src.IsValid()&&HumVoice[1].Src.IsValid()&&HumVoice[2].Src.IsValid();
  FString Name=bAllMade?FString(TEXT("night:arrayhum")):A->Recorded(TEXT("arrayhum"),FString());
  if(Name.IsEmpty()){Name=bAllMade?FString(TEXT("night:hum")):A->Recorded(TEXT("hum"),FString());if(!(ArrayFallbackSaid&1)){ArrayFallbackSaid|=1;UE_LOG(LogTemp,Display,TEXT("S47: array sound: no arrayhum in Audio/Raw/night (Scripts/make-array-sounds.py --stage); the pedestals hum with the transformer's hum0"));}}
  for(int32 V=0;V<3;++V)
  {
   const int32 I=Take[V];double L=0;for(const FNear& H:Hums)if(H.I==I)L=H.L;
   ArrayVoiceTo(HumVoice[V],AqHumKeys[V],Name,I,I>=0?Where(I)+FVector(0,.8,0):FVector::ZeroVector,AqHumGain*L,Dt,2.,1.2,30.);
  }
 }
 // ARRAY-SOUND2: the dishes that turn, heard where they stand: the recorded slew at the SoundDishes nearest (obsArraySlew), each by
 // its rank (SlewWeight) and at its own rate, through the walls indoors; the contactor and the drive's start as each of them starts,
 // the contactor as it stops. Under them the made motor bed of FS47FreeformSession::StepEquipmentFeedback (halved indoors).
 {
  const int32 Count=S47ArrayWork::SoundDishes();
  const TArray<int32> Heard=S47ArrayWork::SlewPick(Turning,Count,AqSlewReach);
  int32 Take[12];for(int32 V=0;V<12;++V)Take[V]=-1;
  TArray<int32> Want=Heard;
  for(int32 V=0;V<Count;++V)if(Want.Contains(SlewVoice[V].Dish)){Take[V]=SlewVoice[V].Dish;Want.Remove(SlewVoice[V].Dish);}
  for(int32 V=0;V<Count;++V)if(Take[V]<0&&Want.Num()){Take[V]=Want[0];Want.RemoveAt(0);}
  for(int32 V=0;V<12;++V)
  {
   const int32 I=V<Count?Take[V]:-1;const int32 Rank=I>=0?Heard.IndexOfByKey(I):-1;
   if(I<0&&!SlewVoice[V].Src.IsValid())continue;
   const FVector Top=I>=0?FVector(M->Web->DishX(I),3.,M->Web->DishZ(I)):FVector::ZeroVector;
   const double Weight=I>=0?S47ArrayWork::SlewWeight(Rank,Count):0.;
   // (ARRAY-SOUND4: indoors never under AqIndoorSlew of its rank, whatever the distance)
   // (TURN-ENVELOPE: at its envelope's gain, which has the drive's start delay in it)
   ArrayVoiceTo(SlewVoice[V],AqSlewKeys[V],TEXT("obsArraySlew"),I,Top,I>=0?DishEnv[I].Gain()*AqLift(Lv*AqSlewGain*Weight,FVector::Dist(Ear,Top),AqSlewRef,Inside,Lv*AqIndoorSlew*Weight):0.,Dt,AqSlewRef,1.,AqSlewFar,true,0.);
  }
  // ARRAY-SOUND4: the drive's whine on top, at the nearest dish that turns: the made clip (night/arraywhine), else the slew pitched up
  {
   const int32 Near=Heard.Num()?Heard[0]:-1;
   if(Near>=0||WhineVoice.Src.IsValid())
   {
    const bool bMade=FS47Ambience::NightClip(TEXT("arraywhine")).IsValid();
    const FString Whine=!bMade?FString(TEXT("obsArraySlew")):WhineVoice.Src.IsValid()?FString(TEXT("night:arraywhine")):A->Recorded(TEXT("arraywhine"),FString());
    ArrayVoiceTo(WhineVoice,TEXT("arrayWhine"),Whine,Near,Near>=0?FVector(M->Web->DishX(Near),3.,M->Web->DishZ(Near)):FVector::ZeroVector,Near>=0?DishEnv[Near].Gain()*Lv*AqWhineGain:0.,Dt,AqSlewRef,1.,AqSlewFar,true,0.,bMade?1.:AqWhineRate);
   }
  }
  {
   // TURN-ENVELOPE-20261124: the contactor and the drive as a dish's envelope begins (not again for a step merged into it), the
   // contactor as its spin-down begins (a short step's after its hold, a long turn's as it stops)
   TArray<double> Started,Stopped;Started.Init(-1.,N);Stopped.Init(-1.,N);
   for(int32 I=0;I<N;++I)if(DishEv[I]==1||DishEv[I]==2){const double D=FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));(DishEv[I]==1?Started:Stopped)[I]=D;}
   for(const int32 I:S47ArrayWork::SlewPick(Started,Count,AqClunkReach)){FArrayCue Q;Q.At=ArraySoundT+Delay(I);Q.Dish=I;Q.Kind=0;ArrayCues.Add(Q);}
   for(const int32 I:S47ArrayWork::SlewPick(Stopped,Count,AqClunkReach)){FArrayCue Q;Q.At=ArraySoundT;Q.Dish=I;Q.Kind=1;ArrayCues.Add(Q);}
  }
  // ARRAY-SOUND4: the array as a whole. As the first dish starts: a line in the log (at most one every AqLogGap seconds). As the last
  // one reaches its target after a turn of AqRunLeast seconds or more: the brakes' THUNK at the three nearest that turned, and a line.
  {
   int32 Moving=0;for(int32 I=0;I<N;++I)Moving+=M->Web->DishMoving(I)?1:0;
   if(RunMoved.Num()!=N)RunMoved.Init(0,N);
   // TURN-ENVELOPE-20261124: the array's turn as one envelope: START as it begins, the end sound and STOP as its spin-down begins
   // (steps within EnvMerge of each other are one turn); RunFor the seconds it actually turned
   const int32 Ev=ArrayEnv.Step(Moving>0,Dt);
   const bool bStart=Ev==1,bStop=Ev==2;
   if(bStart){RunFor=0;bRunSaid=false;for(uint8& Was:RunMoved)Was=0;}
   for(int32 I=0;I<N;++I)if(M->Web->DishMoving(I))RunMoved[I]=1;
   if(Moving>0)RunFor+=Dt;
   ArrayLogIn=FMath::Max(0.,ArrayLogIn-Dt);
   const TCHAR* Wall=Inside>.5?TEXT("indoors"):Inside>.02?TEXT("in a doorway"):TEXT("outdoors");
   if(bStart&&ArrayLogIn<=0)
   {
    ArrayLogIn=AqLogGap;bRunSaid=true;
    int32 Voices=0;for(int32 V=0;V<12;++V)Voices+=SlewVoice[V].Src.IsValid()&&SlewVoice[V].Dish>=0&&SlewVoice[V].Level>0?1:0;
    int32 Any=-1;double AnyD=1e9;for(int32 I=0;I<N;++I)if(Turning[I]>=0&&Turning[I]<AnyD){AnyD=Turning[I];Any=I;}
    if(Heard.Num())
    {
     const int32 Near=Heard[0];const FVector Top(M->Web->DishX(Near),3.,M->Web->DishZ(Near));const double Away=FVector::Dist(Ear,Top);
     const double Gain=AqLift(Lv*AqSlewGain*S47ArrayWork::SlewWeight(0,Count),Away,AqSlewRef,Inside,Lv*AqIndoorSlew*S47ArrayWork::SlewWeight(0,Count));
     UE_LOG(LogTemp,Display,TEXT("S47: array sound: START: %d dishes turning, %d heard, %d slew voices coming up over %.1f s%s, envelope at least %.1f s; nearest %s at %.1f m: gain %.2f, heard %.3f, whine %.2f; %s (interior %.2f, wall gain %.2f, low-pass %.0f Hz); power %s; level %.2f"),
      Moving,Heard.Num(),FMath::Max(Voices,FMath::Min(Heard.Num(),Count)),S47ArrayWork::EnvSpinUp,TEXT(" and the whine"),S47ArrayWork::EnvelopeSeconds(0),*M->Web->DishId(Near),Away,Gain,Gain*AqFall(Away,AqSlewRef)*S47ArrayWork::WallGain(Inside),Lv*AqWhineGain*AqFall(Away,AqSlewRef),
      Wall,Inside,S47ArrayWork::WallGain(Inside),S47ArrayWork::WallCut(Inside),bPower?TEXT("on"):TEXT("off"),Lv);
    }
    else UE_LOG(LogTemp,Display,TEXT("S47: array sound: START: %d dishes turning, none heard: the nearest, %s, is %.0f m off (reach %.0f m, s47.array.SoundDishes %d); %s (interior %.2f); level %.2f"),
     Moving,Any>=0?*M->Web->DishId(Any):TEXT("-"),Any>=0?AnyD:0.,AqSlewReach,Count,Wall,Inside,Lv);
   }
   if(bStop)
   {
    TArray<double> Ran;Ran.Init(-1.,N);int32 Settled=0;
    for(int32 I=0;I<N;++I)if(RunMoved[I]){++Settled;Ran[I]=FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));}
    // TURN-ENVELOPE-20261124: the end of every turn is heard: a turn of AqRunLeast (1.2 s) or more the brakes' THUNK at the three
    // nearest as before, a short step the contactor's light clack and a small brake clunk at the nearest (Kind 6)
    const S47ArrayWork::EEndSound End=S47ArrayWork::EndSoundFor(RunFor,Lv);
    const bool bThunk=End==S47ArrayWork::EEndSound::Thunk&&RunFor>=AqRunLeast;
    const TArray<int32> At=End==S47ArrayWork::EEndSound::None?TArray<int32>():S47ArrayWork::SlewPick(Ran,FMath::Min(bThunk?3:1,Count),AqThunkReach);
    for(int32 K=0;K<At.Num();++K){FArrayCue Q;Q.At=ArraySoundT+.05+.11*K;Q.Dish=At[K];Q.Kind=uint8(bThunk?3+K:6);ArrayCues.Add(Q);}
    if(bRunSaid||At.Num())
    {
     if(At.Num())
     {
      const FVector Low=Where(At[0])+FVector(0,.8,0);const double Away=FVector::Dist(Ear,Low);
      const double Gain=bThunk?AqLift(Lv*AqThunkGain,Away,AqThunkRef,Inside,Lv*AqIndoorThunk):AqLift(Lv*AqClunkGain,Away,AqThunkRef,Inside,Lv*AqIndoorClunk);
      UE_LOG(LogTemp,Display,TEXT("S47: array sound: STOP after %.1f s (envelope %.1f s): %d dishes settled; %s at %d of them (%s), nearest %s at %.1f m: gain %.2f, heard %.3f; %s (interior %.2f, low-pass %.0f Hz)"),
       RunFor,ArrayEnv.Length(),Settled,bThunk?TEXT("THUNK"):TEXT("short-step end: contactor clack and brake clunk"),At.Num(),bThunk?(FS47Ambience::NightClip(TEXT("arraythunk")).IsValid()?TEXT("made clip"):TEXT("layered")):TEXT("clack, thudSoft"),*M->Web->DishId(At[0]),Away,Gain,Gain*AqFall(Away,AqThunkRef)*S47ArrayWork::WallGain(Inside),Wall,Inside,S47ArrayWork::WallCut(Inside));
     }
     else UE_LOG(LogTemp,Display,TEXT("S47: array sound: STOP after %.1f s (envelope %.1f s): %d dishes settled; no end sound (%s); %s (interior %.2f)"),
      RunFor,ArrayEnv.Length(),Settled,End==S47ArrayWork::EEndSound::None?TEXT("level 0"):TEXT("none within reach, or s47.array.SoundDishes 0"),Wall,Inside);
    }
   }
   MovingWas=Moving;
  }
 }
 // the cues that are due: the drive's contactor pulling in (and its start), the brake falling as it stops, a dish back in service
 for(int32 C=ArrayCues.Num()-1;C>=0;--C)
 {
  const FArrayCue Q=ArrayCues[C];if(Q.At>ArraySoundT&&Q.At-ArraySoundT<2.)continue;
  ArrayCues.RemoveAtSwap(C);
  if(Q.Dish<0||Q.Dish>=N||Q.At-ArraySoundT>=2.)continue;
  const FVector P=Where(Q.Dish)+FVector(0,.8,0);
  A->Contactor(P,float((Q.Kind==6?.45:Q.Kind>=3?.6:Q.Kind==1?.3:.4)*(1.-.25*Inside))); // (a thump: it comes through the walls as it is, a little less)
  if(Q.Kind==0){FS47Sound O;O.Gain=float(AqLift(Lv*AqDriveGain,FVector::Dist(Ear,P),AqSlewRef,Inside,Lv*AqIndoorDrive));O.Rate=FMath::FRandRange(.94f,1.06f);O.When=.08f;O.DestNode=WallChain(P,AqSlewRef,1.,AqSlewFar,Inside,nullptr,nullptr,nullptr);if(O.DestNode.IsValid())A->Sfx(TEXT("obsArrayDrive"),O);}
  if(Q.Kind==6)
  {
   // TURN-ENVELOPE-20261124: a short step's end: the contactor's light clack and a small brake clunk, low-passed indoors
   const double Away=FVector::Dist(Ear,P);
   FS47Sound Ck;Ck.Gain=float(AqLift(Lv*AqClackGain,Away,AqThunkRef,Inside,Lv*AqIndoorClack));Ck.Rate=FMath::FRandRange(.95f,1.05f);Ck.DestNode=WallChain(P,AqThunkRef,1.,AqSlewFar,Inside,nullptr,nullptr,nullptr);
   if(Ck.DestNode.IsValid()&&Ck.Gain>0)A->Sfx(S47ArrayMini::Synth(A,TEXT("clack")),Ck);
   FS47Sound Cl;Cl.Gain=float(AqLift(Lv*AqClunkGain,Away,AqThunkRef,Inside,Lv*AqIndoorClunk));Cl.Rate=FMath::FRandRange(.52f,.58f);Cl.When=.06f;Cl.DestNode=WallChain(P,AqThunkRef,1.,AqSlewFar,Inside,nullptr,nullptr,nullptr);
   if(Cl.DestNode.IsValid()&&Cl.Gain>0)A->Sfx(TEXT("thudSoft"),Cl);
  }
  else if(Q.Kind>=3)
  {
   // ARRAY-SOUND4: the brake falling in (the nearest full, the next 0.6, the third 0.4); indoors a thump through the wall
   const double Weight=Q.Kind==3?1.:Q.Kind==4?.6:.4;
   if(!AqThunk(A,WallChain(P,AqThunkRef,1.,AqSlewFar,Inside,nullptr,nullptr,nullptr),AqLift(Lv*AqThunkGain*Weight,FVector::Dist(Ear,P),AqThunkRef,Inside,Lv*AqIndoorThunk*Weight))&&!(ArrayFallbackSaid&8))
   {ArrayFallbackSaid|=8;UE_LOG(LogTemp,Display,TEXT("S47: array sound: no arraythunk in Audio/Raw/night (Scripts/make-array-sounds.py --make --stage); the brake's thunk is layered from doorMetal and thudSoft"));}
  }
  if(Q.Kind==2){FS47Sound O;O.Gain=.7f;O.When=.12f;O.DestNode=WallChain(P,4.,1.,60.,Inside,nullptr,nullptr,nullptr);if(O.DestNode.IsValid())A->Sfx(S47ArrayMini::Synth(A,TEXT("clack")),O);}
 }
 // ARRAY-SOUND3: the burnt relay chattering now and then, two seconds of it at a time
 if(bChatter&&Chattering>=0)
 {
  ChatterIn-=Dt;
  if(ChatterIn<=0)
  {
   ChatterIn=FMath::FRandRange(1.8f,4.f);
   FS47Sound O;O.At=Where(Chattering)+FVector(0,.6,0);O.Gain=.8f; /* 24 Nov: .35 measured far under the generator in the export */O.Rate=FMath::FRandRange(.94f,1.06f);O.Dest=TEXT("outdoor");A->Sfx(A->Recorded(TEXT("arraychatter"),FString()),O);
  }
 }
 else{ChatterIn=FMath::Min(ChatterIn,.6);if(Chattering>=0&&!(ArrayFallbackSaid&2)){ArrayFallbackSaid|=2;UE_LOG(LogTemp,Display,TEXT("S47: array sound: no arraychatter in Audio/Raw/night (Scripts/make-array-sounds.py --stage); a burnt relay ticks as before"));}}
 // ARRAY-SOUND3: the wind in the nearest reflector's mesh, by S47Wind's strength (nothing in calm air), and the steel creaking in it
 {
  int32 Best=-1;double Close=S47ArrayWork::MeshReach;for(int32 I=0;I<N;++I){const double D=FVector2D::Distance(Me,FVector2D(M->Web->DishX(I),M->Web->DishZ(I)));if(D<Close){Close=D;Best=I;}}
  const double K=Best>=0?S47ArrayWork::MeshWindLevel(S47Wind::Wind().Strength,Close):0.;
  const bool bMesh=FS47Ambience::NightClip(TEXT("arraywind")).IsValid();
  const FVector Top=Best>=0?FVector(M->Web->DishX(Best),6.,M->Web->DishZ(Best)):FVector::ZeroVector;
  if(bMesh)ArrayVoiceTo(WindVoice,TEXT("arrayMeshWind"),WindVoice.Src.IsValid()?FString(TEXT("night:arraywind")):A->Recorded(TEXT("arraywind"),FString()),K>0?Best:-1,Top,1.2*K,Dt,4.,1.,40.); // 24 Nov: .5 measured rms .004 in the export, under everything
  else if(Best>=0&&!(ArrayFallbackSaid&4)){ArrayFallbackSaid|=4;UE_LOG(LogTemp,Display,TEXT("S47: array sound: no arraywind in Audio/Raw/night (Scripts/make-array-sounds.py --stage); the mesh's wind stays the silent %s"),S47ArrayWork::MeshWind);}
  CreakIn-=Dt;
  if(CreakIn<=0)
  {
   CreakIn=FMath::FRandRange(4.f,11.f)/(.4+K);
   if(K>.05)
   {
    FS47Sound O;O.At=Top;O.Gain=float(.25+.35*FMath::Sqrt(K));O.Rate=FMath::FRandRange(.9f,1.08f);O.Dest=TEXT("outdoor");
    const FString Creak=A->Recorded(TEXT("arraycreak"),FString());
    A->Sfx(Creak.IsEmpty()?FString(S47ArrayWork::MeshWind):Creak,O); // (the placeholder plays nothing)
   }
  }
 }
}

// ARRAY-SOUND2-20261124 (dev, -S47ExportSounds): the turning array as Tom hears it, for the WAVs: six dishes from 20 m outdoors, the same
// from inside the control room, and one repaired dish's movement test close to. The same chain and levels as StepArraySound.
namespace S47ArrayQuickLocal
{
 TSharedPtr<FS47AudioNode> AqChain(US47Audio* Au,const FVector& At,double Ref,double Roll,double Far,double Interior)
 {
  FS47AudioContext::FBatch B(*Au->Ctx);
  auto Pan=Au->Ctx->CreatePanner();
  Pan->PanningModel=TEXT("equalpower");Pan->DistanceModel=ES47DistanceModel::Inverse;Pan->RefDistance=Ref;Pan->RolloffFactor=Roll;Pan->MaxDistance=Far;
  Pan->SetPosition(At.X,At.Y,At.Z);Pan->Connect(Au->SfxBus);
  auto Wall=Au->Ctx->CreateGain();Wall->Gain.SetValue(S47ArrayWork::WallGain(Interior));
  auto Lp=Au->Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(S47ArrayWork::WallCut(Interior));
  Lp->Connect(Wall);Wall->Connect(Pan);
  return Lp;
 }
 // a dish turning from Start for Len seconds: its contactor and drive start, the slew at its rank's level, the contactor as it stops
 void AqTurn(US47Audio* Au,const FVector& At,int32 Rank,int32 Count,int32 Dish,double Start,double Len,double Interior)
 {
  // (the listener at the origin, its ear at the ground: the distance is At's length)
  const double Lv=S47ArrayWork::SoundLevel(),Away=At.Size(),Weight=S47ArrayWork::SlewWeight(Rank,Count);
  FS47Sound D;D.Gain=float(AqLift(Lv*AqDriveGain,Away,AqSlewRef,Interior,Lv*AqIndoorDrive));D.Rate=1.f;D.When=float(Start+.08);D.DestNode=AqChain(Au,At,AqSlewRef,1.,AqSlewFar,Interior);Au->Sfx(TEXT("obsArrayDrive"),D);
  FS47Sound O;O.Gain=0;O.bLoop=true;O.Rate=.97f+.006f*float((Dish*37)%10);O.From=float(Dish%5);O.DestNode=AqChain(Au,At,AqSlewRef,1.,AqSlewFar,Interior);
  const FS47Play P=Au->Sfx(TEXT("obsArraySlew"),O);
  if(P.IsValid())
  {
   FS47AudioContext::FBatch B(*Au->Ctx);const double T=Au->Ctx->CurrentTime();const double G=AqLift(Lv*AqSlewGain*Weight,Away,AqSlewRef,Interior,Lv*AqIndoorSlew*Weight);
   P.Gain->Gain.SetTargetAtTime(G,T+Start,.12);P.Gain->Gain.SetTargetAtTime(0,T+Start+Len,.12);P.Src->Stop(T+Start+Len+1.5);
  }
  // ARRAY-SOUND4: the whine on top at the nearest (rank 0), the made clip or the slew pitched up, as StepArraySound
  if(Rank==0)
  {
   const FString Made=Au->Recorded(TEXT("arraywhine"),FString());
   FS47Sound W;W.Gain=0;W.bLoop=true;W.Rate=float((Made.IsEmpty()?AqWhineRate:1.)*(.97+.006*double((Dish*37)%10)));W.DestNode=AqChain(Au,At,AqSlewRef,1.,AqSlewFar,Interior);
   const FS47Play H=Au->Sfx(Made.IsEmpty()?FString(TEXT("obsArraySlew")):Made,W);
   if(H.IsValid()){FS47AudioContext::FBatch B(*Au->Ctx);const double T=Au->Ctx->CurrentTime();H.Gain->Gain.SetTargetAtTime(Lv*AqWhineGain,T+Start,.12);H.Gain->Gain.SetTargetAtTime(0,T+Start+Len,.12);H.Src->Stop(T+Start+Len+1.5);}
  }
 }
}
void S47SoundExport::ArraySoundClips(const US47Audio& Live,TArray<FClip>& Out)
{
 // ARRAY-SOUND3: the made sounds (Scripts/make-array-sounds.py, staged to Content/Audio/Raw/night) as the game places them
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString W=Au?Au->Recorded(TEXT("arraywind"),FString()):FString();
  if(Au&&Au->Ctx.IsValid()&&!W.IsEmpty())
  {
   const FVector Top(2.,6.,-5.);
   FS47Sound O;O.Gain=.5f;O.bLoop=true;O.At=Top;O.Dest=TEXT("outdoor");const FS47Play P=Au->Sfx(W,O);
   for(const double At:{1.5,5.,8.5}){FS47Sound C;C.Gain=.6f;C.At=Top;C.Dest=TEXT("outdoor");C.When=float(At);Au->Sfx(Au->Recorded(TEXT("arraycreak"),FString()),C);}
   R.Go(12.);if(P.IsValid()){FS47AudioContext::FBatch B(*Au->Ctx);P.Src->Stop(Au->Ctx->CurrentTime());}R.Go(.3);
   Out.Add({TEXT("array_mesh_wind"),TEXT("ARRAY-SOUND3: a windy afternoon (S47Wind's strength 0.27: level 1) 5 m from a dish: the wind in its mesh, looped, and three of the steel's creaks; quieter on an ordinary night, nothing in calm air."),MoveTemp(R.Pcm)});
  }
 }
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString H=Au?Au->Recorded(TEXT("arrayhum"),FString()):FString();
  if(Au&&Au->Ctx.IsValid()&&!H.IsEmpty())
  {
   FS47Sound O;O.Gain=float(AqHumGain);O.bLoop=true;O.DestNode=AqChain(Au,FVector(1.5,.9,-1.5),2.,1.2,30.,0.);const FS47Play P=Au->Sfx(H,O);
   R.Go(10.);if(P.IsValid()){FS47AudioContext::FBatch B(*Au->Ctx);P.Src->Stop(Au->Ctx->CurrentTime());}R.Go(.3);
   Out.Add({TEXT("array_pedestal_hum"),TEXT("ARRAY-SOUND3: a working pedestal's hum 2 m from its cabinet, as the game plays it (gain 0.2): mains hum, the cooling fan's air, a faint servo whine; full within 10 m, gone at 22 m."),MoveTemp(R.Pcm)});
  }
 }
 {
  FRun R(Live);US47Audio* Au=R.Audio();
  if(Au&&Au->Ctx.IsValid()&&!Au->Recorded(TEXT("arraychatter"),FString()).IsEmpty())
  {
   for(const double At:{0.,2.6,5.4}){FS47Sound C;C.Gain=.35f;C.At=FVector(1.,.6,-2.);C.Dest=TEXT("outdoor");C.When=float(At);Au->Sfx(Au->Recorded(TEXT("arraychatter"),FString()),C);}
   R.Go(7.8);
   Out.Add({TEXT("array_relay_chatter"),TEXT("ARRAY-SOUND3: a SKEWED dish's burnt relay 2 m off: its chatter three times, as the game plays it every 1.8 to 4 s within 12 m (gain 0.35)."),MoveTemp(R.Pcm)});
  }
 }
 for(const bool bIn:{false,true})
 {
  FRun R(Live);US47Audio* Au=R.Audio();if(!Au||!Au->Ctx.IsValid())continue;
  const double Interior=bIn?1.:0.;
  // six dishes ahead and to the sides, 20 to 60 m off (the listener at the origin), started by distance from the control building
  static const double Dist[6]={20,26,33,41,50,60},Side[6]={0,-.5,.6,-.9,1.1,-.2};
  for(int32 K=0;K<6;++K)
  {
   const FVector At(Dist[K]*FMath::Sin(Side[K]),3.,-Dist[K]*FMath::Cos(Side[K]));
   const double Start=S47ArrayWork::StartDelay(Dist[K]),Len=7.;
   AqTurn(Au,At,K,6,K*5+3,Start,Len,Interior);
  }
  if(bIn)Au->StartMotors(TEXT("export"),FS47FreeformSession::MotorHeard(20,27)*.5); // the made bed under them, halved indoors as in the game
  R.Go(.0);
  for(int32 K=0;K<6;++K){const FVector At(Dist[K]*FMath::Sin(Side[K]),3.8,-Dist[K]*FMath::Cos(Side[K]));Au->Contactor(At,float(.4*(1.-.25*Interior)));R.Go(S47ArrayWork::StartDelay(Dist[K])-(K?S47ArrayWork::StartDelay(Dist[K-1]):0.));}
  R.Go(7.-S47ArrayWork::StartDelay(Dist[5]));
  for(int32 K=0;K<6;++K){const FVector At(Dist[K]*FMath::Sin(Side[K]),3.8,-Dist[K]*FMath::Cos(Side[K]));Au->Contactor(At,float(.3*(1.-.25*Interior)));R.Go(.06);}
  // ARRAY-SOUND4: the last one there: the brakes' THUNK at the three nearest (1, 0.6, 0.4), as StepArraySound
  for(int32 K=0;K<3;++K)
  {
   const FVector At(Dist[K]*FMath::Sin(Side[K]),1.,-Dist[K]*FMath::Cos(Side[K]));const double Weight=K==0?1.:K==1?.6:.4,Lv=S47ArrayWork::SoundLevel();
   Au->Contactor(At,float(.6*(1.-.25*Interior)));AqThunk(Au,AqChain(Au,At,AqThunkRef,1.,AqSlewFar,Interior),AqLift(Lv*AqThunkGain*Weight,At.Size(),AqThunkRef,Interior,Lv*AqIndoorThunk*Weight));R.Go(.11);
  }
  if(bIn)Au->StopMotors(TEXT("export"));
  R.Go(2.);
  Out.Add({bIn?TEXT("array_turn_control_room"):TEXT("array_turn_outdoor_20m"),bIn
   ?FString::Printf(TEXT("ARRAY-SOUND2: the same six dishes turning, heard from inside the control room: low-passed to %.0f Hz at s47.array.SoundIndoorGain %.2f of their outdoor level, the contactors through the wall at three quarters, the made motor bed under them halved."),S47ArrayWork::IndoorLp,S47ArrayWork::SoundIndoorGain())
   :TEXT("ARRAY-SOUND2: POINT ARRAY heard out in the field, the nearest of the six turning dishes 20 m off and the farthest 60 m: each its contactor and drive start (staggered out from the control building), its slew at its rank's level and own rate for 7 s, then its contactor as it stops."),MoveTemp(R.Pcm)});
 }
 {
  // a repaired dish's out-and-back test close to (3 m), then its report back in service
  FRun R(Live);US47Audio* Au=R.Audio();
  if(Au&&Au->Ctx.IsValid())
  {
   const FVector At(1.5,3.,-2.6),Low(1.5,1.2,-2.6);
   Au->Contactor(Low,.4f);AqTurn(Au,At,0,1,5,0.,2.3,0.);R.Go(2.4);
   Au->Contactor(Low,.3f);R.Go(.5);Au->Contactor(Low,.4f);AqTurn(Au,At,0,1,5,0.,2.3,0.);R.Go(2.4);
   Au->Contactor(Low,.3f);R.Go(.05);
   Au->Contactor(Low,.6f);AqThunk(Au,AqChain(Au,Low,AqThunkRef,1.,AqSlewFar,0.),S47ArrayWork::SoundLevel()*AqThunkGain);R.Go(.9); // ARRAY-SOUND4: the brake's THUNK as it settles
   Au->Contactor(Low,.4f);{FS47Sound O;O.Gain=.7f;O.When=.12f;O.DestNode=AqChain(Au,Low,4.,1.,60.,0.);Au->Sfx(S47ArrayMini::Synth(Au,TEXT("clack")),O);}
   R.Go(1.5);
   Out.Add({TEXT("array_repair_test_turn"),TEXT("ARRAY-SOUND2: a repaired dish's movement test from 3 m: the contactor, the drive and the slew five degrees out (2.3 s), the stop, the same back, then its report back in service (the contactor and the relay's clack)."),MoveTemp(R.Pcm)});
  }
 }
}
