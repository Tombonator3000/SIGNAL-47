#include "S47TripoCreature.h"
#include "S47RoswellMotion.h"
#include "Components/BoxComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "S47Three.h"
#include "S47PaleBody.h"
#include "S47Main.h"
#include "S47World.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47Story.h"
#include "S47RoadTerrain.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Containers/Ticker.h"
#include "S47CreatureCapture.h"
#include "S47EyeGlint.h"
#include "S47CreatureClips.h"
#include "Engine/SkeletalMesh.h"

void S47CreaturePreview::Start(US47Main* M)
{
 if (!M || !FParse::Param(FCommandLine::Get(),TEXT("S47CreaturePreview"))) return;
 int32 Case=-1; FString UserDir;
 const bool HasCase=FParse::Value(FCommandLine::Get(),TEXT("S47Case="),Case);
 FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir);
 FPaths::NormalizeDirectoryName(UserDir);
 if (!HasCase || Case!=0 || !UserDir.StartsWith(TEXT("/tmp/")))
 { UE_LOG(LogTemp,Error,TEXT("S47: creature preview refused: explicit Case0 and /tmp UserDir required")); return; }
 struct FPreview { FS47PaleBody Body; bool bReported=false; FS47RoswellMotion RoswellMotion; double Travelled=0; double StageError=0; double StagePlanted=0; int32 StageFrames=0; int32 Style=0; double X=7885,Z=522,Yaw=PI; double T=0; bool bPlaced=false; int32 Last=-1, Contacts=0; double MaxPlantError=0, MaxPlantAngle=0, MaxSoleProbeError=0, NextLog=0; };
 auto Fixture=MakeShared<FPreview>(); TWeakObjectPtr<US47Main> Weak=M;
 FString Style;FParse::Value(FCommandLine::Get(),TEXT("S47CreatureStyle="),Style);
 if(Style.StartsWith(TEXT("npc:")))
 {
  // ANIM-TRY-20261112: one of the townsfolk on its own rig, as FS47TripoNpcs wears it (the Tripo clips, or with
  // -S47Free100=walk,idle the retargeted Free100 ones): it stands 2 s, walks 8 m straight at the town's 1.25 m/s, stands 3 s.
  // -S47CreatureCam=front|side|top follows it. Model-only fixture: no AI, no day plan.
  struct FNpc { TSharedPtr<FS47TripoCreature> Rig; TWeakObjectPtr<USceneComponent> Root; FString Role,Cam; double T=0,Travel=0,Worst=0,StageWorst=0,NextLog=0; int32 Last=-1,Steps=0; bool bPlaced=false,bDone=false; };
  auto N=MakeShared<FNpc>();N->Role=Style.Mid(4);
  FParse::Value(FCommandLine::Get(),TEXT("S47CreatureCam="),N->Cam);
  auto NpcCapture=FS47CreatureCapture::Create([N]
  { return FS47CreatureCapture::FSample{N->T,N->Last,N->bPlaced,N->Rig&&N->Rig->Rendered(),N->Rig?N->Rig->Mesh:nullptr}; });
  FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak,N,NpcCapture](float Dt)
  {
   FS47CreatureCapture::FFrameScope CaptureFrame{NpcCapture.Get()};
   US47Main* Main=Weak.Get(); if (!Main) return false;
   if (!Main->Web || !Main->Web->IsLoaded() || !Main->World || !Main->Player || Main->Mode!=US47Main::EMode::Play) return true;
   if(!N->bPlaced)
   {
    Main->World->Enter(TEXT("diner"));
    if (Main->Story) Main->Story->SetClock(12*3600);
    AS47Web* W=Main->Web.Get();
    auto* RigRoot=NewObject<USceneComponent>(W,TEXT("NpcPreviewRoot"));
    W->AddInstanceComponent(RigRoot);RigRoot->SetMobility(EComponentMobility::Movable);
    RigRoot->SetupAttachment(W->GetRootComponent());RigRoot->RegisterComponent();
    const FString Skin=FString::Printf(TEXT("/Game/Licensed/TripoNPC/Rigged/SK_Tripo_%s.SK_Tripo_%s"),*N->Role,*N->Role);
    USkeletalMesh* SkinAsset=LoadObject<USkeletalMesh>(nullptr,*Skin,nullptr,LOAD_NoWarn|LOAD_Quiet);
    N->Rig=MakeShared<FS47TripoCreature>();
    if(!SkinAsset||!N->Rig->Build(W,RigRoot,TEXT("NpcPreviewRig"),*Skin))
    { UE_LOG(LogTemp,Error,TEXT("S47: npc preview: no rigged skin for %s"),*N->Role); return false; }
    static const TArray<FString> Free100=[]{FString V;TArray<FString> Out;if(FParse::Value(FCommandLine::Get(),TEXT("S47Free100="),V,false))V.ParseIntoArray(Out,TEXT(","));return Out;}();
    const FString Prefer=FString::Printf(TEXT("/Game/Licensed/Free100/Retargeted/%s/A_F100_%s_"),*N->Role,*N->Role);
    N->Rig->Clips=FS47ClipBank::For(SkinAsset,*N->Rig,*FString::Printf(TEXT("/Game/Licensed/TripoNPC/Rigged/A_Tripo_%s_"),*N->Role),Free100.Num()?*Prefer:nullptr,&Free100);
    if(!N->Rig->Clips){ UE_LOG(LogTemp,Error,TEXT("S47: npc preview: no clips for %s"),*N->Role); return false; }
    N->Rig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
    N->Root=RigRoot;N->bPlaced=true;
    UE_LOG(LogTemp,Display,TEXT("S47: npc preview FIXTURE %s cam %s: walk %.2f m/s a cycle of %.0f cm, %.2f s; idle %.2f s"),*N->Role,*N->Cam,
     N->Rig->Clips->GaitSpeedMps(ES47Clip::Walk),N->Rig->Clips->GaitCycleCm(ES47Clip::Walk),N->Rig->Clips->Seconds(ES47Clip::Walk),N->Rig->Clips->Seconds(ES47Clip::Idle));
   }
   USceneComponent* RigRoot=N->Root.Get(); if(!RigRoot||!N->Rig->Ready()) return false;
   const double Sd=FMath::Min(double(Dt),.1);
   N->T+=Sd;
   const double T=N->T;
   const int32 St=T<2?0:N->Travel<8?1:2;
   if(St==1)N->Travel=FMath::Min(8.,N->Travel+1.25*Sd);
   // It faces +Z of the game's space at yaw 0 (as the bake); here it walks towards -X.
   const double Yaw=-PI/2;
   const FVector Ahead(FMath::Sin(Yaw),0,FMath::Cos(Yaw));
   const double X=7885+Ahead.X*N->Travel,Z=522+Ahead.Z*N->Travel;
   const FVector At(X,S47RoadTerrain::SurfaceY(X-8000,Z),Z);
   double E[16];S47Three::Compose(At,S47Three::Euler(0,Yaw,0),FVector::OneVector,E);
   RigRoot->SetWorldTransform(S47Three::MatToUE(E));
   FS47ClipPose Clip;Clip.bVisible=true;Clip.Clock=T;Clip.Move=ES47Clip::Walk;
   N->Rig->PlayClips(Clip);
   const auto& Plant=N->Rig->Contacts;
   N->Steps+=int32(Plant.bLeft)+int32(Plant.bRight);
   N->Worst=FMath::Max(N->Worst,Plant.MaxPlantErrorCm);N->StageWorst=FMath::Max(N->StageWorst,Plant.MaxPlantErrorCm);
   if(auto* Skin=N->Rig->Mesh.Get())
   {
    // every frame: where the feet and hips really are (world cm), for the sliding measure
    const FVector L=Skin->GetBoneLocationByName(TEXT("foot_l"),EBoneSpaces::WorldSpace),R=Skin->GetBoneLocationByName(TEXT("foot_r"),EBoneSpaces::WorldSpace),
     BL=Skin->GetBoneLocationByName(TEXT("ball_l"),EBoneSpaces::WorldSpace),BR=Skin->GetBoneLocationByName(TEXT("ball_r"),EBoneSpaces::WorldSpace),
     P=Skin->GetBoneLocationByName(TEXT("pelvis"),EBoneSpaces::WorldSpace);
    UE_LOG(LogTemp,Display,TEXT("S47: npc preview f t=%.4f st=%d ground=%.2f root=(%.2f,%.2f) L=(%.2f,%.2f,%.2f) R=(%.2f,%.2f,%.2f) BL=(%.2f,%.2f,%.2f) BR=(%.2f,%.2f,%.2f) P=(%.2f,%.2f,%.2f) on=%d%d"),T,St,At.Y*100.,X*100.,Z*100.,L.X,L.Y,L.Z,R.X,R.Y,R.Z,BL.X,BL.Y,BL.Z,BR.X,BR.Y,BR.Z,P.X,P.Y,P.Z,int32(Plant.bLeft),int32(Plant.bRight));
   }
   if(St!=N->Last)
   {
    if(N->Last>=0)UE_LOG(LogTemp,Display,TEXT("S47: npc preview %s stage %d done, worst planted %.2f cm"),*N->Role,N->Last,N->StageWorst);
    N->StageWorst=0;N->Last=St;
   }
   // The camera follows: from ahead, from the side (feet in view), or from above.
   const FVector Side(Ahead.Z,0,-Ahead.X);
   FVector Eye,To=At+FVector(0,.9,0);
   if(N->Cam==TEXT("front"))Eye=At+Ahead*3.4+FVector(0,1.1,0);
   else if(N->Cam==TEXT("top")){Eye=At-Ahead*.5+FVector(0,4.2,0);To=At+FVector(0,.2,0);}
   else {Eye=At-Side*3.+FVector(0,.9,0);To=At+FVector(0,.85,0);}
   const FVector D=To-Eye;
   Main->Player->Place(Eye.X,Eye.Z,FMath::Atan2(-D.X,-D.Z));Main->Player->Eye=Eye.Y-Main->Player->FloorY;Main->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   if(St==2&&!N->bDone&&T>=2+8/1.25+3)
   {
    N->bDone=true;
    UE_LOG(LogTemp,Display,TEXT("S47: npc preview COMPLETE %s: %d steps, worst planted error %.3f cm, skin rendered %d"),*N->Role,N->Steps,N->Worst,N->Rig->Rendered());
   }
   return true;
  }));
  return;
 }
 Fixture->Style=Style==TEXT("roswellfear")?5:Style==TEXT("pale")?4:Style==TEXT("roswell")?3:Style==TEXT("crab")?2:Style==TEXT("tall")?1:0;
 if(Fixture->Style==3||Fixture->Style==5)Fixture->Body.CreatureAsset=S47KindBody::Roswell;
 if(Fixture->Style==2)Fixture->Body.CreatureAsset=S47KindBody::Crab;
 if(Fixture->Style==4)Fixture->Body.CreatureAsset=S47KindBody::Pale;
 if(Fixture->Style==1){Fixture->Body.CreatureAsset=S47KindBody::Tall;Fixture->Body.Style=ES47PaleStyle::Tall;}
 auto Capture=FS47CreatureCapture::Create([Fixture]
 { return FS47CreatureCapture::FSample{Fixture->T,Fixture->Last,Fixture->bPlaced,Fixture->Body.Rendered(),Fixture->Body.Creature.Mesh}; });
 FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak,Fixture,Capture](float Dt)
 {
  FS47CreatureCapture::FFrameScope CaptureFrame{Capture.Get()}; // observes the actual pose on every return
  US47Main* Main=Weak.Get(); if (!Main) return false;
  if (!Main->Web || !Main->Web->IsLoaded() || !Main->World || !Main->Player || Main->Mode!=US47Main::EMode::Play) return true;
  if (!Fixture->bPlaced)
  {
   Main->World->Enter(TEXT("diner"));
   if (Main->Story) Main->Story->SetClock(12*3600);
   Main->Player->Place(7881.5,522,-PI/2); Main->Player->Pitch=-.06;
   if (!Fixture->Body.Build(Main->Web.Get(),TEXT("#root"),TEXT("TripoCreaturePreview")) || !Fixture->Body.Creature.Ready())
   { UE_LOG(LogTemp,Error,TEXT("S47: creature preview missing actual Tripo skeletal asset")); return false; }
   Fixture->bPlaced=true;
   UE_LOG(LogTemp,Display,TEXT("S47: creature preview FIXTURE: daylight Caliche placement, actual Tripo skin, no AI or playthrough claim"));
  }
  Fixture->T+=FMath::Min(double(Dt),.1);
  const double T=Fixture->T;
  if(Fixture->Style==5)
  {
   // ROSWELL-SNEAK-20261106-09: the afraid sneak (S47SneakFear) for Tom's eye, in one 29.5 s capture. It stands, sneaks in short spells
   // with hesitations, freezes at a sound to its side with its head snapped round (9 s), sneaks on, flinches and freezes as a lamp
   // passes over it (16 s), sneaks on. With s47.alien.SneakFear 0 the same path at the old pace (the brain's .81 m/s, 6.5 s on and
   // 1.8 s still) with no flinch or freeze: the before beside the after. -S47CreatureCam=side|player moves the camera. No AI.
   const double Sd=FMath::Min(double(Dt),.1);
   auto& Worn=Fixture->Body.Creature;
   const bool bClips=Worn.Clips.IsValid();
   const bool bFear=bClips&&S47SneakFear::On(),bSpells=bFear&&S47SneakFear::Pace()>0,bStartle=bFear&&S47SneakFear::Startle();
   static constexpr double Spells[8][2]={{1.5,3.3},{4.1,6.1},{6.7,9.},{10.6,13.8},{14.5,16.},{17.6,21.},{21.8,24.6},{25.4,29.}};
   bool bGo=false;
   for(const auto& Spell:Spells)bGo|=T>=Spell[0]&&T<Spell[1];
   const double Pace=bClips?Worn.Clips->GaitSpeedMps(ES47Clip::Sneak):.8;
   const double V=bSpells?(bGo?Pace*S47SneakFear::Pace():0.):T>=1.5?(FMath::Fmod(T-1.5,8.3)<6.5?.81:.018):0.;
   const int32 St=T<1.5?0:T<9?1:T<12?2:T<16?3:T<19?4:5;
   Fixture->X+=FMath::Cos(Fixture->Yaw)*V*Sd;Fixture->Z+=FMath::Sin(Fixture->Yaw)*V*Sd;Fixture->Travelled+=V*Sd;
   const FVector At(Fixture->X,S47RoadTerrain::SurfaceY(Fixture->X-8000,Fixture->Z),Fixture->Z);
   if(UBoxComponent* Box=Fixture->Body.RootComp.Get())Box->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(0,FMath::RadiansToDegrees(Fixture->Yaw),0));
   Worn.Mesh->SetVisibility(true,true);
   FS47RoswellPose Pose;Pose.SpeedMps=V;Pose.DistanceTravelled=Fixture->Travelled;Pose.Crouch=V>.03?.35:.22;
   Pose.Mode=V>.03?ES47RoswellMotion::Stalk:ES47RoswellMotion::Listen;
   Pose.HeadYaw=.2*FMath::Sin(T*.7);
   if(bFear)
   {
    Pose.Fear=1.;
    const bool bSound=T>=9.&&T<16.,bLamp=T>=16.;
    if(bStartle&&(bSound||bLamp))
    {
     Pose.StartleAge=T-(bLamp?16.:9.);Pose.bStartleLamp=bLamp;
     Pose.bFreeze=Pose.StartleAge<.9;
    }
    if(bSound&&T<11.5&&S47SneakFear::Look()){Pose.HeadYaw=-.9;Pose.bSnapLook=T<9.6;}
   }
   const auto Stepped=Fixture->RoswellMotion.Apply(Worn,Pose,Sd);
   Fixture->Contacts+=int32(Stepped.bLeft)+int32(Stepped.bRight);
   if(bClips)
   {
    Fixture->MaxPlantError=FMath::Max(Fixture->MaxPlantError,Worn.Contacts.MaxPlantErrorCm);
    Fixture->StageError=FMath::Max(Fixture->StageError,Worn.Contacts.MaxPlantErrorCm);
   }
   if(St!=Fixture->Last&&Fixture->Last>=0)UE_LOG(LogTemp,Display,TEXT("S47: creature preview roswellfear stage %d done, worst planted %.2f cm"),Fixture->Last,Fixture->StageError);
   if(St!=Fixture->Last)Fixture->StageError=0;
   if(T>=Fixture->NextLog&&Worn.Mesh.IsValid())
   {
    Fixture->NextLog=T+.25;
    const FVector Hips=Worn.Mesh->GetBoneLocationByName(TEXT("pelvis"),EBoneSpaces::WorldSpace),Ground=S47Three::ToUE(At);
    UE_LOG(LogTemp,Display,TEXT("S47: creature preview roswellfear t=%.2f stage=%d v=%.2f fear=%d freeze=%d startle=%.2f hips=%.1f cm over the ground"),
     T,St,V,int32(bFear),int32(Pose.bFreeze),FMath::Min(Pose.StartleAge,99.),Hips.Z-Ground.Z);
   }
   if(T>=29.4&&!Fixture->bReported)
   {
    Fixture->bReported=true;
    UE_LOG(LogTemp,Display,TEXT("S47: creature preview COMPLETE roswellfear: fear %d (spells %d, startle %d), %d steps, %.2f m, worst planted error %.3f cm, skin rendered %d, clips %d"),
     int32(bFear),int32(bSpells),int32(bStartle),Fixture->Contacts,Fixture->Travelled,Fixture->MaxPlantError,Fixture->Body.Rendered(),bClips);
   }
   static const FString Lens=[]{FString V2;FParse::Value(FCommandLine::Get(),TEXT("S47CreatureCam="),V2);return V2;}();
   const bool bSide=Lens==TEXT("side"),bPlayer=Lens==TEXT("player");
   const double Cam=Fixture->Yaw+(bSide?PI/2:bPlayer?.35:.8),Dist=bSide?3.:bPlayer?4.5:2.6,Height=bSide?.75:bPlayer?1.62:1.5;
   const FVector Eye(At.X+FMath::Cos(Cam)*Dist,At.Y+Height,At.Z+FMath::Sin(Cam)*Dist),To(At.X,At.Y+(bSide?.45:.5),At.Z);
   const FVector D=To-Eye;
   Main->Player->Place(Eye.X,Eye.Z,FMath::Atan2(-D.X,-D.Z));Main->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   if(bSide||bPlayer)Main->Player->Eye=Eye.Y-Main->Player->FloorY;
   Fixture->Last=St;
   return true;
  }
  if(Fixture->Style==3)
  {
   // Small Roswell: stand, sneak with its stops, listen, sneak on, run, duck and stop. With its own clips, then also
   // the fright at a lamp, the climb, the jump down and the fall, at the speed its steps were made for.
   const double Sd=FMath::Min(double(Dt),.1);
   auto& Worn=Fixture->Body.Creature;
   const bool bClips=Worn.Clips.IsValid();
   const int32 St=T<2?0:T<8?1:T<10?2:T<13?3:T<15?4:T<17||!bClips?5:T<20?6:T<24?7:T<28?8:T<31.2?9:5;
   const bool bSneak=St==1||St==3;
   const double V=bSneak?(bClips?Worn.Clips->GaitSpeedMps(ES47Clip::Sneak):.8*S47Roswell::StalkPulse(T)):St==4?2.8:0;
   Fixture->X+=FMath::Cos(Fixture->Yaw)*V*Sd;Fixture->Z+=FMath::Sin(Fixture->Yaw)*V*Sd;Fixture->Travelled+=V*Sd;
   if(bClips&&Worn.ClipMotion&&Worn.Mesh.IsValid())
   {
    const FVector Along=S47Three::ToThree(Worn.Mesh->GetComponentTransform().TransformVectorNoScale(Worn.ClipMotion->ActRootVelocity(*Worn.Clips)));
    Fixture->X+=Along.X*Sd;Fixture->Z+=Along.Z*Sd;
   }
   const FVector At(Fixture->X,S47RoadTerrain::SurfaceY(Fixture->X-8000,Fixture->Z),Fixture->Z);
   if(UBoxComponent* R=Fixture->Body.RootComp.Get())R->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(0,FMath::RadiansToDegrees(Fixture->Yaw),0));
   Fixture->Body.Creature.Mesh->SetVisibility(true,true);
   FS47RoswellPose Pose;Pose.SpeedMps=V;Pose.DistanceTravelled=Fixture->Travelled;Pose.Crouch=St==5?1.:bSneak?.3:0.;
   Pose.Mode=St==4?ES47RoswellMotion::Run:bSneak?ES47RoswellMotion::Stalk:St==2?ES47RoswellMotion::Listen:St==5?ES47RoswellMotion::Peek:ES47RoswellMotion::Idle;
   Pose.Act=St==6?ES47Clip::Afraid:St==7?ES47Clip::Climb:St==8?ES47Clip::JumpDown:St==9?ES47Clip::Fall:ES47Clip::Num;
   const auto Stepped=Fixture->RoswellMotion.Apply(Fixture->Body.Creature,Pose,Sd);
   Fixture->Contacts+=int32(Stepped.bLeft)+int32(Stepped.bRight);
   if(bClips)
   {
    Fixture->MaxPlantError=FMath::Max(Fixture->MaxPlantError,Worn.Contacts.MaxPlantErrorCm);
    Fixture->StageError=FMath::Max(Fixture->StageError,Worn.Contacts.MaxPlantErrorCm);
   }
   if(St!=Fixture->Last&&Fixture->Last>=0)UE_LOG(LogTemp,Display,TEXT("S47: creature preview roswell stage %d done, worst planted %.2f cm"),Fixture->Last,Fixture->StageError);
   if(St!=Fixture->Last)Fixture->StageError=0;
   if(T>=(bClips?31.4:15.4)&&!Fixture->bReported)
   {
    Fixture->bReported=true;
    UE_LOG(LogTemp,Display,TEXT("S47: creature preview COMPLETE roswell: %d steps, worst planted error %.3f cm, skin rendered %d, clips %d"),Fixture->Contacts,Fixture->MaxPlantError,Fixture->Body.Rendered(),bClips);
   }
   const double Cam=Fixture->Yaw+.8,Dist=2.6;
   const FVector Eye(At.X+FMath::Cos(Cam)*Dist,At.Y+1.5,At.Z+FMath::Sin(Cam)*Dist),To(At.X,At.Y+.5,At.Z);
   const FVector D=To-Eye;
   Main->Player->Place(Eye.X,Eye.Z,FMath::Atan2(-D.X,-D.Z));Main->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   Fixture->Last=St;
   return true;
  }
  if(Fixture->Style!=0)
  {
   // Tall and crab: stand or fold, wait, walk ahead, step sideways, run, turn on the spot and stop.
   // Pale: the Pale One's own clips one after the other, walking ahead and backwards, each act to its end.
   const bool bCrab=Fixture->Style==2,bPale=Fixture->Style==4;
   const double Sd=FMath::Min(double(Dt),.1);
   int32 St=T<3?0:T<5?1:T<9?2:T<12?3:T<14?4:T<16?5:6;
   double PaleAhead=0;
   static constexpr int32 PaleBeats=9;
   static constexpr double PaleUntil[PaleBeats]={3,8,10,12,17,19.5,23.3,27.3,29};
   static constexpr double PaleSpeed[PaleBeats]={0,1.,-.55,0,0,0,0,0,0};
   static constexpr ES47Clip PaleAct[PaleBeats]={ES47Clip::Num,ES47Clip::Num,ES47Clip::Num,ES47Clip::Num,ES47Clip::Frustrated,ES47Clip::Angry,ES47Clip::Climb,ES47Clip::JumpDown,ES47Clip::Num};
   if(bPale)
   {
    St=PaleBeats;
    for(int32 Beat=PaleBeats-1;Beat>=0;--Beat)if(T<PaleUntil[Beat])St=Beat;
    Fixture->Body.Act=St<PaleBeats?PaleAct[St]:ES47Clip::Num;
    PaleAhead=St<PaleBeats?PaleSpeed[St]:0.;
    Fixture->X+=FMath::Cos(Fixture->Yaw)*PaleAhead*Sd;Fixture->Z+=FMath::Sin(Fixture->Yaw)*PaleAhead*Sd;
   }
   // The Tall One, once it has stopped: all it has beyond walking and running.
   static constexpr int32 TallBeats=8;
   static constexpr double TallUntil[TallBeats]={20,23,31.2,38.6,42,47.2,51.2,55};
   static constexpr ES47Clip TallAct[TallBeats]={ES47Clip::Observe,ES47Clip::LookAround,ES47Clip::Shh,ES47Clip::Sit,ES47Clip::Relax,ES47Clip::Freeze,ES47Clip::JumpDown,ES47Clip::Fall};
   const bool bTallClips=Fixture->Style==1&&Fixture->Body.Creature.Clips.IsValid();
   if(bTallClips&&T>=17)
   {
    int32 Beat=TallBeats;
    for(int32 Down=TallBeats-1;Down>=0;--Down)if(T<TallUntil[Down])Beat=Down;
    Fixture->Body.Act=Beat<TallBeats?TallAct[Beat]:ES47Clip::Num;
    St=7+Beat;
   }
   // An act that goes somewhere takes the root along.
   auto& Worn=Fixture->Body.Creature;
   if(Worn.ClipMotion&&Worn.Clips&&Worn.Mesh.IsValid())
   {
    const FVector Along=S47Three::ToThree(Worn.Mesh->GetComponentTransform().TransformVectorNoScale(Worn.ClipMotion->ActRootVelocity(*Worn.Clips)));
    Fixture->X+=Along.X*Sd;Fixture->Z+=Along.Z*Sd;
   }
   if(!bPale&&T>=3&&!(bTallClips&&T>=17))
   {
    const double Ahead=St==2?(bCrab?1.1:1.0):St==4?(bCrab?2.8:1.9):0,Across=St==3&&bCrab?.8:0;
    Fixture->X+=FMath::Cos(Fixture->Yaw)*Ahead*Sd-FMath::Sin(Fixture->Yaw)*Across*Sd;
    Fixture->Z+=FMath::Sin(Fixture->Yaw)*Ahead*Sd+FMath::Cos(Fixture->Yaw)*Across*Sd;
    if(St==5)Fixture->Yaw+=.65*Sd;
   }
   const FVector At(Fixture->X,S47RoadTerrain::SurfaceY(Fixture->X-8000,Fixture->Z),Fixture->Z);
   if(bCrab)
   {
    Fixture->Body.ApplyCrab(true,At,Fixture->Yaw,Fixture->Yaw+.3*FMath::Sin(T*.7),T,T/3.,St==4);
    Fixture->MaxPlantError=FMath::Max(Fixture->MaxPlantError,Fixture->Body.Creature.CrabContacts.MaxPlantErrorCm);
    for(bool bStep:Fixture->Body.Creature.CrabContacts.bStep)Fixture->Contacts+=int32(bStep);
    Fixture->StagePlanted+=Fixture->Body.Creature.CrabContacts.PlantedLimbs;++Fixture->StageFrames;
   }
   else
   {
    const bool bRun=!bPale&&St==4;
    Fixture->Body.Apply(true,At,Fixture->Yaw,Fixture->Yaw+.25*FMath::Sin(T*.7),bPale?(PaleAhead!=0?.85:0.):St==2?.85:bRun?1.4:0.,T*3,T,bRun?FS47PaleBody::EPose::Chase:FS47PaleBody::EPose::Walk);
    const auto& Plant=Fixture->Body.Creature.Contacts;
    Fixture->Contacts+=int32(Plant.bLeft)+int32(Plant.bRight);
    Fixture->MaxPlantError=FMath::Max(Fixture->MaxPlantError,Plant.MaxPlantErrorCm);
   }
   Fixture->StageError=FMath::Max(Fixture->StageError,bCrab?Fixture->Body.Creature.CrabContacts.MaxPlantErrorCm:Fixture->Body.Creature.Contacts.MaxPlantErrorCm);
   if(FParse::Param(FCommandLine::Get(),TEXT("S47CreatureFace"))&&Fixture->Body.Creature.Mesh.IsValid())
   {
    // Right up to the face, with the dots shown by day so they can be set against it.
    S47EyeGlint::bTestAlways=true;
    auto* Skin=Fixture->Body.Creature.Mesh.Get();
    const FVector Head=S47Three::ToThree(Skin->GetBoneLocationByName(TEXT("head"),EBoneSpaces::WorldSpace));
    const FVector Out=S47Three::ToThree(Skin->GetRightVector()*100.).GetSafeNormal();
    const FVector E=Head+Out*.55+FVector(0,.05,0);const FVector D2=Head+FVector(0,.05,0)-E;
    Main->Player->Place(E.X,E.Z,FMath::Atan2(-D2.X,-D2.Z));Main->Player->Eye=E.Y-Main->Player->FloorY;Main->Player->Pitch=FMath::Atan2(D2.Y,FVector2D(D2.X,D2.Z).Size());
    if(St!=Fixture->Last)Fixture->Last=St;
    return true;
   }
   // The camera holds a quarter view from ahead, at the player's height.
   const double Cam=Fixture->Yaw+.7,Dist=bCrab?3.4:4.6;
   const FVector Eye(At.X+FMath::Cos(Cam)*Dist,At.Y+1.62,At.Z+FMath::Sin(Cam)*Dist),To(At.X,At.Y+(bCrab?.5:1.2),At.Z);
   const FVector D=To-Eye;
   Main->Player->Place(Eye.X,Eye.Z,FMath::Atan2(-D.X,-D.Z));Main->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   const TCHAR* const Who=bCrab?TEXT("crab"):bPale?TEXT("pale"):TEXT("tall");
   if(St!=Fixture->Last)
   {
    UE_LOG(LogTemp,Display,TEXT("S47: creature preview %s stage %d done, worst planted %.2f cm"),Who,Fixture->Last,Fixture->StageError);
    if(bCrab&&Fixture->StageFrames>0)UE_LOG(LogTemp,Display,TEXT("S47: creature preview crab stage %d: on average %.2f of 4 limbs on the ground"),Fixture->Last,Fixture->StagePlanted/Fixture->StageFrames);
    Fixture->StageError=Fixture->StagePlanted=0;Fixture->StageFrames=0;Fixture->Last=St;
   }
   if(T>=(bPale?29.4:bTallClips?55.4:17.4)&&!Fixture->bReported)
   {
    Fixture->bReported=true;
    UE_LOG(LogTemp,Display,TEXT("S47: creature preview COMPLETE %s: %d steps, worst planted error %.3f cm, skin rendered %d, clips %d"),Who,Fixture->Contacts,Fixture->MaxPlantError,Fixture->Body.Rendered(),Fixture->Body.Creature.Clips.IsValid());
   }
   return true;
  }
  const int32 Stage=T<2?0:T<4?1:T<8?2:T<11?3:T<14?4:T<15.2?5:6;
  const double Travel=FMath::Clamp(T-4.,0.,4.)*1.15+FMath::Clamp(T-8.,0.,3.)*2.1;
  const FVector Feet(7885-Travel,S47RoadTerrain::SurfaceY(-115-Travel,522),522);
  const double Yaw=PI+(Stage==4?FMath::Clamp((T-11.)/2.,0.,1.)*.8:Stage>4?.8:0.);
  const auto Pose=Stage==1?FS47PaleBody::EPose::Listen:Stage==3?FS47PaleBody::EPose::Chase:Stage==5?FS47PaleBody::EPose::Grab:FS47PaleBody::EPose::Walk;
  const FVector Contact=Feet+FVector(FMath::Cos(Yaw)*.9,Main->Player->Eye*.85,FMath::Sin(Yaw)*.9);
  Fixture->Body.Apply(true,Feet,Yaw,Yaw+.25*FMath::Sin(T),Stage==2?.85:Stage==3?1.4:0.,T*3,T,Pose,
   Stage==5?(T-14.)/.7:-1,TOptional<FVector>(S47Three::ToUE(Contact)));
  const auto& Plant=Fixture->Body.Creature.Contacts;
  Fixture->Contacts+=int32(Plant.bLeft)+int32(Plant.bRight);
  Fixture->MaxPlantError=FMath::Max(Fixture->MaxPlantError,Plant.MaxPlantErrorCm);
  Fixture->MaxPlantAngle=FMath::Max(Fixture->MaxPlantAngle,Plant.MaxPlantAngleDeg);
  Fixture->MaxSoleProbeError=FMath::Max(Fixture->MaxSoleProbeError,Plant.MaxSoleProbeErrorCm);
  if (T>=Fixture->NextLog)
  { Fixture->NextLog=T+.5; UE_LOG(LogTemp,Display,TEXT("S47: creature preview sample t=%.3f stage=%d travel=%.3f m plantedError=%.4f cm maxError=%.4f cm angle=%.6f deg maxAngle=%.6f deg soleProbe=%.4f cm maxSoleProbe=%.4f cm footYaw=(%.3f,%.3f) contacts=%d valid=%d rendered=%d"),T,Stage,Travel,Plant.MaxPlantErrorCm,Fixture->MaxPlantError,Plant.MaxPlantAngleDeg,Fixture->MaxPlantAngle,Plant.MaxSoleProbeErrorCm,Fixture->MaxSoleProbeError,Plant.RotationUE[0].Rotator().Yaw,Plant.RotationUE[1].Rotator().Yaw,Fixture->Contacts,Plant.bValid?1:0,Fixture->Body.Rendered()?1:0); }
  // Explicit model fixture camera follows the ordinary supported root; never claims AI/player capture.
  Main->Player->Place(Feet.X-3.5,Feet.Z,-PI/2);Main->Player->Pitch=-.06;
  if (Stage!=Fixture->Last)
  { Fixture->Last=Stage; UE_LOG(LogTemp,Display,TEXT("S47: creature preview stage %d (idle/listen/walk/run/turn/grab/release), skin rendered %d, actual travel %.2f m; model-only fixture"),Stage,Fixture->Body.Rendered()?1:0,Travel); }
  if (T>=17)
  { UE_LOG(LogTemp,Display,TEXT("S47: creature preview COMPLETE: skin rendered %d; original rig, actual travel and model-only phases; no AI/contact-clearance claim"),Fixture->Body.Rendered()?1:0); return false; }
  return true;
 }));
}
