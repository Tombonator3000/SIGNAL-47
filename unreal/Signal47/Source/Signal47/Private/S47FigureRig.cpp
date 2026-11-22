#include "S47FigureRig.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47FigureRig,Log,All);

// RIG-NORDIC-COSMIC-20261122: see the header.
namespace S47FigureRigLocal
{
 TAutoConsoleVariable<int32> CvRig(TEXT("s47.alien.RigNordicCosmic"),1,TEXT("RIG-NORDIC-COSMIC-20261122: 1 Tom's Nordic and Cosmic one as figures in Freeform (the cairn's man, the lights at the playa, the figure on the rise, on foot, in the beam, the far sign, the road's crossing) on their own rig and clips (S47FigureRig.h): idle standing, the body turned to the player in code with the head first, walk or run only where they move while seen; the Cosmic one with its stars on its pelvis and its glow in its own material. Without the rig in a build the static figures as before. 0 the static figures as before. Read each time a figure comes into view."));
 const TCHAR* const Hips=TEXT("pelvis");
 const FName& EmissiveName(){static const FName N(TEXT("EmissiveFactor"));return N;}
 // Once a kind and a reason in the log, so a figure drawn the old way always says why.
 void Say(const FString& Kind,const FString& Why)
 {
  static TSet<FString> Said;
  const FString Key=Kind+TEXT("|")+Why;
  if(Said.Contains(Key))return;
  Said.Add(Key);
  UE_LOG(LogS47FigureRig,Display,TEXT("S47: figure rig %s: %s"),*Kind,*Why);
 }
 // A body turned three's Yaw about up, as the root of a rig: its +X is the body's facing (FS47TripoCreature turns the skin to it).
 FRotator RootTurn(double Yaw){return FRotator(0.,90.-FMath::RadiansToDegrees(Yaw),0.);}
}

bool S47FigureRig::On(){return S47FigureRigLocal::CvRig.GetValueOnGameThread()!=0;}

const TCHAR* S47FigureRig::SkinFor(const FString& Kind)
{
 if(Kind==TEXT("glimpse_nordic"))return S47KindBody::Nordic;
 if(Kind==TEXT("glimpse_cosmic"))return S47KindBody::Cosmic;
 return nullptr;
}

const TCHAR* S47FigureRig::ClipsFor(const FString& Kind)
{
 if(Kind==TEXT("glimpse_nordic"))return S47KindBody::NordicClips;
 if(Kind==TEXT("glimpse_cosmic"))return S47KindBody::CosmicClips;
 return nullptr;
}

const TArray<S47FigureRig::FClipUse>& S47FigureRig::ClipsOf(const FString& Kind)
{
 // As imported (Tools/triponpcs/prepare_pale_one.py BODIES, and the Content listing of /Game/Licensed/TripoNew/Animated): the Nordic's
 // seven are idle, walk, run, look_around, relax, afraid and greet (greet has no place in FS47ClipBank and is not read); the Cosmic
 // one's six are idle, walk, run, look_around, climb and jump_down.
 static const TArray<FClipUse> Nordic={{ES47Clip::Idle,TEXT("idle"),true},{ES47Clip::Walk,TEXT("walk"),true},{ES47Clip::Run,TEXT("run"),true},
  {ES47Clip::LookAround,TEXT("look_around"),false},{ES47Clip::Relax,TEXT("relax"),false},{ES47Clip::Afraid,TEXT("afraid"),false}};
 static const TArray<FClipUse> Cosmic={{ES47Clip::Idle,TEXT("idle"),true},{ES47Clip::Walk,TEXT("walk"),true},{ES47Clip::Run,TEXT("run"),true},
  {ES47Clip::LookAround,TEXT("look_around"),false},{ES47Clip::Climb,TEXT("climb"),false},{ES47Clip::JumpDown,TEXT("jump_down"),false}};
 static const TArray<FClipUse> None;
 return Kind==TEXT("glimpse_nordic")?Nordic:Kind==TEXT("glimpse_cosmic")?Cosmic:None;
}

