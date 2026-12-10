#include "S47WeekCase.h"
#include "S47FieldOutcome.h"
#include "S47CaseEndBeat.h"
#include "S47TextFix.h"
#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47Drive.h"
#include "S47FarmBuildings.h"
#include "S47FarmHides.h"
#include "S47FarmSite.h"
#include "S47FarmShedDoor.h"
#include "S47FarmWorld.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47LoudSlots.h"
#include "S47NightTally.h"
#include "S47Main.h"
#include "S47MessageQueue.h"
#include "S47NightRhythm.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Rhythm.h"
#include "S47ForcedGlance.h"
#include "S47TruckVisited.h"
#include "S47CaseShot.h"
#include "S47SaroAnchors.h"
#include "S47AnchorActs.h"
#include "S47MissedPrints.h" // MISSED-PRINTS-20261205
#include "S47GateLight.h"
#include "S47TownAnchors.h"
#include "S47Script.h"
#include "S47ShedGlow.h"
#include "S47ShedSound.h"
#include "S47ScriptPlayer.h"
#include "S47Taken.h"
#include "S47Tension.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Attention.h"
#include "S47Docs.h"
#include "S47Story.h"
#include "S47SpineWeek1.h"
#include "S47Audio.h"
#include "S47ArrayShot.h"
#include "S47Glance.h"
#include "CoreGlobals.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekCase,Log,All);

// WEEKLY-CASE-20261109, patch 1: the owner, the gate and way out A; patch 2: the shed's door, its light and its sounds, driven by the
// phases here (StepShed), and put away by every way out (OnClean). See S47WeekCase.h. Dale's lines go over the walkie as the big
// night's do (S47BigNight.cpp, StepBigAfter): "DALE: " and his words, one at a time; with no set to hear them, a slip by the phone at
// SARO. Never 47, never 08:15 or 20:15, nothing of Story's far side (S47Hap::Clean and S47Script::LintText, the self-test).
namespace S47Hap
{
 bool Clean(const FString& Text);
 bool Concluding(const FString& Text);
 FString ClockText(double Clock);
 double Bearing(double Az);
}
namespace S47Week
{
 constexpr uint32 SaltAuto=0x57454b31u,SaltLen=0x57454b32u,SaltRhythm=0x57454b33u;
 // Which of the farm's buildings is the feed shed (S47FarmBuildings::Sites: barn, house, machine shed, feed shed).
 constexpr int32 ShedSite=3;
 const TCHAR* const Farm=TEXT("the Alderete place");
 // The morning after the big night: one more thing, after his own. Where and when, never what.
 // CRIT9-20261109: the case is the night after next (CaseNightFor): his words say tomorrow night, not tonight.
 const TCHAR* const HookLines[]={
  TEXT("One more thing. Since the dishes went over by themselves, something on the bearing past the Alderete place is chewing my signal."),
  TEXT("The last nights, a little after two, for a few minutes. Tomorrow night, I think. Where and when I can tell you. What, I cannot. Out.")};
 // D45-20261110: the slip is paper (no clip says it), so it reads as a note now, not a riddle; Dale stays stiff, no contractions.
 const TCHAR* const HookPrep=TEXT("Have a look at the feed shed in daylight. The one with the chain.");
 const TCHAR* const HookSlipWordsOld=TEXT("\"Something out past the Alderete place is chewing up my signal, a little after two in the morning. It will be back tomorrow night, I think. I can tell you where and when. I cannot tell you what it is. D.\"");
 // MANUS-20261129 (s47.text.Manus1): his stiff paper voice, as the week-three slip has it; how long, from his recorded line
 const TCHAR* const HookSlipWordsNew=TEXT("\"Something past the Alderete place is chewing up my signal, a little after two in the morning, for a few minutes. Tomorrow night again, I think. Where and when, yes. What, no. D.\"");
 inline const TCHAR* HookSlipWords(){return S47Manus1(HookSlipWordsNew,HookSlipWordsOld);}
 // Under the big night's slip when there is one, else a slip of its own.
 FString HookSlip(bool bSecond,bool bPreparation=false)
 {
  FString Words=HookSlipWords();
  // MANUS-20261129: which shed and by when (the notebook's 18:00), for one who only has the slip
  if(bPreparation)Words.ReplaceInline(TEXT(" D.\""),S47Manus1On()?TEXT(" The feed shed, the one with the chain: try it in daylight, before six. D.\""):TEXT(" Check the feed shed in daylight. D.\""));
  return FString(bSecond?TEXT("A second slip under the first, the same hard hand: "):TEXT("A slip by the phone, in a hard square hand: "))+Words;
 }
 FS47WeekCase::FPlan PlanForNight(int32 Seed,int32 Night,bool bStorySchedule)
 {
  FS47WeekCase::FPlan P;
  P.Night=Night;P.bStorySchedule=bStorySchedule;
  const int32 N=FMath::Max(1,Night);
  P.Phase1Auto=270.+60.*double(FS47NightRhythm::Roll(Seed,N,SaltAuto));
  P.Phase2Len=80.+20.*double(FS47NightRhythm::Roll(Seed,N,SaltLen));
  P.Rhythm=FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,N,SaltRhythm)*4.f),0,3);
  return P;
 }
 const TCHAR* const NightCall=TEXT("It's there again. Same bearing.");
 const TCHAR* const NightDesk=TEXT("WALKIE / From the set on the desk, Dale's voice, flat: \"It's there again. Same bearing.\"");
 // Way out A: the morning after, he has heard. Sarcastic; no pay, nothing for Ward.
 const TCHAR* const MorningA[]={
  TEXT("Good morning. The Alderete feed shed. The door is lying in the yard in pieces, and it broke outward. From the inside."),
  TEXT("The padlock is still on its chain, still locked. And the floor in there has gone hard and shiny, like a pot out of the kiln."),
  TEXT("But you were busy, I am sure. Nobody pays for a door we did not look at. Out.")};
 const TCHAR* const MorningSlipA=TEXT("A slip by the phone, in a hard square hand: \"Alderete feed shed. Door broken OUTWARD. Padlock still locked. Floor gone like glaze. You were busy, I am sure. D.\"");
 const TCHAR* const FindingAOld=TEXT("The feed shed at the Alderete place, the morning after, as it was reported to SARO: the door broken outward from the inside, the padlock still locked on its chain, and the floor inside gone hard and glossy, like glaze. Nobody from the station was there.");
 // MANUS-20261129 (s47.text.Manus1): "from the inside" is the player's to draw; first person, as the other ways' records are
 const TCHAR* const FindingANew=TEXT("The Alderete feed shed, the morning after, as it was reported to SARO: the door broken outward, the padlock still locked on its chain, the floor inside gone hard and glossy, like glaze. I was not there.");
 inline const TCHAR* FindingA(){return S47Manus1(FindingANew,FindingAOld);}
 // Patch 3: during the case, his hail on the walkie; answered, the bearing, where to keep out of sight, and the engine.
 const TCHAR* const HailFirst=TEXT("SARO night. You are at the Alderete place, yes? Answer me.");
 const TCHAR* const HailAgain=TEXT("SARO night. Pick up. My needle is doing it again.");
 const TCHAR* const HailGiveUp=TEXT("Fine. Do not answer. Out.");
 const TCHAR* const HelpLines[]={
  TEXT("Listen. It is the small shed past the house, the one with the chain. My needle goes to it and stays there."),
  TEXT("If anything comes out of it, you are not standing in the open. The hay in the barn, under the tractor, behind the water tank, the ditch. Low, and no lamp."),
  TEXT("And the truck: one turn of the key, then you wait. Do not flood the engine. Out.")};
 // The morning after B to E, at SARO (A's is above): his words follow the way out.
 const TCHAR* const MorningB[]={
  TEXT("The Alderete feed shed. You were there, and you drove off before it broke. Smart, maybe."),
  TEXT("On my side a burst, a few minutes after you left. So now we have a sound, a log and a door lying in the yard. Somebody out there will write to us about it, you will see. Out.")};
 const TCHAR* const MorningC[]={
  TEXT("You stayed. You hid, and you drove when it let you. I did not think you had it in you."),
  TEXT("On the array the same minute as at that shed. Write down every minute of it, now, before you sleep. Out.")};
 const TCHAR* const MorningD[]={
  TEXT("Your truck is standing in the Alderete yard, and you walked home? At night? Out there?"),
  TEXT("Fetch it in daylight. It costs you the morning, and while you are there, you look at that shed. Out.")};
 const TCHAR* const MorningE[]={
  TEXT("Where were you? Hours, and nothing on the set. Your things are lying in the Alderete yard."),
  TEXT("No. Do not tell me. Not over the radio. Fetch them in daylight, and then we talk. Out.")};
 FString SlipOf(const TArray<FString>& Lines)
 {
  FString All=FString::Join(Lines,TEXT(" "));
  All.ReplaceInline(TEXT(" Out."),TEXT(""));
  return FString::Printf(TEXT("A slip by the phone, in a hard square hand: \"%s D.\""),*All);
 }
 FString FindingKey(int32 Night){return FString::Printf(TEXT("weekcase_shed_a_d%d"),Night);}
 // TOM-1127-02 / T13b (Tom 27 Nov: «Saker må få tydelig slutning»; s47.week.OutcomeTraces 1): B to E each leave a record to hold, as A
 // does (FindingA): what the player saw or has left of the night, in plain words; like A's, not a night record Ward counts.
 const TCHAR* const TraceB=TEXT("The Alderete feed shed in the mirror as I drove off: light under the door, and the door shaking on its hinges. The array logged a burst a few minutes after.");
 const TCHAR* const TraceCOld=TEXT("The array log for the night of the Alderete shed: a burst at the same minute the door broke. Same minute on the array, and I was there to hear it.");
 const TCHAR* const TraceCNew=TEXT("I was at the Alderete feed shed when the door broke. The array logged a burst in the same minute."); // MANUS-20261129: "same minute" once
 inline const TCHAR* TraceC(){return S47Manus1(TraceCNew,TraceCOld);}
 const TCHAR* const TraceD=TEXT("The Alderete yard by daylight: small bare prints round the shed and out to the fence, long toes, one behind the other. The door lies in the yard.");
 const TCHAR* const TraceE=TEXT("The Alderete yard by daylight: my things in the dirt by the shed, the door lying beside them, and hours of the night I cannot account for.");
 FString TraceKey(TCHAR Way,int32 Night){return FString::Printf(TEXT("weekcase_shed_%c_d%d"),Way,Night);}
 FString Dale(const FString& Text){return FString(TEXT("DALE"))+TEXT(": ")+Text;}
 // The night's pace (F10's natural night runs its minutes at speed), as the big night counts its own seconds.
 double Pace(const US47Main* M){return M&&M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;}
}

// A whole word in a lower-case line (the self-test's spoiler check).
static bool FS47WeekCaseLocalWord(const FString& L,const TCHAR* W)
{
 const int32 N=FCString::Strlen(W);
 for(int32 At=L.Find(W);At!=INDEX_NONE;At=L.Find(W,ESearchCase::IgnoreCase,ESearchDir::FromStart,At+1))
  if((At==0||!FChar::IsAlpha(L[At-1]))&&(At+N>=L.Len()||!FChar::IsAlpha(L[At+N])))return true;
 return false;
}

const TCHAR* FS47WeekCase::PhaseName(EPhase P)
{
 switch(P)
 {
  case EPhase::Hook:return TEXT("hook");case EPhase::Day:return TEXT("day");case EPhase::Night:return TEXT("night");
  case EPhase::Phase1:return TEXT("phase1");case EPhase::Phase2:return TEXT("phase2");case EPhase::Phase3:return TEXT("phase3");
  case EPhase::Out:return TEXT("out");default:return TEXT("done");
 }
}
const TCHAR* FS47WeekCase::OutcomeName(EOutcome O)
{
 switch(O){case EOutcome::A:return TEXT("A");case EOutcome::B:return TEXT("B");case EOutcome::C:return TEXT("C");case EOutcome::D:return TEXT("D");case EOutcome::E:return TEXT("E");default:return TEXT("none");}
}

// ---------------------------------------------------------------- the plan and the gate
FS47WeekCase::FPlan FS47WeekCase::PlanFor(int32 Seed,int32 BigNight)
{
 return S47Week::PlanForNight(Seed,CaseNightFor(BigNight),false);
}
FS47WeekCase::FPlan FS47WeekCase::PlanForState(int32 Seed,int32 BigNight,const FState& State,bool bStorySchedule)
{
 if(State.bForced)return PlanFor(Seed,State.CaseNight-2);
 // An unheard prediction can move. Once Dale has promised a night or that case has started, keep that date and its seed rolls.
 const bool bCommitted=State.CaseNight>0&&(State.bDaleHook||State.bDayPrepared||State.Phase!=EPhase::Hook);
 const int32 Night=bCommitted?State.CaseNight:bStorySchedule?StoryCaseNight:CaseNightFor(BigNight);
 return S47Week::PlanForNight(Seed,Night,bStorySchedule&&Night==StoryCaseNight);
}
bool FS47WeekCase::MayEscalate(double Hour,double InRate)
{
 const double R=FMath::Clamp(InRate,0.,600.);
 if(Hour>=AfterStory)return true;
 return Hour+EscalateMax*R/3600.<StoryFrom;
}

// N-28 (s47.week.ShedGroundAtPlace, s47.week.Phase1CapEscalates)
static TAutoConsoleVariable<int32> CvWeekShedGround(TEXT("s47.week.ShedGroundAtPlace"),1,TEXT("N-28: 1 the shed case (week case one) is held off only by a director event at the farm, as the church, post and field cases are by their own place. 0: any director event anywhere holds it."));
static TAutoConsoleVariable<int32> CvWeekP1CapEsc(TEXT("s47.week.Phase1CapEscalates"),1,TEXT("N-28: 1 phase one reaching its cap with the player still at the farm goes on to phase two, as the night's end does, not to B (drove off). 0: B as before."));
// Pure: does a director event hold the shed's ground? Event: the director has one; Place: its place id.
static bool ShedHeldByEvent(bool bEvent,const FString& Place)
{
 if(!bEvent)return false;
 return CvWeekShedGround.GetValueOnAnyThread()==0||Place==TEXT("farm");
}

