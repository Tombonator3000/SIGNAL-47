#include "S47MidnightDeathAnim.h"
#include "S47MidnightGore.h"
#include "S47TripoCreature.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightDeathAnim, Log, All);

namespace S47MidnightDeathAnimLocal
{
	TAutoConsoleVariable<int32> CVarDeathAnims(TEXT("s47.caliche.DeathAnims"),1,
		TEXT("Night Shift, Tom 8 Dec (DEATHANIM): 1 a customer or copy shot at the till falls by a Free100 death clip chosen from where the shot came from, topples onto the floor and stays lying there (the gore body it stands for is hidden, moved under its hips and pooled; carried out, it goes with it); a wounding shot on the tall clerk plays a hit reaction. 0, or a build without the retargeted clips: d319 exactly (the figure vanishes, the flat body lies on the tile, no flinch). Read each time."));
	const TCHAR* const DeathNames[]={TEXT("death_back"),TEXT("death_front1"),TEXT("death_front2"),TEXT("death_front3"),TEXT("death_left"),TEXT("death_right")};
	const TCHAR* const HitNames[]={TEXT("hit_light"),TEXT("hit_medium"),TEXT("hit_heavy"),TEXT("hit_back")};
	// Tools/animtry/verification-deaths.json, the source mannequin's pelvis over each clip (facing +Y, its right -X), 8 Dec.
	const double FallDeg[]={3.3,171.6,88.9,-84.5,102.3,-94.8};
	double Unit(uint32 Seed,uint32 Salt) { uint32 H=(Seed+Salt*0x9E3779B9u)*2654435761u; H^=H>>15; H*=2246822519u; H^=H>>13; return double(H&0xFFFFu)/65536.; }
	double Ease(double V) { V=FMath::Clamp(V,0.,1.); return V*V*(3.-2.*V); }
	bool SamePose(const TArray<FTransform>& A,const TArray<FTransform>& B)
	{
		if(A.Num()!=B.Num()) return false;
		for(int32 I=0;I<A.Num();++I) if(!A[I].Equals(B[I],1e-3)) return false;
		return true;
	}
	double TurnDeg(const FQuat& A,const FQuat& B) { return FMath::RadiansToDegrees(A.AngularDistance(B)); }
}
namespace SDA=S47MidnightDeathAnimLocal;
using namespace S47MidnightDeathAnim;

// ---------- choice ----------

bool S47MidnightDeathAnim::On() { return SDA::CVarDeathAnims.GetValueOnGameThread()!=0; }
const TCHAR* S47MidnightDeathAnim::ClipName(EDeath Clip) { return Clip<EDeath::Num ? SDA::DeathNames[int32(Clip)] : TEXT(""); }
const TCHAR* S47MidnightDeathAnim::ClipName(EHit Clip) { return Clip<EHit::Num ? SDA::HitNames[int32(Clip)] : TEXT(""); }
double S47MidnightDeathAnim::MeasuredFallDeg(EDeath Clip) { return Clip<EDeath::Num ? SDA::FallDeg[int32(Clip)] : 0.; }

double S47MidnightDeathAnim::ShooterAngle(const FVector& BodyAt,const FVector& Facing,const FVector& Right,const FVector& Shooter)
{
	FVector D=Shooter-BodyAt; D.Z=0;
	if(D.SizeSquared()<1e-6) return 0.;
	return FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(D,Right),FVector::DotProduct(D,Facing)));
}

EDeath S47MidnightDeathAnim::PickDeath(double ShooterDeg,uint32 Seed)
{
	const double Deg=FRotator::NormalizeAxis(ShooterDeg);
	if(FMath::Abs(Deg)>=135.) return EDeath::Back;
	if(FMath::Abs(Deg)>45.) return Deg>0 ? EDeath::Right : EDeath::Left;
	// the plain fall back most of the time; else the one that spins away from the shooter's side (Front3 goes to its left)
	if(SDA::Unit(Seed,1)<(FMath::Abs(Deg)<15. ? .6 : .45)) return EDeath::Front1;
	return Deg>=0 ? EDeath::Front3 : EDeath::Front2;
}

EHit S47MidnightDeathAnim::PickHit(double ShooterDeg,double Weight)
{
	if(FMath::Abs(FRotator::NormalizeAxis(ShooterDeg))>=135.) return EHit::Back;
	return Weight<.34 ? EHit::Light : Weight<.67 ? EHit::Medium : EHit::Heavy;
}

double S47MidnightDeathAnim::FloorMargin(FName Bone)
{
	const FString N=Bone.ToString();
	struct FRow { const TCHAR* Part; double Cm; };
	static const FRow Rows[]={{TEXT("pelvis"),11.},{TEXT("spine"),11.},{TEXT("neck"),8.},{TEXT("head"),9.},{TEXT("clavicle"),7.},{TEXT("upperarm"),5.},
		{TEXT("lowerarm"),4.},{TEXT("hand"),3.},{TEXT("thigh"),8.},{TEXT("calf"),5.},{TEXT("foot"),4.},{TEXT("ball"),2.}};
	for(const FRow& R:Rows) if(N.Contains(R.Part)) return R.Cm;
	return 4.;
}

// ---------- pose maths ----------

