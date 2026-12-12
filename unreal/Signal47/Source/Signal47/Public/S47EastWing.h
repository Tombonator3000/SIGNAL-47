#pragma once
#include "S47TubeFlicker.h"
#include "S47Json.h"
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
class US47Main;
class UMaterialInterface;

// SARO east wing (Docs/Design/EastWing/EAST_WING_PLAN.md): the exported 1960s wing is
// retired and a native test lab / parts storage / calibration / garage building stands
// on the same footprint. World frame (three.js export): x 20.2..39.0, z -5.9..5.9, roof 3.6.
// Wall planes match the old shell exactly (x 20.6..38.6, z -5.5..5.5) so the kept roof
// dressing, downspouts and east-end meter stay on the walls.
class FS47EastWing
{
public:
 void TestDoorUp(){DoorOpen=1;bDoorUp=true;bDoorMoving=bDoorHand=false;} // S47FloodProbe: the big opening, at once
 // Freeform: the roll-up door is down (or on its way down), so a guide can say to raise it first.
 bool GarageShut() const{return DoorOpen<.85;}
 // INVASION-R2 (Tom 16 Nov: the doors are to be open in INVASION): every door of the wing open at once while it runs, and as they
 // were after (nothing of it reaches a save: saving waits while INVASION runs, and the states are given back before).
 void HoldOpen(bool bHold);
 explicit FS47EastWing(US47Main* InM);
 ~FS47EastWing();
 void Init();
 void Begin(const S47J::FObj& Saved);
 S47J::FObj Save() const;
 // The independent ticker can run before World enters the next area.
 void SyncGrimeVisibility();
 bool Built() const { return bBuilt; }
 static float LabMood(); // FOG6: s47.eastwing.LabMood's amount now, 0..1 (S47FarmNight takes its glow off the lab's pocket by it)
 static bool OwnsLabFogDensity(); // FOG5: s47.eastwing.LabHaze 1 or .LabRadial: the lab pocket's radial extinction is the wing's, not the yard haze's
 FString LabFogState(const FVector& EyeUE) const; // FOG5-20261119: the lab beam and pocket as they are now (a picture's log line)
 static FBox Footprint() { return FBox(FVector(20.2,-.7,-5.9),FVector(39.0,4.6,5.9)); }
 // Rooms (three.js x,z): test lab, parts storage, calibration/repair, garage.
 static FBox2D Room(int32 Index);
 // EASTWING-SOUND-20261120: the room a point stands in (its walls and thresholds with it), -1 outside the wing
 static int32 RoomAt(double X,double Z);
 int32 RoomOfPlayer() const;
 // T16-13 (s47.look.SaroHaze): how lit Room (0 the test lab, 1 the parts store, 2 calibration, 3 the garage) is now by its own tubes,
 // 0 to 1: the brightest of them as last drawn (switch, power and flicker). -1: the wing is not built or not shown.
 float RoomLight(int32 Room) const;
 static bool SelfTest(TArray<FString>& Lines);
 // DOORFIT-20261124 (Tom, 0.9.203, a picture from inside the test lab: "Doors don't go all the way to the frames"): the personnel
 // and the service leaf (one authored leaf, 1.00 x 2.10 m, in a 1.10 x 2.15 m frame with no stop: 50 mm of sky at each jamb, 30 mm
 // at the head). s47.look.DoorFit 1 (default): the leaf fills the frame less 3 mm at the jambs and the head, over a 6 mm saddle
 // with 8 mm under it, and closes against a stop on the outside of the frame. 0: as it was. The opening, the hinge line, the
 // walking rectangles, the use box and the sound are the same either way. Metres; the gaps are frame to leaf.
 struct FDoorFit{double LeafW=0,LeafH=0,RebateW=0,RebateH=0,Hinge=0,Latch=0,Head=0,Bottom=0,StopLap=0,ClosedAngle=0;bool bStop=false;};
 static FDoorFit DoorFit(bool bOn);
 // a shut door sits in its frame: 2 to 5 mm at the head and both jambs, 6 to 10 mm over the saddle, a stop it laps by 10 mm or more, shut at 0
 static bool DoorFitGood(const FDoorFit& F);
 static double LeafAngle(int32 Leaf,double Amount); // radians about the hinge: 0 shut, a quarter turn into the wing open (0 personnel, 1 service)
private:
 TArray<TWeakObjectPtr<class UStaticMeshComponent>> DoorFitParts;int32 DoorFitShown=-1; // the stops and saddles (s47.look.DoorFit)
 void BuildDoorFit(class UStaticMesh* Trim,class UStaticMesh* Door);
 bool DoorFitShots(); // -S47DoorFitShots
 US47Main* M=nullptr;
 bool bBuilt=false;
 int32 Parent=-1;
 FTSTicker::FDelegateHandle Tick;
 int32 ShotStage=0;double ShotAt=0;
 TArray<TWeakObjectPtr<class USceneComponent>> Parts;bool bShown=true;int32 LabHazeShown=0; // ATMOS-20261119: s47.eastwing.LabHaze as last applied
 bool bLabFogOwned=false,bMoodScatter=false;float LabTubeK=0.f; // FOG6: the first lab tube's level (switch, power, flicker), whatever is drawn
 TWeakObjectPtr<class ULocalFogVolumeComponent> LabFog; // FOG5-20261119: the lab's pocket (s47.eastwing.LabHaze, .LabRadial, .LabHeight)
 TWeakObjectPtr<class USpotLightComponent> LabBeam; // ATMOS2-20261119: the lab's one shaped beam (s47.eastwing.Beam)
 void Dump() const;
 bool Retire();
 void Build();
 bool BuildDetailed();
 bool RelocateAccessDressing();
 TArray<TWeakObjectPtr<class UStaticMeshComponent>> NativeDoors;
 TUniquePtr<class FS47EastWingProps> PropsHelper;
 TUniquePtr<class FS47EastWingSound> Sound; TArray<float> TubeKNow; // EASTWING-SOUND-20261120
 void Block(const FString& Name,const FVector& Min,const FVector& Max,UMaterialInterface* Mat,bool bShadow=true);
 void Light(const FString& Name,const FVector& At,float Lumens,const FLinearColor& Colour,double YawDegrees=0);
 void Walls();
 void Grime();
 // Motorised roll-up door (Tom 4 Nov): two control stations (inside / outside), 4.5 s travel.
 double DriveSince=0;
 double DoorOpen=1;bool bDoorUp=true,bDoorMoving=false,bDoorHand=false,bDoorControls=false,bWasFree=false;
 bool bLeafControls=false; bool LeafOpen[2]={true,true}; double LeafAmount[2]={1.,1.};
 bool bHeldOpen=false,bHeldLeaf[2]={true,true},bHeldUp=true; double HeldDoor=1;
 bool LeafControls(); void UseLeaf(int32 Index); void DoorTest(); int32 DoorTestStage=0; double DoorTestAt=0;
 // FIX10-10: the ceiling tubes have a wall switch inside the lab door; Freeform starts with it off (no saved key = off).
 bool bTubesOn=false,bTubeSwitch=false;TWeakObjectPtr<class USceneComponent> TubeLever;
 bool TubeSwitchControls();void UseTubeSwitch();
 // PT160-DARK-20261121 (playtest d160, 430.png: the test lab with the cot pitch black at 20:33 with the power back on night 3; the tubes'
 // switch was off since the start): s47.eastwing.LabNightLight 1 (default): at night with current, one in the test lab finds its tubes
 // on (the switch thrown for him, heard and said), unless he switched them off himself on this visit to the lab. 0: as before.
 bool bLabWasIn=false,bLabHeldOff=false;
 static bool LabAutoOn(bool bOn,bool bIsFree,bool bIsPowered,bool bInLab,bool bDark,bool bTubesAreOn,bool bHeldOffByHand){return bOn&&bIsFree&&bIsPowered&&bInLab&&bDark&&!bTubesAreOn&&!bHeldOffByHand;}
 // PLAYTEST-20261115 (Tom, d74): the garage's three tubes have their own switch inside by the roll-up door ("garageTubes"; an older
 // save without it keeps them with the lab switch, as they were). bGarage: which switch a tube answers to.
 bool bGarageTubesOn=false,bGarageSwitch=false;TWeakObjectPtr<class USceneComponent> GarageLever;
 bool GarageSwitchControls();void UseGarageSwitch();
 static constexpr double GarageSwitchX=32.85,GarageSwitchY=1.3; // on the south wall's inside face, west of the roll-up opening
 // Tom d98 («Lysbryteren i garasjefløyen må også lyse i mørket som på SARO»): both levers carry SARO's amber locator (FS47RoomLights:
 // Emissive ff8a1c, EmissivePower 4) by its rule exactly (FS47RoomLights::Apply: shown, the switch off, and not the story's dark),
 // so they stay amber in a power cut as SARO's do; here also only in Freeform, where the switches work.
 static constexpr uint32 SwitchGlowColour=0xff8a1c; static constexpr float SwitchGlowPower=4.f;
 static bool SwitchGlows(bool bIsShown,bool bIsFree,bool bStoryDark,bool bTubesAreOn){return bIsShown&&bIsFree&&!bStoryDark&&!bTubesAreOn;}
 TWeakObjectPtr<class UMaterialInstanceDynamic> TubeGlow,GarageGlow;
 float TubeTarget(bool bIsShown,bool bIsFree,bool bIsPowered,bool bGarage=false) const{return bIsShown&&bIsPowered&&(!bIsFree||(bGarage?bGarageTubesOn:bTubesOn))?1.f:0.f;}
 TArray<bool> TubeGarage;
 bool DoorControls();void StepDoor(float Dt,bool bFree,bool bPowered);
 FString DoorLabel() const;void UseDoor();
 TArray<TWeakObjectPtr<class URectLightComponent>> Tubes; TArray<float> TubeLumens; TArray<FS47TubeFlicker> TubeFlicker; // photo pass: deferred-decal dirt bands, floor dust, jamb scuffs, run-off streaks
 bool Step(float Dt);
 void DriveTest();
 int32 DriveStage=0; double DriveStarted=0; bool bDriveRampSeen=false;
 TArray<FString> DriveChecks;
};
