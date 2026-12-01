#include "S47TripoCreature.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47Web.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
#include "Misc/CommandLine.h"
#include "S47EyeGlint.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarNpcNoDecals(TEXT("s47.npc.NoDecals"), 1,
		TEXT("PLAY-1126-09: 1 = Tripo NPC and alien bodies receive no deferred decals (a lot's asphalt was projected onto the bench woman). 0 = as before."));
}
bool S47NpcDecals::Off() { return CVarNpcNoDecals.GetValueOnGameThread() != 0; }

bool FS47TripoCreature::Build(AS47Web* W, USceneComponent* Parent, const FString& Name, const TCHAR* AssetPath)
{
 if (Ready()) return true;
 if (!W || !Parent || FParse::Param(FCommandLine::Get(), TEXT("S47TripoNpcsOff"))) return false;
 auto* Asset = LoadObject<USkeletalMesh>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
 // Licensed lies outside Git: without the new body, the old one in its place.
 if (!Asset)
 {
  const TCHAR* const Fallback=FCString::Stristr(AssetPath,TEXT("SK_Tripo_PaleOne"))||FCString::Stristr(AssetPath,TEXT("SK_Tripo_TallOne"))?S47KindBody::Old:FCString::Stristr(AssetPath,TEXT("SK_Tripo_Roswell2"))?S47KindBody::OldRoswell:nullptr;
  if(Fallback)
  {
   static TSet<FString> Said;
   if(!Said.Contains(FString(AssetPath))){Said.Add(FString(AssetPath));UE_LOG(LogTemp,Display,TEXT("S47: %s is not in this build, wearing %s"),AssetPath,Fallback);}
   Asset = LoadObject<USkeletalMesh>(nullptr, Fallback, nullptr, LOAD_NoWarn | LOAD_Quiet);
  }
 }
 if (!Asset) return false;
 const FString Worn = Asset->GetName();
 const FReferenceSkeleton& Skeleton = Asset->GetRefSkeleton();
 for (const TCHAR* Bone : {TEXT("pelvis"), TEXT("head"), TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("thigh_l"), TEXT("thigh_r")})
  if (Skeleton.FindBoneIndex(Bone) == INDEX_NONE) return false;
 Rest = Skeleton.GetRefBonePose(); Parents.Reset(); Names.Reset();
 for (int32 I=0; I<Rest.Num(); ++I) { Parents.Add(Skeleton.GetParentIndex(I)); Names.Add(Skeleton.GetBoneName(I)); }
 auto* C = NewObject<UPoseableMeshComponent>(W, *Name);
 W->AddInstanceComponent(C); C->SetMobility(EComponentMobility::Movable);
 C->SetupAttachment(Parent); C->SetSkinnedAssetAndUpdate(Asset);
 // Prepared FBX faces +Y, whereas the threat's feet-root faces +X.
 C->SetRelativeRotation(FRotator(0,-90,0));
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false); C->SetCastShadow(true); C->BoundsScale=1.35f;
 if (S47NpcDecals::Off()) C->SetReceivesDecals(false);
 C->SetVisibility(false); C->RegisterComponent(); Mesh=C;
 // Every alien body has the faint dot in each eye, where its own eyes were measured (S47EyeGlint).
 if (const S47EyeGlint::FEyes* Eyes=S47EyeGlint::For(Worn)) S47EyeGlint::Add(W,C,*Eyes,Glints);
 if (Worn==TEXT("SK_Tripo_PaleOne")||Worn==TEXT("SK_Tripo_TallOne")||Worn==TEXT("SK_Tripo_Roswell2")||Worn==TEXT("SK_Tripo_Nordic")||Worn==TEXT("SK_Tripo_Cosmic"))
 {
  const bool bPale=Worn==TEXT("SK_Tripo_PaleOne"),bTall=Worn==TEXT("SK_Tripo_TallOne");
  // The climb and the jump take the bones far from the root.
  C->BoundsScale=2.f;
  bRunAdded=bPale; // PLAY-1126-14: its run (if any) is the one retargeted for it from the Tall One (s47.invasion.Anim2)
  Clips=FS47ClipBank::For(Asset,*this,bPale?S47KindBody::PaleOneClips:bTall?S47KindBody::TallOneClips:Worn==TEXT("SK_Tripo_Nordic")?S47KindBody::NordicClips:Worn==TEXT("SK_Tripo_Cosmic")?S47KindBody::CosmicClips:S47KindBody::RoswellClips);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: animated Tripo body %s ready, %d original skin bones, %s"), *Name, Rest.Num(), AssetPath);
 return true;
}

