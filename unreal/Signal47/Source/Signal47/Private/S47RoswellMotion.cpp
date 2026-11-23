#include "S47RoswellMotion.h"
#include "S47TripoCreature.h"
#include "Components/PoseableMeshComponent.h"
#include "HAL/IConsoleManager.h"

// ROSWELL-SNEAK-20261106-09: see S47SneakFear in the header. Read every tick; nothing of it is saved.
namespace S47SneakFearLocal
{
 TAutoConsoleVariable<int32> CvOn(TEXT("s47.alien.SneakFear"),1,TEXT("ROSWELL-SNEAK-20261106-09 (Tom 22 November: keep it if it reads as fear, not comedy): 1 in Freeform a shy small Roswell (curious, not leaving) on its own clips sneaks afraid: lower and slower, a few short steps and a hesitation, no bob, its hands drawn in, its head snapping to a fresh sound, a flinch and a moment stock still when a sound or a lamp comes on it (each part has its s47.alien.SneakFear* variable); 0 the sneak as before."));
 TAutoConsoleVariable<float> CvPace(TEXT("s47.alien.SneakFearPace"),.8f,TEXT("ROSWELL-SNEAK-20261106-09: an afraid small one's sneak, times the speed the clip's steps were made for (about .54 m/s), in spells of 1.2 to 2.5 s with hesitations of .45 to 1.2 s between; 0 the old steady pace (up to .81 m/s, 6.5 s on and 1.8 s still)."));
 TAutoConsoleVariable<float> CvStride(TEXT("s47.alien.SneakFearStride"),.6f,TEXT("ROSWELL-SNEAK-20261106-09: an afraid small one's steps, times their length in the sneak clip (Tripo's sneak lunges up to 85 cm a step on 40 cm legs, 29 cm on average): shorter and quicker for the same ground (.35 to 1; 1 as the clip)."));
 TAutoConsoleVariable<float> CvLow(TEXT("s47.alien.SneakFearLow"),6.f,TEXT("ROSWELL-SNEAK-20261106-09: an afraid small one keeps this many cm lower on bent knees, sneaking and standing between steps, and stands no higher than it sneaks (0 to 15; 0 as the clip)."));
 TAutoConsoleVariable<float> CvFlat(TEXT("s47.alien.SneakFearFlat"),.8f,TEXT("ROSWELL-SNEAK-20261106-09: of an afraid small one's rise and fall in its sneak, this much is taken out, so that it does not bounce (0 to 1; 0 as the clip)."));
 TAutoConsoleVariable<float> CvHands(TEXT("s47.alien.SneakFearHands"),.7f,TEXT("ROSWELL-SNEAK-20261106-09: how far an afraid small one's hands are drawn in to its belly, elbows in against the ribs (0 to 1; 0 as the clip)."));
 TAutoConsoleVariable<int32> CvLook(TEXT("s47.alien.SneakFearLook"),1,TEXT("ROSWELL-SNEAK-20261106-09: 1 an afraid small one's head snaps round to a fresh sound it heard (the observation contract's heard clue: where the sound was, never where the player is) and holds there 2.5 s, up to 57 degrees; 0 its head as before."));
 TAutoConsoleVariable<int32> CvStartle(TEXT("s47.alien.SneakFearStartle"),1,TEXT("ROSWELL-SNEAK-20261106-09: 1 a fresh sound (after 1.2 s of quiet, or from somewhere else) or a lamp coming on it startles an afraid small one: a flinch (a quick duck, the back hunched, the hands up; stronger for a lamp) and .65 to 1.05 s stock still, trembling (a lamp .9 s, unless it runs); 0 none."));
}

bool S47SneakFear::On() { return S47SneakFearLocal::CvOn.GetValueOnGameThread()!=0; }
double S47SneakFear::Pace() { return FMath::Clamp(double(S47SneakFearLocal::CvPace.GetValueOnGameThread()),0.,1.5); }
double S47SneakFear::Stride() { return FMath::Clamp(double(S47SneakFearLocal::CvStride.GetValueOnGameThread()),.35,1.); }
double S47SneakFear::LowCm() { return FMath::Clamp(double(S47SneakFearLocal::CvLow.GetValueOnGameThread()),0.,15.); }
double S47SneakFear::Flatten() { return FMath::Clamp(double(S47SneakFearLocal::CvFlat.GetValueOnGameThread()),0.,1.); }
double S47SneakFear::Hands() { return FMath::Clamp(double(S47SneakFearLocal::CvHands.GetValueOnGameThread()),0.,1.); }
bool S47SneakFear::Look() { return S47SneakFearLocal::CvLook.GetValueOnGameThread()!=0; }
bool S47SneakFear::Startle() { return S47SneakFearLocal::CvStartle.GetValueOnGameThread()!=0; }

