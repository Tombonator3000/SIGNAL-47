#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "UObject/StrongObjectPtr.h"

class US47Main;
class FS47Group;
struct FS47Node;
class UMaterialInstanceDynamic;
class UTexture2D;

// FELT-0212, the horror master's slice A, «SARO isn't yours» (scratch-bm/felt-20261202/horror-master.md, beats 5, 6 and 10). SARO stays
// the safer place: nothing here takes the player, nothing here is a danger, nothing is a slot of the night's danger. What breaks is the
// promise that the lit station is honest: the station's own records and its own lights begin to disagree with the player.
//
//   5 The Night Operator (s47.dread.NightOperator), once each, by the week, only after the player has provably been away from SARO (the
//     area left, the odometer run up):
//       week 2  the OPS console log gets "OPERATOR LOGON  CONSOLE 1" at a minute in the middle of the time away (AS47Story::ConsoleLog,
//               the terminal's FS47LogLine). Sitting at a SARO screen next, the teleprinter chatters and the line is read: a slip, a
//               thought, the night log and a notebook line with the miles on the odometer.
//       week 3  the reel deck holds a take nobody made, at the receiver's own dials as the player left them, written while they were
//               away. Coming into the lit control room the deck plays it by itself, at the deck: the room's tone, the console chair's
//               creak, a breath near the microphone, a creak again, the stop key. A slip with its dials and its counter, a thought, the
//               night log and a notebook line.
//       week 4  from the yard at 40 m or more (never nearer), the lit control-room window shows someone seated in a console chair: a
//               dark seated shape (the painted outline the game ships, FS47WindowWarn's picture, its own card: WindowWarn stays honest
//               and untouched). It is there before the player turns to it and gone only while they look away or come close. Inside,
//               that chair is turned to the room (FS47SaroMoved::TurnChairUnseen, put back by the next evening).
//   6 Lights Fail Toward You (s47.dread.LightsFail): once a game, from night 22, the night of a visit at SARO that held (FS47Attention::
//     Visits, LastVisitOutcome Held; read only, as S47SaroDisturbed reads it) or the next: sitting at a SARO screen a while, the lights
//     go out room by room from the farthest toward the player (records, operations, the hall, then the control room's tubes farthest
//     first), all but the tube over the chair. Ten seconds of nothing (the night's bed and the hums held down). Then the power comes back,
//     everything as it was, and small bare prints stand in the dust under the desk where the player sat (FS47SaroMoved::LayPrintsAt: the
//     same prints, noticed by its own rules: the creak, the notebook, a little attention). No taking; the switches come back as they were.
//   10 False Relief (s47.dread.FalseRelief): once in week 3 and once in week 4, when the relief after a danger plays (FS47Calm, calm_after)
//     the crickets come back as one and the same stretch of the recording three times over, and stop again (the night's bed held down a
//     while). A thought, the night log, a notebook line. No new danger.
//
// Each beat's trigger has a marker for the dread ledger on its own branch (S47Dread30): `// DREAD30: Want(<Beat>)`. Until it is wired,
// the gates here are the beats' own (by the night number and the game's seed, so a Continue keeps them).
//
// Saved under the indoor dread's "nightOp" (all optional: an older save has none and every beat is still to come).
// Every switch at 0: exactly as before (nothing is written, shown, played or laid).
namespace S47NightOperator
{
 SIGNAL47_API bool OperatorOn();   // s47.dread.NightOperator
 SIGNAL47_API bool LightsOn();     // s47.dread.LightsFail
 SIGNAL47_API bool FalseOn();      // s47.dread.FalseRelief

 inline int32 WeekOf(int32 N){return (FMath::Max(1,N)-1)/7+1;}
 // 0 to 1, the same every time for a seed, a night and a salt.
 SIGNAL47_API double Roll(int32 Seed,int32 N,uint32 Salt);
 // The night hour of a clock time (19 to 31: 24 is midnight).
 SIGNAL47_API double NightHour(double Clock);
 SIGNAL47_API FString ClockText(double Clock);

