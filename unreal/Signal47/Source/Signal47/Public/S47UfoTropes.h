#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Dossier.h" // STUDY-20261205 (N-74): the study log's entries

class US47Main;
struct FS47OmenSource;
namespace S47NeedleInstrument { struct FTarget; }

// UFO-TROPES-20261203 (Tom, 2 December: «Iterer UFOer og skrekk med aliens; du er ambisiøs skrekkmester; bruk gjerne klisjeer fra filmer»,
// «Hive må være hjernen»; the Hive lures the player with signals). Nine of the film tropes, each an original 1986 take, each a small hook
// (scratch-bm/night-20261202/ufo-cliches.md, the top 12). They frighten and do not explain: nothing is said at the moment (no toast, no
// thought); what is left is a dry line in the notebook afterwards ("dread_lure_<kind>_d<night>", kept quietly as the dread's traces are).
//
//   Pacer         (s47.ufo.Pacer, #3)   on the road at night two or three lights keep pace beside the truck, matching its speed. They sit
//                                       on the side the lure place is on and slide in front when the truck turns toward it; when the truck
//                                       stops they stop. Weeks 1-2 a few hundred metres off, from week 3 (night 5+, after 22:00) near. They
//                                       end by dropping below the ground line, or by going on ahead to the place (the stall there is
//                                       S47UfoClose's, not this file's).
//   RadioSweep    (s47.ufo.RadioSweep, #4) from night 5, driving with a signal on the air: the truck radio comes on by itself, runs the
//                                       dial station by station and stops between stations on the carrier's own beat. Where it stops on
//                                       the dial is the bearing to the act (540 kHz north, round to 1580 kHz): the radio points too.
//   DevicesPoint  (s47.ufo.DevicesPoint, #5) on a night with an act that has a bearing, whatever wakes points one way: the diner's cabinet
//                                       (S47ArcadeWakes) sweeps to it, OPS's set (S47OfficeTv) gathers a paler patch in its snow on that
//                                       side, the radio stops at that place on the dial, the dash compass leans. Two of them from two
//                                       places cross on the map: the player can triangulate.
//   Compass       (s47.ufo.Compass, #7) a real Omen channel (ES47OmenChannel::Compass): the dash compass and the magnetometer's needle swing
//                                       toward what is really out there (FS47Omen's sources, each missed now and then like any reader),
//                                       and toward the pacing lights. A player who watches the needle can find it.
//   DogWave       (s47.ufo.DogWave, #8)  in Caliche or at the farms, the dogs bark one yard after another in a wave that passes the player
//                                       and goes away along a bearing: toward where tonight's act will be. Then none of them bark.
//   ShadowPass    (s47.ufo.ShadowPass, #9) a lure caught and not followed: later that night a wide dark band passes slowly over the ground
//                                       (the road, the yard, the truck) with total silence of the crickets under it. Ground only: a moving
//                                       darkening on the land (a projected band), never the sky, never the fog.
//   OdoMiles      (s47.ufo.OdoMiles, #11) after a taking: the odometer has miles nobody drove, and a pencil line on the map from SARO to
//                                       where the player came to. That place is the Hive's to use as its next lure place (WakePlace).
//   SleepVisit    (s47.ufo.SleepVisit, #12) week 4 only, once a game, only when the Hive has learned that this player ignores its lures
//                                       (its EmitReact low after several), on lying down on the cot at SARO: the view will not turn, a
//                                       tall figure stands in the doorway with light behind it and through the cracks, a hum in the floor;
//                                       then morning. No taking, no danger: SARO is safer.
//   AnswerBearing (s47.ufo.AnswerBearing, #1) S47ReceiverAnswer plays back the player's own sounds from the last place out on the land
//                                       tonight, not only the last 47 seconds; it leaves a pencil line from SARO toward where they were
//                                       recorded, and marks waiting at the nearest place there (FS47FarmSite::Arm: what waits there is
//                                       the site's, the Tall One's visit in their hours). AnswerPlace gives that place to the Hive.
//
// Tom's gates hold for every one (Hard): nothing near before night 5 or before 22:00 (the pacer stays far then), SARO safer (the sleep
// visit takes nothing), never on the night of a taking for the visit, the star sky and the global fog never touched.
//
// HOW THE HIVE CALLS THEM (for the integrator; this file does not edit S47Hive*, S47Crosstalk*, S47Dread30*):
//   * Each trope gates itself now (Want: Hard, then its own roll from the seed and what tonight's emissions say). The Hive can take the
//     decision over per night with HiveSays(Kind, Night, Say): Say 1 the Hive wants it tonight (the roll is skipped, Hard still holds),
//     Say 0 the Hive holds it back tonight, Say -1 back to the trope's own gate. Typical: in S47Hive::Plan, after the plan is made,
//       S47UfoTropes::HiveSays(EKind::Pacer, Night, Plan.bLure && Tactic==TDrawOut ? 1 : -1);
//       S47UfoTropes::HiveSays(EKind::ShadowPass, Night, Mind.EmitReact < .4f ? 1 : 0);
//   * Where they lead: SetLurePlace(Night, RoadX, RoadZ) (road-local) is the place the pacer leads to, the radio and the devices point
//     at and the dog wave runs toward. Without it, tonight's emissions (S47Hive::TonightEmissions: the lure, else the strongest with a
//     bearing) through S47Crosstalk::PointAt.
//   * Start(M, Kind): now, past the roll (Hard still holds): for a replan that wants a beat at once (and F10).
//   * What came of it, for the Hive's learning: Shown(Kind, Night) (it ran tonight), and the places WakePlace (OdoMiles) and AnswerPlace
//     (AnswerBearing) to use as the next lure place. Kept for the session (not saved; after a Continue the Hive falls back to its own).
//   * The Hive's learning is read here read-only: S47Hive::LiveMind()->EmitReact / EmitTrials (SleepVisit), TonightEmissions (Heard).
// All behind their cvars, default 1; 0: exactly as before.
namespace S47UfoTropes
{
 enum class EKind : uint8 { Pacer, RadioSweep, DevicesPoint, Compass, DogWave, ShadowPass, OdoMiles, SleepVisit, AnswerBearing, Count };
 SIGNAL47_API bool On(EKind K);            // its cvar
 SIGNAL47_API const TCHAR* Name(EKind K);  // "pacer", "radio", ...