FString S47FigureRig::ClipPath(const FString& Kind,ES47Clip Clip)
{
 const TCHAR* Prefix=ClipsFor(Kind);const TCHAR* Name=FS47ClipBank::FileOf(Clip);
 if(!Prefix||!Name)return FString();
 return FString::Printf(TEXT("%s%s.%s"),Prefix,Name,*(FPaths::GetBaseFilename(Prefix)+Name));
}

bool S47FigureRig::Wants(const FString& Kind,TFunctionRef<bool(const TCHAR*)> Have)
{
 const TCHAR* Skin=SkinFor(Kind);
 if(!Skin||FParse::Param(FCommandLine::Get(),TEXT("S47TripoNpcsOff")))return false;
 if(!Have(Skin))return false;
 // FS47ClipBank::For wants something to stand in and a walk, or the body keeps its procedural motions (not these figures').
 const FString Idle=ClipPath(Kind,ES47Clip::Idle),Walk=ClipPath(Kind,ES47Clip::Walk);
 return Have(*Idle)&&Have(*Walk);
}

double S47FigureRig::TurnToward(double Body,double Target,double Dt,double DegPerSec)
{
 if(!FMath::IsFinite(Body))Body=FMath::IsFinite(Target)?Target:0.;
 if(!FMath::IsFinite(Target)||!FMath::IsFinite(Dt)||Dt<=0)return FMath::UnwindRadians(Body);
 const double Diff=FMath::UnwindRadians(Target-Body);
 // At most DegPerSec, and softly into the last of it: a turn that comes to rest, not one that stops dead.
 const double Cap=FMath::DegreesToRadians(FMath::Max(0.,DegPerSec))*Dt,Soft=FMath::Abs(Diff)*(1.-FMath::Exp(-5.*Dt));
 const double Step=FMath::Min(Cap,FMath::Max(Soft,FMath::Min(Cap,FMath::DegreesToRadians(.5))));
 if(FMath::Abs(Diff)<=Step)return FMath::UnwindRadians(Target);
 return FMath::UnwindRadians(Body+(Diff>0?Step:-Step));
}

double S47FigureRig::HeadYawFor(double Body,double Target)
{
 if(!FMath::IsFinite(Body)||!FMath::IsFinite(Target))return 0.;
 // Three's yaw grows from +z toward +x, which is to the figure's left; the clips' head turn is + to its right.
 return FMath::UnwindRadians(Body-Target);
}

ES47Clip S47FigureRig::MoveFor(double SpeedMps,double WalkMps,double RunMps,bool bHasRun)
{
 if(!bHasRun||!FMath::IsFinite(SpeedMps))return ES47Clip::Walk;
 const double Walk=FMath::IsFinite(WalkMps)&&WalkMps>.1?WalkMps:1.4;
 const double Run=FMath::IsFinite(RunMps)&&RunMps>Walk?RunMps:Walk*2.5;
 return SpeedMps>(Walk+Run)*.5?ES47Clip::Run:ES47Clip::Walk;
}

