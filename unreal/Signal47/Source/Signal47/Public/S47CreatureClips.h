#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UAnimSequence;
class USkeletalMesh;
class UPoseableMeshComponent;
class USceneComponent;
struct FS47TripoCreature;
struct FS47PaleContacts;

// The clips Tom's Tripo bodies came with; each body has its own selection (S47KindBody). Observe, LookAround, Relax and Shh
// are the Tall One's, Angry and Frustrated the Pale One's, Afraid the small one's. Num: none.
enum class ES47Clip : uint8 { Idle, Walk, Climb, JumpDown, Angry, Frustrated, Sneak, Listen, Run, Fall, Afraid, Observe, LookAround, Relax, Shh, Sit, Jump, Freeze, Num };

// PLAY-1126-14 (INVASION-ANIM2, 1 Dec 2026): s47.invasion.Anim2 (default 1). 1: a clip a body does not have is asked for by its
// package first (no load of an asset that is not there), and a missing clip falls back to the nearest one the body has (FS47ClipBank::
// Nearest, one line in the log per body and clip); a body with a run of its own wears it in a fast chase (FS47TripoCreature::ApplyPale,
// shorter steps below its clip's speed); INVASION's figures die by their own fall clip where they have one, else crumple (S47AlienAI::CrumpleAt). 0: as before.
namespace S47InvasionAnim2 { SIGNAL47_API bool On(); }

// ROSWELL-SNEAK-20261106-09 (S47SneakFear, from FS47RoswellMotion): how a body afraid wears its sneak and its standing clip. All
// as given here (Weight 0, Stride 1) is the clips as they are, as for every body but a shy small one in Freeform.
struct FS47ClipFear
{
 double Weight=0;    // 0 .. 1, eased in by the motion; a walk, a run and an act take none of it
 double Stride=1;    // its sneak's steps, times their length in the clip: shorter and quicker for the same ground
 double LowCm=0;     // this much lower on bent legs; standing, never higher than its sneak goes
 double Flatten=0;   // of its sneak's rise and fall, this much taken out
 double Hands=0;     // how far its hands are drawn in to its belly, elbows in
 // Seconds since a fright (a fresh sound, a lamp coming on it): a flinch, stronger for a lamp; bSnapLook: the head snaps to HeadYaw.
 double StartleAge=1e6;
 bool bStartleLamp=false, bSnapLook=false;
 bool bFreeze=false; // stock still: the standing clip held where it is, a tremble, quick shallow breaths
};

// One clip-wearing body's request for this frame. Where the root is moved stays with whoever moves it, as for the
// procedural motions: a gait's phase is read from how far the root has really gone, so its feet cannot glide.
struct FS47ClipPose
{
 bool bVisible=true;
 // The owner's held clock. HeadYaw and HeadPitch are relative to the body.
 double Clock=0,HeadYaw=0,HeadPitch=0;
 // What it plays standing and moving. Num: the bank's own idle (or listen), and its walk.
 ES47Clip Stand=ES47Clip::Num,Move=ES47Clip::Num;
 // Plays over either.
 ES47Clip Act=ES47Clip::Num;
 FS47ClipFear Fear;
 // PLAY-1126-14 (s47.invasion.Anim2, FS47TripoCreature::ApplyPale): its run's steps, times their length in the clip (1: as made);
 // a run below its clip's speed takes shorter steps at the clip's own beat instead of a slow-motion bound.
 double RunStride=1;
 // PLAY-1126-14 (F2): an INVASION figure's request. Only then (and with s47.invasion.Anim2) does a missing clip fall back to its
 // nearest kin (FS47ClipBank::Nearest) and does RunStride count; every other owner (Freeform's bodies, the small one, the
 // townsfolk) is played exactly as before.
 bool bInvasion=false;
};

