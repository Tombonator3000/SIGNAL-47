#pragma once

#include "S47FreeformDirector.h"
#include "S47DreadHaunt.h"
#include "S47EventsWait.h"
#include "S47ReadableFar.h"
#include "S47TextCritic.h"
#include "S47WeekCurve.h"
#include "S47PhotoLoop.h"
#include "S47TownSites.h"
#include "S47Tripo5.h"
#include "S47Dossier.h"
#include "S47PhotoOwn.h"
#include "S47CameraKit.h"
#include "S47StrikeField.h"
#include "S47DirectorCam.h"
#include "S47OrbBuzz.h"
#include "S47OrbAscent.h"
#include "S47StrangeLight.h"
#include "S47SkyFlicker.h"
#include "Misc/App.h"
#include "S47DevWaves.h"
#include <limits>
#include "S47SmallHints.h"
#include "S47FieldTicker.h"
#include "S47HiveFieldManifest.h"
#include "S47NightTally.h"
#include "S47Rhythm.h"
#include "S47Taken.h"
#include "S47FieldRadio.h"
#include "S47Predecessor.h"
#include "S47FarmSite.h"
#include "S47Cryptid.h"
#include "S47HiveMark.h"
#include "S47FarmScares.h"
#include "S47FarmWorld.h"
#include "S47FarmBuildings.h"
#include "S47GreyErrand.h"
#include "S47EventPlaces.h"
#include "S47Places.h"
#include "S47OpenLand.h"
#include "S47Visitors.h"
#include "S47Ordinary.h"
#include "S47NightRhythm.h"
#include "S47IndoorDread.h"
#include "S47Inter.h"
#include "S47UfoPresentation.h"
#include "S47HighwayUfo.h"
#include "S47Freeform.h"
#include "S47Crosstalk.h"
#include "S47GateLight.h"
#include "S47HiveAuthor.h"
#include "S47Attention.h"
#include "S47AlienAgenda.h"
#include "S47LoopLedger.h"
#include "S47Happenings.h"
#include "S47AlienInPlay.h"
#include "S47VisitShape.h"
#include "S47EventScript.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47CaseFieldTests.h"
#include "S47RoomLights.h"
#include "Misc/CommandLine.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Night.h"
#include "S47SkyVisitors.h"
#include "S47LightAct.h"
#include "S47OrbPhoto.h"
#include "S47Glimpses.h"
#include "S47Aftermath.h"
#include "S47Audio.h"
#include "S47UI.h"
#include "S47LandPlaceFixes.h"
#include "S47Walker.h"
#include "S47Sneak.h"
#include "S47Flashlight.h"
#include "S47Story.h"
#include "S47Album.h"
#include "S47Witness.h"
#include "S47FieldCamera.h"
#include "S47Image.h"
#include "S47Three.h"
#include "S47Docs.h"
#include "S47Flow.h"
#include "S47FeltEvents.h"
#include "S47Annex.h"
#include "S47Figures.h"
#include "S47SaroSave.h"
#include "S47Marginalia.h"
#include "S47ScriptPlayer.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47MissionAlderete.h"
#include "S47MissionFeed.h"
#include "NiagaraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "CoreGlobals.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/GarbageCollection.h"
#include "S47SaroLocks.h"
#include "S47FarmAnchors.h"
#include "S47Gaze.h"
#include "S47Hive.h"
#include "S47PhotoGaze.h"
#include "S47ForcedGlance.h"
#include "S47CaseShot.h"
#include "S47SaroAnchors.h"
#include "S47RoadAnchors.h"
#include "S47AnchorActs.h"
#include "S47MissedPrints.h"
#include "S47TownAnchors.h"
#include "HAL/IConsoleManager.h"
#include "S47CraftBody.h"

DECLARE_LOG_CATEGORY_EXTERN(LogS47FreeformDirector,Log,All);

