#include "S47DevWavesInternal.h"

void FS47DevWaves::BuildGun()
{
 using namespace S47DevWavesLocal;
 DropGun();
 AS47Walker* W=Shooter.Get();
 AS47Web* Web=M?M->Web.Get():nullptr;
 if(!W||!Web||!W->GetRootComponent()||!Web->GetRootComponent())return;
 Fx=MakeShared<FS47DevWaveFx>();
 FS47DevWaveFx& F=*Fx;
 F.M=M;F.Walker=W;F.Web=Web;
 F.Cam=W->FindComponentByClass<UCameraComponent>();
 const auto Asset=[](const TCHAR* Name){return LoadObject<UStaticMesh>(nullptr,*(FString(AssetRoot)+Name+TEXT(".")+Name));};
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 UMaterialInterface* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 UMaterialInterface* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
 UMaterialInterface* Soft=LoadObject<UMaterialInterface>(nullptr,*(FString(AssetRoot)+TEXT("Materials/M_DevWaves_Soft.M_DevWaves_Soft")));
 UMaterialInterface* MarkBase=LoadObject<UMaterialInterface>(nullptr,*(FString(AssetRoot)+TEXT("Materials/M_DevWaves_Decal.M_DevWaves_Decal")));
 UStaticMesh* GunMesh=Asset(TEXT("SM_DevWaves_Carbine"));
 UStaticMesh* MagMesh=Asset(TEXT("SM_DevWaves_Mag"));
 UStaticMesh* BoltMesh=Asset(TEXT("SM_DevWaves_Bolt"));
 UStaticMesh* ChargeMesh=Asset(TEXT("SM_DevWaves_Charge"));
 UStaticMesh* CasingMesh=Asset(TEXT("SM_DevWaves_Casing"));
 UStaticMesh* CrateMesh=Asset(TEXT("SM_DevWaves_Crate"));
 F.CubeMesh=Cube;F.CasingMesh=CasingMesh;F.MagMesh=MagMesh;F.LitMat=Lit;F.MarkMat=MarkBase;
 F.bModel=GunMesh&&MagMesh&&BoltMesh&&ChargeMesh;
 // The view itself (the walker's camera): the gun hangs under it and turns with the look, the kick and the shake.
 USceneComponent* Eye=F.Cam.IsValid()?static_cast<USceneComponent*>(F.Cam.Get()):W->GetRootComponent();
 USceneComponent* Holder=NewObject<USceneComponent>(W);
 Holder->SetupAttachment(Eye);Holder->SetMobility(EComponentMobility::Movable);Holder->RegisterComponent();
 F.Holder=Holder;F.Parts.Add(Holder);
 // The gun is drawn with its own field of view (the engine's first-person primitives), so it keeps its shape whatever the view does.
 F.bFpFov=F.Cam.IsValid()&&!FParse::Param(FCommandLine::Get(),TEXT("S47DevWavesNoFp"));
 if(F.bFpFov){F.Cam->SetEnableFirstPersonFieldOfView(true);F.Cam->SetFirstPersonFieldOfView(74.f);}
 const bool bFp=F.bFpFov;
 const auto Part=[&F,W,Holder,bFp](UStaticMesh* Mesh,const FVector& AtCm,const FVector& SizeM)
 {
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W);
  C->SetupAttachment(Holder);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
  C->bVisibleInReflectionCaptures=false;C->bVisibleInRealTimeSkyCaptures=false;C->bAffectDistanceFieldLighting=false;
  C->SetLightingChannels(true,true,false); // (the second channel: the small light that falls on the gun alone)
  if(bFp)C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
  C->SetRelativeLocation(AtCm);C->SetRelativeScale3D(SizeM);
  C->RegisterComponent();
  F.Parts.Add(C);
  return C;
 };
 if(F.bModel)
 {
  F.CarbineParts.Add(Part(GunMesh,FVector::ZeroVector,FVector::OneVector));
  F.MagComp=Part(MagMesh,FVector::ZeroVector,FVector::OneVector);
  F.BoltComp=Part(BoltMesh,FVector::ZeroVector,FVector::OneVector);
  F.ChargeComp=Part(ChargeMesh,FVector::ZeroVector,FVector::OneVector);
  F.CarbineParts.Add(F.MagComp);F.CarbineParts.Add(F.BoltComp);F.CarbineParts.Add(F.ChargeComp);
 }
 else if(Cube)
 {
  // No model in this build: boxes stand in (a box is one metre: the scale is the size in metres).
  const auto Tint=[Lit,W](const FLinearColor& Shade,float Rough)
  {
   UMaterialInstanceDynamic* Mat=Lit?UMaterialInstanceDynamic::Create(Lit,W):nullptr;
   if(Mat){Mat->SetVectorParameterValue(TEXT("Color"),Shade);Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);}
   return Mat;
  };
  UMaterialInstanceDynamic* Steel=Tint(FLinearColor(.035f,.038f,.045f),.42f);
  UMaterialInstanceDynamic* Grip=Tint(FLinearColor(.07f,.045f,.03f),.8f);
  const auto Box=[&Part,&F,Cube](const FVector& AtCm,const FVector& SizeM,UMaterialInstanceDynamic* Mat){UStaticMeshComponent* C=Part(Cube,AtCm,SizeM);if(Mat)C->SetMaterial(0,Mat);F.CarbineParts.Add(C);return C;};
  Box(FVector(7,0,-5),FVector(.30,.05,.085),Steel);
  Box(FVector(42,0,-5.5),FVector(.48,.024,.024),Steel);
  Box(FVector(-3,0,-13),FVector(.045,.04,.12),Grip);
  F.MagComp=Box(FVector(12,0,-15),FVector(.035,.03,.13),Steel);
  Box(FVector(-19,0,-7),FVector(.22,.035,.06),Grip);
 }
 // INVASION-20261116: Tom's shotguns, each whole gun's mesh when this build has it (/Game/FPSShotguns_VOL3, never in Git; made in
 // UE 5.0: they may want a resave in the editor). Laid along the gun's +X by their own bounds: the long side forward (its +Y or
 // +X end the muzzle; -S47ShotgunFlip turns them about if the muzzle comes out at the stock), the top just under the sight line,
 // the stock's end at the cheek, about 0.9 m long unless the mesh already is a real size.
 for(int32 I=0;I<S47DevWaves::NumWeapons;++I)F.Muzzles[I]=MuzzleAt;
 for(int32 I=1;I<S47DevWaves::NumWeapons;++I)
 {
  const TCHAR* Path=S47DevWaves::Weapon(I).Mesh;
  UStaticMesh* Mesh=Path?LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
  if(!Mesh){UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %s: no %s in this build, the carbine's body stands in"),S47DevWaves::Weapon(I).Label,Path?Path:TEXT("mesh"));continue;}
  const S47DevWavesLocal::FGrip& G=S47DevWavesLocal::Grips[I];
  const FBox Bx=Mesh->GetBoundingBox();
  const FVector Sz=Bx.GetSize();
  double Yaw=Sz.Y>Sz.X?-90.:0.;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47ShotgunFlip")))Yaw+=180.;
  const FRotator R=FRotator(0,Yaw,0)+G.Rot;
  FBox Tb(ForceInit);
  for(int32 C=0;C<8;++C)Tb+=R.RotateVector(FVector(C&1?Bx.Max.X:Bx.Min.X,C&2?Bx.Max.Y:Bx.Min.Y,C&4?Bx.Max.Z:Bx.Min.Z));
  const double Len=FMath::Max(1.,double(Tb.GetSize().X));
  const double Scale=(Len>45.&&Len<150.?1.:92./Len)*G.Scale;
  const FVector At=FVector(-26.-Tb.Min.X*Scale,-(Tb.Min.Y+Tb.Max.Y)*.5*Scale,-2.5-Tb.Max.Z*Scale)+G.At;
  UStaticMeshComponent* C=Part(Mesh,At,FVector(Scale));
  C->SetRelativeRotation(R);
  C->SetVisibility(false);
  F.GunComp[I]=C;
  F.Muzzles[I]=FVector(At.X+Tb.Max.X*Scale,0.,-2.5-.22*Tb.GetSize().Z*Scale);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: %s from %s, %.0f cm long as made, scale %.2f, turned %.0f"),S47DevWaves::Weapon(I).Label,Path,Len,Scale,Yaw);
 }
 // A steady lamp under the barrel, so that what comes can be seen at night. Steady: it never flashes.
 {
  USpotLightComponent* L=NewObject<USpotLightComponent>(W);
  L->SetupAttachment(Holder);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(480.f);
  L->SetLightColor(S47Three::Hex(0xffe6c0));
  L->SetAttenuationRadius(48.f*100.f);L->SetOuterConeAngle(22.f);L->SetInnerConeAngle(9.f);
  L->SetCastShadows(true);
  L->SetRelativeLocation(LampAt+FVector(3,0,0));
  L->RegisterComponent();
  F.Lamp=L;F.Parts.Add(L);
 }
 // The muzzle's light: local (5 m), on for a twentieth of a second, never more than three a second, never with Calm flashes.
 {
  UPointLightComponent* L=NewObject<UPointLightComponent>(W);
  L->SetupAttachment(Holder);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(46.f);
  L->SetLightColor(S47Three::Hex(0xffc070));
  L->SetAttenuationRadius(500.f);L->SetCastShadows(false);
  L->SetRelativeLocation(MuzzleAt+FVector(14,0,0));
  L->SetVisibility(false);
  L->RegisterComponent();
  F.MuzzleLight=L;F.Parts.Add(L);
 }
 // A small steady light on the gun alone (its own lighting channel), so its shape reads in the dark as it would in the hand.
 {
  UPointLightComponent* L=NewObject<UPointLightComponent>(W);
  L->SetupAttachment(Holder);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(3.5f);
  L->SetSourceRadius(14.f);
  L->SetLightColor(S47Three::Hex(0xc8d8ff));
  L->SetAttenuationRadius(160.f);L->SetCastShadows(false);
  L->SetLightingChannels(false,true,false);
  L->SetRelativeLocation(FVector(18,-34,26));
  L->RegisterComponent();
  F.FillLight=L;F.Parts.Add(L);
 }
 USceneComponent* WorldRoot=Web->GetRootComponent();
 const auto Loose=[&F,Web,WorldRoot](UStaticMesh* Mesh)
 {
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Web);
  C->SetupAttachment(WorldRoot);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;C->bVisibleInReflectionCaptures=false;C->bVisibleInRealTimeSkyCaptures=false;
  C->SetVisibility(false);
  C->RegisterComponent();
  F.Parts.Add(C);
  return C;
 };
 // The soft sprites: glows (added light: flash, tracer, sparks, the aliens' light) and puffs (smoke, dust, the dark burst).
 if(Plane)for(int32 Pass=0;Pass<2;++Pass)
 {
  UMaterialInterface* Base=Pass==0?Glow:Soft;
  if(!Base)continue;
  TArray<FS47DevWaveSprite>& Pool=Pass==0?F.Glows:F.Softs;
  for(int32 I=0;I<(Pass==0?72:28);++I)
  {
   FS47DevWaveSprite S;
   UStaticMeshComponent* C=Loose(Plane);
   UMaterialInstanceDynamic* Mi=UMaterialInstanceDynamic::Create(Base,Web);
   Mi->SetScalarParameterValue(TEXT("Brightness"),0.f);
   C->SetMaterial(0,Mi);
   C->SetTranslucentSortPriority(Pass==0?3:2);
   S.Comp=C;S.Mid=Mi;
   Pool.Add(S);
  }
 }
 // The small things that fall: casings and chips.
 if(Cube)for(int32 I=0;I<44;++I)
 {
  FS47DevWaveBit B;
  UStaticMeshComponent* C=Loose(Cube);
  UMaterialInstanceDynamic* Mi=Lit?UMaterialInstanceDynamic::Create(Lit,Web):nullptr;
  if(Mi){Mi->SetScalarParameterValue(TEXT("Roughness"),.85f);Mi->SetScalarParameterValue(TEXT("NativeLighting"),1);}
  B.Comp=C;B.Mid=Mi;
  F.Bits.Add(B);
 }
 // The marks the rounds leave.
 if(MarkBase)for(int32 I=0;I<16;++I)
 {
  FS47DevWaveMark K;
  UDecalComponent* D=NewObject<UDecalComponent>(Web);
  D->SetupAttachment(WorldRoot);D->SetMobility(EComponentMobility::Movable);
  UMaterialInstanceDynamic* Mi=UMaterialInstanceDynamic::Create(MarkBase,Web);
  D->SetDecalMaterial(Mi);
  D->DecalSize=FVector(6.,8.,8.);
  D->SetVisibility(false);
  D->RegisterComponent();
  F.Parts.Add(D);
  K.Comp=D;K.Mid=Mi;
  F.Marks.Add(K);
 }
 // The supply crate and the steady lamp over it.
 if(CrateMesh||Cube)
 {
  UStaticMeshComponent* C=Loose(CrateMesh?CrateMesh:Cube);
  if(!CrateMesh)C->SetWorldScale3D(FVector(.5,.34,.3));
  C->SetCastShadow(true);
  F.CrateComp=C;
  USpotLightComponent* L=NewObject<USpotLightComponent>(Web);
  L->SetupAttachment(WorldRoot);L->SetMobility(EComponentMobility::Movable);
  L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(900.f);
  L->SetLightColor(S47Three::Hex(0x9cffb4));
  L->SetAttenuationRadius(900.f);L->SetOuterConeAngle(34.f);L->SetInnerConeAngle(16.f);
  L->SetCastShadows(false);
  L->SetVisibility(false);
  L->RegisterComponent();
  F.CrateLamp=L;F.Parts.Add(L);
 }
 // What the view does with the kick (and the sights' closer view): a layer on the walker's own, over whatever layer was there.
 F.PrevLayer=W->ViewLayer;F.PrevLayerOwner=W->ViewLayerOwner;W->ViewLayerOwner=&F;
 F.PrevMoveScale=W->MoveScale;
 {
  const TWeakPtr<FS47DevWaveFx> Weak=Fx;
  W->ViewLayer=[Weak](double LayerDt,double& LayerYaw,double& LayerPitch,float& LayerFov)
  {
   const TSharedPtr<FS47DevWaveFx> P=Weak.Pin();
   if(!P)return false;
   const double Yaw0=LayerYaw,Pitch0=LayerPitch;
   const float Fov0=LayerFov;
   if(P->PrevLayer&&!P->PrevLayer(LayerDt,LayerYaw,LayerPitch,LayerFov)){LayerYaw=Yaw0;LayerPitch=Pitch0;LayerFov=Fov0;}
   LayerPitch+=FMath::DegreesToRadians(P->Climb+P->ViewPitch.X);
   LayerYaw+=FMath::DegreesToRadians(P->ClimbYaw+P->ViewYaw.X);
   LayerFov*=P->FovK;
   return true;
  };
 }
 F.LoadSounds();
 // -S47DevWaves=auto: the bot, and where its pictures go
 if(AutoFlag())
 {
  F.bBot=true;
  const TCHAR* Cmd=FCommandLine::Get();
  FParse::Value(Cmd,TEXT("S47DevWavesShots="),F.ShotsDir);
  FParse::Value(Cmd,TEXT("S47DevWavesVideo="),F.VideoDir);
  FParse::Value(Cmd,TEXT("S47DevWavesTag="),F.Tag);
  FParse::Value(Cmd,TEXT("S47DevWavesVideoFrom="),F.VideoFrom);
  FParse::Value(Cmd,TEXT("S47DevWavesVideoLen="),F.VideoLen);
  if(!F.VideoDir.IsEmpty())F.ShotsDir.Reset();
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: a bot at the trigger (pictures: %s, video: %s)"),F.ShotsDir.IsEmpty()?TEXT("none"):*F.ShotsDir,F.VideoDir.IsEmpty()?TEXT("none"):*F.VideoDir);
 }
}

void FS47DevWaves::DropGun()
{
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 if(AS47Walker* W=F.Walker.Get())
 {
  W->ViewLayer=F.PrevLayer;W->ViewLayerOwner=F.PrevLayerOwner;
  W->MoveScale=F.PrevMoveScale;
  if(F.bBot){W->TestMove.Reset();W->bTestRun=false;}
 }
 if(F.bBot&&M)M->ZoomK=0;
 if(UCameraComponent* C=F.Cam.Get())
 {
  if(F.bFpFov)C->SetEnableFirstPersonFieldOfView(false);
  if(F.bSatSet){C->PostProcessSettings.bOverride_ColorSaturation=false;C->PostProcessSettings.ColorSaturation=FVector4(1,1,1,1);}
 }
 // (the children first: the holder is the first one in)
 for(int32 I=F.Parts.Num()-1;I>=0;--I)if(USceneComponent* C=F.Parts[I].Get())C->DestroyComponent();
 F.DropSounds();
 Fx.Reset();
}