// ---------------------------------------------------------------- the pure step
FS47WeekCase::FOut FS47WeekCase::StepState(FState& S,const FPlan& P,const FIn& In)
{
 FOut O;
 const auto To=[&](EPhase Next,const TCHAR* Why){S.Phase=Next;S.Age=0;O.Why=Why;};
 const auto Over=[&](EOutcome Out,bool bSettled,const TCHAR* Why){S.Outcome=Out;S.bSettled=bSettled;O.bOver=true;O.bSettled=bSettled;S.bHeldForStory=false;if(!S.bDoorBroken){S.bDoorBroken=true;S.DoorNight=S.CaseNight;}To(EPhase::Out,Why);};
 const double Dt=FMath::Max(0.,In.Dt);
 switch(S.Phase)
 {
 case EPhase::Hook:
 {
  if(S.bForced){To(EPhase::Night,TEXT("F10"));break;}
  const bool bHasSchedule=P.bStorySchedule||(S.CaseNight>0&&(S.bDaleHook||S.bDayPrepared));
  if(!bHasSchedule&&In.BigNight<0){To(EPhase::Done,TEXT("no big night in this game"));O.bDone=true;break;}
  if((!bHasSchedule&&In.BigNight==0)||!In.bLive)break;
  S.CaseNight=P.Night>0?P.Night:CaseNightFor(In.BigNight);
  // A game that comes in after its night (a save from before this case existed) does not make it up, as the big night does not.
  if(In.Night>S.CaseNight){To(EPhase::Done,TEXT("this game came in after its night"));O.bDone=true;break;}
  const int32 After=P.bStorySchedule?S.CaseNight-1:In.BigNight+1;
  if(In.Night==After&&In.Hour>=DaleHookAt&&In.Hour<DaleHookUntil&&!S.bDaleHook)O.bDaleHook=true;
  if(In.Night>=S.CaseNight)To(EPhase::Day,TEXT("the case's day"));
  break;
 }
 case EPhase::Day:
  if(!In.bLive&&!S.bForced)break;
  if(In.Night>S.CaseNight){Over(EOutcome::A,true,TEXT("its night slept through"));break;}
  // CRIT9-20261109: the bearing slip on the case's own evening (the night before, the farm has nothing yet).
  if(!S.bForced&&In.Night==S.CaseNight&&In.Hour>=SlipFrom&&In.Hour<SlipUntil&&!S.bSlip)O.bSlip=true;
  if(In.Night==S.CaseNight&&In.Hour>=P.CallAt)To(EPhase::Night,TEXT("ten to two"));
  break;
 case EPhase::Night:
 {
  if(!In.bLive&&!S.bForced)break;
  // CRIT9-20261109: too late is when phases one and two would no longer fit before the night's end (the case would end in B with
  // the player still at the door), not only four o'clock.
  const double Fits=(FMath::Max(Phase1Min,P.Phase1Auto)+FMath::Clamp(P.Phase2Len,30.,150.))*FMath::Clamp(In.Rate,0.,600.)/3600.;
  const bool bTooLate=!S.bForced&&(In.Hour>=ArriveBy||(In.Hour>=P.ArriveAt&&In.Hour+Fits>=LastHour));
  if(In.Night>S.CaseNight||bTooLate){Over(EOutcome::A,true,TEXT("never came: let be"));break;}
  if(!S.bForced&&!S.bNightCall&&In.Hour>=P.CallAt&&In.Hour<P.CallUntil)O.bNightCall=true;
  // Not on top of anything else on the ground: it waits for the ground to be free.
  if(In.bAtFarm&&!In.bTaken&&In.bGroundFree&&(S.bForced||In.Hour>=P.ArriveAt)){S.CaseAge=0;O.bBegan=true;To(EPhase::Phase1,TEXT("came to the farm"));}
  break;
 }
 case EPhase::Phase1:
 {
  S.Age+=Dt;S.CaseAge+=Dt;
  if(In.bTaken){Over(EOutcome::E,true,TEXT("taken"));break;}
  if(!In.bAtFarm){Over(EOutcome::B,true,TEXT("left before the breach"));break;}
  // The caps: the phase's, the whole case's and the night's.
  if(S.Age>=Phase1Cap||S.CaseAge>=CaseCap)
  {
   // N-28: the player is at the farm here (leaving was B above), so a cap is not driving off: it wants out, as at the night's end.
   if(CvWeekP1CapEsc.GetValueOnAnyThread()!=0){S.bHeldForStory=false;O.bEscalated=true;To(EPhase::Phase2,TEXT("cap: phase one ran out, the player still here: it wants out"));break;}
   Over(EOutcome::B,true,TEXT("cap: phase one ran out"));break;
  }
  // CRIT9-20261109: the night ending with the player still at the farm is not B (that is driving off): it wants out now. Past 02:41
  // by then, so Story's minute is behind it.
  if(!S.bForced&&In.Hour>=LastHour){S.bHeldForStory=false;O.bEscalated=true;To(EPhase::Phase2,TEXT("the night is ending: it wants out"));break;}
  const bool bReady=S.Age>=(In.bKnocked?Phase1Min:FMath::Max(Phase1Min,P.Phase1Auto));
  if(!bReady)break;
  if(!MayEscalate(In.Hour,In.Rate)||(!S.bForced&&!In.bTierOk)){S.bHeldForStory=true;break;}
  S.bHeldForStory=false;O.bEscalated=true;To(EPhase::Phase2,In.bKnocked?TEXT("knocked: it wants out"):TEXT("no knock: it wants out"));
  break;
 }
 case EPhase::Phase2:
  S.Age+=Dt;S.CaseAge+=Dt;
  if(In.bTaken){Over(EOutcome::E,true,TEXT("taken"));break;}
  if(!In.bAtFarm){Over(EOutcome::B,true,TEXT("left before the breach"));break;}
  if(S.Age>=FMath::Clamp(P.Phase2Len,30.,150.)||S.CaseAge>=CaseCap){O.bBreach=true;S.bDoorBroken=true;S.DoorNight=S.CaseNight;To(EPhase::Phase3,TEXT("the breach"));}
  break;
 case EPhase::Phase3:
  S.Age+=Dt;S.CaseAge+=Dt;
  if(In.bTaken){Over(EOutcome::E,true,TEXT("taken"));break;}
  if(!In.bAtFarm){Over(In.bDriving?EOutcome::C:EOutcome::D,true,In.bDriving?TEXT("hid and drove"):TEXT("got away on foot"));break;}
  // PLAN-CHECK-1 (patch 4, s47.week.Searcher): the searcher gave up and went back into the shed: the shed goes dark, the player still here.
  if(In.bSearchGaveUp){Over(EOutcome::C,false,TEXT("the searcher gave up: back into the shed"));break;}
  // The search gives up (patch 4: at ninety seconds or four looks; this is its cap): the shed goes dark, and the player is still here.
  if(S.Age>=Phase3Cap||S.CaseAge>=CaseCap){Over(EOutcome::C,false,TEXT("the search gave up"));}
  break;
 case EPhase::Out:
  S.Age+=Dt;
  if(!S.bSettled)
  {
   // Still at the farm after the search: how they leave says which way out it was; staying until the cap is hiding it out.
   if(In.bTaken){S.Outcome=EOutcome::E;S.bSettled=true;O.bSettled=true;}
   else if(!In.bAtFarm){S.Outcome=In.bDriving?EOutcome::C:EOutcome::D;S.bSettled=true;O.bSettled=true;}
   else if(S.Age>=OutCap){S.Outcome=EOutcome::C;S.bSettled=true;O.bSettled=true;}
   break;
  }
  if(S.bMorning){To(EPhase::Done,TEXT("its morning has come"));O.bDone=true;break;}
  // The wait for its morning has a cap too: two nights on, nobody at SARO to hear it, it is let go unsaid.
  if(In.Night>S.CaseNight+2){To(EPhase::Done,TEXT("its morning never came to SARO"));O.bDone=true;break;}
  // A: the morning after, from half past eight, wherever the player is (Dale on the walkie, or the slip at SARO). The rest: written
  // all together when the player is back at SARO (patch 5 gives them their records).
  if(S.Outcome==EOutcome::A?(In.Night>S.CaseNight&&In.Hour>=DaleHookAt):In.bAtSaro)O.bMorning=true;
  break;
 case EPhase::Done:
  break;
 }
 return O;
}
FS47WeekCase::EPhase FS47WeekCase::SavedPhase(const FState& S)
{
 if(S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2||S.Phase==EPhase::Phase3)return EPhase::Night;
 if(S.Phase==EPhase::Out&&!S.bSettled)return EPhase::Night;
 return S.Phase;
}
S47J::FObj FS47WeekCase::SaveState(const FState& S)
{
 if(S.Phase==EPhase::Hook&&S.CaseNight==0&&!S.bDaleHook&&!S.bSlip&&!S.bLogPrinted)return nullptr;
 auto O=S47J::New();
 const EPhase P=SavedPhase(S);
 S47J::Set(O,TEXT("phase"),PhaseName(P));
 S47J::Set(O,TEXT("night"),S.CaseNight);
 if(P==EPhase::Out||P==EPhase::Done)S47J::Set(O,TEXT("outcome"),OutcomeName(S.Outcome));
 if(S.bDaleHook)S47J::Set(O,TEXT("hook"),true);
 if(S.bDayPrepared)S47J::Set(O,TEXT("prep"),true);
 if(S.bSlip)S47J::Set(O,TEXT("slip"),true);
 // TOM-1127-22 (s47.spine.Week1b): night 4's 02:14 line
 if(S.bLogPrinted)S47J::Set(O,TEXT("log214"),true);
 if(S.bLogAtDesk)S47J::Set(O,TEXT("log214desk"),true);
 if(S.bLogRead)S47J::Set(O,TEXT("log214read"),true);
 if(S.bLogDrivesHeld)S47J::Set(O,TEXT("log214held"),true); // ANCHOR-SARO-MORE-20261203
 if(S.bNightCall)S47J::Set(O,TEXT("call"),true);
 if(S.bMorning)S47J::Set(O,TEXT("morning"),true);
 if(S.bForced)S47J::Set(O,TEXT("forced"),true);
 // The door broken out: only with a way out (out there nothing is saved, and Continue finds it locked again).
 if((P==EPhase::Out||P==EPhase::Done)&&S.bDoorBroken){S47J::Set(O,TEXT("door"),TEXT("broken"));S47J::Set(O,TEXT("doorNight"),S.DoorNight);}
 return O;
}
FS47WeekCase::FState FS47WeekCase::LoadState(const S47J::FObj& O)
{
 FState S;
 if(!O.IsValid())return S;
 const FString P=S47J::Str(O,TEXT("phase"));
 for(EPhase E:{EPhase::Hook,EPhase::Day,EPhase::Night,EPhase::Out,EPhase::Done})if(P==PhaseName(E))S.Phase=E;
 S.CaseNight=FMath::Clamp(S47J::Int(O,TEXT("night")),0,100000);
 const FString W=S47J::Str(O,TEXT("outcome"));
 for(EOutcome E:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})if(W==OutcomeName(E))S.Outcome=E;
 // An Out with no outcome is not a way out: the night is still waiting.
 if(S.Phase==EPhase::Out&&S.Outcome==EOutcome::None)S.Phase=EPhase::Night;
 S.bDaleHook=S47J::Bool(O,TEXT("hook"));S.bSlip=S47J::Bool(O,TEXT("slip"));S.bNightCall=S47J::Bool(O,TEXT("call"));
 S.bDayPrepared=S47J::Bool(O,TEXT("prep"));
 S.bLogPrinted=S47J::Bool(O,TEXT("log214"));S.bLogAtDesk=S.bLogPrinted&&S47J::Bool(O,TEXT("log214desk"));S.bLogRead=S.bLogPrinted&&S47J::Bool(O,TEXT("log214read"));
 S.bLogDrivesHeld=S.bLogPrinted&&S47J::Bool(O,TEXT("log214held")); // ANCHOR-SARO-MORE-20261203 (an older save has none)
 S.bMorning=S47J::Bool(O,TEXT("morning"));S.bForced=S47J::Bool(O,TEXT("forced"));
 S.bDoorBroken=(S.Phase==EPhase::Out||S.Phase==EPhase::Done)&&S47J::Str(O,TEXT("door"))==TEXT("broken");
 S.DoorNight=S.bDoorBroken?FMath::Clamp(S47J::Int(O,TEXT("doorNight")),0,100000):0;
 S.bSettled=true;
 return S;
}

FS47FarmShedDoor::EState FS47WeekCase::DoorFor(const FState& S,int32 Night,bool bStorySchedule)
{
 using ED=FS47FarmShedDoor::EState;
 if(S.bDoorBroken&&(S.Phase==EPhase::Phase3||S.Phase==EPhase::Out||S.Phase==EPhase::Done)&&Night<=S.DoorNight+BrokenNights)return ED::Broken;
 if(bStorySchedule&&S.Phase==EPhase::Hook&&Night==StoryCaseNight-1)return ED::Locked;
 if(S.Phase==EPhase::Day||S.Phase==EPhase::Night||S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2)return ED::Locked;
 return ED::Open;
}
FS47FarmShedDoor::EMood FS47WeekCase::MoodFor(EPhase P)
{
 return P==EPhase::Phase1?FS47FarmShedDoor::EMood::Rattle:P==EPhase::Phase2?FS47FarmShedDoor::EMood::Kicks:FS47FarmShedDoor::EMood::Still;
}

// ---------------------------------------------------------------- asked by everyone else
bool FS47WeekCase::Holds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 // WEEK3-CASE-20261117: the week-three case on the ground holds it the same way (S47WeekCasePost.h); the farm stays the shed's.
 // PLAN-CHECK-3 (s47.week.Case2): the week-two case at the church likewise (S47WeekCaseChurch.h).
 return F&&((F->WeekCase&&F->WeekCase->HoldsGround())||(F->WeekPost&&F->WeekPost->HoldsGround())||(F->WeekChurch&&F->WeekChurch->HoldsGround())||(F->WeekField&&F->WeekField->HoldsGround())); // (WEEK4-CASE-20261202: the antenna field too)
}
bool FS47WeekCase::HoldsFarm(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&F->WeekCase&&F->WeekCase->HoldsFarm();
}
bool FS47WeekCase::NightHoldsState(const FState& S,int32 Night,double Hour)
{
 switch(S.Phase)
 {
  case EPhase::Day: return S.CaseNight>0&&Night==S.CaseNight&&Hour>=SlipFrom;
  case EPhase::Night: case EPhase::Phase1: case EPhase::Phase2: case EPhase::Phase3: return true;
  case EPhase::Out: return !S.bSettled; // still at the place after the search: a taking would change the way out
  default: return false;
 }
}
bool FS47WeekCase::WeekCaseNightHolds(const US47Main* M)
{
 const FS47FreeformSession* F=M&&M->IsFreeform()&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F)return false;
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);const double Hour=FS47Happenings::NightHour(Clock);
 return (F->WeekCase&&F->WeekCase->NightHolds(Night,Hour))||(F->WeekPost&&F->WeekPost->NightHolds(Night,Hour))||(F->WeekChurch&&F->WeekChurch->NightHolds(Night,Hour))||(F->WeekField&&F->WeekField->NightHolds(Night,Hour));
}
FString FS47WeekCase::DangerOf(const US47Main* M){return Holds(M)?FString(TEXT("the week's case on the ground")):FString();}
FString FS47WeekCase::RestBlockOf(const US47Main* M)
{
 if(!Holds(M))return FString();
 const bool bPost=(M->Freeform->WeekPost&&M->Freeform->WeekPost->HoldsGround())||(M->Freeform->WeekChurch&&M->Freeform->WeekChurch->HoldsGround())||(M->Freeform->WeekField&&M->Freeform->WeekField->HoldsGround()); // (PLAN-CHECK-3: the church is "that place" too; WEEK4-CASE-20261202: and the field)
 return RestBlockText(bPost);
}
FString FS47WeekCase::RestBlockText(bool bPost){return FString(bPost?TEXT("Not now. Not with that place the way it is."):TEXT("Not now. Not with that shed the way it is."));}

FVector2D FS47WeekCase::ShedRoad()
{
 const TArray<S47FarmBuildings::FSite>& Sites=S47FarmBuildings::Sites();
 if(!Sites.IsValidIndex(S47Week::ShedSite))return FVector2D(84.5,206.5);
 return FVector2D(Sites[S47Week::ShedSite].X,Sites[S47Week::ShedSite].Z);
}
FVector FS47WeekCase::ShedDoor()
{
 const FVector2D R=ShedRoad();
 return S47FarmWorld::RoadToArea(TEXT("saro"),FVector(R.X,S47FarmWorld::FloorRoad(R.X,R.Y),R.Y));
}

// ---------------------------------------------------------------- in the game
FS47WeekCase::~FS47WeekCase(){Stop();}
void FS47WeekCase::Begin(const S47J::FObj& Saved)
{
 Stop();
 S=LoadState(Saved);
 bShedFresh=true;
 bDevBefore=false;DaleLines.Reset();DaleOwns=EDale::None;bDoorWaitSaid=false;LastClock=-1;TryIn=0;Paced=0;HookSince=-1;SaidIn=0;
 if(Saved.IsValid())UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: loaded %s"),*StateText());
}
void FS47WeekCase::Stop()
{
 Clean(TEXT("stop"));
 if(DoorObj)DoorObj->Stop();
 if(GlowObj)GlowObj->Stop();
 if(EndBeat)EndBeat->Stop();
}
S47J::FObj FS47WeekCase::Save() const{return SaveState(S);}
FString FS47WeekCase::StateText() const
{
 const FString Shed=FString::Printf(TEXT("; %s; %s"),DoorObj?*DoorObj->StateText():TEXT("door not drawn"),GlowObj?*GlowObj->StateText():TEXT("glow out"));
 return FString::Printf(TEXT("%s, night %d, outcome %s%s%s"),PhaseName(S.Phase),S.CaseNight,OutcomeName(S.Outcome),S.bForced?TEXT(", F10"):TEXT(""),S.bHeldForStory?TEXT(", waiting out Story's minute"):TEXT(""))+Shed
  +(EndBeat?TEXT("; ")+EndBeat->StateText():FString()) // TOM-1127-02 (s47.case.Endings2)
  +(S.Phase==EPhase::Phase3?TEXT("; ")+SearchText():FString()); // PLAN-CHECK-1 (patch 4)
}

