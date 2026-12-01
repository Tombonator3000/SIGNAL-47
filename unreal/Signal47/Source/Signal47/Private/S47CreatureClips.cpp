#include "S47CreatureClips.h"
#include "S47TripoCreature.h"
#include "S47PaleMotion.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "HAL/IConsoleManager.h"

namespace S47CreatureClipsLocal
{
 TAutoConsoleVariable<int32> CvLoopFix(TEXT("s47.alien.ClipLoopFix"),1,TEXT("ROSWELL-SNEAK-20261106-09: 1 the small Roswell's looping clips (its sneak, walk, run and what it stands in) end as they begin: what Tripo's clip leaves over at the seam (a pose that does not meet its first frame: a pop every round; the sneak's was 21 degrees and 11 cm at a foot) is spread over the whole clip, each bone turns as fast leaving the seam as it came into it (eased over the first and last half second: no hitch), and its sneak, which drifts sideways as it goes, has its feet's track put straight ahead as the root goes; 0 the clips as imported. Read on every sample; other bodies' clips are never touched."));
}

bool FS47ClipBank::LoopFixOn(){return S47CreatureClipsLocal::CvLoopFix.GetValueOnGameThread()!=0;}

namespace S47InvasionAnim2Local
{
 TAutoConsoleVariable<int32> CvAnim2(TEXT("s47.invasion.Anim2"),1,TEXT("PLAY-1126-14 (INVASION-ANIM2, 1 Dec 2026): 1 a Tripo body's clips are asked for by package first (no load of a clip asset that is not there), a missing clip falls back to the nearest one the body has (one log line per body and clip), a body with a run clip wears it in a fast chase from .45 of the clip's speed (shorter steps below it; slower: the Pale One its procedural run, the Tall One its walk, as before), and INVASION's skinned figures die by their own fall clip where they have one (the Pale One's and the Nordic's retargeted from the Tall One's), else they crumple (knees, then torso, over 0.6 s) instead of tipping over whole; 0 as before (the Pale One's procedural run and the Tall One's walk in a chase, the 90 degree tip, the retargeted clips unused)."));
}
bool S47InvasionAnim2::On(){return S47InvasionAnim2Local::CvAnim2.GetValueOnAnyThread()!=0;}

namespace
{
 double ClipEase(double V) { V=FMath::Clamp(V,0.,1.);return V*V*(3.-2.*V); }
 double ClipFollow(double A,double B,double Dt,double Rate) { return FMath::Lerp(A,B,1.-FMath::Exp(-Rate*Dt)); }
 constexpr double FadeSeconds=.3;
 const TCHAR* const ClipFile[int32(ES47Clip::Num)]={TEXT("idle"),TEXT("walk"),TEXT("climb"),TEXT("jump_down"),TEXT("angry"),TEXT("frustrated"),TEXT("sneak"),TEXT("listen"),TEXT("run"),TEXT("fall"),TEXT("afraid"),TEXT("observe"),TEXT("look_around"),TEXT("relax"),TEXT("shh"),TEXT("sit"),TEXT("jump"),TEXT("freeze")};
}

