#include "S47AlienInPlay.h"
#include "S47Attention.h"
#include "S47CloseEncounter.h"
#include "S47Dossier.h"
#include "S47Marginalia.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Rhythm.h"
#include "S47Stare.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// ALIEN-INPLAY-20261120: see the header. Pure: no world; FS47DevWaves (the bodies and the brain's owner) asks it, the self-test holds it.
namespace S47AlienInPlayLocal
{
 TAutoConsoleVariable<int32> CvInPlay(TEXT("s47.alien.InPlay"),1,TEXT("The figures' brain in normal Freeform play: 1 from night 5, when the week's danger is above 0, at the hours and places the near-contact rules allow and driven by their attention (S47AlienInPlay.h), one a night, out of sight, with a forewarning and a record; 0 only -S47AlienAI's F10 watchers, as before."));
 constexpr uint32 DrawSalt=0x41494e50u,ReadySalt=0x41495244u,KindSalt=0x41494b44u;
}

static_assert(S47AlienInPlay::ObserveAt==FS47Attention::WarnAt&&S47AlienInPlay::ApproachAt==FS47Attention::SabotageAt&&S47AlienInPlay::PairAt==FS47Attention::VisitAt,"the attention's ladder");
static_assert(S47AlienInPlay::FromNight==S47Stare::BoldFrom&&S47AlienInPlay::FromNight==S47CloseEncounter::LateNight,"night five, as the stare rule and CE-3 have it");

bool S47AlienInPlay::On(){return S47AlienInPlayLocal::CvInPlay.GetValueOnGameThread()!=0;}

bool S47AlienInPlay::TestFlag()
{
 static const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("S47AlienInPlayTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47SelfTest"));
 return bOn;
}

const TCHAR* S47AlienInPlay::ModeName(EMode Mode)
{
 switch(Mode){case EMode::Observe:return TEXT("observe");case EMode::Approach:return TEXT("approach");case EMode::Pair:return TEXT("pair");default:return TEXT("none");}
}

S47AlienInPlay::EMode S47AlienInPlay::ModeFor(double Attention)
{
 if(!FMath::IsFinite(Attention)||Attention<ObserveAt)return EMode::None;
 return Attention>=PairAt?EMode::Pair:Attention>=ApproachAt?EMode::Approach:EMode::Observe;
}

double S47AlienInPlay::NightChance(float WeekDanger,EMode Mode)
{
 if(!(WeekDanger>0.f)||Mode==EMode::None)return 0.;
 const double Step=Mode==EMode::Observe?.8:Mode==EMode::Approach?1.2:1.6;
 return FMath::Clamp(double(WeekDanger)*Step,0.,1.);
}

bool S47AlienInPlay::Drawn(int32 Seed,int32 Night,float WeekDanger,EMode Mode,double Boost)
{
 // One roll a night: a higher step of their attention only widens the same night's chance, never draws again.
 // SCEN-CE5-20261121: an exposed night widens it by Boost (FS47Exposed::DrawBoost), never past certain; with no danger it stays 0.
 const double Chance=NightChance(WeekDanger,Mode);
 return double(FS47NightRhythm::Roll(Seed,Night,S47AlienInPlayLocal::DrawSalt))<(Chance>0?FMath::Min(1.,Chance*FMath::Max(1.,Boost)):0.);
}

double S47AlienInPlay::ReadyAfter(int32 Seed,int32 Night){return 45.+120.*double(FS47NightRhythm::Roll(Seed,Night,S47AlienInPlayLocal::ReadySalt));}

