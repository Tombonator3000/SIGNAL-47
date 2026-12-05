#pragma once
#include "CoreMinimal.h"

enum class ES47Taker : uint8;
struct FS47EventPlace;

// ALIEN-AGENDA-20261124 (Tom, 24 November; Docs/Design/World/ALIEN_AGENDA.md). The crew's hidden agenda, for us only: the game never
// says what anything is, where it comes from or what it wants, and nothing here writes a word the player reads. One phase a night that
// the figures and the pickers read, and one table of weights per phase that Tom can tune. It only moves chances of what already exists
// (the rhythm's per-night chances, FS47Rhythm::PerNight, and the Director's weighted pick, FS47RhythmData::PickWeight), the Pale One's
// and the Tall One's goal choice, the sabotage's dish, the far observer's distance and where the land's traces fall. It never opens a
// gate: every taking still goes through FS47Taken::Gate, the danger caps per night stand, the star sky is not touched.
//
//   Survey    nights 1-7    they measure the station and the town: the small ones' errand, peeks, things touched, far lights
//   Sample    nights 8-14   animals, things missing; the Pale One finds again whom it has seen (Refind first)
//   Listener  nights 15-21  the dishes: sabotage goes to the dish mended last; visits at SARO; the Tall One holds near SARO
//   Retrieve  nights 22-30  the town's blackout, landings, the far observer nearer each night; on night 30 the lights leave
//   Gone      nights 31-35  (and every night after 30 with s47.alien.AfterThirty 0) the crew does not come; the cryptids do, more often
// After Continue (s47.alien.AfterThirty 1): from night 36 the four phases again, week by week, each 28-night cycle one step harder
// (HarderPerStep on the danger-side pulls, at most MaxStep steps), the danger caps and tiers as they are (week four's already). The
// night they come back (ReturningNight: 36, 64, ...) the lights come in as on night 1, the leaving of night 30 the other way round.
//
// Cryptids (IsCryptid): the Shadow Man and the odd figures of the scenarios J to N (the grade's, the pump's, Red Hill's, the siege's and
// the haul road's) are not the crew. Before night 30 the phase never touches them; in Gone (the Cryptid column) their figures on the
// rise, in the beam and across the road come more often, in the gap (nights 31-35, CryptidGap) the scenarios' own night shares are
// raised (CryptidShare), and after the month the Shadow Man's Plaza is open again (CryptidsAfter). Their takers, the danger caps and FS47Taken::Gate as they are.
// AGENDA2-20261124 (Tom, 24 November: «krabben og crawleren er egentlig samme romvesen»): the crawler on the road is the crab, the crew's
// tool, seen at work, not a cryptid. One card for both (S47AlienProfile's crab; CrewAlias maps "crawler" to "crab"). Its crossing is
// weighted with the crew (the Crab column, the low share CrabLow: more in Sample and Retrieve, when the Pale One searches; none in Gone),
// and on a night the Pale One has searched for whom it saw (NoteRefind) the road's crossing is the low one by preference.
// AGENDA2-EYES-20261124 (Tom, 24 November): the low lights that hover and look things over (FS47DuskOrb, the Director's "dusk_orb" at
// dusk and in the dark; S47OrbBuzz their hum, S47StrangeLight their look) are the crew's eyes, not cryptids and not the Cosmic one's
// light (that stays their signal and answer). Their visits keep to their written-out schedule; the Eyes column is the share of them that
// come by the phase (Survey all, the most; none in Gone; back with the crew from night 36), in Listener most go to the dish mended last
// (the sabotage's own target), and a player they flee from at FleeRange adds EyesSeenPoints to the attention. They never harm or take.
//
// s47.alien.Agenda (1): 0 exactly the behaviour before, tick for tick (every weight 1, nothing moved). s47.alien.AfterThirty (1).
// Saved: the trail's place (FS47FreeformSession::AgendaTrail; an old save has none and takes the seed's, the same every load).
enum class ES47AgendaPhase : uint8 { Survey, Sample, Listener, Retrieve, Gone, Num };
// What a weight pulls on: each rhythm event id belongs to at most one (PullOf). Unlisted ids are never moved.
// Crab: the road's crossing (road_glimpse; in Gone the shade's, weighted as a cryptid's). Cryptid: the figures on the rise and in the beam
// (the shade, or the crew's when the lean draws it: 1 in the crew's phases, the Cryptid weight in Gone). Eyes: the low lights' visits
// (no rhythm id: the share of their scheduled visits that come, EyesKeep; at most 1).
// EyesAway: a night's chance of one of them seen away from SARO, out on the land (EyesAwayNight; no rhythm id either).
enum class ES47AgendaPull : uint8 { Errand, Peek, Touch, FarLight, Animal, Missing, Signal, AtSaro, Retrieve, Crab, Cryptid, Eyes, EyesAway, Num };

