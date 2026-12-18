#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "UObject/StrongObjectPtr.h"

class UAnimSequence;
class USceneComponent;
class UStaticMeshComponent;
class UPoseableMeshComponent;
class FS47MidnightGore;
struct FS47TripoCreature;

// DEATHANIM-20261208 (Night Shift; Tom 8 Dec: «ja» to the death and hit-reaction clips from Free100 on the customer figures, and shot
// bodies stay lying and can be carried out). s47.caliche.DeathAnims 1 (default): a customer or copy shot at the till falls by a death
// clip chosen from where the shot came from and stays lying on the floor where the gore body is counted; a wounding shot on the tall
// clerk plays a hit reaction over whatever it is doing. 0, or a build without the clips (Content/Licensed is outside Git): D319
// exactly (the figure vanishes, the flat static body lies on the tile, the tall clerk takes the shot without a flinch).
//
// The clips are Epic's template deaths and hit reactions (Free100Animations, Anims/Death and Anims/Rifle/HitReact), retargeted onto
// the eight Tripo townsfolk by Tools/animtry/import_deaths.sh as /Game/Licensed/Free100/Retargeted/<role>/A_F100_<role>_<clip>.
// Two things about them shape the code (measured, Tools/animtry/retarget-report-deaths.json, 8 Dec):
//  * the deaths are the first second of a fall that the template hands to a ragdoll: the body staggers 1.3-2.1 m from the hit and
//    still has its hips ~85 cm up at the end. So the clip plays for its impact (ImpactSeconds, its travel shortened by TravelScale so
//    it stays in the shop) and then the body topples about its feet onto the floor (ToppleSeconds, falling faster as it goes) while
//    its limbs settle into a lying pose made from its own rest pose (arms down along the floor, head turned, one knee up); then it
//    holds that pose. It always ends on its back, or on its face for a shot from behind; every bone centre is kept FloorMargin over
//    the floor while it falls and the body is set down onto the floor at the end, so it lies ON the floor, never in it.
//  * both sets start from the template's rifle hold (hands 40-50 cm ahead of the hips). They are therefore played as a change from
//    their own first frame on top of the pose the figure stands in (an additive in bone space), never as the pose itself.
namespace S47MidnightDeathAnim
{
	bool On();
	enum class EDeath : uint8 { Back, Front1, Front2, Front3, Left, Right, Num };
	enum class EHit : uint8 { Light, Medium, Heavy, Back, Num };
	// Our clip names (A_F100_<role>_<name>), as Tools/animtry/selection-deaths.json makes them.
	const TCHAR* ClipName(EDeath Clip);
	const TCHAR* ClipName(EHit Clip);
	// Where the shooter stands seen from the body: degrees, 0 straight ahead, +90 on its right, 180 behind (UE, left-handed: a body
	// facing +X has its right at +Y). Facing and Right horizontal; only the horizontal part of the positions counts.
	double ShooterAngle(const FVector& BodyAt,const FVector& Facing,const FVector& Right,const FVector& Shooter);
	// The death for a shot from ShooterDeg, by Epic's names (where the hit came from): within 45 degrees of the front one of the three
	// front deaths (the plain fall back mostly; off to one side, the one that spins away from that side), within 45 of the back the
	// back death, else the side's. Seed picks among the front ones; the same seed and angle always give the same clip.
	EDeath PickDeath(double ShooterDeg,uint32 Seed);
	// A hit from behind: the back reaction; else Weight 0..1: light, medium, heavy.
	EHit PickHit(double ShooterDeg,double Weight);
	// The same fall mirrored: left and right, the two spinning front ones, back and the plain fall back.
	EDeath Opposite(EDeath Clip);
	// Package and object path of a body's clip (SK_Tripo_<role>); empty for another body.
	bool ClipPath(const FString& SkinName,const TCHAR* Clip,FString& Package,FString& Object);
	// How each death clip travels (degrees against its facing, + to its right), measured on the source mannequin (verification-deaths.json).
	// The game reads the retargeted clip's own travel; this table is for the self-test.
	double MeasuredFallDeg(EDeath Clip);
	// The timing of a fall (seconds): impact from the clip, then the topple.
	constexpr double ImpactSeconds=.5, ToppleSeconds=.62, ToppleClipRate=.55, TravelScale=.5, HitFadeSeconds=.15;
	// A bone centre's least height over the floor (cm), for the flesh round it.
	double FloorMargin(FName Bone);