S47AlienInPlay::FVerdict S47AlienInPlay::May(const FGate& G)
{
 FVerdict V;
 V.Mode=ModeFor(G.Attention);
 const auto No=[&V](const TCHAR* Why){V.bMay=false;V.Why=Why;return V;};
 if(!G.bCvarOn)return No(TEXT("off"));
 if(!G.bLive)return No(TEXT("not_live"));
 if(G.Night<FromNight)return No(TEXT("night"));
 if(!(G.WeekDanger>0.f))return No(TEXT("first_days"));
 if(V.Mode==EMode::None)return No(TEXT("attention"));
 if(G.bAtSaro&&!G.bAwayOutdoors&&G.Attention>=PairAt)return No(TEXT("visit_owns"));
 if(G.CapNight==G.Night)return No(TEXT("cap"));
 if(G.DangerTonight>0||G.bBigThingToday)return No(TEXT("danger_night"));
 if(G.bDriving)return No(TEXT("driving"));
 if(G.bUnderRoof)return No(TEXT("inside"));
 if(!S47NightTiers::AllowsAt(ES47Allowed::Full,G.HourOfDay,G.Night,G.bAwayOutdoors))return No(TEXT("tier"));
 const double H=S47NightTiers::NightHour(G.HourOfDay);
 if(H<FromHour||H>=UntilHour||!S47CloseEncounter::KindMay(S47CloseEncounter::EKind::CE3,G.Night,H))return No(TEXT("hours"));
 if(!S47NightTiers::NearContactMay(G.HourOfDay,G.Night,G.WeekDanger,G.Seed))return No(TEXT("near_rare"));
 if(G.bBusy)return No(TEXT("busy"));
 if(G.RestLeft>0)return No(TEXT("rest"));
 if(G.SinceStart<G.StartGap)return No(TEXT("spacing"));
 if(!G.bForceDraw&&!Drawn(G.Seed,G.Night,G.WeekDanger,V.Mode,G.bExposed?1.5:1.))return No(TEXT("not_drawn"));
 if(G.OpenFor<(G.bForceDraw?2.:ReadyAfter(G.Seed,G.Night)*(G.bExposed?.5:1.)))return No(TEXT("wait"));
 V.bMay=true;V.Why=TEXT("");
 return V;
}

S47AlienAI::EKind S47AlienInPlay::KindFor(EMode Mode,int32 Lead,int32 Seed,int32 Night)
{
 using S47AlienAI::EKind;
 // Observe: the small ones watch, as on the first nights. Nearer: the one most bothered; the lights or nobody: the tall one or a small one.
 if(Mode==EMode::None||Mode==EMode::Observe)return EKind::Small;
 if(Lead==0)return EKind::Small;
 if(Lead==1)return EKind::Crab;
 if(Lead==2)return EKind::Tall;
 return FS47NightRhythm::Roll(Seed,Night,S47AlienInPlayLocal::KindSalt)<.6f?EKind::Tall:EKind::Small;
}

int32 S47AlienInPlay::BrainNight(EMode Mode,int32 Night){return Mode==EMode::Observe?FMath::Min(Night,S47Stare::BoldFrom-1):Night;}

int32 S47AlienInPlay::AttentionKindOf(S47AlienAI::EKind K)
{
 using S47AlienAI::EKind;
 switch(K)
 {
 case EKind::Small:return int32(FS47Attention::EKind::Small);
 case EKind::Pale:case EKind::Crab:return int32(FS47Attention::EKind::Low);
 case EKind::Tall:return int32(FS47Attention::EKind::Tall);
 default:return int32(FS47Attention::EKind::Lights);
 }
}

int32 S47AlienInPlay::DossierKindOf(S47AlienAI::EKind K)
{
 using S47AlienAI::EKind;
 switch(K)
 {
 case EKind::Small:return int32(S47Dossier::EKind::Small);
 case EKind::Pale:case EKind::Crab:return int32(S47Dossier::EKind::Low);
 case EKind::Tall:return int32(S47Dossier::EKind::Tall);
 case EKind::Nordic:return int32(S47Dossier::EKind::Silver);
 case EKind::Cosmic:return int32(S47Dossier::EKind::Shining);
 default:return int32(S47Dossier::EKind::None);
 }
}

FString S47AlienInPlay::PhotoGroupOf(S47AlienAI::EKind K)
{
 using S47AlienAI::EKind;
 switch(K)
 {
 case EKind::Small:return TEXT("roswell");
 case EKind::Pale:case EKind::Crab:return TEXT("pale");
 case EKind::Tall:return TEXT("tall");
 case EKind::Nordic:return TEXT("nordic");
 case EKind::Cosmic:return TEXT("cosmic");
 default:return FString();
 }
}

FString S47AlienInPlay::PhotoClaimKey(S47AlienAI::EKind K,int32 Night){return FString::Printf(TEXT("strange.%s.n%d"),*PhotoGroupOf(K),Night);}

FString S47AlienInPlay::RecordKey(int32 Night,bool bSeen){return FString::Printf(TEXT("watcher_n%d_%s"),Night,bSeen?TEXT("visit"):TEXT("signs"));}

