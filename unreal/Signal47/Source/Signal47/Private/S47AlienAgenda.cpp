#include "S47AlienAgenda.h"
#include "S47Cryptid.h"
#include "HAL/IConsoleManager.h"
#include "S47Taken.h"
#include "S47NightRhythm.h"
#include "S47AlienProfile.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47RoadGlimpse.h"
#include "S47Hive.h"

// ALIEN-AGENDA-20261124: see the header. Pure but the two switches, the night now and the answer's window.
namespace S47AlienAgendaLocal
{
 TAutoConsoleVariable<int32> CvAgenda(TEXT("s47.alien.Agenda"),1,TEXT("ALIEN-AGENDA-20261124 (Tom 24 Nov, ALIEN_AGENDA.md): 1 the crew's hidden agenda steers what already exists, one phase a night (Survey 1-7, Sample 8-14, Listener 15-21, Retrieve 22-30, Gone after 30): a table of weights on the rhythm's per-night chances (S47AlienAgenda.h), the Pale One finds again first in Sample and Retrieve, the Tall One holds in Listener, the sabotage takes the dish mended last, the far observer nearer each night in Retrieve, a light that answers after a big take or a taking, the lights leaving on night 30, the land's traces drawn toward one place of the save. Never a gate opened: every taking through FS47Taken::Gate, the danger caps as they are. Nothing is said. 0 exactly as before. Read each time."));
 TAutoConsoleVariable<int32> CvAfter(TEXT("s47.alien.AfterThirty"),1,TEXT("ALIEN-AGENDA-20261124: after Continue past night 30: 1 nights 31-35 the cryptids only, and more of them, from night 36 the crew's four phases again a week each (their lights come in that night as on night 1), every 28-night cycle a step harder (S47AlienAgenda::HarderPerStep, at most MaxStep); 0 the crew does not come back after night 30. Only with s47.alien.Agenda 1."));
 // AGENDA-W3W4-20261125 (S47AlienAgenda.h, S47AgendaOriginals.cpp)
 TAutoConsoleVariable<int32> CvOriginals(TEXT("s47.alien.AgendaOriginals"),1,TEXT("AGENDA-W3W4-20261125 (ALIEN_AGENDA.md rule 4): 1 in weeks 3 and 4 the originals kept at the station draw a little of their attention each night hour (at most three counted), and a sabotage at SARO or a visit at SARO not held off with the lights leaves one original out of its sleeve (one a night): a cue on entering the station, the id in the records room with a creak, the soft hit and a notebook line; opening the binder puts it back. 0 as before. Only with s47.alien.Agenda 1."));
 TAutoConsoleVariable<int32> CvRetrieve(TEXT("s47.alien.AgendaRetrieve"),1,TEXT("AGENDA-W3W4-20261125: 1 in week 4 (Retrieve) an original left out of its sleeve since an earlier night is gone from the station at the next sabotage or visit at SARO, or at 05:00 of the night after (night 30: its own dawn), never by day, never with the player in the records room; an empty sleeve in the binder, a notebook line, no longer counted as kept; and the visits at SARO weigh a little more while originals are kept there. 0 as before. Only with s47.alien.Agenda 1."));
 // ORIGINALS-BACK-20261125 (Tom 25 Nov: the loss is for a while, never the ending's): S47AlienAgenda::ReturnDue
 TAutoConsoleVariable<int32> CvReturn(TEXT("s47.alien.AgendaReturn"),1,TEXT("ORIGINALS-BACK-20261125 (Tom 25 Nov): 1 an original gone from the station in week 4 (s47.alien.AgendaRetrieve) comes back: at 05:00 of the night after the night it went, at once once the crew has gone or on night 30 (before Dr. Ward's day), two nights on at the latest; found on the floor of the records room by the binder, said and written down, counted as kept again. Never with the player in the records room (but on night 30). 0 gone for good, as in AGENDA-W3W4-20261125. Read each time; not gated by s47.alien.Agenda (one gone comes back with the agenda off too)."));
 int32 ForceOriginals=-1,ForceRetrieve=-1,ForceReturn=-1,KeptNow=0;
 int32 ForceOn=-1,ForceAfter=-1;
 int32 NightNow=0;
 double AnswerFrom=-1;bool bAnswered=true;
 int32 TrailSeed=0;bool bTrailSet=false;S47AlienAgenda::ETrail TrailSaved=S47AlienAgenda::ETrail::Wagon;
 int32 RefindNight=0; // AGENDA2-20261124: the night the Pale One last searched for whom it saw (NoteRefind)
 // AGENDA-CARDS-20261125 (S47AlienAgenda.h: the Nordic, the Cosmic one and the crab on their cards; the cryptids their own group)
 TAutoConsoleVariable<int32> CvCards(TEXT("s47.alien.AgendaCards"),1,TEXT("AGENDA-CARDS-20261125 (ALIEN_AGENDA.md roles): 1 the Nordic is the observer (the crew's figure on the rise is his, on the road he crosses first and stops on the crown turned to the lights; never the one on foot that comes nearer nor the one in the beam), the Cosmic one only answers (on a night after a big recording kept or a taking by the crew: the crew's figure on the rise, on foot and in the beam is hers, the rise and the road a little more often), the crab crosses the road seldom in weeks one and three, mostly in weeks two and four, and then always leaves its prints. 0 as before. Only with s47.alien.Agenda 1."));
 TAutoConsoleVariable<int32> CvCryptids(TEXT("s47.alien.CryptidGroup"),1,TEXT("AGENDA-CARDS-20261125: 1 the cryptids (the Shadow Man, the scenarios J to N, the shade on the rise, in the beam and over the road) are their own group with their own table by their own tide (nights 1-30 their own nights, 31-35 more, from 36 with the crew back the shade never under week four's mean, with s47.alien.AfterThirty 0 more for good); the crew's week never turns the shade into one of the crew. 0 as before. Only with s47.alien.Agenda 1."));
 int32 ForceCards=-1,ForceCryptids=-1;
 // AGENDA-LEAVE-20261125 (S47AlienAgenda.h: the leaving and the coming back as a show over the array)
 TAutoConsoleVariable<int32> CvLeaveShow(TEXT("s47.alien.AgendaLeaveShow"),1,TEXT("AGENDA-LEAVE-20261125 (ALIEN_AGENDA.md, night 30 and night 36): 1 on the leaving night (30, and a later cycle's last) from 01:30 the lights gather over the array, hang, go off in a fast line to the west-north-west and wink out far off, a faint burst on the receiver; on the night they come back (36, 64, ...) from 00:30 a slow V winks in far out on that same bearing, comes in over the array, hangs, spreads and fades. Out of doors at SARO or on the road, once per save each, no word. 0 neither is shown. 0 exactly as before: the plain passes of AGENDA2-20261124 (a fast line from 03:30, a slow V from 00:30, once a session). Only with s47.alien.Agenda 1 (the coming back also with s47.alien.AfterThirty 1)."));
 int32 AnsweredNights[S47AlienAgenda::AnsweredKeep]={};int32 AnsweredNext=0;
 // WEEK4-CURVE-20261125 (S47AlienAgenda.h: the crew's far signs in Retrieve)
 TAutoConsoleVariable<int32> CvFarSigns(TEXT("s47.alien.AgendaFarSigns"),1,TEXT("WEEK4-CURVE-20261125 (ALIEN_AGENDA.md: week four the heaviest, the observer nearer each night): 1 in Retrieve (nights 22-29, not the leaving night) the crew's two far signs of week three go on from SARO's yard, once a night each at their own hours: the pale point on the rise toward the cairn (the Nordic observer, nearer each night, never under 70 m) and the vane's screech with the tall shape on the sky line by the tank (the Tall One). Never dangerous, nothing met, no gate. 0 as before (the cairn's nights 8-21, the tank's to 21). Only with s47.alien.Agenda 1."));