 // ---- the Hive's say (see the header) ----
 SIGNAL47_API void HiveSays(EKind K, int32 Night, int32 Say);
 SIGNAL47_API int32 HiveSaid(EKind K, int32 Night); // -1: nothing said for that night
 SIGNAL47_API void SetLurePlace(int32 Night, double RoadX, double RoadZ);
 SIGNAL47_API void ClearHive();            // a new game: nothing said
 SIGNAL47_API bool Shown(EKind K, int32 Night);
 SIGNAL47_API bool WakePlace(int32 Night, double& OutRoadX, double& OutRoadZ);
 SIGNAL47_API bool AnswerPlace(int32 Night, double& OutRoadX, double& OutRoadZ, FString& OutPlaceId);
 SIGNAL47_API void NoteAnswerPlace(int32 Night, double RoadX, double RoadZ, const FString& PlaceId); // S47ReceiverAnswer's

 // ---- the gates, pure ----
 struct FGate
 {
  int32 Seed = 0, Night = 1, Week = 1, TakenOn = 0;
  double Hour = 20;              // the night's hours, 8 to 32 (01:00 is 25)
  bool bDriving = false, bAtSaro = false, bIndoors = false, bNearTown = false;
  bool bBearing = false;         // tonight's act or lure has a place to point at
  bool bLure = false;            // tonight's plan sends a lure
  bool bOnAir = false;           // a signal is on the air now
  bool bLureIgnored = false;     // a lure caught and not followed (or let go by), and its quiet time passed
  bool bHive = false; float EmitReact = .5f; int32 EmitTrials = 0; // the Hive's learning, read only
  bool bTakenJust = false;       // a taking has just ended
  bool bDone = false;            // already tonight (the sleep visit: already in this game)
  int32 Spent = 0;               // the event tropes run tonight (Pacer, RadioSweep, DogWave, ShadowPass)
  int32 HiveSay = -1;
 };
 SIGNAL47_API bool Hard(EKind K, const FGate& G);      // Tom's gates and the trope's own conditions; never past these
 SIGNAL47_API float Chance(EKind K, const FGate& G);   // its own wish tonight, 0 to 1 (before the Hive's say)
 SIGNAL47_API bool Want(EKind K, const FGate& G);      // the cvar, Hard, the budget, the Hive's say or the seed's roll
 SIGNAL47_API int32 Budget(int32 Week);                // event tropes a night: 1 in week 1, 2 in week 2, 3 after
 SIGNAL47_API double StartHour(EKind K, int32 Seed, int32 Night); // not before this hour of the night (8..32)
 SIGNAL47_API bool NearOk(int32 Night, double Hour);   // near contact: from night 5 and from 22:00 (Tom, 17 Nov)
 SIGNAL47_API float Roll(int32 Seed, int32 Night, uint32 Salt);

