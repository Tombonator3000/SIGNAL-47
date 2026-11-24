#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Audio;

// ARRAY-WORK-20261120 (Tom, 20 Nov: "Implementer det der, sabotasje må ha gnistrer og lignende effekter. La PC array vise hvilke nr array
// som er defekte. Alarm på array PC hvis en array slutter å virke."). Pure rules for the array's faults, sectors, repair steps and alarm;
// FS47FreeformWorld (S47ArrayWorkWorld.cpp) puts them in the world. Every part has its own cvar, all 1 by default; 0 is the game as before.
//
// Sectors: each of the four outer branches hears a quarter of the sky round SARO (west 225-315, east 45-135, centre 315-45 over the north
// where its dishes stand up the middle of the field, far 135-225: the long run is the baseline that hears the south horizon behind the
// station); the twelve core antennas only a narrow cone round the main beam, 026 give or take 15, and always. A burst or a bearing from a
// sector with no working antenna is not registered. The rate curve and the bearing widths (FS47ArrayWear::RateForCount,
// FS47Places::SpreadFor) are untouched: a mended branch measures faster and narrows bearings as before, the sector rule comes on top.
//
// Faults read at the dish, not on the PC: NO DRIVE (the drive motor hums and judders but does not turn), NO POWER (the pilot lamp is dead),
// SKEWED (a burnt relay leaves the dish hanging off the array). The PC says which branch and which antennas are out and how they read;
// the part is found by looking, so the wrong part in the pouch means another trip to Caliche. A sabotaged dish reads SABOTAGE? on the PC.
namespace S47ArrayWork
{
 SIGNAL47_API bool Sectors();  // s47.array.Sectors
 SIGNAL47_API bool Faults();   // s47.array.Faults: fault kinds, the physical readings, the PC list without parts
 SIGNAL47_API bool Steps();    // s47.array.Steps: the branch repair in steps at the cabinet instead of the 3 s timer
 SIGNAL47_API bool Sabotage(); // s47.array.Sabotage: sparks, crackle, flicker and the trace left at a sabotaged dish
 SIGNAL47_API bool Alarm();    // s47.array.Alarm: the array PC's alarm when a dish stops working

 enum class EFault : uint8 { None, NoDrive, NoPower, Skewed };
 SIGNAL47_API const TCHAR* FaultId(EFault K);        // "nodrive", "nopower", "skewed", "" (saves)
 SIGNAL47_API EFault FaultFrom(const FString& Id);   // unknown: None
 SIGNAL47_API FString StatusWord(EFault K,bool bSabotage); // OK / NO DRIVE / NO POWER / SKEWED / SABOTAGE?
 SIGNAL47_API const TCHAR* PartFor(EFault K);        // stock item for a single dish: drive_motor, fuse, relay
 SIGNAL47_API EFault BranchFault(const FString& BranchId); // west, centre NO POWER; east SKEWED; far NO DRIVE
 // What the player sees at the dish from outside (the label), and inside the opened hatch (names the part: it is in the hand there).
 SIGNAL47_API FString Reading(EFault K);
 SIGNAL47_API FString Inside(EFault K,bool bSabotage);
 // A sabotaged dish's trace: 1 the hatch prised open, 2 a cut and scorched cable, 3 prints in the dust at its foot (and the hatch).
 SIGNAL47_API FString TraceWords(int32 Trace);
 // The drawn kind of an ordinary fault (seeded) and of a sabotage (only what a hand can do quickly: a pulled relay, a cut feed).
 SIGNAL47_API EFault DrawFault(uint32 Seed,int32 Day,int32 Serial);
 SIGNAL47_API EFault DrawSabotage(uint32 Seed,int32 Day,int32 Serial);
 SIGNAL47_API int32 DrawTrace(uint32 Seed,int32 Day,int32 Serial);
 // Where a dish with a burnt relay hangs: swung 15 to 20 degrees round from where it stood and sagged 15 to 20 degrees, each dish its own
 // way (by its number), so a skewed dish reads wrong against its neighbours at a glance. X az, Y el (never under 5).
 SIGNAL47_API FVector2D SkewOf(const FString& Dish,double Az,double El);

 // ---- sectors ----
 constexpr double CoreAz=26,CoreHalf=15;
 SIGNAL47_API int32 SectorBranch(double Az); // index in FS47ArrayWear::Branches(): 0 west, 1 east, 2 centre, 3 far
 SIGNAL47_API bool InCore(double Az);
 SIGNAL47_API FString SkyWord(double Az);    // "the west", "the north" ... for the missed line
 SIGNAL47_API const TArray<FString>& CoreDishes(); // the twelve not in any branch
 // Whether something from Az is heard, given which antennas work; and which one heard it (a working dish of the sector's branch, else of the
 // core when Az is in its cone; empty: nobody did). Salt picks among the working ones, the same for the same event.
 SIGNAL47_API FString HeardBy(double Az,uint32 Salt,TFunctionRef<bool(const FString&)> Working);
 SIGNAL47_API bool Covered(double Az,TFunctionRef<bool(const FString&)> Working);