namespace S47FreeformDirectorLocal
{
	inline const FVector EmptyCarFoot(27,-.576,9.8);
	inline const FVector EmptyCarReference=EmptyCarFoot+FVector(0,.9,0);
}

using namespace S47FreeformDirectorLocal;

struct FS47FreeformDirector::FEffects
{
 static constexpr TCHAR SaucerPath[]=TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer");
 US47Main* M=nullptr;
 TUniquePtr<FS47UfoPresentation> Ufo;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> FarmExtra;
 TArray<FVector> LampScale;
 TArray<TWeakObjectPtr<UPointLightComponent>> Lights;
 // The fragment has one for each ground it can lie on: SARO's, and the road's for the rest of the land (Tom, 8 November).
 FS47Obj Sample,SampleRoad,Car;
 bool bTraceGroundPivot=false;
 TWeakObjectPtr<UStaticMeshComponent> Orb;
 // The mesh stays as the physical record for sight and photographs; these are what is seen.
 TWeakObjectPtr<UNiagaraComponent> OrbFx[FS47DuskOrb::Count];
 // Niagara does not reach the film's scene capture: the plain spheres draw for that one frame.
 TWeakObjectPtr<UStaticMeshComponent> OrbFilm[FS47DuskOrb::Count];
 TWeakObjectPtr<UPointLightComponent> OrbLight[FS47DuskOrb::Count];
 // PLAYTEST-D74-20261115: each orb's faint electrical hum and crackle, near it (S47OrbBuzz.h).
 FS47OrbBuzz OrbBuzz[FS47DuskOrb::Count];
 // SKY-FX-20261115 (Tom, d74: «low lights over Motor Court ... må virke bedre»): the lights low over a place, and the response and
 // flyover lamps, drawn as S47StrangeLight's glow, air and real ground light; their meshes stay for sight and photographs and are
 // drawn only in the field camera's exposure (as the orbs' films). The shared sound for them, the orbs and the close pass.
 FS47StrangeLights LowRig;
 bool bLowRig=false;
 FS47CraftBody FlyBody; // UFO-BODIES-20261203 (s47.craft.Bodies): the dark body over the response and flyover lamps
 bool bLowFilmShown=false; // SKY-FLICKER-20261125: the field camera's exposure has the spheres drawn (OnExposure); else FilmOnly keeps them out
 FS47StrangeSound LowSound{ES47StrangeKind::Low};
 FS47StrangeSound OrbSound{ES47StrangeKind::Orb,false,true};
 FS47StrangeSound PassSound{ES47StrangeKind::Craft,true,false};
 // SCEN-ARRAYORBS-20261121: the scenario's fourth light, the one standing over the truck from the third evening (one glow with its own
 // unshadowed light, the orbs' own tune), and its hum.
 FS47StrangeLights TruckRig;
 bool bTruckRig=false;
 FS47OrbBuzz TruckBuzz;
 // ORB-ASCENT-20261124: their going up heard (S47OrbAscent.h): the whoosh with each, one boom for those that go together. Begun once a
 // climb: the last of these is the one over the truck.
 FS47OrbAscent Ascent;
 bool OrbAscending[FS47DuskOrb::Count+1]={};
 bool OrbShadow[FS47DuskOrb::Count]={};
 TArray<bool> OrbShadowPick;
 TSharedPtr<uint8> Life=MakeShared<uint8>(0);
 bool bBuilt=false;
 FVector HullCentreOffsetUE=FVector::ZeroVector;
 double HullLampDrop=.25;
 bool CanTouchWorld()const
 {
  if(IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M)||M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed))return false;
  AS47Web* Web=M->Web.Get();
  return IsValid(Web)&&!Web->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&!Web->IsActorBeingDestroyed()&&IsValid(Web->GetWorld())&&!Web->GetWorld()->bIsTearingDown;
 }
 ~FEffects()
 {
  Life.Reset();
  // Native components belong to the actor. During purge its maps and component
  // ownership may already be gone; Unreal performs their remaining destruction.
  if(!CanTouchWorld())return;
  auto Live=[](const UObject* O){return IsValid(O)&&!O->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);};
  for(auto& P:Parts)if(Live(P.Get()))P->DestroyComponent();
  for(auto& L:Lights)if(Live(L.Get()))L->DestroyComponent();
 }
 UStaticMeshComponent* Mesh(const FString& Name,const TCHAR* Asset,const FVector& At,const FVector& Scale,uint32 Color,bool bOriginal=false)
 {
  if(!M||!M->Web)return nullptr;auto* W=M->Web.Get();auto* Mesh=LoadObject<UStaticMesh>(nullptr,Asset);if(!Mesh)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W,*Name);C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
  if(!bOriginal)if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
  {auto* Mat=UMaterialInstanceDynamic::Create(Base,W);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Color));Mat->SetScalarParameterValue(TEXT("Roughness"),.6);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("EmissivePower"),0);C->SetMaterial(0,Mat);}
  C->RegisterComponent();C->SetWorldLocation(S47Three::ToUE(At));C->SetWorldScale3D(FVector(Scale.X,Scale.Z,Scale.Y));C->SetVisibility(false);Parts.Add(C);return C;
 }
 void Build(FS47FreeformDirector* Owner)
 {
  if(bBuilt||!CanTouchWorld()||!M->Web->IsLoaded()||!M->Inter)return;
  Ufo=MakeUnique<FS47UfoPresentation>(M->Web.Get());
  // Reuse Tom's imported saucer when locally available. Optional licensed art
  // is never required for compiling or running the public-source fallback.
  UStaticMeshComponent* Hull=nullptr;
  if(FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(SaucerPath))))
   Hull=Mesh(TEXT("FreeformUfoHull"),SaucerPath,FVector(5,35,-80),FVector(1),0xffffff,true);
  if(Hull)
  {
   const FBoxSphereBounds B=Hull->GetStaticMesh()->GetBounds();
   const double Width=FMath::Max(1.,2.*double(FMath::Max(B.BoxExtent.X,B.BoxExtent.Y)));
   const double Scale=800./Width; // native centimetres: eight metres across
   Hull->SetWorldScale3D(FVector(Scale));HullCentreOffsetUE=FVector(B.Origin)*Scale;
   HullLampDrop=FMath::Clamp(double(B.BoxExtent.Z)*Scale*.0075+.05,.25,1.2);
   UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: Freeform close-pass native saucer width=%.2fm scale=%.5f; original PBR retained"),Width*Scale/100.,Scale);
  }
  else
   Mesh(TEXT("FreeformUfoHull"),TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),FVector(5,35,-80),FVector(8,.4,8),0x393c3c);
  for(int32 I=0;I<3;++I)
  {
   auto* C=Mesh(FString::Printf(TEXT("FreeformUfoLamp%d"),I),TEXT("/Engine/BasicShapes/Sphere.Sphere"),FVector(5,35,-80),FVector(.35),0xc7dbbc);
   if(C)if(auto* Mat=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))Mat->SetScalarParameterValue(TEXT("EmissivePower"),6.f);
   auto* L=NewObject<UPointLightComponent>(M->Web.Get());L->SetupAttachment(M->Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->SetIntensity(0);L->SetAttenuationRadius(900);L->SetCastShadows(false);L->SetLightColor(FLinearColor(.65,.85,.72));L->RegisterComponent();Lights.Add(L);
  }
  for(int32 I=0;I<5;++I)if(auto* C=Mesh(FString::Printf(TEXT("FreeformFarmLight%d"),I),TEXT("/Engine/BasicShapes/Sphere.Sphere"),FVector(84,20,492),FVector(3.5),0xffe9df))FarmExtra.Add(C);
  // SKY-FX-20261115: eight glows with their own light, behind the loading screen; without NS_S47_Orb (or -S47FxOff) the spheres draw as before.
  bLowRig=LowRig.Build(M->Web.Get(),8,ES47StrangeKind::Low,TEXT("FreeformLowLight"));
  bTruckRig=TruckRig.Build(M->Web.Get(),1,ES47StrangeKind::Orb,TEXT("FreeformTruckOrb")); // SCEN-ARRAYORBS-20261121
  // SKY-FLICKER-20261125: out of the depth pass too (FilmOnly): with depth on, each sphere punched a black speck through its glow
  if(bLowRig)for(UStaticMeshComponent* C:LowMeshes())S47SkyFlicker::FilmOnly(C,false);
  Orb=Mesh(TEXT("FreeformDuskOrb"),TEXT("/Engine/BasicShapes/Sphere.Sphere"),FVector(-3.25,2,-47),FVector(.85),0xffe7bd);
  if(Orb.IsValid())if(auto* Mat=Cast<UMaterialInstanceDynamic>(Orb->GetMaterial(0))){Mat->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(0xffe7bd));Mat->SetScalarParameterValue(TEXT("EmissivePower"),4.f);}
  for(int32 I=0;I<FS47DuskOrb::Count;++I)
  {
   auto* Root=M->Web->GetRootComponent();
   // NIAGARA-PASS-20261116: NS_S47_Glow (the same four parameters, three short rays and a few motes shed into the air) when present
   auto* Fx=S47FxPass::Make(M->Web.Get(),Root,S47FxPass::Glow,*FString::Printf(TEXT("FreeformOrbFx%d"),I));
   if(Fx)S47FxPass::Apply(Fx,S47FxPass::GlowExtra(3,6,0,M->Flow&&M->Flow->Graphics.Effects==0,M->Flow&&M->Flow->bCalmFlash));
   else Fx=S47Fx::Make(M->Web.Get(),Root,TEXT("/Game/Signal47/FX/NS_S47_Orb.NS_S47_Orb"),*FString::Printf(TEXT("FreeformOrbFx%d"),I));
   if(!Fx)continue;
   OrbFx[I]=Fx;Fx->SetWorldRotation(FRotator::ZeroRotator);Fx->SetWorldScale3D(FVector::OneVector);
   auto* L=NewObject<UPointLightComponent>(M->Web.Get(),*FString::Printf(TEXT("FreeformOrbLight%d"),I));L->SetupAttachment(Root);L->SetMobility(EComponentMobility::Movable);
   L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0);L->SetAttenuationRadius(1700);L->SetSourceRadius(30);L->SetCastShadows(false);L->SetLightColor(S47Three::Hex(0xffc98a));L->SetVisibility(false);L->RegisterComponent();
   OrbLight[I]=L;
   // With a real effect the sphere no longer draws, but it still answers sight and photo queries.
   auto* Film=I==0?Orb.Get():Mesh(FString::Printf(TEXT("FreeformDuskOrbFilm%d"),I),TEXT("/Engine/BasicShapes/Sphere.Sphere"),FVector(-3.25,2,-47),FVector(.6),0xffe7bd);
   if(Film)
   {
    if(auto* Mat=Cast<UMaterialInstanceDynamic>(Film->GetMaterial(0))){Mat->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(0xffe7bd));Mat->SetScalarParameterValue(TEXT("EmissivePower"),14.f);}
    Film->SetRenderInMainPass(false);Film->SetRenderInDepthPass(false);Film->SetCastShadow(false);Film->SetCollisionEnabled(ECollisionEnabled::NoCollision);OrbFilm[I]=Film;
   }
  }
  if(M->FieldCamera)
  {
   const TWeakPtr<uint8> Alive=Life;
   M->FieldCamera->OnExposure=[this,Alive](bool bOn){if(!Alive.IsValid())return;for(const auto& W:OrbFilm)if(auto* C=W.Get())C->SetRenderInMainPass(bOn);bLowFilmShown=bOn;if(bLowRig)for(UStaticMeshComponent* C:LowMeshes())S47SkyFlicker::FilmOnly(C,bOn);if(M&&M->Freeform&&M->Freeform->Director)M->Freeform->Director->MissionExposure(bOn);if(M&&M->Freeform&&M->Freeform->StrikeField)M->Freeform->StrikeField->Exposure(bOn);}; // (NIAGARA-PASS-20261116: the strike's film-only segments)
  }
  auto Register=[&](UStaticMeshComponent* C,const TCHAR* Name,const TCHAR* Id,FS47Obj& Obj)
  {
   if(!C)return;const int32 Parent=M->Web->Handle(TEXT("world.grounds.group"));Obj=M->Web->ObjAt(M->Web->AdoptNode(C,Parent,Name));
   // AdoptNode applies the default visible node flag. Retire the node itself,
   // not only its component, until this particular incident presents it.
   Obj.SetVisible(false);C->SetVisibility(false,false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->Web->MarkUsable(Obj.I,Id);
   const TWeakPtr<uint8> Guard=Life;FS47Interactable It;It.Id=Id;It.Object=Obj;It.Range=2.4;
   It.Label=[Owner,Guard,Key=FString(Id)]{return Guard.IsValid()?Owner->Label(Key):FString();};
   It.Use=[Owner,Guard,Key=FString(Id)]{if(Guard.IsValid())Owner->Use(Key);};
   M->Inter->Add(It);
  };
  const TCHAR* const TraceRockPath=TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_PileRock.SM_Fab1116_PileRock");
  const bool bHaveTraceRock=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(TraceRockPath)));
  bTraceGroundPivot=bHaveTraceRock;
  const TCHAR* const TraceMeshPath=bHaveTraceRock?TraceRockPath:TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
  const FVector TraceAt=bHaveTraceRock?FVector(12,0.0,-12):FVector(12,.025,-12);
  const FVector TraceScale=bHaveTraceRock?FVector(.14,.40,.22):FVector(.34,.035,.34);
  Register(Mesh(TEXT("FreeformTrace"),TraceMeshPath,TraceAt,TraceScale,0x9f9c7b,bHaveTraceRock),TEXT("FreeformTrace"),TEXT("ff:event-sample"),Sample);
  // The same fragment on the road's ground, for marked ground anywhere else on the land. One interactable: its ray finds whichever is shown.
  if(auto* RoadTrace=Mesh(TEXT("FreeformTraceRoad"),TraceMeshPath,TraceAt,TraceScale,0x9f9c7b,bHaveTraceRock))
  {
   const int32 RoadRoot=M->Web->Handle(TEXT("world.legs.road.area.group"));
   if(RoadRoot>=0)
   {
    SampleRoad=M->Web->ObjAt(M->Web->AdoptNode(RoadTrace,RoadRoot,TEXT("FreeformTraceRoad")));
    SampleRoad.SetVisible(false);RoadTrace->SetVisibility(false,false);RoadTrace->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->Web->MarkUsable(SampleRoad.I,TEXT("ff:event-sample"));
   }
  }
  auto* Sedan=Mesh(TEXT("FreeformEmptyCar"),TEXT("/Game/Free/ServiceFleet/SM_SaroPark_Sedan.SM_SaroPark_Sedan"),EmptyCarFoot,FVector(1),0xffffff,true);
  if(Sedan)
  {
   // Imported dressing may retain an authored mesh offset. Place its actual bounds on the bay.
   const FBoxSphereBounds B=Sedan->GetStaticMesh()->GetBounds();const double Scale=420./FMath::Max(1.,double(FMath::Max(B.BoxExtent.X,B.BoxExtent.Y)*2));
   Sedan->SetWorldScale3D(FVector(Scale));const FVector Offset(B.Origin.X,B.Origin.Y,B.Origin.Z-B.BoxExtent.Z);
   Sedan->SetWorldLocation(S47Three::ToUE(EmptyCarFoot)-Offset*Scale);
  }
  Register(Sedan,TEXT("FreeformEmptyCar"),TEXT("ff:event-check"),Car);
  bBuilt=true;
 }
 // The three lamps (Parts 1 to 3) and the five extra low lights, in the order the low lights are numbered.
 TArray<UStaticMeshComponent*> LowMeshes()const
 {
  TArray<UStaticMeshComponent*> Out;
  for(int32 I=1;I<4&&I<Parts.Num();++I)if(auto* C=Parts[I].Get())Out.Add(C);
  for(const auto& W:FarmExtra)if(auto* C=W.Get())Out.Add(C);
  return Out;
 }
 void Hide()
 {
  if(!CanTouchWorld())return;
  if(Ufo)Ufo->Hide();
  for(FS47OrbBuzz& Bz:OrbBuzz)Bz.Stop();
  LowRig.Hide();LowSound.Stop();OrbSound.Stop();PassSound.Stop();FlyBody.Hide();
  TruckRig.Hide();TruckBuzz.Stop(); // SCEN-ARRAYORBS-20261121
  for(int32 I=0;I<FS47DuskOrb::Count;++I)if(OrbShadow[I]){if(auto* L=OrbLight[I].Get())L->SetCastShadows(false);OrbShadow[I]=false;}
  for(int32 I=0;I<FS47DuskOrb::Count;++I){if(auto* Fx=OrbFx[I].Get())Fx->DeactivateImmediate();if(auto* L=OrbLight[I].Get())L->SetVisibility(false);}
  for(const FS47Obj O:{Sample,SampleRoad,Car})if(O.W==M->Web.Get()&&O)M->Web->SetVisible(O.I,false);
  for(auto& P:Parts)if(P.IsValid()){P->SetVisibility(false,false);P->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
  for(auto& L:Lights)if(L.IsValid())L->SetIntensity(0);
 }
 // Shown only where its own ground is: the road's fragment in town and on the land, the rest at SARO.
 bool IsRoadSample(FS47Obj O)const{return SampleRoad&&O.W==SampleRoad.W&&O.I==SampleRoad.I;}
 bool OwnArea(FS47Obj O)const
 {
  const FString Here=M->Web->Area();
  return IsRoadSample(O)?Here==TEXT("road")||Here==TEXT("diner"):Here==TEXT("saro");
 }
 FS47Obj SampleFor(const FString& Area)const{return (Area==TEXT("road")||Area==TEXT("diner"))&&SampleRoad?SampleRoad:Sample;}
 // Both fragments where it lies, on whatever is under it there.
 void PlaceSample(const FVector& At)
 {
  if(!CanTouchWorld())return;
  FVector Foot=At;FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(FreeformTraceGround),true);if(M->Player)Query.AddIgnoredActor(M->Player);
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(At+FVector(0,20,0)),S47Three::ToUE(At-FVector(0,20,0)),ECC_Visibility,Query))Foot.Y=S47Three::ToThree(Hit.ImpactPoint).Y;
  for(const FS47Obj O:{Sample,SampleRoad})if(O.W==M->Web.Get()&&O)if(const auto* N=M->Web->Node(O.I))if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get()))C->SetWorldLocation(S47Three::ToUE(Foot+FVector(0,bTraceGroundPivot?0.0:.025,0)));
 }
 void Physical(FS47Obj O,bool bVisible)
 {
  if(!CanTouchWorld()||O.W!=M->Web.Get()||!O)return;
  // Unconditional node update repairs stale presentation too. A hidden scene
  // or ancestor still wins; component visibility never bypasses its parent.
  M->Web->SetVisible(O.I,bVisible);
  const bool Presented=bVisible&&O.Shown()&&OwnArea(O);
  if(const auto* N=M->Web->Node(O.I))if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get()))
  {C->SetVisibility(Presented,false);C->SetCollisionEnabled(Presented?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
 }
 bool PartPresented(int32 Index)const
 {
  const FString Here=CanTouchWorld()?M->Web->Area():FString();
  if((Here!=TEXT("saro")&&Here!=TEXT("road")&&Here!=TEXT("diner"))||!Parts.IsValidIndex(Index))return false;
  const auto* C=Parts[Index].Get();
  return IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetOwner()&&!C->GetOwner()->IsHidden();
 }
 UStaticMeshComponent* PresentedComponent(FS47Obj O)const
 {
  if(!CanTouchWorld()||O.W!=M->Web.Get()||!O||!O.Shown()||!OwnArea(O))return nullptr;
  if(const auto* N=M->Web->Node(O.I))if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get()))
   if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetOwner()&&!C->GetOwner()->IsHidden())return C;
  return nullptr;
 }
 bool Visible(const FVector& At,const UPrimitiveComponent* Target=nullptr)const
 {
  if(!CanTouchWorld()||!IsValid(M->Night))return false;const auto Cam=M->Night->GlimpseIn(true).Cam;const FVector To=At-Cam.Pos;
  if(To.Size()<.01||FVector::DotProduct(To.GetSafeNormal(),Cam.Forward)<.72)return false;
  FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformEventSight),true);if(M->Player)Params.AddIgnoredActor(M->Player);
  const bool Blocked=M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(Cam.Pos),S47Three::ToUE(At),ECC_Visibility,Params);
  if(!Blocked)return true;if(Target)return Hit.Component.Get()==Target;for(const auto& P:Parts)if(P.Get()==Hit.Component.Get()&&P->IsVisible())return true;return false;
 }
};