 // ---- 5: the night operator (pure) ----
 constexpr double AwayMinutes=20.,AwayMiles=1.;
 // A return from time away (minutes, miles on the odometer) may carry the week-2 line (Kind 0) or the week-3 take (Kind 1) tonight.
 // Done: the night it was done (0: not yet). bOn the switch. The night's chance is the seed's; the last nights of its week always.
 SIGNAL47_API bool AwayMay(bool bOn,int32 Kind,int32 Seed,int32 N,int32 Done,double Minutes,double Miles,double LeftHour);
 // The minute the line is stamped at, from the time away (LeftAt to BackAt, clock seconds): its middle third, a whole minute, never
 // within five minutes of either end. Unset when the time away is too short.
 SIGNAL47_API TOptional<double> LogonAt(int32 Seed,int32 N,double LeftAt,double BackAt);
 SIGNAL47_API FString LogonLine();
 SIGNAL47_API FString LogonSlip(double At);
 SIGNAL47_API FString LogonNote(double At,double Miles);
 SIGNAL47_API FString TakeSlip(double Freq,double Gain,double Band,double From,double To);
 SIGNAL47_API FString TakeNote(double Freq,double Gain,double Band,double From,double To,double Miles);
 // The take's own cues, seconds from the stop key's first click: what plays when (Kind: 0 key, 1 room tone, 2 chair, 3 breath, 4 stop).
 struct FCue{double At=0;int32 Kind=0;};
 SIGNAL47_API TArray<FCue> TakeCues();
 // Week 4's window: the seated one may stand there now (pure). Dist: the eye to the chair, level metres; bNorth: the eye in front of the
 // north glass; bLit: the control room lit and powered; bOutside: in the yard, out of the building.
 constexpr double FigureMinM=40.,FigureMaxM=160.,FigureGoneM=24.;
 SIGNAL47_API bool FigureMay(bool bOn,int32 Seed,int32 N,int32 Done,double Hour,double Dist,bool bNorth,bool bLit,bool bOutside);
 SIGNAL47_API FString FigureNote(double At);

 // ---- 6: the lights fail toward you (pure) ----
 constexpr int32 LightsFirstNight=22;
 constexpr double LightsSitFor=12.,LightsStep=.85,LightsDark=10.;
 // A held visit on VisitNight (0: none), tonight N, once a game (Done the night it was, 0: not yet), seated SitFor seconds.
 SIGNAL47_API bool LightsMay(bool bOn,int32 N,int32 VisitNight,int32 Done,double SitFor);
 // The order the lights die in: farthest from the player first. Dist: each light's distance; Keep: the one that holds (-1 none, never
 // in the order). Out: indices into Dist.
 SIGNAL47_API TArray<int32> LightsOrder(const TArray<double>& Dist,int32 Keep);
 SIGNAL47_API FString LightsNote(double At);

 // ---- 10: false relief (pure) ----
 // The bit of this week (1: week 3, 2: week 4 and on, 0: earlier weeks) and whether it may come with Mask the weeks done.
 SIGNAL47_API int32 FalseBit(int32 N);
 SIGNAL47_API bool FalseMay(bool bOn,int32 Seed,int32 N,int32 Mask);
 constexpr int32 FalseRepeats=3;
 constexpr double FalseDelay=7.,FalseLen=2.2;
 SIGNAL47_API FString FalseNote(double At);

 // ---- DREAD-QUIET-20261202 (s47.dread.Quiet, S47Dread30.h): nothing explained at the moment ----
 // The notebook's dry lines (the record, the minute, never the meaning), and the night sheet's machine line by kind (0 the logon, 1 the
 // deck's playback, 3 the power; empty for what only the eye saw). The take plays from QuietTakeFrom only (made while away from 19:00);
 // the false relief's last stretch is cut at FalseCutAt of its length (a chirp stopped dead), with the sound pulled out after it.
 constexpr double QuietTakeFrom=22.,FalseCutAt=.58;
 SIGNAL47_API FString LogonNoteDry(double At,double Miles);
 SIGNAL47_API FString TakeNoteDry(double Freq,double Gain,double Band,double From,double To,double Miles);
 SIGNAL47_API FString FigureNoteDry(double At);
 SIGNAL47_API FString LightsNoteDry(double At);
 SIGNAL47_API FString FalseNoteDry(double At);
 SIGNAL47_API FString LogLineDry(int32 Kind,double At);

 // FS47SaroPower::Cut: a power cut is starting: the failing lights (if under way) put everything back first, so the cut's snapshot keeps
 // the lights as they were. Nothing when that beat is not under way.
 SIGNAL47_API void BeforePowerCut();

