#include "S47Ordinary.h"
#include "S47Audio.h"
#include "S47Balloon.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47Drive.h"
#include "S47FarmWorld.h"
#include "S47FieldOutcome.h"
#include "S47FieldRadio.h"
#include "S47FieldSources.h"
#include "S47Freeform.h"
#include "S47Geo.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47OpenLand.h"
#include "S47PhotoLoop.h"
#include "S47Places.h"
#include "S47Rumble.h"
#include "S47Soundscape.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47WeekCasePost.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "CoreGlobals.h"
#include "Misc/PackageName.h"
#include "UObject/GarbageCollection.h"

// FELT-0212 slice C: see S47Ordinary.h.
namespace S47OrdinaryLocal
{
 TAutoConsoleVariable<int32> CvOrdinary(TEXT("s47.field.Ordinary"),1,TEXT("FELT-0212: about one lead night in four from night 3 (never a big, spine, week case or drive-out night) the lead is something ordinary (a weather balloon's radiosonde, a rancher's spent flare, a stock trailer at a gate), called in on the CB; picking it up, reading its plate or photographing it pays a small safe sum and a standing mark, resolves the bearing and files EXPLAINED; later the same look may lie at a real lead's place. 1 on, 0 the leads exactly as before. Read live."));

 using namespace S47Ordinary;
 uint32 Mix(int32 Seed,int32 Night,uint32 Salt)
 {
  uint32 V=uint32(Seed)*0x9E3779B1u^(uint32(Night)*0x85EBCA77u+Salt);
  V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;V^=V>>16;return V;
 }
 const TCHAR* const Lit=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const TCHAR* const Trans=TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans");
 const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const Cyl=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const Plane=TEXT("/Engine/BasicShapes/Plane.Plane");
 const TCHAR* const TrailerModel=TEXT("/Game/Lived/Farmyard/SM_Yard_StockTrailer");

