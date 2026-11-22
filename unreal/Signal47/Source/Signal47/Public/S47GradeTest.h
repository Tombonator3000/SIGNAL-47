#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-GRADE-20261122: scenario J's game test (S47Grade.h). -S47GradeTest in a Freeform run with a /tmp UserDir: the clock to night 31 at
// 23:00 (-S47GradeNight=N for another of 31 to 40), the scenario forced and the night kept to it (FS47Happenings::DevGrade; the place
// -S47GradePlace=land:flat_north, else the grade past the tank), the field recorder, the magnetometer, the flashlight and the camera
// given. On foot at the survey stake looking away, it waits for the thing to come down, records the hum there (TAPE, the place on the
// map) and reads the needle; walks out to 34 m of the figure with the lamp on its visor (seen, the glint, a frame with the light on it:
// choice one, document it); walks in to 20 m (choice two): the 1.5 s warning, the legs held (it tries to walk forward and cannot, turns
// the head, raises the camera and takes a blurred frame), then the thing gone and the minutes with it (-S47GradePath=taken: their
// attention over the line, and the taking instead, through the gate); the next morning the four holes found by daylight (GROUND) and the
// counter over them (GEIGER), its file at MARKS; and the report at SARO (complete, $25 under the week's cap). Each check logs
// "S47: grade test PASS|FAIL: <reason> (stage N)"; the run quits with status 0 or 1. Saved/GradeTest/: result.json and the pictures.
class FS47GradeTest
{
public:
 explicit FS47GradeTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bTaken=false,bMoved=false,bRaised=false;
 bool bPictureWait=false; // a stage's checks done, its picture waiting on the shaders (PictureReady)
 int32 Stage=0,Checks=0,Night=31,DangerBefore=0,TakenBefore=0,ShotsBefore=0;
 double Started=0,At=0,WarnAt=0,HeldAt=0,ClockAtHeld=0,AttentionBefore=0,ShaderSince=0,ShaderSaid=0;
 uint64 QuietFrom=0;
 FVector HeldPos=FVector::ZeroVector;
 FString Root,Place,Path,LastPhase;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Note(const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // SCEN-JN-LOOK-20261122 (d173: 01 and 02 were black, «Preparing Shaders»): true once no shader is compiling and QuietFrames frames
 // have been drawn since (the new land and the figure in the picture as they are), or after ShaderWaitS anyway (said in the log).
 bool PictureReady(double Now);
 static constexpr int32 QuietFrames=10;
 static constexpr double ShaderWaitS=75;
 FString K(const TCHAR* What,int32 N) const{return FString::Printf(TEXT("grade_%s_d%d"),What,N);}
 // On foot at road-local (X, Z), in the area that has that ground (false: the area is being entered; ask again next frame), looking at
 // road-local (LX, LZ) at LY metres over the ground there.
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 // A frame now, as the shutter takes it (the camera raised, the album's exposure, lowered again unless Keep).
 void Expose(bool bKeep);
};