TSharedPtr<FS47FigureRig> FS47FigureRig::Make(AS47Web* W,UStaticMeshComponent* StaticBody,const FString& Kind)
{
 using namespace S47FigureRigLocal;
 const TCHAR* Skin=S47FigureRig::SkinFor(Kind);
 if(!W||!IsValid(StaticBody)||!StaticBody->GetStaticMesh()||!Skin)return nullptr;
 TSharedPtr<FS47FigureRig> R=MakeShared<FS47FigureRig>();
 R->Kind=Kind;R->bCosmic=Kind==TEXT("glimpse_cosmic");R->Static=StaticBody;
 // Its root: at the static body's feet (a child of it, so it shows and hides with it), turned and sized by itself.
 USceneComponent* Root=NewObject<USceneComponent>(W,MakeUniqueObjectName(W,USceneComponent::StaticClass(),FName(*FString::Printf(TEXT("S47FigureRig_%s"),*Kind))));
 Root->SetMobility(EComponentMobility::Movable);Root->SetupAttachment(StaticBody);Root->SetAbsolute(false,true,true);
 Root->SetRelativeLocation(FVector::ZeroVector);Root->RegisterComponent();
 R->Root=Root;
 const auto Fail=[&](const TCHAR* Why)
 {
  Say(Kind,FString(Why)+TEXT(": the static figure is drawn as before"));
  for(const auto& G:R->Glow.Stars)if(UMaterialBillboardComponent* S=G.Get())S->DestroyComponent();
  if(UPoseableMeshComponent* C=R->Body.Mesh.Get())C->DestroyComponent();
  Root->DestroyComponent();
  return TSharedPtr<FS47FigureRig>();
 };
 const FString Name=MakeUniqueObjectName(W,UPoseableMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47FigureRigSkin_%s"),*Kind))).ToString();
 if(!R->Body.Build(W,Root,Name,Skin))return Fail(TEXT("its skin is not in this build"));
 UPoseableMeshComponent* C=R->Body.Mesh.Get();
 const USkeletalMesh* Asset=C?Cast<USkeletalMesh>(C->GetSkinnedAsset()):nullptr;
 if(!C||!Asset||!R->Body.Clips)return Fail(TEXT("no clip to stand in or to walk under its prefix"));
 if(!R->Body.Clips->Has(ES47Clip::Idle))return Fail(TEXT("no idle"));
 R->WalkMps=R->Body.Clips->GaitSpeedMps(ES47Clip::Walk);R->RunMps=R->Body.Clips->GaitSpeedMps(ES47Clip::Run);
 // Seen far off on purpose, as the static figure is (SCEN-READABLE-20261121), and lit as it is: the far beam's channel 1, its shadow.
 C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);
 C->SetLightingChannels(StaticBody->LightingChannels.bChannel0,StaticBody->LightingChannels.bChannel1,StaticBody->LightingChannels.bChannel2);
 C->SetCastShadow(StaticBody->CastShadow);C->MarkRenderStateDirty();
 // Both were prepared to the same height (1.96 m, 2.30 m): a scale only if a build has them far apart.
 const double StaticCm=StaticBody->GetStaticMesh()->GetBoundingBox().GetSize().Z,SkinCm=Asset->GetImportedBounds().GetBox().GetSize().Z;
 double K=1;
 if(StaticCm>1&&SkinCm>1){const double Ratio=StaticCm/SkinCm;if(FMath::Abs(Ratio-1.)>.12&&Ratio>.5&&Ratio<2.)K=Ratio;}
 Root->SetRelativeScale3D(FVector(K));
 R->HeadM=StaticCm>1?StaticCm*.0092:1.8;
 // Its light: the skin's own materials with their emissive (the overlay's material is not made for a skin).
 for(int32 I=0;I<C->GetNumMaterials();++I)
  if(UMaterialInstanceDynamic* D=C->CreateDynamicMaterialInstance(I))
  {
   FLinearColor Base=FLinearColor::Black;
   if(D->GetVectorParameterValue(FHashedMaterialParameterInfo(EmissiveName()),Base)){R->Skins.Add(D);R->SkinBase.Add(Base);}
  }
 if(R->Skins.IsEmpty())return Fail(TEXT("no EmissiveFactor on its skin for its pale or its glow"));
 // The Cosmic one's stars on its hips, where the static body has them (its box, in the skin's own centimetres).
 if(R->bCosmic)
 {
  const int32 Pelvis=R->Body.Names.IndexOfByKey(FName(Hips));
  FTransform PelvisInBody=FTransform::Identity;
  for(int32 B=Pelvis;B>=0;B=R->Body.Parents[B])PelvisInBody=PelvisInBody*R->Body.Rest[B];
  const FBox Box=StaticBody->GetStaticMesh()->GetBoundingBox();
  R->bGlow=Pelvis>=0&&S47TripoNew::AddCosmicGlowSkinned(W,C,FBox(Box.Min/K,Box.Max/K),FName(Hips),PelvisInBody,R->Glow);
  if(!R->bGlow)return Fail(TEXT("its stars could not be put on its hips"));
 }
 R->bStaticShadow=StaticBody->CastShadow;R->bStaticDf=StaticBody->bAffectDistanceFieldLighting;R->bStaticGi=StaticBody->bAffectDynamicIndirectLighting;
 FString Clips;
 for(const S47FigureRig::FClipUse& U:S47FigureRig::ClipsOf(Kind))if(R->Body.Clips->Has(U.Clip))Clips+=FString(U.Name)+(U.bUsed?TEXT(" "):TEXT("(unused) "));
 UE_LOG(LogS47FigureRig,Display,TEXT("S47: figure rig %s on %s: clips %s; walk %.2f m/s, run %.2f m/s; static %.0f cm, skin %.0f cm, scale %.2f; %d skin materials%s"),
  *Kind,*Asset->GetName(),*Clips,R->WalkMps,R->RunMps,StaticCm,SkinCm,K,R->Skins.Num(),R->bCosmic?(R->Glow.Skin.IsValid()?TEXT(", the star field's overlay on it"):TEXT(", its glow in its own material")):TEXT(""));
 R->Use(S47FigureRig::On());
 return R;
}

