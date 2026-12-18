#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47CaseEndBeat.h"
#include "S47CaseShot.h"
#include "S47CalicheAccess.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47Feedback.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47FarmSite.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTally.h"
#include "S47NightTiers.h"
#include "S47Omen.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47Rhythm.h"
#include "S47Script.h"
#include "S47ScriptPlayer.h"
#include "S47ShedSound.h"
#include "S47Taken.h"
#include "S47TextFix.h"
#include "S47Townsfolk.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekPost,Log,All);

// WEEK3-CASE-20261117: the week's case once more, in week three, at the empty post in town. See S47WeekCasePost.h. The machine is the
// shed's (FS47WeekCase::StepState); here are only its place, its hours by the tiers, its sounds and its words. Dale's lines go over the
// walkie as the shed's do ("DALE: " and his words, one at a time); with no set to hear them, a slip by the phone at SARO. His lines
// name no person and no place by name, so that one recording fits whoever went (the place is in the slip's bearing).
namespace S47Hap
{
 bool Clean(const FString& Text);
 FString ClockText(double Clock);
}
namespace S47WeekPost
{
 constexpr uint32 SaltNight=0x57503331u,SaltAuto=0x57503332u,SaltLen=0x57503333u;
 const TCHAR* const SoundKey=TEXT("weekcase-post");
 const TCHAR* const OmenId=TEXT("weekcase:post");
 const TCHAR* const ShotTag=TEXT("post");
 FVector DoorShotAt(const FVector& Door){return Door+FVector(0,1.2,0);}
 // The morning before: where and when, never what. Stiff, no contractions, as he is.
 const TCHAR* const HookLines[]={
  TEXT("That empty place in town, nobody at the counter now. After midnight it is on my needle, longer every night."),
  TEXT("Tomorrow night, I think. Where and when I can tell you. What, I still cannot. Out.")};
 const TCHAR* const HookSlipWords=TEXT("\"That empty place in town, nobody at the counter now: after midnight it is on my needle, longer every night. Tomorrow night, I think. Where and when, yes. What, no. D.\"");
 const TCHAR* const NightCall=TEXT("The empty place in town. It is on my needle again.");
 const TCHAR* const NightDesk=TEXT("WALKIE / From the set on the desk, his voice, flat: \"The empty place in town. It is on my needle again.\"");
 const TCHAR* const MorningAOld[]={
  TEXT("Good morning. That empty place in town. A driver going by at three saw every light in it on, and the glass of the door lying out on the walk."),
  TEXT("It broke outward, from the inside. Nobody pays for glass we did not look at. Out.")};
 const TCHAR* const MorningSlipAOld=TEXT("A slip by the phone, in a hard square hand: \"The empty place in town. Every light on at three. The glass of the door broken OUTWARD, onto the walk. Nobody pays for glass we did not look at. D.\"");
 const TCHAR* const FindingAOld=TEXT("The empty post in town, the morning after, as it was reported to SARO: every light on inside at three in the morning, and the glass of the door broken outward onto the walk. Nobody from the station was there.");
 // MANUS-20261129 (s47.text.Manus1, third slice): where the glass lies is the fact; which way it broke, and from where, is the
 // player's to draw. No recording has these lines (DaleVoice has only the shed's). The record in the first person, as the shed's.
 const TCHAR* const MorningANew[]={
  TEXT("Good morning. That empty place in town. A driver going by at three saw every light in it on, and the glass of the door lying out on the walk."),
  TEXT("Outward. Nobody pays for glass we did not look at. Out.")};
 const TCHAR* const MorningSlipANew=TEXT("A slip by the phone, in a hard square hand: \"The empty place in town. Every light on at three. The glass of the door out on the walk, all of it. Nobody pays for glass we did not look at. D.\"");
 const TCHAR* const FindingANew=TEXT("The empty post in town, as it was reported to SARO: every light on inside at three in the morning, the glass of the door out on the walk. I was not there.");
 inline const TCHAR* MorningSlipA(){return S47Manus1(MorningSlipANew,MorningSlipAOld);}
 inline const TCHAR* FindingA(){return S47Manus1(FindingANew,FindingAOld);}
 const TCHAR* const MorningB[]={
  TEXT("You were at that empty place, and you drove off before it broke. On my side a burst, a few minutes after you left. Out.")};
 const TCHAR* const MorningC[]={
  TEXT("You stayed, and you saw it go. Good. Whatever you found in there goes in the file before you sleep, every word of it."),
  TEXT("And the minute. Write down the minute. Out.")};
 const TCHAR* const MorningD[]={
  TEXT("Herrgott, your truck is standing in town and you walked home? In the dark? Fetch it in daylight. It costs you the morning. Out.")};
 const TCHAR* const MorningE[]={
  TEXT("Hours, and nothing on the set. No. Not over the radio. Come in, and then we talk. Out.")};
 const TCHAR* const HailFirst=TEXT("SARO night. Mensch, you are at that empty place? Answer me.");
 const TCHAR* const HailAgain=TEXT("SARO night. Pick up. My needle is on it.");
 const TCHAR* const HailGiveUp=TEXT("Fine. Do not answer. Out.");
 const TCHAR* const HelpLines[]={
  TEXT("Listen. It is inside, behind the door. My needle goes to it and stays there."),
  TEXT("If the glass goes, you are not standing in front of it. Around the side, behind the truck. Low, no lamp. Out.")};
 // What the player keeps: the place at night, the pad on the counter after the breach (the quiet link to the contractor).
 const TCHAR* const NightRecord=TEXT("{place} after midnight, with nobody at the post: every light inside on, nobody at the counter, and {sound}.");
 const TCHAR* const Phone=TEXT("a telephone ringing on and on that nobody comes to");
 const TCHAR* const Radio=TEXT("a radio playing to the empty room");
 const TCHAR* const PadRecordOld=TEXT("The empty post in town, after the glass of its door went outward: on the counter, the message pad, the top sheet in the hand of whoever worked the counter. ");
 const TCHAR* const PadRecordNew=TEXT("The empty post in town, after its door went: on the counter, the message pad, the top sheet in the hand of whoever worked the counter. "); // MANUS-20261129
 const TCHAR* const PadPhone=TEXT("\"Lineman again after closing. Not the phone company. ROUTING 7 on his clipboard. Asked which nights it rings with nobody on.\"");
 const TCHAR* const PadRadio=TEXT("\"Lineman again after closing. Not the power company. ROUTING 7 on his clipboard. Asked which nights the radio comes on by itself.\"");
 const TCHAR* const PadToast=TEXT("On the counter, under the glass, the message pad. The top sheet is in the hand of whoever worked the counter.");
 const TCHAR* const NightToast=TEXT("Every light on. Nobody at the counter. You note the minute.");
 const TCHAR* const KnockThoughtOld=TEXT("Someone is knocking. From the inside.");
 inline const TCHAR* KnockThought(){return S47Manus1(TEXT("Someone is knocking."),KnockThoughtOld);} // MANUS-20261129: where it comes from is heard
 FString Dale(const FString& Text){return FString(TEXT("DALE"))+TEXT(": ")+Text;}
 FString SlipOf(const TArray<FString>& Lines)
 {
  FString All=FString::Join(Lines,TEXT(" "));
  All.ReplaceInline(TEXT(" Out."),TEXT(""));
  return FString::Printf(TEXT("A slip by the phone, in a hard square hand: \"%s D.\""),*All);
 }
 // FString::Printf takes only a literal: the place and the sound filled in.
 FString NightText(const FString& Title,bool bPhone){return FString(NightRecord).Replace(TEXT("{place}"),*Title).Replace(TEXT("{sound}"),bPhone?Phone:Radio);}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("weekcase_post_%s_d%d"),What,Night);}
 // TOM-1127-02 (s47.case.Endings2, with s47.week.OutcomeTraces): B to E leave their own record the morning after, as the shed's do
 // (S47WeekCase.cpp TraceB to TraceE), in plain words of what the player saw or has left of the night; like A's, a lead on the land.
 const TCHAR* const TraceB=TEXT("The empty post in town in the mirror as I drove off: every light on, and something moving against the glass of the door. The array logged a burst a few minutes after.");
 const TCHAR* const TraceC=TEXT("The array log for the night of the empty post in town: a burst at the same minute the glass of the door went. Same minute on the array, and I was there to hear it.");
 const TCHAR* const TraceD=TEXT("Walking home from the empty post in the dark: glass crunching on the walk behind me, twice, and the street empty when I turned. The truck is still standing in town.");
 const TCHAR* const TraceE=TEXT("The empty post in town: I came to on the walk among the glass of the door, my things beside me, and hours of the night I cannot account for.");
 double Pace(const US47Main* M){return M&&M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;}
 // The tiers take the hour of the day (0 to 24); the machine counts the night's hours on past midnight.
 double DayHour(double NightHour){return FMath::Fmod(NightHour,24.);}
 void ResetHookShift(FS47WeekCase::FState& St,FS47WeekCasePost::FPost& P,double& HookSinceRef,int32 Moved)
 {
  P.Night=Moved;St.CaseNight=Moved;St.Phase=FS47WeekCase::EPhase::Hook;St.bDaleHook=St.bSlip=St.bNightCall=false;HookSinceRef=-1;
 }
}