 struct FPart{TWeakObjectPtr<UStaticMeshComponent> C;FVector At=FVector::ZeroVector;float Yaw=0;bool bPhoto=true;};
 struct FShown
 {
  FString Src,Area;EKind Kind=EKind::None;bool bLike=false;
  TArray<FPart> Parts;TWeakObjectPtr<UPointLightComponent> Lamp;TWeakObjectPtr<UMaterialInstanceDynamic> Glow;
  FVector Stand=FVector::ZeroVector,LampAt=FVector::ZeroVector;double T=0;
 };
 bool NeedsRelay(const FString& ShownArea,const FString& CurrentArea){return ShownArea!=CurrentArea;}
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;const void* Session=nullptr;
  double AskIn=0;
  TArray<FShown> Shown;
  TSharedPtr<uint8> Life; // the interactables' guard: a new session lets the old ones go quiet
 };
 FState& St(){static FState S;return S;}
 bool WorldAlive(){return !IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting();}
 void Drop(FShown& S)
 {
  if(WorldAlive()){for(FPart& P:S.Parts)if(UStaticMeshComponent* C=P.C.Get())C->DestroyComponent();if(UPointLightComponent* L=S.Lamp.Get())L->DestroyComponent();}
  S.Parts.Reset();S.Lamp.Reset();S.Glow.Reset();
 }
 void Reset(FState& S){for(FShown& Each:S.Shown)Drop(Each);S.Shown.Reset();S.AskIn=0;S.Life=MakeShared<uint8>(0);}

 UMaterialInstanceDynamic* Mat(US47Main* M,const FLinearColor& Color,float Rough,bool bTrans=false,float Opacity=1.f)
 {
  auto* Base=LoadObject<UMaterialInterface>(nullptr,bTrans?Trans:Lit);
  if(!Base)return nullptr;
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
  Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("UseMap"),0);
  Mid->SetVectorParameterValue(TEXT("Color"),Color);Mid->SetScalarParameterValue(TEXT("Roughness"),Rough);
  if(bTrans)Mid->SetScalarParameterValue(TEXT("Opacity"),Opacity);
  return Mid;
 }
 double GroundAt(US47Main* M,const FVector& At)
 {
  UWorld* W=M->Web->GetWorld();
  if(!W)return At.Y;
  FHitResult Hit;FCollisionQueryParams Q(TEXT("S47OrdinaryGround"),true);if(M->Player)Q.AddIgnoredActor(M->Player.Get());
  if(W->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(At.X,At.Y+4.,At.Z)),S47Three::ToUE(FVector(At.X,At.Y-8.,At.Z)),ECC_Visibility,Q))return S47Three::ToThree(Hit.ImpactPoint).Y;
  return At.Y;
 }
 UStaticMeshComponent* Part(US47Main* M,FShown& S,UStaticMesh* Mesh,const FVector& At,const FVector& Scale,float Yaw,UMaterialInterface* Mt,bool bUse,const FRotator& Tilt=FRotator::ZeroRotator,bool bPhoto=true)
 {
  AS47Web* W=M->Web.Get();
  if(!W||!Mesh)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(TEXT("S47Ordinary"))));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);C->SetForceDisableNanite(true);
  if(Mt)C->SetMaterial(0,Mt);
  C->SetWorldScale3D(Scale);C->SetWorldRotation((FRotator(0,Yaw,0).Quaternion()*Tilt.Quaternion()).Rotator());
  if(bUse){C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetWorldLocation(S47Three::ToUE(S.Stand+At));
  C->RegisterComponent();
  FPart P;P.C=C;P.At=At;P.Yaw=Yaw;P.bPhoto=bPhoto;S.Parts.Add(P);
  return C;
 }
 FString TitleOf(const FS47FreeformSession& F,const FString& Place){return F.EventPlaces?F.EventPlaces->TitleOf(Place):FString(TEXT("somewhere out there"));}

 void Resolve(US47Main* M,const FString& SrcId,bool bPhoto);
 void Touch(US47Main* M,const FString& SrcId);

 // Lays the thing at its source's place on the land the player is on, with its E.
 void Lay(US47Main* M,FS47FreeformSession& F,FShown& S,const FS47FieldSources::FSource& Src)
 {
  AS47Web* W=M->Web.Get();
  const FString Area=W->Area();
  S.Area=Area;
  const uint32 R=Mix(F.Seed(),Src.Night,0x4f524431u);
  // a few metres off the place's own spot, on its ground
  FVector At=StandFor(Area,F.Seed(),Src.Night,Src.X,Src.Z);At.Y=GroundAt(M,At);
  S.Stand=At;
  const float Yaw=float((R>>7)%360u);
  auto* CubeMesh=LoadObject<UStaticMesh>(nullptr,Cube);auto* BallMesh=LoadObject<UStaticMesh>(nullptr,Ball);auto* CylMesh=LoadObject<UStaticMesh>(nullptr,Cyl);auto* PlaneMesh=LoadObject<UStaticMesh>(nullptr,Plane);
  UStaticMeshComponent* Use=nullptr;
  switch(S.Kind)
  {
  case EKind::Radiosonde:
  {
   // the balloon's own model where it is in; else the burst rubber, the cord and a pale box as basic shapes; a red beacon on the box
   UStaticMesh* Rubber=FS47Balloon::LoadPiece(TEXT("envelope"));UStaticMesh* Box=FS47Balloon::LoadPiece(TEXT("radiosonde"));
   if(Rubber)Part(M,S,Rubber,FVector(0,0,0),FVector(1),Yaw,nullptr,false);
   else Part(M,S,BallMesh,FVector(0,.08,0),FVector(3.,2.2,.16),Yaw,Mat(M,FLinearColor(.78,.74,.66),.9f),false);
   Part(M,S,CubeMesh,FVector(-1.1,.01,.4),FVector(.019,.0002,.0002)*100.,Yaw+38,Mat(M,FLinearColor(.2,.2,.2),.8f),false);
   if(Box)Use=Part(M,S,Box,FVector(1.9,0,1.45),FVector(1),Yaw,nullptr,true);
   else Use=Part(M,S,CubeMesh,FVector(1.9,.05,1.45),FVector(.2,.15,.1),Yaw+15,Mat(M,FLinearColor(.85,.83,.78),.92f),true);
   S.LampAt=FVector(1.97,.115,1.41);
   if(UMaterialInstanceDynamic* G=Mat(M,FLinearColor(.5,.05,.03),.25f))
   {
    G->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.1f,.05f));G->SetScalarParameterValue(TEXT("EmissivePower"),0.f);S.Glow=G;
    Part(M,S,BallMesh,S.LampAt,FVector(.026,.026,.02),0,G,false);
   }
   break;
  }
  case EKind::Flare:
  {
   // the spent flare on its side in a scorched patch, the burnt end still smoking a little red
   Part(M,S,PlaneMesh,FVector(0,.01,0),FVector(.9,.9,1),Yaw,Mat(M,FLinearColor(.05,.04,.035),.95f,true,.55f),false);
   Use=Part(M,S,CylMesh,FVector(0,.02,0),FVector(.035,.035,.24),Yaw,Mat(M,FLinearColor(.55,.07,.05),.6f),true,FRotator(90,0,0));
   // the burnt end along the tube (laid along its own x, then turned by the yaw: x east and z south in the road's frame)
   S.LampAt=FVector(FMath::Cos(FMath::DegreesToRadians(Yaw))*.13,.02,FMath::Sin(FMath::DegreesToRadians(Yaw))*.13);
   if(UMaterialInstanceDynamic* G=Mat(M,FLinearColor(.08,.02,.01),.9f))
   {
    G->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.25f,.05f));G->SetScalarParameterValue(TEXT("EmissivePower"),0.f);S.Glow=G;
    Part(M,S,CylMesh,S.LampAt,FVector(.037,.037,.03),Yaw,G,false,FRotator(90,0,0));
   }
   break;
  }
  case EKind::Trailer:
  {
   // the farm's own stock trailer at a gate, its brand plate on the tail gate
   UStaticMesh* Trailer=FPackageName::DoesPackageExist(TrailerModel)?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Lived/Farmyard/SM_Yard_StockTrailer.SM_Yard_StockTrailer")):nullptr;
   if(Trailer)Part(M,S,Trailer,FVector(0,0,0),FVector(1),Yaw,nullptr,false);
   else Part(M,S,CubeMesh,FVector(0,1.05,0),FVector(1.9,4.6,1.7),Yaw,Mat(M,FLinearColor(.32,.22,.15),.85f),false);
   const double Rad=FMath::DegreesToRadians(Yaw);
   // its own +y (the length) after the yaw is (-sin, cos) in the road's frame; the tail is the far end of -y
   const FVector Along(-FMath::Sin(Rad),0,FMath::Cos(Rad)),Across(FMath::Cos(Rad),0,FMath::Sin(Rad));
   const FVector Tail=Along*-2.45+FVector(0,.75,0);
   Use=Part(M,S,CubeMesh,Tail,FVector(.32,.02,.16),Yaw,Mat(M,FLinearColor(.75,.7,.55),.5f),true);
   // the truck's ruts where it was backed and left (not part of photo framing/box)
   for(int32 I=0;I<2;++I)Part(M,S,PlaneMesh,Across*(I?.9:-.9)+Along*-6.+FVector(0,.012,0),FVector(.28,7.,1),Yaw,Mat(M,FLinearColor(.16,.12,.09),.95f,true,.4f),false,FRotator::ZeroRotator,false);
   break;
  }
  default:break;
  }
  if(S.Glow.IsValid())
  {
   auto* L=NewObject<UPointLightComponent>(W,MakeUniqueObjectName(W,UPointLightComponent::StaticClass(),FName(TEXT("S47OrdinaryLamp"))));
   L->SetupAttachment(W->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0);
   L->SetLightColor(S.Kind==EKind::Flare?FLinearColor(1.f,.3f,.08f):FLinearColor(1.f,.18f,.08f));L->SetAttenuationRadius(S.Kind==EKind::Flare?300:900);L->SetCastShadows(false);
   L->SetWorldLocation(S47Three::ToUE(S.Stand+S.LampAt+FVector(0,.08,0)));L->RegisterComponent();S.Lamp=L;
  }
  if(Use&&IsValid(M->Inter))
  {
   const TCHAR* Group=ParentGroupFor(Area);
   const int32 Root=Group?W->Handle(Group):-1;
   const FString Id=FString(TEXT("ff:ordinary:"))+Src.Id;
   const FS47Obj O=Root>=0?W->ObjAt(W->AdoptNode(Use,Root,Id)):FS47Obj();
   if(O)
   {
    W->MarkUsable(O.I,Id);
    const TWeakPtr<uint8> Guard=St().Life;const TWeakObjectPtr<US47Main> Wm=M;const FString SrcId=Src.Id;const EKind K=S.Kind;const bool bLike=S.bLike;
    const auto Live=[Guard,Wm,SrcId]()->const FS47FieldSources::FSource*{return Guard.IsValid()&&Wm.IsValid()&&Wm->Freeform?Wm->Freeform->FieldSources.Find(SrcId):nullptr;};
    FS47Interactable I;I.Id=Id;I.Object=O;I.Range=UseRange;
    I.Label=[Live,K,bLike]{const FS47FieldSources::FSource* X=Live();return X&&X->Settled<0?(bLike?LikeLabel(K):Label(K)):FString();};
    I.Examine=[Live,K,bLike]{const FS47FieldSources::FSource* X=Live();return X?(bLike?LikeExamine(K):Examine(K)):FString();};
    I.Use=[Live,Wm,SrcId,bLike]{if(Live()&&Wm.IsValid()){if(bLike)Touch(Wm.Get(),SrcId);else Resolve(Wm.Get(),SrcId,false);}};
    M->Inter->Add(I);
   }
  }
  UE_LOG(LogTemp,Display,TEXT("S47: ordinary %s%s laid at %s (%s), %d parts"),KindName(S.Kind),S.bLike?TEXT(" (the look-alike)"):TEXT(""),*Src.Place,*Src.Id,S.Parts.Num());
 }

 void Hide(FShown& S,bool bAll)
 {
  for(FPart& P:S.Parts)if(UStaticMeshComponent* C=P.C.Get()){const bool bKeep=!bAll&&S.Kind!=EKind::Radiosonde&&S.Kind!=EKind::Flare;C->SetVisibility(bKeep);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
  if(UPointLightComponent* L=S.Lamp.Get())L->SetIntensity(0);
  if(UMaterialInstanceDynamic* G=S.Glow.Get())G->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
 }

 void Resolve(US47Main* M,const FString& SrcId,bool bPhoto)
 {
  FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
  if(!F)return;
  FS47FieldSources::FSource* Src=F->FieldSources.Edit(SrcId);
  if(!Src||Src->Settled>=0)return;
  const EKind K=FromSignature(Src->Signature);
  const double Now=F->Clock();
  F->FieldSources.Settle(SrcId,Now);
  // explained after its night was already closed as missed (a print registered the next day): it carries its owner's gate now
  if(!Src->Out.IsEmpty()&&Src->CqState!=S47FieldOutcome::StateLanded&&Src->CqState!=S47FieldOutcome::StateWithEarl)
  {
   Src->Out=S47FieldOutcome::OutName(S47FieldOutcome::EOut::Explained);Src->Cq=S47FieldOutcome::CqName(S47FieldOutcome::ECq::Access);Src->CqState=S47FieldOutcome::StateWaiting;Src->CqAt=Now;
  }
  FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
  const int32 Paid=F->EarnFieldFor(Pay,TEXT("explained"),SrcId,TEXT("explained"),&Why,Now);
  if(FS47FreeformSession::EvidenceStanding())F->NoteStanding(Marks);
  int32 Resolved=0;if(F->Places)Resolved=F->Places->ResolveAt(Src->Place,Now);
  const FString Title=TitleOf(*F,Src->Place);
  F->RecordEvidence((TEXT("ordinary-explained.")+SrcId).Left(80),FString::Printf(TEXT("%s\n%s, the night of %s. %s"),*Receipt(K),*Title,*FS47Places::SlipClock(Now),*NoteLine(K)));
  const bool bSlip=F->SlipNote(Receipt(K));
  if(M->UI)
  {
   if(!bSlip)M->UI->Toast(Receipt(K)+TEXT(". ")+FS47FreeformSession::FieldPayLine(Paid,Why),6.f);
   M->UI->Thought(NoteLine(K),5.f,true);
  }
  if(IsValid(M->Audio)){FS47Sound C;C.Gain=.45f;M->Audio->Sfx(TEXT("click"),C);FS47Sound P;P.Gain=.3f;P.When=.15f;M->Audio->Sfx(TEXT("paper1"),P);}
  S47Rumble::Pulse(M,.3f,.12f,S47Rumble::Tick);
  for(FShown& S:St().Shown)if(S.Src==SrcId&&!bPhoto)Hide(S,false); // picked up: the box and the flare go with the player; the trailer stays
  UE_LOG(LogTemp,Display,TEXT("S47: ordinary %s at %s explained (%s): $%d, %d bearing(s) resolved"),KindName(K),*Src->Place,bPhoto?TEXT("photographed"):TEXT("picked up"),Paid,Resolved);
  M->RequestAutosave();
 }
 void Touch(US47Main* M,const FString& SrcId)
 {
  FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
  if(!F)return;
  const FS47FieldSources::FSource* Src=F->FieldSources.Find(SrcId);
  if(!Src)return;
  const EKind K=FromSignature(Src->Signature);
  const FString Key=(TEXT("ordinary-like.")+SrcId).Left(80);
  if(M->UI)M->UI->Thought(LikeThought(K),5.f);
  S47Rumble::Pulse(M,.45f,.6f,S47Rumble::Low);
  if(IsValid(M->Audio)){FS47Sound T;T.Gain=.3f;T.Rate=.7f;M->Audio->Sfx(TEXT("metalTap"),T);}
  if(!F->HasFinding(Key)){F->RecordEvidence(Key,LikeRecord(K,TitleOf(*F,Src->Place)));M->RequestAutosave();}
  UE_LOG(LogTemp,Display,TEXT("S47: ordinary look-alike %s at %s touched"),KindName(K),*Src->Place);
 }

 // The owner's words: in the truck on the CB, at SARO by the phone; once, between CallFrom and CallLast.
 void StepCall(US47Main* M,FS47FreeformSession& F,const FS47FieldSources::FSource& Src,double Hour)
 {
  if(Hour<CallHour(F.Seed(),Src.Night)||Hour>=CallLast||!F.Places||M->ModalOpen())return;
  if(Src.Links.ContainsByPredicate([](const FS47FieldSources::FLink& L){return L.What==TEXT("signal")&&L.Ref==TEXT("ordinary-call");}))return;
  const EKind K=FromSignature(Src.Signature);
  const FString Title=TitleOf(F,Src.Place);
  bool bSaid=false;
  if(FS47FieldRadio::CbAtHand(M))bSaid=FS47FieldRadio::CbSay(M,{CbLine(K,Title)},TEXT("old"));
  else if(F.AtSaroNow())
  {
   if(M->UI)M->UI->Toast(PhoneLine(K,Title),9.f);
   if(IsValid(M->Audio)){FS47Sound P;P.Gain=.35f;M->Audio->Sfx(TEXT("phoneRing"),P);}
   bSaid=true;
  }
  if(!bSaid)return;
  const double Now=F.Clock();
  const float Roll=FS47NightRhythm::Roll(F.Seed(),Src.Night,0x4f524443u);
  const double Off=(Roll<.5f?-1.:1.)*(5.+FMath::Fmod(double(Roll)*97.,CallSpread/2.-5.));
  const bool bMapped=F.Places->CallCircle(Src.Place,Src.X,Src.Z,Now,F.Day(),CallSpread,Off,FS47NightRhythm::Roll(F.Seed(),Src.Night,0x4f524452u),LiveS);
  F.SourceLink(Src.Id,TEXT("signal"),TEXT("ordinary-call"),Now);
  F.RecordEvidence(FString::Printf(TEXT("ordinary_call_d%d"),F.Day()),FString::Printf(TEXT("%s, %s: \"%s\""),F.AtSaroNow()?TEXT("SARO phone"):TEXT("CB"),*FS47Places::SlipClock(Now),*CbLine(K,Title)));
  UE_LOG(LogTemp,Display,TEXT("S47: ordinary %s at %s called in%s"),KindName(K),*Src.Place,bMapped?TEXT(", its circle on the map"):TEXT(" (no circle: one today already)"));
  M->RequestAutosave();
 }
}

