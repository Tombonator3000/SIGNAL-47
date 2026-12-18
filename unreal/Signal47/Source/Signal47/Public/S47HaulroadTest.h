#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-HAULROAD-20261122: the road for the trucks' game test (S47Haulroad.h). -S47HaulroadTest in a Freeform run with a /tmp UserDir: the
// clock to night 36 at 22:40 (-S47HaulroadNight=N for another of 36 to 45), the scenario's nights forced (FS47Happenings::DevHaulroad).
// It drives the truck south down the highway from 700 m short of the pull-off below Caliche (the CB's dead keying, the stall that
// catches, the jackrabbits), stops short of it in the lights (the eyes on the shoulder: a picture), and then the choices in turn:
//   stay in the truck   it waits in the cab, still, until the boldest is up on the hood at the glass (a picture) and off again;
//   out with the lamp   it gets out: the others run for the brush, the boldest holds its ground; the lamp on it close is its face (a
//                       picture); the prints on the hood found by the lamp;
//   go at them          it walks at the nearest: they all run, toward the east wash, and nothing dangerous is counted;
//   follow the prints   to the trail's end by the lamp: the record and the bearing on the map; the prints where they stood, the hair on the
//                       reflector post; the next morning by day, their holes in the east wash (a picture, the pin on the map);
//   and on the next night, on foot, kept still (-S47HaulroadPath=lift, the default): the boldest comes to the leg and lifts (the eye goes up,
//   a picture), the night's danger counted, the player put down; =lunge: a step at it within reach: heaved up and dropped, attention +6;
//   =taken: their attention at the provoked level: the lift that does not let go (FS47Taken, through its gate).
// It logs "S47: haulroad test PASS|FAIL: <reason> (stage N)" for each check and at the end, and quits with 0 or 1. Saved/HaulroadTest/:
// result.json, pictures. A fixture, not human play: the driving, the placing, the turning and the walking are scripted.
class FS47HaulroadTest
{
public:
 explicit FS47HaulroadTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bShotEyes=false,bShotLift=false,bBraking=false,bNextUp=false;
 // The walk at them (stage 6): begun, and whether they were watching then; the clock of its first step.
 bool bWalked=false,bWalkWatching=false;
 int32 Stage=0,Checks=0,Night=36;
 // The frames the stage has had (its placing runs for the first few whatever the clock says: a picture's hitch can eat its seconds).
 int32 StageWas=-1,StageFrames=0;
 double Started=0,At=0,AttentionBefore=0,AttentionNext=0,EyeBefore=1.62,ClockNext=0,WalkClock=0;
 FString Root,Path,LastPhase;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // On foot at road-local (X, Z) on the land's ground (the area the player is in when it is the road's or the town's; false: the area is
 // being entered, ask again), and turned to look at a point (Three, this area).
 bool StandAt(double X,double Z);
 void Aim(const FVector& Point);
 bool Ground(double X,double Z,FVector& Out) const;
 // A step of the walk at a road-local point, Mps fast (Dt this frame).
 void WalkAt(const FVector2D& To,double Mps,double Dt);
 bool PlayerRoad(FVector2D& Out) const;
};