void FS47TripoCreature::ApplyCrab(const FS47CrabPose& Pose)
{
 if(!Mesh.IsValid())return;
 if(!CrabMotion)CrabMotion=MakeShared<FS47CrabMotion>();
 CrabContacts=CrabMotion->Apply(*this,Pose);
}

void FS47TripoCreature::Peek(bool bShow, double Exposure, double HeadTurn, double Clock)
{
 auto* C=Mesh.Get(); if (!C) return;
 C->SetVisibility(bShow,true); if (!bShow) return;
 TArray<FTransform> Pose=Rest;
 for (int32 I=0; I<Pose.Num(); ++I) if (Parents[I]>=0) Pose[I]=Pose[I]*Pose[Parents[I]];
 const auto Descends=[&](int32 Child,int32 Root)
 { for (int32 P=Child; P>=0; P=Parents[P]) if (P==Root) return true; return false; };
 const auto Rotate=[&](int32 Bone,const FQuat& Q)
 {
  if (Bone<0) return;
  const FVector Pivot=Pose[Bone].GetLocation();
  for (int32 I=0; I<Pose.Num(); ++I) if (Descends(I,Bone))
  {
   Pose[I].SetLocation(Pivot+Q.RotateVector(Pose[I].GetLocation()-Pivot));
   Pose[I].SetRotation((Q*Pose[I].GetRotation()).GetNormalized());
  }
 };
 const auto Bone=[&](const TCHAR* Name) { return Names.IndexOfByKey(FName(Name)); };
 const auto Aim=[&](int32 A,int32 B,const FVector& Target)
 {
  if (A>=0 && B>=0) Rotate(A,FQuat::FindBetweenNormals(
   (Pose[B].GetLocation()-Pose[A].GetLocation()).GetSafeNormal(),(Target-Pose[A].GetLocation()).GetSafeNormal()));
 };
 const int32 Pelvis=Bone(TEXT("pelvis"));
 const double Duck=(1.-FMath::Clamp(Exposure,0.,1.))*S47Roswell::DuckM*100.;
 // Save the feet before lowering the pelvis. Two-bone legs then bend towards
 // +Y, with the original foot contact and orientation rather than floor sinking.
 for (int32 Side=0; Side<2; ++Side)
 {
  const int32 Hip=Bone(Side==0?TEXT("thigh_l"):TEXT("thigh_r"));
  const int32 Knee=Bone(Side==0?TEXT("calf_l"):TEXT("calf_r"));
  const int32 Foot=Bone(Side==0?TEXT("foot_l"):TEXT("foot_r"));
  if (Hip<0 || Knee<0 || Foot<0) continue;
  const FVector Target=Pose[Foot].GetLocation(); const FQuat FootQ=Pose[Foot].GetRotation();
  const double Upper=(Pose[Knee].GetLocation()-Pose[Hip].GetLocation()).Size();
  const double Lower=(Pose[Foot].GetLocation()-Pose[Knee].GetLocation()).Size();
  for (int32 I=0; I<Pose.Num(); ++I) if (Descends(I,Hip)) Pose[I].AddToTranslation(FVector(0,0,-Duck));
  const FVector H=Pose[Hip].GetLocation(), To=Target-H;
  const double Dist=FMath::Clamp(To.Size(),FMath::Abs(Upper-Lower)+.001,Upper+Lower-.001);
  const FVector Along=To.GetSafeNormal();
  const FVector Bend=(FVector::YAxisVector-Along*FVector::DotProduct(Along,FVector::YAxisVector)).GetSafeNormal();
  const double A=(Upper*Upper-Lower*Lower+Dist*Dist)/(2.*Dist);
  const FVector K=H+Along*A+Bend*FMath::Sqrt(FMath::Max(0.,Upper*Upper-A*A));
  Aim(Hip,Knee,K); Aim(Knee,Foot,Target);
  Rotate(Foot,(FootQ*Pose[Foot].GetRotation().Inverse()).GetNormalized());
 }
 // Lower the upper body exactly as far as its hips. The leg transforms above
 // are already in the crouched component-space pose, and must not move twice.
 if (Pelvis>=0) for (int32 I=0; I<Pose.Num(); ++I) if (Descends(I,Pelvis))
 {
  const int32 L=Bone(TEXT("thigh_l")), R=Bone(TEXT("thigh_r"));
  if (!Descends(I,L) && !Descends(I,R)) Pose[I].AddToTranslation(FVector(0,0,-Duck));
 }
 for (int32 Side=0; Side<2; ++Side)
 {
  const int32 Arm=Bone(Side==0?TEXT("upperarm_l"):TEXT("upperarm_r"));
  const int32 Elbow=Bone(Side==0?TEXT("lowerarm_l"):TEXT("lowerarm_r"));
  const int32 Hand=Bone(Side==0?TEXT("hand_l"):TEXT("hand_r"));
  const int32 Chest=Bone(TEXT("spine_03"));
  const double Outward=Arm>=0 && Chest>=0?FMath::Sign(Pose[Arm].GetLocation().X-Pose[Chest].GetLocation().X):1.;
  if (Arm>=0 && Elbow>=0) Aim(Arm,Elbow,Pose[Arm].GetLocation()+FVector(Outward*12.,3.,-26.));
  if (Elbow>=0 && Hand>=0) Aim(Elbow,Hand,Pose[Elbow].GetLocation()+FVector(Outward*4.,7.+Duck*.35,-20.));
 }
 Rotate(Bone(TEXT("head")),FQuat(FVector::UpVector,FMath::Clamp(HeadTurn,-.65,.65)));
 Rotate(Bone(TEXT("head")),FQuat(FVector::YAxisVector,FMath::DegreesToRadians(3.*FMath::Sin(Clock*.7))));
 C->BoneSpaceTransforms.SetNum(Pose.Num());
 for (int32 I=0; I<Pose.Num(); ++I) C->BoneSpaceTransforms[I]=Parents[I]<0?Pose[I]:Pose[I].GetRelativeTransform(Pose[Parents[I]]);
 C->MarkRefreshTransformDirty(); C->RefreshBoneTransforms();
}

