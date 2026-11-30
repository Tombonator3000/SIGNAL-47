#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Observe.h"
#include "S47AlienProfile.h"

// Tom, 31 October 2026: a curious, shy Roswell is an actual moving observer,
// not a silhouette that pops away. This controller owns no world objects or saves.
// Positions/directions use the game's metre-based three.js coordinates, Y up.
// ALIEN-AI-CONTRACT-20261122 (S47Observe.h): FInput is the world as it is, the player's true place with it, for the senses only.
// Sense makes this step's clues from it (seen, heard, held, told: a place, an age, a source); Decide decides from those clues alone and
// has no FInput to read. Tick is the two, step by step. FS47RoswellBrain decides for each small one FS47RoswellGroup moves, as the
// small one's one decision owner (FS47SmallOne, S47SmallOne.h) asks it: its Roswell role.
class SIGNAL47_API FS47RoswellBrain
{
public:
 enum class EMode : uint8 { Stand, Curious, Hunt };
 enum class EState : uint8 { Idle, Listen, Stalk, Peek, Hide, Flee, Hunt, Search, Contact };
 struct FPoint
 {
  FString Id;
  FVector Pos = FVector::ZeroVector; // planted feet, on the real ground or roof
  bool bCover = false, bRoof = false, bWindow = false;
 };
 struct FNoise
 {
  FVector At = FVector::ZeroVector; double Loudness = 1.;
  // ALIEN-AI-RISK-20261120: made by the player's own body or hands (the walkie, breath, a camera's flash, a thing set down): it
  // tells where the player is. Not so, it is a thing somewhere (a stone, a can landing): a lure, which a curious one goes to look
  // at. What the sound is, as its maker says; never how near the unseen player happens to stand to it.
  bool bOwn = false;
  FNoise() = default;
  FNoise(const FVector& InAt, double InLoudness, bool bInOwn = false) : At(InAt), Loudness(InLoudness), bOwn(bInOwn) {}
 };
 struct FInput
 {
  bool bHeld = false, bPlayerValid = true, bFlashlight = false;
  bool bCanContact = true; // a visible driver is protected by the cab even if a sight ray passes glass
  FVector PlayerFeet = FVector::ZeroVector, PlayerEye = FVector::ZeroVector;
  FVector PlayerForward = FVector(0,0,-1);
  // Measured movement, not a key held while the player is blocked by a wall.
  double PlayerSpeed = 0.;
  // SNEAK-20261108: how low the player keeps, 0 standing to 1 crouched (AS47Walker::Sneak). Seen and heard from less far (S47Sneak.h).
  double PlayerQuiet = 0.;
  TOptional<FNoise> Noise;
  // ALIEN-AI-RISK-20261120: every sound of this tick beside Noise (Offer). The ears take each through their own rules (reach, the
  // wind, what stands between) and go by the one heard best; none is picked for them beforehand.
  TArray<FNoise,TInlineAllocator<6>> Sounds;
  // WEATHER-20261108: how far sounds carry now, 1 on a still night; a strong wind covers steps and breath (down to about half).
  double HearScale = 1.;
  // M5 (13 November): how far it sees the player now, 1 at a half moon; a full moon further, no moon or blowing sand less far, a lit
  // lamp never less (S47Weather::SightScale, from FS47RoswellGroup in a live Freeform game). Times S47Sneak's reach, never touching it.
  double SightScale = 1.;
  // A visit's attention (FS47VisitAttention): stop and face this, a lamp or a sound, easing back from it at HoldBack m/s.
  // Comes from outside on each tick, so nothing of it is in a save and Story never sets it. Never changes the mode.
  TOptional<FVector> HoldLook;
  double HoldBack = 0.;
  bool bHoldHeard = false; // a sound, not a lamp: it now also knows where to look next
  // LOOP-R10B: the stare rule holds this body now (S47Stare::Applies, from the owner: a meeting's own body, night five on, full
  // hours). Stared at too long it freezes instead of running, and moves in again only while looked away. Off: as before.
  bool bStareFreeze = false;
  // ALIEN-AI-CONTRACT-20261122: a rumour with a place, an age and a source (a radio or scanner report, a door found open), from its
  // owner. Taken as where the player is when it sees and hears nothing newer. Unset: none (no owner tells one yet).
  TOptional<FS47Clue> Told;
 };
 // ALIEN-AI-CONTRACT-20261122: what the owner allows or asks this step, apart from what it knows: none of it is where the player is.
 struct FRules
 {
  bool bHeld = false;        // paused
  bool bCanContact = true;   // FInput::bCanContact
  bool bStareFreeze = false; // FInput::bStareFreeze
  double HoldBack = 0.;      // FInput::HoldBack: how fast to ease back from what holds it (FS47Observed::Held)
  // PHOTO-SNEAK-20261130 (2, s47.sneak.Stare): the player crouched with the lamp off (S47Sneak::LowAndDark of PlayerQuiet and
  // bFlashlight): it stands S47Sneak::StareSeconds of being looked at before it runs (NoticeLimit), a hiding one stands that long
  // before it runs again, and its peek or show at cover lasts twice as long (StayEnd). False with the switch at 0: as before.
  bool bLowDark = false;
 };
 static FRules RulesOf(const FInput& In);
 // PHOTO-SNEAK-20261130 (2): pure. How long it may be looked at (Noticed) before it runs; when a peek entered at EnteredAt with its
 // end at DecisionAt now ends; how long a hiding one stands a look before it runs again.
 static constexpr double NoticeRun = .65, HideLook = 1.2;
 static double NoticeLimit(bool bLowDark);
 static double StayEnd(double EnteredAt, double DecisionAt, bool bLowDark);
 static double HideLookFor(bool bLowDark);
 struct FWorld
 {
  TArray<FPoint> Points;
  // A complete route, omitting From and ending at To. Empty means no route;
  // no direct fallback is attempted when this callback rejects a route.
  TFunction<TArray<FVector>(const FVector&,const FVector&)> FindPath;
  // False means deferred by the shared frame budget, not an unreachable goal.
  TFunction<bool()> PlanningReady;
  // Return the physically supported foot position for this short movement.
  // Empty rejects the step; never bypass CanStand/CanMove after grounding it.
  TFunction<TOptional<FVector>(const FVector&,const FVector&)> GroundedStep;
  TFunction<bool(const FVector&,const FVector&)> CanMove;
  TFunction<bool(const FVector&)> CanStand;
  // Opaque world geometry blocks a ray; glass may be clear. Ignore all the
  // small aliens themselves in this adapter, never the walls/closed doors.
  TFunction<bool(const FVector&,const FVector&)> Sight;
  // 0 is free. Values >=1 reserve the point for another nearby individual.
  TFunction<double(const FVector&)> Occupancy;
  // PLAY-31-19 (a small one stood stuck in a doorway): where it may stand nearest when where it stands no longer is (a door shut on
  // it, an opened leaf swung over it, the doorway's walk zone shut with the door), the way back (BackYaw) before the way on, by
  // NearestFree. Empty: nothing near enough (it stays, as before). Unset: no such help (the old behaviour).
  TFunction<TOptional<FVector>(const FVector& At,double BackYaw)> FreeFrom;
 };

