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

 // ---- the sounds, made (and exported with -S47ExportSounds) ----
 // "arc": a short circuit at a cabinet, crack and crackle with a 120 Hz buzz under it, 1.1 s. "hum": a stalled drive motor trying, 1.7 s.
 // "alarm": one cycle of the array PC's alarm, two square tones, 1.2 s.
 SIGNAL47_API TArray<float> Make(const FString& Name,float Hz);
 SIGNAL47_API FString Synth(US47Audio* A,const TCHAR* Name); // the buffer's key ("arw:<name>"), made once on that audio

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