// Where the gun is in the hand this frame: the hip, the sights, the run, the reload, and over them the kick, the sway, the walk,
// the breath, the landing, and a wall too near.
void FS47DevWaves::PoseGun(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 USceneComponent* Holder=F.Holder.Get();
 if(!W||!Holder)return;
 const bool bDead=Round.Phase==EPhase::Dead;
 const double Tick=FMath::Max(Dt,1e-4);
 if(S47InvasionSneak::On())if(USpotLightComponent* L=F.Lamp.Get())if(L->IsVisible()==GunLampDark())L->SetVisibility(!GunLampDark()); // (s47.inv.Sneak 0: not touched at all) // INV-SNEAK-20261202: the light key puts it out
 // ---- how the player moves and looks ----
 const FVector PosNow=S47Three::ToUE(W->Pos.X,W->FloorY,W->Pos.Z);
 if(!F.bPrevValid){F.PrevPos=PosNow;F.PrevYaw=W->Yaw;F.PrevPitch=W->Pitch;F.bPrevValid=true;}
 const FVector Went=PosNow-F.PrevPos;
 F.PrevPos=PosNow;
 double SpeedM=FVector2D(Went.X,Went.Y).Size()/100./Tick;
 if(SpeedM>12.)SpeedM=0; // (put somewhere else, not walked there)
 else F.PlayerVel=FVector(Went.X,Went.Y,0)/Tick;
 const double YawRate=FMath::Clamp(FMath::UnwindRadians(W->Yaw-F.PrevYaw)/Tick,-8.,8.),PitchRate=FMath::Clamp((W->Pitch-F.PrevPitch)/Tick,-8.,8.);
 F.PrevYaw=W->Yaw;F.PrevPitch=W->Pitch;
 F.MoveK+=(FMath::Clamp(SpeedM/1.9,0.,1.7)-F.MoveK)*FMath::Min(1.,Dt*9.);
 const bool bAir=W->InAir();
 const bool bWantsGun=F.bTrigger||Gun.Reload>0||(M&&M->ZoomK>.05);
 F.SprintK+=((SpeedM>2.45&&!bAir&&!bWantsGun&&!bDead?1.:0.)-F.SprintK)*FMath::Min(1.,Dt*(bWantsGun?16.:7.));
 const double ReloadF=Gun.ReloadFrac();
 F.ReloadK+=((Gun.Reload>0?FMath::Min(1.,FMath::Min(ReloadF/.1,(1.-ReloadF)/.07)):0.)-F.ReloadK)*FMath::Min(1.,Dt*16.);
 const double Zoom=M?M->ZoomK:0.;
 const double AdsWas=F.AdsK;
 F.AdsK=FMath::Clamp(Zoom*(1.-F.ReloadK)*(1.-F.SprintK)*(bDead?0.:1.),0.,1.);
 if(AdsWas<.25&&F.AdsK>=.25)F.Snd(TEXT("ads_in"),FS47Sound{.Gain=.35f,.Rate=float(Rnd(.95,1.08))});
 // ---- the view: the sights bring it closer (over the game's own closer look, which RMB holds), the gun keeps its own ----
 F.FovK=float(FMath::Lerp(1.,.7,F.AdsK)/FMath::Max(.2,1.-.55*Zoom));
 if(UCameraComponent* C=F.Cam.Get())
 {
  if(F.bFpFov)
  {
   const float Fp=float(FMath::Lerp(74.,48.,F.AdsK));
   C->SetFirstPersonFieldOfView(Fp);
   F.FpK=FMath::Tan(FMath::DegreesToRadians(double(C->FieldOfView)*.5))/FMath::Tan(FMath::DegreesToRadians(double(Fp)*.5));
  }
  // low health: the colour goes out of the world
  const double Low=HudText?double(HudText->LowK):0.;
  if(Low>.01||F.bSatSet)
  {
   const double Sat=1.-.6*Low;
   C->PostProcessSettings.bOverride_ColorSaturation=Low>.01;
   C->PostProcessSettings.ColorSaturation=FVector4(Sat,Sat,Sat,1.);
   F.bSatSet=Low>.01;
  }
 }
 W->MoveScale=F.PrevMoveScale*FMath::Lerp(1.,.55,F.AdsK);
 // ---- the springs ----
 F.KickBack.Step(Dt,13.,.62);F.KickPitch.Step(Dt,11.,.5);F.KickRoll.Step(Dt,9.,.5);F.KickSide.Step(Dt,10.,.6);
 F.ViewPitch.Step(Dt,7.,.65);F.ViewYaw.Step(Dt,7.,.65);F.Land.Step(Dt,5.5,.5);
 // the climb comes back down once the fire stops
 if(Age-LastShot>.12)
 {
  const double Back=FMath::Min(1.,Dt*7.);
  F.Climb-=F.Climb*Back;F.ClimbYaw-=F.ClimbYaw*Back;
 }
 // the gun follows the look a little late
 const double SwayS=FMath::Lerp(1.,.3,F.AdsK);
 F.SwayYaw+=(FMath::Clamp(YawRate*1.7,-5.,5.)*SwayS-F.SwayYaw)*FMath::Min(1.,Dt*10.);
 F.SwayPitch+=(FMath::Clamp(-PitchRate*1.5,-4.,4.)*SwayS-F.SwayPitch)*FMath::Min(1.,Dt*10.);
 F.SwayRoll+=(FMath::Clamp(-YawRate*1.3,-5.,5.)*SwayS-F.SwayRoll)*FMath::Min(1.,Dt*8.);
 if(F.bPrevAir&&!bAir)F.Land.Kick(-1.,5.5);
 else if(!F.bPrevAir&&bAir)F.Land.Kick(.35,5.5);
 F.bPrevAir=bAir;
 // the walk and the breath
 F.BobPhase+=SpeedM*Dt*7.2;
 const double BobS=F.MoveK*FMath::Lerp(1.,.12,F.AdsK)*(W->bHeadMotion?1.:.4)*(bAir?0.:1.);
 const double BobY=FMath::Sin(F.BobPhase*.5)*.5*BobS,BobZ=(.2-FMath::Abs(FMath::Sin(F.BobPhase*.5))*.42)*BobS,BobRoll=FMath::Sin(F.BobPhase*.5)*.9*BobS;
 const double BreathS=FMath::Lerp(1.,.4,F.AdsK);
 const double BrY=FMath::Sin(Age*1.07)*.07*BreathS,BrZ=FMath::Sin(Age*.83+1.)*.1*BreathS,BrPitch=FMath::Sin(Age*.9+.4)*.2*BreathS;
 // a wall too near: the gun comes back and up instead of going into it
 {
  double Want=0;
  if(UWorld* World=W->GetWorld())
  {
   FCollisionQueryParams Reach(SCENE_QUERY_STAT(S47DevWavesReach),true,W);
   FHitResult Hit;
   const FVector From=W->EyeUE();
   if(World->LineTraceSingleByChannel(Hit,From,From+W->ForwardUE()*96.,ECC_Visibility,Reach))Want=FMath::Clamp(96.-double(Hit.Distance),0.,44.);
  }
  F.Retract+=(Want-F.Retract)*FMath::Min(1.,Dt*12.);
 }
 F.DeadK+=((bDead?1.:0.)-F.DeadK)*FMath::Min(1.,Dt*5.);
 // ---- the poses, blended ----
 const double AdsE=F.AdsK*F.AdsK*(3.-2.*F.AdsK),RunE=F.SprintK*F.SprintK*(3.-2.*F.SprintK),RelE=F.ReloadK*F.ReloadK*(3.-2.*F.ReloadK);
 FVector Loc=FMath::Lerp(FVector(22.,9.4,-10.3),FVector(15.5,0.,0.),AdsE);
 FRotator Rot=FMath::Lerp(FRotator(1.2,-1.6,-3.),FRotator::ZeroRotator,AdsE);
 Loc=FMath::Lerp(Loc,FVector(15.,8.,-15.5),RunE);
 Rot=FMath::Lerp(Rot,FRotator(22.,-38.,-12.),RunE);
 Loc+=FVector(-2.,-2.6,-3.4)*RelE;
 Rot+=FRotator(11.,-6.,22.)*RelE;
 Loc+=FVector(-F.KickBack.X-F.Retract*.8,F.KickSide.X+F.SwayYaw*.12+BobY+BrY,F.SwayPitch*.1+BobZ+BrZ+F.Land.X*2.8-F.Retract*.1-26.*F.DeadK);
 Rot+=FRotator(F.KickPitch.X+F.SwayPitch+BrPitch+F.Land.X*3.5+F.Retract*.55-38.*F.DeadK,F.SwayYaw,F.KickRoll.X+F.SwayRoll+BobRoll+25.*F.DeadK);
 Holder->SetRelativeLocationAndRotation(Loc,Rot);
 // ---- the parts that move: the bolt and its handle with every round, held back on the empty magazine ----
 F.ShotPulse=FMath::Max(0.,F.ShotPulse-Dt/.06);
 double BoltWant=0;
 if(Gun.Reload>0)BoltWant=ReloadF>=BeatAt(EBeat::BoltHome)?0.:ReloadF>=BeatAt(EBeat::BoltBack)?1.:F.bLockedBack?1.:0.;
 else if(Gun.Mag<=0){BoltWant=1;F.bLockedBack=true;}
 else
 {
  F.bLockedBack=false;
  BoltWant=F.ShotPulse>.6?(1.-F.ShotPulse)/.4:F.ShotPulse/.6;
 }
 F.BoltPos=Gun.Reload<=0&&Gun.Mag>0?BoltWant:FMath::FInterpConstantTo(F.BoltPos,BoltWant,Dt,BoltWant<F.BoltPos?1./.03:1./.07);
 if(UStaticMeshComponent* C=F.BoltComp.Get())C->SetRelativeLocation(FVector(-6.4*F.BoltPos,0,0));
 if(UStaticMeshComponent* C=F.ChargeComp.Get())C->SetRelativeLocation(FVector(-6.4*F.BoltPos,0,0));
 // the magazine: out and away, a new one up and home
 if(UStaticMeshComponent* MagC=F.MagComp.Get();MagC&&F.bModel)
 {
  const FVector Axis=FVector(.17,0,-1).GetSafeNormal();
  double Slide=0,Tip=0;
  bool bShown=Held==0; // (the carbine's magazine: hidden while a shotgun is in the hand)
  if(Gun.Reload>0&&bShown)
  {
   const double Out0=BeatAt(EBeat::MagOut),In1=BeatAt(EBeat::MagIn);
   if(ReloadF>=Out0&&ReloadF<Out0+.08){const double T=(ReloadF-Out0)/.08;Slide=17.*T*T;Tip=8.*T;}
   else if(ReloadF>=Out0+.08&&ReloadF<In1-.2)bShown=false;
   else if(ReloadF>=In1-.2&&ReloadF<In1){const double T=(ReloadF-(In1-.2))/.2,E=1.-FMath::Square(1.-T);Slide=21.*(1.-E);Tip=7.*(1.-E);}
  }
  const FRotator TipRot(Tip,0,0);
  MagC->SetRelativeLocationAndRotation(MagPivot+TipRot.RotateVector(-MagPivot)+Axis*Slide,TipRot);
  if(MagC->IsVisible()!=bShown)MagC->SetVisibility(bShown);
 }
 // the lights: the muzzle's goes out after its moment; the fill only as far as the night needs it
 F.MuzzleLeft-=Dt;
 if(UPointLightComponent* L=F.MuzzleLight.Get())if(F.MuzzleLeft<=0&&L->IsVisible())L->SetVisibility(false);
 {
  const double Hour=M&&M->Freeform?FMath::Fmod(M->Freeform->Clock(),86400.)/3600.:0.;
  F.DayK=FMath::Clamp(FMath::Min((Hour-5.5)/1.5,(19.5-Hour)/1.5),0.,1.);
  if(UPointLightComponent* L=F.FillLight.Get())L->SetIntensity(float(FMath::Lerp(3.5,.6,F.DayK)*FMath::Lerp(1.,.35,F.AdsK))); // (down the sights the eye looks along the gun's top: less, or it glares)
 }
}

void FS47DevWaves::Reload()
{
 if(!Gun.StartReload())return;
 LastBeat=0;
 if(Fx)
 {
  Fx->bMagGone=false;
  Fx->KickPitch.Kick(-.8,11.);
 }
}

// The reload in its beats: each has its sound and its small jolt in the hand. (The magazine let go slides out of view; one that
// falls and lies on the ground wants a mesh with its own middle.)
void FS47DevWaves::StepReload(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 const bool bWas=Gun.Reload>0;
 const bool bFull=Gun.Step(Dt);
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 if(Gun.ShellS>0)
 {
  // a shotgun: each shell thumbed in (the magazine's seating sound, lower), and the pump worked when it was loaded from empty
  for(int32 I=0;I<Gun.Loaded;++I){F.Snd(TEXT("mag_in"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.8,.86))},TEXT("switch"));F.KickPitch.Kick(.6,11.);F.KickRoll.Kick(.5,9.);}
  if(Gun.bRacked)
  {
   F.Snd(TEXT("bolt_pull"),FS47Sound{.Gain=.7f,.Rate=.8f},TEXT("rack_switch"));
   F.Snd(TEXT("bolt_release"),FS47Sound{.Gain=.75f,.Rate=.78f,.When=float(Gun.Gap*.5)},TEXT("metalTap"));
   F.KickBack.Kick(1.6,13.);
  }
  LastBeat=bFull?-1:0;
  return;
 }
 if(bWas&&!bFull)
 {
  const double Frac=Gun.ReloadFrac();
  const int32 Beat=int32(BeatOf(Frac));
  if(Beat!=LastBeat)
  {
   LastBeat=Beat;
   switch(EBeat(Beat))
   {
   case EBeat::MagOut:F.Snd(TEXT("mag_out"),FS47Sound{.Gain=.75f,.Rate=float(Rnd(.96,1.04))},TEXT("rack_switch"));F.KickRoll.Kick(1.2,9.);break;
   // (the bought take seats the magazine a quarter of a second in: it starts that much before the beat would)
   case EBeat::MagIn:F.Snd(TEXT("mag_in"),FS47Sound{.Gain=.8f,.Rate=float(Rnd(.96,1.04))},TEXT("switch"));F.KickPitch.Kick(1.3,11.);F.KickBack.Kick(-.7,13.);break;
   case EBeat::BoltBack:F.Snd(TEXT("bolt_pull"),FS47Sound{.Gain=.75f,.Rate=float(Rnd(.96,1.04))},TEXT("rack_switch"));F.KickBack.Kick(.9,13.);break;
   case EBeat::BoltHome:F.Snd(TEXT("bolt_release"),FS47Sound{.Gain=.85f,.Rate=float(Rnd(.96,1.04))},TEXT("metalTap"));F.KickBack.Kick(-1.1,13.);F.KickPitch.Kick(.7,11.);break;
   case EBeat::Lower: case EBeat::Raise: case EBeat::Num: default:break;
   }
  }
 }
 if(bFull)LastBeat=-1;
}

// What a round does to the world where it lands: dust off the ground, sparks off metal, chips off the wall; a mark that fades.
void FS47DevWaves::Strike(const FHitResult& Wall,const FVector& DirUE)
{
 using namespace S47DevWavesLocal;
 if(!Fx||!M)return;
 FS47DevWaveFx& F=*Fx;
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const FVector At=Wall.ImpactPoint,N=Wall.ImpactNormal.GetSafeNormal();
 const FVector Out=(DirUE-2.*FVector::DotProduct(DirUE,N)*N).GetSafeNormal();
 const ESurf Surf=SurfOf(Wall);
 const FVector AtM=S47Three::ToThree(At);
 // what the sprites show by day and by night: unlit puffs would glow in the dark, so the night dims them
 const float Lit=float(FMath::Lerp(.035,.5,F.DayK));
 const double GroundCm=Shooter.IsValid()?Shooter->FloorY*100.:At.Z;
 UStaticMesh* Cube=F.CubeMesh.Get();
 if(Surf==ESurf::Metal)
 {
  F.Snd(TEXT("impact_metal"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.9,1.12)),.At=AtM},TEXT("metalTap"));
  if(FS47DevWaveSprite* S=F.Spark(false,At+N*2.,FVector::ZeroVector,FLinearColor(1.f,.8f,.5f),16.,5.,.06,bCalm?1.:4.))S->Pow=.5;
  for(int32 I=0;I<8;++I)
   if(FS47DevWaveSprite* S=F.Spark(false,At+N*1.5,(Out*Rnd(.3,1.)+N*Rnd(.2,.8)+FMath::VRand()*.55).GetSafeNormal()*Rnd(220.,620.),FLinearColor(1.f,.72f,.3f),1.2,.6,Rnd(.2,.42),bCalm?1.2:4.5))
   {S->bAlong=true;S->bVel=true;S->Len0=9.;S->Len1=3.;S->Gravity=700.;S->Drag=1.2;S->Pow=.7;}
  F.Mark(At,N,5.,FLinearColor(.02f,.02f,.022f),.8,7.);
 }
 else if(Surf==ESurf::Stone)
 {
  F.Snd(TEXT("impact_concrete"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.9,1.12)),.At=AtM},TEXT("thudSoft"));
  for(int32 I=0;I<3;++I)
   if(FS47DevWaveSprite* S=F.Spark(true,At+N*3.,(N*Rnd(40.,120.)+FMath::VRand()*40.),FLinearColor(.5f,.49f,.46f),Rnd(8.,14.),Rnd(38.,60.),Rnd(.45,.75),Lit,.34)){S->Drag=3.;S->Pow=1.3;}
  for(int32 I=0;I<2;++I)
   if(FS47DevWaveSprite* S=F.Spark(false,At+N*1.5,(Out+FMath::VRand()*.7).GetSafeNormal()*Rnd(200.,420.),FLinearColor(1.f,.75f,.4f),1.,.5,Rnd(.12,.25),bCalm?.8:2.5))
   {S->bAlong=true;S->bVel=true;S->Len0=6.;S->Len1=2.;S->Gravity=700.;S->Pow=.7;}
  if(Cube)
  {
   const FLinearColor Grey(.33f,.32f,.3f);
   for(int32 I=0;I<5;++I)F.Throw(Cube,At+N*2.,(N*Rnd(.5,1.2)+FMath::VRand()*.6)*Rnd(120.,300.),FVector(Rnd(.008,.022),Rnd(.008,.02),Rnd(.004,.012)),Rnd(1.2,2.2),GroundCm+.4,&Grey);
  }
  F.Mark(At,N,7.5,FLinearColor(.035f,.034f,.032f),.85,8.);
 }
 else
 {
  F.Snd(TEXT("impact_dirt"),FS47Sound{.Gain=.6f,.Rate=float(Rnd(.9,1.12)),.At=AtM},TEXT("thudSoft"));
  for(int32 I=0;I<4;++I)
   if(FS47DevWaveSprite* S=F.Spark(true,At+N*4.,(N*Rnd(70.,190.)+FMath::VRand()*45.),FLinearColor(.46f,.38f,.28f),Rnd(10.,16.),Rnd(55.,90.),Rnd(.6,1.),Lit,.36)){S->Drag=2.6;S->Pow=1.3;S->Gravity=-12.;}
  if(Cube)
  {
   const FLinearColor Clod(.2f,.15f,.1f);
   for(int32 I=0;I<4;++I)F.Throw(Cube,At+N*2.,(N*Rnd(.8,1.6)+FMath::VRand()*.5)*Rnd(140.,320.),FVector(Rnd(.008,.02),Rnd(.008,.02),Rnd(.006,.014)),Rnd(1.,1.8),GroundCm+.4,&Clod);
  }
  F.Mark(At,N,9.,FLinearColor(.03f,.024f,.018f),.7,8.);
 }
 if(F.Snapped.Contains(TEXT("muzzle")))F.Snap(TEXT("impact"),Age);
}

