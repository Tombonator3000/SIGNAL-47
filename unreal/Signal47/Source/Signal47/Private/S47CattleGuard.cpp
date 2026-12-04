#include "S47CattleGuard.h"
#include "S47NightRhythm.h"
#include "S47RoadGlimpse.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"

// SCEN-CATTLEGUARD-20261121: the pure part of scenario B (S47CattleGuard.h). The world's part is S47CattleGuardPlay.cpp.
namespace S47CattleGuardLocal
{
 TAutoConsoleVariable<int32> CvCattleGuard(TEXT("s47.scen.CattleGuard"),1,TEXT("Scenario B, the cattle guard (ALIEN_SCENARIOS_20261121): 1 nights 3 to 7, midnight to two, the low one crosses the highway at the cattle guard (or the turnoff, or the pull-off south), with its forewarnings, its prints, the fence and the radio's beat; 0 as before (the road glimpse only by its own draw)."));
 // Salts of the seed's draws.
 constexpr uint32 SaltPlace=0x43475031u,SaltSide=0x43475332u;
 S47RoadGlimpse::FPlan Crossing(double Speed)
 {
  S47RoadGlimpse::FPlan Plan;
  Plan.Body=S47RoadGlimpse::EBody::Low;
  Plan.Slow=FS47CattleGuard::Slow;
  Plan.bLooks=true;
  Plan.PaceM=FS47CattleGuard::PaceM;
  Plan.Bolt=FS47CattleGuard::Bolt;
  Plan.Look=FS47CattleGuard::LookFor(Speed);
  return Plan;
 }
 // The words a record may not have (the brief's list, as S47NightPlaces' Plain): no kind of being, nothing explained.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("crawler"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct")})if(L.Contains(W))return false;
  return true;
 }
}

const TCHAR* const FS47CattleGuard::Places[3]={TEXT("road:cattle_guard"),TEXT("road:turnoff"),TEXT("road:pullout_south")};

bool FS47CattleGuard::Enabled(){return S47CattleGuardLocal::CvCattleGuard.GetValueOnGameThread()!=0;}

