#pragma once
#include "CoreMinimal.h"
#include "S47AlienAI.h"

class US47Main;
class UPrimitiveComponent;

// ALIEN-INPLAY-20261120 (TODO ALIEN-AI, next step; Tom 20 November: carte blanche for the loops tonight). The figures' shared brain
// (S47AlienAI, Freeform use: watches, keeps low, slips away, never touches) in an ordinary Freeform night, not only behind
// -S47AlienAI. It is the body of what their attention already promises (FS47Attention: the dip at 12, Dale's word at 18, sabotage
// at 50, the visit at 75): nothing new to learn, the same rules made visible.
//
// When (May, one rule, pure; every reason in a fixed order, so the log and the self-test say the same):
//   off          s47.alien.InPlay 0 (then only -S47AlienAI's F10 watchers, as before)
//   not_live     not a live Freeform night somebody plays (a tutorial, a fixture, a run nobody plays)
//   night        nights 1 to 4: never (DECISIONS: no danger before night 5)
//   first_days   the week's danger for the night (director.json's curve) is 0
//   attention    below the warnings (FS47Attention::WarnAt): they have not looked this way yet
//   visit_owns   at SARO at the visit's level: the attention's own visit is what comes there
//   cap          one a night, whatever happens (a record of tonight's, or one begun tonight)
//   danger_night a danger met tonight, or the night's big thing (being taken, the door loop): never on top of it
//   driving, inside   on foot and under the sky only: they never come indoors (no rule here opens a door)
//   tier         the place's full tier (S47NightTiers::AtPlace: SARO from 02:00, the county from 00:00, 23:00, 22:00 by the week)
//   hours        22:00 to 05:30: a close encounter of the third kind (S47CloseEncounter::KindMay, CE-3) and the systems' own end
//   near_rare    near contact as the rhythm asks it (S47NightTiers::NearContactMay)
//   busy         something else holds the night or the ground (one at a time)
//   rest, spacing   the rhythm's rest after something, and its spacing after any start
//   not_drawn    tonight is not one of their nights (NightChance: the week's danger times the attention's step, by the seed)
//   wait         drawn and open, but not yet: ReadyAfter seconds of play with the gate open, so it never comes the moment it may
// What (ModeFor, by attention): Observe (18 to 49) a small one far off that watches and runs when it is stared at, as on the first
// nights; Approach (50 to 74) one that holds still when looked at and comes nearer while the player looks away (S47Stare, from
// night 5); Pair (75 on) the same with a small one beside it. Who: the one most bothered (FS47Attention::Lead), as the visit chooses.
// How: a forewarning first (WarnSeconds: the night's own signs through FS47Omen, the lamp and the walkie, the crickets, the animals,
// and a far sound from that way), then out of the player's sight only (S47AlienAI::SpawnOk, never nearer than SpawnMinM), then the
// brain. What it may go on (S47AlienAI::Observed): what it sees and hears, and where the warning was (what it was told: FKnown).
// After (ConsequenceOf): a field record in the player's words (seen: CE-3 by its key's "_visit"), the attention it earned, a photo
// claim if the camera caught it (FS47FreeformDirector's strange.<group>.n<night>), and the rhythm's rest after a danger.
namespace S47AlienInPlay
{
 inline constexpr int32 FromNight=5;
 // FS47Attention's ladder (held equal in the self-test).
 inline constexpr double ObserveAt=18,ApproachAt=50,PairAt=75;
 inline constexpr double FromHour=22.,UntilHour=29.5; // night hours (S47NightTiers::NightHour): 22:00 to 05:30
 inline constexpr double WarnSeconds=8,MostSeconds=80,SpawnMinM=22,SpawnNearM=30,GateEvery=1;
 enum class EMode : uint8 { None, Observe, Approach, Pair };
 SIGNAL47_API const TCHAR* ModeName(EMode Mode);
 SIGNAL47_API EMode ModeFor(double Attention);