void FS47FigureRig::Use(bool bRig)
{
 UStaticMeshComponent* S=Static.Get();UPoseableMeshComponent* C=Body.Mesh.Get();
 if(!S||!C){bUse=false;return;}
 // The static body undrawn under the rig, as the Roswell glimpse's silhouette under its body: still there for sight and the photograph.
 S->SetRenderInMainPass(!bRig);S->SetRenderInDepthPass(!bRig);S->SetVisibleInRayTracing(!bRig);
 S->SetCastShadow(!bRig&&bStaticShadow);S->SetAffectDistanceFieldLighting(!bRig&&bStaticDf);S->SetAffectDynamicIndirectLighting(!bRig&&bStaticGi);
 C->SetHiddenInGame(!bRig,true);
 if(bUse&&!bRig)Hide();
 bUse=bRig;
 if(bRig){Shown=FLinearColor(-1.f,-1.f,-1.f,-1.f);Light();}
}

void FS47FigureRig::Hide()
{
 if(Body.Clips&&Body.Mesh.IsValid()){FS47ClipPose Gone;Gone.bVisible=false;Body.PlayClips(Gone);}
 bHasLast=false;Wait=0;Speed=0;MoveNow=ES47Clip::Walk;
}

void FS47FigureRig::SetSheen(uint32 Colour,float Brightness)
{
 const float B=FMath::IsFinite(Brightness)?FMath::Clamp(Brightness,0.f,4.f):0.f;
 Sheen=B>.001f&&Colour?S47Three::Hex(Colour)*B:FLinearColor::Black;Sheen.A=0.f;
 if(Drawn())Light();
}

void FS47FigureRig::Light()
{
 FLinearColor Add=Sheen;
 if(bCosmic&&bGlow&&!Glow.Skin.IsValid())Add+=S47TripoNew::CosmicSkinEmissive(Glow.Age);
 Add.A=0.f;
 if(Add.Equals(Shown,.001f))return;
 Shown=Add;
 for(int32 I=0;I<Skins.Num()&&I<SkinBase.Num();++I)if(UMaterialInstanceDynamic* D=Skins[I].Get())
 {
  FLinearColor V=SkinBase[I]+Add;V.A=SkinBase[I].A;
  D->SetVectorParameterValue(S47FigureRigLocal::EmissiveName(),V);
 }
}

