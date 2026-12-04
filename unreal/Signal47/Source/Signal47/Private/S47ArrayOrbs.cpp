#include "S47ArrayOrbs.h"
#include "S47NightRhythm.h"
#include "S47DuskOrb.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"
#include <limits>

// SCEN-ARRAYORBS-20261121: the pure part of scenario A (S47ArrayOrbs.h). The world's part is S47ArrayOrbsPlay.cpp.
namespace S47ArrayOrbsLocal
{
 TAutoConsoleVariable<int32> CvArrayOrbs(TEXT("s47.scen.ArrayOrbs"),1,TEXT("Scenario A, the lights over the antennas (ALIEN_SCENARIOS_20261121): 1 nights 2 to 7, 18:30 to 23:15, the dusk orbs' visits carry the receiver's drop-outs on S-02 and S-03, the cabinets' pilots in step, Earl on 1420, the fourth light over the truck from the third evening, the tape at the cabinet, the morning log and S-03's scorch, and once from night 5 after 22 the close pass; 0 the dusk orb exactly as before."));
 TAutoConsoleVariable<int32> CvOrbsNight(TEXT("s47.m1.OrbsNight"),1,TEXT("M1 orbs night: scenario A's forewarning always leads to a visit the same evening (seen from the yard and the control room), and the Director's older dusk lights do not come the night before the scenario's first. 0 = as before."),ECVF_Default);
 constexpr uint32 SaltOwed=0x4f574431u;
 constexpr uint32 SaltPlace=0x414f5031u,SaltTarget=0x414f5432u,SaltDrop=0x414f4433u;
 // The words a record may not have (the brief's list, as the cattle guard's Plain).
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("craft"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("drone"),TEXT("ship")})if(L.Contains(W))return false;
  return true;
 }
 uint32 Mix(uint32 X){X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;X^=X>>16;return X;}
 float Unit(uint32 X){return float(Mix(X)%100000u)/100000.f;}
}

const TCHAR* const FS47ArrayOrbs::Places[3]={TEXT("array"),TEXT("saro_yard"),TEXT("land:flat_north")};

bool FS47ArrayOrbs::Enabled(){return S47ArrayOrbsLocal::CvArrayOrbs.GetValueOnGameThread()!=0;}
bool FS47ArrayOrbs::OrbsNight(){return S47ArrayOrbsLocal::CvOrbsNight.GetValueOnAnyThread()!=0;}
double FS47ArrayOrbs::OwedHour(int32 GameSeed,int32 Night)
{
 // The seed's and the night's: a Continue draws the same hour.
 return OwedFromHour+OwedSpanHours*FS47NightRhythm::Roll(GameSeed,Night,S47ArrayOrbsLocal::SaltOwed);
}

FString FS47ArrayOrbs::PlaceFor(int32 Seed)
{
 const float R=FS47NightRhythm::Roll(Seed,1,S47ArrayOrbsLocal::SaltPlace);
 return Places[R<.7f?0:R<.9f?1:2];
}
FString FS47ArrayOrbs::NextTarget(int32 Seed){return FS47NightRhythm::Roll(Seed,1,S47ArrayOrbsLocal::SaltTarget)<.5f?FString(TEXT("farm")):FString(TEXT("windmill"));}

int32 FS47ArrayOrbs::DropoutAt(double Age,int32 Seed)
{
 using namespace S47ArrayOrbsLocal;
 if(!FMath::IsFinite(Age)||Age<4.)return 0;
 // Walk the written-out gaps from four seconds: each step a wait of 6 to 13 s, then a drop of 0.7 to 1.6 s on one of the two.
 double T=4.;int32 Dish=1;
 for(uint32 K=0;K<4000;++K)
 {
  const uint32 Base=uint32(Seed)*2654435761u^SaltDrop^(K*0x9e3779b9u);
  const double Wait=6.+7.*Unit(Base),Len=.7+.9*Unit(Base^0x51u);
  // By turns, now and then the same one twice.
  if(K>0&&Unit(Base^0xa7u)>.25f)Dish=3-Dish;
  const double From=T+Wait;
  if(Age<From)return 0;
  if(Age<From+Len)return Dish;
  T=From+Len;
 }
 return 0;
}

