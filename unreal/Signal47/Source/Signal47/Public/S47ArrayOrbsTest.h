#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-ARRAYORBS-20261121: the lights over the antennas' game test (S47ArrayOrbs.h). -S47ArrayOrbsTest in a Freeform run with a /tmp
// UserDir: the clock to night 5 at 20:00 (-S47ArrayOrbsNight=N for another, 2 to 7), the scenario's rules live and two evenings already
// seen (FS47FreeformDirector::DevArrayOrbs; the place -S47ArrayOrbsPlace=saro_yard etc., else the seed's), the Director's own draws
// hushed, the player out in the yard looking at S-02 and S-03, the visit started. It logs each phase as it comes (forewarning, visit,
// after, done), checks a drop-out on the PC and the pilot, pictures the lights and the one over the truck, records at S-03's cabinet,
// walks up to them, sees them go, asks the close pass at 22:05 (from night 5) and pictures it, goes to S-03 the next morning for the
// scorch, and checks that nothing dangerous came of it. Saved/ArrayOrbsTest/: result.json and the pictures.
class FS47ArrayOrbsTest
{
public:
 explicit FS47ArrayOrbsTest(US47Main* Main);
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bShotOrbs=false,bShotTruck=false,bShotPass=false,bTapeTried=false;
 int32 LastOrb=-1;
 int32 Stage=0,Checks=0,Night=5;
 double Started=0,At=0,AttentionBefore=0;
 FString Root,Place,LastPhase;
 TArray<FString> Phases,Unverified;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Note(const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // The player on foot at From (SARO three-space x, z), looking at Target (three-space), the lamp as asked.
 void StandAt(const FVector2D& From,const FVector& Target,bool bLamp);
 bool AdvanceTo(double Clock);
};
