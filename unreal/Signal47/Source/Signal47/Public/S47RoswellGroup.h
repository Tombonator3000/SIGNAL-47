#pragma once
#include "CoreMinimal.h"
#include "S47RoswellBrain.h"

class US47Main;
class USceneComponent;
class UPrimitiveComponent;
struct FS47TripoCreature;
struct FS47GlimpsesIn;

// One native skin, brain, gait and Foley source per individual. Freeform can persist controlled groups.
class FS47RoswellGroup
{
public:
 struct FView
 {
  int32 Id=0; FS47RoswellBrain::EMode Mode=FS47RoswellBrain::EMode::Curious;
  FS47RoswellBrain::EState State=FS47RoswellBrain::EState::Idle;
  FVector Pos=FVector::ZeroVector, Eye=FVector::ZeroVector;
  double Distance=0, Age=0, Speed=0, Crouch=0;
  bool bRoof=false,bRendered=false; int32 Contacts=0, Sounds=0;
  // Where it believes the player is (what it last saw or heard, PHYSICS-20261108: a thrown stone's landing too), if anywhere.
  FVector Memory=FVector::ZeroVector; bool bMemory=false;
  // FIELD-CHASE-20261114: times a hunt rang the last place and let the player go since its mode was set (FS47RoswellBrain::GaveUps).
  int32 GaveUps=0;
  // ALIEN-OWNER-20261123 (S47SmallOne.h): it sees the player now, with its own eyes (FS47RoswellBrain::bSeesPlayer)
  bool bSees=false;
 };
 FS47RoswellGroup(US47Main* Main,USceneComponent* FirstRoot,FS47TripoCreature* FirstBody);
 ~FS47RoswellGroup();
 void Update(double Dt,const FS47GlimpsesIn& Input);
 // LOOP-R10B: Near, a controlled body's way in (an open door): the places nearest it first, within NearReach of it, else none.
 static constexpr double NearReach=9.;
 int32 Spawn(int32 Count,FS47RoswellBrain::EMode Mode,bool bRoof=false,bool bNatural=false,bool bControlled=false,const TOptional<FVector>& Near=TOptional<FVector>());
 // Add only to the current curious ground visit. Returns the active total or INDEX_NONE for a different owner.
 int32 ExpandControlled(int32 Wanted);
 S47J::FObj Save() const;
 bool Restore(const S47J::FObj& Saved);
 void ReleaseControlled();
 // VISIT-SHAPE-20261117 (S47VisitShape): the controlled visit now in hand has a shape: its curious body leaves once it has run from
 // the player or its time is up, and is taken away out of view. Cleared with the group and on release.
 void SetShaped(bool bOn);
 // A controlled group saved at another area, waiting for the player to come back there before its bodies are put back.
 bool RestorePending() const;
 // SearchFor: FIELD-CHASE-20261114, how long a hunt rings the last place before it lets the player go (0: as before).
 void SetMode(FS47RoswellBrain::EMode Mode,double SearchFor=0,double SearchRadius=3.5);
 // A visit's attention, passed to every brain until changed. Unset lets go.
 // OnlyId: the one this is about; INDEX_NONE: all of them.
 void SetAttention(const TOptional<FVector>& Look,double Back,bool bHeard,int32 OnlyId=INDEX_NONE);
 bool Developer() const;
 void Clear();
 TArray<FView> Views() const;
 UPrimitiveComponent* PhotoBody(int32 Id) const;
 // UE-space closed doorway bounds against actual active native body bounds.
 bool DoorOccupied(const FBox& DoorwayUE) const;
 // PLAY-31-19 (-S47AlienDoorTest): a test's look at one body (its place, its doorway counts, whether it may stand where it stands), its
 // errand (FS47RoswellBrain::Errand; unset ends it) and the planted place nearest Near a body may stand on (none: nowhere there).
 struct FDoorProbe
 {
  bool bFound=false,bFreeing=false,bFlinching=false,bStandable=false,bAtGoal=false;
  FVector Pos=FVector::ZeroVector;
  int32 Unsticks=0,TurnBacks=0,ErrandPlans=0,DoorReplans=0,RouteLeft=0;
  FString StepWhy; // DOOR-FLOOR-20261127: its last refused step since the doorway line said one (FS47RoswellWorld::StepWhy)
 };
 FDoorProbe TestProbe(int32 Id) const;
 bool TestErrand(int32 Id,const TOptional<FVector>& To,double Speed=1.2);
 TOptional<FVector> TestPlace(const FVector& Near) const;
 // Why a route from where it stands to To is or is not taken, as FS47RoswellBrain::Plan proves it (the test's log line).
 FString TestWhy(int32 Id,const FVector& To) const;
 bool TestWalk(const FVector& From,const FVector& To) const;
 void TestIgnoreNow(); // (what its queries look past, as its next update will have it)
 FString TestFloorScan(const FVector2D& Centre,const FVector2D& Axis,double HalfAlong,double HalfAcross,double Y) const; // DOOR-FLOOR-20261127 (FS47RoswellWorld::FloorScan)
 FString TestWalkWhy(const FVector& From,const FVector& To) const; // (its refusal said: the ends, and what the capsule met)
 // (TestWalk: a straight walk a body may take, FS47RoswellWorld::MoveAllowed)
 int32 NightCount=0;
 // ALIEN-GOALS-20261124 (review): the night one of them last showed itself away from the town's four places (saved, "showNight").
 int32 ShowNight=0;
 // PHOTO-SNEAK-20261130 (4, s47.photo.SecondLook): a new night (FS47Glimpses::Reset) forgets a second look still waiting; Clear keeps it.
 void ForgetSecondLook();
 // Pure (PHOTO-SNEAK-20261130): a natural one's time out here runs at this pace (half low and dark: its stay twice as long); a place
 // within BackApartM of where the seen one was is not the second look's.
 static constexpr double BackApartM=6;
 static double LifePace(bool bLowDark){return bLowDark?.5:1.;}
 static bool BackTooNear(const FVector& Place,const FVector& Was){return FVector2D::Distance(FVector2D(Place.X,Place.Z),FVector2D(Was.X,Was.Z))<BackApartM;}
 // PLAY-31-19 / ALIEN-AI-20261120: pure door-box cache refresh predicate and door-state diffing (including East Wing lock colliders in saro).
 static bool ShouldRefreshDoorBoxes(bool bPass3On,bool bWebLoaded,bool bSameWeb,const FString& CachedArea,const FString& CurrentArea,bool bAnyStaleBox);
 static void DiffDoorStates(const TMap<FString,bool>& DoorsNow,const TMap<FString,FBox2D>& BoxesNow,const TMap<FString,bool>& LastDoors,bool bSameScene,TArray<TPair<FBox2D,bool>>& OutChanges);
 static bool SelfTest(TArray<FString>& Lines);
private:
 int32 PlaceBodies(int32 Count,FS47RoswellBrain::EMode Mode,bool bRoof,bool bNatural,bool bControlled,const TOptional<FVector>& Near);
 struct FImpl;
 TUniquePtr<FImpl> P;
};