// A shot: somewhere inside the spread round the view's line, to the nearest alien on it unless something of the world stands
// before it; and everything a shot does to the hand, the eye and the ear.
void FS47DevWaves::Fire(bool bPulled)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!W||!World||!Fx)return;
 FS47DevWaveFx& F=*Fx;
 if(F.SprintK>.4)return; // the gun is still coming up from the run
 const FWeapon& Wp=Weapon(Held);
 // a pump or a break-open gun fires once a pull; the carbine and the drums as long as it is held
 if(!bPulled&&Wp.Gap>=.5)return;
 if(!Gun.Fire())
 {
  // Empty: the trigger clicks, and the magazine is changed.
  if(bPulled&&Gun.Mag<=0&&Gun.Reload<=0)
  {
   F.Snd(TEXT("dry_click"),FS47Sound{.Gain=.8f},TEXT("click"));
   Reload();
  }
  return;
 }
 ++ShotSerial;
 const bool bShotgun=Wp.Pellets>1;
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const bool bFast=Age-LastShot<.2;
 const double Ads=F.AdsK,K=Wp.Kick;
 const FVector Fwd=W->ForwardUE();
 FVector Right=FVector::RightVector,Up=FVector::UpVector;
 if(const UCameraComponent* C=F.Cam.Get()){Right=C->GetRightVector();Up=C->GetUpVector();}
 const double Deg=Spread.Deg(Ads,F.MoveK)*(W->bCrouch?.8:1.);
 // ---- the hand and the eye (each gun its own kick) ----
 F.KickBack.Kick(FMath::Lerp(3.1,1.2,Ads)*K,13.);
 F.KickPitch.Kick(FMath::Lerp(2.3,.5,Ads)*K,11.);
 F.KickRoll.Kick((Rnd()-.5)*FMath::Lerp(3.,.8,Ads)*K,9.);
 F.KickSide.Kick((Rnd()-.5)*FMath::Lerp(.7,.15,Ads)*K,10.);
 F.ViewPitch.Kick(FMath::Lerp(.5,.34,Ads)*K,7.);
 F.ViewYaw.Kick((Rnd()-.42)*FMath::Lerp(.5,.3,Ads)*K,7.);
 F.Climb=FMath::Min(5.5*FMath::Max(1.,K*.7),F.Climb+FMath::Lerp(.24,.15,Ads)*K*(bShotgun?2.2:1.));
 F.ClimbYaw=FMath::Clamp(F.ClimbYaw+(Rnd()-.44)*FMath::Lerp(.2,.12,Ads)*K,-2.2,2.2);
 F.ShotPulse=1;
 Spread.Shot(Ads);
 if(W->bHeadMotion)W->Shake=FMath::Max(W->Shake,FMath::Lerp(.2,.13,Ads)*(bShotgun?1.8:1.));
 LastShot=Age;
 // ---- the ear: the crack, the body, the action, and the tail the place gives it (the open yard, or the walls); a shotgun lower and heavier ----
 const float Low=bShotgun?.78f:1.f,Loud=bShotgun?1.25f:1.f;
 F.Snd(TEXT("shot_transient"),FS47Sound{.Gain=.45f*Loud,.Rate=float(Rnd(.97,1.03))*Low},TEXT("metalTap"));
 F.Snd(TEXT("shot_body"),FS47Sound{.Gain=.66f*Loud,.Rate=float(Rnd(.96,1.04))*Low},TEXT("thudSoft"));
 F.Snd(TEXT("shot_mech"),FS47Sound{.Gain=.3f,.Rate=float(Rnd(.97,1.03))*Low});
 if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("shot"),.22f*Loud); // INVASION-CHIP-20261126: the 8-bit shot on the carbine's own
 if(bShotgun&&Wp.Gap>=.5) // the pump worked: back and home, the carbine's own bolt sounds lower
 {
  F.Snd(TEXT("bolt_pull"),FS47Sound{.Gain=.6f,.Rate=.8f,.When=float(Wp.Gap*.35)},TEXT("rack_switch"));
  F.Snd(TEXT("bolt_release"),FS47Sound{.Gain=.65f,.Rate=.78f,.When=float(Wp.Gap*.62)},TEXT("metalTap"));
  F.KickBack.Kick(1.4,13.);
 }
 {
  const float TailK=bFast?.38f:1.f;
  F.Snd(TEXT("shot_tail_yard"),FS47Sound{.Gain=float(.5*(1.-.75*F.Enclosed))*TailK*Loud*F.TailGain(TEXT("shot_tail_yard")),.Rate=Low});
  if(F.Enclosed>.12)F.Snd(TEXT("shot_tail_walls"),FS47Sound{.Gain=float(.55*F.Enclosed)*TailK*Loud*F.TailGain(TEXT("shot_tail_walls")),.Rate=Low});
  TailOwed=bFast?Age:-1.; // (a burst's last round gets its whole tail once the fire stops: StepSound)
 }
 // ---- the muzzle: a small bright star and a wisp of smoke; its light on the world only as often as the flash limit lets it ----
 const FVector MuzzleUE=F.GunPoint(F.MuzzleCm);
 const double Big=(F.bFpFov?F.FpK:1.)*(bShotgun?1.6:1.);
 const double FlashLife=FMath::Max(.045,1.7*FApp::GetDeltaTime());
 bool bLit=false;
 if(FlashMay(Age,LastFlash,bCalm))if(UPointLightComponent* L=F.MuzzleLight.Get())
 {
  LastFlash=Age;F.MuzzleLeft=FMath::Max(.05,1.7*FApp::GetDeltaTime());
  L->SetVisibility(true);
  bLit=true;
 }
 {
  const float Hot=bCalm?.6f:Ads>.5?2.1f:2.9f;
  const FLinearColor Flame(1.f,.74f,.4f);
  if(FS47DevWaveSprite* S=F.Spark(false,MuzzleUE+Fwd*4.,FVector::ZeroVector,Flame,8.*Big,4.5*Big,FlashLife,Hot))S->Pow=.6;
  if(FS47DevWaveSprite* S=F.Spark(false,MuzzleUE+Fwd*8.*Big,FVector::ZeroVector,FLinearColor(1.f,.6f,.25f),3.4*Big,2.2*Big,FlashLife,Hot))
  {S->bAlong=true;S->Axis=Fwd;S->Len0=16.*Big;S->Len1=9.*Big;S->Pow=.6;}
  const double Spin=Rnd()*UE_DOUBLE_PI;
  for(int32 I=0;I<(bShotgun?5:3);++I)
  {
   const double A=Spin+I*(2.*UE_DOUBLE_PI/(bShotgun?5.:3.))+Rnd(-.3,.3);
   const FVector Ray=(Right*FMath::Cos(A)+Up*FMath::Sin(A)+Fwd*.35).GetSafeNormal();
   if(FS47DevWaveSprite* S=F.Spark(false,MuzzleUE+Ray*3.6*Big,FVector::ZeroVector,Flame,2.3*Big,1.4*Big,FlashLife,Hot*.8f))
   {S->bAlong=true;S->Axis=Ray;S->Len0=Rnd(7.5,11.5)*Big;S->Len1=4.5*Big;S->Pow=.6;}
  }
  const float Lit=float(FMath::Lerp(.04,.45,F.DayK));
  for(int32 I=0;I<(bShotgun?3:1);++I)
   if(FS47DevWaveSprite* S=F.Spark(true,MuzzleUE+Fwd*8.,Fwd*Rnd(50.,90.)+Up*Rnd(25.,45.)+Right*Rnd(-14.,14.)+F.PlayerVel*.5,FLinearColor(.62f,.6f,.58f),7.*Big,Rnd(30.,44.)*(bShotgun?1.5:1.),Rnd(.5,.8),Lit,.2)){S->Drag=2.2;S->Pow=1.4;}
 }
 // ---- the rounds: one for the carbine, a spread of shot for a shotgun (each pellet its own line, its own hit) ----
 int32 Kills=0;
 for(int32 P=0;P<FMath::Max(1,Wp.Pellets);++P)
 {
  const double ConeDeg=bShotgun?Wp.Spread+Deg*.5:Deg;
  const double Cone=FMath::Tan(FMath::DegreesToRadians(ConeDeg))*FMath::Sqrt(Rnd()),Turn=Rnd()*2.*UE_DOUBLE_PI;
  const FVector AimUE=(Fwd+Right*(FMath::Cos(Turn)*Cone)+Up*(FMath::Sin(Turn)*Cone)).GetSafeNormal();
  const bool bTracer=bShotgun?P<3:(ShotSerial%3==1||!bFast);
  Pellet(AimUE,bTracer,!bShotgun||P<4,Kills);
 }
 // the casing (or the shell): out to the right, up and back, ringing where it lands
 if(UStaticMesh* Case=F.CasingMesh.Get())
  if(FS47DevWaveBit* B=F.Throw(Case,F.GunPoint(PortAt),F.PlayerVel+Right*Rnd(150.,230.)+Up*Rnd(110.,180.)-Fwd*Rnd(10.,70.),FVector(bShotgun?1.9:1.15),4.,W->FloorY*100.+.6))
  {
   static const TCHAR* const Tinks[]={TEXT("casing_1"),TEXT("casing_2"),TEXT("casing_3")};
   B->Tink=Tinks[ShotSerial%3];B->TinkGain=.3f;B->Bounce=.38;
  }
 if(bLit&&FightAge>2.55&&!F.Snapped.Contains(TEXT("muzzle")))F.Snap(TEXT("muzzle"),Age);
 else if(Ads>.9&&F.Snapped.Contains(TEXT("alienhit")))F.Snap(TEXT("adsfire"),Age);
}

// One round or one pellet: to the nearest figure on its line unless something of the world stands before it.
void FS47DevWaves::Pellet(const FVector& AimUE,bool bTracer,bool bMarks,int32& Kills)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!W||!World||!Fx)return;
 FS47DevWaveFx& F=*Fx;
 const FWeapon& Wp=Weapon(Held);
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const FVector EyeUE=W->EyeUE();
 const FVector Eye=S47Three::ToThree(EyeUE);
 const FVector Dir=FVector(AimUE.X,AimUE.Z,AimUE.Y).GetSafeNormal();
 FCollisionQueryParams Line(SCENE_QUERY_STAT(S47DevWavesShot),true,W);
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)for(const auto& Part:B->Body.All)if(const auto* Own=Part.Get())Line.AddIgnoredComponent(Own);
 FHitResult Wall;
 const double Far=Wp.Reach>0?FMath::Min(double(Range),Wp.Reach):double(Range); // (a shotgun's shot is spent within its reach)
 double Reach=Far;
 const bool bWall=World->LineTraceSingleByChannel(Wall,EyeUE,EyeUE+AimUE*(Far*100.),ECC_Visibility,Line);
 if(bWall)Reach=double(Wall.Distance)/100.;
 FS47DevWaveBody* Struck=nullptr;
 double StruckAt=Reach+.3;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B->bOut||B->Fall>=0||B->Arrive>0)continue;
  const double Along=RayBody(Eye,Dir,B->At,HeightOf(B->Kind),RadiusOf(B->Kind));
  if(Along>=0&&Along<StruckAt){StruckAt=Along;Struck=B.Get();}
 }
 const FVector EndUE=EyeUE+AimUE*((Struck?StruckAt:Reach)*100.);
 // a tracer: a thin bright line that flies, not a light
 if(bTracer)
 {
  const FVector From=F.GunPoint(F.MuzzleCm)+AimUE*140.;
  const double Len=FVector::Dist(From,EndUE);
  if(Len>320.)
  {
   const FVector Along=(EndUE-From)/Len;
   if(FS47DevWaveSprite* S=F.Spark(false,From,Along*17000.,FLinearColor(1.f,.62f,.25f),Wp.Pellets>1?1.8:2.6,Wp.Pellets>1?1.8:2.6,FMath::Min(Len/17000.,.4),bCalm?1.:3.4))
   {S->bAlong=true;S->Axis=Along;S->Len0=S->Len1=FMath::Min(280.,Len*.5);S->Pow=.12;}
  }
 }
 if(!Struck)
 {
  if(bWall&&bMarks)Strike(Wall,AimUE);
  return;
 }
 // ---- a figure struck: no gore: a dark burst and its own cold light, and it gives with the round ----
 const FVector HitM=Eye+Dir*StruckAt,HitUE=S47Three::ToUE(HitM);
 const bool bHead=HeadShot(Struck->Kind,HitM.Y-Struck->At.Y);
 Struck->Hp-=ShotDamage(bHead)*FMath::Max(1,Wp.Damage);
 Struck->bStruckNow=true;
 const float Voice=float(Struck->Kind==EKind::Tall?.72:Struck->Kind==EKind::Small?1.28:Struck->Kind==EKind::Crab?1.1:Struck->Kind==EKind::Cosmic?.6:Struck->Kind==EKind::Nordic?.85:1.)*float(Rnd(.95,1.06));
 if(FS47DevWaveSprite* S=F.Spark(false,HitUE-AimUE*6.,FVector::ZeroVector,FLinearColor(.6f,.92f,1.f),26.,9.,.13,bCalm?.9:2.8))S->Pow=.8;
 if(FS47DevWaveSprite* S=F.Spark(false,HitUE-AimUE*4.,FVector::ZeroVector,FLinearColor(.45f,.8f,1.f),15.,24.,.45,bCalm?.4:1.))S->Pow=1.6;
 if(bMarks)for(int32 I=0;I<2;++I)
  if(FS47DevWaveSprite* S=F.Spark(true,HitUE-AimUE*5.,AimUE*Rnd(40.,110.)+FMath::VRand()*55.,FLinearColor(.012f,.014f,.018f),10.,Rnd(34.,48.),Rnd(.3,.45),.02,.6)){S->Drag=3.;S->Pow=1.2;}
 if(UStaticMesh* Cube=F.CubeMesh.Get();Cube&&bMarks)
 {
  const FLinearColor Dark(.01f,.011f,.014f);
  for(int32 I=0;I<6;++I)F.Throw(Cube,HitUE,(AimUE*.5+FMath::VRand()).GetSafeNormal()*Rnd(120.,300.),FVector(Rnd(.008,.02)),Rnd(.5,.9),W->FloorY*100.+.4,&Dark);
 }
 // (which way the round turned it: struck off its middle, it twists that way)
 const FVector2D Across(-Dir.Z,Dir.X);
 const double Off=FVector2D::DotProduct(FVector2D(HitM.X-Struck->At.X,HitM.Z-Struck->At.Z),Across.GetSafeNormal());
 Struck->Twist.Kick(FMath::Clamp(Off*30.,-12.,12.),4.8);
 if(HudText){HudText->HitK=1;}
 if(Struck->Hp<=0)
 {
  // down: by its own fall clip where its body has one, else the collapse in code (S47AlienAI::CollapseAt); never simply gone
  Struck->Fall=0;Struck->Speed=0;Struck->MoteWait=0;Struck->bFizzed=false;
  Struck->Side=Off>=0?1.:-1.;
  const TSharedPtr<FS47ClipBank>& Bank=Struck->Body.Creature.Clips;
  // PLAY-1126-14 (s47.invasion.Anim2): any skinned figure (not the crab on the pale body) falls by a fall clip its body has (the Pale
  // One's and the Nordic's retargeted from the Tall One's), else it crumples; 0: only the kinds whose profile names the clip, else
  // the collapse in code that tips the whole body over.
  const bool bAnim2=!bWatching&&S47InvasionAnim2::On(); // F1: INVASION's own round only
  const bool bClipKind=S47AlienAI::Profile(Struck->Kind).Death==ES47Clip::Fall||(bAnim2&&Struck->Kind!=EKind::Crab&&Struck->Kind!=EKind::Cosmic);
  Struck->ClipFall=bClipKind&&!Struck->Statue.IsValid()&&Bank&&Bank->Has(ES47Clip::Fall)?Bank->Seconds(ES47Clip::Fall):0.;
  // F7: whether it crumples is settled here, its bones checked now, so that it never changes its way down halfway
  Struck->bCrumple=bAnim2&&Struck->ClipFall<=0&&Struck->Kind!=EKind::Crab&&Struck->Kind!=EKind::Cosmic&&Struck->Kind!=EKind::Small&&!Struck->Statue.IsValid()&&Struck->Body.Creature.CanCrumple();
  Struck->CrumpleBase.Reset();Struck->bCrumpleSettled=false;
  Struck->Brain.State=S47AlienAI::EState::Dead;
  ++Kills;
  const int32 Got=Round.Killed(Struck->Kind,bHead);
  // INVASION-VOICES-20261116: its own death voice when staged (the shooter's own death sound otherwise)
  const FVector Ear(W->Pos.X,W->FloorY+1.6,W->Pos.Z);
  if(!Voices||!Voices->Say(Struck->Kind,S47InvasionVoice::EEvent::Death,Struck->At+FVector(0,HeightOf(Struck->Kind)*.7,0),Ear,Age,int32(GetTypeHash(Struck))))
   F.Snd(TEXT("alien_death"),FS47Sound{.Gain=.7f,.Rate=Voice,.At=Struck->At+FVector(0,HeightOf(Struck->Kind)*.7,0)},TEXT("alienRadio"));
  F.Snd(TEXT("kill_marker"),FS47Sound{.Gain=.5f},TEXT("switch"));
  if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("explosion"),.42f); // INVASION-CHIP-20261126
  if(W->bHeadMotion&&StruckAt<7.)W->Shake=FMath::Max(W->Shake,.35);
  if(HudText)
  {
   HudText->KillK=1;HudText->bHeadKill=bHead;HudText->GotK=1;
   HudText->Got=FString::Printf(TEXT("+%d  %s%s"),Got,*FString(S47DevWavesLocal::KindName(Struck->Kind)).ToUpper(),bHead?TEXT("  /  HEAD"):TEXT(""));
  }
  F.Snap(TEXT("kill"),Age);
  // (the wave was cleared by this one: the next is announced, and a crate is marked)
  if(Round.Phase==EPhase::Banner)
  {
   SpawnSerial=0;SpawnWait=0;
   // INVASION-CHIP-20261126: the SID jingle instead when the chip dress has it (FS47InvasionChip, with the 8-bit goal)
   if(!Stage||!Stage->ChipClearJingle())F.Snd(TEXT("wave_clear"),FS47Sound{.Gain=.65f,.When=.35f},TEXT("switch"));
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: wave %d cleared, score %d, health %d"),Round.Wave-1,Round.Score,Round.Health);
  }
 }
 else
 {
  // INVASION-VOICES-20261116: the round's own impact, and its voice over it (softer then)
  const bool bSaid=Voices&&Voices->Say(Struck->Kind,S47InvasionVoice::EEvent::Hit,Struck->At+FVector(0,HeightOf(Struck->Kind)*.8,0),FVector(W->Pos.X,W->FloorY+1.6,W->Pos.Z),Age,int32(GetTypeHash(Struck)));
  F.Snd(TEXT("alien_hit"),FS47Sound{.Gain=bSaid?.4f:.6f,.Rate=Voice,.At=HitM},TEXT("thudSoft"));
  F.Snd(TEXT("hit_marker"),FS47Sound{.Gain=.4f});
  Struck->Lean.Kick(Struck->Kind==EKind::Tall?7.:11.,4.2);
  if(Struck->Kind==EKind::Tall)
  {
   if(Struck->StaggerRest<=0)
   {
    // the Tall One reels, for all to see; then it cannot be made to again for a while
    Struck->Stagger=StaggerSeconds;Struck->StaggerRest=StaggerSeconds+StaggerRest;
    Struck->Lean.Kick(24.,4.2);
    F.Snd(TEXT("tall_stagger"),FS47Sound{.Gain=.75f,.At=Struck->At+FVector(0,1.4,0)},TEXT("thudSoft"));
    const float Lit=float(FMath::Lerp(.035,.5,F.DayK));
    for(int32 I=0;I<3;++I)
     if(FS47DevWaveSprite* S=F.Spark(true,S47Three::ToUE(Struck->At+FVector(Rnd(-.3,.3),.1,Rnd(-.3,.3))),FVector(Rnd(-40,40),Rnd(-40,40),Rnd(30,70)),FLinearColor(.46f,.38f,.28f),30.,95.,Rnd(.7,1.),Lit,.3)){S->Drag=2.;S->Pow=1.3;}
   }
  }
  else Struck->Stagger=FMath::Max(Struck->Stagger,.16);
  F.Snap(TEXT("alienhit"),Age);
 }
}

// The gun in the hand: one of the four (the carbine, and the shotguns found this round), its magazine kept while another is held.
void FS47DevWaves::Arm(int32 Index,bool bSay)
{
 using namespace S47DevWaves;
 Index=FMath::Clamp(Index,0,NumWeapons-1);
 if(!bHave[Index])Index=0;
 Guns[Held]=Gun;
 Held=Index;
 Gun=Guns[Index];
 Gun.Reload=0;Gun.Cool=FMath::Max(Gun.Cool,bSay?.35:0.);
 LastBeat=-1;
 if(Fx)
 {
  FS47DevWaveFx& F=*Fx;
  const bool bCarbine=CarbineShown(Index,F.GunComp[Index].IsValid());
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:F.CarbineParts)if(UStaticMeshComponent* P=C.Get())P->SetVisibility(bCarbine);
  for(int32 I=0;I<NumWeapons;++I)if(UStaticMeshComponent* P=F.GunComp[I].Get())P->SetVisibility(I==Index);
  F.MuzzleCm=F.Muzzles[Index];
  if(UPointLightComponent* L=F.MuzzleLight.Get())L->SetRelativeLocation(F.MuzzleCm+FVector(14,0,0));
  if(bSay){F.Snd(TEXT("mag_in"),FS47Sound{.Gain=.6f,.Rate=.9f},TEXT("switch"));F.KickPitch.Kick(-1.6,11.);F.KickRoll.Kick(2.,9.);}
 }
 if(bSay)UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the %s in hand (%d in it, %d carried)"),Weapon(Index).Label,Gun.Mag,Gun.Reserve);
}