 void Start(EMode InMode, const FVector& At, double Facing, int32 Seed);
 void SetMode(EMode InMode);
 S47J::FObj Save() const;
 bool Restore(const S47J::FObj& Saved);
 void Tick(double Dt, const FInput& In, const FWorld& World);
 // ALIEN-AI-CONTRACT-20261122: its eyes and ears this step, from where it stands now: the only reader of the player's true place.
 FS47Observed Sense(const FInput& In, const FWorld& World) const;
 // On what it knows alone: Tick's steps (at most .05 s each, Dt capped at .25 s) on these clues, the same clues every step.
 void Decide(double Dt, const FS47Observed& Obs, const FRules& Rules, const FWorld& World);
 // ALIEN-AI-RISK-20261120: the owner hands this tick's sounds (the walkie, breath, a thing that fell) over through here: all of
 // them, for the ears to choose among (FInput::Sounds). Before, the loudest at its source less the distance was picked here first,
 // and a loud thing behind a wall could hide a weak one that was heard (S47AlienAIRisk's test of two sounds at once).
 void Offer(FInput& In, TConstArrayView<FNoise> Sounds) const;

 EMode Mode = EMode::Curious;
 EState State = EState::Idle;
 FVector Pos = FVector::ZeroVector, Velocity = FVector::ZeroVector;
 FVector LastKnownPlayer = FVector::ZeroVector, LookTarget = FVector::ZeroVector;
 double Yaw = 0, HeadYaw = 0, Crouch = 0, DistanceTravelled = 0;
 double Age = 0, StateAge = 0, MemoryAge = 0, Noticed = 0;
 bool bHasPlayerMemory = false, bSeesPlayer = false, bPlayerSeesMe = false;
 bool bContact = false, bStandDone = false, bAtGoal = true;
 // ALIEN-AI-CONTRACT-20261122: what its memory of the player (LastKnownPlayer) rests on now. Not saved: a restored one says sight.
 ES47From KnownBy = ES47From::Sight;
 bool bPlanningDeferred = false;
 FString TargetId;