 // The words this writes, every one (for the banned-word check).
 SIGNAL47_API TArray<FString> AllWords();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

class SIGNAL47_API FS47NightOperator
{
public:
 explicit FS47NightOperator(US47Main* Main);
 ~FS47NightOperator();
 void Begin(const S47J::FObj& Saved);
 S47J::FObj Save() const;
 void Stop();
 // Each frame from FS47IndoorDread::Step (not behind a menu). bAtScreen: at a SARO screen (FS47IndoorDread::AtSaroScreen); bBusy:
 // something of the indoor dread's is under way (a peek, the door, the tall one at the screen).
 void Step(double Dt,bool bAtScreen,bool bBusy);
 // FS47Calm: the relief after a danger has just started to play.
 void ReliefPlayed();
 // The lights are out under this now (others keep their hands off the switches meanwhile).
 bool LightsRunning() const{return LightsStage!=ELights::None;}
 // Broken off at once (a menu, a power cut): everything back as it was, and the beat may come again.
 void Break(){EndLights(false);}

 // Read (tests, the log, F10).
 int32 LogonNight() const{return LogonDone;}
 int32 TakeNight() const{return TakeDone;}
 int32 FigureNight() const{return FigureDone;}
 int32 LightsNight() const{return LightsDone;}
 int32 FalseMask() const{return FalseDone;}
 // F10: the next chance of each comes at once, whatever the night and the dice (the place and the quiet still hold).
 FString DevNext(int32 Beat);

private:
 US47Main* M=nullptr;
 // done (the night, 0 not yet) and owed
 int32 LogonDone=0,TakeDone=0,FigureDone=0,LightsDone=0,FalseDone=0;
 int32 LightsDoneWas=0;                 // LightsDone before the lights started failing (saved instead while they are out)
 double LogonPend=-1;                   // a logon line written and not yet read (its minute; -1 none)
 double TakeFrom=-1,TakeTo=-1,TakeMiles=0,TakeFreq=0,TakeGain=0,TakeBand=0; // a take waiting on the deck (-1 none)
 double LogonMiles=0;
 int32 HeldVisitNight=0,SeenVisits=-1;
 int32 DevWant=0;                       // F10: 5 logon, 51 take, 52 figure, 6 lights, 10 false relief
 // time away (not saved: a Continue starts at SARO)
 bool bAway=false;
 double LeftAt=0,OdoLeft=0,LeftFreq=0,LeftGain=0,LeftBand=0;
 double ScreenFor=0,LookT=0;
 // the take playing
 int32 TakeCue=-1;double TakeT=0;
 // the window
 TUniquePtr<FS47Group> G;
 FS47Node* Card=nullptr;
 UMaterialInstanceDynamic* Mat=nullptr;
 TStrongObjectPtr<UTexture2D> Tex;
 TWeakObjectPtr<class AS47Web> BuiltFor;
 bool bBuildFailed=false,bFigureUp=false,bFigureSeen=false;
 int32 FigureChair=-1,FigureAttemptNight=0;
 double FigureSeenFor=0,FigureUpFor=0;
 // the lights
 enum class ELights:uint8{None,Dying,Dark,Back};
 ELights LightsStage=ELights::None;
 struct FLight{bool bRoom=false;FString Room;int32 Tube=-1;FVector At=FVector::ZeroVector;};
 TArray<FLight> Order;
 int32 LightsNext=0,KeepTube=-1;
 double LightsT=0,PrevHum=1;
 FVector Seat=FVector::ZeroVector;
 // false relief
 int32 FalseLeft=-1;double FalseT=0,FalseFrom=0;bool bFalseIn=false;

 bool Live() const;
 bool AtSaro() const;
 bool InBuilding() const;
 bool InControlRoom() const;
 bool ControlLit() const;
 bool Calm() const;
 void StepAway(double Dt,bool bAtScreen,bool bBusy);
 void StepLogonRead(double Dt,bool bAtScreen);
 void StepTake(double Dt,bool bBusy);
 void StepFigure(double Dt,bool bBusy);
 void StepVisits();
 void StepLights(double Dt,bool bAtScreen,bool bBusy);
 void StepFalse(double Dt);
 void StartLights();
 void EndLights(bool bComplete);
 bool BuildCard();
 void HideFigure();
 FVector DeckAt() const;
 void Noticed(const TCHAR* Key,const FString& Note,const FString& Thought,const FString& DryNote=FString(),const FString& SheetLine=FString());
};