void FS47DevWaves::StepSwitch(const APlayerController* PC)
{
 using namespace S47DevWaves;
 if(!PC)return;
 static const FKey Keys[NumWeapons]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
 int32 Want=-1;
 for(int32 I=0;I<NumWeapons;++I)if(PC->WasInputKeyJustPressed(Keys[I]))Want=I;
 int32 Step=0;
 if(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)||S47Gamepad::Pressed(EKeys::Gamepad_DPad_Right))Step=1;
 if(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)||S47Gamepad::Pressed(EKeys::Gamepad_DPad_Left))Step=-1;
 if(Step!=0)for(int32 K=1;K<=NumWeapons;++K){const int32 J=((Held+Step*K)%NumWeapons+NumWeapons)%NumWeapons;if(bHave[J]){Want=J;break;}}
 if(Want>=0&&Want!=Held&&bHave[Want])Arm(Want,true);
}

// ---------- ALIEN-AI-20261116: Freeform's watchers (-S47AlienAI) ----------

void FS47DevWaves::StartWatch()
{
 using namespace S47DevWaves;
 if(Running()||bWatching)return;
 if(!M||M->Mode!=US47Main::EMode::Play||!M->IsFreeform()||!M->Player||!M->Web||!M->Web->IsLoaded()){Say(TEXT("Figure AI watchers: only in a Freeform night in play."),3);return;}
 Shooter=M->Player.Get();
 bWatching=true;
 // AMBIENT2-20261116: INVASION's voices for the watchers too, when they are staged
 if(!Voices){Voices=MakeShared<FS47InvasionVoices>();if(!Voices->Load(M->Audio.Get()))Voices.Reset();}
 FreeVoiceAt=-1e9;
 const bool bA=Spawn(EKind::Tall,26.),bB=Spawn(EKind::Small,20.);
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien AI: watchers out in Freeform (%d of 2), never touching"),int32(bA)+int32(bB));
 Say(TEXT("Figure AI: two watchers out in the dark (they never touch)."),3);
}

void FS47DevWaves::StopWatch()
{
 if(!bWatching)return;
 if(bInPlay){EndInPlay(TEXT("stopped"),false);return;} // ALIEN-INPLAY-20261120: its own end puts them away
 bWatching=false;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut&&B->Body.RootComp.IsValid())PutAway(*B);
 if(!Running()&&Voices){Voices->Drop();Voices.Reset();}
 if(!Running())Shooter.Reset();
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien AI: watchers away"));
}

void FS47DevWaves::StepWatch(double Dt)
{
 if(!M||M->Mode!=US47Main::EMode::Play||!M->IsFreeform()||Shooter.Get()!=M->Player.Get()){StopWatch();return;}
 if(M->bPausedByMenu||M->ModalOpen()||Dt<=0)return;
 const double D=FMath::Min(Dt,.1);
 if(bInPlay){StepPlay(D);return;} // ALIEN-INPLAY-20261120: one encounter of a normal night, not F10's watchers that come again
 Age+=D; // (AMBIENT2-20261116: the watchers' voices keep their gaps on this clock)
 int32 Out=0;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut){StepBody(*B,D);++Out;}
 // all slipped away: after a while they are out there again (for watching the brain work)
 SpawnWait-=D;
 if(Out==0&&SpawnWait<=0){SpawnWait=20.;Spawn(FMath::RandBool()?S47DevWaves::EKind::Tall:S47DevWaves::EKind::Pale,24.);}
 else if(Out>0)SpawnWait=FMath::Max(SpawnWait,20.);
}

// ---------- ALIEN-INPLAY-20261120: the figures' brain in a normal Freeform night (S47AlienInPlay.h) ----------

bool FS47DevWaves::InPlayOn(const US47Main* InM)
{
 const FS47DevWaves* W=S47DevWavesLocal::PlayLive();
 return InM&&W&&W->M==InM&&W->bInPlay;
}

void FS47DevWaves::InPlayPhotoBodies(const US47Main* InM,TArray<S47AlienInPlay::FPhotoBody>& Out)
{
 const FS47DevWaves* W=S47DevWavesLocal::PlayLive();
 if(!InM||!W||W->M!=InM||!W->bInPlay)return;
 for(const TSharedPtr<FS47DevWaveBody>& B:W->Bodies)
 {
  if(!B||!B->bOut||B->Fall>=0||B->Intent.Shown<.5)continue;
  const UPrimitiveComponent* C=nullptr;
  if(const UPoseableMeshComponent* Skin=B->Body.Creature.Mesh.Get())C=Skin;
  else if(const UStaticMeshComponent* Fig=B->Statue.Get())C=Fig;
  else C=B->Body.Torso.Get();
  if(!C||!C->IsVisible())continue;
  S47AlienInPlay::FPhotoBody P;
  P.Group=S47AlienInPlay::PhotoGroupOf(B->Kind);P.Height=S47DevWaves::HeightOf(B->Kind);P.At=B->At+FVector(0,P.Height*.5,0);P.Comp=C;
  Out.Add(P);
 }
}

bool S47AlienInPlay::Live(const US47Main* M){return FS47DevWaves::InPlayOn(M);}
void S47AlienInPlay::PhotoBodies(const US47Main* M,TArray<FPhotoBody>& Out){FS47DevWaves::InPlayPhotoBodies(M,Out);}

// What else holds the night or the ground (empty: nothing). One at a time: while an encounter of its own is out, the night's
// one-at-a-time question counts it, so that is asked here by its parts.
FString FS47DevWaves::PlayBusy() const
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F)return TEXT("no session");
 if(Running())return TEXT("INVASION");
 if(F->Held())return TEXT("the night is held");
 if(!bInPlay&&M->OneAtATime())return TEXT("something else holds the night");
 if(bInPlay&&F->Director&&F->Director->Busy())return TEXT("the Director's event");
 if((F->Taken&&F->Taken->Busy())||(M->Away&&M->Away->Abduction&&M->Away->Abduction->Busy()))return TEXT("being taken");
 if(F->Attention&&F->Attention->Visiting())return TEXT("a visit at SARO");
 if(F->DoorLoop&&F->DoorLoop->Active())return TEXT("the door loop");
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())return TEXT("a visit is out");
 if(F->IndoorDread&&F->IndoorDread->DoorActive())return TEXT("a door visit");
 if(FS47WeekCase::Holds(M))return TEXT("the week's case");
 // (a script under way holds a start; once out, a line or a sound of the night's own does not send them away)
 if(const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);!bInPlay&&P&&P->Running())return TEXT("a script is playing");
 FString Big;
 if(FS47ScriptPlayer::BigEvent(M,Big))return TEXT("a big event: ")+Big;
 if(F->Happenings&&!F->Happenings->Ground().IsEmpty())return TEXT("a happening on the ground: ")+F->Happenings->Ground();
 return FString();
}

S47AlienInPlay::FGate FS47DevWaves::ReadPlayGate() const
{
 using namespace S47AlienInPlay;
 FGate G;
 G.bCvarOn=S47AlienInPlay::On();
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 const AS47Walker* W=M?M->Player.Get():nullptr;
 G.bLive=F&&M->IsFreeform()&&F->Active()&&M->Mode==US47Main::EMode::Play&&W&&W->IsActive()&&M->Web&&M->Web->IsLoaded()&&F->RulesLive()&&!F->InTutorial()
  &&(!S47DevWavesLocal::NobodyPlays()||TestFlag());
 if(!F||!G.bLive)return G;
 G.Night=FS47FreeformSession::NightOf(F->Clock());
 G.HourOfDay=FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/3600.;
 G.Seed=F->Seed();
 G.WeekDanger=M->Rhythm?M->Rhythm->Data().Week(G.Night).Danger:0.f;
 G.bDriving=M->World&&M->World->bDriving;
 G.bUnderRoof=!G.bDriving&&F->Taken&&F->Taken->Indoors();
 G.bAwayOutdoors=F->AwayOutdoorsNow();
 G.bAtSaro=M->Web->Area()==TEXT("saro");
 G.Attention=F->Attention?F->Attention->Score():0.;
 G.DangerTonight=F->Director?F->Director->DangerTonight():0;
 G.bBigThingToday=F->BigThingToday();
 G.CapNight=PlaySeed==G.Seed?PlayCapNight:0;
 if(F->HasFinding(RecordKey(G.Night,true))||F->HasFinding(RecordKey(G.Night,false)))G.CapNight=G.Night; // (a Continue: tonight's record stands)
 G.bBusy=!PlayBusy().IsEmpty();
 if(M->Rhythm)
 {
  const FS47RhythmNow Now=M->Rhythm->ReadNow();
  G.RestLeft=Now.RestLeft;G.SinceStart=Now.SinceStart;G.StartGap=Now.StartGap;G.bBusy|=!Now.Busy.IsNone();
 }
 G.bForceDraw=TestFlag();
 G.OpenFor=PlayOpenNight==G.Night&&PlaySeed==G.Seed?PlayOpenFor:0.;
 G.bExposed=F->Happenings&&F->Happenings->ExposedNow(); // SCEN-CE5-20261121
 return G;
}

void FS47DevWaves::PostPlaySign(const FVector& At,bool bComing,double Seconds) const
{
 // Through the night's one owner of signs (FS47Omen): the lamp and the walkie, the crickets, the animals, the player's pulse, all at once
 if(!M||!M->Omen)return;
 FS47OmenSource Src;
 Src.Id=TEXT("alienai");Src.At=At;Src.Reach=90;Src.bComing=bComing;
 Src.Severity=PlayOut.Mode==S47AlienInPlay::EMode::Observe?.55:PlayOut.Mode==S47AlienInPlay::EMode::Pair?.9:.8;
 M->Omen->Post(Src,Seconds);
}

void FS47DevWaves::StepPlayGate(double Dt)
{
 using namespace S47AlienInPlay;
 if(bInPlay||bWatching||Running()||!M||!M->Freeform||M->bPausedByMenu||M->ModalOpen()||!FMath::IsFinite(Dt)||Dt<=0)return;
 PlayGateWait-=FMath::Min(Dt,.25);
 if(PlayGateWait>0)return;
 PlayGateWait=GateEvery;
 const FGate G=ReadPlayGate();
 if(!G.bLive)return;
 if(PlaySeed!=G.Seed){PlaySeed=G.Seed;PlayCapNight=0;PlayOpenNight=0;PlayOpenFor=0;}
 if(PlayOpenNight!=G.Night){PlayOpenNight=G.Night;PlayOpenFor=0;}
 const FVerdict V=May(G);
 const FString Verdict=V.Why;
 if(Verdict!=PlayWhy&&G.Night>=FromNight)
  UE_LOG(LogS47DevWaves,Log,TEXT("S47: alien in play: night %d %.2f h, attention %.0f (%s): %s"),G.Night,G.HourOfDay,G.Attention,ModeName(V.Mode),V.bMay?TEXT("comes"):*Verdict);
 PlayWhy=Verdict;
 if(Verdict==TEXT("wait"))PlayOpenFor+=GateEvery;
 if(V.bMay)BeginInPlay(V,G);
}

void FS47DevWaves::BeginInPlay(const S47AlienInPlay::FVerdict& V,const S47AlienInPlay::FGate& G)
{
 using namespace S47AlienInPlay;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 AS47Walker* W=M?M->Player.Get():nullptr;
 if(!F||!W||!M->Web)return;
 const int32 Lead=F->Attention?int32(F->Attention->Lead()):int32(FS47Attention::EKind::Num);
 PlayOut=FOutcome();PlayOut.Mode=V.Mode;PlayOut.Kind=KindFor(V.Mode,Lead,G.Seed,G.Night);
 PlayNight=G.Night;PlayCapNight=G.Night; // (the night's one: spent now, whatever comes of it)
 if(F->Director)F->Director->NoteDanger(); // DECISIONS: one dangerous encounter a night; this is it (the gate already waits on DangerTonight)
 PlayT=0;PlaySignWait=.25;bPlayHalfSaid=false;PlayPhase=EPhase::Warn;PlayArea=M->Web->Area();PlayAttention0=G.Attention;PlaySpots.Reset();
 PlayFrom=FVector(W->Pos.X,W->FloorY,W->Pos.Z);
 // the warning comes from behind the player and out past the lamp, where they are not looking (it will come out of sight there)
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 const FVector2D Way=(-Ahead).GetRotated(S47DevWavesLocal::Rnd(-35.,35.));
 PlayWarnAt=PlayFrom+FVector(Way.X*SpawnNearM*1.1,1.2,Way.Y*SpawnNearM*1.1);
 bInPlay=true;bWatching=true;Shooter=W;
 S47DevWavesLocal::PlayLive()=this;
 if(!Voices){Voices=MakeShared<FS47InvasionVoices>();if(!Voices->Load(M->Audio.Get()))Voices.Reset();}
 // THEATRICAL-20261120 (Tom: effects players notice): the night goes still at once, the walkie and the lamp answer, and a far sound
 // from that way; once in the game the player's own thought says what the signs mean
 PostPlaySign(PlayWarnAt,true,WarnSeconds+2.);
 if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.32f,.Rate=.5f,.At=PlayWarnAt,.Dur=1.4f});
 bool bBefore=false;
 for(int32 N=FromNight;N<G.Night&&!bBefore;++N)bBefore=F->HasFinding(RecordKey(N,true))||F->HasFinding(RecordKey(N,false));
 if(++PlayEver==1&&!bBefore&&M->UI)M->UI->Thought(TEXT("The crickets have stopped. All of them, at once. Something out there is listening."),5.f,true);
 const int32 Mins=int32(G.HourOfDay*60.);
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: night %d %02d:%02d at %s%s, attention %.0f (%s): a %s comes; the warning from %.0f m behind the player"),
  G.Night,Mins/60,Mins%60,*PlayArea,G.bAwayOutdoors?TEXT(" (out on the land)"):TEXT(""),G.Attention,ModeName(V.Mode),S47AlienAI::KindName(PlayOut.Kind),SpawnNearM*1.1);
}

void FS47DevWaves::StepPlay(double Dt)
{
 using namespace S47AlienInPlay;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 AS47Walker* W=Shooter.Get();
 if(!F||!W||!M->Web||!M->Web->IsLoaded()){EndInPlay(TEXT("the session went"),false);return;}
 PlayT+=Dt;Age+=Dt;
 PlaySignWait-=Dt;
 const bool bSignNow=PlaySignWait<=0; // (the sign is posted four times a second, as FS47Omen gathers)
 if(bSignNow)PlaySignWait=.25;
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const bool bDrive=M->World&&M->World->bDriving;
 const bool bRoof=!bDrive&&F->Taken&&F->Taken->Indoors();
 // something else came for the player, or the place went: they are gone at once
 const FString Busy=PlayBusy();
 if(!Busy.IsEmpty()||M->Web->Area()!=PlayArea)
 {
  PlayOut.bCut=true;
  EndInPlay(*(TEXT("cut: ")+(Busy.IsEmpty()?FString(TEXT("the place changed")):Busy)),PlayPhase==EPhase::Out&&PlayOut.bSeen);
  return;
 }
 if(PlayPhase==EPhase::Warn)
 {
  // inside or away at the wheel before it came: nothing comes (the signs were all there was)
  if(bDrive||bRoof){EndInPlay(bDrive?TEXT("the player drove off before it came"):TEXT("the player went inside before it came"),false);return;}
  if(bSignNow)PostPlaySign(PlayWarnAt,true,2.);
  if(!bPlayHalfSaid&&PlayT>=WarnSeconds*.55)
  {
   bPlayHalfSaid=true;
   if(M->Audio)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.22f,.Rate=.42f,.At=PlayWarnAt,.Dur=1.f});
  }
  if(PlayT<WarnSeconds)return;
  // out, and only out of the player's sight (Spawn: S47AlienAI::SpawnOk, never nearer than SpawnMinM)
  LastBody=nullptr;
  if(Spawn(PlayOut.Kind,SpawnNearM)&&LastBody)
  {
   const auto Ready=[this](FS47DevWaveBody& B)
   {
    // what it was told: where the player stood when the night went still (S47AlienAI::FKnown); never where they are now
    B.Known.At=FVector2D(PlayFrom.X,PlayFrom.Z);B.Known.bHas=true;
    B.Brain.Aware=FMath::Max(B.Brain.Aware,.5);
    PlaySpots.Add(LastSpot);
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: a %s out %.1f m off (in view %.2f, seen %d, indoors %d), told where the player stood %.1f m from it"),
     S47AlienAI::KindName(B.Kind),LastSpot.Dist,LastSpot.LookCos,int32(LastSpot.bSeen),int32(LastSpot.bIndoors),FVector2D::Distance(B.Known.At,FVector2D(B.At.X,B.At.Z)));
   };
   Ready(*LastBody);
   const S47AlienAI::EKind Second=CompanionFor(PlayOut.Mode);
   if(Second!=S47AlienAI::EKind::Num)
   {
    LastBody=nullptr;
    if(Spawn(Second,SpawnNearM+8.)&&LastBody)Ready(*LastBody);
    else PlayOut.Mode=EMode::Approach;
   }
   PlayPhase=EPhase::Out;PlayT=0;
  }
  else if(PlayT>WarnSeconds+10.)EndInPlay(TEXT("nowhere out of the player's sight to come out"),false);
  return;
 }
 // ---- out: the brain has them; what the player does about it is counted ----
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 const FS47Flashlight* L=M->Night?M->Night->Flashlight.Get():nullptr;
 const bool bLamp=L&&L->bHave&&L->bOn&&!L->Dead();
 const bool bGo=bDrive||bRoof||PlayT>MostSeconds;
 PlayOut.bDrove|=bDrive;PlayOut.bInside|=bRoof;PlayOut.bTimedOut|=PlayT>MostSeconds;
 int32 Out=0;
 bool bSigned=false;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
 {
  if(!B||!B->bOut)continue;
  // in the truck, under a roof, or out long enough: it goes (it never follows the player in)
  if(bGo&&B->Brain.State!=S47AlienAI::EState::Flee&&B->Brain.State!=S47AlienAI::EState::Vanish){B->Brain.State=S47AlienAI::EState::Flee;B->Brain.StateT=0;}
  StepBody(*B,Dt);
  if(!B->bOut)continue;
  ++Out;
  const FVector2D To(B->At.X-Feet.X,B->At.Z-Feet.Z);
  const double Dist=To.Size(),Look=Dist>.01?FVector2D::DotProduct(Ahead,To/Dist):0.;
  const bool bInSight=B->bSee&&Look>.85&&Dist<45.&&B->Intent.Shown>.5;
  PlayOut.Nearest=FMath::Min(PlayOut.Nearest,Dist);
  if(bInSight)PlayOut.LookedFor+=Dt;
  if(bInSight&&!PlayOut.bSeen&&PlayOut.LookedFor>=SeenAfter)
  {
   // THEATRICAL-20261120: seen. A breath caught, the walkie squeals once from where it stands, the view gives a start
   PlayOut.bSeen=true;
   if(M->Audio){M->Audio->Gasp();M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.6f,.Rate=.8f,.At=B->At+FVector(0,S47DevWaves::HeightOf(B->Kind)*.6,0),.Dur=.9f});}
   if(W->bHeadMotion)W->Shake=FMath::Max(W->Shake,.4);
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: the player sees the %s, %.1f m off (%s)"),S47AlienAI::KindName(B->Kind),Dist,S47AlienAI::StateName(B->Brain.State));
  }
  if(bInSight&&bLamp&&Look>.93&&Dist<25.)PlayOut.bLit=true;
  if(B->Brain.State==S47AlienAI::EState::Ambush)PlayOut.bFroze=true;
  if(B->Brain.State==S47AlienAI::EState::Stalk&&Dist<12.&&!bInSight)PlayOut.bCrept=true;
  if(B->Brain.State==S47AlienAI::EState::Flee&&B->Brain.StateT<.25&&Dist<S47AlienAI::FreeformNearM+1.5&&!bGo)PlayOut.bFledNear=true;
  if(!bSigned&&bSignNow){bSigned=true;PostPlaySign(B->At+FVector(0,S47DevWaves::HeightOf(B->Kind)*.8,0),false,1.);}
 }
 if(Out==0)EndInPlay(TEXT("they slipped away"),true);
 else if(PlayT>MostSeconds+20.)EndInPlay(TEXT("out too long: put away"),true);
}