TSharedPtr<FS47ClipBank> FS47ClipBank::For(const USkeletalMesh* Mesh,const FS47TripoCreature& Creature,const TCHAR* Prefix,const TCHAR* PreferPrefix,const TArray<FString>* Prefer)
{
 const USkeleton* Skeleton=Mesh?Mesh->GetSkeleton():nullptr;
 if(!Skeleton)return nullptr;
 // One per mesh for as long as anything wears it.
 static TMap<const USkeletalMesh*,TWeakPtr<FS47ClipBank>> Live;
 if(const TWeakPtr<FS47ClipBank>* Found=Live.Find(Mesh))if(TSharedPtr<FS47ClipBank> Same=Found->Pin())return Same;
 TSharedPtr<FS47ClipBank> Bank=MakeShared<FS47ClipBank>();
 Bank->Rest=Creature.Rest;Bank->Parents=Creature.Parents;Bank->Names=Creature.Names;
 Bank->BankPrefix=Prefix?Prefix:TEXT("");Bank->SaidNearest.Init(false,int32(ES47Clip::Num));
 // ROSWELL-SNEAK-20261106-09: the small one's loops are mended (s47.alien.ClipLoopFix); every other body's clips as they are.
 Bank->bMendLoops=Prefix&&FCString::Strcmp(Prefix,S47KindBody::RoswellClips)==0;
 const FReferenceSkeleton& Ref=Skeleton->GetReferenceSkeleton();
 for(const FName& Name:Creature.Names)Bank->SkeletonIndex.Add(Ref.FindBoneIndex(Name));
 Bank->PelvisBone=Creature.Names.IndexOfByKey(FName(TEXT("pelvis")));
 if(Bank->PelvisBone<0)return nullptr;
 {
  FTransform At=FTransform::Identity;
  for(int32 B=Bank->PelvisBone;B>=0;B=Creature.Parents[B])At=At*Creature.Rest[B];
  Bank->RestPelvis=At.GetLocation();
 }
 int32 Count=0;
 FString Missing,Preferred;
 for(int32 I=0;I<int32(ES47Clip::Num);++I)
 {
  const FString Path=FString::Printf(TEXT("%s%s.%s"),Prefix,ClipFile[I],*(FPaths::GetBaseFilename(Prefix)+ClipFile[I]));
  UAnimSequence* Seq=nullptr;
  if(PreferPrefix&&Prefer&&Prefer->Contains(ClipFile[I]))
  {
   const FString Try=FString::Printf(TEXT("%s%s.%s"),PreferPrefix,ClipFile[I],*(FPaths::GetBaseFilename(PreferPrefix)+ClipFile[I]));
   Seq=LoadObject<UAnimSequence>(nullptr,*Try,nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(Seq&&(Seq->GetSkeleton()!=Skeleton||Seq->GetPlayLength()<=.01f))Seq=nullptr;
   if(Seq)Preferred+=FString(ClipFile[I])+TEXT(" ");
  }
  // PLAY-1126-14 (s47.invasion.Anim2): a clip this body was never given is not loaded at all, only looked up by its package
  if(!Seq&&S47InvasionAnim2::On()&&!FPackageName::DoesPackageExist(FString::Printf(TEXT("%s%s"),Prefix,ClipFile[I]))){Missing+=FString(ClipFile[I])+TEXT(" ");continue;}
  if(!Seq)Seq=LoadObject<UAnimSequence>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(!Seq||Seq->GetSkeleton()!=Skeleton||Seq->GetPlayLength()<=.01f){Missing+=FString(ClipFile[I])+TEXT(" ");continue;}
  FClip& Clip=Bank->Clips[I];
  Clip.Seq=TStrongObjectPtr<UAnimSequence>(Seq);Clip.Length=Seq->GetPlayLength();
  Clip.Frames=FMath::Max(2,FMath::RoundToInt(Clip.Length*Rate)+1);
  Clip.Rows.SetNumUninitialized(Clip.Frames*Bank->Rest.Num());
  Clip.Filled.Init(false,Clip.Frames);
  ++Count;
 }
 if(!Bank->Has(Bank->Standing())||!Bank->Has(ES47Clip::Walk))
 {
  UE_LOG(LogTemp,Display,TEXT("S47: creature clips: no walk and nothing to stand in under %s, the body keeps its procedural motions (%d found)"),Prefix,Count);
  return nullptr;
 }
 for(const ES47Clip Gait:{ES47Clip::Walk,ES47Clip::Sneak,ES47Clip::Run})Bank->ReadGait(Gait);
 // ROSWELL-SNEAK-20261106-09: a mended bank's loop seams are read here, whatever s47.alien.ClipLoopFix says now, not on each clip's
 // first sample: PelvisMeanZ (which adds the seam's rise) is then the same before the sneak has played as after, and the hips of
 // one standing do not step on the frame it first sneaks.
 if(Bank->bMendLoops)for(int32 I=0;I<int32(ES47Clip::Num);++I)
 {
  FClip& C=Bank->Clips[I];
  if(Bank->Has(ES47Clip(I))&&Bank->Loops(ES47Clip(I))&&C.Frames>2&&!C.bSeamRead)Bank->ReadSeam(C);
 }
 Live.Add(Mesh,Bank);
 UE_LOG(LogTemp,Display,TEXT("S47: creature clips: %d under %s, walk %.2f m/s, sneak %.2f m/s, run %.2f m/s, not found: %s, from %s: %s"),Count,Prefix,Bank->GaitSpeedMps(ES47Clip::Walk),Bank->GaitSpeedMps(ES47Clip::Sneak),Bank->GaitSpeedMps(ES47Clip::Run),*Missing,PreferPrefix?PreferPrefix:TEXT("-"),*Preferred);
 return Bank;
}

const TCHAR* FS47ClipBank::FileOf(ES47Clip Clip){return Clip<ES47Clip::Num?ClipFile[int32(Clip)]:nullptr;}
bool FS47ClipBank::Has(ES47Clip Clip) const{return Clip<ES47Clip::Num&&Clips[int32(Clip)].Seq.IsValid();}

ES47Clip FS47ClipBank::NearestOf(ES47Clip Clip,TFunctionRef<bool(ES47Clip)> HasClip,ES47Clip StandIn)
{
 if(Clip>=ES47Clip::Num||HasClip(Clip))return Clip;
 // the nearest kin first; what it stands in is always there (For refuses a bank without it)
 ES47Clip Kin[3]={ES47Clip::Num,ES47Clip::Num,ES47Clip::Num};
 switch(Clip)
 {
 case ES47Clip::Run:case ES47Clip::Sneak:Kin[0]=ES47Clip::Walk;break;
 case ES47Clip::Observe:case ES47Clip::Freeze:Kin[0]=ES47Clip::LookAround;Kin[1]=ES47Clip::Listen;Kin[2]=StandIn;break;
 case ES47Clip::Listen:case ES47Clip::LookAround:case ES47Clip::Relax:case ES47Clip::Idle:Kin[0]=ES47Clip::Listen;Kin[1]=StandIn;break;
 case ES47Clip::Frustrated:Kin[0]=ES47Clip::Angry;break;
 default:break; // a climb, a jump, a fall, a fright, a sit, anger (frustration loops and never ends as an act): nothing stands in
 }
 for(const ES47Clip K:Kin)if(K<ES47Clip::Num&&HasClip(K))return K;
 return ES47Clip::Num;
}

ES47Clip FS47ClipBank::AskFor(ES47Clip Want,bool bNearest,TFunctionRef<bool(ES47Clip)> HasClip,ES47Clip StandIn)
{
 return bNearest?NearestOf(Want,HasClip,StandIn):Want;
}

ES47Clip FS47ClipBank::Nearest(ES47Clip Clip) const
{
 if(Clip>=ES47Clip::Num||Has(Clip))return Clip;
 const ES47Clip Got=NearestOf(Clip,[this](ES47Clip K){return Has(K);},Standing());
 if(SaidNearest.Num()==int32(ES47Clip::Num)&&!SaidNearest[int32(Clip)])
 {
  SaidNearest[int32(Clip)]=true;
  UE_LOG(LogTemp,Display,TEXT("S47: creature clips: %s has no %s, %s%s (s47.invasion.Anim2)"),*BankPrefix,ClipFile[int32(Clip)],Got<ES47Clip::Num?TEXT("wears its "):TEXT("wears nothing in its place"),Got<ES47Clip::Num?ClipFile[int32(Got)]:TEXT(""));
 }
 return Got;
}
double FS47ClipBank::Seconds(ES47Clip Clip) const{return Has(Clip)?Clips[int32(Clip)].Length:0.;}

const FS47ClipBank::FRow* FS47ClipBank::RowsAt(FClip& Clip,int32 Frame)
{
 Frame=FMath::Clamp(Frame,0,Clip.Frames-1);
 const int32 Bones=Rest.Num();
 FRow* Rows=Clip.Rows.GetData()+Frame*Bones;
 if(!Clip.Filled[Frame])
 {
  const FAnimExtractContext At(FMath::Min(double(Frame)/Rate,Clip.Length),false,FDeltaTimeRecord(),false);
  for(int32 B=0;B<Bones;++B)
  {
   // A track the compression dropped equals the rest pose; it writes nothing, so start from that.
   FTransform Atom=Rest[B];
   if(SkeletonIndex[B]!=INDEX_NONE)Clip.Seq->GetBoneTransform(Atom,FSkeletonPoseBoneIndex(SkeletonIndex[B]),At,false);
   Rows[B].Q=FQuat4f(Atom.GetRotation().GetNormalized());Rows[B].T=FVector3f(Atom.GetTranslation());
  }
  Clip.Filled[Frame]=true;
 }
 return Rows;
}

void FS47ClipBank::Sample(ES47Clip Clip,double Time,TArray<FTransform>& Out)
{
 const int32 Bones=Rest.Num();
 Out.SetNum(Bones);
 if(!Has(Clip)){Out=Rest;return;}
 FClip& C=Clips[int32(Clip)];
 // ROSWELL-SNEAK-20261106-09 (s47.alien.ClipLoopFix): a mended loop ends as it begins, the seam's difference spread over the clip.
 const bool bMend=bMendLoops&&Loops(Clip)&&C.Frames>2&&LoopFixOn();
 if(bMend&&!C.bSeamRead)ReadSeam(C);
 const double Position=FMath::Clamp(Time,0.,C.Length)*Rate;
 const int32 A=FMath::FloorToInt(Position);
 const float Alpha=float(Position-A);
 const float Mend=bMend?float(FMath::Clamp(Position/double(C.Frames-1),0.,1.)):0.f;
 // The turn of speed across the seam, eased in over the first and the last frames of the clip (zero in between).
 const double SpinFrames=FMath::Min(12.,(C.Frames-1)/4.);
 const auto SeamEase=[SpinFrames](double X){return X>=0&&X<SpinFrames?X*FMath::Square(1.-X/SpinFrames):0.;};
 const float Spin=bMend?float(-.5*(SeamEase(Position)+SeamEase(double(C.Frames-1)-Position))):0.f;
 const FRow* RowA=RowsAt(C,A);
 const FRow* RowB=RowsAt(C,A+1);
 for(int32 B=0;B<Bones;++B)
 {
  // The skin's root holds the file's unit and frame, and a clip's does not: it stands where the skin has it.
  if(Parents[B]<0){Out[B]=Rest[B];continue;}
  FQuat4f Q=FQuat4f::FastLerp(RowA[B].Q,RowB[B].Q,Alpha).GetNormalized();
  FVector3f T=FMath::Lerp(RowA[B].T,RowB[B].T,Alpha);
  if(bMend&&C.Seam.Num()==Bones&&C.SeamSpin.Num()==Bones)
  {
   Q=(FQuat4f::Slerp(FQuat4f::Identity,C.Seam[B].Q,Mend)*Q).GetNormalized();
   if(Spin!=0.f)Q=(FQuat4f::MakeFromRotationVector(C.SeamSpin[B]*Spin)*Q).GetNormalized();
   T+=C.Seam[B].T*Mend;
  }
  Out[B]=FTransform(FQuat(Q),FVector(T));
 }
}

void FS47ClipBank::ReadSeam(FClip& C)
{
 // ROSWELL-SNEAK-20261106-09: what turns and moves each bone from the clip's last frame onto its first, once. The hips' move along
 // the ground is the clip's travel (Travel): only their rise or fall is mended.
 C.bSeamRead=true;
 const int32 Bones=Rest.Num();
 C.Seam.SetNum(Bones);
 const FRow* First=RowsAt(C,0);
 const FRow* Last=RowsAt(C,C.Frames-1);
 for(int32 B=0;B<Bones;++B)
 {
  FQuat4f Q=(First[B].Q*Last[B].Q.Inverse()).GetNormalized();
  if(Q.W<0)Q=FQuat4f(-Q.X,-Q.Y,-Q.Z,-Q.W);
  C.Seam[B].Q=Q;C.Seam[B].T=First[B].T-Last[B].T;
 }
 // Each bone's turn over the first frame and over the last, both with the seam's difference spread in: the difference between them is
 // eased out at both ends (Sample), so that the clip turns as fast leaving the seam as it came into it.
 C.SeamSpin.SetNum(Bones);
 const FRow* Second=RowsAt(C,1);
 const FRow* BeforeLast=RowsAt(C,C.Frames-2);
 const float Step=1.f/float(C.Frames-1);
 const auto Turn=[](const FQuat4f& From,const FQuat4f& To){FQuat4f D=(To*From.Inverse()).GetNormalized();if(D.W<0)D=FQuat4f(-D.X,-D.Y,-D.Z,-D.W);return D.ToRotationVector();};
 for(int32 B=0;B<Bones;++B)
 {
  const FQuat4f& Q=C.Seam[B].Q;
  const FQuat4f A0=First[B].Q,A1=FQuat4f::Slerp(FQuat4f::Identity,Q,Step)*Second[B].Q;
  const FQuat4f Z0=FQuat4f::Slerp(FQuat4f::Identity,Q,1.f-Step)*BeforeLast[B].Q,Z1=Q*Last[B].Q;
  C.SeamSpin[B]=Turn(A0,A1)-Turn(Z0,Z1);
 }
 C.SeamDz=0;
 if(PelvisBone>=0)
 {
  FTransform Parent=FTransform::Identity;
  for(int32 B=Parents[PelvisBone];B>=0;B=Parents[B])Parent=Parent*Rest[B];
  const FVector Up=Parent.TransformVector(FVector(C.Seam[PelvisBone].T));
  C.SeamDz=Up.Z;
  C.Seam[PelvisBone].T=FVector3f(Parent.InverseTransformVector(FVector(0,0,Up.Z)));
 }
 double WorstDeg=0;FName Worst;
 for(int32 B=0;B<Bones;++B)
 {
  const double Deg=FMath::RadiansToDegrees(2.*FMath::Acos(FMath::Clamp(double(C.Seam[B].Q.W),-1.,1.)));
  if(Deg>WorstDeg){WorstDeg=Deg;Worst=Names[B];}
 }
 UE_LOG(LogTemp,Display,TEXT("S47: creature clips: %s mended at its seam: hips %.2f cm up, most turned %s %.2f deg, spread over %.2f s"),
  C.Seq.IsValid()?*C.Seq->GetName():TEXT("?"),C.SeamDz,*Worst.ToString(),WorstDeg,C.Length);
}

FVector FS47ClipBank::BoneAt(FClip& Clip,int32 Frame,int32 Bone)
{
 const FRow* Rows=RowsAt(Clip,Frame);
 FTransform World=FTransform::Identity;
 for(int32 B=Bone;B>=0;B=Parents[B])World=World*(Parents[B]<0?Rest[B]:FTransform(FQuat(Rows[B].Q),FVector(Rows[B].T)));
 return World.GetLocation();
}

FVector FS47ClipBank::Travel(ES47Clip Clip)
{
 if(!Has(Clip)||PelvisBone<0)return FVector::ZeroVector;
 FClip& C=Clips[int32(Clip)];
 FVector D=BoneAt(C,C.Frames-1,PelvisBone)-BoneAt(C,0,PelvisBone);
 D.Z=0;
 return D;
}

FVector FS47ClipBank::StartOffset(ES47Clip Clip)
{
 if(!Has(Clip)||PelvisBone<0)return FVector::ZeroVector;
 FVector D=BoneAt(Clips[int32(Clip)],0,PelvisBone)-RestPelvis;
 D.Z=0;
 return D;
}

void FS47ClipBank::ReadGait(ES47Clip Which)
{
 if(!Has(Which))return;
 FClip& C=Clips[int32(Which)];
 C.Cycle=Travel(Which).Size();
 const double Speed=C.Cycle/FMath::Max(.01,C.Length);
 // ROSWELL-SNEAK-20261106-09: the hips' height on average over the gait (FS47ClipFear flattens its rise and fall towards it).
 C.PelvisMeanZ=0;
 for(int32 F=0;F<C.Frames;++F)C.PelvisMeanZ+=BoneAt(C,F,PelvisBone).Z/C.Frames;
 const int32 FootBone[2]={Names.IndexOfByKey(FName(TEXT("foot_l"))),Names.IndexOfByKey(FName(TEXT("foot_r")))};
 for(int32 S=0;S<2;++S)
 {
  C.Stance[S].Init(false,C.Frames);
  if(FootBone[S]<0)continue;
  // The clip goes across the ground, so a foot on the ground is what stands still in the clip's own space and is low.
  TArray<FVector> At;At.Reserve(C.Frames);
  double Lowest=DBL_MAX;
  for(int32 F=0;F<C.Frames;++F){At.Add(BoneAt(C,F,FootBone[S]));Lowest=FMath::Min(Lowest,At.Last().Z);}
  for(int32 F=0;F<C.Frames;++F)
  {
   const FVector Move=At[FMath::Min(F+1,C.Frames-1)]-At[FMath::Max(F-1,0)];
   const double FootSpeed=FVector(Move.X,Move.Y,0).Size()*Rate/2.;
   C.Stance[S][F]=FootSpeed<Speed*.3&&At[F].Z<Lowest+C.Cycle*.04;
  }
 }
}

double FS47ClipBank::GaitCycleCm(ES47Clip Clip) const{return Has(Clip)?Clips[int32(Clip)].Cycle:0.;}
double FS47ClipBank::PelvisMeanZ(ES47Clip Clip) const
{
 if(!Has(Clip))return RestPelvis.Z;
 const FClip& C=Clips[int32(Clip)];
 if(!IsGait(Clip))return RestPelvis.Z;
 // A mended loop's hips are lifted by SeamDz times how far into the clip: half of it on average.
 return C.PelvisMeanZ+(bMendLoops&&C.bSeamRead&&LoopFixOn()?C.SeamDz*.5:0.);
}
double FS47ClipBank::GaitSpeedMps(ES47Clip Clip) const{return Has(Clip)?Clips[int32(Clip)].Cycle/FMath::Max(.01,Clips[int32(Clip)].Length)/100.:0.;}

bool FS47ClipBank::GaitStance(ES47Clip Clip,int32 Foot,double U) const
{
 if(!Has(Clip)||Foot<0||Foot>1)return false;
 const TArray<bool>& Row=Clips[int32(Clip)].Stance[Foot];
 if(Row.IsEmpty())return false;
 return Row[FMath::Clamp(FMath::FloorToInt(FMath::Frac(U)*(Row.Num()-1)),0,Row.Num()-1)];
}

void FS47ClipMotion::FadeFromShown(const UPoseableMeshComponent* Mesh)
{
 if(Mesh){FadeFrom=Mesh->BoneSpaceTransforms;FadeLeft=FadeSeconds;}
}

FVector FS47ClipMotion::ActRootVelocity(FS47ClipBank& Bank) const
{
 if(!CarriesRoot(Now)||bActDone||!Bank.Has(Now))return FVector::ZeroVector;
 return Bank.Travel(Now)/FMath::Max(.01,Bank.Seconds(Now));
}

void FS47ClipMotion::Apply(FS47TripoCreature& R,FS47ClipBank& Bank,const FS47ClipPose& In,FS47PaleContacts& Out)
{
 auto* C=R.Mesh.Get();
 if(!C||R.Rest.Num()!=R.Parents.Num()||R.Rest.Num()!=R.Names.Num())return;
 const auto Bone=[&](const TCHAR* N){return R.Names.IndexOfByKey(FName(N));};
 const int32 Hip[2]={Bone(TEXT("thigh_l")),Bone(TEXT("thigh_r"))},Knee[2]={Bone(TEXT("calf_l")),Bone(TEXT("calf_r"))},Ankle[2]={Bone(TEXT("foot_l")),Bone(TEXT("foot_r"))};
 const int32 Pelvis=Bone(TEXT("pelvis")),HeadBone=Bone(TEXT("head")),Neck=Bone(TEXT("neck_01"));
 for(const int32 Needed:{Hip[0],Hip[1],Knee[0],Knee[1],Ankle[0],Ankle[1],Pelvis,HeadBone})if(Needed<0)return;
 Out.bValid=true;
 C->SetVisibility(In.bVisible,true);
 if(!In.bVisible){*this=FS47ClipMotion();return;}
 if(!FMath::IsFinite(In.Clock)||!FMath::IsFinite(In.HeadYaw)){Out.bValid=false;return;}
 const FTransform World=C->GetComponentTransform();const FVector Root=World.GetLocation();
 const double Elapsed=bInit?In.Clock-LastClock:0;
 FVector Delta=bInit?Root-LastRoot:FVector::ZeroVector;Delta.Z=0;
 if(bInit&&(Elapsed<0||Elapsed>.5||Delta.Size()>150)){*this=FS47ClipMotion();Delta=FVector::ZeroVector;}
 if(bInit&&Elapsed<=0)return; // a held pose takes no step and no time
 const double Dt=bInit?FMath::Min(Elapsed,.1):0;
 const double Moved=Delta.Size();
 StillFor=Dt>0&&Moved/Dt>4.?0.:StillFor+Dt;
 const bool bWalking=bInit&&StillFor<.15;
 LastClock=In.Clock;LastRoot=Root;

 // What to play, faded from what the last frame showed.
 // PLAY-1126-14 (s47.invasion.Anim2): a clip it does not have is worn as its nearest kin (FS47ClipBank::Nearest)
 // (F2: an INVASION figure's request only; every other owner exactly as before)
 const bool bAnim2=In.bInvasion&&S47InvasionAnim2::On();
 const ES47Clip AskStand=bAnim2?Bank.Nearest(In.Stand):In.Stand;
 const ES47Clip AskMove=bAnim2?Bank.Nearest(In.Move):In.Move;
 const ES47Clip AskAct=bAnim2?Bank.Nearest(In.Act):In.Act;
 const ES47Clip Stand=AskStand<ES47Clip::Num&&Bank.Has(AskStand)?AskStand:Bank.Standing();
 const ES47Clip Gait=AskMove<ES47Clip::Num&&Bank.Has(AskMove)?AskMove:ES47Clip::Walk;
 const ES47Clip Want=AskAct<ES47Clip::Num&&Bank.Has(AskAct)?AskAct:bWalking?Gait:Stand;
 if(Want!=Now)
 {
  if(bInit&&C->BoneSpaceTransforms.Num()==R.Rest.Num()){FadeFrom=C->BoneSpaceTransforms;FadeLeft=FadeSeconds;}
  Now=Want;ClipTime=0;bActDone=false;
 }
 const bool bGait=Bank.IsGait(Now);
 const double Length=Bank.Seconds(Now);
 const FVector Forward=World.TransformVectorNoScale(FVector::YAxisVector);
 // ROSWELL-SNEAK-20261106-09 (FS47ClipFear): afraid in its sneak and in what it stands in between its steps; a walk, a run and an
 // act stay as their clips are. Its steps, shorter, go quicker over the same ground; a fright: a flinch, quick to come and slow to go.
 const bool bSneak=Now==ES47Clip::Sneak;
 const double FearWant=(bSneak||Now==Stand)?FMath::Clamp(In.Fear.Weight,0.,1.):0.;
 FearShown=bInit?ClipFollow(FearShown,FearWant,Dt,4.):FearWant;
 double Stride=bSneak?FMath::Lerp(1.,FMath::Clamp(In.Fear.Stride,.35,1.),FearShown):1.;
 // PLAY-1126-14: a run below its clip's speed takes shorter steps at the clip's own beat (not a slow-motion bound)
 if(bAnim2&&Now==ES47Clip::Run)Stride=FMath::Clamp(In.RunStride,.45,1.);
 const double Since=In.Fear.StartleAge;
 const double Flinch=FearShown>.001&&FMath::IsFinite(Since)&&Since>=0&&Since<3.?
  (Since<.07?Since/.07:FMath::Exp(-(Since-.07)/.45))*(In.Fear.bStartleLamp?1.:.55)*FMath::Min(1.,FearShown*2.):0.;
 double Time=0;
 if(bGait)
 {
  // The phase is how far the root has gone, in whichever direction it has gone, so a slower walk is a slower clip.
  const double Way=FVector::DotProduct(Delta,Forward)>=0?1.:-1.;
  GaitU=FMath::Frac(GaitU+Way*Moved/FMath::Max(1.,Bank.GaitCycleCm(Now)*Stride));
  Time=GaitU*Length;
 }
 else
 {
  // ROSWELL-SNEAK-20261106-09: frozen with fright, what it stands in holds still where it is.
  if(!(In.Fear.bFreeze&&FearShown>.5&&Now==Stand))ClipTime+=Dt;
  if(Now==Stand||Now==ES47Clip::Frustrated)Time=FMath::Fmod(ClipTime,FMath::Max(.01,Length));
  else{Time=FMath::Min(ClipTime,Length);bActDone=ClipTime>=Length;}
 }
 // The angry clip stamps forward across the ground, and its acts here keep the body on the spot: it stands, and only its
 // back, arms and head are angry.
 const bool bUpperOnly=Now==ES47Clip::Angry;
 const ES47Clip Base=bUpperOnly?Stand:Now;
 const double BaseLength=Bank.Seconds(Base);
 const double BaseTime=bUpperOnly?FMath::Fmod(ClipTime,FMath::Max(.01,BaseLength)):Time;
 Bank.Sample(Base,BaseTime,Local);
 const int32 Spine=Bone(TEXT("spine_01"));
 if(bUpperOnly&&Spine>=0)
 {
  Bank.Sample(Now,Time,UpperWork);
  for(int32 I=0;I<Local.Num();++I)for(int32 Up=I;Up>=0;Up=R.Parents[Up])if(Up==Spine){Local[I]=UpperWork[I];break;}
 }
 // Into component space, with the clip's travel taken out in a straight line: root and pose together give the clip's own path.
 // (RIG-NORDIC-COSMIC-20261122: in the kept working pose, element by element: no allocation once it has its size)
 TArray<FTransform>& P=PoseWork;
 P.SetNum(Local.Num(),EAllowShrinking::No);
 for(int32 I=0;I<P.Num();++I)P[I]=Local[I];
 for(int32 I=0;I<P.Num();++I)if(R.Parents[I]>=0)P[I]=P[I]*P[R.Parents[I]];
 const auto Below=[&](int32 I,int32 A){if(A<0)return false;for(int32 K=I;K>=0;K=R.Parents[K])if(K==A)return true;return false;};
 const FVector Progress=Bank.StartOffset(Base)+(BaseLength>0?Bank.Travel(Base)*(BaseTime/BaseLength):FVector::ZeroVector);
 for(int32 I=0;I<P.Num();++I)if(Below(I,Pelvis))P[I].AddToTranslation(-Progress);

 const auto Rotate=[&](int32 A,const FQuat& Q)
 {
  if(A<0)return;const FVector Pivot=P[A].GetLocation();
  for(int32 I=0;I<P.Num();++I)if(Below(I,A)){P[I].SetLocation(Pivot+Q.RotateVector(P[I].GetLocation()-Pivot));P[I].SetRotation((Q*P[I].GetRotation()).GetNormalized());}
 };
 const auto Aim=[&](int32 A,int32 B,const FVector& Target)
 {
  const FVector From=(P[B].GetLocation()-P[A].GetLocation()).GetSafeNormal(),To=(Target-P[A].GetLocation()).GetSafeNormal();
  if(!From.IsNearlyZero()&&!To.IsNearlyZero())Rotate(A,FQuat::FindBetweenNormals(From,To));
 };

 // ROSWELL-SNEAK-20261106-09: where the clip has the feet, before the body is moved over them. Afraid, it keeps low and level (the
 // knees bend, the feet stay where they are); short steps take the feet's reach fore and aft of the hips in; and the small one's sneak,
 // which drifts sideways as it goes (s47.alien.ClipLoopFix), has its feet's track put straight ahead, the way the root goes.
 FVector ClipFoot[2]={P[Ankle[0]].GetLocation(),P[Ankle[1]].GetLocation()};
 bool bReshaped=false;
 {
  const FVector Hips=P[Pelvis].GetLocation();
  if(bGait&&Bank.bMendLoops&&FS47ClipBank::LoopFixOn())
  {
   const FVector Drift=Bank.Travel(Base);
   if(FMath::Abs(Drift.Y)>1.&&FMath::Abs(Drift.X)>.02*FMath::Abs(Drift.Y))
   {
    const double Skew=Drift.X/Drift.Y;
    for(FVector& Sole:ClipFoot)Sole.X-=(Sole.Y-Hips.Y)*Skew;
    bReshaped=true;
   }
  }
  if(Stride<.999)
  {
   for(FVector& Sole:ClipFoot)Sole.Y=Hips.Y+(Sole.Y-Hips.Y)*Stride;
   bReshaped=true;
  }
  if(FearShown>.001||Flinch>.001)
  {
   // The sneak's rise and fall flattened towards its average; standing, no higher than it sneaks; then lower, and a flinch ducks.
   double Level=Hips.Z;
   if(bSneak)Level=FMath::Lerp(Hips.Z,Bank.PelvisMeanZ(Base),FMath::Clamp(In.Fear.Flatten,0.,1.));
   else if(Base==Stand&&Bank.Has(ES47Clip::Sneak))Level=FMath::Min(Hips.Z,Bank.PelvisMeanZ(ES47Clip::Sneak));
   const double Drop=FearShown*(Level-Hips.Z-FMath::Clamp(In.Fear.LowCm,0.,15.))-Flinch*7.;
   if(FMath::Abs(Drop)>.01)
   {
    for(int32 I=0;I<P.Num();++I)if(Below(I,Pelvis))P[I].AddToTranslation(FVector(0,0,Drop));
    bReshaped=true;
   }
  }
 }

 // Feet: on the ground in the walk they stay where they landed, whatever the root does, and let go softly.
 // (RIG-NORDIC-COSMIC-20261122: what the lines look past is gathered only on a frame that casts one, a foot coming down: a body with
 // more than a few parts under its parent, as the Cosmic one with its stars, would otherwise fill the query's list every frame.)
 FCollisionQueryParams Query(SCENE_QUERY_STAT(S47ClipFootPlant),true);
 bool bQuery=false;
 const auto Grounded=[&](FVector At)
 {
  if(!bQuery)
  {
   bQuery=true;NearWork.Reset();
   if(USceneComponent* Parent=C->GetAttachParent()){Parent->GetChildrenComponents(true,NearWork);if(auto* Primitive=Cast<UPrimitiveComponent>(Parent))Query.AddIgnoredComponent(Primitive);}
   for(auto* Child:NearWork)if(auto* Primitive=Cast<UPrimitiveComponent>(Child))Query.AddIgnoredComponent(Primitive);
   Query.AddIgnoredComponent(C);
  }
  FHitResult Hit;
  if(C->GetWorld()&&C->GetWorld()->LineTraceSingleByChannel(Hit,FVector(At.X,At.Y,Root.Z+25),FVector(At.X,At.Y,Root.Z-35),ECC_Visibility,Query)&&FMath::Abs(Hit.ImpactPoint.Z-Root.Z)<=18)
   At.Z+=Hit.ImpactPoint.Z-Root.Z;
  return At;
 };
 const FQuat BodyQ=World.GetRotation();
 for(int32 S=0;S<2;++S)
 {
  const FVector Clip=World.TransformPosition(ClipFoot[S]);
  const FQuat ClipQ=P[Ankle[S]].GetRotation();
  // Lengths as this pose has them, in component centimetres: a bone's own offset is in the root's scale.
  const double Upper=(P[Knee[S]].GetLocation()-P[Hip[S]].GetLocation()).Size(),Lower=(P[Ankle[S]].GetLocation()-P[Knee[S]].GetLocation()).Size();
  FPlant& Foot=Plants[S];
  FVector Target=Clip;
  FQuat TargetQ=ClipQ;
  bool bBend=false;
  if(Base==Stand)
  {
   // Standing: a foot stays where it is while the body turns and the clip sways, and steps when it has been left behind,
   // one at a time. One coming down from the walk keeps its place; the one in the air fades to the clip's.
   const FQuat WantQ=(BodyQ*ClipQ).GetNormalized();
   if(!Foot.bPlanted){Foot.bPlanted=true;Foot.Anchor=Clip+Foot.Slip;Foot.AnchorQ=WantQ;Foot.StepTime=-1;}
   else if(!Foot.bHasTurn)Foot.AnchorQ=WantQ;
   Foot.bHasTurn=true;
   Foot.Ramp=1;
   const bool bOtherStep=Plants[1-S].StepTime>=0;
   if(Foot.StepTime<0&&!bOtherStep&&((Foot.Anchor-Clip).Size()>(Upper+Lower)*.13||Foot.AnchorQ.AngularDistance(WantQ)>FMath::DegreesToRadians(14.)))
   {Foot.StepTime=0;Foot.StepFrom=Foot.Anchor;Foot.StepFromQ=Foot.AnchorQ;}
   if(Foot.StepTime>=0)
   {
    Foot.StepTime+=Dt;
    const double U=ClipEase(Foot.StepTime/.26);
    const FVector Landing=Grounded(Clip);
    Target=FMath::Lerp(Foot.StepFrom,Landing,U);Target.Z+=FMath::Sin(U*PI)*(Upper+Lower)*.035;
    TargetQ=FQuat::Slerp(Foot.StepFromQ,WantQ,U);
    if(Foot.StepTime>=.26){Foot.Anchor=Landing;Foot.AnchorQ=WantQ;Foot.StepTime=-1;Target=Landing;TargetQ=WantQ;if(S==0)Out.bLeft=true;else Out.bRight=true;}
   }
   else{Target=Foot.Anchor;TargetQ=Foot.AnchorQ;}
   TargetQ=(BodyQ.Inverse()*TargetQ).GetNormalized();
   Foot.Slip=Target-Clip;
   bBend=true;
  }
  else if(bGait&&bWalking&&Bank.GaitStance(Now,S,GaitU))
  {
   if(!Foot.bPlanted||Foot.StepTime>=0)
   {
    Foot.bPlanted=true;Foot.StepTime=-1;Foot.Anchor=Grounded(Clip);Foot.Ramp=0;
    if(S==0)Out.bLeft=true;else Out.bRight=true;
   }
   Foot.bHasTurn=false;
   Foot.Ramp=FMath::Min(1.,Foot.Ramp+Dt/.08);
   Target=FMath::Lerp(Clip+Foot.Slip,Foot.Anchor,ClipEase(Foot.Ramp));
   // Too far behind to stay down: it lets go and catches up with the clip.
   if((Foot.Anchor-World.TransformPosition(P[Hip[S]].GetLocation())).Size()>(Upper+Lower)*1.02){Foot.bPlanted=false;Target=Clip+Foot.Slip;}
   Foot.Slip=Target-Clip;
   bBend=true;
  }
  else
  {
   Foot.bPlanted=false;Foot.StepTime=-1;
   Foot.Slip*=FMath::Exp(-Dt/.12);
   Target=Clip+Foot.Slip;
   // (ROSWELL-SNEAK-20261106-09: a foot in the air too, where the body was moved over it)
   bBend=bReshaped||Foot.Slip.SizeSquared()>.01;
  }
  Out.AtUE[S]=Target;
  if(!bBend)continue;
  const FVector TargetCS=World.InverseTransformPosition(Target);
  const FVector Start=P[Hip[S]].GetLocation(),ToFoot=TargetCS-Start;
  const FVector Along=ToFoot.IsNearlyZero()?FVector(0,0,-1):ToFoot.GetSafeNormal();
  const double Reach=FMath::Clamp(ToFoot.Size(),FMath::Abs(Upper-Lower)+.01,Upper+Lower-.01);
  const FVector Middle=(P[Hip[S]].GetLocation()+P[Ankle[S]].GetLocation())*.5;
  const FVector Prefer=(P[Knee[S]].GetLocation()-Middle).GetSafeNormal()+FVector::YAxisVector*.25;
  FVector Bend=(Prefer-Along*FVector::DotProduct(Prefer,Along)).GetSafeNormal();
  if(Bend.IsNearlyZero())Bend=FVector::YAxisVector;
  const double Along0=(Upper*Upper-Lower*Lower+Reach*Reach)/(2*Reach);
  const FVector Bent=Start+Along*Along0+Bend*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along0*Along0));
  Aim(Hip[S],Knee[S],Bent);Aim(Knee[S],Ankle[S],Start+Along*Reach);
  // The whole foot as asked, not as the leg left it.
  Rotate(Ankle[S],(TargetQ*P[Ankle[S]].GetRotation().Inverse()).GetNormalized());
 }

 // ROSWELL-SNEAK-20261106-09: afraid, its back rounds and its shoulders come up, its hands are drawn in to its belly with the elbows
 // in; a flinch ducks and hunches it more and brings the hands up to its chest; frozen, it trembles and breathes quick and shallow.
 // The head is kept up out of the hunch to look.
 if(FearShown>.001||Flinch>.001)
 {
  const int32 Spine2=Bone(TEXT("spine_02")),Chest=Bone(TEXT("spine_03"));
  const double Hunch=FearShown*7.+Flinch*12.;
  if(Spine2>=0)Rotate(Spine2,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-Hunch)));
  const bool bStill=In.Fear.bFreeze&&Now==Stand;
  const double Breath=FearShown*(bStill?1.6:.8)*FMath::Sin(In.Clock*2.*PI*(bStill?1.9:1.3));
  const double Shake=bStill?FearShown*.9*FMath::Sin(In.Clock*2.*PI*9.7):0.;
  if(Chest>=0)
  {
   Rotate(Chest,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-Breath)));
   if(bStill)Rotate(Chest,FQuat(FVector::YAxisVector,FMath::DegreesToRadians(Shake)));
  }
  for(int32 S=0;S<2&&Chest>=0;++S)
  {
   const int32 Clav=Bone(S==0?TEXT("clavicle_l"):TEXT("clavicle_r")),Arm=Bone(S==0?TEXT("upperarm_l"):TEXT("upperarm_r"));
   const int32 Elbow=Bone(S==0?TEXT("lowerarm_l"):TEXT("lowerarm_r")),Hand=Bone(S==0?TEXT("hand_l"):TEXT("hand_r"));
   if(Arm<0||Elbow<0||Hand<0)continue;
   if(Clav>=0)Aim(Clav,Arm,P[Arm].GetLocation()+FVector(0,1.2,2.)*(FearShown+Flinch*1.5));
   const double Draw=FMath::Clamp(FearShown*FMath::Clamp(In.Fear.Hands,0.,1.)+Flinch*.8,0.,1.);
   if(Draw<.001)continue;
   // Anatomical outward from this mesh, not from the bone's name (the FBX conversion mirrors X).
   const double Side=FMath::Sign(P[Arm].GetLocation().X-P[Chest].GetLocation().X);
   const FVector Belly=FMath::Lerp(P[Pelvis].GetLocation(),P[Chest].GetLocation(),.45)+FVector(Side*7.,11.,0)+FVector(0,2.,14.)*Flinch;
   const FVector Shoulder=P[Arm].GetLocation(),Wrist=P[Hand].GetLocation();
   const FVector HandWant=FMath::Lerp(Wrist,Belly,Draw);
   const double ArmUpper=(P[Elbow].GetLocation()-Shoulder).Size(),ArmLower=(Wrist-P[Elbow].GetLocation()).Size();
   const FVector ToHand=HandWant-Shoulder;
   const FVector Line=ToHand.IsNearlyZero()?FVector(0,0,-1):ToHand.GetSafeNormal();
   const double Span=FMath::Clamp(ToHand.Size(),FMath::Abs(ArmUpper-ArmLower)+.01,ArmUpper+ArmLower-.01);
   // The elbow as the clip bends it, kept in against the ribs: back, down, hardly out.
   const FVector Keep=(P[Elbow].GetLocation()-(Shoulder+Wrist)*.5).GetSafeNormal()+FVector(Side*.15,-.5,-.35);
   FVector Out2=(Keep-Line*FVector::DotProduct(Keep,Line)).GetSafeNormal();
   if(Out2.IsNearlyZero())Out2=FVector(0,-1,0);
   const double Part=(ArmUpper*ArmUpper-ArmLower*ArmLower+Span*Span)/(2*Span);
   const FVector ElbowAt=Shoulder+Line*Part+Out2*FMath::Sqrt(FMath::Max(0.,ArmUpper*ArmUpper-Part*Part));
   Aim(Arm,Elbow,ElbowAt);Aim(Elbow,Hand,Shoulder+Line*Span);
  }
  Rotate(HeadBone,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(Hunch*.75-Flinch*4.+(bStill?Shake*.7:0.))));
 }
 // The head keeps turning to what it looks at, less while an act has its own idea of that; every so often it slowly tips.
 // (ROSWELL-SNEAK-20261106-09: it snaps round to a fresh sound; afraid, it hardly tips its head, which reads as curious, not afraid.)
 const bool bAct=In.Act<ES47Clip::Num;
 LookYaw=ClipFollow(LookYaw,FMath::Clamp(In.HeadYaw,-1.05,1.05),Dt,In.Fear.bSnapLook&&FearShown>.01?26.:8.);
 LookPitch=ClipFollow(LookPitch,FMath::Clamp(In.HeadPitch,-.4,.4),Dt,6.);
 LookWeight=ClipFollow(LookWeight,bAct?.35:1.,Dt,6.);
 const double TipSeed=FMath::FloorToDouble(In.Clock/2.7);
 LookTilt=ClipFollow(LookTilt,14.*(1.-.75*FearShown)*(FMath::Frac(FMath::Sin(TipSeed*12.9898)*43758.5453)-.5),Dt,3.);
 if(Neck>=0)Rotate(Neck,FQuat(FVector::UpVector,LookYaw*LookWeight*.25));
 Rotate(HeadBone,FQuat(FVector::UpVector,LookYaw*LookWeight*(Neck>=0?.75:1.)));
 Rotate(HeadBone,FQuat(FVector::XAxisVector,LookPitch*LookWeight));
 Rotate(HeadBone,FQuat(FVector::YAxisVector,FMath::DegreesToRadians(LookTilt*LookWeight)));

 C->BoneSpaceTransforms.SetNum(P.Num());
 for(int32 I=0;I<P.Num();++I)C->BoneSpaceTransforms[I]=R.Parents[I]<0?P[I]:P[I].GetRelativeTransform(P[R.Parents[I]]);
 if(FadeLeft>0&&FadeFrom.Num()==P.Num())
 {
  FadeLeft=FMath::Max(0.,FadeLeft-Dt);
  const float Weight=float(1.-ClipEase(1.-FadeLeft/FadeSeconds));
  for(int32 I=0;I<P.Num();++I)
  {
   FTransform& To=C->BoneSpaceTransforms[I];const FTransform& From=FadeFrom[I];
   To.SetRotation(FQuat::Slerp(To.GetRotation(),From.GetRotation(),Weight).GetNormalized());
   To.SetTranslation(FMath::Lerp(To.GetTranslation(),From.GetTranslation(),double(Weight)));
  }
 }
 C->MarkRefreshTransformDirty();C->RefreshBoneTransforms();bInit=true;
 if(FadeLeft<=0)for(int32 S=0;S<2;++S)if(Plants[S].bPlanted&&Plants[S].Ramp>=1.&&Plants[S].StepTime<0)
  Out.MaxPlantErrorCm=FMath::Max(Out.MaxPlantErrorCm,(C->GetBoneTransformByName(R.Names[Ankle[S]],EBoneSpaces::WorldSpace).GetLocation()-Plants[S].Anchor).Size());
 Out.RotationUE[0]=Out.RotationUE[1]=BodyQ;
}