namespace S47AlienAgenda
{
 enum class ETrail : uint8; // (the trail from 1947, below)
 SIGNAL47_API bool On();          // s47.alien.Agenda
 SIGNAL47_API bool AfterThirty(); // s47.alien.AfterThirty

 // ---- the phase ----
 inline constexpr int32 LastNight=30,ReturnNight=36,CycleNights=28,WeekNights=7;
 SIGNAL47_API ES47AgendaPhase PhaseWith(int32 Night,bool bAfterThirty);
 SIGNAL47_API ES47AgendaPhase Phase(int32 Night); // AfterThirty() read
 SIGNAL47_API const TCHAR* PhaseName(ES47AgendaPhase P);
 // 0 in the first thirty nights; 1 from night 36, 2 from 64, ... (0 while Gone)
 SIGNAL47_API int32 CycleWith(int32 Night,bool bAfterThirty);
 // The phase's night within its week (1 to 7; 0 when Gone): the far observer's step nearer.
 SIGNAL47_API int32 NightInPhase(int32 Night,bool bAfterThirty);

 // ---- the table (Tom tunes these). Rows: the phase; columns: ES47AgendaPull. 1 is as before. ----
 // Errand Peek Touch FarLight Animal Missing Signal AtSaro Retrieve Crab Cryptid Eyes EyesAway. The mean over the crew's listed events (all but the
 // Cryptid column) rises week by week (1.06, 1.09, 1.09, 1.15: the self-test holds it), so no week is thinner than before and week four
 // is the heaviest. The Cryptid column is 1 in the crew's phases; in Gone it is the cryptids' weight, never under week four's mean.
 inline constexpr float Pulls[int32(ES47AgendaPhase::Num)][int32(ES47AgendaPull::Num)]={
  {1.6f,1.4f,1.25f,1.25f,.75f,.8f,.85f,.9f,.6f,1.f,1.f,1.f,.45f},     // Survey: the eyes map the place, every visit comes, one out on the land every second night or so
  {1.f,1.f,1.f,1.f,1.6f,1.6f,1.f,1.f,.8f,1.15f,1.f,.7f,.35f},         // Sample
  {.9f,1.f,.95f,1.f,1.f,1.f,1.5f,1.4f,1.f,1.f,1.f,.85f,.35f},         // Listener
  {.85f,1.1f,1.f,1.15f,1.f,1.f,1.2f,1.25f,1.8f,1.4f,1.f,.7f,.4f},     // Retrieve
  {0.f,0.f,.6f,.3f,.6f,.6f,.6f,0.f,0.f,1.4f,1.4f,0.f,0.f},           // Gone: the crew's own things do not come; what could be anything comes seldom; the cryptids more
 };
 // The road's crossing: the share of its draws that is the low one (S47RoadGlimpse::PlanFor's .42), times this by the phase. Gone: never
 // the crab (the crossing is the shade's). On a night the Pale One has searched for whom it saw, at least RefindLowShare.
 inline constexpr double CrabLow[int32(ES47AgendaPhase::Num)]={1.,1.5,1.,1.5,0.};
 inline constexpr double RefindLowShare=.85;
 SIGNAL47_API double CrabLowShare(double Base,int32 Night); // Base with the switch off or Night<=0
 SIGNAL47_API void NoteRefind(int32 Night);   // the Pale One searches for whom it saw tonight (FS47PaleOne, only when steered)
 SIGNAL47_API bool RefindTonight(int32 Night);
 // The gap (nights LastNight+1 to ReturnNight-1, whatever AfterThirty): the cryptids' scenarios' own night shares (the Shadow Man's,
 // J's, K's, L's and M's: N's nights begin at 36) times the Gone row's Cryptid weight, at most CryptidShareMax. Share itself with the
 // switch off or outside the gap. And every night after the month (CryptidsAfter) the Shadow Man's Plaza is open again
 // (FS47ShadowMan::NightOpen), at his own share from 36.
 inline constexpr float CryptidShareMax=.8f;
 SIGNAL47_API bool CryptidGap(int32 Night);
 SIGNAL47_API bool CryptidsAfter(int32 Night); // switch on and Night past LastNight
 SIGNAL47_API float CryptidShare(float Share,int32 Night); // (AGENDA-CARDS-20261125, s47.alien.CryptidGroup: the cryptids' own table's Scenario column by their tide instead: the gap, and with
 // AfterThirty 0 every night after the month; N's own share too)
 // After Continue: the danger-side pulls (AtSaro, Retrieve, Peek) times 1+HarderPerStep*step, step the cycle up to MaxStep.
 inline constexpr float HarderPerStep=.2f;inline constexpr int32 MaxStep=2;
 SIGNAL47_API float PullWith(ES47AgendaPull Pull,int32 Night,bool bAfterThirty);
 SIGNAL47_API bool PullOf(FName EventId,ES47AgendaPull& Out);
 // The weight on a rhythm event's chance on Night: 1 with the switch off, for an unlisted id, or for Night<=0.
 SIGNAL47_API float EventWeightWith(bool bOn,bool bAfterThirty,FName EventId,int32 Night);
 SIGNAL47_API float EventWeight(FName EventId,int32 Night);

