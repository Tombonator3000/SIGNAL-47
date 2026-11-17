#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47WeekCase.h"
class US47Main;

// WEEK3-CASE-20261117 (round 12c, approved by Tom tonight): the week's case run once more, in week three, at the empty post in town.
// Freeform only. Nothing new to learn: it is the shed's machine (FS47WeekCase::StepState, its phases, its ways out A to E, its save
// rules) with its own place, hours and words, woven into what week three already has.
//   Who     whoever went from their post in Caliche between PostFrom and PostUntil (FS47Townsfolk, the late post of
//           S47PredecessorLate.cpp). Their place of work (FS47Townsfolk::WorksAt) is the case's place. Nobody gone then: no case.
//   Night   one night in FirstNight to LastNight (16 to 21), after the day they went, from the seed, and kept two nights clear of
//           week three's big night (FS47Happenings round index 2, nights 16 to 19) where the window lets it (PlanNight).
//   Hook    the morning before, Dale on the walkie (or his slip by the phone): the empty place in town is on his needle after midnight.
//   Day     its evening, the night's one bearing slip points at the place (FS47Places::PointAt).
//   Night   half an hour before the glimpse hour (S47NightTiers::GlimpseHour), Dale: it is on his needle again.
//   Phase1  on arrival from the glimpse hour: every light on, the telephone or the radio going to nobody, the lamp uneasy. Kept: a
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
 // The case's night from the seed, the day they went, and week three's big night (0 or less: not known). 0: none fits.
 static int32 PlanNight(int32 Seed,int32 GoneDay,int32 BigNight);
 // The shed's plan with this case's waits and hours (the call half an hour before the glimpse hour, arrival from it).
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
 };
 static S47J::FObj SaveState(const FS47WeekCase::FState& S,const FPost& P);
 static void LoadState(const S47J::FObj& O,FS47WeekCase::FState& S,FPost& P);

 // On the ground now (phases one to three): FS47WeekCase::Holds asks this too.
 bool HoldsGround() const{return S.Phase==EPhase::Phase1||S.Phase==EPhase::Phase2||S.Phase==EPhase::Phase3;}
 static bool Holds(const US47Main* M);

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
};