bool FS47TripoCreature::Rendered() const
{
 const auto* C=Mesh.Get(); return C && C->IsRegistered() && C->IsVisible() && C->WasRecentlyRendered(.25f);
}

void FS47TripoCreature::Apply(bool bShow, double HeadTurn, double Gait, double Phase, double Clock, bool bGrab, bool bListen)
{
 auto* C=Mesh.Get(); if (!C) return;
 C->SetVisibility(bShow,true); if (!bShow) return;
 TArray<FTransform> Pose=Rest;
 for (int32 I=0; I<Pose.Num(); ++I) if (Parents[I]>=0) Pose[I]=Pose[I]*Pose[Parents[I]];
 const auto Descends=[&](int32 Child,int32 Root)
 { for (int32 P=Child; P>=0; P=Parents[P]) if (P==Root) return true; return false; };
 const auto Rotate=[&](int32 Bone,const FQuat& Q)
 {
  if (Bone<0) return;
  const FVector Pivot=Pose[Bone].GetLocation();
  for (int32 I=Bone; I<Pose.Num(); ++I) if (Descends(I,Bone))
  {
   Pose[I].SetLocation(Pivot+Q.RotateVector(Pose[I].GetLocation()-Pivot));
   Pose[I].SetRotation((Q*Pose[I].GetRotation()).GetNormalized());
  }
 };
 const auto Aim=[&](const TCHAR* Start,const TCHAR* End,const FVector& Target)
 {
  const int32 A=Names.IndexOfByKey(FName(Start)), B=Names.IndexOfByKey(FName(End));
  if (A>=0 && B>=0) Rotate(A,FQuat::FindBetweenNormals((Pose[B].GetLocation()-Pose[A].GetLocation()).GetSafeNormal(),Target.GetSafeNormal()));
 };
 const double A=FMath::Clamp(Gait,0.,1.4), Swing=FMath::Sin(Phase);
 // Component-space directions follow the imported +Y forward, Z-up skeleton.
 // Skin weights deform the continuous original mesh, rather than moving rigid parts.
 Rotate(Names.IndexOfByKey(FName(TEXT("spine_01"))),FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-(5.+5.*A+(bListen?4.:0.)))));
 for (int32 Side=0; Side<2; ++Side)
 {
  const bool Left=Side==0; const double Sign=Left?-1.:1., Stride=Left?Swing:-Swing;
  Aim(Left?TEXT("thigh_l"):TEXT("thigh_r"),Left?TEXT("calf_l"):TEXT("calf_r"),FVector(Sign*.025,Stride*.43*A,-1));
  Aim(Left?TEXT("calf_l"):TEXT("calf_r"),Left?TEXT("foot_l"):TEXT("foot_r"),FVector(0,-FMath::Max(0.,-Stride)*.55*A,-1));
  Aim(Left?TEXT("upperarm_l"):TEXT("upperarm_r"),Left?TEXT("lowerarm_l"):TEXT("lowerarm_r"),
   bGrab?FVector(Sign*.12,1,-.12):FVector(Sign*.13,-Stride*.32*A,-1));
  Aim(Left?TEXT("lowerarm_l"):TEXT("lowerarm_r"),Left?TEXT("hand_l"):TEXT("hand_r"),
   bGrab?FVector(Sign*.05,1,-.02):FVector(Sign*.025,.15-Stride*.18*A,-1));
 }
 Rotate(Names.IndexOfByKey(FName(TEXT("head"))),FQuat(FVector::UpVector,FMath::Clamp(HeadTurn,-1.15,1.15)));
 const double Bob=A*.7*(1.-FMath::Cos(Phase*2))+.18*FMath::Sin(Clock*1.3);
 for (FTransform& Bone:Pose) Bone.AddToTranslation(FVector(0,0,Bob));
 C->BoneSpaceTransforms.SetNum(Pose.Num());
 for (int32 I=0; I<Pose.Num(); ++I) C->BoneSpaceTransforms[I]=Parents[I]<0?Pose[I]:Pose[I].GetRelativeTransform(Pose[Parents[I]]);
 C->MarkRefreshTransformDirty(); C->RefreshBoneTransforms();
}

