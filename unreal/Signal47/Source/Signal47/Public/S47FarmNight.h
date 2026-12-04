#pragma once
#include "CoreMinimal.h"
#include "S47StreetLamps.h"
class US47Main;
class AS47Web;
class UStaticMeshComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;

// Freeform only: what makes the way out to the farm findable and the farm itself audible. A street lamp at the
// turn-off from the highway, a lamp over the substation's sign, and the farm's own weather and small noises.
class FS47FarmNight
{
public:
 explicit FS47FarmNight(US47Main* Main):M(Main){}
 void Stop();
 void Step(double Dt);
 bool LampsOn() const{return bOn;}
 int32 FarmSounds() const{return Sounds;}
 static FVector EntryLampRoad();
 static FVector TrafoLampWorld();
 static FVector SignLampWorld();
 static FVector SignWorld();
private:
 struct FLamp{TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;TArray<FVector> Offsets;TWeakObjectPtr<UMaterialInstanceDynamic> Head;TWeakObjectPtr<USpotLightComponent> Light;bool bRoadLocal=false;FVector At=FVector::ZeroVector,Aim=FVector::ZeroVector;float Candela=0;S47StreetLamps::FGlow Glow;bool bOnPole=false;FVector PoleFoot=FVector::ZeroVector;FLinearColor GlowOn=FLinearColor::Black;bool bPassDim=false;}; // GlowOn, bPassDim: FARM-PASS-LAMPS-20261204 (the lens as SetOn lit it; dimmed by the pass curve last frame) // PoleFoot: road-local foot of the line pole it hangs on (POLE-FIX-20261124); Glow: a cobra head's lens and halo (STREETLAMP-GLOW)
 US47Main* M=nullptr;
 TWeakObjectPtr<AS47Web> Scene;
 TArray<FLamp> Lamps;
 FString LastArea;
 double SoundIn=4;
 int32 Sounds=0;
 TArray<TWeakObjectPtr<class ULocalFogVolumeComponent>> Hazes;
 void BuildHaze();
 // T16-13: the rooms' air glows a little with the lamps on, seen from out in the yard.
 void StepHaze(double Dt,bool bNight);
 double HazeIn=0,HazeGlow=0;
 bool bHazeNear=false;
 void HazeNear(bool bNear);
 void StepCattle(double Dt,const FString& Area);
 bool HiveLureAhead(const FString& Area,FVector& Out) const; // HIVE-NEXT-20261203 (s47.herd.Face)
 double MooIn=9;
 int32 StareCow=-1;
 int32 Moos=0;
public:
 int32 MooCount() const{return Moos;}
 FVector TestAlarmAt=FVector::ZeroVector;
 // COW-MOO-20261116: a cow is heard to MooReach metres and no further; MooGain is the whole fall with distance (the panner's
 // and the fade on top). A missing recording is silence: MooClip returns null and nothing is made in its place.
 static constexpr double MooRef=8,MooReach=180;
 static double MooGain(double Dist);
 static TSharedPtr<class FS47AudioBuffer> MooClip(const FString& File);
 // PLAY-1126-08: one of the same cattle's recordings at At (three's metres) heard at Eye, as the farm's own cows are (MooReach, the
 // outdoor bus); bAfraid: the frightened herd's quicker, higher call. False when nothing was played (out of reach, no recording, no audio).
 static bool MooAt(class US47Audio* A,const FVector& At,const FVector& Eye,bool bAfraid);
private:
 bool bBuilt=false,bOn=false,bWind=false;
 // WIND-REAL-20261127: the farm's wind loop follows the night's wind spells (FS47Ambience::WindBreeze): its gain, as started, and the last
 TSharedPtr<class FS47GainNode> WindGain;
 double WindBase=0,WindK=-1;
 bool Build();
 void Place(const FString& Area);
 void SetOn(bool bNow,const FString& Area);
 void StepSound(double Dt,bool bNight,const FString& Area);
};
