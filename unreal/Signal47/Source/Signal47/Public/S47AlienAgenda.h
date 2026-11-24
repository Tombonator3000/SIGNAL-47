#pragma once
#include "CoreMinimal.h"

enum class ES47Taker : uint8;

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
//   Gone      nights 31-35  (and every night after 30 with s47.alien.AfterThirty 0) the crew does not come; the cryptids do
// After Continue (s47.alien.AfterThirty 1): from night 36 the four phases again, week by week, each 28-night cycle one step harder
// (HarderPerStep on the danger-side pulls, at most MaxStep steps), the danger caps and tiers as they are (week four's already).
//
// Cryptids (IsCryptid): the Shadow Man and the odd figures of the scenarios J to N (the grade's, the pump's, Red Hill's, the siege's and
// the haul road's) are not the crew: the phase never touches them, and they still come after night 30.
//
// s47.alien.Agenda (1): 0 exactly the behaviour before, tick for tick (every weight 1, nothing moved). s47.alien.AfterThirty (1).
// Saved: the trail's place (FS47FreeformSession::AgendaTrail; an old save has none and takes the seed's, the same every load).
enum class ES47AgendaPhase : uint8 { Survey, Sample, Listener, Retrieve, Gone, Num };
// What a weight pulls on: each rhythm event id belongs to at most one (PullOf). Unlisted ids are never moved.
enum class ES47AgendaPull : uint8 { Errand, Peek, Touch, FarLight, Animal, Missing, Signal, AtSaro, Retrieve, Num };

namespace S47AlienAgenda
{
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
 // Errand Peek Touch FarLight Animal Missing Signal AtSaro Retrieve. The mean over the listed events rises week by week (1.06, 1.08,
 // 1.09, 1.14: the self-test holds it), so no week is thinner than before and week four is the heaviest.
 inline constexpr float Pulls[int32(ES47AgendaPhase::Num)][int32(ES47AgendaPull::Num)]={
  {1.6f,1.4f,1.25f,1.25f,.75f,.8f,.85f,.9f,.6f}, // Survey
  {1.f,1.f,1.f,1.f,1.6f,1.6f,1.f,1.f,.8f},       // Sample
  {.9f,1.f,.95f,1.f,1.f,1.f,1.5f,1.4f,1.f},       // Listener
  {.85f,1.1f,1.f,1.15f,1.f,1.f,1.2f,1.25f,1.8f},  // Retrieve
  {0.f,0.f,.6f,.3f,.6f,.6f,.6f,0.f,0.f},       // Gone: the crew's own things do not come; what could be anything comes seldom
 };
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
 // The same by an id the game uses for a figure or an event: "shade", "shadow_man", "crawler", "grade", "pump", "redhill", "siege",
 // "haulroad", and the scenario figures' props (glimpse_quarouble, _flatwoods, _kelly, _pascagoula, _petare).
 SIGNAL47_API bool IsCryptid(const FString& Id);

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
 SIGNAL47_API void Answer(double Clock);  // a big recording or a taking just happened
 SIGNAL47_API bool AnswerOpen(double Clock,int32 Night); // its window is open (never when Gone, never with the switch off)
 SIGNAL47_API void TakeAnswer();          // the answer was shown: once
 // ---- night 30: the leaving ----
 SIGNAL47_API bool LeavingNight(int32 Night); // switch on and Night is 30 (or the last Retrieve night of a later cycle)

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
