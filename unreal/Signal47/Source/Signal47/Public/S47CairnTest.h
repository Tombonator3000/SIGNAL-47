#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-CAIRN-20261121: the cairn man's game test (S47Cairn.h). -S47CairnTest in a Freeform run with a /tmp UserDir: the clock to night 9
// at 20:30 (-S47CairnNight=N for another of 8 to 21), the scenario's night forced (FS47Happenings::DevCairn; the place
// -S47CairnPlace=motel etc., else the cairn), the player put on foot 200 m from the place looking away from it. It logs each phase as it
// comes, turns to him when he stands (a picture while he is watched), looks away and waits for him to come back nearer, walks at him
// (gone before 40 m: where he stood, a picture), then at the cairn lifts the top stone off with E, walks away, moves the clock to the
// morning and finds the stone set back; and checks that nothing dangerous came of any of it. Saved/CairnTest/: result.json, pictures.
class FS47CairnTest
{
public:
 explicit FS47CairnTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0,Checks=0,Night=9;
 double Started=0,At=0,AttentionBefore=0,FirstM=0,SecondM=0;
 FString Root,Place,LastPhase;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // On foot at road-local (X, Z), in the area that has that ground (false: the area is being entered; ask again next frame), looking at
 // road-local (LX, LZ) at LY metres over the ground there.
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 // The player's distance (road-local) from (X, Z).
 double AwayFrom(double X,double Z) const;
};
