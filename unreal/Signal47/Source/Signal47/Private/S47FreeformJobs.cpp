#include "S47FreeformJobs.h"
#include "S47LoopLedger.h"
#include "S47Freeform.h"
#include "S47Observing.h"
#include "S47Json.h"
#include "S47SkySphere.h"
#include "HAL/IConsoleManager.h"

namespace
{
 // Retain the four existing measured-source identities and their recorded audio.
 // Small receiver/pointing variants stay inside each authored acquisition window.
 // These are fictional observing cards, not an astronomical ephemeris solver.
 struct FSourceRule
 {
  double AzOffsets[3],ElOffsets[3],FrequencyOffsets[3],Seconds[3];
  int32 StartMinute,MinuteSpread;
  FS47FreeformJobs::EControl Control;
  // LOOP-NIGHT-WATCH-20261113 (→ M1, M7; Tom 13 November, after the critics): the first shift's own times, kept for day 1 (the
  // first night's script, S47FirstDay, and a Story night, which is day 1), while StartMinute and MinuteSpread are every later day's.
  int32 FirstMinute,FirstSpread;
 };
 // From day 2 the two early cards come up together, the pointing cross at 19:00 and the pulsar at about 19:30 (suggested 19:50 to
 // 20:10, its source up half an hour before), and the third card (WeekSource) is the night watch: suggested 01:45 to 02:15, so that
 // its source is up between 01:15 and 01:45 and it is worked at SARO into the two o'clock hour. Minutes past midnight run on past
 // 24*60 here, on the shift's clock (FCard::SuggestedClock keeps the clock of day).
 const FSourceRule Rules[4]={
  {{-2,0,2},{-1,0,1},{-.005,0,.005},{12,14,16},19*60,20,FS47FreeformJobs::EControl::PointingCross,19*60,20},
  {{-2,0,2},{-1,0,1},{-.005,0,.005},{18,18,18},20*60,10,FS47FreeformJobs::EControl::PulsarTiming,19*60+50,25},
  {{-2,0,2},{-1,0,1},{-.003,0,.003},{18,20,22},26*60,15,FS47FreeformJobs::EControl::InternalReference,20*60+45,25},
  {{-2,0,2},{-1,0,1},{-.005,0,.005},{14,16,18},26*60,15,FS47FreeformJobs::EControl::InternalReference,22*60+5,25}
 };
 // TUNE-VARIETY-20261124 (Tom 24 Nov: "make the tuning signals look different every time"): with s47.rx.TuneVariety a new card's
 // frequency is moved off the source's usual channel, from a stream of its own (so the card's other figures are drawn as before),
 // by at least the near and at most the far figure, either way (lower, upper). The ranges keep each kind inside the receiver's dial,
 // the continuum clear of the hydrogen line and the 1420.11 relay, and the hydrogen line on the line (a Doppler shift of some km/s).
 struct FTuneShift { double Near,Lower,Upper; };
 const FTuneShift TuneShifts[4]={{.03,.20,.12},{.03,.08,.25},{.015,.07,.07},{.03,.20,.12}};
 TAutoConsoleVariable<int32> CVarTuneVariety(TEXT("s47.rx.TuneVariety"),1,
  TEXT("TUNE-VARIETY-20261124: 1 (default, Tom 24 Nov): every new card has its own frequency off the source's usual channel (saved with the card), and the TUNE page draws its own signal for the job: the source kind's shape, where the peak stands in the zoom, its width and strength, a weaker lobe, the drift, the noise floor and spurs, all fixed per job. 0: the cards and the TUNE zoom as before."));
 // Explicit integer mixing: no GetTypeHash implementation/order dependency.
 uint32 Mix(uint32 V)
 {V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 FRandomStream Stream(int32 Seed,int32 Day,int32 Slot,int32 Source)
 {return FRandomStream(int32(Mix(uint32(Seed)^Mix(uint32(Day))^Mix(uint32(Slot)+0x4a4f4253u)^Mix(uint32(Source)+0x5341524fu))));}
 bool Same(const FS47FreeformJobs::FCard& A,const FS47FreeformJobs::FCard& B)
 {
  return A.Day==B.Day&&A.Slot==B.Slot&&A.Source==B.Source&&A.El==B.El&&A.Seconds==B.Seconds&&A.SuggestedClock==B.SuggestedClock&&A.Control==B.Control&&
   A.Receiver.Card==B.Receiver.Card&&A.Receiver.F==B.Receiver.F&&A.Receiver.Az[0]==B.Receiver.Az[0]&&A.Receiver.Az[1]==B.Receiver.Az[1]&&
   A.Receiver.Gain[0]==B.Receiver.Gain[0]&&A.Receiver.Gain[1]==B.Receiver.Gain[1]&&A.Receiver.Bw[0]==B.Receiver.Bw[0]&&A.Receiver.Bw[1]==B.Receiver.Bw[1];
 }
}
namespace
{
 TAutoConsoleVariable<int32> CVarDayWork(TEXT("s47.jobs.DayWork"),1,
  TEXT("DAY-WORK-20261124: 1 (default): from day 2 the first two cards open by day, each as soon as its source is up (18 degrees high, in the console's azimuth range, clear of the Sun), from the late morning and the afternoon; the night card keeps its hours. Same cards and pay. 0: every card from 19:00 as before."));
}
bool FS47FreeformJobs::DayWork(){return CVarDayWork.GetValueOnAnyThread()!=0;}
namespace
{
 TAutoConsoleVariable<int32> CVarDayWorkMore(TEXT("s47.loop.DayWorkMore"),1,
  TEXT("DAY-WORK-MORE-20261125 (Tom 25 Nov): 1 (default): from day 2 a day has 5 to 7 cards (7 rare, fixed by the seed and the day): the three as before and day surveys (hydrogen-line strips) opening from 08:00 through the day, so there is work from waking; the day's card pay is split over its cards, so a week pays as before. 0: three cards a day as before."));
}
bool FS47FreeformJobs::DayWorkMore(){return CVarDayWorkMore.GetValueOnAnyThread()!=0;}
int32 FS47FreeformJobs::DayCountFor(int32 Seed,int32 Day,bool bMore)
{
 if(!bMore||Day<2)return DailyCount;
 // 5 (45 %), 6 (40 %), 7 (15 %): about 5.7 cards a day (review 25 Nov: no day of four, its one survey left an 8 h wait)
 FRandomStream R(int32(Mix(uint32(Seed)^0x44415953u)^Mix(uint32(Day)+0x4d4f5245u)));
 const float U=R.FRand();
 return U<.45f?5:U<.85f?6:7;
}
void FS47FreeformJobs::DaySurveyPlan(int32 Seed,int32 Day,TArray<double>& Opens,TArray<double>* Fixed,double* Widest)
{
 // DAY-WORK-MORE-20261125 (review): the day's fixed openings between 08:00 and 19:00 (the two early cards' by day, OpensAt; an evening
 // one is past it) cut the day into stretches. The first survey stands at 08:00; each further one goes, in turn, to the stretch whose
 // widest gap is widest now (the earlier on a tie), and a stretch's surveys stand evenly in it. So the longest wait from 08:00 to 19:00
 // over all the day's cards is as short as the count allows.
 Opens.Reset();if(Fixed)Fixed->Reset();if(Widest)*Widest=0;
 const int32 Extra=DayCountFor(Seed,Day,true)-DailyCount;
 if(Extra<=0)return;
 TArray<double> Cut;
 for(int32 Slot=0;Slot<2;++Slot){const double Up=OpensAt(Make(Seed,Day,Slot));if(Up>DaySurveyFrom&&Up<DaySurveyUntil)Cut.Add(Up);}
 Cut.Sort();if(Fixed)*Fixed=Cut;
 TArray<double> From,To;TArray<int32> In;double Was=DaySurveyFrom;
 for(double C:Cut){if(C>Was){From.Add(Was);To.Add(C);In.Add(0);}Was=FMath::Max(Was,C);}
 if(DaySurveyUntil>Was){From.Add(Was);To.Add(DaySurveyUntil);In.Add(0);}
 if(From.IsEmpty())return;
 // the first stretch starts with the 08:00 survey: its gaps are its length over (its surveys + 1) counting that one as its start
 const auto Gap=[&](int32 I){return(To[I]-From[I])/double(In[I]+1);};
 for(int32 K=1;K<Extra;++K)
 {
  int32 Best=0;for(int32 I=1;I<From.Num();++I)if(Gap(I)>Gap(Best)+1e-6)Best=I;
  ++In[Best];
 }
 Opens.Add(DaySurveyFrom);
 for(int32 I=0;I<From.Num();++I)for(int32 J=1;J<=In[I];++J)Opens.Add(From[I]+(To[I]-From[I])*double(J)/double(In[I]+1));
 Opens.Sort();
 if(Widest){double W=0;for(int32 I=0;I<From.Num();++I)W=FMath::Max(W,Gap(I));*Widest=W;}
}
double FS47FreeformJobs::DaySurveyOpens(int32 Seed,int32 Day,int32 Slot)
{
 TArray<double> Plan;DaySurveyPlan(Seed,Day,Plan);
 if(Plan.IsEmpty())return DaySurveyFrom;
 const int32 K=FMath::Clamp(Slot-DailyCount,0,Plan.Num()-1);
 // review 25 Nov (engine self-test d211): no jitter; two neighbours moved apart by it stretched the plan's widest gap by up to 15 min.
 // Only the five-minute step: each opening within 2.5 min of the plan, a gap within 5 min of it.
 return FMath::Clamp(FMath::RoundToDouble(Plan[K]/300.)*300.,DaySurveyFrom,DaySurveyUntil-OpenLead);
}
int32 FS47FreeformJobs::SharePay(int32 Pay,int32 Slot,int32 DayCards)
{
 if(DayCards<=DailyCount||Pay<=0)return Pay;
 // the day's three cards' worth laid out over its cards in whole dollars: card S has [S, S+1) of it
 const int64 S=FMath::Clamp(Slot,0,DayCards-1),Worth=int64(Pay)*DailyCount;
 // REVIEW5-20261125: never under $1 for a card that pays (Pay 2 over 7 cards gave slot 0 nothing); only a day whose three cards'
 // worth is less than its count of cards (Pay 1, or 2 over 7) pays a little more than three cards did
 return FMath::Max(1,int32((S+1)*Worth/DayCards-S*Worth/DayCards));
}
bool FS47FreeformJobs::SourceSky(int32 Source,int32 Day,double DayClock,double& Az,double& El,double& FromSun)
{
 Az=El=FromSun=0;
 for(const S47SkySphere::FKnown& K:S47SkySphere::Known)
 {
  if(K.Run!=Source)continue;
  double Ra=K.RaDeg,Dec=K.DecDeg;S47SkySphere::FromJ2000(Ra,Dec);
  // Freeform's calendar: Monday 28 April 1986 is day 1 (S47GameStyle::GameDate); JulianDay counts a day past the month's end on
  const int32 Date=28+FMath::Max(1,Day)-1;
  const double Lst=S47SkySphere::LstOf(1986,4,Date,DayClock);
  const FVector2D AzEl=S47SkySphere::RaDecToAzEl(Ra,Dec,Lst);Az=AzEl.X;El=AzEl.Y;
  // the Sun of date, to a fraction of a degree (the almanac's low-precision rule)
  const double N=S47SkySphere::JulianDay(1986,4,Date)+(DayClock+S47SkySphere::UtcBehindHours*3600.)/86400.-2451545.;
  const double G=FMath::DegreesToRadians(357.528+.9856003*N);
  const double Lam=FMath::DegreesToRadians(280.460+.9856474*N+1.915*FMath::Sin(G)+.020*FMath::Sin(2*G)),Eps=FMath::DegreesToRadians(23.439-.0000004*N);
  const double SunRa=FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(Eps)*FMath::Sin(Lam),FMath::Cos(Lam))),SunDec=FMath::RadiansToDegrees(FMath::Asin(FMath::Sin(Eps)*FMath::Sin(Lam)));
  const double Dot=FVector::DotProduct(S47SkySphere::Dir(Ra,Dec),S47SkySphere::Dir(SunRa,SunDec));
  FromSun=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot,-1.,1.)));
  return true;
 }
 return false;
}
bool FS47FreeformJobs::SourceUp(int32 Source,int32 Day,double DayClock)
{
 double Az=0,El=0,Sun=0;
 return SourceSky(Source,Day,DayClock,Az,El,Sun)&&El>=FS47SkyAcquire::ElMin&&Az>=FS47SkyAcquire::AzMin&&Az<=FS47SkyAcquire::AzMax&&Sun>=SunClear;
}
double FS47FreeformJobs::DayWorkUp(int32 Day,int32 Slot,int32 Source,double Latest)
{
 const double From=DayTarget(Slot);
 if(Day<2||From<0||!FMath::IsFinite(Latest))return -1;
 // REVIEW2-20261124: the sky's answer depends on these four only, so it is worked out once per card and day (EveningUp, OpensAt and
 // the card texts ask it many times a frame); a small cache of its own per thread, emptied when it grows
 thread_local TMap<uint64,double> Cache;
 const int64 L=int64(FMath::RoundToDouble(Latest));
 const bool bKeyed=Day<(1<<24)&&Slot>=0&&Slot<16&&Source>=0&&Source<16&&L>=0&&L<=int64(MAX_uint32)&&double(L)==Latest; // (whole seconds, as the cards have them)
 const uint64 Id=(uint64(uint32(Day))<<40)|(uint64(Slot)<<36)|(uint64(Source)<<32)|uint64(uint32(L));
 if(const double* Was=bKeyed?Cache.Find(Id):nullptr)return *Was;
 double Up=-1;
 for(double T=From;T<FMath::Min(Latest,20*3600.);T+=5*60.)if(SourceUp(Source,Day,T)){Up=T;break;}
 if(bKeyed){if(Cache.Num()>512)Cache.Reset();Cache.Add(Id,Up);}
 return Up;
}
double FS47FreeformJobs::OpensAt(const FCard& C)
{
 if(DaySurvey(C))return C.SuggestedClock-OpenLead; // DAY-WORK-MORE-20261125: a day survey opens at its own hour, by day
 const double Old=FMath::Max(19*3600.,ShiftClock(C.SuggestedClock)-OpenLead);
 if(C.Day<2||NightWatch(C)||!DayWork())return Old;
 const double Day=DayWorkUp(C.Day,C.Slot,C.Source,Old);
 return Day>=0?Day:Old;
}
double FS47FreeformJobs::ShownSuggested(const FCard& C)
{
 if(DaySurvey(C))return C.SuggestedClock;
 const double Old=FMath::Max(19*3600.,ShiftClock(C.SuggestedClock)-OpenLead),Up=OpensAt(C);
 return Up<Old?Up+OpenLead:C.SuggestedClock;
}
FString FS47FreeformJobs::Restamp(const FString& Text,double Clock)
{
 const int32 At=Text.Find(TEXT("SUGGESTED "),ESearchCase::CaseSensitive);
 if(At==INDEX_NONE||!FMath::IsFinite(Clock)||Text.Len()<At+15||Text[At+12]!=TEXT(':'))return Text;
 const int32 Of=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.)/60.);
 return Text.Left(At+10)+FString::Printf(TEXT("%02d:%02d"),Of/60,Of%60)+Text.Mid(At+15);
}
FString FS47FreeformJobs::ControlText(EControl Control)
{
 switch(Control)
 {
 case EControl::PointingCross:return TEXT("Five-point physical pointing cross; preserve its measured chart.");
 // LOOP-LEDGER-20261120: RETAIN TAKE refuses a routine take (FS47FreeformSession::RetainTake): the cards say it only for ANOMALY DETECTED
 case EControl::PulsarTiming:if(S47LoopLedger::On())return S47LoopLedger::PulsarControl();
  if(FS47FreeformSession::DeckDecides())return TEXT("If the receiver says ANOMALY DETECTED: the take is kept by itself; compare it with the 1.18791 s reference at the reel deck, mark the extra ticks and press RETAIN."); // review 24 Nov (s47.loop.DeckDecides)
  return TEXT("RETAIN TAKE on the RECEIVER RECORD tab, then compare it with the 1.18791 s reference at the reel deck and mark the extra ticks."); // (review 14 Nov: the take is retained first; the ticks are found at the deck)
 default:if(S47LoopLedger::On())return S47LoopLedger::ReferenceControl();
  if(FS47FreeformSession::DeckDecides())return TEXT("If the receiver says ANOMALY DETECTED: the take and its reference are kept by themselves; compare them at the reel deck, mark what differs and press RETAIN."); // review 24 Nov
  return TEXT("Keep the original: RETAIN TAKE on the RECEIVER RECORD tab, then compare it with the station reference at the reel deck and mark what differs.");
 }
}
bool FS47FreeformJobs::TuneVariety(){return CVarTuneVariety.GetValueOnGameThread()!=0;}
double FS47FreeformJobs::MaxTuneShift(int32 Source){const auto& T=TuneShifts[FMath::Clamp(Source,0,3)];return FMath::Max(T.Lower,T.Upper);}
double FS47FreeformJobs::TuneShift(int32 Seed,int32 Day,int32 Slot,int32 Source)
{
 const auto& T=TuneShifts[FMath::Clamp(Source,0,3)];
 FRandomStream R(int32(Mix(uint32(Seed)^0x54554e45u)^Mix(uint32(Day)+0x56415259u)^Mix(uint32(Slot)+0x53484654u)^Mix(uint32(Source)+0x4b494e44u)));
 const bool bUp=R.FRand()<T.Upper/(T.Lower+T.Upper);
 const double Off=FMath::RoundToDouble(1000.*FMath::Lerp(T.Near,bUp?T.Upper:T.Lower,double(R.FRand())))/1000.;
 return bUp?Off:-Off;
}
FS47FreeformJobs::FCard FS47FreeformJobs::Make(int32 Seed,int32 Day,int32 Slot,int32 Source){return MakeWith(Seed,Day,Slot,Source,TuneVariety());}
FS47FreeformJobs::FCard FS47FreeformJobs::MakeWith(int32 Seed,int32 Day,int32 Slot,int32 Source,bool bTuneVariety)
{
 FCard Out;Out.Day=FMath::Max(1,Day);Out.Slot=FMath::Clamp(Slot,0,MaxDaily-1);
 // M7-SPREAD-20261113 (M7): the third card's survey by the week, not the day: a week of hydrogen drift, then a week of Virgo A,
 // which the game's seed starts on; the OPS choice (ChooseThird) still swaps it for the day.
 Out.Source=Out.Slot<2?Out.Slot:DaySurvey(Out)?2:(Source==2||Source==3?Source:WeekSource(Seed,Out.Day)); // DAY-WORK-MORE-20261125: a day survey is a hydrogen strip
 const auto& Run=FS47Observing::Runs()[Out.Source];const auto& Rule=Rules[Out.Source];
 auto Random=Stream(Seed,Out.Day,Out.Slot,Out.Source);Out.Receiver=Run.P;
 auto& P=Out.Receiver;
 const double Az=(P.Az[0]+P.Az[1])*.5+Rule.AzOffsets[Random.RandRange(0,2)];
 P.Az[0]=Az-1.5;P.Az[1]=Az+1.5;
 Out.El=Run.El+Rule.ElOffsets[Random.RandRange(0,2)];
 P.F+=Rule.FrequencyOffsets[Random.RandRange(0,2)];
 if(bTuneVariety)
 {
  // TUNE-VARIETY-20261124: the card's own channel, on the dial's .001 MHz steps, and never one that reads 47
  P.F=FMath::RoundToDouble((P.F+TuneShift(Seed,Out.Day,Out.Slot,Out.Source))*1000.)/1000.;
  for(int32 Step=0;Step<20&&FString::Printf(TEXT("%.3f"),P.F).Contains(TEXT("47"));++Step)P.F=FMath::RoundToDouble((P.F+.001)*1000.)/1000.;
 }
 // Two legal tuning windows per source alter the receiver operation, while all
 // midpoint knob settings remain on integer gain/bandwidth and .001 MHz steps.
 const double G0=P.Gain[0],G1=P.Gain[1],B0=P.Bw[0],B1=P.Bw[1];
 if(Random.RandRange(0,1)==0)P.Gain[1]=FMath::FloorToDouble((G0+G1)*.5);
 else P.Gain[0]=FMath::CeilToDouble((G0+G1)*.5);
 if(Random.RandRange(0,1)==0)P.Bw[1]=FMath::FloorToDouble((B0+B1)*.5);
 else P.Bw[0]=FMath::CeilToDouble((B0+B1)*.5);
 Out.Seconds=Rule.Seconds[Random.RandRange(0,2)];Out.Control=Rule.Control;
 const bool bFirst=Out.Day<=1;
 const int32 Spread=bFirst?Rule.FirstSpread:Rule.MinuteSpread;
 const int32 Minute=(bFirst?Rule.FirstMinute:Rule.StartMinute)+Random.RandRange(-Spread/5,Spread/5)*5,OfDay=Minute%(24*60);
 Out.SuggestedClock=OfDay*60.;
 if(DaySurvey(Out))Out.SuggestedClock=DaySurveyOpens(Seed,Out.Day,Out.Slot)+OpenLead; // DAY-WORK-MORE-20261125 (the stream drawn as for any card)
 P.Stage=FString::Printf(TEXT("FREEFORM D%02d / JOB %d"),Out.Day,Out.Slot+1);
 const int32 ShownOf=int32(FMath::Fmod(ShownSuggested(Out),86400.)/60.); // DAY-WORK-20261124: the hour the card shows follows its opening
 P.Action=TEXT("START RECORDING");
 P.Card=FString::Printf(TEXT("SARO / D%02d OBSERVATION %d / %s\n%sSUGGESTED %02d:%02d / FULL PAY FOR TWO DAYS\nF %.3f MHz / AZ %.1f / EL %.1f\nGAIN %.0f-%.0f / BW %.0f-%.0f kHz\nINTEGRATION %.0f s\n%s"),Out.Day,Out.Slot+1,Run.Source,NightWatch(Out)?TEXT("NIGHT WATCH / "):DaySurvey(Out)?TEXT("DAY SURVEY / "):TEXT(""),ShownOf/60,ShownOf%60,P.F,Az,Out.El,P.Gain[0],P.Gain[1],P.Bw[0],P.Bw[1],Out.Seconds,*ControlText(Out.Control));
 if(Out.Slot==2&&S47LoopLedger::On())if(const FString Choice=S47LoopLedger::NightCardLine(Out.Source,Out.Day);!Choice.IsEmpty())P.Card+=TEXT("\n")+Choice; // LOOP-LEDGER-20261120: the choice, said
 P.Note=TEXT("Observation card retains its original settings and source identity. Normal measurements remain valid; an anomaly requires independent control before interpretation.");
 return Out;
}
int32 FS47FreeformJobs::WeekSource(int32 Seed,int32 Day)
{
 const uint32 Week=uint32(FMath::Max(0,FMath::Max(1,Day)-1)/7);
 return 2+int32((Mix(uint32(Seed)^0x5745454bu)+Week)&1u);
}
TArray<FS47FreeformJobs::FCard> FS47FreeformJobs::Generate(int32 Seed,int32 Day)
 {TArray<FCard> Out;for(int32 Slot=0;Slot<DailyCount;++Slot)Out.Add(Make(Seed,Day,Slot));return Out;}
