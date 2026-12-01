#pragma once
#include "CoreMinimal.h"
#include "S47WeekCase.h"

class US47Main;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;

// TOM-1127-02 (Tom 27 Nov: «Saker må få tydelig slutning»; FORSLAG 3.3 point 4; s47.case.Endings2 1, 0 as before): the closing beat on
// the site. After a week case's morning is done (the shed's in week one, the empty post's in week three), the next time the player
// comes to the place by day or at dusk, what the case ended with lies there to be seen, by its way out:
//   A  the damage only (the shed's door in pieces in the yard, already there; the post's glass out on the walk) and a few small bare
//      prints out of the doorway that stop: nobody from the station was there.
//   B  as A, and the truck's own tire marks where it was turned and driven off.
//   C  the prints from the doorway straight to where the truck stood that night, once round it, and away.
//   D  the prints out of the doorway the way the player walked home.
//   E  the player's things on the ground by the doorway (the lamp, a notebook page), prints all round them, none leading away.
// No danger and nothing that moves. Noticed: coming within SeenNear of the door and looking at it (or driving up to it), a thought, a
// faint clink of the chain or the glass, and a field record of it by daylight (weekcase_<shed|post>_seen_dN): a lead on the land, so a
// piece on the OPS case board (FS47FreeformCases::LineForFinding). Seen once: the record is the saved state (nothing new is saved).
// Drawn from the case's morning to BrokenNights nights after its night (as the shed's door), only on the land the place is on and
// within DrawFar of it; laid the first time the player comes within DrawFar. The way out from the door is checked on the ground (no
// mark is laid through the building), the way home is kept in front of the door, and a mark whose ground is well off the door's
// (a step, a porch, a roof caught by the look down) is left out. The marks are flat cards in the lit web materials, the prints S47GreyErrand's bare print (BarePrintTexel).
class FS47CaseEndBeat
{
public:
 using EOutcome=FS47WeekCase::EOutcome;
 using EPhase=FS47WeekCase::EPhase;
 static bool On(); // s47.case.Endings2

 // ---- the pure rules (self-tested) ----
 static constexpr double DuskUntil=20.5,DawnFrom=30.5; // the night's hours (FS47Happenings::NightHour, 8 to 32): day and dusk
 static constexpr double SeenNear=18.,SeenLook=.55,SeenSecs=1.5,DrawFar=150.;
 static constexpr double SeenDriveSpeed=8.;  // m/s: driving by faster than this is no look at it
 static constexpr double FrontMin=.2;        // the way home in the door's frame: never less out from the door than this
 static constexpr double GroundOff=.5,GroundSlope=.04; // a mark's ground off the door's by more than GroundOff+GroundSlope*metres: left out
 static constexpr double RegroundNear=40.;   // a lay that had to guess the ground is laid once more within this
 // Pure: a mark's ground near enough the door's to be laid (its height difference, its distance out from the door).
 static bool GroundFits(double DY,double Dist){return FMath::Abs(DY)<=GroundOff+GroundSlope*Dist;}
 // Pure: the way home kept in front of the door (Y at least FrontMin), a unit.
 static FVector2D FrontOf(const FVector2D& Home);
 static constexpr int32 KeepNights=FS47WeekCase::BrokenNights;
 static bool Daylight(double NightHour){return NightHour<DuskUntil||NightHour>=DawnFrom;}
 // Drawn now: the case is over with a way out, its morning done, within its nights, by day.
 static bool Shows(const FS47WeekCase::FState& S,int32 Night,double NightHour);
 enum class EMark : uint8 { Print, Shard, Rut, Lamp, Page };
 // A mark in the door's frame: metres along the front (X) and out from the door (Y); Heading the way it points in that frame
 // (radians, 0 straight out, toward +Y); Size its scale.
 struct FMark{EMark Kind=EMark::Print;FVector2D At=FVector2D::ZeroVector;double Heading=0,Size=1;};
 // The marks for a way out. Home: the way to SARO in the door's frame (a unit); Truck: where the truck stood, in the door's frame.
 static TArray<FMark> Layout(EOutcome O,bool bPost,int32 Seed,const FVector2D& Home,const FVector2D& Truck);
 static constexpr int32 MaxMarks=96;
 // The record kept when it is seen, its key, and the thought.
 static FString Key(bool bPost,int32 Night);
 static FString Record(EOutcome O,bool bPost);
 static const TCHAR* Thought(EOutcome O);
 static bool SelfTest(TArray<FString>& Lines);

 // ---- in the world ----
 struct FSite
 {
  bool bHere=false;                         // the player is on the land the place is drawn on
  FString Area;                             // that land's area ("saro", "road"): S47OpenLand::FromRoad
  FVector2D Door=FVector2D::ZeroVector;     // road-local: the door's foot
  FVector2D Out=FVector2D(0,1);             // road-local unit: out from the door
  FVector2D Truck=FVector2D::ZeroVector;    // road-local: where the truck stood (zero: a few metres out to the side)
 };
 FS47CaseEndBeat(US47Main* Main,bool bInPost):M(Main),bPost(bInPost){}
 ~FS47CaseEndBeat();
 // Every frame from the case's Step. Cheap: the rule (and SiteOf, where the place is) is asked twice a second; only the look at it
 // is followed every frame, and only while it is shown and not yet seen.
 void Step(double Dt,const FS47WeekCase::FState& S,TFunctionRef<FSite()> SiteOf);
 // Gone, components and all; the next Step lays it again if it still shows.
 void Stop();
 bool Shown() const{return bShown;}
 int32 MarkCount() const{return Marks.Num();}
 FString StateText() const;
private:
 US47Main* M=nullptr;
 bool bPost=false;
 struct FPart{TWeakObjectPtr<UStaticMeshComponent> C;EMark Kind=EMark::Print;};
 TArray<FPart> Parts;
 TArray<FMark> Marks;
 TArray<bool> Placed; // a mark laid (false: its ground did not fit, or its part could not be made)
 bool bRetryGround=false,bRegrounded=false;int32 Relays=0;
 TWeakObjectPtr<UTexture2D> PrintTex;
 TMap<uint8,TWeakObjectPtr<UMaterialInstanceDynamic>> Mats;
 FString LaidFor;     // what the parts were laid for (outcome, night, area): laid again when it changes
 FVector DoorAt=FVector::ZeroVector; // three-space, the area the parts are laid in
 bool bShown=false;
 double AskIn=0,LookFor=0;
 bool bWant=false;
 void Lay(const FS47WeekCase::FState& S,const FSite& Site);
 void Show(bool bOn);
 void StepSeen(double Dt,const FS47WeekCase::FState& S);
 UStaticMeshComponent* Part(int32 I,EMark Kind);
 UMaterialInstanceDynamic* Mat(EMark Kind);
 UTexture2D* PrintMap();
 // The ground under At (its Y the expected ground): the area's floor, or a look down from a metre over it. bFound false: a guess.
 double Ground(const FVector& At,bool& bFound) const;
 // Out from the door: Want if its ground holds (two points out), else the next of its turns that does; zero when none does.
 FVector2D CheckOut(const FSite& Site,const FVector2D& Want,double DoorY) const;
};