using namespace S47OrdinaryLocal;

bool S47Ordinary::On(){return CvOrdinary.GetValueOnAnyThread()!=0;}
S47Ordinary::EKind S47Ordinary::OrdinaryTonight(int32 Seed,int32 Night)
{
 if(Night<FromNight)return EKind::None;
 const uint32 V=S47OrdinaryLocal::Mix(Seed,Night,0x4f524431u);
 if(float(V%100000u)/100000.f>=Share)return EKind::None;
 return EKind(1+int32((V>>17)%3u));
}
bool S47Ordinary::LikeTonight(int32 Seed,int32 Night,int32 LastNight)
{
 if(LastNight<=0||Night<LastNight+2||Night>LastNight+9||OrdinaryTonight(Seed,Night)!=EKind::None)return false;
 return float(S47OrdinaryLocal::Mix(Seed,Night,0x4c494b45u)%100000u)/100000.f<LikeShare;
}
// ---- HORROR-MEMORY-20261202: the light meter can lie (S47Ordinary.h) ----
float S47Ordinary::MeterJitter(int32 Seed,double Clock)
{
 if(!FMath::IsFinite(Clock))return 1.f;
 const uint32 V=S47OrdinaryLocal::Mix(Seed,int32(FMath::FloorToDouble(FMath::Max(0.,Clock)*2.)),0x4a495454u);
 return .85f+.3f*float(V%10000u)/10000.f;
}
float S47Ordinary::MeterTwitch(int32 Seed,int32 Night,double Clock)
{
 if(!FMath::IsFinite(Clock)||Clock<0||OrdinaryTonight(Seed,Night)==EKind::None)return 0.f;
 const int64 W=int64(FMath::FloorToDouble(Clock/MeterWindowS));
 const uint32 V=S47OrdinaryLocal::Mix(Seed,Night,0x54574954u^uint32(W*2654435761ll));
 if(V%4u!=0u)return 0.f;
 const double Start=double(W)*MeterWindowS+(MeterWindowS-MeterTwitchS)*double((V>>8)%1000u)/1000.;
 const double In=Clock-Start;
 if(In<0||In>=MeterTwitchS)return 0.f;
 // a sharp rise, a slower fall
 const double Shape=In<MeterTwitchS*.2?In/(MeterTwitchS*.2):1.-(In-MeterTwitchS*.2)/(MeterTwitchS*.8);
 return float((.3+.2*double((V>>20)%100u)/100.)*FMath::Clamp(Shape,0.,1.));
}
float S47Ordinary::MeterNoise(int32 Seed,int32 Night,double Clock,double WireM,EKind Near,double NearM)
{
 if(!FMath::IsFinite(Clock))return 0.f;
 double Src=0;
 if(FMath::IsFinite(WireM)&&WireM<MeterWireM)Src+=.1*(1.-WireM/MeterWireM)*(.75+.25*FMath::Sin(Clock*6.2831853*.7)); // the line's hum, close under it
 if(FMath::IsFinite(NearM)&&NearM<MeterNearM)
 {
  const double Fall=FMath::Square(1.-NearM/MeterNearM);
  if(Near==EKind::Radiosonde)Src+=.35*Fall*FS47Balloon::Blink(Clock,true);
  else if(Near==EKind::Flare)Src+=(.15+.08*FMath::Sin(Clock*2.3)+.04*FMath::Sin(Clock*7.1))*Fall;
 }
 Src*=double(MeterJitter(Seed,Clock));
 return FMath::Clamp(float(Src)+MeterTwitch(Seed,Night,Clock),0.f,1.f);
}
float S47Ordinary::MeterNoiseAt(const US47Main* M,FVector2D At,int32 Seed)
{
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F||!On()||!FMath::IsFinite(At.X)||!FMath::IsFinite(At.Y))return 0.f;
 const double Now=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Now);
 const double Hour=FS47Happenings::NightHour(Now);
 FVector2D Wire;double WireM=1e9;
 if(!FS47Soundscape::NearestWire(At,MeterWireM,Wire,WireM))WireM=1e9;
 EKind Near=EKind::None;double NearM=1e9;
 for(const FS47FieldSources::FSource& Src:F->FieldSources.All())
 {
  const bool bLike=Src.Kind==LikeKind;
  if((Src.Kind!=SourceKind&&!bLike)||!Shows(Src.Night,Night,Hour))continue;
  const EKind K=FromSignature(Src.Signature);
  if(K==EKind::None||K==EKind::Trailer||(!bLike&&Src.Settled>=0))continue; // (picked up: gone with the player)
  const double D=FVector2D::Distance(FVector2D(Src.X,Src.Z),At);
  if(D<NearM){NearM=D;Near=K;}
 }
 return MeterNoise(Seed,Night,Now,WireM,Near,NearM);
}
double S47Ordinary::CallHour(int32 Seed,int32 Night){return CallFrom+(CallTo-CallFrom)*double(S47OrdinaryLocal::Mix(Seed,Night,0x43414c4cu)%1000u)/1000.;}
bool S47Ordinary::Shows(int32 SourceNight,int32 Night,double NightHour){return (Night==SourceNight&&NightHour>=ShowFrom)||(Night==SourceNight+1&&NightHour<ShowUntilNext);}
const TCHAR* S47Ordinary::KindName(EKind K)
{
 switch(K){case EKind::Radiosonde:return TEXT("radiosonde");case EKind::Flare:return TEXT("flare");case EKind::Trailer:return TEXT("trailer");default:return TEXT("");}
}
S47Ordinary::EKind S47Ordinary::KindOf(const FString& Name)
{
 for(const EKind K:{EKind::Radiosonde,EKind::Flare,EKind::Trailer})if(Name==KindName(K))return K;
 return EKind::None;
}
FString S47Ordinary::Signature(EKind K,bool bLike){return FString(bLike?TEXT("like:"):TEXT("ord:"))+KindName(K);}
S47Ordinary::EKind S47Ordinary::FromSignature(const FString& Sig)
{
 FString L,R;
 return Sig.Split(TEXT(":"),&L,&R)&&(L==TEXT("ord")||L==TEXT("like"))?KindOf(R):EKind::None;
}
FString S47Ordinary::CbLine(EKind K,const FString& Place)
{
 switch(K)
 {
 case EKind::Radiosonde:return FString::Printf(TEXT("Anybody from the dishes on here? Something came down slow out by %s. Little red light on it, blinking. Not mine, not going near it."),*Place);
 case EKind::Flare:return FString::Printf(TEXT("That glow out by %s is mine, before anybody calls it in. Popped a flare for a heifer in the wash. Leave it be or pick it up, either way."),*Place);
 case EKind::Trailer:return FString::Printf(TEXT("Lights you see out by %s, that's me and the stock trailer. Left her at the gate overnight. Nothing to look at."),*Place);
 default:return FString();
 }
}
FString S47Ordinary::PhoneLine(EKind K,const FString& Place){return TEXT("SARO PHONE / A rancher: \"")+CbLine(K,Place)+TEXT("\"");}
FString S47Ordinary::Receipt(EKind K)
{
 switch(K)
 {
 case EKind::Radiosonde:return TEXT("EXPLAINED / radiosonde, weather service");
 case EKind::Flare:return TEXT("EXPLAINED / road flare, a rancher's");
 case EKind::Trailer:return TEXT("EXPLAINED / stock trailer, a rancher's");
 default:return FString();
 }
}
FString S47Ordinary::NoteLine(EKind K)
{
 switch(K)
 {
 case EKind::Radiosonde:return TEXT("Only a balloon. This time.");
 case EKind::Flare:return TEXT("Only a flare. This time.");
 case EKind::Trailer:return TEXT("Only a trailer. This time.");
 default:return FString();
 }
}
FString S47Ordinary::Label(EKind K)
{
 switch(K){case EKind::Radiosonde:return TEXT("Instrument box / pick it up");case EKind::Flare:return TEXT("Spent flare / pick it up");case EKind::Trailer:return TEXT("Brand plate / read it");default:return FString();}
}
FString S47Ordinary::Examine(EKind K)
{
 switch(K)
 {
 case EKind::Radiosonde:return TEXT("A cardboard and foam box, a wire antenna, a battery on a lead. The label asks the finder to mail it to the weather service, postage paid.");
 case EKind::Flare:return TEXT("A road flare burned down to its cap. The paper still warm. Boot prints and hoof prints all round it.");
 case EKind::Trailer:return TEXT("A stock trailer at the gate, its tail gate chained. A brand plate on it and a phone number scratched under it.");
 default:return FString();
 }
}
FString S47Ordinary::LikeLabel(EKind K)
{
 switch(K){case EKind::Radiosonde:return TEXT("Instrument box / pick it up");case EKind::Flare:return TEXT("Spent flare / pick it up");case EKind::Trailer:return TEXT("Brand plate / read it");default:return FString();}
}
FString S47Ordinary::LikeExamine(EKind K)
{
 switch(K)
 {
 case EKind::Radiosonde:return TEXT("The same box as last time. No label. No antenna. The foam is warm.");
 case EKind::Flare:return TEXT("The same red tube as last time. No cap, no printing. The ground under it is cold.");
 case EKind::Trailer:return TEXT("The same trailer as last time. The plate is blank metal. The chain is wet.");
 default:return FString();
 }
}
FString S47Ordinary::LikeThought(EKind K)
{
 switch(K)
 {
 case EKind::Radiosonde:return TEXT("It won't come up off the ground. Like it's rooted.");
 case EKind::Flare:return TEXT("It won't come loose. Last time it did.");
 case EKind::Trailer:return TEXT("Nothing to read. Last time there was.");
 default:return FString();
 }
}
FString S47Ordinary::LikeRecord(EKind K,const FString& Place)
{
 return FString::Printf(TEXT("%s: looked like the %s from before. It was not. No marks of the maker, no way to move it. Left where it was."),*Place,K==EKind::Radiosonde?TEXT("weather balloon"):K==EKind::Flare?TEXT("rancher's flare"):TEXT("stock trailer"));
}
TArray<FString> S47Ordinary::Words()
{
 TArray<FString> W;
 for(const EKind K:{EKind::Radiosonde,EKind::Flare,EKind::Trailer})
 {
  W.Add(CbLine(K,TEXT("the line shack")));W.Add(PhoneLine(K,TEXT("the line shack")));W.Add(Receipt(K));W.Add(NoteLine(K));W.Add(Label(K));W.Add(Examine(K));
  W.Add(LikeLabel(K));W.Add(LikeExamine(K));W.Add(LikeThought(K));W.Add(LikeRecord(K,TEXT("the line shack")));
 }
 return W;
}