// ---------------------------------------------------------------- the plan
bool FS47WeekCasePost::Counts(int32 GoneDay){return GoneDay>=FS47Predecessor::PostFrom&&GoneDay<=FS47Predecessor::PostUntil;}
int32 FS47WeekCasePost::PlanNight(int32 Seed,int32 GoneDay,int32 BackDay,int32 BigNight,int32 MinNight)
{
 if(GoneDay<=0)return 0;
 const int32 Lo=FMath::Max3(FirstNight,GoneDay+1,MinNight);
 // Still away the whole night: they are back at 08:00 on BackDay, the morning that ends the night before it.
 const int32 Hi=BackDay>0?FMath::Min(LastNight,BackDay-1):LastNight;
 TArray<int32> Clear,NotOn;
 for(int32 N=Lo;N<=Hi;++N)
 {
  if(BigNight<=0||FMath::Abs(N-BigNight)>=BigClear)Clear.Add(N);
  if(N!=BigNight)NotOn.Add(N);
 }
 const TArray<int32>& From=Clear.IsEmpty()?NotOn:Clear;
 if(From.IsEmpty())return 0;
 return From[FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,GoneDay,S47WeekPost::SaltNight)*From.Num()),0,From.Num()-1)];
}
FS47WeekCase::FPlan FS47WeekCasePost::PlanFor(int32 Seed,int32 Night)
{
 FS47WeekCase::FPlan P;
 P.Night=Night;
 const int32 N=FMath::Max(1,Night);
 P.Phase1Auto=270.+60.*double(FS47NightRhythm::Roll(Seed,N,S47WeekPost::SaltAuto));
 P.Phase2Len=80.+20.*double(FS47NightRhythm::Roll(Seed,N,S47WeekPost::SaltLen));
 P.Rhythm=0;
 // The tiers say when: arrival from the glimpse hour (glimpses may be had in town; the breach waits for a full one, TierLets), and
 // Dale's call half an hour before it.
 const double Glimpse=S47NightTiers::GlimpseHour(N);
 P.ArriveAt=FMath::Max(Glimpse,FS47WeekCase::AfterStory-P.Phase1Auto*UsualRate/3600.);P.CallAt=P.ArriveAt-.5;P.CallUntil=P.ArriveAt+.5;
 return P;
}
int32 FS47WeekCasePost::AnchorFor(int32 PlannedNight,int32 Night)
{
 if(PlannedNight>0)return PlannedNight-2;
 // Nobody went in the window, and its last morning has gone: no case in this game.
 return Night>FS47Predecessor::PostUntil?-1:0;
}
bool FS47WeekCasePost::TierLets(double NightHour,double InRate,const FS47WeekCase::FPlan& P,int32 Night)
{
 const double R=FMath::Clamp(InRate,0.,600.);
 const double Breach=NightHour+FMath::Clamp(P.Phase2Len,30.,150.)*R/3600.;
 return S47NightTiers::Allows(ES47Allowed::Full,S47WeekPost::DayHour(FMath::Min(Breach,31.9)),Night);
}

S47J::FObj FS47WeekCasePost::SaveState(const FS47WeekCase::FState& S,const FPost& P)
{
 S47J::FObj O=FS47WeekCase::SaveState(S);
 if(P.Who.IsEmpty()&&S.Phase!=EPhase::Done)return O;
 if(!O.IsValid())O=S47J::New();
 // Done with nothing set (a game past week three) is saved too, so that it is asked once.
 if(!O->HasField(TEXT("phase")))S47J::Set(O,TEXT("phase"),FS47WeekCase::PhaseName(FS47WeekCase::SavedPhase(S)));
 if(!P.Who.IsEmpty()){S47J::Set(O,TEXT("who"),P.Who);S47J::Set(O,TEXT("gone"),P.Gone);S47J::Set(O,TEXT("plan"),P.Night);if(P.Back>0)S47J::Set(O,TEXT("back"),P.Back);}
 return O;
}
void FS47WeekCasePost::LoadState(const S47J::FObj& O,FS47WeekCase::FState& S,FPost& P)
{
 S=FS47WeekCase::LoadState(O);P=FPost();
 if(!O.IsValid())return;
 P.Who=S47J::Str(O,TEXT("who"));
 if(!FS47Townsfolk::People().Contains(P.Who))P.Who.Empty();
 P.Place=FS47Townsfolk::WorksAt(P.Who);
 P.Gone=P.Who.IsEmpty()?0:FMath::Clamp(S47J::Int(O,TEXT("gone")),0,100000);
 P.Night=P.Who.IsEmpty()?0:FMath::Clamp(S47J::Int(O,TEXT("plan")),0,LastNight);
 P.Back=P.Who.IsEmpty()?0:FMath::Clamp(S47J::Int(O,TEXT("back")),0,100000);
}

// ---------------------------------------------------------------- asked by everyone else
bool FS47WeekCasePost::Holds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&F->WeekPost&&F->WeekPost->HoldsGround();
}
bool FS47WeekCasePost::HoldsPlace(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 // PLAN-CHECK-3 (s47.week.Case2): the week-two case at the church holds its night the same way, and every reader of this asks it
 // (the night's events, the Director, the farm's visits and the scenes' bGroundFree), so the church's is answered here too.
 return F&&((F->WeekPost&&F->WeekPost->HoldsPlace())||FS47WeekCaseChurch::HoldsPlace(M)||(F->WeekField&&FS47WeekCaseField::PlaceHook(F->WeekField.Get()))); // (WEEK4-CASE-20261202: and the antenna field's)
}
FString FS47WeekCasePost::PadText(bool bPhone){return FString(S47Manus1(S47WeekPost::PadRecordNew,S47WeekPost::PadRecordOld))+(bPhone?S47WeekPost::PadPhone:S47WeekPost::PadRadio);}

