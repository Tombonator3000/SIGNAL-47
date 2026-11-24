#include "S47AlienAgenda.h"
#include "HAL/IConsoleManager.h"
#include "S47Taken.h"
#include "S47NightRhythm.h"

// ALIEN-AGENDA-20261124: see the header. Pure but the two switches, the night now and the answer's window.
namespace S47AlienAgendaLocal
{
 TAutoConsoleVariable<int32> CvAgenda(TEXT("s47.alien.Agenda"),1,TEXT("ALIEN-AGENDA-20261124 (Tom 24 Nov, ALIEN_AGENDA.md): 1 the crew's hidden agenda steers what already exists, one phase a night (Survey 1-7, Sample 8-14, Listener 15-21, Retrieve 22-30, Gone after 30): a table of weights on the rhythm's per-night chances (S47AlienAgenda.h), the Pale One finds again first in Sample and Retrieve, the Tall One holds in Listener, the sabotage takes the dish mended last, the far observer nearer each night in Retrieve, a light that answers after a big take or a taking, the lights leaving on night 30, the land's traces drawn toward one place of the save. Never a gate opened: every taking through FS47Taken::Gate, the danger caps as they are. Nothing is said. 0 exactly as before. Read each time."));
 TAutoConsoleVariable<int32> CvAfter(TEXT("s47.alien.AfterThirty"),1,TEXT("ALIEN-AGENDA-20261124: after Continue past night 30: 1 nights 31-35 the cryptids only, from night 36 the crew's four phases again a week each, every 28-night cycle a step harder (S47AlienAgenda::HarderPerStep, at most MaxStep); 0 the crew does not come back after night 30. Only with s47.alien.Agenda 1."));
 int32 ForceOn=-1,ForceAfter=-1;
 int32 NightNow=0;
 double AnswerFrom=-1;bool bAnswered=true;
 int32 TrailSeed=0;bool bTrailSet=false;S47AlienAgenda::ETrail TrailSaved=S47AlienAgenda::ETrail::Wagon;

 // The rhythm's ids by what they pull on (director.json's events; S47RhythmDefaults.inl). The figures that may be a cryptid (the figure
 // on the rise, in the beam, across the road: S47RoadGlimpse's shade) and every danger shape are not here: they stay as they are.
 struct FIdPull{const TCHAR* Id;ES47AgendaPull Pull;};
 const FIdPull IdPulls[]={
  {TEXT("grey_errand"),ES47AgendaPull::Errand},
  {TEXT("peek"),ES47AgendaPull::Peek},{TEXT("town_peek"),ES47AgendaPull::Peek},{TEXT("eyes_window"),ES47AgendaPull::Peek},
  {TEXT("roof_steps"),ES47AgendaPull::Touch},{TEXT("empty_car"),ES47AgendaPull::Touch},{TEXT("service_door_open"),ES47AgendaPull::Touch},
  {TEXT("fence_tap"),ES47AgendaPull::Touch},{TEXT("antenna_creak"),ES47AgendaPull::Touch},{TEXT("hood_warm"),ES47AgendaPull::Touch},
  {TEXT("landing_trace"),ES47AgendaPull::Touch},{TEXT("bay_door"),ES47AgendaPull::Touch},{TEXT("cairn_stones"),ES47AgendaPull::Touch},
  {TEXT("school_swing"),ES47AgendaPull::Touch},{TEXT("windmill_knock"),ES47AgendaPull::Touch},
  {TEXT("farm_lights"),ES47AgendaPull::FarLight},{TEXT("town_lights"),ES47AgendaPull::FarLight},{TEXT("sky_high"),ES47AgendaPull::FarLight},
  {TEXT("sky_formation"),ES47AgendaPull::FarLight},{TEXT("flyover"),ES47AgendaPull::FarLight},{TEXT("highway_ufo"),ES47AgendaPull::FarLight},
  {TEXT("response_lights"),ES47AgendaPull::FarLight},{TEXT("dish_lights"),ES47AgendaPull::FarLight},
  {TEXT("carcass"),ES47AgendaPull::Animal},{TEXT("cattle_ring"),ES47AgendaPull::Animal},{TEXT("dogs_hush"),ES47AgendaPull::Animal},
  {TEXT("animals_flee"),ES47AgendaPull::Animal},{TEXT("trough_birds"),ES47AgendaPull::Animal},
  {TEXT("missing_person"),ES47AgendaPull::Missing},{TEXT("truck_tracks"),ES47AgendaPull::Missing},
  {TEXT("array_burst"),ES47AgendaPull::Signal},{TEXT("extra_pulse"),ES47AgendaPull::Signal},{TEXT("wrong_source"),ES47AgendaPull::Signal},
  {TEXT("quiet_zone"),ES47AgendaPull::Signal},{TEXT("s03_failure"),ES47AgendaPull::Signal},
  {TEXT("service_presence"),ES47AgendaPull::AtSaro},{TEXT("close_pass"),ES47AgendaPull::AtSaro},{TEXT("array_presence"),ES47AgendaPull::AtSaro},
  {TEXT("observer"),ES47AgendaPull::AtSaro},{TEXT("door_visit"),ES47AgendaPull::AtSaro},
  {TEXT("town_blackout"),ES47AgendaPull::Retrieve},{TEXT("landing"),ES47AgendaPull::Retrieve},{TEXT("car_dies"),ES47AgendaPull::Retrieve},
 };
}

