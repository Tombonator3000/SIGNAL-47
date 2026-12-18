#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-SHADOWMAN-20261121: the Shadow Man's game test (S47ShadowMan.h). -S47ShadowManTest in a Freeform run with a /tmp UserDir: the clock to
// night 23 at 00:55 (-S47ShadowManNight=N for another of 22 to 30), the scenario's night forced (FS47Happenings::DevShadowMan), and one of
// three paths with -S47ShadowManPath=light (default), watch or run. It stands in the street in front of the Plaza looking at the marquee (the
// forewarning's picture: the projector started by itself, the tubes stuttering), then at the back of the auditorium looking down the aisle
// at the screen: a picture of him in the front row against the white screen, he is looked at (does not move), looked away from (one row
// nearer), looked at again (a picture of him nearer), and then
//   light  the lamp on him: a picture of him stepping back along the screen, and that he is gone; nothing dangerous counted.
//   watch  still and looking: the beam goes ragged (a picture), the time goes (FS47Taken::TakeNow(Shade)): 45 to 110 minutes on, the
//          record, the night's one danger counted, the player where they stood.
//   run    turned away and running (a position stepped each frame at 4 m/s): the chase starts and is counted; turned back to him mid-chase
//          he stops (a picture of him close); out of the door he is out of it: the chase ends, nobody taken.
// Saved/ShadowManTest/: result.json, pictures. A fixture, not human play: the placing, turning and running are scripted.
class FS47ShadowManTest
{
public:
 explicit FS47ShadowManTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0,Checks=0,Night=23;
 double Started=0,At=0,Clock0=0,AttentionBefore=0,FirstM=0,SecondM=0,RunX=0;
 FString Root,Path,LastPhase;
 FVector2D Pos0=FVector2D::ZeroVector;
 bool bShotRagged=false;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // On foot on the town's ground (the diner's area) at the Plaza's local (Bx, By), looking at local (Lx, Ly) at LyUp metres over the floor (false:
 // the area is being entered, or the Plaza does not stand yet; ask again next frame).
 bool StandLocal(double Bx,double By,double Lx,double Ly,double LyUp);
};