void FS47FigureRig::Step(double Dt,double Yaw,const FVector& Foot,const FVector& Eye,bool bPrime)
{
 using namespace S47FigureRig;
 UPoseableMeshComponent* C=Body.Mesh.Get();USceneComponent* R=Root.Get();
 if(!bUse||!C||!R||!Body.Clips)return;
 const double D=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.1):0.;
 const double Want=FMath::IsFinite(Yaw)?Yaw:BodyYaw;
 Clock+=D;
 // Where its feet are now (the prop's static body, which the scenario posed): a jump of more than CutCm is a cut, never a step.
 const FVector At=R->GetComponentLocation();
 const bool bCut=bPrime||!bHasLast||FVector::DistSquared2D(At,LastAt)>FMath::Square(CutCm);
 if(bCut){BodyYaw=Want;Speed=0;}
 else if(D>0){const double V=FVector::Dist2D(At,LastAt)/D/100.;Speed+=(V-Speed)*(1.-FMath::Exp(-6.*D));}
 LastAt=At;bHasLast=true;
 // The body comes round to where its prop is turned, slowly standing (the head leads), at once on its way.
 BodyYaw=TurnToward(BodyYaw,Want,D,Speed>.6?TurnMovingDeg:TurnStandingDeg);
 R->SetWorldRotation(S47FigureRigLocal::RootTurn(BodyYaw));
 // The Cosmic one's stars drift and twinkle, and its glow breathes.
 if(bGlow)S47TripoNew::StepCosmicGlow(Glow,D);
 Light();
 // Its pose: every frame near or on its way, a few times a second when it stands far off (where a step of its idle is not seen).
 Wait-=D;
 if(!bPrime&&!bCut&&Wait>0)return;
 Wait=Speed<.6&&FVector::Dist(Foot,Eye)>FarM?FarStep:0.;
 FS47ClipPose Pose;
 Pose.Clock=Clock;Pose.Stand=ES47Clip::Idle;
 Pose.HeadYaw=HeadYawFor(BodyYaw,Want);
 const double Flat=FVector2D::Distance(FVector2D(Foot.X,Foot.Z),FVector2D(Eye.X,Eye.Z));
 Pose.HeadPitch=FMath::IsFinite(Eye.Y)&&FMath::IsFinite(Foot.Y)?FMath::Clamp(FMath::Atan2(Eye.Y-(Foot.Y+HeadM),FMath::Max(1.,Flat)),-.35,.35):0.;
 // Its gait only while it really goes somewhere (FS47ClipMotion reads that from its feet): its run when fast, with a margin so it
 // does not flicker between the two at the edge.
 const bool bRun=Body.Clips->Has(ES47Clip::Run);
 const ES47Clip Gait=MoveFor(Speed*(MoveNow==ES47Clip::Run?1.25:1.),WalkMps,RunMps,bRun);
 MoveNow=Gait;Pose.Move=Gait;
 Body.PlayClips(Pose);
}

FString FS47FigureRig::Describe() const
{
 const FS47ClipMotion* Mo=Body.ClipMotion.Get();
 const TCHAR* Clip=Mo?FS47ClipBank::FileOf(Mo->Playing()):nullptr;
 const UPoseableMeshComponent* C=Body.Mesh.Get();
 return FString::Printf(TEXT("rig %s %s, clip %s, body yaw %.0f, %.1f m/s, vis %d hidden %d"),*Kind,bUse?TEXT("drawn"):TEXT("put by (static look)"),Clip?Clip:TEXT("-"),
  FMath::RadiansToDegrees(BodyYaw),Speed,C&&C->IsVisible()?1:0,C&&C->bHiddenInGame?1:0);
}

