#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// SCEN-SCHOOLYARD-20261121: the schoolyard's game test (S47SchoolYard.h). -S47SchoolYardTest in a Freeform run with a /tmp UserDir: the clock to
// the day of night 9 (-S47SchoolYardNight=N for another of 8 to 14), the scenario's night forced and its visit let past the near-contact refusals
// (FS47Happenings::DevSchoolYard; the place -S47SchoolYardPlace=cemetery etc., else the school), the player put on foot. It logs each phase as it
// comes and takes the pictures a player would see: the prints in the sand by day, the chalk drawings in the yard lamp's light, the swing moving
// by itself, the bell's clapper, and the small ones themselves in the yard, first within 25 m and then within 14, the lamp on them. Then the lamp
// off and standing still until the visit is over, and checks that no more than the night's one danger came of it. Saved/SchoolYardTest/: result.json
// and the pictures.
class FS47SchoolYardTest
{
public:
 explicit FS47SchoolYardTest(US47Main* Main);
 void Step(double Dt);
 // Only the visitor pictures need the lamp's current-frame intensity.
 bool CaptureAfterLamp() const {return bEnabled&&!bDone&&Stage==7;}
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false,bShotSwing=false,bShotBell=false,bShotFar=false,bShotNear=false;
 // SCHOOL-STAGE7-20261122: one of them drawn on screen at any time of the visit; the lamp's cell put back once after the gear's roll took it
 bool bSawSmall=false,bLampRefilled=false;
 int32 LitId=INDEX_NONE,LitFrames=0;
 int32 Stage=0,Checks=0,Night=9;
 // NearestM: the nearest a drawn one came (the player's distance on the ground); NearestOutM: the nearest any one came, drawn or not
 double Started=0,At=0,NearestM=1e9,NearestOutM=1e9,FarShotM=0,NearShotM=0,ViewsSaid=0;
 FString Root,Place,LastPhase;
 TArray<FString> Phases;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const TCHAR* Name);
 // On foot at road-local (X, Z), in the area that has that ground (false: the area is being entered; ask again next frame), looking at
 // road-local (LX, LZ) at LY metres over the ground there.
 bool StandAt(double X,double Z,double LX,double LZ,double LY);
 void LookAt(const FVector& Target);
 void Lamp(bool bOn);
 // SCHOOL-STAGE7-20261122: the lamp on, and a fresh cell in it if the gear's roll near the visit (S47Outfit) burnt it out.
 void KeepLampLit();
};