FS47WeekCase::FIn FS47WeekCase::ReadIn(double Dt)
{
 FIn In;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 In.Night=FS47FreeformSession::NightOf(Clock);In.Hour=FS47Happenings::NightHour(Clock);
 const bool bHeld=F->Held()||M->ModalOpen();
 In.Dt=bHeld?0.:Dt*S47Week::Pace(M);
 // The clock's own rate, measured (a rest or a trip jumps it: those frames say nothing).
 if(LastClock>=0&&Dt>0&&!bHeld){const double R=(Clock-LastClock)/Dt;if(R>0&&R<900)Rate=FMath::Lerp(Rate,R,.1);}
 LastClock=Clock;In.Rate=Rate;
 In.BigNight=F->Happenings?F->Happenings->BigHappened():0;
 In.bLive=F->RulesLive()&&!F->InTutorial()&&!(M->Flow&&M->Flow->bDevRun);
 In.bDriving=M->World&&M->World->bDriving;
 if(M->Player&&M->Web&&M->Web->Area()==TEXT("saro"))
 {
  const FS47DriveController* D=In.bDriving&&M->World?M->World->CabDrive():nullptr;
  const FVector At=D?D->Pos:M->Player->Pos;
  In.bAtFarm=WithinSite(At);
 }
 // CRIT9-20261109: the ground as everyone else has it (its own Busy is only on the ground, so not yet ours here).
 {
  const FName Busy=M->Rhythm?M->Rhythm->ReadNow().Busy:NAME_None;
  In.bGroundFree=(Busy.IsNone()||Busy==FName(TEXT("week_case")))&&!(F->Director&&ShedHeldByEvent(F->Director->Busy(),F->Director->EventPlace()))&&!(F->Taken&&F->Taken->Busy())
   &&!(F->FarmSite&&F->FarmSite->VisitWantsGround())&&!(M->HighwayUfo&&M->HighwayUfo->Busy());
 }
 In.bAtSaro=FS47FieldRadio::InSaroBuilding(M);
 In.bTaken=F->Taken&&(F->Taken->Stage()==FS47Taken::EStage::Lift||F->Taken->Stage()==FS47Taken::EStage::Away);
 // Patch 2: knocked at the shed's door (its knock closed, whether or not anything answered).
 In.bKnocked=DoorObj.IsValid()&&DoorObj->Knocked();
 // Patch 3: something at the truck (patch 4's searcher, or the reserve), from the truck if she is in it, else from her.
 {
  const FS47DriveController* D=In.bDriving&&M->World?M->World->CabDrive():nullptr;
  const FVector From=D?D->Pos:M->Player?M->Player->Pos:ShedDoor();
  ReadSearcher(From,In.bSearcherNear,In.SearcherDist);
 }
 In.bSearchGaveUp=SearchGaveUp(); // PLAN-CHECK-1 (patch 4)
 return In;
}

FS47WeekCase::FPlan FS47WeekCase::CurrentPlan() const
{
 const auto& F=*M->Freeform;
 return PlanForState(F.Seed(),F.Happenings?F.Happenings->BigHappened():0,S,S47Tension::NightSpineOn());
}
bool FS47WeekCase::RestWindow(double& OpensAt,double& ClosesAt) const
{
 double Opens,Closes;
 if(DayPreparationOpen()&&!DayPrepared())Opens=Closes=DaleHookUntil;
 else if(NightArrivalOpen()){Opens=CurrentPlan().ArriveAt;Closes=ArriveBy;}
 else return false;
 const double Clock=M->Freeform->Clock();
 const double Base=Clock-FS47Happenings::NightHour(Clock)*3600.;
 OpensAt=Base+Opens*3600.;
 ClosesAt=Base+Closes*3600.;
 return true;
}
bool FS47WeekCase::DayPreparationOpen() const
{
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||M->Freeform->InTutorial()||S.Phase!=EPhase::Hook||S.bForced)return false;
 const double Clock=M->Freeform->Clock(),Hour=FS47Happenings::NightHour(Clock);
 return CurrentPlan().bStorySchedule&&FS47FreeformSession::NightOf(Clock)==StoryCaseNight-1&&Hour>=DaleHookAt&&Hour<DaleHookUntil;
}
bool FS47WeekCase::NightArrivalOpen() const
{
 if(!S47Tension::NightSpineOn()||!M||!M->Freeform||!M->Freeform->RulesLive()||M->Freeform->InTutorial()||S.bForced)return false;
 if(S.Phase!=EPhase::Hook&&S.Phase!=EPhase::Day&&S.Phase!=EPhase::Night)return false;
 const double Clock=M->Freeform->Clock(),Hour=FS47Happenings::NightHour(Clock);
 const FPlan P=CurrentPlan();
 return P.Night==FS47FreeformSession::NightOf(Clock)&&Hour<ArriveBy
  &&(P.bStorySchedule||S.bDaleHook||S.bSlip||Hour>=SlipFrom);
}

// TOM-1127-22 (s47.spine.Week1b, S47SpineWeek1.h): night 4, 02:14. The printer strikes one line by itself, the bearing to the shed; with
// the player in the building near that minute it is seen printing. Read at SARO (the toast and the record) until 19:00 on night 5.
double FS47WeekCase::ShedAz() const
{
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const FVector2D Shed=ShedRoad();
 return S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,Shed.X,Shed.Y));
}
void FS47WeekCase::StepArrayLog(const FPlan& P)
{
 auto* F=M->Freeform.Get();
 if(!S47SpineWeek1::On()||S.bForced||!F->RulesLive()||F->InTutorial()||(M->Flow&&M->Flow->bDevRun))return;
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double Hour=FS47Happenings::NightHour(Clock);
 const bool bInSaro=FS47FieldRadio::InSaroBuilding(M);
 // ANCHOR-SARO-MORE-20261203: the held drives run now (on night 4 only: a hold carried past it is dropped); saved again once they have
 if(S.bLogDrivesHeld&&(Night!=S47SpineWeek1::LogNight||!S47SaroAnchors::HoldDishAct(M,S47SaroAnchors::EDishAct::Drives0214))){S.bLogDrivesHeld=false;if(Night==S47SpineWeek1::LogNight)NudgeArray();M->RequestAutosave();}
 if(S47SpineWeek1::LogDue(true,P.bStorySchedule,P.Night,Night,Hour,S.bLogPrinted))
 {
  S.bLogPrinted=true;
  S.bLogAtDesk=bInSaro&&Hour<S47SpineWeek1::LogHour+S47SpineWeek1::LogDeskWithin;
  if(S.bLogAtDesk&&M->Audio&&M->Web)M->Audio->Play(TEXT("printer"),.8f,M->Web->PropLocation(TEXT("printer")));
  // TOM-1127-22: the line says the drives ran three seconds by themselves: they do, a printed line late (after a sleep or a Continue
  // past 02:14) turns nothing, as nobody was there to see it run.
  // ANCHOR-SARO-MORE-20261203 (s47.anchor.Saro): on the control room's Seat with the dishes out of view, the drives wait for the view
  // (S47SaroAnchors::HoldDishAct, at most 20 s); then they run as before (below, while held)
  if(Hour<S47SpineWeek1::LogHour+S47SpineWeek1::LogDeskWithin){if(S47SaroAnchors::HoldDishAct(M,S47SaroAnchors::EDishAct::Drives0214))S.bLogDrivesHeld=true;else NudgeArray();}
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: spine night 4: the 02:14 line printed at %s%s"),*S47Hap::ClockText(Clock),S.bLogAtDesk?TEXT(", the player at SARO"):TEXT(", nobody at the desk"));
  M->RequestAutosave();
 }
 if(!S.bLogPrinted||S.bLogRead||!bInSaro||!M->UI||M->ModalOpen()||!S47SpineWeek1::LogReadable(P.Night,Night,Hour))return;
 S.bLogRead=true;
 const double Az=ShedAz();
 M->UI->Toast(S47SpineWeek1::LogToast(Az,S.bLogAtDesk),10);
 const FString Key=S47SpineWeek1::LogKey();
 if(!F->HasFinding(Key))F->RecordEvidence(Key,S47SpineWeek1::LogRecord(Az,S.bLogAtDesk));
 CircleShed(); // the line's bearing pencilled on the map: none of the night's pointing-out, no printed slip
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: spine night 4: the 02:14 line read at %s, bearing %03d"),*S47Hap::ClockText(Clock),S47SpineWeek1::LogAz(Az));
 M->RequestAutosave();
}
void FS47WeekCase::NudgeArray()
{
 AS47Web* W=M&&M->Web?M->Web.Get():nullptr;
 if(!W||W->Area()!=TEXT("saro")||W->DishCount()<=0)return;
 // TOM-1127-22 review: never over the player's own pointing: not while the dishes slew to a command, nor with the array held on a job's source.
 const FS47FreeformSession* Fs=M->Freeform.Get();
 if(W->DishesMoving()||(Fs&&Fs->CurrentJob()&&Fs->AimOnTarget()))
 {
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: spine night 4: 02:14, the array is the player's (slewing or on a source): the drives left alone"));
  return;
 }
 const double ToAz=ShedAz();
 int32 Moved=0;
 for(int32 I=0;I<W->DishCount();++I)
 {
  if(!W->DishRemoteAvailable(I))continue; // only the dishes on remote (one taken to local by hand keeps where it was put)
  // A few degrees at the drives' slow speed, the elevation kept: the array's own sound hears any dish moving (FS47FreeformWorld::StepArraySound).
  if(W->PointDish(I,S47SpineWeek1::LogNudgeAz(W->DishAz(I),ToAz),W->DishEl(I),S47SpineWeek1::LogSlew))++Moved;
 }
 // Seen happen from the building: the view goes to the array from the control room's windows, elsewhere inside only the cue (as the
 // big night's turn, GLANCE-20261130). Only for a player there at 02:14 (S.bLogAtDesk), never for one asleep or away.
 if(Moved>0&&S.bLogAtDesk&&M->Player)
  FS47Glance::Of(M).Request(FS47ArrayShot::TARGET,ES47GlanceKind::ArrayTurn,TEXT("the 02:14 drives"),FS47ArrayShot::InControlRoom(M->Player->Pos));
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: spine night 4: the drives ran at 02:14, %d dishes a few degrees toward %03.0f"),Moved,ToAz);
}
void FS47WeekCase::CircleShed()
{
 auto* F=M->Freeform.Get();
 if(!F||!F->Places)return;
 const FVector2D Shed=ShedRoad();
 const double Clock=F->Clock();
 // Live until the case's last arrival hour on night 5 (ArriveBy).
 const double Until=(S47SpineWeek1::LogNight)*86400.+ArriveBy*3600.;
 if(F->Places->NoteCircle(FS47Places::NoteLog,S47Week::Farm,Shed.X,Shed.Y,Clock,F->Day(),6.,Until-Clock))
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: spine night 4: the 02:14 line's bearing circled on the map"));
}
FString FS47WeekCase::ArrayLogRow() const
{
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||M->Freeform->InTutorial()||S.bForced)return FString();
 const double Clock=M->Freeform->Clock();
 const FPlan P=CurrentPlan();
 return S47SpineWeek1::LogRow(S47SpineWeek1::On(),P.bStorySchedule,P.Night,FS47FreeformSession::NightOf(Clock),FS47Happenings::NightHour(Clock),S.bLogPrinted,S.bLogRead);
}
bool FS47WeekCase::ArrayLogWindow(double& OpensAt,double& ClosesAt) const
{
 if(!M||!M->Freeform||S.bLogPrinted||S.bForced||!S47SpineWeek1::On()||!M->Freeform->RulesLive()||M->Freeform->InTutorial()||(M->Flow&&M->Flow->bDevRun))return false;
 const double Clock=M->Freeform->Clock();
 const FPlan P=CurrentPlan();
 if(!P.bStorySchedule||P.Night!=S47SpineWeek1::LogNight+1||FS47FreeformSession::NightOf(Clock)!=S47SpineWeek1::LogNight)return false;
 const double Base=Clock-FS47Happenings::NightHour(Clock)*3600.;
 OpensAt=Base+S47SpineWeek1::LogHour*3600.;
 ClosesAt=Base+(S47SpineWeek1::LogHour+S47SpineWeek1::LogDeskWithin)*3600.;
 return true;
}

void FS47WeekCase::Step(double Dt)
{
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return;
 Paced+=Dt;
 const FPlan P=CurrentPlan();
 StepArrayLog(P); // TOM-1127-22 (s47.spine.Week1b): night 4's 02:14 line
 S47SaroAnchors::StepFrame(M,Dt); // ANCHOR-SARO-MORE-20261203: the held move of the array, its gaze watch; the service door's watch
 S47TownAnchors::StepFrame(M,Dt); // ANCHOR-TOWN-20261204: Caliche's Seats, the act up, night 29's refuge light
 S47AnchorActs::StepFrame(M,Dt); // ANCHOR-ACTS-20261204: the acts of SARO's and the road's anchors that were data only
 S47MissedPrints::Step(M,Dt); // MISSED-PRINTS-20261205 (N-46, s47.anchor.MissedPrints): a missed body's prints, after the acts' ends
 S47GateLight::StepFrame(M,Dt); // GATE-LIGHT-20261205 (s47.night.GateLight): the light that follows the truck home and turns at the gate; night 15 it does not
 S47ForcedGlance::Step(M); // FORCED-GLANCE-20261203: a promised glance given when due (its refusals asked again)
 S47TruckVisited::Step(M); // TRUCK-VISITED-20261205 (N-20, s47.dread.TruckVisited): the parked truck found lit, on a carrier, turned
 S47CaseShot::Step(M); // CASE-SHOT-20261204 (N-11): the case's camera grab, broken by the player's input
 if(S.Phase!=EPhase::Done)
 {
  const EPhase Was=S.Phase;
  const FIn In=ReadIn(Dt);
  // PLAY-1126-06: off the farm on the case's night, before it can begin and while it still can: one thought, once a night
  if(LeaveEarlyOn()&&In.bLive&&bWasAtFarm&&!In.bAtFarm&&In.Night==S.CaseNight&&In.Hour<P.ArriveAt&&In.Hour>=18.&&S.Phase!=EPhase::Phase1&&LeftEarlyNight!=In.Night)
  {LeftEarlyNight=In.Night;Think(ThoughtLeftEarly(),5.f);UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: left the farm before two on its night, reminded"));}
  bWasAtFarm=In.bAtFarm;
  const FOut O=StepState(S,P,In);
  if(S.Phase!=Was)UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: %s -> %s (%s) at %s, night %d"),PhaseName(Was),PhaseName(S.Phase),*O.Why,*S47Hap::ClockText(M->Freeform->Clock()),In.Night);
  // CRIT9-20261109: from ten to two the farm is the case's: its lights' visit tonight yields, as it does to the big night.
  if(S.Phase==EPhase::Night&&Was!=EPhase::Night&&M->Freeform->FarmSite)M->Freeform->FarmSite->YieldTo(TEXT("week_case"));
  Apply(O);
  if(S47NightTally::OneTallyOn())
  {
   if(HoldsGround())
   {
    const int32 TallyNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
    S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:shed"));
    S47NightTally::Keep(S47LoudSlots::ESys::Spine,TallyNight,TEXT("weekcase:shed"),true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));
   }
   else if(S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("weekcase:shed")))
    S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:shed"),TEXT("off the ground"));
  }
  StepDale();
  // Patch 3: the truck on the yard and the cab, the thoughts, Dale's hail.
  StepCab(Dt);
  StepSearch(Dt); // PLAN-CHECK-1 (patch 4): the searcher in phase three
  StepThoughts(M->Freeform->Held()||M->ModalOpen()?0.:Dt);
  StepHail();
 }
 // Patch 3: the morning's lines go on being said after the case is done (they were queued as it ended).
 else StepDale();
 // The door stands whatever the case is doing (open before it, broken a week after it).
 StepShed(Dt,P);
 StepEndBeat(Dt);
}

