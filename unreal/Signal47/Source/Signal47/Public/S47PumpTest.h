#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-PUMP-20261122: scenario K's game test (S47Pump.h). -S47PumpTest in a Freeform run with a /tmp UserDir: the clock to night 34 at 23:20
// (-S47PumpNight=N for another of 33 to 42), the scenario's night forced at its place (FS47Happenings::DevPump; -S47PumpPlace=tank, else the
// trough), the truck parked by the water with its can of radiator water, the player on foot at the water's edge, the lamp in hand and off.
// It logs the phases as they come and waits for the hum (a picture: the rings on the water), the figure across the water (a picture), and
// then drives one of three paths (-S47PumpPath=):
//   give   (the default: two choices) the lamp on it: it rears with its claws up and their attention rises (a picture); the lamp off in time:
//          it turns back to the truck, and left alone it is at the truck's side (a picture) and gone with the can: the can out of the truck's
//          kit, nothing dangerous counted, nobody taken. Then the morning: by day where it stood, the prints in the mud (a picture); the can by
//          the gas station's bay door (a picture), back in the kit; and at SARO's control room the night's field note.
//   run    the lamp held on it: the claws, and then it comes (the night's danger, counted once; a picture); running for the truck at 4 m/s
//          the player is lifted, the view held (a picture), and at the truck's door it is over: nobody taken.
//   taken  the lamp held on it, it comes; standing still it catches up: through the shared gate the time goes (90 to 180 minutes), and the
//          player comes to at the water's edge (a picture), the record kept.
// Each check logs "S47: pump test PASS|FAIL: <reason>", and the end "S47: pump test PASS|FAIL: <reason> (stage N)"; the run quits with 0 or 1.
// Saved/PumpTest/: result.json, the pictures. A fixture, not human play: placing, turning, the lamp and running are scripted.
class FS47PumpTest
{
public:
 explicit FS47PumpTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bShotA=false,bShotB=false;
 int32 Stage=0,Checks=0,Night=34,WaterBefore=0,DangerBefore=0,Restands=0;
 double Started=0,At=0,Clock0=0,AttentionBefore=0,LitAt=0;
 FString Root,Path,Place,LastPhase;
 FVector2D Water=FVector2D::ZeroVector,Out=FVector2D(0,1),Side=FVector2D(1,0),Me=FVector2D::ZeroVector,TruckRoad=FVector2D::ZeroVector;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence,Pictures;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // On foot on the land at road (X, Z), looking at road (LX, LZ) LY metres over the ground there (false: the area is being entered).
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 // Turn the player where they stand to a point of the area's three-space.
 void FaceWorld(const FVector& P);
 bool FigureWorld(FVector& Out3) const;
 bool PlayerRoad(FVector2D& Out2) const;
 void Lamp(bool bOn);
 FString K(const TCHAR* What,int32 N) const{return FString::Printf(TEXT("pump_%s_d%d"),What,N);}
};
