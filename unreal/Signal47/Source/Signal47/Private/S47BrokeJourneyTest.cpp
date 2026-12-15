#include "S47FreeformTest.h"
#include "S47BrokeJourney.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47FreeformAudioDesk.h"
#include "S47FieldLife.h"
#include "S47EconFollow.h"
#include "S47Happenings.h"
#include "S47Places.h"
#include "S47Taken.h"
#include "S47OpenLand.h"
#include "S47RoadShape.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47HUD.h"
#include "S47Web.h"
#include "S47Inter.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Truck.h"
#include "S47Drive.h"
#include "S47Story.h"
#include "S47Startup.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Json.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

// GAMEPLAY-03 / P1-P2: the broke journey as one native run (S47BrokeJourney.h).
// Run: -S47FreeformTest -S47BrokeJourneyTest -UserDir=/tmp/s47-broke [-S47BrokeDebt=10] [-S47BrokeStart=17]
// Declared fixtures, all before the start and none after it: the day-15 saved state (the clock, $0, the requisition, the weekly sheet
// reviewed to week 2, no relay or donor in stock, today's three cards), the burnt relay at the next ordinary antenna (the station's own
// TriggerServiceFault), the Jeep put down in the stock tank's mud and stuck (TestStick), one disk/Flow Continue of that start. From the
// start on there is no Restore, no truck or area placement, no TestAdvance and no money but the game's own: the cargo rack's spade, the
// production DriveBack and DriveToDiner trips under the test autopilot, the OPS wait, the evening's cards worked as the F10 card player
// works them (the receiver's dials set from the card, as every card test does), the counter's own buttons, the parcel, the rack, GARAGE
// RECEIVING, the cabinet and its movement test. On-foot approaches inside one area are declared placements: each is logged with its
// distance and the game time the walk would have taken, and that estimate is added to the measured time before it is held against the day.
namespace
{
 bool BrokeButtonHas(const TSharedRef<SWidget>& Node,const FString& Label)
 {
  if(Node->GetTypeAsString()==TEXT("STextBlock")&&StaticCastSharedRef<STextBlock>(Node)->GetText().ToString().Contains(Label))return true;
  FChildren* Kids=Node->GetChildren();
  for(int32 I=0;Kids&&I<Kids->Num();++I)if(BrokeButtonHas(Kids->GetChildAt(I),Label))return true;
  return false;
 }
 void BrokeButtons(const TSharedRef<SWidget>& Node,const FString& Label,TArray<TSharedRef<SButton>>& Out)
 {
  if(Node->GetTypeAsString()==TEXT("SButton")&&BrokeButtonHas(Node,Label))Out.Add(StaticCastSharedRef<SButton>(Node));
  FChildren* Kids=Node->GetChildren();
  for(int32 I=0;Kids&&I<Kids->Num();++I)BrokeButtons(Kids->GetChildAt(I),Label,Out);
 }
 // "d15 01:40": the shift day (08:00 to 08:00) and the hour of the clock
 FString BrokeClock(double Clock)
 {
  const int32 Secs=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));
  return FString::Printf(TEXT("d%d %02d:%02d"),FS47FreeformSession::NightOf(Clock),Secs/3600,(Secs/60)%60);
 }
 FString BrokeSpan(double Minutes)
 {
  const int32 Mins=FMath::RoundToInt(FMath::Max(0.,Minutes));
  return FString::Printf(TEXT("%dh%02d"),Mins/60,Mins%60);
 }
}

double S47BrokeJourney::WalkGameSeconds(double Metres,double Clock)
{
 if(!FMath::IsFinite(Metres)||Metres<=0||!FMath::IsFinite(Clock))return 0;
 const double Hour=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;
 const double Rate=Hour>=6&&Hour<19?13*3600./1800.:11*3600./2700.; // FS47FreeformSession::AdvanceClock: daylight 30 real minutes, night 45
 return Metres*WalkDetour/WalkMps*Rate;
}

TArray<FString> S47BrokeJourney::Plan(int32 Debt,int32 CardPay,int32 RelayPrice,double DigMinutes,int32 CardMinutes)
{
 TArray<FString> L;
 const int32 Two=2*CardPay,Left=FMath::Max(0,Two-Debt),Owed=FMath::Max(0,Debt-Two),Net=3*CardPay-Debt-RelayPrice;
 L.Add(FString::Printf(TEXT("17:00, day 15: the Jeep stuck to the axle in the mud by the stock tank, 1.3 km south of SARO; budget $0, requisition $%d; no relay in stock and a burnt command relay at one antenna (11 of 27 on remote); the winch would be $95 at OPS and is not fitted"),Debt));
 L.Add(FString::Printf(TEXT("17:00 to 17:%02d: dug out with the spade, %.0f game minutes, $0"),FMath::RoundToInt32(DigMinutes),DigMinutes));
 L.Add(TEXT("17:25 to about 18:30: the drive home, about 1.5 km (across the grade, the highway north, the ramp): about 2.5 real minutes, 65 game minutes by day"));
 L.Add(TEXT("about 18:45: OPS, and the OPS wait to 19:00, when the evening's first card is up (standby $1 a started three hours, never more than the budget)"));
 L.Add(FString::Printf(TEXT("19:00 to about 19:45: card 1 (point, settle, the cross, the take, the printer, register): $%d and %d minutes' write-up"),CardPay,CardMinutes));
 L.Add(FString::Printf(TEXT("about 19:45 to 20:30: card 2 (up from 19:20 to 19:40): $%d and %d minutes; the pay clears the requisition first"),CardPay,CardMinutes));
 if(Owed>0)L.Add(FString::Printf(TEXT("20:30: $%d of the requisition still stands, so the counter issues no emergency relay and the budget is $0: the relay waits for the night watch card to clear it (01:15 to 04:00, then a drive in the small hours), or for 08:00 and another evening"),Owed));
 else L.Add(FString::Printf(TEXT("20:30: budget $%d; the drive to Caliche, 2.35 km, 3.5 real minutes, about 51 game minutes at night. The counter's own sale shut at 20:00: the emergency relay, $%d on the requisition (one essential parcel a day, only with no requisition standing), leaves $%d owed"),Left,RelayPrice,FMath::Max(0,RelayPrice-Left)));
 L.Add(TEXT("about 21:30 to 22:25: the drive back with the parcel on the rack; GARAGE RECEIVING; out to the antenna; the hatch, the relay, the movement test: about 22:45"));
 L.Add(FString::Printf(TEXT("01:15 to 04:00: the night watch card, $%d and %d minutes: done about 01:40"),CardPay,CardMinutes));
 L.Add(FString::Printf(TEXT("the end about 02:00, 9 of the 15 hours left in the shift day (to 08:00): three cards $%d against the relay $%d and the requisition $%d, net $%d (%s)"),3*CardPay,RelayPrice,Debt,Net,Net>=0?TEXT("at or above zero"):TEXT("short: it takes a second evening at the desk")));
 L.Add(TEXT("not on the clock: the walks the test places (the pad to OPS, the counter, the garage, the antenna), estimated at 1.9 m/s and 1.4 times the straight line"));
 return L;
}