bool S47Ordinary::NightHeld(const FS47FreeformSession& F,int32 Night)
{
 // the big night's and a spine beat's (the happenings' own), a week case's, the drive-out's (its own trailer and its own call)
 if(F.Happenings&&(F.Happenings->BigOwns(Night)||F.Happenings->SpineLeadOf(Night)!=nullptr))return true;
 const double At=22.;
 const bool bCase=(F.WeekCase&&(F.WeekCase->NightHolds(Night,At)||F.WeekCase->CaseNight()==Night))||(F.WeekPost&&F.WeekPost->NightHolds(Night,At))
  ||(F.WeekChurch&&(F.WeekChurch->NightHolds(Night,At)||F.WeekChurch->PlannedNight()==Night))||(F.WeekField&&(F.WeekField->NightHolds(Night,At)||F.WeekField->PlannedNight()==Night));
 return bCase||(S47PhotoLoop::DriveOut()&&S47PhotoLoop::Tonight(F.Seed(),Night));
}
bool S47Ordinary::Claim(FS47FreeformSession& F,int32 Night,const FString& Kind,const FString& Place,double X,double Z,bool bHeld)
{
 if(!On()||!F.SourcesLive()||Kind.IsEmpty()||Place.IsEmpty()||bHeld||NightHeld(F,Night))return false;
 const EKind K=OrdinaryTonight(F.Seed(),Night);
 if(K==EKind::None)return false;
 bool bNew=false;
 // (no From or Until: an ordinary thing is no close work, its pay stays the small safe sum)
 const FString Id=F.FieldSources.Ensure(Night,SourceKind,Place,X,Z,-1,-1,&bNew);
 if(Id.IsEmpty())return false;
 F.FieldSources.SetSignature(Id,Signature(K,false));
 if(bNew)UE_LOG(LogTemp,Display,TEXT("S47: ordinary night %d: the lead (%s at %s) is a %s tonight, field source %s"),Night,*Kind,*Place,KindName(K),*Id);
 return true;
}
bool S47Ordinary::OnLead(US47Main* M,int32 Night,const FString& Kind,const FString& Place,bool bHeld)
{
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->EventPlaces)return false;
 const FS47EventPlace* E=F->EventPlaces->Find(Place);
 return E&&Claim(*F,Night,Kind,Place,E->X,E->Z,bHeld);
}

