#include "S47Audio.h"
#include "S47ArrayWork.h"
#include "S47FreeformWorld.h"
#include "S47Freeform.h"
#include "S47GearFlicker.h"
#include "S47SelfSource.h"
#include "S47FreeformDirector.h"
#include "S47Aftermath.h"
#include "S47FreeformTerminal.h"
#include "S47RxLook.h"
#include "SS47RxLook.h"
#include "S47Flow.h"
#include "S47FreeformWorld.h"
#include "S47Docs.h"
#include "S47Inter.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47Main.h"
#include "S47Observing.h"
#include "S47Story.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "Engine/TextureRenderTarget2D.h"
#include "SS47ScreenView.h"
#include "S47UiSound.h"
#include "S47SignalInstrument.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"

namespace
{
 // TRACK-PEAK-20261124 (Tom 24 Nov: "the player MUST carry out TRACKING, with louder sound when the point is reached")
 TAutoConsoleVariable<int32> CVarTrackPeak(TEXT("s47.rx.TrackPeak"),1,
  TEXT("TRACK-PEAK-20261124: 1 (default, Tom 24 Nov): on TRACKING the search tick climbs steeply as the yellow + closes in on the source, under a hiss that thins out; on the source it locks: louder, steady, no hiss, with the relay and the lock chip once and ON SOURCE lit on the page. 0: the search tick as before (d45-d203)."));
}
bool FS47FreeformSession::TrackPeak(){return CVarTrackPeak.GetValueOnGameThread()!=0;}
FS47FreeformSession::FProbeLevel FS47FreeformSession::ProbeLevel(float Near,bool bPeak)
{
 // D45-20261110: low and slow far off, higher and quicker as the pointer closes in. TRACK-PEAK-20261124: the level rises with the
 // cube of the nearness (flat far off, steep over the last few degrees), a hiss under the tick thins as it closes in, and on the
 // source the tick is louder, longer and even (the plot keeps it going for a moment, S47FreeformTerminal::SetProbeHold).
 FProbeLevel O;const float N=FMath::IsFinite(Near)?FMath::Clamp(Near,0.f,1.f):0.f;
 O.Gap=FMath::Lerp(.46,.07,FMath::Pow(double(N),1.6));
 if(N>=1.f){O.Freq=1480.f;O.Dur=bPeak?.040f:.022f;O.Gain=bPeak?.085f:.030f;O.Gap=bPeak?.11:.07;return O;}
 O.Freq=FMath::Lerp(420.f,1350.f,N);O.Dur=.016f;
 O.Gain=bPeak?.012f+.046f*N*N*N:FMath::Lerp(.016f,.028f,N);
 O.Hiss=bPeak?FMath::Lerp(.022f,.008f,N):0.f;
 return O;
}
bool FS47FreeformSession::TerminalOnGlass()const
{const auto View=TerminalView.Pin();return ActiveTerminal>=0&&View.IsValid()&&View->OnGlass()&&M&&M->ModalOpen();}
bool FS47FreeformSession::TerminalWindowRendered()const
{const auto V=TerminalView.Pin();return TerminalOnGlass()&&V->RenderedFrames()>0;}
namespace
{
 // FIX-20261110 (Tom: more feedback and sound on the screens). What the hand hears at a 1986
 // station: the key's own click and the terminal's bell chip answering it, by kind of control
 // (S47FreeformTerminal::SetSound). Quiet: this is heard a thousand times a night.
 void TerminalKey(US47Audio* A,int32 Kind)
 {
  if(!IsValid(A))return;
  if(Kind==4){A->Beep(1900.f,.012f,.025f,0,TEXT("square"));return;}                   // the cursor arrives on a control (critics, 10 Nov: 3.1 kHz for 4 ms was not heard at all)
  // FEEL-TIERS-20261117: the station's no (as the drive check's, a key off or an action refused), and the action's chip once it went
  if(Kind==5||Kind==6){A->Beep(220.f,.12f,.03f);return;}
  if(Kind==7){A->Beep(1320.f,.030f,.040f,0,TEXT("square"));A->Beep(1760.f,.045f,.040f,.045f,TEXT("square"));return;}
  // FIX10-7 (14 Nov): the key's own click is the bundle's (S47UiSound) when it is staged; the chip's answer after it is kept. A
  // knob's detent is mechanical then, not a beep. Without the files, as before.
  namespace U=S47UiSound;
  if(Kind==3){if(!U::Play(A,U::EKind::Detent))A->Beep(2300.f,.007f,.028f,0,TEXT("square"));return;} // a knob's detent
  if(!U::Play(A,Kind==1?U::EKind::Action:Kind==2?U::EKind::Tab:U::EKind::Key))A->Play(TEXT("click"),Kind==1?.42f:.30f,FVector::ZeroVector,Kind==2?1.25f:1.5f);
  if(Kind==1){} // the action's chip comes as kind 7, once it has answered (S47FreeformTerminal::Act)
  else if(Kind==2)A->Beep(990.f,.020f,.030f,.01f,TEXT("square"));                      // a menu line or tab
  else A->Beep(1480.f,.016f,.030f,.01f,TEXT("square"));                                // any other key
 }
 // D45-20261110 (Tom: a sound that says you are getting closer): the tracking plot's search tick, Near 0 far off to 1 on the
 // source. Low and slow far off, higher as the pointer closes in (the plot quickens it); as quiet as a key's detent.
 // TRACK-PEAK-20261124: the levels are FS47FreeformSession::ProbeLevel's (the same numbers at s47.rx.TrackPeak 0 as before).
 void TerminalProbe(US47Audio* A,float Near)
 {
  if(!IsValid(A))return;
  const auto L=FS47FreeformSession::ProbeLevel(Near,FS47FreeformSession::TrackPeak());
  A->Beep(L.Freq,L.Dur,L.Gain,0,TEXT("square"));
  // the band's hiss under the tick, a short grain of the shared noise through a band-pass: it thins out as the + closes in
  if(L.Hiss>0.f&&A->Ctx.IsValid()&&A->SfxBus.IsValid()&&A->NoiseBuffer().IsValid())
  {
   FS47AudioContext::FBatch Batch(*A->Ctx);const double T=A->Ctx->CurrentTime();
   auto N=A->NoiseSrc(false,false);auto Bp=A->Ctx->CreateBiquadFilter();Bp->SetType(TEXT("bandpass"));Bp->Frequency.SetValue(2600);Bp->Q.SetValue(.8);
   auto G=A->Ctx->CreateGain();G->Gain.SetValueAtTime(0,T);G->Gain.LinearRampToValueAtTime(L.Hiss,T+.006);G->Gain.LinearRampToValueAtTime(0,T+.07);
   N->Connect(Bp);Bp->Connect(G);G->Connect(A->SfxBus);N->Start(T);N->Stop(T+.09);
  }
 }
 // A page written to the glass: the short chatter of characters arriving down the line.
 void TerminalPage(US47Audio* A,const FString& Title)
 {
  if(!IsValid(A))return;
  uint32 H=GetTypeHash(Title);
  for(int32 K=0;K<7;++K){H=H*1664525u+1013904223u;A->Beep(900.f+float((H>>16)%1200),.014f,.030f,.028f*K,TEXT("square"));}
 }
}
// N-71 (s47.body.SelfSource): the control room's monitors roll as the player passes them the nights after a taking (0 otherwise)
float FS47FreeformSession::ScreenInterference()const{return FMath::Max3(SkyLevel(),M&&M->Gear?float(FMath::Clamp(M->Gear->Level(),0.,1.)):0.f,float(S47SelfSource::Screens()));}
FS47FreeformSession::FTerminalIdle FS47FreeformSession::TerminalIdle(int32 Screen)const
{
 FTerminalIdle I;if(!Active()||!M||!M->Story||!M->Web)return I;
 const FJob* J=CurrentJob();
 if(Screen==0)
 {
  // per dish: 0 on the line, 1 not answering remotely, 2 moving
  I.Dish.Reserve(M->Web->DishCount());
  for(int32 D=0;D<M->Web->DishCount();++D)I.Dish.Add(M->Web->DishMoving(D)?2:M->Web->DishRemoteAvailable(D)?0:1);
 }
 else if(Screen==1)
 {
  const double Span=S47Signal::FMax-S47Signal::FMin;
  I.Tuned=float((M->Story->Rx.Frequency-S47Signal::FMin)/Span);I.Card=J?float((EffectiveProfile(*J).F-S47Signal::FMin)/Span):-1.f;
  if(J&&J->Stage<EJobStage::Recorded&&J->Elapsed>0&&SourceSeconds()>0)I.Rec=float(FMath::Clamp(J->Elapsed/SourceSeconds(),0.,1.));
 }
 else if(Screen==2){I.Az=float(M->Web->DishAz(0));I.El=float(M->Web->DishEl(0));I.AimAz=float(TargetAz());I.AimEl=float(TargetEl());I.bReady=PointReady();}
 else
 {
  I.bWaiting=CaseAwaitingChoice()>=0||ServiceGuide==1||(Field&&Field->HasArrayFault());
  if(Director)for(const auto& C:Director->PhotoClaims())I.bWaiting|=!C.bPaid;
 }
 return I;
}
void FS47FreeformSession::OpenTerminal(int32 Screen,const FString& Title,TSharedRef<SWidget> Body,bool Live,TSharedPtr<SWidget> KeysTo)
{
 if(!TerminalBegin(Screen,Title))return;
 S47FreeformTerminal::SetClock([this]{return TerminalClock();});S47FreeformTerminal::SetStation(TerminalStation(Screen));S47FreeformTerminal::SetHumScreen(Screen);
 // D81-HEADERS-20261116 (Tom, d81: «har fremdeles ikke de forskjellige headere på PC av samme type og designspråk som SARO RECEIVER»):
 // every Freeform terminal has the receiver's painted header (the dish, its own name large, the address, V4.2 / TERM n / OPR, the date
 // and the array's pointing), and the page's title in the amber box under it
 if(Screen>=0&&Screen<4)S47FreeformTerminal::SetHeader(SNew(SS47RxHeader).Feed(MakeShared<FS47RxFeed>([this,Screen]{return HeaderLive(Screen);})));
 auto Content=S47FreeformTerminal::Frame(Title,Body);
 S47FreeformTerminal::SetClock(nullptr);S47FreeformTerminal::SetStation(FString());S47FreeformTerminal::SetHumScreen(-1);S47FreeformTerminal::SetHeader(nullptr); // the frame keeps its own copy; Story screens show no stale Freeform clock
 TerminalShow(Screen,Content,Live,KeysTo,false);
}
// RX-LOOK-20261113: OpenTerminal's two halves. Begin: the station's sinks, the relay's thump and the page's chatter; false when there
// is no room to show a terminal in. Show: the framed content on the glass (bOwnKeyRow: the frame has its own row of keys).
bool FS47FreeformSession::TerminalBegin(int32 Screen,const FString& Title)
{
 if(!M||!M->UI||!M->Web||!M->Player||!RequirePower())return false;
 const TWeakObjectPtr<US47Main> Main=M;
 const bool bSame=TerminalView.IsValid()&&ActiveTerminal==Screen&&M->ModalOpen();
 S47FreeformTerminal::SetSound([Main](int32 Kind){if(Main.IsValid())TerminalKey(Main->Audio,Kind);});
 S47FreeformTerminal::SetInterference([Main]{return Main.IsValid()&&Main->Freeform?Main->Freeform->ScreenInterference():0.f;});
 S47FreeformTerminal::SetCalm([Main]{return Main.IsValid()&&Main->Flow&&Main->Flow->bCalmFlash;}); // RX-TABS-DUE-20261113: the due tab is held, not pulsed
 S47FreeformTerminal::SetProbeSound([Main](float Near){if(Main.IsValid())TerminalProbe(Main->Audio,Near);});
 S47FreeformTerminal::SetNearness([Main](FVector2D AzEl){return Main.IsValid()&&Main->Freeform?Main->Freeform->AimNearness(AzEl):0.;});
 S47FreeformTerminal::SetProbeHold(TrackPeak()?2.4:0.,ProbeLevel(1.f,true).Gap); // TRACK-PEAK-20261124
 if(!bSame)
 {
  // The set is taken over: the relay behind the glass goes, the coil thumps. D45-20261110: the picture does not open from a
  // line here; the set was already on (PowerOn comes with the supply, FS47FreeformSession::Step).
  if(M->Audio){M->Audio->Play(TEXT("rack_switch"),.34f);M->Audio->Beep(58.f,.42f,.060f,.02f,TEXT("sine"));M->Audio->Beep(116.f,.26f,.026f,.02f,TEXT("sine"));}
 }
 if(Screen>=0&&Screen<4)LastPage[Screen]=Title; // N1110 PC-WORLD-DISPLAY-04
 if(!bSame||Title!=TerminalTitle)++TerminalPageEpoch; // HORROR-CRIT4-20261203 (s47.hive.OpsType): a page opened anew, not a rebuild
 if(Title!=TerminalTitle){TerminalPage(M->Audio,Title);TerminalTitle=Title;}
 return true;
}
void FS47FreeformSession::TerminalShow(int32 Screen,TSharedRef<SWidget> Content,bool Live,TSharedPtr<SWidget> KeysTo,bool bOwnKeyRow)
{
 if(!M||!M->UI||!M->Web||!M->Player)return;
 if(const auto Current=TerminalView.Pin();Current.IsValid()&&ActiveTerminal==Screen&&M->ModalOpen())
 {Current->SetScreen(Content,KeysTo.IsValid()?KeysTo:TSharedPtr<SWidget>(Content),bOwnKeyRow);bTelemetry=Live;return;} // (RX-ACQUIRE-SKY-20261113: the sky chart has the keys first)
 const TWeakObjectPtr<US47Main> Owner=M;
 const auto View=SNew(SS47ScreenView).Screen(Screen).Web(M->Web.Get()).Walker(M->Player.Get()).bUseLeaves(true).OnLeft([Owner,this]
 {if(Owner.IsValid()&&Owner->Freeform.Get()==this&&Owner->UI)Owner->UI->Close();});
 if(!View->OnGlass()){M->UI->Toast(TEXT("The physical workstation display is unavailable."),4);return;}
 View->SetScreen(Content,KeysTo.IsValid()?KeysTo:TSharedPtr<SWidget>(Content),bOwnKeyRow);
 M->UI->Open(View,[Owner,this]
 {
  if(IsEngineExitRequested()||!Owner.IsValid()||Owner->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)||Owner->Freeform.Get()!=this)return;
  if(Owner->Audio){Owner->Audio->ReceiverMonitorOff();Owner->Audio->Play(TEXT("click"),.26f,FVector::ZeroVector,.8f);Owner->Audio->Beep(660.f,.05f,.03f,.02f,TEXT("square"));}
  S47SignalInstrument::Unheard();
  S47FreeformTerminal::SetSound(nullptr);S47FreeformTerminal::SetProbeSound(nullptr);S47FreeformTerminal::SetNearness(nullptr);TerminalTitle.Reset();
  TerminalView.Reset();ActiveTerminal=-1;bTelemetry=false;Changed();
 });
 TerminalView=View;ActiveTerminal=Screen;bTelemetry=Live;
}
FString FS47FreeformSession::TerminalClock()const
{
 // The world's own. For a while after being taken, it stands at the last time the player is sure of (FS47Aftermath).
 const bool bStuck=Aftermath&&Aftermath->PcStuck();
 const double Shown=bStuck?Aftermath->PcShown():WorldClock;
 // CASES-OPS-20261109: as Story's operations system dates its screen (S47Ops, "14-APR-1986 02:16"), the calendar day of the clock shown,
 // which turns at midnight; the shift's day number is on STATION ACCOUNT. Still ends with the clock (S47MenuPointerTest reads it so).
 return TerminalDate(Shown)+TEXT(" ")+FS47FreeformCases::Clock(FMath::Fmod(Shown,86400.));
}
FString FS47FreeformSession::TerminalDate(double AtClock)const
{
 static const TCHAR* const Mon[12]={TEXT("JAN"),TEXT("FEB"),TEXT("MAR"),TEXT("APR"),TEXT("MAY"),TEXT("JUN"),TEXT("JUL"),TEXT("AUG"),TEXT("SEP"),TEXT("OCT"),TEXT("NOV"),TEXT("DEC")};
 const int32 Calendar=FMath::Max(1,int32(FMath::FloorToDouble(FMath::Max(0.,AtClock)/86400.))+1);
 const FDateTime D=DateOfDay(Calendar);
 return FString::Printf(TEXT("%02d-%s-%02d"),D.GetDay(),Mon[FMath::Clamp(D.GetMonth()-1,0,11)],D.GetYear()%100);
}
FString FS47FreeformSession::OpsAccountLine(int32 Budget,int32 Requisition){return FString::Printf(TEXT("BUDGET $%d / REQ $%d"),Budget,Requisition);}
FString FS47FreeformSession::QueueLine(int32 Remaining,int32 Today,int32 Earlier,int32 Rejected)
{
 // CASES-OPS-20261109: one system line; how the queue works is on the SOP card by the terminal (SopCard).
 if(Remaining==0)return Rejected>0?TEXT("QUEUE / NO WORK LEFT / OLD ORIGINALS KEPT, UNPAID / NEW JOBS 08:00"):TEXT("QUEUE / ALL OBSERVING WORK COMPLETE / NEW JOBS 08:00");
 return FString::Printf(TEXT("MORE WORK / %d OPEN TODAY / %d FROM EARLIER / NEW JOBS 08:00"),Today,Earlier);
}
FString FS47FreeformSession::TerminalName(int32 Screen)
{
 // Tom 16 Nov: the header names the terminal: SARO OPS, SARO ARRAY, SARO RECEIVER, SARO TRACKING (the printouts stay SARO OPS)
 return Screen==0?TEXT("SARO ARRAY"):Screen==1?TEXT("SARO RECEIVER"):Screen==2?TEXT("SARO TRACKING"):TEXT("SARO OPS");
}
FString FS47FreeformSession::TerminalStation(int32 Screen)
{
 // One operations system on every SARO terminal: OPS is terminal 1, then the array's, the receiver's and the tracking PC. The night
 // operator is new and has no name on the system yet; Reyes was the operator before (FS47Predecessor), never this one.
 const int32 Term=Screen==3?1:Screen==0?2:Screen==1?3:Screen==2?4:1;
 return FString::Printf(TEXT("%s V4.2  TERM %d  OPR NIGHT"),*TerminalName(Screen),Term);
}
FS47RxLive FS47FreeformSession::HeaderLive(int32 Screen) const
{
 // The receiver's own reading (clock, the array's pointing), with this terminal's name and its "V4.2  TERM n  OPR NIGHT"
 FS47RxLive Look=RxLive();
 Look.Name=TerminalName(Screen);
 Look.Term=TerminalStation(Screen);Look.Term.RemoveFromStart(Look.Name+TEXT(" "));
 return Look;
}
TArray<FString> FS47FreeformSession::TerminalLines(int32 Screen)const
{
 TArray<FString> L;if(!Active()||!M||!M->Story||!M->Web)return L;
 const FJob* J=CurrentJob();const FS47Profile P=J?EffectiveProfile(*J):FS47Profile();
 // N1110 PC-WORLD-DISPLAY-04: what the PC was last left on ("OPS / DAILY WORK" -> "LAST PAGE / DAILY WORK") and what the printer is doing
 const FString PageLine=[this,Screen]{if(Screen<0||Screen>=4||LastPage[Screen].IsEmpty())return FString();const int32 Bar=LastPage[Screen].Find(TEXT(" / "));const FString Name=Bar==INDEX_NONE?LastPage[Screen]:LastPage[Screen].RightChop(Bar+3);return Name.Len()>22?FString():TEXT("LAST PAGE / ")+Name;}();
 const double Paper=PrinterProgress(),Sheet=SheetProgress();
 const FString PrintLine=Paper>=0||Sheet>=0?(FMath::Max(Paper,Sheet)>=1?FString(TEXT("PRINTER / PAPER WAITING")):FString::Printf(TEXT("PRINTER / PRINTING %d%%"),FMath::Clamp(int32(100*FMath::Max(Paper,Sheet)),0,99))):FString();
 if(Screen==0)
 {
  int32 Remote=0;for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))++Remote;
  L={TEXT("SARO ARRAY / STATUS"),FString::Printf(TEXT("REMOTE %02d / %02d"),Remote,M->Web->DishCount()),!bPowerFault?TEXT("FEEDER / SUPPLY NORMAL"):HasPower()?TEXT("FEEDER FAULT / ON GENERATOR"):TEXT("SUPPLY LOST / NO POWER"),Field&&Field->AlarmLive()?(int64(FPlatformTime::Seconds()*2.)%2==0?TEXT("ALARM / ")+Field->AlarmDishes().Last()+TEXT(" STOPPED"):FString(TEXT(" "))):Field&&Field->HasArrayFault()?Field->ServiceDishId()+TEXT(" / NEEDS REPAIR"):TEXT("ARRAY / NO FAULT"),MaintenanceLine(),TEXT("REPAIRS: MOVEMENT TEST FIRST")};if(!PageLine.IsEmpty())L.Add(PageLine); // D45-20261110: the open faults and the next one, from across the room
 }
 else if(Screen==1)
 {
  // D45-20261110: the array's state where the printer tray's static line was, so the line count stays the same
  // GAMEPLAY-LOOP-01 (Tom, 12 November): an unusual take says ANOMALY DETECTED on the receiver's glass, from the tuned card until the
  // reel deck has heard it, in the array line's place (the same count of lines).
  // Tom 15 Nov: not at once: ANALYSING (with dots) first, then ANOMALY DETECTED blinking, then steady (AnomalyShow)
  const EAnomalyShow Odd=AnomalyShow();
  const FString Array=Odd==EAnomalyShow::Analysing?FString(TEXT("ANALYSING"))+FString::ChrN(int32(AnomalyAge*2.)%4,TEXT('.')):Odd==EAnomalyShow::BlinkOff?FString(TEXT(" ")):Odd!=EAnomalyShow::None?FString(TEXT("ANOMALY DETECTED")):!J?FString(TEXT("ARRAY / NO JOB")):PointReady()?FString(Settle>=1?TEXT("ARRAY / LOCKED"):TEXT("ARRAY / SETTLING")):J->Stage==EJobStage::New?FString(TEXT("ARRAY / NOT POINTED")):FString(TEXT("ARRAY / SLEWING"));
  L={TEXT("RX BANK 3 / RECEIVER"),J?J->Id:TEXT("NO JOB SELECTED"),FString::Printf(TEXT("F %.3f MHz"),M->Story->Rx.Frequency),FString::Printf(TEXT("GAIN %.0f / BW %.0f"),M->Story->Rx.Gain,M->Story->Rx.Bandwidth),(SourceFound()?FString::Printf(TEXT("CARD %.3f / AZ %.1f"),P.F,(P.Az[0]+P.Az[1])*.5):FString::Printf(TEXT("CARD %.3f / AZ ---"),P.F)),J?FString::Printf(TEXT("REC %.1f / %.1f s / %d%%"),J->Elapsed,SourceSeconds(),SourceSeconds()>0?FMath::Clamp(int32(100*J->Elapsed/SourceSeconds()),0,100):0):FString(),Array};
 }
 else if(Screen==2)
 {
  // TOM-TRACK-20261117: the idle glass gives the source's figures only once found (OpenTracking's rule)
  L={TEXT("TRACKING / POINTING"),J?J->Id:TEXT("NO JOB SELECTED"),SourceFound()?FString::Printf(TEXT("TARGET AZ %.1f EL %.1f"),TargetAz(),TargetEl()):FString(TEXT("TARGET AZ --- EL ---")),FString::Printf(TEXT("ACTUAL AZ %.1f EL %.1f"),M->Web->DishAz(0),M->Web->DishEl(0)),PointReady()?TEXT("ARRAY / ON TARGET"):TEXT("WAIT / TURNING OR FAULT"),TEXT("POINT AT THE SOURCE TO START"),PageLine.IsEmpty()?FString(TEXT("LET THE ARRAY SETTLE FIRST")):PageLine};
 }
 else
 {
  L={FString::Printf(TEXT("SARO OPS / DAY %02d"),DayNumber),OpsAccountLine(Cash,Loan),TEXT("DAILY OBSERVING QUEUE")};
  // To be seen from across the room: it is only ever on the glass when it is wrong.
  if(Aftermath&&Aftermath->PcStuck())L.Insert(FString::Printf(TEXT("SYSTEM CLOCK %s"),*FS47FreeformCases::Clock(FMath::Fmod(Aftermath->PcShown(),86400.))),1);
  for(const auto& W:Work)if(W.Stage!=EJobStage::Filed&&L.Num()<6)L.Add(W.Id+FString::Printf(TEXT(" / SRC%d %s"),W.Source,W.Stage==EJobStage::Filed?TEXT("FILED"):TEXT("OPEN")));
  L.Add(ServiceGuide==1?TEXT("WORK ORDER OPEN / ARRAY (LEFT PC)"):TEXT("MAINTENANCE / AT ARRAY (LEFT PC)"));L.Add(PrintLine.IsEmpty()?FString(TEXT("ORIGINALS / RECORDS")):PrintLine); // D45-20261110: work orders are issued and signed there
 }
 if(Screen>=0&&Screen<=2)L.Add(FString::Printf(TEXT("ARRAY %d/27 / RATE %.0f%% / %s"),AvailableDishCount(),100*ArrayMeasurementRate(),AvailableDishCount()<(Field&&Field->ArrayWear().bActive?FS47ArrayWear::MinDishes:24)?TEXT("BLOCKED - REPAIR"):AvailableDishCount()<27?(Field&&Field->ArrayWear().DownCount()>0?TEXT("WORN"):TEXT("DEGRADED")):TEXT("FULL")));
 if(const FString NextLine=TerminalNextLine(Objective(),Screen);!NextLine.IsEmpty())L.Insert(NextLine,1);
 return L;
}
// What the room can read from across the floor. Cut from the HUD's own objective, so the glass and the HUD cannot
// disagree. Says nothing rather than something cut in half.
FString FS47FreeformSession::TerminalNextLine(const FString& Text,int32 Screen)
{
 // "NEXT / " and this much is what stays clear of the curved edge of the glass at the screens' text size.
 static constexpr int32 MaxWhere=31;
 FString From=Text;
 if(From.StartsWith(TEXT("FIRST SHIFT "))){const int32 Bar=From.Find(TEXT(" / "));if(Bar!=INDEX_NONE)From=From.RightChop(Bar+3);}
 // The place stands before the first ": " or ". ". "19:20" is neither.
 const int32 Colon=From.Find(TEXT(": ")),Period=From.Find(TEXT(". "));
 const int32 Cut=Colon==INDEX_NONE?Period:Period==INDEX_NONE?Colon:FMath::Min(Colon,Period);
 FString Where=(Cut==INDEX_NONE?From:From.Left(Cut)).ToUpper();
 Where.RemoveFromEnd(TEXT("."));
 if(Where.IsEmpty()||Where.StartsWith(TEXT("PAUSE MENU")))return FString();
 if(Where.StartsWith(TEXT("ARRAY "))&&Where.Contains(TEXT("BLOCKED")))Where=TEXT("ARRAY (LEFT PC)");
 else if(Where.StartsWith(TEXT("EVENING OBSERVATION / ")))Where=Where.RightChop(22);
 else if(Where.StartsWith(TEXT("NIGHT WATCH / ")))Where=Where.RightChop(14); // LOOP-NIGHT-WATCH-20261113
 static const TCHAR* const Own[4]={TEXT("ARRAY"),TEXT("RECEIVER (CENTRE PC)"),TEXT("TRACKING (RIGHT PC)"),TEXT("OPS")};
 if(Screen>=0&&Screen<4&&Where.StartsWith(Own[Screen]))return TEXT("NEXT / USE THIS PC");
 while(Where.Len()>MaxWhere)
 {
  const int32 Bar=Where.Find(TEXT(" / "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);
  if(Bar==INDEX_NONE)return FString();
  Where=Where.Left(Bar);
 }
 return Where.IsEmpty()?FString():TEXT("NEXT / ")+Where;
}
// The older-measurement record at the east wing's calibration bench. Only reads what is retained; alters and pays nothing.
FString FS47FreeformSession::MeasurementRecord()const
{
 const auto IsBaseline=[](const FJob& J){return J.Id.Contains(TEXT("-REFERENCE-"));};
 const auto& Runs=FS47Observing::Runs();
 int32 Originals=0,Baselines=0;FString Rows;
 for(int32 I=Work.Num()-1;I>=0;--I)
 {
  const FJob& J=Work[I];if(J.Stage!=EJobStage::Filed||J.bDuplicateRejected)continue;
  if(IsBaseline(J))++Baselines;
  if(++Originals<=3)Rows+=FString::Printf(TEXT("\nDAY %02d / %s / %s%s"),J.Day,*J.Id,Runs.IsValidIndex(J.Source)?Runs[J.Source].Source:TEXT("UNKNOWN SOURCE"),IsBaseline(J)?TEXT(" / BASELINE"):TEXT(""));
 }
 FString Record=FString::Printf(TEXT("OLDER MEASUREMENTS / %d FILED ORIGINALS / %d REFERENCE BASELINES"),Originals,Baselines)+Rows;
 if(Baselines==0)Record+=TEXT("\nNo reference baseline kept yet. Once the day's paid work is done, OPS / DAILY WORK offers a reference check (no pay).");
 return Record;
}
// ---- CASES-OPS-20261109: the procedure card by the OPS terminal ----------------------------------------------------------------
// What the OPS screens used to explain in prose is typed on a card taped to the desk beside the terminal, for the player to read when
// they want it; the screens keep to short system lines. A thin card built at run time (as FS47LeftGear builds its gear), beside the
// terminal's own box, and an interactable of its own: read it (the document) or look at it.
FS47Doc FS47FreeformSession::SopCard()
{
 FS47Doc D;D.Id=TEXT("freeform-ops-sop");D.Title=TEXT("SOP card: the OPS terminal");D.Kind=TEXT("typed");D.Stamp=TEXT("SARO / SOP 4");
 D.Page=TEXT("SARO / STANDING OPERATING PROCEDURE\nOPS TERMINAL (TERM 1)\n\n")
  TEXT("1. 08:00 each morning the system issues three observing jobs for that evening. The third is a choice of two sources.\n")
  TEXT("2. DAILY WORK: select the job. TRACKING (right PC) points the array, RECEIVER (centre PC) finds the source on its sky chart (ACQUIRE), tunes (TUNE) and records, the PRINTER gives the original. Register the result here; file its packet in the binder in the records room.\n") // RX-ACQUIRE-SKY-20261113
  TEXT("3. Finish a recording or a control before you switch jobs. Unfinished jobs keep. They pay in full on their day and the next, then less.\n")
  TEXT("4. EARLIER WORK shows what is done and what is carried over. RECORDS keeps originals, field findings, service and closed cases. Read only.\n")
  TEXT("5. An unusual original is never registered on its own. Retain it on the receiver's RECORD tab with its 8-second station reference, compare the two at the reel deck (wall table), mark the extra ticks and RETAIN; the NEXT line gives each step. Registered, it opens a case on CASE BOARD; if the packet's last page is an OFF-BEAM BEARING, its circle is on your map. Payment follows the filing in the records-room binder.\n") // D45-20261110, RX-ANOMALY-FLOW-20261113
  TEXT("6. A quiet internal reference does not prove a sky source. Only a directional or independent control rules an explanation out.\n")
  TEXT("7. CASE BOARD. A trial case closes when your tests rule out all but one explanation; the records reply comes at once. An assessment can be filed when you choose; its reply prints on the telex next morning. Every test registered prints a result sheet: collect it at the printer.\n")
  TEXT("8. TELEX (by the corridor door). Replies and Dr. Ward's receipts print there. Tear them off at the machine; they go in the tray here. Send night logs from OVERVIEW.\n")
  TEXT("9. Queue empty: an optional reference check keeps a fresh baseline. No payment.\n")
  TEXT("10. OVERVIEW is the main menu. ESC leaves the terminal.\n\n")
  TEXT("Do not write on this card. - D.");
 D.Transcript=D.Page;return D;
}
void FS47FreeformSession::StepSopCard()
{
 if(!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!IsValid(M->Inter))return;
 if(SopScene.Get()==M->Web.Get()&&SopProp.IsValid())
 {
  // Put back after a Stop (StopSopCard): the Web's own area visibility is left to it.
  if(SopProp->bHiddenInGame){SopProp->SetHiddenInGame(false);SopProp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);}
  return;
 }
 SopProp.Reset();
 const FS47WebItem* Item=M->Web->Item(TEXT("opsTerminal"));const int32 Root=M->Web->Handle(TEXT("room.group"));
 if(!Item||!Item->bBox||Root<0)return; // no terminal box in this scene: nothing to tape the card beside
 auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));if(!Box||!Base)return;
 auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.78f,.74f,.6f));Mat->SetScalarParameterValue(TEXT("Roughness"),.9f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
 auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),TEXT("ff:opsSop"));C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Box);C->SetMaterial(0,Mat);C->SetCastShadow(false);
 C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
 // Flat on the desk at the terminal's side (three's metres: x, y up, z), a card 12 by 17 cm. SEE IN THE GAME: the side may be the
 // wrong one for the desk in this room; the card is placed from the terminal's own box, never from a fixed world position.
 const FVector Mid=(Item->Min+Item->Max)*.5;const FVector At(Mid.X,Item->Min.Y+.003,Item->Min.Z-.13);
 C->SetWorldLocation(S47Three::ToUE(At));C->SetWorldRotation(FRotator(0,8,0));C->SetWorldScale3D(FVector(.12,.17,.004));
 C->RegisterComponent();
 const int32 Node=M->Web->AdoptNode(C,Root,TEXT("ff:opsSop"));if(Node<0){C->DestroyComponent();return;}
 SopProp=C;SopScene=M->Web;
 // By the owner, never the session: the registry outlives a session, and outside Freeform the card says and does nothing.
 const TWeakObjectPtr<US47Main> Owner=M;
 FS47Interactable I;I.Id=TEXT("ff:opsSop");I.Object=M->Web->ObjAt(Node);I.Range=2.4;
 I.Label=[Owner]{return Owner.IsValid()&&Owner->Freeform&&Owner->Freeform->Active()?FString(TEXT("Read the OPS procedure card")):FString();};
 I.Use=[Owner]{if(Owner.IsValid()&&Owner->Freeform&&Owner->Freeform->Active()&&Owner->UI)Owner->UI->Document(FS47FreeformSession::SopCard());};
 I.Examine=[]{return FString(TEXT("A typed card taped to the desk by the terminal. STANDING OPERATING PROCEDURE, initialled D."));};
 M->Inter->Add(I);M->Web->MarkUsable(Node,I.Id);
}
void FS47FreeformSession::StopSopCard()
{
 if(SopProp.IsValid()&&!IsEngineExitRequested()&&!IsGarbageCollecting()){SopProp->SetHiddenInGame(true);SopProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
}