bool S47AlienAgenda::On()
{
 using namespace S47AlienAgendaLocal;
 return ForceOn>=0?ForceOn!=0:CvAgenda.GetValueOnGameThread()!=0;
}
bool S47AlienAgenda::AfterThirty()
{
 using namespace S47AlienAgendaLocal;
 return ForceAfter>=0?ForceAfter!=0:CvAfter.GetValueOnGameThread()!=0;
}
S47AlienAgenda::FTestHold::FTestHold(int32 bOn,int32 bAfter)
{
 WasOn=S47AlienAgendaLocal::ForceOn;WasAfter=S47AlienAgendaLocal::ForceAfter;
 S47AlienAgendaLocal::ForceOn=bOn;if(bAfter>=0)S47AlienAgendaLocal::ForceAfter=bAfter;
}
S47AlienAgenda::FTestHold::~FTestHold(){S47AlienAgendaLocal::ForceOn=WasOn;S47AlienAgendaLocal::ForceAfter=WasAfter;}

ES47AgendaPhase S47AlienAgenda::PhaseWith(int32 Night,bool bAfterThirty)
{
 const int32 N=FMath::Max(1,Night);
 if(N<=LastNight)return ES47AgendaPhase(FMath::Min(3,(N-1)/WeekNights)); // 22-30 all Retrieve
 if(!bAfterThirty||N<ReturnNight)return ES47AgendaPhase::Gone;
 return ES47AgendaPhase(((N-ReturnNight)/WeekNights)%4);
}
ES47AgendaPhase S47AlienAgenda::Phase(int32 Night){return PhaseWith(Night,AfterThirty());}
const TCHAR* S47AlienAgenda::PhaseName(ES47AgendaPhase P)
{
 switch(P){case ES47AgendaPhase::Survey:return TEXT("survey");case ES47AgendaPhase::Sample:return TEXT("sample");case ES47AgendaPhase::Listener:return TEXT("listener");
  case ES47AgendaPhase::Retrieve:return TEXT("retrieve");default:return TEXT("gone");}
}
int32 S47AlienAgenda::CycleWith(int32 Night,bool bAfterThirty)
{
 if(Night<=LastNight||!bAfterThirty||Night<ReturnNight)return 0;
 return 1+(Night-ReturnNight)/CycleNights;
}
int32 S47AlienAgenda::NightInPhase(int32 Night,bool bAfterThirty)
{
 const int32 N=FMath::Max(1,Night);
 if(PhaseWith(N,bAfterThirty)==ES47AgendaPhase::Gone)return 0;
 if(N<=LastNight)return N>=22?N-21:(N-1)%WeekNights+1;
 return (N-ReturnNight)%WeekNights+1;
}

