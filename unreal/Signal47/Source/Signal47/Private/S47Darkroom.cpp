#include "S47Darkroom.h"
#include "S47PhotoOwn.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47DarkroomWall.h"
#include "S47FieldRadio.h"
#include "S47Image.h"
#include "S47IndoorDread.h"
#include "S47GearFlicker.h"
#include "S47NightTiers.h"
#include "S47PhotoLoop.h"
#include "S47Yard.h"
#include "HAL/IConsoleManager.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLayer.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

// D45-20261110 (D45-17): the switch, the rule and the fogged print. See S47Darkroom.h.
namespace S47DarkroomLocal
{
 // The lab's west wall, inside (its face is x = 12.8, ServiceYard.ts), just north of the door frame: clear of the door's sweep
 // (0.93 m round the hinge at z = -0.73), the film shelves and the utility fittings (z -3.05 and beyond). Metres, gameplay coordinates.
 const FVector DkFacing(1, 0, 0);
 const TCHAR* const DkParent = TEXT("yard.occluders[2]"); // the lab group, as S47PhotoLabDetail uses
 const TCHAR* const DkDoor = TEXT("labDoor");

 bool DkMountPose(const FTransform& Pose)
 {
  const FVector Cm=Pose.GetLocation();
  return !Pose.ContainsNaN()&&Cm.Y>=-215.&&Cm.Y<=-205.
      &&Pose.Equals(FTransform(FQuat::Identity,FVector(1280.,Cm.Y,135.)),.00001);
 }

 // Once the Web is loaded PhotoLabDetail has already adopted the surveyed mesh.
 // A misplaced role anywhere in the level must not recreate a second, default switch.
 bool DkResolve(AS47Web& Web,FVector& At)
 {
  At=FVector(12.80,1.35,-2.05);
  ULevel* Level=Web.SaroLayer?Web.SaroLayer->Get():nullptr;
  if(!Level)return true; // legacy world without a SARO sublevel
  if(Level->GetWorld()!=Web.GetWorld())return false;
  static const FName HostTag(TEXT("S47SaroPart.photolab.SM_PhotoLab_UtilityDetail"));
  static const FName Role(TEXT("S47Mount.Safelight"));
  static const FName MountName(TEXT("SafelightMount"));
  AActor* Host=nullptr;
  USceneComponent* Mark=nullptr;
  int32 Hosts=0;
  for(AActor* A:Level->Actors)
  {
   if(!IsValid(A))continue;
   if(A->ActorHasTag(Role))return false;
   const bool bHost=A->ActorHasTag(HostTag);
   if(bHost){++Hosts;Host=A;}
   for(UActorComponent* C:A->GetComponents())
   {
    if(!IsValid(C))continue;
    const bool bNamed=C->GetFName()==MountName;
    const bool bTagged=C->ComponentHasTag(Role);
    if(!bNamed&&!bTagged)continue;
    if(!bNamed||!bTagged)return false;
    if(!bHost||Mark||C->ComponentTags.Num()!=1||C->GetClass()!=USceneComponent::StaticClass())return false;
    Mark=CastChecked<USceneComponent>(C);
   }
  }
  if(!Mark)return true;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff"))||FParse::Param(FCommandLine::Get(),TEXT("S47PhotoLabDetailOff")))
  {
   UE_LOG(LogTemp,Error,TEXT("S47: S47Mount.Safelight is incompatible with -S47PropsOff or -S47PhotoLabDetailOff"));
   return false;
  }
  if(Hosts!=1||!IsValid(Host)||Host->GetLevel()!=Level||Host->IsActorBeingDestroyed()||Host->IsEditorOnly()
     ||Host->GetClass()!=AStaticMeshActor::StaticClass()||Host->Tags.Num()!=1)return false;
  auto* Root=Cast<UStaticMeshComponent>(Host->GetRootComponent());
  const FS47WebNode* Node=Root?Web.Node(Web.NodeOf(Root)):nullptr;
  if(!Node||Node->Comp.Get()!=Root||Node->Name!=TEXT("photoLabDetail:SM_PhotoLab_UtilityDetail")
     ||Node->Parent!=Web.Handle(DkParent)||!Root->IsRegistered()||Root->GetOwner()!=Host||Root->GetAttachParent()
     ||!Root->GetComponentTransform().Equals(FTransform::Identity,.00001)
     ||Mark->GetOwner()!=Host||Mark->GetAttachParent()!=Root||!Mark->GetAttachSocketName().IsNone()
     ||!Mark->IsRegistered()||Mark->IsEditorOnly()||!Mark->GetVisibleFlag()||Mark->bHiddenInGame
     ||Mark->IsUsingAbsoluteLocation()||Mark->IsUsingAbsoluteRotation()||Mark->IsUsingAbsoluteScale()
     ||!DkMountPose(Mark->GetRelativeTransform())||!DkMountPose(Mark->GetComponentTransform()))return false;
  At=S47Three::ToThree(Mark->GetComponentLocation());
  UE_LOG(LogTemp,Display,TEXT("S47: safelight mount bound y=%.6f cm"),Mark->GetComponentLocation().Y);
  return true;
 }
}
using namespace S47DarkroomLocal;
namespace S47DarkroomLifeLocal
{
 TAutoConsoleVariable<int32> CvDarkroomLife(TEXT("s47.darkroom.Life"),1,TEXT("DARKROOM-LIFE-20261124: 1 the darkroom takes the night's time (4 minutes in the developer, 3 in the fixer, 1 to hang it), a print light got at costs its chemicals again ($2), now and then something on a print that was not in the viewfinder, and on some nights a beat while shut in (the safelight dips, the walkie opens on nobody, after midnight the door's handle is tried); 0 as before (at once, a ruined print free, nothing more)."));
 uint32 LfHash(uint32 X){X^=X>>16;X*=0x7feb352dU;X^=X>>15;X*=0x846ca68bU;X^=X>>16;return X;}
 // The lab inside (S47RoomDecor's measure), and the room print's corners up by the ceiling.
 const FVector LfCorners[4]={FVector(13.2,2.45,-5.4),FVector(18.6,2.45,-5.4),FVector(13.2,2.45,.4),FVector(18.6,2.45,.4)};
 // Outside the lab door (its west wall, z -1.7 .. -0.7): the handle, and where the steps go off to.
 const FVector LfHandle(12.62,1.0,-1.15),LfSteps(11.4,.2,-.6);
}
using namespace S47DarkroomLifeLocal;
const TCHAR* const FS47Darkroom::SwitchId = TEXT("darkroom:safelight");

