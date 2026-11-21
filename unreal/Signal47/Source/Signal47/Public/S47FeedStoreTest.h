#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
class FS47MissionFeed;

// SCEN-FEEDSTORE-20261121: scenario G's game test (S47MissionFeed.h). -S47FeedStoreTest in a Freeform run with a /tmp UserDir: the clock to
// night 19 at 21:30 (-S47FeedStoreNight=N for another of 18 to 24), the mission opened at its place (-S47FeedStorePlace=sheriff, else
// the Feed & Seed), the player on foot out on the street for the fix, at the loading door (the prints, the traps), then at 01:05 inside
// the shop, the lamp on, looking at the door from the store (the forewarning, then the visit): it logs the mission's phases and the
// visit's own as they come, and takes a picture each time the body is drawn within 3 to 20 m (entering the bay, in the doorway, at the
// shut door, noticing, hunting: the shop's tube light and the dock lamp on it). Then the player goes out by the other door (nothing
// follows outside), and the report is handed in at SARO. It checks that the visit asked the rhythm (one danger a night at the most), that
// nobody was taken (the test sets DevNoTake: the taking itself is the self-test's and Taken's) and that the body was seen close. Saved/FeedStoreTest/.
// Started by FS47MissionFeed (its constructor, when the switch is on), stepped by FS47MissionFeed::Step.
class FS47FeedStoreTest
{
public:
 explicit FS47FeedStoreTest(US47Main* Main);
 ~FS47FeedStoreTest();
 void Step(double Dt);
private:
 US47Main* M=nullptr;
 bool bEnabled=false,bDone=false;
 int32 Stage=0,Checks=0,Night=19;
 double Started=0,At=0,LastShot=-100;
 FString Root,Place,LastPhase,LastVisit;
 TArray<FString> Phases,ShotStages;
 int32 Close=0;
 TArray<TSharedPtr<FJsonValue>> Evidence,Pictures;
 bool Check(bool Good,const FString& Text);
 void Finish(bool Good,const FString& Why);
 void Shot(const FString& Name,double BodyM);
 bool StandAt(double X,double Z,double LX,double LZ,double LY); // building coordinates (three-space, the town's area)
 bool FaceBody(FS47MissionFeed& T,double LowerBy);
 void LogStates(FS47MissionFeed& T);
};