const TCHAR* S47AlienInPlay::FigureWords(S47AlienAI::EKind K)
{
 // What it looked like, never what it is (the dossier's rule for titles, S47Marginalia::NamesKind).
 using S47AlienAI::EKind;
 switch(K)
 {
 case EKind::Small:return TEXT("a small figure, no taller than a child,");
 case EKind::Pale:return TEXT("a thin, pale figure");
 case EKind::Crab:return TEXT("something low on four long legs");
 case EKind::Tall:return TEXT("a figure taller than any man");
 case EKind::Nordic:return TEXT("a figure standing very still");
 case EKind::Cosmic:return TEXT("a figure with a light of its own");
 default:return TEXT("something");
 }
}

S47AlienInPlay::FConsequence S47AlienInPlay::ConsequenceOf(const FOutcome& O,const FString& ClockText,bool bAtSaro)
{
 FConsequence C;
 const TCHAR* Where=bAtSaro?TEXT("by the station"):TEXT("out on the land");
 const FString When=ClockText.IsEmpty()?FString(TEXT("Late")):ClockText;
 if(!O.bSeen)
 {
  C.Record=FString::Printf(TEXT("%s, %s. The walkie hissed and the crickets stopped all at once, and something stood out there in the dark. I never saw it. I think it saw me."),*When,Where);
  C.Points=2;C.Why=TEXT("something out there found the player");
 }
 else
 {
  C.bSeenRecord=true;
  FString Figure=FigureWords(O.Kind);
  if(!Figure.IsEmpty())Figure[0]=FChar::ToUpper(Figure[0]);
  C.Record=FString::Printf(TEXT("%s, %s. %s stood out past the light and watched me."),*When,Where,*Figure);
  C.Points=4;C.Why=TEXT("a figure met out there, and seen");
  if(O.bFroze){C.Record+=TEXT(" When I looked straight at it, it did not run. It held still, and every time I looked away it was nearer.");C.Points+=4;}
  else{C.Record+=TEXT(" When I looked straight at it, it went low and was gone.");C.Points+=3;}
  if(O.bCrept&&!O.bFroze){C.Record+=TEXT(" It came nearer while I was not looking.");C.Points+=2;}
  if(O.Nearest<10.){C.Record+=TEXT(" It was closer than ten metres.");C.Points+=2;}
 }
 if(O.Mode==EMode::Pair&&O.bSeen)C.Record+=TEXT(" There was a second one, smaller, further back.");
 if(O.bLit){C.Record+=TEXT(" I put the lamp on it.");C.Points+=5;}
 if(O.bFledNear){C.Record+=TEXT(" I walked at it, and it ran.");C.Points+=6;}
 if(O.bPhoto)C.Record+=TEXT(" I got the camera up. It is on the film, if it comes out.");
 if(O.bInside)C.Record+=TEXT(" I went inside. When I looked out again there was nothing.");
 if(O.bDrove)C.Record+=TEXT(" I got in the truck and drove. There was nothing in the mirror.");
 C.Points=FMath::Clamp(C.Points,1.,MostPoints);
 return C;
}