 // ---- the pure shapes (tested) ----
 // The pacer: how far off and how high (metres), and the angle off the truck's nose toward the lure's side (degrees).
 SIGNAL47_API double PacerDistance(bool bNear, float Roll01);
 SIGNAL47_API double PacerHeight(bool bNear);
 SIGNAL47_API double PacerAngle(bool bHasLure, double FacingDot);
 SIGNAL47_API double PacerLength(int32 Seed, int32 Night);
 // The radio: the frequency the dial stops at for a bearing (degrees from north, from where the truck is), and the dial's sweep
 // (kHz) at T seconds of SweepS: station to station, never past the stop.
 inline constexpr double SweepS = 7.5, KeyS = 6.5, DialLo = 540, DialHi = 1580;
 SIGNAL47_API double DialFor(double BearingDeg);
 SIGNAL47_API double SweepAt(double T, double StopKHz);
 // The compass: the pull of one source at Where (0 to 1) and the strongest of a list (skipping what the compass misses), and the card's
 // reading under the lubber line when it is pulled toward a thing at map bearing ThingAz with the truck heading Heading.
 inline constexpr double CompassWiden = 2.5, CompassMinReach = 150;
 SIGNAL47_API double PullOf(const FS47OmenSource& S, const FVector& Where);
 SIGNAL47_API bool CompassPick(const TArray<FS47OmenSource>& In, const FVector& Where, TFunctionRef<bool(const FString&)> Missed, FVector& OutFrom, double& OutK, FString& OutId);
 SIGNAL47_API double CardReading(double Heading, double ThingAz);
 // COMPASS-BACK-20261205 (N-89, s47.ufo.CompassBack): when nothing real pulls, the dash compass and the magnetometer's needle lean slowly
 // toward where the player was taken from (FS47Aftermath::TakenPlace), the three nights after, within 3 km. K .3 against a real pull's
 // up to 1: the card turns .3 of the way to that bearing (27 deg at 90 deg off, 54 deg at most), over PlaceLeanInS seconds, and sways
 // 2.5 deg outside that lean; a real pull is strong and restless and always goes first. No text. PlacePull is pure (bOn: the switch).
 inline constexpr double PlaceK = .3, PlaceReachM = 3000, PlaceLeanInS = 25, PlaceSway = 2.5;
 inline constexpr int32 PlaceNightsAfter = 3;
 SIGNAL47_API bool PlaceBackOn();
 SIGNAL47_API double PlacePull(bool bOn, int32 Night, int32 TakenOn, double DistM);
 // The bearing for a readout (log, F10): whole degrees 0-359, never a number with 47 in it (47, 147, 247, 347 read one higher).
 SIGNAL47_API int32 PlaceBearingShown(double Deg);
 // F10: as if taken 1.5 km south-west of here last night, for ten minutes of game time (False: no road place here to put it at).
 SIGNAL47_API bool PlaceLeanNow(US47Main* M);
 // The dog wave: the yards it runs through (flat, X east Z south, metres; from behind the player, past them, away along Way), and when
 // each barks (seconds from the first).
 inline constexpr int32 WaveBarks = 8;
 SIGNAL47_API void WavePoints(const FVector2D& Player, double WayDeg, int32 Seed, TArray<FVector2D>& OutAt, TArray<double>& OutWhen);
 // The shadow band: where its middle is at T seconds (flat), from Back metres behind the player along Way to as far beyond, at Speed.
 inline constexpr double BandSpeed = 7, BandBack = 170, BandWide = 44, BandLong = 520;
 SIGNAL47_API FVector2D BandAt(const FVector2D& Player, double WayDeg, double T);
 SIGNAL47_API double BandLen();
 SIGNAL47_API double BandOpacity(double T);
 SIGNAL47_API double ShadowDelayS(int32 Seed, int32 Night); // after the lure was let go: 25 to 60 game minutes
 // The miles: 9 to 38 to the tenth, never reading 47.
 SIGNAL47_API double OdoMiles(int32 Seed, int32 Night);
 // The sleep visit: the Hive has learned that this player does not come.
 SIGNAL47_API bool IgnoresLures(bool bHive, float EmitReact, int32 EmitTrials);
 // Eight points of the compass for map degrees.
 SIGNAL47_API const TCHAR* WayWords(double Deg);
 // The notebook's dry lines (no explanation; none of the words the lint forbids).
 SIGNAL47_API FString RecordOf(EKind K, const FString& Clock, int32 A = 0, double Deg = 0, double X = 0);
 SIGNAL47_API FString RecordKey(EKind K, int32 Night);