TArray<FS47FreeformJobs::FCard> FS47FreeformJobs::GenerateWith(int32 Seed,int32 Day,bool bMore)
 {TArray<FCard> Out;const int32 N=DayCountFor(Seed,Day,bMore);for(int32 Slot=0;Slot<N;++Slot)Out.Add(Make(Seed,Day,Slot));return Out;}
bool FS47FreeformJobs::Valid(const FCard& C)
{
 if(C.Day<1||C.Slot<0||C.Slot>=MaxDaily||C.Source<0||C.Source>3||(C.Slot<2&&C.Source!=C.Slot)||(C.Slot==2&&C.Source<2)||(DaySurvey(C)&&(C.Source!=2||C.Day<2)))return false;
 const auto& P=C.Receiver;const auto& Base=FS47Observing::Runs()[C.Source].P;
 if(!FMath::IsFinite(P.F)||P.F<S47Signal::FMin||P.F>S47Signal::FMax||FMath::Abs(P.F-Base.F)>Base.FTol+MaxTuneShift(C.Source)+.002||P.FTol!=Base.FTol)return false; // TUNE-VARIETY-20261124: a card's own channel (an older card's stays inside its tolerance)
 if(!FMath::IsFinite(C.El)||C.El<5||C.El>85||!FMath::IsFinite(C.Seconds)||C.Seconds<12||C.Seconds>24||(C.Source==1&&C.Seconds!=18))return false;
 // the evening's hours, or (the third card only) the night watch's small hours; a saved card keeps whichever it was issued with
 const bool bEvening=C.SuggestedClock>=18*3600&&C.SuggestedClock<23*3600,bWatch=C.Slot==2&&C.SuggestedClock>=0&&C.SuggestedClock<3*3600;
 const bool bDay=C.SuggestedClock>=DaySurveyFrom+OpenLead&&C.SuggestedClock<=DaySurveyUntil; // DAY-WORK-MORE-20261125: a day survey's hours
 if(!FMath::IsFinite(C.SuggestedClock)||!(DaySurvey(C)?bDay:(bEvening||bWatch))||C.Control!=Rules[C.Source].Control)return false;
 for(double V:{P.FTol,P.Az[0],P.Az[1],P.Gain[0],P.Gain[1],P.Bw[0],P.Bw[1]})if(!FMath::IsFinite(V))return false;
 if(P.Az[0]<Base.Az[0]||P.Az[1]>Base.Az[1]||P.Az[0]>=P.Az[1]||P.Gain[0]<Base.Gain[0]||P.Gain[1]>Base.Gain[1]||P.Gain[0]>=P.Gain[1]||P.Bw[0]<Base.Bw[0]||P.Bw[1]>Base.Bw[1]||P.Bw[0]>=P.Bw[1])return false;
 FS47Rx Rx;Rx.Frequency=P.F;Rx.Gain=FMath::RoundToDouble((P.Gain[0]+P.Gain[1])*.5);Rx.Bandwidth=FMath::RoundToDouble((P.Bw[0]+P.Bw[1])*.5);Rx.Azimuth=(P.Az[0]+P.Az[1])*.5;
 return Rx.Pass(P)&&!P.Card.IsEmpty();
}
bool FS47FreeformJobs::SelfTest(TArray<FString>& Results)
{
 bool Good=true,bHI=false,bVirgo=false,bDifferent=false;int32 Cards=0;
 for(int32 Seed:{0,1,47,-1,MAX_int32})for(int32 Day=1;Day<=32;++Day)
 {
  const auto A=Generate(Seed,Day),B=Generate(Seed,Day);Good&=A.Num()==DailyCount&&B.Num()==DailyCount;
  auto Saved=S47J::New();S47J::Set(Saved,TEXT("seed"),Seed);S47J::Set(Saved,TEXT("day"),Day);
  const auto Reload=S47J::Read(S47J::Write(Saved));
  const auto Replayed=Generate(S47J::Int(Reload,TEXT("seed")),S47J::Int(Reload,TEXT("day")));
  for(int32 I=0;I<A.Num();++I)
  {
   ++Cards;Good&=Valid(A[I])&&Same(A[I],B[I])&&Same(A[I],Replayed[I]);
   const auto& P=A[I].Receiver;FS47Rx Rx;Rx.Frequency=P.F;Rx.Gain=FMath::RoundToDouble((P.Gain[0]+P.Gain[1])*.5);Rx.Bandwidth=FMath::RoundToDouble((P.Bw[0]+P.Bw[1])*.5);Rx.Azimuth=(P.Az[0]+P.Az[1])*.5;
   Good&=Rx.Pass(P);Rx.Frequency=P.F+.15;Good&=!Rx.Pass(P);
   Rx.Frequency=P.F;Rx.Azimuth=P.Az[1]+20;Good&=!Rx.Pass(P);
   auto Invalid=A[I];Invalid.Receiver.F=S47Signal::FMax+1;Good&=!Valid(Invalid);
  }
  if(A.Num()==DailyCount){bHI|=A[2].Source==2;bVirgo|=A[2].Source==3;const auto Next=Make(Seed,Day+1,0);bDifferent|=A[0].Receiver.F!=Next.Receiver.F||A[0].Receiver.Az[0]!=Next.Receiver.Az[0]||A[0].Seconds!=Next.Seconds;}
  for(int32 Source:{2,3}){const auto Override=Make(Seed,Day,2,Source);Good&=Valid(Override)&&Same(Override,Make(Seed,Day,2,Source))&&Override.Source==Source;}
 }
 Good&=bHI&&bVirgo&&bDifferent;
 // M7-SPREAD-20261113: the third card keeps its survey through a week and changes with the next (both seeds' first weeks occur).
 {
  bool bWeekly=true,bStartsHI=false,bStartsVirgo=false;
  for(int32 Seed:{0,1,2,3,47,-1,MAX_int32})
  {
   bStartsHI|=WeekSource(Seed,1)==2;bStartsVirgo|=WeekSource(Seed,1)==3;
   for(int32 Day=1;Day<=30;++Day)
   {
    const int32 Src=Make(Seed,Day,2).Source;
    bWeekly&=Src==WeekSource(Seed,Day)&&(Day%7==0?Make(Seed,Day+1,2).Source!=Src:Make(Seed,Day+1,2).Source==Src);
   }
  }
  Good&=bWeekly&&bStartsHI&&bStartsVirgo;
  Results.Add(FString::Printf(TEXT("%s / Freeform jobs: the third card's survey holds for a week and turns with the next (M7)"),bWeekly&&bStartsHI&&bStartsVirgo?TEXT("PASS"):TEXT("FAIL")));
 }
 // LOOP-NIGHT-WATCH-20261113: from day 2 two early cards (19:00, and about 19:30 once its source is up) and the night watch after
 // midnight on the same shift; day 1 keeps the first shift's own times.
 {
  bool bEarly=true,bWatch=true,bFirst=true,bText=true;
  const auto In=[](double Clock,int32 FromMinute,int32 ToMinute){return Clock>=FromMinute*60.-1e-6&&Clock<=ToMinute*60.+1e-6;};
  for(int32 Seed:{0,1,47,-1,MAX_int32})for(int32 Day=1;Day<=30;++Day)
  {
   const auto Deck=Generate(Seed,Day);if(Deck.Num()!=DailyCount){bEarly=false;continue;}
   if(Day==1)
   {
    bFirst&=In(Deck[0].SuggestedClock,18*60+40,19*60+20)&&In(Deck[1].SuggestedClock,19*60+25,20*60+15)&&!NightWatch(Deck[2])
     &&(Deck[2].Source==2?In(Deck[2].SuggestedClock,20*60+20,21*60+10):In(Deck[2].SuggestedClock,21*60+40,22*60+30));
    for(const auto& C:Deck)bText&=!C.Receiver.Card.Contains(TEXT("NIGHT WATCH"));
    continue;
   }
   bEarly&=In(Deck[0].SuggestedClock,18*60+40,19*60+20)&&In(Deck[1].SuggestedClock,19*60+50,20*60+10)&&!NightWatch(Deck[0])&&!NightWatch(Deck[1]);
   for(int32 Source:{-1,2,3})
   {
    const auto W=Source<0?Deck[2]:Make(Seed,Day,2,Source);
    bWatch&=NightWatch(W)&&In(ShiftClock(W.SuggestedClock),25*60+45,26*60+15)&&Valid(W);
    bText&=W.Receiver.Card.Contains(TEXT("NIGHT WATCH / SUGGESTED 0"));
   }
  }
  // A card saved in the old evening windows (19:50 or 22:05 on day 5) still reads as valid, and stays an evening card.
  auto Old=Make(47,5,2,3);Old.SuggestedClock=22*3600.+5*60.;auto OldPulsar=Make(47,5,1);OldPulsar.SuggestedClock=19*3600.+50*60.;
  const bool bOld=Valid(Old)&&!NightWatch(Old)&&Valid(OldPulsar)&&ShiftClock(1.5*3600.)==25.5*3600.&&ShiftClock(19*3600.)==19*3600.;
  const bool bAll=bEarly&&bWatch&&bFirst&&bText&&bOld;Good&=bAll;
  Results.Add(FString::Printf(TEXT("%s / Freeform jobs: from day 2 two early cards (19:00, 19:50-20:10) and the night watch suggested 01:45-02:15 on the same shift; day 1 keeps its own times; old evening cards stay valid (LOOP-NIGHT-WATCH)"),bAll?TEXT("PASS"):TEXT("FAIL")));
 }
 // TUNE-VARIETY-20261124: both values of s47.rx.TuneVariety. At 1 the cards of one kind sit at many places on the dial, each legal
 // and passing at its own channel, never reading 47, the same card twice the same; at 0 within the old tolerance as before. The card's
 // other figures are the same at both values.
 {
  bool bLegal=true,bSame=true,bOldClose=true,bOthers=true,bNo47=true,bSpread=true;
  for(int32 Source=0;Source<4;++Source)
  {
   TSet<int32> Places;double Lo=1e9,Hi=-1e9;
   const auto& Base=FS47Observing::Runs()[Source].P;
   for(int32 Seed:{0,47,470047})for(int32 Day=2;Day<=22;++Day)
   {
    const int32 Slot=Source<2?Source:2;
    const auto On=MakeWith(Seed,Day,Slot,Source,true),Again=MakeWith(Seed,Day,Slot,Source,true),Off=MakeWith(Seed,Day,Slot,Source,false);
    bLegal&=Valid(On)&&Valid(Off)&&On.Receiver.F>=S47Signal::FMin+.01&&On.Receiver.F<=S47Signal::FMax-.01;
    bSame&=Same(On,Again);
    bOldClose&=FMath::Abs(Off.Receiver.F-Base.F)<=.005+1e-9;
    bOthers&=On.Receiver.Gain[0]==Off.Receiver.Gain[0]&&On.Receiver.Bw[1]==Off.Receiver.Bw[1]&&On.El==Off.El&&On.Seconds==Off.Seconds&&On.SuggestedClock==Off.SuggestedClock;
    bNo47&=!FString::Printf(TEXT("%.3f"),On.Receiver.F).Contains(TEXT("47"));
    // the continuum away from the hydrogen line and the relay; the line on it
    bLegal&=Source==2?FMath::Abs(On.Receiver.F-1420.405)<.2:On.Receiver.F<1420.08;
    Places.Add(int32(FMath::RoundToDouble(On.Receiver.F*1000.)));Lo=FMath::Min(Lo,On.Receiver.F);Hi=FMath::Max(Hi,On.Receiver.F);
   }
   bSpread&=Places.Num()>=12&&Hi-Lo>=(Source==2?.06:.15);
  }
  const bool bAll=bLegal&&bSame&&bOldClose&&bOthers&&bNo47&&bSpread;Good&=bAll;
  Results.Add(FString::Printf(TEXT("%s / Freeform jobs: TUNE-VARIETY at 1 puts each kind's cards on many channels of the dial (legal, passing, never 47, the same card twice the same); at 0 as before; the other figures alike (legal %d same %d old %d others %d no47 %d spread %d)"),bAll?TEXT("PASS"):TEXT("FAIL"),int32(bLegal),int32(bSame),int32(bOldClose),int32(bOthers),int32(bNo47),int32(bSpread)));
 }
 // DAY-WORK-MORE-20261125 (s47.loop.DayWorkMore): from day 2 a day has 5 to 7 cards (7 rare), the same every time for a seed and day;
 // the three as ever, the rest day surveys (hydrogen strips) that open from 08:00 through the day and are legal cards of their own;
 // the day's pay split over its cards comes to three cards' worth (a week within 10 % of the old, exactly so for even work); with the
 // switch off (bMore false) three cards and the old pay. Bounded: 6 seeds, 120 days (decks for 40 of them), 8 weeks.
 {
  bool bCount=true,bSame=true,bOff=true,bDeck=true,bOpens=true,bText=true,bSpread=true,bPay=true,bMixed=true,bIdentity=true;
  int32 Days=0,Sevens=0,Hist[MaxDaily+1]={0};int32 WorstPct=0;double WorstWait[5]={0,0,0,0,0};FString SpreadMiss;
  const int32 Seeds[]={0,1,47,-1,MAX_int32,470047};
  for(int32 Seed:Seeds)for(int32 Day=1;Day<=120;++Day)
  {
   const int32 N=DayCountFor(Seed,Day,true);bSame&=N==DayCountFor(Seed,Day,true);
   bOff&=DayCountFor(Seed,Day,false)==DailyCount;
   if(Day<2){bCount&=N==DailyCount;continue;}
   bCount&=N>=DailyCount+2&&N<=MaxDaily;++Days;Sevens+=N==MaxDaily?1:0;++Hist[FMath::Clamp(N,0,MaxDaily)];
   if(Day>40)continue;
   const auto Deck=GenerateWith(Seed,Day,true),Again=GenerateWith(Seed,Day,true),Old=GenerateWith(Seed,Day,false),Three=Generate(Seed,Day);
   bDeck&=Deck.Num()==N&&Again.Num()==N&&Old.Num()==DailyCount&&Three.Num()==DailyCount;
   if(Deck.Num()!=N||Again.Num()!=N||Old.Num()!=DailyCount||Three.Num()!=DailyCount)continue;
   double Prev=-1;
   for(int32 I=0;I<N;++I)
   {
    const FCard& C=Deck[I];bDeck&=C.Slot==I&&Valid(C)&&Same(C,Again[I]);
    if(I<DailyCount){bDeck&=Same(C,Old[I])&&Same(C,Three[I])&&!DaySurvey(C);continue;}
    const double Open=OpensAt(C);
    bDeck&=DaySurvey(C)&&C.Source==2&&!NightWatch(C)&&ShownSuggested(C)==C.SuggestedClock;
    bOpens&=Open>=DaySurveyFrom&&Open<DaySurveyUntil&&(I==DailyCount?Open==DaySurveyFrom:Open>=Prev+10*60.);
    bText&=C.Receiver.Card.Contains(TEXT("DAY SURVEY / SUGGESTED "))&&!C.Receiver.Card.Contains(TEXT("taken"),ESearchCase::IgnoreCase);
    Prev=Open;
   }
   // the longest wait from 08:00 to 19:00 over all the day's openings (the surveys, the early cards by day, 19:00): the plan's best
   // within the five-minute step (5 min a gap; 10 allowed); with the early cards by day at most 3.5 h with three surveys, 3 h with four (two
   // surveys cannot do better than about 3.5-4 h: 08:00, one more, and the early cards from 14:00-17:30)
   {
    TArray<double> Plan,Fixed,At;double Best=0;DaySurveyPlan(Seed,Day,Plan,&Fixed,&Best);
    for(int32 I=DailyCount;I<N;++I)At.Add(OpensAt(Deck[I]));
    At.Append(Fixed);At.Add(DaySurveyUntil);At.Sort();
    double Wait=0,Was=DaySurveyFrom;for(double T:At){Wait=FMath::Max(Wait,T-Was);Was=T;}
    const bool bThis=Plan.Num()==N-DailyCount&&Wait<=Best+600.+1e-6&&(!DayWork()||((N-DailyCount<3||Wait<=3.5*3600.+600.+1e-6)&&(N-DailyCount<4||Wait<=3*3600.+600.+1e-6)));
    if(!bThis&&SpreadMiss.IsEmpty())SpreadMiss=FString::Printf(TEXT("; first miss seed %d day %d: %d surveys, wait %.0f min, best %.0f min"),Seed,Day,N-DailyCount,Wait/60.,Best/60.);
    bSpread&=bThis;
    WorstWait[FMath::Clamp(N-DailyCount,1,4)]=FMath::Max(WorstWait[FMath::Clamp(N-DailyCount,1,4)],Wait);
   }
  }
  bool bAllSeen=true;for(int32 N=DailyCount+2;N<=MaxDaily;++N)bAllSeen&=Hist[N]>0;
  const bool bRare=Sevens>0&&Sevens*100<=Days*20&&Sevens*2<Hist[5]&&Hist[4]==0;
  // the pay: a week of the day's cards, each paying P, against the old week of three cards at P; and an uneven day stays within a
  // dollar a card of its three cards' worth. SharePay is the identity for a day of three.
  for(int32 Pay=0;Pay<=24;++Pay)for(int32 N=1;N<=MaxDaily;++N)for(int32 S=0;S<N;++S)if(N<=DailyCount)bIdentity&=SharePay(Pay,S,N)==Pay;
  for(int32 Seed:Seeds)for(int32 Week=0;Week<8;++Week)for(int32 Pay:{1,2,3,5,8,9,12})
  {
   int32 Was=0,Now=0,Off=0;
   for(int32 Day=Week*7+1;Day<=Week*7+7;++Day)
   {
    const int32 N=DayCountFor(Seed,Day,true),Old=DayCountFor(Seed,Day,false);
    for(int32 S=0;S<Old;++S){Was+=Pay;Off+=SharePay(Pay,S,Old);}
    for(int32 S=0;S<N;++S){const int32 Share=SharePay(Pay,S,N);Now+=Share;bPay&=Share>=1&&Share<=Pay;} // REVIEW5-20261125: a paying card pays $1 at least
   }
   // REVIEW5-20261125: the $1 floor lifts a week only where three cards' worth is under the day's count (Pay*3 < 7); there at most a
   // dollar a card over it
   if(Pay*DailyCount>=MaxDaily)bPay&=FMath::Abs(Now-Was)*10<=Was;else bPay&=Now>=Was&&Now<=Was+7*MaxDaily;
   bPay&=Off==Was;
   if(Was>0)WorstPct=FMath::Max(WorstPct,FMath::Abs(Now-Was)*100/Was);
  }
  for(int32 Seed:Seeds)for(int32 Day=2;Day<=60;++Day)
  {
   const int32 N=DayCountFor(Seed,Day,true);int32 Worth=0,Got=0;
   FRandomStream R(int32(Mix(uint32(Seed)^0x50415953u)^Mix(uint32(Day))));
   for(int32 S=0;S<N;++S){const int32 P=R.RandRange(1,12);Worth+=P*DailyCount;Got+=SharePay(P,S,N)*N;}
   bMixed&=FMath::Abs(Got-Worth)<=N*N; // |Σ share - 3/N·Σ P| <= N, times N
  }
  const bool bAll=bCount&&bSame&&bOff&&bDeck&&bOpens&&bText&&bSpread&&bPay&&bMixed&&bIdentity&&bAllSeen&&bRare;Good&=bAll;
  Results.Add(FString::Printf(TEXT("%s / Freeform jobs: DAY-WORK-MORE: 5-7 cards a day from day 2 (5:%d 6:%d 7:%d of %d days), fixed by seed and day, day surveys from 08:00 through the day, legal, the longest wait to 19:00 %.1f/%.1f/%.1f h with 2/3/4 surveys (5/6/7 cards); the week's pay within %d%% of three cards a day; off: three as before (count %d same %d off %d deck %d opens %d text %d spread %d pay %d mixed %d identity %d)%s"),
   bAll?TEXT("PASS"):TEXT("FAIL"),Hist[5],Hist[6],Hist[7],Days,WorstWait[2]/3600.,WorstWait[3]/3600.,WorstWait[4]/3600.,WorstPct,int32(bCount),int32(bSame),int32(bOff),int32(bDeck),int32(bOpens),int32(bText),int32(bSpread),int32(bPay),int32(bMixed),int32(bIdentity),*SpreadMiss));
 }
 Results.Add(FString::Printf(TEXT("%s / %d deterministic legal daily cards, JSON seed/day replay, measured off-frequency/off-azimuth rejection, both survey choices, stable overrides, source-correct controls, pulsar recording retained"),Good?TEXT("PASS"):TEXT("FAIL"),Cards));
 return Good;
}