struct FS47BrokeJourneyState
{
 double Wall0=0;
 int32 Debt=0,ShiftDay=15;
 double StartHour=S47BrokeJourney::StartHour;
 FString Dish,Why;
 FVector2D TankRoad=FVector2D(-190,1010),TruckRoad=FVector2D::ZeroVector;
 // the journey's clock, from the start on: the leg being timed, its kind, and every leg's minutes by kind
 bool bRunning=false;
 double StartClock=0,Deadline=0,EndClock=-1,RepairClock=-1;
 FString Seg,SegKind;
 double SegClock=0,SegWall=0,SegDriven=0,DrivenM=0,WalkEstimate=0,WalkMetres=0;
 int32 Walked=0;
 TMap<FString,double> ByKind;
 // the money as last seen, and what came in and went out of it (budget less the requisition, the weekly sheet and the repairs due)
 int32 Cash=0,Loan=0,Sheet=0,Repairs=0,Standby=0,Earned=0,Spent=0;
 bool bNegative=false;
 // the card in hand
 int32 CardSlot=-1,CardStage=0,Older=0,Tries=0,Paid=0;
 FString CardId,Conclusion;
 double CardWait=0,CardFrom=0;
 // the drives, the counter, the waits
 double TravelWall=0,StuckWall=-1,ParkedWall=-1; // ParkedWall: when the Jeep was first seen parked where it was going
 FVector StuckFrom=FVector::ZeroVector;
 FString StuckLeg;
 bool bOrdinary=false,bWaitTold=false,bWaitRefused=false;
 double WaitTryWall=0; // the OPS wait asked again at most every two real seconds while the desk waits in real time
 TSet<FString> Missed; // cards whose window shut before they were worked, said once
};

