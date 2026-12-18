#pragma once
#include "CoreMinimal.h"
class US47Audio;

// EASTWING-SOUND-20261120: what the east wing sounds like from where the listener stands, woven from what the game already has
// (US47Audio's hums, steps and recordings, FS47Ambience's wall low-pass). Per room: how shut in it is by the doors as they stand
// (the desert outside falls and loses its top with the door's angle), the room's own echo, and the things in it that make a sound
// where they are: each lit tube's hum at its level K (dark: silent) and the starter's tick as it strikes, the lab fridge's
// compressor cycling, the wall clock, the roof ticking as it cools at night; and the two leaf doors, open and shut told apart.
// Nothing here is posted to S47Noise: none of it is a sound the small ones hear, and none of it is the player's own.
// Positions are three-space metres. Rooms as FS47EastWing::Room: 0 lab, 1 parts storage, 2 calibration, 3 garage; -1 outside.
class SIGNAL47_API FS47EastWingSound
{
public:
 struct FIn
 {
  int32 Room=-1; FVector Eye=FVector::ZeroVector;
  double Leaf[2]={1.,1.}, Door=1.;            // personnel leaf, service leaf, roll-up door: 0 shut .. 1 open
  TArray<FVector> TubeAt; TArray<float> TubeK; // each fixture and its level now (switch, power, flicker)
  bool bShown=true, bPowered=true, bNight=false;
  double Now=0;                                // world seconds
 };
 // ---- the rules (pure) ----
 static double Shut(int32 Room,double Leaf0,double Leaf1,double Door);  // 0 open air .. 1 all shut
 struct FVerb{float Short,Long;};
 static FVerb Verb(int32 Room,double Door);
 static const TCHAR* Surface(int32 Room);                                // the step's surface in a room
 static float TubeHum(float K,bool bInside);                             // a tube's hum for its level
 static bool FridgeRuns(double Now,bool bPowered);                       // the compressor's cycle
 static constexpr float TubeHumFull=.022f,FridgeHum=.03f,ClockTick=.035f,OutsideK=.3f;
 static constexpr double FridgePeriod=150.,FridgeOn=55.,ClockReach=7.;
 static FVector FridgeAt(){return FVector(21.35,.5,-4.68);}
 static FVector ClockAt(){return FVector(25.889,2.02,-1.);}
 static FVector LeafAt(int32 I){return I==0?FVector(21.3,1.,5.5):FVector(38.6,1.,1.2);}
 // ---- the sounding ----
 void Step(US47Audio* A,const FIn& In);
 void Stop(US47Audio* A);
 int32 Ticks=0,Creaks=0,Strikes=0,DoorSounds=0; // counted (tests, the log)
 static bool SelfTest(TArray<FString>& Lines);
private:
 bool bBegun=false,bFridge=false; double LeafWas[2]={1.,1.};
 int32 RoomWas=-1; double NextTick=0,NextCreak=0; TArray<float> KWas; TArray<double> StruckAt;
};
