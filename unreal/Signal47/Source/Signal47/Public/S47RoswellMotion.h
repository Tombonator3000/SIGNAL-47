#pragma once
#include "CoreMinimal.h"
#include "S47CreatureClips.h"

struct FS47TripoCreature;

enum class ES47RoswellMotion : uint8 { Idle, Listen, Walk, Stalk, Run, Peek, Grab };

// ROSWELL-SNEAK-20261106-09 (Tom: the small one's sneak looked silly; 22 November: keep it if it reads as fear, not comedy). In
// Freeform a shy small one on its own clips sneaks afraid: FS47RoswellGroup asks for it, FS47RoswellBrain paces it (a few short steps,
// a hesitation, stock still at a fright) and FS47ClipMotion poses it (lower, no bob, short steps, the hands in, the head quick to a
// fresh sound, a flinch at a lamp). Every part has its own console variable, and its neutral value is the clips as they were.
namespace S47SneakFear
{
 bool On();          // s47.alien.SneakFear (1): any of it, in Freeform, for a shy one (curious, not leaving) on its own clips
 double Pace();      // s47.alien.SneakFearPace (.8): its sneak's speed, times the pace the clip's steps were made for, in spells
                     //   with hesitations between; 0 the old steady pace (6.5 s on, 1.8 s still)
 double Stride();    // s47.alien.SneakFearStride (.6): its steps, times their length in the clip; 1 as they are
 double LowCm();     // s47.alien.SneakFearLow (6): this much lower on bent legs, sneaking and standing; 0 as the clip
 double Flatten();   // s47.alien.SneakFearFlat (.8): of its steps' rise and fall, this much taken out (no bounce); 0 as the clip
 double Hands();     // s47.alien.SneakFearHands (.7): how far its hands are drawn in to its belly; 0 as the clip
 bool Look();        // s47.alien.SneakFearLook (1): its head snaps round to a fresh sound and holds there (up to 57 degrees)
 bool Startle();     // s47.alien.SneakFearStartle (1): a fresh sound or a lamp coming on it: a flinch, and it freezes a moment
}

struct FS47RoswellPose
{
 ES47RoswellMotion Mode=ES47RoswellMotion::Idle;
 bool bVisible=true, bHeld=false;
 // Distance is the controller's cumulative, collision-resolved travel in metres.
 double SpeedMps=0, DistanceTravelled=0, Crouch=0, HeadYaw=0, HeadPitch=0;
 ES47Clip Act=ES47Clip::Num; // only for a body with its own clips
 // ROSWELL-SNEAK-20261106-09: 1 a shy one afraid (S47SneakFear), set by FS47RoswellGroup only; every other owner leaves it 0, as
 // before. StartleAge: seconds since a fright (FS47RoswellBrain::StartleAge); bFreeze: it stands stock still now.
 // bSnapLook: its head snaps to HeadYaw (a fresh sound).
 double Fear=0, StartleAge=1e6;
 bool bFreeze=false, bStartleLamp=false, bSnapLook=false;
};

struct FS47RoswellContacts
{
 bool bLeft=false, bRight=false;
 double Energy=0;
 // Actual sole contacts in Unreal world centimetres, not Three metres.
 FVector AtUE[2]={FVector::ZeroVector,FVector::ZeroVector};
};

// One instance per small Roswell. Place its parent root before Apply().
// Never shared with the tall Pale threat or between different actors.
class FS47RoswellMotion
{
public:
 FS47RoswellContacts Apply(FS47TripoCreature& Creature,const FS47RoswellPose& In,double Dt);
 void Reset();
private:
 struct FFoot
 {
  FVector Anchor=FVector::ZeroVector, Start=FVector::ZeroVector, Target=FVector::ZeroVector, Current=FVector::ZeroVector;
  double Previous=0;
  bool bSwing=false;
 } Feet[2];
 bool bInit=false,bOnClips=false;
 double Distance=0, Phase=0, Clock=0, Duck=0, HeadYaw=0, HeadPitch=0, Motion=0, Reach=0, SneakK=0;
 FVector LastRoot=FVector::ZeroVector;
};