FString FS47CattleGuard::PlaceFor(int32 Seed)
{
 // The doc's place first: the cattle guard in three games of five, the turnoff or the pull-off south in one each.
 const float R=FS47NightRhythm::Roll(Seed,1,S47CattleGuardLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
double FS47CattleGuard::SideFor(int32 Seed){return FS47NightRhythm::Roll(Seed,1,S47CattleGuardLocal::SaltSide)<.5f?1.:-1.;}

double FS47CattleGuard::StartAtM(double Speed)
{
 const double V=FMath::IsFinite(Speed)?FMath::Abs(Speed):0.;
 return FMath::Clamp(PaceM+V*S47RoadGlimpse::RunOutSeconds(S47CattleGuardLocal::Crossing(V)),CrossMinM,CrossMaxM);
}
double FS47CattleGuard::LookFor(double Speed)
{
 const double V=FMath::IsFinite(Speed)?FMath::Abs(Speed):0.;
 return V<.5?1.6:FMath::Clamp((PaceM-LookEndM)/V,.5,1.6);
}
int32 FS47CattleGuard::AttentionFor(int32 InNight,float Roll){return InNight<AttentionFrom?0:FMath::Clamp(3+int32(FMath::Clamp(Roll,0.f,.999f)*4.f),3,6);}
double FS47CattleGuard::CoyoteX(double Side,double Age,bool* bOn)
{
 const double T=FMath::Max(0.,Age)*9./24.;
 if(bOn)*bOn=Age>=0&&T<1.;
 return FMath::Lerp(Side*12.,-Side*12.,FMath::Clamp(T,0.,1.));
}
const TCHAR* FS47CattleGuard::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Signs:return TEXT("signs");case EPhase::Omen:return TEXT("omen");
  case EPhase::Crossing:return TEXT("crossing");case EPhase::After:return TEXT("after");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}

FS47CattleGuard::FOut FS47CattleGuard::Step(double Dt,const FIn& In,float Roll)
{
 FOut O;
 if(In.Night!=StepNight)
 {
  // A new night: what was done once a night may come again (not the caller, not the scenario once it was seen).
  StepNight=In.Night;bCoyotes=bDipped=bCrossAsked=bSwelled=false;IdleFor=TapeFor=IdleReal=0;
 }
 if(!Enabled()||!In.bLive||!NightOpen(In.Night)){P=EPhase::Off;return O;}
 // Seen on an earlier night: over for the game (what it left stands by its own site, the prints until the next evening).
 if(DoneNight>0&&DoneNight!=In.Night){P=EPhase::Done;return O;}
 O.bSigns=SignsHour(In.Hour);
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 // After the crossing: the engine left running near the place, and the recorder.
 if(CrossedNight==In.Night&&CrossedAt>=0)
 {
  if(In.Hour>=CrossedAt+AfterHours||In.Hour<CrossedAt){P=DoneNight==In.Night?EPhase::Done:EPhase::Waiting;return O;}
  P=EPhase::After;
  if(In.bIdleNear)
  {
   IdleFor+=S47Sneak::ScenNoticeDt(Dtc,In.SeenK); // SNEAK-REST-20261204: later for a body low and dark by the truck (1: Dtc to the bit)
   IdleReal+=Dtc;
   O.Beat=bSwelled?1.:FMath::Clamp(.35+.5*IdleFor/IdleSeconds,.35,.85);
   if(!bSwelled&&IdleFor>=IdleSeconds)
   {
    bSwelled=bIdled=true;O.bSwell=true;O.Attention=AttentionFor(In.Night,Roll);
    if(IdleReal>IdleSeconds+.25)O.LateS=IdleReal;
   }
  }
  else{IdleFor=FMath::Max(0.,IdleFor-Dtc*.5);IdleReal=FMath::Max(0.,IdleReal-Dtc*.5);}
 }
 else if(!HourOpen(In.Hour)){P=O.bSigns?EPhase::Signs:EPhase::Waiting;return O;}
 else if(bCrossAsked){P=EPhase::Crossing;O.Beat=1;}
 else if(In.bDriving&&In.AheadM>0&&In.AheadM<=OmenFromM+400)
 {
  P=In.AheadM<=OmenFromM?EPhase::Omen:EPhase::Signs;
  // The coyotes first, well short of it, running from its side.
  if(!bCoyotes&&In.AheadM<=CoyotesAtM&&In.AheadM>CrossMaxM+60){bCoyotes=true;O.bCoyotes=true;}
  if(In.AheadM<=OmenFromM)O.Beat=FMath::Clamp(.3+.7*(OmenFromM-In.AheadM)/(OmenFromM-CrossMaxM),.3,1.);
  if(!bDipped&&In.AheadM<=DipAtM){bDipped=true;O.bDip=true;}
  // The crossing, where the truck can see it the longest: as far as it must be for the whole crossing to be in the lights, within
  // the road glimpse's 60 to 120 m; never once the truck is within reach of where it would be.
  const double Want=StartAtM(In.Speed);
  if(In.bGroundFree&&In.Speed>=8&&In.AheadM<=Want&&In.AheadM>PaceM+2.){bCrossAsked=true;O.bCross=true;P=EPhase::Crossing;}
 }
 else P=O.bSigns?EPhase::Signs:EPhase::Waiting;
 // The recorder running while the beat plays (in the cab, or by the truck with its door open): the beat is on the tape.
 if(O.Beat>.3&&In.bRecording&&!bTaped){TapeFor+=Dtc;if(TapeFor>=TapeSeconds){bTaped=true;O.bTape=true;}}
 return O;
}

void FS47CattleGuard::Crossed(bool bSeen,int32 InNight,double Hour)
{
 CrossedNight=InNight;CrossedAt=FMath::IsFinite(Hour)?Hour:-1;bCrossAsked=true;
 if(bSeen)DoneNight=InNight;
}

S47J::FObj FS47CattleGuard::Save() const
{
 auto O=S47J::New();
 if(DoneNight>0)S47J::Set(O,TEXT("done"),DoneNight);
 if(CallerNight>0)S47J::Set(O,TEXT("caller"),CallerNight);
 if(CrossedNight>0){S47J::Set(O,TEXT("crossed"),CrossedNight);S47J::Set(O,TEXT("at"),CrossedAt);}
 if(bIdled)S47J::Set(O,TEXT("idled"),true);
 if(bTaped)S47J::Set(O,TEXT("taped"),true);
 if(bCoyotesSeen)S47J::Set(O,TEXT("coyotes"),true);
 return O;
}
void FS47CattleGuard::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 DoneNight=FMath::Clamp(S47J::Int(O,TEXT("done")),0,1000);CallerNight=FMath::Clamp(S47J::Int(O,TEXT("caller")),0,1000);
 CrossedNight=FMath::Clamp(S47J::Int(O,TEXT("crossed")),0,1000);
 const double At=S47J::Num(O,TEXT("at"),-1);CrossedAt=CrossedNight>0&&FMath::IsFinite(At)&&At>=19&&At<31?At:-1;
 if(CrossedAt<0)CrossedNight=0;
 bIdled=S47J::Bool(O,TEXT("idled"));bTaped=S47J::Bool(O,TEXT("taped"));bCoyotesSeen=S47J::Bool(O,TEXT("coyotes"));
 // The night it crossed: not asked again tonight after a Continue.
 StepNight=CrossedNight;bCrossAsked=CrossedNight>0;
}

