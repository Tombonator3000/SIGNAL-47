#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-CATTLEGUARD-20261121: the cattle guard's game test (S47CattleGuard.h). -S47CattleGuardTest in a Freeform run with a /tmp UserDir:
// the clock to night 3 at 00:15 (-S47CattleGuardNight=N for another), the scenario's rules live (FS47Happenings::DevCattleGuard; the
// place -S47CattleGuardPlace=road:turnoff etc., else the seed's), the truck put on the highway 900 m short of the place and driven at
// it by the ordinary drive input. It logs each phase as it comes (signs, forewarning, crossing, after), takes a picture of the crossing
// in the lights, stops, lets the engine run near the place, gets out, walks to the prints and to the fence with the lamp, and checks
// that nothing dangerous came of it. Saved/CattleGuardTest/: result.json and the pictures.
class FS47CattleGuardTest
{
public:
 explicit FS47CattleGuardTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bShotCross=false,bShotRun=false,bSawLive=false;
 int32 Stage=0,Checks=0,Night=3;
 double Started=0,At=0,LiveAt=0,AttentionBefore=0,StandAt0=-1;
 FString Root,Place,LastPhase;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // The player on foot this far from the road-local point, looking at it, the lamp on.
 bool StandAt(double RoadX,double RoadZ,double Off);
};