namespace
{
 double Ease(double X) { X=FMath::Clamp(X,0.,1.); return X*X*(3.-2.*X); }
 double Follow(double A,double B,double Dt,double Rate) { return FMath::Lerp(A,B,1.-FMath::Exp(-Dt*Rate)); }
}

void FS47RoswellMotion::Reset() { *this=FS47RoswellMotion(); }

FS47RoswellContacts FS47RoswellMotion::Apply(FS47TripoCreature& R,const FS47RoswellPose& In,double Dt)
{
 FS47RoswellContacts Out;
 auto* C=R.Mesh.Get(); if (!C || R.Rest.Num()!=R.Parents.Num() || R.Rest.Num()!=R.Names.Num()) return Out;
 C->SetVisibility(In.bVisible,true);
 if (!In.bVisible) { bInit=bOnClips=false; if (R.ClipMotion) *R.ClipMotion=FS47ClipMotion(); return Out; }
 if (In.bHeld) return Out;
 Dt=FMath::Clamp(Dt,0.,.1); Clock+=Dt;
 // Tom's own clips where the body has them: the sneak, the stop to listen, the walk and the run. Their steps keep to the
 // ground by themselves. A seizure and a look from cover stay as below, on the same bones.
 if (R.Clips && In.Mode!=ES47RoswellMotion::Grab && In.Mode!=ES47RoswellMotion::Peek)
 {
  if (!R.ClipMotion) R.ClipMotion=MakeShared<FS47ClipMotion>();
  if (!bOnClips) { bOnClips=true; R.bOnProcedural=false; if (bInit) R.ClipMotion->FadeFromShown(C); bInit=false; }
  FS47ClipPose Clip; Clip.Clock=Clock; Clip.HeadYaw=In.HeadYaw; Clip.HeadPitch=In.HeadPitch; Clip.Act=In.Act;
  Clip.Stand=ES47Clip::Listen;
  // A curious body hurrying along upright is walking, whatever its crouch says; a quiet one sneaks.
  Clip.Move=In.Mode==ES47RoswellMotion::Run?ES47Clip::Run:In.Mode==ES47RoswellMotion::Stalk&&In.SpeedMps<.95?ES47Clip::Sneak:ES47Clip::Walk;
  // ROSWELL-SNEAK-20261106-09 (S47SneakFear): afraid, as its owner asks; each part as its console variable has it.
  if (In.Fear>0)
  {
   Clip.Fear.Weight=FMath::Clamp(In.Fear,0.,1.); Clip.Fear.Stride=S47SneakFear::Stride(); Clip.Fear.LowCm=S47SneakFear::LowCm();
   Clip.Fear.Flatten=S47SneakFear::Flatten(); Clip.Fear.Hands=S47SneakFear::Hands();
   Clip.Fear.StartleAge=In.StartleAge; Clip.Fear.bStartleLamp=In.bStartleLamp; Clip.Fear.bFreeze=In.bFreeze;
   Clip.Fear.bSnapLook=S47SneakFear::Look() && !In.bStartleLamp && In.StartleAge<.6;
  }
  R.PlayClips(Clip);
  if (R.Contacts.bValid)
  {
   Out.bLeft=R.Contacts.bLeft; Out.bRight=R.Contacts.bRight; Out.AtUE[0]=R.Contacts.AtUE[0]; Out.AtUE[1]=R.Contacts.AtUE[1];
   Out.Energy=In.SpeedMps>.03?FMath::Clamp(.20+In.SpeedMps*.22,.18,1.):0.;
   return Out;
  }
 }
 if (bOnClips) { bOnClips=false; R.BeginProcFade(Clock); if (R.ClipMotion) *R.ClipMotion=FS47ClipMotion(); }
 TArray<FTransform> P=R.Rest;
 for (int32 I=0;I<P.Num();++I) if (R.Parents[I]>=0) P[I]=P[I]*P[R.Parents[I]];
 const TArray<FTransform> Ref=P;
 const auto Bone=[&](const TCHAR* N){ return R.Names.IndexOfByKey(FName(N)); };
 const auto Below=[&](int32 I,int32 A)
 { if (A<0) return false; for (int32 K=I;K>=0;K=R.Parents[K]) if (K==A) return true; return false; };
 const auto Rotate=[&](int32 A,const FQuat& Q)
 {
  if (A<0) return;
  const FVector Pivot=P[A].GetLocation();
  for (int32 I=0;I<P.Num();++I) if (Below(I,A))
  { P[I].SetLocation(Pivot+Q.RotateVector(P[I].GetLocation()-Pivot)); P[I].SetRotation((Q*P[I].GetRotation()).GetNormalized()); }
 };
 const auto Aim=[&](int32 A,int32 B,const FVector& Target)
 {
  if (A<0 || B<0) return;
  const FVector From=(P[B].GetLocation()-P[A].GetLocation()).GetSafeNormal();
  const FVector To=(Target-P[A].GetLocation()).GetSafeNormal();
  if (!From.IsNearlyZero() && !To.IsNearlyZero()) Rotate(A,FQuat::FindBetweenNormals(From,To));
 };
 const int32 Hips=Bone(TEXT("pelvis"));
 const FTransform World=C->GetComponentTransform();
 const FVector Root=World.GetLocation();
 const bool Run=In.Mode==ES47RoswellMotion::Run;
 const bool Sneak=In.Mode==ES47RoswellMotion::Stalk || In.Mode==ES47RoswellMotion::Peek;
 const double Speed=FMath::Clamp(In.SpeedMps,0.,5.);
 // Different contact timing and stride geometry; time alone never walks the feet.
 const double CycleM=Run?1.25:(Sneak?.70:.72), Duty=Run?.49:(Sneak?.72:.62);
 double Travel=bInit?FMath::Max(0.,In.DistanceTravelled-Distance):0.;
 const double Actual=bInit?(Root-LastRoot).Size()/100.:0.;
 const bool Teleport=bInit && (Actual>1.5 || Travel>1.5 || In.DistanceTravelled<Distance);
 if (Teleport) { bInit=false; Travel=0.; }
 // Protect against a controller accumulating attempted travel while blocked.
 Travel=FMath::Min(Travel,Actual+.002);
 const bool Moving=Travel>.00001 && Speed>.025;
 Motion=Follow(Motion,Moving?1.:0.,Dt,Moving?10.:13.);
 // Low on bent legs whenever it sneaks, whatever the controller's own crouch (that one is about being seen).
 const double WantDuck=FMath::Max(FMath::Clamp(In.Crouch,0.,1.),Sneak?.60:0.);
 SneakK=Follow(SneakK,Sneak?1.:0.,Dt,5.);
 Duck=Follow(Duck,WantDuck,Dt,7.);
 // Sneaking and unhurried, it looks about, more when it stands still between steps.
 const double Scan=SneakK*(.20+.30*(1.-Motion))*FMath::Sin(Clock*1.1)*FMath::Cos(Clock*.37);
 HeadYaw=Follow(HeadYaw,FMath::Clamp(In.HeadYaw+Scan,-1.1,1.1),Dt,8.);
 HeadPitch=Follow(HeadPitch,FMath::Clamp(In.HeadPitch,-.4,.4),Dt,6.);
 Reach=Follow(Reach,In.Mode==ES47RoswellMotion::Grab?1.:0.,Dt,9.);
 Distance=In.DistanceTravelled; LastRoot=Root;
 const double PreviousPhase=Phase;
 if (Moving) Phase+=Travel/CycleM;
 const double Wave=FMath::Sin(Phase*2.*PI);
 const double DuckCm=Duck*S47Roswell::DuckM*100.;
 const double Bob=Motion*(Run?1.4:(Sneak?.55:.7))*(1.-FMath::Cos(Phase*4.*PI));
 if (Hips>=0) for (int32 I=0;I<P.Num();++I) if (Below(I,Hips)) P[I].AddToTranslation(FVector(0,0,-DuckCm+Bob));
 // Spine breathing and a listening tilt remain much smaller than locomotion.
 const double Listen=In.Mode==ES47RoswellMotion::Listen?1.:0.;
 // Weight over the foot that stands, hips rolling with it.
 if (Hips>=0) for (int32 I=0;I<P.Num();++I) if (Below(I,Hips)) P[I].AddToTranslation(FVector(SneakK*Motion*Wave*2.6,0,0));
 Rotate(Hips,FQuat(FVector::YAxisVector,FMath::DegreesToRadians(SneakK*Motion*Wave*5.)));
 Rotate(Hips,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-SneakK*9.)));
 Rotate(Bone(TEXT("spine_01")),FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-(2.+Motion*(Run?14.:(Sneak?0.:5.))+SneakK*16.+Listen*4.))));
 Rotate(Bone(TEXT("spine_03")),FQuat(FVector::YAxisVector,FMath::DegreesToRadians(.6*FMath::Sin(Clock*1.6)+Motion*Wave*(Run?2.:.7))));
 for (int32 S=0;S<2;++S)
 {
  const int32 Hip=Bone(S==0?TEXT("thigh_l"):TEXT("thigh_r"));
  const int32 Knee=Bone(S==0?TEXT("calf_l"):TEXT("calf_r"));
  const int32 Foot=Bone(S==0?TEXT("foot_l"):TEXT("foot_r"));
  if (Hip<0 || Knee<0 || Foot<0) continue;
  // Reference ankle includes its correct sole offset. The root is already on
  // the controller's supported surface, so roof/floor heights are not guessed.
  const FVector RestFoot=Ref[Foot].GetLocation();
  const FQuat RestQ=Ref[Foot].GetRotation();
  const double F=FMath::Frac(Phase+S*.5), OldF=FMath::Frac(PreviousPhase+S*.5);
  FFoot& Leg=Feet[S];
  if (!bInit)
  { Leg.Anchor=World.TransformPosition(RestFoot); Leg.Start=Leg.Target=Leg.Current=Leg.Anchor; Leg.bSwing=false; }
  const bool Lift=Moving && F>=Duty;
  const bool Landing=Moving && F<OldF && bInit;
  if (Landing)
  {
   // Endpoint is evaluated on this frame's supported surface, then fixed in
   // world space until the next lift. No foot slides during a stance.
   Leg.Anchor=Leg.Target;
   Leg.bSwing=false;
   if (S==0) Out.bLeft=true; else Out.bRight=true;
  }
  if (Lift && !Leg.bSwing)
  {
   Leg.Start=Leg.Anchor; Leg.bSwing=true;
   const double LeadCm=CycleM*100.*(1.-Duty*.5);
   Leg.Target=World.TransformPosition(RestFoot+FVector(0,LeadCm,0));
  }
  FVector FootWorld=Leg.Anchor;
  double SwingT=0.;
  if (Leg.bSwing)
  {
   // If stopped half-way through a step, finish lowering that foot softly;
   // never hang it in the air or emit repeated impacts while stationary.
   SwingT=Moving?Ease((F-Duty)/(1.-Duty)):1.;
   if (!Moving)
   { Leg.Target=World.TransformPosition(RestFoot); Leg.Anchor=FMath::Lerp(Leg.Current,Leg.Target,1.-FMath::Exp(-Dt*18.)); Leg.Start=Leg.Anchor; }
   else FootWorld=FMath::Lerp(Leg.Start,Leg.Target,SwingT);
   FootWorld.Z+=FMath::Sin(SwingT*PI)*(Run?13.:(Sneak?7.:6.));
   if (!Moving) { FootWorld=Leg.Anchor; if ((Leg.Anchor-Leg.Target).Size()<.2) Leg.bSwing=false; }
  }
  // Large turns in place need a small corrective plant instead of stretched
  // legs. The correction is silent and only happens while fully stationary.
  if (!Moving && !Leg.bSwing)
  {
   const FVector Neutral=World.TransformPosition(RestFoot);
   if ((FootWorld-Neutral).Size()>28.) { Leg.Start=FootWorld; Leg.Target=Neutral; Leg.bSwing=true; }
  }
  Leg.Current=FootWorld;
  Out.AtUE[S]=FootWorld-FVector::UpVector*RestFoot.Z;
  const FVector Target=World.InverseTransformPosition(FootWorld);
  const FVector HipAt=P[Hip].GetLocation();
  const double A=(Ref[Knee].GetLocation()-Ref[Hip].GetLocation()).Size();
  const double B=(Ref[Foot].GetLocation()-Ref[Knee].GetLocation()).Size();
  const FVector To=Target-HipAt;
  const double D=FMath::Clamp(To.Size(),FMath::Abs(A-B)+.01,A+B-.01);
  const FVector Along=To.IsNearlyZero()?FVector(0,0,-1):To.GetSafeNormal();
  FVector Bend=(FVector::YAxisVector-Along*FVector::DotProduct(Along,FVector::YAxisVector)).GetSafeNormal();
  if (Bend.IsNearlyZero()) Bend=FVector::XAxisVector;
  const double K=(A*A-B*B+D*D)/(2.*D);
  const FVector KneeAt=HipAt+Along*K+Bend*FMath::Sqrt(FMath::Max(0.,A*A-K*K));
  Aim(Hip,Knee,KneeAt); Aim(Knee,Foot,Target);
  // Toe-first stalking and faster heel clearance, preserving the original foot
  // basis rather than replacing its imported skin orientation with identity.
  const double Toe=Leg.bSwing?FMath::Sin(SwingT*PI)*(Sneak?-.22:.15):0.;
  const FQuat FootQ=FQuat(FVector::XAxisVector,Toe)*RestQ;
  Rotate(Foot,(FootQ*P[Foot].GetRotation().Inverse()).GetNormalized());
  const int32 Arm=Bone(S==0?TEXT("upperarm_l"):TEXT("upperarm_r"));
  const int32 Elbow=Bone(S==0?TEXT("lowerarm_l"):TEXT("lowerarm_r"));
  const int32 Hand=Bone(S==0?TEXT("hand_l"):TEXT("hand_r"));
  // FBX scene conversion mirrors the imported X axis. Derive anatomical
  // outward from this mesh, not from a left/right naming convention.
  const int32 Chest=Bone(TEXT("spine_03"));
  const double Sign=Arm>=0 && Chest>=0?FMath::Sign(Ref[Arm].GetLocation().X-Ref[Chest].GetLocation().X):1.;
  const double ArmSwing=(S==0?-Wave:Wave)*Motion;
  if (Arm>=0 && Elbow>=0)
  {
   // Sneaking, the upper arms stay in against the ribs and hardly swing.
   const FVector Idle=FMath::Lerp(FVector(Sign*12.,2.+ArmSwing*(Run?15.:8.),-24.),FVector(Sign*8.,11.+ArmSwing*1.5,-22.),SneakK);
   const FVector Grab(Sign*13.,28.,-7.);
   Aim(Arm,Elbow,P[Arm].GetLocation()+FMath::Lerp(Idle,Grab,Reach));
  }
  if (Elbow>=0 && Hand>=0)
   Aim(Elbow,Hand,P[Elbow].GetLocation()+FMath::Lerp(FMath::Lerp(FVector(Sign*4.,7.+ArmSwing*5.,-21.),FVector(-Sign*5.,20.+ArmSwing,5.),SneakK),FVector(Sign*6.,24.,0),Reach));
  // Gently curl the retained finger chains; the source skin keeps its shape.
  for (const TCHAR* Digit:{TEXT("Index"),TEXT("Middle"),TEXT("Ring"),TEXT("Pinky"),TEXT("Thumb")})
  {
   const FString N=FString::Printf(TEXT("mixamorig:%sHand%s2"),S==0?TEXT("Left"):TEXT("Right"),Digit);
   Rotate(Bone(*N),FQuat(FVector::XAxisVector,.08+Duck*.13+Reach*.20));
  }
  Leg.Previous=F;
 }
 // The head stays level and out in front of the bent back.
 Rotate(Bone(TEXT("neck_01")),FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-SneakK*6.)));
 Rotate(Bone(TEXT("head")),FQuat(FVector::XAxisVector,FMath::DegreesToRadians(SneakK*(9.+16.+6.))));
 Rotate(Bone(TEXT("neck_01")),FQuat(FVector::UpVector,HeadYaw*.25));
 Rotate(Bone(TEXT("head")),FQuat(FVector::UpVector,HeadYaw*.75));
 Rotate(Bone(TEXT("head")),FQuat(FVector::XAxisVector,HeadPitch));
 Rotate(Bone(TEXT("head")),FQuat(FVector::YAxisVector,FMath::DegreesToRadians((Listen?5.:1.)*FMath::Sin(Clock*.65))));
 C->BoneSpaceTransforms.SetNum(P.Num());
 for (int32 I=0;I<P.Num();++I) C->BoneSpaceTransforms[I]=R.Parents[I]<0?P[I]:P[I].GetRelativeTransform(P[R.Parents[I]]);
 C->MarkRefreshTransformDirty(); C->RefreshBoneTransforms();
 R.StepProcFade(Clock);
 Out.Energy=Moving?FMath::Clamp(.20+Speed*.22,.18,1.):0.;
 bInit=true;
 return Out;
}