FString FS47CattleGuard::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("road:turnoff"))return TEXT("the county road turnoff");
 if(PlaceId==TEXT("road:pullout_south"))return TEXT("the pull-off south of town");
 return TEXT("the cattle guard on the highway");
}
FString FS47CattleGuard::CallerLine(const FString& PlaceId)
{
 const FString Where=PlaceId==TEXT("road:turnoff")?TEXT("down by the county road turnoff"):PlaceId==TEXT("road:pullout_south")?TEXT("at that pull-off south of town"):TEXT("on the cattle guard out on the highway");
 return FString::Printf(TEXT("Earl, I drive home late from the Feed and Seed, and twice now there's been something %s after midnight. Low down, like a dog lying flat, only it isn't a dog. My husband says it's a calf got out. You tell me what calf sits on a cattle guard."),*Where);
}
FString FS47CattleGuard::SignsRecord(const FString& PlaceId,const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at %s: a dead coyote on the shoulder, laid out straight, nothing on it that a car would do. On the other side the cattle stood along the fence in a line, every head turned to the road, none of them grazing."),*Clock,*PlaceWords(PlaceId));
}
FString FS47CattleGuard::CoyotesRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, driving: two coyotes came over the highway ahead of the truck at a dead run, one after the other, from the same side, and never looked at the lights."),*Clock);
}
FString FS47CattleGuard::BeatRecord(const FString& Clock,bool bSwelled)
{
 return FString::Printf(TEXT("At %s, in the truck: the hiss on the radio turned into a slow double beat, like a heart, louder the nearer I came, and the headlights sagged once and came back.%s"),*Clock,
  bSwelled?TEXT(" Sitting there with the engine running it got louder and closer together."):TEXT(""));
}
FString FS47CattleGuard::IdleRecord(const FString& PlaceId,const FString& Clock)
{
 return FString::Printf(TEXT("At %s, stopped at %s with the engine running: the beat on the radio came louder and closer together, as if whatever made it had come nearer the truck. Nothing came out of the dark that I saw."),*Clock,*PlaceWords(PlaceId));
}
FString FS47CattleGuard::StrandRecord(const FString& Clock,bool bDay)
{
 return FString::Printf(TEXT("At %s%s, at the fence past the shoulder: a strand of something pale caught on the bottom wire, finer than hair and cold, and under it the grass pressed flat in one narrow line going out into the pasture."),*Clock,bDay?TEXT(""):TEXT(" by the lamp"));
}
FString FS47CattleGuard::TapeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the field recorder running in the truck: under the hiss of the radio a slow double beat like a heart, and once, close to the microphone, breath that rasps."),*Clock);
}

double FS47CattleGuard::SwellAfter(double SeenK){return IdleSeconds/S47Sneak::ScenNoticeDt(1.,SeenK);}