float S47AlienAgenda::PullWith(ES47AgendaPull Pull,int32 Night,bool bAfterThirty)
{
 const int32 P=int32(PhaseWith(Night,bAfterThirty)),C=FMath::Clamp(int32(Pull),0,int32(ES47AgendaPull::Num)-1);
 float W=Pulls[P][C];
 const int32 Step=FMath::Min(CycleWith(Night,bAfterThirty),MaxStep);
 if(Step>0&&(Pull==ES47AgendaPull::AtSaro||Pull==ES47AgendaPull::Retrieve||Pull==ES47AgendaPull::Peek))W*=1.f+HarderPerStep*float(Step);
 return W;
}
bool S47AlienAgenda::PullOf(FName EventId,ES47AgendaPull& Out)
{
 for(const S47AlienAgendaLocal::FIdPull& P:S47AlienAgendaLocal::IdPulls)if(EventId==FName(P.Id)){Out=P.Pull;return true;}
 return false;
}
float S47AlienAgenda::EventWeightWith(bool bOn,bool bAfterThirty,FName EventId,int32 Night)
{
 ES47AgendaPull P;
 if(!bOn||Night<=0||!PullOf(EventId,P))return 1.f;
 return PullWith(P,Night,bAfterThirty);
}
float S47AlienAgenda::EventWeight(FName EventId,int32 Night){return On()?EventWeightWith(true,AfterThirty(),EventId,Night):1.f;}

bool S47AlienAgenda::CrewAway(int32 Night){return On()&&Night>0&&Phase(Night)==ES47AgendaPhase::Gone;}
bool S47AlienAgenda::IsCryptid(ES47Taker Who){return Who==ES47Taker::Shade||Who==ES47Taker::Grade||Who==ES47Taker::Ridge;}
bool S47AlienAgenda::IsCryptid(const FString& Id)
{
 static const TCHAR* Ids[]={TEXT("shade"),TEXT("shadow"),TEXT("crawler"),TEXT("grade"),TEXT("pump"),TEXT("redhill"),TEXT("siege"),TEXT("haulroad"),
  TEXT("quarouble"),TEXT("flatwoods"),TEXT("kelly"),TEXT("hopkinsville"),TEXT("pascagoula"),TEXT("petare")};
 const FString L=Id.ToLower();
 if(L.IsEmpty())return false;
 for(const TCHAR* I:Ids)if(L.Contains(I))return true;
 return false;
}

void S47AlienAgenda::SetTonight(int32 Night){S47AlienAgendaLocal::NightNow=FMath::Max(0,Night);}
int32 S47AlienAgenda::Tonight(){return S47AlienAgendaLocal::NightNow;}
bool S47AlienAgenda::PaleRefindsFirst(int32 Night)
{
 if(!On()||Night<=0)return false;
 const ES47AgendaPhase P=Phase(Night);return P==ES47AgendaPhase::Sample||P==ES47AgendaPhase::Retrieve;
}
bool S47AlienAgenda::TallHolds(int32 Night){return On()&&Night>0&&Phase(Night)==ES47AgendaPhase::Listener;}
bool S47AlienAgenda::SabotageMended(int32 Night)
{
 if(!On()||Night<=0)return false;
 const ES47AgendaPhase P=Phase(Night);return P==ES47AgendaPhase::Listener||P==ES47AgendaPhase::Retrieve;
}
float S47AlienAgenda::ObserverDistanceK(int32 Night)
{
 if(!On()||Night<=0||Phase(Night)!=ES47AgendaPhase::Retrieve)return 1.f;
 return FMath::Max(NearestK,1.f-NearerPerNight*float(NightInPhase(Night,AfterThirty())));
}
FString S47AlienAgenda::SteerFigure(const FString& Pick,int32 Night,float Roll)
{
 if(!On()||Night<=0)return Pick;
 if(CrewAway(Night))return FString(); // only the shade, which is no one's
 if(Phase(Night)==ES47AgendaPhase::Retrieve&&Roll<RetrieveObserverShare)return FString(TEXT("nordic"));
 return Pick;
}
void S47AlienAgenda::Answer(double Clock){S47AlienAgendaLocal::AnswerFrom=Clock;S47AlienAgendaLocal::bAnswered=false;}
bool S47AlienAgenda::AnswerOpen(double Clock,int32 Night)
{
 using namespace S47AlienAgendaLocal;
 if(!On()||CrewAway(Night)||bAnswered||AnswerFrom<0)return false;
 return Clock>=AnswerFrom&&Clock<AnswerFrom+AnswerWindowSeconds;
}
void S47AlienAgenda::TakeAnswer(){S47AlienAgendaLocal::bAnswered=true;}
bool S47AlienAgenda::LeavingNight(int32 Night)
{
 if(!On()||Night<=0)return false;
 if(Night==LastNight)return true;
 // a later cycle's last Retrieve night (the seventh of its week)
 return Night>LastNight&&Phase(Night)==ES47AgendaPhase::Retrieve&&NightInPhase(Night,AfterThirty())==WeekNights;
}

