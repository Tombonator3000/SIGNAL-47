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
 // TONIGHT-20261201 (slice 8): the meter at each quarter hour of the clock from the night's start (CurveFrom, the first one), at most
 // CurveMost; F10's «I kveld» draws it (CurveDigits).
 TArray<float> Curve;
 double CurveFrom=-1;
 static constexpr int32 CurveMost=96;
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

 // ---- TRIGGERS-20261201 (slice 5, s47.tension.Triggers 1; FORSLAG 2.2): triggers at the player ----
 // Six conditions a scripted event (S47Script::CondHolds, its trigger's "if" and an event beat's "if"/"wait") can wait for, each reading
 // state the game already has (FS47ScriptPlayer::Now fills it): lamp_on, lamp_off (the lamp, M->Night->Flashlight); engine_off (the
 // truck's engine not running, US47World::EngineOn); still_for (Num seconds, at least StillLeastS, without moving more than StillSlackM);
 // looked_away (the trigger's middle, or the place Arg, seen LookSeenS on end and then out of view Num seconds, at least LookAwayS);
 // door_shut_behind (Arg a door's id: the player is indoors and that door is shut, AS47Web::IsDoor and IsDoorOpen). They only ever choose
 // WHEN inside what a script's own rules allow (tiers, hours, big events, Ready): never more. And a night happening turned away for
 // where the player is (FS47Happenings::PlaceRefusal) becomes an offer that waits at its place: its window runs to the night's danger
 // window's end (DangerUntil, 05:00) instead of lapsing, so it comes when the player gets there (OfferUntil). 0: the six never hold (a
 // script that asks for one never starts, as an unknown condition before) and draws keep their own windows, exactly as before.
 SIGNAL47_API bool TriggersOn();
 SIGNAL47_API bool TriggerCond(const FString& If);
 SIGNAL47_API const TArray<FString>& TriggerConds();
 inline constexpr double LookSeenS=1.,LookAwayS=2.,StillLeastS=1.,StillSlackM=.4;
 // looked_away's watch: Seen the seconds the thing has been in view on end; Away the seconds out of view since it was (bSeen).
 struct SIGNAL47_API FLookAway
 {
  double Seen=0,Away=0;
  bool bSeen=false;
  void Step(bool bLooking,double Dt);
  bool Holds(double AwayS) const;
 };
 // still_for's watch: For the seconds the player has stood within StillSlackM of Anchor.
 struct SIGNAL47_API FStill
 {
  FVector2D Anchor=FVector2D::ZeroVector;
  double For=0;
  bool bSet=false;
  void Step(const FVector2D& At,double Dt);
  void Reset(){*this=FStill();}
 };
 // A drawn happening's window end (night hours) as an offer: OwnEnd, or with the switch on and turned away for its place tonight, on to
 // DangerUntil (never shorter than its own).
 SIGNAL47_API double OfferUntil(bool bOn,bool bPlaceRefused,double OwnEnd,double DangerUntil);

 // ---- FINALE-20261201 (slice 7, s47.tension.Finale 1; FORSLAG 3.4): night 30, a climax the player feels ----
 // The crew's leaving (S47AlienAgenda's leaving show over the array, from 01:30) waits for the player at SARO: it starts only with the
 // player out in SARO's yard or on its roof, or from FinaleLatestH (04:00) wherever it can be seen as before (the yard or the road).
 // As it starts the power goes (the feeder, FS47FreeformSession::SetPowerFault) and the array turns by itself toward the bearing they
 // leave on (the first night's turn again); Dale is not on the walkie from FinaleSilentFromH (23:00) to dawn. With s47.tension.Finale47
 // (0, Tom decides: FORSLAG 6, question 5) the gathered line hangs FinaleHoldS (47) seconds before it goes. 0: as before.
 SIGNAL47_API bool FinaleOn();
 SIGNAL47_API bool Finale47On();
 SIGNAL47_API bool LeaveYoursOn(); // N-79 (s47.tension.LeaveYours, 1): the leaving bearing is the place they followed the player most; 0: 305
 inline constexpr double FinaleLatestH=28.,FinaleSilentFromH=23.,FinaleHoldS=47.;
 // Whether the leaving show may start now (H night hours): the switch off, at SARO out of doors, or from FinaleLatestH.
 SIGNAL47_API bool FinaleMayStart(bool bOn,double H,bool bAtSaroOut);
 // Whether Dale keeps off the walkie at H night hours on Night: the switch and the leaving show (bShowOn) on, night 30 only (never a
 // later cycle's leaving night), from FinaleSilentFromH to dawn (30, 06:00), and only while the leaving is to come or under way (bOver:
 // the lights have left and the show is over).
 SIGNAL47_API bool FinaleSilent(bool bOn,bool bShowOn,int32 Night,bool bOver,double H);
 // When the county gives the finale's cut back: FinalePowerMin minutes on, never past dawn (06:00) of the night of Clock, and never
 // sooner than a minute on. The assessment's day (day 30) is before night 30, so it starts with power; day 31 does too.
 inline constexpr double FinalePowerMin=90.;
 SIGNAL47_API double FinalePowerBack(double Clock);
 // The seconds the gathered line hangs: FinaleHoldS with both switches, else 0 (the show's own hang).
 SIGNAL47_API double FinaleHold(bool bOn,bool b47);
 // N-10 (s47.tension.FinaleReads, 1; night 4-5 Dec RANKING): night 30's finale shows what the player saw. By the time the finale show starts the
 // array already stands as the month left it, put out of the player's sight (at the latest at once as the show starts): this many dishes face SARO's control room window, put there without being seen to move
 // (S47DreadArray, SnapDish), as many as the ArrayFaces beats the player noticed (0 to 3). The telex of night 29 and 30 (S47DreadPrinter)
 // gets one row for the last thing the player saw. Does not touch Finale47. 0: as before (no dishes put, no row).
 SIGNAL47_API bool FinaleReadsOn();
 inline constexpr int32 FinaleReadsMax=3;
 // The dishes to put: -1 when it is not to be done (off, or not night 30); else Noticed clamped to 0..FinaleReadsMax.
 SIGNAL47_API int32 FinaleReadsCount(bool bOn,int32 Night,int32 Noticed);

 // ---- TONIGHT-20261201 (slice 8: F10's «I kveld»; FORSLAG 4.3) ----
 // The panel's text for tonight from the meter (Panel's numbers in full, the night's row, the meter over the clock in quarter hours,
 // the last reasons it would have held something back) and the night to jump to (F10's «Hopp til natt N»).
 SIGNAL47_API FString TonightText(const FMeter& Mt,const TArray<FString>& Holds);
 // The clock F10's jump to night N lands on: 20:00 that evening ((N-1) days on from the first day's midnight); under 0 when it is not
 // ahead of Clock (the clock only goes forward).
 SIGNAL47_API double JumpClock(int32 Night,double Clock);
 // A curve of Values (the meter at each quarter hour) against Target as one line of digits 0 to 9 (9: at or over the target).
 SIGNAL47_API FString CurveDigits(const TArray<float>& Values,double Target);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
