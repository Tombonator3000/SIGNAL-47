#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47HiveCore.h"

class US47Main;
class FS47FreeformSession;

// HIVE-20261125 (Tom, 25 November; Docs/Design/World/HIVE.md): "the Hive", one mind above the pickers that already exist. No language
// model runs in the game: a seeded planner (S47HiveCore.h, plain C++) that reads a catalog of everything the game can already do, keeps a
// mind a save (a temperament, a memory of what the player does, what has been shown, what has worked on this player) and each night
// writes a plan of 2 to 6 acts in the week's phase (S47AlienAgenda: survey, sample, listener, retrieve; nothing once gone). The plan is
// fed to the existing systems as a factor on an act's chance (S47AlienAgenda::EventWeight, which the rhythm's per-night chances, the
// Director's weighted pick and the town's peek already ask): a planned act comes more readily, one far above the week is held back, one
// that came last night rests. It opens no gate and sets no chance to 0 or to certain: every rule of the systems themselves stands, the
// danger caps stand, a taking is only ever FS47Taken::Gate's. The scenarios' nights are their own (the seed's): the hive knows them and
// plans around them, and keeps off the ground of what is not the crew's.
//
//   the catalog   Catalog(): the rhythm's events (the embedded director data) and the scenarios A to N, Tafoya Flat, wagon 23, the
//                 attention's sabotage and visit, the agenda's own; each with what the code says of it and the hive's reading of it.
//   the log       one line a night: "S47: hive: night N (listener, mood curious): plan = [..] because [..]"; a line when the night makes
//                 it think again ("replan"), and a line when it learns something of the player ("learned: the operator ignores ...").
//   the journal   Saved/S47Hive/game-<seed>.jsonl, one JSON object a line: the plan and its reasons, each act as it came (hour, place,
//                 system) or why it did not, what came of it (did the player look, photograph, go to it, go in, call Dale, or nothing),
//                 what was learned, the night's end. Capped (JournalMaxBytes, then one older file kept). Tools/hive/hive_stats.py reads many.
//   F10           "Hive journal": tonight's plan, the last nights, the mood and what it believes.
//   saved         "hive" in the game's save, optional: the mind and tonight's plan. A save without it: a fresh mind from the save's seed.
//
// s47.alien.Hive (default 1 since 26 Nov; 0: everything exactly as before, nothing planned, nothing fed, nothing saved or written; needs s47.alien.Agenda).
// s47.alien.HiveSeed (0: the game's seed; another number: that mind, for testing). s47.alien.HiveJournal (1: the journal file, with Hive on).
// s47.alien.HiveLearn (1: what worked on this player moves the scores, within S47HiveCore::LearnK; 0: beliefs are kept but not used).
// HIVE-SIGNALS-20261125 (Tom, 25 November: the radio work at SARO should answer to the hive's plan). An act of tonight's plan may leak a
// radio emission half an hour to three hours ahead of itself; the receiver's side (not built here) can show it, and a player who catches
// it is led to what is coming. This is the planner's side only: what is on the air and when, and the hooks for what the player made of
// it. Week one: faint, no usable bearing. Week two: a bearing. Week three (the listener): the mind answers the player's own listening
// and sending (NotePlayerSignal; fainter for a cautious mind, plainer for another). Week four: strong and direct. A mind drawing the
// operator out sends one on purpose (bLure). Pure on tonight's plan: the same answer every call, and after Continue.
enum class ES47HivePattern : uint8 { Survey, Sample, Listen, Retrieve, Lure };
enum class ES47HiveHeard : uint8 { None, Caught, Followed, Ignored };
struct FS47HiveEmission
{
 int32 Night=0;
 int32 Slot=-1;                 // its handle tonight (NoteEmission); stable until the night is planned again
 double StartClock=0,EndClock=0; // the game's world clock (FS47FreeformSession::Clock), seconds
 double ActClock=0;             // about when its act is due
 FName ActId;                   // the act it leaks from (S47Hive::Catalog); None: the lure alone
 // From SARO: BearingDeg clockwise from north, 0 to 360, to be used only with bBearing (week one has none; an act at the station itself
 // is overhead). PlaceId: the place it points at when one is known ("trail:<name>": the save's place from 1947), else empty and the
 // bearing is the seed's. DistanceM: 0 at the station.
 bool bBearing=false,bAtSaro=false;
 double BearingDeg=0,DistanceM=0;
 FString PlaceId;
 float Strength=0;              // 0 to 1
 ES47HivePattern Pattern=ES47HivePattern::Survey; // by what its act is for
 int32 Tier=1;                  // the act's reveal tier, 1 to 4
 bool bLure=false;              // sent on purpose, to draw the operator out
 ES47HiveHeard Heard=ES47HiveHeard::None;
 // HIVE-PLACES-20261201 (s47.hive.RealPlaces): its act has no one place (it comes to wherever the player is, or is not out on the land):
 // no bearing is given for it (bBearing false), and the record says so plainly. Never with the switch off.
 bool bNoPlace=false;
 // HIVE-AUTHOR-20261203 (s47.signal.LureMask): the lure keyed like the act it leads to (week 3 on), or a real act keyed as a lure (once
 // in week 4). S47HiveAuthor::KeysAsLure says which one keys the regular beat. Never with the switch off.
 bool bMasked=false,bMaskLie=false;
 // LURE-DEBT-20261204 (s47.hive.LureDebt): the debt's lure, stamped when it is shaped (S47HiveAuthor::ShapeGame), so its OPS line and its
 // record say the same whenever they are written: DebtWhy the kinds that made the debt (S47HiveAuthor::EDebt bits; 0 not the debt's),
 // DebtWasM where it pointed before the pull (bDebtPulled: brought at least DebtPulledM nearer). DebtWhy is never set with the switch
 // off (then nothing is told).
 uint8 DebtWhy=0;bool bDebtPulled=false;double DebtWasM=0;
};

