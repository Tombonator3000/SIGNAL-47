#include "S47EventsWait.h"
#include "S47Freeform.h"
#include "S47Predecessor.h"
#include "HAL/IConsoleManager.h"

// EVENTS-WAIT-20261127: see the header.
static TAutoConsoleVariable<int32> CVarEventsWait(TEXT("s47.events.WaitForPlayer"),1,TEXT("EVENTS-WAIT-20261127 (Tom 26 Nov, PLAY-1126-01/02): 1 a reported happening at a place (the Plaza's film, a lit window, the herd, the camper, the cow, the stones, the birds; the Director's low lights) keeps its look and sound there until the player has found it, at most until dawn, and is marked missed on the survey sheet after; Dale passes on one county call-through at a time (the next only when the place he sent the player to is reached or 90 game minutes have gone, 30 game minutes apart at least, a waiting one let go after 45, three a night). 0 = as before."),ECVF_Default);
bool S47EventsWait::On(){return CVarEventsWait.GetValueOnAnyThread()!=0;}

double S47EventsWait::DawnOf(double Clock)
{
 return (FS47FreeformSession::NightOf(Clock)-1)*86400.+30*3600.;
}
double S47EventsWait::TaskDueBy(double Clock)
{
 return FMath::Min(DawnOf(Clock),Clock+TaskCapS);
}
bool S47EventsWait::QueuedStale(double QueuedAt,double Clock)
{
 return Clock>=QueuedAt+QueuedKeepS||FS47FreeformSession::NightOf(QueuedAt)!=FS47FreeformSession::NightOf(Clock)||Clock>=DawnOf(QueuedAt);
}
S47EventsWait::ESite S47EventsWait::SiteFate(double Until,double Clock,bool bTold,bool bFound,bool bDone,bool bMissed,bool bOn)
{
 if(Until<=0||Clock<Until)return ESite::Stay;
 if(!bOn||bMissed||!bTold||bFound||bDone)return ESite::Go;
 return Clock<DawnOf(Until)?ESite::Hold:ESite::Missed;
}
S47EventsWait::ECall S47EventsWait::CallFate(bool bOn,bool bTaskOpen,bool bWaiting,double SinceLast,int32 Tonight)
{
 if(!bOn)return ECall::Now;
 if(Tonight>=CallsPerNight)return ECall::Drop;
 if(bTaskOpen||bWaiting||SinceLast<CallGapS)return ECall::Queue;
 return ECall::Now;
}
bool S47EventsWait::LightsWait(bool bOn,bool bForced,bool bCameNear,bool bTold,double BeganClock,double Clock)
{
 return bOn&&!bForced&&!bCameNear&&bTold&&BeganClock>0&&Clock<FMath::Min(DawnOf(BeganClock),BeganClock+LightsCapS);
}