FS47Darkroom::~FS47Darkroom(){Stop();Life.Reset();TheWall.Reset();}

// ---------- the pure rules ----------

FString FS47Darkroom::BlockFor(bool bPower, bool bDoorOpen, bool bSafeOn)
{
 if(!bPower)return TEXT("PHOTO LAB: No power. Restore it before you develop. Your film is safe.");
 if(bDoorOpen&&!bSafeOn)return TEXT("PHOTO LAB: Close the door and switch on the safelight first. The switch is by the door.");
 if(bDoorOpen)return TEXT("PHOTO LAB: Close the door first. Light from outside ruins the print.");
 if(!bSafeOn)return TEXT("PHOTO LAB: Switch on the safelight first. The switch is by the door. White light ruins the print.");
 return FString();
}
// Only a change seen live ruins a print: the door opening on the red room, or the switch going back to white. Power is not an
// input here: a cut only darkens the room. (Under white light already, as an old save's print in the tank, the door adds nothing.)
bool FS47Darkroom::FogsOn(bool bWasDoor, bool bDoorNow, bool bWasSafe, bool bSafeNow, bool bAtRisk)
{
 return bAtRisk&&((bDoorNow&&!bWasDoor&&bSafeNow)||(bWasSafe&&!bSafeNow));
}

// ---------- the session ----------

void FS47Darkroom::Begin(const S47J::FObj& Saved)
{
 bActive=true;bSafe=S47J::Bool(Saved,TEXT("safelight"),false);
 // DARKROOM-LIFE-20261124 and PHOTO-WALL-20261124 (optional keys: an older save has neither)
 const S47J::FObj L=S47J::Obj(Saved,TEXT("life"));
 BeatNight=S47J::Int(L,TEXT("beat"));FigureNight=S47J::Int(L,TEXT("figure"));RoomNight=S47J::Int(L,TEXT("room"));DipLeft=0;bDipping=false;
 if(!TheWall)TheWall=MakeShared<FS47DarkroomWall>(M);
 TheWall->Begin(S47J::Obj(Saved,TEXT("wall")));
 // The lights follow the saved switch once the world is in; white is the lab's own default, so only a change is written.
 bPendingApply=bSafe||bApplied;
 bPrimed=false;PrimeWait=0;Retry=0;Fogged.Reset();Shown=-1;
}
S47J::FObj FS47Darkroom::Save() const
{
 auto O=S47J::New();
 if(bSafe){S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("safelight"),true);} // white (the default) writes nothing: old saves' shape
 if(BeatNight>0||FigureNight>0||RoomNight>0)
 {
  const S47J::FObj L=S47J::New();
  if(BeatNight>0)S47J::Set(L,TEXT("beat"),BeatNight);
  if(FigureNight>0)S47J::Set(L,TEXT("figure"),FigureNight);
  if(RoomNight>0)S47J::Set(L,TEXT("room"),RoomNight);
  S47J::Set(O,TEXT("life"),L);
 }
 if(TheWall)if(const S47J::FObj W=TheWall->Save();W.IsValid())S47J::Set(O,TEXT("wall"),W);
 return O;
}
FString FS47Darkroom::Block() const
{
 if(!M||!M->Freeform||!M->Web)return TEXT("PHOTO LAB: Not available.");
 return BlockFor(M->Freeform->HasPowerForReactiveLight(),M->Web->IsDoorOpen(DkDoor),bSafe);
}
bool FS47Darkroom::PrintAtRisk() const
{
 if(!M||!M->Night||!M->Night->Album)return false;
 return M->Night->Album->Shots().ContainsByPredicate([](const FS47AlbumShot& Sh){return Sh.LabStage==1&&!Sh.bUnavailable&&!Sh.Url.IsEmpty();});
}
void FS47Darkroom::SetSafelight(bool bOn, bool bSilent)
{
 if(bOn==bSafe)return;
 const bool bWasSafe=bSafe;bSafe=bOn;Apply();
 // White light only ruins the print when the tubes can actually light.
 const bool bPowered=M&&M->Freeform&&M->Freeform->HasPowerForReactiveLight();
 if(bPowered&&FogsOn(false,false,bWasSafe,bSafe,PrintAtRisk()))Fog();
 else if(!bSilent&&M&&M->UI)
  M->UI->Toast(FString(bOn?TEXT("Safelight on. The white light is off, and the lamp outside the door says DARKROOM IN USE."):TEXT("White light on. The safelight is off."))
   +(bPowered?TEXT(""):TEXT(" No power right now. The switch stays where you left it.")),3.5f);
 if(!bSilent&&M&&M->Audio){FS47Sound S;S.At=InteractionPoint();S.Gain=.45f;M->Audio->Sfx(M->Audio->Or(TEXT("small_switch"),TEXT("switch")),S);}
 if(M)M->RequestAutosave();
}
void FS47Darkroom::Apply()
{
 bPendingApply=false;
 // The named controls exist once the lab's lighting is built (S47LabLighting); until then, try again next frame.
 const FS47Light Normal=M&&M->Web&&M->Web->IsLoaded()?M->Web->Light(TEXT("lab.normal")):FS47Light(),Safe=M&&M->Web&&M->Web->IsLoaded()?M->Web->Light(TEXT("lab.safelight")):FS47Light();
 if(!Normal||!Safe){bPendingApply=M!=nullptr;return;}
 // Edge only, never every frame: the review views and Story write the same named controls.
 Normal.SetIntensity(bSafe?0.f:1.f);Safe.SetIntensity(bSafe?1.f:0.f);
 bApplied=bSafe;
 Refresh(true);
}
void FS47Darkroom::Fog()
{
 if(!M||!M->Night||!M->Night->Album)return;
 TArray<FString> Ids;
 for(const FS47AlbumShot& Sh:M->Night->Album->Shots())if(Sh.LabStage==1)Ids.Add(Sh.Id);
 bool bAny=false;
 for(const FString& Id:Ids)if(M->Night->Album->FogLabPhoto(Id)){Fogged.Add(Id);bAny=true;}
 if(!bAny)return;
 if(M->Audio)M->Audio->Beep(330.f,.4f,.04f,.2f,TEXT("sine")); // the cue Story's fogged print uses
 if(M->UI)M->UI->Toast(LifeOn()?FString::Printf(TEXT("Light got into the darkroom and ruined the print in the developer. The negative is fine. A new print takes the chemicals again ($%d) and the time."),ReprintChemicals)
  :FString(TEXT("Light got into the darkroom and ruined the print in the developer. The negative is fine. Make a new print at the bench; it costs nothing.")),5.f);
 M->RequestAutosave();
}
void FS47Darkroom::Step(double Dt)
{
 if(!bActive||!M||!M->Web||!M->Web->IsLoaded())return;
 if(SwitchWeb.Get()!=M->Web.Get())
 {
  // FS47Obj caches raw Web indices. Never reuse them for a new world.
  SwitchWeb=M->Web.Get();Parts.Reset();Plate=FS47Obj();Lever=FS47Obj();Pilot.Reset();
  bBuilt=false;Shown=-1;Retry=0;
  // Reapply the saved changeover to the new Web, not the old light handles.
  // Apply retries until lab.normal and lab.safelight are both present.
  bPendingApply=bPendingApply||bSafe||bApplied;
  bMountRejected=!DkResolve(*M->Web,SwitchAt);
  if(bMountRejected)
  {
   UE_LOG(LogTemp,Error,TEXT("S47: rejected invalid, unbound or duplicate S47Mount.Safelight. Switch not built."));
  }
 }
 if(!bBuilt&&!bMountRejected){Retry-=FMath::Max(0.,Dt);if(Retry<=0){Build();Retry=1.;}}
 if(bPendingApply)Apply();
 Refresh(false);
 const bool bDoor=M->Web->IsDoorOpen(DkDoor);
 // After Begin or Continue the doors are put back a few frames late: watch only after a quiet second, so a loaded state never fogs.
 if(M->Flow&&(M->Flow->bStarting||M->Flow->bRestoringNow)){bPrimed=false;PrimeWait=0;}
 if(!bPrimed){PrimeWait+=FMath::Max(0.,Dt);bLastDoor=bDoor;bPrimed=PrimeWait>=1.;return;}
 if(FogsOn(bLastDoor,bDoor,bSafe,bSafe,PrintAtRisk()))Fog();
 bLastDoor=bDoor;
 StepLife(Dt);
 if(TheWall)TheWall->Step(Dt); // PHOTO-WALL-20261124
}
void FS47Darkroom::Stop()
{
 bActive=false;Fogged.Reset();DipLeft=0;bDipping=false;
 if(TheWall)TheWall->Stop();
 if(IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M)||M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)||!IsValid(M->Web.Get()))return;
 // Story and a new case start with the lab's own white light.
 if(bApplied&&M->Web->IsLoaded()){M->Web->Light(TEXT("lab.normal")).SetIntensity(1.f);M->Web->Light(TEXT("lab.safelight")).SetIntensity(0.f);}
 bApplied=false;
 Refresh(true);
}

