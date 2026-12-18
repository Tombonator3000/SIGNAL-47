#include "S47FreeformDirector.h"
#include "S47FreeformDirectorInternal.h"
#include "../../../../Narrative/Freeform/generated/FreeformEvents.inl"

static constexpr double S47LightsWithdrawGameMin = 35.0;
static bool S47FeederLand(const FString& Area){return Area==TEXT("road")||Area==TEXT("diner");}


DEFINE_LOG_CATEGORY(LogS47FreeformDirector);
namespace S47FreeformDirectorLocal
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
 FVector ClosePassAt(const FVector& Origin,double Age)
 {
  const double Near=FMath::Clamp(1.-FMath::Abs(Age-30.)/16.,0.,1.);
  return Origin+FVector(Age*2.3,-8.*Near+FMath::Max(0.,Age-48.)*2.,0);
 }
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
 FVector ReadVector(const S47J::FObj& O,const TCHAR* Key,const FVector& Default)
 {const auto A=S47J::Nums(O,Key);if(A.Num()!=3)return Default;for(double V:A)if(!FMath::IsFinite(V)||FMath::Abs(V)>1e6)return Default;return FVector(A[0],A[1],A[2]);}
}

FS47FreeformDirector::FS47FreeformDirector(US47Main* Main):Effects(MakeUnique<FEffects>()),Missions(MakeUnique<FS47Missions>(Main)),M(Main){Effects->M=Main;Random.Initialize(4701986);}
FS47FreeformDirector::~FS47FreeformDirector(){Stop();}
// EVIDENCE-DOSSIER-20261113: a photograph's title never says what the thing is (below, by the table of what is strange enough to pay).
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
namespace S47FreeformDirectorLocal
{
bool PlaceOrAnchorDistanceM(const FString& Ground,const FVector2D& AnchorXZ,const FString& Here,const FVector2D& PlayerXZ,bool bHasPlace,const FVector2D& PlaceRoadXZ,double& OutM)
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
bool DuskOrbPastDawn(bool bForced,double VisitClock,double NowClock)
{
 if(bForced)return false;
 const double H=FMath::Fmod(FMath::Max(0.,NowClock),86400.)/3600.;
 if(H>=6.5&&H<18.0)return true;
 return VisitClock>=0.&&NowClock-VisitClock>6.*3600.;
}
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
namespace S47FreeformDirectorLocal
{
bool RecordingHoldsFault(const FString& Id,bool Forced,bool AlreadyApplied,const TArray<FS47FreeformSession::FJob>& Jobs)
{
 return !Forced&&!AlreadyApplied&&(Id==TEXT("s03_failure")||Id==TEXT("feeder_fault"))
  &&Jobs.ContainsByPredicate([](const FS47FreeformSession::FJob& J){return J.Stage==FS47FreeformSession::EJobStage::Integrating;});
}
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