void FS47TripoCreature::PlayClips(const FS47ClipPose& Pose)
{
 if(!Clips)return;
 if(!ClipMotion)ClipMotion=MakeShared<FS47ClipMotion>();
 Contacts=FS47PaleContacts();
 ClipMotion->Apply(*this,*Clips,Pose,Contacts);
}

void FS47TripoCreature::ApplyPale(const FS47PalePose& Pose)
{
 auto* C=Mesh.Get();
 // PLAY-1126-14 (s47.invasion.Anim2): how fast the root goes; a body with a run of its own wears it in a fast chase (shorter steps
 // below the clip's speed). A run retargeted for it (bRunAdded, the Pale One's) counts only then: slower, or with Anim2 0, it runs
 // procedurally as it did before it had one; the Tall One's own run is worn the old way (its walk) when slow or with Anim2 0.
 // F1: INVASION's figures only (FS47PaleBody::bInvasion); Freeform's chases are played exactly as before.
 const bool bAnim2=Pose.bInvasion&&S47InvasionAnim2::On();
 if(C&&bAnim2)
 {
  const FVector At=C->GetComponentLocation();
  const double Step=Pose.Clock-RunLastClock;
  const double Jump=FVector::Dist2D(At,RunLastAt);
  // F3: a held or rewound clock, a long gap or a jump (put out anew, set down elsewhere) starts the measure again
  if(RunLastClock<0||Step<=0||Step>=.5||Jump>150.){RunSpeedCmps=0;bRunWorn=false;}
  else RunSpeedCmps=FMath::Lerp(RunSpeedCmps,Jump/Step,1.-FMath::Exp(-6.*Step));
  RunLastAt=At;RunLastClock=Pose.Clock;
 }
 const double RunCmps=Clips.IsValid()?100.*Clips->GaitSpeedMps(ES47Clip::Run):0.;
 bRunWorn=bAnim2&&Pose.Mode==ES47PaleMotion::Run&&RunCmps>1.&&RunGate(bRunWorn,RunSpeedCmps,RunCmps);
 const bool bRunClip=Clips.IsValid()&&Pose.Mode==ES47PaleMotion::Run&&Clips->Has(ES47Clip::Run)&&(!bRunAdded||bRunWorn);
 const bool bClip=Clips.IsValid()&&Pose.bVisible&&(Pose.Mode!=ES47PaleMotion::Run||bRunClip)&&Pose.Mode!=ES47PaleMotion::Grab;
 if(bClip)
 {
  if(!ClipMotion)ClipMotion=MakeShared<FS47ClipMotion>();
  if(bOnProcedural){bOnProcedural=false;PaleMotion.Reset();ClipMotion->FadeFromShown(C);}
  // A body with a run of its own goes at this mode's pace (under 2 m/s) on its walk: its run was made for 6 m/s.
  FS47ClipPose Clip;Clip.Clock=Pose.Clock;Clip.HeadYaw=Pose.HeadYaw;Clip.Act=Pose.Act;Clip.Stand=Pose.Stand;Clip.bInvasion=Pose.bInvasion;
  if(bRunClip&&bRunWorn){Clip.Move=ES47Clip::Run;Clip.RunStride=RunSpeedCmps/RunCmps;}
  PlayClips(Clip);
  if(Contacts.bValid)return;
 }
 else if(Clips.IsValid()&&C)
 {
  if(!Pose.bVisible){bOnProcedural=false;ProcFadeLeft=0;if(ClipMotion)*ClipMotion=FS47ClipMotion();}
  // Out of the clips and into a run or a grab: from the pose it was in.
  else if(!bOnProcedural)BeginProcFade(Pose.Clock);
 }
 if(!PaleMotion)PaleMotion=MakeShared<FS47PaleMotion>();
 Contacts=PaleMotion->Apply(*this,Pose);
 if(!Contacts.bValid)Apply(Pose.bVisible,Pose.HeadYaw,Pose.LegacyGait,Pose.LegacyPhase,Pose.Clock,
  Pose.Mode==ES47PaleMotion::Grab,Pose.Mode==ES47PaleMotion::Listen);
 if(Pose.bVisible)StepProcFade(Pose.Clock);
}

