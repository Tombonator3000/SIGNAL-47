#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-SIEGE-20261122: the siege's game test (S47Siege.h). -S47SiegeTest in a Freeform run with a /tmp UserDir: the clock to night 35 at 22:40
// (-S47SiegeNight=N for another of 34 to 45; 01:05 for the shack's room, whose roof keeps SARO's full tier from 01:00), the scenario's night
// forced (FS47Happenings::DevSiege; -S47SiegePlace=baca, h08 or shack, else Baca's), and one of four paths, -S47SiegePath=:
//   flash (default)  the truck standing in front of the place, the player at the wheel: the siege begins and is counted once; a figure
//                    comes to an opening not looked at; the head turned to it, it is seen and does not move; looked away from, it is at
//                    another opening (the window-change rule). Then the flash bought and armed and a frame taken of one: SHAPE, the one
//                    lit up, another comes, two at once. Then the key off (the lights with it) and still: they go by, or at Baca's to his
//                    lit kitchen window.
//   dawn             the meeting as above, then the clock to 04:00: they are gone and the night's danger is spent; at 09:30 out of the
//                    truck, the prints in the dust under the windows found by daylight.
//   out              the meeting as above, then out of the truck (left running: it stirs them): out alone, the gate asked and the taking
//                    (the small ones' terms, 35 to 70 minutes), coming to on the porch; the danger counted once.
//   shut             in the line shack's room (-S47SiegePlace=shack is implied): the meeting at its window, doorway and back door; then
//                    the window boarded, the door pulled to and the back door barred, each in its own time: they leave every shut one,
//                    only the roof, and go.
// Each check logs "S47: siege test PASS|FAIL: <reason>", the end "S47: siege test PASS|FAIL: <reason> (stage N)", and the run quits with
// status 0 or 1. Saved/SiegeTest/: result.json and the pictures. A fixture, not human play: the truck is put down, the head turned and the
// shutters used by the test.
class FS47SiegeTest
{
public:
 explicit FS47SiegeTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bRoom=false,bShotOut=false;
 int32 Stage=0,Checks=0,Night=35,DangerAtBegin=-1,SeenSlot=-1,SeenAt=-1,SwapsBefore=0,CountBefore=0,DoorTries=0;
 double Started=0,At=0,Clock0=0,AttentionBefore=0;
 FString Root,Place,Path,LastPhase;
 FVector LookFixed=FVector::ZeroVector;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // Where the truck is put down for the place (road-local) and its heading (0 faces north), facing the house, the trailer or the shack.
 bool TruckSpot(double& X,double& Z,double& Heading) const;
 // The head turned to a point (three-space): in the cab the driver's look, on foot the walker's.
 void LookAt(const FVector& Target);
 // On foot at road-local (X, Z), looking at road-local (LX, LZ) at LY metres over the floor there (false: the area is being entered).
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 // The opening a figure is at that can be looked at from inside (and, unless bRoofToo, not Baca's roof): its slot, -1 none.
 int32 VisibleFigure(bool bRoofToo) const;
 FString Key(const TCHAR* What) const{return FString::Printf(TEXT("siege_%s_d%d"),What,Night);}
};