FBones S47MidnightDeathAnim::FindBones(const TArray<FName>& Names)
{
	FBones B;
	auto Find=[&Names](const TCHAR* N){ return Names.IndexOfByKey(FName(N)); };
	B.Root=Find(TEXT("root")); B.Pelvis=Find(TEXT("pelvis")); B.Neck=Find(TEXT("neck_01")); B.Head=Find(TEXT("head"));
	const TCHAR* Side[2]={TEXT("_l"),TEXT("_r")};
	for(int32 S=0;S<2;++S)
	{
		B.Upperarm[S]=Find(*(FString(TEXT("upperarm"))+Side[S])); B.Lowerarm[S]=Find(*(FString(TEXT("lowerarm"))+Side[S])); B.Hand[S]=Find(*(FString(TEXT("hand"))+Side[S]));
		B.Thigh[S]=Find(*(FString(TEXT("thigh"))+Side[S])); B.Calf[S]=Find(*(FString(TEXT("calf"))+Side[S])); B.Foot[S]=Find(*(FString(TEXT("foot"))+Side[S]));
	}
	B.bOk=B.Pelvis>=0 && B.Head>=0;
	for(int32 S=0;S<2;++S) B.bOk&=B.Upperarm[S]>=0 && B.Hand[S]>=0 && B.Thigh[S]>=0 && B.Calf[S]>=0 && B.Foot[S]>=0;
	return B;
}

void S47MidnightDeathAnim::ToComponent(const TArray<FTransform>& Local,const TArray<int32>& Parents,TArray<FTransform>& Out)
{
	Out.SetNum(Local.Num(),EAllowShrinking::No);
	for(int32 I=0;I<Local.Num();++I) Out[I]=Parents[I]<0 ? Local[I] : Local[I]*Out[Parents[I]];
}

void S47MidnightDeathAnim::ToLocal(const TArray<FTransform>& Comp,const TArray<int32>& Parents,TArray<FTransform>& Out)
{
	Out.SetNum(Comp.Num(),EAllowShrinking::No);
	for(int32 I=0;I<Comp.Num();++I) Out[I]=Parents[I]<0 ? Comp[I] : Comp[I].GetRelativeTransform(Comp[Parents[I]]);
}

bool S47MidnightDeathAnim::Below(const TArray<int32>& Parents,int32 Bone,int32 Above)
{
	if(Above<0) return false;
	for(int32 K=Bone;K>=0;K=Parents[K]) if(K==Above) return true;
	return false;
}

namespace S47MidnightDeathAnimLocal
{
	void RotateSub(TArray<FTransform>& P,const TArray<int32>& Parents,int32 Above,const FQuat& Q,const FVector& Pivot)
	{
		if(Above<0) return;
		for(int32 I=0;I<P.Num();++I) if(S47MidnightDeathAnim::Below(Parents,I,Above))
		{
			P[I].SetLocation(Pivot+Q.RotateVector(P[I].GetLocation()-Pivot));
			P[I].SetRotation((Q*P[I].GetRotation()).GetNormalized());
		}
	}
	// The turn about Axis (by Deg or -Deg) after which Score is lowest; Score reads the bone at Probe once turned.
	FQuat BestTurn(const FVector& Axis,double Deg,const FVector& Pivot,const FVector& Probe,TFunctionRef<double(const FVector&)> Score)
	{
		const FQuat A(Axis,FMath::DegreesToRadians(Deg)), B(Axis,FMath::DegreesToRadians(-Deg));
		return Score(Pivot+A.RotateVector(Probe-Pivot))<=Score(Pivot+B.RotateVector(Probe-Pivot)) ? A : B;
	}
}

FVector S47MidnightDeathAnim::RestFacing(const TArray<FTransform>& RestComp,const FBones& B,const TArray<int32>& Parents,const TArray<FName>& Names)
{
	(void)Parents;
	FVector Sum=FVector::ZeroVector;
	for(int32 S=0;S<2;++S)
	{
		const int32 Ball=Names.IndexOfByKey(FName(S==0 ? TEXT("ball_l") : TEXT("ball_r")));
		if(Ball>=0 && B.Foot[S]>=0) Sum+=RestComp[Ball].GetLocation()-RestComp[B.Foot[S]].GetLocation();
	}
	Sum.Z=0;
	if(Sum.SizeSquared()<1.) return FVector::YAxisVector; // the prepared Tripo skins face +Y (FS47TripoCreature::Build)
	return FMath::Abs(Sum.X)>FMath::Abs(Sum.Y) ? FVector(FMath::Sign(Sum.X),0,0) : FVector(0,FMath::Sign(Sum.Y),0);
}

