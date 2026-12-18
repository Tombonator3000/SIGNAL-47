#pragma once
#include "CoreMinimal.h"
#include "S47PaleMotion.h"
#include "S47CrabMotion.h"
#include "S47CreatureClips.h"

class AS47Web;
class USceneComponent;
class UPoseableMeshComponent;
class US47Main;

namespace S47CreaturePreview { void Start(US47Main* M); }
// PLAY-1126-09: s47.npc.NoDecals (default 1): Tripo bodies, NPCs and aliens receive no ground decals. 0 = as before.
namespace S47NpcDecals { bool Off(); }

// Tom's Tripo bodies of 7 November and what they replace. Licensed lies outside Git: FS47TripoCreature::Build wears the old
// one in a build without the new, with one line in the log. Where each body's eyes are: S47EyeGlint, measured per body with
// Tools/triponpcs/measure_eyes.py. Story's pale is none of these.
namespace S47KindBody
{
 inline constexpr const TCHAR* Old=TEXT("/Game/Licensed/TripoNPC/Animated/SK_Tripo_Pale.SK_Tripo_Pale");
 inline constexpr const TCHAR* Pale=TEXT("/Game/Licensed/TripoNPC/Animated/SK_Tripo_PaleOne.SK_Tripo_PaleOne");
 inline constexpr const TCHAR* Crab=Pale; // until it has crab clips of its own
 inline constexpr const TCHAR* PaleOneClips=TEXT("/Game/Licensed/TripoNPC/Animated/A_PaleOne_");
 inline constexpr const TCHAR* Tall=TEXT("/Game/Licensed/TripoNPC/Animated/SK_Tripo_TallOne.SK_Tripo_TallOne");
 inline constexpr const TCHAR* TallOneClips=TEXT("/Game/Licensed/TripoNPC/Animated/A_TallOne_");
 inline constexpr const TCHAR* OldRoswell=TEXT("/Game/Licensed/TripoNPC/Roswell/SK_Tripo_Roswell.SK_Tripo_Roswell");
 inline constexpr const TCHAR* Roswell=TEXT("/Game/Licensed/TripoNPC/Roswell/SK_Tripo_Roswell2.SK_Tripo_Roswell2");
 inline constexpr const TCHAR* RoswellClips=TEXT("/Game/Licensed/TripoNPC/Roswell/A_Roswell2_");
 // INVASION-R2: Tom's rigged Nordic and Cosmic one (tripo-new-2026-11-09/raw, Tripo's own clips; Tools/triponpcs/run_pale_one.py
 // prepare|import nordic|cosmic). In a build without them the baked figures move in code (S47AlienAI::FigurePose). RIG-NORDIC-COSMIC-
 // 20261122: with them, Freeform's figures wear them too (S47FigureRig: the props glimpse_nordic and glimpse_cosmic).
 inline constexpr const TCHAR* Nordic=TEXT("/Game/Licensed/TripoNew/Animated/SK_Tripo_Nordic.SK_Tripo_Nordic");
 inline constexpr const TCHAR* NordicClips=TEXT("/Game/Licensed/TripoNew/Animated/A_Nordic_");
 inline constexpr const TCHAR* Cosmic=TEXT("/Game/Licensed/TripoNew/Animated/SK_Tripo_Cosmic.SK_Tripo_Cosmic");
 inline constexpr const TCHAR* CosmicClips=TEXT("/Game/Licensed/TripoNew/Animated/A_Cosmic_");
}

namespace S47Roswell
{
 constexpr double HeightM=1.20, HeadM=1.08, ProbeM=1.12, DuckM=.42;
 // Speed over time while sneaking: a few steps, then near still. Averages about .7.
 inline double StalkPulse(double Age)
 {
  const double U=FMath::Frac(Age/1.9);
  return U<.62?1.5*FMath::Sqrt(FMath::Sin(UE_DOUBLE_PI*U/.62)):.04;
 }
}