FS47TripoCreature::FCrumpleBones FS47TripoCreature::FindCrumpleBones(const TArray<FName>& BoneNames)
{
 FCrumpleBones B;
 const auto Bone=[&BoneNames](const TCHAR* N){return BoneNames.IndexOfByKey(FName(N));};
 B.Pelvis=Bone(TEXT("pelvis"));B.Spine1=Bone(TEXT("spine_01"));B.Spine3=Bone(TEXT("spine_03"));B.Neck=Bone(TEXT("neck_01"));
 B.Thigh[0]=Bone(TEXT("thigh_l"));B.Thigh[1]=Bone(TEXT("thigh_r"));B.Calf[0]=Bone(TEXT("calf_l"));B.Calf[1]=Bone(TEXT("calf_r"));
 B.Foot[0]=Bone(TEXT("foot_l"));B.Foot[1]=Bone(TEXT("foot_r"));
 B.bRead=true;B.bOk=true;
 for(const int32 Needed:{B.Pelvis,B.Spine1,B.Thigh[0],B.Thigh[1],B.Calf[0],B.Calf[1],B.Foot[0],B.Foot[1]})B.bOk&=Needed>=0;
 return B;
}

bool FS47TripoCreature::CanCrumple()
{
 if(!CrumpleBones.bRead)CrumpleBones=FindCrumpleBones(Names);
 return CrumpleBones.bOk&&Mesh.IsValid()&&Parents.Num()==Names.Num();
}