bool S47FigureRig::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool Pass,const FString& Text){Lines.Add(FString(Pass?TEXT("PASS "):TEXT("FAIL "))+Text);OK&=Pass;};
 // The mapping: each kind's skin and clips are the ones S47KindBody names, and each clip of Tom's is read as the bank names it.
 const FString Kinds[]={TEXT("glimpse_nordic"),TEXT("glimpse_cosmic")};
 bool bNames=true,bPaths=true,bUsed=true;
 for(const FString& K:Kinds)
 {
  int32 Used=0;
  for(const FClipUse& U:ClipsOf(K))
  {
   const TCHAR* File=FS47ClipBank::FileOf(U.Clip);
   bNames&=File&&FCString::Strcmp(File,U.Name)==0;
   const FString Want=FString::Printf(TEXT("/Game/Licensed/TripoNew/Animated/A_%s_%s.A_%s_%s"),K==Kinds[0]?TEXT("Nordic"):TEXT("Cosmic"),U.Name,K==Kinds[0]?TEXT("Nordic"):TEXT("Cosmic"),U.Name);
   bPaths&=ClipPath(K,U.Clip)==Want;
   Used+=U.bUsed;
   bUsed&=U.bUsed==(U.Clip==ES47Clip::Idle||U.Clip==ES47Clip::Walk||U.Clip==ES47Clip::Run);
  }
  bUsed&=Used==3&&ClipsOf(K).Num()==6;
 }
 Check(bNames&&bPaths,TEXT("figure rig: the Nordic's and the Cosmic one's clips map by name (A_Nordic_idle ... A_Cosmic_jump_down) to the clip bank's own (idle, walk, run, look_around, relax, afraid; climb, jump_down)"));
 Check(bUsed,TEXT("figure rig: each plays idle, walk and run; the others (and the Nordic's greet) are not read into a scenario"));
 Check(FCString::Strcmp(SkinFor(Kinds[0]),S47KindBody::Nordic)==0&&FCString::Strcmp(SkinFor(Kinds[1]),S47KindBody::Cosmic)==0&&FCString::Strcmp(ClipsFor(Kinds[1]),S47KindBody::CosmicClips)==0
  &&!SkinFor(TEXT("glimpse_tall"))&&!SkinFor(TEXT("shade"))&&!SkinFor(TEXT("glimpse_quarouble"))&&ClipsOf(TEXT("glimpse_tall")).IsEmpty()&&ClipPath(TEXT("shade"),ES47Clip::Idle).IsEmpty(),
  TEXT("figure rig: only glimpse_nordic and glimpse_cosmic, on SK_Tripo_Nordic and SK_Tripo_Cosmic; any other figure stays as it is"));
 // What this build has: with the skin, every clip it was imported with.
 for(const FString& K:Kinds)
 {
  const bool bSkin=S47TripoNew::Exists(SkinFor(K));
  FString Missing;
  for(const FClipUse& U:ClipsOf(K))if(!S47TripoNew::Exists(*ClipPath(K,U.Clip)))Missing+=FString(U.Name)+TEXT(" ");
  Check(!bSkin||Missing.IsEmpty(),bSkin?FString::Printf(TEXT("figure rig: %s's skin and its %d clips are in this build%s"),*K,ClipsOf(K).Num(),Missing.IsEmpty()?TEXT(""):*(TEXT(", missing ")+Missing))
   :FString::Printf(TEXT("figure rig: %s's skin is not in this build: the static figure is drawn as before"),*K));
 }
 // The fallback: a build without the skin, its idle or its walk tries no rig (the static figure stays drawn); nor does a world-less make.
 {
  const auto None=[](const TCHAR*){return false;};
  const auto All=[](const TCHAR*){return true;};
  const auto NoWalk=[](const TCHAR* P){return !FString(P).Contains(TEXT("_walk."));};
  const auto NoSkin=[](const TCHAR* P){return !FString(P).Contains(TEXT("SK_Tripo_"));};
  const bool bNpcsOff=FParse::Param(FCommandLine::Get(),TEXT("S47TripoNpcsOff"));
  Check(!Wants(Kinds[0],None)&&!Wants(Kinds[1],NoSkin)&&!Wants(Kinds[0],NoWalk)&&(bNpcsOff||(Wants(Kinds[0],All)&&Wants(Kinds[1],All)))&&!Wants(TEXT("glimpse_tall"),All)&&!Wants(TEXT("shade"),All)
   &&!FS47FigureRig::Make(nullptr,nullptr,Kinds[0]).IsValid(),
   TEXT("figure rig: without its skin, its idle or its walk (or a world) no rig is tried, and the static figure stays drawn"));
 }
 // The turn: never faster than its cap, the shorter way round, to rest at the end; the head + to the figure's right.
 {
  bool bCap=true,bShort=true,bRest=false;
  const double Nan=std::numeric_limits<double>::quiet_NaN();
  double B=0;
  for(int32 I=0;I<400;++I){const double N=TurnToward(B,2.,1./60,TurnStandingDeg);bCap&=FMath::Abs(N-B)<=FMath::DegreesToRadians(TurnStandingDeg)/60+1e-9;B=N;if(FMath::IsNearlyEqual(B,2.,1e-6)){bRest=true;break;}}
  const double Across=TurnToward(3.,-3.,.1,TurnStandingDeg);bShort&=Across>3.||Across<-3.;
  bShort&=FMath::IsNearlyEqual(TurnToward(.2,.2,.1,45),.2)&&FMath::IsFinite(TurnToward(Nan,1.,.1,45))&&FMath::IsNearlyEqual(TurnToward(1.,Nan,.1,45),1.);
  // Facing +z (yaw 0) the figure's right is three's -x (yaw -pi/2), its left +x.
  const bool bHead=HeadYawFor(0.,-UE_DOUBLE_PI/2)>1.5&&HeadYawFor(0.,UE_DOUBLE_PI/2)<-1.5&&FMath::IsNearlyZero(HeadYawFor(1.,1.))&&FMath::Abs(HeadYawFor(3.,-3.))<.3;
  Check(bCap&&bShort&&bRest&&bHead,FString::Printf(TEXT("figure rig: the body turns at most %.0f degrees a second standing, the shorter way round, and comes to rest; the head turns to the figure's right for a target on its right"),TurnStandingDeg));
 }
 // Its gait: the walk, the run only when fast and when it has one.
 Check(MoveFor(1.2,1.4,4.5,true)==ES47Clip::Walk&&MoveFor(8.,1.4,4.5,true)==ES47Clip::Run&&MoveFor(8.,1.4,4.5,false)==ES47Clip::Walk&&MoveFor(std::numeric_limits<double>::quiet_NaN(),1.4,4.5,true)==ES47Clip::Walk&&MoveFor(5.,0.,0.,true)==ES47Clip::Run,
  TEXT("figure rig: its walk, its run when it crosses fast (the road's 8 m/s), its walk without a run"));
 // The Cosmic one's glow on its skin: blue-green, never out, breathing as the static one's.
 {
  double Lo=9,Hi=-9;bool bHue=true;
  for(double A=0;A<60;A+=.1){const FLinearColor E=S47TripoNew::CosmicSkinEmissive(A);Lo=FMath::Min(Lo,double(E.B));Hi=FMath::Max(Hi,double(E.B));bHue&=E.B>E.G&&E.G>E.R&&E.R>0;}
  Check(bHue&&Lo>.05&&Hi<.2&&Hi-Lo>.01,FString::Printf(TEXT("figure rig: the Cosmic one's glow on its skin is blue-green and breathes (blue %.3f to %.3f), never out"),Lo,Hi));
 }
 IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.RigNordicCosmic"));
 Check(Cv&&Cv->GetDefaultValue()==TEXT("1"),
  TEXT("figure rig: s47.alien.RigNordicCosmic is there, 1 by default (0: the static figures as before); nothing is saved"));
 return OK;
}