const TCHAR* S47AlienAgenda::TrailName(ETrail T)
{
 switch(T){case ETrail::Wagon:return TEXT("wagon");case ETrail::Grade:return TEXT("grade");default:return TEXT("tafoya");}
}
bool S47AlienAgenda::TrailOfName(const FString& Name,ETrail& Out)
{
 for(int32 I=0;I<int32(ETrail::Num);++I)if(Name==TrailName(ETrail(I))){Out=ETrail(I);return true;}
 return false;
}
S47AlienAgenda::ETrail S47AlienAgenda::TrailFor(int32 Seed)
{
 const float R=FS47NightRhythm::Roll(Seed,0,0x31393437u); // "1947"
 return ETrail(FMath::Clamp(int32(R*float(ETrail::Num)),0,int32(ETrail::Num)-1));
}
void S47AlienAgenda::SetTrail(int32 Seed,ETrail T){S47AlienAgendaLocal::TrailSeed=Seed;S47AlienAgendaLocal::TrailSaved=T;S47AlienAgendaLocal::bTrailSet=true;}
S47AlienAgenda::ETrail S47AlienAgenda::TrailOf(int32 Seed)
{
 using namespace S47AlienAgendaLocal;
 return bTrailSet&&TrailSeed==Seed?TrailSaved:TrailFor(Seed);
}
FVector2D S47AlienAgenda::TrailAt(ETrail T)
{
 const int32 I=FMath::Clamp(int32(T),0,int32(ETrail::Num)-1);
 return FVector2D(TrailXZ[I][0],TrailXZ[I][1]);
}
float S47AlienAgenda::TrailPull(int32 Night)
{
 if(!On()||Night<=0)return 0.f;
 const ES47AgendaPhase P=Phase(Night);
 if(P==ES47AgendaPhase::Gone)return 0.f;
 if(P==ES47AgendaPhase::Retrieve)return 1.f;
 // weeks one to three (and a later cycle's): closing in, a little more each night
 const int32 Into=Night<=LastNight?Night:(Night-ReturnNight)%CycleNights+1;
 return TrailPullMax*FMath::Clamp(float(Into)/21.f,0.f,1.f);
}
float S47AlienAgenda::TrailWeight(ETrail T,double X,double Z,int32 Night)
{
 const float K=TrailPull(Night);
 if(K<=0.f||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return 1.f;
 const double D=FVector2D::Distance(FVector2D(X,Z),TrailAt(T));
 return 1.f+TrailBonus*K*float(FMath::Exp(-D/TrailFallM));
}
int32 S47AlienAgenda::TrailKeep(int32 N,int32 Night)
{
 const float K=TrailPull(Night);
 if(N<=2||K<=0.f)return N;
 return FMath::Clamp(FMath::RoundToInt(float(N)*(1.f-K)),2,N);
}

bool S47AlienAgenda::SelfTest(TArray<FString>& Lines)
{
 using namespace S47AlienAgendaLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s alien agenda: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using P=ES47AgendaPhase;
 // 1 the phases by the night
 {
  bool B=PhaseWith(1,true)==P::Survey&&PhaseWith(7,true)==P::Survey&&PhaseWith(8,true)==P::Sample&&PhaseWith(14,true)==P::Sample&&PhaseWith(15,true)==P::Listener
   &&PhaseWith(21,true)==P::Listener&&PhaseWith(22,true)==P::Retrieve&&PhaseWith(30,true)==P::Retrieve&&PhaseWith(31,true)==P::Gone&&PhaseWith(35,true)==P::Gone;
  B&=PhaseWith(36,true)==P::Survey&&PhaseWith(43,true)==P::Sample&&PhaseWith(50,true)==P::Listener&&PhaseWith(57,true)==P::Retrieve&&PhaseWith(64,true)==P::Survey;
  B&=PhaseWith(36,false)==P::Gone&&PhaseWith(90,false)==P::Gone&&PhaseWith(0,true)==P::Survey&&CycleWith(30,true)==0&&CycleWith(36,true)==1&&CycleWith(64,true)==2&&CycleWith(64,false)==0;
  Check(B,TEXT("the phases: survey 1-7, sample 8-14, listener 15-21, retrieve 22-30, gone 31-35; from 36 again a week each, cycle by cycle (gone for good with s47.alien.AfterThirty 0)"));
 }
 // 2 the table: each phase favours its own, the crew's own things are nothing once it has gone
 {
  const auto W=[](P Ph,ES47AgendaPull Pl){return Pulls[int32(Ph)][int32(Pl)];};
  bool B=W(P::Survey,ES47AgendaPull::Errand)>1&&W(P::Survey,ES47AgendaPull::Peek)>1&&W(P::Survey,ES47AgendaPull::Touch)>1&&W(P::Survey,ES47AgendaPull::FarLight)>1;
  B&=W(P::Sample,ES47AgendaPull::Animal)>1&&W(P::Sample,ES47AgendaPull::Missing)>1&&W(P::Listener,ES47AgendaPull::Signal)>1&&W(P::Listener,ES47AgendaPull::AtSaro)>1;
  B&=W(P::Retrieve,ES47AgendaPull::Retrieve)>1&&W(P::Gone,ES47AgendaPull::Errand)==0&&W(P::Gone,ES47AgendaPull::Peek)==0&&W(P::Gone,ES47AgendaPull::AtSaro)==0&&W(P::Gone,ES47AgendaPull::Retrieve)==0;
  for(int32 Ph=0;Ph<int32(P::Gone);++Ph)for(int32 Pl=0;Pl<int32(ES47AgendaPull::Num);++Pl)B&=Pulls[Ph][Pl]>=.5f&&Pulls[Ph][Pl]<=2.f;
  Check(B,TEXT("the table: survey the errand, peeks, touched things and far lights; sample the animals and the missing; listener the signal and SARO; retrieve the blackout and landings; gone none of the crew's own; nothing under a half or over two before night 30"));
 }
 // 3 the switch off: every weight 1, every night, every id
 {
  bool B=true;
  for(const FIdPull& I:IdPulls)for(int32 N=1;N<=70;++N)B&=EventWeightWith(false,true,FName(I.Id),N)==1.f;
  B&=EventWeightWith(true,true,TEXT("taken"),25)==1.f&&EventWeightWith(true,true,TEXT("figure_near"),25)==1.f&&EventWeightWith(true,true,TEXT("site_visit"),25)==1.f&&EventWeightWith(true,true,TEXT("grey_errand"),0)==1.f;
  Check(B,TEXT("s47.alien.Agenda 0: every weight 1 on every night; the taking, the danger shapes and the site visit are never weighted (their gates and caps are their own)"));
 }
 // 4 no dead weeks, and week four heavier than week three
 {
  double Mean[int32(P::Num)]={};
  for(int32 Ph=0;Ph<int32(P::Num);++Ph){for(const FIdPull& I:IdPulls)Mean[Ph]+=Pulls[Ph][int32(I.Pull)];Mean[Ph]/=double(UE_ARRAY_COUNT(IdPulls));}
  Check(Mean[0]>=1.&&Mean[1]>Mean[0]&&Mean[2]>Mean[1]&&Mean[3]>Mean[2]&&Mean[3]>=1.1,
   FString::Printf(TEXT("the mean weight of the listed events: survey %.2f, sample %.2f, listener %.2f, retrieve %.2f (rising week by week, none under 1: no week thinner than before; week four the heaviest), gone %.2f"),Mean[0],Mean[1],Mean[2],Mean[3],Mean[4]));
 }
 // 5 harder each cycle after Continue, to the step's cap
 {
  const float Base=PullWith(ES47AgendaPull::AtSaro,17,true),C1=PullWith(ES47AgendaPull::AtSaro,50,true),C2=PullWith(ES47AgendaPull::AtSaro,78,true),C3=PullWith(ES47AgendaPull::AtSaro,106,true);
  Check(C1>Base&&C2>C1&&FMath::IsNearlyEqual(C3,C2)&&PullWith(ES47AgendaPull::Animal,43,true)==Pulls[1][int32(ES47AgendaPull::Animal)],
   FString::Printf(TEXT("after Continue: SARO's pull in listener %.2f, %.2f, %.2f, %.2f by cycle (a step a cycle, %d at most); the calm pulls as they are"),Base,C1,C2,C3,MaxStep));
 }
 // 6 the crew and the cryptids
 {
  bool B=IsCryptid(ES47Taker::Shade)&&IsCryptid(ES47Taker::Grade)&&IsCryptid(ES47Taker::Ridge)&&!IsCryptid(ES47Taker::Roswell)&&!IsCryptid(ES47Taker::Crab)&&!IsCryptid(ES47Taker::Tall);
  B&=IsCryptid(FString(TEXT("glimpse_quarouble")))&&IsCryptid(FString(TEXT("shadow_man")))&&IsCryptid(FString(TEXT("Siege")))&&!IsCryptid(FString(TEXT("nordic")))&&!IsCryptid(FString(TEXT("cosmic")))&&!IsCryptid(FString());
  {const FTestHold H(1,1);B&=CrewAway(33)&&!CrewAway(36)&&!CrewAway(30)&&!CrewAway(1);}
  {const FTestHold H(1,0);B&=CrewAway(40)&&CrewAway(31);}
  {const FTestHold H(0,1);B&=!CrewAway(33);}
  Check(B,TEXT("the Shadow Man and the scenario figures are cryptids, the small ones, the crab and the Tall One the crew; the crew is away on nights 31-35 (for good with AfterThirty 0), never with the switch off"));
 }
 // 7 the figures' roles by the phase
 {
  bool B;
  {const FTestHold H(1,1);
   B=PaleRefindsFirst(9)&&PaleRefindsFirst(25)&&!PaleRefindsFirst(3)&&!PaleRefindsFirst(17)&&TallHolds(17)&&!TallHolds(25)&&SabotageMended(16)&&SabotageMended(24)&&!SabotageMended(9);
   float Was=2.f;for(int32 N=22;N<=30;++N){const float K=ObserverDistanceK(N);B&=K<Was&&K>=NearestK;Was=K;}
   B&=ObserverDistanceK(21)==1.f&&ObserverDistanceK(33)==1.f;
   B&=SteerFigure(TEXT("cosmic"),33,.1f).IsEmpty()&&SteerFigure(TEXT(""),25,.1f)==TEXT("nordic")&&SteerFigure(TEXT("cosmic"),25,.9f)==TEXT("cosmic")&&SteerFigure(TEXT("cosmic"),3,.1f)==TEXT("cosmic");
   B&=LeavingNight(30)&&!LeavingNight(29)&&LeavingNight(63)&&!LeavingNight(62);}
  {const FTestHold H(0,1);B&=!PaleRefindsFirst(9)&&!TallHolds(17)&&!SabotageMended(16)&&ObserverDistanceK(28)==1.f&&SteerFigure(TEXT("cosmic"),33,.1f)==TEXT("cosmic")&&!LeavingNight(30);}
  Check(B,TEXT("roles: the Pale One finds again first in sample and retrieve, the Tall One holds in listener, the hand on the dish mended last in listener and retrieve, the observer nearer each night of retrieve, only the shade after the leaving, the lights leave on night 30; nothing with the switch off"));
 }
 // 8 the light that answers: once, inside its window, never once the crew has gone
 {
  const double WasFrom=AnswerFrom;const bool bWas=bAnswered;bool B;
  {const FTestHold H(1,1);
   Answer(1000.);B=AnswerOpen(1100.,12)&&!AnswerOpen(900.,12)&&!AnswerOpen(1000.+AnswerWindowSeconds+1.,12)&&!AnswerOpen(1100.,33);
   TakeAnswer();B&=!AnswerOpen(1100.,12);
   Answer(1000.);}
  {const FTestHold H(0,1);B&=!AnswerOpen(1100.,12);}
  AnswerFrom=WasFrom;bAnswered=bWas;
  Check(B,TEXT("the light that answers: once after a taking or a take of them, for half an hour of the clock, not while the crew is away, not with the switch off"));
 }
 // 9 the trail from 1947: a place per save, the traces closing in
 {
  int32 Count[int32(ETrail::Num)]={};bool B=true;
  for(int32 Sd=1;Sd<=300;++Sd){const ETrail T=TrailFor(Sd);++Count[int32(T)];B&=T==TrailFor(Sd);ETrail Back;B&=TrailOfName(TrailName(T),Back)&&Back==T;}
  ETrail None;B&=!TrailOfName(TEXT("gap"),None)&&!TrailOfName(FString(),None);
  const bool bWasSet=bTrailSet;const int32 WasSeed=TrailSeed;const ETrail WasTrail=TrailSaved;
  SetTrail(77,ETrail::Tafoya);B&=TrailOf(77)==ETrail::Tafoya&&TrailOf(78)==TrailFor(78);
  bTrailSet=bWasSet;TrailSeed=WasSeed;TrailSaved=WasTrail;
  {const FTestHold H(1,1);
   float Was=-1;for(int32 N=1;N<=21;++N){const float K=TrailPull(N);B&=K>Was&&K<=TrailPullMax;Was=K;}
   B&=TrailPull(25)==1.f&&TrailPull(33)==0.f;
   const FVector2D At=TrailAt(ETrail::Wagon);
   B&=TrailWeight(ETrail::Wagon,At.X,At.Y,25)>TrailWeight(ETrail::Wagon,At.X+2000.,At.Y,25)&&TrailWeight(ETrail::Wagon,At.X+9000.,At.Y,25)>=1.f&&TrailWeight(ETrail::Wagon,At.X,At.Y,10)<TrailWeight(ETrail::Wagon,At.X,At.Y,20);
   int32 Keep=99;for(int32 N=1;N<=21;++N){const int32 K=TrailKeep(12,N);B&=K<=Keep&&K>=2;Keep=K;}
   B&=TrailKeep(12,25)==2&&TrailKeep(12,33)==12;}
  {const FTestHold H(0,1);B&=TrailPull(25)==0.f&&TrailKeep(12,25)==12&&TrailWeight(ETrail::Wagon,-300.,830.,25)==1.f;}
  Check(B&&Count[0]>40&&Count[1]>40&&Count[2]>40,FString::Printf(TEXT("the trail: the wagon %d, the grade's tank %d, Tafoya Flat %d of 300 seeds, the same each time, saved by name (an old save takes its seed's); the traces close in over three weeks, there in retrieve, nowhere after the leaving or with the switch off"),Count[0],Count[1],Count[2]));
 }
 return OK;
}
