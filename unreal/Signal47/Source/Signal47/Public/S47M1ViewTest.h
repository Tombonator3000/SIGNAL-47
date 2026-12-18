#pragma once
#include "CoreMinimal.h"
class US47Main;

// D164: picture test for the M1 additions seen from afar (-S47M1ViewTest with -S47Freeform and a /tmp UserDir). In turn, with the clock at 00:55 of
// night 23: the far signs E (cairn) and F (tank) from the farm yard at SARO (a baseline picture of the same view first, then the sign forced as the
// natural start does it, pictures as it runs); the town's glow going out, from the yard facing Caliche (s47.m1.Reach 0 baseline twice, then Reach 1
// with the glow lit); room 6's window from the road about 600 m off. Saved/M1ViewTest/: result.json and the pictures. A fixture; the pictures are
// judged by eye and by Tools-side pixel measures, not by the test.
class FS47M1ViewTest
{
public:
 explicit FS47M1ViewTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0;
 double Started=0,At=0;
 FString Root;
 FVector Src=FVector::ZeroVector;
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 void Face(const FVector& Target,double LyUp);
};