 // The rhythm's ids by what they pull on (director.json's events; S47RhythmDefaults.inl). Every danger shape is not here: it stays as it
 // is. AGENDA2-20261124: the road's crossing is the crab's (Crab: the crew's; in Gone the shade's), the figures on the rise and in the
 // beam are the shade's once the crew has gone (Cryptid: 1 in the crew's phases).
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
  {TEXT("road_glimpse"),ES47AgendaPull::Crab},
  {TEXT("horizon_figure"),ES47AgendaPull::Cryptid},{TEXT("beam_figure"),ES47AgendaPull::Cryptid},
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
float S47AlienAgenda::EventWeight(FName EventId,int32 Night)
{
 if(!On())return 1.f;
 float W=EventWeightWith(true,AfterThirty(),EventId,Night);
 // AGENDA-CARDS-20261125: the shade's events by the cryptids' own table (their tide, never the crew's week); and on the night the
 // Cosmic one answers, the rise and the road a little more often (her card)
 {
  ES47AgendaPull Pl;
  if(Night>0&&PullOf(EventId,Pl))
  {
   if(CryptidGroupOn()&&(Pl==ES47AgendaPull::Cryptid||(Pl==ES47AgendaPull::Crab&&CrewAway(Night))))W=CryptidPullWith(ES47CryptidPull::Shade,Night,AfterThirty());
   if(AnsweredTonight(Night)&&(EventId==FName(TEXT("horizon_figure"))||EventId==FName(TEXT("road_glimpse"))))W*=AnswerFigureK;
  }
 }
 // AGENDA-W3W4-20261125 (s47.alien.AgendaRetrieve): in Retrieve the visits at SARO weigh more while originals are kept there
 ES47AgendaPull P;
 if(Night>0&&RetrieveOn()&&Phase(Night)==ES47AgendaPhase::Retrieve&&PullOf(EventId,P)&&P==ES47AgendaPull::AtSaro)W*=KeptAtSaroK(KeptHere());
 // HIVE-20261125 (s47.alien.Hive, default 1 since 26 Nov; 0: exactly 1): tonight's plan as a factor on its acts' chances (S47Hive.h; never 0, bounded)
 return W*S47Hive::EventBoost(EventId,Night);
}

bool S47AlienAgenda::CrewAway(int32 Night){return On()&&Night>0&&Phase(Night)==ES47AgendaPhase::Gone;}
bool S47AlienAgenda::IsCryptid(ES47Taker Who){return Who==ES47Taker::Shade||Who==ES47Taker::Grade||Who==ES47Taker::Ridge;}
bool S47AlienAgenda::IsCryptid(const FString& Id)
{
 // (AGENDA2-20261124: not the crawler: it is the crab, CrewAlias)
 static const TCHAR* Ids[]={TEXT("shade"),TEXT("shadow"),TEXT("grade"),TEXT("pump"),TEXT("redhill"),TEXT("siege"),TEXT("haulroad"),
  TEXT("quarouble"),TEXT("flatwoods"),TEXT("kelly"),TEXT("hopkinsville"),TEXT("pascagoula"),TEXT("petare")};
 const FString L=Id.ToLower();
 if(L.IsEmpty())return false;
 for(const TCHAR* I:Ids)if(L.Contains(I))return true;
 // CRYPTID-QUIET-20261203 (s47.cryptid.FigureShade, TOTAL-PAKKE 7.3): the figure that comes nearer on foot (the Shadow Man out in the county) and
 // the woman by the road (a story told, not a measuring) are the cryptids' too; 0: the crew's as before
 if(S47Cryptid::ShadeOn()&&(L.Contains(TEXT("figure_near"))||L.Contains(TEXT("hitchhiker"))))return true;
 return false;
}

FString S47AlienAgenda::CrewAlias(const FString& Id)
{
 const FString L=Id.ToLower();
 return L==TEXT("crawler")||L==TEXT("glimpse_crawler")?FString(TEXT("crab")):Id;
}
bool S47AlienAgenda::IsEyes(const FString& Id)
{
 const FString L=Id.ToLower();
 return L==TEXT("dusk_orb")||L==TEXT("orb")||L==TEXT("orbs")||L==TEXT("array_orbs")||L==TEXT("low lights");
}
bool S47AlienAgenda::EyesKeep(int32 Seed,int32 Night)
{
 if(!On()||Night<=0)return true;
 if(CrewAway(Night))return false;
 const float K=FMath::Clamp(PullWith(ES47AgendaPull::Eyes,Night,AfterThirty()),0.f,1.f);
 return K>=1.f||FS47NightRhythm::Roll(Seed,Night,0x45594553u)<K; // "EYES"
}
bool S47AlienAgenda::EyesAtMended(int32 Night,float Roll){return On()&&Night>0&&Phase(Night)==ES47AgendaPhase::Listener&&Roll<EyesMendedShare;}
double S47AlienAgenda::EyesSeen(int32 Night){return On()&&Night>0&&!CrewAway(Night)?EyesSeenPoints:0.;}
bool S47AlienAgenda::EyesAwayNight(int32 Seed,int32 Night)
{
 if(!On()||Night<=1||CrewAway(Night))return false;
 return FS47NightRhythm::Roll(Seed,Night,0x45594157u)<PullWith(ES47AgendaPull::EyesAway,Night,AfterThirty()); // "EYAW"
}
bool S47AlienAgenda::EyesAwayDue(int32 Seed,int32 Night,int32 ShownNight,int32 OwedNight)
{
 if(!On()||Night<=0||ShownNight==Night||CrewAway(Night))return false;
 return OwedNight==Night||EyesAwayNight(Seed,Night);
}
bool S47AlienAgenda::EyesAwayFits(const FS47EventPlace& P)
{
 if(P.HasAny(ES47PlaceTrait::Indoors|ES47PlaceTrait::Saro|ES47PlaceTrait::Array))return false;
 return P.HasAny(ES47PlaceTrait::Open|ES47PlaceTrait::Lot|ES47PlaceTrait::Farm|ES47PlaceTrait::Wash|ES47PlaceTrait::Road);
}
bool S47AlienAgenda::EyesAwayPick(const TArray<FS47EventPlace>& All,ETrail T,int32 Seed,int32 Night,const FVector2D* Player,bool bOnFoot,FVector2D& OutAt,FString& OutId)
{
 const FVector2D Trail=TrailAt(T);
 const double Ring=EyesAwayRingM[int32(PhaseWith(Night,AfterThirty()))];
 const auto Seen=[&](const FVector2D& At)
 {
  if(!Player)return true;
  const double D=FVector2D::Distance(*Player,At);
  return D>=EyesAwaySeeMinM&&D<=(bOnFoot?EyesAwayFootMaxM:EyesAwaySeeMaxM);
 };
 TArray<TPair<FVector2D,FString>,TInlineAllocator<32>> Can;
 if(Seen(Trail))Can.Emplace(Trail,FString(TEXT("trail:"))+TrailName(T));
 for(const FS47EventPlace& P:All)
 {
  const FVector2D At(P.X,P.Z);
  if(!EyesAwayFits(P)||FVector2D::Distance(At,Trail)>Ring||!Seen(At))continue;
  Can.Emplace(At,P.Id);
 }
 if(Can.IsEmpty())return false;
 const int32 I=FMath::Min(Can.Num()-1,int32(FS47NightRhythm::Roll(Seed,Night,0x45595049u)*float(Can.Num()))); // "EYPI"
 OutAt=Can[I].Key;OutId=Can[I].Value;
 return true;
}
FVector S47AlienAgenda::EyesAwayAt(const FVector2D& Anchor,double Heading,double Age)
{
 const double A=FMath::Max(0.,FMath::IsFinite(Age)?Age:0.);
 const int32 Leg=int32(A/EyesAwayLegSeconds);
 const double T=FMath::Fmod(A,EyesAwayLegSeconds)/EyesAwayLegSeconds;
 const double Ease=T*T*(3.-2.*T); // slow through each turn
 const double Along=(Leg%2==0?-1.+2.*Ease:1.-2.*Ease)*EyesAwaySweepM;
 const double Lane=(double(FMath::Min(Leg,4))-2.)*EyesAwayLaneM;
 const FVector2D Dir(FMath::Cos(Heading),FMath::Sin(Heading)),Side(-Dir.Y,Dir.X);
 const FVector2D P=Anchor+Dir*Along+Side*(Lane+.6*FMath::Sin(A*1.3));
 const double Up=EyesAwayUpM+.5*FMath::Sin(A*1.7)+.15*FMath::Sin(A*7.3); // the hover's small corrections
 return FVector(P.X,P.Y,Up);
}
double S47AlienAgenda::EyesAwayLevel(double Age)
{
 if(!FMath::IsFinite(Age)||Age<0)return 0.;
 return FMath::Min(FMath::Clamp(Age/3.,0.,1.),FMath::Clamp((EyesAwaySeconds-Age)/4.,0.,1.));
}
double S47AlienAgenda::CrabLowShare(double Base,int32 Night)
{
 if(!On()||Night<=0)return Base;
 const ES47AgendaPhase P=Phase(Night);
 if(P==ES47AgendaPhase::Gone)return 0.;
 const double K=FMath::Clamp(Base*(CardsOn()?CardsCrabLow[int32(P)]:CrabLow[int32(P)]),0.,1.); // (AGENDA-CARDS-20261125: the crab's card)
 return RefindTonight(Night)?FMath::Max(K,RefindLowShare):K;
}
void S47AlienAgenda::NoteRefind(int32 Night){if(On()&&Night>0)S47AlienAgendaLocal::RefindNight=Night;}
bool S47AlienAgenda::RefindTonight(int32 Night){return On()&&Night>0&&S47AlienAgendaLocal::RefindNight==Night&&PaleRefindsFirst(Night);}
bool S47AlienAgenda::CryptidGap(int32 Night){return On()&&Night>LastNight&&Night<ReturnNight;}
bool S47AlienAgenda::CryptidsAfter(int32 Night){return On()&&Night>LastNight;}
float S47AlienAgenda::CryptidShare(float Share,int32 Night)
{
 // AGENDA-CARDS-20261125: the cryptids' own table by their tide (the gap, and with AfterThirty 0 every night after the month)
 if(CryptidGroupOn()&&Night>0)
 {
  const float K=CryptidPullWith(ES47CryptidPull::Scenario,Night,AfterThirty());
  return K==1.f?Share:FMath::Clamp(Share*K,0.f,FMath::Max(Share,CryptidShareMax));
 }
 if(!CryptidGap(Night))return Share;
 return FMath::Min(Share*Pulls[int32(ES47AgendaPhase::Gone)][int32(ES47AgendaPull::Cryptid)],FMath::Max(Share,CryptidShareMax));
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
void S47AlienAgenda::Answer(double Clock,bool bTaking)
{
 using namespace S47AlienAgendaLocal;
 AnswerFrom=Clock;bAnswered=false;
 // AGENDA-CARDS-20261125: the night it answers (the Cosmic one's card), kept for a few nights so that a later look back draws the same.
 // A taking always; a big take only AnswerGapNights after the last answered night (she answers now and then, not every take).
 if(!FMath::IsFinite(Clock)||Clock<0)return;
 const int32 N=FS47FreeformSession::NightOf(Clock);
 for(const int32 A:AnsweredNights)if(A>0&&(A==N||(!bTaking&&A<N&&N-A<AnswerGapNights)))return;
 AnsweredNights[AnsweredNext]=N;AnsweredNext=(AnsweredNext+1)%AnsweredKeep;
}
TArray<int32> S47AlienAgenda::AnsweredList()
{
 using namespace S47AlienAgendaLocal;
 TArray<int32> Out;
 for(int32 K=0;K<AnsweredKeep;++K){const int32 A=AnsweredNights[(AnsweredNext+K)%AnsweredKeep];if(A>0)Out.Add(A);}
 return Out;
}
void S47AlienAgenda::SetAnswered(const TArray<int32>& Nights)
{
 using namespace S47AlienAgendaLocal;
 FMemory::Memzero(AnsweredNights,sizeof(AnsweredNights));AnsweredNext=0;
 for(int32 K=FMath::Max(0,Nights.Num()-AnsweredKeep);K<Nights.Num();++K)if(Nights[K]>0){AnsweredNights[AnsweredNext]=Nights[K];AnsweredNext=(AnsweredNext+1)%AnsweredKeep;}
}
bool S47AlienAgenda::AnswerOpen(double Clock,int32 Night)
{
 using namespace S47AlienAgendaLocal;
 if(!On()||CrewAway(Night)||bAnswered||AnswerFrom<0)return false;
 return Clock>=AnswerFrom&&Clock<AnswerFrom+AnswerWindowSeconds;
}
void S47AlienAgenda::TakeAnswer(){S47AlienAgendaLocal::bAnswered=true;}
bool S47AlienAgenda::LeavingNight(int32 Night){return LeavingNightWith(On(),AfterThirty(),Night);}
bool S47AlienAgenda::LeavingNightWith(bool bOn,bool bAfterThirty,int32 Night)
{
 if(!bOn||Night<=0)return false;
 if(Night==LastNight)return true;
 // a later cycle's last Retrieve night (the seventh of its week)
 return Night>LastNight&&PhaseWith(Night,bAfterThirty)==ES47AgendaPhase::Retrieve&&NightInPhase(Night,bAfterThirty)==WeekNights;
}

// ---------------------------------------------------------------- AGENDA-CARDS-20261125: the figures' cards, the cryptids' group
bool S47AlienAgenda::CardsOn()
{
 using namespace S47AlienAgendaLocal;
 return On()&&(ForceCards>=0?ForceCards!=0:CvCards.GetValueOnGameThread()!=0);
}
bool S47AlienAgenda::CryptidGroupOn()
{
 using namespace S47AlienAgendaLocal;
 return On()&&(ForceCryptids>=0?ForceCryptids!=0:CvCryptids.GetValueOnGameThread()!=0);
}
S47AlienAgenda::FCardsHold::FCardsHold(int32 bCards,int32 bGroup)
{
 WasCards=S47AlienAgendaLocal::ForceCards;WasGroup=S47AlienAgendaLocal::ForceCryptids;
 S47AlienAgendaLocal::ForceCards=bCards;S47AlienAgendaLocal::ForceCryptids=bGroup;
}
S47AlienAgenda::FCardsHold::~FCardsHold(){S47AlienAgendaLocal::ForceCards=WasCards;S47AlienAgendaLocal::ForceCryptids=WasGroup;}
S47AlienAgenda::EFigureAt S47AlienAgenda::FigureAtOfSalt(uint32 Salt)
{
 return Salt==0x46494731u?EFigureAt::Near:Salt==0x4245414du?EFigureAt::Beam:EFigureAt::Rise;
}
bool S47AlienAgenda::AnsweredTonight(int32 Night)
{
 if(!CardsOn()||Night<=0||CrewAway(Night))return false;
 for(const int32 A:S47AlienAgendaLocal::AnsweredNights)if(A==Night)return true;
 return false;
}
bool S47AlienAgenda::CrabTracks(int32 Night)
{
 if(!CardsOn()||Night<=0)return false;
 const ES47AgendaPhase P=Phase(Night);return P==ES47AgendaPhase::Sample||P==ES47AgendaPhase::Retrieve;
}
FString S47AlienAgenda::CardFigure(const FString& Pick,EFigureAt At,int32 Night,float Roll)
{
 if(!On()||Night<=0)return Pick;
 const bool bCards=CardsOn(),bGroup=CryptidGroupOn();
 if(!bCards&&!bGroup)return SteerFigure(Pick,Night,Roll); // as before
 if(CrewAway(Night))return FString(); // only the shade, which is no one's
 const bool bRetrieveObserver=Phase(Night)==ES47AgendaPhase::Retrieve&&Roll<RetrieveObserverShare;
 if(Pick.IsEmpty())
 {
  // the shade, a cryptid: with the group its own draw stands; without it, the old observer in Retrieve (with the cards on the rise only)
  if(bGroup)return Pick;
  return bRetrieveObserver&&(!bCards||At==EFigureAt::Rise)?FString(TEXT("nordic")):Pick;
 }
 if(!bCards)return bRetrieveObserver?FString(TEXT("nordic")):Pick; // the old steer on the crew's own picks
 // the cards: the Cosmic one answers; the Nordic observes, from far off only
 if(AnsweredTonight(Night))return FString(TEXT("cosmic"));
 return At==EFigureAt::Rise?FString(TEXT("nordic")):FString();
}
S47AlienAgenda::ES47CryptidTide S47AlienAgenda::CryptidTideWith(int32 Night,bool bAfterThirty)
{
 if(Night<=LastNight)return ES47CryptidTide::Month;
 if(Night<ReturnNight)return ES47CryptidTide::Gap;
 return bAfterThirty?ES47CryptidTide::Back:ES47CryptidTide::Alone;
}
float S47AlienAgenda::CryptidPullWith(ES47CryptidPull Pull,int32 Night,bool bAfterThirty)
{
 return CryptidPulls[int32(CryptidTideWith(Night,bAfterThirty))][FMath::Clamp(int32(Pull),0,int32(ES47CryptidPull::Num)-1)];
}

// ---------------------------------------------------------------- AGENDA-W3W4-20261125: the originals kept at the station
namespace S47AlienAgendaLocal
{
 // The leaving night by the switch given (LeavingNight reads the switch itself).
 bool LeavingWith(int32 Night,bool bAfterThirty)
 {
  using namespace S47AlienAgenda;
  if(Night==LastNight)return true;
  return Night>LastNight&&PhaseWith(Night,bAfterThirty)==ES47AgendaPhase::Retrieve&&NightInPhase(Night,bAfterThirty)==WeekNights;
 }
}
bool S47AlienAgenda::OriginalsOn()
{
 using namespace S47AlienAgendaLocal;
 return On()&&(ForceOriginals>=0?ForceOriginals!=0:CvOriginals.GetValueOnGameThread()!=0);
}
bool S47AlienAgenda::RetrieveOn()
{
 using namespace S47AlienAgendaLocal;
 return On()&&(ForceRetrieve>=0?ForceRetrieve!=0:CvRetrieve.GetValueOnGameThread()!=0);
}
bool S47AlienAgenda::ReturnOn()
{
 using namespace S47AlienAgendaLocal;
 return ForceReturn>=0?ForceReturn!=0:CvReturn.GetValueOnGameThread()!=0;
}
S47AlienAgenda::FOriginalsHold::FOriginalsHold(int32 bOriginals,int32 bRetrieve,int32 bReturn)
{
 WasOriginals=S47AlienAgendaLocal::ForceOriginals;WasRetrieve=S47AlienAgendaLocal::ForceRetrieve;WasReturn=S47AlienAgendaLocal::ForceReturn;
 S47AlienAgendaLocal::ForceOriginals=bOriginals;S47AlienAgendaLocal::ForceRetrieve=bRetrieve;S47AlienAgendaLocal::ForceReturn=bReturn;
}
S47AlienAgenda::FOriginalsHold::~FOriginalsHold(){S47AlienAgendaLocal::ForceOriginals=WasOriginals;S47AlienAgendaLocal::ForceRetrieve=WasRetrieve;S47AlienAgendaLocal::ForceReturn=WasReturn;}
bool S47AlienAgenda::OriginalsSoughtWith(bool bOn,bool bAfterThirty,int32 Night)
{
 if(!bOn||Night<=0)return false;
 const ES47AgendaPhase P=PhaseWith(Night,bAfterThirty);
 return P==ES47AgendaPhase::Listener||P==ES47AgendaPhase::Retrieve;
}
bool S47AlienAgenda::OriginalsSought(int32 Night){return OriginalsSoughtWith(OriginalsOn(),AfterThirty(),Night);}
double S47AlienAgenda::KeptDrawWith(bool bOn,bool bAfterThirty,int32 Night,double NightHour,int32 Kept)
{
 if(Kept<=0||!FMath::IsFinite(NightHour)||NightHour<DrawFromH||NightHour>=DrawToH||!OriginalsSoughtWith(bOn,bAfterThirty,Night))return 0.;
 return KeptDrawPerHour*double(FMath::Min(Kept,KeptDrawMax));
}
double S47AlienAgenda::KeptDraw(int32 Night,double NightHour,int32 Kept){return KeptDrawWith(OriginalsOn(),AfterThirty(),Night,NightHour,Kept);}
bool S47AlienAgenda::CollectDueWith(bool bRetrieve,bool bAfterThirty,int32 OutNight,int32 Night,double NightHour,bool bOccasion)
{
 if(!bRetrieve||OutNight<=0||Night<OutNight||!FMath::IsFinite(NightHour)||PhaseWith(Night,bAfterThirty)!=ES47AgendaPhase::Retrieve)return false;
 if(NightHour<CollectFromH||NightHour>=CollectToH)return false; // the dark hours only: never by day, never in the evening
 if(Night>OutNight+1)return true;   // out a whole day and night and more
 if(Night>OutNight)return bOccasion||NightHour>=CollectDawnH; // the next hand at SARO, or the dawn after the day it lay out
 return S47AlienAgendaLocal::LeavingWith(Night,bAfterThirty)&&NightHour>=CollectDawnH; // the leaving night: with them, at its dawn
}
bool S47AlienAgenda::CollectDue(int32 OutNight,int32 Night,double NightHour,bool bOccasion){return CollectDueWith(RetrieveOn(),AfterThirty(),OutNight,Night,NightHour,bOccasion);}
bool S47AlienAgenda::ReturnDueWith(bool bReturn,bool bAfterThirty,int32 GoneNight,int32 Night,double NightHour)
{
 if(!bReturn||GoneNight<=0||Night<=GoneNight||!FMath::IsFinite(NightHour))return false; // never the night it went
 if(Night>=GoneNight+2)return true;            // two nights on at the latest
 if(NightHour>=ReturnDawnH)return true;        // the dawn of the night after: a day away
 if(PhaseWith(Night,bAfterThirty)!=ES47AgendaPhase::Retrieve)return true; // the crew has gone (night 31 on): at once
 return Night==LastNight;                      // night 30 from its morning: back before Dr. Ward's day (FS47Predecessor::FirstAssess)
}
bool S47AlienAgenda::ReturnDue(int32 GoneNight,int32 Night,double NightHour){return ReturnDueWith(ReturnOn(),AfterThirty(),GoneNight,Night,NightHour);}
int32 S47AlienAgenda::PickOriginal(int32 Seed,int32 Night,int32 Count)
{
 if(Count<=1)return 0;
 const uint32 H=HashCombine(GetTypeHash(Seed),GetTypeHash(Night*7919+433));
 return int32(H%uint32(Count));
}
float S47AlienAgenda::KeptAtSaroK(int32 Kept){return 1.f+KeptAtSaroStep*float(FMath::Clamp(Kept,0,KeptDrawMax));}
void S47AlienAgenda::SetKeptHere(int32 Kept){S47AlienAgendaLocal::KeptNow=FMath::Max(0,Kept);}
int32 S47AlienAgenda::KeptHere(){return S47AlienAgendaLocal::KeptNow;}

bool S47AlienAgenda::ReturningNight(int32 Night){return ReturningNightWith(On(),AfterThirty(),Night);}
bool S47AlienAgenda::ReturningNightWith(bool bOn,bool bAfterThirty,int32 Night)
{
 if(!bOn||!bAfterThirty||Night<=LastNight)return false;
 return PhaseWith(Night,true)==ES47AgendaPhase::Survey&&NightInPhase(Night,true)==1&&(Night-ReturnNight)%CycleNights==0;
}
bool S47AlienAgenda::LeaveShowOn(){return On()&&S47AlienAgendaLocal::CvLeaveShow.GetValueOnGameThread()!=0;}
// WEEK4-CURVE-20261125
bool S47AlienAgenda::FarSignsOn(){return On()&&S47AlienAgendaLocal::CvFarSigns.GetValueOnGameThread()!=0;}
bool S47AlienAgenda::FarSignsWith(bool bOn,bool bAfterThirty,int32 Night)
{
 return bOn&&Night>0&&PhaseWith(Night,bAfterThirty)==ES47AgendaPhase::Retrieve&&!LeavingNightWith(true,bAfterThirty,Night);
}
bool S47AlienAgenda::FarSignsTonight(int32 Night){return FarSignsWith(FarSignsOn(),AfterThirty(),Night);}
double S47AlienAgenda::FarObserverM(double BaseM,int32 Night)
{
 if(!FarSignsTonight(Night))return BaseM;
 return FMath::Max(FMath::Min(BaseM,ObserverNearestM),BaseM*double(ObserverDistanceK(Night)));
}
S47AlienAgenda::EShow S47AlienAgenda::ShowDueWith(bool bShow,bool bOn,bool bAfterThirty,int32 Night,double H,int32 LeftNight,int32 BackNight)
{
 if(!bOn||Night<=0||!FMath::IsFinite(H))return EShow::None;
 const double From=bShow?LeaveFromH:PlainLeaveFromH,To=bShow?LeaveToH:PlainLeaveToH;
 if(LeftNight!=Night&&H>=From&&H<To&&LeavingNightWith(bOn,bAfterThirty,Night))return EShow::Leave;
 if(BackNight!=Night&&H>=ArriveFromH&&H<ArriveToH&&ReturningNightWith(bOn,bAfterThirty,Night))return EShow::Back;
 return EShow::None;
}
S47AlienAgenda::EShow S47AlienAgenda::ShowDue(int32 Night,double H,int32 LeftNight,int32 BackNight)
{
 return ShowDueWith(S47AlienAgendaLocal::CvLeaveShow.GetValueOnGameThread()!=0,On(),AfterThirty(),Night,H,LeftNight,BackNight);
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
 // AGENDA-CARDS-20261125: the checks written before the cards and the cryptids' group hold the behaviour they were written for (both 0);
 // their own checks (10 and 11, below) set them
 const FCardsHold CardsAsBefore(0,0);
 int32 WasAnswered[AnsweredKeep];FMemory::Memcpy(WasAnswered,AnsweredNights,sizeof(WasAnswered));const int32 WasAnsweredNext=AnsweredNext;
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
  for(int32 Ph=0;Ph<int32(P::Gone);++Ph)for(int32 Pl=0;Pl<int32(ES47AgendaPull::Num);++Pl)if(Pl!=int32(ES47AgendaPull::EyesAway))B&=Pulls[Ph][Pl]>=.5f&&Pulls[Ph][Pl]<=2.f; // (EyesAway is a night's chance, not a weight)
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
  int32 Crew=0;for(const FIdPull& I:IdPulls)Crew+=I.Pull!=ES47AgendaPull::Cryptid;
  for(int32 Ph=0;Ph<int32(P::Num);++Ph){for(const FIdPull& I:IdPulls)if(I.Pull!=ES47AgendaPull::Cryptid)Mean[Ph]+=Pulls[Ph][int32(I.Pull)];Mean[Ph]/=double(FMath::Max(1,Crew));}
  Check(Mean[0]>=1.&&Mean[1]>Mean[0]&&Mean[2]>Mean[1]&&Mean[3]>Mean[2]&&Mean[3]>=1.1,
   FString::Printf(TEXT("the mean weight of the crew's listed events: survey %.2f, sample %.2f, listener %.2f, retrieve %.2f (rising week by week, none under 1: no week thinner than before; week four the heaviest), gone %.2f"),Mean[0],Mean[1],Mean[2],Mean[3],Mean[4]));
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
 // 6b AGENDA2-20261124: the crawler is the crab, the crew's: one card, its crossing weighted with the crew, none once the crew has gone
 {
  bool B=!IsCryptid(FString(TEXT("crawler")))&&!IsCryptid(FString(TEXT("glimpse_crawler")))&&CrewAlias(TEXT("crawler"))==TEXT("crab")&&CrewAlias(TEXT("Glimpse_Crawler"))==TEXT("crab")&&CrewAlias(TEXT("nordic"))==TEXT("nordic");
  B&=S47AlienProfile::OfFigure(TEXT("crawler"))==&S47AlienProfile::Card(S47AlienAI::EKind::Crab)&&S47AlienProfile::OfFigure(TEXT("crab"))==S47AlienProfile::OfFigure(TEXT("glimpse_crawler"));
  ES47AgendaPull Pl=ES47AgendaPull::Num;B&=PullOf(TEXT("road_glimpse"),Pl)&&Pl==ES47AgendaPull::Crab;
  B&=Pulls[int32(P::Sample)][int32(ES47AgendaPull::Crab)]>1&&Pulls[int32(P::Retrieve)][int32(ES47AgendaPull::Crab)]>1&&CrabLow[int32(P::Sample)]>1&&CrabLow[int32(P::Retrieve)]>1&&CrabLow[int32(P::Gone)]==0.;
  const int32 WasRefind=RefindNight;
  {const FTestHold H(1,1);
   B&=CrabLowShare(.42,9)>.42&&CrabLowShare(.42,25)>.42&&FMath::IsNearlyEqual(CrabLowShare(.42,17),.42)&&CrabLowShare(.42,33)==0.&&CrabLowShare(.42,43)>.42;
   NoteRefind(10);B&=RefindTonight(10)&&CrabLowShare(.42,10)>=RefindLowShare&&!RefindTonight(11);
   NoteRefind(17);B&=!RefindTonight(17);} // (no search for whom it saw in Listener: the card's own order)
  {const FTestHold H(0,1);B&=CrabLowShare(.42,9)==.42&&CrabLowShare(.42,33)==.42&&EventWeight(TEXT("road_glimpse"),25)==1.f;NoteRefind(9);B&=!RefindTonight(9);}
  RefindNight=WasRefind;
  Check(B,TEXT("the crawler is the crab (one card, CrewAlias), the crew's and no cryptid; its crossing more often and more often the low one in sample and retrieve, the low one by preference after the Pale One's search, never once the crew has gone; nothing with the switch off"));
 }
 // 6e AGENDA2-EYES-20261124: the low lights are the crew's eyes: most in Survey, none while the crew is away, back from night 36
 {
  bool B=IsEyes(TEXT("dusk_orb"))&&IsEyes(TEXT("Low Lights"))&&!IsCryptid(FString(TEXT("dusk_orb")))&&!IsCryptid(FString(TEXT("orb")))&&!IsEyes(TEXT("cosmic"));
  const auto E=[](P Ph){return Pulls[int32(Ph)][int32(ES47AgendaPull::Eyes)];};
  B&=E(P::Survey)>E(P::Sample)&&E(P::Survey)>E(P::Listener)&&E(P::Survey)>E(P::Retrieve)&&E(P::Survey)<=1.f&&E(P::Gone)==0.f;
  ES47AgendaPull Pl;B&=!PullOf(TEXT("dusk_orb"),Pl); // (their visits are a written-out schedule, never a rhythm chance)
  int32 Kept[5]={},Seeds=0;
  {const FTestHold H(1,1);
   for(int32 Sd=1;Sd<=200;++Sd){++Seeds;for(int32 N=1;N<=7;++N)Kept[0]+=EyesKeep(Sd,N);for(int32 N=8;N<=14;++N)Kept[1]+=EyesKeep(Sd,N);for(int32 N=31;N<=35;++N)Kept[2]+=EyesKeep(Sd,N);for(int32 N=36;N<=42;++N)Kept[3]+=EyesKeep(Sd,N);B&=EyesKeep(Sd,9)==EyesKeep(Sd,9);}
   B&=EyesAtMended(17,.1f)&&!EyesAtMended(17,.9f)&&!EyesAtMended(9,.1f)&&EyesSeen(9)==EyesSeenPoints&&EyesSeen(33)==0.;}
  {const FTestHold H(1,0);B&=!EyesKeep(1,40);}
  {const FTestHold H(0,1);bool All=true;for(int32 N=1;N<=40;++N)All&=EyesKeep(7,N);B&=All&&!EyesAtMended(17,.1f)&&EyesSeen(9)==0.;}
  B&=Kept[0]==Seeds*7&&Kept[1]<Seeds*7&&Kept[1]>Seeds*7/2&&Kept[2]==0&&Kept[3]==Seeds*7;
  Check(B,FString::Printf(TEXT("the low lights are the crew's eyes, no cryptid: every visit in survey (%d of %d), fewer in sample (%d), none on nights 31-35 (%d), back in full from night 36 (%d); in listener mostly at the dish mended last; seen by them the attention a little up; nothing with the switch off"),Kept[0],Seeds*7,Kept[1],Kept[2],Kept[3]));
 }
 // 6f AGENDA2-EYES-AWAY-20261124: one seen out on the land now and then, nearer the trail's place week by week, never two a night
 {
  const auto A=[](P Ph){return Pulls[int32(Ph)][int32(ES47AgendaPull::EyesAway)];};
  bool B=A(P::Survey)>A(P::Sample)&&A(P::Survey)>A(P::Listener)&&A(P::Survey)>A(P::Retrieve)&&A(P::Gone)==0.f&&A(P::Survey)<=.6f&&A(P::Retrieve)>=.25f;
  int32 W1=0,Gap=0,Back=0,N1=0;
  double MaxD[4]={},SumD[4]={};int32 Cnt[4]={};bool bRing=true,bSweep=true;
  static const FS47EventPlaces Planned(nullptr);
  {const FTestHold H(1,1);
   for(int32 Sd=1;Sd<=300;++Sd)
   {
    for(int32 N=1;N<=7;++N){++N1;W1+=EyesAwayNight(Sd,N);}
    for(int32 N=31;N<=35;++N)Gap+=EyesAwayNight(Sd,N)||EyesAwayDue(Sd,N,0,N);
    for(int32 N=36;N<=42;++N)Back+=EyesAwayNight(Sd,N);
    // never two a night: once shown, not due again that night, owed or drawn
    B&=!EyesAwayDue(Sd,5,5,5)&&!EyesAwayDue(Sd,12,12,0)&&EyesAwayDue(Sd,12,0,12);
   }
   for(int32 Ti=0;Ti<int32(ETrail::Num);++Ti)for(int32 Sd=1;Sd<=60;++Sd)for(int32 N=1;N<=30;++N)
   {
    FVector2D At;FString Id;
    if(!EyesAwayPick(Planned.All(),ETrail(Ti),Sd,N,nullptr,false,At,Id)){bRing=false;continue;}
    const int32 Wk=FMath::Min(3,(N-1)/WeekNights);
    const double D=FVector2D::Distance(At,TrailAt(ETrail(Ti)));
    MaxD[Wk]=FMath::Max(MaxD[Wk],D);SumD[Wk]+=D;++Cnt[Wk];
    bRing&=D<=EyesAwayRingM[Wk]+1.;
   }
   for(double Age=0;Age<EyesAwaySeconds;Age+=.5){const FVector Q=EyesAwayAt(FVector2D(0,0),.3,Age);bSweep&=FMath::Abs(Q.X)<=EyesAwaySweepM+3*EyesAwayLaneM&&FMath::Abs(Q.Y)<=EyesAwaySweepM+3*EyesAwayLaneM&&Q.Z>EyesAwayUpM-1&&Q.Z<EyesAwayUpM+1;}
   bSweep&=FVector::Dist(EyesAwayAt(FVector2D(0,0),.3,0),EyesAwayAt(FVector2D(0,0),.3,EyesAwayLegSeconds))>EyesAwaySweepM*1.5&&EyesAwayLevel(1.)<1.&&EyesAwayLevel(60.)==1.&&EyesAwayLevel(EyesAwaySeconds+1.)==0.;}
  {const FTestHold H(0,1);for(int32 N=1;N<=40;++N)B&=!EyesAwayNight(3,N)&&!EyesAwayDue(3,N,0,N);}
  double Mean[4];for(int32 Wk=0;Wk<4;++Wk)Mean[Wk]=Cnt[Wk]?SumD[Wk]/double(Cnt[Wk]):0.;
  const float Share=float(W1)/float(FMath::Max(1,N1));
  B&=bRing&&bSweep&&Gap==0&&Back>0&&Share>.3f&&Share<.6f&&MaxD[1]<=MaxD[0]&&MaxD[2]<=MaxD[1]&&MaxD[3]<=MaxD[2]&&Mean[1]<=Mean[0]&&Mean[2]<=Mean[1]&&Mean[3]<=Mean[2];
  Check(B,FString::Printf(TEXT("the eyes away: on %.0f%% of week one's nights (the most), none on 31-35, back from 36; never two a night; the place's distance to the trail's by week, at most %.0f, %.0f, %.0f, %.0f m (mean %.0f, %.0f, %.0f, %.0f), never growing; they sweep a line and turn"),
   Share*100,MaxD[0],MaxD[1],MaxD[2],MaxD[3],Mean[0],Mean[1],Mean[2],Mean[3]));
 }
 // 6c AGENDA2-20261124: the gap is not thin: the cryptids' weight on nights 31-35 never under week four's floor, their scenarios more often
 {
  double Gap=0,Four=0;int32 NG=0,NF=0;bool B=true;
  {const FTestHold H(1,1);
   for(const FIdPull& I:IdPulls)
   {
    if(I.Pull!=ES47AgendaPull::Cryptid&&I.Pull!=ES47AgendaPull::Crab)continue;
    for(int32 N=31;N<=35;++N){Gap+=EventWeight(FName(I.Id),N);++NG;}
    for(int32 N=22;N<=30;++N){Four+=EventWeight(FName(I.Id),N);++NF;}
   }
   for(int32 N=31;N<=35;++N)B&=CryptidGap(N)&&CryptidShare(.45f,N)>.45f&&CryptidShare(.45f,N)<=CryptidShareMax&&CryptidShare(.9f,N)==.9f;
   B&=!CryptidGap(30)&&!CryptidGap(36)&&CryptidShare(.45f,30)==.45f&&CryptidShare(.45f,36)==.45f&&CryptidsAfter(31)&&CryptidsAfter(70)&&!CryptidsAfter(30);}
  {const FTestHold H(1,0);B&=CryptidGap(33)&&!CryptidGap(40);}
  {const FTestHold H(0,1);B&=!CryptidGap(33)&&CryptidShare(.45f,33)==.45f&&!CryptidsAfter(40);}
  double Floor=0;for(const FIdPull& I:IdPulls)if(I.Pull!=ES47AgendaPull::Cryptid)Floor+=Pulls[int32(P::Retrieve)][int32(I.Pull)];
  int32 Crew=0;for(const FIdPull& I:IdPulls)Crew+=I.Pull!=ES47AgendaPull::Cryptid;Floor/=double(FMath::Max(1,Crew));
  Gap/=double(FMath::Max(1,NG));Four/=double(FMath::Max(1,NF));
  Check(B&&NG>0&&Gap>=Four&&Gap>=Floor,FString::Printf(TEXT("the gap: the cryptids' figures' mean weight on nights 31-35 %.2f (week four %.2f, week four's floor %.2f), the scenarios' own night shares raised in 31-35 only, never over %.2f; nothing with the switch off"),Gap,Four,Floor,CryptidShareMax));
 }
 // 6d AGENDA2-20261124: the return is shown the way the arrival was, on night 36 (and 64), never with AfterThirty 0 or the switch off
 {
  bool B;
  {const FTestHold H(1,1);B=ReturningNight(36)&&ReturningNight(64)&&!ReturningNight(35)&&!ReturningNight(37)&&!ReturningNight(43)&&!ReturningNight(1)&&!ReturningNight(8)&&!LeavingNight(36);}
  {const FTestHold H(1,0);B&=!ReturningNight(36)&&!ReturningNight(64);}
  {const FTestHold H(0,1);B&=!ReturningNight(36);}
  B&=ArriveFromH<ArriveToH&&LeaveFromH<LeaveToH&&ArriveFromH==24.5&&LeaveFromH==25.5&&LeaveToH<=29.5;
  Check(B,TEXT("the return: on night 36 (and 64) the lights come in as on night 1, from half past midnight; never with AfterThirty 0 or the switch off"));
 }
 // 6e AGENDA-LEAVE-20261125: the leaving and the coming back as a show: their hours, once each, the cycles' nights, nothing with a switch off
 {
  using E=EShow;
  const auto D=[](bool bShow,bool bOn,bool bAfter,int32 N,double H,int32 Left=0,int32 Back=0){return ShowDueWith(bShow,bOn,bAfter,N,H,Left,Back);};
  // night 30: from 01:30 to 05:30, not before, not after; never on 29 or 31; once (the night it was shown is kept)
  bool B=D(true,true,true,30,25.5)==E::Leave&&D(true,true,true,30,27.)==E::Leave&&D(true,true,true,30,25.4)==E::None&&D(true,true,true,30,29.5)==E::None
   &&D(true,true,true,30,23.)==E::None&&D(true,true,true,29,26.)==E::None&&D(true,true,true,31,26.)==E::None&&D(true,true,true,30,26.,30)==E::None&&D(true,true,true,30,26.,29)==E::Leave;
  // with AfterThirty 0 the crew still leaves on 30, never again; the later cycles' leaving nights 63 and 91
  B&=D(true,true,false,30,26.)==E::Leave&&D(true,true,false,63,26.)==E::None&&D(true,true,true,63,26.)==E::Leave&&D(true,true,true,91,26.)==E::Leave&&D(true,true,true,62,26.)==E::None;
  // the coming back: 36, 64, 92 from 00:30 to 02:45, once; never 35, 37, 43, 50 or 1; never with AfterThirty 0
  for(const int32 N:{36,64,92})B&=D(true,true,true,N,24.5)==E::Back&&D(true,true,true,N,26.)==E::Back&&D(true,true,true,N,24.4)==E::None&&D(true,true,true,N,26.75)==E::None&&D(true,true,true,N,25.,0,N)==E::None&&D(true,true,false,N,25.)==E::None;
  for(const int32 N:{1,8,35,37,43,50,65})B&=D(true,true,true,N,25.)==E::None;
  // the agenda off: nothing at all
  for(const int32 N:{30,36,63,64,92})for(const double H:{24.6,25.6,26.,28.})B&=D(true,false,true,N,H)==E::None&&D(false,false,true,N,H)==E::None;
  // cvar 0: the old pass, as before: the leaving from 03:30 (not 01:30) to 05:45, the coming back from 00:30, once by the session's nights
  B&=D(false,true,true,30,26.)==E::None&&D(false,true,true,30,27.5)==E::Leave&&D(false,true,true,30,29.6)==E::Leave&&D(false,true,true,30,29.75)==E::None&&D(false,true,true,30,28.,30)==E::None
   &&D(false,true,true,63,28.)==E::Leave&&D(false,true,true,36,24.5)==E::Back&&D(false,true,true,36,25.,0,36)==E::None&&D(false,true,false,36,25.)==E::None&&D(false,true,true,29,28.)==E::None;
  // and by the switches read (the agenda's own hold)
  {const FTestHold H(1,1);B&=ShowDueWith(true,On(),AfterThirty(),36,25.,0,0)==E::Back&&ShowDueWith(true,On(),AfterThirty(),30,26.,0,0)==E::Leave;}
  {const FTestHold H(1,0);B&=ShowDueWith(true,On(),AfterThirty(),36,25.,0,0)==E::None&&ShowDueWith(true,On(),AfterThirty(),30,26.,0,0)==E::Leave;}
  {const FTestHold H(0,1);B&=ShowDueWith(true,On(),AfterThirty(),30,26.,0,0)==E::None&&ShowDueWith(true,On(),AfterThirty(),36,25.,0,0)==E::None;}
  B&=LeaveBearing>=0.&&LeaveBearing<360.;
  Check(B,TEXT("the leaving show: night 30 (and 63, 91) from 01:30 to 05:30, the coming back 36, 64, 92 from 00:30 to 02:45, each once a save; with AfterThirty 0 only the leaving of 30; cvar 0: the old pass, as before (03:30, 00:30, once a session); nothing with the agenda off"));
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
 // 10 AGENDA-CARDS-20261125: the Nordic observes from far off, the Cosmic one only answers, the crab works in weeks two and four
 {
  const double WasFrom=AnswerFrom;const bool bWas=bAnswered;
  FMemory::Memzero(AnsweredNights,sizeof(AnsweredNights));AnsweredNext=0;
  const auto ClockOf=[](int32 N){return double(N-1)*FS47FreeformSession::SecondsInDay+23.*3600.;}; // 23:00 of night N
  using A=EFigureAt;
  bool BN=true,BC=true,BK=true,BRoad=true,BOff=true;
  int32 Low[4]={},Cross[4]={},LowTracks=0,LowSR=0,NordicN=0,NordicLooks=0,CosmicNo=0,CosmicYes=0,YesN=0;
  {const FTestHold H(1,1);const FCardsHold C(1,1);
   // the Nordic: the crew's figure on the rise every night the crew is out; never on foot nor in the beam; none while it is away
   for(int32 N=1;N<=42;++N)
   {
    const bool bAway=N>LastNight&&N<ReturnNight;
    for(const float R:{.1f,.6f})
    {
     BN&=CardFigure(TEXT("cosmic"),A::Rise,N,R)==(bAway?TEXT(""):TEXT("nordic"))&&CardFigure(TEXT("nordic"),A::Rise,N,R)==(bAway?TEXT(""):TEXT("nordic"));
     BN&=CardFigure(TEXT("nordic"),A::Near,N,R).IsEmpty()&&CardFigure(TEXT("nordic"),A::Beam,N,R).IsEmpty()&&CardFigure(TEXT("cosmic"),A::Near,N,R).IsEmpty();
     BN&=CardFigure(FString(),A::Rise,N,R).IsEmpty(); // the shade is the cryptids' own (the group on)
    }
   }
   BN&=FigureAtOfSalt(0x484f525au)==A::Rise&&FigureAtOfSalt(0x46494731u)==A::Near&&FigureAtOfSalt(0x4245414du)==A::Beam&&ObserverDistanceK(28)<1.f;
   // the Cosmic one: only on a night she answers; a taking always, a big take only AnswerGapNights after the last; never once the crew has gone
   BC&=!AnsweredTonight(10);
   Answer(ClockOf(10));
   BC&=AnsweredTonight(10)&&!AnsweredTonight(11)&&CardFigure(TEXT("nordic"),A::Near,10,.5f)==TEXT("cosmic")&&CardFigure(TEXT("nordic"),A::Rise,10,.5f)==TEXT("cosmic")&&CardFigure(TEXT("nordic"),A::Beam,10,.5f)==TEXT("cosmic");
   BC&=CardFigure(FString(),A::Rise,10,.5f).IsEmpty()&&EventWeight(TEXT("horizon_figure"),10)>=EventWeight(TEXT("horizon_figure"),11)*(AnswerFigureK-.01f)&&EventWeight(TEXT("road_glimpse"),10)>EventWeight(TEXT("road_glimpse"),11);
   Answer(ClockOf(11));BC&=!AnsweredTonight(11);
   Answer(ClockOf(11),true);BC&=AnsweredTonight(11);
   Answer(ClockOf(14));BC&=AnsweredTonight(14);
   Answer(ClockOf(33),true);BC&=!AnsweredTonight(33);
   // REVIEW5-20261125: the answered nights go into a save and come back the same (a Continue draws the same); a new game has none
   {const TArray<int32> Was=AnsweredList();BC&=Was==TArray<int32>({10,11,14,33});SetAnswered(TArray<int32>());BC&=!AnsweredTonight(10)&&AnsweredList().IsEmpty();
    SetAnswered(Was);BC&=AnsweredList()==Was&&AnsweredTonight(10)&&AnsweredTonight(14)&&!AnsweredTonight(12);}
   // the crab: seldom in survey and listener, mostly in sample and retrieve, never in gone; its prints always in sample and retrieve
   BK&=CrabLowShare(.42,3)<.3&&CrabLowShare(.42,17)<.3&&CrabLowShare(.42,9)>.6&&CrabLowShare(.42,25)>.6&&CrabLowShare(.42,33)==0.&&CrabLowShare(.42,43)>.6;
   BK&=CrabTracks(9)&&CrabTracks(25)&&!CrabTracks(3)&&!CrabTracks(17)&&!CrabTracks(33)&&CrabTracks(43);
   // the road, on the cards (bounded: 60 seeds, nights 1-30, three speeds)
   const auto All=[](const TCHAR*){return true;};
   for(int32 Sd=1;Sd<=60;++Sd)for(int32 N=1;N<=30;++N)for(const double V:{0.,12.,30.})
   {
    const S47RoadGlimpse::FPlan Pl=S47RoadGlimpse::PlanFor(Sd,N,V,All);
    const bool bAns=AnsweredTonight(N);const int32 Wk=FMath::Min(3,(N-1)/WeekNights);
    if(bAns){if(Pl.Body==S47RoadGlimpse::EBody::Tall){++YesN;CosmicYes+=Pl.Id==TEXT("cosmic");}}else CosmicNo+=Pl.Id==TEXT("cosmic");
    ++Cross[Wk];
    if(Pl.Body==S47RoadGlimpse::EBody::Low){++Low[Wk];if(Wk==1||Wk==3){++LowSR;LowTracks+=Pl.bTracks;}}
    // (the observer's long stop where there is room for it: at a crawl or at town speeds; at highway speed none fits in 120 m)
    if(Pl.Id==TEXT("nordic")){if(V<=12.){++NordicN;NordicLooks+=Pl.bLooks&&FMath::IsNearlyEqual(S47RoadGlimpse::LookOf(Pl),ObserverLookSeconds);}BRoad&=!Pl.bLooks||Pl.AheadM-V*S47RoadGlimpse::CrossSeconds(Pl)>=S47RoadGlimpse::GoneWithinM-1e-6;}
    BRoad&=Pl.AheadM>=S47RoadGlimpse::FromM&&Pl.AheadM<=S47RoadGlimpse::ToM;
   }
  }
  // the switches off: as before
  {const FTestHold H(1,1);const FCardsHold C(0,0);
   BOff&=!AnsweredTonight(10)&&FMath::IsNearlyEqual(CrabLowShare(.42,3),.42)&&!CrabTracks(9)&&CardFigure(TEXT("cosmic"),A::Near,10,.9f)==TEXT("cosmic")&&CardFigure(FString(),A::Rise,25,.1f)==SteerFigure(FString(),25,.1f);}
  {const FTestHold H(0,1);const FCardsHold C(1,1);BOff&=!CardsOn()&&!CryptidGroupOn()&&CardFigure(TEXT("cosmic"),A::Near,10,.9f)==TEXT("cosmic")&&!AnsweredTonight(10)&&!CrabTracks(9);}
  FMemory::Memcpy(AnsweredNights,WasAnswered,sizeof(WasAnswered));AnsweredNext=WasAnsweredNext;AnswerFrom=WasFrom;bAnswered=bWas;
  const float LS[4]={float(Low[0])/FMath::Max(1,Cross[0]),float(Low[1])/FMath::Max(1,Cross[1]),float(Low[2])/FMath::Max(1,Cross[2]),float(Low[3])/FMath::Max(1,Cross[3])};
  BRoad&=CosmicNo==0&&YesN>0&&CosmicYes*2>YesN&&NordicN>0&&NordicLooks==NordicN&&LowTracks==LowSR&&LS[1]>LS[0]+.2f&&LS[3]>LS[2]+.2f;
  Check(BN,TEXT("cards: the Nordic is the crew's figure on the rise every night it is out (nearer each night of retrieve), never the one on foot nor in the beam; the shade is left to the cryptids"));
  Check(BC,TEXT("cards: the Cosmic one only on a night she answers (a taking by the crew always, a big take at most every third night), then on the rise, on foot and in the beam, the rise and the road more often; never once the crew has gone"));
  Check(BK,TEXT("cards: the crab crosses the road seldom in survey and listener, mostly in sample and retrieve (the low one after the Pale One's search as before), never once the crew has gone, and leaves its prints in sample and retrieve"));
  Check(BRoad,FString::Printf(TEXT("cards on the road: the low share by week %.2f %.2f %.2f %.2f, the crab's prints %d of %d in sample and retrieve, the Nordic stops to look %d of %d at up to 12 m/s, the Cosmic one %d on nights unanswered, %d of %d on answered ones; always 60 to 120 m ahead and off the road in time"),
   LS[0],LS[1],LS[2],LS[3],LowTracks,LowSR,NordicLooks,NordicN,CosmicNo,CosmicYes,YesN));
  Check(BOff,TEXT("s47.alien.AgendaCards and s47.alien.CryptidGroup 0 (or s47.alien.Agenda 0): the old picks, the old crab share, no prints forced, no answered night"));
 }
 // 11 AGENDA-CARDS-20261125 (step 6): the cryptids their own group: their own table by their own tide, never by the crew's week
 {
  double Floor=0;int32 Crew=0;for(const FIdPull& I:IdPulls)if(I.Pull!=ES47AgendaPull::Cryptid){Floor+=Pulls[int32(P::Retrieve)][int32(I.Pull)];++Crew;}Floor/=double(FMath::Max(1,Crew));
  using T=ES47CryptidTide;using Q=ES47CryptidPull;
  const auto W=[](T Ti,Q Pu){return CryptidPulls[int32(Ti)][int32(Pu)];};
  bool B=W(T::Month,Q::Shade)==1.f&&W(T::Month,Q::Scenario)==1.f&&W(T::Gap,Q::Shade)>=Floor&&W(T::Back,Q::Shade)>=Floor&&W(T::Alone,Q::Shade)>=Floor&&W(T::Gap,Q::Scenario)>1.f&&W(T::Alone,Q::Scenario)>1.f;
  B&=CryptidTideWith(30,true)==T::Month&&CryptidTideWith(31,true)==T::Gap&&CryptidTideWith(35,false)==T::Gap&&CryptidTideWith(36,true)==T::Back&&CryptidTideWith(36,false)==T::Alone&&CryptidTideWith(1,true)==T::Month;
  double GapMin=9,BackMin=9;bool bMonth=true,bShade=true,bAlone=true;
  {const FTestHold H(1,1);const FCardsHold C(0,1);
   for(int32 N=1;N<=30;++N){bMonth&=EventWeight(TEXT("horizon_figure"),N)==1.f&&EventWeight(TEXT("beam_figure"),N)==1.f&&CryptidShare(.45f,N)==.45f;for(const float R:{.1f,.4f,.9f})bShade&=CardFigure(FString(),EFigureAt::Rise,N,R).IsEmpty();}
   for(int32 N=31;N<=35;++N){GapMin=FMath::Min<double>(GapMin,FMath::Min(EventWeight(TEXT("horizon_figure"),N),EventWeight(TEXT("road_glimpse"),N)));B&=CryptidShare(.45f,N)>.45f&&CryptidShare(.45f,N)<=CryptidShareMax&&CryptidGap(N)&&CryptidsAfter(N)&&CrewAway(N);}
   for(int32 N=36;N<=70;++N){BackMin=FMath::Min<double>(BackMin,FMath::Min(EventWeight(TEXT("horizon_figure"),N),EventWeight(TEXT("beam_figure"),N)));B&=CryptidShare(.45f,N)==.45f&&!CrewAway(N);}
   B&=SteerFigure(FString(),25,.1f)==TEXT("nordic");} // (the old pick turned the shade into the observer in retrieve; the group does not)
  {const FTestHold H(1,0);const FCardsHold C(0,1);for(int32 N=36;N<=50;++N)bAlone&=CrewAway(N)&&CryptidShare(.45f,N)>.45f&&EventWeight(TEXT("horizon_figure"),N)>=Floor;}
  {const FTestHold H(1,1);const FCardsHold C(0,0);B&=CryptidShare(.45f,40)==.45f&&EventWeight(TEXT("horizon_figure"),40)==1.f&&FMath::IsNearlyEqual(CryptidShare(.45f,33),FMath::Min(.45f*Pulls[int32(P::Gone)][int32(ES47AgendaPull::Cryptid)],CryptidShareMax));}
  {const FTestHold H(1,0);const FCardsHold C(0,0);B&=CryptidShare(.45f,40)==.45f;}
  {const FTestHold H(0,1);const FCardsHold C(1,1);B&=CryptidShare(.45f,33)==.45f&&EventWeight(TEXT("horizon_figure"),33)==1.f;}
  Check(B&&bMonth&&bShade&&bAlone&&GapMin>=Floor&&BackMin>=Floor,FString::Printf(TEXT("cryptids, their own group: nights 1-30 their own nights whatever the crew's week (the shade never the crew's); nights 31-35 the shade's weight at least %.2f and the scenarios' shares raised; from 36 with the crew back at least %.2f (week four's mean %.2f); with AfterThirty 0 raised for good; 0 as before"),GapMin,BackMin,Floor));
 }
 // 12 WEEK4-CURVE-20261125: the crew's far signs in Retrieve, never on the leaving night, never before 22 nor once the crew has gone;
 // the observer's sign nearer each night, never under ObserverNearestM; the switch off (or the agenda off): nothing moved
 {
  bool B=true;
  for(int32 N=1;N<=70;++N)
  {
   const bool bWant=(N>=22&&N<=29)||(N>=57&&N<=62);
   B&=FarSignsWith(true,true,N)==bWant&&!FarSignsWith(false,true,N)&&FarSignsWith(true,false,N)==(N>=22&&N<=29);
  }
  double Near=1e9,Far=0;bool bOff=true,bSteps=true;
  {const FTestHold H(1,1);
   if(FarSignsOn())
   {
    double Was=1e9;
    for(int32 N=22;N<=29;++N){const double D=FarObserverM(90.,N);Near=FMath::Min(Near,D);Far=FMath::Max(Far,D);bSteps&=D<=Was;Was=D;}
    bOff&=FarObserverM(90.,21)==90.&&FarObserverM(90.,30)==90.&&FarObserverM(90.,33)==90.;
   }}
  {const FTestHold H(0,1);for(int32 N=1;N<=40;++N)bOff&=!FarSignsTonight(N)&&FarObserverM(90.,N)==90.;}
  Check(B&&bOff&&bSteps&&(Near==1e9||(Near>=ObserverNearestM-1e-6&&Far<90.)),FString::Printf(TEXT("far signs in retrieve (s47.alien.AgendaFarSigns): nights 22-29 (and 57-62), never 30, never 31-35; the observer's point %.0f to %.0f m (from 90, never under %.0f); off with the agenda"),Far,Near==1e9?0.:Near,ObserverNearestM));
 }
 FMemory::Memcpy(AnsweredNights,WasAnswered,sizeof(WasAnswered));AnsweredNext=WasAnsweredNext;
 return OK;
}

// ---- N-79: they leave over the place they followed you most ----
namespace S47AlienAgenda
{
 static TArray<FFollow> GFollows;
 static FString FollowKey(const FFollow& F){return F.Place.IsEmpty()?FString::Printf(TEXT("#%d"),FMath::FloorToInt(FMath::Fmod(FMath::Fmod(F.Deg,360.)+360.,360.)/30.)):F.Place;}
 static bool Newer(const FFollow& A,const FFollow& B){return A.Night!=B.Night?A.Night>B.Night:A.Clock>B.Clock;}
 int32 NoFortySevenDeg(double Deg)
 {
  const int32 N=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Deg,360.)+360.,360.))%360;
  return N%100==47?N+1:N;
 }
 int32 FollowCountAt(const TArray<FFollow>& In,int32& OutNewest)
 {
  int32 Best=0;OutNewest=-1;
  for(int32 I=0;I<In.Num();++I)
  {
   const FString K=FollowKey(In[I]);int32 C=0,Nw=I;
   for(int32 J=0;J<In.Num();++J)if(FollowKey(In[J])==K){++C;if(Newer(In[J],In[Nw]))Nw=J;}
   if(C>Best||(C==Best&&OutNewest>=0&&Newer(In[Nw],In[OutNewest]))){Best=C;OutNewest=Nw;}
  }
  return Best;
 }
 double LeaveBearingFor(const TArray<FFollow>& In,double Fallback)
 {
  if(In.Num()<LeaveMinFollows)return Fallback;
  int32 Nw=-1;if(FollowCountAt(In,Nw)<1||Nw<0)return Fallback;
  return NoFortySevenDeg(In[Nw].Deg);
 }
 void NoteFollow(int32 Night,double Clock,double Deg,double DistM,const FString& Place)
 {
  if(Night<=0)return;
  FFollow F;F.Night=Night;F.Clock=Clock;F.Deg=Deg;F.DistM=DistM;F.Place=Place;GFollows.Add(F);
  while(GFollows.Num()>FollowMax)GFollows.RemoveAt(0);
 }
 const TArray<FFollow>& Follows(){return GFollows;}
 void SetFollows(const TArray<FFollow>& In){GFollows=In;while(GFollows.Num()>FollowMax)GFollows.RemoveAt(0);}
}