void FS47DevWaves::EndInPlay(const TCHAR* Why,bool bConsequence)
{
 using namespace S47AlienInPlay;
 if(!bInPlay)return;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(M&&M->Omen){FS47OmenSource Gone;Gone.Id=TEXT("alienai");M->Omen->Post(Gone,0);}
 PlayLastKey.Empty();PlayLastPoints=0;
 if(bConsequence&&F&&PlayPhase==EPhase::Out)
 {
  if(F->Director){const FString Claim=PhotoClaimKey(PlayOut.Kind,PlayNight);PlayOut.bPhoto|=F->Director->PhotoClaims().ContainsByPredicate([&Claim](const FS47FreeformDirector::FPhotoClaim& C){return C.Id==Claim;});}
  const int32 Mins=int32(FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/60.);
  const bool bStation=PlayArea==TEXT("saro")&&FVector2D(PlayFrom.X,PlayFrom.Z).Size()<S47NightTiers::SaroGroundM;
  const FConsequence C=ConsequenceOf(PlayOut,FString::Printf(TEXT("%02d:%02d"),Mins/60,Mins%60),bStation);
  const FString Key=RecordKey(PlayNight,C.bSeenRecord);
  F->RecordEvidence(Key,C.Record);
  if(C.bSeenRecord)F->TagEvidence(Key,S47Dossier::EKind(DossierKindOf(PlayOut.Kind)),S47Dossier::EType::Shape,PlayNight);
  if(F->Attention)F->Attention->Add(C.Points,*C.Why,FS47Attention::EKind(AttentionKindOf(PlayOut.Kind)));
  // the rhythm's rest after a danger met: nothing else on top of it (FS47Rhythm::Ended's own)
  if(F->Director)F->Director->RestFor(M->Rhythm?M->Rhythm->Data().RestDanger:170.);
  PlayLastKey=Key;PlayLastPoints=C.Points;
 }
 UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in play: over (%s), night %d, %s %s: nearest %.1f m, looked %.1f s, seen %d, froze %d, crept %d, lit %d, walked at %d, photo %d, inside %d, drove %d, cut %d; record %s, attention +%.0f"),
  Why,PlayNight,ModeName(PlayOut.Mode),S47AlienAI::KindName(PlayOut.Kind),PlayOut.Nearest>1e8?-1.:PlayOut.Nearest,PlayOut.LookedFor,int32(PlayOut.bSeen),int32(PlayOut.bFroze),int32(PlayOut.bCrept),
  int32(PlayOut.bLit),int32(PlayOut.bFledNear),int32(PlayOut.bPhoto),int32(PlayOut.bInside),int32(PlayOut.bDrove),int32(PlayOut.bCut),PlayLastKey.IsEmpty()?TEXT("none"):*PlayLastKey,PlayLastPoints);
 PlayLast=PlayOut;PlayPhase=EPhase::Done;
 bInPlay=false;bWatching=false;
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut&&B->Body.RootComp.IsValid())PutAway(*B);
 if(!Running()&&Voices){Voices->Drop();Voices.Reset();}
 if(!Running())Shooter.Reset();
 if(S47DevWavesLocal::PlayLive()==this)S47DevWavesLocal::PlayLive()=nullptr;
}

// -S47AlienInPlayTest: a Freeform run from SARO (F10's or the title's, with -S47AlienInPlayTest). Developer-driven, not a player's
// acceptance: the clock is put forward night by night. Nights 1 to 4 at 02:30 in the yard with their attention at 60: nothing may
// come, and the gate must say why. Night 5 at 02:30, the same: the night's draw is taken as drawn (the only rule passed) and the
// gate's wait is two seconds; it must come by itself, out of sight, and the player then looks at it, looks away, and walks at it.
// A paper the clock's jump brings up (the mid-week sheet's ACCOUNT LOW on day 5) is put down, as a player puts it down.
// Logged as it goes ("S47: alien in-play test"); the run ends PASS (0) or FAIL (1).
struct FS47AlienInPlayTest
{
 int32 Stage=0,Night=0,Tries=0;
 double Age=0,StageAge=0,Tick=0,Att0=0,OutAt=-1,CameAt=-1;
 bool bDone=false,bIn=false,bSpotsChecked=false;
 FString Came;
};

void FS47DevWaves::StepPlayTest(double Dt)
{
 using namespace S47AlienInPlay;
 if(!TestFlag()||!M||!FMath::IsFinite(Dt)||Dt<=0)return;
 if(!PlayTest)PlayTest=MakeShared<FS47AlienInPlayTest>();
 FS47AlienInPlayTest& T=*PlayTest;
 if(T.bDone)return;
 T.Age+=Dt;T.StageAge+=Dt;T.Tick-=Dt;
 const auto Finish=[&T](bool bGood,const FString& Result)
 {
  T.bDone=true;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test %s: %s"),bGood?TEXT("PASS"):TEXT("FAIL"),*Result);
  FPlatformMisc::RequestExitWithStatus(false,bGood?0:1);
 };
 const auto Go=[&T](int32 Next){T.Stage=Next;T.StageAge=0;T.Tick=0;T.bIn=false;};
 if(T.Age>900)
 {
  // the gate asked now, and what the night's own gate said last (PlayWhy: StepPlayGate does not ask while a panel is open)
  const FVerdict V=May(ReadPlayGate());
  Finish(false,FString::Printf(TEXT("bounded 900 s timeout at stage %d (the gate now: %s; last asked: %s%s)"),T.Stage,V.bMay?TEXT("may"):V.Why,*PlayWhy,
   M->ModalOpen()?TEXT("; a panel is open"):TEXT("")));
  return;
 }
 FS47FreeformSession* F=M->Freeform.Get();
 AS47Walker* W=M->Player.Get();
 // A panel holds the walker (AS47HUD::SetModal) and the night's gate (StepPlayGate), and nobody in this run reads it: the clock's jump
 // over 08:00 on day 5 brings up the mid-week sheet, which this run, earning nothing in week 1, gets with ACCOUNT LOW stamped across
 // it (FS47FreeformSession::StepMidWeekSheet). Put down, as a player puts it down; the night goes on.
 if(T.Stage>=1&&M->UI&&M->ModalOpen()&&M->Mode==US47Main::EMode::Play)
 {
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: a panel was open at stage %d, night %d: put down"),T.Stage,F?FS47FreeformSession::NightOf(F->Clock()):0);
  M->UI->Close(true);
 }
 if(!F||!F->Active()||!W||!W->IsActive()||!M->Web||!M->Web->IsLoaded()||M->Mode!=US47Main::EMode::Play)return;
 if(M->bPausedByMenu&&M->UI)M->UI->Close(true);
 // 02:30 of night N is the next day's (a night runs from 08:00 to 08:00)
 const auto ClockOf=[](int32 OfNight,double Hour){return double(OfNight-1)*86400.+Hour*3600.+(Hour<8.?86400.:0.);};
 const auto Stand=[this,W]
 {
  W->Place(7.,19.,0.);W->Pitch=0;
  if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle();
 };
 const auto Hm=[F]{const int32 Mins=int32(FMath::Fmod(FMath::Max(0.,F->Clock()),86400.)/60.);return FString::Printf(TEXT("%02d:%02d"),Mins/60,Mins%60);};
 const int32 NightNow=FS47FreeformSession::NightOf(F->Clock());
 if(T.Stage==0)
 {
  if(T.StageAge<4)return;
  if(M->Web->Area()!=TEXT("saro")){Finish(false,TEXT("needs a Freeform start on the SARO grounds"));return;}
  F->TestLiveRules();F->TestEndFirstShift();
  if(F->Director)F->Director->Stop();
  if(M->UI)M->UI->Close(true);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: Freeform at SARO, night %d %s; s47.alien.InPlay %d"),NightNow,*Hm(),int32(S47AlienInPlay::On()));
  if(!S47AlienInPlay::On()){Finish(false,TEXT("s47.alien.InPlay is 0"));return;}
  Go(1);return;
 }
 if(T.Stage==1)
 {
  // nights 1 to 4: the yard at 02:30, their attention at 60; nothing comes, and the gate says why
  if(!T.bIn)
  {
   T.bIn=true;
   double Want=ClockOf(NightNow,2.5);T.Night=NightNow;
   if(F->Clock()>Want){T.Night=NightNow+1;Want=ClockOf(T.Night,2.5);}
   if(T.Night>=FromNight){Go(2);return;}
   F->TestAdvance(Want-F->Clock());
   if(F->Attention)F->Attention->TestSet(60);
   Stand();
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s, attention 60, in the yard"),FS47FreeformSession::NightOf(F->Clock()),*Hm());
   return;
  }
  if(bInPlay){Finish(false,FString::Printf(TEXT("it came on night %d"),T.Night));return;}
  if(T.StageAge<6)return;
  const FVerdict V=May(ReadPlayGate());
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s: nothing came in 6 s; the gate: %s"),T.Night,*Hm(),V.bMay?TEXT("MAY"):V.Why);
  if(V.bMay||FCString::Strcmp(V.Why,TEXT("night"))!=0){Finish(false,FString::Printf(TEXT("night %d: the gate says %s, not night"),T.Night,V.bMay?TEXT("may"):V.Why));return;}
  Go(1);return;
 }
 if(T.Stage==2)
 {
  // night 5 on: the yard at 02:30, attention 60; it must come by itself
  if(!T.bIn)
  {
   T.bIn=true;
   T.Night=FMath::Max(FromNight,NightNow);
   double Want=ClockOf(T.Night,2.5);
   if(F->Clock()>Want){++T.Night;Want=ClockOf(T.Night,2.5);}
   F->TestAdvance(Want-F->Clock());
   if(F->Attention)F->Attention->TestSet(60);
   if(F->Director)F->Director->Stop();
   Stand();
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s, the week's danger %.2f, attention 60, in the yard: waiting for it"),
    FS47FreeformSession::NightOf(F->Clock()),*Hm(),M->Rhythm?M->Rhythm->Data().Week(T.Night).Danger:-1.f);
   return;
  }
  if(bInPlay)
  {
   T.CameAt=T.StageAge;T.Came=Hm();T.Att0=F->Attention?F->Attention->Score():0.;
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: it began at %s, %.0f s after the yard was ready: %s, a %s"),*T.Came,T.CameAt,ModeName(PlayOut.Mode),S47AlienAI::KindName(PlayOut.Kind));
   Go(3);return;
  }
  if(F->Director)F->Director->TestEndRest(); // the director is stopped here: its rests (the rhythm's 45 s) would never run out
  if(T.Tick<=0){T.Tick=10;UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: night %d %s, %.0f s: the gate says %s"),T.Night,*Hm(),T.StageAge,*PlayWhy);}
  // a night that cannot have it (a danger already met, its draw, its rest): the next night
  if(T.StageAge>150||PlayWhy==TEXT("danger_night"))
  {
   if(++T.Tries>=3){Finish(false,FString::Printf(TEXT("it never came in three nights from night 5 (the gate: %s)"),*PlayWhy));return;}
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: not on night %d (%s); the next night"),T.Night,*PlayWhy);
   const int32 Was=T.Night;Go(2);T.bIn=true;T.Night=Was+1;
   F->TestAdvance(FMath::Max(0.,ClockOf(T.Night,2.5)-F->Clock()));
   if(F->Attention)F->Attention->TestSet(60);
   Stand();
  }
  return;
 }
 if(T.Stage==3)
 {
  if(T.StageAge>150){Finish(false,TEXT("the encounter did not end in 150 s"));return;}
  // the nearest body out
  const FS47DevWaveBody* Near=nullptr;double NearM=1e9;
  for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut)
  {const double D=FVector2D::Distance(FVector2D(B->At.X,B->At.Z),FVector2D(W->Pos.X,W->Pos.Z));if(D<NearM){NearM=D;Near=B.Get();}}
  if(PlayPhase==EPhase::Out&&!T.bSpotsChecked)
  {
   T.bSpotsChecked=true;T.OutAt=T.StageAge;
   bool bSafe=PlaySpots.Num()>0;
   for(const S47AlienAI::FSpawnSpot& S:PlaySpots)bSafe&=S47AlienAI::SpawnOk(S,SpawnMinM,1);
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: %d out after a %.0f s warning, every one out of sight and %.0f m off or more: %d"),PlaySpots.Num(),T.StageAge,SpawnMinM,int32(bSafe));
   if(!bSafe){Finish(false,TEXT("one came out where the player could see it, or too near"));return;}
  }
  if(bInPlay&&PlayPhase==EPhase::Out&&Near)
  {
   // the player: still three seconds, then looks at it for six, away for six, then walks at it with the lamp on
   const double Since=T.StageAge-T.OutAt;
   const FVector2D To(Near->At.X-W->Pos.X,Near->At.Z-W->Pos.Z);
   const double Face=FMath::Atan2(-To.X,-To.Y); // (yaw 0 looks down -Z: AS47Walker)
   if(Since>=3&&Since<9)W->Yaw=Face;
   else if(Since>=9&&Since<15)W->Yaw=Face+PI;
   else if(Since>=15)
   {
    if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bHave&&!M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle();
    const FVector2D Dir=To.GetSafeNormal();const double Move=FMath::Min(2.2*Dt,FMath::Max(0.,NearM-1.));
    W->Place(W->Pos.X+Dir.X*Move,W->Pos.Z+Dir.Y*Move,Face);
   }
   if(T.Tick<=0)
   {
    T.Tick=1;
    FString States;
    for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B&&B->bOut)
     States+=FString::Printf(TEXT(" %s %s %.1fs at %.1f m;"),S47AlienAI::KindName(B->Kind),S47AlienAI::StateName(B->Brain.State),B->Brain.StateT,FVector2D::Distance(FVector2D(B->At.X,B->At.Z),FVector2D(W->Pos.X,W->Pos.Z)));
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: alien in-play test: +%.0f s, the player %s:%s"),Since,Since<3?TEXT("still"):Since<9?TEXT("looks at it"):Since<15?TEXT("looks away"):TEXT("walks at it"),*States);
   }
  }
  if(!bInPlay)Go(4);
  return;
 }
 if(T.Stage==4)
 {
  if(T.StageAge<3)return;
  const FVerdict V=May(ReadPlayGate());
  const double Att=F->Attention?F->Attention->Score():0.;
  const bool bRecord=!PlayLastKey.IsEmpty()&&F->HasFinding(PlayLastKey);
  const FString Sum=FString::Printf(TEXT("night %d, began %s (%.0f s after the yard was ready), %s %s; nearest %.1f m, seen %d, froze %d, crept %d, lit %d, walked at %d; record %s (%d), attention %.1f to %.1f (+%.0f owed); afterwards the gate says %s"),
   PlayNight,*T.Came,T.CameAt,ModeName(PlayLast.Mode),S47AlienAI::KindName(PlayLast.Kind),PlayLast.Nearest>1e8?-1.:PlayLast.Nearest,int32(PlayLast.bSeen),int32(PlayLast.bFroze),int32(PlayLast.bCrept),
   int32(PlayLast.bLit),int32(PlayLast.bFledNear),PlayLastKey.IsEmpty()?TEXT("none"):*PlayLastKey,int32(bRecord),T.Att0,Att,PlayLastPoints,V.bMay?TEXT("may"):V.Why);
  if(!bRecord){Finish(false,TEXT("no record kept: ")+Sum);return;}
  if(!(Att>T.Att0)){Finish(false,TEXT("their attention did not rise: ")+Sum);return;}
  if(V.bMay||FCString::Strcmp(V.Why,TEXT("cap"))!=0){Finish(false,TEXT("a second one may come the same night: ")+Sum);return;}
  Finish(true,Sum);
 }
}

void FS47DevWaves::DrawDebug(const FS47DevWaveBody& B) const
{
#if ENABLE_DRAW_DEBUG
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!World)return;
 const double Tall=S47DevWaves::HeightOf(B.Kind);
 const FVector Head=S47Three::ToUE(B.At+FVector(0,Tall+.35,0));
 const FColor Col=B.Intent.bMayHurt?FColor(255,70,50):B.Brain.State==S47AlienAI::EState::Flee||B.Brain.State==S47AlienAI::EState::Vanish?FColor(120,200,255):FColor(255,210,90);
 DrawDebugString(World,Head,S47AlienAI::DebugLine(B.Kind,B.Brain,B.Intent),nullptr,Col,0.f,true,1.f);
 const FVector Goal=S47Three::ToUE(B.At+FVector(B.Brain.Goal.X,.1,B.Brain.Goal.Y));
 DrawDebugLine(World,S47Three::ToUE(B.At+FVector(0,.1,0)),Goal,Col,false,0.f,0,2.f);
 if(B.bCoverOk)DrawDebugSphere(World,S47Three::ToUE(FVector(B.CoverAt.X,B.At.Y+.3,B.CoverAt.Y)),25.f,6,FColor(90,255,120),false,0.f);
 // INVASION-R2: its way through the doors (magenta to the point it heads for, then on through each door to pass), and held
 if(B.bRoute&&Nav)
 {
  FVector From=B.At+FVector(0,.15,0);
  FVector Next=FVector(B.WayAt.X,B.At.Y+.15,B.WayAt.Y);
  DrawDebugLine(World,S47Three::ToUE(From),S47Three::ToUE(Next),FColor(255,60,255),false,0.f,0,4.f);
  int32 Room=B.WayFrom;
  for(int32 I=0;I<B.Way.Num();++I)
  {
   if(!Nav->Portals.IsValidIndex(B.Way[I]))break;
   const S47AlienAI::FPortal& P=Nav->Portals[B.Way[I]];
   const FVector Far=FVector(S47AlienAI::PortalPoint(P,Room,true).X,B.At.Y+.15,S47AlienAI::PortalPoint(P,Room,true).Y);
   DrawDebugLine(World,S47Three::ToUE(Next),S47Three::ToUE(Far),FColor(200,80,255),false,0.f,0,2.f);
   Next=Far;Room=P.A==Room?P.B:P.A;
  }
 }
 if(B.SideLeft>0)DrawDebugString(World,Head-FVector(0,0,30),TEXT("held: aside"),nullptr,FColor(255,120,60),0.f,true,1.f);
#else
 (void)B;
#endif
}

