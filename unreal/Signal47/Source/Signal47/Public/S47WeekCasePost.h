#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47WeekCase.h"
class US47Main;
class FS47CaseEndBeat;

// WEEK3-CASE-20261117 (round 12c, approved by Tom tonight): the week's case run once more, in week three, at the empty post in town.
// Freeform only. Nothing new to learn: it is the shed's machine (FS47WeekCase::StepState, its phases, its ways out A to E, its save
// rules) with its own place, hours and words, woven into what week three already has.
//   Who     whoever went from their post in Caliche between PostFrom and PostUntil (FS47Townsfolk, the late post of
//           S47PredecessorLate.cpp). Their place of work (FS47Townsfolk::WorksAt) is the case's place. Nobody gone then: no case.
//   Night   one night in FirstNight to LastNight (16 to 21), after the day they went and before they are back (BackDay), from the
//           seed, and kept two nights clear of week three's big night (FS47Happenings round index 2, nights 16 to 19) where the window
//           lets it (PlanNight). Checked again until it begins (Recheck): back early, it is let go; a big night moved onto it shifts it.
//   Hook    the morning before, Dale on the walkie (or his slip by the phone): the empty place in town is on his needle after midnight.
//   Day     its evening, the night's one bearing slip points at the place (FS47Places::PointAt).
//   Night   half an hour before its arrival hour, Dale: it is on his needle again. Until it begins, the night's events hold off
//           (HoldsPlace), as the farm's do for the shed.
//   Phase1  on arrival, never before the glimpse hour (S47NightTiers::GlimpseHour) and late enough that its own few minutes end
//           after Story's minute (about half past one): every light on, the telephone or the radio going to nobody, the lamp uneasy. Kept: a
//           field record of the place at night (paid as one), and the empty post's own trace if it was not kept by day.
//   Phase2  knocking from inside the door, only once the tiers would let its breach be a full meeting (S47NightTiers::Allows Full),
//           and never into Story's minute (FS47WeekCase::MayEscalate).
//   Phase3  the glass of the door goes outward; something breathes along the front. Staying through it (C or D) finds the message
//           pad on the counter: the missing one's note of a line man from ROUTING 7. Close work pays outside the allowance.
//   Out     its morning: Dale's words follow the way out (A's faint record, as the shed's).
// The tiers are only asked (S47NightTiers), never changed here. Saved as "weekPost" (ListedSaveKeys); an older save has none, and a
// game already past LastNight never gets it.
class FS47WeekCasePost
{
public:
 using EPhase=FS47WeekCase::EPhase;
 using EOutcome=FS47WeekCase::EOutcome;
 static constexpr int32 FirstNight=16,LastNight=21,BigRound=2,BigClear=2;
 // Metres from the place's front: within Reach is at it; once on the ground, leaving is past Leave.
 static constexpr double Reach=40.,Leave=70.;
 // Whoever went counts when they went from day PostFrom to PostUntil (FS47Predecessor's late post).
 static bool Counts(int32 GoneDay);
 // The case's night from the seed, the day they went, the day they are back (FS47Townsfolk::BackDay, from 08:00: the last night they
 // are still away is the one before it; 0 or less: not known), week three's big night (0 or less: not known), and the first night
 // it may still be (a shift for a big night that moved, MinNight). 0: none fits.
 static int32 PlanNight(int32 Seed,int32 GoneDay,int32 BackDay,int32 BigNight,int32 MinNight=0);
 // The clock's usual pace at night (game seconds a second of play), for arrival: phase one's own wait then ends after Story's minute.
 static constexpr double UsualRate=14.67;
 // The shed's plan with this case's waits and hours: arrival from the glimpse hour at the earliest (S47NightTiers), and late enough
 // that phase one's own wait ends after Story's minute at the usual pace (a few minutes there, not ten); the call half an hour before.
 static FS47WeekCase::FPlan PlanFor(int32 Seed,int32 Night);
 // The anchor the shed's machine reads as "the big night": two nights before the case, so that its hook falls the morning before.
 // -1: no case in this game (nobody went in the window, or the game is past it).
 static int32 AnchorFor(int32 PlannedNight,int32 Night);
 // Whether phase two may begin at this hour of the night (8 to 32), by the tiers: its breach, Phase2Len later at Rate, is full.
 static bool TierLets(double NightHour,double Rate,const FS47WeekCase::FPlan& P,int32 Night);