 // ---- the game ----
 // Every frame in Freeform (S47ReceiverAnswer::Step calls it, the audio desk's step): the gates, the running tropes.
 SIGNAL47_API void Step(US47Main* M, double Dt);
 SIGNAL47_API bool Start(US47Main* M, EKind K);
 // The devices: the act's place tonight on the map (road-local) when there is one (DevicesPoint on), and the bearing to it from a
 // road-local point; the same place in the three-space of the area the player is in.
 SIGNAL47_API bool ActPlace(US47Main* M, double& OutRoadX, double& OutRoadZ);
 SIGNAL47_API bool DevicesAzFrom(US47Main* M, double RoadX, double RoadZ, double& OutAz);
 SIGNAL47_API bool DevicesPointThree(US47Main* M, FVector& OutAt);
 // S47Truck's hooks: the radio dial while the sweep holds it (X: the dial's canvas x), and the dash compass's reading (degrees).
 SIGNAL47_API bool DialOverride(double& InOutX, bool& bInOutOn);
 SIGNAL47_API void DashCompass(US47Main* M, const FVector& TruckAt, double Heading, double& InOutTarget);
 // S47NeedleInstrument's hook: what the Compass channel pulls toward, when it pulls harder than what the needle has.
 SIGNAL47_API void NeedleTarget(US47Main* M, S47NeedleInstrument::FTarget& T);
 // S47SaroCot's hook: lying down at SARO may be the visit; then Then (the sleep itself) is called when it is over. True: it is on.
 // The visit plays first; the sleep then (Then) is asked as usual, and only when it is accepted (SleepAccepted, called by the cot
 // after a sleep that was had) is the visit spent for the game and written down. Leaving the cot during it ends it, nothing spent.
 SIGNAL47_API bool SleepVisit(US47Main* M, const FVector& CotAt, TFunction<void()> Then);
 SIGNAL47_API void SleepAccepted(US47Main* M);
 // The map's pencil lines these leave (FS47Places::AddCarFix targets: "note:" lines carry their own words on the map).
 inline constexpr const TCHAR* MilesLine = TEXT("note:Miles I don't remember");
 inline constexpr const TCHAR* AnswerLine = TEXT("note:Where my sounds were");
 // ---- the Hive's adapter (the hive-author branch calls tropes as bool(*)(const TCHAR* Kind,int32 Night)) ----
 // Kind: pacer_lights, radio_sweep, devices_point, compass_channel, dog_wave, shadow_band, odometer_miles, sleep_visit, answer_bearing.
 // HiveWant: the Hive wants it tonight (HiveSays 1): Step starts it inside its own hours, budget and Tom's gates, after its start hour.
 // HiveStart: the same, and not waiting for its start hour. Both pin tonight's lure place from the Hive's emissions when SetLurePlace
 // was not called. False: an unknown name or its switch is 0.
 SIGNAL47_API bool KindOf(const TCHAR* Kind, EKind& Out);
 SIGNAL47_API bool HiveWant(const TCHAR* Kind, int32 Night);
 SIGNAL47_API bool HiveStart(const TCHAR* Kind, int32 Night);
 // HIVE-MARK-20261203 (W2): the Hive wanted the answer's bearing tonight and pinned a lure place: the receiver's pencil line goes there,
 // so the line and the lure's circle are one place (S47ReceiverAnswer). False: none (the take's own place, as before).
 SIGNAL47_API bool HiveAnswerAt(int32 Night, double& OutRoadX, double& OutRoadZ);
 // ---- RETRACE-20261205 (N-68, s47.ufo.Retrace) ----
 // From night 15: the night after the player has driven out at night for 20 game minutes or more, one low light (StrangeLights Low)
 // drives yesterday's route, the same road in the same direction at the truck's own pace, between 21:30 and 00:30. Where the player
 // stood longest (3 min or more) it stands a quarter as long. It keeps 300 m or more from the player and sinks below the ground line
 // when they come nearer. That longest stop is tonight's lure place (SetLurePlace, set at dusk and again when the light begins: a Hive
 // pin after that wins, one before it is overwritten); RetracePlace gives it for the Hive's land act (N-67's preference). At most once
 // in week 3, every other night in week 4; never on a pacer's night (and the pacer not on its night); no text. 0: no route kept, no light.
 // The route: a point every RouteStepS of game clock while the truck is driven from 19:00, road-local, at most RouteMax a night (thinned
 // by half when full), yesterday's and today's only. Saved under the predecessor's object, key "retrace" (optional: an older save has none).
 inline constexpr double HomeGrowM = 50, RouteStepS = 15, StopMoveM = 3, StopRunM = 25, StopMinS = 180, StopScale = .25, KeepOffM = 300, DroveMinMin = 20;
 inline constexpr int32 RouteMax = 400, RetraceFrom = 15;
 struct FRoutePt { double X = 0, Z = 0, Clock = 0; };
 SIGNAL47_API bool RetraceOn();
 SIGNAL47_API bool RetraceDue(int32 Night, int32 Week, int32 LastNight, double DroveMinutes); // LastNight: the last night it ran (0 none)
 // Review: not on a night the Hive wants the pacer or the answer's bearing, nor when the pacer has run, nor the night of a taking or
 // the night after. LongestStop never picks a stand within HomeGrowM of SARO's or the station's core (home is not a stop), and a lure
 // place the Hive pinned tonight is never overwritten. F10 (RetraceNow) neither sets the lure place nor counts as watched.
 SIGNAL47_API bool RetraceNightOk(int32 Night, int32 TakenOn, bool bHivePacer, bool bHiveAnswer, bool bPacerShown);
 SIGNAL47_API double RetraceStartHour(int32 Seed, int32 Night);                                // 21:30 to 23:30 (21.5 .. 23.5)
 SIGNAL47_API double RetraceLength(const TArray<FRoutePt>& Route);                             // replay seconds (game clock), stops by StopScale
 SIGNAL47_API bool RetraceAt(const TArray<FRoutePt>& Route, double T, FVector2D& OutAt, bool& bOutStopped); // false past the end
 SIGNAL47_API bool LongestStop(const TArray<FRoutePt>& Route, FVector2D& OutAt, double& OutSeconds); // the longest of StopMinS or more
 SIGNAL47_API double RouteKm(const TArray<FRoutePt>& Route);
 SIGNAL47_API double RetraceShow(double DistM);                                                // 0 under KeepOffM, full 80 m beyond
 // The route book: Note a moment (bOn: the switch; Hour: the night's hour 8..32; Dt: game seconds since the last note).
 struct FRouteBook
 {
  int32 Night = 0, PrevNight = 0, LastRetrace = 0;
  TArray<FRoutePt> Today, Prev;
  double TodayDrove = 0, PrevDrove = 0; // game seconds at the wheel from 19:00
  TSet<int32> Watched;                  // the nights a "you are followed/measured" thing has had (see Watched)
  TArray<S47Dossier::FStudy> Study;     // STUDY-20261205 (N-74): the log of being studied, oldest first, StudyMost at most ("study")
  int32 YouNight=0;                     // STUDY-20261205: the night UNKNOWN 0 came into the binder (0 not yet; "you")
  bool bYouSeen=false,bYouThought=false; // its page read at the binder; the one thought had ("youSeen", "youThought")
  TSet<int32> Dark;                     // DARK-NIGHT-20261205 (N-76): the nights that were dark ones (S47NightLog); saved, so Continue keeps it
  void Note(bool bOn, int32 InNight, double Hour, bool bDriving, bool bHavePos, double X, double Z, double Clock, double Dt);
  S47J::FObj Save() const;
  void Load(const S47J::FObj& O);
 };
 SIGNAL47_API FRouteBook& Routes();
 SIGNAL47_API S47J::FObj SaveRetrace();       // null when there is nothing (the save stays as before)
 SIGNAL47_API void LoadRetrace(const S47J::FObj& O);
 SIGNAL47_API bool RetracePlace(int32 Night, double& OutRoadX, double& OutRoadZ); // tonight's longest-stop lure place, when planned
 // The theme's density (RANKING-7): at most one "you are followed / measured" thing a night across N-43, N-58, N-65, N-68, N-69. Each
 // asks Watched(Night) before it begins and calls NoteWatched when it has. Saved with the route book (survives Continue).
 SIGNAL47_API bool DarkNoted(int32 Night);  // N-76: that night was a dark one (see FS47NightLog::DarkBefore for the switch)
 SIGNAL47_API void NoteDark(int32 Night);
 SIGNAL47_API bool Watched(int32 Night);
 SIGNAL47_API void NoteWatched(int32 Night, const TCHAR* What);
 // ---- STUDY-20261205 (N-74a, s47.study.OneGate; RANKING-8) ----
 // One log of being studied and one gate across the eight: N-43 (Fix), N-58 (Report), N-65 (Notes), N-66 (Stood), N-67 (Mark),
 // N-68 (Route), N-69 (Lamp), N-70 (Readings). Each writes one entry where it happens (once a night each kind; the newest StudyMost
 // kept; saved in the route book, "study"; an older save has an empty log). N-65, N-66 and N-67 ask Watched(Night) first and take
 // the night when they happen; N-70's ThemeFree asks it too and its stones take it; N-68 and N-69 asked and took it already. N-43
 // (week 4's OPS row) and N-58 (night 10, once a game) are written in the log but neither asked nor take the night.
 // N-76's dark night (s47.log.DarkNight) asks Watched and takes the night too, with no entry: a DarkNoted night is skipped by the log.
 // 0: no entry is written, nothing new asks or takes the night: each of the eight as it was merged.
 SIGNAL47_API bool OneGateOn();
 SIGNAL47_API bool GateFree(bool bGateOn, bool bWatched);  // pure: false only with the gate on and the night had
 SIGNAL47_API bool StudyTaken(int32 Night);                // !GateFree(OneGateOn(), Watched(Night))
 // RoadAt null: where the player was on that hour of that night (N-43's ring), when known. Place empty: the nearest of the notebook
 // map's places within 400 m, by its name as the player knows it (S47DreadPrinter::NotesPlaceName). bTakes: NoteWatched as well.
 SIGNAL47_API void NoteStudy(int32 Night, S47Dossier::EStudy Kind, double Clock, const FVector2D* RoadAt = nullptr, int32 Num = 0, const FString& Place = FString(), bool bTakes = false);
 SIGNAL47_API const TArray<S47Dossier::FStudy>& Studies();
 SIGNAL47_API bool Studied(int32 Night, S47Dossier::EStudy Kind); // that night has an entry of that kind
 // N-67's pencil read with the gate: read at most every third night (none when the last two nights have a Mark entry; review: one mark a
 // night must not crowd out the rest), and the night is taken only when its act's own clock has come (S47Crosstalk). Pure, and the game's.
 SIGNAL47_API bool MarkMay(bool bGateOn, bool bLastNight, bool bNightBefore);
 SIGNAL47_API bool MarkSpaced(int32 Night);
 // ---- STUDY-20261205 (N-74b, s47.dossier.YouFile) ----
 // From night 15, the first return to SARO after 20 game minutes and a mile away (the night operator's own threshold), from 22:00,
 // with the log at a stage (three entries from two nights): the binder in the records room has one file more, ahead of the player's
 // own behind UNKNOWNS: UNKNOWN 0, typed from the log each time the binder is opened (S47Dossier::YouSheet), never as saved text. New
 // in INDEX until its page is read; then, the binder shut, one thought (S47Dossier::YouThought). Never named, filed or counted.
 // 0: no file (the log is kept by OneGate alone).
 inline constexpr int32 YouFrom = 15;
 inline constexpr double YouHour = 22, YouAwayMin = 20, YouAwayMiles = 1;
 SIGNAL47_API bool YouOn();
 SIGNAL47_API bool YouDue(bool bOn, int32 Night, double Hour, double Minutes, double Miles, const TArray<S47Dossier::FStudy>& Log, int32 YouNight); // pure; Hour 8..32
 SIGNAL47_API bool YouShown();                        // in the binder now (the switch, and come)
 SIGNAL47_API bool YouNew();                          // in the binder and its page not read yet
 SIGNAL47_API void YouRead();                         // its page was turned to at the binder
 SIGNAL47_API S47Dossier::EStage YouStageNow();       // the file's stage from the log now (N-75, N-77, N-79 read it); NoFile with it not come
 // F10: a log of five entries from three nights (bLamp: the lamp among them, HABITS; else MARKS), and the next return counts at any
 // night and hour (the 20 minutes and the mile still hold). False with s47.dossier.YouFile 0.
 SIGNAL47_API bool YouDev(US47Main* M, bool bLamp);
 // F10: last night's route now (else tonight's so far), any night or hour; the 300 m rule holds.
 SIGNAL47_API bool RetraceNow(US47Main* M);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