// The supply crate: out at a lit spot when a wave is cleared, taken by walking up to it.
void FS47DevWaves::StepCrate(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 UStaticMeshComponent* Crate=F.CrateComp.Get();
 if(!W||!World||!Crate)return;
 if(Round.bCrate&&!F.bCrateOut)
 {
  // a place on the yard's own ground, some way off, with a clear line from the player when there is one
  TOptional<FVector> Best;
  double BestScore=-1;
  const double Turn=Rnd()*2.*UE_DOUBLE_PI;
  for(int32 I=0;I<10;++I)for(const double Metres:{9.,12.,7.})
  {
   const double Ang=Turn+I*(2.*UE_DOUBLE_PI/10.);
   const FVector2D C(ArenaAt(ArenaIndex).X+FMath::Cos(Ang)*Metres,ArenaAt(ArenaIndex).Z+FMath::Sin(Ang)*Metres);
   if(!W->Walkable(C.X,C.Y))continue;
   FCollisionQueryParams Under(SCENE_QUERY_STAT(S47DevWavesCrate),true,W);
   FHitResult Ground;
   if(!World->LineTraceSingleByChannel(Ground,S47Three::ToUE(C.X,W->FloorY+3.,C.Y),S47Three::ToUE(C.X,W->FloorY-4.,C.Y),ECC_Visibility,Under))continue;
   const double G=S47Three::ToThree(Ground.ImpactPoint).Y;
   if(FMath::Abs(G-W->FloorY)>1.2)continue;
   FHitResult Block;
   const bool bSeen=!World->LineTraceSingleByChannel(Block,W->EyeUE(),S47Three::ToUE(C.X,G+.6,C.Y),ECC_Visibility,Under);
   const double Far=FVector2D::Distance(C,FVector2D(W->Pos.X,W->Pos.Z));
   const double Score=(bSeen?3.:0.)+(Far>6.&&Far<16.?2.:0.)+Rnd();
   if(Score>BestScore){BestScore=Score;Best=FVector(C.X,G,C.Y);}
  }
  if(!Best)Best=FVector(W->Pos.X+2.5,W->FloorY,W->Pos.Z+2.5);
  F.CrateAt=*Best;F.bCrateOut=true;
  F.CrateGun=CrateGun(Round.Wave-1,bHave);
  Crate->SetWorldLocationAndRotation(S47Three::ToUE(F.CrateAt),FRotator(0,Rnd(0.,360.),0));
  Crate->SetVisibility(true);
  if(USpotLightComponent* L=F.CrateLamp.Get())
  {
   L->SetWorldLocationAndRotation(S47Three::ToUE(F.CrateAt+FVector(0,5.5,0)),FRotator(-90,0,0));
   L->SetVisibility(true);
  }
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: a supply crate at %.1f %.1f%s%s"),F.CrateAt.X,F.CrateAt.Z,F.CrateGun>0?TEXT(", with the "):TEXT(""),F.CrateGun>0?Weapon(F.CrateGun).Label:TEXT(""));
 }
 if(!F.bCrateOut)return;
 if(!Round.bCrate)
 {
  F.bCrateOut=false;Crate->SetVisibility(false);
  if(USpotLightComponent* L=F.CrateLamp.Get())L->SetVisibility(false);
  return;
 }
 if(FVector2D::Distance(FVector2D(F.CrateAt.X,F.CrateAt.Z),FVector2D(W->Pos.X,W->Pos.Z))<=CrateReach&&Round.TakeCrate())
 {
  Gun.Supply();
  for(FGun& Other:Guns)Other.Supply();
  F.Snd(TEXT("pickup"),FS47Sound{.Gain=.7f},TEXT("switch"));
  if(Stage)S47InvasionChip::Layer(M->Audio.Get(),TEXT("coin"),.4f); // INVASION-CHIP-20261126
  if(HudText){HudText->GotK=1.6f;HudText->Got=FString::Printf(TEXT("+%d ROUNDS   +%d VITALS"),CrateAmmo,CrateHeal);}
  // INVASION-SHOTGUNS: a shotgun in the crate: held from now, and put in the hand (its name then stands at the bottom right)
  if(IsShotgun(F.CrateGun)&&!bHave[F.CrateGun])
  {
   const int32 Found=F.CrateGun;
   bHave[Found]=true;
   Arm(Found,true);
   if(HudText){HudText->GotK=2.4f;HudText->Got=FString::Printf(TEXT("%s   KEY %d"),Weapon(Found).Label,Found+1);}
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: INVASION: the %s found in the crate after wave %d"),Weapon(Found).Label,Round.Wave-1);
  }
  F.CrateGun=-1;
  const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
  for(int32 I=0;I<8;++I)
   if(FS47DevWaveSprite* S=F.Spark(false,S47Three::ToUE(F.CrateAt+FVector(Rnd(-.25,.25),.3,Rnd(-.2,.2))),FVector(Rnd(-30,30),Rnd(-30,30),Rnd(60,150)),FLinearColor(.5f,1.f,.6f),4.,1.5,Rnd(.5,.9),bCalm?.5:1.4))S->Pow=1.4;
  F.bCrateOut=false;Crate->SetVisibility(false);
  if(USpotLightComponent* L=F.CrateLamp.Get())L->SetVisibility(false);
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: the crate taken: %d in the magazine, %d carried, health %d"),Gun.Mag,Gun.Reserve,Round.Health);
 }
}

// The sounds that are not one event: the tail a burst is owed, the heart at low health, and how closed in the place is.
void FS47DevWaves::StepSound(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 if(!W)return;
 if(TailOwed>=0&&Age-LastShot>.16)
 {
  TailOwed=-1;
  F.Snd(TEXT("shot_tail_yard"),FS47Sound{.Gain=float(.42*(1.-.75*F.Enclosed))*F.TailGain(TEXT("shot_tail_yard"))});
  if(F.Enclosed>.12)F.Snd(TEXT("shot_tail_walls"),FS47Sound{.Gain=float(.45*F.Enclosed)*F.TailGain(TEXT("shot_tail_walls"))});
 }
 // how much stands round the player within fourteen metres: the open yard, or between the buildings
 F.EnclosedWait-=Dt;
 if(F.EnclosedWait<=0)
 {
  F.EnclosedWait=.5;
  int32 Hits=0;
  if(UWorld* World=W->GetWorld())
  {
   FCollisionQueryParams Round8(SCENE_QUERY_STAT(S47DevWavesPlace),true,W);
   const FVector From=W->EyeUE();
   for(int32 I=0;I<8;++I)
   {
    FHitResult Hit;
    const double A=I*(UE_DOUBLE_PI/4.);
    if(World->LineTraceSingleByChannel(Hit,From,From+FVector(FMath::Cos(A),FMath::Sin(A),0)*1400.,ECC_Visibility,Round8))++Hits;
   }
  }
  F.Enclosed+=(FMath::Clamp(Hits/5.,0.,1.)-F.Enclosed)*.5;
 }
 // the heart: slow and soft at a third of the health, quicker and nearer below that (a sound and a slow pulse of the edges, never a flash)
 const double Low=Round.Phase==EPhase::Fight||Round.Phase==EPhase::Banner?FMath::Clamp(1.-Round.Health/34.,0.,1.):0.;
 if(Low>.01)
 {
  HeartWait-=Dt;
  if(HeartWait<=0)
  {
   HeartWait=FMath::Lerp(1.,.66,Low);
   F.Snd(TEXT("heartbeat"),FS47Sound{.Gain=float(.3+.5*Low)});
   if(HudText)HudText->Pulse=1;
  }
 }
 else HeartWait=0;
}

// -S47DevWaves=auto: a bot at the trigger, so that the shooter can be seen without anybody at the keys. It turns the walker's own
// look, holds the walker's own test keys, and pulls the same trigger the mouse does.
void FS47DevWaves::StepBot(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx||!Fx->bBot)return;
 FS47DevWaveFx& F=*Fx;
 AS47Walker* W=Shooter.Get();
 if(!W)return;
 F.bBotFire=false;F.bBotReload=false;
 // D209-TESTFIX: with -S47InvasionPathTest too the bot holds its fire and stands (it shot the bodies sent to the rooms, and a kill
 // ends the wave's Fight, which StepPathTest needs)
 if(S47AlienPath::TestFlag())return;
 bool bAds=false,bRun=false,bShoot=false;
 FVector2D Move(0,0);
 TOptional<FVector> AimAt;
 const FVector Eye=S47Three::ToThree(W->EyeUE());
 const FVector2D Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw));
 F.BotStrafeLeft-=Dt;
 if(F.BotStrafeLeft<=0){F.BotStrafe=FMath::RandBool()?1.:-1.;F.BotStrafeLeft=Rnd(1.2,2.6);}
 if(Round.Phase==EPhase::Fight)
 {
  const FS47DevWaveBody* Near=nullptr;
  double NearM=1e9;
  for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)
  {
   if(!B->bOut||B->Fall>=0||B->Arrive>0)continue;
   const double Far=FVector2D(B->At.X-W->Pos.X,B->At.Z-W->Pos.Z).Size();
   if(Far<NearM){NearM=Far;Near=B.Get();}
  }
  if(Round.Wave==1&&FightAge<3.5&&!F.ShotsDir.IsEmpty())
  {
   // the first seconds are for the pictures: the hip, the sights, then a few rounds into the ground ahead
   if(FightAge>1.&&FightAge<2.3)bAds=true;
   if(FightAge>=2.3){AimAt=FVector(W->Pos.X+Ahead.X*7.,W->FloorY+.02,W->Pos.Z+Ahead.Y*7.);bShoot=FightAge>2.6;}
  }
  else if(Near)
  {
   AimAt=Near->At+FVector(0,HeightOf(Near->Kind)*(Near->Kind==EKind::Crab?.5:.68),0);
   bAds=NearM>13.;
   bShoot=NearM<48.;
   if(NearM<5.5)Move=FVector2D(F.BotStrafe,1.);
   else if(NearM<16.)Move=FVector2D(F.BotStrafe*.6,0.);
  }
  if(Gun.Mag<=0||(Gun.Mag<10&&!Near))F.bBotReload=true;
 }
 else if(Round.Phase==EPhase::Banner)
 {
  if(Round.bCrate&&F.bCrateOut)
  {
   // between the waves: to the crate, at a run while it is far
   AimAt=F.CrateAt+FVector(0,.35,0);
   const double Far=FVector2D(F.CrateAt.X-W->Pos.X,F.CrateAt.Z-W->Pos.Z).Size();
   const double Off=FMath::Abs(FMath::UnwindRadians(FMath::Atan2(-(F.CrateAt.X-W->Pos.X),-(F.CrateAt.Z-W->Pos.Z))-W->Yaw));
   if(Off<.5)Move=FVector2D(0.,-1.);
   bRun=Far>4.5&&Off<.3;
  }
  if(Gun.Mag<Gun.Cap&&Round.Wait<BannerSeconds-.6)F.bBotReload=true;
 }
 if(AimAt)
 {
  // the look turns to it (less the climb, so that the view, not only the look, is on it)
  const FVector To=*AimAt-Eye;
  const double WantYaw=FMath::Atan2(-To.X,-To.Z)-FMath::DegreesToRadians(F.ClimbYaw+F.ViewYaw.X);
  const double WantPitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size())-FMath::DegreesToRadians(F.Climb+F.ViewPitch.X);
  const double TurnK=FMath::Min(1.,Dt*9.);
  const double Dy=FMath::UnwindRadians(WantYaw-W->Yaw),Dp=WantPitch-W->Pitch;
  W->Yaw+=Dy*TurnK;
  W->Pitch=FMath::Clamp(W->Pitch+Dp*TurnK,-1.35,1.25);
  if(bShoot&&FMath::Abs(Dy)<.035&&FMath::Abs(Dp)<.045)
  {
   // in bursts, as a hand would
   if(F.BotRest>0)F.BotRest-=Dt;
   else
   {
    F.bBotFire=true;
    F.BotBurst+=Dt;
    if(F.BotBurst>(bAds?.45:.8)){F.BotBurst=0;F.BotRest=bAds?.3:.2;}
   }
  }
 }
 W->TestMove=Move;
 W->bTestRun=bRun;
 // (the sights are the game's own closer look, which a held right mouse raises: the bot raises the same value itself)
 F.BotZoom+=((bAds?1.:0.)-F.BotZoom)*FMath::Min(1.,Dt*9.);
 M->ZoomK=F.BotZoom<.002?0.:F.BotZoom;
}

// -S47DevWaves=auto: starts the shooter by itself once the night is in the player's hands (at SARO, where a developer run begins).
// -S47DevWavesHour=13 sets the hour first.
void FS47DevWaves::StepAuto(double Dt)
{
 S47DevWavesLocal::FAutoWait& AW=S47DevWavesLocal::AutoWait();
 bool& bDone=AW.bDone;
 double& Waited=AW.Waited;
 double& Told=AW.Told;
 const bool bPlay=S47DevWavesLocal::PlayFlag()||S47DevWavesLocal::Asked();
 if(bDone||!(S47DevWavesLocal::AutoFlag()||bPlay||S47AlienPath::TestFlag())||!M)return;
 if(Running()){bDone=true;S47DevWavesLocal::Asked()=false;return;}
 Waited+=FMath::Clamp(Dt,0.,.1);
 if(Waited<4.)return;
 if(Waited>(bPlay?600.:70.)){bDone=true;S47DevWavesLocal::Asked()=false;UE_LOG(LogS47DevWaves,Warning,TEXT("S47: dev wave shooter: -S47DevWaves=auto gave up: %s"),*WhyNot());return;}
 // (a sheet the night put in front of the player is put down: nobody is there to read it). Only in the bot's run: D76-MENU
 // (Tom 16 Nov) with a person at the keys (=play) this closed the pause menu and its quit warning the frame they opened, so
 // nobody could reach the title or quit. The pause menu is never put down, not even for the bot.
 if(!bPlay&&M->Mode==US47Main::EMode::Play&&M->ModalOpen()&&!M->bPausedByMenu&&M->UI){M->UI->Close();return;}
 const FString Why=WhyNot();
 if(!Why.IsEmpty())
 {
  if(Waited-Told>5.){Told=Waited;UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: -S47DevWaves=auto waits: %s"),*Why);}
  return;
 }
 double Hour=-1;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47DevWavesHour="),Hour)&&Hour>=0&&Hour<24&&M->Freeform)
 {
  const double Now=FMath::Fmod(M->Freeform->Clock(),86400.);
  M->Freeform->TestAdvance(FMath::Fmod(Hour*3600.-Now+86400.,86400.));
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: -S47DevWavesHour: the clock set to %.1f h"),Hour);
 }
 Start();
 bDone=Running();
 if(bDone)S47DevWavesLocal::Asked()=false;
}

// The pictures of a bot's run (-S47DevWavesShots=<folder>): each once, when what it is of is on the screen. And the frames of a
// short film (-S47DevWavesVideo=<folder>): every frame the screen draws for a while (as fast as the pictures can be written: a
// slide show, not a smooth film; the engine's clock is left alone, since a fixed step changed how the night's exposure settled).
void FS47DevWaves::StepPictures(double Dt)
{
 using namespace S47DevWaves;
 using namespace S47DevWavesLocal;
 if(!Fx||!Fx->bBot)return;
 FS47DevWaveFx& F=*Fx;
 if(!F.VideoDir.IsEmpty())
 {
  if(F.bVideoDone)return;
  if(!F.bVideoOn&&Round.Phase==EPhase::Fight&&Round.Wave==1&&FightAge>=F.VideoFrom)
  {
   F.bVideoOn=true;F.VideoAge=0;F.VideoFrame=0;
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: film frames to %s"),*F.VideoDir);
  }
  if(F.bVideoOn)
  {
   F.VideoAge+=Dt;
   if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(F.VideoDir/FString::Printf(TEXT("f_%05d.png"),F.VideoFrame++),true,false);
   if(F.VideoAge>=F.VideoLen)
   {
    F.bVideoOn=false;F.bVideoDone=true;
    UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: film done, %d frames"),F.VideoFrame);
   }
  }
  return;
 }
 if(F.ShotsDir.IsEmpty())return;
 const bool bFight=Round.Phase==EPhase::Fight;
 if(Round.Phase==EPhase::Banner&&Round.Wave==1&&Round.Wait<BannerSeconds-1.7)F.Snap(TEXT("card"),Age);
 if(bFight&&Round.Wave==1)
 {
  if(FightAge>.5&&FightAge<1.)F.Snap(TEXT("hip"),Age);
  if(FightAge>1.8&&FightAge<2.3&&F.AdsK>.97)F.Snap(TEXT("ads"),Age);
  if(FightAge>9.&&!F.bTrigger&&Gun.Reload<=0)F.Snap(TEXT("hud"),Age);
  // (a wave the bot cannot finish must not hold the pictures up)
  if(FightAge>50.)
  {
   UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: pictures: wave 1 taken as cleared after 50 s"));
   for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut)PutAway(*B);
   for(int32 Guard=0;Guard<200&&Round.Phase==EPhase::Fight&&Round.Wave==1;++Guard){if(Round.Out==0)Round.Spawned();Round.Killed(EKind::Small);}
   SpawnSerial=0;SpawnWait=0;
  }
 }
 if(Gun.Reload>0)
 {
  const double Frac=Gun.ReloadFrac();
  if(Frac>.3&&Frac<.5)F.Snap(TEXT("reload"),Age);
  if(Frac>.78&&Frac<.86)F.Snap(TEXT("reloadbolt"),Age);
 }
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut&&B->Fall>FallSeconds+LieSeconds+.3){F.Snap(TEXT("dissolve"),Age);break;}
 if(F.SprintK>.9)F.Snap(TEXT("sprint"),Age);
 if(Round.Phase==EPhase::Banner&&Round.Wave>=2)
 {
  F.Snap(TEXT("cleared"),Age);
  if(F.bCrateOut&&Shooter.IsValid()&&FVector2D(F.CrateAt.X-Shooter->Pos.X,F.CrateAt.Z-Shooter->Pos.Z).Size()<6.5)F.Snap(TEXT("crate"),Age);
 }
 if(bFight&&Round.Wave>=2)
 {
  // the low-health look, shown for the picture and then given back; and at the end the card of a round lost
  if(FightAge>4.&&FightAge<7.5){F.bForcedLow=true;Round.Health=FMath::Min(Round.Health,20);if(FightAge>5.2)F.Snap(TEXT("low"),Age);}
  else if(F.bForcedLow&&FightAge>=7.5){F.bForcedLow=false;Round.Health=FMath::Max(Round.Health,80);}
  if(FightAge>18.&&!F.bForcedDead)
  {
   F.bForcedDead=true;
   Round.Health=0;Round.Phase=EPhase::Dead;Round.Wait=CardSeconds;
  }
 }
 if(Round.Phase==EPhase::Dead&&Round.Wait<CardSeconds-1.5)F.Snap(TEXT("dead"),Age);
 if(F.bForcedDead&&Round.Phase!=EPhase::Dead&&!F.bPicturesSaid)
 {
  F.bPicturesSaid=true;
  UE_LOG(LogS47DevWaves,Display,TEXT("S47: dev wave shooter: pictures done (%d)"),F.Snapped.Num());
 }
}

// ---------- the screen ----------

void FS47DevWaves::ShowHud(bool bShow)
{
 if(!GEngine||!GEngine->GameViewport)return;
 if(bShow&&!Hud)
 {
  HudText=MakeShared<FS47DevWaveHud>();
  Hud=SNew(S47DevWavesLocal::SS47DevWavesHud).Source(HudText);
  GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(),27);
 }
 else if(!bShow&&Hud)
 {
  GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
  Hud.Reset();
  HudText.Reset();
 }
}