// A body's clips, shared by every creature wearing that mesh, read out frame by frame as they are first needed so that
// no one frame pays for a whole clip. Works cooked and in the editor; one line in the log if a clip is missing.
class FS47ClipBank
{
public:
 static constexpr double Rate=24;
 // Null if this mesh has no walk and nothing to stand in under the prefix: the body then keeps its procedural motions.
 // ANIM-TRY (Free100 on trial): for the clip names in Prefer only, a clip under PreferPrefix on the same skeleton is worn instead
 // of the one under Prefix; without it, the one under Prefix as before. Today's clips stay until the new one is approved.
 static TSharedPtr<FS47ClipBank> For(const USkeletalMesh* Mesh,const FS47TripoCreature& Creature,const TCHAR* Prefix,const TCHAR* PreferPrefix=nullptr,const TArray<FString>* Prefer=nullptr);
 // A clip's name as imported, the part after the prefix (A_<Body>_idle ...): "idle", "walk", "look_around". Null for Num.
 static const TCHAR* FileOf(ES47Clip Clip);
 bool Has(ES47Clip Clip) const;
 double Seconds(ES47Clip Clip) const;
 // What this bank stands in when nothing else is asked.
 ES47Clip Standing() const { return Has(ES47Clip::Idle)?ES47Clip::Idle:ES47Clip::Listen; }
 // PLAY-1126-14 (s47.invasion.Anim2): Clip if this bank has it, else the nearest it has (a run or a sneak: its walk; a listen, a
 // watch, a freeze: what it stands in; frustrated: angry), else Num (an act it has nothing like: none). Logs once
 // per bank and clip when it stands in for another.
 ES47Clip Nearest(ES47Clip Clip) const;
 // The same choice without a bank (for the self-test): HasClip says which clips there are, StandIn what it stands in.
 static ES47Clip NearestOf(ES47Clip Clip,TFunctionRef<bool(ES47Clip)> HasClip,ES47Clip StandIn);
 // What FS47ClipMotion asks the bank for: Want as given, unless an INVASION figure with s47.invasion.Anim2 on (bNearest), then NearestOf.
 static ES47Clip AskFor(ES47Clip Want,bool bNearest,TFunctionRef<bool(ES47Clip)> HasClip,ES47Clip StandIn);
 // Local transforms of all bones.
 void Sample(ES47Clip Clip,double Time,TArray<FTransform>& Out);
 // The clip's own travel over its length in component space: the root's speed that fits it is this over Seconds.
 FVector Travel(ES47Clip Clip);
 // Where its hips begin, off their place in the rest pose, along the ground.
 FVector StartOffset(ES47Clip Clip);
 // A clip that walks: read for its feet and how far one round of it goes.
 bool IsGait(ES47Clip Clip) const { return Clip==ES47Clip::Walk||Clip==ES47Clip::Sneak||Clip==ES47Clip::Run; }
 double GaitCycleCm(ES47Clip Clip) const;
 // The speed its steps were made for, in metres a second.
 double GaitSpeedMps(ES47Clip Clip) const;
 // Is this foot (0 left, 1 right) on the ground at this point (0..1) of the gait?
 bool GaitStance(ES47Clip Clip,int32 Foot,double U) const;
 // ROSWELL-SNEAK-20261106-09: how high its hips go on average over a gait, in component cm (FS47ClipFear flattens towards it).
 double PelvisMeanZ(ES47Clip Clip) const;
 // ROSWELL-SNEAK-20261106-09 (s47.alien.ClipLoopFix): a bank whose loops are mended (the small one's): each looping clip (its gaits,
 // what it stands in) ends as it begins, what is left over at the seam spread over the whole clip. Read on every sample.
 bool bMendLoops=false;
 static bool LoopFixOn();
private:
 FString BankPrefix;
 mutable TBitArray<> SaidNearest;
 struct FRow { FQuat4f Q; FVector3f T; };
 struct FClip
 {
  TStrongObjectPtr<UAnimSequence> Seq;
  double Length=0,Cycle=0,PelvisMeanZ=0;
  int32 Frames=0;
  TArray<FRow> Rows;
  TBitArray<> Filled;
  TArray<bool> Stance[2];
  // ROSWELL-SNEAK-20261106-09: per bone, what takes the last frame onto the first (rotation, and translation; the hips' along the
  // ground is the clip's travel and is left as it is), measured once when a mended bank is made (For).
  TArray<FRow> Seam;
  // and how much quicker each bone turns as the clip begins than as it ends (radians a frame, as a rotation vector): eased out over
  // the first and the last half second, so that across the seam it turns at one speed (no hitch).
  TArray<FVector3f> SeamSpin;
  bool bSeamRead=false;
  double SeamDz=0; // the hips' share of it, component cm up
 };
 FClip Clips[int32(ES47Clip::Num)];
 TArray<int32> SkeletonIndex,Parents;
 TArray<FTransform> Rest;
 TArray<FName> Names;
 int32 PelvisBone=INDEX_NONE;
 FVector RestPelvis=FVector::ZeroVector;
 const FRow* RowsAt(FClip& Clip,int32 Frame);
 FVector BoneAt(FClip& Clip,int32 Frame,int32 Bone);
 void ReadGait(ES47Clip Which);
 void ReadSeam(FClip& Clip);
 bool Loops(ES47Clip Clip) const { return IsGait(Clip)||Clip==Standing(); }
};

// Plays a bank on a poseable body, in place: the clip's travel is taken out of the pose and stands for the root's.
// Standing is one clip, moving another, an act plays over either. A change of clip is faded.
class FS47ClipMotion
{
public:
 void Apply(FS47TripoCreature& Creature,FS47ClipBank& Bank,const FS47ClipPose& In,FS47PaleContacts& Out);
 // Fade the next frame from what the mesh shows now, whoever put it there.
 void FadeFromShown(const UPoseableMeshComponent* Mesh);
 ES47Clip Playing() const { return Now; }
 double PlayTime() const { return ClipTime; }
 // The current act has come to its end, and holds its last frame until the owner moves on. Loops never end.
 bool ActDone() const { return bActDone; }
 // Component space cm/s the owner should move the root at to make this act's travel true; zero if it stays on the spot.
 FVector ActRootVelocity(FS47ClipBank& Bank) const;
 // These go somewhere, and only make sense if the root goes with them. Any other act stays on the spot.
 static bool CarriesRoot(ES47Clip Clip) { return Clip==ES47Clip::Climb||Clip==ES47Clip::JumpDown||Clip==ES47Clip::Fall; }
private:
 struct FPlant
 {
  FVector Anchor=FVector::ZeroVector,Slip=FVector::ZeroVector,StepFrom=FVector::ZeroVector;
  FQuat AnchorQ=FQuat::Identity,StepFromQ=FQuat::Identity;
  double Ramp=0,StepTime=-1;
  bool bPlanted=false,bHasTurn=false;
 } Plants[2];
 ES47Clip Now=ES47Clip::Num;
 bool bInit=false,bActDone=false;
 double ClipTime=0,GaitU=0,FadeLeft=0,LastClock=0,LookYaw=0,LookPitch=0,LookWeight=1,LookTilt=0,StillFor=1;
 // ROSWELL-SNEAK-20261106-09: how afraid it is shown now (eased towards FS47ClipFear::Weight).
 double FearShown=0;
 FVector LastRoot=FVector::ZeroVector;
 TArray<FTransform> FadeFrom,Local;
 // RIG-NORDIC-COSMIC-20261122: the frame's working pose, the angry act's upper body and what the feet's lines look past, kept between
 // frames so that a body standing in its clips allocates nothing frame by frame.
 TArray<FTransform> PoseWork,UpperWork;
 TArray<USceneComponent*> NearWork;
};