 FVector Eye() const { return Pos+FVector(0,1.08-.42*Crouch,0); }
 const TArray<FVector>& Route() const { return Path; }
 /** A hunt's pace (m/s): once it sees the player, and searching where it last did. FS47Fatigue keeps a tired run above the first. */
 static constexpr double HuntSeenSpeed=2.8,HuntSearchSpeed=1.15;
 static const TCHAR* ModeName(EMode Value);
 static const TCHAR* StateName(EState Value);
 static bool SelfTest(TArray<FString>& Lines);

 // The body's sneak is a clip with its own rhythm of steps, set by the owner every tick: it goes steadily at the same
 // pace as the steps and stops, and stops now and then to listen, in place of StalkPulse.
 bool bSteadySneak = false;
 // ROSWELL-SNEAK-20261106-09 (S47SneakFear): set by the owner every tick, as bSteadySneak is. bSneakFear: a shy one (curious, not
 // leaving: Fearful) sneaks afraid. SneakPace (m/s, 0 none): it sneaks no faster, a few steps at a time with a hesitation between, in
 // place of the steady pace. A fresh sound (after a quiet spell, or from somewhere else) or a lamp coming on it startles it: StartleAge
 // goes to 0 (StartleAt where the sound was heard, the heard clue's place; a lamp gives none), and with bFearStartle it stands stock
 // still for FearHold seconds, unless it runs. The body (FS47RoswellMotion) shows it. Not saved: a fright lasts a moment.
 bool bSneakFear = false, bFearStartle = false;
 double SneakPace = 0;
 double StartleAge = 1e6, FearHold = 0;
 FVector StartleAt = FVector::ZeroVector;
 bool bStartleLamp = false;
 bool Fearful() const { return bSneakFear && Mode == EMode::Curious && !bLeaving; }
 // ALIEN-GOALS-20261124 (S47AlienProfile.h, the small ones' card: investigate, show, observe). Set by its owner every tick
 // (FS47SmallOne::Tick, s47.alien.Goals), as bSteadySneak is; off, it does exactly as before. On, a curious one picks its next intent
 // from its card's goals on what it knows (its memory: LastKnownPlayer, how old, by what; whether it feels looked at), at the two
 // places it chooses: where to go next (Choose: observing, it keeps ObserveM off where it knows the player, hidden from there better
 // still; investigating a fresh sound, as before) and as it comes to its cover (Show: now and then, unwatched, it stands up plain to
 // see there for ShowSeconds instead of its low peek, then slips away to other cover: its flight). GoalNow: the last choice (tests,
 // the log). Not saved: a restored one chooses again.
 bool bGoals = false;
 // Its Show is a glimpse (FS47SmallOne::MayShow, set by its group each step: the glimpse hours, once a night at a place); false it
 // observes without standing up. Off unless its owner grants it.
 bool bMayShow = false;
 // Its body is on the player's screen now (set by its group each step, as bMayShow; the peek's own "seen" asks the same with its look).
 bool bDrawn = false;
 // A show the player saw: looked at it (bPlayerSeesMe) while it was drawn, within its ShowSeconds. Only such a show spends the night's
 // glimpse; its owner takes it once (TakeSeenShow). Cleared by Start, so a reused or restored body never carries one over.
 bool bShowSeen = false;
 int32 SeenShows = 0;
 bool TakeSeenShow() { const bool bWas = bShowSeen; bShowSeen = false; return bWas; }
 S47AlienProfile::EGoal GoalNow = S47AlienProfile::EGoal::Num;
 int32 Shows = 0;
 bool Showing() const { return bShowing; }
 S47AlienProfile::FGoalIn GoalIn() const;
 // FIELD-CHASE-20261114 (S47FieldChase.h): a hunt that has lost the player looks round the last place it saw or heard them, in a
 // ring of SearchRadius, for SearchFor seconds, and then lets them go (GaveUps counts it; it is the owner's to end the hunt). 0: as
 // before, a short look at the last place and back to stalking. Set by the owner with the mode; not saved, as a visit is not.
 double SearchFor = 0, SearchRadius = 3.5;
 int32 GaveUps = 0;
 bool Searching() const { return SearchLeft >= 0; }
 // LOOP-R10B (S47Stare): how many times a stare has frozen it, and whether it stands frozen or creeps in now. Not saved, as a visit's
 // search is not: a restored body starts unfrozen.
 int32 Freezes = 0;
 bool Frozen() const { return FrozenFor >= 0; }
 bool Creeping() const { return CreepAge >= 0; }
 // VISIT-SHAPE-20261117 (S47VisitShape): it goes now, away from From, cover to cover, never back to peek, no stare, no lamp holds it;
 // the owner takes it away out of the player's view. Not saved: a restored body that was leaving is let go again by its owner (life
 // spent, or the visit's release). From is the owner's (s47.alien.Contract 0 gave the player's true feet).
 void Leave(const FVector& From);
 // ALIEN-AI-CONTRACT-20261122: away from what it knows: where it last saw, heard or was told of the player; knowing nothing, away from
 // what it was facing (it turns its back on what it watched). Never from where the player truly is.
 void Leave();
 bool Leaving() const { return bLeaving; }