void S47Ordinary::Step(US47Main* M,double Dt)
{
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 FState& S=St();
 if(S.Main.Get()!=M||S.Session!=F){Reset(S);S.Main=M;S.Session=F;}
 if(!F||!On()||!F->SourcesLive()||!F->RulesLive()||!IsValid(M->Web.Get())||!M->Player){for(FShown& Each:S.Shown)Drop(Each);S.Shown.Reset();return;}
 const double Now=F->Clock();
 // the beacons blink, the flare smoulders (every frame, cheap)
 const double Hour=FS47Happenings::NightHour(Now);
 const bool bDark=Hour>=19.5||Hour<6.;
 for(FShown& Sh:S.Shown)
 {
  const FS47FieldSources::FSource* Src=F->FieldSources.Find(Sh.Src);
  if(!Src||(Src->Settled>=0&&!Sh.bLike))continue;
  Sh.T+=Dt;
  const double B=Sh.Kind==EKind::Radiosonde?FS47Balloon::Blink(Sh.T,bDark):Sh.Kind==EKind::Flare?(.35+.25*FMath::Sin(Sh.T*2.3)+.15*FMath::Sin(Sh.T*7.1))*(bDark?1.:.15):0.;
  if(UMaterialInstanceDynamic* G=Sh.Glow.Get())G->SetScalarParameterValue(TEXT("EmissivePower"),float(B*(Sh.Kind==EKind::Flare?6.:40.)));
  if(UPointLightComponent* L=Sh.Lamp.Get())L->SetIntensity(float(B*(Sh.Kind==EKind::Flare?60.:180.)));
 }
 S.AskIn-=Dt;if(S.AskIn>0)return;
 S.AskIn=.5;
 const int32 Night=FS47FreeformSession::NightOf(Now);
 // the call, on its night
 if(const FS47FieldSources::FSource* Tonight=F->FieldSources.FindFor(Night,SourceKind))StepCall(M,*F,*Tonight,Hour);
 // the doubt: from dusk on a real lead's night after an ordinary one accounted for, the same look at the lead's place, once (made
 // here and not with the lead, so that the lead keeps its own first id)
 if(Hour>=ShowFrom-1.&&F->Happenings&&!F->FieldSources.FindFor(Night,LikeKind))
 {
  const FS47Happenings::FLead& Lead=F->Happenings->Lead();
  const FS47EventPlace* E=Lead.IsSet()&&Lead.Night==Night&&F->EventPlaces?F->EventPlaces->Find(Lead.Place):nullptr;
  int32 Last=0;EKind LastKind=EKind::None;bool bDressed=false;
  if(E)for(const FS47FieldSources::FSource& Each:F->FieldSources.All())if(Each.Kind==SourceKind&&Each.Settled>=0&&Each.Night>Last){Last=Each.Night;LastKind=FromSignature(Each.Signature);}
  if(E)for(const FS47FieldSources::FSource& Each:F->FieldSources.All())bDressed|=Each.Kind==LikeKind&&Each.Night>Last;
  if(E&&!bDressed&&LastKind!=EKind::None&&!NightHeld(*F,Night)&&LikeTonight(F->Seed(),Night,Last)) // (review S2: never a held night)
  {
   const FString Id=F->FieldSources.Ensure(Night,LikeKind,Lead.Place,E->X,E->Z);
   if(!Id.IsEmpty()){F->FieldSources.SetSignature(Id,Signature(LastKind,true));UE_LOG(LogTemp,Display,TEXT("S47: ordinary night %d: the real lead at %s is dressed like the %s of night %d (%s)"),Night,*Lead.Place,KindName(LastKind),Last,*Id);M->RequestAutosave();}
  }
 }
 // photographed and registered for its source (at OPS, maybe the next day): explained as surely as picked up
 {
  TArray<FString> Shot;
  for(const FS47FieldSources::FSource& Src:F->FieldSources.All())
   if(Src.Kind==SourceKind&&Src.Settled<0&&Src.Night>=Night-3&&(F->FieldPaidFor(Src.Id,TEXT("photo"))||Src.Links.ContainsByPredicate([](const FS47FieldSources::FLink& L){return L.What==TEXT("photo");})))Shot.Add(Src.Id);
  for(const FString& Id:Shot)Resolve(M,Id,true);
 }
 // what is shown: on its night and the next morning, within reach of the player on the land they are on (in the truck: where it is)
 double Px=0,Pz=0;
 const FS47DriveController* Cab=M->World&&M->World->bDriving?M->World->CabDrive():nullptr;
 const FVector Pos=Cab?Cab->Pos:M->Player->Pos;
 const FString Area=M->Web->Area();
 const bool bWhere=ParentGroupFor(Area)!=nullptr&&S47OpenLand::RoadOf(Area,Pos.X,Pos.Z,Px,Pz);
 for(int32 I=S.Shown.Num()-1;I>=0;--I)if(!bWhere||NeedsRelay(S.Shown[I].Area,Area)){Drop(S.Shown[I]);S.Shown.RemoveAt(I);}
 TSet<FString> Want;
 for(const FS47FieldSources::FSource& Src:F->FieldSources.All())
 {
  const bool bLike=Src.Kind==LikeKind;
  if((Src.Kind!=SourceKind&&!bLike)||!Shows(Src.Night,Night,Hour)||!bWhere)continue;
  if(FVector2D::Distance(FVector2D(Src.X,Src.Z),FVector2D(Px,Pz))>DrawFarM)continue;
  Want.Add(Src.Id);
  if(!S.Shown.ContainsByPredicate([&Src](const FShown& X){return X.Src==Src.Id;}))
  {
   FShown Sh;Sh.Src=Src.Id;Sh.Kind=FromSignature(Src.Signature);Sh.bLike=bLike;
   if(Sh.Kind==EKind::None)continue;
   Lay(M,*F,Sh,Src);
   if(!bLike&&Src.Settled>=0)Hide(Sh,false);
   S.Shown.Add(MoveTemp(Sh));
  }
 }
 for(int32 I=S.Shown.Num()-1;I>=0;--I)if(!Want.Contains(S.Shown[I].Src)){Drop(S.Shown[I]);S.Shown.RemoveAt(I);}
}

