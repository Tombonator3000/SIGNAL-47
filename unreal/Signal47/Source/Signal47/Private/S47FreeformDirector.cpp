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
#include "S47Inter.h"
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
#include "S47FarmAnchors.h" // ANCHOR-FARM-20261203
#include "S47Gaze.h"
#include "S47Hive.h"
#include "S47PhotoGaze.h" // PHOTO-GAZE-20261203
#include "S47ForcedGlance.h"
#include "S47CaseShot.h"
#include "S47SaroAnchors.h" // ANCHOR-SARO-20261203
#include "S47RoadAnchors.h" // ANCHOR-ROAD-20261203
#include "S47AnchorActs.h"
#include "S47MissedPrints.h" // MISSED-PRINTS-20261205
#include "S47TownAnchors.h" // ANCHOR-TOWN-20261204
#include "../../../../Narrative/Freeform/generated/FreeformEvents.inl"
#include "HAL/IConsoleManager.h"
#include "S47CraftBody.h" // UFO-BODIES-20261203

// Consolidated Etappe 5 constants (feeder arrival includes road/diner; town/farm lights limited once/day; low lights hold 35 game min).
static constexpr double S47LightsWithdrawGameMin = 35.0;
static bool S47FeederLand(const FString& Area){return Area==TEXT("road")||Area==TEXT("diner");}

DEFINE_LOG_CATEGORY_STATIC(LogS47FreeformDirector,Log,All);
namespace
{
 const FS47FreeformDirector::FPhotoClaim* SelectPhotoReturnPlan(
  const TArray<FS47FreeformDirector::FPhotoClaim>& Claims,const FString& Focus,
  TFunctionRef<bool(const FS47FreeformDirector::FPhotoClaim&)> Available)
 {
  const FS47FreeformDirector::FPhotoClaim* First=nullptr;
  for(const auto& C:Claims)
  {
   if(C.ControlPlannedAt<0||C.ControlOriginalId.IsEmpty()||!C.ControlPhotoId.IsEmpty()||!Available(C))continue;
   if(C.Id==Focus)return &C;
   if(!First)First=&C;
  }
  return First;
 }

 // The previous staff bay stays clear after the sedan moves west to x24.6.
 // Retain this existing event anchor, outside the new east-wing garage approach.
 const FVector EmptyCarFoot(27,-.576,9.8);
 const FVector EmptyCarReference=EmptyCarFoot+FVector(0,.9,0);
 FVector ClosePassAt(const FVector& Origin,double Age)
 {
  const double Near=FMath::Clamp(1.-FMath::Abs(Age-30.)/16.,0.,1.);
  return Origin+FVector(Age*2.3,-8.*Near+FMath::Max(0.,Age-48.)*2.,0);
 }
 struct FEvent { FString Id,Family,Action,Finding; int32 Day=1; bool bNight=false;double Duration=60; };
 const TArray<FEvent>& Catalog()
 {
  static const TArray<FEvent> Data=[]
  {
   TArray<FEvent> Out;auto Root=S47J::Read(FreeformEventsJson);
   for(const auto& Value:S47J::Arr(Root,TEXT("events")))
   {const auto O=Value->AsObject();Out.Add({S47J::Str(O,TEXT("id")),S47J::Str(O,TEXT("family")),S47J::Str(O,TEXT("action")),S47TextCritic::Us(S47J::Str(O,TEXT("finding"))),S47J::Int(O,TEXT("day"),1),S47J::Bool(O,TEXT("night")),S47J::Num(O,TEXT("duration"),60)});}
   Out.Add({TEXT("roomlight_return"),TEXT("minor"),TEXT("roomlight"),TEXT("A previously switched-off room light was on at return. The original switch operation and a physical readback are retained; no operator identified."),1,false,180});
   Out.Add({TEXT("feeder_presence"),TEXT("investigation"),TEXT("photo"),TEXT("A figure on film out by the remote feeder on the county road."),2,true,85});
   Out.Add({TEXT("array_presence"),TEXT("investigation"),TEXT("photo"),TEXT("A figure on film by the array service cabinet. The cabinet and the service log are worth a look."),3,true,85});
   return Out;
  }();return Data;
 }
 FString LightStamp(double Clock)
 {
  const int32 Day=FMath::Max(1,int32(FMath::FloorToDouble((Clock-28800.)/86400.))+1);
  const int32 Seconds=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));
  return FString::Printf(TEXT("DAY %d / %02d:%02d:%02d"),Day,Seconds/3600,(Seconds/60)%60,Seconds%60);
 }

 FString LocalNoiseEquipmentHint(const FS47FieldLogger& L,const FS47FreeformSession::FJob* J,const FS47Profile* P)
 {
  FString Text=TEXT("\n")+L.NextAction();
  const bool UnhandledTape=!L.Tapes.IsEmpty()&&!L.Tapes.Last().bCompared;
  if(L.Site<0&&!L.bRecording&&!UnhandledTape&&L.Tapes.Num()<256)
   // BATCH-F-FIX-20261115: the post by the name its sign and the map give it (LOGGER-KISS), not the old SITE A
   Text+=TEXT("\nFor your next new check, try ")+FS47FieldLogger::PostName(0)+TEXT(" on the generator path (marked on your map). Placement starts two hours; sleeping does not supply observations.");
  if(L.bRecording&&!L.Tapes.IsEmpty())
  {
   const auto& T=L.Tapes.Last();Text+=FString::Printf(TEXT("\nEXISTING RECORDING / %.3f MHz. Elapsed interval: %s to %s. Sampled %.0f s; missed %.0f s. Planned finish: %s. This recording is separate from the saved idea; overlap still needs actual SARO acquisition."),T.Frequency,*LightStamp(T.Start),*LightStamp(T.End),T.Seconds,T.GapSeconds,*LightStamp(T.Start+FS47FieldLogger::Window));
  }
  using E=FS47FreeformSession::EJobStage;
  if(J&&P&&!J->bLegacyTrace&&!J->bDuplicateRejected)
  {
   if(J->Stage==E::Chart)return Text+TEXT("\nSARO / Collect the finished recording at the printer. A finished acquisition cannot add new overlap.");
   if(J->Stage==E::New||J->Stage==E::Pointed||J->Stage==E::Integrating)
   {
    Text+=FString::Printf(TEXT("\nSELECTED SARO CARD / %s / %.3f MHz."),*J->Id,P->F);
    if(L.bRecording)
    {
     if(FMath::Abs(L.Frequency-P->F)>.001)return Text+TEXT(" Frequencies differ. Select a matching SARO card if available, or prepare another logger run later; do not retune a deployed logger.");
     return Text+(J->Stage==E::Integrating?TEXT(" Frequencies match. SARO acquisition is running; let both recordings finish, then retrieve the logger."):TEXT(" Frequencies match. Point and tune SARO, then start its recording while the logger runs."));
    }
    if(J->Stage==E::Integrating)return Text+TEXT(" SARO acquisition is already running. Finish this observation; prepare a separate overlapping run when the logger is ready.");
    if(UnhandledTape||L.Site>=0||L.Tapes.Num()>=256)return Text+TEXT(" Handle the existing logger and original as directed above before preparing another run.");
    return Text+TEXT(" At CALIBRATION / REPAIR, tune the returned logger to this card. Place it before starting the SARO recording.");
   }
  }
  return Text+TEXT("\nOPS / DAILY WORK: select an unfinished observation. When none remain, the optional reference check provides a new SARO original.");
 }
 // M7 (B2): what is out there is heard where the player is, not told. A line goes with the sound only within reach and
 // with nothing solid between (a shut door is solid); some only to a player who is outside. Anything else gets the sound alone.
 bool SaysAloud(double Distance,double Range,bool bClear,bool bIndoors,bool bOutsideOnly)
 {return FMath::IsFinite(Distance)&&Distance<=Range&&bClear&&!(bOutsideOnly&&bIndoors);}
 bool PlayerIndoors(const US47Main* M){return M&&M->Freeform&&M->Freeform->Taken&&M->Freeform->Taken->Indoors();}
 // Line of hearing from the player's eye to the place: open, or the first thing in the way is the place itself (the fence it is at).
 bool ClearTo(const US47Main* M,const FVector& At)
 {
  if(!M||!M->Night||!M->Web||!M->Web->GetWorld())return false;
  const FVector Eye=M->Night->GlimpseIn(true).Cam.Pos;
  FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformEventHearing),true);if(M->Player)Params.AddIgnoredActor(M->Player);
  if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(Eye),S47Three::ToUE(At),ECC_Visibility,Params))return true;
  return FVector::Dist(S47Three::ToThree(Hit.ImpactPoint),At)<2.5;
 }
 bool HeardHere(const US47Main* M,const FVector& At,double Range,bool bOutsideOnly)
 {
  if(!M||!M->Player)return false;
  const double Distance=FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(At.X,At.Z));
  return Distance<=Range&&SaysAloud(Distance,Range,ClearTo(M,At),PlayerIndoors(M),bOutsideOnly);
 }
 // Who rings the lights in, and how it is put, by the week: the same words every night for a month were a template (M7).
 FString LightsTip(int32 Week,const FString& Caller,const FString& Place)
 {
  switch(FMath::Clamp(Week,0,3))
  {
   case 0: return FString::Printf(TEXT("%s reports lights low over %s."),*Caller,*Place);
   case 1: return FString::Printf(TEXT("%s says there are lights over %s again, low and slow, for a few minutes now."),*Caller,*Place);
   case 2: return FString::Printf(TEXT("%s calls about lights over %s, and says somebody else on the road saw them too."),*Caller,*Place);
   default: return FString::Printf(TEXT("%s is on the line about %s. Lights, low, and closer to the road than before."),*Caller,*Place);
  }
 }
 FString HourText(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 // The antenna a visit was over: the one in S-03's place in their flight, wherever on the array the flight was put (OrbSite).
 bool OrbDish(const US47Main* M,const FVector& Anchor,FString& OutDish,FVector& OutAt)
 {
  if(!M||!M->Web||M->Web->DishCount()<1)return false;
  const auto& S03=FS47DuskOrb::Stops()[0];
  const FVector2D Want(Anchor.X+S03.X-FS47DuskOrb::HomeX,Anchor.Z+S03.Z-FS47DuskOrb::HomeZ);
  int32 Best=INDEX_NONE;double Near=12;
  for(int32 I=0;I<M->Web->DishCount();++I){const double D=FVector2D::Distance(FVector2D(M->Web->DishX(I),M->Web->DishZ(I)),Want);if(D<Near){Near=D;Best=I;}}
  if(Best==INDEX_NONE)return false;
  const double X=M->Web->DishX(Best),Z=M->Web->DishZ(Best);
  OutDish=M->Web->DishId(Best);OutAt=FVector(X,US47Night::SaroFloorAt(M->Web,X,Z)+1.,Z);
  return !OutDish.IsEmpty();
 }
 // Found by going there: a sound at the thing, what is seen there, and a record another system reads. The orb's goes with the
 // night's records as a burst on the array (FS47Happenings::IsNightFinding, the visitors' case, the night log's instruments);
 // the fence and the gate end in _visit, the visitors' case's own (FS47FreeformCases::LineForFinding).
 void FoundLeft(US47Main* M,const FS47DuskOrb::FLeft& L)
 {
  if(!M||!M->Freeform)return;
  const int32 Day=M->Freeform->Day();
  if(M->Audio)M->Audio->Sfx(L.Kind==TEXT("orb")?TEXT("click"):TEXT("metalTap"),FS47Sound{.Gain=.45f,.At=L.At});
  FString Seen,Key,Record;
  if(L.Kind==TEXT("orb"))
  {
   Seen=FString::Printf(TEXT("The strip recorder in the junction cabinet at %s has a step in it."),*L.Dish);
   Key=FString::Printf(TEXT("array_burst_d%d_%s"),Day,*L.Dish);
   Record=FString::Printf(TEXT("At %s the strip recorder in the junction cabinet at %s stepped up off its noise floor and stayed up until %s. The antennas either side of it stayed flat. Nothing at the cabinet was switched."),*HourText(L.Began),*L.Dish,*HourText(L.Clock));
  }
  else if(L.Kind==TEXT("fence"))
  {
   Seen=TEXT("Two posts of the yard fence lean outward here. The wire between them is rubbed bright.");
   Key=FString::Printf(TEXT("array_fence_d%d_visit"),Day);
   Record=TEXT("Two posts of the yard fence toward the array lean outward, and the wire between them is rubbed bright at about chest height. The ground under it is soft and shows no prints.");
  }
  else if(L.Kind==TEXT("scorch"))
  {
   // SCEN-ARRAYORBS-20261121: the morning after the scenario's first visit with drop-outs, at S-03 (S47ArrayOrbs.h)
   Seen=FString::Printf(TEXT("The insulators on %s's feed are scorched brown. One bolt on the mount has a green sheen."),*L.Dish);
   Key=FString::Printf(TEXT("array_orbs_scorch_d%d"),Day);
   Record=FS47ArrayOrbs::ScorchRecord();
  }
  else if(L.Kind==TEXT("barn"))
  {
   // LOOP-R10B: the barn heard after the farm's lights, and nobody went
   Seen=TEXT("The barn's tin door is bent outward at the bottom. The dirt in front of it is pressed flat.");
   Key=FString::Printf(TEXT("farm_barn_d%d_visit"),Day);
   Record=FString::Printf(TEXT("The lower edge of the Alderete barn's tin door is bent outward, as if pushed from inside, at about knee height. The dirt in front of it is pressed flat in a ring a few yards across. The knock from the barn was heard at %s; nobody went to look."),*HourText(L.Clock));
  }
  else
  {
   Seen=TEXT("The lower rail of the service gate is bowed inward.");
   Key=FString::Printf(TEXT("service_gate_d%d_visit"),Day);
   Record=TEXT("The lower rail of the service gate is bowed inward a hand's width, at about knee height. It was straight on the last round. Scrape marks on the concrete inside the gate.");
  }
  if(M->UI)M->UI->Toast(Seen,6);
  M->Freeform->RecordEvidence(Key,Record);
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: found what the night left: %s %s (%s)"),*L.Kind,*L.Dish,*Key);
 }
 const FEvent* Definition(const FString& Id){return Catalog().FindByPredicate([&](const FEvent& D){return D.Id==Id;});}
 bool Instrument(const FString& Id){const auto* D=Definition(Id);return D && D->Family==TEXT("instrument");}
 FVector ReadVector(const S47J::FObj& O,const TCHAR* Key,const FVector& Default=FVector::ZeroVector)
 {const auto A=S47J::Nums(O,Key);if(A.Num()!=3)return Default;for(double V:A)if(!FMath::IsFinite(V)||FMath::Abs(V)>1e6)return Default;return FVector(A[0],A[1],A[2]);}
}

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

FS47FreeformDirector::FS47FreeformDirector(US47Main* Main):Effects(MakeUnique<FEffects>()),Missions(MakeUnique<FS47Missions>(Main)),M(Main){Effects->M=Main;Random.Initialize(4701986);}
FS47FreeformDirector::~FS47FreeformDirector(){Stop();}
// EVIDENCE-DOSSIER-20261113: a photograph's title never says what the thing is (below, by the table of what is strange enough to pay).
namespace { FString StrangeTitleOf(const FString& G); }
void FS47FreeformDirector::Begin(const S47J::FObj& O)
{
 S47FarmAnchors::ResetSession(); // ANCHOR-FARM-20261203: session start or Continue: the mesa light's act dropped (its gaze line written)
 S47SaroAnchors::ResetSession(); // ANCHOR-SARO-20261203: the same for the station's held visit
 S47RoadAnchors::ResetSession(); // ANCHOR-ROAD-20261203: and the road's (the bend's crossing, the woman in the mirror)
 S47TownAnchors::ResetSession(); // ANCHOR-TOWN-20261204: and the town's (the act up dropped, its gaze line written)
 S47AnchorActs::ResetSession(); // ANCHOR-ACTS-20261204: and the station's and the road's new acts
 S47MissedPrints::ResetSession(); // MISSED-PRINTS-20261205: the prints of missed acts (loaded again below)
 S47CaseShot::ResetSession(); // CASE-SHOT-20261204: a new game or a load: the case's grabs given are forgotten and a grab under way is let go
 S47Gaze::ResetSession(); // GAZE-20261203: session start or Continue after anchor resets: no pre-load gaze records leak into the new session
 Stop();if(Missions)Missions->Begin(S47J::Obj(O,TEXT("missions"))); // MISSION-ALDERETE-20261115
 S47LightAct::Load(S47J::Obj(O,TEXT("lightAct"))); // LIGHTS-ONE-20261203 (optional: an older save has none)
 S47SaroAnchors::Load(S47J::Obj(O,TEXT("saroAnchors"))); // ANCHOR-SARO-20261203 (optional: an older save has none)
 S47TownAnchors::Load(S47J::Obj(O,TEXT("townAnchors"))); // ANCHOR-TOWN-20261204 (optional: an older save has none)
 S47AnchorActs::Load(S47J::Obj(O,TEXT("anchorActs"))); // ANCHOR-ACTS-20261204 (optional: an older save has none)
 S47Crosstalk::NightCapsLoad(S47J::Obj(O,TEXT("capsOut"))); S47GateLight::Load(S47J::Obj(O,TEXT("capsGate"))); // N-48 (s47.save.NightCaps; optional: an older save has none)
 S47MissedPrints::Load(S47J::Obj(O,TEXT("missedPrints"))); // MISSED-PRINTS-20261205 (optional: an older save has none)
 S47ForcedGlance::Load(S47J::Obj(O,TEXT("forcedGlance"))); // FORCED-GLANCE-20261203: the week it was given (optional: an older save has none)
 DuskOrb.Begin(S47J::Obj(O,TEXT("duskOrb")));AOrbs.Load(S47J::Obj(O,TEXT("arrayOrbs")));bAOrbsVisit=bAOrbsWasOut=bAOrbsTruck=bAOrbsTold=bAOrbsPass=bSpineOverTruck=bSpinePickSaid=false;SpineIncident.Empty();AOrbsDrop=AOrbsLights=0;AOrbsCallTry=AOrbsPassTry=AOrbsOwedTry=0;AOrbsTriesNight=AOrbsTries=0;AOrbsVisitClock=-1; // (SCEN-ARRAYORBS-20261121: optional, an older save has none)
bCarLight=bCarTaken=false;CarStage=0;CarLightClock=-1;LightsShownClock=-1;bLightsWithdrew=false;bForcedEvent=bFeltForced=bOwedArray=bOwedFeeder=bLureLights=false;bPeakAct=bPeakLights=bPeakNext=false;PeakGround=FVector::ZeroVector;SkyLeft=0;ReactiveRoom.Empty();ReactiveSerial=0;ReactiveAge=ReactiveOffClock=ReactiveOnClock=0;bReactiveLeft=bReactiveApplied=bReactiveInspected=false;bEnabled=true;bEffectsApplied=false;bEveningTold=false;EveningSeenAt=-1;Event.Empty();PhotoId.Empty();PlaceId.Empty();NextPlace.Empty();bTracePlaced=false;Scene=TEXT("saro");DangerNight=DangerCount=SlotNight=PeekNight=0;PointNight=PointCount=0;Stage=Variant=SeenDay=MinorLeft=MinorBudget=InvestLeft=ThreatRollDay=MajorRollDay=LastThreatDay=0;LastMajorDay=-3;
 MysteryRollDay=PendingMysteryNight=MysterySeen=0;MysteryClue=-1;MysteryAfter=MysteryClearAt=MysteryAge=0;
 BarnHeardAt=-1;BarnDoorAt=FVector::ZeroVector;bBarnMet=false;ServiceDoorDay=0;ServiceDoorPrev=-1; // LOOP-R10B
 PendingThreatNight=PendingMajorNight=LightRollDay=PendingLightNight=0;LightAfter=0;bLightOwed=false;ObserverRollDay=PendingObserverNight=SiteRollDay=PendingSiteNight=0;bSiteFeederOnly=false;SiteCheckAt=0;IncidentSerial=0;IncidentId.Empty();TaggedShot.Empty();PendingOrdShot.Empty();PendingOrds.Reset();TaggedQuality=0;Claims.Reset();DarkShots.Reset();PhotoControlFocus.Empty();FieldObservations.Reset();
 Age=ActiveTime=0;NextAt=90;RestUntil=SoundAt=0;ReportWitnessed.Empty();bWasFirstShift=false;LastPhotoAt=-10;LastDays.Reset();bSeen=bPhoto=bControlled=bCompared=false;Anchor=FVector::ZeroVector;Random.Initialize(M && M->Flow && !M->Flow->bDevRun ? int32(FDateTime::UtcNow().GetTicks() ^ FPlatformTime::Cycles64()) : 4701986);
 if(O)
 {
  if(S47J::Num(O,TEXT("v"))!=1){bEnabled=false;return;}
  Event=S47J::Str(O,TEXT("event"));if(!Event.IsEmpty()&&!Definition(Event)){bEnabled=false;return;}
  // A light under way does not come back with a Continue: the car does, and whatever was seen stands.
  bCarLight=Event==TEXT("empty_car")&&S47J::Bool(O,TEXT("carLight"));CarLightClock=bCarLight?S47J::Num(O,TEXT("carLightClock"),-1):-1;CarStage=CarLightClock>=0?2:0;
  IncidentSerial=FMath::Clamp(S47J::Int(O,TEXT("incidentSerial")),0,1000000000);
  IncidentId=S47J::Str(O,TEXT("incidentId"));
  SpineIncident=S47J::Str(O,TEXT("spineIncident")).Left(120);bSpineOverTruck=!SpineIncident.IsEmpty()&&S47J::Bool(O,TEXT("spineTruck")); // TOM-1127-22 (optional)
  PhotoControlFocus=S47J::Str(O,TEXT("photoControlFocus")).Left(200);
  for(const auto& V:S47J::Arr(O,TEXT("photoDark"))){FString Id;if(V.IsValid()&&V->TryGetString(Id)&&!Id.IsEmpty()&&DarkShots.Num()<MostDark)DarkShots.AddUnique(Id.Left(80));}
  for(const auto& V:S47J::Arr(O,TEXT("photoClaims")))
  {
   const S47J::FObj* C=nullptr;if(!V.IsValid()||!V->TryGetObject(C)||!C)continue;
   FPhotoClaim P;P.Id=S47J::Str(*C,TEXT("id"));P.PhotoId=S47J::Str(*C,TEXT("photo"));P.Title=S47J::Str(*C,TEXT("title"));P.bPaid=S47J::Bool(*C,TEXT("paid"));
   P.Quality=S47J::Num(*C,TEXT("quality"));P.Reward=PhotoReward(P.Id,P.Quality);P.bClose=S47J::Bool(*C,TEXT("close"));P.bHot=S47J::Bool(*C,TEXT("hot"));
   P.SourceId=S47J::Str(*C,TEXT("src")).Left(FS47FieldSources::MaxIdLen); // FIELD-SOURCES-20261114 trinn 1 (absent: none)
   P.Reward=ClaimReward(P); // trinn 3: at a source, flat
   // EVIDENCE-DOSSIER-20261113: a claim from before, titled by what it was ("grey visitor", "Nordic figure"): by what it looked like.
   if(P.Id.StartsWith(TEXT("strange."))&&S47Marginalia::NamesKind(P.Title)){FString Group=P.Id.Mid(8);int32 GroupEnd=INDEX_NONE;if(Group.FindChar(TEXT('.'),GroupEnd))Group.LeftInline(GroupEnd);P.Title=StrangeTitleOf(Group);}
   P.LocalNoiseOriginalId=S47J::Str(*C,TEXT("localNoiseOriginal")).Left(128);P.LocalNoisePlannedAt=S47J::Num(*C,TEXT("localNoisePlannedAt"),-1);
   if(!FMath::IsFinite(P.LocalNoisePlannedAt)||P.LocalNoisePlannedAt<0||P.LocalNoiseOriginalId.IsEmpty()){P.LocalNoisePlannedAt=-1;P.LocalNoiseOriginalId.Empty();}
   P.ControlOriginalId=S47J::Str(*C,TEXT("controlOriginal"));P.ControlPhotoId=S47J::Str(*C,TEXT("controlPhoto"));P.ControlPlannedAt=S47J::Num(*C,TEXT("controlPlannedAt"),-1);
   if(!FMath::IsFinite(P.ControlPlannedAt)||P.ControlPlannedAt<0||P.ControlOriginalId.IsEmpty()){P.ControlPlannedAt=-1;P.ControlOriginalId.Empty();P.ControlPhotoId.Empty();}
   if(P.Id.IsEmpty()||P.PhotoId.IsEmpty()||!FMath::IsFinite(P.Quality)||P.Quality<.025||P.Quality>1||Claims.ContainsByPredicate([&](const FPhotoClaim& Q){return Q.Id==P.Id;}))continue;
   Claims.Add(P);
  }
  for(const auto& V:S47J::Arr(O,TEXT("observations")))
  {
   const S47J::FObj* Entry=nullptr;FS47FreeformObservation Observation;
   if(V.IsValid()&&V->TryGetObject(Entry)&&Entry&&FS47FreeformObservation::Read(*Entry,Observation)&&!FieldObservations.ContainsByPredicate([&](const FS47FreeformObservation& P){return P.Id==Observation.Id;}))FieldObservations.Add(Observation);
  }
  LightPlace=S47J::Str(O,TEXT("lightPlace"));ReportWitnessed=S47J::Str(O,TEXT("reportSeen")).Left(64);PlaceId=S47J::Str(O,TEXT("place")).Left(64);PhotoId=S47J::Str(O,TEXT("photo"));Scene=S47J::Str(O,TEXT("scene"),TEXT("saro"));Stage=FMath::Clamp(S47J::Int(O,TEXT("stage")),0,3);Variant=FMath::Clamp(S47J::Int(O,TEXT("variant")),0,2);
  // Older saves have none of these: no pot until the next day, no finding owed.
  SkyLeft=FMath::Clamp(S47J::Int(O,TEXT("skyLeft")),0,1);bOwedArray=S47J::Bool(O,TEXT("owedArray"));bOwedFeeder=S47J::Bool(O,TEXT("owedFeeder"));bLureLights=S47J::Bool(O,TEXT("lureLights"));bForcedEvent=S47J::Bool(O,TEXT("forced"));bFeltForced=S47J::Bool(O,TEXT("feltForced")); // FELT-EVENTS-20261204 (old saves: false)
  SeenDay=S47J::Int(O,TEXT("seenDay"));DangerNight=FMath::Max(0,S47J::Int(O,TEXT("dangerNight")));DangerCount=FMath::Max(0,S47J::Int(O,TEXT("danger")));SlotNight=FMath::Max(0,S47J::Int(O,TEXT("slotNight")));PeekNight=FMath::Max(0,S47J::Int(O,TEXT("peekNight")));PointNight=FMath::Max(0,S47J::Int(O,TEXT("pointNight")));PointCount=FMath::Clamp(S47J::Int(O,TEXT("pointOut")),0,9);MinorLeft=FMath::Clamp(S47J::Int(O,TEXT("minorLeft")),0,4);MinorBudget=FMath::Clamp(S47J::Int(O,TEXT("minorBudget"),MinorLeft),MinorLeft,4);InvestLeft=FMath::Clamp(S47J::Int(O,TEXT("investLeft")),0,2);ThreatRollDay=S47J::Int(O,TEXT("threatRollDay"));MajorRollDay=S47J::Int(O,TEXT("majorRollDay"));LastThreatDay=S47J::Int(O,TEXT("lastThreatDay"));LastMajorDay=S47J::Int(O,TEXT("lastMajorDay"),-3);
  // Old saves know that a roll was spent, but not whether an unavailable
  // event was chosen. Never reroll it or invent a pending event on migration.
  PendingThreatNight=FMath::Max(0,S47J::Int(O,TEXT("pendingThreatNight")));
  LightRollDay=FMath::Max(0,S47J::Int(O,TEXT("lightRollDay")));PendingLightNight=FMath::Max(0,S47J::Int(O,TEXT("pendingLightNight")));
  // An older save has no hour for them: they come as soon as they can, as before.
  LightAfter=FMath::Clamp(S47J::Num(O,TEXT("lightAfter")),0.,26.5);
  bLightOwed=S47J::Bool(O,TEXT("lightOwed")); // FELT-WEEK1-20261114: older saves owe none
  // Older saves: a night not yet drawn, nothing waiting.
  ObserverRollDay=FMath::Max(0,S47J::Int(O,TEXT("observerRollDay")));PendingObserverNight=FMath::Max(0,S47J::Int(O,TEXT("pendingObserverNight")));
  SiteRollDay=FMath::Max(0,S47J::Int(O,TEXT("siteRollDay")));PendingSiteNight=FMath::Max(0,S47J::Int(O,TEXT("pendingSiteNight")));
  bSiteFeederOnly=S47J::Bool(O,TEXT("siteFeederOnly")); // TOM-0112-20261201: older saves, either place as before
  PendingMajorNight=FMath::Max(0,S47J::Int(O,TEXT("pendingMajorNight")));
  // LOOP-R10B: older saves have neither: no barn waited on, no service door left open by the night.
  if(const auto W=S47J::Obj(O,TEXT("barnWatch")))
  {
   const double C=S47J::Num(W,TEXT("clock"),-1);const FVector At=ReadVector(W,TEXT("at"));
   if(FMath::IsFinite(C)&&C>=0&&C<3153600000.&&!At.ContainsNaN()){BarnHeardAt=C;BarnDoorAt=At;bBarnMet=S47J::Bool(W,TEXT("met"));}
  }
  ServiceDoorDay=FMath::Max(0,S47J::Int(O,TEXT("serviceDoorDay")));ServiceDoorPrev=ServiceDoorDay>0?FMath::Max(-1,S47J::Int(O,TEXT("serviceDoorPrev"),-1)):-1;
  // Older saves have none: a mystery still to come, nothing waiting.
  if(const auto Y=S47J::Obj(O,TEXT("mystery")))
  {
   const auto Finite=[&Y](const TCHAR* K,double Max){const double V=S47J::Num(Y,K);return FMath::IsFinite(V)?FMath::Clamp(V,0.,Max):0.;};
   MysteryRollDay=FMath::Max(0,S47J::Int(Y,TEXT("rollDay")));PendingMysteryNight=FMath::Max(0,S47J::Int(Y,TEXT("pendingNight")));
   MysterySeen=FMath::Clamp(S47J::Int(Y,TEXT("seen")),0,(1<<FS47FreeformCases::ClueCount)-1);MysteryClue=FMath::Clamp(S47J::Int(Y,TEXT("clue"),-1),-1,FS47FreeformCases::ClueCount-1);
   MysteryAfter=Finite(TEXT("after"),26.5);MysteryClearAt=Finite(TEXT("clearAt"),3153600000.);MysteryAge=Finite(TEXT("age"),MysteryNoticeSeconds);
  }
  if(PendingThreatNight!=ThreatRollDay||Event==TEXT("service_presence"))PendingThreatNight=0;
  if(PendingMajorNight!=MajorRollDay||Event==TEXT("close_pass"))PendingMajorNight=0;
  auto Time=[&](const TCHAR* K,double Max=1e9){const double V=S47J::Num(O,K);return FMath::IsFinite(V)?FMath::Clamp(V,0.,Max):0.;};
  Age=Time(TEXT("age"),1000);ActiveTime=Time(TEXT("activeTime"));NextAt=Time(TEXT("nextAt"));RestUntil=Time(TEXT("restUntil"));SoundAt=Time(TEXT("soundAt"));
  // Logical event effects and native presentation have different lifetimes.
  // An older v1 save with elapsed time has already applied its one-shot effects.
  bEffectsApplied=S47J::Bool(O,TEXT("effectsApplied"),Age>0||Stage>0);
  bSeen=S47J::Bool(O,TEXT("seen"));bPhoto=S47J::Bool(O,TEXT("photographed"));bControlled=S47J::Bool(O,TEXT("controlled"));bCompared=S47J::Bool(O,TEXT("compared"));Anchor=ReadVector(O,TEXT("anchor"));
  bPeakAct=S47J::Bool(O,TEXT("peak"));bPeakLights=bPeakAct&&S47J::Bool(O,TEXT("peakLights"));PeakGround=ReadVector(O,TEXT("peakGround")); // PEAK-COMES-20261204 (optional: an older save has none)
  Random.Initialize(S47J::Int(O,TEXT("random"),4701986));
  if(const auto H=S47J::Obj(O,TEXT("history")))for(const auto& Pair:H->Values)
  {
   const FString Key(*Pair.Key);double SavedDay=0;
   if(Definition(Key)&&Pair.Value.IsValid()&&Pair.Value->TryGetNumber(SavedDay)&&FMath::IsFinite(SavedDay))
    LastDays.Add(Key,int32(FMath::Clamp(SavedDay,0.,1000000.)));
  }
  if(const auto R=S47J::Obj(O,TEXT("reactiveLight")))
  {
   ReactiveRoom=S47J::Str(R,TEXT("room"));
   if(ReactiveRoom!=TEXT("control")&&ReactiveRoom!=TEXT("corridor")&&ReactiveRoom!=TEXT("records")&&ReactiveRoom!=TEXT("office"))ReactiveRoom.Empty();
   auto Value=[&](const TCHAR* Key,double Max){const double N=S47J::Num(R,Key);return FMath::IsFinite(N)?FMath::Clamp(N,0.,Max):0.;};
   ReactiveSerial=int32(Value(TEXT("serial"),1000000000.));ReactiveAge=Value(TEXT("age"),1e9);ReactiveOffClock=Value(TEXT("offClock"),3153600000.);ReactiveOnClock=Value(TEXT("onClock"),3153600000.);
   bReactiveLeft=S47J::Bool(R,TEXT("left"));bReactiveApplied=S47J::Bool(R,TEXT("applied"));bReactiveInspected=S47J::Bool(R,TEXT("inspected"));
   if(ReactiveSerial<=0)ReactiveRoom.Empty();
  }
  GroupRestore=S47J::Clone(S47J::Obj(O,TEXT("group")));
 }
 // References follow the corrected authored bay and the actual remote feeder;
 // these are incident locations, not survey measurements inferred from a log.
 if(Event==TEXT("empty_car"))Anchor=EmptyCarReference;
 if(Event==TEXT("feeder_fault")&&M&&M->Freeform&&M->Freeform->Field)Anchor=M->Freeform->Field->InteractionPoint(TEXT("ff:feeder"));
 if(!Event.IsEmpty()&&IncidentId.IsEmpty()){IncidentSerial=FMath::Max(1,IncidentSerial);IncidentId=FString::Printf(TEXT("%s.legacy.%d"),*Event,IncidentSerial);}
 bApplied=false;bChoiceStored=!Event.IsEmpty();
 if(M&&M->Freeform)ExpireNightChoices(M->Freeform->Day(),Night());
 if(M&&M->SkyVisitors)M->SkyVisitors->BeginFreeform(S47J::Obj(O,TEXT("highSky")));
}
void FS47FreeformDirector::TestHush(bool bOn)
{
 bTestHush=bOn;
 if(bOn)
 {
  FS47FieldTicker::CancelForTest();
  FS47HiveFieldManifest::CancelForTest();
 }
}
void FS47FreeformDirector::Stop()
{
 bEnabled=bApplied=false;GroupRestore.Reset();
 FS47FieldTicker::CancelForTest();
 FS47HiveFieldManifest::CancelForTest();
 ResetFelt(); // FELT-EVENTS-20261204 (REVIEW F3)
 if(IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M)||M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed))return;
 if(IsValid(M)&&M->SkyVisitors)M->SkyVisitors->StopFreeform();
 if(Missions)Missions->Stop();
 if(!Effects||!Effects->CanTouchWorld())return;
 Effects->Hide();
 auto Live=[](const UObject* O){return IsValid(O)&&!O->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);};
 if(Live(M->Audio.Get())){M->Audio->Stop(TEXT("freeformEvent"));M->Audio->HoldRoomTone(1);}
 if(Live(M->Night.Get())&&M->Night->Glimpses)M->Night->Glimpses->DevClear();
}
S47J::FObj FS47FreeformDirector::Save()const
{
 auto O=S47J::New();S47J::Set(O,TEXT("duskOrb"),DuskOrb.Save());
 if(const S47J::FObj A=AOrbs.Save();A.IsValid()&&A->Values.Num()>0)S47J::Set(O,TEXT("arrayOrbs"),A); // SCEN-ARRAYORBS-20261121
if(Missions)S47J::Set(O,TEXT("missions"),Missions->Save());if(M&&M->SkyVisitors)S47J::Set(O,TEXT("highSky"),M->SkyVisitors->SaveFreeform());S47J::Set(O,TEXT("v"),1);if(!LightPlace.IsEmpty())S47J::Set(O,TEXT("lightPlace"),LightPlace);if(!ReportWitnessed.IsEmpty())S47J::Set(O,TEXT("reportSeen"),ReportWitnessed);if(!PlaceId.IsEmpty())S47J::Set(O,TEXT("place"),PlaceId);S47J::Set(O,TEXT("event"),Event);S47J::Set(O,TEXT("photo"),PhotoId);S47J::Set(O,TEXT("scene"),Scene);S47J::Set(O,TEXT("stage"),Stage);S47J::Set(O,TEXT("variant"),Variant);
 S47J::Set(O,TEXT("seenDay"),SeenDay);if(DangerNight>0){S47J::Set(O,TEXT("dangerNight"),DangerNight);S47J::Set(O,TEXT("danger"),DangerCount);}if(SlotNight>0)S47J::Set(O,TEXT("slotNight"),SlotNight);if(PeekNight>0)S47J::Set(O,TEXT("peekNight"),PeekNight);if(PointNight>0){S47J::Set(O,TEXT("pointNight"),PointNight);S47J::Set(O,TEXT("pointOut"),PointCount);}S47J::Set(O,TEXT("minorLeft"),MinorLeft);S47J::Set(O,TEXT("minorBudget"),MinorBudget);S47J::Set(O,TEXT("investLeft"),InvestLeft);S47J::Set(O,TEXT("threatRollDay"),ThreatRollDay);S47J::Set(O,TEXT("majorRollDay"),MajorRollDay);S47J::Set(O,TEXT("lastThreatDay"),LastThreatDay);S47J::Set(O,TEXT("lastMajorDay"),LastMajorDay);
 S47J::Set(O,TEXT("lightRollDay"),LightRollDay);S47J::Set(O,TEXT("pendingLightNight"),PendingLightNight);if(LightAfter>0)S47J::Set(O,TEXT("lightAfter"),LightAfter);if(bLightOwed)S47J::Set(O,TEXT("lightOwed"),true);if(ObserverRollDay>0)S47J::Set(O,TEXT("observerRollDay"),ObserverRollDay);if(PendingObserverNight>0)S47J::Set(O,TEXT("pendingObserverNight"),PendingObserverNight);if(SiteRollDay>0)S47J::Set(O,TEXT("siteRollDay"),SiteRollDay);if(PendingSiteNight>0)S47J::Set(O,TEXT("pendingSiteNight"),PendingSiteNight);if(PendingSiteNight>0&&bSiteFeederOnly)S47J::Set(O,TEXT("siteFeederOnly"),true);S47J::Set(O,TEXT("pendingThreatNight"),PendingThreatNight);S47J::Set(O,TEXT("pendingMajorNight"),PendingMajorNight);
 if(bCarLight){S47J::Set(O,TEXT("carLight"),true);if(CarLightClock>=0)S47J::Set(O,TEXT("carLightClock"),CarLightClock);}
 if(BarnHeardAt>=0){auto W=S47J::New();S47J::Set(W,TEXT("clock"),BarnHeardAt);S47J::Set(W,TEXT("at"),TArray<double>{BarnDoorAt.X,BarnDoorAt.Y,BarnDoorAt.Z});if(bBarnMet)S47J::Set(W,TEXT("met"),true);S47J::Set(O,TEXT("barnWatch"),W);} // LOOP-R10B
 if(ServiceDoorDay>0){S47J::Set(O,TEXT("serviceDoorDay"),ServiceDoorDay);S47J::Set(O,TEXT("serviceDoorPrev"),ServiceDoorPrev);}
 if(SkyLeft>0)S47J::Set(O,TEXT("skyLeft"),SkyLeft);if(bOwedArray)S47J::Set(O,TEXT("owedArray"),true);if(bOwedFeeder)S47J::Set(O,TEXT("owedFeeder"),true);if(bLureLights)S47J::Set(O,TEXT("lureLights"),true);if(bForcedEvent)S47J::Set(O,TEXT("forced"),true);if(bFeltForced)S47J::Set(O,TEXT("feltForced"),true);
 if(MysteryRollDay>0)
 {
  auto Y=S47J::New();S47J::Set(Y,TEXT("rollDay"),MysteryRollDay);S47J::Set(Y,TEXT("pendingNight"),PendingMysteryNight);S47J::Set(Y,TEXT("seen"),MysterySeen);S47J::Set(Y,TEXT("clue"),MysteryClue);
  S47J::Set(Y,TEXT("after"),MysteryAfter);S47J::Set(Y,TEXT("clearAt"),MysteryClearAt);S47J::Set(Y,TEXT("age"),MysteryAge);S47J::Set(O,TEXT("mystery"),Y);
 }
 S47J::Set(O,TEXT("age"),Age);S47J::Set(O,TEXT("activeTime"),ActiveTime);S47J::Set(O,TEXT("nextAt"),NextAt);S47J::Set(O,TEXT("restUntil"),RestUntil);S47J::Set(O,TEXT("soundAt"),SoundAt);S47J::Set(O,TEXT("random"),Random.GetCurrentSeed());
 S47J::Set(O,TEXT("effectsApplied"),bEffectsApplied);
 if(const S47J::FObj LightAct=S47LightAct::Save();LightAct.IsValid())S47J::Set(O,TEXT("lightAct"),LightAct); // LIGHTS-ONE-20261203
 if(const S47J::FObj SaroUse=S47SaroAnchors::Save();SaroUse.IsValid())S47J::Set(O,TEXT("saroAnchors"),SaroUse); // ANCHOR-SARO-20261203: the nights each station anchor was used
 if(const S47J::FObj TownUse=S47TownAnchors::Save();TownUse.IsValid())S47J::Set(O,TEXT("townAnchors"),TownUse); // ANCHOR-TOWN-20261204: the nights each town anchor was used
 if(const S47J::FObj ActsUse=S47AnchorActs::Save();ActsUse.IsValid())S47J::Set(O,TEXT("anchorActs"),ActsUse); // ANCHOR-ACTS-20261204: the nights each station or road act was used
 if(const S47J::FObj CapsOut=S47Crosstalk::NightCapsSave();CapsOut.IsValid())S47J::Set(O,TEXT("capsOut"),CapsOut); // N-48 (s47.save.NightCaps): tonight's out-there bursts heard
 if(const S47J::FObj CapsGate=S47GateLight::Save();CapsGate.IsValid())S47J::Set(O,TEXT("capsGate"),CapsGate); // N-48: the gate light's nights given
 if(const S47J::FObj Missed=S47MissedPrints::Save();Missed.IsValid())S47J::Set(O,TEXT("missedPrints"),Missed); // MISSED-PRINTS-20261205: the prints standing now
 if(const S47J::FObj Forced=S47ForcedGlance::Save();Forced.IsValid())S47J::Set(O,TEXT("forcedGlance"),Forced); // FORCED-GLANCE-20261203: this week's glance given
 S47J::Set(O,TEXT("seen"),bSeen);S47J::Set(O,TEXT("photographed"),bPhoto);S47J::Set(O,TEXT("controlled"),bControlled);S47J::Set(O,TEXT("compared"),bCompared);S47J::Set(O,TEXT("anchor"),TArray<double>{Anchor.X,Anchor.Y,Anchor.Z});
 if(bPeakAct){S47J::Set(O,TEXT("peak"),true);if(bPeakLights){S47J::Set(O,TEXT("peakLights"),true);S47J::Set(O,TEXT("peakGround"),TArray<double>{PeakGround.X,PeakGround.Y,PeakGround.Z});}} // PEAK-COMES-20261204
 S47J::Set(O,TEXT("incidentSerial"),IncidentSerial);S47J::Set(O,TEXT("incidentId"),IncidentId);
 if(!SpineIncident.IsEmpty()){S47J::Set(O,TEXT("spineIncident"),SpineIncident);if(bSpineOverTruck)S47J::Set(O,TEXT("spineTruck"),true);} // TOM-1127-22 (s47.spine.Weeks24b)
 TArray<TSharedPtr<FJsonValue>> PaidPhotos;
 for(const auto& P:Claims){auto C=S47J::New();S47J::Set(C,TEXT("id"),P.Id);S47J::Set(C,TEXT("photo"),P.PhotoId);S47J::Set(C,TEXT("title"),P.Title);S47J::Set(C,TEXT("quality"),P.Quality);S47J::Set(C,TEXT("paid"),P.bPaid);if(!P.SourceId.IsEmpty())S47J::Set(C,TEXT("src"),P.SourceId);if(P.bClose)S47J::Set(C,TEXT("close"),true);if(P.bHot)S47J::Set(C,TEXT("hot"),true);if(P.LocalNoisePlannedAt>=0&&!P.LocalNoiseOriginalId.IsEmpty()){S47J::Set(C,TEXT("localNoiseOriginal"),P.LocalNoiseOriginalId);S47J::Set(C,TEXT("localNoisePlannedAt"),P.LocalNoisePlannedAt);}if(P.ControlPlannedAt>=0&&!P.ControlOriginalId.IsEmpty()){S47J::Set(C,TEXT("controlOriginal"),P.ControlOriginalId);S47J::Set(C,TEXT("controlPlannedAt"),P.ControlPlannedAt);if(!P.ControlPhotoId.IsEmpty())S47J::Set(C,TEXT("controlPhoto"),P.ControlPhotoId);}PaidPhotos.Add(MakeShared<FJsonValueObject>(C));}
 O->SetArrayField(TEXT("photoClaims"),PaidPhotos);
 if(DarkShots.Num()){TArray<TSharedPtr<FJsonValue>> Dark;for(const FString& Id:DarkShots)Dark.Add(MakeShared<FJsonValueString>(Id));O->SetArrayField(TEXT("photoDark"),Dark);}
 if(!PhotoControlFocus.IsEmpty())S47J::Set(O,TEXT("photoControlFocus"),PhotoControlFocus);
 TArray<TSharedPtr<FJsonValue>> Observed;
 for(const auto& P:FieldObservations)Observed.Add(MakeShared<FJsonValueObject>(P.Save()));
 O->SetArrayField(TEXT("observations"),Observed);
 auto H=S47J::New();for(const auto& Pair:LastDays)S47J::Set(H,*Pair.Key,Pair.Value);S47J::Set(O,TEXT("history"),H);
 auto R=S47J::New();S47J::Set(R,TEXT("room"),ReactiveRoom);S47J::Set(R,TEXT("serial"),ReactiveSerial);S47J::Set(R,TEXT("age"),ReactiveAge);S47J::Set(R,TEXT("offClock"),ReactiveOffClock);S47J::Set(R,TEXT("onClock"),ReactiveOnClock);S47J::Set(R,TEXT("left"),bReactiveLeft);S47J::Set(R,TEXT("applied"),bReactiveApplied);S47J::Set(R,TEXT("inspected"),bReactiveInspected);S47J::Set(O,TEXT("reactiveLight"),R);
 if(GroupRestore)S47J::Set(O,TEXT("group"),GroupRestore);else if(M&&M->Night&&M->Night->Glimpses)S47J::Set(O,TEXT("group"),M->Night->Glimpses->SaveControlled());
 return O;
}
bool FS47FreeformDirector::Busy()const{return bEnabled&&!Event.IsEmpty();}
bool FS47FreeformDirector::HoldsPlayerElsewhere()const
{
 if(M&&M->HighwayUfo&&M->HighwayUfo->Busy())return true;
 if(M&&M->Freeform&&((M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Freeform->FarmSite&&M->Freeform->FarmSite->VisitWantsGround())))return true;
 return FS47WeekCase::Holds(M);
}
bool FS47FreeformDirector::OwnDramatic()const
{
 if(!Busy())return false;
 // Innocent background goes on (OPPDRAG_ALDERETE.md): what is on the receiver, a fault in the equipment, a small hint.
 return !Instrument(Event)&&!S47SmallHints::Is(Event)&&Event!=TEXT("s03_failure")&&Event!=TEXT("feeder_fault")&&Event!=TEXT("unsigned_telex");
}
bool FS47FreeformDirector::OtherDramatic()const{return HoldsPlayerElsewhere()||OwnDramatic();}
static bool PlaceOrAnchorDistanceM(const FString& Ground,const FVector2D& AnchorXZ,const FString& Here,const FVector2D& PlayerXZ,bool bHasPlace,const FVector2D& PlaceRoadXZ,double& OutM)
{
 OutM=0;
 double AX=0,AZ=0,PX=0,PZ=0;
 const bool bPlayerRoad=S47OpenLand::RoadOf(Here,PlayerXZ.X,PlayerXZ.Y,PX,PZ);
 bool bKnown=false;
 double MinM=TNumericLimits<double>::Max();
 if(S47OpenLand::RoadOf(Ground,AnchorXZ.X,AnchorXZ.Y,AX,AZ)&&bPlayerRoad)
 {
  MinM=FMath::Min(MinM,FVector2D::Distance(FVector2D(AX,AZ),FVector2D(PX,PZ)));
  bKnown=true;
 }
 else if(Ground==Here)
 {
  MinM=FMath::Min(MinM,FVector2D::Distance(AnchorXZ,PlayerXZ));
  bKnown=true;
 }
 if(bHasPlace&&bPlayerRoad)
 {
  MinM=FMath::Min(MinM,FVector2D::Distance(PlaceRoadXZ,FVector2D(PX,PZ)));
  bKnown=true;
 }
 if(!bKnown)return false;
 OutM=MinM;
 return true;
}
static bool DuskOrbPastDawn(bool bForced,double VisitClock,double NowClock)
{
 if(bForced)return false;
 const double H=FMath::Fmod(FMath::Max(0.,NowClock),86400.)/3600.;
 if(H>=6.5&&H<18.0)return true;
 return VisitClock>=0.&&NowClock-VisitClock>6.*3600.;
}
bool FS47FreeformDirector::EventDistance(double& OutM)const
{
 OutM=0;if(!M||!M->Player||!M->Web||!M->Freeform)return false;
 // The anchor's own ground: the place's area when it was given one from the list; the orb's is always SARO's array (SaroFloorAt).
 FString Ground=Scene;
 const FS47EventPlace* Place=nullptr;
 if(Event==TEXT("dusk_orb"))Ground=TEXT("saro");
 else if(!PlaceId.IsEmpty()&&M->Freeform->EventPlaces)
 {
  Place=M->Freeform->EventPlaces->Find(PlaceId);
  if(Place)Ground=FS47EventPlaces::AreaOf(*Place);
 }
 const FString Here=M->Web->Area();const FVector PlayerPos=M->Player->Pos;
 return PlaceOrAnchorDistanceM(Ground,FVector2D(Anchor.X,Anchor.Z),Here,FVector2D(PlayerPos.X,PlayerPos.Z),Place!=nullptr,Place?FVector2D(Place->X,Place->Z):FVector2D::ZeroVector,OutM);
}
bool FS47FreeformDirector::OtherDramaticHere()const
{
 const bool bHeld=HoldsPlayerElsewhere()||(S47NightTally::Busy()&&!OwnDramatic()),bOwn=!bHeld&&OwnDramatic();
 double D=0;const bool bKnown=bOwn&&EventDistance(D);
 return S47Mission::EventHoldsScene(bHeld,bOwn,bKnown,D);
}
TArray<TPair<FString,bool>> FS47FreeformDirector::MissionRows()const{return bEnabled&&Missions?Missions->Rows():TArray<TPair<FString,bool>>();}
FString FS47FreeformDirector::MissionGives()const{return bEnabled&&Missions?Missions->Gives():FString();}
bool FS47FreeformDirector::MissionMark(double& X,double& Z,FString& Text)const{return bEnabled&&Missions&&Missions->Mark(X,Z,Text);}
bool FS47FreeformDirector::MissionFollowed(const FString& Target,double BearingClock)const{return bEnabled&&Missions&&Missions->Followed(Target,BearingClock);}
bool FS47FreeformDirector::MissionCircle(double& X,double& Z,double& R,FString& Label,bool& bChecked)const{return bEnabled&&Missions&&Missions->Circle(X,Z,R,Label,bChecked);}
TArray<FString> FS47FreeformDirector::MissionPlaces(int32 Night)const{return bEnabled&&Missions?Missions->HeldPlaces(Night):TArray<FString>();}
void FS47FreeformDirector::MissionExposure(bool bOn){if(Missions)Missions->Exposure(bOn);}
bool FS47FreeformDirector::LeavesSkyFree()const
{
 if(!Busy())return true;
 if(Instrument(Event)||S47SmallHints::Is(Event))return true;
 if(Event==TEXT("empty_car"))return !(bCarLight&&CarStage==1);
 return Event==TEXT("s03_failure")||Event==TEXT("feeder_fault")||Event==TEXT("landing_trace")||Event==TEXT("unsigned_telex")||Event==TEXT("roomlight_return");
}
int32 FS47FreeformDirector::CoolFor(const FString& Id,int32 Last)const
{
 // Always the same answer for one event's one last day. The small things may come back the next night, some the same one.
 int32 Min=2,Max=4;
 if(M&&M->Rhythm)if(const FS47RhythmEvent* E=M->Rhythm->Data().Find(FName(*Id)))if(E->CoolMin>=0){Min=E->CoolMin;Max=FMath::Max(E->CoolMin,E->CoolMax);}
 return FS47Rhythm::CoolDays(Id,Last,Min,Max);
}
bool FS47FreeformDirector::Night()const
 {if(!M||!M->Freeform)return false;const double H=FMath::Fmod(M->Freeform->Clock(),86400.)/3600.;return H>=19||H<6;}
bool FS47FreeformDirector::Near(const FVector& At,double Range)const
 {return M&&M->Player&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(At.X,At.Z))<=Range;}
bool FS47FreeformDirector::InView(const FVector& At,double Range)const
 {return M&&M->Night&&FVector::Dist(M->Night->GlimpseIn(true).Cam.Pos,At)<=Range&&Effects->Visible(At);}
void FS47FreeformDirector::Changed(){if(M)M->RequestAutosave();}
TArray<FString> FS47FreeformDirector::EventIds(){TArray<FString> Out;for(const auto& D:Catalog())Out.Add(D.Id);return Out;}
FVector FS47FreeformDirector::ClosePassNow() const{return ClosePassAt(Anchor,Age);}
namespace
{
 const FS47EventPlaces* PlacesOf(const US47Main* M){return M&&M->Freeform?M->Freeform->EventPlaces.Get():nullptr;}
 // F10's "the draw, as in play": where Force alone keeps a fixture's old spot.
 const TCHAR* const DrawHere=TEXT("*");
}
FVector FS47FreeformDirector::LightPlacePoint(const FString& Place)const
{
 // One list for the whole land (S47EventPlaces): the farm is a place on it like any other (Tom, 8 November).
 const FS47EventPlaces* Places=PlacesOf(M);const FS47EventPlace* P=Places?Places->Find(Place):nullptr;
 if(!P)return FVector::ZeroVector;
 // A place with a front of its own (a door, a find) is measured off it, as it always was; the rest off the land itself.
 {FVector Outside;if(S47LandPlaceFixes::LightPoint(M,Place,Outside))return Outside;} // LAND-PLACES-FIXES-20261114: the shack and the cairn: on the ground outside the solid, not in its middle
 if(!P->Prop.IsEmpty()&&M->Inter)if(auto* It=M->Inter->Get(P->Prop))if(It->Object)return It->Object.WorldBox().GetCenter();
 FVector At;Places->AtNow(Place,At);
 return At;
}
FString FS47FreeformDirector::LightPlaceTitle(const FString& Place)const
{
 const FS47EventPlaces* Places=PlacesOf(M);
 if(const FS47EventPlace* P=Places?Places->Find(Place):nullptr)return P->Title;
 if(Place==TEXT("farm"))return TEXT("the Alderete place");
 return TEXT("town");
}
// HOOK-WAITS-20261203 (s47.hive.HookWaits): the lights on now are tonight's lure's hook over the place it pointed at, the lure caught or
// circled wide (they wait as for Dale's task: until the player comes near, at most LightsCapS or dawn). Never for a forced start.
bool FS47FreeformDirector::LureHoldsHere()const
{
 if(!bLureLights||bForcedEvent||!M||!M->Freeform||!S47Crosstalk::HookWaitsOn())return false;
 FName Hook;FString Place;bool bCaught=false,bOpen=false;
 if(!M->Freeform->CrosstalkLureTonight(FS47FreeformSession::NightOf(M->Freeform->Clock()),Hook,Place,bCaught,bOpen))return false;
 return S47Crosstalk::LureHoldsLights(true,true,Hook,Event,Place,LightPlace);
}
// ANCHOR-YARD-20261203 (s47.anchor.Farm; S47FarmAnchors.h farm:mesa_light): the player on the farm anchor's Seat with the anchor free
// tonight. The lights' draw keeps 250 m to the place, so from the yard it could never pick a place of the farm's and the mesa light never
// came by itself; here it may pick the farm place itself (the anchor puts them 320 m off toward the mesa anyway). 0: never.
// Why not, in words for the log (nullptr: it holds). ANCHOR-FIX2-20261203: a run on the yard drew "array" with no word why.
static const TCHAR* S47MesaYardWhyNot(const US47Main* M)
{
 if(!S47FarmAnchors::On())return TEXT("s47.anchor.Farm is 0");
 if(!M||!M->Freeform||!M->Player||!M->Web)return TEXT("no player or world");
 double Rx=0,Rz=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Rx,Rz))return TEXT("the player's area has no road terms");
 if(!S47FarmAnchors::OnSeat(S47FarmAnchors::MesaCached(),Rx,Rz))return TEXT("the player is not on the Seat"); // (the cached anchor, resolved on first use: asked from Eligible every tick)
 if(S47FarmAnchors::PlayerIndoors(const_cast<US47Main*>(M)))return TEXT("the player is indoors (ANCHOR-FIX4)");
 if(!S47FarmAnchors::Free(S47FarmAnchors::EAnchor::MesaLight,M->Freeform->Seed(),FS47FreeformSession::NightOf(M->Freeform->Clock())))return TEXT("the anchor is not free tonight (used, or its two nights' rest)");
 return nullptr;
}
static bool S47MesaYardSky(const US47Main* M){return S47MesaYardWhyNot(M)==nullptr;}
// One line each time the reason changes, and at most once in ten minutes for the same one (PickLightPlace is asked every scheduler tick).
static void S47MesaYardSay(const FString& Why)
{
 static FString Last;static double LastAt=-1e9;
 const double Now=FPlatformTime::Seconds();
 if(Why==Last&&Now-LastAt<600.)return;
 Last=Why;LastAt=Now;
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: anchor farm:mesa_light: the yard's own sky not drawn: %s"),*Why);
}
FString FS47FreeformDirector::PickLightPlace(const FString& Id,bool bFixture)const
{
 const FS47EventPlaces* Places=PlacesOf(M);if(!Places)return FString();
 // ANCHOR-YARD-20261203: on the yard's Seat, the farm place by the draw's own other needs (its traits, this ground), without the 250 m
 if(Id==TEXT("farm_lights")&&!bFixture&&S47MesaYardSky(M))
 {
  FS47PlaceNeed Yard;Yard.Kind=Id;Yard.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Array|ES47PlaceTrait::Lot;
  Yard.MinM=0;Yard.MaxM=1600;Yard.FarShare=0;Yard.bSameArea=true;Yard.Only.Add(TEXT("farm"));
  const FString YardPick=Places->Pick(Yard,uint32(IncidentSerial)).Id;
  if(YardPick==TEXT("farm"))return YardPick;
  // the farm refused by the draw's own needs: say which
  const FS47EventPlace* YardFarm=Places->Find(TEXT("farm"));
  const int32 YardNight=M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0;
  // ANCHOR-FIX3-20261203 (the coordinator's decision, run 2: refused only for "held by a mission or a recovery team tonight"): the lights
  // never come down at the farm (the anchor holds them 320 m off toward the mesa), so the yard's own draw passes the farm's mission or
  // recovery hold; every other need of the draw is asked here as Pick asks it (its traits, this ground, within 1600 m), and Eligible,
  // the one light act a night, LoudSlots, the night's tally and the hours stay as they are.
  if(YardFarm&&M&&M->Web&&YardFarm->HasAny(Yard.Any)&&FS47EventPlaces::AreaOf(*YardFarm)==M->Web->Area()&&Places->MissionHeld(YardNight).Contains(TEXT("farm")))
  {
   const double YardAway=Places->DistanceFromPlayer(*YardFarm);
   if(YardAway>=0&&YardAway<=Yard.MaxM)
   {
    static int32 YardPastNight=-1; // (one line a night: this is asked every scheduler tick)
    if(YardPastNight!=YardNight){YardPastNight=YardNight;UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: anchor farm:mesa_light: the yard's own draw passes the farm's mission or recovery hold on night %d (the lights stand off toward the mesa, never at the farm)"),YardNight);}
    return YardFarm->Id;
   }
  }
  S47MesaYardSay(FString::Printf(TEXT("the place draw refused the farm (on the list %d, its area '%s' vs the player's '%s', held by a mission or a recovery team tonight %d, %.0f m off)"),
   YardFarm?1:0,YardFarm?*FS47EventPlaces::AreaOf(*YardFarm):TEXT("-"),M&&M->Web?*M->Web->Area():TEXT("-"),Places->MissionHeld(YardNight).Contains(TEXT("farm"))?1:0,YardFarm?Places->DistanceFromPlayer(*YardFarm):-1.));
 }
 else if(Id==TEXT("farm_lights")&&!bFixture&&S47FarmAnchors::On()){const TCHAR* YardWhy=S47MesaYardWhyNot(M);if(YardWhy)S47MesaYardSay(YardWhy);}
 // Seen from here (farm_lights): a few hundred metres off, across the ground the player is on. Heard of (town_lights): somewhere
 // off that ground, a drive away, and now and then a long way off. From the game's own seed, the night and the incident count (all saved): loading again before
 // they come gives the same place, not a new throw (GAME_BIBLE: "Områdebytte eller gjeninnlasting skal ikke produsere nye kast").
 FS47PlaceNeed Need;Need.Kind=Id;Need.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Array|ES47PlaceTrait::Lot;
 if(Id==TEXT("farm_lights")){Need.MinM=250;Need.MaxM=1600;Need.FarShare=0;Need.bSameArea=true;}
 else if(bFixture){Need.FarShare=0;Need.bSameArea=true;} // a test's own street: seen from where it stands, as before the list
 else{Need.MinM=150;Need.FarShare=.35f;Need.bOtherArea=true;}
 return Places->Pick(Need,uint32(IncidentSerial)).Id;
}
bool FS47FreeformDirector::PickTrace(FString& OutPlace,FVector& OutAt,bool bForced)const
{
 const FS47EventPlaces* Places=PlacesOf(M);if(!Places||!M->Web)return false;
 // HIVE-NEXT-20261203 (s47.hive.LandOnFresh): the Hive's fresh marks stand in this ground (week 3, within the trace's reach): the marked
 // ground is theirs, at their middle, so the marks and what came down agree. Never F10's place nor a forced fixture.
 // The trace's own needs hold: open ground (the draw's Open trait), within its reach, nothing standing round the marks, and never on the
 // spine's night 6 (its landing is the windmill's).
 if(NextPlace.IsEmpty()&&M->Freeform&&M->Freeform->FarmSite)
 {
  FString FrPlace,FrArea;FVector FrMid=FVector::ZeroVector;
  if(M->Freeform->FarmSite->FreshSpot(FrPlace,FrArea,FrMid))
  {
   const FS47EventPlace* FrP=Places->Find(FrPlace);
   const double FrAway=FrP?Places->DistanceFromPlayer(*FrP):-1.;
   const bool bSpineNight=FS47FreeformSession::NightOf(M->Freeform->Clock())==6;
   const bool bFits=FrP!=nullptr&&FrP->Has(ES47PlaceTrait::Open)&&FrAway>=0&&FrAway<=700.&&M->Freeform->FarmSite->FreshClear(4.);
   if(S47HiveMark::LandsOnFresh(S47HiveMark::LandOnFreshOn(),bFits,FrArea==M->Web->Area(),bForced,bSpineNight)){OutPlace=FrPlace;OutAt=FrMid+FVector(0,.08,0);return true;}
  }
 }
 FString Want=NextPlace==DrawHere?FString():NextPlace;
 // A fixture started by Force alone keeps the east yard it was written for.
 if(Want.IsEmpty()&&bForced&&NextPlace.IsEmpty()&&M->Web->Area()==TEXT("saro"))Want=TEXT("saro_yard");
 if(Want.IsEmpty())
 {
  // Open ground within reach of where the player is, on the ground they are on: found by walking, or told of on the set.
  FS47PlaceNeed Need;Need.Kind=TEXT("landing_trace");Need.All=ES47PlaceTrait::Open;Need.MaxM=700;Need.FarShare=0;Need.bSameArea=true;
  Want=Places->Pick(Need,uint32(IncidentSerial)).Id;
 }
 FVector At;
 if(Want.IsEmpty()||!Places->AtNow(Want,At))return false;
 // A few metres off the place's own middle, never under whatever names it. Fixed by the game and the incident, not the frame.
 const FS47EventPlace* P=Places->Find(Want);
 const int32 Seed=M->Freeform?M->Freeform->Seed():47;
 const double Turn=FS47NightRhythm::Roll(Seed,IncidentSerial+1,0x54524143u)*2*UE_DOUBLE_PI,Off=P?FMath::Min(P->Radius*.4,10.):3.;
 OutPlace=Want;OutAt=At+FVector(FMath::Cos(Turn)*Off,.08,FMath::Sin(Turn)*Off);
 return true;
}
FString FS47FreeformDirector::PreviewPlace(const FString& Id)const
{
 if(Id==TEXT("farm_lights")||Id==TEXT("town_lights"))return PickLightPlace(Id);
 FString Place;FVector At;
 if(Id==TEXT("landing_trace")&&PickTrace(Place,At))return Place;
 return FString();
}
void FS47FreeformDirector::OrbSawPlayer()
{
 // TOM-1127-22 (s47.spine.Weeks24b): on night 10 the lights that saw the player have reported (FS47Happenings::SpineOrbSaw)
 if(M&&M->Freeform&&M->Freeform->Happenings)M->Freeform->Happenings->SpineOrbSaw();
 // AGENDA2-EYES-20261124: the crew's eyes have seen the player close: how the crew knows what the player does. A little attention, once a
 // visit (they flee once), on the lights' share (S47AlienAgenda::EyesSeen; 0 with s47.alien.Agenda 0). Nothing said.
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||!M->Freeform->Attention)return;
 const double Points=S47AlienAgenda::EyesSeen(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 if(Points>0)M->Freeform->Attention->Add(Points,TEXT("seen close by the low lights"),FS47Attention::EKind::Lights);
 if(M->Freeform->Predecessor)M->Freeform->Predecessor->LightsSeen(M->Freeform->Clock(),false); // DALE-ORBHINT-20261124
}
void FS47FreeformDirector::OrbSite(int32 Seed,FVector2D& OutShift,FString& OutPair)const
{
 // The flight is written round S-03 with S-02 beside it. Somewhere else on the array it is the same flight round another antenna;
 // where a second stands about where S-02 stands from S-03, that one is named with it, and both have something to look over.
 OutShift=FVector2D::ZeroVector;
 if(!M||!M->Web||M->Web->DishCount()<3)return;
 const AS47Web& W=*M->Web;
 int32 S02=INDEX_NONE,S03=INDEX_NONE;
 for(int32 I=0;I<W.DishCount();++I){if(W.DishId(I)==TEXT("S-02"))S02=I;if(W.DishId(I)==TEXT("S-03"))S03=I;}
 if(S02==INDEX_NONE||S03==INDEX_NONE)return;
 const FVector2D From(W.DishX(S03),W.DishZ(S03)),Beside=FVector2D(W.DishX(S02),W.DishZ(S02))-From;
 TArray<TPair<int32,int32>> Good,Any;
 for(int32 I=0;I<W.DishCount();++I)
 {
  if(I==S03)continue;
  const FVector2D At(W.DishX(I),W.DishZ(I));int32 Partner=INDEX_NONE;double Best=8;
  for(int32 J=0;J<W.DishCount();++J)if(J!=I){const double D=FVector2D::Distance(FVector2D(W.DishX(J),W.DishZ(J)),At+Beside);if(D<Best){Best=D;Partner=J;}}
  (Partner!=INDEX_NONE?Good:Any).Add(TPair<int32,int32>(I,Partner));
 }
 // Any antenna on the array, not only where a second stands just so: on this array that is one pair, and every visit came to it.
 TArray<TPair<int32,int32>> From2=Good;From2.Append(Any);
 if(From2.IsEmpty())return;
 // The game's own seed with the visit's: another game sends them elsewhere, and a Continue keeps them where they are.
 const int32 Game=M->Freeform?M->Freeform->Seed():47;
 const auto Put=[&](const TPair<int32,int32>& Pick)
 {
  OutShift=FVector2D(W.DishX(Pick.Key),W.DishZ(Pick.Key))-From;
  OutPair=Pick.Value!=INDEX_NONE?FString::Printf(TEXT("%s and %s"),*W.DishId(Pick.Value),*W.DishId(Pick.Key)):FString::Printf(TEXT("the antennas around %s"),*W.DishId(Pick.Key));
 };
 // AGENDA2-EYES-20261124: in Listener the eyes go mostly to the dish the player mended last, the one the sabotage's hand goes to
 // (S47AlienAgenda::EyesAtMended; S-03 is the flight's own place). s47.alien.Agenda 0: as the seed sends them.
 if(const FS47FreeformWorld* Fw=M->Freeform?M->Freeform->Field.Get():nullptr;Fw&&S47AlienAgenda::EyesAtMended(FS47FreeformSession::NightOf(M->Freeform->Clock()),FS47NightRhythm::Roll(Game,Seed,0x45594d44u)))
 {
  const FString& Mended=Fw->ServiceDishId();
  if(!Mended.IsEmpty()&&Fw->RepairedDishes().Contains(Mended))
  {
   if(Mended==TEXT("S-03"))return; // (where the flight is written: no shift, S-02 and S-03)
   for(const TPair<int32,int32>& Pk:From2)if(W.DishId(Pk.Key)==Mended){Put(Pk);return;}
  }
 }
 Put(From2[FMath::Min(From2.Num()-1,int32(FS47NightRhythm::Roll(Game,Seed,0x4f524253u)*From2.Num()))]);
}
bool FS47FreeformDirector::ForceLights(const FString& Place)
{
 if(LightPlacePoint(Place).IsZero())return false;
 NextLightPlace=Place;
 if(Force(TEXT("town_lights")))return true;
 NextLightPlace.Empty();return false;
}
bool FS47FreeformDirector::ForceAt(const FString& Id,const FString& Place)
{
 NextPlace=Place.IsEmpty()?FString(DrawHere):Place;
 if(Id==TEXT("farm_lights")||Id==TEXT("town_lights"))NextLightPlace=Place;
 const bool bGood=Force(Id);
 NextPlace.Empty();NextLightPlace.Empty();
 return bGood;
}
// PEAK-COMES-20261204 (S47PeakComes.h): a start of the night's own in any run, past the draw and its dice (Start's Forced: the lock of the
// night's light act and the cooldowns are the loud book's to say, asked by S47PeakComes before this); everything that holds the ground
// (a visit, a taking, the week's case, the director's camera, another event) still stops it.
bool FS47FreeformDirector::PeakStart(const FString& Id,const FVector* Ground,double Lift,const FString& Place,FString& Why)
{
 if(!M||!M->Freeform||!M->Web){Why=TEXT("no session");return false;}
 if(!Event.IsEmpty()){Why=FString::Printf(TEXT("the director's %s is under way"),*Event);return false;}
 // Start(Forced) would skip these guards. The caller retries after the block clears.
 // A field encounter can hold saving even while the player is on foot.
 if(!M->Flow){Why=TEXT("no game flow");return false;}
 if(const FString Block=M->Flow->FreeformSaveBlock();!Block.IsEmpty())
 {Why=FString::Printf(TEXT("saving blocked (driving=%d): %s"),int32(M->World&&M->World->bDriving),*Block);return false;}
 if(ActiveTime<RestUntil){Why=TEXT("the director rests after its last event");return false;}
 if(bTestHush){Why=TEXT("director hushed by test");return false;}
 if(S47NightTally::Busy()){Why=TEXT("another loud act is under way");return false;}
 // (review 2) and the holds: the week's case on the farm or at its place, a planned mission's scene, the dark
 if(FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M)||FS47WeekCase::Holds(M)){Why=TEXT("the week's case holds the night");return false;}
 if(Missions&&Missions->HoldsSlot()){Why=TEXT("a planned mission's scene holds the event place");return false;}
 {const double Hd=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.;if(!(Hd>=19||Hd<6)){Why=TEXT("not in the dark");return false;}}
 const bool bLights=Id==TEXT("town_lights");
 if(!bLights&&Id!=TEXT("response_lights")){Why=TEXT("not a Peak act");return false;}
 if(bLights&&(!Ground||!FMath::IsFinite(Ground->X)||!FMath::IsFinite(Ground->Y)||!FMath::IsFinite(Ground->Z)||Place.IsEmpty()||LightPlacePoint(Place).IsZero())){Why=TEXT("no place to name the lights after");return false;}
 if(bLights){NextLightPlace=Place;bPeakNext=true;PeakNextGround=*Ground;PeakNextLift=FMath::Clamp(Lift,8.,80.);}
 const bool bGood=Start(Id,true);
 bPeakNext=false;NextLightPlace.Empty();
 if(!bGood){Why=TEXT("not eligible now (a visit, a taking, the week's case, the area, the director held)");return false;}
 bPeakAct=true;Changed();
 return true;
}
#if !UE_BUILD_SHIPPING
// One isolated developer run, game thread only. Sample the private predicate on the
// next live step. Never start an event or advance its random stream for this test.
namespace S47RecordingProbe
{
 static const FS47FreeformDirector* Waiting=nullptr;
 static bool WantEligible=false,Measuring=false,RecordingRefusal=false,Matched=false;
 void Request(const FS47FreeformDirector* Owner,bool Want)
 {
  Waiting=Owner;WantEligible=Want;Matched=false;
 }
 bool Consume()
 {
  const bool Result=Matched;Matched=false;Waiting=nullptr;return Result;
 }
}
#endif
static bool RecordingHoldsFault(const FString& Id,bool Forced,bool AlreadyApplied,const TArray<FS47FreeformSession::FJob>& Jobs)
{
 return !Forced&&!AlreadyApplied&&(Id==TEXT("s03_failure")||Id==TEXT("feeder_fault"))
  &&Jobs.ContainsByPredicate([](const FS47FreeformSession::FJob& J){return J.Stage==FS47FreeformSession::EJobStage::Integrating;});
}
bool FS47FreeformDirector::Eligible(const FString& Id,bool Forced,double At)const
{
 if(M&&M->HighwayUfo&&M->HighwayUfo->Busy())return false;
 // Nothing else starts on top of a visit or a taking.
 if(M&&M->Freeform&&((M->Freeform->Taken&&M->Freeform->Taken->Busy())||(M->Freeform->FarmSite&&M->Freeform->FarmSite->VisitWantsGround())))return false;
 // WEEKLY-CASE-20261109: nor on top of the week's case on the ground (no presence, so no small bodies out of the glimpses either).
 if(FS47WeekCase::Holds(M))return false;
 // MISSION-ALDERETE-20261115: nor while a planned scene holds the event place (a small background hint may still come; F10 and tests may).
 if(!Forced&&Missions&&Missions->HoldsSlot()&&!S47SmallHints::Is(Id))return false;
 // DIRECTOR-MODE-01: nor while the developer flies the director's camera.
 if(S47DirectorCam::On(M)||FS47DevWaves::On(M))return false; // (and the F10 wave shooter, a dev toy)
 const auto* D=Definition(Id);if(!bEnabled||!D||!M||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!Event.IsEmpty()||M->Freeform->Held())return false;
 if(!Forced&&At<0&&S47NightTally::Busy())return false;
 // CRIT9-20261109: from ten to two the night is the week's case's: no threat, major or presence on the ground before it begins.
 // WEEK3-CASE-20261117: the same from the week-three case's call until it begins at its place in town (FS47WeekCasePost::HoldsPlace).
 if(!Forced&&(FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M)))
 {
  const FS47RhythmEvent* E=M->Rhythm?M->Rhythm->Data().Find(FName(*Id)):nullptr;
  if(D->Family==TEXT("threat")||D->Family==TEXT("major")||(E&&E->bGround&&E->Level>=ES47RhythmLevel::Presence))return false;
 }
 // The initial catalogue is anchored to the actual SARO yard and apparatus.
 if(Id==TEXT("feeder_presence"))
 {if(!S47FeederLand(M->Web->Area())||!M->Freeform->Field||!Near(M->Freeform->Field->InteractionPoint(TEXT("ff:feeder")),12))return false;}
 else if(Id==TEXT("town_lights")||Id==TEXT("farm_lights"))
 {
  // Heard about from SARO too: the point is to drive there. Seen from wherever the player is on the land, the farm among the rest.
  if((M->Web->Area()!=TEXT("road")&&M->Web->Area()!=TEXT("diner")&&M->Web->Area()!=TEXT("saro"))||(NextLightPlace.IsEmpty()&&PickLightPlace(Id,Forced&&NextPlace.IsEmpty()).IsEmpty()))return false;
 }
 else if(Id==TEXT("landing_trace"))
 {if(M->Web->Area()!=TEXT("road")&&M->Web->Area()!=TEXT("diner")&&M->Web->Area()!=TEXT("saro"))return false;}
 else if(M->Web->Area()!=TEXT("saro")&&!(S47SmallHints::Is(Id)&&S47SmallHints::Anywhere(Id)))return false;
 if(!Forced)
 {
  // Every event begins with a save, and there is no saving at the wheel. What was drawn waits until the player has parked.
  if(!M->Flow||!M->Flow->FreeformSaveBlock().IsEmpty())return false;
  if(M->Freeform->InTutorial())return false; // first shift: one clean routine job
  const double Clock=At>=0?At:M->Freeform->Clock();
  const int32 Today=At>=0?FMath::Max(1,int32(FMath::FloorToDouble((At-8*3600.)/86400.))+1):M->Freeform->Day();
  const double Hour=FMath::Fmod(Clock,86400.)/3600.;const bool bDark=Hour>=19||Hour<6;
  // An instrumental anomaly needs an actually completed normal reference first.
  if(Instrument(Id)&&!M->Freeform->Jobs().ContainsByPredicate([](const FS47FreeformSession::FJob& J){return J.Source==0&&J.Stage==FS47FreeformSession::EJobStage::Filed;}))return false;
  if(Id==TEXT("unsigned_telex")&&M->Freeform->FindingCount()==0)return false;
  // Noticed at all from where the player is, and the world as it needs it (FS47SmallHints).
  if(S47SmallHints::Is(Id)&&M->Player&&!S47SmallHints::Fits(M,Id,M->Player->Pos,[this](const FVector& At){return InView(At);}))return false;
  if(Today<D->Day||(D->bNight&&!bDark)||(At<0&&(ActiveTime<RestUntil||bTestHush)))return false;
  // The evening is a normal job: hints, sounds, lights in the sky. What the rhythm file calls full (TIERS-20261109: a body, and the
  // close pass, a hull beside the player) waits for their hours, which never begin before the full tier (S47NightTiers).
  const bool bFull=M->Rhythm?M->Rhythm->TierOf(FName(*Id))==ES47Allowed::Full:(Id==TEXT("observer")||Id==TEXT("service_presence")||Id==TEXT("feeder_presence")||Id==TEXT("array_presence")||Id==TEXT("close_pass"));
  // DARK-OUT-20261117: out in the county (the feeder line on the road) their hours come earlier; what is SARO's own keeps SARO's.
  // Asked for a later hour (At), the player's place then is not known: what is out on the land is asked as out there.
  if(bFull&&!M->Freeform->TheirHoursNow(Clock,FS47Rhythm::OutThere(M->Rhythm?M->Rhythm->Data().Find(FName(*Id)):nullptr,At>=0||M->Freeform->AwayOutdoorsNow())))return false;
  if(Id!=TEXT("dusk_orb"))if(const int32* Last=LastDays.Find(Id))if(Today-*Last<CoolFor(Id,*Last))return false;
  // PLAY-1127-D: a zero-day cooldown (or a clock set back by a time jump) let the lights start again the same day.
  if((Id==TEXT("town_lights")||Id==TEXT("farm_lights"))&&!(M->Freeform->Happenings&&M->Freeform->Happenings->BigOwns(FS47FreeformSession::NightOf(Clock))))if(const int32* LastLit=LastDays.Find(Id))if(*LastLit>=Today)return false; // (per id; the big night's own night is exempt)
  // LIGHTS-ONE-20261203 (s47.lights.NoOverlap): one light act a night (flyover or response_lights, farm or town lights, a formation, the
  // windows); the Hive's plan picks which, while it can still come. An authored visit (the spine's, the array orbs' flat) and the big
  // night's night go past the lock (as LightsMayCome exempts the big night), and hold the night when they come.
  if(S47LightAct::NoOverlap()&&S47LightAct::IsLight(Id))
  {
   const int32 LaNight=FS47FreeformSession::NightOf(Clock);
   const bool bLaBig=M->Freeform->Happenings&&M->Freeform->Happenings->BigOwns(LaNight);
   // The pick refused for the whole night (not drawn tonight, the big night's, its cooldown, the player in another area): the others may come.
   const FString LaPick=S47LightAct::HivePick(LaNight);
   if(!LaPick.IsEmpty()&&LaPick!=Id&&!S47LightAct::PickDropped(LaNight))
   {
    const FString LaArea=M->Web->Area();
    bool bLaHard=false;
    if(const auto* PickDef=Definition(LaPick))bLaHard|=Today<PickDef->Day;
    if(const int32* PickLast=LastDays.Find(LaPick))bLaHard|=Today-*PickLast<CoolFor(LaPick,*PickLast)||((LaPick==TEXT("farm_lights")||LaPick==TEXT("town_lights"))&&*PickLast>=Today);
    if(LaPick==TEXT("farm_lights")||LaPick==TEXT("town_lights"))
     bLaHard|=PendingLightNight!=LaNight||!LightsMayCome(LaPick,bLaBig,MayPointOut(LaNight))||(LaArea!=TEXT("road")&&LaArea!=TEXT("diner")&&LaArea!=TEXT("saro"));
    else if(LaPick==TEXT("flyover")||LaPick==TEXT("response_lights"))bLaHard|=LaArea!=TEXT("saro");
    if(bLaHard)S47LightAct::DropPick(LaNight,LaPick);
   }
   if(!bSpineLight&&!bLaBig&&!S47LightAct::May(Id,LaNight,Hour<12?Hour+24:Hour))return false;
  }
  // PT-FEEDER-20261109: the big night's night is its own, and a report is the night's one pointing-out.
  if(Id==TEXT("town_lights")||Id==TEXT("farm_lights"))
  {
   const int32 LightNight=FS47FreeformSession::NightOf(Clock);
   if(!LightsMayCome(Id,M->Freeform->Happenings&&M->Freeform->Happenings->BigOwns(LightNight),MayPointOut(LightNight)))return false;
  }
  // VISIT-SHAPE-20261117 (Tom's d98, night 3: the watcher came at 02:19 in the middle of the big night's fall): the big night's
  // night is its own, before it comes and after; no small one's body comes to SARO on it (S47VisitShape::BodyMay). The director's
  // own draws only: this is inside !Forced, so F10 (Force) and a story beat (StartForStory: night_hunt, night_array) go past it.
  if((Id==TEXT("observer")||Id==TEXT("service_presence")||Id==TEXT("feeder_presence")||Id==TEXT("array_presence"))&&M->Freeform->Happenings&&
   !S47VisitShape::BodyMay(M->Freeform->Happenings->BigLive(),M->Freeform->Happenings->BigOwns(FS47FreeformSession::NightOf(Clock))))return false;
  if(D->Family==TEXT("threat")&&(LastThreatDay==Today||Clock<86400.+19*3600.))return false;
  // Asked at the moment it would start: one dangerous meeting a night, across every system (Tom, 7 November).
  if(At<0&&D->Family==TEXT("threat")&&M->Rhythm&&!M->Rhythm->Allow(FName(*Id)))return false;
  if(D->Family==TEXT("major")&&(Today-LastMajorDay<3||Clock<3*86400.+19*3600.))return false;
  // FEEDER-LEAD-20261110: the lead is drawn from 08:00 (DrawLead), so a fault never starts on a night that has one, or one the big night owns.
  if(Id==TEXT("feeder_fault")&&M->Freeform->Happenings)
  {
   const int32 FaultNight=FS47FreeformSession::NightOf(Clock);FString LeadEvent,LeadTitle;double LeadX=0,LeadZ=0;bool bLeadAhead=false;
   if(!FeederMayFail(M->Freeform->Happenings->BigOwns(FaultNight)||M->Freeform->Happenings->OutTonight(FaultNight,LeadEvent,LeadTitle,LeadX,LeadZ,bLeadAhead)))return false;
  }
 }
 if(Id==TEXT("roof_steps")&&M->Freeform->CaseField&&M->Freeform->CaseField->OwnsRoofWindow())return false;
 // The inspector's letter says that was the last loose sheet, and so it was.
 if(Id==TEXT("roof_steps")){const auto* Visitors=M->Freeform->CaseFile().Get(2);if(Visitors&&Visitors->bConcluded&&Visitors->Conclusion==0)return false;}
 if(Id==TEXT("array_presence")&&(!M->Freeform->Field||M->Freeform->Field->HasArrayFault()||!Near(M->Freeform->Field->InteractionPoint(TEXT("ff:service")),12)))return false;
 if(Id==TEXT("roomlight_return")&&!ReactiveReady())return false;
 if((Id==TEXT("observer")||Id==TEXT("service_presence")||Id==TEXT("feeder_presence")||Id==TEXT("array_presence"))&&(!M->Night||!M->Night->Glimpses||!M->Night->Glimpses->HasNativeBody()||!M->Night->Glimpses->Individuals().IsEmpty()))return false;
 if(Id==TEXT("s03_failure")&&(!M->Freeform->Field||M->Freeform->Field->HasArrayFault()||M->Freeform->PowerFault()))return false;
 if(Id==TEXT("feeder_fault")&&M->Freeform->PowerFault())return false;
 if(RecordingHoldsFault(Id,Forced,false,M->Freeform->Jobs()))
 {
#if !UE_BUILD_SHIPPING
  if(S47RecordingProbe::Measuring&&!Forced&&At<0&&Id==TEXT("s03_failure"))S47RecordingProbe::RecordingRefusal=true;
#endif
  return false;
 }
 if(Id==TEXT("empty_car")&&(!Effects->Car||InView(EmptyCarReference)))return false;
 if(Id==TEXT("landing_trace")){FString Place;FVector Trace;if(!PickTrace(Place,Trace,Forced)||InView(Trace,40))return false;}
 return true;
}
bool FS47FreeformDirector::Start(const FString& Id,bool Forced)
{
 Effects->Build(this);if(!Eligible(Id,Forced))return false;
 if(Id==TEXT("service_presence"))ServiceDoorSpent(); // LOOP-R10B: it has come; the door that drew it has nothing to give back
 IncidentSerial=FMath::Min(1000000000,IncidentSerial+1);IncidentId=FString::Printf(TEXT("%s.day%d.%d"),*Id,M->Freeform->Day(),IncidentSerial);TaggedShot.Empty();TaggedQuality=0;
 for(int32& Logged:OrbStopLogged)Logged=-1;
 bForcedEvent=Forced;bFeltForced=Forced;bPeakAct=bPeakLights=false;OrbFleeAge=-1;LightsShownClock=-1;bLightsWithdrew=false;Event=Id;Age=SoundAt=0;Stage=0;Variant=Random.RandRange(0,2);bSeen=bPhoto=bControlled=bCompared=false;PhotoId.Empty();bApplied=bEffectsApplied=bChoiceStored=false;Scene=M->Web->Area();
 bCarTaken=false;CarStage=0;CarLightClock=-1;
 // FIX-20261110 (Tom, point 2: the generator's use, tied to what happens here): what crosses over SARO takes the mains first. The
 // event waits out the sag (Step), which is the operator's time to get to the standby generator; then it comes, in the dark or not.
 SkyPrelude=0;bSkyCut=false;
 if((Id==TEXT("flyover")||Id==TEXT("close_pass"))&&(bSkyCutNext||(!Forced&&!M->Freeform->InTutorial()))&&Scene==TEXT("saro")&&!M->Freeform->PowerFault()&&!M->Freeform->SkyCutLive())
 {
  const auto* D=Definition(Id);const double Sag=bSkyCutNext?SkyCutSag:45,After=bSkyCutNext?SkyCutAfter:75;
  M->Freeform->SkyCutBegin(Sag,(D?D->Duration:40)+After);
  if(M->Freeform->SkySagging()){SkyPrelude=Sag;bSkyCut=true;}
 }
 bSkyCutNext=false;
 bCarLight=Id==TEXT("empty_car")&&M->Freeform->TheirHoursNow(M->Freeform->Clock())&&(CarDice>=0?CarDice:(Forced||(M->Flow&&M->Flow->bDevRun))?1.f:S47NightTally::Draw(S47NightTally::NightOfClock(M->Freeform->Clock()),S47NightTally::SaltDirCarLight,M->Freeform->Seed()))<.35f; // (NIGHT-TALLY-20261203, s47.night.Seeded: the Hive's seed and the night; 0: FMath::FRand)
 Anchor=Id==TEXT("empty_car")?EmptyCarReference:Id==TEXT("quiet_zone")?FVector(12,1.1,-17):Id==TEXT("roof_steps")?FVector(-1.5,3.5,-1):FVector(11.9,1,-11);
 PlaceId.Empty();bTracePlaced=false;
 FS47EventPlaces* Places=M->Freeform->EventPlaces.Get();
 if(Id==TEXT("landing_trace"))
 {
  FString Place;FVector Trace;
  if(PickTrace(Place,Trace,Forced))
  {
   Anchor=Trace;PlaceId=Place;
   if(Places){const FS47EventPlace* P=Places->Find(Place);Places->Used(Place,Id);FS47EventPlaces::LogPick(Id,P,FString::Printf(TEXT("%.0f m from the player"),P?Places->DistanceFromPlayer(*P):-1.));}
  }
  else Anchor=FVector(12,.08,-12);
 }
 if(Id==TEXT("farm_lights")||Id==TEXT("town_lights"))
 {
  // Over a place from the list: the farm, a building in Caliche, the motel, SARO itself, a wash out on the land (Tom, 8 November).
  // A fixture started by Force alone keeps what it was written for: the farm from SARO, lights it can see from a street in town.
  // F10 (ForceAt) and the night draw from the whole list.
  const bool bFixture=Forced&&NextPlace.IsEmpty()&&NextLightPlace.IsEmpty();
  const bool bFarmFixture=bFixture&&Id==TEXT("farm_lights")&&M->Web->Area()==TEXT("saro");
  bLureLights=false; // HOOK-WAITS-20261203: only lights brought over the lure's place below
  // HOOK-WAITS-20261203 (s47.hive.HookWaits): the lights as tonight's lure's hook come over the place the lure pointed at, caught or
  // circled wide (one night, one place); a forced start (F10, a fixture) and a place that cannot hold them go as before
  if(!Forced&&NextLightPlace.IsEmpty()&&M->Freeform&&S47Crosstalk::HookWaitsOn())
  {
   FName LureHook;FString LurePlace;bool bLureCaught=false,bLureOpen=false;
   if(M->Freeform->CrosstalkLureTonight(FS47FreeformSession::NightOf(M->Freeform->Clock()),LureHook,LurePlace,bLureCaught,bLureOpen)&&bLureOpen
    &&S47Crosstalk::LureHoldsLights(true,true,LureHook,Id,LurePlace,LurePlace)&&!LightPlacePoint(LurePlace).IsZero())
   {
    NextLightPlace=LurePlace;bLureLights=true;
    UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: hook waits: %s come over %s, where tonight's lure pointed"),*Id,*LurePlace);
   }
  }
  const bool bYardDraw=NextLightPlace.IsEmpty()&&!bFarmFixture&&!bFixture; // ANCHOR-YARD-20261203: the draw's own pick, not a named place
  LightPlace=!NextLightPlace.IsEmpty()?NextLightPlace:bFarmFixture?FString(TEXT("farm")):PickLightPlace(Id,bFixture);NextLightPlace.Empty();PlaceId=LightPlace;ReportWitnessed.Empty();
  const bool bYardSky=Id==TEXT("farm_lights")&&bYardDraw&&LightPlace==TEXT("farm")&&S47MesaYardSky(M); // ANCHOR-YARD-20261203
  if(bYardSky)UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: anchor farm:mesa_light: the lights come to the yard's own sky"));
  const FS47EventPlace* P=Places?Places->Find(LightPlace):nullptr;
  Anchor=LightPlacePoint(LightPlace)+FVector(0,P?P->Up:28,0);
  if(P)Scene=FS47EventPlaces::AreaOf(*P);
  // Out of this area, or a long way across it: a drive, so they last that much longer before they are gone.
  const double Away=P&&Places?Places->DistanceFromPlayer(*P):0;
  if(!SameScene())Age=-170;
  else if(Away>700)Age=-FMath::Min(170.,(Away-700)/5.);
  if(Places&&P){Places->Used(LightPlace,Id);FS47EventPlaces::LogPick(Id,P,FString::Printf(TEXT("%.0f m from the player, %s"),Away,SameScene()?TEXT("on this ground"):TEXT("a drive away")));}
  // PEAK-COMES-20261204 (S47PeakComes.h): the Peak's lights, held over the ground ahead of the player on this ground (named after the place)
  if(bPeakNext){bPeakLights=true;PeakGround=PeakNextGround;Anchor=PeakNextGround+FVector(0,PeakNextLift,0);Scene=M->Web->Area();Age=0;}
  // ANCHOR-YARD-20261203: drawn to the yard's own sky, they are never drawn over the yard: put on the anchor's hold point and the anchor
  // engaged now (Dt 0), so the first frame Apply and Draw show is already there; the engagement snaps for this incident whatever the distance
  if(bYardSky)
  {
   FVector YardHold;if(S47FarmAnchors::MesaHoldTarget(M,YardHold))Anchor=YardHold;
   S47FarmAnchors::MesaFromYard(IncidentSerial);
   const auto* YardDef=Definition(Id);
   if(!bAOrbsVisit)S47FarmAnchors::StepMesaLight(M,0.,IncidentSerial,LightPlace,Anchor,OrbFleeAge,Age,FMath::Max(14.,FMath::Min(YardDef?double(YardDef->Duration):240.,240.)-25.));
  }
 }
 if(Id==TEXT("dusk_orb"))
 {
  // ARRAY-ORBS (Tom, 8 November): the first time where they have always come, in front, so that they are seen; after that
  // anywhere over the array, by the visit's own seed. A fixture started by Force alone keeps the first spot.
  bool bHome=!NextPlace.IsEmpty()?(NextPlace==TEXT("home")):(DuskOrb.VisitsSoFar()==0||Forced);
  // SCEN-ARRAYORBS-20261121: one of scenario A's visits (nights 2 to 7, 18:30 to 23:15): over S-02 and S-03 (or the yard), and from
  // the third evening all three in flight with a fourth over the truck (S47ArrayOrbsPlay.cpp).
  const bool bScenario=ArrayOrbsTake(Id);
  DuskOrb.Started(M->Freeform->Clock());
  if(bScenario&&AOrbsLights>0)DuskOrb.SetVisitLights(AOrbsLights);
  FVector2D Shift=FVector2D::ZeroVector;OrbPair=TEXT("S-02 and S-03");
  if(bScenario)ArrayOrbsSite(Shift,bHome,OrbPair);
  if(!bHome&&!bScenario)OrbSite(DuskOrb.VisitSeed(),Shift,OrbPair);
  const double X=FS47DuskOrb::HomeX+Shift.X,Z=FS47DuskOrb::HomeZ+Shift.Y;
  Anchor=FVector(X,US47Night::SaroFloorAt(M->Web,X,Z)+FS47DuskOrb::HomeUp,Z);
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: dusk orb visit: %d of %d lights, %.0f s, flight seed %d, between %s (%.0f %.0f)%s"),DuskOrb.VisitLights(),FS47DuskOrb::Count,DuskOrb.VisitSeconds(),DuskOrb.VisitSeed(),*OrbPair,X,Z,bHome?TEXT(", the first spot"):TEXT(""));
  // FIRSTHOUR-20261122 (review: seen once it is in the picture while it is there, not for being in the area)
  if(M->Web&&M->Web->Area()==TEXT("saro")&&FS47FreeformSession::NightOf(M->Freeform->Clock())==1)FS47Happenings::WatchFirstHour(M,TEXT("dusk_orb"),S47Three::ToUE(Anchor),FMath::Max(8.,DuskOrb.VisitSeconds()));
  if(Places)FS47EventPlaces::LogPick(Id,Places->Find(TEXT("array")),FString::Printf(TEXT("over %s"),*OrbPair));
 }
 if(S47SmallHints::Is(Id))Anchor=S47SmallHints::AnchorOf(M,Id);
 if(Id==TEXT("response_lights")||Id==TEXT("flyover")||Id==TEXT("close_pass"))Anchor=FVector(-30,Id==TEXT("close_pass")?28:55,-110);
 // Store one world-space route origin; it never follows the player camera.
 if(Id==TEXT("close_pass")&&M->Player)Anchor=M->Player->Pos+FVector(-70,24,-38);
 if((Id==TEXT("feeder_fault")||Id==TEXT("feeder_presence"))&&M->Freeform->Field)Anchor=M->Freeform->Field->InteractionPoint(TEXT("ff:feeder"));
 if(Id==TEXT("array_presence"))Anchor=M->Freeform->Field->InteractionPoint(TEXT("ff:service"));
 if(Id==TEXT("roomlight_return"))Anchor=M->RoomLights->InteractionPoint(ReactiveRoom);
 if(M->Rhythm)M->Rhythm->Began(FName(*Id));
 S47LightAct::Note(Id,FS47FreeformSession::NightOf(M->Freeform->Clock())); // LIGHTS-ONE-20261203: the night's light act, when it is one
 // PT-FEEDER-20261109: the report sends the player out to the place: tonight's one pointing-out (LightsMayCome).
 if(Id==TEXT("town_lights")&&!Forced)NotePointOut(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 LastDays.Add(Id,M->Freeform->Day());if(const auto* D=Definition(Id)){if(D->Family==TEXT("threat"))LastThreatDay=M->Freeform->Day();if(D->Family==TEXT("major"))LastMajorDay=M->Freeform->Day();}
 // Save the random choice and phase before applying any perceptible effect.
 Changed();UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: Freeform event %s variant%d day%d"),*Event,Variant,M->Freeform->Day());return true;
}
const TCHAR* FS47FreeformDirector::SpineVisitRefusal(const FString& Id,const FString& OverPlace,const FVector2D* From) const
{
 // TOM-1127-22 (s47.spine.Weeks24b): Eligible's rules and the schedule's that do not hang on where the player is now (see the header).
 if(!bEnabled||!M||!M->Freeform||!M->Freeform->Active())return TEXT("off");
 const auto* Def=Definition(Id);
 if(!Def||(Id!=TEXT("dusk_orb")&&Id!=TEXT("farm_lights")))return TEXT("not a spine visit");
 const FS47FreeformSession& Fs=*M->Freeform;
 if(Fs.Held())return TEXT("the game is held");
 if(Fs.InTutorial())return TEXT("the first shift");
 if(M->HighwayUfo&&M->HighwayUfo->Busy())return TEXT("the highway's own on");
 if((Fs.Taken&&Fs.Taken->Busy())||(Fs.FarmSite&&Fs.FarmSite->VisitWantsGround()))return TEXT("a visit or a taking on the ground");
 if(FS47WeekCase::Holds(M)||FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M))return TEXT("the week's case holds the night");
 if(Missions&&Missions->HoldsSlot())return TEXT("a mission holds the slot");
 const int32 SpNight=FS47FreeformSession::NightOf(Fs.Clock()),SpToday=Fs.Day();
 if(!OverPlace.IsEmpty()&&MissionPlaces(SpNight).Contains(OverPlace))return TEXT("a mission holds the place");
 if(SpToday<Def->Day)return TEXT("too early in the month");
 if(Id==TEXT("farm_lights"))
 {
  const bool bBigOwns=Fs.Happenings&&Fs.Happenings->BigOwns(SpNight);
  if(const int32* Last=LastDays.Find(Id))
  {
   if(SpToday-*Last<CoolFor(Id,*Last))return TEXT("the lights' cooldown");
   if(!bBigOwns&&*Last>=SpToday)return TEXT("the lights once a day");
  }
  if(!LightsMayCome(Id,bBigOwns,MayPointOut(SpNight)))return TEXT("the big night's night");
  if(From)
  {
   const FS47EventPlaces* Places=PlacesOf(M);
   const FS47EventPlace* Over=Places?Places->Find(OverPlace):nullptr;
   if(!Over)return TEXT("no such place");
   const double Away=FVector2D::Distance(*From,FVector2D(Over->X,Over->Z));
   if(Away<SpineLightsMinM||Away>SpineLightsMaxM)return TEXT("the place is not in sight from where the beat waits");
  }
 }
 else
 {
  if(Fs.QuietNight(SpToday))return TEXT("a calm night");
  if(Fs.RulesLive()&&!S47AlienAgenda::EyesKeep(Fs.Seed(),SpNight))return TEXT("the crew's eyes keep away tonight");
 }
 return nullptr;
}
bool FS47FreeformDirector::SpineVisit(const FString& Id,const FString& OverPlace,bool bOverTruck)
{
 // TOM-1127-22 (s47.spine.Weeks24b): as the scenario's owed visit asks for one (not forced: every rule of Eligible holds too).
 if(!M||!M->Freeform||!Event.IsEmpty()||SpineVisitRefusal(Id,OverPlace))return false;
 if(Id==TEXT("farm_lights"))
 {
  // The story's own place, through the draw's filter for lights seen from here (PickLightPlace's need, that place only): not one a
  // mission holds tonight, on the player's ground, 250 to 1600 m off. Start then marks it used, as for a drawn one.
  const FS47EventPlaces* Places=PlacesOf(M);
  if(!Places||OverPlace.IsEmpty())return false;
  FS47PlaceNeed Need;Need.Kind=Id;Need.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Array|ES47PlaceTrait::Lot;
  Need.MinM=SpineLightsMinM;Need.MaxM=SpineLightsMaxM;Need.FarShare=0;Need.bSameArea=true;Need.Only.Add(OverPlace);
  if(Places->Pick(Need,uint32(IncidentSerial)).Id!=OverPlace)
  {
   if(!bSpinePickSaid)
   {
    bSpinePickSaid=true;
    const FS47EventPlace* Over=Places->Find(OverPlace);
    UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: spine lights over %s refused by the place draw: %.0f m from the player (%.0f to %.0f), %s"),*OverPlace,Over?Places->DistanceFromPlayer(*Over):-1.,
     SpineLightsMinM,SpineLightsMaxM,Over?TEXT("or not on the player's ground, or held by a mission"):TEXT("no such place"));
   }
   return false;
  }
  bSpinePickSaid=false;
  NextLightPlace=OverPlace;
 }
 bSpineLight=true; // LIGHTS-ONE-20261203: the story's own visit is not refused for the night's light act (it takes it)
 const bool bSpineStarted=Start(Id,false);
 bSpineLight=false;
 if(!bSpineStarted)
 {
  if(Id==TEXT("farm_lights"))NextLightPlace.Empty();
  return false;
 }
 SpineIncident=IncidentId;bSpineOverTruck=bOverTruck&&Id==TEXT("dusk_orb");
 Changed();
 return true;
}
bool FS47FreeformDirector::Force(const FString& Id)
{
 const bool Good=M&&M->Flow&&M->Flow->bDevRun&&Start(Id,true);
 if(!Good&&Id==TEXT("roomlight_return")&&FParse::Param(FCommandLine::Get(),TEXT("S47ReactiveLightTest")))
 {
  const FVector At=M&&M->RoomLights?M->RoomLights->InteractionPoint(ReactiveRoom):FVector::ZeroVector;
  const FVector Pos=M&&M->Player?M->Player->Pos:FVector::ZeroVector;
  const FVector Cam=M&&M->Night?M->Night->GlimpseIn(true).Cam.Pos:FVector::ZeroVector;
  const FVector Forward=M&&M->Night?M->Night->GlimpseIn(true).Cam.Forward:FVector::ZeroVector;
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47 reactive Force rejected: enabled=%d definition=%d valid=%d serial=%d inputSerial=%d room=%s age=%.6f left=%d applied=%d near25=%d distance=%.6f inView120=%d inRoom=%d power=%d held=%d active=%d event=%s area=%s loaded=%d ready=%d eligible=%d player=%s camera=%s forward=%s"),bEnabled,Definition(Id)!=nullptr,ReactiveValid(),ReactiveSerial,M&&M->RoomLights?M->RoomLights->InputSerial():-1,*ReactiveRoom,ReactiveAge,bReactiveLeft,bReactiveApplied,Near(At,25),FVector2D::Distance({Pos.X,Pos.Z},{At.X,At.Z}),InView(At,120),M&&M->RoomLights?M->RoomLights->PlayerInRoom(ReactiveRoom):false,M&&M->Freeform?M->Freeform->HasPowerForReactiveLight():false,M&&M->Freeform?M->Freeform->Held():true,M&&M->Freeform?M->Freeform->Active():false,*Event,M&&M->Web?*M->Web->Area():TEXT("missing"),M&&M->Web?M->Web->IsLoaded():false,ReactiveReady(),Eligible(Id,true),*Pos.ToString(),*Cam.ToString(),*Forward.ToString());
 }
 return Good;
}
bool FS47FreeformDirector::TestBegin(const FString& Id)
{
 if(!M||!M->Flow||!M->Flow->bDevRun||!Start(Id,true))return false;
 bForcedEvent=false;return true;
}
bool FS47FreeformDirector::CancelForTest()
{if(!M||!M->Flow||!M->Flow->bDevRun)return false;Finish(false);return true;}
void FS47FreeformDirector::Apply()
{
 if(bApplied||Event.IsEmpty()||!M||!M->Freeform)return;
 // Acquisition can start after selection or before Continue. Keep the pending choice until recording ends.
 if(RecordingHoldsFault(Event,bForcedEvent,bEffectsApplied,M->Freeform->Jobs()))return;
 if(!bChoiceStored)
 {
  if(!M->Flow||M->Flow->bStarting||M->Flow->bRestoringNow)return;
  // Chosen a moment before the player turned the key: it waits for the key to come out. A developer run asks this too.
  if(!bForcedEvent&&!M->Flow->FreeformSaveBlock().IsEmpty())return;
  // M7-E: away from SARO no routine save is written (S47SaroSave::StationBlock). The event goes ahead; the save is asked for
  // and waits for the station, so a contact out there goes back to the last log filed.
  const bool bAway=!M->Flow->bDevRun&&!bTestSaveFails&&M->Flow->ManualSaveBlock()==S47SaroSave::StationOnly();
  if(bAway)M->Flow->RequestAutosave(false);
  else if(!M->Flow->bDevRun||bTestSaveFails)
  {
   FString Reason;
   if(bTestSaveFails||!M->Flow->AutosaveNow(&Reason))
   {
    // Nothing belonging to this event has touched the world yet, tip included: for the player it never happened.
    UE_LOG(LogS47FreeformDirector,Warning,TEXT("S47: Freeform pending event cancelled before effects: %s"),*Reason);
    Event.Empty();Stage=0;NextAt=ActiveTime+120;Changed();
    return;
   }
  }
  bChoiceStored=true;
 }
 bApplied=true;
 if(!bEffectsApplied)
 {
  // These mutate persistent gameplay state once. Recreating a saved incident's
  // presentation must never break a repaired feeder/relay, re-arm a cleared
  // anomaly or replay its initial warning/telex sound.
  bEffectsApplied=true;
  // Only now is the choice on disk: a tip that goes out here always has an event behind it.
  if(Event==TEXT("farm_lights")||Event==TEXT("town_lights"))
  {
   // Who rings it in follows where it is, not which of the two it was.
   const FS47EventPlaces* Places=PlacesOf(M);const FS47EventPlace* P=Places?Places->Find(LightPlace):nullptr;
   const FString Region=P?P->Region:FString(TEXT("land"));
   const bool bMotel=Region==TEXT("motel");
   const FString Caller=bMotel?TEXT("The night clerk at the Sierra Motor Court"):Region==TEXT("caliche")||Region==TEXT("diner")?TEXT("Somebody in town"):Region==TEXT("saro")?TEXT("A trucker on the highway"):Region==TEXT("farm")?TEXT("A caller on the county road"):TEXT("A rancher on the county road");
   const FString Tip=LightsTip((M->Freeform->Day()-1)/7,Caller,bMotel?FString(TEXT("the lot")):LightPlaceTitle(LightPlace));
   // TOM-1127-22 (s47.spine.Weeks24b): not for the spine's own visit: the player is standing there, and a spoken tip of a new place needs a take
   // PEAK-COMES-20261204: nor for the Peak's lights, which the player has in front of him
   if(!bPeakLights&&(SpineIncident.IsEmpty()||SpineIncident!=IncidentId))
    FS47FieldRadio::Report(M,Tip,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("lights"),LightPlace))); // CB-WALKIE-20261108 (DALEHINT-20261117: his word there)
   LightsBegan=M->Freeform->Clock();LightsHeldSaid=false; // EVENTS-WAIT-20261127
  }
  // LOOP-R4C: lights over the land mean something: the barn is heard within ten minutes (StepBarn)
  if(Event==TEXT("farm_lights")){BarnFrom=M->Freeform->Clock();UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: farm lights: the barn will be heard within %.0f min"),BarnLatest/60.);}
  // Woken for this, or simply there: a figure out at the array makes itself known at least this much.
  if(Event==TEXT("observer"))
  {
   // The sound always, where it is. The words only to someone outside and in earshot; nobody near, and the fence keeps it for the morning.
   if(M->Audio)M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.35f,.At=Anchor});
   if(HeardHere(M,Anchor,25,true)){if(M->UI)M->UI->Toast(TEXT("Something shifts out along the array fence. Then nothing."),5);}
   else DuskOrb.LeaveFor(TEXT("fence"),FString(),Anchor,M->Freeform->Clock());
  }
  if(Event==TEXT("roomlight_return"))
  {
   if(!ReactiveReady()||!M->RoomLights->SetEventLight(ReactiveRoom,ReactiveSerial)){Finish(false);return;}
   bReactiveApplied=true;ReactiveOnClock=M->Freeform->Clock();
   M->Freeform->RecordEvidence(FString::Printf(TEXT("roomlight-original-%d"),ReactiveSerial),FString::Printf(TEXT("LOCAL SWITCH ENTRY / %s / %s\nWall switch set to OFF. This is the last manual operation recorded before the later circuit readback."),*ReactiveRoom,*LightStamp(ReactiveOffClock)));
  }
  if(Event==TEXT("dusk_orb"))
  {
   if(M->Audio&&Near(FVector(-3,1,1),18)){FS47Sound O;O.Gain=.12f;O.At=FVector(-3,1,1);O.Dest=TEXT("radio");const auto H=M->Audio->Sfx(TEXT("alienRadio"),O);if(H&&M->Audio->Ctx)H.Src->Stop(M->Audio->Ctx->CurrentTime()+1.2);}
   // No line here (M7): the one line about them comes the first time they are close or in sight (Step), and never again.
  }
  // Marked ground somewhere the player is not looking: somebody saw it come down, and says so.
  if(Event==TEXT("landing_trace")&&!PlaceId.IsEmpty()&&!Near(Anchor,60))
  {
   const FString Tip=FString::Printf(TEXT("A rancher says something came down near %s a while ago, a flash and no sound. He would rather not go and look."),*LightPlaceTitle(PlaceId));
   FS47FieldRadio::Report(M,Tip,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("trace"),PlaceId))); // CB-WALKIE-20261108 (DALEHINT-20261117: his word there)
  }
  if(Instrument(Event)){M->Freeform->SetPhenomenon(Event);M->Freeform->SetAnomaly(true);}
  if(Event==TEXT("s03_failure")&&M->Freeform->Field)
  {
   M->Freeform->Field->TriggerServiceFault();
   if(!M->Freeform->Field->HasArrayFault()){Finish(false);return;}
   // N1110: the quiet, the relay and the answering gear are its script's; the old start was silent, so nothing stands in for it
   FS47EventCtx Fault;S47EventScript::Play(M,TEXT("s03_failure"),Fault);
  }
  // N1110: the steps above the station: the night goes still first, so the code holds the first step back while the script plays (the old timer if it cannot)
  if(Event==TEXT("roof_steps"))
  {
   FS47EventCtx Roof;Roof.Points.Add(TEXT("roof"),Anchor);
   if(S47EventScript::Play(M,TEXT("roof_steps"),Roof))SoundAt=3.5;
  }
  if(Event==TEXT("feeder_fault"))M->Freeform->SetPowerFault(true);
  if(Event==TEXT("service_presence")&&Stage==0)
  {
   if(M->Audio)M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.6f,.At=Anchor});
   const bool bDoorOpen=M->Web&&M->Web->IsDoorOpen(TEXT("doorEast")); // LOOP-R10B: the service door standing open is its way in
   if(bDoorOpen)UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: service_presence: the service door stands open; it comes in by it"));
   // TOM-LOCKS-20261117 (S47SaroLocks): locked, its handle is tried from the landing and the lock holds; the yard's visit keeps to its
   // usual places (the windows, the roof, the yard: the building rule's other ways stay)
   if(!bDoorOpen&&!S47SaroLocks::VisitorMayOpen(S47SaroLocks::LockedNow(M,TEXT("doorEast")))&&M->Audio&&M->Web)if(const FS47WebItem* Door=M->Web->Item(TEXT("doorEast")))
   {
    const FVector At=M->Web->ObjAt(Door->Node).WorldPosition();const FString Latch=M->Audio->Or(TEXT("door_latch"),TEXT("switch"));
    M->Audio->Sfx(Latch,FS47Sound{.Gain=.45f,.Rate=.85f,.At=At,.When=1.2f});M->Audio->Sfx(Latch,FS47Sound{.Gain=.4f,.Rate=.92f,.At=At,.When=1.6f});
    UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: service_presence: the service door is locked; its handle is tried, it keeps to the yard"));
   }
   if(HeardHere(M,Anchor,20,false)){if(M->UI)M->UI->Toast(bDoorOpen?TEXT("A heavy scrape at the service door. It is standing open."):TEXT("A heavy scrape beyond the service door. Something moves against the yard fence."),5);}
   else DuskOrb.LeaveFor(TEXT("gate"),FString(),Anchor,M->Freeform->Clock());
  }
  if(Event==TEXT("unsigned_telex")&&M->Audio)M->Audio->Sfx(TEXT("printer"),FS47Sound{.Gain=.25f,.At=FVector(-4,1,2)});
  if(S47SmallHints::Is(Event))S47SmallHints::Play(M,Event,Anchor);
  // M1-REACH-20261121 (audit gap 2): the small sounds at SARO (and the roof's steps, the empty car) leave a pencil mark on the field map and a line
  // in the notebook, where the player was when it came (S47Happenings.cpp: SmallTrace). Not F10's.
  FS47Happenings::SmallTrace(M,Event,bForcedEvent);
  // LOOP-R10B: the service door the night opened: left standing so, it is tonight's way in for the yard (ServiceDoorDraw)
  if(Event==TEXT("service_door_open")&&M->Web&&M->Web->IsDoorOpen(TEXT("doorEast"))){ServiceDoorDay=M->Freeform->Day();ServiceDoorPrev=-1;UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: service door open on day %d: left so, the yard comes in by it tonight"),ServiceDoorDay);}
  Changed();
 }
 // Rehydrate only presentation. Existing encounter brains, field originals,
 // component fault states and the next scheduled sound come from their saves.
 Draw();
}
void FS47FreeformDirector::Draw()
{
 if(!Effects->bBuilt||!Effects->CanTouchWorld())return;
 // Scene visibility can change after the one-shot Apply (including a save
 // restored on the road). Reconcile both native render and query collision
 // whenever the active incident is presented; no gameplay effect is replayed.
 if(Event==TEXT("landing_trace"))
 {
  if(!bTracePlaced){Effects->PlaceSample(Anchor);bTracePlaced=true;}
  const FS47Obj Here=Effects->SampleFor(Scene);
  Effects->Physical(Effects->IsRoadSample(Here)?Effects->Sample:Effects->SampleRoad,false);Effects->Physical(Here,!TraceRaked());
 }
 if(Event==TEXT("empty_car"))Effects->Physical(Effects->Car,true);
 if(auto* Orb=Effects->Orb.Get())
 {
  const int32 OrbSeed=DuskOrb.VisitSeed();const double OrbSeconds=DuskOrb.VisitSeconds();
  const double V=Event==TEXT("dusk_orb")?FS47DuskOrb::Visibility(Age,OrbSeconds):0;
  const bool Here=V>0&&M->Web->Area()==Scene;
  // ORB-ASCENT-20261124 (s47.orb.AscentSound): at the visit's end each climbs straight up and out of sight where it used to fade.
  const bool bAscent=FS47OrbAscent::On();
  const double Leave0=bAscent&&V>0&&OrbFleeAge<0?FS47DuskOrb::LeaveAge(Age,0,OrbSeed,OrbSeconds):-1;
  Orb->SetVisibility(Here);Orb->SetWorldScale3D(FVector(.85*(Event==TEXT("dusk_orb")&&!bAOrbsVisit&&S47FeltEvents::On()?S47FeltEvents::OrbSizeK:1.)*(Leave0>=0?FS47OrbAscent::Shown(Leave0,FS47OrbAscent::LeaveSeconds):V)));
  if(V>0)Orb->SetWorldLocation(S47Three::ToUE(OrbAt()+FVector(0,OrbFleeAge>=0?FS47DuskOrb::FleeRise(OrbFleeAge):Leave0>=0?FS47OrbAscent::Rise(Leave0,FS47OrbAscent::LeavePace):0.,0)));
  const bool Low=M->Flow&&M->Flow->Graphics.Effects==0;
  const bool bCalmOrb=M->Flow&&M->Flow->bCalmFlash;
  // SKY-FX-20261115: the orbs' shared drone and the world's answer (S47StrangeLight); their own hum and crackle stay OrbBuzz's.
  TArray<FVector> OrbAts;TArray<double> OrbShows;TArray<double> OrbDists;OrbDists.Init(TNumericLimits<double>::Max(),FS47DuskOrb::Count);
  // FELT-EVENTS-20261204 (s47.events.Felt): bigger and brighter, and the yard lamps under one flicker as it passes (1 each, else)
  const bool bFeltOrb=Event==TEXT("dusk_orb")&&!bAOrbsVisit&&S47FeltEvents::On();
  const double FeltSize=bFeltOrb?S47FeltEvents::OrbSizeK:1.,FeltBright=bFeltOrb?S47FeltEvents::OrbBrightK:1.,FeltLight=bFeltOrb?S47FeltEvents::OrbLightK:1.;
  const FVector OrbEar=M->Player?S47Three::ToThree(M->Player->EyeUE()):FVector(1e5,0,0);
  for(int32 I=0;I<FS47DuskOrb::Count;++I)
  {
   auto* Fx=Effects->OrbFx[I].Get();auto* L=Effects->OrbLight[I].Get();if(!Fx||!L)continue;
   const double Leave=bAscent&&OrbFleeAge<0?FS47DuskOrb::LeaveAge(Age,I,OrbSeed,OrbSeconds):-1;
   const double Own=Leave>=0?FS47OrbAscent::Shown(Leave,FS47OrbAscent::LeaveSeconds):FS47DuskOrb::Presence(Age,I,OrbSeed,OrbSeconds);
   const bool Use=Here&&I<DuskOrb.VisitLights()&&Own>0&&(!Low||I==0);
   if(OrbFleeAge<0&&Leave<0)Effects->OrbAscending[I]=false;
   auto* Film=Effects->OrbFilm[I].Get();
   if(!Use){Effects->OrbBuzz[I].Frame(M->Audio,false,FVector::ZeroVector,FVector::ZeroVector,0,FApp::GetDeltaTime());if(Fx->IsActive())Fx->DeactivateImmediate();L->SetVisibility(false);if(Film&&I>0)Film->SetVisibility(false,false);continue;}
   if(!Fx->IsActive())Fx->Activate(true);
   Fx->SetVisibility(OrbLightProbe==0);
   // A startled orb goes first; the others follow a beat apart.
   const double Flee=OrbFleeAge>=0?FMath::Max(0.,OrbFleeAge-I*.12):-1;
   const FVector At=OrbAt(I)+FVector(0,Flee>=0?FS47DuskOrb::FleeRise(Flee):Leave>=0?FS47OrbAscent::Rise(Leave,FS47OrbAscent::LeavePace):0.,0);
   const double Looking=Flee>=0||Leave>=0?0.:FS47DuskOrb::ScanLevel(S47SaroAnchors::FlightAge(IncidentSerial,Age),I,OrbSeed);
   // ORB-ASCENT-20261124: the climb is heard from its start, startled or at the visit's end (one boom for those going together)
   if(bAscent&&(Flee>=0||Leave>=0)&&!Effects->OrbAscending[I])
   {
    Effects->OrbAscending[I]=true;
    Effects->Ascent.Begin(M->Audio,OrbAt(I),OrbEar,Flee>=0?FS47DuskOrb::FleeSeconds:FS47OrbAscent::LeaveSeconds,Flee>=0?1.:FS47OrbAscent::LeavePace,Flee>=0?Flee:Leave,uint32(OrbSeed*7+I*31+DuskOrb.VisitsSoFar()*101));
   }
   const double Pulse=.86+.14*FMath::Sin(Age*3.1+I)*FMath::Sin(Age*1.3+I*.7);
   const double Show=Own*(I==0?1.:.7)*(Flee>=0?FMath::Clamp(1.-Flee/FS47DuskOrb::FleeSeconds,0.,1.):1.);
   Fx->SetWorldLocation(S47Three::ToUE(At));
   // PLAYTEST-D74-20261115 (Tom: «lys droner» should be heard near): a faint hum and crackle at the orb, louder the nearer.
   // SCEN-ARRAYORBS-20261121 (the brief: «summingen slutter brått»): in the scenario's visits the hum stops dead as they go up.
   if(bAOrbsVisit&&Flee>=0){if(Effects->OrbBuzz[I].Playing())Effects->OrbBuzz[I].Stop(.03);}
   else Effects->OrbBuzz[I].Frame(M->Audio,M->Player!=nullptr,At,M->Player?M->Player->Pos:At+FVector(1e5,0,0),Show,FApp::GetDeltaTime());
   if(Film&&I>0){Film->SetWorldLocation(S47Three::ToUE(At));Film->SetWorldScale3D(FVector(.6*Show*FeltSize));Film->SetVisibility(Show>0,false);}
   // SKY-FX-20261115: each its own pale colour, a rare flicker, and going it shrinks as it dims.
   const int32 OrbOwn=OrbSeed*7+I*31;const double Flick=bCalmOrb?1.:S47StrangeLook::Flicker(Age,OrbOwn);const FLinearColor OrbTint=S47StrangeLook::Tint(OrbOwn,Age);
   Fx->SetVariableLinearColor(TEXT("User.OrbColor"),OrbTint*FLinearColor(1.f,.86f,.66f));
   Fx->SetVariableFloat(TEXT("User.Phase"),float(Age+I*2.));Fx->SetVariableFloat(TEXT("User.Brightness"),float(Show*Flick*(1.+.3*Looking)*FeltBright));Fx->SetVariableFloat(TEXT("User.Size"),float((I==0?90.:62.)*FeltSize*S47StrangeLook::LeaveSize(FMath::Min(1.,Show/(I==0?1.:.7)))));
   L->SetWorldLocation(S47Three::ToUE(At+(Flee>=0||Leave>=0?FVector::ZeroVector:FS47DuskOrb::LightOffset(S47SaroAnchors::FlightAge(IncidentSerial,Age),I,OrbSeed))));L->SetIntensity(float((Flee>=0?2400.:900.)*Show*Pulse*Flick*(1.+.6*Looking)*FeltLight));L->SetVisibility(Show>0&&OrbLightProbe!=2);
   if(bFeltOrb&&Show>.3)
   {
    S47FeltEvents::OrbOver(At);
    if(!Felt.bOrbLogged&&M->Player){Felt.bOrbLogged=true;const FVector Eye=S47Three::ToThree(M->Player->EyeUE());UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt dusk_orb: light %d at %.0f m, %.1f deg over the eye, size x%.1f, light x%.1f%s"),I,FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Eye.X,Eye.Z)),FMath::RadiansToDegrees(FMath::Atan2(At.Y-Eye.Y,FMath::Max(.1,FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Eye.X,Eye.Z))))),FeltSize,FeltLight,Felt.bOrbHeld?TEXT(" (held at the window, not moved)"):TEXT(""));}
   }
   L->SetLightColor(S47Three::Hex(0xffc98a)*.6f+OrbTint*FLinearColor(1.f,.86f,.66f)*.4f);
   OrbAts.Add(At);OrbShows.Add(Show);if(Show>0)OrbDists[I]=FVector::Distance(At,OrbEar);
  }
  // One orb at a time throws shadows, the nearest within 60 m (Low effects: none); the light wanders, so they move.
  S47StrangeLook::PickShadows(OrbDists,Low?0:1,S47StrangeLook::Tune(ES47StrangeKind::Orb).ShadowM,Effects->OrbShadowPick);
  for(int32 I=0;I<FS47DuskOrb::Count;++I)
  {
   const bool bWant=Effects->OrbShadowPick.IsValidIndex(I)&&Effects->OrbShadowPick[I]&&OrbLightProbe==0;
   if(bWant!=Effects->OrbShadow[I])if(auto* L=Effects->OrbLight[I].Get()){L->SetCastShadows(bWant);Effects->OrbShadow[I]=bWant;}
  }
  // SCEN-ARRAYORBS-20261121: the fourth, standing over the truck from the scenario's third evening; up with the others when they go.
  {
   FVector TAt=FVector::ZeroVector;double TShow=0;
   const bool bT=Here&&M->Player!=nullptr&&ArrayOrbsTruck(TAt,TShow)&&TShow>0;
   if(Effects->bTruckRig)
   {
    if(bT){TArray<FS47StrangeLights::FSlot> Slot;FS47StrangeLights::FSlot S;S.At=TAt;S.Show=TShow;S.Size=.8;S.Seed=OrbSeed*7+97;Slot.Add(S);Effects->TruckRig.Frame(Slot,M->Player->EyeUE(),M->Player->ForwardUE(),Age,Low,bCalmOrb);}
    else Effects->TruckRig.Hide();
   }
   // ORB-ASCENT-20261124: up with the others, in their boom
   if(OrbFleeAge<0)Effects->OrbAscending[FS47DuskOrb::Count]=false;
   else if(bAscent&&bT&&!Effects->OrbAscending[FS47DuskOrb::Count])
   {
    Effects->OrbAscending[FS47DuskOrb::Count]=true;const double TFlee=FMath::Max(0.,OrbFleeAge-.2);
    Effects->Ascent.Begin(M->Audio,TAt-FVector(0,FS47DuskOrb::FleeRise(TFlee),0),OrbEar,FS47DuskOrb::FleeSeconds,1.,TFlee,uint32(OrbSeed*7+97));
   }
   if(bT&&OrbFleeAge<0)Effects->TruckBuzz.Frame(M->Audio,true,TAt,M->Player->Pos,TShow,FApp::GetDeltaTime());
   else if(Effects->TruckBuzz.Playing())Effects->TruckBuzz.Stop(OrbFleeAge>=0?.03:.25);
   if(bT){OrbAts.Add(TAt);OrbShows.Add(TShow);}
  }
  if(bAOrbsVisit&&OrbFleeAge>=0)Effects->OrbSound.Stop(.05); // (SCEN-ARRAYORBS-20261121: their drone stops dead too)
  else Effects->OrbSound.Frame(M,Here&&M->Player!=nullptr,OrbAts,OrbShows,OrbEar,FApp::GetDeltaTime(),TOptional<FVector>(),4);
 }
 const bool Farm=Event==TEXT("farm_lights")||Event==TEXT("town_lights");
 const bool Sky=Event==TEXT("response_lights")||Event==TEXT("flyover")||(Farm&&SameScene());
 // Sized for how they are seen: half a kilometre off at the farm, a street or two away in town.
 const double FarmScale=Event==TEXT("farm_lights")||bPeakLights?3.5:1.1; // (PEAK-COMES-20261204: the Peak's at the farm's size, a few hundred metres off)
 // Eight lights, wide enough to read as many from half a kilometre. They drift, never answer the viewer.
 // Once someone comes close they go straight up, staggered, and are out of sight within seconds.
 auto FarmAt=[&](int32 I){const double T=Age*.05+I*1.7;const double Up=OrbFleeAge>=0?FMath::Square(FMath::Max(0.,OrbFleeAge-I*.1))*40:0;return Anchor+FVector(0,Up,0)+FVector((I<3?(I-1)*22.:(I-5)*11.)+FMath::Sin(T)*8,(I%3)*5.-8+FMath::Sin(Age*.13+I)*4,FMath::Cos(T*.7)*14);};
 const float FarmFade=float(FMath::Min(FMath::Clamp(Age/12.,0.,1.),FMath::Clamp((240.-Age)/20.,0.,1.)));
 for(int32 I=0;I<Effects->FarmExtra.Num();++I)if(auto* C=Effects->FarmExtra[I].Get())
 {
  C->SetVisibility(Sky&&Farm);if(!(Sky&&Farm))continue;
  C->SetWorldScale3D(FVector(FarmScale));
  C->SetWorldLocation(S47Three::ToUE(FarmAt(I+3)));
  if(auto* Mat=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))){const FLinearColor Glow=S47Three::Hex(I%2?0xffe9df:0xffd9a8);Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::Black);Mat->SetVectorParameterValue(TEXT("Emissive"),Glow*FarmFade*float(70+25*FMath::Sin(Age*.7+I)));Mat->SetScalarParameterValue(TEXT("EmissivePower"),1);}
 }
 if(Effects->Ufo)
 {
  if(Event==TEXT("close_pass")&&M->Web->Area()==Scene)
  {
   FS47UfoPresentation::FFrame F;
   const double Near=FMath::Clamp(1.-FMath::Abs(Age-30.)/16.,0.,1.);
   F.Position=ClosePassAt(Anchor,Age);
   F.GroundTarget=FVector(F.Position.X,US47Night::SaroFloorAt(M->Web,F.Position.X,F.Position.Z),F.Position.Z);
   F.Forward=FVector(1,0,0);F.Seconds=Age;F.Width=8;F.Beam=.4+.55*Near;F.NearWhite=Near*.7;
   F.Opacity=FMath::Min(FMath::Clamp(Age/2.,0.,1.),FMath::Clamp((65.-Age)/5.,0.,1.));
   F.bCalm=M->Flow&&M->Flow->bCalmFlash;Effects->Ufo->Show(F);
   // SKY-FX-20261115: the craft has its beam and lights; this adds the crackle near it and the world's answer under it.
   if(M->Player)Effects->PassSound.Frame(M,true,{F.Position},{F.Opacity},S47Three::ToThree(M->Player->EyeUE()),FApp::GetDeltaTime(),F.GroundTarget);
  }
  else{Effects->Ufo->Hide();Effects->PassSound.Frame(M,false,{},{},FVector::ZeroVector,FApp::GetDeltaTime());}
 }
 for(int32 I=0;I<4&&I<Effects->Parts.Num();++I)if(auto* C=Effects->Parts[I].Get())
 {
  const bool Hull=I==0;C->SetVisibility(Sky&&(!Hull||Event==TEXT("close_pass")));
  while(Effects->LampScale.Num()<=I)Effects->LampScale.Add(Effects->Parts[Effects->LampScale.Num()].IsValid()?Effects->Parts[Effects->LampScale.Num()]->GetComponentScale():FVector::OneVector);
  if(!Hull)C->SetWorldScale3D(Farm?FVector(FarmScale):Effects->LampScale[I]);
  const double Side=Event==TEXT("response_lights")?0:Age*(Event==TEXT("close_pass")?2.3:5.);
  const FVector Centre=Anchor+FVector(Side,FMath::Sin(Age*.2)*.6,0);
  // The close-pass hull and its lamps share one transform. Three bounded
  // underside positions stay within the eight-metre hull instead of trailing
  // a displaced hull ten metres to the side of an unrelated light line.
  const FVector AttachedLamps[]={FVector(-2.55,-Effects->HullLampDrop,-1.35),FVector(2.55,-Effects->HullLampDrop,-1.35),FVector(0,-Effects->HullLampDrop,2.7)};
  const FVector Offset=Hull?FVector::ZeroVector:Event==TEXT("close_pass")?AttachedLamps[I-1]:FVector((I-2)*5.,(FMath::Sin(Age*.2+I)-FMath::Sin(Age*.2))*.6,0);
  const FVector At=Farm&&!Hull?FarmAt(I-1):Centre+Offset;
  C->SetWorldLocation(S47Three::ToUE(At)-(Hull?Effects->HullCentreOffsetUE:FVector::ZeroVector));
  if(!Hull)if(auto* Mat=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
  {
   // Slow independent lamps; honour calm-flash preference by keeping a steady output.
   const float On=M&&M->Flow&&M->Flow->bCalmFlash?1.f:float(.65+.35*FMath::Sin(Age*(bControlled?1.1:.6)+I*2.));
   Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(I==2?0xffe9df:0xff4936));
   Mat->SetScalarParameterValue(TEXT("EmissivePower"),Farm?1.f:5*On);
   Mat->SetVectorParameterValue(TEXT("Emissive"),Farm?S47Three::Hex(0xffe9df)*FarmFade*80*On:S47Three::Hex(I==2?0xffe9df:0xff4936)); // Without this colour the power lights nothing.
  }
  if(!Hull&&Effects->Lights.IsValidIndex(I-1))if(auto* L=Effects->Lights[I-1].Get())
  {L->SetWorldLocation(S47Three::ToUE(At));L->SetIntensity(0.f);}
 }
 // SKY-FX-20261115 (Tom, d74): what is seen of the low lights and the response/flyover lamps is S47StrangeLight's: a hot core, a
 // soft halo and lit air, a real light on the roof and the ground under each (the two nearest throw shadows that move as they
 // drift), a slow breath and a rare flicker, a pale colour of each one's own. Fleeing they shrink and dim as they go up. The spheres
 // placed above stay where they are for sight, PhotoParts and the field camera's frame. And the sound: the drone, the crackle near,
 // and the wiring and the dogs once they come within 220 m.
 {
  const TArray<UStaticMeshComponent*> LowMeshes=Effects->LowMeshes();
  // SKY-FLICKER-20261125: s47.fx.FilmNoDepth read each frame (F10's before and after; a no-op when nothing changes)
  if(Effects->bLowRig)for(UStaticMeshComponent* C:LowMeshes)S47SkyFlicker::FilmOnly(C,Effects->bLowFilmShown);
  const bool bShownHere=Sky&&SameScene()&&M->Player!=nullptr;
  const bool bLowFx=M->Flow&&M->Flow->Graphics.Effects==0,bCalmLow=M->Flow&&M->Flow->bCalmFlash;
  TArray<FS47StrangeLights::FSlot> Slots;TArray<FVector> Ats;TArray<double> Shows;
  const int32 Seed0=int32(FMath::Fmod(FMath::Abs(Anchor.X*3.+Anchor.Z*7.),100000.));
  for(int32 K=0;K<LowMeshes.Num();++K)
  {
   const UStaticMeshComponent* C=LowMeshes[K];
   FS47StrangeLights::FSlot S;S.Seed=Seed0+K*17;
   if(bShownHere&&C->IsVisible())
   {
    S.At=S47Three::ToThree(C->GetComponentLocation());
    const double Flee=OrbFleeAge>=0?FMath::Clamp(1.-FMath::Max(0.,OrbFleeAge-K*.1)/4.,0.,1.):1.;
    S.Show=Farm?double(FarmFade)*Flee:1.;
    S.Size=Farm?FarmScale/3.5:.35;
    if(!Farm)S.Color=S47Three::Hex(K==1?0xffe9df:0xff4936);
    if(!Farm)S.Role=K==1?2:1; // SKY-FLICKER-20261125: the white one the strobe's double flash, the red ones beacons (S47SkyFlicker.h)
   }
   Slots.Add(S);Ats.Add(S.At);Shows.Add(S.Show);
  }
  // UFO-BODIES-20261203 (s47.craft.Bodies 1): the response and flyover lamps (a ten-metre line, Parts 1..3 above) sit under one dark
  // body by the event's place, on the same centre and drift; the spheres, the lights and what sight and the camera read are as before
  if(bShownHere&&!Farm&&(Event==TEXT("response_lights")||Event==TEXT("flyover"))&&S47CraftBody::On())
  {
   const double Side=Event==TEXT("response_lights")?0:Age*5.;
   FS47CraftBody::FFrame Bf;Bf.CentreUE=S47Three::ToUE(Anchor+FVector(Side,FMath::Sin(Age*.2)*.6,0));Bf.ForwardUE=FVector(1,0,0);
   Bf.SizeM=17;Bf.Seconds=Age;Bf.Lamp=S47Three::Hex(0xff4936);Bf.BankDeg=3.*FMath::Sin(Age*.2);
   // the three lamps where they were just placed (Parts 1..3), with their glow: under the belly or outside the footprint
   for(int32 I=1;I<4&&I<Effects->Parts.Num();++I)if(const UStaticMeshComponent* C=Effects->Parts[I].Get())Bf.Lights.Add(FVector4(C->GetComponentLocation(),FMath::Max(40.,C->GetComponentScale().GetMax()*50.)));
   if(Bf.Lights.IsEmpty())Bf.LiftK=.6;
   Bf.Opacity=FMath::Clamp(Age/2.,0.,1.);
   Effects->FlyBody.Show(M->Web.Get(),uint32(Seed0)+(Event==TEXT("flyover")?7u:3u),Bf);
  }
  else Effects->FlyBody.Hide();
  if(Effects->bLowRig){if(bShownHere)Effects->LowRig.Frame(Slots,M->Player->EyeUE(),M->Player->ForwardUE(),Age,bLowFx,bCalmLow);else Effects->LowRig.Hide();}
  const FVector LowEar=M->Player?S47Three::ToThree(M->Player->EyeUE()):FVector::ZeroVector;
  const FS47EventPlaces* LowPlaces=PlacesOf(M);const FS47EventPlace* LowPlace=Farm&&LowPlaces?LowPlaces->Find(LightPlace):nullptr;
  Effects->LowSound.Frame(M,bShownHere,Ats,Shows,LowEar,FApp::GetDeltaTime(),TOptional<FVector>(),LowPlace?LowPlace->Up:20.);
  // READABLE-FAR-20261127 (PLAY-1126-03, Tom 26 Nov: the lights over the farm came up only as he drove into SARO's area at the motel):
  // the low lights are drawn above only in their own scene (Sky's SameScene, and bShownHere); from every other area of the land
  // they stand as far points where they are, in the area's own terms, until he comes into theirs.
  TArray<S47ReadableFar::FPoint> Far;
  if(Farm&&!bShownHere&&S47ReadableFar::On()&&M->Player&&M->Web)
  {
   // the anchor's own ground, as EventDistance reads it: the place's area when it has one
   FString FarLeg=Scene;
   if(!PlaceId.IsEmpty()&&M->Freeform&&M->Freeform->EventPlaces)if(const FS47EventPlace* FarPlace=M->Freeform->EventPlaces->Find(PlaceId))FarLeg=FS47EventPlaces::AreaOf(*FarPlace);
   double Rx=0,Rz=0;FVector Ground;
   if(S47OpenLand::RoadOf(FarLeg,Anchor.X,Anchor.Z,Rx,Rz)&&S47ReadableFar::GroundHere(M,Rx,Rz,Ground))
   {
    const double Up=LowPlace?LowPlace->Up:28.;
    const FVector Shift=FVector(Ground.X,Ground.Y+Up,Ground.Z)-Anchor; // the scene's terms to this area's
    const double Away=FVector2D::Distance(FVector2D(Ground.X,Ground.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
    if(S47ReadableFar::FarWanted(true,false,Away))
     for(int32 K=0;K<8;++K)
     {
      const double Flee=OrbFleeAge>=0?FMath::Clamp(1.-FMath::Max(0.,OrbFleeAge-K*.1)/4.,0.,1.):1.;
      S47ReadableFar::FPoint P;P.At=FarmAt(K)+Shift;P.Glow=double(FarmFade)*Flee;P.Colour=S47Three::Hex(K%3==1?0xffe2c4:0xffe9df);
      Far.Add(P);
     }
   }
  }
  S47ReadableFar::Show(M,TEXT("lights"),Far);
 }
}
void FS47FreeformDirector::RoomLightInput(const FString& Room,int32 Serial,bool Off)
{
 if(!bEnabled||!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->RoomLights||Serial!=M->RoomLights->InputSerial()||M->RoomLights->ManualEnabled(Room)==Off)return;
 if(Event==TEXT("roomlight_return"))Finish(false);
 ReactiveRoom=Off?Room:FString();ReactiveSerial=Off?Serial:0;ReactiveAge=0;
 ReactiveOffClock=M->Freeform->Clock();ReactiveOnClock=0;bReactiveLeft=bReactiveApplied=bReactiveInspected=false;Changed();
}
bool FS47FreeformDirector::ReactiveValid() const
{
 return M&&M->IsFreeform()&&M->RoomLights&&!ReactiveRoom.IsEmpty()&&ReactiveSerial>0&&M->RoomLights->InputSerial()==ReactiveSerial&&!M->RoomLights->ManualEnabled(ReactiveRoom);
}
bool FS47FreeformDirector::ReactiveReady() const
{
 return ReactiveValid()&&!bReactiveApplied&&bReactiveLeft&&ReactiveAge>=60&&M->Night&&!Near(M->RoomLights->InteractionPoint(ReactiveRoom),25)&&M->Freeform&&M->Freeform->HasPowerForReactiveLight()&&!M->RoomLights->PlayerInRoom(ReactiveRoom)&&!InView(M->RoomLights->InteractionPoint(ReactiveRoom),120);
}
void FS47FreeformDirector::StepReactive(double Dt)
{
 if(ReactiveRoom.IsEmpty())return;
 if(!ReactiveValid()||(bReactiveApplied&&!M->RoomLights->EventLightMatches(ReactiveRoom,ReactiveSerial)))
 {
  if(Event==TEXT("roomlight_return"))Finish(false);
  ReactiveRoom.Empty();ReactiveSerial=0;Changed();return;
 }
 if(!bReactiveApplied)
 {
  ReactiveAge+=Dt;
  // A turn away is insufficient: the player must physically leave the room.
  if(!bReactiveLeft&&!M->RoomLights->PlayerInRoom(ReactiveRoom)){bReactiveLeft=true;Changed();}
 }
}
FString FS47FreeformDirector::InspectRoomLight(const FString& Room)
{
 if(!bEnabled||!ReactiveValid()||Room!=ReactiveRoom||!bReactiveApplied||!M->RoomLights->EventLightMatches(Room,ReactiveSerial)||!M->Freeform||M->Freeform->Held()||!M->Freeform->HasPowerForReactiveLight()||!M->RoomLights->PlayerInRoom(Room)||!M->Player||!M->Inter)return {};
 const FString Id=TEXT("roomlight:")+Room;
 if(!Near(M->RoomLights->InteractionPoint(Room),2.2)||M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())!=Id)return {};
 const FString Text=FString::Printf(TEXT("\nRETAINED CHECK / OFF entry: %s. The wall switch remains OFF, but the ceiling light is ON. Supply is present; no intervening switch operation is recorded. Both entries are in the case archive."),*LightStamp(ReactiveOffClock));
 if(!bReactiveInspected)
 {
  bReactiveInspected=true;
  M->Freeform->RecordEvidence(FString::Printf(TEXT("roomlight-control-%d"),ReactiveSerial),FString::Printf(TEXT("LOCAL CIRCUIT READBACK / %s / %s\nORIGINAL: roomlight-original-%d\n%s"),*Room,*LightStamp(M->Freeform->Clock()),ReactiveSerial,*Text));
  if(Event==TEXT("roomlight_return"))Finish(true,Text);else Changed();
 }
 return Text;
}
bool FS47FreeformDirector::LiveHere(double Radius,FString& OutId,FString& OutKey) const
{
 const double Clock=M&&M->Freeform?M->Freeform->Clock():0.;
 if(Missions&&Missions->HoldsSlot()&&Missions->NearFarm(Radius)){OutId=TEXT("alderete_barn");OutKey=FString::Printf(TEXT("alderete_barn@%d"),FS47FreeformSession::NightOf(Clock));return true;}
 if(Event.IsEmpty()||!SameScene()||!(bSeen||Near(Anchor,Radius)))return false;
 OutId=Event;OutKey=FString::Printf(TEXT("%s@%.0f"),*Event,FMath::RoundToDouble((Clock-Age)/60.));
 return true;
}
bool FS47FreeformDirector::SameScene() const
{
 if(!M||!M->Web)return false;
 const FString Here=M->Web->Area();
 // On foot in town is the diner's area and in the truck it is the road's: one street either way.
 const auto Town=[](const FString& A){return A==TEXT("road")||A==TEXT("diner");};
 return Here==Scene||(Town(Here)&&Town(Scene));
}
bool FS47FreeformDirector::TraceRaked() const
{
 const FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&Event==TEXT("landing_trace")&&!PlaceId.IsEmpty()&&F->Visitors&&F->EventPlaces&&F->Visitors->Cleared(PlaceId,F->EventPlaces->LastNight(PlaceId));
}
FString FS47FreeformDirector::TipLine() const
{
 if(Event==TEXT("farm_lights")||Event==TEXT("town_lights"))return FString(TEXT("RADIO TIP: LIGHTS REPORTED LOW OVER "))+LightPlaceTitle(LightPlace).ToUpper()+TEXT(". TAKE THE CAMERA AND GO LOOK.");
 return FString();
}
void FS47FreeformDirector::TestLightsTonight(){if(M&&M->Freeform){SeenDay=M->Freeform->Day();LightRollDay=ThreatRollDay=MajorRollDay=SeenDay;PendingThreatNight=PendingMajorNight=0;PendingLightNight=SeenDay;LightAfter=0;NextAt=0;RestUntil=0;}}
void FS47FreeformDirector::RestFor(double Seconds){RestUntil=FMath::Max(RestUntil,ActiveTime+Seconds);}
void FS47FreeformDirector::NoteDanger()
{
 if(!M||!M->Freeform)return;
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 if(DangerNight!=Night){DangerNight=Night;DangerCount=0;}
 ++DangerCount;Changed();
}
int32 FS47FreeformDirector::DangerTonight() const{return M&&M->Freeform&&DangerNight==FS47FreeformSession::NightOf(M->Freeform->Clock())?DangerCount:0;}
// FIELD-SOURCES-20261114 trinn 2: the night's cap from director.json; a Story night keeps the one it had (Story is not touched)
int32 FS47FreeformDirector::PointOutLimit() const{return M&&M->Rhythm?M->Rhythm->Data().PointOutPerNight:1;}
void FS47FreeformDirector::NotePointOut(int32 Night)
{
 if(Night<=0)return;
 if(PointNight!=Night){PointNight=Night;PointCount=0;}
 ++PointCount;
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: director: pointed out at the land, night %d (%d of %d)"),Night,PointCount,PointOutLimit());
 if(M)Changed();
}
void FS47FreeformDirector::FillPointOuts(int32 Night)
{
 if(Night<=0)return;
 if(PointNight!=Night){PointNight=Night;PointCount=0;}
 PointCount=FMath::Max(PointCount+1,PointOutLimit());
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: director: night %d pointed out at the land whole (%d of %d)"),Night,PointCount,PointOutLimit());
 if(M)Changed();
}
bool FS47FreeformDirector::TierAllowsAt(ES47Allowed Need,double Clock,int32 Night){return S47NightTiers::Allows(Need,FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,Night);}
// DARK-OUT-20261117: what a slip points at is out on the land, where the player would go: the county's tier (S47NightTiers::AtPlace).
bool FS47FreeformDirector::MayPointAt(const FString& EventId,double Clock,int32 Night) const
{
 const FS47RhythmEvent* E=M&&M->Rhythm?M->Rhythm->Data().Find(FName(*EventId)):nullptr;
 return S47NightTiers::AllowsAt(E?E->Tier:ES47Allowed::Full,FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,Night,true);
}
void FS47FreeformDirector::FillRhythm(FS47RhythmNow& Out) const
{
 Out.RestLeft=FMath::Max(0.,RestUntil-ActiveTime);Out.MinorLeft=MinorLeft;Out.InvestLeft=InvestLeft;Out.SkyLeft=SkyLeft;Out.DangerTonight=DangerTonight();
 for(const auto& Pair:LastDays)Out.LastDays.Add(FName(*Pair.Key),Pair.Value);
 const auto Drew=[&Out](const TCHAR* Key,int32 Rolled,int32 Pending){if(Rolled>=Out.Day)Out.Draws.Add(Key,Pending==Out.Day?1:0);};
 Drew(TEXT("pendingThreatNight"),ThreatRollDay,PendingThreatNight);Drew(TEXT("pendingMajorNight"),MajorRollDay,PendingMajorNight);Drew(TEXT("pendingLightNight"),LightRollDay,PendingLightNight);Drew(TEXT("pendingObserverNight"),ObserverRollDay,PendingObserverNight);Drew(TEXT("pendingSiteNight"),SiteRollDay,PendingSiteNight);
 if(!Event.IsEmpty())Out.Busy=FName(*Event);
}
void FS47FreeformDirector::StepGroup(double Dt)
{
 if(!M||!M->Night||!M->Night->Glimpses)return;auto G=M->Night->Glimpses;
 if(GroupRestore){G->RestoreControlled(GroupRestore);GroupRestore.Reset();}
 auto Input=M->Night->GlimpseIn(true);Input.bOk=true;Input.bHeld=!M->Freeform||M->Freeform->Held();Input.May=false;Input.Scene=M->Web?M->Web->Area():FString();
 G->ControlledStep(Dt,Input);
}
bool FS47FreeformDirector::RollNightChoice(int32 Day,int32 FirstDay,float Chance,int32& RolledDay,int32& PendingNight)
{
 if(Day<FirstDay||RolledDay>=Day)return false;
 RolledDay=Day;PendingNight=Random.FRand()<Chance?Day:0;return true;
}
bool FS47FreeformDirector::ExpireNightChoices(int32 Day,bool bNight)
{
 bool ChangedChoice=false;
 for(int32* Pending:{&PendingThreatNight,&PendingMajorNight,&PendingLightNight,&PendingObserverNight,&PendingSiteNight,&PendingMysteryNight})
  if(*Pending>0&&(!bNight||*Pending!=Day)){*Pending=0;ChangedChoice=true;}
 return ChangedChoice;
}
bool FS47FreeformDirector::StartPendingNightChoice(const FString& Id,int32 Day,int32& PendingNight)
{
 // Selection survives a trip away, a busy native actor or a cooldown. All
 // normal gates still apply, and retries only happen at scheduler intervals.
 if(PendingNight!=Day||!Eligible(Id,false)||!Start(Id,false))return false;
 PendingNight=0;Changed();return true;
}
double FS47FreeformDirector::HoldLightsForWatch(double At,double WatchUp,double WatchSuggested)
{
 // FELT-WEEK1-20261114 (→ M1, M3; the critic, 14 November): «go and look» and «be back in the control room» on the same half hour.
 const double From=WatchUp-45./60.,Until=WatchSuggested+10./60.;
 if(At<From||At>Until)return At;
 const double Held=FMath::Max(26.+20./60.,Until+5./60.);
 return Held>LightsLatest+1e-6?-1.:FMath::Min(Held,LightsLatest);
}
bool FS47FreeformDirector::HoldLightsTonight()
{
 double Up=0,Suggested=0;
 if(!M||!M->Freeform||!M->Freeform->NightWatchOpen(Up,Suggested))return false;
 const double Hour=FMath::Fmod(M->Freeform->Clock(),86400.)/3600.,At=Hour<12?Hour+24:Hour;
 const double Held=HoldLightsForWatch(At,Up,Suggested);
 if(Held==At)return false;
 if(Held<0){PendingLightNight=0;bLightOwed=true;}else LightAfter=Held;
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: the lights tip at %.2f h waits for the night watch (up %.2f h): %s"),At,Up,Held<0?TEXT("the next night"):*FString::Printf(TEXT("%.2f h"),Held));
 Changed();return true;
}
void FS47FreeformDirector::RollTonight(int32 Day)
{
 // A calm night draws nothing at all. The rest grow slowly with the nights played; lights stay as they were.
 const bool bCalm=M&&M->Freeform&&M->Freeform->QuietNight(Day);
 const double Growing=M&&M->Freeform&&M->Freeform->RulesLive()?FS47NightRhythm::Threat(Day):1.;
 const auto Chance=[this,bCalm](float Usual){return TestDice>=0?TestDice:bCalm?0.f:Usual;};
 const auto Per=[this](const TCHAR* Id,float Usual){return M&&M->Rhythm?M->Rhythm->PerNight(Id,Usual):Usual;};
 bool bAny=RollNightChoice(Day,2,Chance(Per(TEXT("service_presence"),.35f)*float(Growing)),ThreatRollDay,PendingThreatNight);
 bAny|=RollNightChoice(Day,4,Chance(Per(TEXT("close_pass"),.10f)*float(Growing)),MajorRollDay,PendingMajorNight);
 // FELT-WEEK1-20261114: lights held past their hour for the night watch come on the next night that can have them (never a calm one).
 if(RollNightChoice(Day,2,TestLightAfter>=0?1.f:bLightOwed&&!bCalm?1.f:Chance(Per(TEXT("farm_lights"),.45f)),LightRollDay,PendingLightNight))
 {
  if(PendingLightNight==Day)bLightOwed=false;
  // Some nights while there is still work on, most nights late, when going out to them can come to something. Never
  // later than half past two, so that there is a night left to go out in.
  if(PendingLightNight==Day)LightAfter=TestLightAfter>=0?TestLightAfter:Random.FRand()<.35f?Random.FRandRange(21.f,23.5f):Random.FRandRange(24.5f,26.5f);
  bAny=true;
 }
 // Not an investigation among others, spent out of the day's budget: its own night, as the lights have. A figure two
 // nights running would be a different game, so it keeps the usual three days.
 const int32* Figure=LastDays.Find(TEXT("observer"));
 if(!Figure||Day-*Figure>=3)bAny|=RollNightChoice(Day,1,Chance(Per(TEXT("observer"),.5f)*float(Growing)),ObserverRollDay,PendingObserverNight);
 // TOM-0112-20261201 (s47.horror.Presence): the site's night is one draw for the feeder out on the road and the array cabinet at SARO.
 // One die as before; the feeder takes the lifted chance, the cabinet only what SARO's own (unlifted) chance would have given.
 if(Day>=2&&SiteRollDay<Day)
 {
  const float SiteAway=Chance(Per(TEXT("feeder_presence"),.4f)*float(Growing));
  const float SiteSaro=Chance((M&&M->Rhythm?M->Rhythm->PerNight(TEXT("feeder_presence"),.4f,0,true):.4f)*float(Growing));
  const float SiteDie=Random.FRand();
  SiteRollDay=Day;PendingSiteNight=SiteDie<FMath::Max(SiteAway,SiteSaro)?Day:0;
  bSiteFeederOnly=PendingSiteNight==Day&&!(SiteDie<SiteSaro);
  bAny=true;
 }
 // Its own dice, so that the night's other draws are not moved by it. Over once its case has opened.
 const auto* MysteryCase=M&&M->Freeform?M->Freeform->CaseFile().Get(FS47FreeformCases::MysteryLine):nullptr;
 if(MysteryCase&&!MysteryCase->bOpen&&(MysteryDice>=0||(M->Flow&&!M->Flow->bDevRun))&&RollNightChoice(Day,2,MysteryDice>=0?MysteryDice:bCalm?0.f:Per(TEXT("mystery"),.3f),MysteryRollDay,PendingMysteryNight))
 {
  // As the lights have an hour: some nights while there is still work on, some late.
  if(PendingMysteryNight==Day)MysteryAfter=Random.FRandRange(20.f,26.5f);
  bAny=true;
 }
 if(bAny)Changed();
}
bool FS47FreeformDirector::DrawForNight(int32 Night,double At,float GateRoll)
{
 if(!bEnabled||!Event.IsEmpty())return false;
 // M7: the first big night wakes whoever sleeps at the station or out on the land on its night, without the dice below
 // (FS47Happenings::BigWakes). It comes at its own hour, after the waking or at once if that is past.
 if(M&&M->Freeform&&M->Freeform->Happenings&&M->Freeform->Happenings->BigWakes(Night))
 {
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: a rest on night %d is broken for the big night"),Night);
  return true;
 }
 RollTonight(Night);
 // Only for what would really start at that hour, and can be heard or read when it does. The feeder and the array wait
 // for the player to go there: no reason to wake anyone.
 const bool bLights=PendingLightNight==Night&&(Eligible(TEXT("farm_lights"),false,At)||Eligible(TEXT("town_lights"),false,At));
 const bool bDue=bLights||(PendingThreatNight==Night&&Eligible(TEXT("service_presence"),false,At))||(PendingMajorNight==Night&&Eligible(TEXT("close_pass"),false,At))||(PendingObserverNight==Night&&Eligible(TEXT("observer"),false,At));
 // With the rule of no two nights running this comes to about two nights in five (a model of the night's dice: .85 gives
 // 40 percent). The rest is a night slept through, whatever was drawn: it runs out unseen in the morning.
 if(!bDue||(TestDice<0&&(GateRoll>=0.f?GateRoll:Random.FRand())>=.85f))return false;
 // The lights' own hour must not leave the sleeper awake with nothing to hear: they are there by two.
 if(bLights)LightAfter=FMath::Min(LightAfter,26.);
 NextAt=ActiveTime+8;RestUntil=FMath::Min(RestUntil,ActiveTime+8);Changed();
 return true;
}
FString FS47FreeformDirector::RestBlock() const
{
 if(!bEnabled||!M||!M->Freeform)return FString();
 const auto& Session=*M->Freeform;
 if(M->HighwayUfo&&M->HighwayUfo->Busy())return TEXT("Not with that light still over the road.");
 if(Session.Taken&&Session.Taken->Busy())return TEXT("Not now.");
 if(Session.FarmSite&&Session.FarmSite->VisitWantsGround())return TEXT("Something is out here with you. Get away from it before you think about sleep.");
 if(Session.IndoorDread&&Session.IndoorDread->PeekActive())return TEXT("Something is looking in. You are not lying down with that there.");
 if(Event==TEXT("service_presence"))return TEXT("Something is moving along the service yard fence. Get inside and shut the doors first.");
 if(Event==TEXT("close_pass"))return TEXT("Something is passing low over the station. Nobody sleeps through that.");
 if(Event==TEXT("observer")||Event==TEXT("feeder_presence")||Event==TEXT("array_presence"))return TEXT("There is a figure out by the antennas. Not while it is still there.");
 // A night event's danger, once met (the light over the truck, the woman by the road, the voice): stress reads this too.
 if(Session.Happenings){const FString Night=Session.Happenings->RestBlock();if(!Night.IsEmpty())return Night;}
 // CRIT6-20261109: a director script under way: a rest would jump the clock past its timeline with its figure still out.
 if(FS47ScriptPlayer::Busy(M))return TEXT("Not now.");
 // WEEKLY-CASE-20261109: the week's case on the ground.
 if(const FString Week=FS47WeekCase::RestBlockOf(M);!Week.IsEmpty())return Week;
 // NIGHT-TALLY-20261203: a non-light loud act in progress stops a rest (lights in the sky do not).
 if(S47NightTally::BusyNonLight())return TEXT("Not now.");
 return FString();
}
void FS47FreeformDirector::EndForRest()
{
 if(Missions)Missions->EndForRest();
 if(!bEnabled||Event.IsEmpty()||!RestBlock().IsEmpty())return;
 if(Event==TEXT("s03_failure")&&bEffectsApplied)bOwedArray=true;
 if(Event==TEXT("feeder_fault")&&bEffectsApplied)bOwedFeeder=true;
 Finish(bPhoto,TEXT("I turned in before it was over."));
}
FString FS47FreeformDirector::EveningLightsAt(double Clock,int32 NightVisits,double NightDue)
{
 // D45-20261110: only on the first night, from 19:00, before its first visit has started and while it can still come (its hour's window).
 if(!FMath::IsFinite(Clock)||Clock<0||FS47FreeformSession::NightOf(Clock)!=1||NightVisits>0||!FMath::IsFinite(NightDue)||NightDue<0)return FString();
 const double Hour=FMath::Fmod(Clock,86400.)/3600.;
 if(Hour<19||Clock>NightDue+3600.||NightDue-Clock>6*3600.)return FString();
 return TEXT("YARD / Lights show up over the dishes most evenings around nine. Watch before you drive out."); // LOOP-R3A-20261116: not against Dale's "go have a listen out there"
}
FString FS47FreeformDirector::EveningLightsLine() const
{
 if(!M||!M->Freeform||!M->Freeform->Active()||!M->Freeform->RulesLive()||M->Freeform->InTutorial())return FString();
 return EveningLightsAt(M->Freeform->Clock(),DuskOrb.NightVisitCount(),DuskOrb.NextNightClock());
}
FString FS47FreeformDirector::ReportedLine() const
{
 FString Where;
 if(Event==TEXT("farm_lights")||Event==TEXT("town_lights"))Where=LightPlaceTitle(LightPlace);
 else if(Event==TEXT("landing_trace")&&!PlaceId.IsEmpty()&&!Near(Anchor,60))return FString::Printf(TEXT("Reported: something came down near %s"),*LightPlaceTitle(PlaceId));
 else if(M&&M->Freeform&&M->Freeform->FarmSite&&M->Freeform->FarmSite->Armed())Where=M->Freeform->FarmSite->PlaceTitle();
 return Where.IsEmpty()?FString():FString::Printf(TEXT("Reported: lights at %s (until noon)"),*Where);
}
FString FS47FreeformDirector::ReportedPlace() const
{
 // The same choice as ReportedLine, its place's id instead of its title.
 if(ReportedLine().IsEmpty())return FString();
 if(Event==TEXT("farm_lights")||Event==TEXT("town_lights"))return LightPlace;
 if(Event==TEXT("landing_trace")&&!PlaceId.IsEmpty()&&!Near(Anchor,60))return PlaceId;
 return M&&M->Freeform&&M->Freeform->FarmSite?M->Freeform->FarmSite->PlaceId():FString();
}
bool FS47FreeformDirector::ReportDone() const
{
 if(Event==TEXT("landing_trace")&&!PlaceId.IsEmpty()&&!Near(Anchor,60))return false;
 const FS47FarmSite* Site=M&&M->Freeform?M->Freeform->FarmSite.Get():nullptr;
 return ReportDoneWith(Event==TEXT("farm_lights")||Event==TEXT("town_lights"),Site&&Site->Armed(),Site&&Site->Checked(),Site&&ReportWitnessedAt(ReportWitnessed,Site->PlaceId()));
}
FString FS47FreeformDirector::MysteryTrailHint() const
{
 for(const TPair<FString,bool>& Row:MysteryTrailRows())if(!Row.Value)return Row.Key;
 return FString();
}
TArray<TPair<FString,bool>> FS47FreeformDirector::MysteryTrailRows() const
{
 // (the trail opens with the first clue found, so one row is always ticked; the words stay the same done or not, so the note's key holds)
 TArray<TPair<FString,bool>> Out;
 if(MysteryClearAt<=0)return Out;
 Out.Add({TEXT("WORTH A LOOK / The remote feeder on the county road, after midnight. Check it before noon."),(MysterySeen&2)!=0}); // D45-20261110: says when, not a riddle
 Out.Add({TEXT("WORTH A LOOK / The receiver chart at the rack. Check it before noon."),(MysterySeen&1)!=0});
 return Out;
}
void FS47FreeformDirector::StepOwed()
{
 if(!M||!M->Freeform)return;
 const auto Mended=[this](bool& bOwed,bool bStill,const TCHAR* Id)
 {
  if(!bOwed||bStill)return;
  bOwed=false;const auto* Def=Definition(Id);if(!Def)return;
  const FString Key=M->Freeform->HasFinding(Id)?FString(Id)+FString::Printf(TEXT(".day%d"),M->Freeform->Day()):FString(Id);
  M->Freeform->RecordEvidence(Key,Def->Finding);Changed();
  if(FCString::Strcmp(Id,TEXT("s03_failure"))==0){FS47EventCtx Back;S47EventScript::Play(M,TEXT("s03_failure_mended"),Back);} // N1110: the finding stays the code's
 };
 Mended(bOwedArray,M->Freeform->Field&&M->Freeform->Field->HasArrayFault(),TEXT("s03_failure"));
 Mended(bOwedFeeder,M->Freeform->PowerFault(),TEXT("feeder_fault"));
}
int32 FS47FreeformDirector::MysteryClueHere() const
{
 if(!M||!M->Web||!M->Freeform||!M->Player||!M->World||M->World->bDriving)return -1;
 const FString Here=M->Web->Area();
 // At the station, not out at the farm, which shares its area.
 if(Here==TEXT("saro"))return Near(FVector(-3,1,1),18)?0:-1; // in earshot of the rack that makes the sound
 // The evening keeps to small hints: a kick of a meter. Nothing is there to be found at the feeder before midnight.
 const double Hour=FMath::Fmod(M->Freeform->Clock(),86400.)/3600.;
 if(S47FeederLand(Here)&&Hour<12&&M->Freeform->Field&&Near(M->Freeform->Field->InteractionPoint(TEXT("ff:feeder")),12))return 1;
 return -1;
}
bool FS47FreeformDirector::MysteryQuiet() const
{
 if(!M||!M->Freeform||!Event.IsEmpty()||ActiveTime<RestUntil||bTestHush||M->Freeform->InTutorial())return false;
 if(M->HighwayUfo&&M->HighwayUfo->Busy())return false;
 const auto& Session=*M->Freeform;
 if((Session.Taken&&Session.Taken->Busy())||(Session.FarmSite&&Session.FarmSite->VisitWantsGround())||(Session.IndoorDread&&Session.IndoorDread->PeekActive()))return false;
 return !M->Night||!M->Night->Glimpses||M->Night->Glimpses->Individuals().IsEmpty();
}
void FS47FreeformDirector::NoticeMystery(int32 Clue,bool bFirst)
{
 // The same sound and the same words under every cause: nothing here depends on what it was.
 if(Clue==0)
 {
  if(bFirst&&M->Audio&&Near(FVector(-3,1,1),18)){FS47Sound O;O.Gain=.12f;O.At=FVector(-3,1,1);O.Dest=TEXT("radio");const auto H=M->Audio->Sfx(TEXT("alienRadio"),O);if(H&&M->Audio->Ctx)H.Src->Stop(M->Audio->Ctx->CurrentTime()+1.2);}
  if(M->UI)M->UI->Toast(bFirst?TEXT("The receiver meter kicks and settles. A second of hash from the rack."):TEXT("The receiver chart has a burst on it from the same night. You keep the strip."),5);
  return;
 }
 if(M->Audio&&M->Freeform->Field)M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.25f,.At=M->Freeform->Field->InteractionPoint(TEXT("ff:feeder"))});
 if(M->UI)M->UI->Toast(TEXT("The feeder panel buzzes once as you come up to it. You look it over."),5);
}
void FS47FreeformDirector::StepMystery(double Dt)
{
 const FS47FreeformCases::FMysteryDef* Y=FS47FreeformCases::Def(FS47FreeformCases::MysteryLine).Mystery;if(!Y)return;
 auto& Session=*M->Freeform;const double Now=Session.Clock();
 if(MysteryClue>=0)
 {
  // The notice is out. A Continue in here picks up the count with no second sound.
  MysteryAge+=Dt;if(MysteryAge<MysteryNoticeSeconds)return;
  const int32 Found=MysteryClue;MysteryClue=-1;MysteryAge=0;MysterySeen|=1<<Found;
  if(MysteryClearAt<=0)MysteryClearAt=(FMath::FloorToDouble((Now-12*3600.)/86400.)+1)*86400.+12*3600.; // the next noon
  Session.RecordEvidence(Y->Clues[Found].Finding,Session.CaseFile().ClueText(FS47FreeformCases::MysteryLine,Found));
  Changed();return;
 }
 if(MysteryClearAt>0&&Now>=MysteryClearAt){MysteryClearAt=0;Changed();return;}
 const double Hour=FMath::Fmod(Now,86400.)/3600.;
 const bool bDrawn=PendingMysteryNight>0&&PendingMysteryNight==Session.Day()&&(Hour<12?Hour+24:Hour)>=MysteryAfter;
 if(!bDrawn&&MysteryClearAt<=0)return;
 const int32 Here=MysteryClueHere();
 if(Here<0||(MysterySeen&(1<<Here))||!MysteryQuiet())return;
 const bool bFirst=MysterySeen==0;
 MysteryClue=Here;MysteryAge=0;PendingMysteryNight=0;Changed();
 NoticeMystery(Here,bFirst);
}
int32 FS47FreeformDirector::ServiceDoorDraw(int32 Day,bool bOpen,int32& DoorDay,int32& Prev,int32& Pending)
{
 if(DoorDay<=0)return 0;
 // Another night's door is spent: whatever it drew was that night's.
 if(DoorDay!=Day){DoorDay=0;Prev=-1;return 0;}
 if(bOpen&&Prev<0&&Pending!=Day){Prev=Pending;Pending=Day;return 1;}
 if(!bOpen&&Prev>=0){Pending=Prev;Prev=-1;DoorDay=0;return -1;}
 if(!bOpen)DoorDay=0; // shut before it drew anything (or the night had drawn it anyway): that was the choice
 return 0;
}
int32 FS47FreeformDirector::NightThreatStep(int32 Day,bool bSlotOpen,bool bDoorOpen,int32& DoorDay,int32& Prev,int32& Pending)
{
 const int32 Was=ServiceDoorDraw(Day,bDoorOpen,DoorDay,Prev,Pending);
 if(bSlotOpen&&Pending!=Day)Pending=Day;
 return Was;
}
bool FS47FreeformDirector::YieldYard(const TCHAR* Why)
{
 if(Event!=TEXT("service_presence")||Stage!=1||!M||!M->Night||!M->Night->Glimpses)return false;
 M->Night->Glimpses->ControlledRelease();Stage=2;Changed();
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: service_presence gives way: %s"),Why);
 return true;
}
void FS47FreeformDirector::ArmBarn(bool bHiveMark)
{
 if(!M||!M->Freeform||!M->Freeform->FarmSite||BarnHeardAt<0)return;
 FS47FarmSite& Site=*M->Freeform->FarmSite;
 // Only over the farm's own marks, or none: lights that left their marks somewhere else keep them there.
 if(Site.Armed()&&!Site.Raked()&&Site.PlaceId()!=TEXT("farm"))return;
 // HOOK-WAITS-20261203: the Hive's mark only when the barn's marks will really be laid now (MarkNext is the next Arm's)
 if(bHiveMark&&!Site.FieldVisit()&&!Site.VisitWantsGround())S47Crosstalk::GroundMark(M,&Site,FS47FreeformSession::NightOf(M->Freeform->Clock()),M->Freeform->Seed());
 Site.ArmBarn(M->Freeform->Clock(),BarnDoorAt);
}
void FS47FreeformDirector::StepBarn()
{
 // LOOP-R10B: the barn heard: whether the player goes out to it, and if nobody does by six, what is found there in the morning
 if(BarnHeardAt>=0&&M&&M->Freeform)
 {
  const double Now=M->Freeform->Clock();
  if(Now<BarnHeardAt){BarnHeardAt=-1;Changed();}
  else
  {
   if(!bBarnMet&&M->Web&&M->Web->Area()==TEXT("saro")&&M->Player&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(BarnDoorAt.X,BarnDoorAt.Z))<BarnMetM)
   {bBarnMet=true;Changed();UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: barn: the player came out to it"));}
   if(BarnTraceDue(BarnHeardAt,Now,bBarnMet))
   {
    DuskOrb.LeaveFor(TEXT("barn"),FString(),BarnDoorAt,BarnHeardAt);BarnHeardAt=-1;Changed();
    UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: barn: nobody went; the barn door is found in the morning"));
   }
   else if(bBarnMet&&Now>=FS47DuskOrb::MorningAfter(BarnHeardAt)){BarnHeardAt=-1;Changed();}
  }
 }
 if(BarnFrom<0||!M||!M->Freeform)return;
 const double Since=M->Freeform->Clock()-BarnFrom;
 if(Since<0){BarnFrom=-1;return;}
 const bool bHere=M->Web&&M->Web->Area()==TEXT("saro")&&M->Player&&S47FarmBuildings::Available()&&S47FarmBuildings::Sites().Num()>0;
 const FVector Door=bHere?S47FarmWorld::RoadToArea(TEXT("saro"),FS47FarmScares::BarnDoor()):FVector::ZeroVector;
 const double Dist=bHere?FVector::Dist2D(FVector(Door.X,Door.Z,0),FVector(M->Player->Pos.X,M->Player->Pos.Z,0)):-1;
 if(!BarnSoundNow(Since,Dist))return;
 BarnFrom=-1;
 if(!bHere||!M->Audio){UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: farm lights: no barn near enough to be heard from here"));return;}
 // From the barn itself, or from its way when the player is further than earshot: a heavy knock inside, the door's tin, the stock.
 FVector At=Door+FVector(0,1.2,0);
 if(Dist>BarnEarshotM){const FVector Me=M->Player->Pos;const FVector Way=FVector(Door.X-Me.X,0,Door.Z-Me.Z).GetSafeNormal();At=Me+Way*BarnFarM+FVector(0,1.2,0);}
 FS47Sound A;A.At=At;A.Gain=.95f;A.Lp=700;M->Audio->Sfx(TEXT("thudSoft"),A);
 FS47Sound B;B.At=At;B.Gain=.8f;B.Lp=2200;B.When=.7f;M->Audio->Sfx(TEXT("doorMetal"),B);
 FS47Sound C;C.At=At;C.Gain=.7f;C.Lp=520;C.When=1.6f;C.Rate=.8f;M->Audio->Sfx(TEXT("thudSoft"),C);
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: farm lights: the barn, %.0f s after them, %.0f m off"),Since,Dist);
 // LOOP-R10B: and it leads somewhere: the marks and what waits at them by the barn door (the lights' own marks, if they are still
 // over, go there when they end: Finish), and a morning trace if nobody goes
 BarnHeardAt=M->Freeform->Clock();BarnDoorAt=Door;bBarnMet=Dist>=0&&Dist<BarnMetM;
 if(Event!=TEXT("farm_lights"))ArmBarn();
 Changed();
}
void FS47FreeformDirector::Step(double Dt)
{
 if(!bEnabled&&bTestKeepGroup&&M&&M->Freeform&&M->Freeform->Active()&&FMath::IsFinite(Dt)&&Dt>0){Effects->Build(this);StepGroup(Dt);return;}
 if(!bEnabled||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<=0)return;
 Effects->Build(this);StepGroup(Dt);if(M->Freeform->Held())return;
 StepFelt(Dt); // FELT-EVENTS-20261204 (s47.events.Felt)
 Dt=FMath::Min(Dt,.25);ActiveTime+=Dt*TestScale;StepReactive(Dt);StepOwed();StepBarn();
 StepArrayOrbs(Dt); // SCEN-ARRAYORBS-20261121 (S47ArrayOrbsPlay.cpp): it keeps to its own nights, hours and rules
 if(Missions)Missions->Step(Dt); // MISSION-ALDERETE-20261115: planned scenes, on this event place
 if(M->SkyVisitors)M->SkyVisitors->Step(Dt);
 const int32 Day=M->Freeform->Day();
 const bool bNight=Night();if(ExpireNightChoices(Day,bNight))Changed();
 if(SeenDay!=Day){SeenDay=Day;{const FS47RhythmData Plain;const FS47RhythmData& R=M->Rhythm?M->Rhythm->Data():Plain;MinorLeft=MinorBudget=FMath::Min(Random.RandRange(R.MinorMin,R.MinorMax),4);if(M->Freeform->RulesLive())MinorLeft=MinorBudget=S47WeekCurve::MinorBudgetFor(Day,MinorBudget); /* LOOP-CURVE-20261123 (s47.loop.WeekRiseQuiet): one small one fewer a day in weeks 3-4 */int32 InvLo=R.InvestMin,InvHi=R.InvestMax;if(M->Freeform->RulesLive())R.InvestRange(Day,InvLo,InvHi);InvestLeft=FMath::Min(Random.RandRange(InvLo,InvHi),2);}SkyLeft=(Random.GetCurrentSeed()>>3)&1;NextAt=FMath::Max(ActiveTime+60,RestUntil);Changed();}
 // The first shift's end is not a cue: what comes first after the routine job waits an ordinary interval from then, so that it does
 // not land in the same second as the payment, and does not race whatever the shift's last minute held (the normal journey's
 // S-03). A run whose fixture has just reset the scheduler (NextAt 0, TestLightsTonight) or a developer run is left as it is.
 {
  const bool bFirstShift=M->Freeform->InTutorial();
  if(bWasFirstShift&&!bFirstShift&&NextAt>0&&M->Flow&&!M->Flow->bDevRun)
  {
   const FS47RhythmData Plain;const FS47RhythmData& R=M->Rhythm?M->Rhythm->Data():Plain;
   NextAt=FMath::Max(NextAt,ActiveTime+R.TickMin);Changed();
   UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: first shift over: the first draw waits until %.0f s (now %.0f)"),NextAt,ActiveTime);
  }
  bWasFirstShift=bFirstShift;
 }
 if(DuskOrb.Update(M->Freeform->Clock(),M->Freeform->InTutorial()))Changed();
 // D45-20261110 (D45-26): the first evening's appointment, said once as it goes on the note.
 // LOOP-R3A-20261116: EveningGap seconds after the line first holds, so that it never comes up together with FIRST SHIFT / 19:00
 if(!bEveningTold){const FString Watch=EveningLightsLine();if(Watch.IsEmpty())EveningSeenAt=-1;else if(EveningSeenAt<0)EveningSeenAt=ActiveTime;if(!Watch.IsEmpty()&&ActiveTime>=EveningSeenAt+EveningGap){bEveningTold=true;if(M->UI)M->UI->Toast(Watch,8);UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: the first evening's appointment on the note: the lights around nine"));
  // FIRSTHOUR-20261122: in the building the OPS printer's two beeps come with it, as every OPS line of the first night (heard, then read)
  if(FS47Happenings::FirstHourOn()){const bool bIn=FS47FieldRadio::InSaroBuilding(M);if(bIn&&M->Audio){M->Audio->Beep(1320.f,.08f,.02f,0.f,TEXT("square"));M->Audio->Beep(1320.f,.08f,.02f,.18f,TEXT("square"));}FS47Happenings::TellFirstHour(M,TEXT("evening_note"),bIn?FS47Happenings::EFirstHow::Heard:FS47Happenings::EFirstHow::Text);}}}
 // What a night left out there waits for the player to come to it, on foot, by the next morning; then it is gone.
 {
  const double Clock=M->Freeform->Clock();
  if(DuskOrb.ExpireLeft(Clock))Changed();
  if(!DuskOrb.Left().IsEmpty()&&M->Player&&M->Web&&M->Web->Area()==TEXT("saro")&&!(M->World&&M->World->bDriving))
  {
   const int32 Here=DuskOrb.LeftNear(Clock,FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
   if(Here>=0){const FS47DuskOrb::FLeft L=DuskOrb.Left()[Here];DuskOrb.Found(Here);FoundLeft(M,L);Changed();}
  }
 }
 if(Event==TEXT("roof_steps")&&M->Freeform->CaseField&&M->Freeform->CaseField->OwnsRoofWindow()){Finish(false);return;}
 StepMystery(Dt);
 if(Event.IsEmpty())
 {
  if(StartArrayOrbsFlat())return; // SCEN-ARRAYORBS-20261121: the flat north's evening takes the visit's place
  // AGENDA2-EYES-20261124: the low lights are the crew's eyes: the phase's share of their visits comes (S47AlienAgenda::EyesKeep; all
  // with s47.alien.Agenda 0 or fixed rules; none while the crew is away). One not come passes as a missed one does: rescheduled.
  const bool bEyes=!M->Freeform->RulesLive()||(S47AlienAgenda::EyesKeep(M->Freeform->Seed(),FS47FreeformSession::NightOf(M->Freeform->Clock()))
   &&S47HiveAuthor::Opens(S47HiveAuthor::DDuskOrb,FS47FreeformSession::NightOf(M->Freeform->Clock()))); // HIVE-AUTHOR-20261203: the plan opens the dusk lights' night
  if(!M->Freeform->InTutorial()&&!ArrayOrbsHoldsDusk()&&bEyes&&DuskOrb.Ready(M->Freeform->Clock())&&Start(TEXT("dusk_orb"),false))return; // (M1-ORBS-NIGHT-20261122: not the night before scenario A's first)
  // Twelve metres on one scheduler tick would almost never be met: this looks every second, for the player's arrival.
  if(PendingSiteNight==Day&&bNight&&ActiveTime>=SiteCheckAt)
  {
   SiteCheckAt=ActiveTime+TestScale;
   if(StartPendingNightChoice(TEXT("feeder_presence"),Day,PendingSiteNight)||(!bSiteFeederOnly&&StartPendingNightChoice(TEXT("array_presence"),Day,PendingSiteNight)))return; // (TOM-0112-20261201)
  }
  // Not only at dusk: the low lights keep their own hour in the dark. The same event, the same path, the same photograph.
  if(!M->Freeform->InTutorial()&&!ArrayOrbsHoldsDusk()&&(bTestOrbNight||(M->Flow&&!M->Flow->bDevRun&&!M->Freeform->QuietNight(Day)&&bEyes))&&DuskOrb.ReadyNight(M->Freeform->Clock())&&Start(TEXT("dusk_orb"),false)) // M1-ORBS-NIGHT-20261122: held on night 1 like the dusk schedule
  {UE_LOG(LogTemp,Display,TEXT("S47: dusk orb night visit %d starts at %.2f h, from the schedule"),DuskOrb.NightVisitCount(),FMath::Fmod(M->Freeform->Clock(),86400.)/3600.);return;}
#if !UE_BUILD_SHIPPING
  if(S47RecordingProbe::Waiting==this)
  {
   using namespace S47RecordingProbe;
   Waiting=nullptr;
   const auto* Job=M->Freeform->CurrentJob();
   const bool Open=Job&&MinorLeft>0&&!bTestHush&&RestUntil<=ActiveTime&&ActiveTime<NextAt
    &&IncidentSerial==0&&Event.IsEmpty()&&!S47NightTally::Busy()&&!bOwedArray;
   RecordingRefusal=false;Measuring=true;
   const bool Allowed=Eligible(TEXT("s03_failure"),false);
   Measuring=false;
   Matched=Open&&(Allowed==WantEligible)&&(RecordingRefusal!=WantEligible);
   UE_LOG(LogS47FreeformDirector,Display,TEXT("S47 eligibility s03_failure open=%d allowed=%d recordingRefusal=%d minor=%d active=%.4f next=%.4f elapsed=%.4f"),
    Open,Allowed,RecordingRefusal,MinorLeft,ActiveTime,NextAt,Job?double(Job->Elapsed):-1.);
  }
#endif
  if(ActiveTime<NextAt||ActiveTime<RestUntil)return;{const FS47RhythmData Plain;const FS47RhythmData& R=M->Rhythm?M->Rhythm->Data():Plain;NextAt=ActiveTime+Random.FRandRange(float(R.TickMin),float(R.TickMaxAt(Day,M->Freeform->Clock())));}
  if(bNight)
  {
   RollTonight(Day);
   // M7 (B1): on SARO at night the shared danger slot can be taken by something at the service yard (the window face waits 9 minutes for it)
   // LOOP-R10B: before it, the service door the night opened, still standing open, draws the yard's visit tonight; shut, the draw is
   // given back (and the slot, still open, takes it again)
   if(M->Web&&M->Web->Area()==TEXT("saro"))
   {
    const int32 Was=NightThreatStep(Day,M->Rhythm&&M->Rhythm->DangerSlotOpen(),M->Web->IsDoorOpen(TEXT("doorEast")),ServiceDoorDay,ServiceDoorPrev,PendingThreatNight);
    if(Was!=0){UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: service door %s"),Was>0?TEXT("left open: the yard's visit is drawn tonight, by that door"):TEXT("shut again: the draw it made is given back"));Changed();}
   }
   if(StartPendingNightChoice(TEXT("service_presence"),Day,PendingThreatNight))return;
   if(StartPendingNightChoice(TEXT("close_pass"),Day,PendingMajorNight))return;
   if(StartPendingNightChoice(TEXT("observer"),Day,PendingObserverNight))return;
   // Lights are a night's own draw, not left to what the day's instruments use up. Seen from where the player is:
   // over the farm or in town, from SARO; in town, from the road.
   const double LightHour=FMath::Fmod(M->Freeform->Clock(),86400.)/3600.;
   if(PendingLightNight==Day&&(LightHour<12?LightHour+24:LightHour)>=LightAfter&&!HoldLightsTonight())
   {
    // Seen from here or heard of: either, wherever the player is on the land.
    // NIGHT-TALLY-20261203 (s47.night.Seeded): the Hive's seed and the night decide, so a Continue gives the same lights; 0: FMath::RandBool
    const bool bFarmFirst=S47NightTally::SeededOn()?S47NightTally::DrawWith(S47NightTally::Seed(M->Freeform->Seed()),Day,S47NightTally::SaltDirLights)<.5f:FMath::RandBool();
    const FString First=bFarmFirst?TEXT("farm_lights"):TEXT("town_lights");
    const FString Other=First==TEXT("farm_lights")?TEXT("town_lights"):TEXT("farm_lights");
    if(StartPendingNightChoice(First,Day,PendingLightNight)||StartPendingNightChoice(Other,Day,PendingLightNight))return;
   }
  }
  TArray<FString> Choices;
  // The small things are spread over the dark, not spent in its first hours: a night should feel as if something is going on all through it.
  // A developer run's fixtures keep the fixed night they were written for: the same list, in the same order, spent as it comes.
  const bool bLiveNight=M->Freeform->RulesLive();
  const bool bMinorDue=!bLiveNight||!bNight||S47SmallHints::PaceAllows(MinorBudget-MinorLeft,MinorBudget,FMath::Fmod(M->Freeform->Clock(),86400.)/3600.,Random.FRand());
  // A calm night (FS47NightRhythm::Quiet) has no bodies, no lights and nothing that leads anywhere, but it is not an empty
  // one: the small deniable things still come (Tom, 7 November: "more must happen"; krit9 night 5 had none at all).
  for(const auto& D:Catalog())if(D.Id!=TEXT("dusk_orb")&&D.Id!=TEXT("farm_lights")&&D.Id!=TEXT("town_lights")&&D.Id!=TEXT("observer")&&D.Id!=TEXT("feeder_presence")&&D.Id!=TEXT("array_presence")&&D.Family!=TEXT("threat")&&D.Family!=TEXT("major")&&(!D.bNight||!bNight||!M->Freeform->QuietNight(Day)||S47SmallHints::Is(D.Id))&&(bLiveNight||!S47SmallHints::Is(D.Id))&&Eligible(D.Id,false))
  {const bool Minor=D.Family==TEXT("minor")||D.Family==TEXT("maintenance");const bool bFar=D.Id==TEXT("response_lights")||D.Id==TEXT("quiet_zone");if((Minor&&MinorLeft>0&&bMinorDue)||(bFar&&SkyLeft>0)||(!Minor&&!bFar&&InvestLeft>0))Choices.Add(D.Id);}
  if(Choices.IsEmpty()){Changed();return;}
  // LOOP-R8B-20261117 (the week-two critic): where the night's own rules run, each is worth its weight from the file (a small thing's
  // "later" row thins it from its day, FS47RhythmData::PickWeight); a developer's fixtures keep the even pick.
  int32 Pick=INDEX_NONE;
  if(bLiveNight&&M->Rhythm)
  {
   TArray<float> Weights;for(const FString& C:Choices)Weights.Add(M->Rhythm->Data().PickWeight(FName(*C),Day));
   Pick=FS47RhythmData::PickIndex(Weights,Random.FRand());
  }
  if(Pick==INDEX_NONE)Pick=Random.RandRange(0,Choices.Num()-1);
  const FString Id=Choices[Pick];
  if(Start(Id,false)){const auto* D=Definition(Id);if(D->Family==TEXT("minor")||D->Family==TEXT("maintenance"))--MinorLeft;else if(Id==TEXT("response_lights")||Id==TEXT("quiet_zone"))--SkyLeft;else --InvestLeft;Changed();}return;
 }
 if(SkyPrelude>0){SkyPrelude-=Dt;if(SkyPrelude>0&&M->Freeform->SkySagging())return;SkyPrelude=0;}
 Apply();if(!bApplied||Event.IsEmpty())return;Age+=Dt*TestPace;Draw();const auto* Def=Definition(Event);if(!Def){Finish(false);return;}
 // MILITARY-20261108: they got to the marked ground first. Nothing left to photograph or pick up; their raked circle where it lay.
 if(TraceRaked())
 {
  double RoadX=0,RoadZ=0;
  if(S47OpenLand::RoadOf(Scene==TEXT("diner")?FString(TEXT("road")):Scene,Anchor.X,Anchor.Z,RoadX,RoadZ))M->Freeform->Visitors->RakeAt(PlaceId,M->Freeform->EventPlaces->LastNight(PlaceId),RoadX,RoadZ);
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: landing_trace at %s gone over by the military: marks and fragment gone"),*PlaceId);
  Finish(false);return;
 }
 // Hardware can be repaired at a separate physical site (the feeder is on the
 // road). Complete against its saved authority before applying scene-local rules.
 if(Event==TEXT("s03_failure")&&M->Freeform->Field&&!M->Freeform->Field->HasArrayFault()){Finish(true);return;}
 if(Event==TEXT("feeder_fault")&&!M->Freeform->PowerFault()){Finish(true);return;}
 // A fault is the equipment's from here on, however long it stands: the night goes on around it. Its finding is written
 // when it is mended (StepOwed), and Rest or a drive to Caliche has nothing to do with it.
 if((Event==TEXT("s03_failure")||Event==TEXT("feeder_fault"))&&!bForcedEvent)
 {
  (Event==TEXT("s03_failure")?bOwedArray:bOwedFeeder)=true;
  Finish(false);return;
 }
 // Nothing else outlives the player leaving: an event held open out of sight would close the night to everything else.
 if(!SameScene()&&Event!=TEXT("farm_lights")&&Event!=TEXT("town_lights"))
 {if(!bForcedEvent||Event==TEXT("service_presence")||Event==TEXT("feeder_presence")||Event==TEXT("array_presence")||Event==TEXT("close_pass")||Event==TEXT("flyover")||Event==TEXT("dusk_orb"))Finish(bPhoto,TEXT("I left before it was over."));return;}
 if(Event==TEXT("empty_car")&&bCarLight&&StepCarLight(Def->Duration))return;
 if((Event==TEXT("farm_lights")||Event==TEXT("town_lights"))&&M->Player)
 {
  const double FarmFleeRange=Event==TEXT("farm_lights")?130:70;static constexpr double FarmFleeSeconds=4;
  // ANCHOR-FARM-20261203 (S47FarmAnchors.h, s47.anchor.Farm): over the Alderete place, with the player on its yard, the lights stand low in
  // front of the mesa at a fixed distance, wait up to 20 s for the gaze and then go up (OrbFleeAge, below). Their own gates are unchanged.
  const bool bMesaHeld=Event==TEXT("farm_lights")&&!bAOrbsVisit&&S47FarmAnchors::StepMesaLight(M,Dt*TestPace,IncidentSerial,LightPlace,Anchor,OrbFleeAge,Age,FMath::Max(14.,FMath::Min(Def->Duration,240.)-25.));
  // PHOTO-GAZE-20261203 (S47PhotoGaze.h, s47.photo.GazeProof): held by the anchor, the lights stand for the camera too (their middle and
  // the two ends of their line, as the anchor's own gaze reads them); a frame that shows them is a seen one
  // Going straight up (OrbFleeAge, after the anchor let them go) is the frame to have: they stand for it until RiseGoneM over where they
  // held (FarmAt's rise), the watcher's line closed by then (S47Gaze::PhotoSeen's "(after)").
  {
   static int32 PhotoMesaIncident=-1;
   if(bMesaHeld)PhotoMesaIncident=IncidentSerial;
   else if(OrbFleeAge<0||Event!=TEXT("farm_lights"))PhotoMesaIncident=-1; // (not held, not going up: another act's lights are none of the anchor's)
   const double PhotoRiseUp=OrbFleeAge>=0?FMath::Square(OrbFleeAge)*40:0;
   constexpr double RiseGoneM=150;
   if((bMesaHeld||(OrbFleeAge>=0&&PhotoMesaIncident==IncidentSerial&&PhotoRiseUp<=RiseGoneM))&&SameScene()&&S47PhotoGaze::On()&&M->Freeform)
   {
    const FVector MesaAt=Anchor+FVector(0,PhotoRiseUp,0);
    const FVector MesaPts[]={S47Three::ToUE(MesaAt),S47Three::ToUE(MesaAt+FVector(-22,0,0)),S47Three::ToUE(MesaAt+FVector(22,0,0))};
    S47PhotoGaze::Stands(TEXT("farm:mesa_light"),FS47FreeformSession::NightOf(M->Freeform->Clock()),MesaPts,S47FarmAnchors::MesaKeepM*200.+RiseGoneM*100.,500.,TArrayView<UPrimitiveComponent* const>(),S47FarmAnchors::PlayerIndoors(M));
   }
  }
  // LIGHTS-WITHDRAW: bounded life on the player's ground, then up and out after S47LightsWithdrawGameMin game minutes
  if(!SameScene())LightsShownClock=-1; // (review: time away from their ground does not count)
  else if(OrbFleeAge<0&&!bMesaHeld&&!bAOrbsVisit&&M->Freeform)
  {
   const double WClock=M->Freeform->Clock();
   const FS47Predecessor* WDale=M->Freeform->Predecessor.Get();
   const bool bWTold=WDale&&WDale->Ask().Kind==TEXT("lights")&&WDale->Ask().Place==LightPlace&&FS47Predecessor::TaskOpenAt(WDale->Ask(),WClock);
   if(bWTold||LureHoldsHere())LightsShownClock=-1; // held for the player (EVENTS-WAIT-20261127, HOOK-WAITS-20261203): as before
   else if(LightsShownClock<0||WClock<LightsShownClock){if(InView(Anchor,1500))LightsShownClock=WClock;} // the clock starts once they are in view
   else if(Age>=20&&WClock-LightsShownClock>=S47LightsWithdrawGameMin*60.)
   {
    OrbFleeAge=0;bLightsWithdrew=true;
    UE_LOG(LogTemp,Display,TEXT("S47: lights withdraw: %s over %s went up after %.1f game min on the player's ground (%.1f s)"),*Event,*LightPlace,(WClock-LightsShownClock)/60.,Age);
   }
  }
  if(OrbFleeAge>=0){OrbFleeAge+=Dt;if(OrbFleeAge>=FarmFleeSeconds){Finish(bPhoto,bLightsWithdrew?FString::Printf(TEXT("Several lights hung low over %s, then went straight up and were gone."),*LightPlaceTitle(LightPlace)):S47FarmAnchors::MesaSeenOut(IncidentSerial)?FString::Printf(TEXT("Several lights hung low in front of the mesa beyond %s, then went straight up while I watched."),*LightPlaceTitle(LightPlace)):FString::Printf(TEXT("Several lights hung low over %s, then went straight up as I came near."),*LightPlaceTitle(LightPlace)));return;}}
  // Seen first: however close the tip finds the player, the lights have time to come up.
  else if(!bMesaHeld&&Age>=14&&SameScene()&&FVector2D(M->Player->Pos.X-Anchor.X,M->Player->Pos.Z-Anchor.Z).Size()<FarmFleeRange)
  {OrbFleeAge=0;UE_LOG(LogTemp,Display,TEXT("S47: farm lights left at %.1f s"),Age);}
 }
 if(Event==TEXT("dusk_orb")&&M->Freeform&&DuskOrbPastDawn(bForcedEvent,DuskOrb.VisitClock(),M->Freeform->Clock())){Finish(bPhoto);return;}
 if(Event==TEXT("dusk_orb")&&M->Player)
 {
  // ANCHOR-SARO-20261203 (S47SaroAnchors.h, s47.anchor.Saro): a visit at the station's own first spot with the player in the control
  // room: the drawn lights lifted a few metres (out of view) to hang over the dishes outside the glass, only their flight held until the
  // gaze or 20 s (saro:ctrl_window; OrbAt draws it, Anchor and Age untouched); out in the yard after 22:00 from night 8, nothing
  // startles the light over the truck until the gaze or 20 s (saro:yard_lamp_edge). Never scenario A's visits. Schedule and gates unchanged.
  bool bSaroHeld=false;
  if(OrbFleeAge<0&&!bAOrbsVisit)
  {
   S47SaroAnchors::FOrbFrame Of;Of.Incident=IncidentSerial;Of.Visit=DuskOrb.VisitSeconds();Of.Lights=DuskOrb.VisitLights();Of.Seed=DuskOrb.VisitSeed();Of.bScenario=bAOrbsVisit;
   double TruckShow=0;Of.bTruck=ArrayOrbsTruck(Of.TruckAt,TruckShow)&&TruckShow>.5;
   bSaroHeld=S47SaroAnchors::StepDuskOrb(M,Dt*TestPace,Of,Anchor,Age);
  }
  Felt.bOrbHeld=bSaroHeld; // FELT-EVENTS-20261204: the window anchor's held lights are drawn where it holds them
  if(OrbFleeAge<0)for(int32 I=0;I<DuskOrb.VisitLights();++I)
  {
   const int32 StopNow=OrbStopNow(I);if(StopNow==OrbStopLogged[I])continue;
   OrbStopLogged[I]=StopNow;if(StopNow>=0){UE_LOG(LogTemp,Display,TEXT("S47: dusk orb %d stops at %s at %.1f s"),I,FS47DuskOrb::Stops()[StopNow].Name,Age);}
  }
  // DALE-ORBHINT-20261124: the lights seen, for Dale's word if he is called soon after: one in view (150 m), or close out of doors.
  if((OrbSeenCheck-=Dt)<=0&&M->Freeform&&M->Freeform->Predecessor)
  {
   OrbSeenCheck=.5;
   for(int32 I=0;I<DuskOrb.VisitLights();++I)
   {
    if(FS47DuskOrb::Presence(Age,I,DuskOrb.VisitSeed(),DuskOrb.VisitSeconds())<=.5)continue;
    const FVector At=OrbAt(I);
    if(!InView(At,150)&&(PlayerIndoors(M)||FVector::Dist(M->Player->Pos,At)>25))continue;
    M->Freeform->Predecessor->LightsSeen(M->Freeform->Clock(),false);break;
   }
  }
  // The one line about them, the first time one is close or in sight: not from a room it cannot be seen from, and never again.
  if(OrbFleeAge<0&&!DuskOrb.Told()&&!DuskOrb.WasPhotographed())for(int32 I=0;I<DuskOrb.VisitLights();++I)
  {
   if(FS47DuskOrb::Presence(Age,I,DuskOrb.VisitSeed(),DuskOrb.VisitSeconds())<=.5)continue;
   const FVector At=OrbAt(I);
   if(!InView(At,150)&&!SaysAloud(FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(At.X,At.Z)),25,true,PlayerIndoors(M),true))continue;
   DuskOrb.Tell();Changed();
   if(M->UI)
   {
    FString Line=FString::Printf(TEXT("A low light moves between %s. Worth a photograph."),OrbPair.IsEmpty()?TEXT("the antennas"):*OrbPair);
    // FELT-EVENTS-20261204 (s47.events.Felt): the camera was only named in the Album tab; one plain line says where it is
    const bool bFeltCam=S47FeltEvents::On()&&M->FieldCamera&&!M->FieldCamera->bHave;
    if(bFeltCam)Line+=M->Freeform->CameraLeftOut()?TEXT(" Your camera is where you last had it."):TEXT(" The field camera is on the archive bench in the photo lab.");
    M->UI->Toast(Line,bFeltCam?9:6);
    if(bFeltCam)UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt dusk_orb: the toast says where the camera is"));
   }
   break;
  }
  // SNEAK-REST-20261204 (s47.scen.SneakRest with s47.scen.Sneak): scenario A's lights make out a person crouched with the lamp off at a
  // creep less plainly, and go up from them nearer (FS47ArrayOrbs::FleeAt); the Director's own visits, or a share of 1: FleeRange as before.
  const double FleeM=[&]{
   static S47Sneak::FFeetPace Feet; // (one player, one game: kept here, not saved)
   const bool bFoot=bAOrbsVisit&&M->Player&&!(M->World&&M->World->bDriving);
   const double FeetMps=Feet.Step(bFoot?FVector2D(M->Player->Pos.X,M->Player->Pos.Z):FVector2D::ZeroVector,Dt,bFoot);
   if(!bFoot)return FS47DuskOrb::FleeRange;
   const FS47Flashlight* Lamp=M->Night&&M->Night->Flashlight?M->Night->Flashlight.Get():nullptr;
   const double SeenK=S47Sneak::RestSeen(M->Player->Sneak(),Lamp&&Lamp->bOn&&!Lamp->Dead(),FeetMps);
   const double At=FS47ArrayOrbs::FleeAt(SeenK);
   // once a visit, the first time a person stands within the standing reach and they have not gone up: the log for the test
   static int32 LateSerial=-1;
   if(At<FS47DuskOrb::FleeRange&&OrbFleeAge<0&&!bSaroHeld&&LateSerial!=IncidentSerial)for(int32 I=0;I<DuskOrb.VisitLights();++I)
   {
    if(FS47DuskOrb::Presence(Age,I,DuskOrb.VisitSeed(),DuskOrb.VisitSeconds())<=.5)continue;
    const double D=FVector::Dist(M->Player->Pos,OrbAt(I));
    if(D<FS47DuskOrb::FleeRange&&D>=At){LateSerial=IncidentSerial;UE_LOG(LogTemp,Display,TEXT("S47: scen A seen late (low, dark): light %d %.1f m off has not gone up (%.1f m standing, %.1f m now, share %.2f)"),I,D,FS47DuskOrb::FleeRange,At,SeenK);break;}
   }
   return At;
  }();
  if(OrbFleeAge>=0)
  {
   OrbFleeAge+=Dt;
   if(OrbFleeAge>=FS47DuskOrb::FleeSeconds+.3){Finish(bPhoto,TEXT("The lights rose straight up the moment I came close."));return;}
  }
  else if(bSaroHeld){} // ANCHOR-SARO-20261203: held for the gaze, nothing startles it yet
  // SCEN-ARRAYORBS-20261121: the one over the truck keeps its distance as the others do (they go together; SNEAK-REST: FleeM above).
  else if(FVector TruckOrb;[&]{double Show=0;return ArrayOrbsTruck(TruckOrb,Show)&&Show>.5;}()&&FVector::Dist(M->Player->Pos,TruckOrb)<FleeM)
  {OrbFleeAge=0;OrbSawPlayer();UE_LOG(LogTemp,Display,TEXT("S47: dusk orb over the truck startled at %.1f s"),Age);}
  else for(int32 I=0;I<DuskOrb.VisitLights();++I)if(FS47DuskOrb::Presence(Age,I,DuskOrb.VisitSeed(),DuskOrb.VisitSeconds())>.5&&FVector::Dist(M->Player->Pos,OrbAt(I))<FleeM
   &&(!FS47OrbAscent::On()||FS47DuskOrb::LeaveAge(Age,I,DuskOrb.VisitSeed(),DuskOrb.VisitSeconds())<0)) // ORB-ASCENT-20261124: not one already climbing out
  {
   OrbFleeAge=0;OrbSawPlayer();UE_LOG(LogTemp,Display,TEXT("S47: dusk orb %d startled at %.1f s"),I,Age);
   if(M->Audio){FS47Sound O;O.Gain=.2f;O.At=OrbAt(I);O.Dest=TEXT("radio");const auto H=M->Audio->Sfx(TEXT("alienRadio"),O);if(H&&M->Audio->Ctx)H.Src->Stop(M->Audio->Ctx->CurrentTime()+.8);}
   break;
  }
 }
 if(Event==TEXT("observer")||Event==TEXT("service_presence")||Event==TEXT("feeder_presence")||Event==TEXT("array_presence"))
 {
  auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();if(!G)return;
  // FELT-EVENTS-20261204 (s47.events.Felt): the watcher first stands far off at the edge of a yard lamp's light, in the view; before near
  // contact is allowed that is the whole visit (no body comes near)
  if(Event==TEXT("observer")){bool bFeltDone=false;if(StepFeltObserver(Dt,bFeltDone))return;if(bFeltDone){Finish(bPhoto||bSeen);return;}}
  if(Stage==0&&Age>=6)
  {
   if((Event==TEXT("feeder_presence")||Event==TEXT("array_presence"))&&!Near(Anchor,12)){Finish(false);return;}
   const auto Mode=Event==TEXT("service_presence")?FS47RoswellBrain::EMode::Hunt:FS47RoswellBrain::EMode::Curious;
   // LOOP-R10B: the yard's visit comes in by the service door when it stands open (its places by the door first; none in reach for
   // twenty seconds, the usual places)
   const bool bByDoor=Event==TEXT("service_presence")&&M->Web->IsDoorOpen(TEXT("doorEast"))&&S47SaroLocks::VisitorMayOpen(S47SaroLocks::LockedNow(M,TEXT("doorEast")))&&Age<20;
   if(G->ControlledSpawn(1,Mode,false,bByDoor?TOptional<FVector>(ServiceDoorWay()):TOptional<FVector>())>0)
   {
    Stage=1;Changed();if(bByDoor)UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: service_presence: picks the service door, the body outside it"));
    // VISIT-SHAPE-20261117: the watcher's visit has a shape: it peers in, runs once looked at long or come close to, and leaves.
    // Not the feeder's or the array's: their body has to reach the cabinet for the fault, and they keep their own ends.
    if(Event==TEXT("observer"))G->ControlledShape(true);
   }
   else if(Age>35)Finish(false);return;
  }
  const auto Views=G->Individuals();
  for(const auto& I:Views)
  {
   const bool Visible=I.bRendered&&InView(I.Eye,35);
   bSeen|=Visible;
   if(Event==TEXT("observer")&&Visible)ObserveVisitor(I.Eye);
   if(Event==TEXT("array_presence")&&Stage==1&&!bControlled&&I.bRendered&&FVector::Dist(I.Pos,Anchor)<2.5&&M->Freeform->Field)
   {
    // A fault is only applied after a real native actor reaches the physical cabinet.
    // Presence plus a fault is a lead, not proof of intent or origin.
    bControlled=true;M->Freeform->Field->SabotageDish(M->Freeform->Field->ServiceDishId());Changed(); // ARRAY-WORK-20261120: it leaves its marks
   }
   if(Event==TEXT("service_presence")&&Stage==1&&I.State==FS47RoswellBrain::EState::Contact&&!(M->World&&M->World->bDriving))
   {const FString Why=TEXT("Something in the service yard got to me. I do not remember coming inside.");Finish(false);if(M->Night&&M->Night->Glimpses)M->Night->Glimpses->DevClear();M->Freeform->Recover(Why);return;}
  }
  const bool Safe=M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&!M->Web->IsDoorOpen(TEXT("doorSouth"))&&!M->Web->IsDoorOpen(TEXT("doorEast"));
  if(Stage==1&&((Event==TEXT("service_presence")&&Safe&&Age>15)||Age>Def->Duration))
  {G->ControlledRelease();Stage=2;Changed();}
  // VISIT-SHAPE-20261117: it has run and gone out of sight before its time: the visit is over (not waiting out Duration with nothing).
  // Not while a loaded group still waits to be put back (GroupRestore, or its area: ControlledPending).
  else if(Stage==1&&Event==TEXT("observer")&&Views.IsEmpty()&&!GroupRestore&&!G->ControlledPending())
  {UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: %s: the body has gone, %.0f s in"),*Event,Age);G->ControlledRelease();Stage=2;Changed();}
  if(Stage==2&&(Views.IsEmpty()||Age>Def->Duration+30))
  {
   // End pressure after a bounded withdrawal even if the player keeps watching.
   // Finish releases the body to its normal hidden retirement; it never removes it in view.
   // Seen is enough for the watcher at the base: a case about visitors cannot hang on having a camera to hand.
   Finish(Event==TEXT("service_presence")||bPhoto||(Event==TEXT("observer")&&bSeen));return;
  }
 }
 if((Event==TEXT("roof_steps")||Event==TEXT("quiet_zone")||Event==TEXT("flyover")||Event==TEXT("close_pass"))&&Age>=SoundAt)
 {
  SoundAt=Age+(Event==TEXT("roof_steps")?Random.FRandRange(2.5,5):Random.FRandRange(5,8));
  if(M->Audio)
  {
   FS47Sound O;O.At=Event==TEXT("roof_steps")?Anchor+FVector(FMath::Sin(Age)*2,0,0):Event==TEXT("close_pass")?ClosePassAt(Anchor,Age):Anchor+FVector(Age*2,0,0);O.Gain=Event==TEXT("roof_steps")?.45f:.2f;O.Lp=Event==TEXT("roof_steps")?1800:500;
   if(Event==TEXT("roof_steps")){FVector StepAt=O.At.GetValue();float StepGain=O.Gain,StepLp=O.Lp;FeltRoofStep(StepAt,StepGain,StepLp);O.At=StepAt;O.Gain=StepGain;O.Lp=StepLp;} // FELT-EVENTS-20261204
   M->Audio->Sfx(Event==TEXT("roof_steps")?TEXT("stepConcrete0"):TEXT("thudSoft"),O);
   // A heard lead is tied to an emitted nearby impact, never to a timer alone.
   if(Event==TEXT("roof_steps")&&Near(O.At.GetValue(),12))ObserveVisitor(O.At.GetValue(),true);
  }
 }
 if(Event==TEXT("landing_trace")&&Effects->PresentedComponent(Effects->SampleFor(Scene))&&InView(Anchor,8))ObserveVisitor(Anchor);
 if(Event==TEXT("quiet_zone")&&M->Audio)
 {const bool Inside=Near(Anchor,5);M->Audio->HoldRoomTone(Inside?.15f:1.f);if(Stage==0&&Inside){Stage=1;Changed();}else if(Stage==1&&!Inside){Stage=2;Changed();}}
 if(Event==TEXT("roof_steps")&&Age>=6&&Near(FVector(9,0,0),8)&&!M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos))
 {
  // N1110: once, when the player first goes out under the steps; the script is the yard's quiet and the steps going on (nothing if it cannot play)
  if(Stage==0){FS47EventCtx Yard;Yard.Points.Add(TEXT("roof"),Anchor);S47EventScript::Play(M,TEXT("roof_steps_yard"),Yard);}
  bSeen=true;Stage=1;
 }
 // EVENTS-WAIT-20261127 (S47EventsWait.h): reported over a place and passed on by Dale, the low lights hang there until the player
 // comes near enough that they go up, at most S47EventsWait::LightsCapS (or dawn): near the end of their visit they go round once more (their drift's period).
 if((Event==TEXT("farm_lights")||Event==TEXT("town_lights"))&&M->Freeform)
 {
  const double HoldFrom=FMath::Min(Def->Duration,240.)-10.;
  if(Age>HoldFrom&&HoldFrom>30)
  {
   const FS47Predecessor* Dale=M->Freeform->Predecessor.Get();
   const double Clock=M->Freeform->Clock();
   const bool bTold=Dale&&Dale->Ask().Kind==TEXT("lights")&&Dale->Ask().Place==LightPlace&&FS47Predecessor::TaskOpenAt(Dale->Ask(),Clock);
   // HOOK-WAITS-20261203 (s47.hive.HookWaits): a caught signal holds them as Dale's task does: they are tonight's lure's hook over its place
   const bool bLureHeld=!bTold&&LureHoldsHere();
   if(S47EventsWait::LightsWait(S47EventsWait::On(),bForcedEvent,OrbFleeAge>=0,bTold||bLureHeld,LightsBegan,Clock))
   {
    Age-=FMath::Min(2*UE_DOUBLE_PI/.05,HoldFrom-20.);
    if(!LightsHeldSaid){LightsHeldSaid=true;UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: events wait: %s over %s wait for the player (%s), 2.5 game hours at most"),*Event,*LightPlace,bLureHeld?TEXT("the lure's hook, its signal caught or circled"):TEXT("Dale's task is out"));}
   }
  }
 }
 // The low lights' visits are of uneven length, written with each one.
 if(Age>(Event==TEXT("dusk_orb")?FMath::Min(Def->Duration,DuskOrb.VisitSeconds()):Def->Duration)&&Event!=TEXT("observer")&&Event!=TEXT("service_presence")&&Event!=TEXT("feeder_presence")&&Event!=TEXT("array_presence"))
 {
  if(Def->Action==TEXT("service")||Def->Action==TEXT("feeder")){Finish(false);return;} // leave actual unresolved hardware state intact
  if(Event==TEXT("roof_steps")){if(bSeen){FS47EventCtx Over;S47EventScript::Play(M,TEXT("roof_steps_end"),Over);}Finish(bSeen);return;} // N1110: the finding is Finish's, key unchanged
  Finish(bPhoto||bCompared||(Event==TEXT("quiet_zone")&&Stage==2));
 }
}
// True when this has decided what the event does this step. Nobody near and it is only a parked car, as on any other night.
bool FS47FreeformDirector::StepCarLight(double Duration)
{
 const auto Tk=M->Freeform->Taken;if(!Tk)return false;
 if(CarStage==0)
 {
  const bool bVisit=M->Freeform->FarmSite&&M->Freeform->FarmSite->VisitWantsGround();
  if(!M->Freeform->TheirHoursNow(M->Freeform->Clock())||!Near(EmptyCarReference,32)||bVisit||M->ModalOpen())return false;
  // BeginOver asks the night's rules for "taken" (one dangerous meeting a night, the first day free): refused, it is a parked car.
  if(!Tk->BeginOver(ES47Taker::Roswell,TEXT("the car in the staff bay"),EmptyCarFoot))return false;
  CarStage=1;CarLightClock=M->Freeform->Clock();Changed();return true;
 }
 if(CarStage==1)
 {
  // The time to inspect it afterwards is not used up while the light stands there.
  Age=FMath::Min(Age,Duration-60);
  if(Tk->Stage()==FS47Taken::EStage::Lift||Tk->Stage()==FS47Taken::EStage::Away)bCarTaken=true;
  if(Tk->Busy())return true;
  // Taken: FS47Taken wrote what they can check, and the car is no longer the story.
  if(bCarTaken){Finish(false);return true;}
  CarStage=2;Changed();return true;
 }
 if(Age>Duration)Finish(bPhoto,TEXT("A light stood over the empty car in the staff bay, then went out. I did not go up to the car afterward."));
 return true;
}
void FS47FreeformDirector::RetainObservation(const FS47FreeformObservation& Observation)
{
 if(!Observation.Valid())return;
 auto* Existing=FieldObservations.FindByPredicate([&](const FS47FreeformObservation& P){return P.Id==Observation.Id;});
 if(Existing)
 {
  // Preserve the first measured date/place/bearing. A later photograph is a supplement.
  if(!Existing->PhotoId.IsEmpty()||Observation.PhotoId.IsEmpty())return;
  Existing->PhotoId=Observation.PhotoId;
  if(M&&M->Freeform)M->Freeform->RecordEvidence(TEXT("observation-photo.")+Existing->Id,Existing->Text());
 }
 else
 {
  FieldObservations.Add(Observation);
  // FIELD-SOURCES-20261114 trinn 1: seen where tonight's source is (the player's place now; the text is unchanged)
  if(M&&M->Freeform&&FieldObservations.Last().SourceId.IsEmpty()){FieldObservations.Last().SourceId=M->Freeform->SourceHere();M->Freeform->SourceLink(FieldObservations.Last().SourceId,TEXT("observation"),Observation.Id);}
  if(M&&M->Freeform)M->Freeform->RecordEvidence(TEXT("observation.")+Observation.Id,Observation.Text());
 }
 Changed();
}
void FS47FreeformDirector::ObserveVisitor(const FVector& At,bool Heard)
{
 if(!M||!M->Freeform||!M->Player||IncidentId.IsEmpty()||(Event!=TEXT("roof_steps")&&Event!=TEXT("observer")&&Event!=TEXT("landing_trace")))return;
 FS47FreeformObservation O;O.Id=IncidentId;O.Event=Event;O.Day=M->Freeform->Day();O.Clock=M->Freeform->Clock();O.bHeard=Heard;
 O.Bearing=FS47FreeformObservation::Direction(M->Player->Pos,At);O.PhotoId=PhotoId;
 static const TMap<FString,FString> Places=[]
 {
  TMap<FString,FString> Out;
  for(const auto& Value:S47J::Arr(S47J::Read(FreeformEventsJson),TEXT("events")))
  {const auto D=Value->AsObject();const FString Place=S47J::Str(D,TEXT("observationPlace"));if(!Place.IsEmpty())Out.Add(S47J::Str(D,TEXT("id")),Place);}
  return Out;
 }();
 if(const FString* Place=Places.Find(Event))O.Place=*Place;
 RetainObservation(O);
}
void FS47FreeformDirector::Finish(bool Evidence,const FString& Text)
{
 if(Event.IsEmpty())return;
 S47NightTally::End(S47LoudSlots::ESys::Light,Event,TEXT("finished"));
 S47NightTally::End(S47LoudSlots::ESys::Hook,Event,TEXT("finished"));
 if(Event==TEXT("farm_lights"))S47FarmAnchors::EndMesaLight(); // ANCHOR-FARM-20261203: its gaze line, if the act ended before the lights went up
 if(Event==TEXT("dusk_orb"))S47SaroAnchors::EndDuskOrb(); // ANCHOR-SARO-20261203: the same for the station's anchors
 HideFeltFigure(); // FELT-EVENTS-20261204
 const auto* D=Definition(Event);const bool Threat=D&&D->Family==TEXT("threat");
 // SCEN-ARRAYORBS-20261121: one of its visits, or its close pass, is over. The flat north's low lights as its visit leave no marks for
 // a site's visit (the scenario has no contact): what they leave is the scenario's own.
 const bool bScenarioFlat=bAOrbsVisit&&Event==TEXT("farm_lights");
 ArrayOrbsEnded();
 // M1-MEASURE-20261113: the director's own events in the night's summary, when the player saw it (its bSeen: in view, heard near
 // for the steps, or photographed); an F10 one is not counted, as the happenings' own are not.
 if(bSeen&&(!bForcedEvent||bPeakAct))FS47Happenings::TellOther(M,*Event,FString::Printf(TEXT("day %d"),M&&M->Freeform?M->Freeform->Day():0));
 if((Event==TEXT("farm_lights")||Event==TEXT("town_lights"))&&!bScenarioFlat&&M&&M->Freeform&&M->Freeform->FarmSite)
 {
  // TOM-REPORTED-20261117: seen there (come near enough that they went up, OrbFleeAge: in the scene and in range; or photographed):
  // the report is done (ReportDone). Lights seen far off from somewhere else do not count.
  if(bPhoto||(OrbFleeAge>=0&&!bLightsWithdrew))ReportWitnessed=LightPlace; // (LIGHTS-WITHDRAW-20261204: gone up for their time is not come near)
  // Their marks where they were, at whichever place that was: the farm's pasture as any other.
  const FS47EventPlaces* Places=PlacesOf(M);const FS47EventPlace* P=Places?Places->Find(LightPlace):nullptr;
  // LOOP-R10B: the barn already heard: the farm's marks are by its door, and something waits there
  // HOOK-WAITS-20261203 (s47.hive.HookWaits): lights brought over the lure's place for it (bLureLights), the lure caught or circled wide,
  // leave the Hive's mark there (MarkNext, as the carrier's trace), never over tonight's marks already standing there
  const int32 FinNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
  const FS47FarmSite& FinSite=*M->Freeform->FarmSite;
  const bool bHiveMark=LureHoldsHere()&&!S47Crosstalk::MarksStand(FinSite.Armed(),FinSite.SiteNight(),FinSite.PlaceId(),FinNight,LightPlace);
  if(BarnHeardAt>=0&&LightPlace==TEXT("farm"))ArmBarn(bHiveMark);
  else
  {
   if(bHiveMark)S47Crosstalk::GroundMark(M,M->Freeform->FarmSite.Get(),FinNight,M->Freeform->Seed());
   // PEAK-COMES-20261204: the Peak's lights leave theirs where they hung, on this ground
   M->Freeform->FarmSite->Arm(M->Freeform->Clock(),LightPlace,LightPlaceTitle(LightPlace),bPeakLights?Scene:P?FS47EventPlaces::AreaOf(*P):Scene,bPeakLights?PeakGround:LightPlacePoint(LightPlace));
  }
 }
 // After the first photograph a visit pays nothing more: what it gives is what it leaves at the antenna it was over (M7).
 if(Event==TEXT("dusk_orb")&&DuskOrb.VisitAfterPhoto()&&M&&M->Freeform)
 {FString Dish;FVector At;if(OrbDish(M,Anchor,Dish,At))DuskOrb.LeaveFor(TEXT("orb"),Dish,At,M->Freeform->Clock(),DuskOrb.VisitClock());}
 // FIX-20261110: the standby generator carried the station through it: the line recorder kept writing, and that strip is a record
 // of its own, seen or not, photographed or not. In the dark there is nothing but what the operator saw.
 if(bSkyCut&&M&&M->Freeform&&M->Freeform->SkyRode())
 {
  const int32 Sec=int32(FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.));
  const FString Key=M->Freeform->HasFinding(TEXT("mains-ride"))?FString::Printf(TEXT("mains-ride.day%d"),M->Freeform->Day()):FString(TEXT("mains-ride"));
  M->Freeform->RecordEvidence(Key,FString::Printf(TEXT("Mains failure under a clear sky, %02d:%02d. The standby generator carried the station and the line recorder kept writing: the feeder voltage sags in steps for most of a minute before the light crosses, and the mains are gone while it is overhead. No fault found on the feeder. Strip kept."),Sec/3600,(Sec/60)%60));
 }
 bSkyCut=false;SkyPrelude=0;
 if(Evidence&&M&&M->Freeform&&D)
 {
  FString Record=Text.IsEmpty()?D->Finding:Text;
  if(!PhotoId.IsEmpty())Record+=TEXT("\nThe original photograph is in the album.");
  const FString Key=M->Freeform->HasFinding(Event)?Event+FString::Printf(TEXT(".day%d"),M->Freeform->Day()):Event;
  M->Freeform->RecordEvidence(Key,Record);
 }
 if(M&&M->Night&&M->Night->Glimpses&&(Event==TEXT("observer")||Event==TEXT("feeder_presence")||Event==TEXT("array_presence")||Threat))M->Night->Glimpses->ControlledRelease();
 if(Instrument(Event)&&M&&M->Freeform){M->Freeform->SetAnomaly(false);M->Freeform->SetPhenomenon(FString());}
 bCarLight=bCarTaken=false;CarStage=0;CarLightClock=-1;
 Effects->Hide();if(M&&M->Audio){M->Audio->Stop(TEXT("freeformEvent"));M->Audio->HoldRoomTone(1);}
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: Freeform event %s ended evidence=%d"),*Event,Evidence);
 {const FS47RhythmData Plain;const FS47RhythmData& R=M&&M->Rhythm?M->Rhythm->Data():Plain;RestUntil=FMath::Max(RestUntil,ActiveTime+(Threat?R.RestDanger:R.RestOther));}
 Event.Empty();PlaceId.Empty();Stage=0;bApplied=bEffectsApplied=false;NextAt=FMath::Max(NextAt,RestUntil);Changed();
}
FString FS47FreeformDirector::Label(const FString& Id)const
{
 if(!bEnabled||Event.IsEmpty())return {};
 if(Id==TEXT("ff:event-check")&&Event==TEXT("empty_car")&&!(bCarLight&&CarStage==1))return TEXT("Inspect the unoccupied car and dashboard clock");
 if(Id==TEXT("ff:event-sample")&&Event==TEXT("landing_trace")&&!TraceRaked())return bPhoto?TEXT("Pick up the loose fragment"):TEXT("Photograph the marked surface before moving anything");
 return {};
}
bool FS47FreeformDirector::Use(const FString& Id)
{
 if(!bEnabled||Event.IsEmpty()||!M||!M->Freeform)return false;
 if(Id==TEXT("ff:control")){bControlled=true;Changed();return false;}
 if(Id==TEXT("ff:compare")&&Instrument(Event))
 {if(bControlled){bCompared=true;Finish(true);}return false;}
 if(Id==TEXT("ff:archive")&&Event==TEXT("response_lights")&&bControlled){Finish(true);return false;}
 if(Id==TEXT("ff:telex")&&Event==TEXT("unsigned_telex"))
 {
  FS47Doc Doc;Doc.Id=TEXT("ff_unsigned_telex_")+FString::FromInt(M->Freeform->Day());Doc.Kind=TEXT("telex");Doc.Title=TEXT("Unsigned line / retained original");Doc.Stamp=M->Story?M->Story->ClockText(true):FString();
  Doc.Page=TEXT("RECEIVED / NO VERIFIED SENDER\n\nTO SARO NIGHT OPERATOR. YOUR LAST LOGGED OBSERVATION IS ON FILE HERE. NO FURTHER REPORT NEEDED.\n\nThe answerback is blank. The line went dead as soon as it finished printing.");
  if(M->Story)M->Story->AddDoc(Doc);if(M->UI)M->UI->Document(Doc);Finish(true);return true;
 }
 if(Id==TEXT("ff:event-check")&&Event==TEXT("empty_car")&&bCarLight&&CarStage==1)return true;
 // Gone up to it afterwards: not what the ordinary night's car shows.
 if(Id==TEXT("ff:event-check")&&Event==TEXT("empty_car")&&Near(EmptyCarReference,4)&&bCarLight&&CarStage==2)
 {
  const FString Stopped=FS47FreeformCases::Clock(FMath::Fmod(CarLightClock,86400.));
  Finish(true,FString::Printf(TEXT("The empty car in the staff bay, after a light stood over it. Roof warm, hood cold, ignition off, dashboard clock stopped at %s."),*Stopped));
  if(M->UI)M->UI->Toast(FString::Printf(TEXT("Roof warm. Hood cold. Ignition off. The dashboard clock has stopped at %s. No driver in sight."),*Stopped),6);
  return true;
 }
 if(Id==TEXT("ff:event-check")&&Event==TEXT("empty_car")&&Near(EmptyCarReference,4))
 {Finish(true);if(M->UI)M->UI->Toast(TEXT("Hood warm. Ignition off. The dashboard clock is six minutes behind the station clock. No driver in sight."),6);return true;}
 if(Id==TEXT("ff:event-sample")&&Event==TEXT("landing_trace")&&!TraceRaked()&&Near(Anchor,2.7))
 {if(!bPhoto){if(M->UI)M->UI->Toast(TEXT("Photograph it where it lies before you pick it up."),4);return true;}M->Freeform->AddItem(TEXT("fragment"),1);Finish(true);return true;}
 return false;
}
void FS47FreeformDirector::OrbLightCount(int32& On,int32& Shadowed,float& Lumens,float& Radius)const
{
 On=Shadowed=0;Lumens=Radius=0;if(!Effects)return;
 for(const auto& W:Effects->OrbLight)if(const auto* L=W.Get())if(L->IsVisible())
 {++On;Shadowed+=L->CastShadows?1:0;Lumens=FMath::Max(Lumens,L->Intensity);Radius=FMath::Max(Radius,L->AttenuationRadius);}
}
FVector FS47FreeformDirector::OrbRecordAt()const
{
 const auto* C=Effects?Effects->Orb.Get():nullptr;return C?S47Three::ToThree(C->Bounds.Origin):FVector::ZeroVector;
}
bool FS47FreeformDirector::PhysicalObjectPresented()const
{
 if(!bEnabled||!Effects)return false;
 if(Event==TEXT("dusk_orb")){const auto* C=Effects->Orb.Get();return M&&M->Web&&M->Web->Area()==Scene&&IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame;}
 if(Event==TEXT("close_pass"))return M&&M->Web&&M->Web->Area()==Scene&&Effects->Ufo&&Effects->Ufo->Presented();
 if(Event==TEXT("response_lights")||Event==TEXT("flyover")||Event==TEXT("close_pass")||Event==TEXT("farm_lights")||Event==TEXT("town_lights"))
  return Effects->PartPresented(1)&&Effects->PartPresented(2)&&Effects->PartPresented(3)&&(Event!=TEXT("close_pass")||Effects->PartPresented(0));
 const FS47Obj Object=Event==TEXT("landing_trace")?Effects->SampleFor(Scene):Event==TEXT("empty_car")?Effects->Car:FS47Obj();
 const auto* C=Effects->PresentedComponent(Object);
 return C&&(C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly||C->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics)&&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block;
}
namespace
{
 // Sample the central half of the native component's projected bounds. The outer
 // rectangle includes background around the silhouette; it must not decide exposure.
 double SubjectMean(const TArray<FColor>& Pixels,int32 W,int32 H,const FBox2D& Region)
 {
  if(!Region.bIsValid||W<=0||H<=0||Pixels.Num()!=W*H)return -1;
  const FVector2D Margin=(Region.Max-Region.Min)*.25;
  const FVector2D A=Region.Min+Margin,B=Region.Max-Margin;
  if(!FMath::IsFinite(A.X)||!FMath::IsFinite(A.Y)||!FMath::IsFinite(B.X)||!FMath::IsFinite(B.Y))return -1;
  const int32 X0=FMath::Clamp(FMath::CeilToInt(A.X*W),0,W),X1=FMath::Clamp(FMath::FloorToInt(B.X*W),0,W);
  const int32 Y0=FMath::Clamp(FMath::CeilToInt(A.Y*H),0,H),Y1=FMath::Clamp(FMath::FloorToInt(B.Y*H),0,H);
  if(X1-X0<2||Y1-Y0<2)return -1;
  double Sum=0;for(int32 Y=Y0;Y<Y1;++Y)for(int32 X=X0;X<X1;++X){const auto& C=Pixels[Y*W+X];Sum+=.3*C.R+.59*C.G+.11*C.B;}
  return Sum/((X1-X0)*(Y1-Y0));
 }
}
// D48-20261110: the table of what is strange enough to pay. Base is dollars before quality; the week's side cap (35) still rules the sum.
// Rarer and stranger pays more: lights in the high sky 14, ground evidence 12 to 16, the Director's own incidents 20, a figure or a
// shade 20 to 28, the small grey and the aftermath 24, the pale and the tall one in the open 30 to 32, the big night 35.
// Ordinary things are not in it and pay nothing: dust devil, rabbits, cattle, tracks of the truck, the hitchhiker, cars, humour,
// lit windows, the balloon.
FString FS47FreeformDirector::StrangeGroupOf(const FString& K)
{
 if(K==TEXT("glimpse_nordic"))return TEXT("nordic");
 if(K==TEXT("glimpse_cosmic"))return TEXT("cosmic");
 if(K==TEXT("glimpse_tall"))return TEXT("tallfigure");
 if(K==TEXT("glimpse_shadow"))return TEXT("shadow");
 if(K==TEXT("glimpse_crawler"))return TEXT("crawler");
 // (TRIPO5-20261121) SCEN-DOSSIER-JN-20261122: each Tripo figure its own creature's group (s47.dossier.Later 0: the small ones' or the tall figure's, as before)
 if(K.StartsWith(TEXT("glimpse_")))if(const S47Tripo5::FModel* T5=S47Tripo5::Find(K.Mid(8)))return S47Dossier::LaterOwn()?T5->Group:T5->Before;
 if(K==TEXT("shade"))return TEXT("shade");
 if(K==TEXT("carcass")||K.StartsWith(TEXT("deadcow")))return TEXT("cattle"); // (TRIPO-1115: deadcow_angus, deadcow_charolais too)
 if(K==TEXT("ring")||K==TEXT("embers"))return TEXT("scorch");
 if(K==TEXT("roadtracks_low")||K==TEXT("roadtracks_tall"))return TEXT("prints");
 if(K==TEXT("bigglow_column")||K==TEXT("bigglow_fall")||K==TEXT("bigglow_rise"))return TEXT("bigglow");
 if(K==TEXT("bigmark_column")||K==TEXT("bigmark_fall")||K==TEXT("bigmark_rise"))return TEXT("bigmark");
 return FString();
}
bool FS47FreeformDirector::FigureClaim(const FString& ClaimId)
{
 // LOOP-R2A-20261116: a claim on a figure (a body, a shape on foot), not on lights, marks or the cattle
 if(!ClaimId.StartsWith(TEXT("strange.")))return false;
 FString G=ClaimId.Mid(8);int32 Dot=INDEX_NONE;if(G.FindChar('.',Dot))G.LeftInline(Dot);
 for(const TCHAR* F:{TEXT("shade"),TEXT("shadow"),TEXT("tallfigure"),TEXT("crawler"),TEXT("nordic"),TEXT("cosmic"),TEXT("roswell"),TEXT("pale"),TEXT("tall"),
  TEXT("visor"),TEXT("claws"),TEXT("siege"),TEXT("redmist"),TEXT("haul")})if(G==F)return true; // (SCEN-DOSSIER-JN-20261122: the Tripo figures' own groups)
 return false;
}
int32 FS47FreeformDirector::StrangeBase(const FString& G)
{
 static const TPair<const TCHAR*,int32> Table[]={
  {TEXT("sky"),14},{TEXT("marks"),12},{TEXT("prints"),12},{TEXT("scorch"),14},{TEXT("cattle"),16},{TEXT("bigmark"),28},{TEXT("bigglow"),35},
  {TEXT("shade"),20},{TEXT("shadow"),22},{TEXT("tallfigure"),26},{TEXT("crawler"),24},{TEXT("nordic"),28},{TEXT("cosmic"),30},
  {TEXT("roswell"),24},{TEXT("pale"),30},{TEXT("tall"),32},{TEXT("aftermath"),24},{TEXT("cowlift"),34},{TEXT("strike"),18},{TEXT("fulgurite"),12},{TEXT("place"),FS47Places::PlacePhotoPay},{TEXT("sabotage"),14},
  {TEXT("visor"),24},{TEXT("claws"),24},{TEXT("siege"),24},{TEXT("redmist"),26},{TEXT("haul"),24},{TEXT("lowlight"),16}}; // (STRIKE-FIELD-20261116: Tafoya Flat; ARRAY-WORK-20261120: a forced cabinet, as a scorched ring pays; SCEN-DOSSIER-JN-20261122: the Tripo figures what their old groups paid)
 for(const auto& T:Table)if(G==T.Key)return T.Value;
 return 0;
}
namespace
{
 FString StrangeTitleOf(const FString& G)
 {
  static const TPair<const TCHAR*,const TCHAR*> Names[]={
   // EVIDENCE-DOSSIER-20261113 (Tom): what it looked like, never what it is. The game hands out no name for any of them
   // (S47Marginalia::NamesKind; the self-test reads every title here).
   {TEXT("roswell"),TEXT("small figure")},{TEXT("pale"),TEXT("low shape on the ground")},{TEXT("tall"),TEXT("tall figure")},
   {TEXT("nordic"),TEXT("still figure")},{TEXT("cosmic"),TEXT("lit figure")},{TEXT("tallfigure"),TEXT("tall figure")},{TEXT("shadow"),TEXT("shadow figure")},
   {TEXT("crawler"),TEXT("low shape on four legs")},{TEXT("shade"),TEXT("figure on the height")},{TEXT("cattle"),TEXT("dead cow")},{TEXT("scorch"),TEXT("scorched ring")},
   {TEXT("prints"),TEXT("prints on the shoulder")},{TEXT("cowlift"),TEXT("cow in the light")},{TEXT("bigglow"),TEXT("big light")},{TEXT("bigmark"),TEXT("big night marks")},
   {TEXT("strike"),TEXT("lightning on the flat")},{TEXT("fulgurite"),TEXT("fused sand on the flat")},{TEXT("place"),TEXT("the place the slip pointed at")},{TEXT("sabotage"),TEXT("forced service cabinet")},
   // SCEN-DOSSIER-JN-20261122: the Tripo figures, each by its look
   {TEXT("visor"),TEXT("short figure with a dark visor")},{TEXT("claws"),TEXT("broad figure with claws")},{TEXT("siege"),TEXT("small figure with big ears")},
   {TEXT("redmist"),TEXT("tall figure in a red light")},{TEXT("haul"),TEXT("small hairy figure")},
   {TEXT("lowlight"),TEXT("light over the land")}}; // ORB-PHOTO-20261125
  for(const auto& N:Names)if(G==N.Key)return N.Value;
  return G;
 }
}
bool FS47FreeformDirector::Secured(const FS47AlbumShot& Shot,bool bFogged){return !bFogged&&!Shot.bUnavailable&&Shot.LabStage!=0;}
bool FS47FreeformDirector::ShotCounts(const FS47AlbumShot& Shot,bool bFogged){return !bFogged&&!Shot.bUnavailable&&Shot.IsDeveloped();}
bool FS47FreeformDirector::MaySwap(const FS47AlbumShot* Current,bool bCurrentFogged,double CurrentQuality,double NewQuality)
{
 // review (trinn 3): the claim's print as it stands: gone or fogged, anything takes its place; out of the camera and sound, nothing
 // still on the roll does; on the roll like the new one, the better frame stands (as before)
 if(!Current||bCurrentFogged||Current->bUnavailable)return true;
 if(Secured(*Current,false))return false;
 return NewQuality>CurrentQuality;
}
int32 FS47FreeformDirector::SecureClaims(const TArray<FS47AlbumShot>& Shots,const TSet<FString>& Fogged)
{
 // review (trinn 3): a claim whose print was fogged falls back to a secured print of the same claim, the latest of them
 int32 Made=0;
 for(FPhotoClaim& C:Claims)
 {
  if(C.bPaid||C.PhotoId.IsEmpty()||!Fogged.Contains(C.PhotoId))continue;
  const FString Target=TEXT("freeform:")+C.Id;
  const FS47AlbumShot* Best=nullptr;
  for(const FS47AlbumShot& Shot:Shots)
   if(Shot.Id!=C.PhotoId&&Secured(Shot,Fogged.Contains(Shot.Id))&&Shot.Targets.ContainsByPredicate([&Target](const TPair<FString,FVector2D>& P){return P.Key==Target;})&&(!Best||Shot.Clock>Best->Clock))Best=&Shot;
  if(!Best)continue;
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: photograph rule: claim %s falls back from fogged %s to secured %s"),*C.Id,*C.PhotoId,*Best->Id);
  C.PhotoId=Best->Id;++Made;
 }
 if(Made>0)Changed();
 return Made;
}
int32 FS47FreeformDirector::ClaimReward(const FPhotoClaim& Claim)
{
 // STANDING-20261124 (s47.econ.EvidenceStanding): the photograph's pay is half the EvidenceLeads level; its standing is the reward
 return FS47FreeformSession::EvidencePay(ClaimRewardLead(Claim));
}
int32 FS47FreeformDirector::ClaimRewardLead(const FPhotoClaim& Claim)
{
 // FIELD-SOURCES-20261114 trinn 3 (Tom, decision 4: distance gives no bonus): a claim at a field source pays its group's base
 // whatever its size in the frame; one with no source pays by quality as before.
 if(Claim.SourceId.IsEmpty())return PhotoReward(Claim.Id,Claim.Quality);
 // LOOP-SIMPLE-20261124 (s47.econ.EvidenceLeads): at a source the frame's own quality scales the base, 3/4 to twice it (a place's own
 // photograph keeps its flat pay); with the switch off the base, flat, as before
 if(!Claim.Id.StartsWith(TEXT("strange.")))return FS47FreeformSession::EvidenceLeads()?SourceReward(20,Claim.Quality):20;
 FString G=Claim.Id.Mid(8);int32 Dot=INDEX_NONE;if(G.FindChar('.',Dot))G.LeftInline(Dot);
 return FS47FreeformSession::EvidenceLeads()&&G!=TEXT("place")?SourceReward(StrangeBase(G),Claim.Quality):StrangeBase(G);
}
int32 FS47FreeformDirector::SourceReward(int32 Base,double Quality)
{
 if(Base<=0)return 0;
 const double Q=FMath::IsFinite(Quality)?FMath::Clamp(Quality/.25,0.,1.):0.;
 return FMath::Max(1,FMath::RoundToInt(Base*FMath::Lerp(.75,2.,Q)));
}
int32 FS47FreeformDirector::PhotoReward(const FString& ClaimId,double Quality)
{
 if(!ClaimId.StartsWith(TEXT("strange.")))return 20;
 FString G=ClaimId.Mid(8);int32 Dot=INDEX_NONE;if(G.FindChar('.',Dot))G.LeftInline(Dot);
 const int32 Base=StrangeBase(G);if(Base<=0||!FMath::IsFinite(Quality))return 0;
 return FMath::Max(1,FMath::RoundToInt(Base*FMath::Lerp(.6,1.25,FMath::Clamp(Quality/.25,0.,1.))));
}
namespace
{
 // The rotating saucer's world box includes sky and grows with yaw. Looking up
 // from below, meter the solid lower hull inside the rim, in world centimetres.
 // The hull is upright, circular and centred on its pivot. Do not rotate the box.
 FBox LowerHull(const FBox& Local,const FVector& Pivot,double LensZ)
 {
  if(!Local.IsValid||!(Local.Min.Z<0.&&Local.Max.Z>0.&&LensZ<Pivot.Z+Local.Min.Z))return FBox(ForceInit);
  const double Radius=FMath::Min(FMath::Min(-Local.Min.X,Local.Max.X),FMath::Min(-Local.Min.Y,Local.Max.Y));
  if(!(Radius>0.))return FBox(ForceInit);
  const double R=Radius/FMath::Sqrt(2.);
  return FBox(Pivot+FVector(-R,-R,Local.Min.Z),Pivot+FVector(R,R,0.));
 }
 // Measure both regions on the same retained frame before Album applies the gaze lift.
 // A separate paid subject still needs its own proof in Photo, even on a kept frame.
 bool ReadFieldPrint(FS47AlbumShot& Shot,const FString& Source,const FVector2D& Centre,double Size,const FBox2D& Region,
  const FBox2D& ClaimRegion,double Threshold,uint8& Kind,TFunctionRef<int32()> GradeBody,bool bOrb=false)
 {
  if(!(Size>=.025)||!FMath::IsFinite(Size))return false;
  TArray<FColor> Pixels;int32 W=0,H=0;
  if(!S47Image::DecodePixels(Shot.Url,Pixels,W,H)){Kind=uint8(S47PhotoLoop::EShot::Dark);return false;}
  double Mean=SubjectMean(Pixels,W,H,Region);
  if(Mean<0&&bOrb&&Region.bIsValid&&W>=320&&H>=200&&H<300&&FMath::IsFinite(Centre.Y))
  {
   // At 200 rows the inner half of a .02-high orb can round inward to just one row.
   // Snap vertically to the nearest pixel boundary. After the centre crop and inward
   // rounding, +/-1.125 yields precisely the two nearest rows. Never retry a dark reading.
   const int32 Row=FMath::RoundToInt(Centre.Y*H);
   FBox2D Aligned=Region;
   Aligned.Min.Y=(Row-2.25)/H;Aligned.Max.Y=(Row+2.25)/H;
   Mean=SubjectMean(Pixels,W,H,Aligned);
  }
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: field photo %s on %s: size %.4f mean %.2f threshold %.2f"),*Source,*Shot.Id,Size,Mean,Threshold);
  if(!(Mean>=Threshold)){Kind=uint8(S47PhotoLoop::EShot::Dark);return false;}
  const int32 Grade=GradeBody();
  if(Grade<S47PhotoLoop::GradeFaint)return false;
  Shot.Targets.Add({S47PhotoGaze::FieldKey(Source),Centre});
  Shot.Grade=Grade;Kind=uint8(S47PhotoLoop::EShot::Kept);
  return !(SubjectMean(Pixels,W,H,ClaimRegion)>=Threshold);
 }
 void GradeClaim(FS47AlbumShot& Shot,bool bDarkBesideField,bool bLamps,TFunctionRef<int32()> GradeSubject)
 {
  if(!bDarkBesideField||bLamps)Shot.Grade=GradeSubject();
 }
}
void FS47FreeformDirector::TagPhoto(FS47AlbumShot& Shot)
{
 TaggedShot.Empty();TaggedIncident.Empty();TaggedTitle.Empty();bTaggedLamps=false;TaggedQuality=0;TaggedRegion=FBox2D(ForceInit);PhotoSubjectMean=-1;PendingOrdShot.Empty();PendingOrds.Reset();
 // FELT-0212: the hand-held frame's result starts unjudged (a trail or trip camera's frame is nobody's shutter); Empty only once the
 // whole frame test ran and found nothing, Caught/Dark/Kept only once Photo read the print
 if(!Shot.Id.StartsWith(TEXT("trail"))&&!Shot.Id.StartsWith(TEXT("trip"))){ShutterShot=Shot.Id;ShutterKind=uint8(S47PhotoLoop::EShot::Unknown);bShutterHot=false;}
 if(!bEnabled||Shot.Id.IsEmpty()||Shot.bUnavailable||!M||!M->FieldCamera||!M->Web)return;
 UWorld* World=M->Web->GetWorld();
 if(!World)return;
 // This hook is invoked only after a real scene capture. Controls work after
 // the encounter ends, independently of new-incident photographic claims.
 if(Shot.Pose.IsSet()&&M->Night&&M->Night->Album&&FMath::IsFinite(Shot.Clock))for(const auto& C:Claims)
 {
  if(C.ControlPlannedAt<0||!C.ControlPhotoId.IsEmpty()||Shot.Id==C.ControlOriginalId||Shot.Clock<=C.ControlPlannedAt||Event==TEXT("dusk_orb"))continue;
  const auto* Original=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& S){return S.Id==C.ControlOriginalId;});
  if(Original&&Original->Pose.IsSet()&&Original->Pose->Matches(Shot.Pose.GetValue()))Shot.Targets.Add({TEXT("freeform-control:")+C.Id,FVector2D(.5,.5)});
 }
 const FString RoadIncident=M->HighwayUfo?M->HighwayUfo->PhotoIncidentId():FString();
 const bool RoadPhoto=!RoadIncident.IsEmpty();
 // D48-20261110: without an incident of the Director's own in this scene the frame is still looked at for the strange things
 // that are out (below), not dropped.
 const bool bOwn=RoadPhoto||!(Event.IsEmpty()||IncidentId.IsEmpty()||!SameScene());
 auto* Camera=M->FieldCamera.Get();
 TOptional<FVector> GradeAt,CurAt,BestAt; // PHOTO-GRADE-20261124: where the graded subject is (three-space), for its distance
 auto Qualify=[&](const FVector& At,double Height,const UPrimitiveComponent* Target,double Minimum=.025)->double
 {
  const auto P=Camera->Project(At),Top=Camera->Project(At+FVector(0,Height*.5,0)),Bottom=Camera->Project(At-FVector(0,Height*.5,0));
  if(!P.bFront||!Top.bFront||!Bottom.bFront||P.U<.06||P.U>.94||Top.V<.04||Bottom.V>.96)return 0;
  const double Size=FMath::Abs(Bottom.V-Top.V);if(Size<Minimum)return 0;
  FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformPhotoSight),true);if(M->Player)Params.AddIgnoredActor(M->Player);
  const bool Blocked=RoadPhoto?!M->HighwayUfo->PhotoLineClear(Camera->PhotoLoc,S47Three::ToUE(At),Target):M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Camera->PhotoLoc,S47Three::ToUE(At),ECC_Visibility,Params);
  if(Blocked&&Hit.Component.Get()!=Target)return 0;
  if(Target&&Size>=TaggedQuality)
  {
   FBox2D Bounds(ForceInit);const FBox Box=Target->Bounds.GetBox();bool Front=true;
   for(int32 I=0;I<8;++I)
   {
    const FVector Corner((I&1)?Box.Max.X:Box.Min.X,(I&2)?Box.Max.Y:Box.Min.Y,(I&4)?Box.Max.Z:Box.Min.Z);
    const auto Q=Camera->Project(S47Three::ToThree(Corner));Front&=Q.bFront;Bounds+=FVector2D(Q.U,Q.V);
   }
   TaggedRegion=Front?Bounds:FBox2D(ForceInit);GradeAt=At;
  }
  return FMath::Clamp(Size,0.,1.);
 };
 if(!bOwn){}
 else if(!RoadPhoto&&(Event==TEXT("observer")||Event==TEXT("service_presence")||Event==TEXT("feeder_presence")||Event==TEXT("array_presence")))
 {
  if(M->Night&&M->Night->Glimpses)for(const auto& I:M->Night->Glimpses->Individuals())if(I.bRendered&&M->Night->Glimpses->ControlledPhotoBody(I.Id))
   TaggedQuality=FMath::Max(TaggedQuality,Qualify(I.Eye-FVector(0,.5,0),1.2,M->Night->Glimpses->ControlledPhotoBody(I.Id)));
 }
 else if(!RoadPhoto&&Event==TEXT("dusk_orb")&&!DuskOrb.WasPhotographed()&&PhysicalObjectPresented())
 {
  if(const auto* C=Effects->Orb.Get())TaggedQuality=Qualify(S47Three::ToThree(C->Bounds.Origin),double(C->Bounds.BoxExtent.Z)*.02,C);
 }
 else if(!RoadPhoto&&Event==TEXT("landing_trace"))
 {
  if(const auto* C=Effects->PresentedComponent(Effects->SampleFor(Scene)))TaggedQuality=Qualify(Anchor,.35,C);
 }
 else if(!RoadPhoto&&Event==TEXT("empty_car")&&bCarLight&&CarStage>=1)
 {
  // From a distance, with the light on it: on any other night the car alone is no incident to register.
  if(const auto* C=Effects->PresentedComponent(Effects->Car))TaggedQuality=Qualify(Anchor,1.4,C);
 }
 else if(RoadPhoto||Event==TEXT("flyover")||Event==TEXT("close_pass")||Event==TEXT("response_lights")||Event==TEXT("farm_lights")||Event==TEXT("town_lights"))
 {
  if(RoadPhoto||PhysicalObjectPresented())
  {
   double Left=1,Right=0,Top=1,Bottom=0;int32 VisibleLights=0;
   TArray<UStaticMeshComponent*> PhotoParts;
   if(RoadPhoto)PhotoParts=M->HighwayUfo->PhotoParts();
   else if(Event==TEXT("close_pass")&&Effects->Ufo)PhotoParts=Effects->Ufo->PhotoParts();
   else for(int32 I=0;I<4&&I<Effects->Parts.Num();++I)PhotoParts.Add(Effects->Parts[I].Get());
   for(int32 Index=0;Index<PhotoParts.Num();++Index)if(const auto* C=PhotoParts[Index])if(C->IsVisible())
   {
    const FVector At=S47Three::ToThree(C->Bounds.Origin);const double Q=Qualify(At,FMath::Max(.1,double(C->Bounds.BoxExtent.Z)*.02),C,Index==0?.025:.001);
    if(Q<=0)continue;if(Index==0){TaggedQuality=FMath::Max(TaggedQuality,Q);continue;}
    const auto P=Camera->Project(At);Left=FMath::Min(Left,P.U);Right=FMath::Max(Right,P.U);Top=FMath::Min(Top,P.V);Bottom=FMath::Max(Bottom,P.V);++VisibleLights;
   }
   // Three actual lamps must be in the captured frame and individually unobstructed.
   if(VisibleLights==3)TaggedQuality=FMath::Max(TaggedQuality,FMath::Clamp(FVector2D(Right-Left,Bottom-Top).Size(),0.,1.));
  }
 }

 // A drawn box (UE centimetres) in the frame and in the clear, any of its parts standing in the line: how large it is in the frame (its
 // taller side, a ground mark counted by its width), 0 out of the frame, behind something or under SmallSubject; where its middle is.
 auto BoxSight=[&](const FBox& Box,const TArray<const UPrimitiveComponent*>& Parts,FVector2D& OutCentre,FBox2D& OutBounds)->double
 {
  if(!Box.IsValid)return 0;
  const double Height=FMath::Max(.1,Box.GetSize().Z*.01);
  // Flat things on the ground are looked at from just above it, or the ground itself would be in the way.
  const FVector At=S47Three::ToThree(Box.GetCenter())+FVector(0,FMath::Max(0.,.35-Height*.5),0);
  const auto P=Camera->Project(At),Top=Camera->Project(At+FVector(0,Height*.5,0)),Bottom=Camera->Project(At-FVector(0,Height*.5,0));
  if(!P.bFront||!Top.bFront||!Bottom.bFront||P.U<.06||P.U>.94||Top.V<.04||Bottom.V>.96)return 0;
  FBox2D Bounds(ForceInit);bool Front=true;
  for(int32 I=0;I<8;++I)
  {
   const FVector Corner((I&1)?Box.Max.X:Box.Min.X,(I&2)?Box.Max.Y:Box.Min.Y,(I&4)?Box.Max.Z:Box.Min.Z);
   const auto Q=Camera->Project(S47Three::ToThree(Corner));Front&=Q.bFront;Bounds+=FVector2D(Q.U,Q.V);
  }
  if(!Front||!Bounds.bIsValid)return 0;
  const double Size=FMath::Clamp(FMath::Max(Bounds.Max.X-Bounds.Min.X,Bounds.Max.Y-Bounds.Min.Y),0.,1.);
  if(Size<SmallSubject)return 0;
  FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformPhotoSight),true);if(M->Player)Params.AddIgnoredActor(M->Player);
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Camera->PhotoLoc,S47Three::ToUE(At),ECC_Visibility,Params)&&!Parts.Contains(Hit.Component.Get()))return 0;
  OutCentre=FVector2D(P.U,P.V);OutBounds=Bounds;
  return Size;
 };
 // TOM-PHOTOCLAIM-20261117: this frame was read by the rule below (an older save's frames have no mark: the clock still rules them).
 if(!Shot.Targets.ContainsByPredicate([](const TPair<FString,FVector2D>& T){return T.Key==FS47FreeformSession::NightReadTarget;}))Shot.Targets.Add({FS47FreeformSession::NightReadTarget,FVector2D(.5,.5)});
 // TOM-PHOTOCLAIM-20261117 (Tom: OPS paid "From the night's record: animals flee" on a frame of Saucer Rock): the drawn things of the
 // night's happenings legible in the frame are kept on it (FS47FreeformSession::NightTarget + kind), whatever else it claims. A night's
 // record is registered by a frame only with its own subject among them (NightPhotoShows); the clock alone is no longer enough.
 if(M->Freeform&&M->Freeform->Happenings)
 {
  TArray<FS47Happenings::FPhotoSubject> Drawn;M->Freeform->Happenings->PhotoSubjects(Drawn);
  for(const auto& D:Drawn)
  {
   FVector2D Centre(.5,.5);FBox2D Bounds(ForceInit);
   const FString Key=FString(FS47FreeformSession::NightTarget)+D.Kind;
   if(Shot.Targets.ContainsByPredicate([&Key](const TPair<FString,FVector2D>& T){return T.Key==Key;}))continue;
   if(D.Box.IsValid&&S47Cryptid::PhotoHides(*Camera,M->Web->GetWorld(),S47Three::ToThree(D.Box.GetCenter())))continue; // HIVE-NEXT-20261203: under the black patch, not on the frame
   bool bIn=BoxSight(D.Box,D.Parts,Centre,Bounds)>=.025;
   // A light reads by its glow, not its fitting: a lamp lit, in the frame, in the clear and no farther than LightSeenM (a lantern
   // or a flare is far under the size floor from any sensible distance; the TV's and the cinema's light have no body at all).
   for(int32 I=0;!bIn&&I<D.Lights.Num();++I)
   {
    const FVector Lamp=D.Lights[I];const auto P=Camera->Project(S47Three::ToThree(Lamp));
    if(!P.bFront||P.U<.04||P.U>.96||P.V<.04||P.V>.96||FVector::Dist(Camera->PhotoLoc,Lamp)>FS47FreeformSession::LightSeenM*100.)continue;
    FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformPhotoSight),true);if(M->Player)Params.AddIgnoredActor(M->Player);
    if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Camera->PhotoLoc,Lamp,ECC_Visibility,Params)&&!D.Parts.Contains(Hit.Component.Get())&&FVector::Dist(Hit.ImpactPoint,Lamp)>40.)continue;
    bIn=true;Centre=FVector2D(P.U,P.V);
   }
   if(bIn)Shot.Targets.Add({Key,Centre});
  }
 }
 // PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.Coherence): a known landmark legible in the frame by the same test (BoxSight), kept on it
 // as S47PhotoLoop::LandmarkTarget + id at its place: the windmill on the Baca lease (below, with the places) and the trailer park's water
 // tower; the array and the diner's sign are the album's own subjects (S47AlbumSubjects).
 const bool bMarks=S47PhotoLoop::Coherence();
 auto Landmark=[&Shot](const TCHAR* Mark,const FVector2D& At){const FString Key=S47PhotoLoop::LandmarkKey(Mark);if(!Shot.Targets.ContainsByPredicate([&Key](const TPair<FString,FVector2D>& T){return T.Key==Key;}))Shot.Targets.Add({Key,At});};
 if(bMarks&&M->Freeform&&M->Freeform->TownSites)
 {
  FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;FVector2D Centre(.5,.5);FBox2D Bounds(ForceInit);
  if(M->Freeform->TownSites->TowerPhotoBody(Box,Parts)&&BoxSight(Box,Parts,Centre,Bounds)>=.025)Landmark(TEXT("tower"),Centre);
 }
 // FELT-0212: an ordinary prop in frame (radiosonde/flare/trailer) resolves its source only once Photo checks exposure (PendingOrds)
 if(M->Freeform)
 {
  TArray<S47Ordinary::FPhotoSubject> Ords;S47Ordinary::PhotoSubjects(M,Ords);
  for(const auto& Ord:Ords)
  {
   if(Ord.bLike||Ord.SourceId.IsEmpty())continue;
   if(Ord.Box.IsValid&&S47Cryptid::PhotoHides(*Camera,World,S47Three::ToThree(Ord.Box.GetCenter())))continue;
   FVector2D OrdCentre(.5,.5);FBox2D OrdBounds(ForceInit);
   bool bOrdIn=Ord.Box.IsValid&&BoxSight(Ord.Box,Ord.Parts,OrdCentre,OrdBounds)>=.025;
   bool bOrdInLit=false;
   for(int32 OrdI=0;!bOrdIn&&OrdI<Ord.Lights.Num();++OrdI)
   {
    const FVector OrdLamp=Ord.Lights[OrdI];const auto OrdP=Camera->Project(S47Three::ToThree(OrdLamp));
    if(!OrdP.bFront||OrdP.U<.04||OrdP.U>.96||OrdP.V<.04||OrdP.V>.96||FVector::Dist(Camera->PhotoLoc,OrdLamp)>FS47FreeformSession::LightSeenM*100.)continue;
    FHitResult OrdHit;FCollisionQueryParams OrdParams(SCENE_QUERY_STAT(FreeformPhotoSight),true);if(M->Player)OrdParams.AddIgnoredActor(M->Player);
    if(World->LineTraceSingleByChannel(OrdHit,Camera->PhotoLoc,OrdLamp,ECC_Visibility,OrdParams)&&!Ord.Parts.Contains(OrdHit.Component.Get())&&FVector::Dist(OrdHit.ImpactPoint,OrdLamp)>40.)continue;
    bOrdIn=true;bOrdInLit=true;OrdCentre=FVector2D(OrdP.U,OrdP.V);
   }
   if(bOrdIn)
   {
    bOrdInLit|=!Ord.Lights.IsEmpty();
    PendingOrdShot=Shot.Id;
    PendingOrds.Add({Ord.SourceId,OrdBounds,bOrdInLit});
    const FString OrdKey=FString(TEXT("ordinary:"))+Ord.SourceId;
    if(!Shot.Targets.ContainsByPredicate([&OrdKey](const TPair<FString,FVector2D>& T){return T.Key==OrdKey;}))Shot.Targets.Add({OrdKey,OrdCentre});
   }
  }
 }
 // TOM-PHOTOCLAIM-20261117: the place of the land largest and legible in the frame, for PLACE on the photo desk (FS47Places::FramePlace).
 if(M->Freeform&&M->Freeform->Places)
 {
  FString Biggest;double Most=0;FVector2D BiggestAt(.5,.5);
  for(const FS47Places::FDef& Def:FS47Places::Defs())
  {
   const FString Id(Def.Id);if(FS47Places::AtSaro(Id))continue;
   FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;FVector2D Centre(.5,.5);FBox2D Bounds(ForceInit);
   if(!M->Freeform->Places->PhotoBody(Id,Box,Parts))continue;
   const double Size=BoxSight(Box,Parts,Centre,Bounds);
   if(Size>=.025&&Size>Most){Most=Size;Biggest=Id;BiggestAt=Centre;}
   if(bMarks&&Size>=.025&&Id==TEXT("windmill"))Landmark(TEXT("windmill"),Centre); // PHOTO-LOOP-20261122
  }
  if(!Biggest.IsEmpty())Shot.Targets.Add({FString(FS47Places::FramePlaceTarget)+Biggest,BiggestAt});
 }
 // MISSION-ALDERETE-20261115: the barn's light in the frame while a planned scene shows it, the barn's frame round it (S47MissionAlderete).
 FString MissionKey,MissionTitle;
 if(Missions&&TaggedQuality<.025){double Q=0;if(Missions->TagPhoto(Shot,MissionKey,MissionTitle,Q)&&Q>=.025){TaggedQuality=Q;TaggedRegion=FBox2D(ForceInit);GradeAt.Reset();}else MissionKey.Empty();}
 // FIRSTHOUR-20261122: the small figure in the hay door, whatever else the frame claims: too small for the print from the fence (about
 // .017 of the frame), kept on the frame for the enlarger alone (strange.visor.n1.barn; the developing passes it by, FS47Enlarger::Developed)
 const bool bFhFigure=FS47Happenings::FirstHourOn()&&M->Freeform&&M->Freeform->Happenings&&M->Freeform->Happenings->FirstHourFigureShown()&&!S47DreadHaunt::FigureShown(); // (DREAD-SETS-20261202: not the haunt's, which borrows the body)
 if(bFhFigure)
 {
  FBox FigBox(ForceInit);TArray<const UPrimitiveComponent*> FigParts;FVector2D FigAt(.5,.5);FBox2D FigBounds(ForceInit);
  const double FigSize=M->Freeform->Happenings->FirstHourFigureSubject(FigBox,FigParts)?BoxSight(FigBox,FigParts,FigAt,FigBounds):0.;
  const FString FigKey=FString::Printf(TEXT("strange.visor.n%d%s"),FS47FreeformSession::NightOf(M->Freeform->Clock()),FS47Happenings::FirstHourBarnTail);
  const auto* FigHad=Claims.FindByPredicate([&FigKey](const FPhotoClaim& C){return C.Id==FigKey;});
  if(FigSize>=SmallSubject&&FigSize<.025&&!(FigHad&&FigHad->bPaid))Shot.Targets.Add({FString::Printf(TEXT("%s%d:%s"),SmallPrefix,FMath::RoundToInt32(FigSize*10000),*FigKey),FigAt});
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: first hour: the hay door's figure on frame %s, size %.3f%s"),*Shot.Id,FigSize,FigSize>=SmallSubject&&FigSize<.025?TEXT(", kept for the enlarger"):TEXT(""));
 }
 // D48-20261110 (Tom: every photo of aliens, events and strange things pays, if it is good enough). When no incident of the
 // Director's own is in the frame, the strange things out there are: each by the same rules (in the frame, large enough, in the
 // clear, lit enough to read in Photo), one claim a group a night, the best-paying one in the frame.
 FString StrangeKey,StrangeTitle;bool bStrangeLamps=false;
 // ENLARGE-20261108: the largest strange thing in the clear that is too small to make out, for the darkroom's enlarger.
 FString SmallKey;double SmallSize=0;FVector2D SmallAt(.5,.5);
 if(TaggedQuality<.025&&M->Freeform)
 {
  const int32 NightNo=FS47FreeformSession::NightOf(M->Freeform->Clock());
  double BestQ=0;int32 BestPay=0;FBox2D BestRegion(ForceInit);
  auto Small=[&](const FString& Group,double Size,const FVector2D& At)
  {
   if(Size<SmallSubject||Size>=.025||Size<=SmallSize)return;
   const FString Key=FString::Printf(TEXT("strange.%s.n%d"),*Group,NightNo);
   const auto* Have=Claims.FindByPredicate([&](const FPhotoClaim& C){return C.Id==Key;});
   if(PhotoReward(Key,.025)<=0||(Have&&Have->bPaid))return;
   SmallKey=Key;SmallSize=Size;SmallAt=At;
  };
  auto Offer=[&](const FString& Group,const FString& Title,bool bLamps,double Q,const FBox2D& Region,const FString& Extra=FString())
  {
   const TOptional<FVector> OfferAt=CurAt;CurAt.Reset(); // PHOTO-GRADE-20261124: where this offer's subject is (set by Body and Boxed)
   if(Q<.025)return;
   const FString Key=FString::Printf(TEXT("strange.%s.n%d%s"),*Group,NightNo,*Extra);
   const int32 Pay=PhotoReward(Key,Q);
   // A group already registered this night does not offer again; one still waiting offers its better frame.
   const auto* Have=Claims.FindByPredicate([&](const FPhotoClaim& C){return C.Id==Key;});
   if(Pay<=0||(Have&&Have->bPaid))return;
   if(Pay>BestPay||(Pay==BestPay&&Q>BestQ)){BestPay=Pay;BestQ=Q;BestRegion=Region;StrangeKey=Key;StrangeTitle=Title;bStrangeLamps=bLamps;BestAt=OfferAt;}
  };
  // A single native body: Qualify sets the region of its bounds in TaggedRegion, read and cleared here for each.
  auto Body=[&](const FString& Group,const FString& Title,const FVector& At,double Height,const UPrimitiveComponent* C)
  {
   if(S47Cryptid::PhotoHides(*Camera,M->Web->GetWorld(),At))return; // HIVE-NEXT-20261203: the film took nothing there
   TaggedQuality=0;TaggedRegion=FBox2D(ForceInit);
   const double Q=C?Qualify(At,Height,C,SmallSubject):0.;
   CurAt=At;
   if(Q>=.025)Offer(Group,Title,false,Q,TaggedRegion);
   else if(Q>0){const auto P=Camera->Project(At);Small(Group,Q,FVector2D(P.U,P.V));}
   TaggedQuality=0;TaggedRegion=FBox2D(ForceInit);CurAt.Reset();
  };
  // Boxes of drawn props (UE centimetres), any of whose parts may stand in the line (BoxSight).
  auto Boxed=[&](const FString& Group,const FString& Title,const FBox& Box,const TArray<const UPrimitiveComponent*>& Parts,bool bLamps,const FString& Extra=FString())
  {
   if(Box.IsValid&&S47Cryptid::PhotoHides(*Camera,M->Web->GetWorld(),S47Three::ToThree(Box.GetCenter())))return; // HIVE-NEXT-20261203
   FVector2D Centre(.5,.5);FBox2D Bounds(ForceInit);
   const double Size=BoxSight(Box,Parts,Centre,Bounds);
   if(Size<SmallSubject)return;
   if(Size<.025){if(Extra.IsEmpty())Small(Group,Size,Centre);return;}
   CurAt=S47Three::ToThree(Box.GetCenter());
   Offer(Group,Title,bLamps,Size,Bounds,Extra);
  };
  // The small ones: the glimpses' bodies, wherever they came from (the base, the cabinets, a site's cover, a window).
  if(M->Night&&M->Night->Glimpses)for(const auto& I:M->Night->Glimpses->Individuals())if(I.bRendered)
   Body(TEXT("roswell"),StrangeTitleOf(TEXT("roswell")),I.Eye-FVector(0,.5,0),1.2,M->Night->Glimpses->ControlledPhotoBody(I.Id));
  // GREY-ERRAND-20261114: the small grey ones on their own round of SARO (S47GreyErrand), the same subject.
  {TArray<TPair<FVector,UPrimitiveComponent*>> Greys;S47GreyErrand::PhotoBodies(M,Greys);for(const auto& G:Greys)Body(TEXT("roswell"),StrangeTitleOf(TEXT("roswell")),G.Key-FVector(0,.5,0),1.2,G.Value);}
  // ALIEN-INPLAY-20261120: the figures' brain out in a normal night (S47AlienInPlay), each by its own kind's group.
  {TArray<S47AlienInPlay::FPhotoBody> Watchers;S47AlienInPlay::PhotoBodies(M,Watchers);for(const auto& Wb:Watchers)Body(Wb.Group,StrangeTitleOf(Wb.Group),Wb.At,Wb.Height,Wb.Comp);}
  // The crab and the tall one in the open: their own skinned bodies (S47FarmSite).
  if(M->Freeform->FarmSite)if(const auto Eye=M->Freeform->FarmSite->VisitBodyEye())if(const UPrimitiveComponent* Mesh=M->Freeform->FarmSite->VisitPhotoBody())
  {
   const bool bCrab=M->Freeform->FarmSite->VisitKind()==1;
   Body(bCrab?TEXT("pale"):TEXT("tall"),StrangeTitleOf(bCrab?TEXT("pale"):TEXT("tall")),*Eye-FVector(0,bCrab?.35:.95,0),bCrab?.55:1.9,Mesh);
  }
  // SCEN-FEEDSTORE-20261121: the Pale One upright in the feed store (S47MissionFeed), drawn: its own body, the pale group's claim.
  if(Missions)if(const FS47MissionFeed* Feed=Missions->Feed()){FVector FeedEye;const UPrimitiveComponent* FeedMesh=nullptr;if(Feed->PhotoBody(FeedEye,FeedMesh))Body(TEXT("pale"),StrangeTitleOf(TEXT("pale")),FeedEye-FVector(0,.95,0),1.9,FeedMesh);}
  // PHOTO-02 (N1110): a cow lifted into the air. It pays only with the lift really up there to be seen: the craft and the beam drawn, the
  // cow clear of the grass, and the cow herself inside the frame. The craft is the body that must stand in the clear (Qualify).
  if(M->Freeform->Aftermath&&M->Freeform->Aftermath->CowLifting().Visible())
  {
   const FS47CowLift& Raised=M->Freeform->Aftermath->CowLifting();
   const auto RaisedAt=Camera->Project(Raised.CowNow());
   if(RaisedAt.bFront&&RaisedAt.U>.06&&RaisedAt.U<.94&&RaisedAt.V>.04&&RaisedAt.V<.96)Body(TEXT("cowlift"),TEXT("cow in the light"),Raised.CraftAt(),3.,Raised.Hull());
  }
  // Drawn props of the happenings: the figures on the road and the height, the dead cow, a landing's ring, prints, the big night.
  if(M->Freeform->Happenings)
  {
   TArray<FS47Happenings::FPhotoSubject> Props;M->Freeform->Happenings->PhotoSubjects(Props);
   for(const auto& P:Props)
   {
    if(bFhFigure&&P.Kind==TEXT("glimpse_quarouble"))continue; // FIRSTHOUR-20261122: the hay door's figure is the enlarger's own (above)
    const FString Group=StrangeGroupOf(P.Kind);if(Group.IsEmpty())continue;
    const bool bLamps=Group==TEXT("bigglow");
    Boxed(Group,StrangeTitleOf(Group),P.Box,P.Parts,bLamps);
   }
  }
  // LOOP-WEEK1-20261120 (s47.loop.Week1): the big night's shape while it stands is drawn soft light, not a prop: its planes are the body
  // (FS47Happenings::BigPhotoSubject), the same claim and pay as the old prop's ("bigglow": strange.bigglow.n<night>)
  if(M->Freeform->Happenings)
  {
   FBox BigBox(ForceInit);TArray<const UPrimitiveComponent*> BigParts;
   if(M->Freeform->Happenings->BigPhotoSubject(BigBox,BigParts))Boxed(TEXT("bigglow"),StrangeTitleOf(TEXT("bigglow")),BigBox,BigParts,true);
  }
  // STRIKE-FIELD-20261116: a strike on Tafoya Flat while it is lit (the whole bolt from far off, its foot from near), a fulgurite near.
  if(M->Freeform->StrikeField)
  {
   TArray<FS47StrikeField::FPhotoSubject> Bolts;M->Freeform->StrikeField->PhotoSubjects(Bolts);
   for(const auto& P:Bolts)Boxed(P.Group,StrangeTitleOf(P.Group),P.Box,P.Parts,P.bLamps);
  }
  // TOM-SLIPFINDS-20261117 (Tom: «at du kan fotografere stedet også, ikke mye belønning, kanskje 1 dollar»): a place of the land a slip
  // has pointed at, itself in the frame: PlacePhotoPay once a place (its Ref, PlacePhotoRef), one claim a place whatever the night. It
  // is the lowest offer, so anything stranger in the same frame is the claim.
  if(M->Freeform->Places)for(const FString& Id:M->Freeform->Places->SlipPlaces(M->Freeform->Clock()))
  {
   if(M->Freeform->FieldPaidFor(FS47Places::PlacePhotoRef(Id),TEXT("photo"))||Claims.ContainsByPredicate([&Id,NightNo](const FPhotoClaim& C){return C.Id!=FS47Places::PlaceClaimKey(NightNo,Id)&&FS47Places::PlaceOfClaim(C.Id)==Id;}))continue;
   FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;const FS47Places::FDef* D=FS47Places::Def(Id);
   if(D&&M->Freeform->Places->PhotoBody(Id,Box,Parts))Boxed(TEXT("place"),D->Title,Box,Parts,false,TEXT(".")+Id);
  }
  // ARRAY-WORK-20261120: a sabotaged dish's trace at its cabinet (the forced hatch, a cut cable, prints at its foot): one claim a dish a night
  if(M->Freeform->Field)
  {
   FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;FString Dish;
   if(M->Freeform->Field->SabotagePhotoBody(Box,Parts,Dish))Boxed(TEXT("sabotage"),FString::Printf(TEXT("forced service cabinet at %s"),*Dish),Box,Parts,false,TEXT(".")+Dish.Replace(TEXT("-"),TEXT("")));
  }
  // The marks a landing left at a place (the pressed ground, the scorch): one group a night and place.
  if(M->Freeform->FarmSite)
  {
   const TArray<UPrimitiveComponent*> Marks=M->Freeform->FarmSite->PhotoMarks();
   FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;
   for(const UPrimitiveComponent* C:Marks){Box+=C->Bounds.GetBox();Parts.Add(C);}
   // PHOTO-DECAL-MARKS-20261204 (s47.hive.PhotoDecalMarks): the Hive's four drawn as decals (their walls hidden) count too, each on its
   // own (BoxSight's one sight line goes to a box's middle: a union with the ring's marks could put it between them); the claim is made
   // once, on whichever reads largest, the ring's marks together or one decal mark. 0: none of them (the ring's marks as before).
   TArray<FBox> DecalBoxes;TArray<const UPrimitiveComponent*> DecalParts;M->Freeform->FarmSite->PhotoDecalMarks(DecalBoxes,DecalParts);
   FBox BestBox=Box;TArray<const UPrimitiveComponent*> BestParts=Parts;
   if(DecalBoxes.Num())
   {
    FVector2D SightC;FBox2D SightB(ForceInit);
    double Best=Parts.Num()?BoxSight(Box,Parts,SightC,SightB):0.;
    for(int32 Di=0;Di<DecalBoxes.Num()&&Di<DecalParts.Num();++Di)
    {
     const TArray<const UPrimitiveComponent*> One={DecalParts[Di]};
     const double Sz=BoxSight(DecalBoxes[Di],One,SightC,SightB);
     if(Sz>Best){Best=Sz;BestBox=DecalBoxes[Di];BestParts=One;}
    }
   }
   if(BestParts.Num())Boxed(TEXT("marks"),TEXT("marks in the ground"),BestBox,BestParts,false);
  }
  // The lights in the high sky (a formation, the lone track): the points drawn, each in the clear of roofs and mesas; three in the
  // frame make a formation, fewer a track.
  // ORB-PHOTO-20261125 (S47OrbPhoto, s47.orb.PhotoClaim): a low light out over the land (the eyes away) on screen, within its reach and
  // in the clear is its own subject, "light over the land": one claim a sighting, its distance the quality and the grade's nearness, where
  // it stands the centring, its coming (S47PhotoLoop::GradeNow). Its point is then not counted again among the high sky's below.
  TOptional<FVector> OrbAt;
  if(M->SkyVisitors&&S47OrbPhoto::On())
  {
   FVector At;bool bComing=false;double Start=0;
   if(M->SkyVisitors->AwayPhoto(At,bComing,Start))
   {
    const FVector Eye=S47Three::ToThree(Camera->PhotoLoc);const auto P=Camera->Project(At);const double Dist=FVector::Dist(Eye,At);
    if(S47OrbPhoto::InFrame(P.bFront,P.U,P.V,Dist,M->SkyVisitors->ClearLine(Eye,At),true))
    {
     OrbAt=At; // REVIEW3-20261125: only a light claimed here is left out of the high sky below (out of frame or too far it still counts there)
     CurAt=At;
     Offer(S47OrbPhoto::Group(),StrangeTitleOf(S47OrbPhoto::Group()),true,S47OrbPhoto::Quality(Dist),FBox2D(FVector2D(P.U-.01,P.V-.01),FVector2D(P.U+.01,P.V+.01)),S47OrbPhoto::ClaimTail(Start));
     UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: orb photo: the light over the land on frame %s at %.0f m, centre %.2f %.2f, coming %d"),*Shot.Id,Dist,P.U,P.V,bComing?1:0);
    }
   }
  }
  if(M->SkyVisitors)
  {
   const FVector Eye=S47Three::ToThree(Camera->PhotoLoc);int32 Seen=0;double L=1,R=0,T=1,B=0;
   for(const FVector& At:M->SkyVisitors->ShownPoints())
   {
    if(OrbAt&&FVector::Dist(At,*OrbAt)<1.)continue; // ORB-PHOTO-20261125: the light over the land is its own subject
    const auto P=Camera->Project(At);
    if(!P.bFront||P.U<.06||P.U>.94||P.V<.04||P.V>.96||!M->SkyVisitors->ClearLine(Eye,At))continue;
    ++Seen;L=FMath::Min(L,P.U);R=FMath::Max(R,P.U);T=FMath::Min(T,P.V);B=FMath::Max(B,P.V);
   }
   if(Seen>0)Offer(TEXT("sky"),Seen>=3?TEXT("lights in formation"):TEXT("light in the sky"),true,Seen>=3?FMath::Clamp(FVector2D(R-L,B-T).Size(),.05,1.):.03,FBox2D(ForceInit));
  }
  // What the album itself named in the frame as not to be there (its own size and distance rules): the one in the SARO jacket,
  // the ring of frost. The whole middle of the frame must be readable.
  if(Shot.bOdd&&(Shot.Text.Contains(TEXT("SARO jacket"))||Shot.Text.Contains(TEXT("ring of flattened grass"))))
   Offer(TEXT("aftermath"),TEXT("what was left out there"),false,.08,FBox2D(FVector2D(.2,.2),FVector2D(.8,.8)));
  TaggedQuality=BestQ;TaggedRegion=BestRegion;GradeAt=BestAt;
 }
 // A field sighting can stand on its own, without creating a second paid incident.
 // Judge its own retained pixels before Seen can stamp it, even if another subject also qualifies.
 bool bDarkBesideField=false;
 bool bFieldOrb=false;
 if(!bQuietPhoto&&ShutterShot==Shot.Id&&Shot.Pose.IsSet()&&!Shot.Url.IsEmpty()&&Shot.Text!=FS47Album::FACE_LINE&&S47PhotoGaze::On()&&S47PhotoLoop::Grade())
 if(const auto* Body=FS47HiveFieldManifest::PhotoBody(M,bFieldOrb))
 {
  const FString Source=FS47HiveFieldManifest::ActiveSourceId();
  const FVector CentreUE=bFieldOrb?Body->GetComponentLocation():Body->Bounds.Origin;
  const FVector At=S47Three::ToThree(CentreUE);
  if(S47PhotoGaze::InSight(M->Web.Get(),*Camera,Source)&&!S47Cryptid::PhotoHides(*Camera,World,At))
  {
   FVector2D Centre(.5,.5);FBox2D Bounds(ForceInit);double Size=0;
   if(bFieldOrb)
   {
    const auto P=Camera->Project(At);const double Dist=FVector::Dist(Camera->PhotoLoc,CentreUE)*.01;
    FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformPhotoSight),true);if(M->Player)Params.AddIgnoredActor(M->Player);
    const bool Clear=!World->LineTraceSingleByChannel(Hit,Camera->PhotoLoc,CentreUE,ECC_Visibility,Params)||Hit.Component.Get()==Body;
    if(S47OrbPhoto::InFrame(P.bFront,P.U,P.V,Dist,Clear,true))
    {
     Centre=FVector2D(P.U,P.V);Bounds=FBox2D(Centre-FVector2D(.01,.01),Centre+FVector2D(.01,.01));
     Size=S47OrbPhoto::Quality(Dist);
    }
   }
   else Size=BoxSight(Body->Bounds.GetBox(),TArray<const UPrimitiveComponent*>{Body},Centre,Bounds);
   FBox2D Meter=Bounds;
   if(!bFieldOrb&&Size>=.025)
   {
    const auto* Hull=Cast<UStaticMeshComponent>(Body);
    if(Hull&&Hull->GetStaticMesh()&&Hull->GetStaticMesh()->GetPathName()==FEffects::SaucerPath
       &&Hull->GetComponentScale().Equals(FVector::OneVector)&&Hull->GetUpVector().Equals(FVector::UpVector))
    {
     const FBox Lower=LowerHull(Hull->GetStaticMesh()->GetBoundingBox(),Hull->GetComponentLocation(),Camera->PhotoLoc.Z);
     if(Lower.IsValid)
     {
      // Require both sight lines. No fallback to a brighter region on a miss.
      FVector2D HullCentre;Meter=FBox2D(ForceInit);
      if(BoxSight(Lower,{Body},HullCentre,Meter)<.025)Size=0.;
     }
    }
   }
   bDarkBesideField=ReadFieldPrint(Shot,Source,Centre,Size,Meter,TaggedRegion,
    S47CameraKit::DarkThreshold(M->Freeform->HasKit(TEXT("film")),Camera->bLastFlash),ShutterKind,
    [&](){return S47PhotoLoop::GradeNow(M,Shot,Size,Bounds,TOptional<FVector>(At));},bFieldOrb);
  }
 }
 if(TaggedQuality<.025)
 {
  // Nothing to make out on the print; what is too small for it is kept with the frame (ENLARGE-20261108, EnlargedSubject).
  if(!SmallKey.IsEmpty())Shot.Targets.Add({FString::Printf(TEXT("%s%d:%s"),SmallPrefix,FMath::RoundToInt32(SmallSize*10000),*SmallKey),SmallAt});
  if(ShutterShot==Shot.Id&&ShutterKind==uint8(S47PhotoLoop::EShot::Unknown)&&PendingOrds.IsEmpty())ShutterKind=uint8(SmallKey.IsEmpty()?S47PhotoLoop::EShot::Empty:S47PhotoLoop::EShot::Speck); // FELT-0212
  return;
 }
 TaggedShot=Shot.Id;TaggedIncident=!MissionKey.IsEmpty()?MissionKey:!StrangeKey.IsEmpty()?StrangeKey:RoadPhoto?RoadIncident:IncidentId;
 TaggedTitle=!MissionKey.IsEmpty()?MissionTitle:!StrangeKey.IsEmpty()?StrangeTitle:RoadPhoto?FString(TEXT("highway light")):Event.Replace(TEXT("_"),TEXT(" "));
 bTaggedLamps=!MissionKey.IsEmpty()||bStrangeLamps||(StrangeKey.IsEmpty()&&(RoadPhoto||Event==TEXT("flyover")||Event==TEXT("close_pass")||Event==TEXT("response_lights")||Event==TEXT("farm_lights")||Event==TEXT("town_lights")));
 Shot.Targets.Add({TEXT("freeform:")+TaggedIncident,FVector2D(.5,.5)});
 // PHOTO-GRADE-20261124 (S47PhotoLoop.h, s47.photo.Grade): graded at the shutter, said only on the developed print; never a trail camera's
 if(!bQuietPhoto)GradeClaim(Shot,bDarkBesideField,bTaggedLamps,[&](){return S47PhotoLoop::GradeNow(M,Shot,TaggedQuality,TaggedRegion,GradeAt);});
}
void FS47FreeformDirector::Photo(const FS47AlbumShot& Shot)
{
 // A body in the frame, however the picture comes out: the stores' offer of better film waits on this and nothing else.
 if(!bQuietPhoto&&M&&M->Freeform&&M->Freeform->FarmSite&&!Shot.bUnavailable&&M->Freeform->FarmSite->VisitBodyDistance()>=0&&M->Freeform->FarmSite->VisitBodyDistance()<60&&!M->Freeform->HasFinding(TEXT("body_photo")))
  M->Freeform->RecordEvidence(TEXT("body_photo"),TEXT("A frame on the roll with something standing in it. It is on the film, whatever it comes out as."));
 // TagPhoto resets each hand-held shot to Unknown. Only a separately exposed field body
 // can already be Kept here. Ordinary props still link independently, never on borrowed light.
 const bool bKeptAtShutter=!bQuietPhoto&&ShutterShot==Shot.Id&&ShutterKind==uint8(S47PhotoLoop::EShot::Kept)&&Shot.Grade>=S47PhotoLoop::GradeFaint;
 if(!bQuietPhoto&&ShutterShot==Shot.Id&&ShutterKind==uint8(S47PhotoLoop::EShot::Dark)
    &&TaggedQuality<.025&&PendingOrdShot!=Shot.Id&&!Shot.bUnavailable&&!Shot.Url.IsEmpty())
 {
  // No ordinary or paid subject left to judge. Keep the empty print through Continue.
  if(S47PhotoOwn::LateTitle()){DarkShots.AddUnique(Shot.Id);while(DarkShots.Num()>MostDark)DarkShots.RemoveAt(0);Changed();}
  if(M&&M->UI)M->UI->Toast(S47PhotoOwn::DarkShutterLine(S47PhotoOwn::LateTitle()),4);
 }
 if(PendingOrdShot==Shot.Id)
 {
  if(!Shot.bUnavailable&&!Shot.Url.IsEmpty()&&PendingOrds.Num()>0)
  {
   TArray<FColor> OrdPixels;int32 OrdW=0,OrdH=0;bool bOrdDecoded=false,bOrdDecTried=false,bAnyExposed=false;
   const double Threshold=S47CameraKit::DarkThreshold(M&&M->Freeform&&M->Freeform->HasKit(TEXT("film")),M&&M->FieldCamera&&M->FieldCamera->bLastFlash);
   for(const FPendingOrd& Ord:PendingOrds)
   {
    bool bExposed=Ord.bLit;
    if(!bExposed)
    {
     if(!bOrdDecTried){bOrdDecTried=true;bOrdDecoded=S47Image::DecodePixels(Shot.Url,OrdPixels,OrdW,OrdH);}
     if(bOrdDecoded)
     {
      const FBox2D Region=Ord.Bounds.bIsValid?Ord.Bounds:FBox2D(FVector2D(.25,.25),FVector2D(.75,.75));
      bExposed=SubjectMean(OrdPixels,OrdW,OrdH,Region)>=Threshold;
     }
    }
    if(bExposed)
    {
     bAnyExposed=true;
     if(M&&M->Freeform)M->Freeform->SourceLink(Ord.SourceId,TEXT("photo"),Shot.Id,Shot.Clock);
    }
   }
   if(TaggedQuality<.025&&!bKeptAtShutter)
   {
    if(bAnyExposed)
    {
     if(!bQuietPhoto&&ShutterShot==Shot.Id)ShutterKind=uint8(S47PhotoLoop::EShot::Kept);
    }
    else
    {
     if(S47PhotoOwn::LateTitle()){DarkShots.AddUnique(Shot.Id);while(DarkShots.Num()>MostDark)DarkShots.RemoveAt(0);Changed();}
     if(!bQuietPhoto&&ShutterShot==Shot.Id)ShutterKind=uint8(S47PhotoLoop::EShot::Dark);
     if(M&&M->UI&&!bQuietPhoto)M->UI->Toast(S47PhotoOwn::DarkShutterLine(S47PhotoOwn::LateTitle()),4);
    }
   }
  }
  else if(TaggedQuality<.025&&!bQuietPhoto&&ShutterShot==Shot.Id&&ShutterKind==uint8(S47PhotoLoop::EShot::Unknown))
   ShutterKind=uint8(S47PhotoLoop::EShot::Empty);
  PendingOrdShot.Empty();PendingOrds.Reset();
 }
 if(TaggedShot!=Shot.Id||TaggedQuality<.025||Shot.bUnavailable||Shot.Url.IsEmpty()||TaggedIncident.IsEmpty())return;
 // Read the exact retained image, not a later capture or a whole-frame brightness
 // proxy. Emissive airborne lamps retain their existing three-visible-lamp rule.
 const bool Lamps=bTaggedLamps;
 if(!Lamps)
 {
  TArray<FColor> Pixels;int32 W=0,H=0;
  const double Mean=S47Image::DecodePixels(Shot.Url,Pixels,W,H)?SubjectMean(Pixels,W,H,TaggedRegion):-1;
  PhotoSubjectMean=Mean;
  // CAMERA-UPGRADES-20261116: a frame the flash lit reads in the dark at a lower mean (S47CameraKit::DarkThreshold)
  if(Mean<S47CameraKit::DarkThreshold(M&&M->Freeform&&M->Freeform->HasKit(TEXT("film")),M&&M->FieldCamera&&M->FieldCamera->bLastFlash))
  {
   // SHUTTER-QUIET-20261120: no claim and no pay, as before; the film frame is spent (the album's). At the shutter it is a photograph
   // like any other; that nothing came out is found on the print (PrintEmpty, at the wet bench and the film counter).
   TaggedShot.Empty();
   if(bKeptAtShutter)return; // reject this dark claim, without blacking out the independently exposed subject
   if(S47PhotoOwn::LateTitle()){DarkShots.AddUnique(Shot.Id);while(DarkShots.Num()>MostDark)DarkShots.RemoveAt(0);Changed();}
   if(!bQuietPhoto&&ShutterShot==Shot.Id)ShutterKind=uint8(S47PhotoLoop::EShot::Dark); // FELT-0212
   if(M&&M->UI&&!bQuietPhoto)M->UI->Toast(S47PhotoOwn::DarkShutterLine(S47PhotoOwn::LateTitle()),4);
   return;
  }
 }

 TaggedShot.Empty();if(!bQuietPhoto)LastPhotoAt=ActiveTime;
 double ShotDist=-1;
 // TRAIL-CAM-20261114: a trail camera's frame is evidence only; the player has not seen or photographed the event (PhotoQuiet).
 if(!bQuietPhoto&&TaggedIncident==IncidentId&&!Event.IsEmpty())
 {
  bSeen=bPhoto=true;PhotoId=Shot.Id;if(Event==TEXT("dusk_orb"))DuskOrb.Photographed(M&&M->Freeform?M->Freeform->Clock():-1.);FVector ObservedAt=Anchor;
  if(Event==TEXT("observer")&&M&&M->Night&&M->Night->Glimpses)
   for(const auto& I:M->Night->Glimpses->Individuals())if(I.bRendered){ObservedAt=I.Eye;break;}
  ObserveVisitor(ObservedAt);
  ShotDist=Shot.Pose.IsSet()?FVector::Dist(Shot.Pose->Eye,ObservedAt):-1.; // LOOP-R4C: for CloseShot
 }
 auto* Existing=Claims.FindByPredicate([&](const FPhotoClaim& C){return C.Id==TaggedIncident;});
 if(!Existing){FPhotoClaim C;C.Id=TaggedIncident;C.PhotoId=Shot.Id;C.Title=TaggedTitle;C.Quality=TaggedQuality;C.Reward=PhotoReward(C.Id,C.Quality);
  if(const FString Place=FS47Places::PlaceOfClaim(C.Id);!Place.IsEmpty())C.SourceId=FS47Places::PlacePhotoRef(Place); // TOM-SLIPFINDS-20261117: once a place, never a source's
  else if(M&&M->Freeform&&!bQuietPhoto){C.SourceId=M->Freeform->SourceHere();M->Freeform->SourceLink(C.SourceId,TEXT("photo"),C.Id);} // FIELD-SOURCES-20261114 trinn 1: taken at tonight's source (TRAIL-CAM: not where the player stands)
  C.Reward=ClaimReward(C); // trinn 3: at a source, distance gives no bonus
  Claims.Add(C);Existing=&Claims.Last();}
 // LOOP-R4C: close work by the frame itself (CloseShot): good enough, or the flash from near
 if(!Existing->bPaid&&CloseShot(TaggedQuality,Shot.bFlash,ShotDist)&&FS47Places::PlaceOfClaim(Existing->Id).IsEmpty())Existing->bClose=true; // (TOM-SLIPFINDS-20261117: a place's photograph is never close work)
 else if(!Existing->bPaid)
 {
  // review (trinn 3): a print already out of the camera is never swapped for this one still on the roll; a fogged one gives way
  const FS47AlbumShot* Had=M&&M->Night&&M->Night->Album?M->Night->Album->Shots().FindByPredicate([Existing](const FS47AlbumShot& One){return One.Id==Existing->PhotoId;}):nullptr;
  const bool bHadFogged=M&&M->Freeform&&M->Freeform->PhotoFogged(Existing->PhotoId);
  if(MaySwap(Had,bHadFogged,Existing->Quality,TaggedQuality)){Existing->PhotoId=Shot.Id;Existing->Quality=TaggedQuality;Existing->Reward=ClaimReward(*Existing);}
 }
 // LOOP-LEDGER-20261120: taken by the player's own hand while they watch (FS47Attention at the first warning's number or more): a hot frame,
 // paid more at OPS (RegisterPhotoClaim) and said at the shutter. Never a place's photograph or the trail camera's (quiet) frame.
 bool bHotNow=false;
 if(!Existing->bPaid&&!Existing->bHot&&!bQuietPhoto&&FS47Places::PlaceOfClaim(Existing->Id).IsEmpty()&&M&&M->Freeform&&M->Freeform->Attention&&S47LoopLedger::HotFrame(M->Freeform->Attention->Score()))
 {Existing->bHot=bHotNow=true;UE_LOG(LogTemp,Display,TEXT("S47: hot frame %s of %s (attention %.0f)"),*Shot.Id,*Existing->Id,M->Freeform->Attention->Score());}
 if(Missions)Missions->Photographed(Existing->Id,Shot.Id,TaggedQuality); // MISSION-ALDERETE-20261115: the mission keeps its first original
 if(M&&M->Freeform)M->Freeform->SyncFog(); // trinn 3: a better frame of a claim whose print was fogged finds it again
 // trinn 3: a source's photograph pays once; another of the same place and night is kept, and said to be
 const bool bSourcePaid=M&&M->Freeform&&!Existing->SourceId.IsEmpty()&&M->Freeform->FieldPaidFor(Existing->SourceId,TEXT("photo"));
 // FELT-0212: what the shutter caught (S47PhotoLoop::FeelOf); with s47.photo.ShutterFeel and the late title its own words
 if(!bQuietPhoto&&ShutterShot==Shot.Id){ShutterKind=uint8(Existing->bPaid||bSourcePaid?S47PhotoLoop::EShot::Kept:S47PhotoLoop::EShot::Caught);bShutterHot=bHotNow;}
 const bool bFeltLine=S47PhotoLoop::ShutterFeel()&&S47PhotoOwn::LateTitle();
 Changed();if(M&&M->UI&&!bQuietPhoto)M->UI->Toast(Existing->bPaid?FString(TEXT("Already registered. The new photograph stays in the album; no extra credit.")):bSourcePaid?FString(TEXT("On the roll. A photograph of this place and night is already paid; this one goes in the file."))
  :bFeltLine?S47PhotoLoop::FeltShutterLine(S47PhotoLoop::EShot::Caught,bHotNow)
  :S47PhotoOwn::ShutterLine(Existing->Reward,S47PhotoOwn::LateTitle())+(bHotNow?S47LoopLedger::HotShutterTail():FString()),5); // PHOTO-OWN-20261120: at the shutter, only that it was taken (LOOP-LEDGER: and that it is hot)
 // EVIDENCE-DOSSIER-20261113: logged where it was taken, in the file of the one it shows (none for the shade or the sky); once a claim.
 if(M&&M->Freeform)
 {
  // PHOTO-OWN-20261120: the file's stamp names what the frame shows; not at the shutter (the file is kept as before, quietly)
  M->Freeform->bHoldStamp=!bQuietPhoto&&S47PhotoOwn::LateTitle();
  if(!bQuietPhoto)M->Freeform->TagPhotoClaim(Existing->Id);
  else M->Freeform->TagPhotoClaimAt(Existing->Id,FMath::IsFinite(Shot.Clock)&&Shot.Clock>=0?int32(FMath::FloorToDouble(FMath::Fmod(Shot.Clock,86400.)/3600.)):-1,bQuietWhere?&QuietWhere:nullptr); // at the post
  M->Freeform->bHoldStamp=false;
 }
}
// PHOTO-OWN-20261120: what a collected print shows, said at the bench or the counter (the claim's title and what OPS gives for it);
// empty with the setting off (the shutter said it then), for a frame that is no claim's, and for one already paid.
FString FS47FreeformDirector::PrintLine(const FString& ShotId) const
{
 if(!S47PhotoOwn::LateTitle()||ShotId.IsEmpty())return FString();
 const FPhotoClaim* C=Claims.FindByPredicate([&ShotId](const FPhotoClaim& P){return P.PhotoId==ShotId&&!P.bPaid;});
 if(!C)return FString();
 // PHOTO-GRADE-20261124: what OPS gives for it is the graded pay (s47.photo.Grade)
 const FS47AlbumShot* Graded=S47PhotoLoop::Grade()&&M&&M->Night&&M->Night->Album?M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& S){return S.Id==ShotId;}):nullptr;
 return S47PhotoOwn::CollectLine(C->Title,Graded?S47PhotoLoop::GradedPay(C->Reward,Graded->Grade):C->Reward);
}
bool FS47FreeformDirector::PrintEmpty(const FString& ShotId) const
{
 return S47PhotoOwn::LateTitle()&&!ShotId.IsEmpty()&&DarkShots.Contains(ShotId)&&!Claims.ContainsByPredicate([&ShotId](const FPhotoClaim& P){return P.PhotoId==ShotId;});
}
// FELT-0212 (s47.photo.ShutterFeel): the last hand-held frame's result
S47PhotoLoop::EShot FS47FreeformDirector::ShutterResult(const FString& ShotId,bool& bOutHot) const
{
 bOutHot=false;
 if(ShotId.IsEmpty()||ShotId!=ShutterShot)return S47PhotoLoop::EShot::Empty;
 bOutHot=bShutterHot;
 return static_cast<S47PhotoLoop::EShot>(ShutterKind);
}
// FELT-0212 (s47.photo.LiveFocus): the subject in the raised camera's frame now. The same sources and the same measures as TagPhoto's
// frame test (Qualify for a body, BoxSight for a drawn box, S47OrbPhoto for the light over the land), read without claiming anything:
// every candidate is projected, the largest legible ones are traced in turn (at most four lines a call) and the first in the clear is it.
bool FS47FreeformDirector::LiveSubject(S47PhotoLoop::FGradeIn& Out) const
{
 Out=S47PhotoLoop::FGradeIn();
 if(!bEnabled||!M||!M->FieldCamera||!M->FieldCamera->bRaised||!M->Web||!M->Freeform)return false;
 const US47FieldCamera* Camera=M->FieldCamera.Get();
 UWorld* World=M->Web->GetWorld();
 if(!World)return false;
 const FVector Eye=S47Three::ToThree(Camera->PhotoLoc);
 struct FCand
 {
  FVector At=FVector::ZeroVector;double Size=0;FVector2D Centre=FVector2D(.5,.5);
  const UPrimitiveComponent* Comp=nullptr;TArray<const UPrimitiveComponent*> Parts;
  bool bVisit=false,bComing=false,bNoTrace=false;
 };
 TArray<FCand> Cands;
 // a body: its middle At, Height metres tall (Qualify's measure)
 auto Body=[&](const FVector& At,double Height,const UPrimitiveComponent* C,bool bVisit=false)
 {
  if(!C||S47Cryptid::PhotoHides(*Camera,M->Web->GetWorld(),At))return; // HIVE-NEXT-20261203
  const auto P=Camera->Project(At),Top=Camera->Project(At+FVector(0,Height*.5,0)),Bottom=Camera->Project(At-FVector(0,Height*.5,0));
  if(!P.bFront||!Top.bFront||!Bottom.bFront||P.U<.06||P.U>.94||Top.V<.04||Bottom.V>.96)return;
  const double Size=FMath::Abs(Bottom.V-Top.V);
  if(Size<.025)return;
  FCand Cd;Cd.At=At;Cd.Size=FMath::Clamp(Size,0.,1.);Cd.Centre=FVector2D(P.U,P.V);Cd.Comp=C;Cd.bVisit=bVisit;
  Cands.Add(MoveTemp(Cd));
 };
 // a drawn box (UE centimetres; BoxSight's measure)
 auto Boxed=[&](const FBox& Box,const TArray<const UPrimitiveComponent*>& Parts)
 {
  if(!Box.IsValid||S47Cryptid::PhotoHides(*Camera,M->Web->GetWorld(),S47Three::ToThree(Box.GetCenter())))return; // HIVE-NEXT-20261203
  const double Height=FMath::Max(.1,Box.GetSize().Z*.01);
  const FVector At=S47Three::ToThree(Box.GetCenter())+FVector(0,FMath::Max(0.,.35-Height*.5),0);
  const auto P=Camera->Project(At),Top=Camera->Project(At+FVector(0,Height*.5,0)),Bottom=Camera->Project(At-FVector(0,Height*.5,0));
  if(!P.bFront||!Top.bFront||!Bottom.bFront||P.U<.06||P.U>.94||Top.V<.04||Bottom.V>.96)return;
  FBox2D Bounds(ForceInit);bool Front=true;
  for(int32 I=0;I<8;++I)
  {
   const FVector Corner((I&1)?Box.Max.X:Box.Min.X,(I&2)?Box.Max.Y:Box.Min.Y,(I&4)?Box.Max.Z:Box.Min.Z);
   const auto Q=Camera->Project(S47Three::ToThree(Corner));Front&=Q.bFront;Bounds+=FVector2D(Q.U,Q.V);
  }
  if(!Front||!Bounds.bIsValid)return;
  const double Size=FMath::Clamp(FMath::Max(Bounds.Max.X-Bounds.Min.X,Bounds.Max.Y-Bounds.Min.Y),0.,1.);
  if(Size<.025)return;
  FCand Cd;Cd.At=At;Cd.Size=Size;Cd.Centre=FVector2D(P.U,P.V);Cd.Parts=Parts;
  Cands.Add(MoveTemp(Cd));
 };
 // the bodies out (TagPhoto's strange things), and the event's own watchers
 if(M->Night&&M->Night->Glimpses)for(const auto& I:M->Night->Glimpses->Individuals())if(I.bRendered)Body(I.Eye-FVector(0,.5,0),1.2,M->Night->Glimpses->ControlledPhotoBody(I.Id));
 {TArray<TPair<FVector,UPrimitiveComponent*>> Greys;S47GreyErrand::PhotoBodies(M,Greys);for(const auto& G:Greys)Body(G.Key-FVector(0,.5,0),1.2,G.Value);}
 {TArray<S47AlienInPlay::FPhotoBody> Watchers;S47AlienInPlay::PhotoBodies(M,Watchers);for(const auto& Wb:Watchers)Body(Wb.At,Wb.Height,Wb.Comp);}
 const FS47FarmSite* Site=M->Freeform->FarmSite.Get();
 if(Site)if(const auto VEye=Site->VisitBodyEye())if(const UPrimitiveComponent* Mesh=Site->VisitPhotoBody())
 {
  const bool bCrab=Site->VisitKind()==1;
  Body(*VEye-FVector(0,bCrab?.35:.95,0),bCrab?.55:1.9,Mesh,true);
 }
 if(Missions)if(const FS47MissionFeed* Feed=Missions->Feed()){FVector FeedEye;const UPrimitiveComponent* FeedMesh=nullptr;if(Feed->PhotoBody(FeedEye,FeedMesh))Body(FeedEye-FVector(0,.95,0),1.9,FeedMesh);}
 // the event's own lit thing (the dusk orb, the craft's first part), as TagPhoto reads it when the event is in this scene
 if(Effects&&!Event.IsEmpty()&&SameScene()&&PhysicalObjectPresented())
 {
  if(Event==TEXT("dusk_orb")){if(const UStaticMeshComponent* C=Effects->Orb.Get())Body(S47Three::ToThree(C->Bounds.Origin),FMath::Max(.1,double(C->Bounds.BoxExtent.Z)*.02),C);}
  else if(Effects->Parts.Num())if(const UStaticMeshComponent* C=Effects->Parts[0].Get())if(C->IsVisible())Body(S47Three::ToThree(C->Bounds.Origin),FMath::Max(.1,double(C->Bounds.BoxExtent.Z)*.02),C);
 }
 // drawn strange things of the happenings, the big night's shape, a strike
 if(M->Freeform->Happenings)
 {
  TArray<FS47Happenings::FPhotoSubject> Props;M->Freeform->Happenings->PhotoSubjects(Props);
  for(const auto& P:Props)if(!StrangeGroupOf(P.Kind).IsEmpty())Boxed(P.Box,P.Parts);
  FBox BigBox(ForceInit);TArray<const UPrimitiveComponent*> BigParts;
  if(M->Freeform->Happenings->BigPhotoSubject(BigBox,BigParts))Boxed(BigBox,BigParts);
 }
 if(M->Freeform->StrikeField)
 {
  TArray<FS47StrikeField::FPhotoSubject> Bolts;M->Freeform->StrikeField->PhotoSubjects(Bolts);
  for(const auto& P:Bolts)Boxed(P.Box,P.Parts);
 }
 {
  TArray<S47Ordinary::FPhotoSubject> Ords;S47Ordinary::PhotoSubjects(M,Ords);
  for(const auto& Ord:Ords)
  {
   if(Ord.bLike||Ord.SourceId.IsEmpty())continue;
   const int32 Before=Cands.Num();
   if(Ord.Box.IsValid)Boxed(Ord.Box,Ord.Parts);
   if(Cands.Num()==Before)
   {
    for(const FVector& OrdLamp:Ord.Lights)
    {
     const FVector Lamp3=S47Three::ToThree(OrdLamp);
     if(S47Cryptid::PhotoHides(*Camera,World,Lamp3))continue;
     const auto OrdP=Camera->Project(Lamp3);
     if(!OrdP.bFront||OrdP.U<.04||OrdP.U>.96||OrdP.V<.04||OrdP.V>.96||FVector::Dist(Camera->PhotoLoc,OrdLamp)>FS47FreeformSession::LightSeenM*100.)continue;
     FHitResult OrdHit;FCollisionQueryParams OrdParams(SCENE_QUERY_STAT(FreeformLiveSight),true);if(M->Player)OrdParams.AddIgnoredActor(M->Player);
     if(World->LineTraceSingleByChannel(OrdHit,Camera->PhotoLoc,OrdLamp,ECC_Visibility,OrdParams)&&!Ord.Parts.Contains(OrdHit.Component.Get())&&FVector::Dist(OrdHit.ImpactPoint,OrdLamp)>40.)continue;
     FCand Cd;Cd.At=Lamp3;Cd.Size=.03;Cd.Centre=FVector2D(OrdP.U,OrdP.V);Cd.Parts=Ord.Parts;Cd.bNoTrace=true;
     Cands.Add(MoveTemp(Cd));break;
    }
   }
  }
 }
 // the light over the land (its own clear line and its own size by distance, S47OrbPhoto)
 if(M->SkyVisitors&&S47OrbPhoto::On())
 {
  FVector At;bool bOrbComing=false;double Start=0;
  if(M->SkyVisitors->AwayPhoto(At,bOrbComing,Start))
  {
   const auto P=Camera->Project(At);const double Dist=FVector::Dist(Eye,At);
   if(S47OrbPhoto::InFrame(P.bFront,P.U,P.V,Dist,M->SkyVisitors->ClearLine(Eye,At),true))
   {
    FCand Cd;Cd.At=At;Cd.Size=FMath::Clamp(S47OrbPhoto::Quality(Dist),0.,1.);Cd.Centre=FVector2D(P.U,P.V);Cd.bComing=bOrbComing;Cd.bNoTrace=true;
    if(Cd.Size>=.025)Cands.Add(MoveTemp(Cd));
   }
  }
 }
 if(Cands.IsEmpty())return false;
 Cands.Sort([](const FCand& A,const FCand& B){return A.Size>B.Size;});
 FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformLiveSight),true);if(M->Player)Params.AddIgnoredActor(M->Player);
 const FCand* It=nullptr;
 for(int32 I=0,Traced=0;I<Cands.Num()&&!It;++I)
 {
  const FCand& Cd=Cands[I];
  if(Cd.bNoTrace){It=&Cd;break;}
  if(Traced>=4)break;
  ++Traced;
  FHitResult Hit;
  const bool bBlocked=World->LineTraceSingleByChannel(Hit,Camera->PhotoLoc,S47Three::ToUE(Cd.At),ECC_Visibility,Params);
  const UPrimitiveComponent* HitC=Hit.Component.Get();
  if(!bBlocked||(Cd.Comp&&HitC==Cd.Comp)||(HitC&&Cd.Parts.Contains(HitC)))It=&Cd;
 }
 if(!It)return false;
 Out.Size=It->Size;Out.Centre=It->Centre;Out.DistM=FVector::Dist(Eye,It->At);
 // the hand, the held time, the turn, watching and coming: the very judging GradeNow does at the shutter (S47PhotoLoop::JudgeFrame)
 S47PhotoLoop::JudgeFrame(M,Out,TOptional<FVector>(It->At));
 Out.bComing|=It->bComing;
 return true;
}
bool FS47FreeformDirector::RegisterPhotoClaim(const FString& Id)
{
 if(!M||!M->Freeform||!M->Freeform->CanRegisterPhotoEvidence()||!M->Night||!M->Night->Album)return false;
 auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});if(!C||C->bPaid)return false;
 const auto* Shot=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==C->PhotoId;});
 if(!Shot||Shot->bUnavailable||Shot->Url.IsEmpty()||!Shot->Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& P){return P.Key==TEXT("freeform:")+C->Id;}))return false;
 if (!Shot->IsDeveloped())
 {
  if (M->UI) M->UI->Toast(S47PhotoOwn::PayAtOps() ? TEXT("PHOTO LAB: Develop it at the wet bench first. Then the OPS PC pays it.") : S47PhotoOwn::PayAtBench() ? TEXT("PHOTO LAB: Develop the photograph at the wet bench. It is paid there.") : TEXT("PHOTO LAB: Develop the photograph before submitting it"), 5);
  return false;
 }
 // FIELD-SOURCES-20261114 trinn 3 (Tom's rule): a frame fogged in the light when the player was taken is no original; it counts 0
 if(!ShotCounts(*Shot,M->Freeform->PhotoFogged(Shot->Id))){if(M->UI)M->UI->Toast(FS47FreeformSession::FogRefusal(),5);return false;}
 // M7 (Tom, 9 November): the documentation credit is field-work money: inside the week's cap (FS47FreeformSession::EarnSide)
 // Trinn 3: at a field source, once a source for photographs (EarnFieldFor), at the group's flat rate
 FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
 // LOOP-LEDGER-20261120 (s47.loop.Ledger): every pay of this registration on one stamped slip (FS47FreeformSession::OpenSlip)
 const bool bSlip=M->Freeform->OpenSlip();
 const int32 CashBefore=M->Freeform->Budget(),DebtBefore=M->Freeform->Debt();
 const int32 FilmPay=FS47FreeformSession::EvidencePay(M->Freeform->HasKit(TEXT("film"))&&FS47Places::PlaceOfClaim(C->Id).IsEmpty()?5:0),FlashPay=FS47FreeformSession::EvidencePay(Shot->bFlash&&FigureClaim(C->Id)&&!FoundOnPrint(*Shot,C->Id)?S47CameraKit::FlashFigurePay:0); // (STANDING-20261124: half with s47.econ.EvidenceStanding)
 C->Reward=ClaimReward(*C);C->bPaid=true;
 // PHOTO-GRADE-20261124 (s47.photo.Grade): the grade on the back of the print multiplies the claim's own pay (an ungraded frame: x1)
 const int32 GradedReward=S47PhotoLoop::Grade()?S47PhotoLoop::GradedPay(C->Reward,Shot->Grade):C->Reward;
 const int32 Credit=M->Freeform->EarnFieldFor(GradedReward+FilmPay+FlashPay,TEXT("photo credit"),C->SourceId,TEXT("photo"),&Why,Shot->Clock,FigureClaim(C->Id)||C->bClose); // ECON-R3: close work by the frame's clock or the being in it (LOOP-R4C: or the frame, CloseShot)
 const bool bBefore=Why==FS47FreeformSession::EFieldPay::Before; // review (trinn 3): paid before for this place and night, not the cap
 // STANDING-20261124 (s47.econ.EvidenceStanding): the photograph goes in Dr. Ward's file by its grade, paid or not (the allowance is
 // money, the file is not); one of a place and night paid before is the same evidence again and adds nothing
 M->Freeform->LastStandingOffered=M->Freeform->LastStandingCounted=0;
 if(!bBefore)M->Freeform->NoteStanding(FS47FreeformSession::PhotoMarks(S47PhotoLoop::Grade()?Shot->Grade:S47PhotoLoop::GradeNone));
 const FString Standing=M->Freeform->StandingNow();
 if(Credit>0&&GradedReward!=C->Reward)M->Freeform->SlipNote(S47PhotoLoop::GradeSlipLine(Shot->Grade,C->Reward,GradedReward)); // PHOTO-GRADE-20261124
 if(Credit>0&&(FilmPay>0||FlashPay>0))M->Freeform->SlipNote(FilmPay>0&&FlashPay>0?FString::Printf(TEXT("of it $%d night film, $%d the flash on a figure"),FilmPay,FlashPay)
  :FilmPay>0?FString::Printf(TEXT("of it $%d night film"),FilmPay):FString::Printf(TEXT("of it $%d the flash on a figure"),FlashPay));
 // LOOP-LEDGER-20261120: a frame taken while they were watching (FS47Attention at the first warning or more) pays the hot frame, outside
 // the allowance as close work is; never for a frame of a place and night paid before
 int32 HotPay=0;
 if(C->bHot&&!bBefore&&S47LoopLedger::On()){HotPay=M->Freeform->EarnOutside(S47LoopLedger::HotFramePay,TEXT("hot frame"));if(HotPay>0)M->Freeform->SlipNote(FString::Printf(TEXT("+$%d hot frame, they were watching"),HotPay));}
 // PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.Coherence): its subject with a known landmark in the frame pays outside the allowance, as
 // close work does (never for a frame of a place and night paid before, a place's own photograph or the trail camera's); on the slip, or said
 const FString Mark=S47PhotoLoop::Coherence()&&!bBefore?S47PhotoLoop::CoherentWith(Shot->Targets,C->Id,Shot->Text.StartsWith(TEXT("Trip camera"))):FString();
 const int32 CoPay=Mark.IsEmpty()?0:M->Freeform->EarnOutside(S47PhotoLoop::CoherencePay,TEXT("coherence"));
 if(CoPay>0&&!M->Freeform->SlipNote(S47PhotoLoop::SlipLine(Mark,CoPay))&&M->UI)M->UI->Toast(S47PhotoLoop::ToastLine(Mark,CoPay),5);
 if(FS47Places::PlaceOfClaim(C->Id).IsEmpty())FS47Witness::PayPhoto(M,*Shot); // (TOM-SLIPFINDS-20261117: never on a place's $1) N1110 PHOTO-03: a statement of the same place, backed by this photograph, pays a small bonus once
 const FString Detail=bBefore?FS47FreeformSession::PaidBeforeLine(TEXT("photograph"))
  :Credit<=0?FString(TEXT("This week's field allowance is used up.")):FString();
 const FString ReceiptId=TEXT("photo-registration.")+C->Id;
 M->Freeform->RecordEvidence(ReceiptId,FString::Printf(TEXT("OPS FIELD PHOTOGRAPH RECEIPT\nIncident: %s\nRetained original: %s\nField allowance: $%d.\nThe subject is in frame and visible."),*C->Title,*C->PhotoId,Credit)
  +(Detail.IsEmpty()?FString():TEXT("\n")+Detail)+(Standing.IsEmpty()?FString():TEXT("\n")+Standing));
 if(CoPay>0)M->Freeform->AppendFinding(ReceiptId,S47PhotoLoop::ReceiptLine(Mark,CoPay));
 M->Freeform->AppendFinding(ReceiptId,S47PhotoLoop::ReceiptCreditLine(M->Freeform->Budget()-CashBefore,DebtBefore-M->Freeform->Debt()));
 const FString Outcome=S47PhotoLoop::RegistrationLine(C->Title,Credit,Detail,Standing);
 if(M->Freeform->SlipOpen())M->Freeform->SlipNote(Outcome);
 else if(M->UI)M->UI->Toast(Outcome,5);
 if(bSlip)M->Freeform->AppendFinding(ReceiptId,TEXT("\n")+M->Freeform->CloseSlip(TEXT("FIELD PHOTOGRAPH")));
 Changed();
 return true;
}
bool FS47FreeformDirector::RegisterFieldRecord(const FString& Id)
{
 if(Claims.ContainsByPredicate([&](const FPhotoClaim& P){return P.Id==Id;}))return RegisterPhotoClaim(Id);
 if(!M||!M->Freeform||!M->Freeform->CanRegisterPhotoEvidence()||!M->Night||!M->Night->Album)return false;
 const auto* Shot=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==Id;});
 if(!Shot||Shot->bUnavailable||Shot->Url.IsEmpty()||!Shot->Enlarged.IsEmpty())return false;
 if(!Shot->IsDeveloped()){if(M->UI)M->UI->Toast(S47PhotoOwn::PayAtOps()?TEXT("PHOTO LAB: Develop it at the wet bench first. Then the OPS PC pays it."):S47PhotoOwn::PayAtBench()?TEXT("PHOTO LAB: Develop the photograph at the wet bench. It is paid there."):TEXT("PHOTO LAB: Develop the photograph before submitting it"),5);return false;}
 if(M->Freeform->PhotoFogged(Shot->Id)){if(M->UI)M->UI->Toast(FS47FreeformSession::FogRefusal(),5);return false;} // trinn 3
 const bool bSlip=M->Freeform->OpenSlip(); // LOOP-LEDGER-20261120: one stamped pay slip
 const int32 CashBefore=M->Freeform->Budget(),DebtBefore=M->Freeform->Debt();
 const int32 Paid=M->Freeform->RegisterNightPhoto(Shot->Id,Shot->Clock,true,Shot->Text,Shot->Targets);
 if(Paid<0){if(bSlip)M->Freeform->SlipDepth=0;return false;} // (refused: nothing was paid, the slip is torn up unsaid)
 // PHOTO-LOOP-20261122 (s47.photo.Coherence): the night's subject is in the frame (NightPhotoShows); with a known landmark too, outside the
 // allowance, once a night record (review: FS47FreeformSession::PayNightCoherence, not once a frame of it); a later frame of the same
 // record says on its slip and receipt that the landmark went with the first print (no toast of its own: the registration's follows)
 FString Mark;
 if(const int32 CoPay=M->Freeform->PayNightCoherence(Shot->Clock,Shot->Text,Shot->Targets,Mark);CoPay>0)
 {
  M->Freeform->AppendFinding(TEXT("field-registration.")+Shot->Id,S47PhotoLoop::ReceiptLine(Mark,CoPay));
  if(!M->Freeform->SlipNote(S47PhotoLoop::SlipLine(Mark,CoPay))&&M->UI)M->UI->Toast(S47PhotoLoop::ToastLine(Mark,CoPay),5);
 }
 else if(!Mark.IsEmpty())
 {
  M->Freeform->AppendFinding(TEXT("field-registration.")+Shot->Id,S47PhotoLoop::ReceiptBeforeLine(Mark));
  M->Freeform->SlipNote(S47PhotoLoop::SlipBeforeLine(Mark));
 }
 const FString Standing=M->Freeform->StandingNow(); // Before witness corroboration can update the standing fields.
 FS47Witness::PayPhoto(M,*Shot); // N1110 PHOTO-03
 M->Freeform->AppendFinding(TEXT("field-registration.")+Shot->Id,S47PhotoLoop::ReceiptCreditLine(M->Freeform->Budget()-CashBefore,DebtBefore-M->Freeform->Debt()));
 const FString Detail=Paid<=0?FString(TEXT("This week's field allowance is used up.")):FString();
 const FString Outcome=S47PhotoLoop::RegistrationLine(FString(TEXT("Field record "))+Shot->Id,Paid,Detail,Standing);
 if(M->Freeform->SlipOpen())M->Freeform->SlipNote(Outcome);
 else if(M->UI)M->UI->Toast(Outcome,5);
 if(bSlip)M->Freeform->CloseSlip(TEXT("FIELD RECORD"));
 Changed();
 return true;
}
// ENLARGE-20261108 (-> M3, 13 Nov): what the print was too small for, made legible by the enlarger.
FString FS47FreeformDirector::EnlargedSubject(const TArray<TPair<FString,FVector2D>>& Targets,double U,double V,int32 Power,double& OutSize,FVector2D& OutAt)
{
 OutSize=0;OutAt=FVector2D(.5,.5);
 if(Power<2)return {};
 // The window as FS47Enlarger::Crop takes it: a 1/Power of the frame each way, kept inside the frame.
 const double Frac=1./Power,Cu=FMath::Clamp(U,Frac*.5,1-Frac*.5),Cv=FMath::Clamp(V,Frac*.5,1-Frac*.5);
 FString Best;
 for(const auto& T:Targets)
 {
  if(!T.Key.StartsWith(SmallPrefix))continue;
  const FString Rest=T.Key.Mid(FCString::Strlen(SmallPrefix));int32 Colon=INDEX_NONE;
  if(!Rest.FindChar(TEXT(':'),Colon)||Colon<1)continue;
  const double Size=FCString::Atoi(*Rest.Left(Colon))/10000.;const FString Claim=Rest.Mid(Colon+1);
  if(Claim.IsEmpty()||Size<SmallSubject||Size>=.025||Size*Power<.025)continue;
  // Its middle well inside the enlarged part, not at its very edge.
  const double Du=T.Value.X-(Cu-Frac*.5),Dv=T.Value.Y-(Cv-Frac*.5);
  if(Du<Frac*.08||Du>Frac*.92||Dv<Frac*.08||Dv>Frac*.92)continue;
  if(Size*Power>OutSize){OutSize=Size*Power;OutAt=FVector2D(Du/Frac,Dv/Frac);Best=Claim;}
 }
 return Best;
}
FString FS47FreeformDirector::EnlargedClaim(const FS47AlbumShot& Source,double U,double V,int32 Power,const TArray<FColor>& Pixels,int32 W,int32 H,FVector2D& OutAt,int32& OutReward)
{
 OutReward=0;OutAt=FVector2D(.5,.5);
 if(!M||!M->Freeform||Source.bUnavailable||!Source.Enlarged.IsEmpty()||M->Freeform->PhotoFogged(Source.Id))return {}; // trinn 3: a fogged negative enlarges to nothing
 double Size=0;const FString Key=EnlargedSubject(Source.Targets,U,V,Power,Size,OutAt);
 if(Key.IsEmpty())return {};
 const auto* Have=Claims.FindByPredicate([&](const FPhotoClaim& C){return C.Id==Key;});
 if(Have&&Have->bPaid)return {};
 const double Q=FMath::Clamp(Size,0.,1.);
 // The light rule of any frame (Photo): a body or a mark must read against the night, lamps carry themselves.
 if(!Key.StartsWith(TEXT("strange.bigglow.")))
 {
  const FVector2D Half(Q*.5*H/FMath::Max(1,W),Q*.5);
  const double Mean=SubjectMean(Pixels,W,H,FBox2D(OutAt-Half,OutAt+Half));
  if(Mean>=0&&Mean<(M->Freeform->HasKit(TEXT("film"))?8:15))return {};
 }
 if(Have&&Have->Quality>=Q)return {};
 OutReward=PhotoReward(Key,Q);
 return OutReward>0?Key:FString();
}
void FS47FreeformDirector::ClaimEnlargement(const FString& ClaimId,const FString& EnlargedId,double Quality)
{
 if(ClaimId.IsEmpty()||EnlargedId.IsEmpty())return;
 auto* Existing=Claims.FindByPredicate([&](const FPhotoClaim& C){return C.Id==ClaimId;});
 if(Existing&&Existing->bPaid)return;
 FString G=ClaimId.Mid(8);int32 Dot=INDEX_NONE;if(G.FindChar('.',Dot))G.LeftInline(Dot);
 // The bodies' and the ground's own words, as TagPhoto names them; the props' from their table.
 const FString Title=G==TEXT("marks")?FString(TEXT("marks in the ground")):StrangeTitleOf(G);
 if(!Existing){FPhotoClaim C;C.Id=ClaimId;C.Title=Title;Claims.Add(C);Existing=&Claims.Last();}
 Existing->PhotoId=EnlargedId;Existing->Quality=Quality;Existing->Reward=ClaimReward(*Existing);
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: enlargement %s is the photograph of %s now ($%d)"),*EnlargedId,*ClaimId,Existing->Reward);
 Changed();
 if(M&&M->Freeform)M->Freeform->TagPhotoClaim(ClaimId,false); // EVIDENCE-DOSSIER-20261113: an enlargement that makes it out is its photograph (LOOP-DOSSIER-GIVES: made at the bench, so no hour or place of its own)
}
// DEVELOP-FINDS-20261117: what the enlarger would have found, found by the developing.
TArray<FS47FreeformDirector::FPrintedFind> FS47FreeformDirector::PrintedSubjects(const TArray<TPair<FString,FVector2D>>& Targets)
{
 TArray<FPrintedFind> Out;
 TArray<FVector2D> Windows;
 for(int32 Part=0;Part<9;++Part)Windows.Add(FVector2D((Part%3+.5)/3.,(Part/3+.5)/3.)); // FS47Enlarger::PartCentre
 for(const auto& T:Targets)if(T.Key.StartsWith(SmallPrefix))Windows.Add(T.Value);
 for(const auto& T:Targets)
 {
  if(!T.Key.StartsWith(SmallPrefix))continue;
  const TArray<TPair<FString,FVector2D>> One={T};FPrintedFind Find;
  for(const int32 Power:{4,2})for(const FVector2D& Window:Windows)
  {
   double Size=0;FVector2D In;
   const FString Claim=EnlargedSubject(One,Window.X,Window.Y,Power,Size,In);
   if(Claim.IsEmpty()||Size<=Find.Size)continue;
   Find.Claim=Claim;Find.Size=Size;Find.Centre=Window;Find.Power=Power;Find.FrameAt=T.Value;
  }
  if(Find.Claim.IsEmpty())continue;
  if(FPrintedFind* Same=Out.FindByPredicate([&Find](const FPrintedFind& F){return F.Claim==Find.Claim;})){if(Same->Size<Find.Size)*Same=Find;continue;}
  Out.Add(Find);
 }
 Out.StableSort([](const FPrintedFind& A,const FPrintedFind& B){return A.Size>B.Size;});
 return Out;
}
FString FS47FreeformDirector::PrintedSubject(const TArray<TPair<FString,FVector2D>>& Targets,double& OutSize,FVector2D& OutCentre,int32& OutPower,FVector2D& OutFrameAt)
{
 const TArray<FPrintedFind> All=PrintedSubjects(Targets);
 const FPrintedFind Best=All.Num()?All[0]:FPrintedFind();
 OutSize=Best.Size;OutCentre=Best.Centre;OutPower=Best.Power;OutFrameAt=Best.FrameAt;
 return Best.Claim;
}
bool FS47FreeformDirector::FoundOnPrint(const FS47AlbumShot& Shot,const FString& ClaimId)
{
 if(ClaimId.IsEmpty())return false;
 const FString Tail=TEXT(":")+ClaimId;
 return Shot.Enlarged.IsEmpty()&&Shot.Targets.ContainsByPredicate([&Tail](const TPair<FString,FVector2D>& T){return T.Key.StartsWith(SmallPrefix)&&T.Key.EndsWith(Tail);});
}
bool FS47FreeformDirector::PrintFind(FS47AlbumShot& Shot,const FString& ClaimId,double Size,const FVector2D& FrameAt)
{
 if(ClaimId.IsEmpty()||Shot.Id.IsEmpty()||!Shot.Enlarged.IsEmpty()||Shot.bUnavailable)return false;
 const FString Key=TEXT("freeform:")+ClaimId;
 if(Shot.Targets.ContainsByPredicate([&Key](const TPair<FString,FVector2D>& T){return T.Key==Key;}))return false;
 const auto* Have=Claims.FindByPredicate([&](const FPhotoClaim& C){return C.Id==ClaimId;});
 if(Have&&(Have->bPaid||Have->Quality>=Size))return false; // an old enlargement of it, paid or as good, stays its photograph
 Shot.Targets.Add({Key,FrameAt});
 ClaimEnlargement(ClaimId,Shot.Id,Size);
 return true;
}
// Public declaration: bool PlanPhotoControl(const FString& Id);
bool FS47FreeformDirector::PlanPhotoControl(const FString& Id)
{
 if(!M||!M->Freeform||!M->Freeform->CanRegisterPhotoEvidence()||!M->Night||!M->Night->Album||!Id.StartsWith(TEXT("dusk_orb.")))return false;
 auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});if(!C||C->ControlPlannedAt>=0)return false;
 const auto* Shot=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==C->PhotoId;});
 if(!Shot||Shot->bUnavailable||Shot->Url.IsEmpty()||!Shot->IsDeveloped()||!Shot->Pose.IsSet()||!Shot->Pose->Valid()||!Shot->Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& P){return P.Key==TEXT("freeform:")+Id;}))return false;
 C->ControlOriginalId=Shot->Id;C->ControlPlannedAt=M->Freeform->Clock();
 M->Freeform->RecordEvidence(TEXT("orb-return-plan.")+Id,FString::Printf(TEXT("PLANNED SAME-PLACE PHOTOGRAPH / %s\nFrozen original: %s / exposure clock %.3f s\n%s\nWhen this passage ends, take a new photograph from the same place, develop it and compare both originals at OPS. The plan itself pays nothing."),*Id,*Shot->Id,Shot->Clock,*PhotoControlHint(Id)));
 Changed();return true;
}
bool FS47FreeformDirector::PlanLocalNoiseCheck(const FString& Id)
{
 if(!M||!M->Freeform||!M->Freeform->CanRegisterPhotoEvidence()||!M->Night||!M->Night->Album||!Id.StartsWith(TEXT("dusk_orb.")))return false;
 auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});if(!C||C->LocalNoisePlannedAt>=0)return false;
 const auto* Shot=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& S){return S.Id==C->PhotoId;});
 if(!Shot||Shot->bUnavailable||Shot->Url.IsEmpty()||!Shot->IsDeveloped()||!Shot->Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& T){return T.Key==TEXT("freeform:")+Id;}))return false;
 C->LocalNoiseOriginalId=Shot->Id;C->LocalNoisePlannedAt=M->Freeform->Clock();
 const FString Original=Shot->Id,When=LightStamp(Shot->Clock); // copy before journal callbacks
 M->Freeform->RecordEvidence(TEXT("photo-local-noise-plan.")+Id,TEXT("OPTIONAL PLAN / Later local-noise check\nPhotograph ")+Original+TEXT(" / ")+When+TEXT("\nUse a loan logger during a new SARO recording. The plan itself measures nothing and does not open the loan. The return photograph is a separate check."));
 Changed();return true;
}
FString FS47FreeformDirector::LocalNoisePlanHint(const FString& Id) const
{
 if(!M||!M->Freeform||!M->Night||!M->Night->Album)return {};
 const auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});if(!C||C->LocalNoisePlannedAt<0)return {};
 const auto* Photo=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& S){return S.Id==C->LocalNoiseOriginalId;});
 FString Text=TEXT("OPTIONAL / LATER LOCAL-NOISE CHECK\n");
 Text+=Photo&&!Photo->bUnavailable&&!Photo->Url.IsEmpty()&&Photo->IsDeveloped()?TEXT("Photograph ")+Photo->Id+TEXT(" / ")+LightStamp(Photo->Clock):TEXT("The reference photograph is unavailable. Your saved idea remains; no comparison with that image is claimed.");
 Text+=TEXT("\nA later recording can describe local electrical noise. It cannot tell us what caused this earlier light. You can still repeat the photograph without the logger.");
 const auto* Field=M->Freeform->Field.Get();
 if(!Field||!Field->LoggerAccess())return Text+TEXT("\nLOAN ACCESS / Reach a supported conclusion in THE REPEATED INTERVAL before borrowing the logger. Keeping this idea does not unlock the loan.");
 return Text+LocalNoiseEquipmentHint(Field->FieldLogger(),M->Freeform->CurrentJob(),M->Freeform->ConsoleProfile());
}
FString FS47FreeformDirector::PhotoControlHint(const FString& Id) const
{
 if(!M||!M->Night||!M->Night->Album)return {};
 const auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});if(!C)return {};
 const FString OriginalId=C->ControlOriginalId.IsEmpty()?C->PhotoId:C->ControlOriginalId;
 const auto* S=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==OriginalId;});
 if(!S||S->bUnavailable||S->Url.IsEmpty())return TEXT("Frozen original unavailable. Existing records remain retained; no verified comparison can be registered.");
 if(!S->Pose.IsSet()||!S->Pose->Valid())return TEXT("Original camera position was not retained. The image can still be viewed and registered; a same-place comparison cannot be verified.");
 const auto& P=S->Pose.GetValue();FVector Reference(4.647,0,-39.4);
 if(M->Web)Reference+=M->Web->Vec(TEXT("s47.web.s03.delta"));
 const double Metres=FVector2D::Distance({Reference.X,Reference.Z},{P.Eye.X,P.Eye.Z});
 const FString Direction=FS47FreeformObservation::Direction(Reference,P.Eye),Facing=FS47FreeformObservation::Direction(FVector::ZeroVector,P.Forward*10.);
 const double Pitch=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(P.Forward.Y,-1.,1.)));
 FString Hint=FString::Printf(TEXT("RETURN / From S-03 CABLE JUNCTION, walk about %.0f m %s. Face %s, camera %.0f degrees %s. Match the original antenna silhouettes; a new frame must be within 1.5 m and 5 degrees of the original view."),Metres,*Direction,*Facing,FMath::Abs(Pitch),Pitch<0?TEXT("down"):TEXT("up"));
 if(M->Player&&M->Web&&M->Web->Area()==P.Scene)Hint+=FString::Printf(TEXT(" Your current distance from the original viewpoint: %.0f m."),FVector2D::Distance({M->Player->Pos.X,M->Player->Pos.Z},{P.Eye.X,P.Eye.Z}));
 return Hint;
}
bool FS47FreeformDirector::PhotoControlOriginalAvailable(const FPhotoClaim& C) const
{
 if(!M||!M->Night||!M->Night->Album)return false;
 const auto* S=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==C.ControlOriginalId;});
 return S&&!S->bUnavailable&&!S->Url.IsEmpty()&&S->IsDeveloped()&&S->Pose.IsSet()&&S->Pose->Valid();
}
FString FS47FreeformDirector::PhotoControlFocusId() const
{
 const auto* C=SelectPhotoReturnPlan(Claims,PhotoControlFocus,[this](const FPhotoClaim& P){return PhotoControlOriginalAvailable(P);});
 return C?C->Id:FString();
}
bool FS47FreeformDirector::FollowPhotoControl(const FString& Id)
{
 if(!M||!M->Freeform||!M->Freeform->CanRegisterPhotoEvidence())return false;
 const auto* C=SelectPhotoReturnPlan(Claims,Id,[this](const FPhotoClaim& P){return PhotoControlOriginalAvailable(P);});
 if(!C||C->Id!=Id)return false;
 if(PhotoControlFocus!=Id){PhotoControlFocus=Id;Changed();}
 return true;
}
FString FS47FreeformDirector::PhotoControlFieldHint(bool& bReady) const
{
 bReady=false;
 if(!M||!M->Freeform||!M->Freeform->Active()||!M->Night||!M->Night->Album||!M->Web||!M->Player)return {};
 const auto& Shots=M->Night->Album->Shots();
 const auto* C=SelectPhotoReturnPlan(Claims,PhotoControlFocus,[this](const FPhotoClaim& P){return PhotoControlOriginalAvailable(P);});
 const bool Pending=Claims.ContainsByPredicate([](const FPhotoClaim& P){return P.ControlPlannedAt>=0&&P.ControlPhotoId.IsEmpty();});
 if(!C)return Pending?FString(TEXT("CONTROL / ORIGINAL VIEW UNAVAILABLE; RECORDS RETAINED")):FString();
 const auto* Original=Shots.FindByPredicate([&](const FS47AlbumShot& P){return P.Id==C->ControlOriginalId;});
 auto ControlFor=[&](const FS47AlbumShot& S){return !S.bUnavailable&&!S.Url.IsEmpty()&&S.Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& T){return T.Key==TEXT("freeform-control:")+C->Id;});};
 if(Shots.ContainsByPredicate([&](const FS47AlbumShot& S){return ControlFor(S)&&S.IsDeveloped();}))return TEXT("OPS / COMPARE DEVELOPED ORIGINALS");
 if(Shots.ContainsByPredicate(ControlFor))return TEXT("PHOTO LAB / DEVELOP CONTROL ORIGINAL");
 const auto& Target=Original->Pose.GetValue();
 if(M->Web->Area()!=Target.Scene)return TEXT("RETURN TO SARO / ORIGINAL VIEWPOINT");
 const bool Raised=M->FieldCamera&&M->FieldCamera->bRaised;
 FS47PhotoPose Live;Live.Scene=M->Web->Area();Live.Fov=US47FieldCamera::PHOTO_FOV;
 // The viewfinder calls this immediately after Sync. A lowered-camera notebook
 // hint uses the current walker, never the last cached photograph-camera pose.
 Live.Eye=S47Three::ToThree(Raised?M->FieldCamera->PhotoLoc:M->Player->EyeUE());
 Live.Forward=S47Three::ToThree(Raised?M->FieldCamera->PhotoRot.Vector():M->Player->GetActorRotation().Vector()).GetSafeNormal();
 if(Event==TEXT("dusk_orb"))return TEXT("CONTROL / WAIT FOR PASSAGE TO END");
 const double Distance=FVector::Dist(Live.Eye,Target.Eye);
 if(Distance>1.5)return FString::Printf(TEXT("CONTROL POSITION / %.1f m %s"),Distance,*FS47FreeformObservation::Direction(Live.Eye,Target.Eye));
 if(!Raised)return TEXT("POSITION REACHED / RAISE CAMERA TO ALIGN");
 bReady=Target.Matches(Live);
 if(bReady)return TEXT("CONTROL VIEW MATCHED / TAKE NEW FRAME");
 const double A=FMath::Atan2(-Target.Forward.X,-Target.Forward.Z)-FMath::Atan2(-Live.Forward.X,-Live.Forward.Z);
 const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(FMath::Sin(A),FMath::Cos(A)));
 const double Pitch=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Target.Forward.Y,-1.,1.))-FMath::Asin(FMath::Clamp(Live.Forward.Y,-1.,1.)));
 if(FMath::Abs(Live.Fov-Target.Fov)>1)return TEXT("CONTROL / MATCH THE ORIGINAL LENS");
 return FString::Printf(TEXT("MATCH VIEW / %s %.0f DEG / %s %.0f DEG"),Yaw>=0?TEXT("LEFT"):TEXT("RIGHT"),FMath::Abs(Yaw),Pitch>=0?TEXT("UP"):TEXT("DOWN"),FMath::Abs(Pitch));
}
bool FS47FreeformDirector::CanRegisterPhotoControl(const FString& Id,const FString& ControlPhotoId) const
{
 if(!M||!M->Freeform||!M->Freeform->CanRegisterPhotoEvidence()||!M->Night||!M->Night->Album)return false;
 auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});if(!C||C->ControlPlannedAt<0||!C->ControlPhotoId.IsEmpty()||ControlPhotoId==C->ControlOriginalId)return false;
 const auto& Shots=M->Night->Album->Shots();const auto* Original=Shots.FindByPredicate([&](const FS47AlbumShot& S){return S.Id==C->ControlOriginalId;});const auto* Control=Shots.FindByPredicate([&](const FS47AlbumShot& S){return S.Id==ControlPhotoId;});
 auto Usable=[](const FS47AlbumShot* S){return S&&!S->bUnavailable&&!S->Url.IsEmpty()&&S->IsDeveloped()&&S->Pose.IsSet()&&S->Pose->Valid();};
 if(!Usable(Original)||!Usable(Control)||!FMath::IsFinite(Control->Clock)||Control->Clock<=C->ControlPlannedAt||!Original->Pose->Matches(Control->Pose.GetValue())||!Control->Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& T){return T.Key==TEXT("freeform-control:")+Id;}))return false;
 return true;
}
bool FS47FreeformDirector::RegisterPhotoControl(const FString& Id,const FString& ControlPhotoId)
{
 if(!CanRegisterPhotoControl(Id,ControlPhotoId))return false;
 auto* C=Claims.FindByPredicate([&](const FPhotoClaim& P){return P.Id==Id;});
 const auto& Shots=M->Night->Album->Shots();const auto* Original=Shots.FindByPredicate([&](const FS47AlbumShot& S){return S.Id==C->ControlOriginalId;});const auto* Control=Shots.FindByPredicate([&](const FS47AlbumShot& S){return S.Id==ControlPhotoId;});
 C->ControlPhotoId=Control->Id;
 M->Freeform->RecordEvidence(TEXT("orb-photo-comparison.")+Id,FString::Printf(TEXT("RETAINED PHOTOGRAPHIC COMPARISON / %s\nFirst original: %s / exposure clock %.3f s\nLater control: %s / exposure clock %.3f s\nBoth developed originals are retained. The later view matches the original scene, position (within 1.5 m), direction (within 5 degrees) and lens. Lighting and elapsed time can differ. No additional payment."),*Id,*Original->Id,Original->Clock,*Control->Id,Control->Clock));
 Changed();return true;
}

FString FS47FreeformDirector::Status()const
 {return Event.IsEmpty()?FString(TEXT("No active field incident")):FString::Printf(TEXT("%s / phase %d / %.0f s"),*Event,Stage,Age);}
bool FS47FreeformDirector::SelfTest(TArray<FString>& Lines)
{
 bool Ok=true;auto Check=[&](bool B,const TCHAR* S){Ok&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+TEXT("freeform director: ")+S);};
 // TRAIL-CAM-20261114: a trail camera's frame of the live event is a claim and nothing more; the player's own frame of it is seen.
 {
  const auto Ready=[](FS47FreeformDirector& D,const FString& ShotId)
  {
   D.Begin(nullptr);D.Event=TEXT("farm_lights");D.IncidentId=TEXT("farm_lights.n6");D.TaggedShot=ShotId;D.TaggedIncident=D.IncidentId;D.TaggedTitle=TEXT("farm lights");
   D.TaggedQuality=.1;D.bTaggedLamps=true;
  };
  FS47AlbumShot Frame;Frame.Id=TEXT("trail3@93000");Frame.Url=TEXT("data:image/jpeg;base64,AA");Frame.Clock=93000;Frame.LabStage=0;
  FS47FreeformDirector Post(nullptr);Ready(Post,Frame.Id);const FVector2D Where(120,-40);
  Post.PhotoQuiet(Frame,&Where);
  const bool bQuiet=!Post.bSeen&&!Post.bPhoto&&Post.PhotoId.IsEmpty()&&Post.FieldObservations.IsEmpty()&&Post.LastPhotoAt<=0&&!Post.bQuietPhoto
   &&Post.Claims.Num()==1&&Post.Claims[0].PhotoId==Frame.Id&&!Post.Claims[0].bPaid&&Post.Claims[0].SourceId.IsEmpty();
  FS47FreeformDirector Own(nullptr);Ready(Own,Frame.Id);Own.ActiveTime=5;Own.Photo(Frame);
  Check(bQuiet&&Own.bSeen&&Own.bPhoto&&Own.PhotoId==Frame.Id,TEXT("TRAIL-CAM: a trail camera's frame registers its claim once, unpaid, and leaves the event unseen, unphotographed and unobserved by the player"));
  // SHUTTER-QUIET-20261120: a frame too dark to make out (not lamps; this one does not even decode) is no claim and no sighting;
  // it is kept as an empty print, through a Continue, and a lit one of the same thing is a claim as before.
  if(S47PhotoOwn::LateTitle())
  {
   FS47FreeformDirector Dark(nullptr);Ready(Dark,Frame.Id);Dark.bTaggedLamps=false;Dark.ActiveTime=5;Dark.Photo(Frame);
   const bool bNoPay=Dark.Claims.IsEmpty()&&!Dark.bPhoto&&Dark.PhotoId.IsEmpty()&&Dark.TaggedShot.IsEmpty()&&Dark.LastPhotoAt<=0;
   FS47FreeformDirector Back(nullptr);Back.Begin(Dark.Save());
   Check(bNoPay&&Dark.PrintEmpty(Frame.Id)&&Dark.PrintLine(Frame.Id).IsEmpty()&&Back.PrintEmpty(Frame.Id)&&Back.Claims.IsEmpty()&&!Dark.PrintEmpty(TEXT("album1"))&&!Own.PrintEmpty(Frame.Id)&&Own.Claims.Num()==1,
    TEXT("PHOTO-OWN shutter: a frame too dark to make out is no claim and pays nothing; its print is the empty one at the bench and the counter, also after Continue; a lit frame is a claim and not empty"));
   for(int32 I=0;I<MostDark+3;++I){FS47AlbumShot More=Frame;More.Id=FString::Printf(TEXT("dark%d"),I);Dark.TaggedShot=More.Id;Dark.Photo(More);}
   Check(Dark.DarkShots.Num()==MostDark&&!Dark.PrintEmpty(Frame.Id)&&Dark.PrintEmpty(FString::Printf(TEXT("dark%d"),MostDark+2)),TEXT("PHOTO-OWN shutter: only the newest empty frames are remembered (a saved list that does not grow)"));
  }
 }
 // LOOP-R4C: close work is reachable by the frame itself (quality .25, or the flash from 15 m), also away from a field source
 {
  bool bClose=CloseShot(.25,false,-1)&&CloseShot(.6,false,80)&&CloseShot(.05,true,14.9)&&!CloseShot(.24,false,5)&&!CloseShot(.1,true,16)&&!CloseShot(.1,true,-1)&&!CloseShot(.1,false,3);
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();const int32 Before=S.Budget();
  S.EarnFieldFor(20,TEXT("photo credit"),FString(),TEXT("photo"),nullptr,-1,true);
  const int32 Near=S.Budget()-Before;
  S.EarnFieldFor(20,TEXT("photo credit"),FString(),TEXT("photo"),nullptr,-1,false);
  const int32 Plain=S.Budget()-Before-Near;
  bClose&=S.SourcesLive()&&Near==Plain+FS47FreeformSession::CloseWorkPay;
  Check(bClose,TEXT("LOOP-R4C: close work comes with a frame of quality .25 or a flash frame from 15 m, and is paid away from a field source too"));
 }
 // LOOP-R4C: lights over the land are followed by the barn within ten minutes: from two minutes when near it, at ten wherever
 {
  bool bBarn=!BarnSoundNow(60,10)&&BarnSoundNow(120,10)&&BarnSoundNow(300,BarnEarshotM)&&!BarnSoundNow(300,BarnEarshotM+1)&&!BarnSoundNow(599,-1)&&BarnSoundNow(600,-1)&&BarnSoundNow(600,5000)&&BarnLatest<=600.;
  for(double T=0;T<=600.;T+=1.)if(T>=BarnLatest&&!BarnSoundNow(T,1e6))bBarn=false;
  Check(bBarn,TEXT("LOOP-R4C: the barn is heard 2 to 10 game minutes after the lights: at once within 300 m, and at ten minutes wherever the player is"));
 }
 // LOOP-R10B: the barn heard leaves a morning trace by six when nobody went; going to it, none. Kept over a save.
 {
  const double Day=86400.,Heard=4*Day+23.5*3600.;
  bool bTrace=!BarnTraceDue(Heard,Heard+3600.,false)&&!BarnTraceDue(Heard,5*Day+5.9*3600.,false)&&BarnTraceDue(Heard,5*Day+6*3600.,false)&&!BarnTraceDue(Heard,5*Day+9*3600.,true)
   &&BarnTraceDue(5*Day+2.5*3600.,5*Day+6.01*3600.,false)&&!BarnTraceDue(-1,5*Day+6*3600.,false);
  FS47FreeformDirector W(nullptr);W.Begin(nullptr);W.BarnHeardAt=Heard;W.BarnDoorAt=FVector(-60,0,40);W.ServiceDoorDay=5;W.ServiceDoorPrev=0;
  FS47FreeformDirector WB(nullptr);WB.Begin(S47J::Read(S47J::Write(W.Save())));
  FS47FreeformDirector Old(nullptr);Old.Begin(nullptr);FS47FreeformDirector OldB(nullptr);OldB.Begin(S47J::Read(S47J::Write(Old.Save())));
  bTrace&=WB.BarnHeardAt==Heard&&WB.BarnDoorAt.Equals(W.BarnDoorAt)&&!WB.bBarnMet&&WB.ServiceDoorDay==5&&WB.ServiceDoorPrev==0&&OldB.BarnHeardAt<0&&OldB.ServiceDoorDay==0&&OldB.ServiceDoorPrev==-1;
  // what is found: the "barn" kind is kept and found by its door from the next morning
  FS47DuskOrb Orb;Orb.Begin(nullptr);Orb.LeaveFor(TEXT("barn"),FString(),FVector(-60,0,40),Heard);
  bTrace&=Orb.LeftNear(5*Day+6*3600.,FVector2D(-60,40))<0&&Orb.LeftNear(5*Day+8*3600.,FVector2D(-58,41))==0&&Orb.Left()[0].Kind==TEXT("barn");
  Check(bTrace,TEXT("LOOP-R10B: the barn heard and nobody went: a trace by its door from the next morning (by six it is laid); going there, none; kept over a save, older saves none"));
 }
 // LOOP-R10B: the service door the night left open draws the yard's visit tonight; shut again first, the draw is given back
 {
  // The real tick's order (NightThreatStep) and the real start's hook (ServiceDoorSpent, as Start calls it), on a director.
  FS47FreeformDirector D(nullptr);D.Begin(nullptr);
  const auto Tick=[&D](bool bSlot,bool bOpen){return NightThreatStep(5,bSlot,bOpen,D.ServiceDoorDay,D.ServiceDoorPrev,D.PendingThreatNight);};
  // open, drawn, the visit starts (StartPendingNightChoice: pending spent, Start: the door spent), then shut: nothing given back
  D.ServiceDoorDay=5;
  bool bDoor=Tick(false,true)==1&&D.PendingThreatNight==5&&D.ServiceDoorPrev==0;
  bDoor&=Tick(false,true)==0&&D.PendingThreatNight==5;
  D.PendingThreatNight=0;D.ServiceDoorSpent();
  bDoor&=Tick(false,false)==0&&D.PendingThreatNight==0&&D.ServiceDoorDay==0;
  // open, drawn, shut before it starts: given back
  D.ServiceDoorDay=5;D.ServiceDoorPrev=-1;D.PendingThreatNight=0;
  bDoor&=Tick(false,true)==1&&Tick(false,false)==-1&&D.PendingThreatNight==0&&D.ServiceDoorPrev==-1&&D.ServiceDoorDay==0;
  // open, drawn while the danger slot is open too, shut before it starts: the slot's own draw stands
  D.ServiceDoorDay=5;D.ServiceDoorPrev=-1;D.PendingThreatNight=0;
  bDoor&=Tick(true,true)==1&&D.PendingThreatNight==5&&Tick(true,false)==-1&&D.PendingThreatNight==5;
  // drawn by the night itself first: the door adds nothing, and shutting it takes nothing away
  D.ServiceDoorDay=5;D.ServiceDoorPrev=-1;D.PendingThreatNight=5;
  bDoor&=Tick(false,true)==0&&D.PendingThreatNight==5&&Tick(false,false)==0&&D.PendingThreatNight==5&&D.ServiceDoorDay==0;
  // yesterday's door is spent
  int32 DoorDay=4,Prev=0,Pending=4;
  bDoor&=ServiceDoorDraw(5,true,DoorDay,Prev,Pending)==0&&DoorDay==0&&Prev==-1;
  Check(bDoor,TEXT("LOOP-R10B: service door left open: tonight's yard visit is drawn; shut before it comes, given back (the danger slot's own draw stands); once it has come, nothing given back"));
 }
 {
  const FVector Pivot(20.,30.,700.);
  const FBox Mesh(FVector(-600.,-599.,-221.),FVector(600.,599.,221.));
  const FBox Lower=LowerHull(Mesh,Pivot,100.);
  Check(Lower.IsValid&&Lower.Min.Z==479.&&Lower.Max.Z==700.
    &&FMath::IsNearlyEqual(FVector::Dist2D(Pivot,Lower.Max),599.,.001)
    &&!LowerHull(Mesh,Pivot,479.).IsValid&&!LowerHull(FBox(ForceInit),Pivot,100.).IsValid,
    TEXT("only an observer below the hull meters its inscribed lower half"));
  constexpr int32 W=100,H=100;const FBox2D Region(FVector2D(.4,.4),FVector2D(.6,.6));
  TArray<FColor> P;P.Init(FColor(3,3,3),W*H);
  for(int32 Y=40;Y<60;++Y)for(int32 X=40;X<60;++X)P[Y*W+X]=FColor(100,100,100);
  Check(SubjectMean(P,W,H,Region)>=15,TEXT("illuminated subject qualifies against dark night background"));
  P.Init(FColor(180,180,180),W*H);for(int32 Y=40;Y<60;++Y)for(int32 X=40;X<60;++X)P[Y*W+X]=FColor(3,3,3);
  Check(SubjectMean(P,W,H,Region)<15,TEXT("bright surroundings do not qualify an unlit subject"));
  P.Init(FColor(180,180,180),W*H);for(int32 Y=45;Y<55;++Y)for(int32 X=45;X<55;++X)P[Y*W+X]=FColor(3,3,3);
  Check(SubjectMean(P,W,H,Region)<15,TEXT("bright margins inside component bounds cannot mask a dark subject centre"));
  Check(SubjectMean(P,W,H,FBox2D(ForceInit))<0&&SubjectMean(P,W,H,FBox2D(FVector2D(.5,.5),FVector2D(.501,.501)))<0,TEXT("missing or subpixel subject region cannot qualify"));
 }
 {
  // FELT-WEEK1-20261114: the lights tip never lands on the night watch's half hour; it waits to 02:20, or the next night.
  const double Watch=25.5,Sug=26.;
  Check(HoldLightsForWatch(25.,Watch,Sug)>=26.33&&HoldLightsForWatch(25.,Watch,Sug)<=LightsLatest&&HoldLightsForWatch(26.1,Watch,Sug)>=26.33,
   TEXT("FELT-WEEK1: a lights tip at 01:00 or 02:06 with the night watch up at 01:30 waits until 02:20"));
  Check(HoldLightsForWatch(24.5,Watch,Sug)==24.5&&HoldLightsForWatch(22.,Watch,Sug)==22.&&HoldLightsForWatch(26.4,Watch,Sug)==26.4,
   TEXT("FELT-WEEK1: a tip at 00:30, 22:00 or after the watch keeps its own hour"));
  Check(HoldLightsForWatch(26.,25.75,26.25)==LightsLatest&&HoldLightsForWatch(26.,25.75,26.4)<0,
   TEXT("FELT-WEEK1: a late watch holds the tip to its latest hour, 02:30; past that it comes the next night"));
 }
 Check(Catalog().Num()==22+S47SmallHints::Ids().Num()&&Definition(TEXT("roomlight_return"))&&Definition(TEXT("farm_lights"))&&Definition(TEXT("town_lights")),TEXT("authored catalogue, action-bound room light and two physical service-site encounters are embedded in runtime"));TSet<FString> Ids;
 for(const auto& D:Catalog()){Check(!Ids.Contains(D.Id)&&!D.Finding.IsEmpty()&&D.Day>=1&&D.Duration>0,TEXT("event ID, finding and finite duration"));Ids.Add(D.Id);}
 FS47FreeformDirector D(nullptr);D.Begin(nullptr);auto Saved=D.Save();FS47FreeformDirector R(nullptr);R.Begin(Saved);
 Check(S47J::Write(Saved)==S47J::Write(R.Save()),TEXT("idle director seed, budgets and schedule round-trip without reroll"));
 {
  // Critic round 5: the rhythm's danger slot and the peek, taken on night 12, come back with a load; an older save, or a new game, has neither.
  FS47FreeformDirector Took(nullptr);Took.Begin(Saved);Took.SlotNight=12;Took.PeekNight=12;
  FS47FreeformDirector Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Took.Save())));
  FS47FreeformDirector Before(nullptr);Before.Begin(Saved);
  Check(Back.SlotNight==12&&Back.PeekNight==12&&Before.SlotNight==0&&Before.PeekNight==0&&!S47J::Write(Saved).Contains(TEXT("slotNight")),TEXT("the night's danger slot and the peek survive a load, and a save from before has neither"));
 }
 {
  // LOOP-1-20261109: one pointing-out a night (the bearing slip), held over a Continue; the next night has its own. The tiers: what
  // is only a hint may be pointed at in the evening, a full meeting's place not before two.
  FS47FreeformDirector Point(nullptr);Point.Begin(Saved);
  const bool bFirst=Point.PointOutLimit()==1&&Point.MayPointOut(4);Point.NotePointOut(4);
  FS47FreeformDirector Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Point.Save())));
  const double Evening=3*86400.+21*3600.,Late=4*86400.+3*3600.;
  Check(bFirst&&!Point.MayPointOut(4)&&!Back.MayPointOut(4)&&Back.MayPointOut(5)&&!S47J::Write(Saved).Contains(TEXT("pointNight"))
   &&TierAllowsAt(ES47Allowed::Hint,Evening,4)&&!TierAllowsAt(ES47Allowed::Full,Evening,4)&&!TierAllowsAt(ES47Allowed::Glimpse,Evening,4)&&TierAllowsAt(ES47Allowed::Full,Late,4)&&!Point.MayPointAt(TEXT("no_such_event"),Evening,4)
   &&Point.MayPointAt(TEXT("no_such_event"),4*86400.+.5*3600.,4)&&!TierAllowsAt(ES47Allowed::Full,4*86400.+.5*3600.,4),
   TEXT("at most one pointing-out a night, kept over a Continue and new the next night; before midnight only a hint may be pointed at, a full meeting's place out on the land from midnight in the first week (DARK-OUT-20261117)"));
 }
 {
  // LOOP-4-20261109: the array's burst and a landing the array logs take the night's one pointing-out too (FS47Happenings::
  // TakePointOut): after a bearing slip the burst does not point; a burst first leaves no slip that night; the next night has its own.
  FS47FreeformDirector Night(nullptr);Night.Begin(Saved);
  Night.NotePointOut(7);
  const bool bAfterSlip=!FS47Happenings::TakePointOut(&Night,7);
  const bool bBurst=FS47Happenings::TakePointOut(&Night,8)&&!Night.MayPointOut(8)&&!FS47Happenings::TakePointOut(&Night,8);
  Check(bAfterSlip&&bBurst&&FS47Happenings::TakePointOut(&Night,9)&&FS47Happenings::TakePointOut(nullptr,9),TEXT("the array's burst and a logged landing count against the night's one pointing-out, as the bearing slip does"));
 }
 {
  // D45-20261110 (D45-26): the first evening's appointment. On the first night from 19:00 until the night's first visit has come (or
  // its window has gone); never before 19:00, never on another night, never once a visit has been; plain words, no Story.
  const double Visit=21.25*3600.;
  const FString Line=EveningLightsAt(19*3600.,0,Visit);
  Check(!Line.IsEmpty()&&Line.Contains(TEXT("around nine"))&&!EveningLightsAt(21.5*3600.,0,Visit).IsEmpty()&&EveningLightsAt(18.9*3600.,0,Visit).IsEmpty()&&EveningLightsAt(22.3*3600.,0,Visit).IsEmpty()
   &&EveningLightsAt(20*3600.,1,Visit).IsEmpty()&&EveningLightsAt(86400.+20*3600.,0,86400.+Visit).IsEmpty()&&EveningLightsAt(20*3600.,0,-1).IsEmpty()&&S47Script::LintText(Line).IsEmpty()&&!Line.Contains(TEXT("47")),
   TEXT("the first evening's note says the lights come over the dishes around nine, from 19:00 until the first visit, and only then"));
 }
 {
  // PT-FEEDER-20261109 (d37: lights at the feeder at 03:22, the big night at 03:35, the site's visit refused for the big night's slot):
  // the big night and the lights' report never share a night. Planned for night 2: night 2 is its own before it comes and after,
  // nights 1 and 3 are not; slept through or come on 3, that night. A report is the night's one pointing-out: not after a slip.
  using H=FS47Happenings;
  const bool bOwns=H::BigOwnsNight(2,2,0,true)&&!H::BigOwnsNight(1,2,0,true)&&!H::BigOwnsNight(3,2,0,true)&&H::BigOwnsNight(2,2,2,true)&&!H::BigOwnsNight(3,2,2,true)
   &&H::BigOwnsNight(3,2,3,true)&&!H::BigOwnsNight(2,2,0,false)&&!H::BigOwnsNight(2,2,-1,true)&&!H::BigOwnsNight(0,0,0,true);
  bool bApart=true;
  for(const TCHAR* L:{TEXT("town_lights"),TEXT("farm_lights")})for(const bool bPoint:{true,false})bApart&=!LightsMayCome(L,true,bPoint);
  FS47FreeformDirector Rep(nullptr);Rep.Begin(Saved);
  const bool bFree=LightsMayCome(TEXT("town_lights"),false,Rep.MayPointOut(5));Rep.NotePointOut(5);
  const bool bSpent=!LightsMayCome(TEXT("town_lights"),false,Rep.MayPointOut(5))&&LightsMayCome(TEXT("farm_lights"),false,Rep.MayPointOut(5))&&LightsMayCome(TEXT("town_lights"),false,Rep.MayPointOut(6));
  Check(bOwns&&bApart&&bFree&&bSpent,TEXT("the big night and the lights' report never overlap: the big night owns its night, before and after it comes, and a report is the night's one pointing-out"));
  Check(FeederMayFail(false)&&!FeederMayFail(true),TEXT("FEEDER-LEAD-20261110: no feeder fault starts on a night with a lead drawn or owned by the big night"));
 }
 auto Active=S47J::Clone(Saved);S47J::Set(Active,TEXT("event"),TEXT("extra_pulse"));S47J::Set(Active,TEXT("age"),12.5);S47J::Set(Active,TEXT("controlled"),true);R.Begin(Active);
 Check(R.ActiveEvent()==TEXT("extra_pulse")&&R.EventAge()==12.5&&R.Busy(),TEXT("pending incident restores its selected identity, control and phase"));
 {
  using EStage=FS47FreeformSession::EJobStage;
  TArray<FS47FreeformSession::FJob> Cards;Cards.SetNum(2);
  Cards[0].Stage=EStage::Recorded;Cards[1].Stage=EStage::Pointed;
  for(const TCHAR* Fault:{TEXT("s03_failure"),TEXT("feeder_fault")})
  {
   const bool bBefore=!RecordingHoldsFault(Fault,false,false,Cards);
   auto Pending=S47J::Clone(Active);S47J::Set(Pending,TEXT("event"),Fault);S47J::Set(Pending,TEXT("age"),0.);
   S47J::Set(Pending,TEXT("effectsApplied"),false);S47J::Set(Pending,TEXT("forced"),false);
   R.Begin(S47J::Read(S47J::Write(Pending)));
   Cards[1].Stage=EStage::Integrating;
   const bool bHeld=R.Event==Fault&&R.bChoiceStored&&!R.bApplied&&RecordingHoldsFault(R.Event,R.bForcedEvent,R.bEffectsApplied,Cards);
   const bool bExceptions=!RecordingHoldsFault(Fault,true,false,Cards)&&!RecordingHoldsFault(Fault,false,true,Cards)
    &&!RecordingHoldsFault(TEXT("roof_steps"),false,false,Cards);
   Cards[1].Stage=EStage::Chart;
   Check(bBefore&&bHeld&&bExceptions&&!RecordingHoldsFault(Fault,false,false,Cards),
    FCString::Strcmp(Fault,TEXT("s03_failure"))==0?TEXT("pending S-03 waits for acquisition after selection and Continue"):TEXT("pending feeder waits for acquisition after selection and Continue"));
  }
 }
 auto Applied=S47J::Clone(Active);S47J::Set(Applied,TEXT("event"),TEXT("feeder_fault"));S47J::Set(Applied,TEXT("effectsApplied"),true);R.Begin(Applied);
 Check(S47J::Bool(R.Save(),TEXT("effectsApplied"))&&R.EventId()==TEXT("feeder_fault"),TEXT("saved applied hardware incident keeps its consumed-effect fact across presentation restore"));
 Applied->RemoveField(TEXT("effectsApplied"));R.Begin(Applied);
 Check(S47J::Bool(R.Save(),TEXT("effectsApplied")),TEXT("older elapsed v1 incident is treated as already applied instead of retriggering hardware"));
 auto Future=S47J::New();S47J::Set(Future,TEXT("v"),2);R.Begin(Future);Check(!R.Busy(),TEXT("unknown revision never starts an invented event"));
 auto Light=S47J::Clone(Saved);auto LightState=S47J::New();
 S47J::Set(LightState,TEXT("room"),TEXT("control"));S47J::Set(LightState,TEXT("serial"),7);S47J::Set(LightState,TEXT("age"),84.5);S47J::Set(LightState,TEXT("offClock"),40000.);S47J::Set(LightState,TEXT("onClock"),42000.);S47J::Set(LightState,TEXT("left"),true);S47J::Set(LightState,TEXT("applied"),true);S47J::Set(LightState,TEXT("inspected"),false);S47J::Set(Light,TEXT("reactiveLight"),LightState);S47J::Set(Light,TEXT("event"),TEXT("roomlight_return"));S47J::Set(Light,TEXT("effectsApplied"),true);
 R.Begin(S47J::Read(S47J::Write(Light)));
 Check(R.ReactiveRoom==TEXT("control")&&R.ReactiveSerial==7&&R.ReactiveAge==84.5&&R.bReactiveLeft&&R.bReactiveApplied&&!R.bReactiveInspected&&R.bEffectsApplied,TEXT("Reactive light candidate, actual input identity, departure, age and applied-once effect survive JSON Continue"));
 auto RestoredLight=S47J::Read(S47J::Write(R.Save()));FS47FreeformDirector LightCopy(nullptr);LightCopy.Begin(RestoredLight);
 Check(LightCopy.ReactiveOffClock==40000&&LightCopy.ReactiveOnClock==42000&&LightCopy.bReactiveApplied&&!LightCopy.ReactiveReady(),TEXT("Applied light restore retains original clocks and cannot rearm or fabricate a live player action"));
 LightCopy.RoomLightInput(TEXT("records"),8,true);Check(LightCopy.ReactiveSerial==7,TEXT("A missing Freeform world cannot manufacture a manual OFF candidate"));
 R.Begin(Saved);Check(R.ReactiveRoom.IsEmpty()&&!R.bReactiveApplied,TEXT("Legacy Director save does not infer an incident from a room preference"));
 FS47FreeformDirector Schedule(nullptr);Schedule.Begin(nullptr);
 Check(!Schedule.RollNightChoice(1,2,1.f,Schedule.ThreatRollDay,Schedule.PendingThreatNight)&&Schedule.ThreatRollDay==0,TEXT("The first night cannot consume a future threat roll"));
 Schedule.RollNightChoice(2,2,1.f,Schedule.ThreatRollDay,Schedule.PendingThreatNight);const int32 ChosenSeed=Schedule.Random.GetCurrentSeed();
 Check(Schedule.PendingThreatNight==2&&!Schedule.StartPendingNightChoice(TEXT("service_presence"),2,Schedule.PendingThreatNight)&&Schedule.PendingThreatNight==2,TEXT("A chosen threat waits when a live eligible location is unavailable instead of losing its outcome"));
 FS47FreeformDirector PendingCopy(nullptr);PendingCopy.Begin(S47J::Read(S47J::Write(Schedule.Save())));
 Check(PendingCopy.PendingThreatNight==2&&!PendingCopy.RollNightChoice(2,2,0.f,PendingCopy.ThreatRollDay,PendingCopy.PendingThreatNight)&&PendingCopy.Random.GetCurrentSeed()==ChosenSeed&&PendingCopy.PendingThreatNight==2,TEXT("Continue and repeated scheduler attempts preserve the selected night outcome without another random draw"));
 Check(PendingCopy.ExpireNightChoices(2,false)&&PendingCopy.PendingThreatNight==0&&!PendingCopy.RollNightChoice(2,2,1.f,PendingCopy.ThreatRollDay,PendingCopy.PendingThreatNight)&&PendingCopy.Random.GetCurrentSeed()==ChosenSeed,TEXT("Sunrise discards an unstarted threat without rerolling the spent night"));
 Schedule.RollNightChoice(3,2,0.f,Schedule.ThreatRollDay,Schedule.PendingThreatNight);const int32 QuietSeed=Schedule.Random.GetCurrentSeed();
 Check(Schedule.PendingThreatNight==0&&!Schedule.RollNightChoice(3,2,1.f,Schedule.ThreatRollDay,Schedule.PendingThreatNight)&&Schedule.Random.GetCurrentSeed()==QuietSeed,TEXT("A quiet-night result stays quiet across retries rather than becoming a guaranteed encounter"));
 Schedule.RollNightChoice(4,4,1.f,Schedule.MajorRollDay,Schedule.PendingMajorNight);
 PendingCopy.Begin(S47J::Read(S47J::Write(Schedule.Save())));
 Check(PendingCopy.PendingMajorNight==4&&PendingCopy.ExpireNightChoices(5,true)&&PendingCopy.PendingMajorNight==0,TEXT("Major-event choices serialize independently and never accumulate across later nights"));
 auto OldSchedule=Schedule.Save();OldSchedule->RemoveField(TEXT("pendingThreatNight"));OldSchedule->RemoveField(TEXT("pendingMajorNight"));
 PendingCopy.Begin(OldSchedule);const int32 LegacySeed=PendingCopy.Random.GetCurrentSeed();
 Check(PendingCopy.PendingThreatNight==0&&PendingCopy.PendingMajorNight==0&&!PendingCopy.RollNightChoice(4,4,1.f,PendingCopy.MajorRollDay,PendingCopy.PendingMajorNight)&&PendingCopy.Random.GetCurrentSeed()==LegacySeed,TEXT("A spent legacy roll is retained without inventing or rerolling its unknown outcome"));
 Check(!S47J::Obj(Saved,TEXT("mystery")),TEXT("An idle director writes nothing for the night's mystery"));
 FS47FreeformDirector MysteryModel(nullptr);MysteryModel.Begin(nullptr);MysteryModel.RollNightChoice(2,2,1.f,MysteryModel.MysteryRollDay,MysteryModel.PendingMysteryNight);
 MysteryModel.MysteryAfter=23.5;MysteryModel.MysterySeen=1;MysteryModel.MysteryClue=1;MysteryModel.MysteryAge=2.5;MysteryModel.MysteryClearAt=200000;
 FS47FreeformDirector MysteryCopy(nullptr);MysteryCopy.Begin(S47J::Read(S47J::Write(MysteryModel.Save())));
 Check(MysteryCopy.MysteryRollDay==2&&MysteryCopy.PendingMysteryNight==2&&MysteryCopy.MysteryAfter==23.5&&MysteryCopy.MysterySeen==1&&MysteryCopy.MysteryNoticeClue()==1&&MysteryCopy.MysteryNoticeAge()==2.5&&MysteryCopy.MysteryTrailOpen(),TEXT("The night's mystery, its hour, what has been seen and a notice under way survive Continue"));
 {const TArray<TPair<FString,bool>> Rows=MysteryCopy.MysteryTrailRows();
  Check(Rows.Num()==2&&Rows[0].Key.Contains(TEXT("remote feeder"))&&!Rows[0].Value&&Rows[1].Value&&MysteryCopy.MysteryTrailHint()==Rows[0].Key,TEXT("PT-NOTEBOOK: the trail's rows: the chart seen is ticked off, the feeder still open"));
  FS47FreeformDirector Both(nullptr);Both.Begin(nullptr);Both.MysterySeen=3;Both.MysteryClearAt=200000;
  Check(Both.MysteryTrailRows().Num()==2&&Both.MysteryTrailRows()[0].Value&&Both.MysteryTrailRows()[1].Value&&Both.MysteryTrailHint().IsEmpty(),TEXT("PT-NOTEBOOK: the feeder visited stays on the note ticked off until the trail clears, not gone"));
  Both.MysteryClearAt=0;Check(Both.MysteryTrailRows().IsEmpty(),TEXT("PT-NOTEBOOK: the trail's rows go with the trail at noon"));}
 Check(MysteryCopy.ExpireNightChoices(2,false)&&MysteryCopy.PendingMysteryNight==0&&MysteryCopy.MysteryTrailOpen()&&MysteryCopy.MysteryRollDay==2,TEXT("Morning ends a drawn mystery not yet met, and does not touch a trail already found"));
 MysteryCopy.Begin(Saved);Check(MysteryCopy.MysteryRollDay==0&&MysteryCopy.MysteryNoticeClue()==-1&&!MysteryCopy.MysteryTrailOpen(),TEXT("A save from before the mystery has it still to come"));
 FS47FreeformDirector Photos(nullptr);Photos.Begin(nullptr);Photos.IncidentSerial=7;Photos.IncidentId=TEXT("observer.day3.7");
 FPhotoClaim Claim;Claim.Id=Photos.IncidentId;Claim.PhotoId=TEXT("album7");Claim.Title=TEXT("observer");Claim.Quality=.18;Photos.Claims.Add(Claim);
 FS47FreeformDirector PhotoCopy(nullptr);PhotoCopy.Begin(S47J::Read(S47J::Write(Photos.Save())));
 Check(PhotoCopy.Claims.Num()==1&&!PhotoCopy.Claims[0].bPaid&&PhotoCopy.Claims[0].Reward==20&&PhotoCopy.IncidentSerial==7,TEXT("Unregistered photo evidence retains identity, quality and fixed credit after incident and Continue"));
 PhotoCopy.Claims[0].bPaid=true;Photos.Begin(PhotoCopy.Save());
 Check(Photos.Claims.Num()==1&&Photos.Claims[0].bPaid&&!Photos.RegisterPhotoClaim(Claim.Id),TEXT("Paid photographic incident persists and cannot be registered without physical powered OPS"));
 auto Duplicate=PhotoCopy.Save();auto Entries=S47J::Arr(Duplicate,TEXT("photoClaims"));const auto DuplicateEntry=Entries[0];Entries.Add(DuplicateEntry);Duplicate->SetArrayField(TEXT("photoClaims"),Entries);Photos.Begin(Duplicate);
 Check(Photos.Claims.Num()==1&&Photos.Claims[0].bPaid,TEXT("Duplicate serialized photo incident cannot create a second claim"));
 auto LegacyPhoto=S47J::Clone(Active);LegacyPhoto->RemoveField(TEXT("incidentId"));LegacyPhoto->RemoveField(TEXT("photoClaims"));Photos.Begin(LegacyPhoto);const FString LegacyIncident=Photos.IncidentId;Photos.Begin(Photos.Save());
 Check(Photos.Claims.IsEmpty()&&!LegacyIncident.IsEmpty()&&Photos.IncidentId==LegacyIncident,TEXT("Legacy active incident gets stable identity without inventing paid photographs"));

 // D48-20261110: the table of what is photographed -> what it pays. Pure: not native image or render qualification.
 {
  const TCHAR* const Strange[]={TEXT("glimpse_nordic"),TEXT("glimpse_cosmic"),TEXT("glimpse_tall"),TEXT("glimpse_shadow"),TEXT("glimpse_crawler"),TEXT("shade"),TEXT("carcass"),TEXT("deadcow"),TEXT("deadcow_angus"),TEXT("deadcow_charolais"),
   TEXT("ring"),TEXT("embers"),TEXT("roadtracks_low"),TEXT("roadtracks_tall"),TEXT("bigglow_column"),TEXT("bigglow_fall"),TEXT("bigglow_rise"),TEXT("bigmark_column"),TEXT("bigmark_fall"),TEXT("bigmark_rise"),
   TEXT("glimpse_quarouble"),TEXT("glimpse_pascagoula"),TEXT("glimpse_kelly"),TEXT("glimpse_flatwoods"),TEXT("glimpse_petare")}; // (SCEN-DOSSIER-JN-20261122: the Tripo figures too)
  bool bAllPay=true;for(const TCHAR* K:Strange){const FString G=StrangeGroupOf(K);bAllPay&=!G.IsEmpty()&&StrangeBase(G)>0&&PhotoReward(TEXT("strange.")+G+TEXT(".n1"),.1)>0;}
  Check(bAllPay,TEXT("D48: every strange prop kind (figures, dead cow, ring, prints, the big night) maps to a group that pays when photographed"));
  {
   // SCEN-DOSSIER-JN-20261122: each Tripo figure's photograph claims its own creature (s47.dossier.Later 0: the small ones' or the tall
   // figure's group, as before), a figure for the flash, paying what its old group paid
   bool bOwn=true;TSet<int32> Kinds;
   for(const S47Tripo5::FModel& Mo:S47Tripo5::Models())
   {
    const FString G=StrangeGroupOf(FString(TEXT("glimpse_"))+Mo.Id);
    const S47Dossier::EKind Kind=S47Dossier::KindOfGroup(G);
    bOwn&=G==(S47Dossier::LaterOwn()?Mo.Group:Mo.Before)&&FigureClaim(TEXT("strange.")+G+TEXT(".n33"))&&StrangeBase(Mo.Group)==StrangeBase(Mo.Before)&&FigureClaim(FString(TEXT("strange."))+Mo.Group+TEXT(".n33"));
    if(S47Dossier::LaterOwn())bOwn&=S47Dossier::Later(Kind);else bOwn&=Kind==S47Dossier::EKind::Small||Kind==S47Dossier::EKind::Tall;
    Kinds.Add(int32(Kind));
   }
   bOwn&=Kinds.Num()==(S47Dossier::LaterOwn()?5:2)&&StrangeTitleOf(TEXT("visor"))!=StrangeTitleOf(TEXT("roswell"));
   Check(bOwn,TEXT("SCEN-DOSSIER-JN: each Tripo figure's photograph is claimed as its own creature (the one with the visor no longer under the small ones' group), a figure, at its old pay"));
  }
  const TCHAR* const Ordinary[]={TEXT("devil"),TEXT("rabbits"),TEXT("cattle"),TEXT("tracks"),TEXT("hitcher"),TEXT("pickup"),TEXT("rv"),TEXT("truck"),TEXT("darkcar"),TEXT("hairy"),TEXT("singer"),TEXT("zet"),TEXT("window"),TEXT("litwin"),TEXT("balloon"),TEXT("")};
  bool bNonePay=true;for(const TCHAR* K:Ordinary){const FString G=StrangeGroupOf(K);bNonePay&=G.IsEmpty()&&PhotoReward(TEXT("strange.")+G+TEXT(".n1"),.5)==0;}
  Check(bNonePay&&PhotoReward(TEXT("strange.balloon.n2"),.5)==0&&PhotoReward(TEXT("strange.dust_devil.n2"),.5)==0,TEXT("D48: dust devil, animals, cars, people, humour, lit windows and the balloon pay nothing"));
  const TCHAR* const Groups[]={TEXT("sky"),TEXT("marks"),TEXT("prints"),TEXT("scorch"),TEXT("cattle"),TEXT("bigmark"),TEXT("bigglow"),TEXT("shade"),TEXT("shadow"),TEXT("tallfigure"),TEXT("crawler"),TEXT("nordic"),TEXT("cosmic"),TEXT("roswell"),TEXT("pale"),TEXT("tall"),TEXT("aftermath"),TEXT("cowlift"),
   TEXT("visor"),TEXT("claws"),TEXT("siege"),TEXT("redmist"),TEXT("haul")};
  bool bScale=true;for(const TCHAR* G:Groups)
  {
   const FString Id=FString(TEXT("strange."))+G+TEXT(".n4");const int32 Base=StrangeBase(G),Low=PhotoReward(Id,.03),High=PhotoReward(Id,.4);
   bScale&=Base>0&&Low>=FMath::RoundToInt(Base*.6)-1&&Low<High&&High==FMath::RoundToInt(Base*1.25)&&High<=44;
  }
  Check(bScale,TEXT("D48: every group pays 0.6 to 1.25 of its base by quality (just legible to large in frame)"));
  Check(StrangeBase(TEXT("tall"))>=StrangeBase(TEXT("pale"))&&StrangeBase(TEXT("pale"))>StrangeBase(TEXT("roswell"))&&StrangeBase(TEXT("roswell"))>StrangeBase(TEXT("shade"))&&StrangeBase(TEXT("shade"))>StrangeBase(TEXT("sky"))&&StrangeBase(TEXT("bigglow"))>=StrangeBase(TEXT("tall")),TEXT("D48: the rarer and stranger, the more it pays: lights in the sky least, then a figure, the small grey, the pale and the tall one, the big night most"));
  Check(PhotoReward(TEXT("observer.day3.7"),.03)==20&&PhotoReward(TEXT("dusk_orb.n2"),.9)==20&&PhotoReward(TEXT("strange.tall.n1"),std::numeric_limits<double>::quiet_NaN())==0,TEXT("D48: the Director's own incidents still pay their fixed 20; a strange claim with no usable quality pays nothing"));
  FS47FreeformDirector Wonder(nullptr);Wonder.Begin(nullptr);
  FPhotoClaim A;A.Id=TEXT("strange.tall.n2");A.PhotoId=TEXT("album9");A.Title=TEXT("tall visitor");A.Quality=.2;Wonder.Claims.Add(A);
  FS47FreeformDirector StrangeCopy(nullptr);StrangeCopy.Begin(S47J::Read(S47J::Write(Wonder.Save())));
  Check(StrangeCopy.Claims.Num()==1&&StrangeCopy.Claims[0].Reward==PhotoReward(A.Id,.2)&&StrangeCopy.Claims[0].Reward>StrangeCopy.PhotoReward(TEXT("strange.roswell.n2"),.2),TEXT("D48: a strange claim's pay follows its quality after Continue without a new save field; one claim a group a night keeps its id"));
  // EVIDENCE-DOSSIER-20261113 (Tom): no photograph's title says what the thing is; a claim an older save titled that way reads by its look.
  {
   bool bNeutralTitles=true;FString NamingTitle;
   for(const TCHAR* GroupId:{TEXT("roswell"),TEXT("pale"),TEXT("tall"),TEXT("nordic"),TEXT("cosmic"),TEXT("tallfigure"),TEXT("shadow"),TEXT("crawler"),TEXT("shade"),TEXT("cattle"),TEXT("scorch"),TEXT("prints"),TEXT("cowlift"),TEXT("bigglow"),TEXT("bigmark"),
    TEXT("visor"),TEXT("claws"),TEXT("siege"),TEXT("redmist"),TEXT("haul")})
   {
    const FString TitleNow=StrangeTitleOf(GroupId);
    if(TitleNow.IsEmpty()||TitleNow==GroupId||S47Marginalia::NamesKind(TitleNow)||!S47Script::LintText(TitleNow).IsEmpty()||TitleNow.ToLower().Contains(TEXT("grey"))||TitleNow.ToLower().Contains(TEXT("roswell"))){bNeutralTitles=false;NamingTitle=TitleNow;}
   }
   for(const TCHAR* OldTitle:{TEXT("grey visitor"),TEXT("pale visitor"),TEXT("tall visitor"),TEXT("Nordic figure"),TEXT("Cosmic figure"),TEXT("low crawler")})bNeutralTitles&=S47Marginalia::NamesKind(OldTitle);
   Check(bNeutralTitles&&StrangeCopy.Claims.Num()==1&&StrangeCopy.Claims[0].Title==TEXT("tall figure")&&StrangeTitleOf(TEXT("roswell"))==TEXT("small figure")&&StrangeTitleOf(TEXT("nordic"))==TEXT("still figure"),
    TEXT("EVIDENCE-DOSSIER: a photograph is titled by what it looked like, never by what it is, and an older save's claim is renamed when read"));
   if(!NamingTitle.IsEmpty())Lines.Add(TEXT("     ")+NamingTitle);
  }
  // ENLARGE-20261108 (-> M3, 13 Nov): a pale one 1.2% of the frame high in the upper right of the frame: too small for the print.
  {
   const TArray<TPair<FString,FVector2D>> Small={{FString::Printf(TEXT("%s%d:strange.pale.n3"),SmallPrefix,120),FVector2D(.82,.2)}};
   double Sz=0;FVector2D In;
   Check(EnlargedSubject(Small,5/6.,1/6.,2,Sz,In).IsEmpty(),TEXT("ENLARGE: at 2x a thing 1.2% of the frame is still too small to make out (2.4%)"));
   const FString Got=EnlargedSubject(Small,5/6.,1/6.,4,Sz,In);
   Check(Got==TEXT("strange.pale.n3")&&FMath::IsNearlyEqual(Sz,.048,1e-6)&&In.X>.08&&In.X<.92&&In.Y>.08&&In.Y<.92,TEXT("ENLARGE: at 4x its part of the frame shows it legible, at four times its size, inside the enlargement"));
   Check(EnlargedSubject(Small,1/6.,5/6.,4,Sz,In).IsEmpty()&&EnlargedSubject(Small,.5,.5,4,Sz,In).IsEmpty(),TEXT("ENLARGE: another part of the frame does not show it"));
   const TArray<TPair<FString,FVector2D>> Junk={{FString(SmallPrefix)+TEXT("x"),FVector2D(.82,.2)},{FString(SmallPrefix)+TEXT("40:"),FVector2D(.82,.2)},{FString(SmallPrefix)+TEXT("10:strange.pale.n3"),FVector2D(.82,.2)},{TEXT("freeform:strange.pale.n3"),FVector2D(.82,.2)}};
   Check(EnlargedSubject(Junk,5/6.,1/6.,4,Sz,In).IsEmpty(),TEXT("ENLARGE: a broken, empty or too-tiny mark, or a legible claim, makes nothing of an enlargement"));
   FS47FreeformDirector Lab(nullptr);Lab.Begin(nullptr);
   Lab.ClaimEnlargement(TEXT("strange.pale.n3"),TEXT("enl7@9000"),.048);
   FS47FreeformDirector LabCopy(nullptr);LabCopy.Begin(S47J::Read(S47J::Write(Lab.Save())));
   Check(LabCopy.Claims.Num()==1&&LabCopy.Claims[0].PhotoId==TEXT("enl7@9000")&&LabCopy.Claims[0].Title==TEXT("low shape on the ground")&&!LabCopy.Claims[0].bPaid&&LabCopy.Claims[0].Reward==PhotoReward(TEXT("strange.pale.n3"),.048),TEXT("ENLARGE: the enlargement is the claim's photograph, due at OPS, and survives a Continue"));
   Lab.Claims[0].bPaid=true;Lab.ClaimEnlargement(TEXT("strange.pale.n3"),TEXT("enl8@9000"),.09);
   Check(Lab.Claims.Num()==1&&Lab.Claims[0].PhotoId==TEXT("enl7@9000"),TEXT("ENLARGE: a claim already paid is not paid again for a new enlargement"));
   // DEVELOP-FINDS-20261117: the developing finds it on the frame itself, at the enlarger's best, and the frame is its photograph.
   {
    const FString PaleKey=TEXT("freeform:strange.pale.n3");
    auto HasKey=[&PaleKey](const FS47AlbumShot& S){return S.Targets.ContainsByPredicate([&PaleKey](const TPair<FString,FVector2D>& T){return T.Key==PaleKey;});};
    FS47AlbumShot Frame;Frame.Id=TEXT("shot5@9000");Frame.LabStage=3;Frame.Targets=Small;
    double PSz=0;FVector2D Mid,OnFrame;int32 Pow=0;
    const FString Found=PrintedSubject(Frame.Targets,PSz,Mid,Pow,OnFrame);
    FS47FreeformDirector Bench(nullptr);Bench.Begin(nullptr);
    const bool bFirst=!Found.IsEmpty()&&Bench.PrintFind(Frame,Found,PSz,OnFrame);
    const bool bOnce=!Bench.PrintFind(Frame,Found,PSz,OnFrame)&&Bench.Claims.Num()==1&&Frame.Targets.Num()==2;
    Check(Found==TEXT("strange.pale.n3")&&Pow==4&&FMath::IsNearlyEqual(PSz,.048,1e-6)&&OnFrame.Equals(FVector2D(.82,.2),1e-9)&&bFirst&&bOnce&&HasKey(Frame)&&Frame.HasSeenTarget()
     &&Bench.Claims[0].PhotoId==Frame.Id&&!Bench.Claims[0].bPaid&&Bench.Claims[0].Reward==PhotoReward(Found,.048),
     TEXT("DEVELOP-FINDS: a frame with a small subject comes out of the developing with it registered on the frame, its claim due once, at the enlargement's pay"));
    FS47AlbumShot Bare;Bare.Id=TEXT("shot6@9100");Bare.LabStage=3;
    Check(PrintedSubject(Bare.Targets,PSz,Mid,Pow,OnFrame).IsEmpty()&&PrintedSubject(Junk,PSz,Mid,Pow,OnFrame).IsEmpty()&&!Bare.HasSeenTarget()&&!Bench.PrintFind(Bare,FString(),.05,OnFrame),
     TEXT("DEVELOP-FINDS: a frame with nothing small on it develops to nothing registered and no claim"));
    // An older save: the enlarger already made it out, paid, or not paid and as good. The developing takes nothing from it.
    FS47FreeformDirector Old(nullptr);Old.Begin(nullptr);Old.ClaimEnlargement(TEXT("strange.pale.n3"),TEXT("enl7@9000"),.048);
    FS47AlbumShot Again;Again.Id=TEXT("shot5@9000");Again.LabStage=3;Again.Targets=Small;
    const bool bKeptUnpaid=!Old.PrintFind(Again,TEXT("strange.pale.n3"),.048,OnFrame)&&Old.Claims[0].PhotoId==TEXT("enl7@9000");
    Old.Claims[0].bPaid=true;
    Check(bKeptUnpaid&&!Old.PrintFind(Again,TEXT("strange.pale.n3"),.09,OnFrame)&&Old.Claims.Num()==1&&Old.Claims[0].PhotoId==TEXT("enl7@9000")&&Old.Claims[0].bPaid&&!HasKey(Again),
     TEXT("DEVELOP-FINDS: a claim an older save's enlargement already made (paid, or as good) is not made or paid again"));
    // Two small subjects: each at its own best, the largest first, so the next is tried when the first fails the light rule.
    const TArray<TPair<FString,FVector2D>> Two={{FString::Printf(TEXT("%s%d:strange.pale.n3"),SmallPrefix,120),FVector2D(.82,.2)},{FString::Printf(TEXT("%s%d:strange.roswell.n3"),SmallPrefix,180),FVector2D(.2,.75)}};
    const TArray<FPrintedFind> Order=PrintedSubjects(Two);
    Check(Order.Num()==2&&Order[0].Claim==TEXT("strange.roswell.n3")&&FMath::IsNearlyEqual(Order[0].Size,.072,1e-6)&&Order[0].FrameAt.Equals(FVector2D(.2,.75),1e-9)&&Order[1].Claim==TEXT("strange.pale.n3")&&Order[1].Power==4,
     TEXT("DEVELOP-FINDS: every small subject is a candidate at its own best window, the largest first"));
    Check(FoundOnPrint(Frame,TEXT("strange.pale.n3"))&&!FoundOnPrint(Bare,TEXT("strange.pale.n3"))&&!FoundOnPrint(Frame,TEXT("strange.roswell.n3")),
     TEXT("DEVELOP-FINDS: a claim the developing brought out is known by its small mark on the frame (no flash bonus for it at OPS)"));
    FS47AlbumShot Print=Again;Print.Id=TEXT("enl9@9000");Print.Enlarged=TEXT("shot5@9000");
    Check(!Bench.PrintFind(Print,TEXT("strange.pale.n4"),.05,OnFrame),TEXT("DEVELOP-FINDS: an enlargement print finds nothing of its own"));
   }
  }
 }
 // Pure selection/serialization fixtures: not native image/render qualification.
 FS47FreeformDirector FocusModel(nullptr);FocusModel.Begin(nullptr);
 FPhotoClaim FA;FA.Id=TEXT("dusk_orb.focus-a");FA.PhotoId=FA.ControlOriginalId=TEXT("original-a");FA.Quality=.5;FA.ControlPlannedAt=100;FA.bPaid=true;
 FPhotoClaim FB=FA;FB.Id=TEXT("dusk_orb.focus-b");FB.PhotoId=FB.ControlOriginalId=TEXT("original-b");FB.ControlPlannedAt=200;
 FocusModel.Claims={FA,FB};const auto BeforeFocus=FocusModel.Save();
 auto AllAvailable=[](const FPhotoClaim&){return true;};
 auto Selected=[&](const FS47FreeformDirector& D){const auto* C=SelectPhotoReturnPlan(D.Claims,D.PhotoControlFocus,AllAvailable);return C?C->Id:FString();};
 Check(Selected(FocusModel)==FA.Id,TEXT("legacy photo focus defaults to first pending available return plan"));
 FocusModel.PhotoControlFocus=FB.Id;
 Check(Selected(FocusModel)==FB.Id,TEXT("second pending photo plan can guide without completing the oldest"));
 FS47FreeformDirector FocusCopy(nullptr);FocusCopy.Begin(S47J::Clone(FocusModel.Save()));
 Check(FocusCopy.PhotoControlFocus==FB.Id&&Selected(FocusCopy)==FB.Id&&FocusCopy.Claims.Num()==2&&FocusCopy.Claims[0].bPaid&&FocusCopy.Claims[1].bPaid,TEXT("selected return-plan ID survives Continue with both paid original records"));
 auto AfterFocus=FocusCopy.Save();BeforeFocus->RemoveField(TEXT("photoControlFocus"));AfterFocus->RemoveField(TEXT("photoControlFocus"));
 Check(FJsonValue::CompareEqual(FJsonValueObject(BeforeFocus),FJsonValueObject(AfterFocus)),TEXT("photo focus selection preserves all non-focus history and payment state"));
 FocusCopy.PhotoControlFocus=TEXT("missing-plan");Check(Selected(FocusCopy)==FA.Id,TEXT("missing saved focus safely falls back to first pending plan"));
 FocusCopy.PhotoControlFocus=FB.Id;const auto* AvailableFallback=SelectPhotoReturnPlan(FocusCopy.Claims,FB.Id,[&](const FPhotoClaim& C){return C.Id!=FB.Id;});
 Check(AvailableFallback&&AvailableFallback->Id==FA.Id,TEXT("unavailable focused original falls back without erasing the planned record"));
 FocusCopy.Claims[1].ControlPhotoId=TEXT("retained-control-b");
 Check(Selected(FocusCopy)==FA.Id&&FocusCopy.Claims.Num()==2&&FocusCopy.Claims[1].ControlPhotoId==TEXT("retained-control-b")&&FocusCopy.Claims[1].bPaid,TEXT("completed focused plan yields guidance to pending plan and retains completed history"));
 FocusCopy.Claims[0].ControlPhotoId=TEXT("retained-control-a");Check(Selected(FocusCopy).IsEmpty()&&FocusCopy.Claims.Num()==2,TEXT("all completed return plans stop field guidance without deleting original pairs"));
 auto NoiseState=FocusModel.Save();auto NoiseClaims=S47J::Arr(NoiseState,TEXT("photoClaims"));
 if(NoiseClaims.Num())
 {
  S47J::Set(NoiseClaims[0]->AsObject(),TEXT("localNoiseOriginal"),TEXT("frozen-noise-reference"));S47J::Set(NoiseClaims[0]->AsObject(),TEXT("localNoisePlannedAt"),123.);S47J::Set(NoiseClaims[0]->AsObject(),TEXT("photo"),TEXT("newer-best-claim-image"));
  FS47FreeformDirector NoiseCopy(nullptr);NoiseCopy.Begin(NoiseState);const auto Round=S47J::Arr(NoiseCopy.Save(),TEXT("photoClaims"));
  Check(Round.Num()==NoiseClaims.Num()&&NoiseCopy.Claims[0].LocalNoiseOriginalId==TEXT("frozen-noise-reference")&&NoiseCopy.Claims[0].LocalNoisePlannedAt==123.&&NoiseCopy.Claims[0].PhotoId==TEXT("newer-best-claim-image")&&NoiseCopy.Claims[1].LocalNoisePlannedAt<0&&NoiseCopy.Claims[0].bPaid==FocusModel.Claims[0].bPaid,TEXT("optional local-noise idea preserves frozen source and plan time without changing payment"));
 }

 FS47FieldLogger HintLogger;HintLogger.Site=1;HintLogger.bRecording=true;HintLogger.Frequency=1420.11;FS47FieldLogger::FTape HT;HT.Start=100;HT.End=120;HT.Frequency=1420.11;HT.Site=1;HintLogger.Tapes.Add(HT);
 FS47FreeformSession::FJob HJ;HJ.Id=TEXT("hint-job");HJ.Stage=FS47FreeformSession::EJobStage::Chart;FS47Profile HP{};HP.F=1420.11;
 const auto ChartHint=LocalNoiseEquipmentHint(HintLogger,&HJ,&HP);
 Check(ChartHint.Contains(FS47FieldLogger::PostName(1))&&ChartHint.Contains(TEXT("Elapsed interval"))&&ChartHint.Contains(TEXT("Planned finish"))&&ChartHint.Contains(TEXT("printer"))&&!ChartHint.Contains(TEXT("separate later window"))&&!ChartHint.Contains(TEXT("For your next new check"))&&!ChartHint.Contains(TEXT("SITE ")),TEXT("existing B recording has observed/expected times, never claims later-photo simultaneity, and finished SARO card goes to printer"));
 HJ.Stage=FS47FreeformSession::EJobStage::Integrating;const auto ActiveHint=LocalNoiseEquipmentHint(HintLogger,&HJ,&HP);
 Check(ActiveHint.Contains(TEXT("Frequencies match"))&&ActiveHint.Contains(TEXT("acquisition is running"))&&!ActiveHint.Contains(TEXT("tune the returned logger")),TEXT("active matching acquisition never directs player to retune deployed logger"));
 HP.F=1420.2;Check(LocalNoiseEquipmentHint(HintLogger,&HJ,&HP).Contains(TEXT("Frequencies differ")),TEXT("frequency mismatch offers no fabricated acquisition overlap"));
 FS47FreeformDirector Facts(nullptr);Facts.Begin(nullptr);
 FS47FreeformObservation Fact;Fact.Id=TEXT("roof_steps.day2.3");Fact.Event=TEXT("roof_steps");Fact.Place=TEXT("SARO roof / service yard");Fact.Bearing=TEXT("NW");Fact.Day=2;Fact.Clock=160000;Fact.bHeard=true;
 Facts.RetainObservation(Fact);Fact.Day=4;Fact.Clock=300000;Fact.PhotoId=TEXT("photo-original");Facts.RetainObservation(Fact);Facts.RetainObservation(Fact);
 FS47FreeformDirector FactsCopy(nullptr);FactsCopy.Begin(S47J::Read(S47J::Write(Facts.Save())));
 Check(FactsCopy.Observations().Num()==1&&FactsCopy.Observations()[0].Day==2&&FactsCopy.Observations()[0].Clock==160000&&FactsCopy.Observations()[0].PhotoId==TEXT("photo-original")&&FactsCopy.Observations()[0].bHeard,TEXT("Observed facts retain first date, bearing and heard provenance across duplicate/photo updates and Continue"));
 Fact.Id=TEXT("invalid");Fact.Clock=-1;Facts.RetainObservation(Fact);
 Check(Facts.Observations().Num()==1,TEXT("Invalid observation time cannot create a case lead"));
 FactsCopy.Begin(Saved);Check(FactsCopy.Observations().IsEmpty(),TEXT("Legacy saves invent no observations from old event flags"));
 Check(FS47FreeformObservation::Direction(FVector::ZeroVector,FVector(0,0,-10))==TEXT("N")&&FS47FreeformObservation::Direction(FVector::ZeroVector,FVector(10,0,0))==TEXT("E")&&FS47FreeformObservation::Direction(FVector::ZeroVector,FVector(-10,0,-10))==TEXT("NW"),TEXT("Coarse bearings follow world north and are observer-relative"));
 FS47RoswellBrain Brain;Brain.Start(FS47RoswellBrain::EMode::Curious,FVector(2,0,3),.4,77);Brain.bHasPlayerMemory=true;Brain.LastKnownPlayer=FVector(8,0,9);auto B=Brain.Save();FS47RoswellBrain Copy;
 Check(Copy.Restore(B)&&Copy.Pos==Brain.Pos&&Copy.LastKnownPlayer==Brain.LastKnownPlayer&&Copy.bHasPlayerMemory,TEXT("active native observer keeps identity-space position and measured player memory"));
 {
  // M7 (B2): the photo lab is about ten metres from the service door's anchor, through walls, indoors. No line from there,
  // for the figure, the scrape or the lights; outside in earshot with nothing between, the line goes with the sound.
  const double Lab=FVector2D::Distance(FVector2D(17.25,-1.9),FVector2D(11.9,-11));
  Check(!SaysAloud(Lab,25,false,true,true)&&!SaysAloud(Lab,20,false,true,false)&&!SaysAloud(Lab,25,false,true,true),TEXT("from inside the photo lab neither the figure at the fence, the scrape at the service door nor the lights come with a line"));
  Check(SaysAloud(8,25,true,false,true)&&SaysAloud(8,20,true,false,false)&&SaysAloud(8,20,true,true,false)&&!SaysAloud(8,25,true,true,true)&&!SaysAloud(30,25,true,false,true),TEXT("near, outside and with nothing between, the line goes with the sound; the figure's only to someone outside"));
  const FString W1=LightsTip(0,TEXT("A rancher on the county road"),TEXT("the Baca lease")),W4=LightsTip(3,TEXT("A rancher on the county road"),TEXT("the Baca lease"));
  bool Differ=true;for(int32 Wa=0;Wa<4;++Wa)for(int32 Wb=Wa+1;Wb<4;++Wb)Differ&=LightsTip(Wa,TEXT("x"),TEXT("y"))!=LightsTip(Wb,TEXT("x"),TEXT("y"));
  Check(W1==TEXT("A rancher on the county road reports lights low over the Baca lease.")&&W4.Contains(TEXT("the Baca lease"))&&W4.StartsWith(TEXT("A rancher"))&&Differ&&LightsTip(9,TEXT("x"),TEXT("y"))==LightsTip(3,TEXT("x"),TEXT("y")),TEXT("the lights on the radio are put differently each week, by the same callers, about the same places"));
  Check(HourText(2*86400.+20.5*3600.)==TEXT("20:30")&&HourText(-5)==TEXT("00:00"),TEXT("what is left at an antenna is dated by the hours of the visit"));
 }
 Ok=FS47DuskOrb::SelfTest(Lines)&&Ok;
 Ok=FS47OrbBuzz::SelfTest(Lines)&&Ok;
 Ok=FS47OrbAscent::SelfTest(Lines)&&Ok; // ORB-ASCENT-20261124
 Ok=FS47ArrayOrbs::SelfTest(Lines)&&Ok; // SCEN-ARRAYORBS-20261121
 Ok=S47StrangeLight::SelfTest(Lines)&&Ok;
 if(S47Hive::On()&&!S47NightTally::Busy())
 {
  const double WasTallyClock=S47NightTally::Now();
  S47LoudSlots::FNight TempBook;TempBook.Begin(14,1,nullptr,false);
  const S47LoudSlots::FNight WasLoud=S47LoudSlots::SwapForTest(TempBook);
  S47LoudSlots::SetForTest(1);S47NightTally::SetForTest(1,-1);
  S47NightTally::Tick(13*86400.+23.*3600.);
  S47NightTally::Begin(S47LoudSlots::ESys::Light,14,TEXT("farm_lights"),false);
  const bool bLightBusy=S47NightTally::Busy();
  S47FarmAnchors::EndMesaLight();
  const bool bLightEnded=!S47NightTally::Busy();
  S47NightTally::Begin(S47LoudSlots::ESys::Trope,14,TEXT("pacer"),false);
  const bool bTropeBusy=S47NightTally::Busy();
  S47NightTally::End(S47LoudSlots::ESys::Trope,TEXT("pacer"),TEXT("finished"));
  const bool bTropeEnded=!S47NightTally::Busy();
  S47NightTally::Reset();
  if(WasTallyClock>=0.)S47NightTally::Tick(WasTallyClock);
  S47LoudSlots::SwapForTest(WasLoud);
  S47NightTally::SetForTest(-1,-1);S47LoudSlots::SetForTest(-1);
  Check(bLightBusy&&bLightEnded&&bTropeBusy&&bTropeEnded,TEXT("NIGHT-TALLY: Busy() reflects active acts and clears immediately on early End/EndMesaLight"));
 }
 Check(StrangeBase(TEXT("ordinary"))==0,TEXT("ORDINARY-PHOTO: ordinary sources resolve via SourceLink without StrangeBase claim"));
 {
  // Batch 1 review MUST-FIX 1 & 2: PendingOrds defers ordinary-prop judgment to Photo() and checks DarkThreshold;
  // TaggedQuality < .025 with PendingOrds does not prematurely mark ShutterKind as EShot::Empty.
  TArray<FColor> DarkPx,BrightPx;
  DarkPx.Init(FColor(1,1,1,255),16*16);
  BrightPx.Init(FColor(200,200,200,255),16*16);
  const FString DarkUrl=S47Image::ToDataUrl(DarkPx,16,16,false);
  const FString BrightUrl=S47Image::ToDataUrl(BrightPx,16,16,false);
  const FBox2D FullBox(FVector2D(.1,.1),FVector2D(.9,.9));

  FS47FreeformDirector OrdDark(nullptr);OrdDark.Begin(nullptr);
  FS47AlbumShot DarkShot;DarkShot.Id=TEXT("ord_dark");DarkShot.Url=DarkUrl;DarkShot.Clock=100;
  OrdDark.PendingOrdShot=DarkShot.Id;
  OrdDark.PendingOrds.Add({TEXT("radiosonde_d2"),FullBox,false});
  OrdDark.ShutterShot=DarkShot.Id;OrdDark.ShutterKind=uint8(S47PhotoLoop::EShot::Unknown);
  OrdDark.Photo(DarkShot);
  const bool bOrdDarkOk=OrdDark.PendingOrdShot.IsEmpty()&&OrdDark.PendingOrds.IsEmpty()
   &&OrdDark.ShutterKind==uint8(S47PhotoLoop::EShot::Dark)
   &&OrdDark.ShutterKind!=uint8(S47PhotoLoop::EShot::Empty)
   &&(!S47PhotoOwn::LateTitle()||OrdDark.DarkShots.Contains(DarkShot.Id));

  // Exercise shutter exposure and grade selection on disjoint regions, then the real
  // Photo path. Only the live camera inputs to GradeNow are replaced by measured grade fixtures.
  {
   TArray<FColor> Split;Split.Init(FColor(1,1,1,255),32*16);
   for(int32 Y=0;Y<16;++Y)for(int32 X=0;X<16;++X)Split[Y*32+X]=FColor(200,200,200,255);
   const FBox2D LeftRegion(FVector2D(.05,.1),FVector2D(.45,.9)),RightRegion(FVector2D(.55,.1),FVector2D(.95,.9));
   const double Limit=S47CameraKit::DarkThreshold(false,false);
   S47PhotoLoop::FGradeIn Large,SmallBody;Large.Size=.4;Large.Centre=LeftRegion.GetCenter();SmallBody.Size=.03;SmallBody.Centre=RightRegion.GetCenter();
   const auto BodyGrade=[&](){return S47PhotoLoop::GradeOf(Large);};
   const auto OtherGrade=[&](){return S47PhotoLoop::GradeOf(SmallBody);};
   {
    const FVector2D Spot(.5,.501),Half(.01,.01);const FBox2D OrbRegion(Spot-Half,Spot+Half);
    TArray<FColor> Fallback;Fallback.Init(FColor::White,320*200);
    FS47AlbumShot WhiteOrb;WhiteOrb.Id=TEXT("white_orb");WhiteOrb.Url=S47Image::ToDataUrl(Fallback,320,200,true,62);
    uint8 OrbKind=uint8(S47PhotoLoop::EShot::Unknown);
    ReadFieldPrint(WhiteOrb,TEXT("ufo:test"),Spot,.03,OrbRegion,FBox2D(ForceInit),Limit,OrbKind,OtherGrade,true);
    Check(SubjectMean(Fallback,320,200,OrbRegion)<0&&WhiteOrb.Grade==OtherGrade()&&WhiteOrb.Targets.Num()==1
     &&OrbKind==uint8(S47PhotoLoop::EShot::Kept),TEXT("fallback orb: a white 320x200 print at v=.501 retains its two nearest rows"));
    for(int32 Y=99;Y<=100;++Y)for(int32 X=159;X<=160;++X)Fallback[Y*320+X]=FColor::Black;
    FS47AlbumShot BlackOrb;BlackOrb.Id=TEXT("black_orb");BlackOrb.Url=S47Image::ToDataUrl(Fallback,320,200,false);
    OrbKind=uint8(S47PhotoLoop::EShot::Unknown);
    ReadFieldPrint(BlackOrb,TEXT("ufo:test"),Spot,.03,OrbRegion,FBox2D(ForceInit),Limit,OrbKind,OtherGrade,true);
    Check(!BlackOrb.Url.IsEmpty()&&BlackOrb.Grade==S47PhotoLoop::GradeNone&&BlackOrb.Targets.IsEmpty()
     &&OrbKind==uint8(S47PhotoLoop::EShot::Dark),TEXT("fallback orb: a white surround cannot light a black two-by-two core"));
   }
   FS47AlbumShot Pair;Pair.Id=TEXT("mixed_field");Pair.Url=S47Image::ToDataUrl(Split,32,16,false);
   FS47FreeformDirector Mixed(nullptr);Mixed.Begin(nullptr);Mixed.ShutterShot=Pair.Id;
   const bool bOtherDark=ReadFieldPrint(Pair,TEXT("ufo:test"),Large.Centre,Large.Size,LeftRegion,RightRegion,Limit,Mixed.ShutterKind,BodyGrade);
   GradeClaim(Pair,bOtherDark,false,OtherGrade);
   Check(bOtherDark&&BodyGrade()>OtherGrade()&&Pair.Grade==BodyGrade()&&Pair.Targets.Num()==1
    &&Mixed.ShutterKind==uint8(S47PhotoLoop::EShot::Kept),TEXT("a dark claim cannot supply the grade before the field gaze lift"));
   FS47AlbumShot LitPair;LitPair.Id=TEXT("mixed_lit");LitPair.Url=Pair.Url;
   uint8 LitKind=uint8(S47PhotoLoop::EShot::Unknown);
   const bool bLitDark=ReadFieldPrint(LitPair,TEXT("ufo:test"),Large.Centre,Large.Size,LeftRegion,LeftRegion,Limit,LitKind,BodyGrade);
   GradeClaim(LitPair,bLitDark,false,OtherGrade);
   Check(!bLitDark&&LitPair.Grade==OtherGrade(),TEXT("a readable paid subject retains its own grade"));
   Pair.Grade=S47PhotoGaze::LiftFor(Pair.Grade,true,true);
   Mixed.TaggedShot=Pair.Id;Mixed.TaggedIncident=TEXT("other");Mixed.TaggedQuality=SmallBody.Size;Mixed.TaggedRegion=RightRegion;Mixed.bTaggedLamps=false;
   Mixed.Photo(Pair);
   Check(Pair.Grade==S47PhotoGaze::LiftFor(BodyGrade(),true,true)&&Mixed.TaggedShot.IsEmpty()&&Mixed.Claims.IsEmpty()&&!Mixed.DarkShots.Contains(Pair.Id)
    &&Mixed.ShutterKind==uint8(S47PhotoLoop::EShot::Kept),TEXT("a dark second subject earns nothing and leaves the field print intact"));
   FS47FreeformDirector WithOrd(nullptr);WithOrd.Begin(nullptr);WithOrd.ShutterShot=Pair.Id;
   FS47AlbumShot Ord;Ord.Id=Pair.Id;Ord.Url=Pair.Url;
   ReadFieldPrint(Ord,TEXT("ufo:test"),Large.Centre,Large.Size,LeftRegion,RightRegion,Limit,WithOrd.ShutterKind,BodyGrade);
   WithOrd.PendingOrdShot=Ord.Id;WithOrd.PendingOrds.Add({TEXT("radiosonde_d2"),RightRegion,false});
   WithOrd.Photo(Ord);
   Check(WithOrd.PendingOrds.IsEmpty()&&!WithOrd.DarkShots.Contains(Ord.Id)&&WithOrd.ShutterKind==uint8(S47PhotoLoop::EShot::Kept),
    TEXT("a dark ordinary prop cannot erase an exposed field print"));
   FS47AlbumShot Unlit;Unlit.Id=TEXT("dark_field");Unlit.Url=DarkUrl;
   FS47FreeformDirector Alone(nullptr);Alone.Begin(nullptr);Alone.ShutterShot=Unlit.Id;
   ReadFieldPrint(Unlit,TEXT("ufo:test"),Large.Centre,Large.Size,LeftRegion,FBox2D(ForceInit),Limit,Alone.ShutterKind,BodyGrade);
   Alone.Photo(Unlit);
   FS47FreeformDirector Restored(nullptr);Restored.Begin(Alone.Save());
   Check(Unlit.Grade==S47PhotoLoop::GradeNone&&Unlit.Targets.IsEmpty()&&Alone.ShutterKind==uint8(S47PhotoLoop::EShot::Dark)
    &&Alone.Claims.IsEmpty()&&(!S47PhotoOwn::LateTitle()||(Alone.PrintEmpty(Unlit.Id)&&Restored.PrintEmpty(Unlit.Id))),
    TEXT("a lone dark field body earns no proof and the empty print survives Continue"));
  }

  FS47FreeformDirector OrdBright(nullptr);OrdBright.Begin(nullptr);
  FS47AlbumShot BrightShot;BrightShot.Id=TEXT("ord_bright");BrightShot.Url=BrightUrl;BrightShot.Clock=101;
  OrdBright.PendingOrdShot=BrightShot.Id;
  OrdBright.PendingOrds.Add({TEXT("radiosonde_d2"),FullBox,false});
  OrdBright.ShutterShot=BrightShot.Id;OrdBright.ShutterKind=uint8(S47PhotoLoop::EShot::Unknown);
  OrdBright.Photo(BrightShot);
  const bool bOrdBrightOk=OrdBright.PendingOrdShot.IsEmpty()&&OrdBright.PendingOrds.IsEmpty()
   &&OrdBright.ShutterKind==uint8(S47PhotoLoop::EShot::Kept)
   &&!OrdBright.DarkShots.Contains(BrightShot.Id);

  FS47FreeformDirector OrdLit(nullptr);OrdLit.Begin(nullptr);
  FS47AlbumShot LitShot=DarkShot;LitShot.Id=TEXT("ord_lit");
  OrdLit.PendingOrdShot=LitShot.Id;
  OrdLit.PendingOrds.Add({TEXT("road_flare_d2"),FBox2D(ForceInit),true});
  OrdLit.ShutterShot=LitShot.Id;OrdLit.ShutterKind=uint8(S47PhotoLoop::EShot::Unknown);
  OrdLit.Photo(LitShot);
  const bool bOrdLitOk=OrdLit.PendingOrdShot.IsEmpty()&&OrdLit.PendingOrds.IsEmpty()
   &&OrdLit.ShutterKind==uint8(S47PhotoLoop::EShot::Kept)
   &&!OrdLit.DarkShots.Contains(LitShot.Id);

  Check(bOrdDarkOk&&bOrdBrightOk&&bOrdLitOk,TEXT("ORDINARY-PHOTO: PendingOrds gates ordinary frames on DarkThreshold/bLit and resolves ShutterKind to Dark or Kept (never Empty)"));
 }
 {
  const FVector MesaAnchor=S47OpenLand::FromRoad(TEXT("saro"),-260.,240.);
  const FVector BarnVantage=S47OpenLand::FromRoad(TEXT("saro"),128.,160.);
  double FarmDist=0,OrbDist=0,AnchorNearDist=0,FallbackDist=0,MissingDist=0;
  const bool bFarmOk=PlaceOrAnchorDistanceM(TEXT("saro"),FVector2D(MesaAnchor.X,MesaAnchor.Z),TEXT("saro"),FVector2D(BarnVantage.X,BarnVantage.Z),true,FVector2D(60.,240.),FarmDist);
  const bool bOrbOk=PlaceOrAnchorDistanceM(TEXT("saro"),FVector2D(-3.25,-47.),TEXT("saro"),FVector2D(BarnVantage.X,BarnVantage.Z),false,FVector2D::ZeroVector,OrbDist);
  const bool bAnchorNearOk=PlaceOrAnchorDistanceM(TEXT("saro"),FVector2D(BarnVantage.X+10.,BarnVantage.Z),TEXT("saro"),FVector2D(BarnVantage.X,BarnVantage.Z),true,FVector2D(60.,240.),AnchorNearDist);
  const bool bFallbackOk=PlaceOrAnchorDistanceM(TEXT("roswell"),FVector2D(0.,0.),TEXT("saro"),FVector2D(BarnVantage.X,BarnVantage.Z),true,FVector2D(60.,240.),FallbackDist);
  const bool bMissingOk=PlaceOrAnchorDistanceM(TEXT("saro"),FVector2D(MesaAnchor.X,MesaAnchor.Z),TEXT("roswell"),FVector2D(0.,0.),true,FVector2D(60.,240.),MissingDist);
  Check(bFarmOk&&S47Mission::EventHoldsScene(false,true,true,FarmDist)&&FarmDist<110.
   &&bOrbOk&&!S47Mission::EventHoldsScene(false,true,true,OrbDist)&&OrbDist>500.
   &&bAnchorNearOk&&FMath::IsNearlyEqual(AnchorNearDist,10.,1e-6)
   &&bFallbackOk&&FMath::IsNearlyEqual(FallbackDist,FarmDist,1e-6)
   &&!bMissingOk,
   TEXT("PlaceOrAnchorDistanceM: pinned PlaceId holds scene even when anchor glides 320 m to mesa, chooses min(anchor, place), and ignores far events"));
 }
 {
  const double Day19=19.*86400.;
  Check(!DuskOrbPastDawn(false,Day19+21.25*3600.,Day19+21.5*3600.)
   &&!DuskOrbPastDawn(false,Day19+23.25*3600.,Day19+86400.+1.0*3600.)
   &&!DuskOrbPastDawn(false,-1.,Day19+21.5*3600.)
   &&DuskOrbPastDawn(false,Day19+21.25*3600.,Day19+86400.+9.0*3600.)
   &&DuskOrbPastDawn(false,-1.,Day19+86400.+9.0*3600.)
   &&DuskOrbPastDawn(false,Day19+21.25*3600.,Day19+86400.+21.25*3600.)
   &&DuskOrbPastDawn(false,Day19+20.0*3600.,Day19+86400.+2.5*3600.)
   &&!DuskOrbPastDawn(true,Day19+21.25*3600.,Day19+86400.+9.0*3600.)
   &&!DuskOrbPastDawn(true,Day19+21.25*3600.,Day19+86400.+21.25*3600.),
   TEXT("DuskOrbPastDawn: normal night visit stays open, 09:00 daytime and >6h night jump finish, forced test event stays open"));
 }
 return Ok;
}

// ---------- FELT-EVENTS-20261204 (s47.events.Felt, S47FeltEvents.h): the station's scene events noticed ----------

void FS47FreeformDirector::HideFeltFigure()
{
 // (the group's components belong to its web: only touched while that web lives)
 if(FeltFigure&&FeltFigure->G&&FeltFigureWeb.IsValid()&&FeltFigure->G->InScene()){FeltFigure->G->SetVisible(false);FeltFigure->G->RemoveFromScene();}
 Felt.FigAge=-1;
}

void FS47FreeformDirector::ResetFelt()
{
 HideFeltFigure();Felt=FFelt();Felt.Event=Event;
}

void FS47FreeformDirector::StepFelt(double Dt)
{
 (void)Dt;
 if(Felt.Event!=Event){HideFeltFigure();Felt=FFelt();Felt.Event=Event;}
 if(!S47FeltEvents::On()){if(Felt.FigAge>=0)HideFeltFigure();Felt.bOrbEye=false;Felt.bFar=false;return;}
 if(!M||!M->Player||!M->Web||!M->Freeform)return;
 // the lights come in toward where the player's eyes were when they came, in their own area (a Continue takes the place again)
 if(Event==TEXT("dusk_orb")&&!Felt.bOrbEye&&!bAOrbsVisit&&M->Web->Area()==Scene)
 {
  Felt.OrbEye=FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);Felt.bOrbEye=true;
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt dusk_orb: the lights drawn toward the player's place %.0f %.0f (28-42 m off, in the view band, x%.1f size)"),Felt.OrbEye.X,Felt.OrbEye.Z,S47FeltEvents::OrbSizeK);
 }
 // the watcher (REVIEW F1): before night 5, at any hour, kept far: the far figure is the whole visit; from night 5 the old visit, untouched
 // (natural starts only: a forced start, F10, a developer's or the regression's controlled encounter (TestBegin), keeps the old visit and its body)
 if(Event==TEXT("observer")&&!Felt.bFigTried&&!Felt.bFar&&!bFeltForced)Felt.bFar=S47FeltEvents::ObserverKeptFar(FS47FreeformSession::NightOf(M->Freeform->Clock()));
}

void FS47FreeformDirector::FeltRoofStep(FVector& StepAt,float& Gain,float& Lp)
{
 if(!S47FeltEvents::On()||!M||!M->Player||!M->Web||M->Web->Area()!=Scene)return;
 const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
 if(!Room.bValid)return;
 const FVector Feet=M->Player->Pos;
 const bool bInside=Room.Contains(Feet);
 // right over the player, or at the roof's edge nearest them: heard from the roof, plainly
 const double X=FMath::Clamp(Feet.X,Room.MinX+.4,Room.MaxX-.4),Z=FMath::Clamp(Feet.Z,Room.MinZ+.4,Room.MaxZ-.4);
 const FVector Over(X+FMath::Sin(Age*1.7)*.4,Anchor.Y,Z+FMath::Cos(Age*1.3)*.3);
 StepAt=Over;Gain=.8f;Lp=bInside?2600.f:4200.f;
 ++Felt.Steps;
 // dust: from the ceiling over the player, or from the roof's edge toward them
 if(M->Annex)
 {
  if(bInside)M->Annex->SiftOpen(Over.X,Anchor.Y-.4,Over.Z,24,.5,1.);
  else{const FVector2D Out=FVector2D(Feet.X-X,Feet.Z-Z).GetSafeNormal();M->Annex->SiftOpen(X+Out.X*.3,Anchor.Y-.1,Z+Out.Y*.3,40,1.2,1.4);}
 }
 // the light shakes with every third step: the room's light jumps; outside the nearest yard lamp swings
 FString What;
 if(Felt.Steps%3==1)
 {
  if(bInside){const FString R=S47FeltEvents::RoomHere(M);if(!R.IsEmpty()&&S47FeltEvents::RoomOut(M,R,0,true))What=FString::Printf(TEXT("the %s room's light jumps"),*R);}
  else
  {
   TArray<FVector> Lit;S47FeltEvents::Lamps(M,Lit);
   const int32 I=S47FeltEvents::NearestLamp(FVector(X,0,Z),Lit,30);
   if(I!=INDEX_NONE){S47FeltEvents::LampSwing(Lit[I],4,7);What=FString::Printf(TEXT("the yard lamp at %.0f %.0f swings"),Lit[I].X,Lit[I].Z);}
  }
 }
 if(!Felt.bRoofLogged)
 {
  Felt.bRoofLogged=true;
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt roof_steps: steps at %.1f %.1f %.1f (%s, %.0f m from the player), gain %.2f, lowpass %.0f, dust from %.1f m; %s"),Over.X,Over.Y,Over.Z,bInside?TEXT("over the player"):TEXT("the roof's edge"),
   FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(Over.X,Over.Z)),Gain,Lp,bInside?Anchor.Y-.4:Anchor.Y-.1,What.IsEmpty()?TEXT("no lamp near to shake"):*What);
 }
}

bool FS47FreeformDirector::StepFeltObserver(double Dt,bool& bOutFinish)
{
 bOutFinish=false;
 // REVIEW F1: only the kept-far visit (before night 5) is this file's; from night 5 the old path exactly
 if(!S47FeltEvents::On()||Event!=TEXT("observer")||!Felt.bFar||!M||!M->Player||!M->Web||!M->Night||!M->Freeform||Stage!=0||Age<6)return false;
 UWorld* World=M->Web->GetWorld();
 if(!World)return false;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(S47FeltObserver),true);if(M->Player)Query.AddIgnoredActor(M->Player);
 // a clear line from the eye to the figure's head (nothing seen through a wall, REVIEW F2)
 auto Clear=[&](const FVector& Eye3,const FVector& Head3){FHitResult Hit;return !World->LineTraceSingleByChannel(Hit,S47Three::ToUE(Eye3),S47Three::ToUE(Head3),ECC_Visibility,Query);};
 constexpr double FigScale=1.45,HeadUp=1.1*FigScale;
 if(Felt.FigAge<-1.5){bOutFinish=true;return false;} // (shown and gone)
 if(!Felt.bFigTried)
 {
  // out on foot in the event's own area, not indoors (REVIEW F2); kept far, it waits up to 40 s for that, then the visit is over
  const bool bIndoors=PlayerIndoors(M)||FS47FieldRadio::InSaroBuilding(M)||!S47FeltEvents::RoomHere(M).IsEmpty();
  const bool bCan=M->Web->Area()==Scene&&!(M->World&&M->World->bDriving)&&!bIndoors;
  if(!bCan)
  {
   if(Age>40){bOutFinish=true;UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt observer: not out on foot here in 40 s (%s); kept far, nothing comes near"),bIndoors?TEXT("indoors"):TEXT("driving or elsewhere"));return false;}
   return true;
  }
  Felt.bFigTried=true;
  // the figure is made under the web as it is now (a rebuilt web: made again, REVIEW F3)
  if(FeltFigure.IsValid()&&FeltFigureWeb.Get()!=M->Web.Get())FeltFigure.Reset();
  if(!FeltFigure.IsValid()){FeltFigure=MakeShared<FS47CardSilhouette>(M->Web.Get(),TEXT("felt:observer"),0x141923u,FS47CardSilhouette::EPose::Far);FeltFigureWeb=M->Web.Get();}
  const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
  TArray<FVector> Lit;S47FeltEvents::Lamps(M,Lit);
  TArray<FVector> Spots;TArray<bool> AtLamp;S47FeltEvents::FigureSpots(Cam.Pos,Cam.Forward,Lit,Spots,AtLamp);
  int32 Pick=INDEX_NONE;
  if(FeltFigure->Painted()&&FeltFigure->G)for(int32 I=0;I<Spots.Num()&&Pick==INDEX_NONE;++I)
  {
   // the ground from a trace down at the spot, then a clear line from the eye to the head
   FHitResult Down;
   const FVector Top=FVector(Spots[I].X,Cam.Pos.Y+30,Spots[I].Z),Bottom=FVector(Spots[I].X,Cam.Pos.Y-60,Spots[I].Z);
   if(!World->LineTraceSingleByChannel(Down,S47Three::ToUE(Top),S47Three::ToUE(Bottom),ECC_Visibility,Query))continue;
   Spots[I].Y=S47Three::ToThree(Down.ImpactPoint).Y;
   if(Clear(Cam.Pos,Spots[I]+FVector(0,HeadUp,0)))Pick=I;
  }
  if(Pick==INDEX_NONE)
  {
   bOutFinish=true;
   UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt observer: no figure to show (%s); kept far, nothing comes near"),FeltFigure->Painted()?TEXT("no spot with ground and a clear line"):TEXT("the painted card is missing"));
   return false;
  }
  const FVector Spot=Spots[Pick];const bool bLamp=AtLamp[Pick];
  FeltFigure->Pose(FS47CardSilhouette::EPose::Far);
  FeltFigure->Rim(bLamp?0x8c6a3cu:0x141923u); // its edge in the lamp's light behind it
  FeltFigure->G->Root().Position=Spot;FeltFigure->G->Root().Scale=FVector(FigScale);FeltFigure->G->Root().Apply();
  FeltFigure->G->SetVisible(true);FeltFigure->G->AddToScene();FeltFigure->G->RenderOrder(1);
  Felt.FigAt=Spot;Felt.FigAge=0;Felt.FigSeen=0;Felt.bFigLamp=bLamp;
  UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt observer: a figure at %.0f m, %.0f deg off the view, %s (spot %d of %d); kept far (before night 5): no body comes near"),FVector2D::Distance(FVector2D(Cam.Pos.X,Cam.Pos.Z),FVector2D(Spot.X,Spot.Z)),
   FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(FVector2D(Cam.Forward.X,Cam.Forward.Z).GetSafeNormal(),FVector2D(Spot.X-Cam.Pos.X,Spot.Z-Cam.Pos.Z).GetSafeNormal()),-1.,1.))),
   bLamp?TEXT("at the edge of a yard lamp's light"):TEXT("out in the dark (no lamp in the band with a clear line)"),Pick+1,Spots.Num());
 }
 if(Felt.FigAge<0)return false;
 Felt.FigAge+=Dt;
 const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
 FeltFigure->Face(Cam.Pos);
 const FVector Head=Felt.FigAt+FVector(0,HeadUp,0);
 // seen only in view and with a clear line from the eye (REVIEW F2)
 if(InView(Head,80)&&Clear(Cam.Pos,Head)){Felt.FigSeen+=Dt;bSeen=true;ObserveVisitor(Head);if(!Felt.bFigLogged){Felt.bFigLogged=true;UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt observer: the figure in view at %.1f s"),Felt.FigAge);}}
 // a few seconds looked at (or fourteen unseen) and nobody is there
 if(Felt.FigSeen<4.5&&Felt.FigAge<14)return true;
 UE_LOG(LogS47FreeformDirector,Display,TEXT("S47: felt observer: the figure gone after %.1f s (%.1f s in view)"),Felt.FigAge,Felt.FigSeen);
 HideFeltFigure();Felt.FigAge=-2;
 bOutFinish=true;return false;
}

FVector FS47FreeformDirector::FeltOrb(const FVector& Drawn,int32 Index)const
{
 if(!Felt.bOrbEye||Felt.bOrbHeld||bAOrbsVisit||Event!=TEXT("dusk_orb")||!S47FeltEvents::On())return Drawn;
 return S47FeltEvents::OrbPull(Drawn,Felt.OrbEye,Age,Index);
}
