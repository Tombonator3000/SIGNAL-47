#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-WATERTANK-20261121: scenario F's game test (S47MissionTank.h). -S47WaterTankTest in a Freeform run with a /tmp UserDir: the clock
// to night 16 at 21:30 (-S47WaterTankNight=N for another of 15 to 21), the mission opened at its place (-S47WaterTankPlace=windmill or
// cemetery, else the tank), the player on foot near it for the fix, at the rim (no prints), then at 03:05 55 m off and looking away
// (the body comes only unseen). It logs the mission's phases and the visit's own as they come, turns to the Tall One sitting at the
// rim (a picture at about 40 m, the lamp on), walks in to 27 m with the lamp on (it shifts its weight and rises: a picture), waits for
// the freeze in the lamp (a picture at 25 m or nearer), backs off to 40 m (the lesson), leaves (the visit is over), and hands the report
// in at SARO (complete: the freeze). It checks that the visit asked the rhythm (one danger tonight at the most) and that nobody was
// taken. Every picture keeps the body within 25 to 60 m, the lamp on it or its shape against the sky. Saved/WaterTankTest/.
class FS47WaterTankTest
{
public:
 explicit FS47WaterTankTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0,Checks=0,Night=16;
 bool bRimShot=false; // d162: the rim picture taken, waiting out the Director's rest
 double Started=0,At=0;
 FString Root,Place,LastPhase,LastVisit;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence,Pictures;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name,double BodyM);
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 bool PlayerRoad(FVector2D& Out) const;
 // Turn the player (where they stand) to the body's eyes, LowerBy metres under them (the area's frame).
 bool FaceBody(double LowerBy);
 void LogStates();
};
