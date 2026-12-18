#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-CE5-20261121: the exposed night's game test (S47Exposed.h). -S47ExposedTest in a Freeform run with a /tmp UserDir: the clock to
// night 16 at 22:20 (-S47ExposedNight=N for another of 15 to 30), scenario H forced at the array (-S47ExposedPlace=land:playa etc.), the
// player on foot near the place looking at it: a picture of the one who shines, the flashlight flashed three times (the lights answer
// three, the night becomes exposed: a picture), then the clock stepped through the ladder, the player put where each step can be seen
// and a picture taken while each is drawn and lit (the control room's light, the headlights and the cattle, the figure at the beam's
// edge and nearer, the prints round the player, the figure on the roof, the tall one at the peak turned to the player, the morning's
// ring), the player getting away from the peak; and checks that the night's rules held (one dangerous meeting, nobody taken, the
// attention held at 50). Saved/ExposedTest/: result.json, pictures. s47.alien.InPlay is set to 0 for the run (its own figures would
// take the night's one danger before the peak; it has its own test).
class FS47ExposedTest
{
public:
 explicit FS47ExposedTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0,Checks=0,Night=16,Shots=0,Flash=0;
 double Started=0,At=0,AttentionBefore=0,FlashAt=0;
 FString Root,Place;
 TArray<FString> Steps,Pictures;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const FString& Name);
 // On foot at road-local (X, Z), looking at road-local (LX, LZ) at LY metres over the ground there (false: entering the area).
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 bool RoadOf(const FVector& World,double& X,double& Z) const;
 bool Me(double& X,double& Z) const;
 // Turn where the player stands to look at a three's world point of this area (Up: metres over it).
 bool LookAtWorld(const FVector& W,double Up);
 // Moves the clock to the night hour H of the test's night (22 ten at night, 30 six in the morning).
 bool ClockTo(double H);
 void Lamp(bool bOn);
};
