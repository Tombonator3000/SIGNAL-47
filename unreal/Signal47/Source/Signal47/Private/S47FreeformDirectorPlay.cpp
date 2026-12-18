#include "S47FreeformDirectorInternal.h"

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
namespace S47FreeformDirectorLocal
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