const TCHAR* S47Ordinary::ParentGroupFor(const FString& Area)
{
 if(Area==TEXT("saro")||Area==TEXT("motel"))return TEXT("ext.group");
 if(Area==TEXT("road")||Area==TEXT("diner"))return TEXT("world.legs.road.area.group");
 return nullptr;
}
FVector S47Ordinary::StandFor(const FString& Area,int32 Seed,int32 Night,double RoadX,double RoadZ)
{
 const uint32 R=S47OrdinaryLocal::Mix(Seed,Night,0x4f524431u);
 const double Ox=double(R%7u)-3.,Oz=double((R>>3)%7u)-3.;
 FVector At=S47OpenLand::FromRoad(Area,RoadX+Ox,RoadZ+Oz);
 At.Y=S47FarmWorld::FloorRoad(RoadX+Ox,RoadZ+Oz);
 return At;
}
void S47Ordinary::PhotoSubjects(const US47Main* M,TArray<FPhotoSubject>& Out)
{
 Out.Reset();
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(!F||!On()||!F->SourcesLive()||!IsValid(M->Web.Get()))return;
 const FState& S=St();
 if(S.Main.Get()!=M||S.Session!=F)return;
 const FString Area=M->Web->Area();
 if(!ParentGroupFor(Area))return;
 for(const FShown& Sh:S.Shown)
 {
  if(Sh.Area!=Area||Sh.Kind==EKind::None)continue;
  const FS47FieldSources::FSource* Src=F->FieldSources.Find(Sh.Src);
  if(!Src||(!Sh.bLike&&Src->Settled>=0))continue;
  FPhotoSubject Sub;
  Sub.SourceId=Sh.Src;Sub.Kind=Sh.Kind;Sub.bLike=Sh.bLike;
  Sub.Label=Sh.bLike?LikeLabel(Sh.Kind):Label(Sh.Kind);
  Sub.At=Sh.Stand;
  Sub.Radius=Sh.Kind==EKind::Trailer?3.5:Sh.Kind==EKind::Radiosonde?2.:1.;
  for(const FPart& Pt:Sh.Parts)
  {
   if(!Pt.bPhoto)continue;
   const UStaticMeshComponent* C=Pt.C.Get();
   if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame)continue;
   Sub.Box+=C->Bounds.GetBox();
   Sub.Parts.Add(C);
  }
  if(const UPointLightComponent* L=Sh.Lamp.Get())
  {
   if(L->IsRegistered()&&L->IsVisible()&&L->Intensity>0.f){Sub.bLamps=true;Sub.Lights.Add(L->GetComponentLocation());}
  }
  if((Sub.Box.IsValid&&Sub.Parts.Num()>0)||!Sub.Lights.IsEmpty())Out.Add(MoveTemp(Sub));
 }
}