void FS47FreeformTest::StepBrokeJourney(double Dt)
{
 using EJ=FS47FreeformSession::EJobStage;
 using FJ=FS47FreeformSession::FJob;
 if(!BrokeJourney)
 {
  BrokeJourney=MakeShared<FS47BrokeJourneyState>();BrokeJourney->Wall0=FPlatformTime::Seconds();
  int32 Owed=0;if(FParse::Value(FCommandLine::Get(),TEXT("S47BrokeDebt="),Owed))BrokeJourney->Debt=FMath::Clamp(Owed,0,500);
  double From=S47BrokeJourney::StartHour;if(FParse::Value(FCommandLine::Get(),TEXT("S47BrokeStart="),From))BrokeJourney->StartHour=FMath::Clamp(From,8.,18.5);
 }
 auto& S=*BrokeJourney;
 if(FPlatformTime::Seconds()-S.Wall0>3300){Finish(false,FString::Printf(TEXT("broke journey exceeded its 55-minute wall bound at stage %d (%s)"),Stage,*S.Seg));return;}
 Age+=FMath::Min(Dt,.2);if(Hold>0){Hold-=Dt;return;}
 if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->UI||!M->Inter||!M->World||!M->Story)return;
 auto& F=*M->Freeform;if(!F.Field||!F.Director||!F.Care)return;auto& W=*F.Field;auto* Wd=M->World.Get();

 // ---- the tools ----
 // The game's own rules (a developer run keeps fixed ones unless a test asks): the card's pay and its write-up, the evening's windows,
 // the truck's hold in the mud. The Director starts nothing of its own; the night's other dangers are left as a real night has them.
 const auto Live=[&]{F.TestLiveRules();F.TestEveningGate();F.Director->TestHush(true);};
 const auto AimAt=[&](const FVector& Target)
 {
  const FVector Gap=Target-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-Gap.X,-Gap.Z);M->Player->Pitch=FMath::Atan2(Gap.Y,FVector2D(Gap.X,Gap.Z).Size());
 };
 const auto Click=[&](const FString& Label)->bool
 {
  TArray<TSharedRef<SButton>> Found;
  if(auto Modal=M->Hud?M->Hud->ModalWidget():nullptr)BrokeButtons(Modal.ToSharedRef(),Label,Found);
  if(!Check(Found.Num()==1&&Found[0]->IsEnabled(),TEXT("unique enabled native button: ")+Label))return false;
#if !UE_BUILD_SHIPPING
  Found[0]->SimulateClick();return true;
#else
  Finish(false,TEXT("the native broke journey needs a development build"));return false;
#endif
 };
 const auto Note=[&](const TCHAR* Key,const S47J::FObj& O){auto Row=S47J::New();S47J::Set(Row,Key,O);Evidence.Add(MakeShared<FJsonValueObject>(Row));};
 // Closes the leg being timed (its game minutes go to its kind) and opens the next one.
 const auto Mark=[&](const TCHAR* Kind,const FString& Next)
 {
  const double Now=F.Clock(),Wall=FPlatformTime::Seconds();
  if(!S.Seg.IsEmpty())
  {
   const double Minutes=(Now-S.SegClock)/60.,Driven=S.DrivenM-S.SegDriven;
   S.ByKind.FindOrAdd(S.SegKind)+=Minutes;
   auto O=S47J::New();S47J::Set(O,TEXT("leg"),S.Seg);S47J::Set(O,TEXT("kind"),S.SegKind);S47J::Set(O,TEXT("from"),BrokeClock(S.SegClock));S47J::Set(O,TEXT("to"),BrokeClock(Now));
   S47J::Set(O,TEXT("gameMinutes"),FMath::RoundToDouble(Minutes*10)/10);S47J::Set(O,TEXT("realSeconds"),FMath::RoundToDouble((Wall-S.SegWall)*10)/10);
   if(Driven>=1)S47J::Set(O,TEXT("drivenMetres"),FMath::RoundToDouble(Driven));
   Note(TEXT("brokeTime"),O);
   const FString DrivenSaid=Driven>=1?FString::Printf(TEXT(", %.0f m driven"),Driven):FString();
   UE_LOG(LogTemp,Display,TEXT("S47 Broke time %s to %s: %5.1f game min (%.0f s real%s) [%s] %s"),*BrokeClock(S.SegClock),*BrokeClock(Now),Minutes,Wall-S.SegWall,*DrivenSaid,*S.SegKind,*S.Seg);
  }
  S.Seg=Next;S.SegKind=Kind;S.SegClock=Now;S.SegWall=Wall;S.SegDriven=S.DrivenM;
 };
 // Every dollar: each change of the budget, the requisition, the weekly sheet, the repairs due or the standby, with the leg it came in.
 const auto Money=[&]
 {
  const int32 Cash=F.Budget(),Loan=F.Debt(),Sheet=F.Arrears(),Rep=F.RepairsDue(),Stand=F.StandbyPaid();
  if(Cash<0)S.bNegative=true;
  if(Cash==S.Cash&&Loan==S.Loan&&Sheet==S.Sheet&&Rep==S.Repairs&&Stand==S.Standby)return;
  const int32 Change=(Cash-Loan-Sheet-Rep)-(S.Cash-S.Loan-S.Sheet-S.Repairs);
  if(Change>0)S.Earned+=Change;else S.Spent-=Change;
  auto O=S47J::New();S47J::Set(O,TEXT("clock"),BrokeClock(F.Clock()));S47J::Set(O,TEXT("leg"),S.Seg);S47J::Set(O,TEXT("change"),Change);
  S47J::Set(O,TEXT("budget"),Cash);S47J::Set(O,TEXT("requisition"),Loan);S47J::Set(O,TEXT("sheet"),Sheet);S47J::Set(O,TEXT("repairs"),Rep);S47J::Set(O,TEXT("standby"),Stand);
  Note(TEXT("brokeMoney"),O);
  UE_LOG(LogTemp,Display,TEXT("S47 Broke money %s %d: budget $%d (was $%d), requisition $%d (was $%d), sheet $%d, repairs $%d, standby paid $%d, during: %s"),*BrokeClock(F.Clock()),Change,Cash,S.Cash,Loan,S.Loan,Sheet,Rep,Stand,*S.Seg);
  S.Cash=Cash;S.Loan=Loan;S.Sheet=Sheet;S.Repairs=Rep;S.Standby=Stand;
 };
 // A declared on-foot approach inside the area: placed, with the walk it stands for logged and estimated (not on the clock).
 const auto Approach=[&](const TCHAR* What,double ToX,double ToZ,double Yaw)
 {
  M->UI->Close(true);
  const double Metres=FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(ToX,ToZ));
  const double Est=S.bRunning?S47BrokeJourney::WalkGameSeconds(Metres,F.Clock()):0.;
  if(S.bRunning){S.WalkEstimate+=Est;S.WalkMetres+=Metres;++S.Walked;}
  auto O=S47J::New();S47J::Set(O,TEXT("walk"),What);S47J::Set(O,TEXT("area"),M->Web->Area());S47J::Set(O,TEXT("clock"),BrokeClock(F.Clock()));
  S47J::Set(O,TEXT("metres"),FMath::RoundToDouble(Metres*10)/10);S47J::Set(O,TEXT("estimatedGameMinutes"),FMath::RoundToDouble(Est/6.)/10);
  Note(TEXT("brokeWalk"),O);
  UE_LOG(LogTemp,Display,TEXT("S47 Broke walk (declared placement) %s: %.0f m straight, about %.0f game minutes on foot, not on the clock"),What,Metres,Est/60.);
  M->Player->Place(ToX,ToZ,Yaw);
 };
 const auto OpsSpot=[&]{const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));return FVector2D(P.X,P.Z+1.1);};
 const auto ToOps=[&]{const FVector2D P=OpsSpot();Approach(TEXT("to the OPS terminal"),P.X,P.Y,0);};
 const auto ToRack=[&]{const FVector Rack=W.InteractionPoint(TEXT("ff:cargo"));Approach(TEXT("to the Jeep's cargo rack"),Rack.X+1.4,Rack.Z,0);};
 const auto AtDinerLot=[&](const FVector& P)->bool
 {
  for(const FString& Path:M->Web->PathsUnder(TEXT("world.town.zones[")))if(M->Web->Rect(Path).Contains(P.X,P.Z))return true;
  const auto& Lot=S47RoadShape::DINER();const double X0=8000+Lot.X,Z0=Lot.Z;
  return P.X>X0-1&&P.X<X0+20&&P.Z>Z0-10&&P.Z<Z0+20; // the lot's margin as the production AtDiner and the normal journey have it
 };
 const auto StartDrive=[&](bool bToCaliche)
 {
  if(bToCaliche)Wd->DriveToDiner(nullptr);else Wd->DriveBack();
  Wd->Autopilot=12.;S.TravelWall=FPlatformTime::Seconds();S.StuckWall=S.ParkedWall=-1;
 };
 // A trip by the production callbacks under the test autopilot (players drive by hand): 1 there and out of the cab, 0 on the way,
 // -1 failed (JOURNEY-FAIL-FAST-20261117: a truck that has not moved a metre in 30 s ends the run with where and what stopped it).
 const auto Travel=[&](const TCHAR* To)->int32
 {
  const FString Dest(To);
  if(Wd->bBusy||!Wd->bDriving)S.StuckWall=-1;
  if(Wd->bBusy)return 0;
  const double Wall=FPlatformTime::Seconds();
  if(Wd->bDriving)
  {
   if(Wd->Autopilot)if(const auto* Cab=Wd->CabDrive())
   {
    if(S.StuckWall<0||Wd->Leg!=S.StuckLeg||FVector2D::Distance(FVector2D(Cab->Pos.X,Cab->Pos.Z),FVector2D(S.StuckFrom.X,S.StuckFrom.Z))>=1.){S.StuckFrom=Cab->Pos;S.StuckWall=Wall;S.StuckLeg=Wd->Leg;}
    else if(Wall-S.StuckWall>30)
    {
     S.Why=FString::Printf(TEXT("the Jeep stuck toward %s under the autopilot: under 1 m in 30 s on leg %s at %.1f %.1f (heading %.2f, %.1f m/s); last knock: %s"),To,*Wd->Leg,Cab->Pos.X,Cab->Pos.Z,Cab->Heading,Cab->Speed,Cab->LastStop.IsEmpty()?TEXT("none this trip"):*Cab->LastStop);
     return -1;
    }
   }
   // the autopilot brakes at the route's end: out of the cab only there, stopped
   if(Wall-S.TravelWall>10&&FMath::Abs(Wd->DrivingSpeed())<.1&&Wd->CanGetOut())if(const auto* Stopped=Wd->CabDrive())
   {
    const FVector P=Stopped->Pos;
    const bool bThere=Dest==TEXT("diner")?AtDinerLot(P):(Wd->Area==TEXT("saro")&&P.X>=6.6&&P.X<=13.0&&P.Z>=3.4&&P.Z<=12.4);
    if(bThere)Wd->GetOutHere();
   }
   return 0;
  }
  // parked there: a moment for Park's fade and handover (US47World::Park) before the first step on foot
  if(Wd->Area==Dest&&Wd->TruckAt==Dest){if(S.ParkedWall<0)S.ParkedWall=Wall;return Wall-S.ParkedWall>=.8?1:0;}
  if(Wall-S.TravelWall>8){S.Why=FString::Printf(TEXT("the trip toward %s did not run or ended elsewhere: the Jeep at '%s', area '%s'"),To,*Wd->TruckAt,*Wd->Area);return -1;}
  return 0;
 };
 const auto FindCard=[&]()->const FJ*{return F.Jobs().FindByPredicate([&](const FJ& X){return X.Id==S.CardId;});};
 const auto CardIndex=[&]()->int32{return F.Jobs().IndexOfByPredicate([&](const FJ& X){return X.Id==S.CardId;});};
 const auto GiveUp=[&](const FString& Why)->int32{S.Why=Why;return -1;};
 // One paid desk card as the F10 card player works it (FS47DevFreeform::StepCards: point, the sky fix, record, the cross on AUTO SCAN,
 // the gain held like a careful player, the chart; an extra-tick take retained, heard once at the reel deck and filed in the binder; an
 // instrument discrepancy controlled and compared), registered at OPS. 0 under way, 1 paid, -1 given up (S.Why).
 const auto RunCard=[&](int32 Slot)->int32
 {
  const double Now=F.Clock();
  if(S.CardStage==0)
  {
   const int32 First=F.Jobs().IndexOfByPredicate([&](const FJ& X){return X.Day==S.ShiftDay&&X.Slot==Slot&&X.CaseTest<0;});
   if(First<0)return GiveUp(FString::Printf(TEXT("no card in slot %d on day %d"),Slot+1,S.ShiftDay));
   const FJ& Job=F.Jobs()[First];
   if(F.EveningGated(Job))return GiveUp(TEXT("the card is not up: ")+F.GateWhy(Job));
   S.CardId=Job.Id;S.CardFrom=Now;S.Older=0;S.Tries=0;S.Conclusion.Empty();S.CardStage=1;
   UE_LOG(LogTemp,Display,TEXT("S47 Broke card %d: %s (source %d) at %s; out there tonight %d"),Slot+1,*Job.Id,Job.Source,*BrokeClock(Now),F.OutThereTonight()?1:0);
   return 0;
  }
  const int32 Index=CardIndex();
  if(Index<0)return GiveUp(TEXT("the card is gone from the work list"));
  if(Now-S.CardFrom>=3*3600.)return GiveUp(TEXT("three game hours on one card"));
  const FJ& Card=F.Jobs()[Index];
  if(S.CardStage==1)
  {
   if(!F.HasPowerForReactiveLight())return GiveUp(TEXT("no power at the desk"));
   M->UI->Close(true);
   if(!F.SelectJob(Index))return GiveUp(TEXT("the card could not be selected"));
   const auto* P=F.ConsoleProfile();if(!P)return GiveUp(TEXT("the card has no receiver profile"));
   // DECLARED, as every card test: the receiver's dials set from the work card
   auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
   if(!F.PointSelected())return GiveUp(TEXT("the array would not take the pointing: ")+F.FeedbackText());
   F.OpenTracking();S.CardStage=2;S.CardWait=Now;return 0;
  }
  if(S.CardStage==2)
  {
   M->UI->Close(true);
   F.AcquireSky(); // RX-ACQUIRE-SKY-20261113: the sky fix once the array has settled
   if(!F.StartAcquisition()){if(Now-S.CardWait>=600)return GiveUp(TEXT("the recording would not start: ")+F.NextAction().Left(200));return 0;}
   const FJ* Rec=FindCard();
   UE_LOG(LogTemp,Display,TEXT("S47 Broke card %d: recording %s at %s, discrepancy %d '%s'"),Slot+1,*S.CardId,*BrokeClock(Now),Rec&&Rec->bAnomaly?1:0,Rec?*Rec->Phenomenon:TEXT(""));
   S.CardStage=3;S.CardWait=Now;S.Older=0;return 0;
  }
  if(S.CardStage==3)
  {
   if(F.CrossWaiting())F.AutoCross();
   F.HoldGainLikePlayer();
   if(Card.Stage==EJ::Recorded&&FS47FreeformSession::PlainAnomaly(Card))
   {
    // GAMEPLAY-LOOP-01: the extra-tick take is kept as it ends: RETAIN TAKE on the receiver, then the reel deck
    const bool bWaits=FS47FreeformSession::RetainWaits(Card),bPrinted=Card.bPrinted;
    M->UI->Close(true);F.SelectJob(Index);
    if(!(bWaits?F.RetainTake():bPrinted))return GiveUp(TEXT("RETAIN TAKE refused: ")+F.FeedbackText());
    S.CardStage=26;S.CardWait=Now;return 0;
   }
   if(Card.Stage!=EJ::Chart||F.PrinterProgress()<1){if(Now-S.CardWait>=5400)return GiveUp(TEXT("the recording never reached the printer"));return 0;}
   const bool bAnomaly=Card.bAnomaly,bPlain=FS47FreeformSession::PlainAnomaly(Card);
   if(!F.CollectChart())return GiveUp(TEXT("the chart could not be collected"));
   M->UI->Close(true);
   // the printer hands over the oldest waiting sheet first: the next one is taken
   if(const FJ* After=FindCard();After&&After->Stage==EJ::Chart&&++S.Older<6){F.SelectJob(CardIndex());return 0;}
   if(!bAnomaly){S.CardStage=9;return 0;}
   F.SelectJob(CardIndex());
   S.CardStage=bPlain?26:40;S.CardWait=Now;return 0;
  }
  if(S.CardStage==26)
  {
   if(FS47FreeformSession::RetainWaits(Card)&&!F.RetainTake())return GiveUp(TEXT("RETAIN TAKE refused: ")+F.FeedbackText());
   if(F.AudioDesk){const FVector Deck=F.AudioDesk->InteractionPoint(TEXT("ff:audio:original"));Approach(TEXT("to the reel deck"),Deck.X,Deck.Z-1.2,0);}
   F.OpenAudio();F.AudioAction(TEXT("original"));F.AudioAction(TEXT("play"));S.CardStage=27;S.Older=0;return 0;
  }
  if(S.CardStage==27)
  {
   // the take heard through once; a tape still loading or stopped short is pressed again (at most three times)
   if(F.AudioPlaying()||F.AudioPreparing())return 0;
   const bool bReviewed=Card.bAudioReviewed,bHeard=FS47FreeformSession::TapeHeard(Card);
   if(!bReviewed&&!bHeard&&++S.Older<4){F.OpenAudio();F.AudioAction(TEXT("original"));F.AudioAction(TEXT("play"));return 0;}
   S.Older=0;
   if(!bReviewed&&bHeard)F.AudioAction(TEXT("confirm")); // RX-ANOMALY-FLOW-20261113: RETAIN at the deck
   const FJ* Heard=FindCard();const bool bOk=Heard&&Heard->bAudioReviewed;
   M->UI->Close(true);
   if(!bOk)return GiveUp(TEXT("RETAIN at the reel deck did not confirm the take: ")+F.FeedbackText());
   S.CardStage=9;return 0;
  }
  if(S.CardStage==40)
  {
   // an instrument discrepancy: its own control, then the measured comparison
   if(!Card.bControl&&!F.StartControl()){if(Now-S.CardWait>=600)return GiveUp(TEXT("the instrument control would not start"));return 0;}
   const FJ* Ctl=FindCard();if(!Ctl)return GiveUp(TEXT("the card went during its control"));
   if(Ctl->ControlAt<8)return 0;
   const FString Phen=Ctl->Phenomenon;const bool bDuplicate=Phen==TEXT("duplicate_print")&&!Ctl->bDuplicateCollected;
   if(bDuplicate)
   {
    if(F.PrinterProgress()>=1)F.CollectChart();
    M->UI->Close(true);F.SelectJob(CardIndex());
    const FJ* Dup=FindCard();
    if(!Dup||!Dup->bDuplicateCollected){if(Now-S.CardWait>=1800)return GiveUp(TEXT("the duplicate never came off the printer"));return 0;}
   }
   const bool bCompared=F.CompareInstrument();
   M->UI->Close(true);
   if(!bCompared)return GiveUp(TEXT("the instrument comparison was refused"));
   S.Conclusion=Phen==TEXT("time_disagreement")?TEXT("timing_path"):Phen==TEXT("duplicate_print")?TEXT("duplicate_mismatch"):TEXT("off_source");
   S.CardStage=9;return 0;
  }
  if(S.CardStage==9)
  {
   // registered at OPS: the pay is credited there, the requisition and the weekly sheet first (FS47FreeformSession::Earn)
   const FVector2D Desk=OpsSpot();
   if(FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),Desk)>3)Approach(TEXT("back to the OPS terminal"),Desk.X,Desk.Y,0);
   const FJ* Reg=FindCard();if(!Reg)return GiveUp(TEXT("the card went before it was registered"));
   const bool bAnomaly=Reg->bAnomaly,bWasRegistered=Reg->Stage>=EJ::Registered;
   const FString Conclusion=!bAnomaly?FString(TEXT("normal")):S.Conclusion.IsEmpty()?FString(TEXT("unresolved")):S.Conclusion;
   FString Why;TArray<FString> Parts;const int32 Pay=F.JobPay(*Reg);F.JobBonus(*Reg,&Why,&Parts);
   UE_LOG(LogTemp,Display,TEXT("S47 Broke card %d: %s registered as %s at %s; it pays $%d [%s]"),Slot+1,*S.CardId,*Conclusion,*BrokeClock(Now),Pay,*FString::Join(Parts,TEXT(", ")));
   Mark(TEXT("writeup"),FString::Printf(TEXT("desk: card %d registered at OPS (its pay and its write-up)"),Slot+1));
   const bool bOk=bWasRegistered||F.RegisterComparison(Conclusion);
   M->UI->Close(true);
   if(!bOk)return GiveUp(TEXT("the registration was refused: ")+F.FeedbackText());
   const FJ* Now2=FindCard();const bool bPaper=Now2&&(Now2->Stage==EJ::Registered||Now2->Stage==EJ::Packet);
   Mark(TEXT("desk"),bPaper?FString::Printf(TEXT("desk: card %d's packet (the printer, the records-room binder)"),Slot+1):FString::Printf(TEXT("desk: after card %d"),Slot+1));
   S.CardStage=bPaper?10:50;S.CardWait=Now;return 0;
  }
  if(S.CardStage==10)
  {
   if(Card.Stage==EJ::Registered)
   {
    if(F.PrinterProgress()<1){if(Now-S.CardWait>=3600)return GiveUp(TEXT("the packet never printed"));return 0;}
    F.SelectJob(Index);F.CollectChart();M->UI->Close(true);return 0;
   }
   if(Card.Stage==EJ::Packet)
   {
    if(!F.NearBinder()&&S.Tries<6)
    {
     static const double Off[6][2]={{0,.8},{.8,0},{-.8,0},{0,-.8},{.6,.6},{-.6,.6}};
     const FVector Binder=S47Three::ToThree(M->Web->PropLocation(TEXT("binder")));
     if(S.Tries==0)Approach(TEXT("to the records-room binder"),Binder.X+Off[0][0],Binder.Z+Off[0][1],UE_DOUBLE_PI);
     else M->Player->Place(Binder.X+Off[S.Tries][0],Binder.Z+Off[S.Tries][1],UE_DOUBLE_PI); // (the same walk, a step round the table)
     ++S.Tries;return 0;
    }
    Mark(TEXT("writeup"),FString::Printf(TEXT("desk: card %d filed in the binder (its pay and its write-up)"),Slot+1));
    const bool bFiled=F.FilePacket();
    M->UI->Close(true);
    Mark(TEXT("desk"),FString::Printf(TEXT("desk: after card %d"),Slot+1));
    if(!bFiled)return GiveUp(TEXT("the packet could not be filed: ")+F.FeedbackText());
   }
   S.CardStage=50;return 0;
  }
  if(S.CardStage==50)
  {
   const FJ* Done=FindCard();
   auto O=S47J::New();S47J::Set(O,TEXT("slot"),Slot+1);S47J::Set(O,TEXT("id"),S.CardId);S47J::Set(O,TEXT("paid"),Done?Done->PaidAmount:-1);
   S47J::Set(O,TEXT("discrepancy"),Done&&Done->bAnomaly);S47J::Set(O,TEXT("phenomenon"),Done?Done->Phenomenon:FString());S47J::Set(O,TEXT("done"),BrokeClock(Now));
   S47J::Set(O,TEXT("gameMinutes"),FMath::RoundToDouble((Now-S.CardFrom)/6.)/10);
   Note(TEXT("brokeCard"),O);
   UE_LOG(LogTemp,Display,TEXT("S47 Broke card %d: %s done at %s after %.0f game minutes, paid $%d%s"),Slot+1,*S.CardId,*BrokeClock(Now),(Now-S.CardFrom)/60.,Done?Done->PaidAmount:-1,Done&&Done->bAnomaly?TEXT(" (a discrepancy, filed)"):TEXT(""));
   if(Done&&Done->bPaid)++S.Paid;
   S.CardStage=0;S.CardId.Empty();return 1;
  }
  return GiveUp(FString::Printf(TEXT("unknown card stage %d"),S.CardStage));
 };

 // ---- every frame of the journey: the money, the metres, and the night's own dangers ----
 if(S.bRunning)
 {
  Money();
  if(Wd->bDriving)if(const auto* Moving=Wd->CabDrive())S.DrivenM+=FMath::Abs(Moving->Speed)*FMath::Min(Dt,.5);
  if(F.Taken&&F.Taken->Busy()){Finish(false,FString::Printf(TEXT("the operator was taken at %s during '%s': the night's own danger, not the economy; run again"),*BrokeClock(F.Clock()),*S.Seg));return;}
 }

 // ---- the start: day 15, $0, no relay, a burnt relay at an antenna, the Jeep in the stock tank's mud (declared fixtures) ----
 if(Stage==0)
 {
  if(Age<3)return;M->UI->Close(true);F.Director->Stop();Live();
  if(IConsoleVariable* Q=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair")))Q->Set(0,ECVF_SetByCode); // QUICK-REPAIR-20261124: this walks the stepwise cabinet (E opens, E fits, E tests); the one-go repair is tested in S47ServiceArrayTest and the array wear journey
  if(!Check(M->Flow->bDevRun&&W.ArrayWear().bActive&&F.AvailableDishCount()==12,TEXT("isolated new game on the worn twelve-antenna station")))return;
  const double Clock0=(S.ShiftDay-1)*86400.+S.StartHour*3600.;const int32 Owed=S.Debt;
  RestorePatch=[Clock0,Owed](const S47J::FObj& State)
  {
   const auto Session=S47J::Obj(State,TEXT("freeform"));if(!Session)return;
   const auto Parts=S47J::Obj(S47J::Obj(Session,TEXT("field")),TEXT("stock"));
   S47J::Set(Session,TEXT("clock"),Clock0);S47J::Set(Session,TEXT("cash"),0);S47J::Set(Session,TEXT("loan"),Owed);S47J::Set(Session,TEXT("carried"),0);S47J::Set(Session,TEXT("repairs"),0);
   S47J::Set(Session,TEXT("reviewWeek"),2);S47J::Set(Session,TEXT("tutorial"),0);S47J::Set(Session,TEXT("powerFault"),false);
   Session->SetArrayField(TEXT("jobs"),TArray<TSharedPtr<FJsonValue>>()); // today's three cards only (Begin adds them)
   if(Parts)for(const TCHAR* Id:{TEXT("relay"),TEXT("donor"),TEXT("recorder_donor")})S47J::Set(Parts,Id,0);
  };
  Check(true,FString::Printf(TEXT("DECLARED fixture: day %d at %s, budget $0, requisition $%d, the weekly sheet reviewed to week 2 and empty, no relay or donor in stock, today's cards only"),S.ShiftDay,*BrokeClock(Clock0),S.Debt));
  if(!Restore(TEXT("broke-day15")))return;Go(1,.6);return;
 }
 if(Stage==1)
 {
  F.Director->Stop();M->UI->Close(true);Live();
  if(!Check(F.Day()==S.ShiftDay&&F.Budget()==0&&F.Debt()==S.Debt&&F.Arrears()==0&&W.InventoryCount(TEXT("relay"))==0&&!F.PowerFault()&&F.Jobs().Num()>=3,
   FString::Printf(TEXT("the day-15 start survives disk and Flow: day %d, budget $%d, requisition $%d, sheet $%d, relays %d, %d cards"),F.Day(),F.Budget(),F.Debt(),F.Arrears(),W.InventoryCount(TEXT("relay")),F.Jobs().Num())))return;
  // DECLARED fixture: the command relay burnt at the antenna the station's own next ordinary fault would take (the old relay order)
  const FString Next=W.NextServiceDish();
  if(!Check(W.TriggerServiceFault(false,Next)&&W.HasArrayFault()&&W.ServiceDishId()==Next&&F.AvailableDishCount()==11,TEXT("DECLARED fixture: the command relay at ")+Next+TEXT(" burnt; 11 antennas on remote")))return;
  S.Dish=Next;
  double Tx=S.TankRoad.X,Tz=S.TankRoad.Y;
  if(!(F.Places&&F.Places->Spot(TEXT("tank"),Tx,Tz)))if(const FS47Places::FDef* Def=FS47Places::Def(TEXT("tank"))){Tx=Def->X;Tz=Def->Z;}
  S.TankRoad=FVector2D(Tx,Tz);S.TruckRoad=S.TankRoad+FVector2D(S47BrokeJourney::TruckOffX,S47BrokeJourney::TruckOffZ);
  Wd->StopDriving();Wd->PlaceTruck(TEXT("diner"));Wd->Enter(TEXT("diner"));Go(2,.7);return;
 }
 if(Stage==2)
 {
  if(Wd->bBusy)return;
  if(M->Web->Area()!=TEXT("diner")){if(Age-At>20)Check(false,TEXT("the road's land (the diner's area) is entered"));return;}
  const FVector Spot=S47OpenLand::FromRoad(TEXT("road"),S.TruckRoad.X-S47BrokeJourney::BehindM,S.TruckRoad.Y);
  M->Player->Place(Spot.X,Spot.Z,-UE_DOUBLE_PI/2);M->Player->SettleOnFloor();Go(3,.4);return;
 }
 if(Stage==3)
 {
  FVector T3=FVector::ZeroVector;
  if(!Check(F.Happenings&&F.Happenings->DevWorldOf(S.TruckRoad.X,S.TruckRoad.Y,T3),TEXT("ground for the Jeep by the stock tank")))return;
  auto Pose=S47J::New();S47J::Set(Pose,TEXT("at"),FString(TEXT("diner")));S47J::Set(Pose,TEXT("x"),T3.X);S47J::Set(Pose,TEXT("y"),T3.Y);S47J::Set(Pose,TEXT("z"),T3.Z);
  S47J::Set(Pose,TEXT("h"),-UE_DOUBLE_PI/2);S47J::Set(Pose,TEXT("p"),0.);S47J::Set(Pose,TEXT("r"),0.);
  Wd->PlaceTruck(TEXT("diner"),Pose);
  M->Player->Place(T3.X-S47BrokeJourney::BehindM,T3.Z,-UE_DOUBLE_PI/2);
  F.Care->TestStick();
  Check(true,FString::Printf(TEXT("DECLARED fixture: the Jeep stuck to the axle %.1f m from the stock tank's middle, nosed east toward the highway; the operator at its rack"),FVector2D::Distance(S.TruckRoad,S.TankRoad)));
  if(!Restore(TEXT("broke-stuck")))return;Go(4,.6);return;
 }
 if(Stage==4)
 {
  F.Director->Stop();M->UI->Close(true);Live();
  const FS47Truck* Truck=Wd->TruckHere();
  double Rx=0,Rz=0;const bool bRoad=Truck&&S47OpenLand::RoadOf(M->Web->Area(),Truck->Position.X,Truck->Position.Z,Rx,Rz);
  if(!Check(M->Web->Area()==TEXT("diner")&&Wd->TruckAt==TEXT("diner")&&bRoad&&FVector2D::Distance(FVector2D(Rx,Rz),S.TruckRoad)<1.5,FString::Printf(TEXT("the Jeep stands by the stock tank after disk and Flow (road %.1f %.1f)"),Rx,Rz)))return;
  const FVector2D Waters[2]={S.TankRoad,FVector2D(1e9,1e9)};
  const double Mud=FS47TruckCare::MudAtFor(Rx,Rz,Waters,S47EconFollow::Winch());
  if(!Check(F.Care->Stuck()&&!F.Care->WinchFitted()&&!F.HasKit(TEXT("truck_winch")),FString::Printf(TEXT("stuck to the axle, no winch fitted (it is $%d at OPS from day 15)"),F.KitPrice(TEXT("truck_winch")))))return;
  if(S47EconFollow::Winch()){if(!Check(Mud>=.15&&FS47TruckCare::SandAt(Rx,Rz)<Mud,FString::Printf(TEXT("in the churned mud round the stock tank (s47.econ.FollowWinch's mud, %.2f soft)"),Mud)))return;}
  else Check(true,TEXT("DECLARED: s47.econ.FollowWinch 0, no mud at the tank: the Jeep is stuck by the fixture alone"));
  if(!Check(F.Day()==S.ShiftDay&&F.Budget()==0&&F.Debt()==S.Debt&&W.InventoryCount(TEXT("relay"))==0&&W.HasArrayFault()&&W.ServiceDishId()==S.Dish&&W.ServiceStage()>=1&&W.ServiceStage()<=3,TEXT("budget $0, no relay, the burnt relay still waiting at ")+S.Dish))return;
  if(S.Debt>0&&!Check(!F.Spend(1,true)&&F.Budget()==0&&F.Debt()==S.Debt,TEXT("the standing requisition refuses emergency credit, and the refusal charges nothing")))return;
  // where the truck stands now: the operator behind it, at the rack (the rack is behind the cab, FS47FreeformWorld::TruckPoint)
  const double H=Truck->Rotation.Y;
  M->Player->Place(Truck->Position.X+FMath::Sin(H)*S47BrokeJourney::BehindM,Truck->Position.Z+FMath::Cos(H)*S47BrokeJourney::BehindM,H);
  for(const FString& Line:S47BrokeJourney::Plan(S.Debt,FS47FreeformSession::PayAfterDays(0)+FS47FreeformSession::OnTimeBonus+FS47FreeformSession::CleanBonus,FS47FreeformWorld::ShopPrice(TEXT("relay")),F.Care->DigTime(),S47EconFollow::CardTime()?S47EconFollow::CardMinutes:0))
   UE_LOG(LogTemp,Display,TEXT("S47 Broke plan: %s"),*Line);
  // ---- the journey starts: from here only what a player does ----
  S.bRunning=true;S.StartClock=F.Clock();
  S.Deadline=FMath::FloorToDouble((S.StartClock-8*3600.)/86400.)*86400.+86400.+8*3600.; // the shift day's own end, the next 08:00
  S.Cash=F.Budget();S.Loan=F.Debt();S.Sheet=F.Arrears();S.Repairs=F.RepairsDue();S.Standby=F.StandbyPaid();
  Check(true,FString::Printf(TEXT("the journey starts at %s, the day's budget runs to %s: from now no Restore, no truck or area placement, no clock or money but the game's own"),*BrokeClock(S.StartClock),*BrokeClock(S.Deadline)));
  Shot(TEXT("broke-01-stuck"));
  Mark(TEXT("walk"),TEXT("at the stuck Jeep: its cargo rack"));
  const auto Choice=Wd->TruckChoice(M->Web->Area());
  if(!Check(Choice.Label.Contains(TEXT("Truck in trouble"))&&bool(Choice.Use),TEXT("the stuck Jeep's handle offers the truck's own help, not a drive: ")+Choice.Label))return;
  Choice.Use();
  if(!Check(M->UI->Modal(),TEXT("SERVICE TRUCK / CARGO opens at the rack")))return;
  Go(5,.3);return;
 }

 // ---- out of the mud and home ----
 if(Stage==5)
 {
  const double Before=F.Clock();
  Mark(TEXT("dig"),TEXT("digging out with the spade (no winch)"));
  if(!Click(TEXT("Dig it out with the spade")))return;
  M->UI->Close(true);
  Mark(TEXT("walk"),TEXT("into the cab"));
  if(!Check(!F.Care->Stuck()&&F.Clock()-Before>=F.Care->DigTime()*60.-1,FString::Printf(TEXT("the spade gets the Jeep out in %.0f game minutes and no money"),(F.Clock()-Before)/60.)))return;
  Go(6,.3);return;
 }
 if(Stage==6)
 {
  if(Wd->bBusy||Wd->bDriving)return;
  Mark(TEXT("drive"),TEXT("driving: the stock tank to SARO"));
  StartDrive(false);Go(7);return;
 }
 if(Stage==7)
 {
  if(Age-At>600){Finish(false,TEXT("the drive home took over 600 s"));return;}
  const int32 Trip=Travel(TEXT("saro"));if(Trip<0){Finish(false,S.Why);return;}if(Trip==0)return;
  Mark(TEXT("walk"),TEXT("on foot: the pad to OPS"));
  ToOps();Go(8,.4);return;
 }

 // ---- the desk: the evening's two cards, then (stage 23) the night watch after the repair ----
 if(Stage==8||Stage==23)
 {
  const bool bNight=Stage==23;
  int32 Next=-1;bool bWaiting=false;
  for(int32 Slot=bNight?2:0;Slot<=(bNight?2:1);++Slot)
  {
   const FJ* J=F.Jobs().FindByPredicate([&](const FJ& X){return X.Day==S.ShiftDay&&X.Slot==Slot&&X.CaseTest<0;});
   if(!J||J->bPaid||J->Stage==EJ::Filed)continue;
   if(J->Stage==EJ::New&&F.EveningGated(*J))
   {
    if(F.WindowShut(*J))
    {
     if(!S.Missed.Contains(J->Id)){S.Missed.Add(J->Id);UE_LOG(LogTemp,Display,TEXT("S47 Broke card %d: %s missed, its window shut (%s)"),Slot+1,*J->Id,*F.GateWord(*J));}
     continue;
    }
    bWaiting=true;continue;
   }
   Next=Slot;break;
  }
  if(Next>=0)
  {
   S.CardSlot=Next;S.CardStage=0;S.bWaitTold=S.bWaitRefused=false;
   Mark(TEXT("desk"),FString::Printf(TEXT("desk: card %d at OPS (point, settle, the take, the printer)"),Next+1));
   Go(bNight?24:9);return;
  }
  if(!bWaiting)
  {
   if(!bNight){Mark(TEXT("walk"),TEXT("on foot: OPS to the Jeep"));ToRack();Go(10,.3);return;}
   S.EndClock=F.Clock();Go(25);return;
  }
  // a card waits for its window: the OPS wait where the game allows it (its own standby charged), else at the desk in real time
  const double WallNow=FPlatformTime::Seconds();
  if(S.bWaitTold&&WallNow<S.WaitTryWall)return;
  S.WaitTryWall=WallNow+2;
  double WaitTo=0;FString WaitFor;
  const bool bTarget=!S.bWaitRefused&&F.FieldWaitTarget(WaitTo,WaitFor);
  const FString Block=bTarget?F.FieldWaitBlock():FString();
  if(bTarget&&Block.IsEmpty())
  {
   M->UI->Close(true);
   Mark(TEXT("wait"),FString::Printf(TEXT("the OPS wait until %s is up at %s"),*WaitFor,*BrokeClock(WaitTo)));
   const bool bWaited=F.WaitFromField(WaitTo,false);M->UI->Close(true);
   if(!bWaited){S.bWaitRefused=true;UE_LOG(LogTemp,Display,TEXT("S47 Broke: the OPS wait was refused: %s"),*F.FeedbackText());}
   Mark(TEXT("desk"),TEXT("at OPS after the wait"));S.bWaitTold=false;Go(Stage,.3);return;
  }
  if(!S.bWaitTold)
  {
   S.bWaitTold=true;
   Mark(TEXT("wait"),TEXT("waiting at the desk in real time: ")+(S.bWaitRefused?FString(TEXT("the OPS wait was refused")):!bTarget?FString(TEXT("no OPS wait offered now (their hours have begun, or the card is past the next 08:00)")):Block));
  }
  return;
 }
 if(Stage==9||Stage==24)
 {
  if(Age-At>900){Finish(false,FString::Printf(TEXT("card %d took over 900 s"),S.CardSlot+1));return;}
  const int32 Result=RunCard(S.CardSlot);
  if(Result<0){Finish(false,FString::Printf(TEXT("card %d given up: %s"),S.CardSlot+1,*S.Why));return;}
  if(Result==0)return;
  M->UI->Close(true);Go(Stage==9?8:23,.3);return;
 }

 // ---- Caliche for the part ----
 if(Stage==10)
 {
  if(Wd->bBusy||Wd->bDriving)return;
  Mark(TEXT("drive"),TEXT("driving: SARO to Caliche"));
  StartDrive(true);Go(11);return;
 }
 if(Stage==11)
 {
  if(Age-At>600){Finish(false,TEXT("the drive to Caliche took over 600 s"));return;}
  const int32 Trip=Travel(TEXT("diner"));if(Trip<0){Finish(false,S.Why);return;}if(Trip==0)return;
  Mark(TEXT("walk"),TEXT("on foot: the lot to the gas station's counter"));
  Approach(TEXT("to the gas station's door"),7983.75,2067.2,0);
  if(!AS47Props::IsDoorOpen(TEXT("gasDoor")))M->Inter->UseId(TEXT("town:gasDoor"));
  Go(12,.6);return;
 }
 if(Stage==12)
 {
  if(Wd->bBusy)return;
  if(!Check(AS47Props::IsDoorOpen(TEXT("gasDoor")),TEXT("the shop's door opens for a player at this hour")))return;
  // Use the active till, including the station with separate fixtures.
  const FVector Counter=W.InteractionPoint(TEXT("ff:shop"));
  Approach(TEXT("inside, to the counter"),Counter.X,Counter.Z-1.3,0);AimAt(Counter);Go(13,.4);return;
 }
 if(Stage==13)
 {
  AimAt(W.InteractionPoint(TEXT("ff:shop")));
  const FString Pick=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
  if(!Check(Pick==TEXT("ff:shop")&&bool(M->Player->OnUse),TEXT("the actual eye-ray reaches the counter; got ")+Pick))return;
  M->Player->OnUse(TEXT("ff:shop"));
  if(!Check(M->UI->Modal(),TEXT("the counter's list opens")))return;
  Go(14,.3);return;
 }
 if(Stage==14)
 {
  const int32 Price=FS47FreeformWorld::ShopPrice(TEXT("relay"));
  S.bOrdinary=W.ShopOpen()&&F.Budget()>=Price;
  // FINDING (GAMEPLAY-03): with a requisition still standing and the budget short, the counter has nothing for a broke player tonight
  if(!S.bOrdinary&&F.Debt()>0&&F.Budget()<Price)
  {
   Finish(false,FString::Printf(TEXT("economy: at %s the requisition still stands ($%d) after the evening's cards and the budget is $%d: the counter issues no emergency relay and cannot sell one ($%d). The relay waits for the night watch card to clear it and a drive in the small hours, or for 08:00 and another evening"),*BrokeClock(F.Clock()),F.Debt(),F.Budget(),Price));
   return;
  }
  Mark(TEXT("shop"),S.bOrdinary?TEXT("at the counter: a drive relay over the counter"):TEXT("at the counter: the emergency drive relay on the requisition"));
  if(!Click(S.bOrdinary?TEXT("drive relay / $"):TEXT("Emergency drive relay")))return;
  M->UI->Close(true);Money();
  if(!Check(W.ParcelStage()==1&&W.ParcelContents().FindRef(TEXT("relay"))==1,FString::Printf(TEXT("one drive relay paid %s: a parcel on the counter (budget $%d, requisition $%d)"),S.bOrdinary?TEXT("over the counter"):TEXT("as the day's emergency requisition"),F.Budget(),F.Debt())))return;
  AimAt(W.InteractionPoint(TEXT("ff:parcel")));Go(15,.4);return;
 }
 if(Stage==15)
 {
  const FString Pick=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
  if(!Check(Pick==TEXT("ff:parcel"),TEXT("the actual eye-ray reaches the parcel on the counter; got ")+Pick))return;
  M->Player->OnUse(TEXT("ff:parcel"));
  if(!Check(W.ParcelStage()==2,TEXT("the parcel taken in both hands")))return;
  Mark(TEXT("walk"),TEXT("on foot: the parcel out to the Jeep"));
  ToRack();Go(16,.4);return;
 }
 if(Stage==16)
 {
  const auto Choice=Wd->TruckChoice(M->Web->Area());
  if(!Check(Choice.Label==TEXT("Load parcel into vehicle")&&bool(Choice.Use),TEXT("the parked Jeep offers to load the held parcel: ")+Choice.Label))return;
  Choice.Use();
  if(!Check(W.ParcelStage()==3&&!Wd->bDriving,TEXT("the parcel secured in the cargo rack")))return;
  Shot(TEXT("broke-02-caliche"));Go(17,.3);return;
 }
 if(Stage==17)
 {
  if(Wd->bBusy||Wd->bDriving)return;
  Mark(TEXT("drive"),TEXT("driving: Caliche to SARO, the relay on the rack"));
  StartDrive(false);Go(18);return;
 }

 // ---- home: GARAGE RECEIVING and the antenna ----
 if(Stage==18)
 {
  if(Age-At>600){Finish(false,TEXT("the drive back from Caliche took over 600 s"));return;}
  const int32 Trip=Travel(TEXT("saro"));if(Trip<0){Finish(false,S.Why);return;}if(Trip==0)return;
  Mark(TEXT("receiving"),TEXT("at the Jeep: the rack unloaded"));
  ToRack();W.Use(TEXT("ff:cargo"));
  if(!Check(W.ParcelStage()==3&&M->UI->Modal(),TEXT("the loaded rack opens its panel at SARO")))return;
  Go(19,.3);return;
 }
 if(Stage==19)
 {
  if(!Click(TEXT("Unload parcel for GARAGE RECEIVING")))return;
  M->UI->Close(true);
  if(!Check(W.ParcelStage()==2,TEXT("the rack's unload button hands the parcel over")))return;
  Mark(TEXT("walk"),TEXT("on foot: the parcel to GARAGE RECEIVING"));
  const FVector Table=W.InteractionPoint(TEXT("ff:delivery"));Approach(TEXT("to GARAGE RECEIVING"),Table.X-1.4,Table.Z,0);Go(20,.4);return;
 }
 if(Stage==20)
 {
  Mark(TEXT("receiving"),TEXT("GARAGE RECEIVING: unpacked"));
  W.Use(TEXT("ff:delivery"));
  if(!Check(W.ParcelStage()==0&&W.InventoryCount(TEXT("relay"))==1,TEXT("the relay in SARO's stock, once")))return;
  Mark(TEXT("walk"),TEXT("on foot: the garage out to the antenna's cabinet"));
  const FVector Cabinet=W.InteractionPoint(TEXT("ff:service"));Approach(TEXT("to the antenna's cabinet"),Cabinet.X-1.4,Cabinet.Z,0);Go(21,.4);return; // (the open work order's own cabinet: S-03's cable junction, else the dish's drive)
 }
 if(Stage==21)
 {
  Mark(TEXT("repair"),TEXT("the repair: the hatch, the relay, the movement test"));
  const FString Id=TEXT("ff:service"); // FS47FreeformWorld::ServiceUse, the open order's cabinet
  W.Use(Id);
  if(!Check(W.ServiceStage()==4,FString::Printf(TEXT("the cabinet at %s: LOCAL, the hatch open (stage %d)"),*S.Dish,W.ServiceStage())))return;
  W.Use(Id);
  if(!Check(W.ServiceStage()==5&&W.InventoryCount(TEXT("relay"))==0,TEXT("the one relay seated")))return;
  W.Use(Id);
  if(!Check(W.ServiceStage()==7,FString::Printf(TEXT("the hatch shut and the out-and-back test running (stage %d; power %d)"),W.ServiceStage(),F.HasPowerForReactiveLight()?1:0)))return;
  Go(22);return;
 }
 if(Stage==22)
 {
  if(W.ServiceStage()!=9){if(Age-At>180)Finish(false,TEXT("the movement test did not pass in 180 s"));return;}
  const int32 I=W.ServiceDishIndex();
  if(!Check(I!=INDEX_NONE&&M->Web->DishRemoteAvailable(I)&&F.AvailableDishCount()==12,FString::Printf(TEXT("%s back on remote: 12 antennas"),*S.Dish)))return;
  S.RepairClock=F.Clock();Shot(TEXT("broke-03-repaired"));
  Mark(TEXT("walk"),TEXT("on foot: the antenna to OPS"));
  ToOps();Go(23,.4);return;
 }

 // ---- the verdict: the shift day and the money ----
 if(Stage==25)
 {
  if(S.EndClock<0)S.EndClock=F.Clock();
  Mark(TEXT("end"),TEXT("the end"));Money();
  const int32 Net=F.Budget()-F.Debt()-F.Arrears()-F.RepairsDue();
  const double Used=(S.EndClock-S.StartClock)/60.,Walks=S.WalkEstimate/60.,DayLeft=(S.Deadline-S.StartClock)/60.;
  const bool bRepaired=S.RepairClock>0,bFits=S.EndClock+S.WalkEstimate<=S.Deadline,bMoney=!S.bNegative&&Net>=0;
  TArray<FString> Went;
  for(const TCHAR* Kind:{TEXT("dig"),TEXT("drive"),TEXT("wait"),TEXT("desk"),TEXT("writeup"),TEXT("shop"),TEXT("receiving"),TEXT("repair"),TEXT("walk")})
   if(const double* Minutes=S.ByKind.Find(Kind);Minutes&&*Minutes>=.5)Went.Add(FString::Printf(TEXT("%s %s"),Kind,*BrokeSpan(*Minutes)));
  Went.Add(FString::Printf(TEXT("on foot (estimated, %d walks, %.0f m) %s"),S.Walked,S.WalkMetres,*BrokeSpan(Walks)));
  const FString Time=FString::Printf(TEXT("%s to %s: %s on the clock plus %s on foot, of the %s left in the shift day (to %s)"),*BrokeClock(S.StartClock),*BrokeClock(S.EndClock),*BrokeSpan(Used),*BrokeSpan(Walks),*BrokeSpan(DayLeft),*BrokeClock(S.Deadline));
  const FString Cash=FString::Printf(TEXT("$%d in, $%d out (the relay %s); end budget $%d, requisition $%d, sheet $%d, repairs $%d: net $%d"),S.Earned,S.Spent,S.bOrdinary?TEXT("over the counter"):TEXT("on the emergency requisition"),F.Budget(),F.Debt(),F.Arrears(),F.RepairsDue(),Net);
  const FString Verdict=FString::Printf(TEXT("%s. %s. Where the time went: %s. Money: %s; %d cards paid; repaired at %s."),
   bRepaired&&bFits&&bMoney?TEXT("The broke journey fits one day and night with the money at or above zero"):!bRepaired?TEXT("The antenna was not repaired"):!bFits?TEXT("The broke journey does not fit the shift day"):TEXT("The broke journey ends below zero"),
   *Time,*FString::Join(Went,TEXT(", ")),*Cash,S.Paid,bRepaired?*BrokeClock(S.RepairClock):TEXT("never"));
  auto O=S47J::New();S47J::Set(O,TEXT("pass"),bRepaired&&bFits&&bMoney);S47J::Set(O,TEXT("start"),BrokeClock(S.StartClock));S47J::Set(O,TEXT("end"),BrokeClock(S.EndClock));
  S47J::Set(O,TEXT("deadline"),BrokeClock(S.Deadline));S47J::Set(O,TEXT("repaired"),bRepaired?BrokeClock(S.RepairClock):FString());
  S47J::Set(O,TEXT("gameMinutes"),FMath::RoundToDouble(Used));S47J::Set(O,TEXT("walkMinutesEstimated"),FMath::RoundToDouble(Walks));S47J::Set(O,TEXT("drivenMetres"),FMath::RoundToDouble(S.DrivenM));
  auto By=S47J::New();for(const auto& Pair:S.ByKind)S47J::Set(By,*Pair.Key,FMath::RoundToDouble(Pair.Value*10)/10);S47J::Set(O,TEXT("minutesByKind"),By);
  S47J::Set(O,TEXT("earned"),S.Earned);S47J::Set(O,TEXT("spent"),S.Spent);S47J::Set(O,TEXT("net"),Net);S47J::Set(O,TEXT("budget"),F.Budget());S47J::Set(O,TEXT("requisition"),F.Debt());
  S47J::Set(O,TEXT("startRequisition"),S.Debt);S47J::Set(O,TEXT("cardsPaid"),S.Paid);S47J::Set(O,TEXT("relay"),S.bOrdinary?TEXT("counter"):TEXT("emergency"));S47J::Set(O,TEXT("dish"),S.Dish);
  S47J::Set(O,TEXT("verdict"),Verdict);
  Note(TEXT("brokeSummary"),O);
  FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("broke-journey.json")));
  UE_LOG(LogTemp,Display,TEXT("S47 Broke verdict: %s"),*Verdict);
  Finish(bRepaired&&bFits&&bMoney,Verdict);return;
 }
}