bool S47AlienInPlay::SelfTest(TArray<FString>& Lines)
{
 using S47AlienAI::EKind;
 bool bOk=true;
 const auto Check=[&](bool bGood,const FString& What){Lines.Add(FString::Printf(TEXT("%s alienInPlay: %s"),bGood?TEXT("ok"):TEXT("FAIL"),*What));bOk&=bGood;};
 FS47Rhythm Rules(nullptr);Rules.UseEmbedded();
 const auto DangerOf=[&Rules](int32 Night){return Rules.Data().Week(Night).Danger;};
 // a gate open in everything but what each case changes: night 5 at SARO's yard at 02:30, approach, the draw forced and ready
 const auto Open=[&DangerOf](int32 Night,double Hour)
 {
  FGate G;G.Night=Night;G.HourOfDay=Hour;G.Seed=47;G.WeekDanger=FMath::Max(.5f,DangerOf(Night));G.bAtSaro=true;G.Attention=60;G.bForceDraw=true;G.OpenFor=1e9;
  return G;
 };
 {
  const FVerdict V=May(Open(5,2.5));
  Check(V.bMay&&V.Mode==EMode::Approach,FString::Printf(TEXT("night 5 at SARO's yard at 02:30, attention 60, nothing else on: it may come, to approach (%s)"),V.Why));
 }
 // ---- nights 1 to 4: never, at any hour, place, attention, seed or danger (the curve's or a forced 1) ----
 {
  bool bNever=true;int32 Asked=0;FString Worst;
  for(int32 Night=1;Night<FromNight;++Night)for(double Hour=0;Hour<24;Hour+=.25)for(const double Att:{0.,12.,18.,30.,50.,60.,75.,100.})
   for(const bool bAway:{false,true})for(const int32 Seed:{0,1,47,123456})for(const float Danger:{DangerOf(Night),1.f})
   {
    FGate G;G.Night=Night;G.HourOfDay=Hour;G.Seed=Seed;G.WeekDanger=Danger;G.bAwayOutdoors=bAway;G.bAtSaro=!bAway;G.Attention=Att;G.bForceDraw=true;G.OpenFor=1e9;
    ++Asked;
    if(May(G).bMay){bNever=false;Worst=FString::Printf(TEXT("night %d %.2f h"),Night,Hour);}
   }
  bool bCurve=true;
  for(int32 Night=1;Night<FromNight;++Night)bCurve&=!(DangerOf(Night)>0.f);
  Check(bNever&&bCurve&&DangerOf(5)>0.f,FString::Printf(TEXT("nights 1 to 4 unchanged: never in %d gates (every hour, place, attention, seed, the curve's danger and a forced 1)%s; the embedded curve is 0 there and above 0 on night 5 (%.2f)"),Asked,Worst.IsEmpty()?TEXT(""):*(TEXT(", came ")+Worst),DangerOf(5)));
 }
 // ---- the week's danger ----
 {
  bool bNone=true;
  for(int32 Night=5;Night<=30;++Night)for(double Hour=22;Hour<30;Hour+=.5){FGate G=Open(Night,FMath::Fmod(Hour,24.));G.WeekDanger=0;bNone&=!May(G).bMay&&FCString::Strcmp(May(G).Why,TEXT("first_days"))==0;}
  Check(bNone&&NightChance(0.f,EMode::Pair)==0.&&!Drawn(1,5,0.f,EMode::Pair),TEXT("with the week's danger at 0 it never comes and is never drawn, whatever the night"));
 }
 // ---- the hours and the places ----
 {
  const auto Why=[](const FGate& G){return FString(May(G).Why);};
  FGate Early=Open(5,23.);FGate Mid=Open(5,1.5);FGate Late=Open(5,5.75);FGate Noon=Open(5,12.);FGate Dusk=Open(5,20.);
  const bool bSaro=Why(Early)==TEXT("tier")&&Why(Mid)==TEXT("tier")&&May(Open(5,2.)).bMay&&Why(Late)==TEXT("hours")&&Why(Noon)==TEXT("tier")&&Why(Dusk)==TEXT("tier");
  FGate A1=Open(5,0.5);A1.bAtSaro=false;A1.bAwayOutdoors=true;FGate A1e=A1;A1e.HourOfDay=23.5;
  FGate A3=Open(16,22.5);A3.bAtSaro=false;A3.bAwayOutdoors=true;FGate A3e=A3;A3e.HourOfDay=21.5;
  FGate A4=Open(23,20.);A4.bAtSaro=false;A4.bAwayOutdoors=true;FGate A4l=A4;A4l.HourOfDay=22.25;
  const bool bAway=May(A1).bMay&&Why(A1e)==TEXT("tier")&&May(A3).bMay&&Why(A3e)==TEXT("tier")&&Why(A4)==TEXT("hours")&&May(A4l).bMay;
  Check(bSaro&&bAway,TEXT("hours: at SARO's yard from 02:00 (the full tier) to 05:30; out on the land from 00:00 in week one and 22:00 in week three (the county's full tier), and never before 22:00 even when the fourth week's dark is full (CE-3)"));
  FGate In=Open(5,2.5);In.bUnderRoof=true;FGate Car=Open(5,2.5);Car.bDriving=true;
  Check(Why(In)==TEXT("inside")&&Why(Car)==TEXT("driving"),TEXT("never to a player under a roof or at the wheel: on foot under the sky only"));
 }
 // ---- the attention: the body of what it already promises ----
 {
  const auto At=[&Open](double Att,bool bSaro){FGate G=Open(5,2.5);G.Attention=Att;G.bAtSaro=bSaro;G.bAwayOutdoors=!bSaro;return May(G);};
  const bool bLadder=FCString::Strcmp(At(11.9,true).Why,TEXT("attention"))==0&&FCString::Strcmp(At(17.9,false).Why,TEXT("attention"))==0&&At(18,true).Mode==EMode::Observe&&At(18,true).bMay
   &&At(49.9,false).Mode==EMode::Observe&&At(50,false).Mode==EMode::Approach&&At(74.9,true).Mode==EMode::Approach&&At(75,false).Mode==EMode::Pair&&At(75,false).bMay
   &&FCString::Strcmp(At(75,true).Why,TEXT("visit_owns"))==0;
  Check(bLadder,TEXT("attention: nothing below Dale's word (18); 18 a small one watches; 50 one comes nearer; 75 two, out on the land (at SARO the attention's own visit owns that level)"));
  Check(KindFor(EMode::Observe,2,1,5)==EKind::Small&&KindFor(EMode::Approach,1,1,5)==EKind::Crab&&KindFor(EMode::Approach,2,1,5)==EKind::Tall&&KindFor(EMode::Pair,0,1,5)==EKind::Small
   &&CompanionFor(EMode::Pair)==EKind::Small&&CompanionFor(EMode::Approach)==EKind::Num&&BrainNight(EMode::Observe,9)==S47Stare::BoldFrom-1&&BrainNight(EMode::Approach,9)==9
   &&!S47Stare::Bold(BrainNight(EMode::Observe,12))&&S47Stare::Bold(BrainNight(EMode::Pair,5)),
   TEXT("who: the small ones watch (and run when stared at, as on the first nights); nearer, the one most bothered (the low one on four legs, the tall one), bold from night 5"));
 }
 // ---- one a night, never on top of a danger, one at a time, the rhythm's rest ----
 {
  FGate Cap=Open(7,2.5);Cap.CapNight=7;FGate Next=Open(8,2.5);Next.CapNight=7;
  FGate Dg=Open(7,2.5);Dg.DangerTonight=1;FGate Big=Open(7,2.5);Big.bBigThingToday=true;
  FGate Busy=Open(7,2.5);Busy.bBusy=true;FGate Rest=Open(7,2.5);Rest.RestLeft=30;FGate Gap=Open(7,2.5);Gap.SinceStart=10;Gap.StartGap=200;
  FGate Off=Open(7,2.5);Off.bCvarOn=false;FGate Dead=Open(7,2.5);Dead.bLive=false;
  Check(!May(Cap).bMay&&FCString::Strcmp(May(Cap).Why,TEXT("cap"))==0&&May(Next).bMay&&!May(Dg).bMay&&!May(Big).bMay&&!May(Busy).bMay&&!May(Rest).bMay&&!May(Gap).bMay
   &&FCString::Strcmp(May(Off).Why,TEXT("off"))==0&&FCString::Strcmp(May(Dead).Why,TEXT("not_live"))==0,
   TEXT("one a night (the next night is open again), never after a danger or the night's big thing, never while something else holds the night, after the rhythm's rest and spacing; s47.alien.InPlay 0 turns it off"));
  FGate Wait=Open(7,2.5);Wait.bForceDraw=false;Wait.OpenFor=0;
  bool bWaits=true;
  for(int32 Seed=0;Seed<400;++Seed)
  {
   Wait.Seed=Seed;Wait.OpenFor=0;
   const bool bDrawnTonight=Drawn(Seed,7,Wait.WeekDanger,EMode::Approach);
   const FString W0=May(Wait).Why;
   Wait.OpenFor=ReadyAfter(Seed,7)+.01;
   bWaits&=bDrawnTonight?(W0==TEXT("wait")&&May(Wait).bMay):(W0==TEXT("not_drawn")&&!May(Wait).bMay);
   bWaits&=ReadyAfter(Seed,7)>=45.&&ReadyAfter(Seed,7)<=165.;
  }
  Check(bWaits,TEXT("drawn, it still waits 45 to 165 s of play with the gate open, so it never comes the moment it may; not drawn, it does not come"));
 }
 // ---- the night's draw ----
 {
  int32 Obs=0,App=0,Pr=0;bool bMono=true,bSame=true;constexpr int32 N=4000;
  for(int32 Seed=0;Seed<N;++Seed)
  {
   const bool bO=Drawn(Seed,9,.5f,EMode::Observe),bA=Drawn(Seed,9,.5f,EMode::Approach),bP=Drawn(Seed,9,.5f,EMode::Pair);
   Obs+=bO;App+=bA;Pr+=bP;bMono&=(!bO||bA)&&(!bA||bP);bSame&=bO==Drawn(Seed,9,.5f,EMode::Observe);
  }
  const auto Near=[](int32 Count,double Want){return FMath::Abs(double(Count)/N-Want)<.04;};
  Check(bMono&&bSame&&Near(Obs,NightChance(.5f,EMode::Observe))&&Near(App,NightChance(.5f,EMode::Approach))&&Near(Pr,NightChance(.5f,EMode::Pair)),
   FString::Printf(TEXT("the night's draw: one roll a night by the seed (a Continue draws the same), widened by their attention (danger .5: %.0f%%, %.0f%%, %.0f%% of nights)"),100.*Obs/N,100.*App/N,100.*Pr/N));
 }
 // ---- never seen at spawn ----
 {
  bool bSafe=true,bAnyOk=false;
  for(double Dist=0;Dist<70;Dist+=1.5)for(double Look=-1;Look<=1.0001;Look+=.05)for(const bool bSeen:{false,true})for(const bool bIn:{false,true})for(const int32 Tier:{0,1})
  {
   S47AlienAI::FSpawnSpot S;S.Dist=Dist;S.LookCos=Look;S.bSeen=bSeen;S.bIndoors=bIn;S.bWalkable=Tier==0;
   if(!S47AlienAI::SpawnOk(S,SpawnMin(SpawnNearM),Tier))continue;
   bAnyOk=true;
   bSafe&=!S.bSeen&&!S.bIndoors&&S.LookCos<=S47AlienAI::SpawnConeCos&&S.Dist>=SpawnMinM;
  }
  Check(bSafe&&bAnyOk&&SpawnMin(1)>=SpawnMinM&&SpawnMin(SpawnNearM)>=SpawnMinM,FString::Printf(TEXT("never seen at spawn: every spot allowed is out of sight, out of the view (70 degrees each way), under the sky and %.0f m off or more"),SpawnMinM));
 }
 // ---- the consequence ----
 {
  bool bAll=true;FString Bad;
  for(int32 Ki:{int32(EKind::Small),int32(EKind::Crab),int32(EKind::Tall),int32(EKind::Pale)})for(int32 Bits=0;Bits<128;++Bits)
  {
   FOutcome O;O.Kind=EKind(Ki);O.Mode=Bits&64?EMode::Pair:EMode::Approach;O.bSeen=Bits&1;O.bFroze=Bits&2;O.bLit=Bits&4;O.bFledNear=Bits&8;O.bPhoto=Bits&16;O.bInside=Bits&32;O.Nearest=Bits&2?6.:14.;
   const FConsequence C=ConsequenceOf(O,TEXT("02:41"),(Bits&1)==0);
   const bool bGood=!C.Record.IsEmpty()&&C.Points>=1&&C.Points<=MostPoints&&C.bSeenRecord==O.bSeen&&!C.Record.ToLower().Contains(TEXT("taken"))&&!C.Record.ToLower().Contains(TEXT("grey"))
    &&!S47Marginalia::NamesKind(C.Record)&&C.Record.StartsWith(TEXT("02:41"))&&(!O.bLit||C.Record.Contains(TEXT("lamp")));
   if(!bGood&&Bad.IsEmpty())Bad=C.Record;
   bAll&=bGood;
  }
  FOutcome Quiet;FOutcome Stared;Stared.bSeen=true;Stared.bFroze=true;Stared.bLit=true;Stared.bFledNear=true;Stared.Nearest=4;
  Check(bAll&&ConsequenceOf(Stared,TEXT("03:00"),false).Points>ConsequenceOf(Quiet,TEXT("03:00"),false).Points,
   FString::Printf(TEXT("every meeting leaves a record in the player's words (never naming them, never 'taken') and their attention; staring it down, the lamp and walking at it earn more than keeping still%s"),Bad.IsEmpty()?TEXT(""):*(TEXT(": ")+Bad)));
  Check(S47CloseEncounter::OfRecord(RecordKey(5,true))==S47CloseEncounter::EKind::CE3&&S47CloseEncounter::OfRecord(RecordKey(5,false))==S47CloseEncounter::EKind::None&&RecordKey(6,true)!=RecordKey(5,true),
   TEXT("the record seen is a CE-3 (its key ends _visit); felt but not seen it is no close encounter"));
  S47Dossier::EKind DK=S47Dossier::EKind::None;int32 DN=0;
  bool bClaims=true;
  for(const EKind K:{EKind::Small,EKind::Crab,EKind::Tall})
   bClaims&=S47Dossier::ClaimKind(PhotoClaimKey(K,6),DK,DN)&&int32(DK)==DossierKindOf(K)&&DN==6&&AttentionKindOf(K)==int32(FS47Attention::KindOfDossier(DossierKindOf(K)));
  Check(bClaims,TEXT("a photograph of one makes the strange claim of its own kind and night (paid at OPS as before), and its attention goes to that kind"));
 }
 return bOk;
}