namespace S47FreeformDirectorLocal
{
	struct FEvent { FString Id,Family,Action,Finding; int32 Day=1; bool bNight=false; double Duration=60; };
	const TArray<FEvent>& Catalog();
	const FEvent* Definition(const FString& Id);
	bool Instrument(const FString& Id);
	const FS47FreeformDirector::FPhotoClaim* SelectPhotoReturnPlan(
		const TArray<FS47FreeformDirector::FPhotoClaim>& Claims,const FString& Focus,
		TFunctionRef<bool(const FS47FreeformDirector::FPhotoClaim&)> Available);
	FVector ClosePassAt(const FVector& Origin,double Age);
	FString LightStamp(double Clock);
	FString LocalNoiseEquipmentHint(const FS47FieldLogger& L,const FS47FreeformSession::FJob* J,const FS47Profile* P);
	bool SaysAloud(double Distance,double Range,bool bClear,bool bIndoors,bool bOutsideOnly);
	bool PlayerIndoors(const US47Main* M);
	bool ClearTo(const US47Main* M,const FVector& At);
	bool HeardHere(const US47Main* M,const FVector& At,double Range,bool bOutsideOnly);
	FString LightsTip(int32 Week,const FString& Caller,const FString& Place);
	FString HourText(double Clock);
	bool OrbDish(const US47Main* M,const FVector& Anchor,FString& OutDish,FVector& OutAt);
	void FoundLeft(US47Main* M,const FS47DuskOrb::FLeft& L);
	FVector ReadVector(const S47J::FObj& O,const TCHAR* Key,const FVector& Default=FVector::ZeroVector);
	FString StrangeTitleOf(const FString& G);
	bool PlaceOrAnchorDistanceM(const FString& Ground,const FVector2D& AnchorXZ,const FString& Here,const FVector2D& PlayerXZ,bool bHasPlace,const FVector2D& PlaceRoadXZ,double& OutM);
	bool DuskOrbPastDawn(bool bForced,double VisitClock,double NowClock);
	bool RecordingHoldsFault(const FString& Id,bool Forced,bool AlreadyApplied,const TArray<FS47FreeformSession::FJob>& Jobs);
}

using namespace S47FreeformDirectorLocal;