const TCHAR* FS47ArrayOrbs::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Forewarning:return TEXT("forewarning");
  case EPhase::Visit:return TEXT("visit");case EPhase::After:return TEXT("after");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}

int32 FS47ArrayOrbs::VisitBegan(int32 Night,double Clock)
{
 if(!NightOpen(Night))return Evening;
 if(VisitNight!=Night){++Evening;VisitNight=Night;}
 bUp=true;bWasFled=false;VisitDrops=0;LastDrop=0;VisitFrom=FMath::IsFinite(Clock)?Clock:-1;
 return Evening;
}

bool FS47ArrayOrbs::VisitEnded(int32 Night,double Clock,bool bWasOut)
{
 if(!bUp)return false;
 bUp=false;LastDrop=0;
 // Nobody went out to them: the morning log shows the holes (the latest such visit's; one a game's morning at most).
 if(!bWasOut&&!bLogDone&&VisitDrops>0&&FMath::IsFinite(Clock))
 {
  const double Day=86400.,Start=FMath::FloorToDouble(Clock/Day)*Day;
  LogClock=(Clock<Start+LogHour*3600.?Start:Start+Day)+LogHour*3600.;LogNight=Night;
  LogFromClock=VisitFrom>=0?VisitFrom:Clock;LogUntilClock=Clock;LogDropCount=VisitDrops;
 }
 // The first visit with drop-outs leaves its scorch at S-03 for the morning (once a game).
 if(ScorchNight==0&&VisitDrops>0){ScorchNight=Night;return true;}
 return false;
}

FS47ArrayOrbs::FOut FS47ArrayOrbs::Step(double Dt,const FIn& In,float Roll)
{
 FOut O;
 if(In.Night!=StepNight)StepNight=In.Night;
 // The morning log comes due whatever the night is (it was earned on an open night), at SARO.
 if(LogClock>0&&!bLogDone&&In.Clock>=LogClock&&In.bAtSaro&&Enabled()){bLogDone=true;O.bLog=true;}
 if(!Enabled()||!In.bLive){P=EPhase::Off;return O;}
 if(!NightOpen(In.Night)){P=Evening>0&&In.Night>LastNight?EPhase::Done:EPhase::Off;return O;}
 if(In.bVisit&&bUp)
 {
  P=EPhase::Visit;
  if(!In.bFled)
  {
   O.Drop=DropoutAt(In.Age,In.Seed);
   if(O.Drop!=0&&O.Drop!=LastDrop){O.bDropStart=true;++VisitDrops;if(In.bRecording&&In.bNearCabinet)++TapeHeard;}
  }
  LastDrop=O.Drop;
  if(In.bFled&&!bWasFled){bWasFled=true;if(!bClosed){bClosed=true;O.bClose=true;O.Attention=AttentionFor(In.Night,Roll);}}
  if(!bTaped&&TapeHeard>=TapeDrops){bTaped=true;O.bTape=true;}
  return O;
 }
 LastDrop=0;
 if(!HourOpen(In.Hour)){P=PassNight>0?EPhase::Done:EPhase::Waiting;return O;}
 P=VisitNight==In.Night?EPhase::After:EPhase::Forewarning;
 // M1-ORBS-NIGHT-20261122: the forewarning is a promise. Past the night's own hour, with the player at SARO (the yard counts), and no visit
 // yet tonight: ask for it now. (The pure part only says when; the Director starts it and retries until the window shuts.)
 if(P==EPhase::Forewarning&&OrbsNight()&&In.bAtSaro&&!In.bVisit&&In.Hour>=OwedHour(In.GameSeed,In.Night))O.bOwed=true;
 // Earl, the evenings after the first visit, once a game.
 if(CallerNight==0&&Evening>0&&VisitNight<In.Night&&CallerHour(In.Hour))O.bCaller=true;
 // The close pass: once a game, from night 5 after 22, after the third evening; a night's draw; never on top of anything.
 if(PassNight==0&&PassTriedNight!=In.Night&&Evening>=ChangeEvening&&PassOpen(In.Night,In.Hour)&&In.bGroundFree&&In.bAtSaro)
 {
  if(FMath::Clamp(Roll,0.f,1.f)<PassChance)O.bPass=true;else PassTriedNight=In.Night;
 }
 if(PassNight>0)P=EPhase::Done; // the close pass was the last of it
 return O;
}