// ---------------------------------------------------------------- in the game
FS47WeekCasePost::~FS47WeekCasePost(){Stop();}
void FS47WeekCasePost::Begin(const S47J::FObj& Saved)
{
 Stop();
 LoadState(Saved,S,Post);
 bDevBefore=false;DaleLines.Reset();DaleOwns=EDale::None;LastClock=-1;TryIn=0;Paced=0;HookSince=-1;SaidIn=0;bHailed=false;bOnGround=false;
 if(Saved.IsValid())UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: loaded %s"),*StateText());
}
void FS47WeekCasePost::Stop(){Clean(TEXT("stop"));if(EndBeat)EndBeat->Stop();}
FString FS47WeekCasePost::StateText() const
{
 return FString::Printf(TEXT("%s, night %d (planned %d), outcome %s, %s gone day %d at %s%s%s"),FS47WeekCase::PhaseName(S.Phase),S.CaseNight,Post.Night,FS47WeekCase::OutcomeName(S.Outcome),
  Post.Who.IsEmpty()?TEXT("nobody"):*Post.Who,Post.Gone,Post.Place.IsEmpty()?TEXT("no place"):*Post.Place,S.bForced?TEXT(", F10"):TEXT(""),S.bHeldForStory?TEXT(", held by the tiers or Story's minute"):TEXT(""))
  +(EndBeat?TEXT("; ")+EndBeat->StateText():FString()); // TOM-1127-02 (s47.case.Endings2)
}
FString FS47WeekCasePost::PlaceTitle() const
{
 const FS47EventPlace* P=M&&M->Freeform&&M->Freeform->EventPlaces&&!Post.Place.IsEmpty()?M->Freeform->EventPlaces->Find(Post.Place):nullptr;
 return P?P->Title:FString(TEXT("the place"));
}
int32 FS47WeekCasePost::BigWeekThree() const
{
 const FS47Happenings* H=M&&M->Freeform?M->Freeform->Happenings.Get():nullptr;
 if(!H)return 0;
 // Still to come: its planned night. Come and not yet put by: the night it came.
 if(H->BigAhead()==BigRound)return H->BigPlan().Night;
 if(H->BigAhead()==BigRound+1&&H->BigLatest()>0)return H->BigLatest();
 return 0;
}
// Whoever went from a post in the window, once: their place and the case's night.
void FS47WeekCasePost::Find()
{
 auto* F=M->Freeform.Get();
 if(!Post.Who.IsEmpty()||S.Phase!=EPhase::Hook||!F->Townsfolk)return;
 for(const FString& Who:FS47Townsfolk::People())
 {
  if(!F->Townsfolk->Away(Who))continue;
  const int32 Gone=F->Townsfolk->GoneDay(Who);
  if(!Counts(Gone))continue;
  const int32 Back=F->Townsfolk->BackDay(Who);
  const int32 Night=PlanNight(F->Seed(),Gone,Back,BigWeekThree());
  if(Night<=0)continue;
  Post.Who=Who;Post.Place=FS47Townsfolk::WorksAt(Who);Post.Gone=Gone;Post.Night=Night;Post.Back=Back;
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: %s went from %s on day %d; the case is night %d (week three's big night %d)"),*Who,*Post.Place,Gone,Night,BigWeekThree());
  M->RequestAutosave();
  return;
 }
}
// Before it begins: the one who went is still away (back early, it is let go quietly), and week three's big night has not moved onto
// it since it was planned (in its hook days it shifts to a night still clear; on its own day it is let go). False: let go now.
bool FS47WeekCasePost::Recheck(int32 Night)
{
 auto* F=M->Freeform.Get();
 if(S.bForced||Post.Who.IsEmpty()||(S.Phase!=EPhase::Hook&&S.Phase!=EPhase::Day&&S.Phase!=EPhase::Night))return true;
 if(F->Townsfolk&&!F->Townsfolk->Away(Post.Who))
 {UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: %s is back before it: let go"),*Post.Who);return false;}
 const int32 Big=BigWeekThree();
 if(Big<=0||FMath::Abs(Big-Post.Night)>=BigClear)return true;
 if(S.Phase!=EPhase::Hook)
 {
  if(Big!=Post.Night)return true;
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the big night has moved onto night %d: let go"),Big);return false;
 }
 const int32 Back=Post.Back>0?Post.Back:F->Townsfolk?F->Townsfolk->BackDay(Post.Who):0;
 const int32 Moved=PlanNight(F->Seed(),Post.Gone,Back,Big,Night+1);
 if(Moved<=0){UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the big night has moved onto it and no night is left: let go"));return false;}
 if(Moved!=Post.Night)
 {
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the big night moved to %d: the case moves from night %d to %d"),Big,Post.Night,Moved);
  S47WeekPost::ResetHookShift(S,Post,HookSince,Moved);M->RequestAutosave();
 }
 return true;
}
bool FS47WeekCasePost::PlaceAt(FVector& Door,double& Dist) const
{
 Dist=-1;Door=FVector::ZeroVector;
 const FS47EventPlaces* E=M->Freeform->EventPlaces.Get();
 const FS47EventPlace* P=E&&!Post.Place.IsEmpty()?E->Find(Post.Place):nullptr;
 if(!P||!E->EntryNow(P->Id,Door))return false;
 Dist=E->DistanceFromPlayer(*P);
 return Dist>=0;
}

FS47WeekCase::FIn FS47WeekCasePost::ReadIn(double Dt,const FS47WeekCase::FPlan& P)
{
 FS47WeekCase::FIn In;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 In.Night=FS47FreeformSession::NightOf(Clock);In.Hour=FS47Happenings::NightHour(Clock);
 const bool bHeld=F->Held()||M->ModalOpen();
 In.Dt=bHeld?0.:Dt*S47WeekPost::Pace(M);
 if(LastClock>=0&&Dt>0&&!bHeld){const double R=(Clock-LastClock)/Dt;if(R>0&&R<900)Rate=FMath::Lerp(Rate,R,.1);}
 LastClock=Clock;In.Rate=Rate;
 In.BigNight=S.bForced?FMath::Max(1,S.CaseNight-2):AnchorFor(Post.Night,In.Night);
 In.bLive=F->RulesLive()&&!F->InTutorial()&&!(M->Flow&&M->Flow->bDevRun);
 In.bDriving=M->World&&M->World->bDriving;
 FVector Door;double D=-1;
 In.bAtFarm=PlaceAt(Door,D)&&D<((bOnGround||(S.Phase==EPhase::Out&&!S.bSettled))?Leave:Reach);
 {
  const FName Busy=M->Rhythm?M->Rhythm->ReadNow().Busy:NAME_None;
  // Only something at this place holds it back (the night's own events are held by HoldsPlace): a glimpse elsewhere does not.
  In.bGroundFree=(Busy.IsNone()||Busy==FName(TEXT("week_case")))&&!(F->Director&&F->Director->OtherDramatic()&&F->Director->EventPlace()==Post.Place)&&!(F->Taken&&F->Taken->Busy())
   &&!(F->FarmSite&&F->FarmSite->VisitWantsGround())&&!(M->HighwayUfo&&M->HighwayUfo->Busy())&&!(F->Happenings&&F->Happenings->BigLive());
 }
 In.bAtSaro=FS47FieldRadio::InSaroBuilding(M);
 In.bTaken=F->Taken&&(F->Taken->Stage()==FS47Taken::EStage::Lift||F->Taken->Stage()==FS47Taken::EStage::Away);
 In.bTierOk=TierLets(In.Hour,Rate,P,In.Night);
 return In;
}

void FS47WeekCasePost::Step(double Dt)
{
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return;
 auto* F=M->Freeform.Get();
 Paced+=Dt;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 // A game already past week three when this came in never gets it, whatever its townsfolk say.
 if(S.Phase==EPhase::Hook&&!S.bForced&&Night>LastNight)
 {
  S.Phase=EPhase::Done;
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: this game is past night %d: none"),LastNight);
  return;
 }
 if(S.Phase!=EPhase::Done)
 {
  Find();
  if(!Recheck(Night)){S.Phase=EPhase::Done;S.bHeldForStory=false;Clean(TEXT("let go before it began"));M->RequestAutosave();return;}
  const FS47WeekCase::FPlan P=PlanFor(F->Seed(),S.bForced?S.CaseNight:Post.Night);
  const EPhase Was=S.Phase;
  const FS47WeekCase::FIn In=ReadIn(Dt,P);
  const FS47WeekCase::FOut O=FS47WeekCase::StepState(S,P,In);
  if(S.Phase!=Was)UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: %s -> %s (%s) at %s, night %d"),FS47WeekCase::PhaseName(Was),FS47WeekCase::PhaseName(S.Phase),*O.Why,*S47Hap::ClockText(F->Clock()),In.Night);
  Apply(O,Was);
  if(S47NightTally::OneTallyOn())
  {
   if(HoldsGround())
   {
    const int32 TallyNight=FS47FreeformSession::NightOf(F->Clock());
    S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:post"));
    S47NightTally::Keep(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:post"),true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));
   }
   else if(S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("weekcase:post")))
    S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:post"),TEXT("off the ground"));
  }
  StepDale();
  StepHail();
  StepGround(F->Held()||M->ModalOpen()?0.:Dt);
 }
 else StepDale();
 StepEndBeat(Dt);
}

// TOM-1127-02 (s47.case.Endings2): after its morning, what the way out left lies at the place by day (S47CaseEndBeat.h): the glass on
// the walk, and the way out's own marks. Nothing is asked of the world until there is a morning done to show.
void FS47WeekCasePost::StepEndBeat(double Dt)
{
 if(!EndBeat&&(!FS47CaseEndBeat::On()||!S.bMorning||S.Outcome==EOutcome::None))return;
 if(!EndBeat)EndBeat=MakeShared<FS47CaseEndBeat>(M,true);
 if(!EndBeat->Shown()&&EndBeat->MarkCount()==0&&(!S.bMorning||S.Outcome==EOutcome::None))return;
 auto* F=M->Freeform.Get();
 EndBeat->Step(F->Held()||M->ModalOpen()?0.:Dt,S,[this,F]
 {
  FS47CaseEndBeat::FSite Site;
  if(const FS47EventPlace* Pl=F->EventPlaces&&!Post.Place.IsEmpty()?F->EventPlaces->Find(Post.Place):nullptr)
  {
   FVector Door;Site.bHere=F->EventPlaces->EntryNow(Pl->Id,Door);
   Site.Area=FS47EventPlaces::AreaOf(*Pl);
   // the door, and out from it to the ground in front where lights hang and marks are left
   Site.Door=FVector2D(Pl->EntryX,Pl->EntryZ);
   Site.Out=FVector2D(Pl->X-Pl->EntryX,Pl->Z-Pl->EntryZ);
   // review: no front apart from its door: out is away from the room's middle through its door (both in the area, which only moves
   // against the road's frame); with neither, FS47CaseEndBeat::CheckOut finds a way out whose ground holds, or lays nothing
   FVector Mid,DoorMid,Normal;
   if(Site.Out.Size()<.5&&!Pl->DoorKey.IsEmpty()&&S47CalicheAccess::RoomMiddle(Pl->DoorKey,Mid)&&S47CalicheAccess::DoorAt(Pl->DoorKey,DoorMid,Normal))
   {
    const FVector2D Away(DoorMid.X-Mid.X,DoorMid.Z-Mid.Z);
    Site.Out=Away.Size()>.3?Away:FVector2D::ZeroVector;
   }
   else if(Site.Out.Size()<.5)Site.Out=FVector2D::ZeroVector;
  }
  return Site;
 });
}

void FS47WeekCasePost::Keep(const FString& Id,const FString& Text,const FString& Toast)
{
 auto* F=M->Freeform.Get();
 if(F->HasFinding(Id))return;
 F->RecordEvidence(Id,Text);
 if(M->UI&&!Toast.IsEmpty())M->UI->Toast(Toast,6);
 UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: kept %s"),*Id);
 M->RequestAutosave();
}

void FS47WeekCasePost::Apply(const FS47WeekCase::FOut& O,EPhase Was)
{
 auto* F=M->Freeform.Get();
 if(O.bDaleHook&&Paced>=TryIn)SayHook();
 if(O.bSlip&&Paced>=TryIn)GiveSlip();
 if(O.bNightCall&&Paced>=TryIn)SayNightCall();
 if(O.bBegan)
 {
  bOnGround=true;bHailed=false;KnockIn=4;BreathIn=6;
  if(M->Rhythm){M->Rhythm->Began(TEXT("week_case"));bRhythmBegan=true;}
  if(!bScriptsHeld){bScriptsHeld=true;FS47ScriptPlayer::Hold(TEXT("week_case_post"),true);}
  // Being there after dark is kept and paid as a field record; the empty post's own trace too, if the day did not keep it.
  const FS47EventPlace* Pl=F->EventPlaces?F->EventPlaces->Find(Post.Place):nullptr;
  const bool bPhone=!Pl||Pl->Has(ES47PlaceTrait::Phone);
  FString Title=PlaceTitle();if(!Title.IsEmpty())Title[0]=FChar::ToUpper(Title[0]);
  const FString Id=S47WeekPost::Key(TEXT("night"),S.CaseNight);
  if(!F->HasFinding(Id))
  {
   Keep(Id,S47WeekPost::NightText(Title,bPhone),S47WeekPost::NightToast);
   if(F->RulesLive()&&!S.bForced)
   {
    const int32 Paid=F->EarnSide(FS47FreeformSession::FieldRecordPay,TEXT("field record"));
    if(const FString L=S47Feedback::RecordPayLine(Paid,true);!L.IsEmpty()&&M->UI)M->UI->Toast(L,3.5f);
   }
  }
  if(const FS47FreeformCases::FMysteryDef* Y=FS47FreeformCases::Def(FS47FreeformCases::PostLine).Mystery)
  {
   const FString Trace=Y->Clues[0].Finding;
   if(!F->HasFinding(Trace))F->RecordEvidence(Trace,F->CaseFile().ClueText(FS47FreeformCases::PostLine,0));
  }
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: phase one at %s, %s"),*Post.Place,*S47Hap::ClockText(F->Clock()));
 }
 if(O.bEscalated)
 {
  // The telephone (or the radio) stops in the middle; then the knocking.
  if(bLoop&&M->Audio){M->Audio->Stop(S47WeekPost::SoundKey,.05f);bLoop=false;}
  if(M->UI)M->UI->Thought(S47WeekPost::KnockThought(),4.5f);
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: phase two at %s"),*S47Hap::ClockText(F->Clock()));
 }
 if(O.bBreach)
 {
  FVector Door;double D=-1;
  if(PlaceAt(Door,D))
  {
   if(M->Audio)
   {
    S47ShedSound::Play(M,S47ShedSound::EKind::Splinter,Door+FVector(0,1.,0),1.f,1.1f,int32(S.CaseNight)%4);
    FS47Sound B;B.Gain=.3f;B.At=Door+FVector(0,1.5,0);B.Dur=1.6f;M->Audio->Sfx(TEXT("alienRadio"),B);
   }
   S47CaseShot::Offer(M,S47CaseShot::EKind::Door,S47WeekPost::DoorShotAt(Door),S.CaseNight,S47WeekPost::ShotTag); // CASE-SHOT-20261204 (N-11)
  }
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: phase three, the glass goes, at %s"),*S47Hap::ClockText(F->Clock()));
 }
 if(O.bOver)
 {
  Clean(TEXT("over"));
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: over, way out %s%s"),FS47WeekCase::OutcomeName(S.Outcome),S.bSettled?TEXT(""):TEXT(" (until the player leaves)"));
 }
 // Through the breach and still standing (the search gave up with the player there, or got away after it): the pad on the counter,
 // and the risk paid outside the allowance.
 const bool bSawIt=(O.bOver||O.bSettled)&&(Was==EPhase::Phase3||Was==EPhase::Out)&&S.Outcome!=EOutcome::E&&S.Outcome!=EOutcome::None;
 if(bSawIt&&!F->HasFinding(S47WeekPost::Key(TEXT("pad"),S.CaseNight)))
 {
  const FS47EventPlace* Pl=F->EventPlaces?F->EventPlaces->Find(Post.Place):nullptr;
  Keep(S47WeekPost::Key(TEXT("pad"),S.CaseNight),PadText(!Pl||Pl->Has(ES47PlaceTrait::Phone)),S47WeekPost::PadToast);
  if(F->RulesLive()&&!S.bForced)
  {
   F->EarnOutside(FS47FreeformSession::CloseWorkPay,TEXT("close work"));
   if(M->UI)M->UI->Toast(FString::Printf(TEXT("+$%d for working close. Not part of your field pay."),int32(FS47FreeformSession::CloseWorkPay)),4);
  }
 }
 if(O.bSettled)UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: way out %s"),FS47WeekCase::OutcomeName(S.Outcome));
 if(O.bMorning&&Paced>=TryIn)Morning();
 if(O.bDone){UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: done, way out %s"),FS47WeekCase::OutcomeName(S.Outcome));M->RequestAutosave();}
}

// What is heard and felt at the place while it holds the ground. A menu or a paper holds it (Dt 0).
void FS47WeekCasePost::StepGround(double Dt)
{
 if(!HoldsGround()){if(bLoop||bOmen)Clean(TEXT("off the ground"));return;}
 FVector Door;double D=-1;
 if(!PlaceAt(Door,D))return;
 const FS47EventPlace* Pl=M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Post.Place):nullptr;
 const bool bPhone=!Pl||Pl->Has(ES47PlaceTrait::Phone);
 if(S.Phase==EPhase::Phase1&&!bLoop&&M->Audio)
 {
  FS47Sound O;O.Gain=.26f;O.bLoop=true;O.At=Door+FVector(0,1.2,0);
  M->Audio->LoopSfx(S47WeekPost::SoundKey,bPhone?TEXT("phoneRing"):TEXT("radio_static"),O);bLoop=true;
 }
 // The lamp and the walkie feel it, as the shed's light makes them ("weekcase:" reaches every reader).
 if(M->Omen)
 {
  FS47OmenSource Src;Src.Id=S47WeekPost::OmenId;Src.At=Door+FVector(0,1.2,0);Src.Reach=90;
  Src.Severity=S.Phase==EPhase::Phase1?.22:S.Phase==EPhase::Phase2?.55:.85;
  M->Omen->Post(Src,1.);bOmen=true;
 }
 if(Dt<=0||!M->Audio)return;
 // Phase two: knocking on the inside of the door, then kicks, through the glass (low-passed); phase three: breathing along the front.
 KnockIn-=Dt;BreathIn-=Dt;
 const int32 Var=int32(Paced*3.)%4;
 if(S.Phase==EPhase::Phase2&&KnockIn<=0)
 {
  const bool bKick=S.Age>40.;
  S47ShedSound::Play(M,bKick?S47ShedSound::EKind::Kick:S47ShedSound::EKind::Knock,Door+FVector(0,1.,0),bKick?.9f:.7f,1.f,Var,1400.f);
  KnockIn=bKick?2.2+1.5*FMath::Frac(Paced*.37):3.+2.*FMath::Frac(Paced*.53);
 }
 if(S.Phase==EPhase::Phase3&&BreathIn<=0)
 {
  const double Side=FMath::Sin(Paced*.7)*6.;
  S47ShedSound::Play(M,FMath::Frac(Paced*.29)<.5?S47ShedSound::EKind::Breath:S47ShedSound::EKind::Heavy,Door+FVector(Side,1.,2.),.8f,1.f,Var,0.f);
  BreathIn=3.+4.*FMath::Frac(Paced*.41);
 }
}

void FS47WeekCasePost::Clean(const TCHAR* Why)
{
 const bool bWorld=!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()&&IsValid(M);
 if(bLoop&&bWorld&&IsValid(M->Audio))M->Audio->Stop(S47WeekPost::SoundKey,.3f);
 bLoop=false;
 if(bOmen&&bWorld&&M->Omen){FS47OmenSource Src;Src.Id=S47WeekPost::OmenId;M->Omen->Post(Src,0.);}
 bOmen=false;
 if(bScriptsHeld){bScriptsHeld=false;FS47ScriptPlayer::Hold(TEXT("week_case_post"),false);}
 if(bRhythmBegan&&bWorld&&M->Rhythm)M->Rhythm->Ended(TEXT("week_case"),true);
 bRhythmBegan=false;bOnGround=false;
 S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:post"),Why);
 if(bWorld&&FCString::Strcmp(Why,TEXT("stop"))!=0)UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: cleaned up (%s)"),Why);
}

// ---------------------------------------------------------------- Dale, the slip, the morning (as the shed's)
bool FS47WeekCasePost::Dale(const TArray<FString>& Lines,EDale Who)
{
 if(!M->FieldRadio.IsValid()||!M->FieldRadio->HearsDale()||!DaleLines.IsEmpty())return false;
 for(const FString& L:Lines)DaleLines.Add(S47WeekPost::Dale(L));
 DaleOwns=Who;SaidIn=Paced+.5;DaleUntil=Paced+240;
 return true;
}
void FS47WeekCasePost::DaleHeard(EDale Who)
{
 switch(Who)
 {
 case EDale::Hook:S.bDaleHook=true;UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the hook heard on the walkie"));M->RequestAutosave();break;
 case EDale::Night:S.bNightCall=true;UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the call heard on the walkie"));break;
 case EDale::Morning:MorningDone();break;
 default:break;
 }
}
void FS47WeekCasePost::StepDale()
{
 if(!DaleLines.IsEmpty()&&Paced>DaleUntil)
 {
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: %d of Dale's lines not heard, let go"),DaleLines.Num());
  DaleLines.Reset();DaleOwns=EDale::None;TryIn=0;
 }
 if(DaleLines.IsEmpty()||Paced<SaidIn||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 if(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()){SaidIn=Paced+.5;return;}
 const FString Line=DaleLines[0];
 if(M->FieldRadio->Message(Line))
 {
  DaleLines.RemoveAt(0);
  SaidIn=Paced+FMath::Clamp(3.+double(Line.Len()-6)/18.,6.,11.)+.5;
  if(DaleLines.IsEmpty()){const EDale Who=DaleOwns;DaleOwns=EDale::None;DaleHeard(Who);}
 }
 else SaidIn=Paced+3;
}
void FS47WeekCasePost::SayHook()
{
 TryIn=Paced+2;
 if(DaleOwns==EDale::Hook)return;
 // A little after the morning has begun, never over his own voice or a hail.
 if(HookSince<0){HookSince=Paced;return;}
 if(Paced-HookSince<20||M->ModalOpen()||(M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing())))return;
 TArray<FString> Lines;for(const TCHAR* L:S47WeekPost::HookLines)Lines.Add(L);
 if(Dale(Lines,EDale::Hook)){UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the hook, Dale on the walkie"));return;}
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI)
 {
  M->UI->Toast(FString(TEXT("A slip by the phone, in a hard square hand: "))+S47WeekPost::HookSlipWords,10);
  S.bDaleHook=true;UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the hook, Dale's slip by the phone"));M->RequestAutosave();
 }
}
void FS47WeekCasePost::GiveSlip()
{
 TryIn=Paced+5;
 auto* F=M->Freeform.Get();
 const FS47EventPlace* P=F->EventPlaces&&!Post.Place.IsEmpty()?F->EventPlaces->Find(Post.Place):nullptr;
 if(!F->Places||!P)return;
 if(F->Places->PointAt(P->Title,P->X,P->Z))
 {
  S.bSlip=true;UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the evening's bearing slip points at %s"),*P->Id);
  return;
 }
 if(F->Director&&!F->Director->MayPointOut(FS47FreeformSession::NightOf(F->Clock())))
 {S.bSlip=true;UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: tonight's one bearing had already pointed elsewhere"));}
}
void FS47WeekCasePost::SayNightCall()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Night)return;
 if(Dale({S47WeekPost::NightCall},EDale::Night)){UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the call, Dale on the walkie"));return;}
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI){M->UI->Toast(S47WeekPost::NightDesk,7);S.bNightCall=true;UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the call from the desk set"));}
}
void FS47WeekCasePost::Morning()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Morning)return;
 const TArray<FString> Lines=MorningLines(S.Outcome);
 if(Lines.IsEmpty()){MorningDone();return;}
 if(Dale(Lines,EDale::Morning))return;
 if(!FS47FieldRadio::InSaroBuilding(M)||!M->UI)return;
 M->UI->Toast(S.Outcome==EOutcome::A?FString(S47WeekPost::MorningSlipA()):S47WeekPost::SlipOf(Lines),11);
 MorningDone();
}
void FS47WeekCasePost::MorningDone()
{
 auto* F=M->Freeform.Get();
 // A: a faint line on the land, as the shed's: no pay, nothing Ward counts.
 if(S.Outcome==EOutcome::A&&F)Keep(S47WeekPost::Key(TEXT("a"),S.CaseNight),S47WeekPost::FindingA(),FString());
 // TOM-1127-02 (s47.case.Endings2): B to E leave their own record, as the shed's (s47.week.OutcomeTraces)
 if(F&&FS47CaseEndBeat::On()&&FS47WeekCase::OutcomeTracesOn()&&!TraceText(S.Outcome).IsEmpty())Keep(TraceKey(S.Outcome,S.CaseNight),TraceText(S.Outcome),FString());
 // TOM-1127-02 (s47.case.Endings): the case closes in words, with its one consequence, as the shed's (once: the morning is done once)
 if(!S.bMorning)FS47WeekCase::CloseCase(M,S.Outcome,S.CaseNight,TEXT("The empty post in town"),TEXT("the empty post in town"),TEXT("post"));
 S.bMorning=true;
 UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: the morning after, way out %s"),FS47WeekCase::OutcomeName(S.Outcome));
 M->RequestAutosave();
}
void FS47WeekCasePost::StepHail()
{
 if(bHailed||!HoldsGround()||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 const bool bDue=(S.Phase==EPhase::Phase1&&S.Age>=70.)||S.Phase==EPhase::Phase2;
 if(!bDue||!DaleLines.IsEmpty()||M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()||!M->FieldRadio->Owned())return;
 FS47FieldRadio::FHail H;H.First=S47WeekPost::HailFirst;H.Again=S47WeekPost::HailAgain;H.GiveUp=S47WeekPost::HailGiveUp;
 const TWeakPtr<uint8> A=Alive;
 bHailed=true; // once a visit, heard or not
 if(M->FieldRadio->Hail(H,[this,A]
  {
   if(!A.IsValid())return;
   UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: Dale answered: his help"));
   Dale(HelpLines(),EDale::Help);
  },[A]{if(A.IsValid())UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: Dale's hail not answered"));}))
  UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: Dale hails on the walkie"));
}

TArray<FString> FS47WeekCasePost::MorningLines(EOutcome O)
{
 TArray<FString> L;
 const auto Add=[&L](const auto& Arr){for(const TCHAR* T:Arr)L.Add(T);};
 switch(O)
 {
 case EOutcome::A:if(S47Manus1On())Add(S47WeekPost::MorningANew);else Add(S47WeekPost::MorningAOld);break;case EOutcome::B:Add(S47WeekPost::MorningB);break;case EOutcome::C:Add(S47WeekPost::MorningC);break;
 case EOutcome::D:Add(S47WeekPost::MorningD);break;case EOutcome::E:Add(S47WeekPost::MorningE);break;default:break;
 }
 return L;
}
TArray<FString> FS47WeekCasePost::HelpLines(){TArray<FString> L;for(const TCHAR* T:S47WeekPost::HelpLines)L.Add(T);return L;}
FString FS47WeekCasePost::TraceText(EOutcome O)
{
 switch(O)
 {
 case EOutcome::B:return S47WeekPost::TraceB;
 case EOutcome::C:return S47WeekPost::TraceC;
 case EOutcome::D:return S47WeekPost::TraceD;
 case EOutcome::E:return S47WeekPost::TraceE;
 default:return FString();
 }
}
FString FS47WeekCasePost::TraceKey(EOutcome O,int32 Night)
{
 const TCHAR* const Ways[]={TEXT("b"),TEXT("c"),TEXT("d"),TEXT("e")};
 const int32 I=int32(O)-int32(EOutcome::B);
 return I>=0&&I<4?S47WeekPost::Key(Ways[I],Night):FString();
}
TArray<FString> FS47WeekCasePost::AllWords()
{
 TArray<FString> All;
 for(const TCHAR* T:S47WeekPost::HookLines)All.Add(T);
 All.Add(S47WeekPost::HookSlipWords);All.Add(S47WeekPost::NightCall);All.Add(S47WeekPost::NightDesk);All.Add(S47WeekPost::MorningSlipAOld);All.Add(S47WeekPost::FindingAOld);All.Add(S47WeekPost::MorningSlipANew);All.Add(S47WeekPost::FindingANew);
 for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})All.Append(MorningLines(O));
 All.Append(HelpLines());
 All.Add(S47WeekPost::HailFirst);All.Add(S47WeekPost::HailAgain);All.Add(S47WeekPost::HailGiveUp);
 All.Add(S47WeekPost::NightText(TEXT("The gas station"),true));
 All.Add(S47WeekPost::NightText(TEXT("The souvenir shop"),false));
 All.Add(PadText(true));All.Add(PadText(false));All.Add(S47WeekPost::PadToast);All.Add(S47WeekPost::NightToast);All.Add(S47WeekPost::KnockThoughtOld);All.Add(S47WeekPost::KnockThought());
 for(const TCHAR* T:S47WeekPost::MorningAOld)All.Add(T);All.Add(FString(S47WeekPost::PadRecordOld)+S47WeekPost::PadPhone);
 for(const EOutcome O:{EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})All.Add(TraceText(O)); // TOM-1127-02 (s47.case.Endings2)
 return All;
}

// ---------------------------------------------------------------- F10
bool FS47WeekCasePost::DevStart(FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 // The first of the four who is away, as FS47Predecessor::LateAway has it, so that F10's Go stands you at the same place.
 FPost Use;
 if(F->Townsfolk)
  for(const FString& Who:FS47Townsfolk::People())if(F->Townsfolk->Away(Who)){Use.Who=Who;Use.Place=FS47Townsfolk::WorksAt(Who);Use.Gone=F->Townsfolk->GoneDay(Who);Use.Back=F->Townsfolk->BackDay(Who);break;}
 if(Use.Who.IsEmpty()){Why=TEXT("nobody is gone from a post: set up the empty post first");return false;}
 if(!bDevBefore){DevBefore=S;DevPost=Post;bDevBefore=true;}
 Clean(TEXT("F10 start"));
 HookSince=-1;
 Post=Use;
 S=FS47WeekCase::FState();S.Phase=EPhase::Night;S.bForced=true;S.bDaleHook=S.bSlip=S.bNightCall=true;
 S.CaseNight=FS47FreeformSession::NightOf(F->Clock());Post.Night=S.CaseNight;
 Why=FString::Printf(TEXT("waiting at %s: walk up to it"),*PlaceTitle());
 UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: F10 start, night %d at %s"),S.CaseNight,*Post.Place);
 return true;
}
void FS47WeekCasePost::DevStop()
{
 Clean(TEXT("F10 stop"));
 DaleLines.Reset();DaleOwns=EDale::None;HookSince=-1;
 if(bDevBefore){S=DevBefore;Post=DevPost;}else S=FS47WeekCase::FState();
 if(HoldsGround())S.Phase=EPhase::Night;
 bDevBefore=false;
 UE_LOG(LogS47WeekPost,Display,TEXT("S47: week three case: F10 stop: %s"),*StateText());
}

// ---------------------------------------------------------------- self-test
bool FS47WeekCasePost::SelfTest(TArray<FString>& Lines)
{
 using FState=FS47WeekCase::FState;using FIn=FS47WeekCase::FIn;using FOut=FS47WeekCase::FOut;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s week three case: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The plan: inside nights 16 to 21, after the day they went, never on week three's big night and two clear of it, over 500 seeds.
 {
  bool bIn=true,bAfter=true,bOff=true,bClear=true,bSame=true,bAway=true,bShift=true;int32 Planned=0;
  for(int32 Seed=1;Seed<=500;++Seed)
  {
   const FS47Happenings::FBigPlan B=FS47Happenings::BigPlanAt(Seed,BigRound,{});
   // The round may be pushed later by the one before it (its days after): try both the drawn night and a pushed one.
   for(const int32 Big:{B.Night,FS47Happenings::BigRoundNight(B.Night,BigRound,14)})
    for(int32 Gone=FS47Predecessor::PostFrom;Gone<=FS47Predecessor::PostUntil;++Gone)
     for(const FString& Who:FS47Townsfolk::People())
     {
      // Back as FS47Townsfolk::Vanish sets it: the case is a night they are still away, all of it.
      const int32 Back=Gone+FS47Townsfolk::DaysAway(Seed,Who,Gone);
      const int32 N=PlanNight(Seed,Gone,Back,Big);
      // None only when the one night they are away is the big night's.
      const int32 Lo=FMath::Max(FirstNight,Gone+1),Hi=FMath::Min(LastNight,Back-1);
      if(N<=0){bIn&=Lo==Hi&&Lo==Big;continue;}
      bool bAnyClear=false;for(int32 K=Lo;K<=Hi;++K)bAnyClear|=FMath::Abs(K-Big)>=BigClear;
      ++Planned;
      bIn&=N>=FirstNight&&N<=LastNight;bAfter&=N>Gone;bOff&=N!=Big;bAway&=N<Back;
      bClear&=!bAnyClear||FMath::Abs(N-Big)>=BigClear;
      bSame&=N==PlanNight(Seed,Gone,Back,Big);
      // A big night that moves onto it later: the shift is to a night still in the window, still away, never on it.
      const int32 Moved=PlanNight(Seed,Gone,Back,N,Gone+1);
      bShift&=Moved==0||(Moved!=N&&Moved>=FirstNight&&Moved<=LastNight&&Moved<Back);
     }
  }
  Check(bIn&&Planned>0,TEXT("over 500 seeds the case night always falls in nights 16 to 21"));
  Check(bAfter,TEXT("the case night is always after the day they went"));
  Check(bOff&&bClear,TEXT("never on week three's big night, and two nights clear of it whenever their days away allow"));
  Check(bAway,TEXT("over 500 seeds the one who went is still away on the case night"));
  Check(bShift&&PlanNight(3,18,20,0)==19&&PlanNight(3,18,19,0)==0,TEXT("a big night moving onto it shifts it inside the window, and no night left before they are back means no case"));
  Check(bSame,TEXT("the same seed plans the same night"));
  Check(PlanNight(9,0,0,17)==0&&!Counts(14)&&!Counts(21)&&Counts(15)&&Counts(20),TEXT("only someone gone from a post on days 15 to 20 makes the case"));
 }
 // The hours come from the tiers: arrival from the glimpse hour, the call half an hour before; the breach only where a full meeting may be.
 {
  const FS47WeekCase::FPlan P=PlanFor(7,18);
  bool bArrive=true;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   const FS47WeekCase::FPlan Q=PlanFor(Seed,18);
   bArrive&=Q.ArriveAt>=S47NightTiers::GlimpseHour(18)&&Q.CallAt<Q.ArriveAt&&Q.CallUntil>Q.CallAt&&Q.ArriveAt+Q.Phase1Auto*UsualRate/3600.>=FS47WeekCase::AfterStory-1e-6;
  }
  Check(bArrive,TEXT("arrival never before the glimpse hour, late enough that phase one's own wait ends after Story's minute, the call before it"));
  bool bTier=true;
  for(double H=P.ArriveAt;H<29.;H+=1./60.)if(TierLets(H,14.67,P,18))
   bTier&=S47NightTiers::Allows(ES47Allowed::Full,FMath::Fmod(H+P.Phase2Len*14.67/3600.,24.),18);
  Check(bTier&&!TierLets(24.1,14.67,P,18)&&TierLets(26.5,14.67,P,18),TEXT("phase two begins only when its breach lands in the full tier"));
 }
 // The same steps as the shed: hook the morning before, the case's day, the slip that evening, the call, arrival, the three phases.
 {
  const int32 Night=18;const FS47WeekCase::FPlan P=PlanFor(3,Night);const int32 Anchor=AnchorFor(Night,17);
  const auto At=[Anchor](int32 N,double H){FIn In;In.Night=N;In.Hour=H;In.BigNight=Anchor;In.Rate=14.67;In.Dt=0;return In;};
  FState S;
  FOut O=FS47WeekCase::StepState(S,P,At(17,9.));
  const bool bHook=O.bDaleHook&&S.Phase==EPhase::Hook&&S.CaseNight==Night;S.bDaleHook=true;
  O=FS47WeekCase::StepState(S,P,At(18,9.));const bool bDay=S.Phase==EPhase::Day;
  O=FS47WeekCase::StepState(S,P,At(18,20.));const bool bSlip=O.bSlip;S.bSlip=true;
  O=FS47WeekCase::StepState(S,P,At(18,P.CallAt+.01));const bool bNight=S.Phase==EPhase::Night;
  O=FS47WeekCase::StepState(S,P,At(18,P.CallAt+.02));const bool bCall=O.bNightCall;S.bNightCall=true;
  FIn Early=At(18,P.ArriveAt-.05);Early.bAtFarm=true;O=FS47WeekCase::StepState(S,P,Early);const bool bWaits=!O.bBegan;
  FIn Arrive=At(18,P.ArriveAt+.05);Arrive.bAtFarm=true;Arrive.bTierOk=TierLets(Arrive.Hour,14.67,P,Night);O=FS47WeekCase::StepState(S,P,Arrive);
  const bool bBegan=O.bBegan&&S.Phase==EPhase::Phase1;
  Check(bHook&&bDay&&bSlip&&bNight&&bCall&&bWaits&&bBegan,TEXT("hook the morning before, its day, the evening slip, the call, arrival from the glimpse hour"));
  // Phase one, a few minutes from an arrival on time, then phase two, the breach and the search, through the shed's machine.
  FIn Run=Arrive;Run.Dt=1;FOut Any;double Took=0;
  for(int32 T=0;T<1400&&S.Phase==EPhase::Phase1;++T)
  {
   Run.Hour+=Run.Rate/3600.;Run.bTierOk=TierLets(Run.Hour,Run.Rate,P,Night);
   Took=S.Age;O=FS47WeekCase::StepState(S,P,Run);Any.bEscalated|=O.bEscalated;
  }
  const bool bTwo=Any.bEscalated&&S.Phase==EPhase::Phase2&&Took<=P.Phase1Auto+60.&&S47NightTiers::Allows(ES47Allowed::Full,FMath::Fmod(Run.Hour+P.Phase2Len*Run.Rate/3600.,24.),Night);
  // The tiers alone hold phase one (past its wait and Story's minute): not yet, then at once.
  FState Tq;Tq.Phase=EPhase::Phase1;Tq.CaseNight=Night;Tq.Age=P.Phase1Auto+5;FIn Ti=At(Night,27.);Ti.bAtFarm=true;Ti.Dt=1;Ti.bTierOk=false;
  FS47WeekCase::StepState(Tq,P,Ti);const bool bTierHeld=Tq.Phase==EPhase::Phase1&&Tq.bHeldForStory;
  Ti.bTierOk=true;FS47WeekCase::StepState(Tq,P,Ti);
  Check(bTierHeld&&Tq.Phase==EPhase::Phase2,TEXT("phase one waits while the tiers say no, and goes on when they say yes"));
  for(int32 T=0;T<200&&S.Phase==EPhase::Phase2;++T){Run.Hour+=Run.Rate/3600.;O=FS47WeekCase::StepState(S,P,Run);Any.bBreach|=O.bBreach;}
  const bool bThree=Any.bBreach&&S.Phase==EPhase::Phase3&&S47NightTiers::Allows(ES47Allowed::Full,FMath::Fmod(Run.Hour,24.),Night);
  FIn Car=Run;Car.bAtFarm=false;Car.bDriving=true;O=FS47WeekCase::StepState(S,P,Car);
  const bool bC=S.Outcome==EOutcome::C&&S.bSettled&&O.bOver;
  FIn Saro=At(19,10.);Saro.bAtSaro=true;O=FS47WeekCase::StepState(S,P,Saro);const bool bMorning=O.bMorning;
  S.bMorning=true;O=FS47WeekCase::StepState(S,P,Saro);
  Check(bTwo,TEXT("arriving on time, phase two comes after phase one's own few minutes, its breach in the full tier"));
  Check(bThree&&bC&&bMorning&&S.Phase==EPhase::Done,TEXT("the breach in the full tier, away in the truck is C, its morning at the station, then done"));
  // A: never came.
  FState A;A.Phase=EPhase::Night;A.CaseNight=Night;A.bNightCall=true;
  FS47WeekCase::StepState(A,P,At(18,FS47WeekCase::ArriveBy));
  O=FS47WeekCase::StepState(A,P,At(19,8.6));
  Check(A.Outcome==EOutcome::A&&O.bMorning,TEXT("A: not there by four, let be, its morning the next day"));
 }
 // Old saves: none past night 21 get it; a save without the case planned before the vanishing is untouched; the record keys and lines.
 {
  FState S;FPost P;LoadState(nullptr,S,P);
  Check(S.Phase==EPhase::Hook&&P.Who.IsEmpty()&&!SaveState(S,P).IsValid(),TEXT("an older save has none and writes none until someone has gone"));
  bool bNone=true;
  for(int32 Night=LastNight+1;Night<=30;++Night)
   for(int32 Gone=FS47Predecessor::PostFrom;Gone<=FS47Predecessor::PostUntil;++Gone)
   {
    const int32 N=PlanNight(5,Gone,Gone+3,17);
    FState T;FIn In;In.Night=Night;In.Hour=10;In.BigNight=AnchorFor(N,Night);
    FS47WeekCase::StepState(T,PlanFor(5,N),In);
    bNone&=T.Phase==EPhase::Done;
    FState U;FIn Nobody;Nobody.Night=Night;Nobody.Hour=10;Nobody.BigNight=AnchorFor(0,Night);
    FS47WeekCase::StepState(U,PlanFor(5,0),Nobody);
    bNone&=U.Phase==EPhase::Done;
   }
  Check(bNone&&AnchorFor(0,LastNight+1)<0&&AnchorFor(0,17)==0,TEXT("a save already past night 21 never gets the case, with or without someone gone"));
  FState G;G.Phase=EPhase::Phase2;G.CaseNight=19;FPost W;W.Who=TEXT("attendant");W.Place=TEXT("gas");W.Gone=16;W.Night=19;
  FState LG;FPost LW;LoadState(SaveState(G,W),LG,LW);
  Check(LG.Phase==EPhase::Night&&LW.Who==W.Who&&LW.Place==TEXT("gas")&&LW.Gone==16&&LW.Night==19,TEXT("saved on the ground it is the night waiting again, with who went, when and where"));
  FState Dn;Dn.Phase=EPhase::Done;FPost None;FState LD;FPost LN;LoadState(SaveState(Dn,None),LD,LN);
  Check(LD.Phase==EPhase::Done,TEXT("done with nobody is kept done"));
  const FString K=S47WeekPost::Key(TEXT("pad"),19);
  Check(FS47FreeformCases::LineForFinding(K)==FS47FreeformCases::LandLine&&!FS47Happenings::IsNightFinding(K),TEXT("what it leaves is a lead on the land, not a night record"));
 }
 // Who holds what: on the ground holds (Holds, the rest refused in its words), the Night phase holds the place's night, Out and Done
 // let go; weekPost is a listed save key.
 {
  FS47WeekCasePost C(nullptr);
  C.S.Phase=EPhase::Phase2;const bool bGround=C.HoldsGround()&&!C.HoldsPlace();
  C.S.Phase=EPhase::Night;const bool bNightHeld=!C.HoldsGround()&&C.HoldsPlace();
  C.S.Phase=EPhase::Out;const bool bOut=!C.HoldsGround()&&!C.HoldsPlace();
  C.S.Phase=EPhase::Done;const bool bDone=!C.HoldsGround()&&!C.HoldsPlace();
  Check(bGround&&bNightHeld&&bOut&&bDone,TEXT("on the ground it holds the ground, from the call the night, and both let go when it is over"));
  Check(!Holds(nullptr)&&!HoldsPlace(nullptr)&&!FS47WeekCase::Holds(nullptr)&&FS47WeekCase::RestBlockOf(nullptr).IsEmpty()
   &&FS47WeekCase::RestBlockText(true).Contains(TEXT("place"))&&FS47WeekCase::RestBlockText(false).Contains(TEXT("shed")),TEXT("with no game nothing is held; the rest refused names this case's place, not the shed"));
  Check(FS47FreeformSession::ListedSaveKeys().Contains(TEXT("weekPost")),TEXT("weekPost is on the listed save keys"));
  Check(PadText(true).Contains(TEXT("rings"))&&!PadText(false).Contains(TEXT("rings"))&&!PadText(false).Contains(TEXT("phone"))&&PadText(false).Contains(TEXT("radio")),TEXT("the pad's words follow the place's own line"));
  // TOM-1127-02 (s47.case.Endings2): B to E each leave a record of their own, a lead on the land like A's, never a night record,
  // and none of their keys is A's, the night's or the pad's
  bool bTraces=TraceText(EOutcome::A).IsEmpty()&&TraceText(EOutcome::None).IsEmpty()&&TraceKey(EOutcome::A,18).IsEmpty();
  TSet<FString> Keys;Keys.Add(S47WeekPost::Key(TEXT("a"),18));Keys.Add(S47WeekPost::Key(TEXT("night"),18));Keys.Add(S47WeekPost::Key(TEXT("pad"),18));
  TSet<FString> Texts;
  for(const EOutcome O:{EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   const FString K=TraceKey(O,18);
   bTraces&=!TraceText(O).IsEmpty()&&!Keys.Contains(K)&&FS47FreeformCases::LineForFinding(K)==FS47FreeformCases::LandLine&&!FS47Happenings::IsNightFinding(K);
   Keys.Add(K);Texts.Add(TraceText(O));
  }
  Check(bTraces&&Texts.Num()==4,TEXT("ways out B to E each leave a record of their own the morning after, a lead on the land (s47.case.Endings2)"));
 }
 // Phase/state invariants, TierLets/PlanFor bounds, DevStart/DevStop guards, and Hook night-shift reset.
 {
  const FS47WeekCase::FPlan PT=PlanFor(7,18);
  const double BreachedAt=FMath::Min(PT.ArriveAt+FMath::Clamp(PT.Phase2Len,30.,150.)*UsualRate/3600.,31.9);
  Check(PT.ArriveAt>=S47NightTiers::GlimpseHour(18)&&FMath::IsNearlyEqual(PT.CallAt,PT.ArriveAt-.5)&&FMath::IsNearlyEqual(PT.CallUntil,PT.ArriveAt+.5)
   &&PT.Phase1Auto>=270.&&PT.Phase1Auto<=330.&&PT.Phase2Len>=80.&&PT.Phase2Len<=100.
   &&TierLets(PT.ArriveAt,UsualRate,PT,18)==S47NightTiers::Allows(ES47Allowed::Full,S47WeekPost::DayHour(BreachedAt),18),
   TEXT("post plan hours, phase lengths, and TierLets agree with the night tiers"));

  FS47WeekCasePost Dev(nullptr);
  bool bPhases=true;
  for(const EPhase Ph:{EPhase::Hook,EPhase::Day,EPhase::Night,EPhase::Phase1,EPhase::Phase2,EPhase::Phase3,EPhase::Out,EPhase::Done})
  {
   Dev.S=FState();Dev.S.Phase=Ph;Dev.S.CaseNight=18;Dev.S.bSettled=(Ph==EPhase::Out);
   const bool bWantGround=(Ph==EPhase::Phase1||Ph==EPhase::Phase2||Ph==EPhase::Phase3);
   const bool bWantPlace=(Ph==EPhase::Night);
   const bool bWantNight=(Ph==EPhase::Day||Ph==EPhase::Night||Ph==EPhase::Phase1||Ph==EPhase::Phase2||Ph==EPhase::Phase3);
   bPhases&=Dev.HoldsGround()==bWantGround&&Dev.HoldsPlace()==bWantPlace&&Dev.NightHolds(18,26.5)==bWantNight;
   if(Ph==EPhase::Day)bPhases&=!Dev.NightHolds(18,18.);
   if(Ph==EPhase::Out){Dev.S.bSettled=false;bPhases&=Dev.NightHolds(18,26.5);}
  }
  FString WhyNull;
  Dev.S=FState();Dev.S.Phase=EPhase::Phase1;Dev.S.CaseNight=18;
  const bool bRefusesNull=!Dev.DevStart(WhyNull)&&!WhyNull.IsEmpty();
  Dev.DevBefore=FState();Dev.DevBefore.Phase=EPhase::Phase2;Dev.DevBefore.CaseNight=17;
  Dev.DevPost=FPost();Dev.DevPost.Who=TEXT("attendant");Dev.DevPost.Place=TEXT("gas");Dev.DevPost.Gone=16;Dev.DevPost.Night=17;
  Dev.bDevBefore=true;
  Dev.S.Phase=EPhase::Phase3;Dev.S.CaseNight=18;Dev.Post=FPost();Dev.Post.Night=18;Dev.HookSince=12.;
  Dev.DevStop();
  const bool bRestored=Dev.Phase()==EPhase::Night&&Dev.S.CaseNight==17&&Dev.Post.Night==17&&Dev.Post.Who==TEXT("attendant")&&Dev.HookSince<0&&!Dev.bDevBefore;

  FS47WeekCasePost Shift(nullptr);
  Shift.Post.Who=TEXT("attendant");Shift.Post.Place=TEXT("gas");Shift.Post.Gone=17;Shift.Post.Back=21;Shift.Post.Night=18;
  Shift.S.Phase=EPhase::Hook;Shift.S.CaseNight=18;Shift.S.bDaleHook=true;Shift.S.bSlip=true;Shift.S.bNightCall=true;Shift.HookSince=25.;
  const int32 Moved=PlanNight(3,Shift.Post.Gone,Shift.Post.Back,18,17+1);
  S47WeekPost::ResetHookShift(Shift.S,Shift.Post,Shift.HookSince,Moved);
  FIn AtMoved;AtMoved.Night=Moved-1;AtMoved.Hour=9.;AtMoved.BigNight=AnchorFor(Moved,Moved-1);AtMoved.Rate=14.67;AtMoved.Dt=0;
  const FOut HookMoved=FS47WeekCase::StepState(Shift.S,PlanFor(3,Moved),AtMoved);
  const bool bHookReset=Moved!=18&&Moved>=FirstNight&&Moved<=LastNight&&Shift.Post.Night==Moved&&Shift.S.CaseNight==Moved
   &&Shift.S.Phase==EPhase::Hook&&!Shift.S.bDaleHook&&!Shift.S.bSlip&&!Shift.S.bNightCall&&Shift.HookSince<0&&HookMoved.bDaleHook;
  Check(bPhases&&bRefusesNull&&bRestored&&bHookReset,
   TEXT("all post phases keep hold/night invariants, DevStart refuses without Freeform, DevStop restores prior state, and Hook night shifts reset hook/slip flags"));
 }
 // CASE-SHOT-20261204 (N-11) / PLAN-CHECK-2: Week 3 breach camera grab aim, per-case book tag, and reduced-motion / driving gates.
 {
  const FVector Shot=S47WeekPost::DoorShotAt(FVector(10.,0.,20.));
  S47CaseShot::FBook Book;
  const bool bTag=FCString::Strcmp(S47WeekPost::ShotTag,TEXT("post"))==0&&S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Door,18,S47WeekPost::ShotTag);
  S47CaseShot::Use(Book,S47CaseShot::EKind::Door,18,S47WeekPost::ShotTag);
  const bool bOnce=!S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Door,18,S47WeekPost::ShotTag)&&S47CaseShot::FreeFor(Book,S47CaseShot::EKind::Door,18,TEXT("shed"));
  S47CaseShot::FIn Clear;Clear.DistM=12.;
  const TCHAR* Why=TEXT("");
  const bool bClear=S47CaseShot::Decide(Clear,Why);
  S47CaseShot::FIn Reduced=Clear;Reduced.bHeadMotion=false;
  const bool bReduced=!S47CaseShot::Decide(Reduced,Why);
  S47CaseShot::FIn NoMoments=Clear;NoMoments.bMoments=false;
  const bool bNoMoments=!S47CaseShot::Decide(NoMoments,Why);
  S47CaseShot::FIn Driving=Clear;Driving.bDriving=true;
  const bool bDriving=!S47CaseShot::Decide(Driving,Why);
  const bool bSafeNull=!S47CaseShot::Offer(nullptr,S47CaseShot::EKind::Door,Shot,18,S47WeekPost::ShotTag);
  Check(Shot.Equals(FVector(10.,1.2,20.))&&bTag&&bOnce&&bClear&&bReduced&&bNoMoments&&bDriving&&bSafeNull,
   TEXT("week three case shot aims 1.2 m above the door, keeps its own post book once per night, and gates on reduced motion, camera moments, and driving"));
 }
 // The words: clean, no names, no brands, no Story's number or clock, and nothing of what it is before it.
 {
  FString Bad;
  for(const FString& T:AllWords())
   if(!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("47"))||T.Contains(TEXT("8:15"))||T.Contains(TEXT("20:15"))||T.Contains(TEXT("Reyes"))||T.Contains(TEXT("Dale")))Bad+=T.Left(48)+TEXT(" / ");
  Check(Bad.IsEmpty(),TEXT("every line is clean ")+Bad);
  bool bNoWhat=true;
  for(const TCHAR* T:{S47WeekPost::HookLines[0],S47WeekPost::HookLines[1],S47WeekPost::HookSlipWords,S47WeekPost::NightCall})
  {const FString L=FString(T).ToLower();for(const TCHAR* W:{TEXT("creature"),TEXT("monster"),TEXT("knock"),TEXT("glass"),TEXT("taken"),TEXT("breaks"),TEXT("inside")})bNoWhat&=!L.Contains(W);}
  Check(bNoWhat,TEXT("the hook says where and when, never what"));
 }
 return OK;
}
