#include "S47WeekCurve.h"
#include "S47Calm.h"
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
 TAutoConsoleVariable<int32> CVarS47WeekCurveGates(TEXT("s47.loop.WeekCurveGates"),0,
  TEXT("WEEK-CURVE-20261122 (waits for Tom: changes danger from night 5): takings outdoors from night 8, under a roof or at SARO from night 15; the service yard from day 8, the lit room from day 15; a refused taking owes the night its relief. 0 (default) = as Tom decided 16-18 Nov."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47WeekCurveScreen(TEXT("s47.loop.WeekCurveScreen"),0,
  TEXT("WEEK-CURVE-20261122 (Tom's question 3): the tall one at the screen's edge more often each week (1/8, 0.18, 0.25, 0.3). 0 (default) = one night in eight."),ECVF_Default);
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
    // Week 1's figure by the antennas, back to the file's own from the second week (a "later" row of its own, kept in day order).
    const double Was=E.PerNight>=0?E.PerNight:.5;
    if(!E.Later.ContainsByPredicate([](const TPair<int32,double>& L){return L.Key==S47WeekCurve::CountyTakeFrom;}))E.Later.Add(TPair<int32,double>(S47WeekCurve::CountyTakeFrom,Was));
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

bool S47WeekCurve::On(){return S47WeekCurveLocal::CVarS47WeekCurve.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::Gates(){return S47WeekCurveLocal::CVarS47WeekCurveGates.GetValueOnAnyThread()!=0;}
bool S47WeekCurve::Screen(){return S47WeekCurveLocal::CVarS47WeekCurveScreen.GetValueOnAnyThread()!=0;}
int32 S47WeekCurve::UneaseWant(int32 Night,float Many,bool bCalm){return S47WeekCurveLocal::UneaseWantWith(Night,Many,bCalm);}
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
 // The rows: the figure by the antennas in week 1 and the file's own after; the dish lights from midnight; the gates only with their switch.
 {
  const auto Make=[]
  {
   FS47RhythmData D;
   for(const TCHAR* Id:{TEXT("observer"),TEXT("dish_lights"),TEXT("service_presence"),TEXT("lit_room")})
   {FS47RhythmEvent E;E.Id=FName(Id);E.PerNight=FCString::Strcmp(Id,TEXT("observer"))==0?.5:.2;E.FromDay=2;E.From=1.;E.To=4.5;E.DrawFrom=25.;E.DrawTo=28.5;D.Events.Add(E);}
   return D;
  };
  FS47RhythmData Off=Make(),Soft=Make(),Hard=Make(),GatesOnly=Make();
  ApplyWith(Off,false,false);ApplyWith(Soft,true,false);ApplyWith(Hard,true,true);ApplyWith(GatesOnly,false,true);
  const auto PerOn=[](const FS47RhythmData& D,const TCHAR* Id,int32 Day){const FS47RhythmEvent* E=D.Find(FName(Id));if(!E)return -1.;double B=E->PerNight;for(const TPair<int32,double>& L:E->Later)if(Day>=L.Key)B=L.Value;return Day<E->FromDay?0.:B;};
  const FS47RhythmEvent* Dish=Soft.Find(TEXT("dish_lights"));
  Check(PerOn(Off,TEXT("observer"),3)==.5&&PerOn(Soft,TEXT("observer"),3)==ObserverWeek1&&PerOn(Soft,TEXT("observer"),8)==.5&&PerOn(Soft,TEXT("observer"),25)==.5
   &&Dish&&Dish->PerNight==DishLights&&Dish->From==0.&&Dish->DrawFrom==24.&&Dish->DrawTo==27.&&PerOn(Off,TEXT("dish_lights"),3)==.2,
   TEXT("the figure by the antennas 0.9 in week 1 and the file's own from day 8; the dish lights 0.35 from midnight; off, the rows as read"));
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
 // The gates' nights: as Tom has them unless switched on.
 Check(CountyTakeFrom>S47CloseEncounter::LateNight&&RoofTakeFrom>CountyTakeFrom&&TakeFrom(S47CloseEncounter::LateNight)==(Gates()?CountyTakeFrom:S47CloseEncounter::LateNight)&&StrongUneaseFrom(false)==StrongFrom&&NameFrom<StrongFrom,
  TEXT("takings out in the county from night 8 and under a roof from 15 only with s47.loop.WeekCurveGates; 'your name' from week 2, the note from week 3"));
 return OK;
}