 struct FGate
 {
  bool bCvarOn=true,bLive=true;
  int32 Night=1,Seed=0;
  float WeekDanger=0.f;
  double HourOfDay=0;
  bool bAwayOutdoors=false,bAtSaro=false,bUnderRoof=false,bDriving=false;
  double Attention=0;
  int32 DangerTonight=0;
  bool bBigThingToday=false;
  int32 CapNight=0;          // the night one last came (0: none)
  bool bBusy=false;
  double RestLeft=0,SinceStart=1e9,StartGap=0;
  bool bForceDraw=false;     // -S47AlienInPlayTest: the night's draw counts as drawn (nothing else is passed)
  double OpenFor=1e9;        // seconds of play the gate has stood open tonight
  bool bExposed=false;       // SCEN-CE5-20261121: an exposed night (FS47Exposed): the night's draw x1.5, the wait halved
 };
 struct FVerdict { bool bMay=false; const TCHAR* Why=TEXT(""); EMode Mode=EMode::None; };
 SIGNAL47_API FVerdict May(const FGate& G);
 // The share of nights they come, for the week's danger and the attention's step (0 with no danger).
 SIGNAL47_API double NightChance(float WeekDanger,EMode Mode);
 SIGNAL47_API bool Drawn(int32 Seed,int32 Night,float WeekDanger,EMode Mode,double Boost=1.);
 // Seconds of play with the gate open before it comes (45 to 165, by the seed and the night).
 SIGNAL47_API double ReadyAfter(int32 Seed,int32 Night);
 // Who comes: Lead is FS47Attention::EKind as an int (0 small, 1 low, 2 tall, 3 lights, 4 nobody).
 SIGNAL47_API S47AlienAI::EKind KindFor(EMode Mode,int32 Lead,int32 Seed,int32 Night);
 // The one beside it in a Pair (always a small one).
 inline S47AlienAI::EKind CompanionFor(EMode Mode){return Mode==EMode::Pair?S47AlienAI::EKind::Small:S47AlienAI::EKind::Num;}
 // An Observe body goes by the first nights' rule (runs when stared at): the night it is told is one before S47Stare::BoldFrom.
 SIGNAL47_API int32 BrainNight(EMode Mode,int32 Night);
 // Where one may come out: never nearer than SpawnMinM (the watchers' own ring otherwise, as F10's).
 inline double SpawnMin(double Near){return FMath::Max(SpawnMinM,(Near>0?Near:20.)*.75);}
 // The kinds as the file and the dossier have them.
 SIGNAL47_API int32 AttentionKindOf(S47AlienAI::EKind K); // FS47Attention::EKind as an int
 SIGNAL47_API int32 DossierKindOf(S47AlienAI::EKind K);   // S47Dossier::EKind as an int
 SIGNAL47_API FString PhotoGroupOf(S47AlienAI::EKind K);  // FS47FreeformDirector's strange groups: roswell, pale, tall
 SIGNAL47_API FString PhotoClaimKey(S47AlienAI::EKind K,int32 Night);
 // The night's record: "watcher_n<night>_visit" when it was seen (CE-3, S47CloseEncounter::OfRecord), "watcher_n<night>_signs" when not.
 SIGNAL47_API FString RecordKey(int32 Night,bool bSeen);

 // ---- one encounter ----
 enum class EPhase : uint8 { Idle, Warn, Out, Done };
 struct FOutcome
 {
  EMode Mode=EMode::None;
  S47AlienAI::EKind Kind=S47AlienAI::EKind::Small;
  double Nearest=1e9,LookedFor=0;
  bool bSeen=false,bLit=false,bFroze=false,bCrept=false,bFledNear=false,bPhoto=false,bInside=false,bDrove=false,bCut=false,bTimedOut=false;
 };
 // The player looked at it long enough to have seen it.
 inline constexpr double SeenAfter=.4;
 struct FConsequence { double Points=0; FString Why,Record; bool bSeenRecord=false; };
 inline constexpr double MostPoints=20;
 // ClockText "02:41"; bAtSaro: where (the station's ground, or out on the land).
 SIGNAL47_API FConsequence ConsequenceOf(const FOutcome& O,const FString& ClockText,bool bAtSaro);
 SIGNAL47_API const TCHAR* FigureWords(S47AlienAI::EKind K);

 // ---- what the world reads (FS47DevWaves owns the bodies and answers these) ----
 // An encounter is under way for this game: one at a time (US47Main::OneAtATime) while it is.
 SIGNAL47_API bool Live(const US47Main* M);
 // Its bodies in plain view, for the Director's strange photo claims (At: the body's middle, three-space; Height metres).
 struct FPhotoBody { FVector At=FVector::ZeroVector; double Height=1; FString Group; const UPrimitiveComponent* Comp=nullptr; };
 SIGNAL47_API void PhotoBodies(const US47Main* M,TArray<FPhotoBody>& Out);

 // ---- switches ----
 SIGNAL47_API bool On();        // s47.alien.InPlay (1: in play; 0: -S47AlienAI's F10 watchers only, as before)
 SIGNAL47_API bool TestFlag();  // -S47AlienInPlayTest (the game test in FS47DevWaves: a night-5 run, logged)
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