// TOM-1127-02 (s47.case.Endings2): after its morning, what the way out left lies at the shed by day (S47CaseEndBeat.h). Nothing is
// asked of the world until there is a morning done to show.
void FS47WeekCase::StepEndBeat(double Dt)
{
 if(!EndBeat&&(!FS47CaseEndBeat::On()||!S.bMorning||S.Outcome==EOutcome::None))return;
 if(!EndBeat)EndBeat=MakeShared<FS47CaseEndBeat>(M,false);
 if(!EndBeat->Shown()&&EndBeat->MarkCount()==0&&(!S.bMorning||S.Outcome==EOutcome::None))return;
 EndBeat->Step(M->Freeform->Held()||M->ModalOpen()?0.:Dt,S,[this]
 {
  FS47CaseEndBeat::FSite Site;
  // review: on every land the shed's door is drawn on (FS47FarmShedDoor: saro, road, diner), and only with the farm's buildings shown
  Site.Area=M->Web?M->Web->Area():FString(TEXT("saro"));
  Site.bHere=(Site.Area==TEXT("saro")||Site.Area==TEXT("road")||Site.Area==TEXT("diner"))&&S47FarmWorld::BuildingsShown(M);
  const TArray<S47FarmBuildings::FSite>& Sites=S47FarmBuildings::Sites();
  if(Sites.IsValidIndex(S47Week::ShedSite))
  {
   // the door in the shed's south wall (FS47FarmShedDoor::HingeLocal), out is the shed's own -y
   const S47FarmBuildings::FSite& Shed=Sites[S47Week::ShedSite];
   Site.Door=S47FarmBuildings::LocalToRoad(Shed,-1.,-2.);
   Site.Out=S47FarmBuildings::LocalToRoad(Shed,-1.,-3.)-Site.Door;
  }
  else{Site.Door=ShedRoad();Site.Out=FVector2D(0,-1);}
  // where the truck stood: the yard's edge, where it dies on the case's night (CabYard)
  const FVector Yard=CabYard();double TruckX=0,TruckZ=0;
  if(S47OpenLand::RoadOf(TEXT("saro"),Yard.X,Yard.Z,TruckX,TruckZ))Site.Truck=FVector2D(TruckX,TruckZ);
  return Site;
 });
}

bool FS47WeekCase::PlayerInShed() const
{
 if(!M||!M->Player||(M->World&&M->World->bDriving)||!M->Web||M->Web->Area()!=TEXT("saro"))return false;
 const FVector Origin=S47FarmWorld::RoadToArea(TEXT("saro"),FVector::ZeroVector);
 return S47FarmBuildings::InShed(M->Player->Pos.X-Origin.X,M->Player->Pos.Z-Origin.Z,M->Player->Radius+.3);
}

// Patch 2: the phase gives the door its state and its mood, and the light its level. Held (a menu, a paper), nothing moves.
void FS47WeekCase::StepShed(double Dt,const FPlan& P)
{
 auto* F=M->Freeform.Get();
 const bool bHeld=F->Held()||M->ModalOpen();
 const double D=bHeld?0.:Dt;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(!DoorObj)DoorObj=MakeShared<FS47FarmShedDoor>(M);
 if(!GlowObj)GlowObj=MakeShared<FS47ShedGlow>(M);
 DoorObj->Plan(F->Seed(),S.CaseNight,P.Rhythm);
 FS47FarmShedDoor::EState Want=DoorFor(S,Night,P.bStorySchedule);
 // CRIT9-20261109: never locked with the player inside, or in the doorway: it stays open, and is tried again every frame.
 if(Want==FS47FarmShedDoor::EState::Locked&&DoorObj->State()==FS47FarmShedDoor::EState::Open&&PlayerInShed())
 {
  Want=FS47FarmShedDoor::EState::Open;
  if(!bDoorWaitSaid){bDoorWaitSaid=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: door waits: player inside"));}
 }
 else if(Want!=FS47FarmShedDoor::EState::Open)bDoorWaitSaid=false;
 // A breach is animated only as it happens on the ground; a load or a later night simply finds the door so.
 // Patch 3: phase two's second turn of the key: the kicks stop for a while, something listening.
 DoorObj->Set(Want,Cab.Listen>0&&S.Phase==EPhase::Phase2?FS47FarmShedDoor::EMood::Still:MoodFor(S.Phase),!bShedFresh&&S.Phase==EPhase::Phase3);
 bShedFresh=false;
 DoorObj->Step(D);
 GlowObj->Step(D,FS47ShedGlow::LevelFor(S.Phase,S.Age),Want==FS47FarmShedDoor::EState::Broken);
 if(P.bStorySchedule&&!S.bDayPrepared&&DoorObj->Tried()&&DayPreparationOpen())
 {
  S.bDayPrepared=true;
  M->RequestAutosave();
 }
}

void FS47WeekCase::Apply(const FOut& O)
{
 auto* F=M->Freeform.Get();
 if(O.bDaleHook&&Paced>=TryIn)SayDaleHook();
 if(O.bSlip&&Paced>=TryIn)GiveSlip();
 if(O.bNightCall&&Paced>=TryIn)SayNightCall();
 if(O.bBegan)
 {
  // The night's ground is the case's: the rhythm's one start (a danger, the night's slot), and no script on top of it.
  if(M->Rhythm){M->Rhythm->Began(TEXT("week_case"));bRhythmBegan=true;}
  // Patch 3: the cab, the thoughts and the hail are this visit's.
  Cab=FCab();TurnsSeen=0;SinceTurn=1e4;bThoughtLocked=bThoughtHeld=false;NearDoorFor=0;bHailed=false;ThoughtsDue.Reset();
  HoldScripts(true);
  // Patch 2: the door's knocks are this visit's; the light, the sounds and the omen go with every way out.
  if(DoorObj)DoorObj->Calm();
  {
   const TWeakPtr<FS47FarmShedDoor> WeakDoor=DoorObj;const TWeakPtr<FS47ShedGlow> WeakGlow=GlowObj;
   OnClean([WeakDoor,WeakGlow]{if(const TSharedPtr<FS47FarmShedDoor> D=WeakDoor.Pin())D->Calm();if(const TSharedPtr<FS47ShedGlow> G=WeakGlow.Pin())G->Off();});
  }
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: phase one at the shed, %s"),*S47Hap::ClockText(F->Clock()));
 }
 if(O.bEscalated)UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: phase two at %s"),*S47Hap::ClockText(F->Clock()));
 // Patch 3: the truck was the last sound before the breach: it goes there first (the reserve, until patch 4).
 if(O.bBreach&&SinceTurn<60)SinceTurn=0;
 if(O.bBreach)UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: phase three, the breach, at %s"),*S47Hap::ClockText(F->Clock()));
 // CASE-SHOT-20261204 (N-11, s47.week.CaseShot): the door bursts, and the view is taken onto it for 1.2 s (never in the truck, broken by input)
 if(O.bBreach&&M->Web&&M->Web->Area()==TEXT("saro"))S47CaseShot::Offer(M,S47CaseShot::EKind::Door,ShedDoor()+FVector(0,1.2,0),S.CaseNight,TEXT("shed"));
 if(O.bOver)
 {
  Clean(TEXT("over"));
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: over, way out %s%s"),OutcomeName(S.Outcome),S.bSettled?TEXT(""):TEXT(" (until the player leaves)"));
 }
 if(O.bSettled)UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: way out %s"),OutcomeName(S.Outcome));
 if(O.bMorning&&Paced>=TryIn)Morning();
 if(O.bDone){UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: done, way out %s"),OutcomeName(S.Outcome));M->RequestAutosave();}
}

// Every way out: the truck's stall, the view, the figures, the scripts and the rhythm's rest. Safe to call at any time, also as the
// engine goes down (then only the plain state is cleared).
void FS47WeekCase::Clean(const TCHAR* Why)
{
 const bool bWorld=!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()&&IsValid(M);
 if(bStall&&bWorld&&IsValid(M->World))M->World->Trouble.Release();
 // Patch 3: the stall from the yard catches on the next turn, the shake and the light end (also on a stop with nothing begun).
 StopCab();ThoughtsDue.Reset();
 StopSearch(); // PLAN-CHECK-1 (patch 4): the searcher, its body and its light
 bStall=false;
 if(AS47Walker* W=bWorld?Hooked.Get():nullptr)W->CameraOverride=Before;
 Hooked.Reset();Before=nullptr;
 TArray<TFunction<void()>> Fns=MoveTemp(Cleanups);Cleanups.Reset();
 if(bWorld)for(TFunction<void()>& Fn:Fns)if(Fn)Fn();
 HoldScripts(false);
 if(bRhythmBegan&&bWorld&&M->Rhythm)M->Rhythm->Ended(TEXT("week_case"),true);
 bRhythmBegan=false;
 S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("weekcase:shed"),Why);
 if(bWorld&&FCString::Strcmp(Why,TEXT("stop"))!=0)UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: cleaned up (%s)"),Why);
}
void FS47WeekCase::HoldScripts(bool bOn)
{
 if(bOn==bScriptsHeld)return;
 bScriptsHeld=bOn;
 FS47ScriptPlayer::Hold(TEXT("week_case"),bOn);
}
void FS47WeekCase::HoldStall()
{
 if(!M||!M->World)return;
 bStall=true;
}

// ---------------------------------------------------------------- Dale, the slip, the morning
// CRIT9-20261109: only a set that hears him now (in hand, not left out, on his channel) takes the lines; otherwise the slip by the
// phone. What they say is marked said when the last is heard (DaleHeard), so that lines let go unheard leave the slip its turn.
bool FS47WeekCase::Dale(const TArray<FString>& Lines,EDale Who)
{
 if(!M->FieldRadio.IsValid()||!M->FieldRadio->HearsDale()||!DaleLines.IsEmpty())return false;
 for(const FString& L:Lines)DaleLines.Add(S47Week::Dale(L));
 DaleOwns=Who;SaidIn=Paced+.5;DaleUntil=Paced+240;
 return true;
}
void FS47WeekCase::DaleHeard(EDale Who)
{
 switch(Who)
 {
 case EDale::Hook:S.bDaleHook=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: the hook heard on the walkie"));M->RequestAutosave();break;
 case EDale::Night:S.bNightCall=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: ten to two heard on the walkie"));break;
 case EDale::Morning:MorningDone();break;
 default:break;
 }
}
void FS47WeekCase::StepDale()
{
 // Not heard in four minutes (the set off his channel all that time): he gives up on the rest, and what they said is not marked said.
 if(!DaleLines.IsEmpty()&&Paced>DaleUntil)
 {
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: %d of Dale's lines not heard, let go (the slip by the phone instead)"),DaleLines.Num());
  DaleLines.Reset();DaleOwns=EDale::None;TryIn=0;
 }
 if(DaleLines.IsEmpty()||Paced<SaidIn||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 // Not over his own voice still playing, nor over a hail waiting to be answered.
 if(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()){SaidIn=Paced+.5;return;}
 const FString Line=DaleLines[0];
 if(M->FieldRadio->Message(Line))
 {
  DaleLines.RemoveAt(0);
  // The set's own reading time (FS47FieldRadio::Message), so that one line is not cut by the next.
  SaidIn=Paced+FMath::Clamp(3.+double(Line.Len()-6)/18.,6.,11.)+.5;
  if(DaleLines.IsEmpty()){const EDale Who=DaleOwns;DaleOwns=EDale::None;DaleHeard(Who);}
 }
 else SaidIn=Paced+3;
}
void FS47WeekCase::SayDaleHook()
{
 TryIn=Paced+2;
 if(DaleOwns==EDale::Hook)return; // on the set now
 auto* F=M->Freeform.Get();
 FS47Happenings* H=F->Happenings.Get();
 // After his own morning about the big night: answered, slipped, or given up on by ten thirty.
 const double Hour=FS47Happenings::NightHour(F->Clock());
 const bool bHisOwn=H&&(H->BigHas(TEXT("dale"))||H->BigHas(TEXT("slip"))||H->BigHas(TEXT("missed")));
 if(!bHisOwn&&Hour<10.5)return;
 if(HookSince<0){HookSince=Paced;return;}
 // His own three lines take about twenty-five seconds on the set.
 if(Paced-HookSince<26||M->ModalOpen()||(M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing())))return;
 const bool bPreparation=DayPreparationOpen();
 TArray<FString> Lines={S47Week::HookLines[0]};
 if(bPreparation)Lines.Add(S47Week::HookPrep);
 Lines.Add(S47Week::HookLines[1]);
 if(Dale(Lines,EDale::Hook)){UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: the hook, Dale on the walkie"));return;}
 // No set, or it is off his channel: the slip by the phone, read at the station indoors.
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI)
 {
  M->UI->Toast(S47Week::HookSlip(H&&H->BigHas(TEXT("slip")),bPreparation),10);
  S.bDaleHook=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: the hook, Dale's slip by the phone"));M->RequestAutosave();
 }
}
void FS47WeekCase::GiveSlip()
{
 TryIn=Paced+5;
 auto* F=M->Freeform.Get();
 // TOM-1127-22 (s47.spine.Week1b): the 02:14 line read on night 4 already gave the farm's bearing; no second slip to the same farm.
 // The night's pointing-out is still spent, so that nothing points elsewhere on the case's night.
 // TOM-1127-22 review: the circle the line pencilled stays the night's pointer (put again here if it is missing); only the printed slip is
 // left out, and nothing more of the night's pointing-out is spent.
 if(S47SpineWeek1::On()&&S.bLogRead)
 {
  S.bSlip=true;
  if(F->Places&&!F->Places->HasNote(FS47Places::NoteLog))CircleShed();
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: the 02:14 line already pointed at the farm; its circle stands, no evening slip"));
  return;
 }
 if(!F->Places)return;
 const FVector2D Shed=ShedRoad();
 if(F->Places->PointAt(S47Week::Farm,Shed.X,Shed.Y))
 {
  S.bSlip=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: the evening's bearing slip points at the farm"));
  return;
 }
 // The night's one pointing-out went elsewhere first: no second, as the rule is (once said, not asked every frame).
 if(F->Director&&!F->Director->MayPointOut(FS47FreeformSession::NightOf(F->Clock())))
 {S.bSlip=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: tonight's one bearing had already pointed elsewhere; no slip for the farm"));}
}
void FS47WeekCase::SayNightCall()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Night)return;
 if(Dale({S47Week::NightCall},EDale::Night)){UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: ten to two, Dale: same bearing"));return;}
 if(FS47FieldRadio::InSaroBuilding(M)&&M->UI){M->UI->Toast(S47Week::NightDesk,7);S.bNightCall=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: ten to two, Dale from the desk set"));}
}
void FS47WeekCase::Morning()
{
 TryIn=Paced+3;
 if(M->ModalOpen()||DaleOwns==EDale::Morning)return;
 // A's on the set or its slip; B to E, Dale's words at SARO follow the way out (their records are patch 5's). On the set they are
 // marked when the last is heard (DaleHeard), the slip at once.
 const TArray<FString> Lines=MorningLines(S.Outcome);
 if(Lines.IsEmpty()){MorningDone();return;}
 if(Dale(Lines,EDale::Morning))return;
 if(!FS47FieldRadio::InSaroBuilding(M)||!M->UI)return;
 M->UI->Toast(S.Outcome==EOutcome::A?FString(S47Week::MorningSlipA):S47Week::SlipOf(Lines),11);
 MorningDone();
}
void FS47WeekCase::MorningDone()
{
 auto* F=M->Freeform.Get();
 if(S.Outcome==EOutcome::A&&F)
 {
  // A faint line in case 8 (OUT ON THE LAND): a lead, no pay, and not a night record Ward counts (FS47Happenings::IsNightFinding).
  const FString Key=S47Week::FindingKey(S.CaseNight);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,S47Week::FindingA());
 }
 // TOM-1127-02 / T13b: B to E leave their own record (s47.week.OutcomeTraces 1)
 if(F&&OutcomeTracesOn()&&S.Outcome>=EOutcome::B&&S.Outcome<=EOutcome::E)
 {
  const TCHAR Way=TEXT("bcde")[int32(S.Outcome)-int32(EOutcome::B)];
  const TCHAR* const Text[]={S47Week::TraceB,S47Week::TraceC(),S47Week::TraceD,S47Week::TraceE};
  const FString Key=S47Week::TraceKey(Way,S.CaseNight);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,Text[int32(S.Outcome)-int32(EOutcome::B)]);
 }
 // TOM-1127-02 (s47.case.Endings): the case closes in words, with its one consequence (once: the morning is done once)
 if(!S.bMorning)CloseCase(M,S.Outcome,S.CaseNight,TEXT("The Alderete feed shed"),TEXT("the Alderete feed shed"),TEXT("shed"));
 S.bMorning=true;
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: the morning after, way out %s"),OutcomeName(S.Outcome));
 M->RequestAutosave();
}