S47J::FObj FS47ArrayOrbs::Save() const
{
 auto O=S47J::New();
 if(Evening>0){S47J::Set(O,TEXT("evenings"),Evening);S47J::Set(O,TEXT("visitNight"),VisitNight);}
 if(CallerNight>0)S47J::Set(O,TEXT("caller"),CallerNight);
 if(PassNight>0)S47J::Set(O,TEXT("pass"),PassNight);
 if(PassTriedNight>0)S47J::Set(O,TEXT("passTried"),PassTriedNight);
 if(ScorchNight>0)S47J::Set(O,TEXT("scorch"),ScorchNight);
 if(LogClock>0){S47J::Set(O,TEXT("logAt"),LogClock);S47J::Set(O,TEXT("logNight"),LogNight);S47J::Set(O,TEXT("logFrom"),LogFromClock);S47J::Set(O,TEXT("logUntil"),LogUntilClock);S47J::Set(O,TEXT("logDrops"),LogDropCount);}
 if(bLogDone)S47J::Set(O,TEXT("logDone"),true);
 if(bClosed)S47J::Set(O,TEXT("closed"),true);
 if(bTaped)S47J::Set(O,TEXT("taped"),true);
 return O;
}
void FS47ArrayOrbs::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 Evening=FMath::Clamp(S47J::Int(O,TEXT("evenings")),0,100);VisitNight=FMath::Clamp(S47J::Int(O,TEXT("visitNight")),0,1000);
 CallerNight=FMath::Clamp(S47J::Int(O,TEXT("caller")),0,1000);PassNight=FMath::Clamp(S47J::Int(O,TEXT("pass")),0,1000);
 PassTriedNight=FMath::Clamp(S47J::Int(O,TEXT("passTried")),0,1000);ScorchNight=FMath::Clamp(S47J::Int(O,TEXT("scorch")),0,1000);
 const double At=S47J::Num(O,TEXT("logAt"),-1);LogClock=FMath::IsFinite(At)&&At>0&&At<1e10?At:-1;LogNight=FMath::Clamp(S47J::Int(O,TEXT("logNight")),0,1000);
 LogFromClock=S47J::Num(O,TEXT("logFrom"),-1);LogUntilClock=S47J::Num(O,TEXT("logUntil"),-1);LogDropCount=FMath::Clamp(S47J::Int(O,TEXT("logDrops")),0,10000);
 if(!FMath::IsFinite(LogFromClock))LogFromClock=-1;if(!FMath::IsFinite(LogUntilClock))LogUntilClock=-1;
 bLogDone=S47J::Bool(O,TEXT("logDone"));bClosed=S47J::Bool(O,TEXT("closed"));bTaped=S47J::Bool(O,TEXT("taped"));
 // A visit up at the save is not up after a Continue (the Director's event is not resumed as the scenario's): nothing half-counted.
 bUp=false;
}