bool FS47TripoCreature::CrumplePose(const TArray<int32>& BoneParents, const FCrumpleBones& B, TArray<FTransform>& Local, double Knees, double Fold, double MarginCm)
{
 if(!B.bOk||Local.Num()!=BoneParents.Num())return false;
 // Component space (parents come before their children in the reference skeleton). The body faces +Y, up is +Z: a turn about +X
 // by a positive angle swings a bone hanging down forward, and one standing up backward.
 TArray<FTransform> P=Local;
 for(int32 I=0;I<P.Num();++I)if(BoneParents[I]>=0)P[I]=Local[I]*P[BoneParents[I]];
 // Under[I]: 1 below the pelvis, 2 below a foot as well (one walk up each chain, once)
 TArray<uint8> Under;Under.SetNumZeroed(P.Num());
 for(int32 I=0;I<P.Num();++I)for(int32 K=I;K>=0;K=BoneParents[K])
 {
  if(K==B.Foot[0]||K==B.Foot[1])Under[I]=2;
  else if(K==B.Pelvis&&Under[I]==0)Under[I]=1;
 }
 double Ground=TNumericLimits<double>::Max();
 for(int32 I=0;I<P.Num();++I)if(Under[I]==2)Ground=FMath::Min(Ground,P[I].GetLocation().Z);
 const auto Below=[&BoneParents](int32 I,int32 A){for(int32 K=I;K>=0;K=BoneParents[K])if(K==A)return true;return false;};
 const auto Turn=[&](int32 A,double Degrees)
 {
  if(A<0||FMath::Abs(Degrees)<1e-3)return;
  const FQuat Q(FVector::XAxisVector,FMath::DegreesToRadians(Degrees));
  const FVector Pivot=P[A].GetLocation();
  for(int32 I=0;I<P.Num();++I)if(Below(I,A)){P[I].SetLocation(Pivot+Q.RotateVector(P[I].GetLocation()-Pivot));P[I].SetRotation((Q*P[I].GetRotation()).GetNormalized());}
 };
 const double K=FMath::Clamp(Knees,0.,1.),F=FMath::Clamp(Fold,0.,1.15);
 // the knees: the thighs forward, the shins back under them (it sits down onto its heels), the feet pointed back along the ground
 for(int32 S=0;S<2;++S){Turn(B.Thigh[S],(S?74.:80.)*K);Turn(B.Calf[S],-(S?160.:168.)*K);Turn(B.Foot[S],-85.*K);}
 // the torso over them, most of it low in the back, the head hanging
 Turn(B.Spine1,-48.*F);Turn(B.Spine3,-30.*F);Turn(B.Neck,-24.*F);
 // F6: raised or lowered so that the feet are on their ground and no other bone is nearer to it than MarginCm (its flesh)
 if(Ground<TNumericLimits<double>::Max())
 {
  double Lift=-TNumericLimits<double>::Max();
  for(int32 I=0;I<P.Num();++I)if(Under[I])Lift=FMath::Max(Lift,Ground+(Under[I]==2?0.:MarginCm)-P[I].GetLocation().Z);
  if(Lift>-TNumericLimits<double>::Max())for(int32 I=0;I<P.Num();++I)if(Under[I])P[I].AddToTranslation(FVector(0,0,Lift));
 }
 for(int32 I=0;I<P.Num();++I)Local[I]=BoneParents[I]>=0?P[I].GetRelativeTransform(P[BoneParents[I]]):P[I];
 return true;
}

bool FS47TripoCreature::Crumple(const TArray<FTransform>& Base, double Knees, double Fold)
{
 UPoseableMeshComponent* C=Mesh.Get();
 if(!C||!CanCrumple()||Base.Num()!=Parents.Num()||C->BoneSpaceTransforms.Num()!=Base.Num())return false;
 TArray<FTransform> Pose=Base;
 if(!CrumplePose(Parents,CrumpleBones,Pose,Knees,Fold,CrumpleMarginCm))return false;
 C->BoneSpaceTransforms=MoveTemp(Pose);
 C->MarkRefreshTransformDirty();C->RefreshBoneTransforms();
 return true;
}

bool FS47TripoCreature::RunGate(bool bWas, double Speed, double ClipSpeed)
{
 return ClipSpeed>0&&FMath::IsFinite(Speed)&&Speed>=(bWas?.38:.45)*ClipSpeed;
}

void FS47TripoCreature::BeginProcFade(double Clock)
{
 auto* C=Mesh.Get();if(!C)return;
 bOnProcedural=true;ProcFadeFrom=C->BoneSpaceTransforms;ProcFadeLeft=.3;ProcFadeClock=Clock;
}

void FS47TripoCreature::StepProcFade(double Clock)
{
 auto* C=Mesh.Get();
 if(ProcFadeLeft<=0||!C||ProcFadeFrom.Num()!=C->BoneSpaceTransforms.Num())return;
 ProcFadeLeft=FMath::Max(0.,ProcFadeLeft-FMath::Clamp(Clock-ProcFadeClock,0.,.1));ProcFadeClock=Clock;
 const double Keep=ProcFadeLeft/.3;
 for(int32 I=0;I<ProcFadeFrom.Num();++I)
 {
  FTransform& To=C->BoneSpaceTransforms[I];const FTransform& From=ProcFadeFrom[I];
  To.SetRotation(FQuat::Slerp(To.GetRotation(),From.GetRotation(),Keep).GetNormalized());
  To.SetTranslation(FMath::Lerp(To.GetTranslation(),From.GetTranslation(),Keep));
 }
 C->MarkRefreshTransformDirty();C->RefreshBoneTransforms();
}