 // ---- the crew and the cryptids ----
 // The crew is not out tonight (switch on, phase Gone).
 SIGNAL47_API bool CrewAway(int32 Night);
 // The Shadow Man (Shade) and the scenario figures J to N (Grade, Ridge) are cryptids; the small ones, the crab and the Tall One are crew.
 SIGNAL47_API bool IsCryptid(ES47Taker Who);
 // The same by an id the game uses for a figure or an event: "shade", "shadow_man", "grade", "pump", "redhill", "siege", "haulroad", and
 // the scenario figures' props (glimpse_quarouble, _flatwoods, _kelly, _pascagoula, _petare). Not the crawler: it is the crab.
 SIGNAL47_API bool IsCryptid(const FString& Id);
 // One figure, two names: the road's crawler ("crawler", "glimpse_crawler", any case) is the crab ("crab"); any other id as it is.
 SIGNAL47_API FString CrewAlias(const FString& Id);
 // ---- the eyes: the low lights (AGENDA2-EYES-20261124) ----
 // "dusk_orb", "orb", "orbs", "array_orbs", "low lights" (any case): the crew's eyes.
 SIGNAL47_API bool IsEyes(const FString& Id);
 // A scheduled visit of theirs comes tonight: the Eyes weight of the phase against the seed's draw for the night (one draw a night, the
 // same every tick and after Continue). Always with the switch off; never while the crew is away.
 SIGNAL47_API bool EyesKeep(int32 Seed,int32 Night);
 // In Listener a visit goes to the dish mended last (the sabotage's target, FS47FreeformWorld::ServiceDishId when repaired) on this share
 // of its draws (Roll: the visit's own); else where its seed sends it.
 inline constexpr float EyesMendedShare=.7f;
 SIGNAL47_API bool EyesAtMended(int32 Night,float Roll);
 // A player close enough that they flee (FS47DuskOrb::FleeRange): seen by them, the attention a little up (FS47Attention::Add, Lights).
 inline constexpr double EyesSeenPoints=.5;
 SIGNAL47_API double EyesSeen(int32 Night); // EyesSeenPoints, or 0 (switch off, crew away)
 // ---- the eyes away from SARO (AGENDA2-EYES-AWAY-20261124, Tom: «they must be seen in other places now and then») ----
 // Now and then one is seen out on the land, low, sweeping a line, turning, coming back: searching. Where, by the phase, against the
 // save's trail place (TrailOf): week one anywhere on the land, week two within EyesAwayRingM of it, week three nearer, in Retrieve
 // over it. Its night: the EyesAway column against the seed's draw for the night, at most one a night, none while the crew is away; a
 // night's that was never shown (the player in, out of sight of every place that fits) is owed to the next night, once.
 // Shown only where a player driving or out of doors can see it (EyesAwaySeeMinM to EyesAwaySeeMaxM off, on foot EyesAwayFootMaxM),
 // from EyesAwayFromH to EyesAwayToH of the night (FS47Happenings::NightHour: before their hours, never near, never a hand on anyone).
 inline constexpr double EyesAwayFromH=21.,EyesAwayToH=24.75;
 inline constexpr double EyesAwayRingM[int32(ES47AgendaPhase::Num)]={1e9,1800.,600.,160.,0.};
 inline constexpr double EyesAwaySeeMinM=120.,EyesAwaySeeMaxM=1400.,EyesAwayFootMaxM=500.;
 inline constexpr double EyesAwaySeconds=150.,EyesAwayUpM=9.,EyesAwaySweepM=45.,EyesAwayLegSeconds=16.,EyesAwayLaneM=9.;
 SIGNAL47_API bool EyesAwayNight(int32 Seed,int32 Night);
 // Whether one may start now: drawn or owed tonight, not yet shown tonight (ShownNight), the crew here.
 SIGNAL47_API bool EyesAwayDue(int32 Seed,int32 Night,int32 ShownNight,int32 OwedNight);
 // A place of the list fits: on the land away from the station (not indoors, not SARO's or the array's ground), open, a lot, a yard, a
 // wash or the roadside.
 SIGNAL47_API bool EyesAwayFits(const FS47EventPlace& P);
 // Where tonight's is: a fitting place within the phase's ring of the trail place (the trail place itself is one), the seed's among
 // them; with Player (road-local) only those the player can see from there (bOnFoot: nearer). False: none fits (wait). OutId: the
 // place's id, or "trail:<name>".
 SIGNAL47_API bool EyesAwayPick(const TArray<FS47EventPlace>& All,ETrail T,int32 Seed,int32 Night,const FVector2D* Player,bool bOnFoot,FVector2D& OutAt,FString& OutId);
 // Its flight: road-local X, Z and metres over the ground at Age, from Anchor along Heading: a line of EyesAwaySweepM each way, slow
 // through the turn at each end, a lane over each leg, a hover's small corrections. Pure.
 SIGNAL47_API FVector EyesAwayAt(const FVector2D& Anchor,double Heading,double Age);
 // 0 to 1: up from nothing, gone at the end.
 SIGNAL47_API double EyesAwayLevel(double Age);

