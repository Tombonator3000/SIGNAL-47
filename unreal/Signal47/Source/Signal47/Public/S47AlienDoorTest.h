#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
class FS47RoswellGroup;

// PLAY-31-19 (Tom's playtest 31 October, picture 17: a small one stood stuck in the closed entrance door). The door test of the small
// ones' actual Tripo body at a SARO door, in a Freeform run with a /tmp UserDir: -S47AlienDoorTest=<dir> (bare: Saved/AlienDoorTest),
// the door by its id with -S47AlienDoorTestDoor=exit (the visitor entrance, the default; south, east, lab, records). Every other door of
// SARO is shut, this one opened; one body is made (the developer's spawn, FS47Glimpses::DevSpawn) and walked by a test errand
// (FS47RoswellBrain::Errand: its own routes, steps and doorway rules, nothing else decided):
//   pass-ab, pass-ba  through the open door both ways, through its doorway, never freed from it;
//   shut-on-it        the door shut while the body stands in the doorway: the player's close is refused (DoorOccupied), a forced close
//                     (a scripted one, swinging) frees it to one side, never through the shut leaf;
//   open-replan       the door shut, the body on one side asked to the other (no way: it waits), the door opened: it goes through;
//   shut-ahead        the body walking at the door from a few metres, the door shut before it: it never passes, stands free after.
//                     -S47AlienDoorTestFar=A|B starts it from that side's far point (the exit's far A is the ramp's foot in the yard:
//                     the body walks out through the door and down the ramp to it, then back up at the door; s47.alien.RampFoot).
// Throughout: no step longer than a run can make in a frame (no teleport), and never more than 3 s caught (freeing, or where a body may
// not stand). Each case logs "S47: alien door test PASS|FAIL <case>: ..." with what it measured; pictures at each case; result.json.
// The doors are put back as they were. s47.alien.DoorPass2 / s47.alien.DoorUnstick as the run sets them (-ExecCmds).
class FS47AlienDoorTest
{
public:
 explicit FS47AlienDoorTest(US47Main* Main);
 void Step(double Dt);
private:
 enum class EStage : uint8 { Wait, Setup, Spawn, ToStart, PassAB, PassBA, ShutOnIt, OpenReplan, ShutAheadGo, ShutAhead, Done };
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bOk=true,bDoorOk=true,bMultiDoor=false,bHaveDoorsBefore=false;
 EStage Stage=EStage::Wait;
 FString Root,DoorId=TEXT("exit");
 TArray<FString> DoorQueue;
 int32 DoorIndex=0;
 double Started=0,DoorStarted=0,At=0,Clock=0;
 int32 Id=0;
 TMap<FString,bool> DoorsBefore;
 // the doorway (Three metres): its centre, the way through (Axis, unit) and across it, half its depth and width
 FVector2D Centre=FVector2D::ZeroVector,Axis=FVector2D(1,0),Across=FVector2D(0,1);
 double HalfDepth=0,HalfWidth=0;
 FVector SideA=FVector::ZeroVector,SideB=FVector::ZeroVector,FarA=FVector::ZeroVector,FarB=FVector::ZeroVector;
 // the case in hand
 FVector Target=FVector::ZeroVector,LastPos=FVector::ZeroVector;
 bool bHaveLast=false,bInDoorway=false,bShot1=false,bShot2=false,bActed=false;
 double CaughtFor=0,ActedAt=0,S0=0,FirstRouteAfter=-1,MinGap=1e9;
 int32 Teleports=0,Crossings=0,LateCrossings=0,LastSide=0,UnsticksAt=0,ReplansAt=0,PlansAt=0;
 TArray<TSharedPtr<FJsonValue>> Evidence,DoorEvidence,DoorResults;
 // D220 test run: where the player may stand by the door (both sides), the one tried now; the frame before's Dt (the body's last move
 // was made in the group's update of the frame before, with that frame's Dt)
 TArray<FVector2D> PlayerSpots;
 int32 SpotTry=0;
 bool bFarA=false,bFarB=false,bSwapped=false;
 int32 FarSide=0; // PLAY-31-19 (s47.alien.RampFoot): -S47AlienDoorTestFar=A (-1) or B (1): shut-ahead from that far point; 0 as before
 double PrevDt=0,LastStepDt=0;
 void StandAt(const FVector2D& Spot);

 FS47RoswellGroup* Group() const;
 void Line(bool bGood,const FString& Case,const FString& Text);
 void Shot(const TCHAR* Name);
 void FloorScan(const TCHAR* When); // DOOR-FLOOR-20261127: where Support finds no floor over the doorway's way through, in the log
 void CompleteDoor(const FString& Why);
 void Finish(const FString& Why);
 void LookAt(const FVector& T);
 double AlongOf(const FVector& P) const;
 double AcrossOf(const FVector& P) const;
 double GapToDoorway(const FVector& P) const;
 bool InDoorway(const FVector& P,double Grow=0) const;
 int32 SideOf(const FVector& P,int32 Was) const;
 void BeginCase(const FVector& To);
 // the frame's watch over the body: teleports, being caught, crossings of the doorway's plane within its width. False: it failed now.
 bool Watch(double Dt,const TCHAR* Case);
};
