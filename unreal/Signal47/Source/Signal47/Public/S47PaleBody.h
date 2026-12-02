#pragma once
#include "CoreMinimal.h"
#include "S47Obj.h"
#include "S47TripoCreature.h"

class AS47Web;
class UStaticMeshComponent;
class UBoxComponent;

// The SC02 pale body (Content/Signal47/HorrorSC02, six original meshes, ten parts) for a meeting
// outside the Caliche road group: the same parts and the same stop-motion pose as FS47HorrorThreat,
// hung under another scene group. Positions are three.js metres (x, feet y, z); yaws are UE yaws.
// FS47HorrorThreat keeps its own copy for SC02 until that meeting is moved onto this one.
struct FS47PaleBody
{
 enum class EPose : uint8 { Walk, Listen, Chase, Grab };
 FS47Obj Root;
 TWeakObjectPtr<UBoxComponent> RootComp;
 TWeakObjectPtr<UStaticMeshComponent> Torso, Head, ArmL, ForeL, ArmR, ForeR, ThighL, ShinL, ThighR, ShinR;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> All;
 FS47TripoCreature Creature;
 ES47PaleStyle Style = ES47PaleStyle::Hunter;
 FString CreatureAsset; // another skinned body than the pale
 // For a body with clips: what Apply plays over its standing and walking, and what it stands in. Num: its own.
 ES47Clip Act = ES47Clip::Num, Stand = ES47Clip::Num;
 bool bBuilt = false, bFailed = false, bCollide = true;
 // PLAY-1126-14: an INVASION figure's body (S47DevWaves sets it): its clip choice may follow s47.invasion.Anim2; never set elsewhere
 bool bInvasion = false;
 static constexpr int32 JointCount = 10;
 double JointPose[JointCount] = {};
 int32 JointTick[JointCount] = {};

 // Group: a web handle such as room.group. Prefix names the components and adopted nodes.
 bool Build(AS47Web* W, const TCHAR* Group, const TCHAR* Prefix);
 // Gait 0 standing to 1.4 striding, Phase the stride angle, Clock the held-pose clock.
 void Apply(bool bShow, const FVector& Feet, double BodyYaw, double HeadYaw, double Gait, double Phase, double Clock, EPose Pose, double GrabProgress = -1, const TOptional<FVector>& GrabTargetUE = TOptional<FVector>());
 // On all fours (see FS47CrabMotion); Fold from 0 standing to 1 down. Needs the skinned body.
 void ApplyCrab(bool bShow, const FVector& Feet, double BodyYaw, double HeadYaw, double Clock, double Fold, bool bRun);
 bool Owns(const class UPrimitiveComponent* C) const;
 bool Rendered() const;
 // LIGHT-ROOMS-20261203 (s47.alien.ShadowFirst, S47NightLights.h): coming toward the player out of view, the skinned body's shadow is cast
 // by a shadow-only twin on its own pose (a follower of its bones) a step ahead of it, and the body casts none meanwhile; in view, going
 // away or standing still, the body casts its own as before. Called at the end of Apply and ApplyCrab.
 TWeakObjectPtr<class USkeletalMeshComponent> LeadSkin;
 FVector LeadPrevFeet = FVector::ZeroVector, LeadVel = FVector::ZeroVector;
 double LeadPrevAt = -1, LeadNow = 0;
 bool bLeadTried = false, bLeadShadowOff = false;
 void UpdateLead(bool bShow, const FVector& Feet);
};
