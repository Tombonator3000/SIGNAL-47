#include "S47WeekCurve.h"
#include "S47Calm.h"
#include "S47AlienInPlay.h"
#include "S47CloseEncounter.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Rhythm.h"
#include "S47UI.h"
#include "HAL/IConsoleManager.h"

// WEEK-CURVE-20261122: see S47WeekCurve.h. The hooks are one line each where the systems already decide: FS47Happenings (UneaseWantFor,
// PlanUnease, FireUnease, FloorOpen, StepFloor), FS47Rhythm (WidenRhythm), S47CloseEncounter::TakingMay, FS47Taken::Gate, FS47Calm,
// FS47IndoorDread::ScreenTallTonight and FS47FreeformSession::StepWeeklyReview.

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekCurve,Log,All);

namespace S47WeekCurveLocal
{
 TAutoConsoleVariable<int32> CVarS47WeekCurve(TEXT("s47.loop.WeekCurve"),1,
  TEXT("WEEK-CURVE-20261122 (Tom 22 Nov: week 1 not silent, worse each week): unease twice a night from night 1 (the second in SARO's 00:00-02:00 hole), the figure by the antennas and the dish lights more often in week 1, the floor on night 1 and a calm second offer in week 1, 'your name' from week 2, a telex from Dr. Ward at each week's turn. 0 = the curve as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47WeekCurveGates(TEXT("s47.loop.WeekCurveGates"),1,
  TEXT("WEEK-CURVE-20261122 (Tom 22 Nov 20:50 took the recommendation: on): takings outdoors from night 8, under a roof or at SARO from night 15; the service yard from day 8, the lit room from day 15; a refused taking owes the night its relief. 0 = as Tom decided 16-18 Nov."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47WeekCurveScreen(TEXT("s47.loop.WeekCurveScreen"),1,
  TEXT("WEEK-CURVE-20261122 (Tom 22 Nov 20:50: yes): the tall one at the screen's edge more often each week (1/8, 0.18, 0.25, 0.3). 0 = one night in eight."),ECVF_Default);
 // LOOP-CURVE-20261123 (S47WeekCurve.h)
 TAutoConsoleVariable<float> CVarS47FieldVisitHours(TEXT("s47.loop.FieldVisitHours"),1.5f,
  TEXT("LOOP-CURVE-20261123 (proof30 of 0.9.193: week 4's field visits in Caliche's street held the ground 22:00-01:00 and never resolved): a field visit that has not taken the player lets go after this many hours of the clock. 0 = the three hours of FS47FarmSite::MaxVisitHours."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47WeekRise(TEXT("s47.loop.WeekRise"),1,
  TEXT("LOOP-CURVE-20261123: unease three a night on most second-week nights; the lull fill sooner and more often in weeks 3-4 (60 min/3, 45 min/4) and a stronger thing at the player first from week 3. 0 = as WEEK-CURVE-20261122 left it."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47WeekRiseQuiet(TEXT("s47.loop.WeekRiseQuiet"),1,
  TEXT("LOOP-CURVE-20261123: the director's small budget one fewer a day in weeks 3-4 (never under two): fewer filler small sounds late. 0 = as drawn."),ECVF_Default);
 // LOOP-ATTN-20261124 (S47WeekCurve.h)
 TAutoConsoleVariable<int32> CVarS47WeekAttention(TEXT("s47.loop.WeekAttention"),1,
  TEXT("LOOP-ATTN-20261124 (proof30 of 0.9.193: attention calm from night 7 to 30, no sabotage, no visit): the attention number falls slower each week (20, 12, 6, 2 a day) and each night starts from the week's floor (0, 10, 22, 40); week 1 as before. 0 = 20 a day and no floor."),ECVF_Default);
 // HORROR-MORE-20261130 (S47WeekCurve.h, Docs/Research/Gameplay/SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md ports 2 and 6)
 TAutoConsoleVariable<int32> CVarS47HorrorAttentionFloor(TEXT("s47.horror.AttentionFloor"),1,
  TEXT("HORROR-MORE-20261130 (port 2, Tom 30 Nov: too boring, more aliens): the attention number's night floor 18 from night 5 in week 1 and 22 from week 2 (never falling), with the warnings, the hot frame, sabotage and provocation measured above this switch's own part of it, so their brain in a Freeform night (S47AlienInPlay, from 18) can come; its own rules stand (night 5, 22:00, near contact rare). Later weeks as s47.loop.WeekAttention has them. 0 = as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47HorrorLull(TEXT("s47.horror.Lull"),1,
  TEXT("HORROR-MORE-20261130 (port 6): the lull fill (s47.m1.Lull) after 50 minutes with nothing noticed in week 1 (was 75), and week 2's 65 minutes and three a night (s47.loop.Week2Lull) on whatever that switch says. 0 = as before."),ECVF_Default);
 constexpr double LullW1Horror=50.;
 double Lull1MinutesWith(bool bOn,int32 Night,double Was){return bOn&&S47NightTiers::WeekOf(Night)==1?FMath::Min(Was,LullW1Horror):Was;}
 constexpr double LullW3=60.,LullW4=45.;constexpr int32 LullMostW3=3,LullMostW4=4,MinorFloor=2;
 // PROOF-W4-20261125 (s47.loop.Week4Lull, S47WeekCurve.h)
 TAutoConsoleVariable<int32> CVarS47Week4Lull(TEXT("s47.loop.Week4Lull"),1,
  TEXT("PROOF-W4-20261125 (proof30 of 0.9.208: felt a night w3 10.6, w4 9.9; week 4's ordinary nights no fuller than week 3's): in week 4 the lull fill after 30 minutes with nothing noticed (was 45) and up to six a night (was four); weeks 1-3 as before. 0 = 45 and four."),ECVF_Default);
 constexpr double LullW4Late=30.;constexpr int32 LullMostW4Late=6;
 double Lull4MinutesWith(bool bOn,int32 Night,double Was){return bOn&&S47NightTiers::WeekOf(Night)>=4?FMath::Min(Was,LullW4Late):Was;}
 int32 Lull4MaxWith(bool bOn,int32 Night,int32 Was){return bOn&&S47NightTiers::WeekOf(Night)>=4?FMath::Max(Was,LullMostW4Late):Was;}
 constexpr float Week2Third=.2f;
 // PROOF1-TUNE-20261126 (proof30 of 0.9.213: felt a night w1 8.3, w2 8.0; week 1's extras, the floor's second offer and the unease hours,
 // end at night 8 and week 2's lull fill stayed week 1's 75 minutes and two a night): in week 2 the lull fill after 65 minutes and up to
 // three a night, between week 1 (75, two) and week 3 (60, three). 0 = as before.
 TAutoConsoleVariable<int32> CVarS47Week2Lull(TEXT("s47.loop.Week2Lull"),0,
  TEXT("PROOF1-TUNE-20261126 (proof30 of 0.9.213: felt a night w1 8.3, w2 8.0): in week 2 (nights 8-14) the lull fill after 65 minutes with nothing noticed (was 75) and up to three a night (was two); the other weeks as before. 0 = as before."),ECVF_Default);
 constexpr double LullW2=65.;constexpr int32 LullMostW2=3;
 double Lull2MinutesWith(bool bOn,int32 Night,double Was){return bOn&&S47NightTiers::WeekOf(Night)==2?FMath::Min(Was,LullW2):Was;}
 int32 Lull2MaxWith(bool bOn,int32 Night,int32 Was){return bOn&&S47NightTiers::WeekOf(Night)==2?FMath::Max(Was,LullMostW2):Was;}
 double LullMinutesWith(bool bRise,int32 Night,double Usual){const int32 W=S47NightTiers::WeekOf(Night);return !bRise||W<3?Usual:FMath::Min(Usual,W>=4?LullW4:LullW3);}
 int32 LullMaxWith(bool bRise,int32 Night,int32 Usual){const int32 W=S47NightTiers::WeekOf(Night);return !bRise||W<3?Usual:FMath::Max(Usual,W>=4?LullMostW4:LullMostW3);}
 bool LullStrongWith(bool bRise,int32 Night,bool bCalm){return bRise&&!bCalm&&S47NightTiers::WeekOf(Night)>=3;}
 int32 MinorBudgetWith(bool bQuiet,int32 Day,int32 Usual){return !bQuiet||S47NightTiers::WeekOf(Day)<3||Usual<=MinorFloor?Usual:FMath::Max(MinorFloor,Usual-1);}
 constexpr uint32 SaltHours=0x57435548u; // "WCUH"
 // A refused taking's line at most once in this many seconds of the clock (some callers ask the gate every tick: the empty car), and
 // its relief once a night (a meeting refused at its start shows nothing; the ones refused on the way have their own end as well).
 constexpr double SayEvery=600.;
 double SaidClock=-1e9;
 int64 OwedKey=-1;
 // Where the player is, asked at most once a second of real time (the world's answer makes a string: not every frame).
 constexpr double WhereEvery=1.;
 double WhereAt=-1e9;int64 WhereKey=-1;bool bWhereOut=false;

 int32 UneaseWantWith(int32 Night,float Many,bool bCalm)
 {
  // A calm night is the low one: one in the first two weeks, two after (the cap a calm night has).
  if(bCalm)return Night>=S47WeekCurve::StrongFrom?2:1;
  if(Night<S47WeekCurve::CountyTakeFrom)return 2;
  if(Night<S47WeekCurve::StrongFrom)return Many>.5f?3:2;
  return 3;
 }
 // LOOP-CURVE-20261123 (s47.loop.WeekRise): the second week three on most nights (proof30: its unease wanted 2.4 a night against week
 // 1's 2.0 and its extras); a calm night and the other weeks as above.
 int32 UneaseWantRiseWith(bool bRise,int32 Night,float Many,bool bCalm)
 {
  if(bRise&&!bCalm&&Night>=S47WeekCurve::CountyTakeFrom&&Night<S47WeekCurve::StrongFrom)return Many>Week2Third?3:2;
  return UneaseWantWith(Night,Many,bCalm);
 }
 bool HoursWith(bool bOn,int32 Seed,int32 Night,int32 Want,bool bCalm,double FirstHour,TArray<double>& Out)
 {
  if(!bOn||Night<1||Night>=S47WeekCurve::CountyTakeFrom)return false;
  const auto R=[Seed,Night](uint32 K){return double(FS47NightRhythm::Roll(Seed,Night,SaltHours+K));};
  if(bCalm&&Want==1){Out.Reset();Out.Add(23.+2.5*R(0));return true;} // 23:00 to 01:30, in the hole
  if(Want!=2)return false;
  Out.Reset();
  if(Night==1)
  {
   // The first night's own before midnight (22:00 to 23:15, off the burst), then one after the crossing, 00:00 to 00:45.
   if(!FMath::IsFinite(FirstHour)||FirstHour<19.)return false;
   Out.Add(FirstHour);Out.Add(FMath::Max(FirstHour+S47WeekCurve::FloorGapH,24.+.75*R(1)));
   return true;
  }
  // The evening's (21:30 to 23:15) and the hole's (00:00 to 02:00): never closer than 45 minutes.
  Out.Add(21.5+1.75*R(0));Out.Add(24.+2.*R(1));
  return true;
 }
 bool FloorSecondWith(bool bOn,int32 Night,bool bCalm,int32 NoticedTonight,double SinceLastH)
 {
  return bOn&&Night>=2&&Night<S47WeekCurve::CountyTakeFrom&&!bCalm&&NoticedTonight<2&&FMath::IsFinite(SinceLastH)&&SinceLastH>=S47WeekCurve::FloorGapH;
 }
 float ScreenShareWith(bool bOn,int32 Night,float Usual)
 {
  if(!bOn)return Usual;
  const int32 W=S47NightTiers::WeekOf(Night);
  return FMath::Max(Usual,W<=1?Usual:W==2?.18f:W==3?.25f:.3f);
 }
 void ApplyWith(FS47RhythmData& D,bool bOn,bool bGates)
 {
  // (the gates' rows go with the gates whatever the curve's switch: a taking the gate refuses must not be the lit room's own start)
  if(!bOn&&!bGates)return;
  for(FS47RhythmEvent& E:D.Events)
  {
   if(bOn&&E.Id==TEXT("observer"))
   {
    // Week 1's figure by the antennas; week 2 a step down that the week's presence (0.8 against 0.5) still makes more often than the
    // end of week 1; the file's own from the third week (days 8 and 15: "later" rows of their own, kept in day order). Both read
    // before either is added, from the file's own rows.
    const double Was=E.PerNight>=0?E.PerNight:.5;
    const auto FileOn=[&E,Was](int32 Day){double B=Was;for(const TPair<int32,double>& L:E.Later)if(Day>=L.Key)B=L.Value;return B;};
    const auto RowAt=[&E](int32 Day,double V){if(!E.Later.ContainsByPredicate([Day](const TPair<int32,double>& L){return L.Key==Day;}))E.Later.Add(TPair<int32,double>(Day,V));};
    const double Week2=FMath::Max(FileOn(S47WeekCurve::CountyTakeFrom),S47WeekCurve::ObserverWeek2),Week3=FileOn(S47WeekCurve::RoofTakeFrom);
    RowAt(S47WeekCurve::CountyTakeFrom,Week2);RowAt(S47WeekCurve::RoofTakeFrom,Week3);
    E.Later.Sort([](const TPair<int32,double>& A,const TPair<int32,double>& B){return A.Key<B.Key;});
    E.PerNight=FMath::Max(Was,S47WeekCurve::ObserverWeek1);
   }
   else if(bOn&&E.Id==TEXT("dish_lights"))
   {
    // From midnight, the glimpse tier's own hour at SARO (was 01:00), drawn by three, and more often.
    E.PerNight=FMath::Max(E.PerNight,S47WeekCurve::DishLights);
    E.From=S47WeekCurve::DishFromClock;E.DrawFrom=S47WeekCurve::DishDrawFrom;E.DrawTo=S47WeekCurve::DishDrawTo;
   }
   else if(bGates&&E.Id==TEXT("service_presence"))E.FromDay=FMath::Max(E.FromDay,S47WeekCurve::CountyTakeFrom);
   else if(bGates&&E.Id==TEXT("lit_room"))E.FromDay=FMath::Max(E.FromDay,S47WeekCurve::RoofTakeFrom);
  }
 }
 void Owe(US47Main* M,const FS47FreeformSession& F,int32 Night,double Clock,const TCHAR* Why)
 {
  const int64 Key=int64(F.Seed())*1024+Night;
  const bool bOwe=M&&OwedKey!=Key; // (a test's session has no game: nothing owed)
  if(bOwe){OwedKey=Key;FS47Calm::OweRelief();}
  if(!bOwe&&FMath::Abs(Clock-SaidClock)<SayEvery)return;
  SaidClock=Clock;
  UE_LOG(LogS47WeekCurve,Display,TEXT("S47: taken: %s (night %d, %.2f h, s47.loop.WeekCurveGates); the meeting ends without it%s"),Why,Night,FS47Happenings::NightHour(Clock),bOwe?TEXT(", the night's relief owed"):TEXT(""));
 }
}

double S47WeekCurve::AttentionFallWith(bool bOn,int32 Night,double Usual)
{
 const int32 W=S47NightTiers::WeekOf(Night);
 return !bOn||W<=1?Usual:AttnFall[FMath::Clamp(W,1,4)-1];
}
double S47WeekCurve::AttentionFloorWith(bool bOn,int32 Night)
{
 const int32 W=S47NightTiers::WeekOf(Night);
 return !bOn||W<=1?0.:AttnFloor[FMath::Clamp(W,1,4)-1];
}
bool S47WeekCurve::WeekAttention(){return S47WeekCurveLocal::CVarS47WeekAttention.GetValueOnAnyThread()!=0;}
double S47WeekCurve::AttentionFallPerDay(int32 Night,double Usual){return AttentionFallWith(WeekAttention(),Night,Usual);}
double S47WeekCurve::AttentionFloor(int32 Night){return HorrorFloorWith(HorrorFloor(),Night,AttentionFloorWith(WeekAttention(),Night));}
double S47WeekCurve::HorrorFloorWith(bool bOn,int32 Night,double Was)
{
 if(!bOn)return Was;
 const int32 W=S47NightTiers::WeekOf(Night);
 // weeks 2 on at least week 2's, so it never falls whatever s47.loop.WeekAttention is (review 30 Nov)
 return W==1?(Night>=HorrorFloorFrom?FMath::Max(Was,HorrorFloorW1):Was):FMath::Max(Was,HorrorFloorW2);
}
double S47WeekCurve::HorrorLiftWith(bool bOn,bool bWeek,int32 Night){const double Was=AttentionFloorWith(bWeek,Night);return FMath::Max(0.,HorrorFloorWith(bOn,Night,Was)-Was);}
double S47WeekCurve::HorrorLift(int32 Night){return HorrorLiftWith(HorrorFloor(),WeekAttention(),Night);}
bool S47WeekCurve::HorrorFloor(){return S47WeekCurveLocal::CVarS47HorrorAttentionFloor.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::HorrorLull(){return S47WeekCurveLocal::CVarS47HorrorLull.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::On(){return S47WeekCurveLocal::CVarS47WeekCurve.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::Gates(){return S47WeekCurveLocal::CVarS47WeekCurveGates.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::Screen(){return S47WeekCurveLocal::CVarS47WeekCurveScreen.GetValueOnAnyThread()!=0;}
int32 S47WeekCurve::UneaseWant(int32 Night,float Many,bool bCalm){return S47WeekCurveLocal::UneaseWantRiseWith(Rise(),Night,Many,bCalm);} // (LOOP-CURVE-20261123)
bool S47WeekCurve::Rise(){return S47WeekCurveLocal::CVarS47WeekRise.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::RiseQuiet(){return S47WeekCurveLocal::CVarS47WeekRiseQuiet.GetValueOnAnyThread()!=0;}
double S47WeekCurve::FieldVisitHours(){return double(S47WeekCurveLocal::CVarS47FieldVisitHours.GetValueOnAnyThread());}
bool S47WeekCurve::Week4Lull(){return S47WeekCurveLocal::CVarS47Week4Lull.GetValueOnAnyThread()!=0;}
double S47WeekCurve::LullMinutesFor(int32 Night,double Usual){return S47WeekCurveLocal::Lull1MinutesWith(HorrorLull(),Night,S47WeekCurveLocal::Lull2MinutesWith(HorrorLull()||S47WeekCurveLocal::CVarS47Week2Lull.GetValueOnAnyThread()!=0,Night,S47WeekCurveLocal::Lull4MinutesWith(Week4Lull(),Night,S47WeekCurveLocal::LullMinutesWith(Rise(),Night,Usual))));} // (PROOF-W4-20261125)
int32 S47WeekCurve::LullMaxFor(int32 Night,int32 Usual){return S47WeekCurveLocal::Lull2MaxWith(HorrorLull()||S47WeekCurveLocal::CVarS47Week2Lull.GetValueOnAnyThread()!=0,Night,S47WeekCurveLocal::Lull4MaxWith(Week4Lull(),Night,S47WeekCurveLocal::LullMaxWith(Rise(),Night,Usual)));}
bool S47WeekCurve::LullStrongFirst(int32 Night,bool bCalm){return S47WeekCurveLocal::LullStrongWith(Rise(),Night,bCalm);}
double S47WeekCurve::FieldVisitUntil(double Start,double Usual,double Hours){return Hours>0.&&FMath::IsFinite(Hours)?FMath::Min(Usual,FMath::Max(0.,Start)+Hours*3600.):Usual;}
int32 S47WeekCurve::MinorBudgetFor(int32 Day,int32 Usual){return S47WeekCurveLocal::MinorBudgetWith(RiseQuiet(),Day,Usual);}
bool S47WeekCurve::UneaseHours(int32 Seed,int32 Night,int32 Want,bool bCalm,double FirstHour,TArray<double>& Out){return S47WeekCurveLocal::HoursWith(On(),Seed,Night,Want,bCalm,FirstHour,Out);}
int32 S47WeekCurve::StrongUneaseFrom(bool bName){return bName&&On()?NameFrom:StrongFrom;}
int32 S47WeekCurve::FloorFirstNight(){return On()?1:2;}
bool S47WeekCurve::FloorSecond(int32 Night,bool bCalm,int32 NoticedTonight,double SinceLastH){return S47WeekCurveLocal::FloorSecondWith(On(),Night,bCalm,NoticedTonight,SinceLastH);}
void S47WeekCurve::Apply(FS47RhythmData& D){S47WeekCurveLocal::ApplyWith(D,On(),Gates());}
int32 S47WeekCurve::TakeFrom(int32 LateNight){return Gates()?FMath::Max(LateNight,CountyTakeFrom):LateNight;}
float S47WeekCurve::ScreenShare(int32 Night,float Usual){return S47WeekCurveLocal::ScreenShareWith(Screen(),Night,Usual);}

bool S47WeekCurve::RoofRefuses(US47Main* M,const FS47FreeformSession* F)
{
 if(!Gates()||!F||!F->RulesLive())return false;
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // Before night 8 the county's gate (TakingMay) says no everywhere; from 15 a roof is no shelter. Asked last: where the player is.
 if(Night<CountyTakeFrom||Night>=RoofTakeFrom)return false;
 {
  using namespace S47WeekCurveLocal;
  const double Real=FPlatformTime::Seconds();const int64 Key=int64(F->Seed())*1024+Night;
  if(Key!=WhereKey||!(FMath::Abs(Real-WhereAt)<WhereEvery)){WhereKey=Key;WhereAt=Real;bWhereOut=F->AwayOutdoorsNow();}
  if(bWhereOut)return false;
 }
 S47WeekCurveLocal::Owe(M,*F,Night,Clock,TEXT("not yet under a roof or at SARO"));
 return true;
}
void S47WeekCurve::CountyRefused(US47Main* M,const FS47FreeformSession* F,double Clock)
{
 if(!Gates()||!F)return;
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(Night>=S47CloseEncounter::LateNight&&Night<CountyTakeFrom)S47WeekCurveLocal::Owe(M,*F,Night,Clock,TEXT("not yet, by the week's gates, before night 8"));
}

FString S47WeekCurve::WeekLine(int32 Week)
{
 // Dr. Ward's office, as her other telexes read (S47SaroKnows): plain orders and facts, nothing said of what anything is.
 const TCHAR* Head=TEXT("TO   SARO NIGHT DESK\nFM   DISTRICT OFFICE / DR. WARD\n\n");
 switch(Week)
 {
 case 2:return FString(Head)+TEXT("RE THE SECOND WEEK.\nYOUR FIRST WEEK IS ON FILE HERE.\nFROM TONIGHT LOG WHAT YOU HEAR INSIDE THE BUILDING, WITH THE TIME, HOWEVER SMALL.\nLOG IT AS HEARD. NOT AS YOU THINK IT WAS.\n\nWARD");
 case 3:return FString(Head)+TEXT("RE THE THIRD WEEK.\nYOUR NIGHT FILE IS LONGER THAN IT WAS. THAT IS NOT A COMPLAINT.\nKEEP THE CONTROL ROOM LIT AFTER MIDNIGHT AND THE DOORS SHUT.\nA NOTE AT THE DESK YOU DO NOT REMEMBER WRITING GOES IN THE NIGHT FILE AS FOUND.\n\nWARD");
 case 4:return FString(Head)+TEXT("RE THE LAST WEEK BEFORE THE ASSESSMENT.\nTWO OF ANYTHING IN ONE NIGHT, LOG BOTH, EACH ON ITS OWN LINE.\nDO NOT GO OUT AFTER DARK WITHOUT SAYING WHERE ON THE WALKIE.\nNOTHING FURTHER.\n\nWARD");
 default:return FString();
 }
}
bool S47WeekCurve::WeekTurns(US47Main* M,FS47FreeformSession& F,int32 Week)
{
 if(!On()||!M)return false;
 const FString Page=WeekLine(Week);
 if(Page.IsEmpty())return false;
 const bool bQueued=F.QueueTelex(FString::Printf(TEXT("telex-weekcurve-%d"),Week),TEXT("Telex: Dr. Ward's office"),TEXT("DISTRICT OFFICE / DR. WARD"),Page);
 UE_LOG(LogS47WeekCurve,Display,TEXT("S47: week curve: week %d begins, Dr. Ward's telex %s"),Week,bQueued?TEXT("queued"):TEXT("not queued (on the machine already, or the machine full)"));
 if(bQueued&&M->UI)M->UI->Toast(TEXT("In the control room, the telex starts up: Dr. Ward's office."),5);
 return bQueued;
}

bool S47WeekCurve::SelfTest(TArray<FString>& Lines)
{
 using namespace S47WeekCurveLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& What){OK&=B;Lines.Add(FString::Printf(TEXT("%s week curve: %s"),B?TEXT("PASS"):TEXT("FAIL"),*What));};
 // The unease: two a night in the first week, two to three in the second, three from the third; a calm night one, then two.
 {
  double Sum[5]={0,0,0,0,0};int32 N[5]={0,0,0,0,0};bool bFloor=true,bCalmLow=true;
  for(int32 Night=1;Night<=30;++Night)for(const float Many:{0.f,.25f,.5f,.75f,1.f})
  {
   const int32 W=UneaseWantWith(Night,Many,false),C=UneaseWantWith(Night,Many,true),Wk=S47NightTiers::WeekOf(Night);
   Sum[Wk]+=W;++N[Wk];bFloor&=W>=2&&W<=3;bCalmLow&=C>=1&&C<=2&&C<W;
  }
  const double A1=Sum[1]/N[1],A2=Sum[2]/N[2],A3=Sum[3]/N[3],A4=Sum[4]/N[4];
  Check(bFloor&&bCalmLow&&A1<A2&&A2<A3&&A3<=A4&&UneaseWantWith(1,0.f,false)==2,FString::Printf(TEXT("unease two to three a night, rising by the week (%.2f, %.2f, %.2f, %.2f), a calm night always fewer, the first night two"),A1,A2,A3,A4));
 }
 // LOOP-CURVE-20261123 (s47.loop.WeekRise): the second week three on most nights, still under the third; off, the ladder above.
 {
  double Sum[5]={0,0,0,0,0},Was2=0;int32 N[5]={0,0,0,0,0};bool bSame=true,bOthers=true,bCaps=true;
  for(int32 Night=1;Night<=30;++Night)for(const float Many:{0.f,.25f,.5f,.75f,1.f})for(const bool bCalm:{false,true})
  {
   const int32 Old=UneaseWantWith(Night,Many,bCalm),New=UneaseWantRiseWith(true,Night,Many,bCalm),Wk=S47NightTiers::WeekOf(Night);
   bSame&=UneaseWantRiseWith(false,Night,Many,bCalm)==Old;
   bOthers&=(Wk==2&&!bCalm)||New==Old;
   bCaps&=New>=Old&&New<=3&&(!bCalm||New<=2);
   if(!bCalm){Sum[Wk]+=New;++N[Wk];if(Wk==2)Was2+=Old;}
  }
  const double A1=Sum[1]/N[1],A2=Sum[2]/N[2],A3=Sum[3]/N[3],A4=Sum[4]/N[4];Was2/=N[2];
  Check(bSame&&bOthers&&bCaps&&A1<A2&&A2<A3&&A3<=A4&&A2>Was2&&UneaseWantRiseWith(true,9,0.f,false)==2,
   FString::Printf(TEXT("WeekRise: the second week's unease %.2f a night (was %.2f), under the third's %.2f; the first, third and fourth weeks and a calm night as before; off, the old ladder"),A2,Was2,A3));
 }
 // LOOP-CURVE-20261123: the lull sooner and more often late, a stronger one first from week 3, the director's small ones fewer late,
 // the field visit's own cap; each off as before, week 1 and 2 as before.
 {
  bool bOff=true,bEarly=true,bLadder=true;double PrevMin=1e9;int32 PrevMax=-1;
  for(int32 Night=1;Night<=30;++Night)
  {
   const int32 Wk=S47NightTiers::WeekOf(Night);
   const double Min=LullMinutesWith(true,Night,75.);const int32 Most=LullMaxWith(true,Night,2);
   bOff&=LullMinutesWith(false,Night,75.)==75.&&LullMaxWith(false,Night,2)==2&&!LullStrongWith(false,Night,false)&&MinorBudgetWith(false,Night,4)==4&&MinorBudgetWith(false,Night,3)==3;
   bEarly&=Wk>=3||(Min==75.&&Most==2&&!LullStrongWith(true,Night,false)&&MinorBudgetWith(true,Night,3)==3&&MinorBudgetWith(true,Night,4)==4);
   bLadder&=Min<=PrevMin&&Most>=PrevMax&&!LullStrongWith(true,Night,true)&&(Wk<3||(LullStrongWith(true,Night,false)&&MinorBudgetWith(true,Night,4)==3&&MinorBudgetWith(true,Night,3)==2&&MinorBudgetWith(true,Night,2)==2&&MinorBudgetWith(true,Night,1)==1));
   PrevMin=Min;PrevMax=Most;
  }
  Check(bOff&&bEarly&&bLadder&&LullMinutesWith(true,16,75.)==60.&&LullMaxWith(true,16,2)==3&&LullMinutesWith(true,22,75.)==45.&&LullMaxWith(true,22,2)==4,
   TEXT("WeekRise: the lull 75 min and two a night in weeks 1-2, 60 and three in week 3, 45 and four in week 4, never later or fewer than the night before; a stronger one first from week 3 (never on a calm night); the director's small budget one fewer in weeks 3-4, never under two; off, all as before"));
  // PROOF-W4-20261125 (s47.loop.Week4Lull): week 4 the lull after 30 minutes and six a night; weeks 1-3 untouched; still never later or fewer
  {
   bool bW4=true,bOthers=true,bOff4=true;double Prev4=1e9;int32 PrevMost4=-1;
   for(int32 Night=1;Night<=35;++Night)
   {
    const double Was=LullMinutesWith(true,Night,75.);const int32 WasMost=LullMaxWith(true,Night,2);
    const double Min4=Lull4MinutesWith(true,Night,Was);const int32 Most4=Lull4MaxWith(true,Night,WasMost);
    if(S47NightTiers::WeekOf(Night)>=4)bW4&=Min4==30.&&Most4==6;else bOthers&=Min4==Was&&Most4==WasMost;
    bOff4&=Lull4MinutesWith(false,Night,Was)==Was&&Lull4MaxWith(false,Night,WasMost)==WasMost;
    bW4&=Min4<=Prev4&&Most4>=PrevMost4;Prev4=Min4;PrevMost4=Most4;
   }
   Check(bW4&&bOthers&&bOff4&&Lull4MinutesWith(true,21,60.)==60.&&Lull4MinutesWith(true,22,45.)==30.,
    TEXT("Week4Lull: week 4's lull after 30 minutes and up to six a night, never later or fewer than the night before; weeks 1-3 as WeekRise has them; off, 45 and four"));
  }
  // PROOF1-TUNE-20261126 (s47.loop.Week2Lull): week 2 65 minutes and three, between week 1 (75, two) and week 3 (60, three); off as before
  Check(Lull2MinutesWith(true,8,75.)==65.&&Lull2MaxWith(true,14,2)==3&&Lull2MinutesWith(true,7,75.)==75.&&Lull2MaxWith(true,15,3)==3&&Lull2MinutesWith(true,15,60.)==60.
   &&Lull2MinutesWith(false,10,75.)==75.&&Lull2MaxWith(false,10,2)==2&&LullMinutesWith(true,15,75.)<=Lull2MinutesWith(true,14,75.),
   TEXT("Week2Lull: week 2's lull after 65 minutes and up to three a night, weeks 1 and 3 untouched and week 3 never later; off, 75 and two"));
  // HORROR-MORE-20261130 (s47.horror.Lull): week 1 after 50 minutes, the others untouched by it; off, as it was
  Check(Lull1MinutesWith(true,1,75.)==50.&&Lull1MinutesWith(true,7,75.)==50.&&Lull1MinutesWith(true,8,65.)==65.&&Lull1MinutesWith(true,22,30.)==30.&&Lull1MinutesWith(false,3,75.)==75.
   &&LullMinutesFor(3,75.)==(HorrorLull()?50.:75.)&&(!HorrorLull()||(LullMinutesFor(10,75.)<=65.&&LullMaxFor(10,2)>=3)),
   FString::Printf(TEXT("HORROR-MORE Lull: week 1's lull fill after 50 minutes and week 2's on (s47.horror.Lull %d: night 3 %.0f min, night 10 %.0f min and %d); off, 75 and as Week2Lull says"),HorrorLull()?1:0,LullMinutesFor(3,75.),LullMinutesFor(10,75.),LullMaxFor(10,2)));
  const double Start=22*3600.,Usual=25*3600.;
  Check(FieldVisitUntil(Start,Usual,1.5)==Start+1.5*3600.&&FieldVisitUntil(Start,Usual,0.)==Usual&&FieldVisitUntil(Start,Usual,-1.)==Usual&&FieldVisitUntil(Start,Usual,5.)==Usual&&FieldVisitUntil(Start,Start+600.,1.5)==Start+600.,
   TEXT("FieldVisitHours: a field visit over 1.5 hours after it began, or by its own deadline if sooner (dawn); 0 the three hours as before"));
 }
 // Their hours in the first week: ascending, at least 45 minutes apart, the second in SARO's hole (00:00 to 02:00), a calm one there too.
 {
  bool bHours=true,bOff=true;TArray<double> H;
  for(int32 Seed:{1,47,123456})for(int32 Night=1;Night<=7;++Night)
  {
   const double First=22.+1.25*double(FS47NightRhythm::Roll(Seed,1,7u));
   bHours&=HoursWith(true,Seed,Night,2,false,First,H)&&H.Num()==2&&H[1]-H[0]>=FloorGapH-1e-9&&H[1]>=24.&&H[1]<=26.+1e-9&&(Night==1?H[0]==First&&H[1]<=24.75+1e-9:H[0]>=21.5&&H[0]<=23.25+1e-9);
   bHours&=Night==1||(HoursWith(true,Seed,Night,1,true,-1.,H)&&H.Num()==1&&H[0]>=23.&&H[0]<=25.5+1e-9);
   bOff&=!HoursWith(false,Seed,Night,2,false,First,H)&&!HoursWith(true,Seed,Night+7,2,false,First,H)&&!HoursWith(true,Seed,Night,3,false,First,H);
  }
  Check(bHours,TEXT("week 1: the evening's unease and one in SARO's hole (00:00 to 02:00), 45 minutes apart or more; night 1 its fixed one and one after the crossing; a calm night's between 23:00 and 01:30"));
  Check(bOff,TEXT("off, from the second week, or a count it has no hours for: the old spread stands"));
 }
 // The floor's second offer: the first week only, not on a calm night, only with one noticed, and 45 minutes after it.
 Check(FloorSecondWith(true,3,false,1,1.)&&!FloorSecondWith(true,3,false,1,.5)&&!FloorSecondWith(true,3,false,2,2.)&&!FloorSecondWith(true,3,true,1,2.)&&!FloorSecondWith(true,8,false,1,2.)
  &&!FloorSecondWith(true,1,false,1,2.)&&!FloorSecondWith(false,3,false,1,2.)&&!FloorSecondWith(true,3,false,1,-1.),
  TEXT("the floor's second: nights 2 to 7, not calm, one noticed so far, 45 minutes after it; never with the switch off"));
 // The rows: the figure by the antennas in weeks 1 and 2 and the file's own after; the dish lights from midnight; the gates only with their switch.
 {
  const auto Make=[]
  {
   FS47RhythmData D;
   for(const TCHAR* Id:{TEXT("observer"),TEXT("dish_lights"),TEXT("service_presence"),TEXT("lit_room")})
   {
    // (the figure's row as director.json has it: a presence of the full tier from day 1, 0.5 a night)
    FS47RhythmEvent E;E.Id=FName(Id);const bool bFigure=FCString::Strcmp(Id,TEXT("observer"))==0;
    E.PerNight=bFigure?.5:.2;E.FromDay=bFigure?1:2;E.From=1.;E.To=4.5;E.DrawFrom=25.;E.DrawTo=28.5;
    if(bFigure){E.Level=ES47RhythmLevel::Presence;E.Tier=ES47Allowed::Full;}
    D.Events.Add(E);
   }
   return D;
  };
  FS47RhythmData Off=Make(),Soft=Make(),Hard=Make(),GatesOnly=Make();
  ApplyWith(Off,false,false);ApplyWith(Soft,true,false);ApplyWith(Hard,true,true);ApplyWith(GatesOnly,false,true);
  const auto PerOn=[](const FS47RhythmData& D,const TCHAR* Id,int32 Day){const FS47RhythmEvent* E=D.Find(FName(Id));if(!E)return -1.;double B=E->PerNight;for(const TPair<int32,double>& L:E->Later)if(Day>=L.Key)B=L.Value;return Day<E->FromDay?0.:B;};
  const FS47RhythmEvent* Dish=Soft.Find(TEXT("dish_lights"));
  Check(PerOn(Off,TEXT("observer"),3)==.5&&PerOn(Soft,TEXT("observer"),3)==ObserverWeek1&&PerOn(Soft,TEXT("observer"),8)==ObserverWeek2&&PerOn(Soft,TEXT("observer"),14)==ObserverWeek2
   &&PerOn(Soft,TEXT("observer"),15)==.5&&PerOn(Soft,TEXT("observer"),25)==.5&&PerOn(Off,TEXT("observer"),8)==.5
   &&Dish&&Dish->PerNight==DishLights&&Dish->From==0.&&Dish->DrawFrom==24.&&Dish->DrawTo==27.&&PerOn(Off,TEXT("dish_lights"),3)==.2,
   TEXT("the figure by the antennas 0.9 in week 1, 0.6 in week 2 and the file's own from day 15; the dish lights 0.35 from midnight; off, the rows as read"));
  // What a night has of the figure: its row times the week's presence (FS47Rhythm::PerNight; the embedded file's weeks, no moon or
  // wind). Over 30 nights never rarer than the night before, with the curve never under the old; and so for the rules as the game reads them.
  {
   FS47Rhythm Embedded(nullptr);Embedded.UseEmbedded();
   const TArray<FS47RhythmWeek>& FileWeeks=Embedded.Data().Weeks;
   Off.Weeks=FileWeeks;Soft.Weeks=FileWeeks;
   const auto Felt=[&PerOn](const FS47RhythmData& D,int32 Day){const FS47RhythmEvent* E=D.Find(TEXT("observer"));return E?FMath::Min(1.,PerOn(D,TEXT("observer"),Day)*double(D.WorthOf(*E,Day))):-1.;};
   bool bRise=FileWeeks.Num()>=3;double PrevOff=-1,PrevSoft=-1,PrevLive=-1;FString Ladder;
   for(int32 Night=1;Night<=30;++Night)
   {
    const double NowOff=Felt(Off,Night),NowSoft=Felt(Soft,Night),NowLive=double(Embedded.PerNight(TEXT("observer"),.5f,Night));
    bRise&=NowOff>0&&NowOff>=PrevOff-1e-6&&NowSoft>=PrevSoft-1e-6&&NowLive>=PrevLive-1e-6&&NowSoft>=NowOff-1e-6;
    PrevOff=NowOff;PrevSoft=NowSoft;PrevLive=NowLive;
    if(Night==4||Night==7||Night==8||Night==15||Night==22)Ladder+=FString::Printf(TEXT("%snight %d %.2f"),Ladder.IsEmpty()?TEXT(""):TEXT(", "),Night,NowSoft);
   }
   Check(bRise,FString::Printf(TEXT("the figure by the antennas as a night has it (the row times the week's presence) never rarer than the night before over 30 nights, the curve never under the old (%s)"),*Ladder));
  }
  Check(PerOn(Soft,TEXT("service_presence"),5)>0&&PerOn(Soft,TEXT("lit_room"),5)>0&&PerOn(Hard,TEXT("service_presence"),7)==0&&PerOn(Hard,TEXT("service_presence"),8)>0
   &&PerOn(Hard,TEXT("lit_room"),14)==0&&PerOn(Hard,TEXT("lit_room"),15)>0&&PerOn(GatesOnly,TEXT("lit_room"),14)==0&&PerOn(GatesOnly,TEXT("observer"),3)==.5,
   TEXT("the service yard and the lit room as Tom has them unless the gates are on: then the yard from day 8, the lit room from day 15"));
 }
 // The tall one at the screen: as before with its switch off, then more often each week.
 Check(ScreenShareWith(false,25,.125f)==.125f&&ScreenShareWith(true,3,.125f)==.125f&&ScreenShareWith(true,9,.125f)>ScreenShareWith(true,3,.125f)
  &&ScreenShareWith(true,16,.125f)>ScreenShareWith(true,9,.125f)&&ScreenShareWith(true,23,.125f)>ScreenShareWith(true,16,.125f)&&ScreenShareWith(true,23,.125f)<=.3f,
  TEXT("the tall one at the screen: one night in eight, and with its switch 0.18, 0.25 and 0.3 in weeks 2 to 4"));
 // Dr. Ward's telex at each turn of the week: three, her office's head and name, plain, short enough for the machine.
 {
  bool bLines=true;
  for(int32 W=2;W<=4;++W){const FString L=WeekLine(W);bLines&=L.StartsWith(TEXT("TO   SARO NIGHT DESK"))&&L.EndsWith(TEXT("WARD"))&&L.Len()<600&&!L.Contains(TEXT("%"))&&!L.Contains(TEXT("?"));}
  Check(bLines&&WeekLine(1).IsEmpty()&&WeekLine(5).IsEmpty(),TEXT("a telex from Dr. Ward's office on days 8, 15 and 22, plain orders and no question, and none on any other"));
 }
 // LOOP-ATTN-20261124: the attention number's week term: week 1 as before, then slower and from a rising floor; off, as before.
 {
  bool bW1=true,bOff=true,bRise=true;
  for(int32 Night=0;Night<=31;++Night)
  {
   const int32 W=S47NightTiers::WeekOf(Night);
   if(W<=1)bW1&=AttentionFallWith(true,Night,20.)==20.&&AttentionFloorWith(true,Night)==0.;
   bOff&=AttentionFallWith(false,Night,20.)==20.&&AttentionFloorWith(false,Night)==0.;
   if(Night>1)bRise&=AttentionFallWith(true,Night,20.)<=AttentionFallWith(true,Night-1,20.)&&AttentionFloorWith(true,Night)>=AttentionFloorWith(true,Night-1);
  }
  Check(bW1&&bOff&&bRise&&AttentionFallWith(true,8,20.)<20.&&AttentionFloorWith(true,8)>0.&&AttentionFloorWith(true,15)>AttentionFloorWith(true,14)&&AttentionFloorWith(true,22)>AttentionFloorWith(true,21)
   &&AttentionFallWith(true,30,20.)>0.&&AttentionFloorWith(true,30)<50.,
   TEXT("WEEK-ATTENTION: week 1's attention falls 20 a day from nothing, as before; then slower each week (12, 6, 2) from a rising floor (10, 22, 40, never the sabotage level by itself); off, 20 and nothing every night"));
 }
 // HORROR-MORE-20261130 (s47.horror.AttentionFloor): 18 from night 5 (S47AlienInPlay's ObserveAt) in week 1, at least 22 from week 2, weeks 3-4 as the
 // week floor; nights 1-4 nothing; never under the week floor; off, the week floor itself.
 {
  bool bW1=true,bW2=true,bLate=true,bOff=true;
  for(int32 Night=1;Night<=30;++Night)
  {
   const int32 W=S47NightTiers::WeekOf(Night);
   for(const bool bWeek:{false,true})
   {
    const double Was=AttentionFloorWith(bWeek,Night),Now=HorrorFloorWith(true,Night,Was);
    bOff&=HorrorFloorWith(false,Night,Was)==Was;
    if(W==1)bW1&=Now==(Night>=HorrorFloorFrom?FMath::Max(Was,HorrorFloorW1):Was);
    else if(W==2)bW2&=Now==FMath::Max(Was,HorrorFloorW2);
    else bLate&=Now==FMath::Max(Was,HorrorFloorW2)&&(!bWeek||Now==Was);
   }
  }
  // the floor never falls from one night to the next (week 2 at week 3's 22), with the week floor on or off; the lift is the switch's part
  bool bNever=true,bLift=true;
  for(const bool bWeek:{false,true})for(int32 Night=2;Night<=30;++Night)
  {
   bNever&=HorrorFloorWith(true,Night,AttentionFloorWith(bWeek,Night))>=HorrorFloorWith(true,Night-1,AttentionFloorWith(bWeek,Night-1));
   bLift&=HorrorLiftWith(false,bWeek,Night)==0.&&HorrorLiftWith(true,bWeek,Night)==HorrorFloorWith(true,Night,AttentionFloorWith(bWeek,Night))-AttentionFloorWith(bWeek,Night);
  }
  Check(bNever&&bLift&&HorrorLiftWith(true,true,4)==0.&&HorrorLiftWith(true,true,5)==18.&&HorrorLiftWith(true,true,10)==12.&&HorrorLiftWith(true,true,16)==0.&&HorrorLiftWith(true,false,16)==22.&&HorrorLiftWith(true,false,29)==22.,
   TEXT("HORROR-MORE AttentionFloor: the floor never falls week to week (18 from night 5, then at least 22), with s47.loop.WeekAttention on or off; the switch's own part of it (lift 18, 12, then 0, or 22 with the week floor off) is what the warnings are measured above"));
  Check(bW1&&bW2&&bLate&&bOff&&HorrorFloorW1==S47AlienInPlay::ObserveAt&&HorrorFloorFrom==S47AlienInPlay::FromNight&&HorrorFloorW2<S47AlienInPlay::ApproachAt
   &&AttentionFloor(5)==(HorrorFloor()?18.:AttentionFloorWith(WeekAttention(),5))&&AttentionFloor(4)==AttentionFloorWith(WeekAttention(),4),
   FString::Printf(TEXT("HORROR-MORE AttentionFloor: the night floor 18 from night 5 (their brain's watching level) and 22 in week 2, never the approach level; weeks 3-4 at least 22 (as the week floor has them when it is on), nights 1-4 as before; off, the week floor (switch %d: night 5 %.0f, night 10 %.0f, night 16 %.0f)"),
    HorrorFloor()?1:0,AttentionFloor(5),AttentionFloor(10),AttentionFloor(16)));
 }
 // The gates' nights: as Tom has them unless switched on.
 Check(CountyTakeFrom>S47CloseEncounter::LateNight&&RoofTakeFrom>CountyTakeFrom&&TakeFrom(S47CloseEncounter::LateNight)==(Gates()?CountyTakeFrom:S47CloseEncounter::LateNight)&&StrongUneaseFrom(false)==StrongFrom&&NameFrom<StrongFrom,
  TEXT("takings out in the county from night 8 and under a roof from 15 only with s47.loop.WeekCurveGates; 'your name' from week 2, the note from week 3"));
 return OK;
}
