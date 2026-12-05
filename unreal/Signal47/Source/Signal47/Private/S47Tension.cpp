#include "S47Tension.h"
#include "HAL/IConsoleManager.h"
#include "S47Happenings.h"

// TENSION-20261127: see the header. Pure; the hooks are FS47Rhythm (Observe, Began, PanelText: the meter), FS47Happenings (Noticed,
// OtherNoticed: what was felt; MayStart: a reserved act), FS47FreeformSession::StepCrosstalk (the promises) and FS47Predecessor
// (StepAfterAssess, StepEarlyRouting: the credits and ROUTING 7's point 4).
static TAutoConsoleVariable<int32> CVarTensionMeter(TEXT("s47.tension.Meter"),1,TEXT("TENSION-20261127 slice 1 (Tom 27 Nov, TOM-1127-03): 1 the tension meter counts what the player noticed tonight against the night's row (target, budget, peak, rest) and logs 'S47: tension night N: ...' at the night's end, and a line in F10's director panel. Measures only: nothing is held back or changed. 0 = as before (no meter, no line)."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarTensionCredits(TEXT("s47.tension.Credits"),1,TEXT("TENSION-20261127 slice 1b (STORY_ANALYSE T1, T5): 1 the end credits only after the assessment night (from day 31, after the crew has left), and ROUTING 7's point 4 (April 1 to 13) out of the early telex of day 15, as its own telex the morning after the letter was read. 0 = as before."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarTensionPromises(TEXT("s47.tension.Promises"),1,TEXT("TENSION-20261127 slice 2: 1 a caught CROSSTALK is circled only when its act can be kept (a scenario at its real place, a night happening out on the land or road, a lure); a circled act waits for the player (not started elsewhere while its window is open and the player has not come) and is started where the player arrives inside the circle, under every rule as ever. 0 = as before."),ECVF_Default);

static TAutoConsoleVariable<int32> CVarWakeForBeat(TEXT("s47.tension.WakeForBeat"),1,TEXT("WAKE-FOR-BEAT-20261127 (Tom's playtest 27 Nov: slept through night 1's array turn): 1 a rest at the station stops a little before a beat the player must feel (night 1's array turn at 00:41, a night's array burst), the drives heard running outside and a toast, the beat played live; at most two such wakes a night, never for a background thing; night 1's array log is not lost to a second sleep after such a wake. 0 = rests as before."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarNightSpine(TEXT("s47.story.NightSpine"),1,
 TEXT("TOM-1127-22: 1 use the first week's story schedule and protect station rest before scheduled leads. 0 keeps the original schedule and waiting rules."),ECVF_Default);
bool S47Tension::NightSpineOn(){return CVarNightSpine.GetValueOnAnyThread()!=0;}
bool S47Tension::WakeForBeatOn(){return CVarWakeForBeat.GetValueOnAnyThread()!=0;}
bool S47Tension::MustFeel(const FString& Id){return Id==TEXT("array_turn")||Id==TEXT("array_burst");}
double S47Tension::BeatWakeAt(double Beat,double Now,double Target,int32 WokenTonight)
{
 if(!(Beat>=0)||!FMath::IsFinite(Beat)||WokenTonight>=BeatWakesPerNight||Beat<=Now||Beat>=Target)return -1.;
 const double At=FMath::Max(Beat-BeatWakeLeadS,Now+BeatWakeMinS);
 return At<Target&&At<=Beat?At:-1.;
}
const TCHAR* S47Tension::BeatWakeToast(){return TEXT("You wake. Outside, the drives are running.");}
static TAutoConsoleVariable<int32> CVarSubstitute(TEXT("s47.tension.Substitute"),1,TEXT("SUBSTITUTE-20261127 (PLAY-1127-A): 1 a draw that cannot happen where the player is gives its place only to a stand-in the rhythm would let start now (or after a moment's rest or spacing); with none it keeps its place and waits; every draw that never started is logged with why at the night's end, and 'the rhythm says not now' names the rhythm's reason. 0 = as before."),ECVF_Default);
bool S47Tension::SubstituteOn(){return CVarSubstitute.GetValueOnAnyThread()!=0;}
bool S47Tension::SubstituteFits(const FString& Why)
{
 return Why.IsEmpty()||Why==TEXT("None")||Why==TEXT("rest")||Why==TEXT("spacing")||Why.StartsWith(TEXT("slot_taken"));
}
bool S47Tension::MeterOn(){return CVarTensionMeter.GetValueOnAnyThread()!=0;}
bool S47Tension::CreditsOn(){return CVarTensionCredits.GetValueOnAnyThread()!=0;}
bool S47Tension::PromisesOn(){return CVarTensionPromises.GetValueOnAnyThread()!=0;}

namespace S47TensionLocal
{
 using S47Tension::EFelt;
 // FORSLAG 3.2: target, budget, the highest level; the peak window in night hours.
 struct FSpec{double Target,Budget;EFelt Max;};
 constexpr FSpec Nights[30]={
  {15,8,EFelt::Observation},{20,9,EFelt::Presence},{18,8,EFelt::Glimpse},{22,10,EFelt::Glimpse},{35,14,EFelt::Danger},{25,11,EFelt::Presence},{28,12,EFelt::Danger},
  {32,13,EFelt::Danger},{34,13,EFelt::Danger},{36,14,EFelt::Danger},{32,13,EFelt::Presence},{45,16,EFelt::Danger},{30,12,EFelt::Presence},{38,14,EFelt::Danger},
  {50,18,EFelt::Danger},{42,16,EFelt::Danger},{44,16,EFelt::Danger},{55,19,EFelt::Danger},{40,15,EFelt::Presence},{48,17,EFelt::Danger},{46,17,EFelt::Danger},
  {58,20,EFelt::Danger},{60,21,EFelt::Danger},{62,21,EFelt::Danger},{55,19,EFelt::Danger},{70,23,EFelt::Danger},{55,19,EFelt::Danger},{65,22,EFelt::Danger},
  {72,24,EFelt::Danger},{90,30,EFelt::Danger}};
 FString Hm(double Clock)
 {
  if(Clock<0)return TEXT("--:--");
  const int32 Min=FMath::FloorToInt(FMath::Fmod(Clock,86400.)/60.);
  return FString::Printf(TEXT("%02d:%02d"),(Min/60)%24,Min%60);
 }
 double NightHourOf(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H<8?H+24:H;}
}

const TCHAR* S47Tension::FeltName(EFelt F)
{
 switch(F)
 {
 case EFelt::Hint:return TEXT("hint");
 case EFelt::Observation:return TEXT("observation");
 case EFelt::Glimpse:return TEXT("glimpse");
 case EFelt::Presence:return TEXT("presence");
 case EFelt::Danger:return TEXT("danger");
 default:return TEXT("planned");
 }
}
const TCHAR* S47Tension::PhaseName(EPhase P)
{
 switch(P)
 {
 case EPhase::Build:return TEXT("build");
 case EPhase::Peak:return TEXT("peak");
 case EPhase::Rest:return TEXT("rest");
 default:return TEXT("backstage");
 }
}
const TCHAR* S47Tension::HoldName(EHold H)
{
 switch(H)
 {
 case EHold::Rest:return TEXT("rest");
 case EHold::Backstage:return TEXT("backstage");
 case EHold::Over:return TEXT("tension_over");
 case EHold::Level:return TEXT("over_level");
 default:return TEXT("none");
 }
}
double S47Tension::Points(EFelt F)
{
 static constexpr double P[]={1,2,3,5,10,12};
 return P[FMath::Clamp(int32(F),0,5)];
}
double S47Tension::Cost(EFelt F)
{
 static constexpr double C[]={1,2,3,4,8,10};
 return C[FMath::Clamp(int32(F),0,5)];
}
double S47Tension::Scale(double Dist,const FString& How)
{
 if(Dist>=1e5||How.Contains(TEXT("radio")))return .5;
 double K=1;
 if(Dist<40)K*=1.5; // (under 0: where the player is)
 if(How.Contains(TEXT("sight")))K*=1.2;
 return K;
}
S47Tension::EFelt S47Tension::FeltOf(int32 RhythmLevel,bool bGlimpseTier,bool bPlanned)
{
 if(bPlanned)return EFelt::Planned;
 switch(RhythmLevel)
 {
 case 0:return EFelt::Hint;
 case 1:return EFelt::Observation;
 case 2:return bGlimpseTier?EFelt::Glimpse:EFelt::Presence;
 default:return EFelt::Danger;
 }
}
bool S47Tension::PlannedId(const FString& Id)
{
 return Id==TEXT("big_night")||Id==TEXT("week_case")||Id==TEXT("siege");
}
S47Tension::EFelt S47Tension::OtherFelt(const FString& Kind,bool& bKnown)
{
 bKnown=true;
 // FS47Happenings::OtherNoticed's kinds (M1-MEASURE-20261113): a visit seen, a taking and the exposed peak are a danger met.
 if(Kind==TEXT("visit")||Kind==TEXT("taken")||Kind==TEXT("exposed_peak"))return EFelt::Danger;
 if(Kind==TEXT("haulroad")||Kind==TEXT("highway ufo"))return EFelt::Presence;
 if(Kind==TEXT("idle lure"))return EFelt::Glimpse;
 if(Kind==TEXT("moved")||Kind==TEXT("visitors"))return EFelt::Observation;
 if(Kind==TEXT("small sound")||Kind==TEXT("animal warning")||Kind==TEXT("haulroad_cb"))return EFelt::Hint;
 bKnown=false;
 return EFelt::Observation;
}
S47Tension::FRow S47Tension::Row(int32 Night)
{
 using namespace S47TensionLocal;
 FRow Out;
 const int32 N=FMath::Max(1,Night);
 const int32 At=N<=30?N:22+((N-31)%8); // from night 31: the fourth week's rows again
 Out.Night=N;
 const FSpec& S=Nights[At-1];
 Out.Target=S.Target;Out.Budget=S.Budget;Out.MaxLevel=S.Max;
 Out.RestMin=At<=7?45.:At<=14?35.:At<=21?30.:25.;
 // The peak's window: night 1 its first hour's line (22:00 to 01:00); the week's cases after two; night 30 from 01:30; else 00:30 to 03:30.
 if(At==1){Out.PeakFrom=22;Out.PeakTo=25;}
 else if(At==5||At==12||At==18||At==26){Out.PeakFrom=26;Out.PeakTo=28;}
 else if(At==30){Out.PeakFrom=25.5;Out.PeakTo=28;}
 else{Out.PeakFrom=24.5;Out.PeakTo=27.5;}
 return Out;
}

void S47Tension::FMeter::Begin(int32 InNight,double Clock)
{
 *this=FMeter();
 Night=InNight;R=Row(InNight);LastClock=Clock;
 if(FMath::IsFinite(Clock)&&Clock>=0)CurveFrom=FMath::CeilToDouble(Clock/900.)*900.; // TONIGHT-20261201
}
void S47Tension::FMeter::Phases(double Clock)
{
 const double T=FMath::Max(1.,R.Target);
 if(Value>=T*BackstageK){if(HighSince<0)HighSince=Clock;}else HighSince=-1;
 const auto ToPeak=[&]
 {
  Phase=EPhase::Peak;++Peaks;
  if(FirstPeakClock<0)FirstPeakClock=Clock;
  const double H=S47TensionLocal::NightHourOf(Clock);
  bPeakInWindow|=H>=R.PeakFrom&&H<=R.PeakTo;
 };
 const auto ToRest=[&]{Phase=EPhase::Rest;++Rests;RestUntil=Clock+R.RestMin*60.;};
 switch(Phase)
 {
 case EPhase::Build:
  if(Value>=T)ToPeak();
  break;
 case EPhase::Peak:
  if(HighSince>=0&&Clock-HighSince>=BackstageS)Phase=EPhase::Backstage;
  else if(Value<T*PeakEndK)ToRest();
  break;
 case EPhase::Rest:
  // a second top inside the rest: backstage (two peaks without rest between)
  if(Value>=T){Phase=EPhase::Backstage;++Peaks;}
  else if(Clock>=RestUntil)Phase=EPhase::Build;
  break;
 case EPhase::Backstage:
  if(Value<T*PeakEndK)ToRest();
  break;
 }
}
void S47Tension::FMeter::Step(double Clock)
{
 if(!FMath::IsFinite(Clock))return;
 if(LastClock<0||Clock<LastClock){LastClock=Clock;return;} // (a load back in time: start the fall from here)
 Value=FMath::Max(0.,Value-(Clock-LastClock)*DecayPerS);
 LastClock=Clock;
 // TONIGHT-20261201: a sample at each quarter hour passed (the fall as it stands now; a long jump fills its quarters with the same value)
 while(CurveFrom>=0&&Curve.Num()<CurveMost&&Clock>=CurveFrom+Curve.Num()*900.)Curve.Add(float(Value));
 Phases(Clock);
}
void S47Tension::FMeter::Add(double Pts,double Clock)
{
 Step(Clock);
 if(!(Pts>0)||!FMath::IsFinite(Pts))return;
 Value+=Pts;Felt+=Pts;++Notices;
 if(Value>Top){Top=Value;TopClock=Clock;}
 Phases(Clock);
}
S47Tension::EHold S47Tension::FMeter::Began(EFelt F,double Clock)
{
 Step(Clock);
 ++Starts;
 EHold Why=EHold::None;
 if(F!=EFelt::Planned)
 {
  if(F>=EFelt::Presence&&Phase==EPhase::Rest)Why=EHold::Rest;
  else if(F>=EFelt::Glimpse&&Phase==EPhase::Backstage)Why=EHold::Backstage;
  else if(F>R.MaxLevel)Why=EHold::Level;
  else if(Spent+Cost(F)>R.Budget)Why=EHold::Over;
 }
 // (review 27 Nov: what slice 3 would hold back spends nothing of the budget)
 if(Why!=EHold::None)++WouldHold;
 else Spent+=Cost(F);
 // A planned scene is a peak of its own as it begins.
 if(F==EFelt::Planned&&Phase!=EPhase::Peak&&Phase!=EPhase::Backstage)
 {
  Phase=EPhase::Peak;++Peaks;
  if(FirstPeakClock<0)FirstPeakClock=Clock;
  const double H=S47TensionLocal::NightHourOf(Clock);
  bPeakInWindow|=H>=R.PeakFrom&&H<=R.PeakTo;
 }
 return Why;
}
FString S47Tension::FMeter::Line() const
{
 using namespace S47TensionLocal;
 return FString::Printf(TEXT("tension night %d: target %.0f felt %.0f peak %s rests %d would-hold %d, top %.1f at %s, peaks %d%s, noticed %d, started %d, spent %.0f of %.0f, max level %s, phase %s"),
  Night,R.Target,Felt,*Hm(FirstPeakClock),Rests,WouldHold,Top,*Hm(TopClock),Peaks,Peaks>0?(bPeakInWindow?TEXT(" (in its window)"):TEXT(" (outside its window)")):TEXT(""),Notices,Starts,Spent,R.Budget,FeltName(R.MaxLevel),PhaseName(Phase));
}
FString S47Tension::FMeter::Panel() const
{
 return FString::Printf(TEXT("SPENNING  natt %d: %.0f av %.0f (topp %.0f), fase %s, budsjett brukt %.0f av %.0f, hviler %d, ville holdt %d (skygge, ingenting holdes)"),
  Night,Value,R.Target,Top,PhaseName(Phase),Spent,R.Budget,Rests,WouldHold);
}

bool S47Tension::Keepable(bool bOn,bool bLure,bool bRealPlace,bool bLandHappening)
{
 return !bOn||bLure||bRealPlace||bLandHappening;
}
S47Tension::EPromise S47Tension::PromiseStep(bool bOn,bool bCircled,bool bCame,bool bArrived,double Clock,double Until)
{
 if(!bOn||!bCircled)return EPromise::None;
 if(bCame)return EPromise::Kept;
 if(Clock>Until)return EPromise::Gone;
 return bArrived?EPromise::Play:EPromise::Hold;
}
double S47Tension::PromiseUntil(double ActClock,double FollowAfter,double Dawn)
{
 return FMath::Min(ActClock+FollowAfter,Dawn);
}
bool S47Tension::HoldReleased(double H,double OwnEndH)
{
 return OwnEndH>=0&&H>=OwnEndH-ReleaseBeforeH;
}
bool S47Tension::Held(bool bOn,bool bCircled,bool bCaught,bool bPlayed,bool bArrived,double Clock,double Until,bool bReleased)
{
 return bCaught&&!bReleased&&PromiseStep(bOn,bCircled,bPlayed,bArrived,Clock,Until)==EPromise::Hold;
}
const TCHAR* S47Tension::PlayRefusal(bool bOnAlready,bool bCameToday,bool bDanger,bool bDrawn,bool bOtherDanger,bool bMay)
{
 if(bOnAlready)return nullptr;
 if(bCameToday)return TEXT("it came already today");
 if(bDanger&&!bDrawn)return TEXT("a danger tonight did not draw");
 if(bOtherDanger)return TEXT("another danger holds the ground");
 if(!bMay)return TEXT("the rhythm says not now");
 return nullptr;
}
bool S47Tension::CreditsAfterNight(bool bOn,int32 Today,int32 AssessDay,int32 LastNight)
{
 return !bOn||Today>FMath::Max(AssessDay,LastNight);
}
bool S47Tension::Part4Due(bool bSplit,bool bSent,bool bOutcomeLive,bool bRead,int32 ReadOn,int32 Today,double Hour)
{
 return bSplit&&!bSent&&bOutcomeLive&&bRead&&ReadOn>0&&Today>ReadOn&&Hour>=8;
}

// ---- TRIGGERS-20261201 (slice 5) ----
static TAutoConsoleVariable<int32> CVarTensionTriggers(TEXT("s47.tension.Triggers"),1,TEXT("TRIGGERS-20261201 slice 5 (TOM-1127-03, FORSLAG 2.2): 1 scripted events and event beats can wait for the player: lamp_on, lamp_off, looked_away, engine_off, still_for, door_shut_behind (only WHEN inside what their own rules allow); and a night happening turned away for where the player is waits at its place as an offer until 05:00 instead of lapsing. 0 = as before (the six never hold, draws keep their own windows)."),ECVF_Default);
bool S47Tension::TriggersOn(){return CVarTensionTriggers.GetValueOnAnyThread()!=0;}
const TArray<FString>& S47Tension::TriggerConds()
{
 static const TArray<FString> L={TEXT("lamp_on"),TEXT("lamp_off"),TEXT("looked_away"),TEXT("engine_off"),TEXT("still_for"),TEXT("door_shut_behind")};
 return L;
}
bool S47Tension::TriggerCond(const FString& If){return TriggerConds().Contains(If);}
void S47Tension::FLookAway::Step(bool bLooking,double Dt)
{
 const double D=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
 if(bLooking)
 {
  // in view again: what was seen is seen once more, the time away starts again from the next look away
  Seen+=D;Away=0;
  bSeen|=Seen>=LookSeenS;
 }
 else
 {
  Seen=0;
  if(bSeen)Away+=D;
 }
}
bool S47Tension::FLookAway::Holds(double AwayS) const
{
 return bSeen&&Away>=FMath::Max(LookAwayS,FMath::IsFinite(AwayS)?AwayS:0.);
}
void S47Tension::FStill::Step(const FVector2D& At,double Dt)
{
 if(!bSet||FVector2D::Distance(At,Anchor)>StillSlackM){Anchor=At;For=0;bSet=true;return;}
 For+=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
}
double S47Tension::OfferUntil(bool bOn,bool bPlaceRefused,double OwnEnd,double DangerUntil)
{
 return bOn&&bPlaceRefused?FMath::Max(OwnEnd,DangerUntil):OwnEnd;
}

// ---- FINALE-20261201 (slice 7) ----
static TAutoConsoleVariable<int32> CVarTensionFinale(TEXT("s47.tension.Finale"),1,TEXT("FINALE-20261201 slice 7 (FORSLAG 3.4): 1 on night 30 the crew's leaving over the array waits for the player out at SARO (yard or roof) until 04:00 at the latest; as it starts the power goes and the array turns by itself toward their bearing; Dale is off the walkie from 23:00 to dawn. 0 = as before (the leaving show from 01:30 wherever it can be seen)."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarTensionFinale47(TEXT("s47.tension.Finale47"),0,TEXT("FINALE-20261201 (FORSLAG 3.4 and 6, question 5; TOM-1127-01): 1 with s47.tension.Finale the gathered line hangs 47 seconds over the array before it goes. 0 (Tom decides) = the show's own short hang."),ECVF_Default);
bool S47Tension::FinaleOn(){return CVarTensionFinale.GetValueOnAnyThread()!=0;}
bool S47Tension::Finale47On(){return CVarTensionFinale47.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarTensionLeaveYours(TEXT("s47.tension.LeaveYours"),1,TEXT("N-79: 1 on night 30 the array and the leaving lights turn toward the place the player was followed most (the bearing from SARO, 047/147/247/347 written 048 and so on), once at least three follows are on record; frozen at the first leaving, so Continue keeps it. 0 = always 305, as before."),ECVF_Default);
bool S47Tension::LeaveYoursOn(){return CVarTensionLeaveYours.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarTensionFinaleReads(TEXT("s47.tension.FinaleReads"),1,TEXT("N-10 (night 4-5 Dec RANKING): 1 night 30's finale shows what the player saw: by the time the finale show starts on night 30 as many dishes already face SARO's control room window as the player noticed ArrayFaces beats (0 to 3), put there without being seen to move; the telex of nights 29 and 30 gets a row for the last thing the player saw. Does not touch s47.tension.Finale47. 0 = as before."),ECVF_Default);
bool S47Tension::FinaleReadsOn(){return CVarTensionFinaleReads.GetValueOnAnyThread()!=0;}
int32 S47Tension::FinaleReadsCount(bool bOn,int32 Night,int32 Noticed){return bOn&&Night==30?FMath::Clamp(Noticed,0,FinaleReadsMax):-1;}
bool S47Tension::FinaleMayStart(bool bOn,double H,bool bAtSaroOut)
{
 return !bOn||bAtSaroOut||H>=FinaleLatestH;
}
bool S47Tension::FinaleSilent(bool bOn,bool bShowOn,int32 Night,bool bOver,double H)
{
 return bOn&&bShowOn&&Night==30&&!bOver&&H>=FinaleSilentFromH&&H<30.;
}
double S47Tension::FinalePowerBack(double Clock)
{
 const int32 Night=FMath::Max(1,int32(FMath::FloorToDouble((Clock-8*3600.)/86400.))+1); // (FS47FreeformSession::NightOf)
 const double Dawn=Night*86400.+6*3600.;
 return FMath::Max(Clock+60.,FMath::Min(Clock+FinalePowerMin*60.,Dawn));
}
double S47Tension::FinaleHold(bool bOn,bool b47)
{
 return bOn&&b47?FinaleHoldS:0.;
}

// ---- TONIGHT-20261201 (slice 8) ----
namespace S47TensionLocal
{
 const TCHAR* PhaseNo(S47Tension::EPhase P)
 {
  switch(P)
  {
  case S47Tension::EPhase::Build:return TEXT("oppbygging");
  case S47Tension::EPhase::Peak:return TEXT("topp");
  case S47Tension::EPhase::Rest:return TEXT("hvile");
  default:return TEXT("bakscene");
  }
 }
 const TCHAR* FeltNo(S47Tension::EFelt F)
 {
  switch(F)
  {
  case S47Tension::EFelt::Hint:return TEXT("hint");
  case S47Tension::EFelt::Observation:return TEXT("observasjon");
  case S47Tension::EFelt::Glimpse:return TEXT("glimt");
  case S47Tension::EFelt::Presence:return TEXT("nærvær");
  case S47Tension::EFelt::Danger:return TEXT("fare");
  default:return TEXT("planlagt");
  }
 }
 FString HourHm(double NightH){return Hm(FMath::Fmod(FMath::Max(0.,NightH),24.)*3600.);}
}
FString S47Tension::CurveDigits(const TArray<float>& Values,double Target)
{
 FString Out;
 for(const float V:Values)
 {
  const int32 D=Target>0&&FMath::IsFinite(V)?FMath::Clamp(FMath::FloorToInt(double(V)/Target*9.),0,9):0;
  Out.AppendChar(TCHAR('0'+D));
 }
 return Out;
}
double S47Tension::JumpClock(int32 Night,double Clock)
{
 if(Night<1)return -1.;
 const double At=(Night-1)*86400.+20*3600.;
 return At>Clock?At:-1.;
}
FString S47Tension::TonightText(const FMeter& Mt,const TArray<FString>& Holds)
{
 using namespace S47TensionLocal;
 FString T=FString::Printf(TEXT("I KVELD   natt %d: %.0f av %.0f, fase %s, budsjett %.0f av %.0f igjen"),Mt.Night,Mt.Value,Mt.R.Target,PhaseNo(Mt.Phase),FMath::Max(0.,Mt.R.Budget-Mt.Spent),Mt.R.Budget);
 T+=FString::Printf(TEXT("\nRAD       toppvindu %s-%s, høyest %s, hvile %.0f min etter en topp"),*HourHm(Mt.R.PeakFrom),*HourHm(Mt.R.PeakTo),FeltNo(Mt.R.MaxLevel),Mt.R.RestMin);
 T+=FString::Printf(TEXT("\nTOPPER    %d%s, første %s, høyest %.0f kl. %s, hviler %d, merket %d, startet %d, ville holdt %d"),Mt.Peaks,Mt.Peaks>0?(Mt.bPeakInWindow?TEXT(" (i vinduet)"):TEXT(" (utenfor vinduet)")):TEXT(""),
  *Hm(Mt.FirstPeakClock),Mt.Top,*Hm(Mt.TopClock),Mt.Rests,Mt.Notices,Mt.Starts,Mt.WouldHold);
 if(Mt.Curve.Num())T+=FString::Printf(TEXT("\nKURVE     fra %s, hvert kvarter (9 = målet): %s"),*Hm(Mt.CurveFrom),*CurveDigits(Mt.Curve,Mt.R.Target));
 if(Holds.IsEmpty())T+=TEXT("\nHOLDT     ingenting (skygge: skive 3 venter på Tom)");
 else
 {
  T+=TEXT("\nHOLDT     (skygge, ingenting holdes)");
  for(const FString& H:Holds)T+=TEXT("\n  ")+H;
 }
 return T;
}

bool S47Tension::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s tension: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 // the points, the scale
 Check(Points(EFelt::Hint)==1&&Points(EFelt::Observation)==2&&Points(EFelt::Glimpse)==3&&Points(EFelt::Presence)==5&&Points(EFelt::Danger)==10&&Points(EFelt::Planned)==12
  &&Cost(EFelt::Presence)==4&&Cost(EFelt::Danger)==8&&Cost(EFelt::Planned)==10,TEXT("hint 1, observation 2, glimpse 3, presence 5, danger 10, planned 12; costs 1 2 3 4 8 10"));
 Check(FMath::IsNearlyEqual(Scale(-1,TEXT("here")),1.5)&&FMath::IsNearlyEqual(Scale(20,TEXT("sight")),1.8)&&FMath::IsNearlyEqual(Scale(300,TEXT("sight")),1.2)
  &&FMath::IsNearlyEqual(Scale(300,TEXT("sound")),1.)&&FMath::IsNearlyEqual(Scale(1e6,TEXT("the radio")),.5)&&FMath::IsNearlyEqual(Scale(10,TEXT("the radio")),.5),
  TEXT("times 1.5 under 40 m, 1.2 seen, 0.5 far off or on the radio"));
 Check(FeltOf(0,false,false)==EFelt::Hint&&FeltOf(2,true,false)==EFelt::Glimpse&&FeltOf(2,false,false)==EFelt::Presence&&FeltOf(3,false,false)==EFelt::Danger&&FeltOf(0,false,true)==EFelt::Planned
  &&PlannedId(TEXT("big_night"))&&PlannedId(TEXT("week_case"))&&!PlannedId(TEXT("carcass")),TEXT("the rhythm's level and tier as felt; the big night and the week's case planned"));
 {
  bool bK=false;const EFelt V=OtherFelt(TEXT("visit"),bK);bool bU=true;const EFelt U=OtherFelt(TEXT("no_such_kind"),bU);
  Check(V==EFelt::Danger&&bK&&U==EFelt::Observation&&!bU,TEXT("another system's kind: a visit seen is a danger met; an unknown kind an observation"));
 }
 // the rows: every week above the one before, night 30 the highest, the rest shorter week by week, from 31 the fourth week again
 {
  double WeekMean[4]={0,0,0,0};
  for(int32 N=1;N<=28;++N)WeekMean[(N-1)/7]+=Row(N).Target/7.;
  bool bHigh=true;for(int32 N=1;N<30;++N)bHigh&=Row(N).Target<Row(30).Target;
  Check(WeekMean[0]<WeekMean[1]&&WeekMean[1]<WeekMean[2]&&WeekMean[2]<WeekMean[3]&&bHigh,TEXT("each week's targets above the week before; night 30 the highest"));
  Check(Row(1).Target==15&&Row(1).Budget==8&&Row(1).MaxLevel==EFelt::Observation&&Row(12).Target==45&&Row(26).Target==70&&Row(30).Budget==30,TEXT("the rows as FORSLAG 3.2 (nights 1, 12, 26, 30)"));
  Check(Row(3).RestMin==45&&Row(10).RestMin==35&&Row(16).RestMin==30&&Row(24).RestMin==25&&Row(31).Target==Row(22).Target&&Row(38).Target==Row(29).Target&&Row(39).Target==Row(22).Target&&Row(0).Night==1,
   TEXT("rest 45, 35, 30, 25 minutes by the week; from night 31 the fourth week's rows again"));
 }
 // the meter: only what is added, the fall, the phases
 {
  const double N12=11*86400.,At=N12+22*3600.;
  FMeter Mt;Mt.Begin(12,At);
  Mt.Step(At+3600.);
  Check(Mt.Value==0&&Mt.Felt==0&&Mt.Phase==EPhase::Build,TEXT("nothing noticed: nothing felt, however much started"));
  Mt.Add(10,At+3600.);Mt.Step(At+3600.+600.);
  Check(FMath::IsNearlyEqual(Mt.Value,9.)&&Mt.Felt==10,TEXT("one point falls in ten game minutes"));
  Mt.Step(At+3600.+6000.);
  Check(Mt.Value==0,TEXT("never under nothing"));
  // up to the target: a peak; under 60 %: the rest for the row's minutes, then build again
  const double P=N12+26.5*3600.;
  Mt.Add(46,P);
  Check(Mt.Phase==EPhase::Peak&&Mt.Peaks==1&&Mt.FirstPeakClock==P&&Mt.bPeakInWindow,TEXT("the target reached: a peak, in its window (02:30 on night 12, the church's case after two)"));
  Mt.Step(P+100*60.);
  Check(Mt.Phase==EPhase::Peak,TEXT("still over 60 % of the target: still the peak"));
  Mt.Step(P+200*60.);
  Check(Mt.Phase==EPhase::Rest&&Mt.Rests==1&&FMath::IsNearlyEqual(Mt.RestUntil,P+200*60.+35*60.),TEXT("under 60 % of the target: the rest, 35 minutes in week two"));
  Check(Mt.Began(EFelt::Presence,P+205*60.)==EHold::Rest&&Mt.WouldHold==1&&Mt.Began(EFelt::Hint,P+206*60.)==EHold::None,TEXT("a presence in the rest: would hold (rest); a hint goes"));
  Mt.Step(P+235*60.+1);
  Check(Mt.Phase==EPhase::Build,TEXT("after the rest: build again"));
  Check(Mt.Began(EFelt::Planned,P+240*60.)==EHold::None&&Mt.Phase==EPhase::Peak&&Mt.Peaks==2,TEXT("a planned scene is never held and is a peak of its own"));
  const FString L=Mt.Line();
  Check(L.StartsWith(TEXT("tension night 12: target 45 felt 56 peak 02:30 rests 1 would-hold 1")),*(TEXT("the night's line: ")+L));
 }
 {
  // a second top inside the rest, or 150 % for twenty minutes: backstage
  const double C=4*86400.+24*3600.;
  FMeter Mt;Mt.Begin(5,C);
  Mt.Add(40,C);Mt.Step(C+600.);Check(Mt.Phase==EPhase::Peak,TEXT("night 5: 40 of 35, a peak"));
  Mt.Step(C+200*60.);Check(Mt.Phase==EPhase::Rest,TEXT("night 5: down under 21, the rest"));
  Mt.Add(30,C+200*60.+100.);Check(Mt.Phase==EPhase::Backstage&&Mt.Began(EFelt::Glimpse,C+200*60.+110.)==EHold::Backstage,TEXT("a second top inside the rest: backstage, a glimpse would hold"));
  FMeter Hi;Hi.Begin(5,C);Hi.Add(80,C);Hi.Step(C+60.);Hi.Add(20,C+60.);Hi.Step(C+BackstageS+120.);
  Check(Hi.Phase==EPhase::Backstage,TEXT("over 150 % of the target for twenty minutes: backstage"));
  FMeter Lv;Lv.Begin(1,C);
  bool bFour=Lv.Began(EFelt::Presence,C)==EHold::Level&&Lv.Spent==0;
  for(int32 K=0;K<4;++K)bFour&=Lv.Began(EFelt::Observation,C)==EHold::None;
  Check(bFour&&Lv.Spent==8&&Lv.Began(EFelt::Observation,C)==EHold::Over&&Lv.Spent==8&&Lv.WouldHold==2,
   TEXT("night 1: a presence is over its level and spends nothing; four observations spend the budget of 8, the fifth would be over and spends nothing"));
  FMeter Back;Back.Begin(3,C+100.);Back.Step(C);Back.Add(5,C);
  Check(FMath::IsNearlyEqual(Back.Value,5.),TEXT("a clock that goes back (a load) starts the fall from there"));
 }
 // the promises
 {
  Check(Keepable(false,false,false,false)&&Keepable(true,true,false,false)&&Keepable(true,false,true,false)&&Keepable(true,false,false,true)&&!Keepable(true,false,false,false),
   TEXT("circled under the switch: a lure, a real place, a happening out on the land; nothing else (off: all, as before)"));
  const double U=PromiseUntil(10*3600.,7200.,11*3600.);
  Check(U==11*3600.&&PromiseUntil(10*3600.,7200.,20*3600.)==12*3600.,TEXT("the window: the act's time and two hours, never past dawn"));
  Check(PromiseStep(false,true,false,true,0,U)==EPromise::None&&PromiseStep(true,false,false,true,0,U)==EPromise::None&&PromiseStep(true,true,false,false,0,U)==EPromise::Hold
   &&PromiseStep(true,true,false,true,0,U)==EPromise::Play&&PromiseStep(true,true,true,true,0,U)==EPromise::Kept&&PromiseStep(true,true,false,false,U+1,U)==EPromise::Gone,
   TEXT("a circled act holds until the player comes, is played there, kept once it came, gone past its window"));
  // the hold (CrosstalkHolds, MayStart): lifted on arrival, once started for it, past its window, half an hour before the act's own end
  Check(Held(true,true,true,false,false,0,U,false)&&!Held(true,true,true,false,true,0,U,false)&&!Held(true,true,true,true,false,0,U,false)&&!Held(true,true,false,false,false,0,U,false)
   &&!Held(true,true,true,false,false,U+1,U,false)&&!Held(false,true,true,false,false,0,U,false)&&!Held(true,false,true,false,false,0,U,false)&&!Held(true,true,true,false,false,0,U,true),
   TEXT("held while circled, caught and not come; lifted on arrival, once started for it, followed, past its window, off, or released"));
  Check(!HoldReleased(26,27.5)&&!HoldReleased(26.9,27.5)&&HoldReleased(27,27.5)&&HoldReleased(28.5,29.)&&!HoldReleased(28.4,29.)&&!HoldReleased(29.9,-1),
   TEXT("the hold lets go half an hour before the act's own window ends (a draw's 1.5 h, a danger's 05:00); none known: the circle's window alone"));
  // the start at arrival (PlayPromised): never twice, a danger only drawn and with no other on the ground, the rhythm asked
  Check(PlayRefusal(false,false,false,false,false,true)==nullptr&&PlayRefusal(true,true,true,false,true,false)==nullptr&&PlayRefusal(false,true,false,false,false,true)!=nullptr
   &&PlayRefusal(false,false,true,false,false,true)!=nullptr&&PlayRefusal(false,false,true,true,false,true)==nullptr&&PlayRefusal(false,false,false,false,true,true)!=nullptr
   &&PlayRefusal(false,false,false,false,false,false)!=nullptr,TEXT("started at arrival once (on already: kept, nothing new; came today: no second); a danger only when drawn; never over another danger; the rhythm's no stands"));
 }
 // slice 1b as StepAfterAssess runs it, split: letter read day 30; day 30 nothing; day 31 08:00 point 4 queued; on the machine no credits;
 // torn off the credits (after the night); a late full telex after a split (OriginalsEarly 0) marks point 4 said, so it is not sent twice
 {
  const auto Credits=[](int32 Day,bool bQueued,bool bOnMachine){return bQueued&&(!bOnMachine||Day>=32)&&CreditsAfterNight(true,Day,30,30);};
  bool bFlow=!Part4Due(true,false,true,true,30,30,12)&&!Credits(30,false,false);
  bFlow&=Part4Due(true,false,true,true,30,31,8)&&!Credits(31,true,true)&&Credits(31,true,false)&&Credits(32,true,true);
  bFlow&=!Part4Due(true,true,true,true,30,31,9);
  Check(bFlow,TEXT("split: point 4 the morning after the letter, the credits only once it is off the machine (or two days on), after night 30; once"));
 }
 // the credits
 {
  Check(CreditsAfterNight(false,30,30,30)&&!CreditsAfterNight(true,30,30,30)&&CreditsAfterNight(true,31,30,30)&&!CreditsAfterNight(true,40,44,30)&&CreditsAfterNight(true,45,44,30),
   TEXT("the credits only after the assessment night (day 31 for day 30; a later assessment's night as well); off as before"));
  Check(Part4Due(true,false,true,true,30,31,8)&&!Part4Due(true,false,true,true,30,30,12)&&!Part4Due(true,false,true,true,30,31,7.5)&&!Part4Due(false,false,true,true,30,31,9)
   &&!Part4Due(true,true,true,true,30,31,9)&&!Part4Due(true,false,false,true,30,31,9)&&!Part4Due(true,false,true,false,30,31,9),
   TEXT("ROUTING 7's point 4: the morning after the letter was read, once, only when the early telex went without it"));
 }
 // WAKE-FOR-BEAT-20261127
 {
  const double Turn=24.6833*3600.,Lay=21.2167*3600.,Morning=32*3600.;
  Check(FMath::IsNearlyEqual(BeatWakeAt(Turn,Lay,Morning,0),Turn-BeatWakeLeadS)&&BeatWakeAt(Turn,Lay,Morning,1)>0&&BeatWakeAt(Turn,Lay,Morning,2)<0,
   TEXT("WAKE-FOR-BEAT: Tom's night 1 (lay down 21:13 to 08:00): woken 45 game seconds before the 00:41 turn; at most two such wakes a night"));
  Check(BeatWakeAt(-1,Lay,Morning,0)<0&&BeatWakeAt(Turn,Turn+10,Morning,0)<0&&BeatWakeAt(Turn,Lay,Turn-1,0)<0&&FMath::IsNearlyEqual(BeatWakeAt(Turn,Turn-40,Morning,0),Turn-10.)&&BeatWakeAt(Turn,Turn-20,Morning,0)<0,
   TEXT("WAKE-FOR-BEAT: no beat, one already past, one after the rest's end: no wake; a beat close after lying down: half a minute in, or none"));
  Check(MustFeel(TEXT("array_turn"))&&MustFeel(TEXT("array_burst"))&&!MustFeel(TEXT("night_hush"))&&!MustFeel(TEXT("dish_lights"))&&!MustFeel(FString())&&FString(BeatWakeToast()).Contains(TEXT("drives")),
   TEXT("WAKE-FOR-BEAT: only the array's own turn and burst wake a rest; never a background thing"));
 }
 {
  // night 1's array log after a wake for the turn: a second sleep past its window does not lose it (until the evening after)
  const TArray<FS47Happenings::FFirstBeat>& Beats=FS47Happenings::FirstBeatsFor(true);
  const int32 Log=Beats.IndexOfByPredicate([](const FS47Happenings::FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_array_log"))==0;});
  FS47Happenings::FFirstTick T;T.Hour=27.;T.bNight1=true;
  TArray<int32> Try,Over;
  FS47Happenings::FirstPick(Beats,TSet<FString>(),T,Try,Over);
  const bool bLost=Log>=0&&Over.Contains(Log)&&!Try.Contains(Log);
  T.bWokeForBeat=true;FS47Happenings::FirstPick(Beats,TSet<FString>(),T,Try,Over);
  const bool bKept=Log>=0&&Try.Contains(Log)&&!Over.Contains(Log);
  T.Hour=FS47Happenings::FirstFoundUntil+.1;FS47Happenings::FirstPick(Beats,TSet<FString>(),T,Try,Over);
  Check(bLost&&bKept&&Over.Contains(Log),TEXT("WAKE-FOR-BEAT: night 1's array log past its window is let go as before, but kept late after a wake for the turn, until the evening after"));
 }
 // SUBSTITUTE-20261127: what a stand-in may take (a moment's wait) and what it may not (Tom's night 2: too_early_day, outside_hours)
 Check(SubstituteFits(FString())&&SubstituteFits(TEXT("None"))&&SubstituteFits(TEXT("rest"))&&SubstituteFits(TEXT("spacing"))&&SubstituteFits(TEXT("slot_taken:dusk_orb"))
  &&!SubstituteFits(TEXT("too_early_day"))&&!SubstituteFits(TEXT("outside_hours"))&&!SubstituteFits(TEXT("cooldown"))&&!SubstituteFits(TEXT("not_drawn_tonight"))&&!SubstituteFits(TEXT("tier"))
  &&!SubstituteFits(TEXT("budget"))&&!SubstituteFits(TEXT("danger_night"))&&!SubstituteFits(TEXT("first_days"))&&!SubstituteFits(TEXT("not_here")),
  TEXT("SUBSTITUTE: a stand-in only when the rhythm says go or only wait a moment (rest, spacing, the ground's slot); never too early in the game, outside its hours, cooling, undrawn"));

 // TRIGGERS-20261201 (slice 5): looked_away needs a real look (1 s on end) and then the time away (at least 2 s); a glance is not a look
 {
  FLookAway L;
  L.Step(true,.5);L.Step(false,5.);
  const bool bGlance=!L.Holds(2.);
  L.Step(true,.6);L.Step(true,.6);const bool bLookingNow=!L.Holds(0.);
  L.Step(false,1.5);const bool bShort=!L.Holds(2.);
  L.Step(false,.6);const bool bAway=L.Holds(2.)&&L.Holds(0.)&&!L.Holds(5.);
  L.Step(true,.1);const bool bBack=!L.Holds(2.)&&L.bSeen;
  Check(bGlance&&bLookingNow&&bShort&&bAway&&bBack,TEXT("TRIGGERS looked_away: seen a second on end, then out of view two seconds (or its Num); a glance never counts, a look back starts the time away again"));
 }
 {
  FStill St;
  St.Step(FVector2D(10,10),.25);const bool bFirst=St.For==0;
  for(int32 I=0;I<20;++I)St.Step(FVector2D(10.+.01*I,10),.5);
  const bool bStill=FMath::IsNearlyEqual(St.For,10.);
  St.Step(FVector2D(11,10),.5);const bool bMoved=St.For==0;
  Check(bFirst&&bStill&&bMoved,TEXT("TRIGGERS still_for: the seconds within 0.4 m of where the player stopped; a step away starts it again"));
 }
 Check(TriggerConds().Num()==6&&TriggerCond(TEXT("lamp_off"))&&TriggerCond(TEXT("door_shut_behind"))&&!TriggerCond(TEXT("on_foot"))
  &&OfferUntil(true,true,25.5,29.)==29.&&OfferUntil(true,true,29.5,29.)==29.5&&OfferUntil(false,true,25.5,29.)==25.5&&OfferUntil(true,false,25.5,29.)==25.5,
  TEXT("TRIGGERS: six new conditions; a draw turned away for its place waits as an offer to 05:00 (never shorter than its own window); off or not turned away: its own window"));
 Check(FinaleReadsCount(true,30,0)==0&&FinaleReadsCount(true,30,1)==1&&FinaleReadsCount(true,30,3)==3&&FinaleReadsCount(true,30,9)==3&&FinaleReadsCount(true,30,-2)==0
  &&FinaleReadsCount(true,29,2)==-1&&FinaleReadsCount(true,63,2)==-1&&FinaleReadsCount(false,30,2)==-1,TEXT("FINALE READS: night 30 puts as many dishes as ArrayFaces noticed (Done 0, 1, 3; never over 3); other nights and the switch off put none"));
 // FINALE-20261201 (slice 7): the leaving waits for the player at SARO until 04:00; Dale silent 23:00 to dawn on the leaving night only
 Check(!FinaleMayStart(true,25.5,false)&&FinaleMayStart(true,25.5,true)&&FinaleMayStart(true,28.,false)&&FinaleMayStart(false,25.5,false)
  &&FinaleSilent(true,true,30,false,23.)&&FinaleSilent(true,true,30,false,27.)&&!FinaleSilent(true,true,30,false,22.9)&&!FinaleSilent(true,true,30,false,30.)&&!FinaleSilent(true,false,30,false,25.)
  &&!FinaleSilent(false,true,30,false,25.)&&!FinaleSilent(true,true,63,false,25.)&&!FinaleSilent(true,true,91,false,25.)&&!FinaleSilent(true,true,29,false,25.)&&!FinaleSilent(true,true,30,true,25.)
  &&FinalePowerBack(29*86400.+26*3600.)==29*86400.+26*3600.+FinalePowerMin*60.&&FinalePowerBack(29*86400.+29.5*3600.)==30*86400.+6*3600.&&FinalePowerBack(30*86400.+5.99*3600.)==30*86400.+5.99*3600.+60.
  &&FinaleHold(true,true)==47.&&FinaleHold(true,false)==0.&&FinaleHold(false,true)==0.,
  TEXT("FINALE: night 30's leaving waits for the player out at SARO, from 04:00 regardless; Dale off the walkie 23:00 to dawn on night 30 only (not 63, 91) while the leaving is to come or under way; the cut given back 90 min on, at dawn at the latest; the 47 s hang only with both switches"));
 // TONIGHT-20261201 (slice 8): the panel's numbers and the jump
 {
  FMeter Mt;Mt.Begin(12,(12-1)*86400.+19*3600.+600.);
  Mt.Add(20.,(12-1)*86400.+22*3600.);
  Mt.Step((12-1)*86400.+23*3600.);
  const FString Txt=TonightText(Mt,{TEXT("church_bench 01:12: rest")});
  const bool bText=Txt.StartsWith(TEXT("I KVELD   natt 12: "))&&Txt.Contains(TEXT("av 45, fase "))&&Txt.Contains(TEXT("budsjett 16 av 16 igjen"))&&Txt.Contains(TEXT("KURVE     fra 19:15"))&&Txt.Contains(TEXT("church_bench 01:12: rest"));
  const bool bCurve=CurveDigits({0.f,22.5f,45.f,90.f},45.)==TEXT("0499")&&CurveDigits({1.f},0.)==TEXT("0")&&Mt.Curve.Num()==16;
  const bool bJump=JumpClock(12,0.)==11*86400.+20*3600.&&JumpClock(12,11*86400.+21*3600.)<0&&JumpClock(0,0.)<0;
  Check(bText&&bCurve&&bJump,TEXT("TONIGHT: F10's «I kveld» says the meter of the night's target, the budget left, the curve in quarter hours and what would be held; the jump lands at 20:00 of night N, only forward"));
 }
 return OK;
}