// Visual adapter for the user's skinned Tripo creatures. The existing
// threat controllers keep pathfinding, senses, collision and encounter state.
struct FS47TripoCreature
{
 TWeakObjectPtr<UPoseableMeshComponent> Mesh;
 // The dot in each eye (S47EyeGlint), children of the head bone: they turn with it and hide with the body.
 TArray<TWeakObjectPtr<class UStaticMeshComponent>> Glints;
 TArray<FTransform> Rest;
 TArray<int32> Parents;
 TArray<FName> Names;
 TSharedPtr<FS47PaleMotion> PaleMotion;
 FS47PaleContacts Contacts;
 void ApplyPale(const FS47PalePose& Pose);
 TSharedPtr<FS47CrabMotion> CrabMotion;
 FS47CrabContacts CrabContacts;
 void ApplyCrab(const FS47CrabPose& Pose);
 // A body with its own clips (FS47ClipBank): standing, walking and acts come from them, running and seizing stay procedural.
 TSharedPtr<FS47ClipBank> Clips;
 TSharedPtr<FS47ClipMotion> ClipMotion;
 bool bOnProcedural=false;
 // PLAY-1126-14 (s47.invasion.Anim2): its run is one retargeted for it (the Pale One's), worn only in a fast chase; the root's speed
 // eased (cm/s) as ApplyPale measures it, and whether its run is worn now (from .45 of the clip's speed, off under .38).
 bool bRunAdded=false,bRunWorn=false;
 double RunSpeedCmps=0,RunLastClock=-1;
 FVector RunLastAt=FVector::ZeroVector;
 double ProcFadeLeft=0,ProcFadeClock=0;
 TArray<FTransform> ProcFadeFrom;
 void PlayClips(const FS47ClipPose& Pose);
 // A procedural motion takes over from a clip: from the pose it was in. Call the step after it has written its pose.
 void BeginProcFade(double Clock);
 void StepProcFade(double Clock);
 // PLAY-1126-14 (s47.invasion.Anim2, S47AlienAI::CrumpleAt): from Base (the bone-space pose it stood in when struck), the knees bend
 // by Knees (0 .. 1: to a kneel) and the torso folds over them by Fold (0 .. 1), lowered so that its feet keep to their ground and
 // every other bone stays MarginCm over it (bones are centres: a body has flesh round them). CanCrumple: it has the bones for it
 // (asked once, when it is struck). One RefreshBoneTransforms. False (nothing written) without them or with a Base of another size.
 struct FCrumpleBones { int32 Pelvis=INDEX_NONE,Spine1=INDEX_NONE,Spine3=INDEX_NONE,Neck=INDEX_NONE,Thigh[2]={INDEX_NONE,INDEX_NONE},Calf[2]={INDEX_NONE,INDEX_NONE},Foot[2]={INDEX_NONE,INDEX_NONE}; bool bRead=false,bOk=false; };
 FCrumpleBones CrumpleBones;
 static constexpr double CrumpleMarginCm=8.;
 bool CanCrumple();
 bool Crumple(const TArray<FTransform>& Base, double Knees, double Fold);
 // The pose itself, on plain arrays (the self-test drives it on a made-up chain): Local in, bone space out; Parents before children.
 static bool CrumplePose(const TArray<int32>& BoneParents, const FCrumpleBones& B, TArray<FTransform>& Local, double Knees, double Fold, double MarginCm);
 static FCrumpleBones FindCrumpleBones(const TArray<FName>& BoneNames);
 // PLAY-1126-14: whether a run is worn at Speed for a run clip made for ClipSpeed (same units): on from .45 of it, off under .38.
 static bool RunGate(bool bWas, double Speed, double ClipSpeed);
 bool Build(AS47Web* W, USceneComponent* Parent, const FString& Name,
  const TCHAR* AssetPath = TEXT("/Game/Licensed/TripoNPC/Animated/SK_Tripo_Pale.SK_Tripo_Pale"));
 void Apply(bool bShow, double HeadTurn, double Gait, double Phase, double Clock, bool bGrab, bool bListen);
 // A small, curious Roswell body. Feet stay planted as it ducks below a sill.
 void Peek(bool bShow, double Exposure, double HeadTurn, double Clock);
 bool Rendered() const;
 bool Ready() const { return Mesh.IsValid(); }
};