	// ---------- pure pose maths on plain arrays (bone space in, component space out, parents before children) ----------
	struct FBones
	{
		int32 Root=INDEX_NONE,Pelvis=INDEX_NONE,Neck=INDEX_NONE,Head=INDEX_NONE;
		int32 Upperarm[2]={INDEX_NONE,INDEX_NONE},Lowerarm[2]={INDEX_NONE,INDEX_NONE},Hand[2]={INDEX_NONE,INDEX_NONE};
		int32 Thigh[2]={INDEX_NONE,INDEX_NONE},Calf[2]={INDEX_NONE,INDEX_NONE},Foot[2]={INDEX_NONE,INDEX_NONE};
		bool bOk=false;
	};
	FBones FindBones(const TArray<FName>& Names);
	void ToComponent(const TArray<FTransform>& Local,const TArray<int32>& Parents,TArray<FTransform>& Out);
	void ToLocal(const TArray<FTransform>& Comp,const TArray<int32>& Parents,TArray<FTransform>& Out);
	// Is Bone at or below Above?
	bool Below(const TArray<int32>& Parents,int32 Bone,int32 Above);
	// The facing of a standing body read from its rest pose: heel to toe of both feet, snapped to the nearest axis (the feet splay).
	FVector RestFacing(const TArray<FTransform>& RestComp,const FBones& B,const TArray<int32>& Parents,const TArray<FName>& Names);
	// The lying pose, standing (bone space): the rest pose with the arms down at 35-60 degrees from the body, the head turned (much more
	// face down), one knee raised when lying on the back, and the whole body turned about the hips so that it faces Face. Toppled about
	// its feet onto its back (falling the other way from Face) it lies on its back; face down when Face is the way it falls.
	void LiePose(const TArray<FTransform>& RestLocal,const TArray<int32>& Parents,const FBones& B,const FVector& Facing,const FVector& Face,bool bFaceDown,uint32 Seed,TArray<FTransform>& Out);
	// Tips every bone at or below the pelvis about Pivot by Degrees toward Dir (horizontal): 90 is lying.
	void Topple(TArray<FTransform>& Comp,const TArray<int32>& Parents,const FBones& B,const FVector& Pivot,const FVector& Dir,double Degrees);
	// The least of (height - FloorMargin) over every bone but the root: under 0, a bone is in the floor; over 0, the body hangs over it.
	double FloorGap(const TArray<FTransform>& Comp,const TArray<FName>& Names,const FBones& B);
	// Bone-space additive: Base turned as the clip has turned since its first frame (rotation and translation, every bone but the root).
	void AddClip(const TArray<FTransform>& Base,const TArray<FTransform>& ClipFirst,const TArray<FTransform>& ClipNow,int32 RootBone,double Weight,TArray<FTransform>& Out);
	void SelfTest(TFunctionRef<void(bool,const FString&)> Check);
}

class FS47MidnightDeathAnim
{
public:
	FS47MidnightDeathAnim();
	~FS47MidnightDeathAnim();
	FS47MidnightDeathAnim(const FS47MidnightDeathAnim&)=delete;
	FS47MidnightDeathAnim& operator=(const FS47MidnightDeathAnim&)=delete;