 // PLAY-31-19 (Tom, playtest 31 October, picture 17: the figure stood in the closed entrance door). Every step and every route of
 // the small ones begins where they stand (FS47RoswellWorld::MoveAllowed and Path ask IsStandable of the start), so one that a door
 // shut on, or an opened leaf swung over, had no step and no route left and stood in the door for good. Set by the owner each tick
 // (s47.alien.DoorUnstick): it then jerks out of the door at once, the nearer way (back the way it came first, through when it is
 // most of the way through), low and quick, never through a shut leaf and never in one jump, and cowers a moment by the door;
 // pressed against a doorway it cannot pass (a step refused there three times running) it turns back to where it was a few metres
 // before. Off: as before. Not saved: a restored body that stood in a door is not put back (FS47RoswellGroup::Restore).
 bool bFreeDoorways = false;
 static constexpr double FreeSpeed=1.8, FreeReachM=1.2, FreeCheckEvery=.5, FlinchSeconds=.9, TrailM=1.5;
 static constexpr int32 TurnBackAfter=3;
 int32 Unsticks = 0, TurnBacks = 0;
 bool Freeing() const { return bFreeing; }
 // Just out of a door that shut on it: low and afraid for a moment (the owner plays its clip).
 bool Flinching() const { return FlinchLeft > 0; }
 // The nearest place at or within Reach of At that Planted takes (it returns the planted feet there, or nothing), in rings out from
 // At; in a ring the way back (BackYaw) first. ClearWay(At, To): nothing solid crosses the short way out (what At stands in excepted).
 static TOptional<FVector> NearestFree(const FVector& At, double BackYaw, double Reach,
  TFunctionRef<TOptional<FVector>(const FVector&)> Planted, TFunctionRef<bool(const FVector&,const FVector&)> ClearWay);
 // PLAY-31-19 (s47.alien.DoorPass2, set by the owner each tick as bFreeDoorways): a door it knows of changed (the owner compares the
 // doors each frame). Shut: a route whose rest crosses Doorway (the door's walk zone, Three metres X/Z) is dropped now and asked again
 // at once, instead of walking up to the shut leaf and being refused there. Opened: one with no route that waits to ask again asks
 // now (a shut door was why it had none). Off (bDoorPass2 false): nothing, as before. DoorReplans counts both.
 bool bDoorPass2 = false;
 int32 DoorReplans = 0;
 void DoorChanged(const FBox2D& Doorway, bool bOpen);
 // Whether the rest of its route (from where it stands) crosses Box, widened by its radius.
 bool RouteCrosses(const FBox2D& Box) const;
 // PLAY-31-19 (-S47AlienDoorTest): an errand set by a test: it walks to Errand at ErrandSpeed by its own routes, steps and doorway
 // rules (Plan, Move, FreeStep, TurnBackStep) and decides nothing else; a route refused, it asks again after 2 s, as a stalking one
 // does (sooner only when bDoorPass2 tells it a door opened). Unset: as before. Not saved.
 TOptional<FVector> Errand;
 double ErrandSpeed = 1.2;
 int32 ErrandPlans = 0;
 int32 RouteLeft() const { return FMath::Max(0,Path.Num()-NextPoint); }
private:
 bool bFreeing = false, bTurnBack = false;
 FVector FreeTo = FVector::ZeroVector, BlockedAt = FVector::ZeroVector, Trail = FVector::ZeroVector, TrailMark = FVector::ZeroVector;
 double FreeCheckAt = 0, FreeAge = 0, FlinchLeft = 0, BlockedLast = -10;
 int32 Blocked = 0;
 // PLAY-31-19: out of a door (true while it takes this step), and the turn back from a doorway it cannot pass.
 bool FreeStep(double Dt, const FWorld& World);
 bool TurnBackStep(const FWorld& World);
 void ResetDoorway();
 void ErrandStep(double Dt, const FWorld& World);
 bool bLeaving = false;
 FVector LeaveFrom = FVector::ZeroVector;
 double StareLooked = 0, FrozenFor = -1, CreepAge = -1;
 FRandomStream Random;
 TArray<FVector> Path;
 int32 NextPoint = 0, ChoiceCursor = 0;
 double DecisionAt = 0, RepathAt = 0, ContactCool = 0, HeardAge = 1e6, LastListenAt = -10.;
 double DesiredCrouch = 0, DesiredSpeed = 0;
 bool bTargetCover = false, bTargetRoof = false, bTargetWindow = false;
 FVector Goal = FVector::ZeroVector, LastPlayerEye = FVector::ZeroVector;
 // PHYSICS-20261108: the last sound it heard from somewhere other than where the player is (a thrown stone, a can), and how long
 // ago. Heard while it could see the player, it is taken for them as soon as it no longer does (bLurePending); a curious one also
 // goes to look there (bGoLook). Not saved: a noise lasts a moment.
 FVector NoiseAt = FVector::ZeroVector;
 double NoiseAge = 1e6;
 bool bLurePending = false, bGoLook = false;
 // STONE-LURE-20261109: which of GoLook's places (the spot, then a little short of it) is tried next. Kept across ticks, as
 // ChoiceCursor is: the group grants one route a tick, so a spot with no route (a stone by a wall) has to give way to the next one
 // on the following tick, not be asked for again each tick until the sound is too old.
 int32 LookTry = 0;
 // FIELD-CHASE-20261114: the ring round the last place, while it lasts (SearchLeft under 0: not searching).
 double SearchLeft = -1, SearchTurn = 0;
 FVector SearchCentre = FVector::ZeroVector;
 // ROSWELL-SNEAK-20261106-09: how long nothing has been heard, and where the last sound was; whether a lamp was on it the step before;
 // an afraid sneak's spell (bFearGo: stepping, else hesitating) and what is left of it.
 double QuietFor = 1e6, FearBeat = 0;
 FVector LastSoundAt = FVector::ZeroVector;
 bool bLampBefore = false, bFearGo = false;
 // ALIEN-GOALS-20261124: since it last saw the player (its own eyes) and last showed itself; showing now.
 double SeenAge = 1e6, SinceShow = 1e6;
 bool bShowing = false, bShowLooked = false;

 void Step(double Dt, const FS47Observed& Obs, const FRules& Rules, const FWorld& World);
 void Enter(EState NewState);
 bool Plan(const FVector& To, const FString& Id, const FWorld& World);
 bool Choose(const FWorld& World, bool bFlee, bool bPreferCover);
 bool GoLook(const FVector& At, const FWorld& World);
 void Move(double Dt, const FWorld& World);
 bool Seen(const FInput& In, const FWorld& World) const;
 bool Watched(const FInput& In, const FWorld& World) const;
 // OutFrom: what it heard best: the feet (Feet), the player's own sound (Own) or a thing somewhere (Thing: a lure).
 TOptional<FVector> Heard(const FInput& In, const FWorld& World, ES47From* OutFrom = nullptr) const;
};
