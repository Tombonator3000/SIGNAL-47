#pragma once

#include "CoreMinimal.h"

struct FS47Profile;

// LOOP-DESK-20261120 (s47.loop.Desk, 1 on, 0 as before): the desk is played, not waited. The pure parts: the take level's drift and what
// holding it is worth, the calibration cross's points and their levels, and which claims a print collected at the wet bench registers.
// The hooks are FS47FreeformSession's (S47LoopDesk.cpp, StepWork, OpenReceiver, OpenTracking, FS47PhotoLab::UseWetBench).
namespace S47LoopDesk
{
 SIGNAL47_API bool On();
 // A take held centred for at least HoldClean of its measured seconds keeps its quality, so the clean bonus; less is capped under the
 // clean line (CleanCap). The quality falls with the share let go, to FloorFactor of what it started at, never under UsableFloor when it
 // started above it (doing nothing still gives a take that reads).
 constexpr double HoldClean=.7,FloorFactor=.45,UsableFloor=.4,CleanCap=.55;
 // The auto scan's extra dwell at each point of the cross (measured seconds): the slower fallback.
 constexpr double AutoDwell=3;
 // How far the level wanders (gain units) and how close is centred, from the card's gain window (half width hw): .75 hw within 2..8 and
 // .3 hw within 1.5..3. The drift never needs the GAIN dial outside the window to centre it.
 SIGNAL47_API double Range(const FS47Profile& P);
 SIGNAL47_API double Tolerance(const FS47Profile& P);
 SIGNAL47_API double Centre(const FS47Profile& P);
 // The drift at T take seconds: 0 at the start, off to one side within four seconds, wandering, within +/- Range. The same every time.
 SIGNAL47_API double Drift(uint32 Seed,double T,double Range);
 // The quality a take ends with, from the quality at its start and the share held.
 SIGNAL47_API double FinalQuality(double Start,double Held);
 // What is heard (and captured) as the needle wanders: 1 centred, FloorFactor at the end of the range.
 SIGNAL47_API double Tone(double Needle,double Tol,double Range);
 // The TAKE LEVEL readout's words: CENTRED, HIGH +n, LOW -n (never a 47).
 SIGNAL47_API FString LevelText(double Needle,double Tol);
 // The cross (north, south, east, west, centre: FS47FreeformSession's order): the names and the level each point reads (the beam's shape).
 SIGNAL47_API const TCHAR* PointName(int32 Point);
 SIGNAL47_API double PointLevel(int32 Point,uint32 Seed);
 SIGNAL47_API FString PointReading(int32 Point,double Level);
 // The unpaid claims standing on this print (claim id, the print it stands on, paid): what the wet bench registers as it is collected.
 struct FClaimRef { FString Id,PhotoId; bool bPaid=false; };
 SIGNAL47_API TArray<FString> BenchClaims(const TArray<FClaimRef>& Claims,const FString& PhotoId);
 SIGNAL47_API FString BenchLine(int32 Registered);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