bool S47EventsWait::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s events wait: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 // Night 5 runs from day 5's 08:00; its dawn is 06:00 the morning after.
 const double N5=4*86400.,Film=N5+26.75*3600.,FilmUntil=Film+45*60.,Arrive=N5+27.67*3600.,Dawn=N5+30*3600.;
 Check(DawnOf(N5+20*3600.)==Dawn&&DawnOf(N5+29.9*3600.)==Dawn&&DawnOf(N5+14*3600.)==Dawn&&DawnOf(N5+32.1*3600.)==Dawn+86400.,
  TEXT("dawn is 06:00 of the morning that ends the night, from the evening and from the afternoon before"));
 // Tom's night (26 November, night 5): the Plaza's film from 02:45 to 03:30, told of at 03:02, Tom at its doors at 03:40.
 Check(SiteFate(FilmUntil,Arrive,true,false,false,false,true)==ESite::Hold,TEXT("the Plaza's film told of on the radio still runs when the player comes at 03:40 (Tom's night 5)"));
 Check(SiteFate(FilmUntil,Arrive,true,false,false,false,false)==ESite::Go,TEXT("with the switch off it is gone at its own time, as before"));
 Check(SiteFate(FilmUntil,Arrive,false,false,false,false,true)==ESite::Go,TEXT("one nobody told of is gone at its own time: only reported ones wait"));
 Check(SiteFate(FilmUntil,Film+600,true,false,false,false,true)==ESite::Stay&&SiteFate(FilmUntil,Arrive,true,true,false,false,true)==ESite::Go
  &&SiteFate(FilmUntil,Arrive,true,false,true,false,true)==ESite::Go,TEXT("before its time it stays; found or done it goes at its time"));
 Check(SiteFate(FilmUntil,Dawn,true,false,false,false,true)==ESite::Missed&&SiteFate(FilmUntil,Dawn-1,true,false,false,false,true)==ESite::Hold
  &&SiteFate(Dawn+MissedKeepS,Dawn+MissedKeepS,true,false,true,true,true)==ESite::Go,TEXT("at dawn a held one is missed; marked missed it goes at its own later time"));
 Check(SiteFate(N5+30.5*3600.,N5+30.5*3600.,true,false,false,false,true)==ESite::Missed,TEXT("one whose time is already past dawn is missed at once, not held another day"));
 // Dale: one task at a time, a gap, three a night.
 Check(CallFate(true,false,false,1e9,0)==ECall::Now&&CallFate(true,true,false,1e9,1)==ECall::Queue&&CallFate(true,false,true,1e9,1)==ECall::Queue
  &&CallFate(true,false,false,600,1)==ECall::Queue&&CallFate(true,false,false,CallGapS,1)==ECall::Now&&CallFate(true,false,false,1e9,CallsPerNight)==ECall::Drop,
  TEXT("a call-through waits while Dale's last task is out, while another waits, inside 30 game minutes; the fourth of a night is let go"));
 Check(CallFate(false,true,true,0,99)==ECall::Now,TEXT("with the switch off every call-through goes out as before"));
 {
  // Dale's task: out until the place is reached or dawn; neither the place's word nor its window changes.
  FS47Predecessor::FDaleAsk A;A.Kind=TEXT("lights");A.Place=TEXT("farm");A.X=100;A.Z=200;A.Radius=60;A.Until=N5+36*3600.;A.DueBy=Dawn;
  const bool bOut=FS47Predecessor::TaskOpenAt(A,N5+21*3600.)&&FS47Predecessor::TaskOpenAt(A,Dawn-1)&&!FS47Predecessor::TaskOpenAt(A,Dawn);
  FS47Predecessor::FDaleAsk Reached=A;Reached.bReached=true;FS47Predecessor::FDaleAsk Said=A;Said.bSaid=true;FS47Predecessor::FDaleAsk Old=A;Old.DueBy=0;
  Check(bOut&&!FS47Predecessor::TaskOpenAt(Reached,N5+21*3600.)&&!FS47Predecessor::TaskOpenAt(Said,N5+21*3600.)&&FS47Predecessor::TaskOpenAt(Old,Dawn+3600)
   &&!FS47Predecessor::TaskOpenAt(FS47Predecessor::FDaleAsk(),N5+21*3600.)&&FS47Predecessor::AskHolds(Reached,N5+21*3600.),
   TEXT("Dale's task is out until the place is reached, his word there is had, or dawn; none is none; reaching it leaves his word there"));
 }
 // Review caps: a task blocks 90 game minutes at most (dawn if sooner); a waiting call is let go after 45; lights hold 2.5 h at most.
 Check(TaskDueBy(N5+21*3600.)==N5+22.5*3600.&&TaskDueBy(N5+29.5*3600.)==Dawn,TEXT("an unreached task of Dale's lapses after 90 game minutes, or at dawn if sooner"));
 Check(!QueuedStale(N5+21*3600.,N5+21.7*3600.)&&QueuedStale(N5+21*3600.,N5+21.75*3600.)&&QueuedStale(N5+29.8*3600.,Dawn)&&QueuedStale(N5+20*3600.,N5+33*3600.),
  TEXT("a waiting call-through is let go 45 game minutes after it came in, at dawn, or on another night: never told after it is over"));
 Check(LightsWait(true,false,false,true,N5+21*3600.,N5+23.4*3600.)&&!LightsWait(true,false,false,true,N5+21*3600.,N5+23.5*3600.),
  TEXT("the held low lights hold the Director 2.5 game hours at most"));
 Check(LightsWait(true,false,false,true,N5+21*3600.,N5+22*3600.)&&!LightsWait(true,false,false,true,N5+28*3600.,Dawn)&&!LightsWait(true,true,false,true,N5+21*3600.,N5+22*3600.)
  &&!LightsWait(true,false,true,true,N5+21*3600.,N5+22*3600.)&&!LightsWait(false,false,false,true,N5+21*3600.,N5+22*3600.)&&!LightsWait(true,false,false,false,N5+21*3600.,N5+22*3600.),
  TEXT("the reported low lights wait for the player until dawn, only once Dale has passed them on, not when forced, not once they went up, not with the switch off"));
 return OK;
}