namespace S47Hive
{
 // ---- HIVE-SIGNALS-20261125: the emissions (for the receiver's side) ----
 // Everything tonight's plan leaks, in order of start; empty with the hive off, with no plan, once the crew is gone.
 // REVIEW5-20261125: worked out once per plan (its night, replans, what was heard, the acts' places) and kept, not every frame; the array
 // is filled again in place when that changes (its length only when the plan does), so hold no reference across Plan or Begin.
 SIGNAL47_API const TArray<FS47HiveEmission>& TonightEmissions();
 // Those on the air at the game's clock.
 SIGNAL47_API TArray<FS47HiveEmission> EmissionsAt(double Clock);
 // What the player made of one (its Slot): caught at the receiver, followed out to its bearing, or ignored while it could have been
 // caught. Written in the journal, learned from (S47HiveCore::NoteEmission), and a caught one brings its act a little more readily.
 SIGNAL47_API void NoteEmission(int32 Slot,ES47HiveHeard Heard);
 // The player's own radio work, for the listener's week: listening on the array or sending (Points as the attention's own, about 1 to 5).
 SIGNAL47_API void NotePlayerSignal(bool bSending,double Points);
 // CROSSTALK-20261125: where an act of Night's plan really is, as the game's side knows it (a scenario's place: road-local X east, Z south,
 // and its place id). An emission of that act then points there (PlaceId "place:<id>"), before the trail's pull and the seed's way. Kept
 // for Night only; a new night and Begin clear it. Not saved: the game's side says it again each step.
 SIGNAL47_API void SetActPlace(int32 Night,FName ActId,double RoadX,double RoadZ,const FString& PlaceId);
 // HIVE-PLACES-20261201 (s47.hive.RealPlaces): the game's side says an act of Night's plan has no one place to point at: its emission then
 // has no bearing (bNoPlace). Kept as SetActPlace's places are (Night only; a SetActPlace for the act replaces it).
 SIGNAL47_API void SetActNoPlace(int32 Night,FName ActId);
 SIGNAL47_API FString JournalEmission(const FS47HiveEmission& E,ES47HiveHeard Heard);
 SIGNAL47_API const TCHAR* PatternName(ES47HivePattern P);
 SIGNAL47_API bool On();        // s47.alien.Hive and s47.alien.Agenda
 SIGNAL47_API bool JournalOn(); // s47.alien.HiveJournal and On()
 // ---- the catalog (built once, from the code) ----
 SIGNAL47_API const TArray<S47HiveCore::FAct>& Catalog();
 SIGNAL47_API int32 Find(FName Id); // -1: not in it
 SIGNAL47_API const TCHAR* SourceName(uint8 Source);
 SIGNAL47_API const TCHAR* TacticName(uint8 Tactic);
 SIGNAL47_API const TCHAR* MoodName(uint8 Mood);
 SIGNAL47_API const TCHAR* RoleName(uint8 Role);
 SIGNAL47_API FString IntentWords(uint8 Intents);
 SIGNAL47_API FString WhereWords(uint8 Where);
 // One act as a row of HIVE.md's table ("| id | system | tier | ... |").
 SIGNAL47_API FString CatalogRow(int32 I);
 // Which fixed acts (the scenarios, by each one's own night rule; the leaving; the eyes away) are on for Seed on Night. On: MaxActs.
 SIGNAL47_API void FixedOn(int32 Seed,int32 Night,bool* On);
 // ---- the live mind (one, the game's) ----
 // A game begins: a save's "hive" block, or none (a new game, an older save, the switch off before): fresh from the seed.
 SIGNAL47_API void Begin(int32 GameSeed,const S47J::FObj& Saved);
 SIGNAL47_API S47J::FObj Save(); // null: nothing to write (off, or no game)
 SIGNAL47_API S47HiveCore::FMind* LiveMind(); // null: none (off, or no game)
 SIGNAL47_API int32 GameSeed();
 // The factor on an event's chance on Night (S47AlienAgenda::EventWeight multiplies by it): 1 when off, with no plan for Night, for an
 // id the hive does not plan.
 SIGNAL47_API float EventBoost(FName Id,int32 Night);
 // Something began (FS47Rhythm::Began, the one common log of starts).
 SIGNAL47_API void NoteShown(FName Id);
 // The player did something that draws their attention (FS47Attention::Add's reason): the memory's count of it.
 SIGNAL47_API void NoteDeed(const TCHAR* Why,double Points);
 // What began since the last call, for the game's step (the journal's "act" lines and the watch on what comes of them).
 SIGNAL47_API TArray<int32> TakeShown();
 SIGNAL47_API void SetNightHour(double NightHour);
 // Tonight's plan (the evening's, or bReplan: thought over in the night for Why, S47HiveCore's Y bits). The log line, the journal line.
 SIGNAL47_API bool Plan(int32 Night,bool bReplan=false,uint32 Why=0);
 // ---- words ----
 SIGNAL47_API FString PlanLine(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M); // "night N (phase, mood m): plan = [..] because [..]"
 SIGNAL47_API FString BeliefLine(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I); // "the operator ignores x (0.18 after 4) ..."
 SIGNAL47_API FString MindLine(const S47HiveCore::FMind& M);   // the temperament, the memory, how much noticed
 // ---- the journal: one JSON object a line ----
 SIGNAL47_API FString JournalPlan(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M);
 SIGNAL47_API FString JournalAct(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I,int32 Night,double NightHour,const FString& Place,float Boost);
 SIGNAL47_API FString JournalSkip(const TArray<S47HiveCore::FAct>& Acts,int32 I,int32 Night,const FString& Why);
 SIGNAL47_API FString JournalOutcome(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I,int32 Night,const FString& Outcome,float Score,double AttentionUp,bool bReach);
 SIGNAL47_API FString JournalLearn(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I,int32 Night);
 SIGNAL47_API FString JournalNight(const S47HiveCore::FMind& M,int32 Night,int32 Planned,int32 Shown);
 inline constexpr int64 JournalMaxBytes=512*1024;
 // A line for the journal's file (kept until the game's step writes it; dropped when the journal is off).
 SIGNAL47_API void Journal(const FString& Line);
 SIGNAL47_API TArray<FString> TakeJournal();
 SIGNAL47_API FString JournalPath(int32 Seed); // Saved/S47Hive/game-<seed>.jsonl
 // ---- FELT-0212 (s47.hive.PlaceMemory; six-map F): the place remembers you ----
 // A ledger of the places of the land (FS47EventPlaces ids, region "land") the player has been at on foot: on how many different nights,
 // the last, how many photographs and casts there. Saved in the hive's block as "places" (optional; an older save has none). What it does:
 //   the feed     a place visited on PlaceFromNights earlier nights or more: a planned act there tonight comes more readily
 //                (S47HiveCore::PlaceBoost: times PlaceK, never past BoostMax, a danger never past DangerMax)
 //   the place    S47Crosstalk::LandPlaceFor prefers such a place for a land act (the hive lies in wait where the player keeps coming)
 //   attention    walking into fresh marks there counts the earlier nights (FS47Attention's ReturnGain)
 //   the sign     back at a place on a later night, one sign that something was there after the player (PlaceSign): their tyre tracks
 //                ringed with stones, a stone circle where they stood with the camera, their cast hole dug out. The first return always,
 //                later returns one in two (the seed's), once a night; FS47Places builds it and says it.
 // 0: none of it, nothing written; the plan for a seed is the same either way (the ledger never moves the plan itself).
 SIGNAL47_API bool PlaceMemoryOn(); // s47.hive.PlaceMemory and On()
 struct FPlaceMem{int32 Nights=0,LastNight=0,Photos=0,Casts=0,SignNight=0;uint8 Sign=0;int32 HidNight=0;double HidX=0,HidZ=0;int32 WalkNight=0;bool bWalkUsed=false;}; // (WalkNight, bWalkUsed: N-70)
 // (SignLine, SignTruck, SignHid: HORROR-MEMORY-20261202, s47.hive.MemoryGrow only)
 enum EPlaceSign:uint8{SignNone=0,SignTracks=1,SignStones=2,SignCast=3,SignLine=4,SignTruck=5,SignHid=6,SignSurvey=7,SignLast=SignSurvey};
 inline constexpr int32 MaxPlaces=48;
 // The player is at a place of the land now (empty: none): a visit on Night (counted once a night), and where a photograph is counted.
 SIGNAL47_API void NotePlaceHere(const FString& Id,int32 Night);
 SIGNAL47_API void NotePlaceCast(const FString& Id);
 SIGNAL47_API const FPlaceMem* PlaceLedger(const FString& Id);
 // Nights the player was there before Night (tonight's own visit not counted: the same all night).
 SIGNAL47_API int32 PlaceNightsBefore(const FString& Id,int32 Night);
 // The sign for a place tonight, decided once a night when first asked (before tonight's visit is counted) and kept. Pure: SignFor.
 SIGNAL47_API uint8 PlaceSign(const FString& Id,int32 Night);
 SIGNAL47_API uint8 SignFor(const FPlaceMem& L,int32 Night,int32 Seed,const FString& Id);
 // ---- HORROR-MEMORY-20261202 (s47.hive.MemoryGrow; horror critique 12, 13): the sign grows, and is found with the eyes ----
 // SignStage: the sign by how often the player has come back and the week (pure). Back the night after they hid there (NoteHid): always
 // a stone ring round the hiding spot (SignHid). Otherwise the first return always, later ones one in two (the seed's, as SignFor):
 // one night before: their tracks ringed (their cast hole dug out, if they cast there); two (or one in week three): a ring where they
 // stood; three or more: a line of stones from the place pointing at SARO's bearing; week four: a ring round where the truck is parked
 // now. Week: 1 to 4 (0: the crew gone, as week four). FS47Places lays it and says it only when the player sees it (within ~8 m, in
 // the lamp or by day, nothing solid between; the hid ring without the lamp): their thought, a tick on the pad, the record. Nothing in
 // the arrival panel. 0: SignFor and the old way (said at 30 m and in the panel).
 SIGNAL47_API bool MemoryGrowOn(); // s47.hive.MemoryGrow and PlaceMemoryOn()
 SIGNAL47_API uint8 SignStage(const FPlaceMem& L,int32 Night,int32 Week,int32 Seed,const FString& Id);
 SIGNAL47_API int32 WeekOfNight(int32 Night); // the hive's phase as a week, 1 to 4; 0 none
 // ---- N-70 (s47.hive.SurveyCopy; theme: your measurements are copied and answered) ----
 // A counter survey the player walked at a place (FS47GeigerSurvey keeps the points; NoteSurveyWalk keeps that it exists, "wn" in the
 // ledger, optional): from night SurveyFrom, on a later night than the walk, back at the place the first sign is SignSurvey, ahead of
 // every other sign: one small stone on each point they measured, the whole pattern in the same order (FS47Places lays it, and says it
 // only when the player sees it, as every grown sign). Once a place (bWalkUsed, "wu", when seen; a new walk at a place not yet answered
 // replaces the old), and at most one such thing a night (the night's measured/led slot, ThemeFree/Seen). Held over a stone the counter
 // ticks a little: sound only, never in a survey, a level, a payment or a finding (FS47Happenings::StoneTick).
 // 0 (or s47.hive.MemoryGrow 0): no walk noted, no SignSurvey, the signs as before.
 inline constexpr int32 SurveyFrom=8;
 SIGNAL47_API bool SurveyCopyOn(); // s47.hive.SurveyCopy and MemoryGrowOn()
 SIGNAL47_API void NoteSurveyWalk(const FString& Id,int32 Night);
 SIGNAL47_API void DropSurveyWalk(const FString& Id);
 SIGNAL47_API void NoteSurveySeen(const FString& Id,int32 Night); // the player saw the stones: used, and the night's slot taken
 SIGNAL47_API bool ThemeFree(int32 Night,const FString& Id); // the night's measured/led slot is free, or this place's
 SIGNAL47_API uint8 DecideSign(const FPlaceMem& L,int32 Night,const FString& Id); // MemoryGrow/SurveyCopy applied to SignStage/SignFor
 // ---- N-81 (s47.hive.SaroSurvey; theme: your measurements are copied and answered, at home) ----
 // From night SaroSurveyFrom, once in week 4, back at SARO after SaroAwayMin minutes and SaroAwayMiles miles away, after SaroFromHour, on a
 // night nothing else "measured or followed" has taken (S47UfoTropes::Watched, ThemeFree): the player's newest kept survey walk is laid
 // out in small stones on SARO's gravel, the same shape and the same steps, the first beside the control room's door (PlaceWalkAt). It
 // happens only at the return (the player was away), is told once when seen in the lamp (the thought, a notebook line, a little
 // attention), stands until the next evening (S47SaroDisturbed::RestoreAt) and is taken away out of sight. The counter ticks over a stone
 // as over any other (FS47Places::SurveyTick): sound only, never a survey point, the station's background, a level or a payment.
 // Saved ("saroSv": night, week, at, seen, points); all optional. 0 (or SurveyCopy 0): nothing laid, no tick, no state.
 inline constexpr int32 SaroSurveyFrom=22;
 inline constexpr double SaroAwayMin=20.,SaroAwayMiles=1.,SaroFromHour=22.;
 SIGNAL47_API bool SaroSurveyOn(); // s47.hive.SaroSurvey and SurveyCopyOn()
 // Pure: Night the night, LastWeekDone the week it was last laid (0: never), bWatched the night's theme taken, Minutes and Miles away,
 // Hour the night hour of the return (19 to 31).
 SIGNAL47_API bool SaroSurveyDue(int32 Night,int32 LastWeekDone,bool bWatched,double Minutes,double Miles,double Hour);
 // Pure: the walk moved so that its first point lies at Door (the steps between the points are kept; to 0.1 m).
 SIGNAL47_API TArray<FVector2D> PlaceWalkAt(const TArray<FVector2D>& Walk,FVector2D Door);
 struct FSaroSurvey{int32 Night=0,Week=0;double At=0;bool bSeen=false;TArray<FVector2D> Pts;}; // Night 0: none laid; Week: the last week laid; Pts road-local
 SIGNAL47_API const FSaroSurvey& SaroSurveyNow();
 SIGNAL47_API bool SaroSurveyFree(int32 Night); // ThemeFree for SARO's own
 SIGNAL47_API void LaySaroSurvey(int32 Night,double Clock,const TArray<FVector2D>& Pts);
 SIGNAL47_API void NoteSaroSurveySeen();
 SIGNAL47_API void ClearSaroSurvey(); // taken away: the week stays
 // HORROR-MEMORY-20261202 (critique 12): the player hid at the place they are at now (NotePlaceHere's), at X, Z: the three.js world
 // position (M->Player->Pos.X, .Z; kept road-local, S47Legs::ORIGINS("road")). Kept in the ledger ("hn", "hx", "hz", optional): the
 // next night they come back, the sign there is a ring of stones round that spot. Nothing with no place, no game or
 // s47.hive.MemoryGrow 0 (or s47.hive.PlaceMemory 0).
 SIGNAL47_API void NoteHid(class US47Main* M,double X,double Z);
 SIGNAL47_API S47J::FObj LedgerSave(const TMap<FString,FPlaceMem>& Ledger);
 SIGNAL47_API void LedgerLoad(const S47J::FObj& Saved,TMap<FString,FPlaceMem>& Out);
 // ---- FELT-0212 (s47.hive.LearnEcho; audit 14): what it learned of the player comes back on the air ----
 // When the hive learns that the player reacts to an act (a belief set: photographed, answered, came closer, watched, called), the next
 // time the player is in the station a CROSSTALK echo of their own behaviour is on the monitor (the camera's flash charging, their own
 // light pattern keyed back, their walking pace knocked, their squelch): text and sound only. From week two, at most once in EchoGap
 // nights. 0: nothing. Not saved (a Continue loses an echo not yet heard).
 SIGNAL47_API bool LearnEchoOn();
 inline constexpr int32 EchoGap=3;
 SIGNAL47_API bool EchoDue(bool bOn,int32 Night,int32 LastEcho,int32 Week); // pure
 SIGNAL47_API void NoteLearned(const FString& Word,int32 Night);
 SIGNAL47_API bool TakeEcho(int32 Night,int32 Week,FString& OutWord);
 // HORROR-MEMORY-20261202 (s47.hive.EchoQuiet; critique 14): the echo is heard, not explained. It waits until the player sits at the
 // receiver in a quiet stretch (no carrier on the air, EchoQuietS of it), plays with no toast, and the record says only "a carrier on
 // no card". Sometimes (EchoTaped: one in two when the player has a cassette) it is "taped": the monitor plays back the player's own
 // last tape, its meter kicking at the same counter. 0: as before (in the station, a toast that explains it).
 SIGNAL47_API bool EchoQuietOn();
 inline constexpr double EchoQuietS=6.;
 SIGNAL47_API bool EchoTaped(bool bHasTape,int32 Seed,int32 Night); // pure
 // ---- the game's side (S47HiveGame.cpp): each step of a Freeform session ----
 SIGNAL47_API void StepGame(US47Main* M,FS47FreeformSession& S,double Dt);
 SIGNAL47_API void StopGame();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
 // For the self-test only, on the game thread: while one lives, On() is bOn and the learning bLearn (-1: the switch).
 class SIGNAL47_API FTestHold
 {
 public:
  explicit FTestHold(int32 bOn,int32 bLearn=-1);
  ~FTestHold();
  FTestHold(const FTestHold&)=delete;
  FTestHold& operator=(const FTestHold&)=delete;
 private:
  int32 WasOn=-1,WasLearn=-1;
 };
 // REVIEW5-20261125: for a self-test only, on the game thread: the live game's hive as it is (the mind, its seed, the hour, the queues,
 // the acts' places) is put back when it ends, and while one lives Begin does not stop the game's side (S47HiveGame's watches stay).
 struct FLiveState;
 class SIGNAL47_API FLiveHold
 {
 public:
  FLiveHold();
  ~FLiveHold();
  FLiveHold(const FLiveHold&)=delete;
  FLiveHold& operator=(const FLiveHold&)=delete;
 private:
  TUniquePtr<FLiveState> Was;
 };
}