	// Free room the fall needs (cm, from 30 cm over the feet along the fall): the body's length, the feet's slide and the clip's travel.
	static constexpr double FreeNeedCm=250., SlideCm=45.;
	// A customer shot at the till (Depart, ShotLocal/ShotCopy). Takes the figure's body (Rig and Root are left empty) and plays its
	// death; false, nothing taken, with the switch off or no clip for this body (the caller removes the figure as before).
	// The way it falls must be free: the chosen clip's way, else the plain fall back, else the other side's; all blocked, no travel
	// and the freest of four ways. The feet slide SlideCm on along the fall, so the next customer's till spot is left clear.
	bool Die(TUniquePtr<FS47TripoCreature>& Rig,TWeakObjectPtr<USceneComponent>& Root,bool bCopy,const FVector& ShooterUE,uint32 Seed);
	// The gore body S2 laid for the same shot (S2 is told it is falling: it cannot be rolled up yet): hidden while this one lies there,
	// moved under its hips when it lands with a pool under them; when S2 takes it away (rolled up and carried out) this body goes with
	// it. Null: no gore body (gore off or tame), and this body goes once it has landed and the clerk has looked away.
	void Follow(FS47MidnightGore* Gore,UStaticMeshComponent* GoreBody);
	// A body's ten clips loaded in the background (at Arrive), so the shot frame loads nothing from disk.
	void Preload(const FS47TripoCreature* Rig);
	// A wounding shot on a figure that lives on (the tall clerk): a hit reaction over whatever it plays. False with the switch off or no clip.
	bool Hit(FS47TripoCreature* Rig,const FVector& ShooterUE,double Weight);
	void Step(double Dt);
	// Only the falls (the shift paused mid-fall: they finish).
	void StepFalls(double Dt);
	void End();
	int32 Lying() const;
	bool Falling() const;
	bool Hitting() const { return Hits.Num()>0; }
#if !UE_BUILD_SHIPPING
	// The death route. Body: index among those here (-1 the newest). It has landed and lies ON the floor as the world has it: every
	// bone of the mesh over the floor traced under it, touching by its margin, hips and head low, the gore body hidden within 5 cm of the
	// hips in plan. Detail says how.
	bool LyingForTest(int32 Body,FString& Detail) const;
	S47MidnightDeathAnim::EDeath PickedForTest(int32 Body) const;
	int32 BodiesForTest() const { return Bodies.Num(); }
	// The hips of a body here in the world (zero if none).
	FVector HipsForTest(int32 Body) const;
	// The hit reaction turned the chest of a body by more than 3 degrees at some frame, and it is over.
	bool HitSeenForTest(FString& Detail) const;
#endif

private:
	struct FClip
	{
		TStrongObjectPtr<UAnimSequence> Seq;
		TArray<int32> SkeletonIndex;
		double Length=0;
		TArray<FTransform> First;
		void Sample(const TArray<FTransform>& Rest,double Time,TArray<FTransform>& Out) const;
	};
	struct FBody
	{
		TUniquePtr<FS47TripoCreature> Rig;
		TWeakObjectPtr<USceneComponent> Root;
		TWeakObjectPtr<UStaticMeshComponent> GoreBody;
		FS47MidnightGore* Gore=nullptr;
		bool bHasGoreBody=false, bCopy=false, bLanded=false, bTinted=false, bPivot=false;
		S47MidnightDeathAnim::EDeath Clip=S47MidnightDeathAnim::EDeath::Num, Picked=S47MidnightDeathAnim::EDeath::Num;
		double ShooterDeg=0, Time=0, Lift=0, FloorDelta=0, SinceSeen=0, TravelK=S47MidnightDeathAnim::TravelScale, Slide=SlideCm;
		FClip Anim;
		S47MidnightDeathAnim::FBones Bones;
		TArray<FTransform> Base, Lie, LieComp, FirstComp, Now, NowComp, Work, Comp, Mixed;
		FVector Pivot=FVector::ZeroVector, Fall=FVector::ZeroVector, ClipTravel=FVector::ZeroVector, StartPelvis=FVector::ZeroVector;
		FVector ScaleFrom=FVector::OneVector, ScaleTo=FVector::OneVector;
		void Remove();
	};
	struct FHit
	{
		TWeakObjectPtr<UPoseableMeshComponent> Mesh;
		TArray<FTransform> Rest;
		TArray<int32> Parents;
		int32 RootBone=INDEX_NONE, Chest=INDEX_NONE;
		FClip Anim;
		S47MidnightDeathAnim::EHit Clip=S47MidnightDeathAnim::EHit::Num;
		double Time=0, MostDeg=0;
		TArray<FTransform> Base, Written, Work, Now, BaseComp, WorkComp;
	};
	// The clips loaded in the background, by object path (a null entry: asked for, not here yet). Shared with the load callbacks
	// weakly, so a callback after End finds nothing to fill.
	struct FCache { TMap<FString,TStrongObjectPtr<UAnimSequence>> Clips; };
	TSharedPtr<FCache> Cache;
	TArray<TUniquePtr<FBody>> Bodies;
	TArray<FHit> Hits;
	double LastHitMostDeg=-1;
	S47MidnightDeathAnim::EHit LastHit=S47MidnightDeathAnim::EHit::Num;
	bool LoadClip(const UPoseableMeshComponent* Mesh,const TCHAR* Name,FClip& Out) const;
	void StepBody(FBody& B,double Dt);
	void Land(FBody& B);
	static void Write(UPoseableMeshComponent* Mesh,const TArray<FTransform>& Local);
	static double FloorUnder(const UPoseableMeshComponent* Mesh,const FVector& At,double& OutZ);
};
