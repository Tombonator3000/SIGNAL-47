#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-ARROYO-20261121: the arroyo's game test (S47Arroyo.h). -S47ArroyoTest in a Freeform run with a /tmp UserDir: the night forced to
// night 9 (-S47ArroyoNight=N for another) as one of the low one's, the place the seed's (-S47ArroyoPlace=land:wash_west etc.), the
// clock to 20:20, the bearing; the player on foot at the place with the lamp: the signs; the clock to 23:10, the marks and the planned
// visit (forced past the near-contact refusals as F10's, everything else live). Facing it as it comes: pictures at first sight and
// close (within 40 m, then 22 m, lit by the lamp; its eyes glint by themselves), then the lamp off and standing still: the rule breaks
// (a picture when it stops, the lamp on for it). Then up high (-S47ArroyoWay=high, the default: the highest ground within 25 m, at
// least HighM over it): it stops below and goes; or -S47ArroyoWay=still: standing on, until it has the player (the gate decides).
// Then its prints with the lamp. Each phase is logged as it comes. Saved/ArroyoTest/: result.json and the pictures.
class FS47ArroyoTest
{
public:
 explicit FS47ArroyoTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bHigh=true,bShotFirst=false,bShotClose=false,bShotStop=false,bShotBelow=false,bWentUp=false;
 int32 Stage=0,Checks=0,Night=9,LastVisit=-1,LastRule=-1;
 double Started=0,At=0;
 FString Root,Place,LastPhase;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 void Note(const FString& Phase);
 // On foot at the road-local point, in its leg's area; looking at Look (three's, the player's leg) when set.
 bool StandAtRoad(double RoadX,double RoadZ);
 void LookAt(const FVector& Three);
 void Lamp(bool bOn);
 class FS47MissionArroyo* Mission() const;
};