// ---------- the switch ----------

FVector FS47Darkroom::InteractionPoint() const {return bMountRejected?FVector::ZeroVector:SwitchAt+DkFacing*.028;}
bool FS47Darkroom::Available() const
{
 return bActive&&bBuilt&&M&&SwitchWeb.Get()==M->Web.Get()&&M->IsFreeform()&&M->Mode==US47Main::EMode::Play&&M->Web&&M->World&&M->World->Area==TEXT("saro")&&!M->World->bDriving&&M->Web->Obj(DkParent).Shown();
}
FString FS47Darkroom::Label() const
{
 if(!Available())return FString();
 return FString(bSafe?TEXT("Safelight switch / turn OFF, white light on"):TEXT("Safelight switch / turn ON, white light off"))+(bSafe&&PrintAtRisk()?TEXT(" / a print is in the developer"):TEXT(""));
}
bool FS47Darkroom::Use()
{
 if(!Available()||!M->Player||!M->Inter)return false;
 if(M->bPausedByMenu||M->ModalOpen()||(M->Story&&M->Story->IsCinematic()))return false;
 const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
 // Distance plus the actual eye ray, as the room switches: no remote use, none through the wall from the yard.
 if(FVector::DotProduct(Eye-SwitchAt,DkFacing)<=0||FVector::Dist(Eye,InteractionPoint())>2.2||M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())!=SwitchId)return false;
 SetSafelight(!bSafe,false);return true;
}
bool FS47Darkroom::Build()
{
 if(bBuilt)return true;
 if(!M||!M->Web||!M->Web->IsLoaded()||!M->Inter)return false;
 const FS47Obj Parent=M->Web->Obj(DkParent);
 if(!Parent||!M->Web->Node(Parent.I))return false;
 auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 if(!Mesh||!Base)return false;
 // The plate and lever as the room switches' (S47RoomLights.cpp), on the lab's side wall.
 UMaterialInstanceDynamic* Made=nullptr;
 auto Box=[&](const TCHAR* Name,const FVector& At,const FVector& Size,uint32 Color)
 {
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);Made=Mat;Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Color));Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("Roughness"),.7f);
  auto* C=NewObject<UStaticMeshComponent>(M->Web,MakeUniqueObjectName(M->Web,UStaticMeshComponent::StaticClass(),FName(Name)));C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->Node(Parent.I)->Comp.Get());C->SetStaticMesh(Mesh);C->SetMaterial(0,Mat);
  C->SetWorldLocation(S47Three::ToUE(At));C->SetWorldScale3D(S47Three::DirToUE(Size));C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);C->RegisterComponent();
  FS47Obj O=M->Web->ObjAt(M->Web->AdoptNode(C,Parent.I,Name));Parts.Add(O);M->Web->MarkUsable(O.I,SwitchId);return O;
 };
 Plate=Box(TEXT("DarkroomSwitchPlate"),SwitchAt,FVector(.022,.15,.09),0xc3baa5);
 Lever=Box(TEXT("DarkroomSwitchLever"),InteractionPoint(),FVector(.026,.055,.025),0xe0d8c5);
 Pilot=Made;if(Made){Made->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(0xff2616));Made->SetScalarParameterValue(TEXT("EmissivePower"),0);} // the red pilot in the lever
 auto* Text=NewObject<UTextRenderComponent>(M->Web,MakeUniqueObjectName(M->Web,UTextRenderComponent::StaticClass(),FName(TEXT("DarkroomSwitchText"))));
 Text->SetupAttachment(M->Web->Node(Parent.I)->Comp.Get());Text->SetMobility(EComponentMobility::Movable);Text->SetText(FText::FromString(TEXT("DARKROOM\nSAFELIGHT")));Text->SetTextRenderColor(FColor(212,203,179));Text->SetWorldSize(1.6f);Text->SetHorizontalAlignment(EHTA_Center);Text->SetVerticalAlignment(EVRTA_TextCenter);Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);Text->RegisterComponent();
 Text->SetWorldLocation(S47Three::ToUE(SwitchAt+FVector(0,.14,0)+DkFacing*.016));Text->SetWorldRotation(FRotator(0,0,0)); // faces +x, into the lab
 Parts.Add(M->Web->ObjAt(M->Web->AdoptNode(Text,Parent.I,TEXT("DarkroomSwitchLabel"))));
 const TWeakPtr<uint8> Guard=Life;
 FS47Interactable Item;Item.Id=SwitchId;Item.Object=Plate;Item.Range=2.2;
 Item.Label=[this,Guard]{return Guard.IsValid()?Label():FString();};
 Item.Use=[this,Guard]{if(Guard.IsValid())Use();};
 Item.Examine=[this,Guard]
 {
  if(!Guard.IsValid()||!Available())return FString();
  return FString::Printf(TEXT("The darkroom switch, %s. Down: the white room light. Up: the red safelights, and the DARKROOM IN USE lamp outside the door. Photo paper is only safe under the red light."),bSafe?TEXT("up"):TEXT("down"));
 };
 M->Inter->Add(Item);
 bBuilt=true;Shown=-1;Refresh(true);return true;
}
// Visibility, the lever's throw and its pilot: only when something changed.
void FS47Darkroom::Refresh(bool bForce)
{
 if(!bBuilt||!M||!M->Web||SwitchWeb.Get()!=M->Web.Get())return;
 const bool bShow=Available();
 const int32 Now=(bShow?1:0)|(bSafe?2:0);
 if(!bForce&&Now==Shown)return;
 Shown=Now;
 for(FS47Obj& P:Parts)if(P)
 {
  P.SetVisible(bShow);
  if(const auto* N=M->Web->Node(P.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))C->SetCollisionEnabled(bShow&&C->IsA<UStaticMeshComponent>()?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 }
 if(auto* Glow=Pilot.Get())Glow->SetScalarParameterValue(TEXT("EmissivePower"),bShow&&bSafe?4.f:0.f);
 // Adopted Web nodes do not keep the native mesh scale; rotate the component, as the room switches do.
 if(const auto* N=M->Web->Node(Lever.I))if(auto* C=N->Comp.Get())C->SetWorldRotation(FRotator(bSafe?-22.:22.,0,0));
}

// ---------- DARKROOM-LIFE-20261124: the night goes on outside ----------

bool FS47Darkroom::LifeOn(){return CvDarkroomLife.GetValueOnAnyThread()!=0;}
namespace S47DarkroomBenchLocal
{
 bool bForcedSteps=false; // StepsForTest set the three steps for a harness
 TAutoConsoleVariable<int32> CvBenchOnePress(TEXT("s47.photo.BenchOnePress"),1,TEXT("DARKROOM-BENCH-20261122 (Tom 26 Nov: «ett trykk»): 1 one press at the wet bench develops, stops, fixes and hangs the print in one short sequence (the same time, sounds and print); 0 the three steps (develop, fixer, collect)."));
}
void FS47Darkroom::OnePressAfterTest(const TCHAR* Who)
{
 if(!S47DarkroomBenchLocal::bForcedSteps)return; // only what StepsForTest set: a player's or a run's own 0 stays
 S47DarkroomBenchLocal::bForcedSteps=false;
 S47DarkroomBenchLocal::CvBenchOnePress->Set(1,ECVF_SetByCode);
 UE_LOG(LogTemp,Display,TEXT("S47: darkroom: %s, the bench is one press again (s47.photo.BenchOnePress 1)"),Who?Who:TEXT("a test"));
}
bool FS47Darkroom::OnePressOn(){return S47DarkroomBenchLocal::CvBenchOnePress.GetValueOnAnyThread()!=0;}
void FS47Darkroom::StepsForTest(const TCHAR* Who)
{
 if(!OnePressOn())return;
 S47DarkroomBenchLocal::bForcedSteps=true;
 S47DarkroomBenchLocal::CvBenchOnePress->Set(0,ECVF_SetByCode);
 UE_LOG(LogTemp,Display,TEXT("S47: darkroom: %s walks the bench's three steps (s47.photo.BenchOnePress 0 for this run)"),Who?Who:TEXT("a test"));
}
FString FS47Darkroom::OnePressLine(double Minutes)
{
 static const TCHAR* const Words[]={TEXT("No"),TEXT("A minute"),TEXT("Two minutes"),TEXT("Three minutes"),TEXT("Four minutes"),TEXT("Five minutes"),TEXT("Six minutes"),TEXT("Seven minutes"),TEXT("Eight minutes")};
 const int32 N=FMath::RoundToInt(Minutes);
 if(N<=0)return FString();
 const FString Said=N<int32(UE_ARRAY_COUNT(Words))?FString(Words[N]):FString::Printf(TEXT("%d minutes"),N);
 return FString::Printf(TEXT(" %s at the bench: developer, stop, fixer, rinse."),*Said);
}
double FS47Darkroom::LifeRoll(int32 Seed,int32 Night,int32 Salt)
{
 return double(LfHash(uint32(Seed)*0x9e3779b1U^uint32(Night)*0x85ebca6bU^uint32(Salt)*0xc2b2ae35U)&0xffffff)/double(0x1000000);
}
FS47Darkroom::EBeat FS47Darkroom::BeatFor(int32 Seed,int32 Night,double HourOfDay,int32 LastNight)
{
 // never the first night (its beats are authored), never by day or at dusk, once a night at most, on about half the nights
 if(Night<2||Night==LastNight||!FMath::IsFinite(HourOfDay))return EBeat::None;
 const double H=S47NightTiers::NightHour(HourOfDay);
 if(H<20.||H>=30.)return EBeat::None;
 const double R=LifeRoll(Seed,Night,1);
 if(R>=.5)return EBeat::None;
 // the handle only in the tiers' Glimpse hours at SARO (from midnight; 23:00 in the fourth week): sound at a door, nothing in sight
 if(R<.2&&S47NightTiers::Allows(ES47Allowed::Glimpse,HourOfDay,Night))return EBeat::Handle;
 if(R<.38&&H>=S47NightTiers::NearFreeHour)return EBeat::Hiss;
 return EBeat::Dip;
}
bool FS47Darkroom::FigureMay(int32 Seed,int32 Night,double ShotHour,bool bLandmark,bool bAway,int32 LastNight)
{
 // out on the land with a landmark in the frame, at an hour the county's tiers would let a meeting come there, once a night at most
 if(!bLandmark||!bAway||Night<3||Night==LastNight||!FMath::IsFinite(ShotHour))return false;
 if(!S47NightTiers::AllowsAt(ES47Allowed::Full,ShotHour,Night,true))return false;
 return LifeRoll(Seed,Night,2)<.3;
}
bool FS47Darkroom::RoomMay(int32 Seed,int32 Night,double HourOfDay,int32 LastNight)
{
 if(Night<4||!FMath::IsFinite(HourOfDay)||(LastNight>0&&Night<LastNight+RoomEveryNights))return false;
 if(!S47NightTiers::Allows(ES47Allowed::Glimpse,HourOfDay,Night))return false;
 return LifeRoll(Seed,Night,3)<.2;
}
double FS47Darkroom::SafelightDip(double GearLevel,double T,double Left)
{
 const double Level=FMath::IsFinite(GearLevel)?FMath::Clamp(GearLevel,0.,1.):0.;
 double K=1.-FS47GearFlicker::LampSag(Level)*(.65+.35*FMath::Sin(T*23.)*FMath::Sin(T*7.3));
 if(Left>0)K=FMath::Min(K,.1+.08*FMath::Abs(FMath::Sin(T*31.)));
 return FMath::Clamp(K,.08,1.);
}
void FS47Darkroom::PaintFigure(TArray<FColor>& Px,int32 W,int32 H,double U,double V,int32 Seed)
{
 if(W<8||H<8||Px.Num()!=W*H||!FMath::IsFinite(U)||!FMath::IsFinite(V))return;
 const double Fh=FMath::Max(6.,.085*H),Fw=FMath::Max(2.,.16*Fh);
 const double Fx=FMath::Clamp(U,.04,.96)*W,Fy=FMath::Clamp(V,.12,.97)*H; // the feet
 const double HeadR=.1*Fh,HeadY=Fy-Fh+HeadR,Halo=1.7*Fh*.5;
 const int32 X0=FMath::Max(0,int32(Fx-Halo-2)),X1=FMath::Min(W-1,int32(Fx+Halo+2)),Y0=FMath::Max(0,int32(Fy-Fh-Halo*.4-2)),Y1=FMath::Min(H-1,int32(Fy+3));
 for(int32 Y=Y0;Y<=Y1;++Y)for(int32 X=X0;X<=X1;++X)
 {
  const double Dx=X+.5-Fx,Dy=Y+.5-(Fy-Fh*.5);
  // the pale smear round them, as the album's halos
  const double Rh=FMath::Sqrt(FMath::Square(Dx/Halo)+FMath::Square(Dy/(Fh*.75)));
  double Lift=Rh<1?(1-Rh)*22.:0.;
  // the body: a narrow column, shoulders a little wider, and the head
  const double Along=(Fy-(Y+.5))/Fh; // 0 at the feet, 1 at the top of the head
  const double HalfW=Along<0||Along>1?0.:Along>.78?0.:Fw*(.55+.45*FMath::Clamp((Along-.35)/.4,0.,1.));
  const double Edge=HalfW>0?FMath::Clamp(1.-(FMath::Abs(Dx)-HalfW+1.)*.5,0.,1.):0.;
  const double Hd=FMath::Sqrt(FMath::Square(X+.5-Fx)+FMath::Square(Y+.5-HeadY));
  const double Head=FMath::Clamp(HeadR+.8-Hd,0.,1.);
  const double Dark=FMath::Max(Edge,Head)*.85*(.9+.1*double(LfHash(uint32(Seed)+uint32(X)*73856093U+uint32(Y)*19349663U)&255)/255.);
  FColor& C=Px[Y*W+X];
  auto Mix=[Lift,Dark](uint8 Ch){const double L=FMath::Min(255.,Ch+Lift);return uint8(FMath::Clamp(L*(1.-Dark)+8.*Dark,0.,255.));};
  C.R=Mix(C.R);C.G=Mix(C.G);C.B=Mix(C.B);
 }
}
bool FS47Darkroom::ShutIn() const
{
 if(!bActive||!bSafe||!M||!M->IsFreeform()||!M->Freeform||!M->Web||!M->Web->IsLoaded()||!M->World||M->World->Area!=TEXT("saro")||!M->Player)return false;
 if(!M->Freeform->HasPowerForReactiveLight()||M->Web->IsDoorOpen(DkDoor))return false;
 const FS47Area Zone=M->Web->Rect(TEXT("yard.zone.lab"));
 return Zone.bValid&&Zone.Contains(M->Player->Pos);
}
void FS47Darkroom::StepLife(double Dt)
{
 DipT+=FMath::Max(0.,Dt);DipLeft=FMath::Max(0.,DipLeft-FMath::Max(0.,Dt));
 const bool bLive=LifeOn()&&bApplied&&ShutIn();
 const double K=bLive?SafelightDip(M->Gear?M->Gear->Level():0.,DipT,DipLeft):1.;
 if(K<.999||bDipping)
 {
  const FS47Light Safe=M->Web->Light(TEXT("lab.safelight"));
  if(Safe)Safe.SetIntensity(bSafe?float(K):0.f);
  bDipping=K<.999;
 }
}
void FS47Darkroom::Beat(EBeat B)
{
 if(!M)return;
 const TCHAR* Name=B==EBeat::Dip?TEXT("the safelight dips"):B==EBeat::Hiss?TEXT("the walkie opens on nobody"):TEXT("the door handle is tried");
 if(B==EBeat::Dip)DipLeft=1.7;
 else if(B==EBeat::Hiss){if(!M->FieldRadio||!M->FieldRadio->EmptyHiss())DipLeft=1.2;} // no set to hear it on: the light instead
 else if(B==EBeat::Handle&&M->Audio)
 {
  // something at the handle, outside, twice; then steps go off across the gravel. Nothing comes in, nothing is said.
  const FString Latch=M->Audio->Or(TEXT("door_latch"),TEXT("switch"));
  M->Audio->Sfx(Latch,FS47Sound{.Gain=.75f,.Rate=.85f,.At=LfHandle});
  M->Audio->Sfx(Latch,FS47Sound{.Gain=.6f,.Rate=.8f,.At=LfHandle,.When=1.1f});
  M->Audio->Sfx(TEXT("stepGravel2"),FS47Sound{.Gain=.3f,.Rate=.6f,.At=LfSteps,.When=3.4f});
  M->Audio->Sfx(TEXT("stepGravel2"),FS47Sound{.Gain=.22f,.Rate=.6f,.At=LfSteps+FVector(-1.2,0,.8),.When=4.3f});
 }
 UE_LOG(LogTemp,Display,TEXT("S47: darkroom: %s (night %d)"),Name,BeatNight);
}
FString FS47Darkroom::BenchStep(const FString& Id,int32 StageWas)
{
 if(!LifeOn()||!M||!M->Freeform)return FString();
 const double Minutes=StepMinutes(StageWas);
 if(Minutes>0)M->Freeform->SpendTime(Minutes*60.);
 // the night's one beat, while the print is in the developer and the player is shut in with it
 if(StageWas==0&&ShutIn()&&!(M->Freeform->IndoorDread&&(M->Freeform->IndoorDread->PeekActive()||M->Freeform->IndoorDread->DoorActive())))
 {
  const double Clock=M->Freeform->Clock();
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  const EBeat B=BeatFor(M->Freeform->Seed(),Night,FMath::Fmod(FMath::Fmod(Clock,86400.)+86400.,86400.)/3600.,BeatNight);
  if(B!=EBeat::None){BeatNight=Night;Beat(B);M->RequestAutosave();}
 }
 UE_LOG(LogTemp,Display,TEXT("S47: darkroom: %s, %.0f minutes on the clock"),*Id,Minutes);
 return StageWas==0?TEXT(" Four minutes in the developer."):StageWas==1?TEXT(" Three minutes in the fixer."):StageWas==2?TEXT(" A minute to rinse it and hang it."):TEXT("");
}
bool FS47Darkroom::PayReprint(const FString& Id)
{
 if(!ReprintOwed(Id)||!M||!M->Freeform)return true;
 if(M->Freeform->Spend(ReprintChemicals)){UE_LOG(LogTemp,Display,TEXT("S47: darkroom: a new print of %s, $%d chemicals"),*Id,ReprintChemicals);return true;}
 if(M->UI)M->UI->Toast(S47PhotoOwn::PayText()?TEXT("PHOTO LAB: No money left for chemicals. Field work pays; the negative keeps until there is money."):TEXT("PHOTO LAB: No money left for chemicals. The negative keeps until there is."),S47PhotoOwn::PayText()?5.f:4.f);
 return false;
}
FString FS47Darkroom::Surprise(const FString& Id,FString& OutExtra)
{
 OutExtra.Empty();
 if(!LifeOn()||!M||!M->Freeform||!M->Night||!M->Night->Album)return FString();
 FS47Album& Album=*M->Night->Album;
 FS47AlbumShot* S=Album.Data.Shots.FindByPredicate([&Id](const FS47AlbumShot& X){return X.Id==Id;});
 if(!S||S->bUnavailable||S->bExtraFrame||!S->Enlarged.IsEmpty()||S->Url.IsEmpty()||!S->Id.StartsWith(TEXT("free"))||!FMath::IsFinite(S->Clock))return FString();
 const int32 Seed=M->Freeform->Seed();
 // someone by the landmark, out on the land at an hour a meeting could have come there
 const FString Mark=S47PhotoLoop::LandmarkIn(S->Targets,false);
 const bool bAway=S->Pose.IsSet()&&FVector::Dist2D(FVector(S->Pose->Eye.X,S->Pose->Eye.Z,0),FVector::ZeroVector)>S47NightTiers::SaroGroundM;
 const int32 ShotNight=FS47FreeformSession::NightOf(S->Clock);
 if(FigureMay(Seed,ShotNight,FMath::Fmod(FMath::Fmod(S->Clock,86400.)+86400.,86400.)/3600.,!Mark.IsEmpty(),bAway,FigureNight))
 {
  const TPair<FString,FVector2D>* T=S->Targets.FindByPredicate([&Mark](const TPair<FString,FVector2D>& X){return X.Key==S47PhotoLoop::LandmarkKey(Mark);});
  const FVector2D At=T?T->Value:FVector2D(.5,.5);
  const double Side=At.X>.5?-1.:1.,U=FMath::Clamp(At.X+Side*.07,.06,.94),V=FMath::Clamp(At.Y+.16,.55,.9);
  TArray<FColor> Px;int32 W=0,H=0;
  if(S47Image::DecodePixels(S->Url,Px,W,H))
  {
   PaintFigure(Px,W,H,U,V,Seed+ShotNight);
   S->Url=S47Image::ToDataUrl(Px,W,H,true,W<=320?62:74);
   TArray<FColor> Ng;int32 NW=0,NH=0;
   if(!S->Neg.IsEmpty()&&S47Image::DecodePixels(S->Neg,Ng,NW,NH)){PaintFigure(Ng,NW,NH,U,V,Seed+ShotNight);S->Neg=S47Image::ToDataUrl(Ng,NW,NH,true,64);}
   const FString Words=S47PhotoLoop::LandmarkWords(Mark);
   S->Text=(S->Text.IsEmpty()?FString():S->Text+TEXT(" "))+TEXT("Someone standing by ")+Words+TEXT(". ")+FS47Album::NOBODY;
   S->bOdd=true;FigureNight=ShotNight;M->RequestAutosave();
   UE_LOG(LogTemp,Display,TEXT("S47: darkroom: a figure came out on %s by %s"),*Id,*Mark);
   return FString::Printf(TEXT("On the print, small, by %s: someone standing, turned toward the camera. Nobody was there when I took it."),*Words);
  }
 }
 // the room itself, on a print nobody took, out of the fixer with this one
 const double Clock=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(ShutIn()&&RoomMay(Seed,Night,FMath::Fmod(FMath::Fmod(Clock,86400.)+86400.,86400.)/3600.,RoomNight))
 {
  const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
  FVector Corner=LfCorners[0];for(const FVector& C:LfCorners)if(FVector::Dist2D(C,Eye)>FVector::Dist2D(Corner,Eye))Corner=C;
  FString Extra;
  if(Album.ExposeRoom(Corner,Eye,TEXT("The darkroom, from up in the corner. I took nothing in here."),S->Place.IsEmpty()?FString(TEXT("SARO")):S->Place,Extra))
  {
   RoomNight=Night;OutExtra=Extra;M->RequestAutosave();
   UE_LOG(LogTemp,Display,TEXT("S47: darkroom: the room came out on %s, with %s"),*Extra,*Id);
   return TEXT("Another print comes out of the fixer behind it. The darkroom, from up in the corner, the red light on the bench. I took nothing in here.");
  }
 }
 return FString();
}

// ---------- tests ----------

bool FS47Darkroom::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool Good,const TCHAR* Message){OK&=Good;Lines.Add(FString(Good?TEXT("PASS "):TEXT("FAIL "))+TEXT("darkroom: ")+Message);};
 const auto Pose=[](double Y){return DkMountPose(FTransform(FQuat::Identity,FVector(1280.,Y,135.)));};
 Check(Pose(-215.)&&Pose(-210.125)&&Pose(-205.)&&!Pose(-215.001)&&!Pose(-204.999)
  &&!DkMountPose(FTransform(FQuat::Identity,FVector(1281.,-210.,135.)))
  &&!DkMountPose(FTransform(FQuat::Identity,FVector(1280.,-210.,136.)))
  &&!DkMountPose(FTransform(FQuat::Identity,FVector(1280.,-210.,135.),FVector(1.,1.,2.)))
  &&!DkMountPose(FTransform(FRotator(0.,90.,0.),FVector(1280.,-210.,135.))),
  TEXT("safelight mount only slides along the inside wall"));
 bool OnlyReady=true;
 for(int32 Mask=0;Mask<8;++Mask)
 {
  const bool bP=(Mask&1)!=0,bD=(Mask&2)!=0,bS=(Mask&4)!=0;
  OnlyReady&=BlockFor(bP,bD,bS).IsEmpty()==(bP&&!bD&&bS);
 }
 Check(OnlyReady,TEXT("of the 8 power/door/safelight states only power, door shut and safelight on lets the print be made"));
 Check(BlockFor(true,true,false)==TEXT("PHOTO LAB: Close the door and switch on the safelight first. The switch is by the door.")
  &&BlockFor(false,true,false).Contains(TEXT("No power"))&&BlockFor(true,true,true).Contains(TEXT("Close the door first"))&&BlockFor(true,false,false).Contains(TEXT("Switch on the safelight first")),
  TEXT("each blocked state says the one thing to do"));
 Check(FogsOn(false,true,true,true,true)&&!FogsOn(true,false,true,true,true)&&!FogsOn(true,true,true,true,true),TEXT("the door opening ruins a print in the developer; closing it or keeping it open does not"));
 Check(!FogsOn(false,true,false,false,true),TEXT("an old save's print under white light is not ruined again by the door"));
 Check(FogsOn(false,false,true,false,true)&&!FogsOn(false,false,false,true,true),TEXT("the switch back to white ruins a print in the developer; on to red does not"));
 bool NoRisk=true;for(int32 Mask=0;Mask<16;++Mask)NoRisk&=!FogsOn((Mask&1)!=0,(Mask&2)!=0,(Mask&4)!=0,(Mask&8)!=0,false);
 Check(NoRisk,TEXT("with no print in the developer nothing is ever ruined"));
 FS47Darkroom D(nullptr);D.Begin();
 Check(!D.SafelightOn()&&D.Save()->Values.Num()==0,TEXT("an old save has white light and the white switch writes nothing"));
 D.SetSafelight(true,true);
 FS47Darkroom R(nullptr);R.Begin(S47J::Read(S47J::Write(D.Save())));
 Check(D.SafelightOn()&&R.SafelightOn()&&S47J::Bool(D.Save(),TEXT("safelight")),TEXT("the safelight switch survives JSON Continue"));
 R.SetSafelight(false,true);FS47Darkroom W(nullptr);W.Begin(S47J::Read(S47J::Write(R.Save())));
 Check(!R.SafelightOn()&&!W.SafelightOn(),TEXT("switched back to white, it stays white after Continue"));
 Check(!D.Use()&&D.Label().IsEmpty()&&!D.PrintAtRisk()&&!D.Block().IsEmpty(),TEXT("without a world the switch cannot be used and the bench stays blocked"));
 D.Stop();D.Begin();Check(!D.SafelightOn(),TEXT("a new case starts with white light"));
 // DARKROOM-LIFE-20261124
 Check(LifeOn(),TEXT("life: s47.darkroom.Life is 1 as shipped (Tom 24 Nov)"));
 Check(StepMinutes(0)+StepMinutes(1)+StepMinutes(2)==8&&StepMinutes(0)>StepMinutes(1)&&StepMinutes(3)==0&&StepMinutes(-1)==0,TEXT("life: a print takes eight minutes of the night at the bench, the developer the longest"));
 bool bNight1=true,bDay=true,bOnce=true,bHandle=true;int32 Beats=0,Handles=0,Tried=0;
 for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=1;Night<=28;++Night)for(double Hour:{10.,18.5,19.5,21.,23.5,0.5,1.5,3.,5.})
 {
  const EBeat B=BeatFor(Seed,Night,Hour,0);
  if(Night==1)bNight1&=B==EBeat::None;
  const double H=S47NightTiers::NightHour(Hour);
  if(H<20)bDay&=B==EBeat::None;
  bOnce&=BeatFor(Seed,Night,Hour,Night)==EBeat::None;
  if(B==EBeat::Handle){++Handles;bHandle&=S47NightTiers::Allows(ES47Allowed::Glimpse,Hour,Night);}
  if(Night>1&&Hour==1.5){++Tried;Beats+=B!=EBeat::None?1:0;}
 }
 Check(bNight1&&bDay&&bOnce,TEXT("life: no shut-in beat on the first night, by day or at dusk, and once a night at most"));
 Check(bHandle&&Handles>0&&Beats>Tried/3&&Beats<Tried*2/3,TEXT("life: the handle only in the tiers' Glimpse hours (never before they allow it), and a beat on about half the nights"));
 bool bFig=true;
 for(int32 Night=1;Night<=20;++Night){bFig&=!FigureMay(5,Night,1.5,false,true,0)&&!FigureMay(5,Night,1.5,true,false,0)&&!FigureMay(5,Night,1.5,true,true,Night);if(Night<3)bFig&=!FigureMay(5,Night,1.5,true,true,0);}
 bool bFigAny=false;for(int32 Seed=1;Seed<=40&&!bFigAny;++Seed)bFigAny=FigureMay(Seed,9,1.5,true,true,0);
 bool bFigEarly=true;for(int32 Seed=1;Seed<=40;++Seed)bFigEarly&=!FigureMay(Seed,9,18.,true,true,0);
 Check(bFig&&bFigAny&&bFigEarly,TEXT("life: someone by a landmark only on a frame with one, out on the land, at an hour a meeting could come there, from night 3, once a night"));
 bool bRoom=true,bRoomAny=false;
 for(int32 Seed=1;Seed<=60;++Seed){bRoom&=!RoomMay(Seed,3,1.,0)&&!RoomMay(Seed,9,21.,0)&&!RoomMay(Seed,9,1.,5);bRoomAny|=RoomMay(Seed,12,1.,0);}
 Check(bRoom&&bRoomAny,TEXT("life: the room's own print not before night 4, not before the Glimpse hours, at most once a week"));
 bool bDip=SafelightDip(0,3.,0)==1.;for(double T=0;T<5;T+=.37){const double K=SafelightDip(.9,T,0),Kd=SafelightDip(0,T,1);bDip&=K>=.08&&K<1&&Kd<=.18&&Kd>=.08;}
 Check(bDip,TEXT("life: the safelight holds steady with nothing near, sags with the gear when something is, and a dip is near dark but never out"));
 {
  TArray<FColor> Px;Px.Init(FColor(120,110,100,255),160*100);PaintFigure(Px,160,100,.5,.8,3);
  const FColor Body=Px[int32(.8*100-4)*160+80],Far=Px[5*160+5];
  Check(Body.R<70&&Far==FColor(120,110,100,255),TEXT("life: the figure on the print is dark where it stands and leaves the rest of the frame as it was"));
 }
 Check(!D.ReprintOwed(TEXT("x"))&&D.PayReprint(TEXT("x"))&&D.BenchStep(TEXT("x"),0).IsEmpty(),TEXT("life: without a game nothing is charged and no time is spent"));
 { FString Extra;Check(D.Surprise(TEXT("x"),Extra).IsEmpty()&&Extra.IsEmpty(),TEXT("life: without a game nothing comes out on a print")); }
 // DARKROOM-BENCH-20261122: the one press is the three steps' time, from wherever the print is
 Check(OnePressMinutes(0)==StepMinutes(0)+StepMinutes(1)+StepMinutes(2)&&OnePressMinutes(1)==StepMinutes(1)+StepMinutes(2)&&OnePressMinutes(2)==StepMinutes(2)&&OnePressMinutes(3)==0,TEXT("one press: exposed film to the hanging line takes the three steps' time, a print already in the fixer only the rest"));
 Check(OnePressLine(8)==TEXT(" Eight minutes at the bench: developer, stop, fixer, rinse.")&&OnePressLine(0).IsEmpty()&&!OnePressLine(12).IsEmpty(),TEXT("one press: the toast's tail says the time once"));
 OK&=FS47DarkroomWall::SelfTest(Lines); // PHOTO-WALL-20261124
 return OK;
}