void FS47DevWaves::WriteHud(double Dt)
{
 using namespace S47DevWaves;
 if(!HudText)return;
 FS47DevWaveHud& H=*HudText;
 const float D=float(Dt);
 const EPhase Was=H.Phase;
 H.Phase=Round.Phase;H.Wave=Round.Wave;H.Left=Round.Left();H.Score=Round.Score;H.Health=Round.Health;H.Mag=Gun.Mag;H.Reserve=Gun.Reserve;
 H.Times=StreakTimes(Round.Streak);H.Kills=Round.Kills;H.Best=Round.BestStreak;H.Heads=Round.Heads;
 H.Reload=float(Gun.ReloadFrac());
 H.Cap=Gun.Cap;H.GunLabel=S47DevWaves::Weapon(Held).Label;
 H.bBot=Fx&&Fx->bBot;
 const double Ads=Fx?Fx->AdsK:0.,Moving=Fx?Fx->MoveK:0.;
 // the crosshair: its gap is the spread, as wide on the screen as it is in the world (the view about 70 degrees high over 900 lines)
 H.Gap=float(4.+Spread.Deg(Ads,Moving)*12.);
 H.Shown=float(FMath::Clamp(1.-Ads*1.6,0.,1.)*(Fx?FMath::Clamp(1.-Fx->SprintK*1.5,0.,1.)*FMath::Clamp(1.-Fx->ReloadK,0.,1.):1.));
 H.HitK=FMath::Max(0.f,H.HitK-D/.22f);
 H.KillK=FMath::Max(0.f,H.KillK-D/.5f);
 H.HurtK=FMath::Max(0.f,H.HurtK-D/.7f);
 H.GotK=FMath::Max(0.f,H.GotK-D/1.6f);
 H.Pulse=FMath::Max(0.f,H.Pulse-D/.5f);
 for(float& Mark:H.HurtAt)Mark=FMath::Max(0.f,Mark-D/1.4f);
 const float Low=Round.Phase==EPhase::Dead?0.f:float(FMath::Clamp(1.-Round.Health/34.,0.,1.));
 H.LowK+=(Low-H.LowK)*FMath::Min(1.f,D*4.f);
 // the card
 if(Was!=H.Phase)H.CardT=0;
 H.CardT+=D;
 if(Round.Phase==EPhase::Banner)
 {
  H.Card=FString::Printf(TEXT("WAVE %d"),Round.Wave);
  bool bPale=false,bCrab=false,bTall=false,bNordic=false,bCosmic=false;
  for(int32 I=0;I<WaveSize(Round.Wave);++I){const EKind K=KindOf(Round.Wave,I);bPale|=K==EKind::Pale;bCrab|=K==EKind::Crab;bTall|=K==EKind::Tall;bNordic|=K==EKind::Nordic;bCosmic|=K==EKind::Cosmic;}
  FString Who=FString::Printf(TEXT("%d CONTACTS   /   %s"),WaveSize(Round.Wave),*FString(WeatherName(WeatherOf(Round.Wave))).ToUpper());
  if(bTall)Who+=TEXT("   /   TALL ONE AMONG THEM");
  else if(bCosmic)Who+=TEXT("   /   A LIGHT AMONG THEM");
  else if(bNordic)Who+=TEXT("   /   THE FAIR ONES COME TOGETHER");
  else if(bCrab)Who+=TEXT("   /   CRAWLERS AMONG THEM");
  else if(bPale)Who+=TEXT("   /   PALE ONES AMONG THEM");
  H.CardSub=Round.Wave>1?FString::Printf(TEXT("WAVE %d CLEARED   /   %s"),Round.Wave-1,*Who):Who;
  H.CardK=float(FMath::Clamp(FMath::Min(double(H.CardT)/.25,Round.Wait/.5),0.,1.));
 }
 else if(Round.Phase==EPhase::Dead)
 {
  H.Card=TEXT("YOU WENT DOWN");
  H.CardSub=FString::Printf(TEXT("WAVE %d   /   SCORE %d   /   %d DOWN   /   BEST STREAK %d"),Round.Wave,Round.Score,Round.Kills,Round.BestStreak);
  if(Extras)H.CardSub+=Extras->CardTail(); // INVASION-EXTRAS: the place on the arena's list
  H.CardK=FMath::Clamp(H.CardT/.4f,0.f,1.f);
  if(Taken&&Taken->Holding()){H.CardT=0;H.CardK=0;} // (INVASION-ABDUCTION: not while taken)
  H.DeadLeft=float(Round.Wait);
 }
 else H.CardK=FMath::Max(0.f,H.CardK-D/.3f);
 // the crate
 H.bCrate=Fx&&Fx->bCrateOut&&Round.bCrate;
 if(H.bCrate)if(const AS47Walker* W=Shooter.Get())
 {
  const FVector2D To(Fx->CrateAt.X-W->Pos.X,Fx->CrateAt.Z-W->Pos.Z),Ahead(-FMath::Sin(W->Yaw),-FMath::Cos(W->Yaw)),Right(FMath::Cos(W->Yaw),-FMath::Sin(W->Yaw));
  H.CrateM=float(To.Size());
  H.CrateDeg=float(FMath::RadiansToDegrees(FMath::Atan2(FVector2D::DotProduct(To,Right),FVector2D::DotProduct(To,Ahead))));
 }
}

// ---------- each frame ----------

void FS47DevWaves::Step(double Dt)
{
 using namespace S47DevWaves;
 StepPathing(FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.1):0.); // INVASION-PATH-20261124, ALIEN-PATH-20261124: this frame's grid, for INVASION's and Freeform's alike
 StepAuto(Dt);
 StepPlayTest(Dt); // ALIEN-INPLAY-20261120: -S47AlienInPlayTest
 if(!Running()&&!bWatching)StepPlayGate(Dt); // ALIEN-INPLAY-20261120: the gate of a normal night (an encounter, once out, steps below)
 if(bWatching&&!Running()){StepWatch(Dt);return;}
 if(!Running())return;
 const FString Off=WhyOff();
 if(!Off.IsEmpty()){Stop(*Off);return;}
 // A menu or a panel holds it, as it holds the night.
 if(M->bPausedByMenu||M->ModalOpen()||!FMath::IsFinite(Dt)||Dt<=0)return;
 const double D=FMath::Min(Dt,.1);
 Age+=D;
 const EPhase Was=Round.Phase;
 // The card of a round lost has been up its time: a new round, from wave 1 (F10's stop line ends the shooter).
 // INVASION-ABDUCTION: at no health the player is taken first; the card waits for it, and the world round them goes slow
 const bool bTaking=Taken&&Taken->Step(D,Round.Phase==EPhase::Dead,Shooter.Get());
 if(!bTaking&&Round.Step(D)){Restart();return;}
 const double Slow=Taken?D*Taken->TimeK():D;
 if(Was==EPhase::Banner&&Round.Phase==EPhase::Fight)
 {
  FightAge=0;
  if(Stage)Stage->WaveBegins(Round.Wave);
  if(Fx)Fx->Snd(TEXT("wave_sting"),FS47Sound{.Gain=.75f,.Rate=.9f},TEXT("switch"));
 }
 if(Round.Phase==EPhase::Fight)FightAge+=D;
 AS47Walker* W=Shooter.Get();
 StepBot(D);
 // The trigger and the reload, read straight off the mouse, the keyboard and the pad (no rows in the key table: they mean
 // something only here). The sights are the game's own closer look (right mouse), which the gun follows.
 bool bHeld=false,bReloadKey=false;
 if(Round.Phase!=EPhase::Dead&&W->IsActive())if(const APlayerController* PC=Cast<APlayerController>(W->GetController()))
 {
  bReloadKey=PC->WasInputKeyJustPressed(EKeys::R)||S47Gamepad::Pressed(EKeys::Gamepad_FaceButton_Left);
  bHeld=PC->IsInputKeyDown(EKeys::LeftMouseButton)||S47Gamepad::Down(EKeys::Gamepad_RightTrigger);
  StepSwitch(PC);
 }
 if(Fx&&Fx->bBot&&Round.Phase!=EPhase::Dead){bHeld|=Fx->bBotFire;bReloadKey|=Fx->bBotReload;}
 const bool bPulled=bHeld&&!bTriggerWas;
 bTriggerWas=bHeld;
 if(Fx)Fx->bTrigger=bHeld;
 if(bReloadKey)Reload();
 if(bHeld)Fire(bPulled);
 Spread.Step(D);
 StepReload(D);
 // The wave comes out one at a time, never more at once than the wave allows.
 SpawnWait-=D;
 if(Round.MaySpawn()&&SpawnWait<=0&&!S47AlienPath::TestFlag()) // (-S47InvasionPathTest: only its own are out)
 {
  if(Spawn()){Round.Spawned();SpawnWait=WaveGap(Round.Wave);SpawnDry=0;}
  else
  {
   SpawnWait=.5;SpawnDry+=.5;
   if(SpawnDry>20&&Round.Out==0){Stop(TEXT("no body or free ground here"));return;}
  }
 }
 for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut)StepBody(*B,Slow);
#if ENABLE_DRAW_DEBUG
 // -S47AlienAIDebug: the arena's doors (green across the opening, the before and after points) and its rooms' names
 if(S47AlienAI::DebugOn()&&Nav&&W)if(UWorld* World=M->Web->GetWorld())
 {
  const double Y=W->FloorY+.1;
  for(const S47AlienAI::FPortal& P:Nav->Portals)
  {
   const FVector2D Across(-P.Through.Y,P.Through.X);
   DrawDebugLine(World,S47Three::ToUE(FVector(P.Mid.X-Across.X*P.Half,Y,P.Mid.Y-Across.Y*P.Half)),S47Three::ToUE(FVector(P.Mid.X+Across.X*P.Half,Y,P.Mid.Y+Across.Y*P.Half)),FColor(80,255,120),false,0.f,0,5.f);
   for(const int32 Side:{P.A,P.B})DrawDebugSphere(World,S47Three::ToUE(FVector(S47AlienAI::PortalPoint(P,Side,false).X,Y,S47AlienAI::PortalPoint(P,Side,false).Y)),12.f,4,FColor(80,200,255),false,0.f);
   DrawDebugString(World,S47Three::ToUE(FVector(P.Mid.X,Y+2.3,P.Mid.Y)),FString::Printf(TEXT("door %s: %s / %s"),*P.Id,P.A>=0?*Nav->Rooms[P.A].Id:TEXT("out"),P.B>=0?*Nav->Rooms[P.B].Id:TEXT("out")),nullptr,FColor(80,255,120),0.f,true,.9f);
  }
 }
#endif
 if(Stage&&W)
 {
  const double Size=double(FMath::Max(1,WaveSize(Round.Wave)));
  Stage->Step(D,Round.Wave,Round.Phase,Round.Wait,FMath::Clamp(1.-double(Round.Left())/Size,0.,1.),FVector(W->Pos.X,W->FloorY,W->Pos.Z));
 }
 // INVASION-EXTRAS-20261116: the craft, the post, the radio, the flash, the lightning, slow motion; what a flash or a strike holds
 if(Extras)Extras->HoldCard(Taken&&Taken->Holding()); // INVASION-R3: the taking first, then the card with the list and the letters
 if(Extras&&W){Extras->Step(D,Round);for(const TSharedPtr<FS47DevWaveBody>& B:Bodies)if(B->bOut&&B->Fall<0&&B->Arrive<=0)B->Stagger=FMath::Max(B->Stagger,Extras->DazeAt(B->At,HeightOf(B->Kind)));}
 StepCrate(D);
 StepSound(D);
 PoseGun(D);
 if(Fx)if(USceneComponent* GunH=Fx->Holder.Get())GunH->SetHiddenInGame(Taken&&Taken->Busy(),true);
 if(Fx)Fx->Step(Slow);
 WriteHud(D);
 StepPictures(D);
}

// ---------- the rules, held by -S47SelfTest ----------