// ---------------------------------------------------------------- self-test
bool S47Ordinary::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("ORDINARY: ")+Name);};
 {
  // the draw: none before night 3, about a quarter after, all three kinds, the same for the same seed and night; the doubt after
  int32 Some=0,Early=0,Kinds[4]={0,0,0,0};bool bSame=true;
  for(int32 Seed=1;Seed<=40;++Seed)for(int32 N=1;N<=30;++N)
  {
   const EKind K=OrdinaryTonight(Seed*7919,N);
   bSame&=K==OrdinaryTonight(Seed*7919,N);
   if(N<FromNight)Early+=K!=EKind::None?1:0;else{Some+=K!=EKind::None?1:0;++Kinds[int32(K)];}
  }
  const double Share01=double(Some)/(40.*(30-FromNight+1));
  Check(Early==0&&bSame&&Share01>.17&&Share01<.33&&Kinds[1]>0&&Kinds[2]>0&&Kinds[3]>0,TEXT("about one lead night in four from night 3, the same in any Continue, all three ordinary things"));
  bool bLike=!LikeTonight(5,10,0)&&!LikeTonight(5,10,9)&&!LikeTonight(5,30,10);
  int32 Likes=0;for(int32 N=12;N<=19;++N)Likes+=LikeTonight(5,N,10)&&OrdinaryTonight(5,N)==EKind::None?1:0;
  bool bNeverBoth=true;for(int32 N=12;N<=19;++N)bNeverBoth&=!(LikeTonight(5,N,10)&&OrdinaryTonight(5,N)!=EKind::None);
  Check(bLike&&Likes>0&&bNeverBoth,TEXT("the look-alike only two to nine nights after one accounted for, never on an ordinary night"));
 }
 {
  bool bNames=true;
  for(const EKind K:{EKind::Radiosonde,EKind::Flare,EKind::Trailer})bNames&=KindOf(KindName(K))==K&&FromSignature(Signature(K,false))==K&&FromSignature(Signature(K,true))==K&&!Receipt(K).IsEmpty()&&Receipt(K).StartsWith(TEXT("EXPLAINED / "));
  bNames&=FromSignature(TEXT("hive:act:1"))==EKind::None&&FromSignature(FString())==EKind::None&&Receipt(EKind::Radiosonde)==TEXT("EXPLAINED / radiosonde, weather service")&&NoteLine(EKind::Radiosonde)==TEXT("Only a balloon. This time.");
  Check(bNames,TEXT("the kinds and their signatures read back; the receipt and the notebook's line as asked"));
  const double H=CallHour(3,5);
  Check(H>=CallFrom&&H<=CallTo&&Shows(5,5,21.)&&!Shows(5,5,19.)&&Shows(5,6,10.)&&!Shows(5,6,15.)&&!Shows(5,7,21.),TEXT("the call between 21:30 and 23:30; shown on its night and the next morning only"));
 }
 { // HORROR-MEMORY-20261202 (critique 8): the meter's lies from ordinary things
  // a seed and an ordinary night, and one that is not
  int32 Sd=5,OrdN=FromNight;while(OrdN<200&&OrdinaryTonight(Sd,OrdN)==EKind::None)++OrdN;
  int32 PlainN=FromNight;while(PlainN<200&&OrdinaryTonight(Sd,PlainN)!=EKind::None)++PlainN;
  int32 Windows=0,Twitched=0;bool bPlainQuiet=true,bBounded=true;
  for(int32 W=0;W<400;++W)
  {
   float Most=0.f;
   for(int32 K=0;K<50;++K){const double C=OrdN*86400.+W*MeterWindowS+K*.1;const float T=MeterTwitch(Sd,OrdN,C);Most=FMath::Max(Most,T);bBounded&=T>=0.f&&T<=.5f;bPlainQuiet&=MeterTwitch(Sd,PlainN,PlainN*86400.+W*MeterWindowS+K*.1)==0.f;}
   ++Windows;Twitched+=Most>.05f?1:0;
  }
  bool bJitter=true;for(int32 K=0;K<200;++K){const float J=MeterJitter(Sd,K*.37);bJitter&=J>=.85f&&J<=1.15f;}
  const double Clock=PlainN*86400.+3600.;
  const float Far=MeterNoise(Sd,PlainN,Clock,1e9,EKind::None,1e9),Wire=MeterNoise(Sd,PlainN,Clock,5.,EKind::None,1e9),WireFar=MeterNoise(Sd,PlainN,Clock,39.,EKind::None,1e9);
  float FlareNear=0,FlareFar=0,SondeMost=0;
  for(int32 K=0;K<60;++K){const double C=Clock+K*.05;FlareNear=FMath::Max(FlareNear,MeterNoise(Sd,PlainN,C,1e9,EKind::Flare,3.));FlareFar=FMath::Max(FlareFar,MeterNoise(Sd,PlainN,C,1e9,EKind::Flare,70.));SondeMost=FMath::Max(SondeMost,MeterNoise(Sd,PlainN,C,1e9,EKind::Radiosonde,4.));}
  const bool bNear=Far==0.f&&Wire>WireFar&&Wire>0.f&&FlareNear>.05f&&FlareFar==0.f&&SondeMost>.1f&&MeterNoise(Sd,PlainN,Clock,1e9,EKind::Trailer,2.)==0.f&&MeterNoiseAt(nullptr,FVector2D(0,0),Sd)==0.f;
  Check(OrdN<200&&PlainN<200&&bBounded&&bPlainQuiet&&bJitter&&bNear&&Twitched>=Windows/8&&Twitched<=Windows*2/5,
   *FString::Printf(TEXT("HORROR meter lies: on an ordinary night a false twitch in %d of %d windows (about one in four), none on another night; the wires, a flare and the beacon move the needle near them, a trailer and nothing far off do not; jitter within 15 %%"),Twitched,Windows));
 }
 {
  const TArray<FString> W=Words();
  bool bAll=true;for(const FString& Each:W)bAll&=!Each.IsEmpty();
  const FString Lint=S47Dossier::LintWords(W);
  Check(bAll&&Lint.IsEmpty(),TEXT("the words: plain, no word the happenings keep out"));
  if(!Lint.IsEmpty())Lines.Add(TEXT("FAIL ORDINARY lint: ")+Lint.Left(300));
 }
 {
  // the switch, on a real session (no world): on an ordinary night by its seed, 0 claims no lead and makes no source; 1 claims it
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.field.Ordinary"));
  const int32 Was=Cv?Cv->GetInt():1;
  const auto Run=[](bool& bOutClaimed,bool& bOutSource,bool& bOutHeldRefused)
  {
   FS47FreeformSession T(nullptr);T.Begin(nullptr);T.TestLiveRules();
   int32 N=FromNight;while(N<200&&(OrdinaryTonight(T.Seed(),N)==EKind::None||NightHeld(T,N)))++N;
   bOutHeldRefused=!Claim(T,N,TEXT("landing"),TEXT("wash_north"),10,20,true);
   bOutClaimed=Claim(T,N,TEXT("landing"),TEXT("wash_north"),10,20,false);
   bOutSource=T.FieldSources.FindFor(N,SourceKind)!=nullptr;
   T.Stop();
  };
  bool bOffClaim=true,bOffSource=true,bOnClaim=false,bOnSource=false,bHeld1=false,bHeld2=false;
  if(Cv)Cv->Set(0,ECVF_SetByCode);
  Run(bOffClaim,bOffSource,bHeld1);
  if(Cv)Cv->Set(1,ECVF_SetByCode);
  Run(bOnClaim,bOnSource,bHeld2);
  if(Cv)Cv->Set(Was,ECVF_SetByCode);
  const bool bOff=Cv&&!bOffClaim&&!bOffSource&&bOnClaim&&bOnSource&&bHeld1&&bHeld2;
  // the source's own save: an ordinary source is a source like any (kind and signature are already saved)
  FS47FieldSources A;const FString Id=A.Ensure(6,SourceKind,TEXT("wash_north"),10,20);A.SetSignature(Id,Signature(EKind::Flare,false));
  FS47FieldSources B;B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(bOff&&B.Find(Id)&&FromSignature(B.Find(Id)->Signature)==EKind::Flare&&B.FindFor(6,SourceKind),TEXT("s47.field.Ordinary 0 on a session claims no lead and makes no source, 1 claims it, a held night never; an ordinary source survives a Continue with its look"));
 }
 {
  // area group selection, area-boundary re-lay, StandFor photo-subject coordinate round-trip, and photo link registration
  const bool bGroups=FString(ParentGroupFor(TEXT("saro")))==TEXT("ext.group")&&FString(ParentGroupFor(TEXT("motel")))==TEXT("ext.group")
   &&FString(ParentGroupFor(TEXT("road")))==TEXT("world.legs.road.area.group")&&FString(ParentGroupFor(TEXT("diner")))==TEXT("world.legs.road.area.group")
   &&ParentGroupFor(TEXT("station01"))==nullptr&&ParentGroupFor(TEXT("roswell"))==nullptr;
  const FVector AtSaro=StandFor(TEXT("saro"),47,5,60.,240.);
  const FVector AtRoad=StandFor(TEXT("road"),47,5,60.,240.);
  double RxS=0,RzS=0,RxR=0,RzR=0;
  const bool bRoadOk=S47OpenLand::RoadOf(TEXT("saro"),AtSaro.X,AtSaro.Z,RxS,RzS)&&S47OpenLand::RoadOf(TEXT("road"),AtRoad.X,AtRoad.Z,RxR,RzR)
   &&FMath::IsNearlyEqual(RxS,RxR,1e-6)&&FMath::IsNearlyEqual(RzS,RzR,1e-6)
   &&FMath::IsNearlyEqual(AtRoad.X-AtSaro.X,8000.+S47Geo::SARO_IN_ROAD.X,1e-6)&&FMath::IsNearlyEqual(AtRoad.Z-AtSaro.Z,S47Geo::SARO_IN_ROAD.Z,1e-6);
  const bool bRelay=!NeedsRelay(TEXT("saro"),TEXT("saro"))&&NeedsRelay(TEXT("saro"),TEXT("road"))&&NeedsRelay(TEXT("road"),TEXT("saro"));
  TArray<FPhotoSubject> EmptySubs;PhotoSubjects(nullptr,EmptySubs);
  FS47FreeformSession Sess(nullptr);Sess.Begin(nullptr);Sess.TestLiveRules();
  const FString OrdId=Sess.FieldSources.Ensure(5,SourceKind,TEXT("farm"),60.,240.);
  Sess.FieldSources.SetSignature(OrdId,Signature(EKind::Radiosonde,false));
  Sess.SourceLink(OrdId,TEXT("photo"),TEXT("shot-1"),5*86400.+22*3600.);
  const FS47FieldSources::FSource* Linked=Sess.FieldSources.Find(OrdId);
  const bool bPhotoLinked=Linked&&Linked->Kind==SourceKind&&Linked->Settled<0&&Linked->Links.ContainsByPredicate([](const FS47FieldSources::FLink& L){return L.What==TEXT("photo");});
  Sess.Stop();
  Check(bGroups&&bRoadOk&&bRelay&&EmptySubs.IsEmpty()&&bPhotoLinked,
   TEXT("SARO/motel vs road group selection, area-change re-lay, StandFor world coordinates round-trip, and photo link registration"));
 }
 return bOk;
}
