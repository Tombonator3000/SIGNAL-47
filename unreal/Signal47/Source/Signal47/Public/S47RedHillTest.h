#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-REDHILL-20261122: scenario M's game test (S47RedHill.h). -S47RedHillTest in a Freeform run with a /tmp UserDir: the clock to night 36
// at 22:02 (-S47RedHillNight=N for another of 35 to 45), the scenario forced at its place (FS47Happenings::DevRedHill; -S47RedHillPlace=
// land:far_east by default, or saucer_rock, cairn), and one of two endings with -S47RedHillPath=faint (default) or take. In order:
//   far      SARO's yard (or 200 m out from it toward the top, if the yard's buildings are in the way): the red point on the ridge, seen and
//            kept as a record, a picture while it is lit on its beat; Dale's word on the walkie, when this run has a carried set.
//   foot     on foot 90 m down the stripe's line from the top: it is there, seen (a picture); the camera raised: the outline (SHAPE),
//            a picture through the finder, a real exposure.
//   stripe   beside the stripe's fourth segment with the lamp on: the dead grass found (GROUND), a picture.
//   mist     12 m from the top, the lamp on and the counter held up: their attention rises, the lamp sags (LAMP), the counter climbs
//            (GEIGER), it stops and looks and the colour goes out of the picture (a picture), the sickness (a picture).
//   down     walked out to 85 m before 38 s in the mist: no warning, the sickness passes (the mist does not follow), a picture.
//   faint    back at 12 m and still: the 1.5 s warning (a picture), down: 20 to 40 minutes gone, the record, the night's one danger
//            counted, the picture back (a picture).
//   take     in the middle, 3.5 m from the top: the 1.5 s warning (a picture), FS47Taken::TakeNow(Ridge) through the gate: 90 to 150
//            minutes gone, the night's danger counted, a picture after.
// Each check is logged "S47: red hill test PASS|FAIL: <check>", the end "S47: red hill test PASS|FAIL: <reason> (stage N)", and the run
// exits with 0 or 1. Saved/RedHillTest/: result.json, pictures. A fixture, not human play: the placing and the turning are scripted.
class FS47RedHillTest
{
public:
 explicit FS47RedHillTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0,Checks=0,Night=36,DangerBefore=0;
 double Started=0,At=0,ClockMark=0,AttentionBefore=0,SickAtLeave=0,MaxColour=0;
 FString Root,Path,Place,LastPhase;
 bool bShotLook=false,bShotSick=false,bFarOut=false,bAttnChecked=false;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Note(const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 void Lamp(bool bOn);
 // On foot on the land at road-local (X, Z), looking at road-local (LX, LZ) LY metres over its ground (false: the area is being entered).
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 // In SARO's yard (false: being entered).
 bool StandYard();
 // Turned (not moved) to look at a three-space point of this area.
 void LookAt(const FVector& W);
 // Turned to the figure's head (false: it is not there).
 bool LookAtFigure();
 bool Me(double& X,double& Z) const;
};