bool FS47DevWaves::SelfTest(TArray<FString>& Lines)
{
 using namespace S47DevWaves;
 bool bOk=true;
 const auto Check=[&](bool bGood,const FString& What){Lines.Add(FString::Printf(TEXT("%s devWaves: %s"),bGood?TEXT("ok"):TEXT("FAIL"),*What));bOk&=bGood;};
 bOk&=S47AlienAI::SelfTest(Lines);
 bOk&=S47AlienPath::SelfTest(Lines); // INVASION-PATH-20261124: the grid, the way, the step, held, the audit ("invasionPath:")
 bOk&=FS47ThreatNavigation::SelfTest(Lines); // PLAY-31-19 (s47.alien.RampFoot): the Roswell graph and SegmentClear ("threat navigation:"; held by the Horror test until STORY-OUT 13)
 bOk&=S47AlienInPlay::SelfTest(Lines); // ALIEN-INPLAY-20261120: the gate, one a night, never seen at spawn, nights 1 to 4 unchanged
 bOk&=FS47InvasionStage::SelfTest(Lines);
 bOk&=S47InvasionHud::SelfTest(Lines); // INVASION-HUD-20261116: the screen's zones, its font, the field camera's words hidden
 bOk&=FS47InvasionTaken::SelfTest(Lines);
 bOk&=FS47InvasionExtras::SelfTest(Lines);
 bOk&=FS47InvasionVoices::SelfTest(Lines);
 // MENU-CLICK-20261116 (Tom: mouse clicks dead on the title): the shooter's HUD lies over the whole viewport and must never take
 // the pointer; only a hit-test-invisible overlay lets the clicks through to the menus under it
 if(FSlateApplication::IsInitialized())
 {
  const TSharedRef<S47DevWavesLocal::SS47DevWavesHud> H=SNew(S47DevWavesLocal::SS47DevWavesHud).Source(MakeShared<FS47DevWaveHud>());
  Check(!H->GetVisibility().IsHitTestVisible(),TEXT("the shooter's HUD over the viewport takes no clicks (HitTestInvisible)"));
 }
 {
  // INVASION-20261116: the kinds, the guns, the arenas, the look
  bool bNordic=false,bCosmic=false,bThree=false,bEarly=true;
  for(int32 I=0;I<WaveSize(3);++I){bNordic|=KindOf(3,I)==EKind::Nordic;bCosmic|=KindOf(3,I)==EKind::Cosmic;}
  for(int32 I=0;I+2<WaveSize(2);++I)bThree|=KindOf(2,I)==EKind::Nordic&&KindOf(2,I+1)==EKind::Nordic&&KindOf(2,I+2)==EKind::Nordic;
  for(int32 I=0;I<WaveSize(2);++I)bEarly&=KindOf(2,I)!=EKind::Cosmic&&KindOf(2,I)!=EKind::Tall;
  Check(bNordic&&bCosmic&&bThree&&bEarly,TEXT("the Nordics come from wave 2, three together; the Cosmic one from wave 3"));
  bool bGuns=Weapon(0).Mesh==nullptr&&Weapon(0).Pellets==1&&Weapon(0).Mag==MagSize&&Weapon(0).Shell==0&&!IsShotgun(0);
  for(int32 I=1;I<NumWeapons;++I)
  {
   const FWeapon& Wp=Weapon(I);
   bGuns&=IsShotgun(I)&&Wp.Mesh!=nullptr&&FString(Wp.Mesh).StartsWith(TEXT("/Game/FPSShotguns_VOL3/Meshes/SM_"))&&FString(Wp.Mesh).Contains(TEXT("_00a."))
    &&Wp.Pellets>=8&&Wp.Pellets<=10&&Wp.Mag>=6&&Wp.Mag<=8&&Wp.Gap>=.5&&Wp.Shell>0&&Wp.Spread>Weapon(0).Spread+3.&&Wp.Kick>=2.
    &&Wp.Reach>0&&Wp.Reach<Range*.3;
  }
  Check(NumWeapons>=3&&NumWeapons<=4&&bGuns,TEXT("the carbine and two or three shotguns: 8 to 10 pellets, a wide cone, a short reach, a hard kick, 6 to 8 shells, a pump"));
  FGun Pump;Pump.Arm(Weapon(1));
  const bool bOne=Pump.Fire(),bAgain=Pump.Fire(),bPumping=Pump.Pumping();
  Pump.Step(Weapon(1).Gap*.5);
  const bool bHalfPump=Pump.Fire();
  Pump.Step(Weapon(1).Gap*.5+.01);
  Check(bOne&&!bAgain&&bPumping&&!bHalfPump&&!Pump.Pumping()&&Pump.Fire()&&Pump.Mag==Weapon(1).Mag-2,TEXT("a shotgun is pumped between shots: no second shot until the pump is home"));
  FGun Shells;Shells.Arm(Weapon(1));
  Shells.Mag=0;Shells.Cool=0;
  const int32 Carried=Shells.Reserve;
  const bool bStart=Shells.StartReload()&&Shells.bRack;
  const bool bFirstIn=!Shells.Step(Weapon(1).Shell+.001)&&Shells.Mag==1&&Shells.Loaded==1;
  const bool bMid=Shells.CanFire();
  Shells.Step(Weapon(1).Shell*.5);
  const bool bShot=Shells.Fire(); // a shot stops the loading
  const bool bStopped=Shells.Reload<=0&&Shells.Mag==0;
  Check(bStart&&bFirstIn&&bMid&&bShot&&bStopped&&Shells.Reserve==Carried-1,TEXT("a shotgun is loaded a shell at a time, and may be fired between shells (which stops the loading)"));
  FGun Empty;Empty.Arm(Weapon(1));
  Empty.Mag=0;
  Empty.StartReload();
  bool bFilled=false;int32 Steps=0;
  for(;Steps<200&&!bFilled;++Steps)bFilled=Empty.Step(.05);
  const double Took=Steps*.05;
  Check(bFilled&&Empty.Mag==Weapon(1).Mag&&Empty.bRacked&&Empty.Pumping()&&Took>=Weapon(1).Shell*Weapon(1).Mag-.06&&Took<=Weapon(1).Shell*Weapon(1).Mag+.06,
   TEXT("from empty: every shell its own time, then the pump is worked before the first shot"));
  FGun Few;Few.Arm(Weapon(2));
  Few.Mag=0;Few.Reserve=2;Few.StartReload();
  const bool bFew=Few.Step(Weapon(2).Shell*3.)&&Few.Mag==2&&Few.Reserve==0;
  FGun Big;Big.Arm(Weapon(2));Big.Mag=1;Big.StartReload();
  const bool bBig=Big.Step(10.)&&Big.Mag==Big.Cap&&!Big.bRacked&&!Big.Pumping();
  Check(bFew&&bBig,TEXT("the loading stops when nothing is carried, a long step loads every shell it covers, and a gun not emptied needs no pump"));
  bool Own[NumWeapons]={true,false,false,false};
  const int32 After1=CrateGun(1,Own),After2=CrateGun(2,Own);
  Own[After2>0?After2:1]=true;
  const int32 After3=CrateGun(3,Own),After4=CrateGun(4,Own);
  if(After3>0)Own[After3]=true;
  const int32 AfterBoss=CrateGun(5,Own);
  bool Missed[NumWeapons]={true,false,false,false};
  const int32 Late=CrateGun(4,Missed);
  bool All[NumWeapons]={true,true,true,true};
  Check(After1==-1&&After2==1&&After3==2&&After4==-1&&WaveDef(5).bBoss&&AfterBoss==3&&Late==1&&CrateGun(10,All)==-1,
   TEXT("the shotguns are found in the crates after waves 2 and 3 and after the boss wave, the first in a later crate if those were missed"));
  Check(CarbineShown(0,false)&&CarbineShown(0,true)&&CarbineShown(1,false)&&!CarbineShown(1,true)&&!CarbineShown(3,true),
   TEXT("a shotgun whose bought mesh is not in this build is held in the carbine's body; the carbine always is"));
  Check(Arenas().Num()>=1&&FString(Arenas()[0].Area)==TEXT("saro")&&(bInvasionUnlocked||S47Unlocks::LockRuleOn())&&!Look().IsEmpty()&&S47Picture::Normalize(TEXT("bodycam"))==TEXT("bodycam"),TEXT("INVASION is fought in the SARO yard (the first arena), open with s47.invasion.Lock=0 (LOOP-R12A: with 1 the title decides), with the Bodycam look unless the title chose another"));
  bool bWeather=true;
  for(int32 Wv=1;Wv<=8;++Wv)bWeather&=WaveDef(Wv).Weather==WeatherOf(Wv)&&WaveDef(Wv).Size==WaveSize(Wv)&&WaveDef(Wv).bUfo;
  Check(bWeather&&WaveDef(1).Music<WaveDef(5).Music,TEXT("each wave as data: its size, weather, the craft between, a harder piece as they go"));
 }
 {
  bool bGrows=true,bCapped=true;
  for(int32 N=1;N<60;++N)
  {
   bGrows&=WaveSize(N+1)>=WaveSize(N)&&WaveSpeed(N+1)>=WaveSpeed(N)&&WaveAtOnce(N+1)>=WaveAtOnce(N)&&WaveGap(N+1)<=WaveGap(N);
   bCapped&=WaveSize(N)<=MostInWave&&WaveAtOnce(N)<=MostAtOnce&&WaveSpeed(N)<=4.2&&WaveGap(N)>=.45;
  }
  Check(bGrows&&WaveSize(2)>WaveSize(1)&&WaveSpeed(2)>WaveSpeed(1),FString::Printf(TEXT("each wave is at least as big and as fast as the one before (wave 1: %d at %.2f m/s, wave 5: %d at %.2f m/s)"),WaveSize(1),WaveSpeed(1),WaveSize(5),WaveSpeed(5)));
  Check(bCapped&&WaveSize(0)==WaveSize(1)&&WaveSize(-3)==WaveSize(1),TEXT("size, speed and how many at once stop at their caps; a wave below 1 is wave 1"));
  Check(WaveSpeed(1)*PaceOf(EKind::Crab)<3.04&&WaveSpeed(1)*PaceOf(EKind::Small)*(1.+S47DevWavesLocal::PaceSpread)*S47DevWavesLocal::LungeTimes<3.04,
   TEXT("in wave 1 even the fastest kind, at its quickest and lunging, is slower than the player's run"));
 }
 {
  bool bSmall=true,bPale=false,bCrab=false,bTall=false;
  for(int32 I=0;I<WaveSize(1);++I)bSmall&=KindOf(1,I)==EKind::Small;
  for(int32 I=0;I<WaveSize(4);++I){const EKind K=KindOf(4,I);bPale|=K==EKind::Pale;bCrab|=K==EKind::Crab;bTall|=K==EKind::Tall;}
  Check(bSmall&&bPale&&bCrab&&bTall,TEXT("wave 1 is small Roswells only; by wave 4 the Pale One, the crab and the Tall One come too"));
  Check(HealthOf(EKind::Tall)>HealthOf(EKind::Pale)&&HealthOf(EKind::Pale)>HealthOf(EKind::Small)&&ScoreOf(EKind::Tall)>ScoreOf(EKind::Small),TEXT("the bigger the body, the more shots it takes and the more it scores"));
  Check(HeadShot(EKind::Pale,1.9)&&!HeadShot(EKind::Pale,1.2)&&!HeadShot(EKind::Crab,.9)&&ShotDamage(true)==2*ShotDamage(false),TEXT("a round in the head counts double; the crab on all fours has no such place"));
  Check(FlankOf(0)==0&&FlankOf(1)>0&&FlankOf(2)<0&&FlankOf(3)==0&&FlankOf(-1)<0,TEXT("of every three that come, one comes straight on, one round the left and one round the right"));
 }
 {
  FGun G;
  int32 Shots=0;
  for(int32 I=0;I<400&&G.Mag>0;++I){if(G.Fire())++Shots;G.Step(ShotGap);}
  Check(Shots==MagSize&&G.Mag==0&&!G.Fire(),FString::Printf(TEXT("a magazine is %d shots, and an empty gun does not fire"),MagSize));
  FGun Quick;
  const bool bFirst=Quick.Fire(),bAtOnce=Quick.Fire();
  Quick.Step(ShotGap*.5);
  const bool bHalf=Quick.Fire();
  Quick.Step(ShotGap*.5);
  Check(bFirst&&!bAtOnce&&!bHalf&&Quick.Fire(),TEXT("a shot waits out the gap after the one before"));
  FGun Full;
  Check(!Full.StartReload(),TEXT("a full magazine is not changed"));
  const bool bBegan=G.StartReload(),bTwice=G.StartReload();
  const bool bEarly=G.Step(ReloadSeconds*.5);
  const bool bDuring=G.Fire();
  const double Half=G.ReloadFrac();
  const bool bDone=G.Step(ReloadSeconds*.5+.001);
  Check(bBegan&&!bTwice&&!bEarly&&!bDuring&&bDone&&G.Mag==MagSize&&G.Reserve==StartReserve-MagSize&&Half>.45&&Half<.55&&G.ReloadFrac()==0&&G.Fire(),
   TEXT("a reload takes its time, nothing fires during it, and the magazine is filled from what is carried"));
  FGun Last;
  Last.Mag=0;Last.Reserve=7;
  const bool bLast=Last.StartReload();
  Last.Step(ReloadSeconds+.01);
  FGun None;
  None.Mag=3;None.Reserve=0;
  Check(bLast&&Last.Mag==7&&Last.Reserve==0&&!None.StartReload(),TEXT("the last rounds carried make a short magazine; with nothing carried there is no reload"));
  None.Supply();
  FGun Rich;
  Rich.Reserve=MostReserve-5;
  Rich.Supply();
  Check(None.Reserve==CrateAmmo&&Rich.Reserve==MostReserve,TEXT("a crate gives rounds to carry, never more than can be carried"));
  bool bOrder=true;
  for(int32 I=1;I<int32(EBeat::Num);++I)bOrder&=BeatAt(EBeat(I))>BeatAt(EBeat(I-1));
  Check(bOrder&&BeatOf(0)==EBeat::Lower&&BeatOf(.2)==EBeat::MagOut&&BeatOf(.6)==EBeat::MagIn&&BeatOf(.8)==EBeat::BoltBack&&BeatOf(.9)==EBeat::BoltHome&&BeatOf(.99)==EBeat::Raise&&BeatAt(EBeat::Raise)<1,
   TEXT("the reload goes in its beats: lowered, magazine out, magazine in, bolt back, bolt home, raised, all before it is done"));
 }
 {
  FSpread S;
  const double HipStill=S.Deg(0,0),AdsStill=S.Deg(1,0),HipWalk=S.Deg(0,1);
  for(int32 I=0;I<60;++I)S.Shot(0);
  const double HipHot=S.Deg(0,0);
  S.Step(.05);
  const double Held=S.Deg(0,0);
  for(int32 I=0;I<120;++I)S.Step(1/60.);
  Check(AdsStill<HipStill*.2&&HipWalk>HipStill&&HipHot>HipStill+2&&HipHot<HipStill+3.3&&Held==HipHot&&FMath::IsNearlyEqual(S.Deg(0,0),HipStill,1e-9),
   FString::Printf(TEXT("the shots go wider from the hip than down the sights, wider walking, wider with fire up to a cap, and narrow again when the fire stops (%.2f, %.2f, %.2f degrees)"),AdsStill,HipStill,HipHot));
  FSpring K;
  K.Kick(3.,13.);
  double Peak=0,Back=0;
  for(int32 I=0;I<240;++I){K.Step(1/120.,13.,.62);Peak=FMath::Max(Peak,K.X);Back=FMath::Min(Back,K.X);}
  Check(Peak>1.8&&Peak<4.2&&Back>-1.&&FMath::Abs(K.X)<.01&&FMath::Abs(K.V)<.5,FString::Printf(TEXT("a kick throws the gun about as far as it says and it comes back to rest (asked 3.0, went %.2f)"),Peak));
  FSpring Slow;
  Slow.Kick(1.,5.);
  Slow.Step(10.,5.,.5);
  Check(FMath::IsFinite(Slow.X)&&FMath::Abs(Slow.X)<1.5,TEXT("one very long frame does not throw a spring away"));
 }
 {
  Check(Hurt(100,12)==88&&Hurt(5,12)==0&&Hurt(40,-9)==40&&Hurt(0,12)==0,TEXT("a touch takes its damage, never below nothing, and nothing heals by a negative one"));
  FRound R;
  R.Begin();
  const bool bWaits=R.Phase==EPhase::Banner&&!R.MaySpawn();
  R.Step(BannerSeconds+.01);
  bool bFight=R.Phase==EPhase::Fight&&R.MaySpawn()&&R.Left()==WaveSize(1);
  int32 Most=0;
  while(R.MaySpawn()){R.Spawned();Most=FMath::Max(Most,R.Out);}
  bFight&=Most==WaveAtOnce(1)&&!R.MaySpawn();
  Check(bWaits&&bFight,TEXT("a round begins with a banner, then wave 1 comes out, never more at once than the wave allows"));
  for(int32 I=0;I<3;++I)R.Touched();
  const int32 Before=R.Health;
  int32 Guard=0,Want=0,Nth=0;
  while(R.Wave==1&&Guard++<200){if(R.Out==0)R.Spawned();Want+=ScoreOf(EKind::Small)*StreakTimes(Nth++);R.Killed(EKind::Small);}
  Check(R.Wave==2&&R.Phase==EPhase::Banner&&R.Kills==WaveSize(1)&&R.ToCome==WaveSize(2)&&R.Out==0&&R.Health==FMath::Min(StartHealth,Before+WaveHeal)&&R.Score==Want&&R.bCrate&&R.Streak==WaveSize(1),
   TEXT("the last one of a wave down: the next wave is announced, a little health comes back, a crate is marked, and the score counts each kill by the streak"));
  const int32 AtBanner=R.Health;
  R.Touched();
  Check(R.Health==AtBanner,TEXT("nothing hurts during the banner between waves"));
  const bool bTook=R.TakeCrate(),bAgain=R.TakeCrate();
  Check(bTook&&!bAgain&&R.Health==FMath::Min(StartHealth,AtBanner+CrateHeal)&&!R.bCrate,TEXT("the crate is taken once, and gives health back"));
  Check(StreakTimes(0)==1&&StreakTimes(2)==1&&StreakTimes(3)==2&&StreakTimes(11)==4&&StreakTimes(99)==5&&StreakTimes(-4)==1,TEXT("every three kills in a row is one more times the score, to five"));
  R.Step(FMath::Max(StreakGap,BannerSeconds)+.01); // past the streak and the banner between waves (INVASION: 7 s, for the weather and the craft)
  const bool bCold=R.Streak==0;
  FRound Hot;
  Hot.Begin();Hot.Step(BannerSeconds+.01);Hot.Spawned();Hot.Spawned();
  const int32 Body=Hot.Killed(EKind::Pale),Head=Hot.Killed(EKind::Pale,true);
  const bool bRan=Hot.Streak==2;
  Hot.Spawned();Hot.Touched();
  Check(bCold&&Body==ScoreOf(EKind::Pale)&&Head==ScoreOf(EKind::Pale)*3/2&&Hot.Heads==1&&bRan&&Hot.Streak==0&&Hot.BestStreak==2,TEXT("a streak ends when too long passes or the player is touched; a kill by the head scores half as much again"));
  int32 Touches=0;
  while(R.Phase==EPhase::Fight&&Touches<100){R.Touched();++Touches;}
  const bool bCard=R.Phase==EPhase::Dead&&R.Health==0&&!R.Step(CardSeconds*.5)&&!R.TakeCrate();
  Check(bCard&&R.Step(CardSeconds*.5+.01)&&R.Wave==2,TEXT("at no health the round is over: the card says the wave reached and stays its time, then a new round begins"));
  FRound L;
  L.Begin();L.Step(BannerSeconds+.01);L.Spawned();
  const int32 Was=L.Left();
  L.Lost();
  Check(L.Left()==Was&&L.Out==0&&L.Kills==0,TEXT("a body that went with its world is not a kill: it comes again"));
 }
 {
  // The trigger held for ten seconds at sixty frames a second: the muzzle's light, in any one second.
  FGun G;
  TArray<double> Flashes;
  double Last=-10;
  int32 CalmFlashes=0,Fired=0;
  for(int32 Frame=0;Frame<600;++Frame)
  {
   const double Now=Frame/60.;
   if(G.Mag<=0)G.Mag=MagSize;
   if(G.Fire())
   {
    ++Fired;
    if(FlashMay(Now,Last,false)){Last=Now;Flashes.Add(Now);}
    if(FlashMay(Now,-10,true))++CalmFlashes;
   }
   G.Step(1/60.);
  }
  int32 Worst=0;
  for(int32 I=0;I<Flashes.Num();++I){int32 N=0;for(int32 K=I;K<Flashes.Num()&&Flashes[K]<Flashes[I]+1.;++K)++N;Worst=FMath::Max(Worst,N);}
  Check(Fired>60&&Flashes.Num()>10&&Worst<=3,FString::Printf(TEXT("the muzzle's light comes at most three times in any second with the trigger held (%d rounds, %d at most)"),Fired,Worst));
  Check(CalmFlashes==0,TEXT("with Calm flashes chosen the muzzle gives no light at all"));
 }
 {
  const FVector Eye(0,1.62,0),North(0,0,-1);
  const double Hit=RayBody(Eye,(FVector(0,.7,-10)-Eye).GetSafeNormal(),FVector(0,0,-10),1.2,.32);
  Check(Hit>9.6&&Hit<10.1,FString::Printf(TEXT("a shot aimed at the chest of a small one ten metres off strikes it (at %.2f m)"),Hit));
  Check(RayBody(Eye,(FVector(.8,.7,-10)-Eye).GetSafeNormal(),FVector(0,0,-10),1.2,.32)<0,TEXT("a shot past its side misses"));
  Check(RayBody(Eye,North,FVector(0,0,-10),1.2,.32)<0,TEXT("a level shot from the eye goes over a small one's head"));
  Check(RayBody(Eye,North,FVector(0,0,10),2.,.4)<0,TEXT("one behind the player is not struck"));
  Check(RayBody(Eye,FVector(0,.05,-1).GetSafeNormal(),FVector(0,0,-10),2.5,.4)>0,TEXT("a shot a little high still strikes a tall one"));
 }
 {
  // What is given back is what was kept, whatever happened in between.
  FStand Kept;
  Kept.Pos=FVector(-3.25,0,-29);Kept.FloorY=.4;Kept.Yaw=1.1;Kept.Pitch=-.2;Kept.bCrouch=true;
  FStand Cur=Kept;
  Cur.Pos=FVector(7,0,19);Cur.FloorY=0;Cur.Yaw=UE_DOUBLE_PI;Cur.Pitch=.5;Cur.bCrouch=false;
  const bool bMoved=!(Cur==Kept);
  Cur=Kept;
  Check(bMoved&&Cur==Kept&&Cur.Pos==FVector(-3.25,0,-29)&&Cur.bCrouch,TEXT("stopping gives back the place, the floor, the look and the crouch the player had"));
  FRound Fresh;
  Check(Fresh.Phase==EPhase::Off&&!Fresh.MaySpawn()&&!Fresh.TakeCrate(),TEXT("a round not begun is off: nothing comes out, and nothing is held"));
 } {
  // INVASION-R2: SARO's rooms and doors as the export and the east wing give them (the walks across the five doorways, the wing's
  // walls with their gaps): every door joins its two sides, and the way from the yard to the garage and to the records room is found
  using namespace S47AlienAI;
  FS47InvasionNav N;N.Area=TEXT("saro");
  N.Rooms.Add({FBox2D(FVector2D(-5.75,-4.22),FVector2D(5.75,4.22)),TEXT("control room")});
  N.Rooms.Add({FBox2D(FVector2D(-5.75,5.05),FVector2D(1.75,6.35)),TEXT("corridor")});
  N.Rooms.Add({FBox2D(FVector2D(-5.75,7.05),FVector2D(-1.25,10.25)),TEXT("records")});
  N.Rooms.Add({FBox2D(FVector2D(12.8,-5.8),FVector2D(19,.8)),TEXT("lab")});
  for(int32 I=0;I<4;++I)N.Rooms.Add({FS47EastWing::Room(I),FString::Printf(TEXT("wing%d"),I)});
  const struct{const TCHAR* Id;double X0,X1,Z0,Z1;}Doors[]={{TEXT("eastDoor"),5,7.1,1.12,2.08},{TEXT("southDoor"),-2.88,-1.92,3.6,5.8},{TEXT("labDoor"),12,13.6,-1.7,-.7},{TEXT("exitDoor"),-6.9,-5,5.25,6.15},{TEXT("recordsDoor"),-4.38,-3.42,5.6,7.7}};
  for(const auto& D:Doors)
  {
   FPortal P;P.Id=D.Id;P.Mid=FVector2D((D.X0+D.X1)*.5,(D.Z0+D.Z1)*.5);
   const bool bX=D.X1-D.X0>=D.Z1-D.Z0;P.Through=bX?FVector2D(1,0):FVector2D(0,1);P.Half=(bX?D.Z1-D.Z0:D.X1-D.X0)*.5;N.Portals.Add(P);
  }
  // the east wing's walls (S47EastWing::Walls, its native doors present)
  const double X0=20.6,X1=38.6,Z0=-5.5,Z1=5.5,T=.25,LabX=26.,GarageX=31.6,StoreZ=.5;
  TArray<FS47Rect> Walls;
  const auto R=[&Walls](double A,double B,double C,double D,const TCHAR* Id){FS47Rect W;W.MinX=A;W.MaxX=B;W.MinZ=C;W.MaxZ=D;W.Id=Id;Walls.Add(W);};
  R(X0,21.3,Z1-T,Z1,TEXT("s0"));R(22.4,33.2,Z1-T,Z1,TEXT("s1"));R(37.6,X1,Z1-T,Z1,TEXT("s2"));R(X0,X1,Z0,Z0+T,TEXT("n"));R(X0,X0+T,Z0,Z1,TEXT("w"));
  R(X1-T,X1,Z0,1.2,TEXT("e0"));R(X1-T,X1,2.3,Z1,TEXT("e1"));
  R(LabX-.08,LabX+.08,Z0,2.4,TEXT("lab0"));R(LabX-.08,LabX+.08,3.4,Z1,TEXT("lab1"));
  R(GarageX-.08,GarageX+.08,Z0,-3.,TEXT("g0"));R(GarageX-.08,GarageX+.08,-2.,2.9,TEXT("g1"));R(GarageX-.08,GarageX+.08,3.9,Z1,TEXT("g2"));
  R(LabX,28.3,StoreZ-.08,StoreZ+.08,TEXT("st0"));R(29.3,GarageX,StoreZ-.08,StoreZ+.08,TEXT("st1"));
  TArray<FPortal> Found;S47DevWavesNav::Gaps(Walls,Found);
  N.Portals.Append(Found);
  LinkPortals(N.Portals,N.Rooms);
  int32 Joined=0;for(const FPortal& P:N.Portals)Joined+=P.A!=P.B;
  TArray<int32> ToGarage,ToRecords,GarageToLab;
  const bool bGarage=Route(N.Portals,-1,7,ToGarage),bRecords=Route(N.Portals,-1,2,ToRecords),bInside=Route(N.Portals,7,4,GarageToLab);
  Check(N.Portals.Num()==12&&Joined==12,FString::Printf(TEXT("SARO's doors: the station's five and the east wing's seven openings each join two sides (%d found, %d joined)"),N.Portals.Num(),Joined));
  Check(bGarage&&ToGarage.Num()==1&&bRecords&&ToRecords.Num()==2&&N.Portals[ToRecords[0]].Id==TEXT("exitDoor")&&N.Portals[ToRecords[1]].Id==TEXT("recordsDoor")&&bInside&&GarageToLab.Num()==2,
   TEXT("the way from the yard into the garage is one door; to the records room, in at the visitor entrance and through the records door; garage to wing lab, two inner doors"));
  // and none comes out in the garage or the control room, the yard is open
  Check(S47DevWavesNav::Indoors(&N,nullptr,FVector(35,0,0),nullptr)&&S47DevWavesNav::Indoors(&N,nullptr,FVector(0,0,0),nullptr)&&!S47DevWavesNav::Indoors(&N,nullptr,FVector(7,0,19),nullptr),
   TEXT("a spot in the garage or the control room is indoors (none comes out there); the yard is not"));
 }

 return bOk;
}