 struct FPost
 {
  FString Who,Place;   // "attendant", and their place on the catalogue ("gas")
  int32 Gone=0,Night=0; // the day they went, the case's planned night
  int32 Back=0;         // the day they come back (0: not known, an older save of this case)
 };
 static S47J::FObj SaveState(const FS47WeekCase::FState& S,const FPost& P);
 static void LoadState(const S47J::FObj& O,FS47WeekCase::FState& S,FPost& P);

 // On the ground now (phases one to three): FS47WeekCase::Holds asks this too.
 bool HoldsGround() const{return S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2||S.Phase==EPhase::Phase3;}
 static bool Holds(const US47Main* M);
 // From Dale's call until it begins at its place (the Night phase): no threat, major or presence on the ground starts that night, as
 // the farm is held for the shed (FS47WeekCase::HoldsFarm; the Director's and the night's events ask).
 bool HoldsPlace() const{return S.Phase==EPhase::Night;}
 static bool HoldsPlace(const US47Main* M);
 // LOOP-R13B-20261117: its whole night, from the slip hour to the end (FS47WeekCase::NightHoldsState, WeekCaseNightHolds).
 bool NightHolds(int32 Night,double Hour) const{return FS47WeekCase::NightHoldsState(S,Night,Hour);}
 // The message pad's words, by the place's own line: a telephone, or a radio.
 static FString PadText(bool bPhone);

 explicit FS47WeekCasePost(US47Main* Main):M(Main){}
 ~FS47WeekCasePost();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const{return SaveState(S,Post);}
 EPhase Phase() const{return S.Phase;}
 EOutcome Outcome() const{return S.Outcome;}
 const FPost& PostNow() const{return Post;}
 FString StateText() const;

 // Dale's lines (the self-test and the WAV list): the morning after each way out, his help when answered.
 static TArray<FString> MorningLines(EOutcome O);
 static TArray<FString> HelpLines();
 static TArray<FString> AllWords();

 // ---- F10 (S47LateCasesDev.cpp) ----
 // Tonight, now, past its hours, at the place of whoever is gone (any day): the night waiting for the player there.
 bool DevStart(FString& Why);
 void DevStop();
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 FS47WeekCase::FState S;
 FPost Post;
 FS47WeekCase::FState DevBefore;FPost DevPost;bool bDevBefore=false;
 TSharedPtr<uint8> Alive=MakeShared<uint8>(0);
 double LastClock=-1,Rate=14.67,TryIn=0,Paced=0,HookSince=-1,SaidIn=0,DaleUntil=0,KnockIn=0,BreathIn=0;
 TArray<FString> DaleLines;
 enum class EDale : uint8 { None, Hook, Night, Morning, Help };
 EDale DaleOwns=EDale::None;
 bool bRhythmBegan=false,bScriptsHeld=false,bLoop=false,bOmen=false,bHailed=false,bOnGround=false;
 void Find();
 bool Recheck(int32 Night);
 int32 BigWeekThree() const;
 bool PlaceAt(FVector& Door,double& Dist) const;
 FS47WeekCase::FIn ReadIn(double Dt,const FS47WeekCase::FPlan& P);
 void Apply(const FS47WeekCase::FOut& O,EPhase Was);
 void StepGround(double Dt);
 void Clean(const TCHAR* Why);
 void Keep(const FString& Id,const FString& Text,const FString& Toast);
 FString PlaceTitle() const;
 bool Dale(const TArray<FString>& Lines,EDale Who);
 void DaleHeard(EDale Who);
 void StepDale();
 void StepHail();
 void SayHook();
 void GiveSlip();
 void SayNightCall();
 void Morning();
 void MorningDone();
 // TOM-1127-02 (s47.case.Endings2): what the case ended with, lying at the place by day after its morning (S47CaseEndBeat.h).
 TSharedPtr<FS47CaseEndBeat> EndBeat;
 void StepEndBeat(double Dt);
 public:
 // TOM-1127-02 (s47.case.Endings2): the record ways out B to E leave the morning after, as the shed's (empty: none for that way).
 static FString TraceText(EOutcome O);
 static FString TraceKey(EOutcome O,int32 Night);
};
