#pragma once
#include "CoreMinimal.h"

// TENSION-20261127 (Tom 27 Nov, TOM-1127-03; ~/scratch-bm/horror-flow-20261127/FORSLAG.md, DECISIONS 27 Nov: «først måle og innfri
// løfter (skive 1-2), så holde igjen (skive 3) etter én naturlig natt med logg»). The tension director's first layer over FS47Rhythm.
// Every part has its own switch; 0 = the game exactly as before.
//
//  s47.tension.Meter (1)     slice 1, measure only. The meter counts only what the player noticed (FS47Happenings::Noticed and
//                            OtherNoticed): hint 1, observation 2, glimpse 3, presence 5, danger met 10, planned scene 12; times 1.5
//                            under 40 m, 1.2 seen, 0.5 far off or on the radio. It falls 1 point per 10 game minutes. Each night has a
//                            row (Row: target, budget, peak window, highest level, rest), the phase (build, peak, rest, backstage) is
//                            followed, and what slice 3 would hold back is only counted ("would hold"). At the night's end one line:
//                            "S47: tension night N: target T felt F peak HH:MM rests R would-hold W, ...". Nothing is changed, nothing
//                            saved (a Continue starts the night's meter again at 0).
//  s47.tension.Credits (1)   slice 1b (STORY_ANALYSE T1, T5). The end credits only after the assessment night (night 30): from day 31,
//                            after the crew has left; and ROUTING 7's point 4 (April 1 to 13 collected from the operator before you) is
//                            taken out of the early telex of day 15 and comes as its own telex the morning after the letter was read.
//  s47.tension.Promises (1)  slice 2. A CROSSTALK circle is drawn only for what can be kept (a scenario at its real place, a night
//                            happening out on the land or the road, a lure); the rest keep their bearing in the notebook only. A circled
//                            act is reserved: it is not started elsewhere while the circle's window is open and the player has not come,
//                            and when the player arrives inside it, it is started there, under every rule of the rhythm as ever (tiers,
//                            hours, danger limits; a taking only ever FS47Taken::Gate's). Past its window (or dawn) the reservation goes.
namespace S47Tension
{
 SIGNAL47_API bool MeterOn();
 SIGNAL47_API bool CreditsOn();
 SIGNAL47_API bool PromisesOn();

 // ---- slice 1: the meter ----
 enum class EFelt : uint8 { Hint, Observation, Glimpse, Presence, Danger, Planned };
 enum class EPhase : uint8 { Build, Peak, Rest, Backstage };
 SIGNAL47_API const TCHAR* FeltName(EFelt F);
 SIGNAL47_API const TCHAR* PhaseName(EPhase P);
 // What the meter gets for one thing noticed, and what starting one costs of the night's budget.
 SIGNAL47_API double Points(EFelt F); // 1 2 3 5 10 12
 SIGNAL47_API double Cost(EFelt F);   // 1 2 3 4 8 10
 // How it was noticed (FS47Happenings::Noticed's Dist and How): Dist road metres, under 0 at the player, 1e5 and over far off or a
 // word on the radio. 1.5 under 40 m, 1.2 seen ("sight"), both 1.8; 0.5 far off or on the radio.
 SIGNAL47_API double Scale(double Dist,const FString& How);
 // The rhythm's level (ES47RhythmLevel as a number, 0 hint to 3 danger) and the file's tier (a presence in the glimpse tier is a glimpse).
 SIGNAL47_API EFelt FeltOf(int32 RhythmLevel,bool bGlimpseTier,bool bPlanned);
 // The planned scenes (the big night, the week's case, the siege): a peak of their own.
 SIGNAL47_API bool PlannedId(const FString& Id);
 // Another system's kind of encounter (FS47Happenings::OtherNoticed's Kind) when it is not a rhythm id. bKnown false: a guess (observation).
 SIGNAL47_API EFelt OtherFelt(const FString& Kind,bool& bKnown);