 // ---- the branch repair at its junction cabinet ----
 // ARRAY-MINI-20261120: Peaking, after the movement test with s47.array.MiniGames: the dishes are up and want peaking at the cabinet
 enum class EStep : uint8 { Closed, Opening, Open, Swapping, Closing, Testing, Peaking };
 constexpr double OpenSeconds=2.5,CloseSeconds=2.0,TestMaxSeconds=25,StepReach=4.0;
 SIGNAL47_API double SwapSeconds(const FString& Item); // fuse 5, relay 7, splice_kit 14, drive_motor 20 (each unit)
 // The whole job in seconds of real time for a branch's needs: open, every unit swapped, close, the slew back (RepairTurnSeconds).
 SIGNAL47_API double JobSeconds(const TArray<TPair<FString,int32>>& Needs);

 // ---- the alarm on the array PC ----
 struct SIGNAL47_API FAlarm
 {
  TArray<FString> Known;   // dishes known down (the baseline: no alarm for these)
  TArray<FString> Ringing; // fallen since and not acknowledged
  // A start or a load: what is down now is known, nothing rings that was not already ringing.
  void Baseline(const TArray<FString>& Down);
  // Each frame: newly down dishes ring (returned in Fresh); mended ones leave both lists.
  bool Update(const TArray<FString>& Down,TArray<FString>& Fresh);
  void Ack(){Ringing.Reset();}
  bool Live() const{return Ringing.Num()>0;}
  S47J::FObj Save() const;
  void Load(const S47J::FObj& O); // missing: nothing rings
 };