 // ---- the night now, for owners that have no session (the Pale One, the Tall One): FS47FreeformSession::Step sets it. 0: none. ----
 SIGNAL47_API void SetTonight(int32 Night);
 SIGNAL47_API int32 Tonight();
 // The Pale One's search: Refind before Investigate, and its sighting kept KnownForK times as long (Sample and Retrieve).
 inline constexpr double PaleKnownForK=1.5;
 SIGNAL47_API bool PaleRefindsFirst(int32 Night);
 // The Tall One holds where it lost them rather than pressing (Listener).
 SIGNAL47_API bool TallHolds(int32 Night);
 // Sabotage goes to the dish the player mended last (Listener and Retrieve).
 SIGNAL47_API bool SabotageMended(int32 Night);
 // The night's lean (S47AlienKinds::NightLean): in Survey this share of the Tall One's nights go to the small ones, in Retrieve this
 // share of the small ones' nights to the Tall One.
 inline constexpr float LeanSwap=.4f;

 // ---- the far observer (the Nordic on the rise): how far it stands, as a factor on its usual distance ----
 // 1 before Retrieve; in Retrieve from 1 down by NearerPerNight a night, never under NearestK.
 inline constexpr float NearerPerNight=.07f,NearestK=.35f;
 SIGNAL47_API float ObserverDistanceK(int32 Night);
 inline constexpr double ObserverNearestM=70.; // and never nearer than this (a presence, not near contact)
 // The figure on the rise in Retrieve is the observer (the Nordic) on this share of nights' draws (else the lean's); Gone: never the crew.
 inline constexpr float RetrieveObserverShare=.5f;
 // The figure for the rise, the beam and the road (S47RoadGlimpse::FigureFor's own pick, "nordic", "cosmic" or "" the shade): Pick as
 // drawn, steered by the phase (Roll a draw of its own). With the switch off, Pick.
 SIGNAL47_API FString SteerFigure(const FString& Pick,int32 Night,float Roll);
 // ---- the light that answers (the Cosmic one): after a big recording or a taking, once, for a short while ----
 inline constexpr double AnswerWindowSeconds=1800.; // half an hour of the clock
 SIGNAL47_API void Answer(double Clock,bool bTaking=false);  // a big recording or (bTaking) a taking by the crew just happened
 SIGNAL47_API bool AnswerOpen(double Clock,int32 Night); // its window is open (never when Gone, never with the switch off)
 SIGNAL47_API void TakeAnswer();          // the answer was shown: once
 // ---- AGENDA-CARDS-20261125 (TODO ALIEN-AGENDA-20261124 step 3): the Nordic, the Cosmic one and the crab act on their own cards ----
 // ALIEN_AGENDA.md's roles: the Nordic the observer («står langt unna og ser på arbeidet»), the Cosmic one the link («svarer etter et
 // stort opptak eller en bortføring»), the crab the crew's tool, the crawler on the road (weeks two and four, after the Pale One's search).
 // Only the existing events' bodies and chances move; no new event, nothing said, no gate opened. s47.alien.AgendaCards (1; with
 // s47.alien.Agenda): 0 as before (SteerFigure's old pick, the old crab share, the old crossing).
 //   Nordic  every night the crew is out: the crew's figure on the rise (horizon_figure) is his, and on the road the tall crossing is his
 //           first, stopping on the crown turned to the lights for ObserverLookSeconds when there is time (long enough for a photograph);
 //           never the one on foot that comes nearer (figure_near) nor the one 24 m off in the beam (beam_figure): he keeps his distance.
 //           Retrieve: nearer each night, as before (ObserverDistanceK, the rise only). Gone: none.
 //   Cosmic  only on a night it answers (Answer: a big recording kept or a taking by the crew; AnsweredTonight): then the crew's figure on
 //           the rise, on foot and in the beam is hers, the tall crossing hers first, horizon_figure's and road_glimpse's chances that
 //           night times AnswerFigureK, beside the circle of lights over the station (S47SkyVisitors, as before). The player's big take
 //           brings her to them: the one on foot that comes nearer may be her. Any other night she does not show. Gone: none.
 //   Crab    the road's low crossing by the phase (CardsCrabLow: seldom in Survey and Listener, mostly in Sample and Retrieve, the low one
 //           by preference after the Pale One's search as before, never in Gone), and in Sample and Retrieve its crossing always leaves
 //           prints on the far shoulder (CrabTracks), there to be found the next day: the tool at work leaves its traces.
 SIGNAL47_API bool CardsOn(); // s47.alien.AgendaCards and s47.alien.Agenda
 enum class EFigureAt : uint8 { Rise, Near, Beam };
 // The figure an event shows, from its own draw (Pick: "nordic", "cosmic" or "" the shade): with the cards as above; with only the
 // cryptid group (below) the shade is left alone; with neither, SteerFigure. The shade (a cryptid) is never turned into the crew's with
 // the cryptid group on: whether a cryptid shows is the cryptids' own draw, not the crew's phase.
 SIGNAL47_API FString CardFigure(const FString& Pick,EFigureAt At,int32 Night,float Roll);
 // The event a figure draw is for, by the draw's salt (FS47Happenings and S47Marginalia: 0x484f525a the rise, 0x46494731 on foot,
 // 0x4245414d the beam; anything else the rise).
 SIGNAL47_API EFigureAt FigureAtOfSalt(uint32 Salt);
 // An answer was given on Night (Answer's clock's night; the last AnsweredKeep nights remembered). REVIEW5-20261125: one game's: a
 // session's Begin sets them (SetAnswered: a save's "agendaAnswered", none for a new game) and its save writes AnsweredList.
 inline constexpr int32 AnsweredKeep=16;
 SIGNAL47_API TArray<int32> AnsweredList(); // oldest first
 SIGNAL47_API void SetAnswered(const TArray<int32>& Nights); // the last AnsweredKeep of them, oldest first; empty: none
 inline constexpr int32 AnswerGapNights=3; // a big take is her night only this many nights after the last (a taking always)
 SIGNAL47_API bool AnsweredTonight(int32 Night); // never with the cards off, never while the crew is away
 inline constexpr float AnswerFigureK=1.5f;
 inline constexpr double ObserverLookSeconds=1.6;
 inline constexpr double CardsCrabLow[int32(ES47AgendaPhase::Num)]={.5,1.6,.6,1.6,0.};
 SIGNAL47_API bool CrabTracks(int32 Night); // cards on, Sample or Retrieve
 // ---- AGENDA-CARDS-20261125 (step 6): the cryptids, their own group outside the crew ----
 // The Shadow Man, the scenario figures J to N and the shade on the rise, in the beam and over the road follow their own table, read by
 // their own tide of the month, never by the crew's week: Month (nights 1-30: their own nights, as written, whatever the crew does),
 // Gap (31-35: the crew away, more of them so that no night is empty), Back (from 36 with the crew back: never under week four's mean),
 // Alone (from 36 with s47.alien.AfterThirty 0: the crew gone for good, as in the gap). Columns: Shade (the rhythm weight of the shade's
 // events: horizon_figure and beam_figure, and road_glimpse while the crew is away) and Scenario (the scenarios' own night shares: the
 // Shadow Man's, J's, K's, L's, M's and N's; CryptidShare, at most CryptidShareMax). Their takers, the danger caps and FS47Taken::Gate
 // as they are. s47.alien.CryptidGroup (1; with s47.alien.Agenda): 0 as before (the Gone row's Cryptid column, the gap only).
 enum class ES47CryptidTide : uint8 { Month, Gap, Back, Alone, Num };
 enum class ES47CryptidPull : uint8 { Shade, Scenario, Num };
 inline constexpr float CryptidPulls[int32(ES47CryptidTide::Num)][int32(ES47CryptidPull::Num)]={
  {1.f,1.f},     // Month: their own nights (the scenarios' windows, the Shadow Man's 22-30)
  {1.4f,1.4f},   // Gap: more often while the crew is away
  {1.2f,1.f},    // Back: the crew is back; the shade never under week four's mean, the scenarios at their own shares
  {1.4f,1.4f},   // Alone: the crew gone for good
 };
 SIGNAL47_API bool CryptidGroupOn(); // s47.alien.CryptidGroup and s47.alien.Agenda
 SIGNAL47_API ES47CryptidTide CryptidTideWith(int32 Night,bool bAfterThirty);
 SIGNAL47_API float CryptidPullWith(ES47CryptidPull Pull,int32 Night,bool bAfterThirty);
 // For the self-test only: while one lives, CardsOn's and CryptidGroupOn's own switches read bCards and bGroup (-1: the switch).
 class SIGNAL47_API FCardsHold
 {
 public:
  FCardsHold(int32 bCards,int32 bGroup);
  ~FCardsHold();
  FCardsHold(const FCardsHold&)=delete;
  FCardsHold& operator=(const FCardsHold&)=delete;
 private:
  int32 WasCards=-1,WasGroup=-1;
 };
 // ---- night 30: the leaving ----
 SIGNAL47_API bool LeavingNight(int32 Night); // switch on and Night is 30 (or the last Retrieve night of a later cycle)
 // ---- AGENDA-W3W4-20261125: the originals the player keeps at the station (ALIEN_AGENDA.md rule 4: «Originalene spilleren beholder
 // på stasjonen, er det de kommer for i uke 3 og 4»). The originals are the jobs kept at the binder after ROUTING 7's telex
 // (FS47FreeformSession::FJob::Routed 2, s47.ward.OriginalsEarly); the session's part is S47AgendaOriginals.cpp. ----
 // s47.alien.AgendaOriginals (1; with s47.alien.Agenda): in Listener and Retrieve each original kept at the station draws a little of
 // their attention through the night (KeptDraw: KeptDrawPerHour a game hour each, at most KeptDrawMax counted, DrawFromH to DrawToH),
 // so sabotage and the visit at SARO come sooner to a station that keeps them; and a sabotage at SARO (the relay on the dish, the mains)
 // or a visit at SARO that got in (not held off with the lights on) leaves one original out of its sleeve, at most one a night. Seen in
 // the records room (a cue on entering the station, then the id, a creak, the soft hit, a notebook line), put back by opening the binder.
 // s47.alien.AgendaRetrieve (1; with s47.alien.Agenda): in Retrieve an original left out of its sleeve since an earlier night is gone from
 // the station at the next such hand (a sabotage, a visit), or at CollectDawnH of the night after (on the leaving night at its own dawn),
 // only from CollectFromH to CollectToH and never with the player in the records room; seen as an empty sleeve, said plainly, written in
 // the notebook, and no longer counted as kept (FS47Predecessor's tally). And the visits at SARO draw nearer a station that still keeps
 // them (KeptAtSaroK on the AtSaro pull in Retrieve, EventWeight). 0 for either: as before (nothing drawn, nothing moved, nothing gone).
 SIGNAL47_API bool OriginalsOn(); // s47.alien.AgendaOriginals and s47.alien.Agenda
 SIGNAL47_API bool RetrieveOn();  // s47.alien.AgendaRetrieve and s47.alien.Agenda
 SIGNAL47_API bool OriginalsSoughtWith(bool bOn,bool bAfterThirty,int32 Night); // Listener or Retrieve (never Gone)
 SIGNAL47_API bool OriginalsSought(int32 Night);
 inline constexpr double KeptDrawPerHour=.25,DrawFromH=18.,DrawToH=29.5;inline constexpr int32 KeptDrawMax=3;
 // Attention a game hour from Kept originals at NightHour (FS47Happenings::NightHour) of Night: 0 outside the hours or the phases.
 SIGNAL47_API double KeptDrawWith(bool bOn,bool bAfterThirty,int32 Night,double NightHour,int32 Kept);
 SIGNAL47_API double KeptDraw(int32 Night,double NightHour,int32 Kept);
 inline constexpr double CollectFromH=23.,CollectDawnH=29.,CollectToH=29.5;
 // Whether one out of its sleeve since OutNight is gone now (Night, NightHour; bOccasion: a sabotage or a visit at SARO just now).
 SIGNAL47_API bool CollectDueWith(bool bRetrieve,bool bAfterThirty,int32 OutNight,int32 Night,double NightHour,bool bOccasion);
 SIGNAL47_API bool CollectDue(int32 OutNight,int32 Night,double NightHour,bool bOccasion);
 // ORIGINALS-BACK-20261125 (Tom 25 Nov: the loss is for a while; the ending is never lost to it alone). s47.alien.AgendaReturn (1; not
 // gated by s47.alien.Agenda): one gone on GoneNight is back (on the floor of the records room by the binder, FS47FreeformSession::AgendaReturn)
 // from ReturnDawnH of the night after, at once once the crew has gone (a night past GoneNight out of Retrieve) or on LastNight (before
 // Dr. Ward's assessment day, FS47Predecessor::FirstAssess), and from GoneNight+2 whatever the hour; never the night it went. 0: gone for good.
 inline constexpr double ReturnDawnH=29.;
 SIGNAL47_API bool ReturnOn();
 SIGNAL47_API bool ReturnDueWith(bool bReturn,bool bAfterThirty,int32 GoneNight,int32 Night,double NightHour);
 SIGNAL47_API bool ReturnDue(int32 GoneNight,int32 Night,double NightHour);
 // Which of Count originals in their sleeves a hand takes out (the seed's and the night's): 0 to Count-1 (0 for Count<=1).
 SIGNAL47_API int32 PickOriginal(int32 Seed,int32 Night,int32 Count);
 // The AtSaro pull in Retrieve with Kept originals at the station: 1 + KeptAtSaroStep a kept one, at most KeptDrawMax counted.
 inline constexpr float KeptAtSaroStep=.1f;
 SIGNAL47_API float KeptAtSaroK(int32 Kept);
 SIGNAL47_API void SetKeptHere(int32 Kept); // the session, each step (0: none, or the switches off)
 SIGNAL47_API int32 KeptHere();
 // For the self-test only: while one lives, OriginalsOn's and RetrieveOn's own switches read bOriginals and bRetrieve (-1: the switch).
 class SIGNAL47_API FOriginalsHold
 {
 public:
  FOriginalsHold(int32 bOriginals,int32 bRetrieve,int32 bReturn=-1); // bReturn: s47.alien.AgendaReturn (-1: the switch)
  ~FOriginalsHold();
  FOriginalsHold(const FOriginalsHold&)=delete;
  FOriginalsHold& operator=(const FOriginalsHold&)=delete;
 private:
  int32 WasOriginals=-1,WasRetrieve=-1,WasReturn=-1;
 };
 // ---- the return: the first Survey night of each later cycle (36, 64, ...; never with AfterThirty 0) ----
 // The arrival as on night 1 (S47SkyVisitors: the schedule's first pass, a slow V, its distance and height), once, from ArriveFromH to
 // ArriveToH of the night (FS47Happenings::NightHour); the leaving goes LeaveFromH to LeaveToH, a fast line that goes out. No word either way.
 SIGNAL47_API bool ReturningNight(int32 Night);
 // The same two by switches given (LeavingNight and ReturningNight read On() and AfterThirty() themselves).
 SIGNAL47_API bool LeavingNightWith(bool bOn,bool bAfterThirty,int32 Night);
 SIGNAL47_API bool ReturningNightWith(bool bOn,bool bAfterThirty,int32 Night);
 // AGENDA-LEAVE-20261125: the leaving from 01:30 (LeaveFromH), after the night's own beats have had the evening and long before the
 // assessment's day (the credits are by day only, FS47Predecessor::CreditsDue); the coming back from half past midnight.
 inline constexpr double ArriveFromH=24.5,ArriveToH=26.75,LeaveFromH=25.5,LeaveToH=29.5;
 // With s47.alien.AgendaLeaveShow 0 the leaving is AGENDA2-20261124's plain pass at its own hours, exactly as before.
 inline constexpr double PlainLeaveFromH=27.5,PlainLeaveToH=29.75;
 inline constexpr double ArriveLateral=2000.,ArriveHeight=1500.,LeaveLateral=4200.,LeaveHeight=1400.;
 // AGENDA-LEAVE-20261125 (Tom: «Lysene går i en rask linje og slukker» / «kommer inn som natt 1: en langsom V fra halv ett. Avreisen natt
 // 30, bare motsatt vei»). s47.alien.AgendaLeaveShow (1; with s47.alien.Agenda): the two as a show over SARO's array rather than a pass
 // across the view: on the leaving night the lights gather over the array, hang a moment, go off in a fast line toward LeaveBearing and
 // wink out one by one far off, with a faint burst on the receiver; on the returning night a slow V winks in far out on that same bearing,
 // comes in over the array, hangs, spreads and fades (the leaving the other way round), the receiver's burst as it arrives. Seen from the
 // yard and the road (FS47SkyVisitors::StartAgendaShow), once per save each (the save's "agendaLeft" and "agendaBack": the night shown;
 // an old save has neither and is fine). No word, no observation, the star sky untouched. 0: exactly as before (AGENDA2-20261124's plain
 // passes across the view: a fast line from 03:30, a slow V from 00:30, once a session, no burst, no anchor).
 SIGNAL47_API bool LeaveShowOn(); // s47.alien.AgendaLeaveShow and s47.alien.Agenda
 // ---- WEEK4-CURVE-20261125 (ALIEN_AGENDA.md «Uke 4 er tyngst», «Observatøren står nærmere for hver natt»): the crew's far signs in Retrieve ----
 // The 30-night proof on 0.9.207 (and 0.9.193 to 0.9.198 before it): felt a night w3 9.7, w4 8.9, mostly because the far signs of the
 // cairn (8-21) and the tank (to 21) end with week three (w3 5 kept, w4 1). s47.alien.AgendaFarSigns (1; with s47.alien.Agenda): in
 // Retrieve, but on the leaving night, the cairn's pale point on the rise (the Nordic, the observer: its apparent distance times
 // ObserverDistanceK, never under ObserverNearestM) and the tank's vane with the tall shape on the sky line (the Tall One) keep their
 // once-a-night far signs from SARO's yard at their own hours (FS47FarSigns::NightOn). Never dangerous, nothing met, no gate opened.
 // 0: their scenarios' own nights only, as before.
 SIGNAL47_API bool FarSignsOn(); // s47.alien.AgendaFarSigns and s47.alien.Agenda
 SIGNAL47_API bool FarSignsWith(bool bOn,bool bAfterThirty,int32 Night); // Retrieve and not the leaving night (pure)
 SIGNAL47_API bool FarSignsTonight(int32 Night); // the switches read
 // The cairn sign's apparent distance for BaseM on Night: nearer each Retrieve night when FarSignsTonight, never under ObserverNearestM; else BaseM.
 SIGNAL47_API double FarObserverM(double BaseM,int32 Night);
 inline constexpr double LeaveBearing=305.; // degrees from north, clockwise: out over the west-north-west
 // N-79 (s47.tension.LeaveYours, 1): on the leaving night they go out over the place they followed the player most. FFollow is one
 // time the player was followed or measured (Night, Clock, Deg/DistM from SARO, the place's name for grouping only; never shown). Pure:
 // LeaveBearingFor gives the bearing of the place with the most entries (a tie: the one with the newest), in whole degrees where 047, 147,
 // 247 and 347 are written 048 and so on, when there are at least LeaveMinFollows entries; else Fallback (LeaveBearing, as before).
 struct FFollow{int32 Night=0;double Clock=0,Deg=0,DistM=0;FString Place;};
 inline constexpr int32 LeaveMinFollows=3,FollowMax=60;
 SIGNAL47_API int32 NoFortySevenDeg(double Deg); // whole degrees 0-359, a 47 at the end made 48
 SIGNAL47_API int32 FollowCountAt(const TArray<FFollow>& In,int32& OutNewest); // the most entries at one place; OutNewest: the index of that place's newest
 SIGNAL47_API double LeaveBearingFor(const TArray<FFollow>& In,double Fallback=LeaveBearing);
 SIGNAL47_API void NoteFollow(int32 Night,double Clock,double Deg,double DistM,const FString& Place); // kept to FollowMax, the oldest dropped
 SIGNAL47_API const TArray<FFollow>& Follows();
 SIGNAL47_API void SetFollows(const TArray<FFollow>& In); // the save's own (Continue); also clears
 enum class EShow : uint8 { None, Leave, Back };
 // Which is due at NightHour H of Night (FS47Happenings::NightHour), with the night each was last shown (0: never). Pure. bShow 0: the
 // plain pass's hours (PlainLeaveFromH; the caller keeps its nights for the session only), 1: the show's.
 SIGNAL47_API EShow ShowDueWith(bool bShow,bool bOn,bool bAfterThirty,int32 Night,double H,int32 LeftNight,int32 BackNight);
 SIGNAL47_API EShow ShowDue(int32 Night,double H,int32 LeftNight,int32 BackNight); // the switches read