void S47MidnightDeathAnim::LiePose(const TArray<FTransform>& RestLocal,const TArray<int32>& Parents,const FBones& B,const FVector& Facing,const FVector& Face,bool bFaceDown,uint32 Seed,TArray<FTransform>& Out)
{
	TArray<FTransform> P;
	ToComponent(RestLocal,Parents,P);
	if(!B.bOk) { Out=RestLocal; return; }
	const FVector F=FVector(Facing.X,Facing.Y,0).GetSafeNormal(), Up=FVector::UpVector, Right(-F.Y,F.X,0);
	// Arms down along the body at 35 to 60 degrees below the shoulder (lying: spread on the floor), turned in the body's own plane.
	for(int32 S=0;S<2;++S)
	{
		const FVector Shoulder=P[B.Upperarm[S]].GetLocation(), Hand=P[B.Hand[S]].GetLocation();
		const FVector Arm=Hand-Shoulder;
		const double Elev=FMath::RadiansToDegrees(FMath::Atan2(Arm.Z,FVector2D(Arm.X,Arm.Y).Size()));
		const double Want=-(35.+25.*SDA::Unit(Seed,10+S));
		const FQuat Q=SDA::BestTurn(F,FMath::Abs(Want-Elev),Shoulder,Hand,[&](const FVector& At)
		{
			const FVector D=At-Shoulder;
			return FMath::Abs(FMath::RadiansToDegrees(FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size()))-Want);
		});
		SDA::RotateSub(P,Parents,B.Upperarm[S],Q,Shoulder);
		// the elbow a little bent, the hand toward the body's front
		if(B.Lowerarm[S]>=0)
		{
			const FVector Elbow=P[B.Lowerarm[S]].GetLocation();
			const FQuat E=SDA::BestTurn(Right,18.,Elbow,P[B.Hand[S]].GetLocation(),[&](const FVector& At){ return -FVector::DotProduct(At-Elbow,F); });
			SDA::RotateSub(P,Parents,B.Lowerarm[S],E,Elbow);
		}
	}
	// On its back, one knee up (the thigh forward, the shin back to the floor)
	if(!bFaceDown)
	{
		const int32 S=int32(SDA::Unit(Seed,20)*2.)&1;
		const FVector Hip=P[B.Thigh[S]].GetLocation();
		const FQuat T=SDA::BestTurn(Right,28.,Hip,P[B.Calf[S]].GetLocation(),[&](const FVector& At){ return -FVector::DotProduct(At-Hip,F); });
		SDA::RotateSub(P,Parents,B.Thigh[S],T,Hip);
		const FVector Knee=P[B.Calf[S]].GetLocation();
		const FQuat C=SDA::BestTurn(Right,56.,Knee,P[B.Foot[S]].GetLocation(),[&](const FVector& At){ return FVector::DotProduct(At-Knee,F); });
		SDA::RotateSub(P,Parents,B.Calf[S],C,Knee);
	}
	// The head turned to one side; face down, far enough that the face is not in the floor
	{
		const double Turn=(bFaceDown ? 70. : 15.+20.*SDA::Unit(Seed,30))*(SDA::Unit(Seed,31)<.5 ? 1. : -1.);
		SDA::RotateSub(P,Parents,B.Head,FQuat(Up,FMath::DegreesToRadians(Turn)),P[B.Head].GetLocation());
	}
	// The whole body turned about its hips to face Face
	{
		const FVector To=FVector(Face.X,Face.Y,0).GetSafeNormal();
		if(!To.IsNearlyZero())
		{
			const double Yaw=FMath::Atan2(FVector::CrossProduct(F,To).Z,FVector::DotProduct(F,To));
			const FVector Hips=P[B.Pelvis].GetLocation();
			SDA::RotateSub(P,Parents,B.Pelvis,FQuat(Up,Yaw),FVector(Hips.X,Hips.Y,0));
		}
	}
	ToLocal(P,Parents,Out);
}

void S47MidnightDeathAnim::Topple(TArray<FTransform>& Comp,const TArray<int32>& Parents,const FBones& B,const FVector& Pivot,const FVector& Dir,double Degrees)
{
	const FVector D=FVector(Dir.X,Dir.Y,0).GetSafeNormal();
	if(D.IsNearlyZero() || B.Pelvis<0) return;
	const FQuat Lie=FQuat::FindBetweenNormals(FVector::UpVector,D);
	const FQuat Q=FQuat::Slerp(FQuat::Identity,Lie,FMath::Clamp(Degrees/90.,0.,1.)).GetNormalized();
	SDA::RotateSub(Comp,Parents,B.Pelvis,Q,Pivot);
}

double S47MidnightDeathAnim::FloorGap(const TArray<FTransform>& Comp,const TArray<FName>& Names,const FBones& B)
{
	double Gap=TNumericLimits<double>::Max();
	for(int32 I=0;I<Comp.Num();++I)
		if(I!=B.Root && Names.IsValidIndex(I)) Gap=FMath::Min(Gap,Comp[I].GetLocation().Z-FloorMargin(Names[I]));
	return Gap==TNumericLimits<double>::Max() ? 0. : Gap;
}

void S47MidnightDeathAnim::AddClip(const TArray<FTransform>& Base,const TArray<FTransform>& ClipFirst,const TArray<FTransform>& ClipNow,int32 RootBone,double Weight,TArray<FTransform>& Out)
{
	Out=Base;
	const int32 N=FMath::Min3(Base.Num(),ClipFirst.Num(),ClipNow.Num());
	const double W=FMath::Clamp(Weight,0.,1.);
	for(int32 I=0;I<N;++I)
	{
		if(I==RootBone) continue;
		FQuat D=ClipNow[I].GetRotation()*ClipFirst[I].GetRotation().Inverse();
		if(W<1.) D=FQuat::Slerp(FQuat::Identity,D,W);
		Out[I].SetRotation((D*Base[I].GetRotation()).GetNormalized());
		Out[I].SetTranslation(Base[I].GetTranslation()+(ClipNow[I].GetTranslation()-ClipFirst[I].GetTranslation())*W);
	}
}

// ---------- the bodies ----------

void FS47MidnightDeathAnim::FClip::Sample(const TArray<FTransform>& Rest,double Time,TArray<FTransform>& Out) const
{
	Out.SetNum(Rest.Num(),EAllowShrinking::No);
	const FAnimExtractContext At(FMath::Clamp(Time,0.,Length),false,FDeltaTimeRecord(),false);
	for(int32 B=0;B<Rest.Num();++B)
	{
		// a track the compression dropped equals the rest pose; it writes nothing, so start from that
		FTransform Atom=Rest[B];
		if(Seq.IsValid() && SkeletonIndex.IsValidIndex(B) && SkeletonIndex[B]!=INDEX_NONE)
			Seq->GetBoneTransform(Atom,FSkeletonPoseBoneIndex(SkeletonIndex[B]),At,false);
		Out[B]=Atom;
	}
}