TArray<FString> FS47WeekCase::MorningLines(EOutcome O)
{
 TArray<FString> L;
 const auto Add=[&L](const auto& Arr){for(const TCHAR* T:Arr)L.Add(T);};
 switch(O)
 {
 case EOutcome::A:Add(S47Week::MorningA);break;case EOutcome::B:Add(S47Week::MorningB);break;case EOutcome::C:Add(S47Week::MorningC);break;
 case EOutcome::D:Add(S47Week::MorningD);break;case EOutcome::E:Add(S47Week::MorningE);break;default:break;
 }
 return L;
}
TArray<FString> FS47WeekCase::HelpLines(){TArray<FString> L;for(const TCHAR* T:S47Week::HelpLines)L.Add(T);return L;}

// Patch 3: Dale's hail during the case, a minute or so on the ground (or as the truck dies): heard only if she answers (T), then his
// help, one line at a time. Not answered, he gives up. One hail a visit; with no set on his channel it is simply not heard.
void FS47WeekCase::StepHail()
{
 if(bHailed||!HoldsGround()||!M->FieldRadio.IsValid()||M->ModalOpen())return;
 const bool bDue=(S.Phase==EPhase::Phase1&&S.Age>=70.)||(Cab.bStalled&&Cab.StallAge>=8.)||S.Phase==EPhase::Phase2;
 if(!bDue||!DaleLines.IsEmpty()||M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()||!M->FieldRadio->Owned())return;
 FS47FieldRadio::FHail H;H.First=S47Week::HailFirst;H.Again=S47Week::HailAgain;H.GiveUp=S47Week::HailGiveUp;
 const TWeakPtr<uint8> A=Alive;
 if(M->FieldRadio->Hail(H,[this,A]
  {
   if(!A.IsValid())return;
   UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: Dale answered on the walkie: his help"));
   if(Dale(HelpLines(),EDale::Help))bHelpSaid=true;
  },[A]{if(A.IsValid())UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: Dale's hail not answered"));}))
 {
  bHailed=true;UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: Dale hails on the walkie"));
 }
 else bHailed=true; // not heard (no set, another channel): not asked again every frame
}

// ---------------------------------------------------------------- F10
bool FS47WeekCase::DevStart(FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!bDevBefore){DevBefore=S;bDevBefore=true;}
 Clean(TEXT("F10 start"));
 S=FState();S.Phase=EPhase::Night;S.bForced=true;S.bDaleHook=S.bSlip=S.bNightCall=true;
 S.CaseNight=FS47FreeformSession::NightOf(F->Clock());
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: F10 start, night %d: waiting at the farm"),S.CaseNight);
 return true;
}
bool FS47WeekCase::DevForceA(FString& Why){return DevForce(EOutcome::A,Why);}
FS47WeekCase::FState FS47WeekCase::DevOutState(EOutcome O,int32 CaseNight)
{
 FState Out;Out.Phase=EPhase::Out;Out.Outcome=O;Out.bSettled=true;Out.bForced=true;Out.bDaleHook=Out.bSlip=Out.bNightCall=true;
 Out.CaseNight=CaseNight;
 // As StepState's Over: the door is out on every way out (it gets out whether she saw it or not).
 Out.bDoorBroken=true;Out.DoorNight=CaseNight;
 return Out;
}
int32 FS47WeekCase::DevCaseNight(double Clock)
{
 return FS47FreeformSession::NightOf(Clock)-(FS47Happenings::NightHour(Clock)<12.?1:0);
}
bool FS47WeekCase::DevForce(EOutcome O,FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(O==EOutcome::None){Why=TEXT("no way out given");return false;}
 if(!bDevBefore){DevBefore=S;bDevBefore=true;}
 Clean(*FString::Printf(TEXT("F10 way out %s"),OutcomeName(O)));
 // The night before this morning when it is morning (to noon); tonight otherwise (its morning is the next).
 S=DevOutState(O,DevCaseNight(F->Clock()));
 DaleLines.Reset();DaleOwns=EDale::None;
 if(O==EOutcome::A&&F->HasFinding(S47Week::FindingKey(S.CaseNight)))Why=TEXT("this night's record of it is already kept");
 else if(O!=EOutcome::A&&F->HasFinding(S47Week::TraceKey(TEXT("bcde")[int32(O)-int32(EOutcome::B)],S.CaseNight)))Why=TEXT("this night's record of it is already kept");
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: F10 way out %s for night %d; its morning is next"),OutcomeName(O),S.CaseNight);
 return true;
}
void FS47WeekCase::DevStop()
{
 Clean(TEXT("F10 stop"));
 DaleLines.Reset();DaleOwns=EDale::None;
 S=bDevBefore?DevBefore:FState();
 if(S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2||S.Phase==EPhase::Phase3)S.Phase=EPhase::Night;
 bDevBefore=false;
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: F10 stop: %s"),*StateText());
}

bool FS47WeekCase::DevPhase(EPhase P,FString& Why)
{
 if(!HoldsGround()){Why=TEXT("the case is not on the ground at the shed");return false;}
 if(P!=EPhase::Phase1&&P!=EPhase::Phase2&&P!=EPhase::Phase3){Why=TEXT("only phases one to three");return false;}
 S.Phase=P;S.Age=0;S.bHeldForStory=false;
 if(P==EPhase::Phase3){S.bDoorBroken=true;S.DoorNight=S.CaseNight;}
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: week case: F10 to %s"),PhaseName(P));
 return true;
}
bool FS47WeekCase::DevKnock(FString& Why)
{
 if(S.Phase!=EPhase::Phase1){Why=TEXT("only in phase one");return false;}
 if(!DoorObj||!DoorObj->DevKnock()){Why=TEXT("the door is not drawn or not locked");return false;}
 return true;
}

// ---------------------------------------------------------------- self-test
bool FS47WeekCase::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s week case: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The plan: two nights after the big night (the fourth or fifth), none without one, the same seed the same plan, never Story's number.
 {
  bool bNights=true,bSame=true,bNo47=true,bRange=true;
  for(int32 Seed=1;Seed<=2000;++Seed)
  {
   const FS47Happenings::FBigPlan B=FS47Happenings::BigPlanFor(Seed);
   const FPlan P=PlanFor(Seed,B.Night),Q=PlanFor(Seed,B.Night);
   bNights&=(P.Night==4||P.Night==5)&&P.Night==B.Night+2;
   bSame&=P.Night==Q.Night&&P.Phase1Auto==Q.Phase1Auto&&P.Phase2Len==Q.Phase2Len&&P.Rhythm==Q.Rhythm;
   bRange&=P.Phase1Auto>=Phase1Min&&P.Phase1Auto<=Phase1Cap&&P.Phase2Len>=60&&P.Phase2Len<=120;
   bNo47&=FMath::RoundToInt(P.Phase1Auto)!=47&&FMath::RoundToInt(P.Phase2Len)!=47&&FMath::RoundToInt(P.Phase1Auto/60.)!=47;
  }
  Check(bNights,TEXT("the case is always the fourth or fifth night, two after the big night"));
  Check(PlanFor(7,0).Night==0&&PlanFor(7,-1).Night==0,TEXT("no case night before the big night has come, or in a game without one"));
  Check(bSame&&bRange,TEXT("the same seed plans the same case, its waits inside their caps"));
  Check(bNo47&&Phase3Cap!=47&&Phase1Min!=47&&EscalateMax!=47&&OutCap!=47&&CaseCap!=47,TEXT("no wait or cap lasts Story's number of seconds"));
 }
 {
  bool bFixed=true;
  for(int32 Seed=1;Seed<=2000;++Seed)
  {
   const FPlan A=PlanForState(Seed,-1,FState(),true),B=PlanForState(Seed,FS47Happenings::BigPlanFor(Seed).Night,FState(),true);
   bFixed&=A.bStorySchedule&&A.Night==5&&B.Night==5&&A.Rhythm==B.Rhythm&&A.Phase1Auto==B.Phase1Auto&&A.Phase2Len==B.Phase2Len;
  }
  Check(bFixed,TEXT("the story schedule keeps the shed on night five across seeds and a missed big night"));

  FState Old;Old.CaseNight=4;
  const auto ReloadPlan=[&Old]{return PlanForState(11,2,LoadState(SaveState(Old)),true);};
  const bool bCanMove=ReloadPlan().Night==5;
  Old.bDaleHook=true;
  const FPlan Promised=ReloadPlan(),Legacy=PlanFor(11,2);
  bool bPreserved=Promised.Night==4&&!Promised.bStorySchedule&&Promised.Rhythm==Legacy.Rhythm&&Promised.Phase1Auto==Legacy.Phase1Auto;
  Old.bDaleHook=false;
  for(const EPhase Phase:{EPhase::Day,EPhase::Phase1,EPhase::Out,EPhase::Done})
  {
   Old.Phase=Phase;Old.Outcome=Phase==EPhase::Out||Phase==EPhase::Done?EOutcome::A:EOutcome::None;
   bPreserved&=ReloadPlan().Night==4;
  }
  Check(bCanMove&&bPreserved,TEXT("an unheard old night four can move, while Continue keeps a promise, a start and an outcome on their saved night"));
  FState Prepared;Prepared.CaseNight=StoryCaseNight;Prepared.bDayPrepared=true;
  Check(LoadState(SaveState(Prepared)).bDayPrepared&&!LoadState(SaveState(Old)).bDayPrepared,
   TEXT("the day-four padlock check survives Continue; an old save has no check"));
  // TOM-1127-22 (s47.spine.Week1b): night 4's 02:14 line, printed, seen and read, survives Continue; an old save has none
  FState Logged;Logged.CaseNight=StoryCaseNight;Logged.bLogPrinted=Logged.bLogAtDesk=Logged.bLogRead=true;
  const FState LoggedBack=LoadState(SaveState(Logged)),OldBack=LoadState(SaveState(Old));
  Check(LoggedBack.bLogPrinted&&LoggedBack.bLogAtDesk&&LoggedBack.bLogRead&&!OldBack.bLogPrinted&&!OldBack.bLogRead,
   TEXT("the 02:14 line printed and read survives Continue; an old save has none"));
 }
 // The gate on Story's dark minute: phases two and three never run into 02:20 to 02:40.
 {
  bool bNever=true;
  for(double R:{1.,5.,14.67,30.})for(double H=26.;H<28.;H+=1./240.)
   if(MayEscalate(H,R)){const double End=H+EscalateMax*R/3600.;bNever&=!(H<StoryTo&&End>StoryFrom);}
  Check(bNever,TEXT("the escalation never overlaps 02:20 to 02:40, at any rate of the clock"));
  Check(MayEscalate(26.+5./60.,1.)&&!MayEscalate(26.+5./60.,14.67)&&!MayEscalate(26.5,1.)&&MayEscalate(AfterStory,14.67)&&!MayEscalate(26.+40./60.,1.),
   TEXT("before 02:13 only when it ends before 02:20; never inside; from 02:41 always"));
 }
 // Each way out, from the pure machine.
 const FPlan P=PlanFor(11,2);
 const auto At=[](int32 Night,double Hour){FIn In;In.Night=Night;In.Hour=Hour;In.BigNight=2;In.Rate=14.67;In.Dt=0;return In;};
 {
  using ED=FS47FarmShedDoor::EState;
  FState Story;
  const FPlan StoryPlan=PlanForState(11,0,Story,true);
  FIn In=At(3,9.);In.BigNight=0;
  const bool bNoEarlyHook=!StepState(Story,StoryPlan,In).bDaleHook&&DoorFor(Story,3,true)==ED::Open;
  In.Night=4;
  const bool bHook=StepState(Story,StoryPlan,In).bDaleHook&&Story.CaseNight==5&&DoorFor(Story,4,true)==ED::Locked;
  In.Hour=26.;In.bAtFarm=true;
  const bool bDayFourSafe=!StepState(Story,StoryPlan,In).bBegan&&Story.Phase==EPhase::Hook;
  In.Night=5;In.Hour=20.;StepState(Story,StoryPlan,In);
  const bool bSlip=StepState(Story,StoryPlan,In).bSlip;
  In.Hour=ArriveFrom;StepState(Story,StoryPlan,In);
  const bool bBegan=StepState(Story,StoryPlan,In).bBegan&&Story.Phase==EPhase::Phase1;
  Check(bNoEarlyHook&&bHook&&bDayFourSafe&&bSlip&&bBegan,TEXT("day four prepares the locked shed and night five plays through the existing arrival"));
 }
 // Runs the state on with In for Secs seconds of play in steps of Step; returns the last step's out, and any flags seen on the way.
 // It stops where the case leaves the ground (or, begun in Out, where its way out is settled).
 const auto Run=[&P](FState& S,FIn In,double Secs,double Step,FOut* Any)
 {
  FOut Last;
  const bool bFromOut=S.Phase==EPhase::Out;
  for(double T=0;T<Secs;T+=Step)
  {
   In.Dt=Step;In.Hour+=Step*In.Rate/3600.;
   Last=StepState(S,P,In);
   if(Any){Any->bBegan|=Last.bBegan;Any->bEscalated|=Last.bEscalated;Any->bBreach|=Last.bBreach;Any->bOver|=Last.bOver;Any->bSettled|=Last.bSettled;Any->bMorning|=Last.bMorning;Any->bDone|=Last.bDone;}
   if(S.Phase==EPhase::Done||(S.Phase==EPhase::Out&&(!bFromOut||S.bSettled)))break;
  }
  return Last;
 };
 {
  // The hook: Dale the morning after, the slip that evening, the case's day, ten to two.
  FState S;
  FOut O=StepState(S,P,At(3,9.));
  const bool bHook=O.bDaleHook&&S.Phase==EPhase::Hook&&S.CaseNight==4;S.bDaleHook=true;
  O=StepState(S,P,At(3,20.));const bool bNoSlipYet=!O.bSlip&&!O.bDaleHook;
  O=StepState(S,P,At(4,9.));const bool bDay=S.Phase==EPhase::Day&&!O.bSlip;
  O=StepState(S,P,At(4,20.));const bool bSlip=O.bSlip&&S.Phase==EPhase::Day;S.bSlip=true;
  O=StepState(S,P,At(4,25.9));const bool bNight=S.Phase==EPhase::Night;
  O=StepState(S,P,At(4,25.9));const bool bCall=O.bNightCall;
  Check(bHook&&bNoSlipYet&&bSlip&&bDay&&bNight&&bCall,TEXT("the hook: Dale the morning after the big night, the case's day, the bearing slip on its own evening (not the night before), the call at ten to two"));
  FState N;O=StepState(N,P,At(3,9.));FIn Dev=At(3,9.);Dev.bLive=false;FState D;O=StepState(D,P,Dev);
  Check(!O.bDaleHook&&D.Phase==EPhase::Hook,TEXT("a developer run has no case of its own"));
  FIn Never=At(5,9.);Never.BigNight=-1;FState X;StepState(X,P,Never);
  Check(X.Phase==EPhase::Done,TEXT("a game without a big night has no week case"));
 }
 {
  // A: never came. Expired at four, the morning after its due at half past eight, then done.
  FState S;S.Phase=EPhase::Night;S.CaseNight=4;
  FOut O=StepState(S,P,At(4,27.));const bool bWaits=S.Phase==EPhase::Night&&!O.bOver;
  O=StepState(S,P,At(4,ArriveBy));const bool bOut=S.Phase==EPhase::Out&&S.Outcome==EOutcome::A&&O.bOver&&S.bSettled;
  O=StepState(S,P,At(4,31.));const bool bNotYet=!O.bMorning;
  O=StepState(S,P,At(5,8.6));const bool bMorning=O.bMorning;
  S.bMorning=true;O=StepState(S,P,At(5,8.7));
  Check(bWaits&&bOut&&bNotYet&&bMorning&&S.Phase==EPhase::Done&&O.bDone,TEXT("A: never came by four, let go, its morning at half past eight the next day, then done"));
  FState Z;Z.Phase=EPhase::Day;Z.CaseNight=4;StepState(Z,P,At(5,9.));
  Check(Z.Phase==EPhase::Out&&Z.Outcome==EOutcome::A,TEXT("A: its whole night slept through is let be too"));
 }
 {
  // Arrival before two waits for two; after two, phase one.
  FState S;S.Phase=EPhase::Night;S.CaseNight=4;S.bNightCall=true;
  FIn In=At(4,25.95);In.bAtFarm=true;FOut O=StepState(S,P,In);const bool bWait=S.Phase==EPhase::Night&&!O.bBegan;
  In.Hour=26.02;O=StepState(S,P,In);
  Check(bWait&&O.bBegan&&S.Phase==EPhase::Phase1,TEXT("phase one starts on arrival after two, not before"));
  // CRIT9-20261109: not on top of something else on the ground; it waits, and the night's window still ends in A.
  FState G;G.Phase=EPhase::Night;G.CaseNight=4;G.bNightCall=true;
  FIn Gi=At(4,26.1);Gi.bAtFarm=true;Gi.bGroundFree=false;const FOut GO=StepState(G,P,Gi);const bool bHeld=!GO.bBegan&&G.Phase==EPhase::Night;
  Gi.bGroundFree=true;const FOut GO2=StepState(G,P,Gi);
  Check(bHeld&&GO2.bBegan&&G.Phase==EPhase::Phase1,TEXT("phase one waits while something else holds the ground, then starts"));
  // CRIT9-20261109: a late arrival that phases one and two could not fit before the night's end is A, not phase one and then B.
  FState Lt;Lt.Phase=EPhase::Night;Lt.CaseNight=4;Lt.bNightCall=true;FIn La=At(4,27.9);La.bAtFarm=true;const FOut LtO=StepState(Lt,P,La);
  Check(!LtO.bBegan&&Lt.Phase==EPhase::Out&&Lt.Outcome==EOutcome::A,TEXT("arriving at 03:54 without time for it is A, never phase one cut off into B"));
  // The night ending with the player still at the door: it wants out (phase two), not B.
  FState En;En.Phase=EPhase::Phase1;En.CaseNight=4;En.Age=10;FIn Ei=At(4,LastHour);Ei.bAtFarm=true;Ei.Dt=1;const FOut EnO=StepState(En,P,Ei);
  Check(EnO.bEscalated&&En.Phase==EPhase::Phase2&&En.Outcome==EOutcome::None,TEXT("phase one at the night's end with the player still there escalates; B is only for leaving"));
 }
 {
  // B: left in phase one. No knock: phase two comes by itself at about five minutes; held while it would run into Story's minute.
  FState S;S.Phase=EPhase::Phase1;S.CaseNight=4;
  FIn In=At(4,26.75);In.bAtFarm=true;FOut Any;
  Run(S,In,P.Phase1Auto-5,1,&Any);const bool bStill=S.Phase==EPhase::Phase1;
  Run(S,In,10,1,&Any);
  Check(bStill&&Any.bEscalated&&S.Phase==EPhase::Phase2,TEXT("without a knock, phase two comes by itself after about five minutes"));
  FState K;K.Phase=EPhase::Phase1;K.CaseNight=4;FIn Kn=At(4,26.75);Kn.bAtFarm=true;Kn.bKnocked=true;FOut KA;
  Run(K,Kn,Phase1Min-2,1,&KA);const bool bMin=K.Phase==EPhase::Phase1;Run(K,Kn,4,1,&KA);
  Check(bMin&&K.Phase==EPhase::Phase2,TEXT("a knock brings phase two, but not before four minutes"));
  FState W;W.Phase=EPhase::Phase1;W.CaseNight=4;W.Age=P.Phase1Auto;FIn Wi=At(4,26.3);Wi.bAtFarm=true;Wi.Dt=1;StepState(W,P,Wi);
  Check(W.Phase==EPhase::Phase1&&W.bHeldForStory,TEXT("ready at 02:18 it waits: nothing comes in Story's minute"));
  FState L;L.Phase=EPhase::Phase1;L.CaseNight=4;FIn Le=At(4,26.75);Le.bAtFarm=false;Le.Dt=1;FOut LO=StepState(L,P,Le);
  Check(L.Phase==EPhase::Out&&L.Outcome==EOutcome::B&&LO.bOver,TEXT("B: left in phase one"));
  FState L2;L2.Phase=EPhase::Phase2;L2.CaseNight=4;LO=StepState(L2,P,Le);
  Check(L2.Outcome==EOutcome::B&&LO.bOver,TEXT("B: drove off before the breach"));
  FState Cap;Cap.Phase=EPhase::Phase1;Cap.CaseNight=4;FIn Ca=At(4,26.1);Ca.bAtFarm=true;Ca.Rate=1;Ca.bKnocked=false;
  // At a slow clock in the minute's shadow: held, until the phase's cap lets it go.
  Ca.Hour=26.34;Run(Cap,Ca,Phase1Cap+5,1,nullptr);
  Check(Cap.Phase!=EPhase::Phase1&&Cap.Outcome!=EOutcome::B,TEXT("phase one has a cap: held too long with the player at the farm, it goes on (N-28), not B"));
  {
   // N-28, in named parts. Cap with cvar 0 is B as before; the cap never turns into B for a player who stayed.
   const int32 Old=CvWeekP1CapEsc.GetValueOnAnyThread();CvWeekP1CapEsc.AsVariable()->Set(0);
   FState C0;C0.Phase=EPhase::Phase1;C0.CaseNight=4;Run(C0,Ca,Phase1Cap+5,1,nullptr);
   CvWeekP1CapEsc.AsVariable()->Set(Old);
   Check(C0.Phase==EPhase::Out&&C0.Outcome==EOutcome::B,TEXT("N-28: Phase1CapEscalates 0 gives B at the cap as before"));
   const int32 OldG=CvWeekShedGround.GetValueOnAnyThread();
   const bool bTownFree=!ShedHeldByEvent(true,TEXT("town"))&&!ShedHeldByEvent(true,FString())&&!ShedHeldByEvent(false,TEXT("farm"));
   const bool bFarmHeld=ShedHeldByEvent(true,TEXT("farm"));
   CvWeekShedGround.AsVariable()->Set(0);const bool bOldAny=ShedHeldByEvent(true,TEXT("town"));CvWeekShedGround.AsVariable()->Set(OldG);
   Check(bTownFree&&bFarmHeld&&bOldAny,TEXT("N-28: an event in town does not hold the shed's ground, one at the farm does, cvar 0 holds for any"));
  }
 }
 {
  // C, D, E: phase two runs into the breach; leaving in the truck is C, on foot D; taken anywhere is E; the search's cap.
  const auto To3=[&](FState& S){S=FState();S.Phase=EPhase::Phase2;S.CaseNight=4;FIn In=At(4,26.8);In.bAtFarm=true;FOut Any;Run(S,In,P.Phase2Len+2,1,&Any);return Any.bBreach&&S.Phase==EPhase::Phase3;};
  FState S;const bool bBreach=To3(S);
  Check(bBreach,TEXT("phase two lasts about a minute and a half, then the breach"));
  FIn Car=At(4,26.9);Car.bAtFarm=false;Car.bDriving=true;Car.Dt=1;StepState(S,P,Car);
  Check(S.Outcome==EOutcome::C&&S.bSettled,TEXT("C: hid and drove away in the truck"));
  To3(S);FIn Foot=Car;Foot.bDriving=false;StepState(S,P,Foot);
  Check(S.Outcome==EOutcome::D,TEXT("D: away on foot"));
  To3(S);FIn Tk=At(4,26.9);Tk.bAtFarm=true;Tk.bTaken=true;Tk.Dt=1;FOut TO=StepState(S,P,Tk);
  FState S1;S1.Phase=EPhase::Phase1;S1.CaseNight=4;FOut T1=StepState(S1,P,Tk);
  Check(S.Outcome==EOutcome::E&&TO.bOver&&S1.Outcome==EOutcome::E&&T1.bOver,TEXT("E: taken, in any phase, stops it at once"));
  To3(S);FIn Stay=At(4,26.9);Stay.bAtFarm=true;FOut Any;Run(S,Stay,Phase3Cap+2,1,&Any);
  const bool bGave=S.Phase==EPhase::Out&&!S.bSettled&&Any.bOver;
  Run(S,Stay,OutCap+2,1,nullptr);
  Check(bGave&&S.Outcome==EOutcome::C&&S.bSettled,TEXT("the search has a cap; staying hidden until the end is C"));
  To3(S);Run(S,Stay,Phase3Cap+2,1,nullptr);StepState(S,P,Foot);
  Check(S.Outcome==EOutcome::D&&S.bSettled,TEXT("after the search, walking off without the truck is D"));
  // PLAN-CHECK-1 (patch 4): the searcher giving up ends the search as its cap does, at once; until then it searches on.
  To3(S);FIn Gu=Stay;Run(S,Gu,30,1,nullptr);const bool bStill3=S.Phase==EPhase::Phase3;
  Gu.bSearchGaveUp=true;const FOut GuO=StepState(S,P,Gu);
  Check(bStill3&&S.Phase==EPhase::Out&&S.Outcome==EOutcome::C&&!S.bSettled&&GuO.bOver,TEXT("the searcher gave up: the search is over, C until the player leaves"));
  // ... and taken while the truck stands dead on the yard (the searcher reached the player on foot): E
  {
   To3(S);FCab K;FCabIn Ki;Ki.Phase=EPhase::Phase3;Ki.bInCab=true;Ki.bAtYard=true;Ki.SearcherDist=30;const bool bDead=StepCab(K,Ki).bStallNow;
   FIn Tn=Stay;Tn.bTaken=true;StepState(S,P,Tn);
   Check(bDead&&K.bStalled&&!K.bCaught&&S.Outcome==EOutcome::E&&S.bSettled,TEXT("taken by the searcher while the truck stands dead on the yard: E"));
  }
  // its words pass the happenings' list and the lint
  {
   FString BadS;
   for(const FString& T:{FString(S47FarmHides::ThoughtIn()),FString(S47FarmHides::ThoughtPassed()),FString(S47FarmHides::ThoughtSeen()),FString(S47FarmHides::ThoughtGaveUp()),FString(S47FarmHides::ThoughtLetGo()),FString(S47FarmHides::ThoughtGetDown()),S47FarmHides::FlashRecord(TEXT("Twenty past two")),S47FarmHides::BreachThought(TEXT("behind the tractor"))})
    if(!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty())BadS+=T.Left(40)+TEXT(" ");
   Check(BadS.IsEmpty(),TEXT("the searcher's words pass the happenings' list and the lint ")+BadS);
  }
  // The morning of B to E is at SARO.
  FIn Saro=At(5,10.);Saro.bAtSaro=true;FIn Away=At(5,10.);
  const FOut Not=StepState(S,P,Away);const FOut Due=StepState(S,P,Saro);
  Check(!Not.bMorning&&Due.bMorning,TEXT("B to E are written at SARO"));
  FIn Later=At(7,10.);const FOut Gone=StepState(S,P,Later);
  Check(S.Phase==EPhase::Done&&Gone.bDone,TEXT("the wait for its morning has a cap: two nights on it is let go"));
 }
 {
  // The owner lets go: on the ground holds; Out and Done do not.
  FS47WeekCase C(nullptr);
  C.S.Phase=EPhase::Phase2;const bool bHolds=C.HoldsGround()&&C.HoldsFarm();
  C.S.Phase=EPhase::Night;const bool bFarm=!C.HoldsGround()&&C.HoldsFarm();
  C.S.Phase=EPhase::Out;const bool bOut=!C.HoldsGround()&&!C.HoldsFarm();
  C.S.Phase=EPhase::Done;const bool bDone=!C.HoldsGround()&&!C.HoldsFarm();
  Check(bHolds&&bFarm&&bOut&&bDone,TEXT("Busy and Danger hold on the ground only, the farm from ten to two, and both let go when it is over"));
  Check(DangerOf(nullptr).IsEmpty()&&RestBlockOf(nullptr).IsEmpty()&&!Holds(nullptr),TEXT("with no game nothing is held"));
 }
 {
  // LOOP-R13B-20261117: the case's whole night, from the slip hour (19:00) on its night to its end: field and site visits and the
  // highway UFO ask WeekCaseNightHolds, so that neither a field visit nor a taking wrecks the case its slip sent the player out for.
  FState S;S.CaseNight=5;
  S.Phase=EPhase::Day;const bool bEvening=NightHoldsState(S,5,SlipFrom)&&NightHoldsState(S,5,23.5)&&!NightHoldsState(S,5,SlipFrom-.25)&&!NightHoldsState(S,4,20.)&&!NightHoldsState(S,6,20.);
  bool bOn=true;for(const EPhase Ph:{EPhase::Night,EPhase::Phase1,EPhase::Phase2,EPhase::Phase3}){S.Phase=Ph;bOn&=NightHoldsState(S,5,26.5);}
  S.Phase=EPhase::Out;S.bSettled=false;const bool bStill=NightHoldsState(S,5,27.);S.bSettled=true;const bool bLet=!NightHoldsState(S,5,27.);
  S.Phase=EPhase::Hook;const bool bHook=!NightHoldsState(S,5,20.);S.Phase=EPhase::Done;const bool bDone=!NightHoldsState(S,5,20.);
  FS47WeekCase C(nullptr);C.S=S;C.S.Phase=EPhase::Night;
  Check(bEvening&&bOn&&bStill&&bLet&&bHook&&bDone&&C.NightHolds(5,26.)&&!FS47WeekCasePost(nullptr).NightHolds(5,20.)&&!WeekCaseNightHolds(nullptr),
   TEXT("LOOP-R13B: a week case holds its night from the slip hour to its end (Day from 19:00 on its night, the night and the ground, Out until settled); not before, not other nights, not with no game"));
 }
 {
  // Saving: on the ground is saved as the night still waiting; a load never resumes on the ground.
  FState S;S.Phase=EPhase::Phase3;S.CaseNight=5;S.bDaleHook=S.bSlip=S.bNightCall=true;
  FState L=LoadState(SaveState(S));
  FState O;O.Phase=EPhase::Out;O.Outcome=EOutcome::A;O.CaseNight=4;O.bDaleHook=true;
  FState LO=LoadState(SaveState(O));
  FState U;U.Phase=EPhase::Out;U.Outcome=EOutcome::C;U.bSettled=false;U.CaseNight=4;
  FState LU=LoadState(SaveState(U));
  Check(L.Phase==EPhase::Night&&L.CaseNight==5&&L.bNightCall&&LO.Phase==EPhase::Out&&LO.Outcome==EOutcome::A&&LU.Phase==EPhase::Night&&LU.Outcome==EOutcome::None,
   TEXT("saved at SARO: on the ground, or still at the farm after it, is the night waiting again (Continue redoes it); a way out keeps its letter"));
  Check(SaveState(FState())==nullptr,TEXT("a game that has not reached it saves nothing of it"));
 }
 // The evening's slip: the farm inside its sector, whatever the roll and however many branches are mended.
 {
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  const FVector2D Shed=ShedRoad();bool bIn=true;
  for(int32 Br=0;Br<=5;++Br)for(int32 K=0;K<=20;++K)
  {
   const FS47Places::FBearing B=FS47Places::StationFix(4,3*86400.+20*3600.,Br,SaroX,SaroZ,Shed.X,Shed.Y,float(K)/20.f,TEXT("the Alderete place"));
   bIn&=FS47Places::InSector(B,Shed.X,Shed.Y)&&!FString::FromInt(int32(B.Az)).Contains(TEXT("47"));
  }
  Check(bIn,TEXT("the evening's bearing slip has the farm inside its sector, never on Story's number"));
 }
 // A game that comes in after its night does not make it up.
 {
  FState S;FIn Late;Late.Night=7;Late.Hour=10;Late.BigNight=2;StepState(S,PlanFor(11,2),Late);
  Check(S.Phase==EPhase::Done,TEXT("a save from after its night does not make the case up"));
 }
 // Its record for A is a faint lead in case 8, and not a night record Ward counts.
 {
  const FString Key=S47Week::FindingKey(4);
  Check(FS47FreeformCases::LineForFinding(Key)==FS47FreeformCases::LandLine&&!FS47Happenings::IsNightFinding(Key),TEXT("A's record goes to OUT ON THE LAND and is not counted as a night record"));
 }
 // The rhythm's file has it: a danger on the ground, from day four, after two.
 {
  FS47RhythmData D;FString Why;FString Text;
  if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/director.json")))&&FS47Rhythm::Parse(Text,D,Why))
  {
   const FS47RhythmEvent* E=D.Find(TEXT("week_case"));
   Check(E&&E->Level==ES47RhythmLevel::Danger&&E->bGround&&E->FromDay>=4&&E->bEnforce,TEXT("director.json: week_case, a danger on the ground, from day four"));
  }
  else Lines.Add(TEXT("PASS week case: no director.json beside this build to read"));
 }
 // The words: clean of Story's far side, names, brands, Story's numbers and clock, and Dale never says Reyes.
 {
  TArray<FString> All;
  for(const TCHAR* T:S47Week::HookLines)All.Add(T);
  for(const TCHAR* T:S47Week::MorningA)All.Add(T);
  All.Add(S47Week::NightCall);All.Add(S47Week::FindingAOld);All.Add(S47Week::FindingANew);
  // The slips sign "D." and the desk line names him as the set's caption does; Clean keeps "Dale" out of the rest.
  All.Add(S47Week::HookSlip(true));All.Add(S47Week::HookSlip(false));All.Add(S47Week::HookSlip(false,true));All.Add(FString(S47Week::MorningSlipA));All.Add(FString(S47Week::NightDesk).Replace(TEXT("Dale's voice"),TEXT("his voice")));
  FString Bad;
  for(const FString& T:All)
  {
   if(!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("47"))||T.Contains(TEXT("08:15"))||T.Contains(TEXT("20:15"))||T.Contains(TEXT("8:15"))||T.Contains(TEXT("Reyes")))Bad+=T.Left(48)+TEXT(" / ");
  }
  Check(Bad.IsEmpty(),TEXT("every line is clean: no 47, no 08:15 or 20:15, nothing of Story's far side, no names or brands ")+Bad);
  // What the player is told before it, says where and when, never what (the spoiler limits).
  bool bNoWhat=true;
  for(const TCHAR* T:{S47Week::HookLines[0],S47Week::HookLines[1],S47Week::HookSlipWordsOld,S47Week::HookSlipWordsNew,S47Week::NightCall})
  {const FString L=FString(T).ToLower();for(const TCHAR* W:{TEXT("creature"),TEXT("thing in"),TEXT("monster"),TEXT("arm"),TEXT("taken"),TEXT("light inside"),TEXT("breaks"),TEXT("shed door")})bNoWhat&=!L.Contains(W);}
  Check(bNoWhat,TEXT("the hook says where and when, never what is in the shed"));
 }
  // Patch 2: the door, the light and the sounds as the phases have them.
 {
  using ED=FS47FarmShedDoor::EState;using EM=FS47FarmShedDoor::EMood;
  FState D;D.CaseNight=4;
  bool bStates=true;
  D.Phase=EPhase::Hook;bStates&=DoorFor(D,3)==ED::Open;
  for(const EPhase Ph:{EPhase::Day,EPhase::Night,EPhase::Phase1,EPhase::Phase2})
  {
   D.Phase=Ph;bStates&=DoorFor(D,4)==ED::Locked;
  }
  bStates&=MoodFor(EPhase::Phase1)==EM::Rattle&&MoodFor(EPhase::Phase2)==EM::Kicks&&MoodFor(EPhase::Day)==EM::Still&&MoodFor(EPhase::Night)==EM::Still&&MoodFor(EPhase::Phase3)==EM::Still;
  // Through the machine: the breach breaks it, every way out leaves it broken, a week later it stands open again.
  const FPlan Q=PlanFor(11,2);
  FState B;B.Phase=EPhase::Phase2;B.CaseNight=4;FIn In;In.Night=4;In.Hour=26.8;In.BigNight=2;In.Rate=14.67;In.Dt=Q.Phase2Len+1;In.bAtFarm=true;
  StepState(B,Q,In);const bool bBreach=B.Phase==EPhase::Phase3&&DoorFor(B,4)==ED::Broken;
  FState A;A.Phase=EPhase::Night;A.CaseNight=4;FIn Late=In;Late.Hour=ArriveBy;Late.bAtFarm=false;Late.Dt=0;StepState(A,Q,Late);
  const bool bAOut=A.Phase==EPhase::Out&&DoorFor(A,5)==ED::Broken&&DoorFor(A,4+BrokenNights)==ED::Broken&&DoorFor(A,5+BrokenNights)==ED::Open;
  Check(bStates&&bBreach&&bAOut,TEXT("the shed door: open before its day, locked from its day to the breach, rattling in phase one and kicked in two, broken by the breach and by every way out, the rest of the week"));
  // Broken is kept by the save with its way out; out there nothing is, and Continue finds it locked again.
  FState C;C.Phase=EPhase::Out;C.Outcome=EOutcome::C;C.CaseNight=4;C.bDoorBroken=true;C.DoorNight=4;
  const FState LC=LoadState(SaveState(C));
  FState G;G.Phase=EPhase::Phase3;G.CaseNight=4;G.bDoorBroken=true;G.DoorNight=4;
  const FState LG=LoadState(SaveState(G));
  FState Dn;Dn.Phase=EPhase::Done;Dn.Outcome=EOutcome::A;Dn.CaseNight=4;Dn.bDoorBroken=true;Dn.DoorNight=4;
  const FState LD=LoadState(SaveState(Dn));
  Check(LC.bDoorBroken&&LC.DoorNight==4&&DoorFor(LC,5)==ED::Broken&&!LG.bDoorBroken&&DoorFor(LG,4)==ED::Locked&&LD.bDoorBroken&&DoorFor(LD,6)==ED::Broken,
   TEXT("the broken door is saved as a state with its way out; broken on the ground is not, and the night comes back locked"));
  // The answer to a knock: the plan's rhythm from the seed, answered in the same rhythm.
  bool bRhythm=true;
  for(int32 Sd=1;Sd<=200;++Sd)
  {
   const FPlan R=PlanFor(Sd,2),R2=PlanFor(Sd,2);
   const TArray<double> Knock=FS47FarmShedDoor::Pattern(R.Rhythm);
   bRhythm&=R.Rhythm==R2.Rhythm&&FS47FarmShedDoor::AnswerFor(Knock)==Knock&&FS47FarmShedDoor::AnswerFor(FS47FarmShedDoor::Pattern(R2.Rhythm))==Knock;
  }
  Check(bRhythm,TEXT("a knock in phase one is answered in the same rhythm, the plan's rhythm from the seed, the same every time"));
  // The light is out outside phases two and three, whatever the age.
  bool bDark=true;
  for(const EPhase Ph:{EPhase::Hook,EPhase::Day,EPhase::Night,EPhase::Phase1,EPhase::Out,EPhase::Done})for(double Age=0;Age<1500;Age+=11)bDark&=!FS47ShedGlow::LevelFor(Ph,Age).Lit();
  Check(bDark&&FS47ShedGlow::LevelFor(EPhase::Phase2,1).Lit()&&FS47ShedGlow::LevelFor(EPhase::Phase3,1).Lit(),TEXT("the light from inside is out but in phases two and three"));
 }
 // Patch 3: the truck on the yard and the cab.
 {
  const auto Dead=[](FCab& C,EPhase Ph){C=FCab();FCabIn In;In.Phase=Ph;In.bInCab=true;In.bAtYard=true;In.SearcherDist=30;return StepCab(C,In).bStallNow&&C.bStalled;};
  FCab C;
  FCabIn Night;Night.Phase=EPhase::Night;Night.bInCab=true;Night.bAtYard=true;
  const bool bNotBefore=!StepCab(C,Night).bStallNow&&!C.bStalled;
  const bool bDies=Dead(C,EPhase::Phase1);
  FCabIn Again;Again.Phase=EPhase::Phase1;Again.bInCab=true;Again.bAtYard=true;Again.Dt=1;
  const bool bOnce=!StepCab(C,Again).bStallNow;
  Check(bNotBefore&&bDies&&bOnce,TEXT("the truck dies on the yard once, on the ground only"));
  // Always after five minutes: turning the key every few seconds (never quiet), it near but never at the cab, in every phase.
  bool bFuse=true,bNotSooner=true;
  for(const EPhase Ph:{EPhase::Phase1,EPhase::Phase2,EPhase::Phase3})for(double Dist:{13.,25.,39.,80.})for(double Every:{2.,3.5,7.})
  {
   FCab K;Dead(K,Ph);
   FCabIn In;In.Phase=Ph;In.bInCab=true;In.SearcherDist=Dist;In.Dt=.5;
   double Next=Every;bool bCaught=false;
   for(double T=.5;T<CatchFuse+30&&!bCaught;T+=.5)
   {
    In.bTurned=T>=Next;if(In.bTurned)Next=T+Every;
    const FCabOut O=StepCab(K,In);
    if(O.bCatch){bCaught=true;bNotSooner&=K.StallAge>=CatchFuse||(Ph!=EPhase::Phase2&&Dist>CatchFar);}
   }
   bFuse&=bCaught;
  }
  Check(bFuse&&bNotSooner,TEXT("the truck always catches on a turn after five minutes dead, whatever else; never sooner while noisy and close"));
  // Not while it is at the cab: the key held, no turn counts, not even after the fuse; and nobody is taken in the cab in week one.
  bool bNever=true,bHeld=true,bSafe=true;
  for(const EPhase Ph:{EPhase::Phase1,EPhase::Phase2,EPhase::Phase3})
  {
   FCab K;Dead(K,Ph);
   FCabIn In;In.Phase=Ph;In.bInCab=true;In.bSearcherNear=true;In.SearcherDist=3;In.Dt=1;In.Week=1;
   for(double T=0;T<CatchFuse*2;T+=1)
   {
    In.bTurned=FMath::Fmod(T,5.)==0;In.bSearcherNear=FMath::Fmod(T,7.)!=3;In.SearcherDist=In.bSearcherNear?3:8; // within NearCab either way
    const FCabOut O=StepCab(K,In);
    bNever&=!O.bCatch&&!K.bCaught;bHeld&=O.bHoldKey&&O.bShake&&O.bSweep;bSafe&=!O.bTake;
   }
  }
  FCab K2;Dead(K2,EPhase::Phase3);FCabIn W2;W2.Phase=EPhase::Phase3;W2.bInCab=true;W2.bSearcherNear=true;W2.Dt=1;W2.Week=2;
  Check(bNever&&bHeld,TEXT("the truck never catches while it is at the cab, the key held, the truck rocked and the light through the glass"));
  Check(bSafe&&!MayTakeInCab(1)&&MayTakeInCab(2)&&StepCab(K2,W2).bTake,TEXT("nobody is taken in the cab in week one (from week two it may cost)"));
  // The rule: far and quiet catches in phases one and three; nineteen seconds is not quiet enough; phase two only cranks, and its
  // second turn stops the kicks.
  const auto TurnAfter=[&Dead](EPhase Ph,double Dist,double Quiet){FCab K;Dead(K,Ph);FCabIn In;In.Phase=Ph;In.bInCab=true;In.SearcherDist=Dist;In.Dt=Quiet;StepCab(K,In);In.Dt=0;In.bTurned=true;return StepCab(K,In).bCatch;};
  Check(TurnAfter(EPhase::Phase3,41,20.5)&&TurnAfter(EPhase::Phase1,60,21)&&!TurnAfter(EPhase::Phase3,41,19)&&!TurnAfter(EPhase::Phase3,39,60)&&!TurnAfter(EPhase::Phase2,80,60),
   TEXT("it catches when it is over 40 m off and she has been quiet 20 s; in phase two it only cranks"));
  FCab L;Dead(L,EPhase::Phase2);FCabIn P2;P2.Phase=EPhase::Phase2;P2.bInCab=true;P2.SearcherDist=30;P2.bTurned=true;P2.Dt=1;
  const FCabOut L1=StepCab(L,P2),L2=StepCab(L,P2);
  Check(L1.bHeard&&!L1.bListen&&L2.bHeard&&L2.bListen&&L.Listen>0,TEXT("every turn is heard; in phase two the second stops the kicks: something listens"));
  // The help text only when stuck.
  FCab St;Dead(St,EPhase::Phase3);FCabIn S3;S3.Phase=EPhase::Phase3;S3.bInCab=true;S3.SearcherDist=30;S3.Dt=1;
  bool bEarly=false;for(int32 I=0;I<20;++I)bEarly|=StepCab(St,S3).bStuck;
  int32 Said=0;S3.bTurned=true;for(int32 I=0;I<6;++I)Said+=StepCab(St,S3).bStuck?1:0;
  Check(!bEarly&&Said==1,TEXT("\"Don't flood it\" comes once, and only when she is stuck turning the key"));
  // The reserve: shut in until the breach; after it, to the truck after a turn, a while, then off.
  bool bN=false;double D=0;bool bRes=true;
  ReserveSearcher(EPhase::Phase2,30,0,bN,D);bRes&=!bN&&D==30;
  ReserveSearcher(EPhase::Phase3,30,ReserveCome+1,bN,D);bRes&=bN;
  ReserveSearcher(EPhase::Phase3,30,ReserveCome+ReserveStay+1,bN,D);bRes&=!bN&&D>CatchFar;
  ReserveSearcher(EPhase::Out,30,0,bN,D);bRes&=!bN&&D>CatchFar;
  Check(bRes,TEXT("the reserve searcher (until patch 4): in the shed, then to the last turn of the key, then gone"));
 }
 // Patch 3: the thoughts, through the one queue, one at a time, behind a voice; in order.
 {
  FS47MessageQueue Q;
  using FQ=FS47MessageQueue;
  Q.Push(TEXT("WALKIE 1, DALE: Listen."),3.f,FQ::EPri::Dale);
  // TEXT-CALM-20261115: a thought is EPri::Thought in the short lane; it still waits for the voice and comes one at a time
  Q.Push(S47Thought::Line(ThoughtLocked()),4.f,FQ::EPri::Thought);
  Q.Push(S47Thought::Line(ThoughtLockedIn()),4.5f,FQ::EPri::Thought);
  int32 Most=0;TArray<FString> Seen;double Now=0;
  for(int32 I=0;I<600;++I)
  {
   Now+=.05;Q.Step(Now,.05);
   const FQ::FItem* Sp=Q.Showing(FQ::ELane::Speech);int32 Thoughts=0;const FQ::FItem* Th=nullptr;
   for(int32 S=1;S<FQ::Slots;++S)if(const FQ::FItem* X=Q.ShowingSlot(S);X&&S47Thought::Is(X->Text)){++Thoughts;Th=X;}
   Most=FMath::Max(Most,(Sp?1:0)+Thoughts);
   const FQ::FItem* Now1=Sp?Sp:Th;
   if(Now1&&(Seen.IsEmpty()||Seen.Last()!=Now1->Text))Seen.Add(Now1->Text);
  }
  Check(Most==1&&Seen.Num()==3&&Seen[0].Contains(TEXT("DALE"))&&Seen[1]==S47Thought::Line(ThoughtLocked())&&Seen[2]==S47Thought::Line(ThoughtLockedIn())&&FQ::Classify(Seen[1])==FQ::EPri::Thought&&S47Thought::Words(Seen[1])==ThoughtLocked(),
   TEXT("the thoughts go through the one queue, one at a time, after a voice, in order"));
 }
 // Patch 3: Dale's morning follows the way out; every new line is clean.
 {
  bool bEach=true;TSet<FString> Firsts;
  for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E}){const TArray<FString> L=MorningLines(O);bEach&=L.Num()>=2&&L.Last().EndsWith(TEXT("Out."));Firsts.Add(L.IsEmpty()?FString():L[0]);}
  Check(bEach&&Firsts.Num()==5&&MorningLines(EOutcome::None).IsEmpty()&&MorningLines(EOutcome::A)[0]==S47Week::MorningA[0],TEXT("Dale's morning after follows the way out: A to E each its own"));
  TArray<FString> All=HelpLines();
  for(const EOutcome O:{EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E}){All.Append(MorningLines(O));All.Add(S47Week::SlipOf(MorningLines(O)));}
  All.Add(S47Week::HailFirst);All.Add(S47Week::HailAgain);All.Add(S47Week::HailGiveUp);
  for(const TCHAR* T:{ThoughtLocked(),ThoughtLockedIn(),ThoughtStuck(),ThoughtHeld(),ThoughtLeftEarly(),S47Week::TraceB,S47Week::TraceCOld,S47Week::TraceCNew,S47Week::TraceD,S47Week::TraceE})All.Add(T);
  FString Bad;
  for(const FString& T:All)
   if(!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("47"))||T.Contains(TEXT("8:15"))||T.Contains(TEXT("20:15"))||T.Contains(TEXT("Reyes"))||S47Hap::Concluding(T))Bad+=T.Left(48)+TEXT(" / ");
  Check(Bad.IsEmpty(),TEXT("patch 3's words are clean: Dale's hail, help and mornings, the slips, the thoughts ")+Bad);
  // What Dale says during it helps, but does not say what is in there.
  bool bNoWhat=true;
  for(const FString& T:HelpLines()){const FString L=T.ToLower();for(const TCHAR* Wd:{TEXT("creature"),TEXT("monster"),TEXT("arm"),TEXT("taken"),TEXT("alien"),TEXT("tall")})bNoWhat&=!FS47WeekCaseLocalWord(L,Wd);}
  Check(bNoWhat,TEXT("his help gives the bearing, the cover and the engine, never what it is"));
 }
 // TOM-1127-02 (s47.case.Endings): every way out of both week cases has its closing line (his voiced morning, its slip) and a page
 // that says what was concluded and what it means, one consequence each, and words that pass the happenings' list and the lint.
 {
  bool bEach=true,bOne=true,bPage=true;FString Bad;TSet<FString> Seen;
  for(const EOutcome O:{EOutcome::A,EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   bEach&=!MorningLines(O).IsEmpty()&&!FS47WeekCasePost::MorningLines(O).IsEmpty();
   for(const TCHAR* Place:{TEXT("the Alderete feed shed"),TEXT("the empty post in town")})
   {
    const bool bPostPlace=FCString::Strcmp(Place,TEXT("the empty post in town"))==0;
    const FEnding E=EndingFor(O,Place,bPostPlace);
    bEach&=!E.Concluded.IsEmpty()&&!E.Means.IsEmpty()&&!E.Short.IsEmpty()&&E.Concluded.Contains(Place)&&EndingToast(E).Len()<=60;
    bOne&=E.Pay>0||E.Attention>0||E.bWardTelex||E.bNoPay;
    const FString Page=EndingPage(TEXT("The Alderete feed shed"),5,E);
    bPage&=Page.StartsWith(TEXT("CASE CLOSED / THE ALDERETE FEED SHED"))&&Page.Contains(TEXT("CONCLUDED\n")+E.Concluded)&&Page.Contains(TEXT("WHAT IT MEANS\n")+E.Means)&&EndingToast(E).StartsWith(TEXT("CASE CLOSED: "));
    Seen.Add(E.Concluded);
    if(E.bWardTelex)bPage&=EndingPage(TEXT("The Alderete feed shed"),5,E,true).Contains(WardTelexBody(5))&&!EndingPage(TEXT("The Alderete feed shed"),5,E,false).Contains(WardTelexBody(5));
    for(const FString& T:{E.Concluded,E.Means,EndingToast(E)})
     if(!S47Hap::Clean(T)||!S47Script::LintText(T).IsEmpty()||T.Contains(TEXT("47"))||T.Contains(TEXT("Reyes"))||S47Hap::Concluding(T)||T.Contains(TEXT("\u2014")))Bad+=T.Left(48)+TEXT(" / ");
   }
  }
  const FString Ward=WardTelexPage(5);
  if(!S47Hap::Clean(Ward)||!S47Script::LintText(Ward).IsEmpty())Bad+=Ward.Left(48);
  Check(bEach&&Seen.Num()==10&&EndingFor(EOutcome::None,TEXT("x")).Concluded.IsEmpty(),TEXT("case endings: A to E each have a closing line on the walkie and a conclusion of their own, at the shed and the post"));
  Check(bOne&&EndingFor(EOutcome::A,TEXT("x")).bNoPay&&EndingFor(EOutcome::B,TEXT("x")).Pay>0&&EndingFor(EOutcome::C,TEXT("x")).Pay>0&&EndingFor(EOutcome::C,TEXT("x")).Pay==15&&EndingFor(EOutcome::D,TEXT("x")).Attention==10&&EndingFor(EOutcome::D,TEXT("x"),true).Attention==6&&EndingFor(EOutcome::E,TEXT("x")).bWardTelex,
   TEXT("case endings: one consequence each (A nothing paid, B and C field pay, D their attention, less in week three, E Dr. Ward's telex)"));
  Check(bPage,TEXT("case endings: the notebook page says CONCLUDED and WHAT IT MEANS (and Dr. Ward's words on a full telex roll), the toast CASE CLOSED in a few words"));
  Check(Bad.IsEmpty(),TEXT("case endings: the words pass the happenings' list and the lint ")+Bad);
 }
 OK&=FS47FarmShedDoor::SelfTest(Lines);
 OK&=FS47CaseEndBeat::SelfTest(Lines); // TOM-1127-02 (s47.case.Endings2)
 OK&=FS47ShedGlow::SelfTest(Lines);
 OK&=S47ShedSound::SelfTest(Lines);
 OK&=FS47FarmSearcher::SelfTest(Lines); // PLAN-CHECK-1 (patch 4)
 OK&=FS47WeekCase::SearchSelfTest(Lines); // PLAN-CHECK-1 (S47WeekCaseSearch.cpp: breach hold/knockback, flash-freeze, sound lures)
 OK&=S47CaseShot::SelfTest(Lines); // CASE-SHOT-20261204 (N-11, s47.week.CaseShot)
 {
  // WEEKPATCH5-20261202 (patch 5, F10 «force B/C/D/E → morning»): a forced way out is the state a real one settles in (Out, settled,
  // the door broken), so its morning comes by the machine's own rule: B to E on coming back to SARO, A the next morning from half past
  // eight; it is saved with its way out, and after its morning the case is done.
  const FPlan Q=PlanFor(11,2);
  const auto In=[](int32 Night,double Hour,bool bSaro){FIn I;I.Night=Night;I.Hour=Hour;I.BigNight=2;I.Rate=14.67;I.Dt=1;I.bAtSaro=bSaro;return I;};
  bool bBE=true;
  for(const EOutcome Out:{EOutcome::B,EOutcome::C,EOutcome::D,EOutcome::E})
  {
   FState F=DevOutState(Out,4);
   const bool bShape=F.Phase==EPhase::Out&&F.Outcome==Out&&F.bSettled&&F.bDoorBroken&&F.DoorNight==4&&DoorFor(F,5)==FS47FarmShedDoor::EState::Broken;
   const bool bAway=!StepState(F,Q,In(5,9.,false)).bMorning&&F.Phase==EPhase::Out;
   const bool bHome=StepState(F,Q,In(5,9.,true)).bMorning;
   const FState L=LoadState(SaveState(F));
   F.bMorning=true;const FOut Done=StepState(F,Q,In(5,9.1,true));
   bBE&=bShape&&bAway&&bHome&&L.Phase==EPhase::Out&&L.Outcome==Out&&L.bSettled&&L.bDoorBroken&&Done.bDone&&F.Phase==EPhase::Done;
  }
  FState A=DevOutState(EOutcome::A,4);
  const bool bANot=!StepState(A,Q,In(4,27.,true)).bMorning&&!StepState(A,Q,In(5,8.,true)).bMorning;
  const bool bAYes=StepState(A,Q,In(5,DaleHookAt+.1,false)).bMorning;
  Check(bBE&&bANot&&bAYes&&DevOutState(EOutcome::C,7).CaseNight==7,TEXT("F10 forced ways out: each settles as a real one (out, settled, the door broken, saved with its way out); B to E have their morning on coming back to SARO, A the next morning from half past eight, then the case is done"));
 }
 return OK;
}