 // ---- QUICK-REPAIR-20261124 (Tom, 24 Nov, 0.9.198: "repairing the array must be streamlined: a lot of clicking before anything
 // happens and before you get to the repair"). s47.loop.QuickRepair 1 (default): the fault is said in one line with where it is and the
 // part it takes (NOW, the ARRAY PC, the alarm out in the yard); E at the dish's cabinet with the part in the pouch opens the hatch and
 // starts the work at once (no panel); the work is time at the box (walk off and it waits), the part spent as it goes in; the hatch
 // shuts, the out-and-back test runs by itself and the dish reports itself back (an open work order is signed off by the test). A
 // branch's junction the same: one E opens the box, fits every part in the pouch, closes it and runs the test, with no peaking. What
 // stays: which dish first, the part in the pouch or not, the minutes out at the box in the dark. 0: the panels, the steps and the
 // jobs by hand as before (S47ArrayWorkWorld.cpp, S47ArrayMini). The world's side is S47ArrayQuick.cpp.
 SIGNAL47_API bool QuickRepair(); // s47.loop.QuickRepair
 constexpr double QuickReach=StepReach+1.5,QuickHatchSeconds=2.0,QuickTwistSeconds=8.0;
 // The work at a dish's cabinet in seconds: the hatch, the cut feed twisted back (a sabotaged NO POWER), the part (SwapSeconds)
 SIGNAL47_API double QuickSeconds(const FString& Part,bool bTwist);
 // The one line for a dish's fault: what it reads, the part and whether the pouch has it, and the single next step. K None: the old
 // relay order. Have: that part in the pouch.
 // PARTS-AT-HAND-20261124 (s47.loop.PartsAtHand): HaveWords ("have 2, in the truck") and Source (where to get it, a sentence) say the
 // part's clause; both empty: the old words (Have alone)
 SIGNAL47_API FString QuickFaultLine(const FString& Dish,EFault K,bool bSabotage,const FString& PartTitle,int32 Have,const FString& HaveWords=FString(),const FString& Source=FString());
 SIGNAL47_API FString QuickWorkLine(const FString& Dish,const FString& What,double Done); // What: the hand step in hand; Done 0..1
 // QUICK-REPAIR (Tom, 24 Nov: "short hand repair"): the job by hand stays, short. s47.loop.RepairSteps (4; 1 to 12, 0 reads 1) presses of
 // E at the box, each a real step of the work on that part (HandStep); the part's swap time passes between them, a share after each
 // press (HandGate: how much of Total the presses so far let run), and stops while the player is away. 1: one press, the rest by itself.
 SIGNAL47_API int32 RepairSteps();
 SIGNAL47_API double HandGate(double Total,int32 Steps,int32 Pressed);
 SIGNAL47_API FString HandStep(const FString& Part,int32 Index,int32 Steps); // "undo the four mounting bolts", ...
 SIGNAL47_API int32 HandIndex(int32 Index,int32 Steps); // 0..3: which of the four real steps the Index-th of Steps presses is
 // The gate over several parts in turn (a branch's motor, then its relay): Times each part's (or run of like parts') swap time, StepsEach
 // the presses for each; how much of the whole the presses so far let run
 SIGNAL47_API double HandGateRuns(const TArray<double>& Times,int32 StepsEach,int32 Pressed);
 SIGNAL47_API const TCHAR* PressSound(const FString& Part,int32 Index,int32 Steps); // the tool heard as that press is made
 // ---- ARRAY-SOUND-20261124 (Tom, 24 Nov: "The array lacks sound?"). s47.array.Sound 1 (default): every working pedestal hums low
 // within some metres (the transformer hum already in the project, night/hum0), a dish with NO POWER is dead quiet, a burnt relay
 // (SKEWED) stutters and ticks, a NO DRIVE pedestal hums weak under its stalled grind (StepJudder); the dishes that turn are heard
 // where they stand (the recorded obsArraySlew, never used before, the drive's contactor as they start and stop) on top of the made
 // motor bed; the work at a box knocks with the hand tools of S47ArrayMini. 0: as before.
 SIGNAL47_API bool Sound(); // s47.array.Sound
 constexpr double HumFull=10,HumGone=22,ToolBeatSeconds=1.4;
 // A pedestal's hum, 0..1, at Dist metres, by its fault, at time T (seconds); Salt the dish's own (its stutter, its waver)
 SIGNAL47_API double PedestalHum(EFault K,double Dist,double T,uint32 Salt);
 // The hand tool heard on the Beat-th knock of the work on Part: one of S47ArrayMini::SoundNames()
 SIGNAL47_API const TCHAR* ToolSound(const FString& Part,int32 Beat);
 // Sounds the array still lacks, wired and silent until a recording of that name is imported (US47Audio::Sfx plays nothing for a
 // name it has no buffer for): the wind in a reflector's mesh and its panels ticking, heard close to a dish.
 inline const TCHAR* const MeshWind=TEXT("array_mesh_wind");
 // ARRAY-SOUND2-20261124 (Tom, 24 Nov: "the sound is too weak inside, heard dampened inside; let the six nearest have sound. When a
 // repaired antenna turns, the sound must come too"). The turning dishes are heard at the s47.array.SoundDishes (6, 0 to 12) nearest,
 // each voice weighted by its rank (SlewWeight: the nearest 1, the next 0.8, then 0.39 falling by a quarter; the sum held at 1.6 times
 // the two nearest's), each dish at its own rate and starting a little after the one nearer the control building (StartDelay). Inside a
 // building (S47IndoorAudio::Current) they come through the walls: low-passed to IndoorLp and at s47.array.SoundIndoorGain of their
 // level outdoors at the same distance (WallGain, WallCut), the contactors thumping through as they are. Whatever turns a dish is heard:
 // POINT ARRAY, a repair's movement test, a skewed dish's sag, the big night, a scripted beat, the predecessor's salute and stow.
 SIGNAL47_API int32 SoundDishes();     // s47.array.SoundDishes
 SIGNAL47_API double SoundIndoorGain(); // s47.array.SoundIndoorGain
 // ARRAY-SOUND4-20261124 (Tom, playing 0.9.201: "I do not hear the arrays moving, and no THUNK when they have finished setting"). The
 // voices were there and far too low and dull (0.22 of a 60-500 Hz drone falling from 6 m: from the control room the nearest dish is
 // 40 m off). Now: the slew at 0.6 falling from 8 m, a drive whine on top at the nearest turning dish, indoors never under a floor
 // (the rumble through the wall whatever the distance), the brake's THUNK at the nearest dishes when the last of them has reached
 // its target, and a line in the log as the array starts and stops turning. s47.array.SoundLevel scales the three (1).
 SIGNAL47_API double SoundLevel(); // s47.array.SoundLevel
 constexpr double IndoorLp=550,OpenLp=18000,SlewSumMost=1.6;
 SIGNAL47_API double SlewWeight(int32 Rank,int32 Count); // 0..1
 SIGNAL47_API double WallGain(double Interior); // 1 out .. SoundIndoorGain shut in
 SIGNAL47_API double WallCut(double Interior);  // OpenLp out .. IndoorLp shut in, Hz
 SIGNAL47_API double StartDelay(double FromBuilding); // seconds after the command a dish this far (m) from the control building starts
 // Which turning dishes are heard: Dist each dish's distance from the listener, below 0 when it does not turn; the Count nearest within
 // Reach, nearest first
 SIGNAL47_API TArray<int32> SlewPick(const TArray<double>& Dist,int32 Count,double Reach);
 // ARRAY-SOUND3-20261124: the array's own made sounds (Scripts/make-array-sounds.py, staged to Content/Audio/Raw/night, read at run
 // time): "arraywind" (the mesh's wind, a loop) with "arraycreak" (the steel loading, one-shots), "arrayhum" (a pedestal, a loop; was
 // the transformer's hum0), "arraychatter" (a burnt relay failing to hold; was a stutter of a click). A build without them falls back
 // to the old sound (one log line). The mesh's wind follows S47Wind's strength: nothing in calm air (MeshWindLevel).
 constexpr double MeshReach=18;
 SIGNAL47_API double MeshWindLevel(double Strength,double Dist); // 0..1
 // ---- TURN-ENVELOPE-20261124 (Tom, playing 0.9.203: twice "no array sound"). The TRACKING cross steps (half a degree at 2.2 deg/s)
 // turned the dishes for 0.2 to 0.7 s: the slew voices came up and went down inside their own start delay and the thunk (turns of
 // 1.2 s or more) never came, so nothing was heard. Under s47.array.Sound every turn now has a sound envelope: the motor spins up
 // over EnvSpinUp, holds for max(the turn, EnvHoldLeast), spins down over EnvTail; a dish that starts again within EnvMerge of
 // stopping (the next step) carries on in the same envelope instead of starting its voices again. The end of every turn is heard: a
 // short step the contactor's light clack and a small brake clunk, a turn of 1.2 s or more the brakes' full THUNK as before.
 constexpr double EnvSpinUp=.4,EnvHoldLeast=1.2,EnvTail=.6,EnvMerge=1.5,EnvLongTurn=1.2;
 SIGNAL47_API double EnvelopeSeconds(double Turn); // how long a turn of Turn seconds is heard: spin-up + max(Turn, hold) + tail
 struct SIGNAL47_API FTurnEnvelope
 {
  double Age=-1;   // seconds since the turn began, below 0: waiting its start (Delay) or not turning (bLive false)
  double Span=0;   // from the start to the dish's last movement (merged steps count as one turn)
  double Idle=0;   // seconds since it last moved
  double StepAt=0; // when the latest step began (a merged step holds the sound its own spin-up and hold after it)
  bool bLive=false,bTail=false;
  // A frame: Moving whether the dish turns now; Delay its drive's start after the command (StartDelay), for a new envelope.
  // Returns 1 the frame a new envelope begins, 2 the frame the spin-down (and the end sound) begins, 3 the frame it ends, 0 else.
  int32 Step(bool bMoving,double Dt,double Delay=0);
  double Gain() const; // 0..1: up over the spin-up, held, down over the tail
  double TailAt() const; // when the spin-down begins (seconds of Age)
  double Length() const{return TailAt()+EnvTail;} // the whole envelope, merged steps and all
 };
 enum class EEndSound : uint8 { None, Clack, Thunk };
 SIGNAL47_API EEndSound EndSoundFor(double Turn,double Level); // a short step's clack and clunk, a long turn's THUNK; Level 0: none
 // s47.array.SlewTime (1): POINT ARRAY's big moves take a believable time (a real 1986 array slewed 0.5 to 2 deg/s, tens of seconds
 // for a big move; the game's drives ran 9 deg/s az and 5.4 el): a move takes the longer of its old time and Angle / SlewRealRate,
 // at most SlewCapSeconds of lengthening (REVIEW2-20261124: never quicker than the old speed: a 90 degree swing that took 10 s still takes
 // 10 s, a 5 degree step 2.5 s). 0: the old speed.
 constexpr double SlewRealRate=2.0,SlewCapSeconds=8.0,SlewElShare=.6;
 SIGNAL47_API bool SlewTime(); // s47.array.SlewTime
 SIGNAL47_API double SlewSeconds(double DAz,double DEl,double Slew); // a move's time at Slew deg/s (elevation at SlewElShare of it)
 SIGNAL47_API double BelievableSlew(double DAz,double DEl,double Base); // the speed (deg/s, az) for that move; Base when it is small

 // ---- the sounds, made (and exported with -S47ExportSounds) ----
 // "arc": a short circuit at a cabinet, crack and crackle with a 120 Hz buzz under it, 1.1 s. "hum": a stalled drive motor trying, 1.7 s.
 // "alarm": one cycle of the array PC's alarm, two square tones, 1.2 s.
 SIGNAL47_API TArray<float> Make(const FString& Name,float Hz);
 SIGNAL47_API FString Synth(US47Audio* A,const TCHAR* Name); // the buffer's key ("arw:<name>"), made once on that audio

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