FString FS47ArrayOrbs::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("saro_yard"))return TEXT("over the yard");
 if(PlaceId==TEXT("land:flat_north"))return TEXT("over the flat north of the station");
 return TEXT("over S-02 and S-03");
}
FString FS47ArrayOrbs::CallerLine()
{
 return TEXT("And I had a fellow call in from out past the county road, says he was driving by the radio place at sundown and there were lights over the dishes out there. Low, he says, little ones, going from one dish to the next like they were reading the meters. Well, somebody's working late. That's all I'll say.");
}
FString FS47ArrayOrbs::SeenRecord(const FString& Clock,const FString& Where,int32 Lights,bool bTruck)
{
 static const TCHAR* const N[]={TEXT("no"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four")};
 return FString::Printf(TEXT("At %s, from the ground by the array: %s small lights %s, moving from one dish to the next and holding at each, with the antennas against them in the frame.%s"),*Clock,N[FMath::Clamp(Lights,0,4)],*Where,
  bTruck?TEXT(" One of them did not move with the others. It stood over the truck in the yard, a few yards above the roof, the whole time."):TEXT(""));
}
FString FS47ArrayOrbs::CloseRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s I walked straight at the nearest of the lights. At about twenty feet it went straight up, faster than anything I could follow, and the others with it. The hum near it stopped at the same instant, not fading. They keep their distance."),*Clock);
}
FString FS47ArrayOrbs::TapeRecord(const FString& Clock,int32 Drops,const FString& Toward)
{
 return FString::Printf(TEXT("At %s, the field recorder running at the cabinet while the lights were over the dishes: %d drop-outs, a relay click and a short crackle each, S-02 and S-03 by turns. Laid against the array log the gaps keep a pattern, and the strip's timing puts it off toward %s."),*Clock,FMath::Max(Drops,0),*Toward);
}
FString FS47ArrayOrbs::LogRecord(const FString& From,const FString& Until,int32 Drops)
{
 return FString::Printf(TEXT("The morning log: between %s and %s last night S-02 and S-03 have holes in their integration, %d short gaps of a second or so, the two antennas by turns, nothing on the others. No fault was logged and nothing was switched."),*From,*Until,FMath::Max(Drops,1));
}
FString FS47ArrayOrbs::ScorchRecord()
{
 return TEXT("At S-03 in daylight: the porcelain insulators on its feed are scorched brown on the side toward S-02, and the head of one bolt on the mount has a green sheen on it, like old copper, though it is steel and was bright last week.");
}

double FS47ArrayOrbs::FleeAt(double SeenK){return S47Sneak::ScenNearM(FS47DuskOrb::FleeRange,SeenK);}

bool FS47ArrayOrbs::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s array orbs: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The place: the array most, the yard and the flat each sometimes, the seed's.
 {
  int32 A=0,Y=0,F=0,Farm=0;bool bSame=true;
  for(int32 Seed=1;Seed<=500;++Seed){const FString P0=PlaceFor(Seed);A+=P0==Places[0];Y+=P0==Places[1];F+=P0==Places[2];Farm+=NextTarget(Seed)==TEXT("farm");bSame&=P0==PlaceFor(Seed)&&NextTarget(Seed)==NextTarget(Seed);}
  Check(A>Y&&Y>F&&F>15&&A+Y+F==500&&Farm>150&&Farm<350&&bSame,FString::Printf(TEXT("the place is the seed's: the array %d, the yard %d, the flat north %d of 500; the tape points to the farm in %d"),A,Y,F,Farm));
 }
 // Gating: nights 2 to 7, 18:30 to 23:15; the close pass from night 5 after 22 only; Earl in the evening.
 {
  bool bN=true,bH=true,bP=true;
  for(int32 N=1;N<=30;++N){bN&=NightOpen(N)==(N>=2&&N<=7);for(double H=12;H<30;H+=.05)bP&=PassOpen(N,H)==(N>=5&&N<=7&&H>=22&&H<23.25);}
  for(double H=0;H<24;H+=.05)bH&=HourOpen(H)==(H>=18.5&&H<23.25);
  Check(bN&&bH&&bP&&!NightOpen(1)&&!NightOpen(8),TEXT("week one only, nights 2 to 7, 18:30 to 23:15; the close pass from night 5 at 22:00 to 23:15"));
 }
 // The drop-outs: none at first, short, the two by turns, the same for the same seed, some in every visit of a minute or more.
 {
  bool bShort=true,bBoth=true,bSame=true,bEarly=true;
  for(int32 Seed=0;Seed<60;++Seed)
  {
   int32 Run=0,Longest=0,S2=0,S3=0,Starts=0,Last=0;
   for(double A=0;A<300;A+=.05)
   {
    const int32 D=DropoutAt(A,Seed);bSame&=D==DropoutAt(A,Seed);if(A<4)bEarly&=D==0;
    if(D!=0){++Run;Longest=FMath::Max(Longest,Run);}else Run=0;
    if(D!=0&&D!=Last){++Starts;S2+=D==1;S3+=D==2;}
    Last=D;
   }
   bShort&=Longest*.05<=1.7&&Starts>=15&&Starts<=55;bBoth&=S2>3&&S3>3;
  }
  Check(bShort&&bBoth&&bSame&&bEarly&&DropoutAt(std::numeric_limits<double>::quiet_NaN(),1)==0,TEXT("drop-outs: none in the first 4 s, at most 1.6 s, S-02 and S-03 by turns, the same every time for the visit's seed"));
 }
 // Three visits: the third is the one with four lights and one over the truck; one count a night.
 {
  FS47ArrayOrbs G;
  const int32 E1=G.VisitBegan(2,2*86400.-5*3600.);G.VisitEnded(2,2*86400.-4.9*3600.,true);
  const int32 E1b=G.VisitBegan(2,2*86400.-2*3600.);G.VisitEnded(2,2*86400.-1.9*3600.,true);
  const int32 E2=G.VisitBegan(4,4*86400.-5*3600.);G.VisitEnded(4,4*86400.-4.9*3600.,true);
  const int32 E3=G.VisitBegan(5,5*86400.-5*3600.);
  const int32 E0=G.VisitBegan(9,9*86400.-5*3600.);
  Check(E1==1&&E1b==1&&E2==2&&E3==3&&E0==3&&!OverTruck(2)&&OverTruck(3)&&FlightLights(1,1)==1&&FlightLights(3,1)==3&&FlightLights(2,9)==3,TEXT("one evening a night; the third has three in flight and the fourth over the truck; a night outside the week counts nothing"));
 }
 // A visit stepped: drop-outs counted; the recorder at the cabinet keeps the pattern after three; walking up makes them go, once.
 {
  FS47ArrayOrbs G;G.VisitBegan(3,3*86400.-4*3600.);
  FIn In;In.Night=3;In.Hour=20;In.Clock=3*86400.-4*3600.;In.bLive=true;In.bVisit=true;In.Seed=7;In.bAtSaro=true;In.bOutside=true;In.bNearCabinet=true;In.bRecording=true;
  int32 Starts=0,Tapes=0,Closes=0,Att=0,FledDrops=0;
  for(double A=0;A<120;A+=.05){In.Age=A;const FOut O=G.Step(.05,In,.5f);Starts+=O.bDropStart;Tapes+=O.bTape;}
  In.bFled=true;for(int32 I=0;I<40;++I){In.Age+=.05;const FOut O=G.Step(.05,In,.9f);Closes+=O.bClose;Att+=O.Attention;FledDrops+=O.Drop!=0;}
  Check(G.Phase()==EPhase::Visit&&Starts>=4&&Tapes==1&&G.Taped()&&Closes==1&&Att==0&&FledDrops==0&&G.Closed(),FString::Printf(TEXT("a visit: %d drop-outs, the pattern on the tape once, walking up sends them up once (no drop-out after), no attention on night 3"),Starts));
  const bool bScorch=G.VisitEnded(3,In.Clock+600,true);
  Check(bScorch&&G.Scorched()==3&&G.LogDue()<0&&!G.VisitEnded(3,In.Clock+700,true),TEXT("the first visit with drop-outs leaves S-03's scorch for the morning; out on the ground, no morning log"));
  FS47ArrayOrbs H;H.VisitBegan(6,6*86400.-4*3600.);FIn I6=In;I6.Night=6;I6.bFled=false;I6.Age=30;H.Step(.05,I6,.9f);I6.bFled=true;I6.Age=31;
  Check(H.Step(.05,I6,.99f).Attention==4&&AttentionFor(4,.99f)==0&&AttentionFor(5,0)==2,TEXT("from night 5 walking up to them raises their attention 2 to 4 (Lights); never before"));
 }
 // Stayed inside: the morning log at seven, at SARO, once; none if nothing dropped out.
 {
  FS47ArrayOrbs G;const double C0=3*86400.-4*3600.;G.VisitBegan(3,C0);
  FIn In;In.Night=3;In.Hour=20;In.Clock=C0;In.bLive=true;In.bVisit=true;In.Seed=11;In.bAtSaro=true;
  for(double A=0;A<60;A+=.05){In.Age=A;G.Step(.05,In,.5f);}
  G.VisitEnded(3,C0+3600,false);
  const double Due=G.LogDue();
  FIn M7=In;M7.bVisit=false;M7.Night=4;M7.Hour=7.1;M7.Clock=Due+300;M7.bAtSaro=true;
  FIn M6=M7;M6.Clock=Due-600;
  const bool bEarly=G.Step(.05,M6,.5f).bLog;const bool bNow=G.Step(.05,M7,.5f).bLog;const bool bAgain=G.Step(.05,M7,.5f).bLog;
  FS47ArrayOrbs Q;Q.VisitBegan(3,C0);Q.VisitEnded(3,C0+3,false);
  Check(FMath::IsNearlyEqual(FMath::Fmod(Due,86400.),7*3600.)&&Due>C0&&!bEarly&&bNow&&!bAgain&&Q.LogDue()<0,TEXT("stayed inside: the morning log at seven the next day, once; nothing dropped out, nothing logged"));
 }
 // Earl the evenings after the first visit, once; the close pass once, from night 5 after 22, after the third evening, by the night's draw.
 {
  FS47ArrayOrbs G;FIn In;In.bLive=true;In.bAtSaro=true;In.Night=2;In.Hour=20;
  const bool bBefore=G.Step(.05,In,.1f).bCaller;
  G.VisitBegan(2,2*86400.-4*3600.);G.VisitEnded(2,2*86400.-3.9*3600.,true);
  In.Hour=21;const bool bSame=G.Step(.05,In,.1f).bCaller;
  In.Night=3;In.Hour=20;const bool bNext=G.Step(.05,In,.1f).bCaller;G.CallerAired(3);const bool bOnce=G.Step(.05,In,.1f).bCaller;
  In.Night=5;In.Hour=22.5;const bool bPassEarly=G.Step(.05,In,.1f).bPass; // only two evenings
  G.TestEvenings(3);In.Hour=21.9;const bool bPassHour=G.Step(.05,In,.1f).bPass;
  In.Hour=22.5;In.bGroundFree=false;const bool bHeld=G.Step(.05,In,.1f).bPass;In.bGroundFree=true;
  In.Night=4;const bool bNight4=G.Step(.05,In,.1f).bPass;
  In.Night=5;const bool bMiss=G.Step(.05,In,.9f).bPass;const bool bMissAgain=G.Step(.05,In,.1f).bPass; // the night's draw failed: not again tonight
  In.Night=6;const bool bPass=G.Step(.05,In,.1f).bPass;G.PassStarted(6);In.Night=7;const bool bAfter=G.Step(.05,In,.1f).bPass;
  Check(!bBefore&&!bSame&&bNext&&!bOnce&&!bPassEarly&&!bPassHour&&!bHeld&&!bNight4&&!bMiss&&!bMissAgain&&bPass&&!bAfter&&G.Phase()==EPhase::Done,
   TEXT("Earl the evening after the first visit, once; the close pass once a game, nights 5 to 7 after 22, after the third evening, never on held ground"));
 }
 // M1-ORBS-NIGHT-20261122: the forewarning's owed visit: never before its hour, only with the player at SARO, once the night has its visit it is
 // not asked again, and the older dusk lights are held only the night before the scenario's first.
 {
  bool bHourOk=true,bSpread=false;double Lo=99,Hi=0;
  for(int32 Seed=1;Seed<=200;++Seed)for(int32 N=FirstNight;N<=LastNight;++N){const double H=OwedHour(Seed,N);bHourOk&=H>=OwedFromHour&&H<OwedFromHour+OwedSpanHours&&H==OwedHour(Seed,N)&&H+.1<UntilHour;Lo=FMath::Min(Lo,H);Hi=FMath::Max(Hi,H);}
  bSpread=Hi-Lo>1.5;
  FS47ArrayOrbs G;FIn In;In.bLive=true;In.bAtSaro=true;In.Night=3;In.GameSeed=77;
  const double H0=OwedHour(77,3);
  In.Hour=H0-.1;const bool bEarly=G.Step(.05,In,.9f).bOwed;
  In.Hour=H0+.01;const bool bDue=G.Step(.05,In,.9f).bOwed&&G.Phase()==EPhase::Forewarning;
  In.bAtSaro=false;const bool bAway=G.Step(.05,In,.9f).bOwed;In.bAtSaro=true;
  In.Hour=23.3;const bool bShut=G.Step(.05,In,.9f).bOwed;
  In.Hour=H0+.01;G.VisitBegan(3,3*86400.-4*3600.);In.bVisit=true;In.Age=3;const bool bUpNow=G.Step(.05,In,.9f).bOwed;
  G.VisitEnded(3,3*86400.-3.9*3600.,true);In.bVisit=false;const bool bAfter=G.Step(.05,In,.9f).bOwed;
  In.Night=1;In.Hour=20;FS47ArrayOrbs F;const bool bN1=F.Step(.05,In,.9f).bOwed;
  Check(bHourOk&&bSpread&&!bEarly&&bDue&&!bAway&&!bShut&&!bUpNow&&!bAfter&&!bN1&&HoldsOldDusk(1)&&!HoldsOldDusk(2)&&!HoldsOldDusk(8),
   TEXT("M1 orbs night: the owed visit comes from its hour (19:00 to 21:30, the seed's) with the player at SARO, never early, never after 23:15, never twice a night, never on night 1; the older dusk lights are held on night 1 only"));
 }
 // Save and load; off with the switch or outside a live game.
 {
  FS47ArrayOrbs G;G.VisitBegan(2,2*86400.-4*3600.);G.VisitEnded(2,2*86400.-3*3600.,true);G.CallerAired(3);G.PassStarted(6);
  FS47ArrayOrbs L;L.Load(S47J::Read(S47J::Write(G.Save())));
  FS47ArrayOrbs N;FIn In;In.Night=3;In.Hour=20;In.bVisit=true;In.Age=30;In.bLive=false;N.VisitBegan(3,0);
  const FOut O=N.Step(.05,In,.5f);
  Check(L.Evenings()==1&&L.LastVisitNight()==2&&L.Caller()==3&&L.Pass()==6&&!L.VisitUp()&&O.Drop==0&&!O.bCaller&&N.Phase()==EPhase::Off,TEXT("it keeps across a Continue; nothing outside a live game (and with s47.scen.ArrayOrbs 0)"));
 }
 // The words: when, where, what was seen and heard; never what it is.
 {
  const FString All=CallerLine()+SeenRecord(TEXT("20:12"),PlaceWords(Places[0]),4,true)+CloseRecord(TEXT("20:20"))+TapeRecord(TEXT("20:30"),5,TEXT("the Alderete place"))+LogRecord(TEXT("21:05"),TEXT("21:40"),6)+ScorchRecord();
  Check(S47ArrayOrbsLocal::Plain(All)&&SeenRecord(TEXT("20:12"),PlaceWords(Places[1]),2,false).Contains(TEXT("yard"))&&SeenRecord(TEXT("20:12"),PlaceWords(Places[0]),4,true).Contains(TEXT("truck"))&&CallerLine().Contains(TEXT("dishes"))&&TapeRecord(TEXT("20:30"),5,TEXT("the windmill")).Contains(TEXT("windmill")),
   TEXT("the records say when, where and what was there; they name nothing"));
 }
 // SNEAK-REST-20261204 (s47.scen.SneakRest): crouched with the lamp off at a creep the lights go up from a person nearer; a share of 1
 // (standing, lit, faster than a creep, or the rule off) as before to the bit.
 {
  const double Low=S47Sneak::ScenSeen(1,false,.95,true),Off=S47Sneak::ScenSeen(1,false,.95,false),Lit=S47Sneak::ScenSeen(1,true,.95,true);
  const double Up=FleeAt(1.),Down=FleeAt(Low);
  Check(Up==FS47DuskOrb::FleeRange&&FleeAt(Off)==FS47DuskOrb::FleeRange&&FleeAt(Lit)==FS47DuskOrb::FleeRange&&FleeAt(std::numeric_limits<double>::quiet_NaN())==FS47DuskOrb::FleeRange
   &&Down<Up-2.&&Down>=FS47DuskOrb::FleeRange*S47Sneak::ScenHeardMin,
   FString::Printf(TEXT("SNEAK-REST: scen A seen late (low, dark): the lights go up from a person at %.1f m standing, %.1f m crouched with the lamp off (lit or s47.scen.SneakRest 0: as standing)"),Up,Down));
 }
 return OK;
}