 // One night's row (FORSLAG 3.2). Night hours as FS47Happenings::NightHour (past midnight over 24). From night 31 the fourth week's
 // rows again (22 to 29), as "the same weeks, more dangerous" (DECISIONS 24 Nov).
 struct FRow
 {
  int32 Night=1;
  double Target=15,Budget=8;
  double PeakFrom=24,PeakTo=27.5; // where tonight's top is meant to fall
  EFelt MaxLevel=EFelt::Observation;
  double RestMin=45;              // game minutes of rest after a peak (shorter week by week)
 };
 SIGNAL47_API FRow Row(int32 Night);

 inline constexpr double DecayPerS=1./600.;   // a point per ten game minutes
 inline constexpr double PeakEndK=.6;         // a peak is over when the meter is under 60 % of the target
 inline constexpr double BackstageK=1.5;      // over 150 % of the target ...
 inline constexpr double BackstageS=20*60.;   // ... this long: backstage (or a second peak inside a rest)

 // Why slice 3 would hold a start back (shadow only): none, rest, backstage, tension_over (over the night's budget), over_level.
 enum class EHold : uint8 { None, Rest, Backstage, Over, Level };
 SIGNAL47_API const TCHAR* HoldName(EHold H);

 struct SIGNAL47_API FMeter
 {
  int32 Night=0;
  FRow R;
  EPhase Phase=EPhase::Build;
  double Value=0,Top=0,Felt=0,Spent=0;
  double LastClock=-1,FirstPeakClock=-1,TopClock=-1,RestUntil=-1,HighSince=-1;
  int32 Peaks=0,Rests=0,WouldHold=0,Notices=0,Starts=0;
  bool bPeakInWindow=false;
  // A new night (its row), nothing felt yet.
  void Begin(int32 InNight,double Clock);
  // The clock has moved: the fall, and the phase.
  void Step(double Clock);
  // Something noticed, worth Pts (Points times Scale).
  void Add(double Pts,double Clock);
  // Something started (FS47Rhythm::Began): its cost spent, and what slice 3 would have said of it (counted in WouldHold).
  EHold Began(EFelt F,double Clock);
  // The night's line for the log (without the "S47: " head).
  FString Line() const;
  // One line for F10.
  FString Panel() const;
 private:
  void Phases(double Clock);
 };

 // ---- slice 2: promises ----
 // What a caught CROSSTALK may circle under the switch: a lure, a scenario at its real place, a night happening out on the land or the
 // road. Off: everything with a bearing, as before.
 SIGNAL47_API bool Keepable(bool bOn,bool bLure,bool bRealPlace,bool bLandHappening);
 enum class EPromise : uint8 { None, Hold, Play, Kept, Gone };
 // A circled act's step: bCircled under the switch; bCame: its act has come tonight; bArrived: the player has been inside the circle;
 // Until: the circle's window (its act's time and FollowAfterS, or dawn if sooner). None: no promise (off, not circled). Hold: open,
 // not reached: the act is kept from starting elsewhere. Play: reached and not come: start it here now. Kept: come. Gone: past its window.
 SIGNAL47_API EPromise PromiseStep(bool bOn,bool bCircled,bool bCame,bool bArrived,double Clock,double Until);
 // The window's end: ActClock + FollowAfter, never past the dawn of the night it was caught in.
 SIGNAL47_API double PromiseUntil(double ActClock,double FollowAfter,double Dawn);
 // Review 27 Nov: the hold lets go ReleaseBeforeH (half an hour) before the act's own window closes (a drawn happening's From plus its
 // window, FS47Happenings::Due; a danger's DangerUntil), so that a promise the player ignores never swallows the act or the night's danger
 // slot. H: the night hour now (over 24 past midnight); OwnEndH: the act's own end in night hours, under 0 none known (then the circle's
 // window alone decides).
 inline constexpr double ReleaseBeforeH=.5;
 SIGNAL47_API bool HoldReleased(double H,double OwnEndH);
 // Whether a circled act is held from starting anywhere now: the switch, circled, caught and not followed, not started for it, the player
 // not come, inside its window, and not released (HoldReleased). FS47FreeformSession::CrosstalkHolds and FS47Happenings::MayStart.
 SIGNAL47_API bool Held(bool bOn,bool bCircled,bool bCaught,bool bPlayed,bool bArrived,double Clock,double Until,bool bReleased);
 // Why a promised happening is not started where the player came (nullptr: start it; bOnAlready: it is on, nothing to start, kept):
 // a day's second, a danger tonight did not draw, another danger on the ground, or the rhythm (bMay: FS47Happenings::MayStart).
 SIGNAL47_API const TCHAR* PlayRefusal(bool bOnAlready,bool bCameToday,bool bDanger,bool bDrawn,bool bOtherDanger,bool bMay);