bool FS47CattleGuard::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s cattle guard: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using namespace S47CattleGuardLocal;
 // The place: one of the three from the doc, the cattle guard the most, all three over the seeds; a side either way; the seed's.
 {
  int32 Guard=0,Turn=0,South=0,East=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed)
  {
   const FString P0=PlaceFor(Seed);Guard+=P0==Places[0];Turn+=P0==Places[1];South+=P0==Places[2];East+=SideFor(Seed)>0;
   bSame&=P0==PlaceFor(Seed)&&SideFor(Seed)==SideFor(Seed);
  }
  Check(Guard>Turn&&Guard>South&&Turn>40&&South>40&&Guard+Turn+South==400&&East>120&&East<280&&bSame,FString::Printf(TEXT("the place is the seed's: the cattle guard %d, the turnoff %d, the pull-off south %d of 400; from the east %d"),Guard,Turn,South,East));
 }
 // Gating: nights 3 to 7 only, midnight to two only, and the hours never before 22 (near contact rare before 22: it is not even near).
 {
  bool bNights=true,bHours=true;
  for(int32 N=1;N<=30;++N)bNights&=NightOpen(N)==(N>=3&&N<=7);
  for(double H=19;H<30;H+=.05)bHours&=HourOpen(H)==(H>=24&&H<26);
  Check(bNights&&bHours&&FromHour>=22&&!NightOpen(1)&&!NightOpen(2)&&!NightOpen(8),TEXT("week one only, nights 3 to 7, from midnight to two, never before 22"));
 }
 // A night by itself: the truck driven at the place from 900 m at 22 m/s, every 0.05 s.
 const auto Drive=[&](FS47CattleGuard& G,int32 N,double H,double V,bool bFree,FOut* Sum,TArray<EPhase>* Seen)->int32
 {
  int32 Crossings=0;
  for(double A=900;A>-50;A-=V*.05)
  {
   FIn In;In.Night=N;In.Hour=H;In.bLive=true;In.bDriving=true;In.Speed=V;In.AheadM=A;In.bGroundFree=bFree;
   const FOut O=G.Step(.05,In,.5f);
   if(O.bCross){++Crossings;if(Sum)Sum->Beat=FMath::Max(Sum->Beat,A);}
   if(Sum){Sum->bCoyotes|=O.bCoyotes;Sum->bDip|=O.bDip;Sum->bSigns|=O.bSigns;Sum->Attention+=O.Attention;}
   if(Seen&&(Seen->IsEmpty()||Seen->Last()!=G.Phase()))Seen->Add(G.Phase());
  }
  return Crossings;
 };
 {
  bool bNone=true;
  for(int32 N=1;N<=30;++N)for(const double H:{20.,22.,23.9,24.5,25.9,26.,28.})
  {
   FS47CattleGuard G;FOut Sum;const int32 C=Drive(G,N,H,22,true,&Sum,nullptr);
   const bool bWant=N>=3&&N<=7&&H>=24&&H<26;
   bNone&=(C==1)==bWant&&C<=1&&Sum.Attention==0&&(Sum.bCoyotes==bWant)&&(Sum.bDip==bWant);
  }
  Check(bNone,TEXT("the crossing, the coyotes and the lamps' sag come once, and only on nights 3 to 7 between midnight and two"));
 }
 // The phases in order, on the farm's template: signs, the forewarning, the crossing; then after, and done once it was seen.
 {
  FS47CattleGuard G;FOut Sum;TArray<EPhase> Seen;
  Drive(G,4,24.4,22,true,&Sum,&Seen);
  const bool bOrder=Seen.Num()>=3&&Seen[0]==EPhase::Signs&&Seen.Contains(EPhase::Omen)&&Seen.Last()==EPhase::Crossing&&Seen.Find(EPhase::Omen)<Seen.Find(EPhase::Crossing);
  const double At=Sum.Beat;
  Check(bOrder&&At>=CrossMinM&&At<=CrossMaxM,FString::Printf(TEXT("signs, then the beat and the sag, then the crossing %.0f m ahead (60 to 120)"),At));
  G.Crossed(true,4,24.5);
  FIn In;In.Night=4;In.Hour=24.6;In.bLive=true;In.bIdleNear=true;
  int32 Att=0;bool bSwell=false;double Beat=0;
  for(int32 I=0;I<500;++I){const FOut O=G.Step(.05,In,.9f);Att+=O.Attention;bSwell|=O.bSwell;Beat=FMath::Max(Beat,O.Beat);}
  Check(G.Phase()==EPhase::After&&bSwell&&Beat>=1&&Att==0&&G.Idled(),TEXT("after it, the engine left running near the place swells the beat; on night 4 their attention does not rise"));
  In.Hour=26.2;G.Step(.05,In,.5f);
  Check(G.Phase()==EPhase::Done&&G.Done()==4,TEXT("an hour and a half on it is over for the night, and seen it is done"));
  In.Night=5;In.Hour=24.5;FS47CattleGuard H2=G;int32 C=Drive(H2,5,24.5,22,true,nullptr,nullptr);
  Check(C==0&&H2.Phase()==EPhase::Done,TEXT("seen once, it never crosses again in the game"));
  FS47CattleGuard L;L.Load(S47J::Read(S47J::Write(G.Save())));
  Check(L.Done()==4&&L.Idled()&&L.CrossNight()==4&&FMath::IsNearlyEqual(L.CrossHour(),24.5)&&Drive(L,4,25.,22,true,nullptr,nullptr)==0,TEXT("it keeps across a Continue, and is not asked again the night it came"));
 }
 // Unseen, it may come another night; refused, it may be asked again before the truck is at the place; never while the ground is held.
 {
  FS47CattleGuard G;Drive(G,3,24.5,22,true,nullptr,nullptr);G.Crossed(false,3,24.5);
  const int32 Again=Drive(G,6,24.5,22,true,nullptr,nullptr);
  FS47CattleGuard B;const int32 Held=Drive(B,5,24.5,22,false,nullptr,nullptr);
  FS47CattleGuard R;FIn In;In.Night=5;In.Hour=24.5;In.bLive=true;In.bDriving=true;In.Speed=20;In.AheadM=StartAtM(In.Speed);
  const bool bFirst=R.Step(.05,In,.5f).bCross;R.CrossRefused();In.AheadM-=2.;const bool bSecond=R.Step(.05,In,.5f).bCross;
  Check(Again==1&&Held==0&&bFirst&&bSecond&&G.Done()==0,TEXT("unseen it may come again another night; refused it is asked again; never while something else holds the ground"));
 }
 // From night 5 sitting there with the engine running raises their attention, 3 to 6, once; never before (no danger in nights 1 to 4).
 {
  bool bRange=true,bBefore=true;
  for(int32 N=1;N<=30;++N)for(float R=0;R<1;R+=.05f){const int32 A=AttentionFor(N,R);if(N<5)bBefore&=A==0;else bRange&=A>=3&&A<=6;}
  FS47CattleGuard G;G.Crossed(true,6,24.2);FIn In;In.Night=6;In.Hour=24.3;In.bLive=true;In.bIdleNear=true;int32 Att=0;
  for(int32 I=0;I<2000;++I)Att+=G.Step(.05,In,.99f).Attention;
  Check(bRange&&bBefore&&Att==6,TEXT("their attention rises 3 to 6 for the idling truck, once, and only from night 5"));
 }
 // The truck holds its distance through the first half. After the stop, the cutoff can end the crossing early.
 {
  bool bLit=true,bFar=true;
  for(double Speed=8.;Speed<=42.;Speed+=1.)
  {
   const auto Plan=Crossing(Speed);
   const double Run=S47RoadGlimpse::RunOutSeconds(Plan);
   const double InReach=Run+(PaceM-NearM)/Speed;
   bLit&=FMath::Min(S47RoadGlimpse::CrossSeconds(Plan),InReach)>=LitAtLeast;
   const double Start=StartAtM(Speed);
   bFar&=Start>=CrossMinM&&Start<=CrossMaxM&&Start>PaceM;
  }
  Check(bLit&&bFar&&NearM<PaceM,TEXT("the crossing stays ahead of the truck and lasts at least 1.5 s at speeds from 8 to 42 m/s"));
 }
 // The recorder in the cab while the beat plays puts it on tape, once; the caller is heard once a game, in the evening, from night 3.
 {
  FS47CattleGuard G;int32 Tapes=0;
  for(double A=600;A>130;A-=1.1){FIn In;In.Night=3;In.Hour=24.5;In.bLive=true;In.bDriving=true;In.Speed=22;In.AheadM=A;In.bRecording=true;Tapes+=G.Step(.05,In,.5f).bTape;}
  const bool bCall=G.CallerDue(3,21.)&&!G.CallerDue(2,21.)&&!G.CallerDue(3,24.5)&&!G.CallerDue(8,21.);
  G.CallerHeard(3);
  Check(Tapes==1&&G.Taped()&&bCall&&!G.CallerDue(4,21.),TEXT("the beat is on the tape once; 1420's caller in the evenings from night 3, once"));
 }
 // The coyotes run across from one shoulder to the other and are gone.
 {
  bool bOn=false;const double X0=CoyoteX(1,0,&bOn);const bool bStart=bOn;const double X1=CoyoteX(1,3,&bOn);
  Check(FMath::IsNearlyEqual(X0,12.)&&bStart&&FMath::IsNearlyEqual(X1,-12.)&&!bOn,TEXT("the coyotes cross from its side to the other and are off the road"));
 }
 // The words: what was seen and heard, the clock, the place; never what it is.
 {
  const FString All=CallerLine(Places[0])+SignsRecord(Places[1],TEXT("23:40"))+CoyotesRecord(TEXT("00:12"))+BeatRecord(TEXT("00:14"),true)+IdleRecord(Places[2],TEXT("00:31"))+StrandRecord(TEXT("00:40"),false)+TapeRecord(TEXT("00:20"));
  Check(Plain(All)&&SignsRecord(Places[1],TEXT("23:40")).Contains(TEXT("turnoff"))&&CallerLine(Places[0]).Contains(TEXT("cattle guard"))&&StrandRecord(TEXT("09:10"),true).Contains(TEXT("09:10"))&&!StrandRecord(TEXT("09:10"),true).Contains(TEXT("lamp")),
   TEXT("the records say when, where and what was there to see, and name nothing"));
 }
 // Off with the switch, or outside a live game: nothing at all.
 {
  FS47CattleGuard G;FIn In;In.Night=4;In.Hour=24.5;In.bLive=false;In.bDriving=true;In.Speed=22;In.AheadM=100;
  const FOut O=G.Step(.05,In,.5f);
  Check(!O.bCross&&!O.bSigns&&O.Beat==0&&G.Phase()==EPhase::Off,TEXT("nothing outside a live game (and with s47.scen.CattleGuard 0)"));
 }
 // SNEAK-REST-20261204 (s47.scen.SneakRest): out by the idling truck, crouched with the lamp off at a creep (FIn::SeenK), the beat swells
 // later; a share of 1 (the cab, standing, lit, or the rule off) as before to the bit.
 {
  const double Low=S47Sneak::ScenSeen(1,false,.95,true),Off=S47Sneak::ScenSeen(1,false,.95,false);
  const auto SwellIn=[&](double SeenK,double* OutLate)->double
  {
   FS47CattleGuard G;G.Crossed(true,4,24.2);FIn In;In.Night=4;In.Hour=24.3;In.bLive=true;In.bIdleNear=true;In.SeenK=SeenK;double T=0;
   for(int32 I=0;I<1200;++I){const FOut O=G.Step(.05,In,.5f);T+=.05;if(O.bSwell){if(OutLate)*OutLate=O.LateS;return T;}}
   return -1;
  };
  double LateUp=-1,LateLow=-1;
  const double Up=SwellIn(1.,&LateUp),Down=SwellIn(Low,&LateLow);
  Check(SwellAfter(1.)==IdleSeconds&&SwellAfter(Off)==IdleSeconds&&Up>0&&FMath::Abs(Up-IdleSeconds)<.11&&LateUp==0
   &&Down>Up+8.&&FMath::Abs(Down-SwellAfter(Low))<.2&&LateLow>IdleSeconds,
   FString::Printf(TEXT("SNEAK-REST: scen B seen late (low, dark): the beat swells after %.1f s standing, %.1f s crouched with the lamp off (s47.scen.SneakRest 0: as standing)"),Up,Down));
 }
 return OK;
}