 // ---- the trail from 1947: one of the land's own places, by the save ----
 // Wagon 23 on the flat off the old grade (FS47Predecessor's wagon, WagonX/Z), the water tank on the grade that was never laid (the
 // grade's own place, FS47EventPlaces "tank"), Tafoya Flat's middle (S47StrikeField CX/CZ). Road-local metres (X east, Z south), as
 // FS47EventPlaces and FS47Places hold them. Red Hill is not one: its high ground is a cryptid's (scenario M). The "gap" is a document
 // in April's binder, not a place.
 enum class ETrail : uint8 { Wagon, Grade, Tafoya, Num };
 inline constexpr double TrailXZ[int32(ETrail::Num)][2]={{-300.,830.},{-190.,1010.},{-1700.,450.}};
 SIGNAL47_API const TCHAR* TrailName(ETrail T);
 SIGNAL47_API bool TrailOfName(const FString& Name,ETrail& Out);
 // The seed's place (an old save's default; a new game stores it, FS47FreeformSession::AgendaTrail).
 SIGNAL47_API ETrail TrailFor(int32 Seed);
 // The game's stored place for its seed (SetTrail, from the session each step), else the seed's: pure callers ask this.
 SIGNAL47_API void SetTrail(int32 Seed,ETrail T);
 SIGNAL47_API ETrail TrailOf(int32 Seed);
 SIGNAL47_API FVector2D TrailAt(ETrail T);
 // How far the traces have closed in on the place by Night: 0 none (switch off, Gone), rising to TrailPullMax by the end of week
 // three, and the whole of it in Retrieve (the retrieval at the place).
 inline constexpr float TrailPullMax=.7f;
 SIGNAL47_API float TrailPull(int32 Night);
 // A place's weight in a draw of where something happens (FS47EventPlaces::Weight): 1 + TrailBonus x pull near the trail's place,
 // falling off over TrailFallM. Every place that fits keeps its chance (never 0): the events still come where they can.
 inline constexpr float TrailBonus=3.f;inline constexpr double TrailFallM=500.;
 SIGNAL47_API float TrailWeight(ETrail T,double X,double Z,int32 Night);
 // Of N places sorted nearest the trail first, how many a closing-in draw keeps (FS47Places::DayTrace): all with no pull, never under 2.
 SIGNAL47_API int32 TrailKeep(int32 N,int32 Night);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // For the self-test only, on the game thread: while one lives, On() is bOn and AfterThirty() bAfter (-1: the switch).
 class SIGNAL47_API FTestHold
 {
 public:
  explicit FTestHold(int32 bOn,int32 bAfter=-1);
  ~FTestHold();
  FTestHold(const FTestHold&)=delete;
  FTestHold& operator=(const FTestHold&)=delete;
 private:
  int32 WasOn=-1,WasAfter=-1;
 };
}