 // ---- slice 1b: the credits after the assessment night ----
 // The credits may come on Today with the assessment on AssessDay: after its night (Today past the later of it and the crew's last
 // night). Off: as before (true).
 SIGNAL47_API bool CreditsAfterNight(bool bOn,int32 Today,int32 AssessDay,int32 LastNight);
 // ROUTING 7's point 4, its own telex the morning after the letter was read, when the early telex went without it (bSplit).
 SIGNAL47_API bool Part4Due(bool bSplit,bool bSent,bool bOutcomeLive,bool bRead,int32 ReadOn,int32 Today,double Hour);

 // ---- WAKE-FOR-BEAT-20261127 (s47.tension.WakeForBeat 1; Tom's playtest 27 Nov: «la meg ni og sov til 08 ... fikk mld fra dale om arrays
 // hadde snudd seg, spiller burde vel fått med seg det og kanskje fått vekt»). A rest at the station (the cot, OPS's REST) stops a little
 // before a night beat the player must feel: the night-1 turn of the array at 00:41 and a night's array burst (FS47Happenings::
 // MustFeelBetween). The drives are heard running outside (FS47Audio::StartMotors), a toast says so, and the beat plays live; the
 // player may lie down again. Never for a background thing, at most BeatWakesPerNight a night. 0: rests as before.
 SIGNAL47_API bool NightSpineOn();
 SIGNAL47_API bool WakeForBeatOn();
 inline constexpr int32 BeatWakesPerNight=2;
 inline constexpr double BeatWakeLeadS=45.;  // game seconds before the beat (a few real seconds at the night's pace)
 inline constexpr double BeatWakeMinS=30.;   // never sooner than this after the rest began
 inline constexpr double BeatMotorsS=9.;     // real seconds the drives are heard before the beat's own sound takes over
 // Whether an id is a beat the rest stops for (the array's own turn and burst); never anything else.
 SIGNAL47_API bool MustFeel(const FString& Id);
 // Where a rest from Now to Target stops for a beat at Beat (under 0: none), with WokenTonight such wakes already this night: Lead before
 // it, not sooner than MinS after Now, not past Target or the beat itself; -1 when it does not.
 SIGNAL47_API double BeatWakeAt(double Beat,double Now,double Target,int32 WokenTonight);
 SIGNAL47_API const TCHAR* BeatWakeToast();

 // ---- SUBSTITUTE-20261127 (s47.tension.Substitute 1; TODO PLAY-1127-A, Tom's playtest 27 Nov: 30 "X cannot happen where the player
 // is, so Y instead" with Y nearly always "the rhythm says not now", nights empty). FS47Happenings::StepSwap took the seed's first
 // stand-in that fits where the player is without asking the rhythm, so Y was too early in the game (too_early_day), outside its hours,
 // cooling down or never drawn, and could never start; X was gone with it. Now a stand-in is taken only when the rhythm would let it
 // start now, or says only "wait a moment" (SubstituteFits: the rest after something, the spacing after a start, the ground's slot);
 // with none, the draw is kept and waits for the player as before. Every non-start is said: the rhythm's own reason with "the rhythm
 // says not now", the swap that found no stand-in, and at the night's end each draw that never started and why (FS47Happenings::
 // LogLapsed). 0: as before.
 SIGNAL47_API bool SubstituteOn();
 // The rhythm's reason (FS47Verdict::Why; empty or None: it may) is only a moment's wait, which a stand-in may take.
 SIGNAL47_API bool SubstituteFits(const FString& Why);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