// WEEKCASE-E-20261127: the one definition of «at the case's place» (the step's bAtFarm and FS47Taken::CaseTakeHere).
bool FS47WeekCase::WithinSite(const FVector& At){const FVector Door=ShedDoor();return FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Door.X,Door.Z))<FarmReach;}
bool FS47WeekCase::PlayerAtSite(const US47Main* Main) const
{
 if(!Main||!Main->Player||!Main->Web||Main->Web->Area()!=TEXT("saro"))return false; // the shed is SARO's ground (as the step's bAtFarm)
 const FS47DriveController* D=Main->World&&Main->World->bDriving?Main->World->CabDrive():nullptr;
 return WithinSite(D?D->Pos:Main->Player->Pos);
}

static TAutoConsoleVariable<int32> CvWeekLeaveEarly(TEXT("s47.week.LeaveEarlyThought"),1,TEXT("PLAY-1126-06: 1 leaving the farm on the week case's night before it can begin (two o'clock) gives one thought that says when it comes. 0: nothing."));
bool FS47WeekCase::LeaveEarlyOn(){return CvWeekLeaveEarly.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CvWeekTraces(TEXT("s47.week.OutcomeTraces"),1,TEXT("TOM-1127-02 / T13b: 1 the week case's ways out B to E each leave a record the morning after (the shed in the mirror, the same minute on the array, the prints by daylight, the things in the yard), as A does. 0: only A."));
bool FS47WeekCase::OutcomeTracesOn(){return CvWeekTraces.GetValueOnAnyThread()!=0;}

// ---------------------------------------------------------------- TOM-1127-02: the case closes in words (s47.case.Endings)
static TAutoConsoleVariable<int32> CvCaseEndings(TEXT("s47.case.Endings"),1,TEXT("TOM-1127-02 (Tom 27 Nov: cases must end clearly): 1 a week case closes, after his morning, with a toast, a notebook page (what was concluded, what it means) and one consequence by its way out (B, C field pay; C, D their attention; E a telex from Dr. Ward's office; A nothing paid), and a closed question on the OPS case board shows CONCLUDED with its explanation. 0: as before."));
bool FS47WeekCase::EndingsOn(){return CvCaseEndings.GetValueOnAnyThread()!=0;}
FS47WeekCase::FEnding FS47WeekCase::EndingFor(EOutcome O,const FString& Place,bool bPost)
{
 FEnding E;
 const auto Fill=[&Place](const TCHAR* Text){return FString(Text).Replace(TEXT("{place}"),*Place);};
 switch(O)
 {
 case EOutcome::A:
  E.Concluded=Fill(TEXT("It broke out of {place} with nobody from the station there."));
  E.Means=TEXT("Only the report is left. Nothing was seen, so nothing is paid and nothing goes to Dr. Ward.");
  E.Short=TEXT("It broke out. Nobody was there.");E.bNoPay=true;break;
 case EOutcome::B:
  E.Concluded=Fill(TEXT("It broke out of {place} a few minutes after I drove off. The array logged a burst."));
  E.Means=TEXT("A log and the damage, but nobody saw it happen. Paid as one field record.");
  E.Short=TEXT("It broke out after I drove off.");E.Pay=10;break;
 case EOutcome::C:
  E.Concluded=Fill(TEXT("I was at {place} when it broke out, and the array logged the same minute."));
  E.Means=TEXT("Seen and logged at once: the best record the station has of it. Paid as close work. Out there they know my truck now.");
  E.Short=TEXT("I saw it go. Same minute on the array.");E.Pay=15;E.Attention=6;break;
 case EOutcome::D:
  E.Concluded=Fill(TEXT("It came out at {place} while I was on foot. I left the truck and walked home in the dark."));
  E.Means=TEXT("Nothing is paid for a night on foot. Walking in the dark drew it nearer to the station.");
  E.Short=TEXT("It came out. I walked home.");E.Attention=bPost?6:10;break;
 case EOutcome::E:
  E.Concluded=Fill(TEXT("It came out at {place}, and I lost hours of that night."));
  E.Means=TEXT("Nothing I can put in a report. Dr. Ward's office wants the missing hours accounted for.");
  E.Short=TEXT("It came out. I lost hours.");E.bWardTelex=true;break;
 default:break;
 }
 return E;
}
FString FS47WeekCase::EndingPage(const FString& Title,int32 Night,const FEnding& E,bool bTelexFull)
{
 // A full telex roll: Dr. Ward's words go on the page instead, so that E's consequence is not lost.
 const FString Ward=bTelexFull&&E.bWardTelex?TEXT("\n\nFROM DR. WARD'S OFFICE\n")+WardTelexBody(Night):FString();
 return FString::Printf(TEXT("CASE CLOSED / %s\nNIGHT %d\n\nCONCLUDED\n%s\n\nWHAT IT MEANS\n%s%s"),*Title.ToUpper(),Night,*E.Concluded,*E.Means,*Ward);
}
FString FS47WeekCase::EndingToast(const FEnding& E){return TEXT("CASE CLOSED: ")+E.Short;}
FString FS47WeekCase::WardTelexBody(int32 Night)
{
 return FString::Printf(TEXT("The station log for night %d has a gap of several hours, and the truck was not where the log puts it. Account for those hours in the weekly report. Not over the radio."),Night);
}
FString FS47WeekCase::WardTelexPage(int32 Night)
{
 return FString::Printf(TEXT("SARO / FROM THE OFFICE OF DR. WARD\nRE: NIGHT %d\n\n%s"),Night,*WardTelexBody(Night));
}
void FS47WeekCase::CloseCase(US47Main* Main,EOutcome O,int32 Night,const FString& Title,const FString& Place,const TCHAR* Key)
{
 // FELT-0212 slice D (s47.field.Outcomes, S47FieldOutcome.h): every case's way out A to E also leaves one change in the world, on the
 // next return to SARO or Caliche (A, D, E town talk; B Earl on 1420; C the deputy's gates and a place pencilled), whatever the words
 S47FieldOutcome::CaseOutcome(Main,Key,Night,int32(O),Place);
 if(!EndingsOn()||!Main||!Main->Freeform)return;
 FS47FreeformSession* F=Main->Freeform.Get();
 // PLAN-CHECK-3: the church has its own words (S47WeekCaseChurch.h); the rest as before
 // WEEK4-CASE-20261202: the antenna field has its own words too (S47WeekCaseField.h)
 const FEnding E=FCString::Strcmp(Key,TEXT("church"))==0?FS47WeekCaseChurch::EndingFor(O):FCString::Strcmp(Key,TEXT("field"))==0?FS47WeekCaseField::EndingFor(O):EndingFor(O,Place,FCString::Strcmp(Key,TEXT("post"))==0);
 if(E.Concluded.IsEmpty())return;
 const FString DocId=FString::Printf(TEXT("freeform-weekcase-closed-%s-d%d"),Key,Night);
 // E: Dr. Ward's telex first; on a full roll (QueueTelex refuses) its words go on the notebook page, so the consequence stays
 bool bTelexFull=false;
 if(E.bWardTelex)
 {
  const bool bQueued=F->QueueTelex(DocId+TEXT("-ward"),TEXT("Dr. Ward's office"),FString::Printf(TEXT("SARO TELEX / DAY %d"),F->Day()),WardTelexPage(Night));
  bTelexFull=!bQueued&&!F->OnTelex(DocId+TEXT("-ward"))&&!F->InTelexTray(DocId+TEXT("-ward"));
  UE_LOG(LogS47WeekCase,Display,TEXT("S47: case ending: Dr. Ward's telex %s"),bQueued?TEXT("queued"):bTelexFull?TEXT("refused (roll full): on the notebook page instead"):TEXT("already there"));
 }
 if(Main->Story)
 {
  FS47Doc Doc;Doc.Id=DocId;Doc.Title=TEXT("Case closed: ")+Title;Doc.Kind=TEXT("fieldnote");Doc.Stamp=FString::Printf(TEXT("SARO / DAY %d"),F->Day());
  Doc.Page=EndingPage(Title,Night,E,bTelexFull);Doc.Transcript=Doc.Page;Main->Story->AddDoc(Doc);
 }
 int32 Paid=0;
 if(E.Pay>0)Paid=F->EarnSide(E.Pay,TEXT("week case record"));
 if(E.Attention>0&&F->Attention)F->Attention->Add(E.Attention,TEXT("the week case's way out"));
 if(Main->UI)Main->UI->Toast(EndingToast(E),8);
 UE_LOG(LogS47WeekCase,Display,TEXT("S47: case ending: %s, way out %s, night %d: page %s, $%d paid, attention +%.0f%s"),Key,OutcomeName(O),Night,*DocId,Paid,E.Attention,E.bWardTelex?TEXT(", Ward's telex"):TEXT(""));
}