bool FS47MidnightDeathAnim::LoadClip(const UPoseableMeshComponent* Mesh,const TCHAR* Name,FClip& Out)
{
	const USkeletalMesh* Skin=Mesh ? Cast<USkeletalMesh>(Mesh->GetSkinnedAsset()) : nullptr;
	const USkeleton* Skeleton=Skin ? Skin->GetSkeleton() : nullptr;
	if(!Skeleton) return false;
	const FString Worn=Skin->GetName();
	if(!Worn.StartsWith(TEXT("SK_Tripo_"))) return false;
	const FString Role=Worn.RightChop(9);
	const FString Package=FString::Printf(TEXT("/Game/Licensed/Free100/Retargeted/%s/A_F100_%s_%s"),*Role,*Role,Name);
	if(!FPackageName::DoesPackageExist(Package)) return false;
	UAnimSequence* Seq=LoadObject<UAnimSequence>(nullptr,*(Package+TEXT(".")+FPaths::GetBaseFilename(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
	if(!Seq || Seq->GetSkeleton()!=Skeleton || Seq->GetPlayLength()<=.05f) return false;
	Out.Seq=TStrongObjectPtr<UAnimSequence>(Seq);
	Out.Length=Seq->GetPlayLength();
	const FReferenceSkeleton& Ref=Skeleton->GetReferenceSkeleton();
	const FReferenceSkeleton& MeshRef=Skin->GetRefSkeleton();
	Out.SkeletonIndex.Reset();
	for(int32 I=0;I<MeshRef.GetNum();++I) Out.SkeletonIndex.Add(Ref.FindBoneIndex(MeshRef.GetBoneName(I)));
	Out.Sample(MeshRef.GetRefBonePose(),0.,Out.First);
	return true;
}

void FS47MidnightDeathAnim::Write(UPoseableMeshComponent* Mesh,const TArray<FTransform>& Local)
{
	if(!Mesh || Mesh->BoneSpaceTransforms.Num()!=Local.Num()) return;
	for(int32 I=0;I<Local.Num();++I) Mesh->BoneSpaceTransforms[I]=Local[I];
	Mesh->MarkRefreshTransformDirty();
	Mesh->RefreshBoneTransforms();
}

void FS47MidnightDeathAnim::FBody::Remove()
{
	if(Rig)
	{
		for(auto& G:Rig->Glints) if(G.IsValid()) G->DestroyComponent();
		if(Rig->Mesh.IsValid()) Rig->Mesh->DestroyComponent();
		Rig.Reset();
	}
	if(Root.IsValid()) Root->DestroyComponent();
	Root.Reset();
}

FS47MidnightDeathAnim::~FS47MidnightDeathAnim()
{
	// at teardown the components go with the world; nothing is destroyed here
	Bodies.Reset(); Hits.Reset();
}

bool FS47MidnightDeathAnim::Die(TUniquePtr<FS47TripoCreature>& Rig,TWeakObjectPtr<USceneComponent>& Root,bool bCopy,const FVector& ShooterUE,uint32 Seed)
{
	if(!On() || !Rig || !Rig->Mesh.IsValid() || !Root.IsValid()) return false;
	UPoseableMeshComponent* Mesh=Rig->Mesh.Get();
	const FBones Bones=FindBones(Rig->Names);
	if(!Bones.bOk || Rig->Rest.Num()!=Rig->Names.Num()) return false;
	TArray<FTransform> RestComp;
	ToComponent(Rig->Rest,Rig->Parents,RestComp);
	const FVector FacingC=RestFacing(RestComp,Bones,Rig->Parents,Rig->Names), RightC(-FacingC.Y,FacingC.X,0);
	const FTransform W=Mesh->GetComponentTransform();
	const double Deg=ShooterAngle(W.GetLocation(),W.TransformVectorNoScale(FacingC).GetSafeNormal2D(),W.TransformVectorNoScale(RightC).GetSafeNormal2D(),ShooterUE);
	TUniquePtr<FBody> B=MakeUnique<FBody>();
	B->Clip=PickDeath(Deg,Seed);
	if(!LoadClip(Mesh,ClipName(B->Clip),B->Anim) && !LoadClip(Mesh,ClipName(B->Clip=EDeath::Front1),B->Anim)) return false;
	B->Bones=Bones; B->bCopy=bCopy; B->ShooterDeg=Deg;
	B->Base=Mesh->BoneSpaceTransforms.Num()==Rig->Rest.Num() ? Mesh->BoneSpaceTransforms : Rig->Rest;
	// which way the clip itself goes (component space): the topple goes on that way
	{
		TArray<FTransform> Last, FirstC, LastC;
		B->Anim.Sample(Rig->Rest,B->Anim.Length,Last);
		ToComponent(B->Anim.First,Rig->Parents,FirstC); ToComponent(Last,Rig->Parents,LastC);
		B->ClipTravel=LastC[Bones.Pelvis].GetLocation()-FirstC[Bones.Pelvis].GetLocation(); B->ClipTravel.Z=0;
	}
	B->Fall=B->ClipTravel.Size()>20. ? B->ClipTravel.GetSafeNormal() : -FacingC;
	const bool bFaceDown=FVector::DotProduct(B->Fall,FacingC)>.35;
	LiePose(Rig->Rest,Rig->Parents,Bones,FacingC,bFaceDown ? B->Fall : -B->Fall,bFaceDown,Seed,B->Lie);
	{
		TArray<FTransform> BaseC;
		ToComponent(B->Base,Rig->Parents,BaseC);
		B->StartPelvis=BaseC[Bones.Pelvis].GetLocation();
	}
	B->Rig=MoveTemp(Rig); B->Root=Root; Root.Reset();
	UE_LOG(LogS47MidnightDeathAnim,Display,TEXT("S47 Midnight: death anim %s %s, shot from %.0f deg, clip %.2f s travels %.0f cm, falls %s"),
		*Mesh->GetSkinnedAsset()->GetName(),ClipName(B->Clip),Deg,B->Anim.Length,B->ClipTravel.Size(),bFaceDown ? TEXT("face down") : TEXT("on its back"));
	Bodies.Add(MoveTemp(B));
	StepBody(*Bodies.Last(),0.);
	return true;
}

void FS47MidnightDeathAnim::Follow(FS47MidnightGore* Gore,UStaticMeshComponent* GoreBody)
{
	if(Bodies.IsEmpty()) return;
	FBody& B=*Bodies.Last();
	B.Gore=Gore; B.GoreBody=GoreBody; B.bHasGoreBody=GoreBody!=nullptr;
	if(GoreBody) GoreBody->SetVisibility(false,true);
}

void FS47MidnightDeathAnim::StepBody(FBody& B,double Dt)
{
	UPoseableMeshComponent* Mesh=B.Rig ? B.Rig->Mesh.Get() : nullptr;
	if(!Mesh) return;
	const TArray<int32>& Parents=B.Rig->Parents;
	const FBones& Bo=B.Bones;
	B.Time+=Dt;
	const bool bTopple=B.Time>=ImpactSeconds;
	const double U=bTopple ? FMath::Clamp((B.Time-ImpactSeconds)/ToppleSeconds,0.,1.) : 0.;
	const double ClipT=bTopple ? ImpactSeconds+(B.Time-ImpactSeconds)*ToppleClipRate : B.Time;
	// the clip as a change on the pose it stood in, its travel shortened
	TArray<FTransform> Now;
	B.Anim.Sample(B.Rig->Rest,FMath::Min(ClipT,B.Anim.Length),Now);
	AddClip(B.Base,B.Anim.First,Now,Bo.Root,1.,B.Mixed);
	TArray<FTransform> FirstC, NowC;
	ToComponent(B.Anim.First,Parents,FirstC); ToComponent(Now,Parents,NowC);
	FVector Travel=NowC[Bo.Pelvis].GetLocation()-FirstC[Bo.Pelvis].GetLocation();
	Travel.X*=TravelScale; Travel.Y*=TravelScale;
	ToComponent(B.Mixed,Parents,B.Comp);
	FTransform Hips=B.Comp[Bo.Pelvis];
	Hips.SetLocation(B.StartPelvis+Travel);
	if(bTopple)
	{
		if(!B.bTinted && B.bCopy)
		{
			// a copy shows what it was as it goes down (D319 tinted its flat body the same)
			B.bTinted=true;
			for(int32 I=0;I<Mesh->GetNumMaterials();++I)
				if(UMaterialInstanceDynamic* Mid=Mesh->CreateDynamicMaterialInstance(I)) Mid->SetVectorParameterValue(TEXT("TextureTint"),FLinearColor(.32f,.4f,.28f));
		}
		const double Wt=SDA::Ease(U);
		TArray<FTransform> LieC;
		ToComponent(B.Lie,Parents,LieC);
		for(int32 I=0;I<B.Mixed.Num();++I)
		{
			if(I==Bo.Root || I==Bo.Pelvis) continue;
			B.Mixed[I].SetRotation(FQuat::Slerp(B.Mixed[I].GetRotation(),B.Lie[I].GetRotation(),Wt).GetNormalized());
			B.Mixed[I].SetTranslation(FMath::Lerp(B.Mixed[I].GetTranslation(),B.Lie[I].GetTranslation(),Wt));
		}
		Hips.SetRotation(FQuat::Slerp(Hips.GetRotation(),LieC[Bo.Pelvis].GetRotation(),Wt).GetNormalized());
		FVector At=Hips.GetLocation(); At.Z=FMath::Lerp(At.Z,LieC[Bo.Pelvis].GetLocation().Z,Wt); Hips.SetLocation(At);
	}
	const int32 Up=Parents[Bo.Pelvis];
	B.Mixed[Bo.Pelvis]=Up>=0 ? Hips.GetRelativeTransform(B.Comp[Up]) : Hips;
	ToComponent(B.Mixed,Parents,B.Comp);
	if(bTopple)
	{
		if(!B.bPivot)
		{
			B.bPivot=true;
			B.Pivot=(B.Comp[Bo.Foot[0]].GetLocation()+B.Comp[Bo.Foot[1]].GetLocation())*.5; B.Pivot.Z=0;
		}
		Topple(B.Comp,Parents,Bo,B.Pivot,B.Fall,90.*U*U); // falling faster as it goes
	}
	// never in the floor; set down onto it as it lands
	const double Gap=FloorGap(B.Comp,B.Rig->Names,Bo);
	B.Lift=Gap<0. ? -Gap : -Gap*SDA::Ease(U);
	Mesh->SetRelativeLocation(FVector(0,0,B.Lift));
	ToLocal(B.Comp,Parents,B.Work);
	Write(Mesh,B.Work);
	if(U>=1.) Land(B);
}

void FS47MidnightDeathAnim::Land(FBody& B)
{
	B.bLanded=true;
	UPoseableMeshComponent* Mesh=B.Rig->Mesh.Get();
	const FVector Hips=Mesh->GetBoneLocationByName(TEXT("pelvis"),EBoneSpaces::WorldSpace);
	double Lowest=TNumericLimits<double>::Max(); FName LowBone;
	for(int32 I=0;I<B.Comp.Num();++I) if(I!=B.Bones.Root && B.Comp[I].GetLocation().Z+B.Lift<Lowest) { Lowest=B.Comp[I].GetLocation().Z+B.Lift; LowBone=B.Rig->Names[I]; }
	// the counted body lies where this one lies (hidden), and the pool goes under the hips
	if(UStaticMeshComponent* Counted=B.GoreBody.Get()) if(B.Gore) B.Gore->FellAt(Counted,Hips,B.bCopy);
	UE_LOG(LogS47MidnightDeathAnim,Display,TEXT("S47 Midnight: death anim landed %s %s, %.0f cm from where it stood, hips %.1f cm, lowest %s %.1f cm over the floor, lift %.1f cm, gore body %s"),
		*Mesh->GetSkinnedAsset()->GetName(),ClipName(B.Clip),FVector::Dist2D(B.Comp[B.Bones.Pelvis].GetLocation(),B.StartPelvis),B.Comp[B.Bones.Pelvis].GetLocation().Z+B.Lift,
		*LowBone.ToString(),Lowest,B.Lift,B.bHasGoreBody ? TEXT("hidden under it") : TEXT("none (it goes when unseen)"));
}

bool FS47MidnightDeathAnim::Hit(FS47TripoCreature* Rig,const FVector& ShooterUE,double Weight)
{
	if(!On() || !Rig || !Rig->Mesh.IsValid()) return false;
	UPoseableMeshComponent* Mesh=Rig->Mesh.Get();
	const FBones Bones=FindBones(Rig->Names);
	if(!Bones.bOk) return false;
	TArray<FTransform> RestComp;
	ToComponent(Rig->Rest,Rig->Parents,RestComp);
	const FVector FacingC=RestFacing(RestComp,Bones,Rig->Parents,Rig->Names), RightC(-FacingC.Y,FacingC.X,0);
	const FTransform W=Mesh->GetComponentTransform();
	const double Deg=ShooterAngle(W.GetLocation(),W.TransformVectorNoScale(FacingC).GetSafeNormal2D(),W.TransformVectorNoScale(RightC).GetSafeNormal2D(),ShooterUE);
	FHit H;
	H.Clip=PickHit(Deg,Weight);
	if(!LoadClip(Mesh,ClipName(H.Clip),H.Anim)) return false;
	H.Rig=Rig; H.Mesh=Mesh;
	H.Base=Mesh->BoneSpaceTransforms.Num()==Rig->Rest.Num() ? Mesh->BoneSpaceTransforms : Rig->Rest;
	Hits.RemoveAll([Rig](const FHit& Old){ return Old.Rig==Rig; });
	UE_LOG(LogS47MidnightDeathAnim,Display,TEXT("S47 Midnight: hit anim %s %s, shot from %.0f deg"),*Mesh->GetSkinnedAsset()->GetName(),ClipName(H.Clip),Deg);
	Hits.Add(MoveTemp(H));
	return true;
}

void FS47MidnightDeathAnim::Step(double Dt)
{
	for(int32 I=Bodies.Num()-1;I>=0;--I)
	{
		FBody& B=*Bodies[I];
		UPoseableMeshComponent* Mesh=B.Rig ? B.Rig->Mesh.Get() : nullptr;
		if(!Mesh) { B.Remove(); Bodies.RemoveAt(I); continue; }
		if(!B.bLanded) { StepBody(B,Dt); continue; }
		// rolled up and carried out (S2 took its body away): this one goes with it
		if(B.bHasGoreBody && !B.GoreBody.IsValid())
		{
			UE_LOG(LogS47MidnightDeathAnim,Display,TEXT("S47 Midnight: death anim body %s taken up with its gore body"),*Mesh->GetSkinnedAsset()->GetName());
			B.Remove(); Bodies.RemoveAt(I); continue;
		}
		if(!B.bHasGoreBody)
		{
			B.SinceSeen=Mesh->WasRecentlyRendered(.25f) ? 0. : B.SinceSeen+Dt;
			if(B.SinceSeen>1.5) { B.Remove(); Bodies.RemoveAt(I); continue; }
		}
	}
	for(int32 I=Hits.Num()-1;I>=0;--I)
	{
		FHit& H=Hits[I];
		UPoseableMeshComponent* Mesh=H.Mesh.Get();
		if(!Mesh || !H.Rig || Mesh->BoneSpaceTransforms.Num()!=H.Base.Num()) { Hits.RemoveAt(I); continue; }
		// someone drew the body since (its own clips): the hit goes on over that
		if(H.Written.IsEmpty() || !SDA::SamePose(Mesh->BoneSpaceTransforms,H.Written)) H.Base=Mesh->BoneSpaceTransforms;
		H.Time+=Dt;
		if(H.Time>=H.Anim.Length)
		{
			if(!H.Written.IsEmpty() && SDA::SamePose(Mesh->BoneSpaceTransforms,H.Written)) Write(Mesh,H.Base);
			LastHitMostDeg=H.MostDeg; LastHit=H.Clip;
			UE_LOG(LogS47MidnightDeathAnim,Display,TEXT("S47 Midnight: hit anim %s over, the spine turned %.1f deg at most"),ClipName(H.Clip),H.MostDeg);
			Hits.RemoveAt(I); continue;
		}
		TArray<FTransform> Now;
		H.Anim.Sample(H.Rig->Rest,H.Time,Now);
		const double W=FMath::Min(1.,FMath::Min(H.Time/.04,(H.Anim.Length-H.Time)/HitFadeSeconds));
		AddClip(H.Base,H.Anim.First,Now,FindBones(H.Rig->Names).Root,W,H.Work);
		const int32 Chest=H.Rig->Names.IndexOfByKey(FName(TEXT("spine_02")));
		if(Chest>=0)
		{
			// how far the chest turns in the body's space (its parents' turns count): read in component space
			TArray<FTransform> A, C;
			ToComponent(H.Base,H.Rig->Parents,A); ToComponent(H.Work,H.Rig->Parents,C);
			H.MostDeg=FMath::Max(H.MostDeg,SDA::TurnDeg(A[Chest].GetRotation(),C[Chest].GetRotation()));
		}
		Write(Mesh,H.Work);
		H.Written=H.Work;
	}
}

void FS47MidnightDeathAnim::End()
{
	for(auto& B:Bodies) if(B) B->Remove();
	Bodies.Reset(); Hits.Reset();
	LastHitMostDeg=-1; LastHit=EHit::Num;
}

int32 FS47MidnightDeathAnim::Lying() const
{
	int32 N=0;
	for(const auto& B:Bodies) N+=B && B->bLanded ? 1 : 0;
	return N;
}

bool FS47MidnightDeathAnim::Falling() const
{
	for(const auto& B:Bodies) if(B && !B->bLanded) return true;
	return false;
}

#if !UE_BUILD_SHIPPING
bool FS47MidnightDeathAnim::LyingForTest(FString& Detail) const
{
	if(Bodies.IsEmpty() || !Bodies.Last()) { Detail=TEXT("no body"); return false; }
	const FBody& B=*Bodies.Last();
	const UPoseableMeshComponent* Mesh=B.Rig ? B.Rig->Mesh.Get() : nullptr;
	if(!B.bLanded || !Mesh) { Detail=TEXT("not landed"); return false; }
	double Lowest=TNumericLimits<double>::Max(), Gap=FloorGap(B.Comp,B.Rig->Names,B.Bones)+B.Lift;
	for(int32 I=0;I<B.Comp.Num();++I) if(I!=B.Bones.Root) Lowest=FMath::Min(Lowest,B.Comp[I].GetLocation().Z+B.Lift);
	const double Hips=B.Comp[B.Bones.Pelvis].GetLocation().Z+B.Lift, Head=B.Comp[B.Bones.Head].GetLocation().Z+B.Lift;
	const bool bGoreHidden=!B.bHasGoreBody || (B.GoreBody.IsValid() && !B.GoreBody->IsVisible());
	Detail=FString::Printf(TEXT("%s %s from %.0f deg, hips %.1f cm, head %.1f cm, lowest bone %.1f cm, floor gap %.2f cm, gore body %s"),
		*Mesh->GetSkinnedAsset()->GetName(),ClipName(B.Clip),B.ShooterDeg,Hips,Head,Lowest,Gap,B.bHasGoreBody ? (bGoreHidden ? TEXT("hidden") : TEXT("SHOWN")) : TEXT("none"));
	return Lowest>0. && FMath::Abs(Gap)<.5 && Hips<35. && Head<40. && bGoreHidden && Mesh->IsVisible();
}

bool FS47MidnightDeathAnim::HitSeenForTest(FString& Detail) const
{
	Detail=FString::Printf(TEXT("%s, chest turned %.1f deg at most"),ClipName(LastHit),LastHitMostDeg);
	return Hits.IsEmpty() && LastHit!=EHit::Num && LastHitMostDeg>3.;
}
#endif

// ---------- self-test (pure parts) ----------

void S47MidnightDeathAnim::SelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	// where the shooter is: a body facing +Y has its right at -X (UE)
	const FVector F(0,1,0), R(-1,0,0);
	Check(FMath::IsNearlyEqual(ShooterAngle(FVector::ZeroVector,F,R,FVector(0,300,170)),0.,1e-6)
		&& FMath::IsNearlyEqual(ShooterAngle(FVector::ZeroVector,F,R,FVector(-300,0,0)),90.,1e-6)
		&& FMath::IsNearlyEqual(ShooterAngle(FVector::ZeroVector,F,R,FVector(300,0,0)),-90.,1e-6)
		&& FMath::IsNearlyEqual(FMath::Abs(ShooterAngle(FVector::ZeroVector,F,R,FVector(0,-300,0))),180.,1e-6),
		TEXT("Caliche death anims: the shooter ahead is 0 degrees, on the body's right +90, on its left -90, behind 180"));
	// the death: by where the shot came from, never falling toward the shooter, the same for the same seed, all three front ones used
	bool Away=true, Same=true, Sectors=true;
	int32 Front[3]={0,0,0};
	for(int32 A=-180;A<=180;A+=5)
		for(uint32 Seed=0;Seed<64;++Seed)
		{
			const EDeath D=PickDeath(A,Seed);
			Same&=D==PickDeath(A,Seed) && D<EDeath::Num;
			Away&=FMath::Cos(FMath::DegreesToRadians(MeasuredFallDeg(D)-A))<.3;
			const double Abs=FMath::Abs(double(A));
			Sectors&=Abs>=135. ? D==EDeath::Back : Abs>45. ? D==(A>0 ? EDeath::Right : EDeath::Left) : (D==EDeath::Front1 || D==EDeath::Front2 || D==EDeath::Front3);
			if(Abs<=45.) ++Front[D==EDeath::Front1 ? 0 : D==EDeath::Front2 ? 1 : D==EDeath::Front3 ? 2 : 0];
		}
	Check(Away && Same && Sectors && Front[0]>Front[1] && Front[0]>Front[2] && Front[1]>0 && Front[2]>0,
		FString::Printf(TEXT("Caliche death anims: front, back and side deaths by where the shot came from, none falls toward the shooter, the plain fall back most often (%d, %d, %d)"),Front[0],Front[1],Front[2]));
	Check(PickHit(180.,0.)==EHit::Back && PickHit(10.,.1)==EHit::Light && PickHit(-60.,.5)==EHit::Medium && PickHit(0.,.9)==EHit::Heavy,
		TEXT("Caliche death anims: a hit from behind is the back reaction, else light, medium or heavy by weight"));
	// a made-up 23-bone figure like the Tripo townsfolk (facing +Y, its left at +X), with the root at rest as the plain one and as the
	// Tripo one (scale 100, turned 90 degrees about X: the file's unit and frame)
	struct FMade { const TCHAR* Name; int32 Parent; FVector At; };
	const FMade Made[]={{TEXT("root"),-1,{0,0,0}},{TEXT("pelvis"),0,{0,0,95}},{TEXT("spine_01"),1,{0,0,105}},{TEXT("spine_02"),2,{0,0,120}},{TEXT("spine_03"),3,{0,0,135}},
		{TEXT("neck_01"),4,{0,0,150}},{TEXT("head"),5,{0,2,160}},
		{TEXT("clavicle_l"),4,{4,0,146}},{TEXT("upperarm_l"),7,{18,0,145}},{TEXT("lowerarm_l"),8,{46,0,145}},{TEXT("hand_l"),9,{72,0,145}},
		{TEXT("clavicle_r"),4,{-4,0,146}},{TEXT("upperarm_r"),11,{-18,0,145}},{TEXT("lowerarm_r"),12,{-46,0,145}},{TEXT("hand_r"),13,{-72,0,145}},
		{TEXT("thigh_l"),1,{10,0,91}},{TEXT("calf_l"),15,{10,1,50}},{TEXT("foot_l"),16,{10,0,8}},{TEXT("ball_l"),17,{12,14,2}},
		{TEXT("thigh_r"),1,{-10,0,91}},{TEXT("calf_r"),19,{-10,1,50}},{TEXT("foot_r"),20,{-10,0,8}},{TEXT("ball_r"),21,{-12,14,2}}};
	TArray<FName> Names; TArray<int32> Parents;
	for(const FMade& M:Made) { Names.Add(M.Name); Parents.Add(M.Parent); }
	const FBones Bo=FindBones(Names);
	bool Lies=Bo.bOk, Facing=true, Lengths=true, Faces=true, Arms=true, Long=true, Identity=true;
	double WorstHips=0, WorstHead=0;
	for(const bool bTripoRoot:{false,true})
	{
		TArray<FTransform> Comp, Rest;
		for(const FMade& M:Made) Comp.Add(FTransform(FQuat::Identity,M.At));
		if(bTripoRoot) Comp[0]=FTransform(FQuat(FVector::XAxisVector,UE_HALF_PI),FVector::ZeroVector,FVector(100.));
		ToLocal(Comp,Parents,Rest);
		const FVector Fwd=RestFacing(Comp,Bo,Parents,Names);
		Facing&=Fwd.Equals(FVector(0,1,0),1e-6);
		// the additive of a clip's own first frame is no change
		{
			TArray<FTransform> Out;
			AddClip(Rest,Rest,Rest,Bo.Root,1.,Out);
			for(int32 I=0;I<Out.Num();++I) Identity&=Out[I].Equals(Rest[I],1e-6);
		}
		for(const FVector& Dir:{FVector(0,-1,0),FVector(0,1,0),FVector(1,0,0),FVector(-1,0,0),FVector(.6,-.8,0)})
			for(uint32 Seed:{3u,8u})
			{
				const bool bDown=FVector::DotProduct(Dir,Fwd)>.35;
				const FVector Face=bDown ? Dir : -Dir;
				TArray<FTransform> Lie, Up, P;
				LiePose(Rest,Parents,Bo,Fwd,Face,bDown,Seed,Lie);
				ToComponent(Lie,Parents,Up);
				// standing, the hands hang below the shoulders and the body faces Face
				for(int32 S=0;S<2;++S) Arms&=Up[Bo.Hand[S]].GetLocation().Z<Up[Bo.Upperarm[S]].GetLocation().Z-15.;
				P=Up;
				Topple(P,Parents,Bo,FVector::ZeroVector,Dir,90.);
				const double Gap=FloorGap(P,Names,Bo);
				for(FTransform& T:P) T.AddToTranslation(FVector(0,0,-Gap));
				// every bone over the floor by its margin, touching it, low
				for(int32 I=1;I<P.Num();++I) Lies&=P[I].GetLocation().Z>=FloorMargin(Names[I])-.01;
				Lies&=FMath::Abs(FloorGap(P,Names,Bo))<.01;
				WorstHips=FMath::Max(WorstHips,P[Bo.Pelvis].GetLocation().Z); WorstHead=FMath::Max(WorstHead,P[Bo.Head].GetLocation().Z);
				// bones keep their lengths
				for(int32 I=2;I<P.Num();++I)
					Lengths&=FMath::IsNearlyEqual((P[I].GetLocation()-P[Parents[I]].GetLocation()).Size(),(Comp[I].GetLocation()-Comp[Parents[I]].GetLocation()).Size(),.5);
				// on its back the chest's front looks up, face down it looks down
				const FVector Chest=P[Bo.Pelvis].GetRotation().RotateVector(Comp[Bo.Pelvis].GetRotation().Inverse().RotateVector(Fwd));
				Faces&=bDown ? Chest.Z<-.9 : Chest.Z>.9;
				Long&=FVector::Dist2D(P[Bo.Head].GetLocation(),(P[Bo.Foot[0]].GetLocation()+P[Bo.Foot[1]].GetLocation())*.5)>120.;
			}
	}
	Lies&=WorstHips<30. && WorstHead<40.;
	Check(Lies && Facing && Lengths && Faces && Arms && Long && Identity,
		FString::Printf(TEXT("Caliche death anims: a toppled body lies on the floor (every bone over it by its margin, touching, hips %.1f cm, head %.1f cm at most), bones keep their lengths, on its back facing up or face down, arms down, stretched out (facing %d lengths %d faces %d arms %d long %d additive %d)"),
			WorstHips,WorstHead,Facing,Lengths,Faces,Arms,Long,Identity));
}
