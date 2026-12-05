#include "S47Happenings.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47ScenSounds.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLog.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47Places.h"
#include "S47RedHill.h"
#include "S47Cryptid.h"
#include "S47Rhythm.h"
#include "S47Rumble.h"
#include "S47Sneak.h"
#include "S47Stress.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47World.h"
#include "Camera/CameraComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "CoreGlobals.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47RedHill,Log,All);

// SCEN-REDHILL-20261122 (S47RedHill.h): scenario M in the world. What FS47RedHill says is drawn with what the happenings have: Tom's
// Flatwoods figure (the prop glimpse_flatwoods, which the camera claims by its look), a red glow at its face with a pulsing lamp (rh_glow),
// a red point on the ridge for the far-off player (rh_far), the stripe in segments (rh_stripe0..5), two local fog volumes of its own (the
// farm visit's ground haze recipe, sick-coloured and lit red), the walker camera's grade (the colour out of the picture: the midtones',
// shadows' and highlights' saturation, which multiply the station's look and never replace it), the strain's breath and dark edge
// (FS47Stress::Startle), the legs (AS47Walker::MoveScale), the flashlight's sag, the counter's source (DoseAt), Dale's walkie, the night
// log, the attention, the night's danger count and FS47Taken (the Ridge taker, through its gate). Every prop is found once per area and
// kept (FindProp copies the area's name each call): nothing here allocates in a frame, the records and their words aside.
// SCEN-DOSSIER-JN-20261122: what the player gets of it (SHAPE, GROUND: the stripe by the night it was laid, LAMP, GEIGER) goes in the
// dossier file of the tall one in the red mist (S47Dossier::EKind::RedMist; s47.dossier.Later 0: the night's records only, as before).
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
struct FS47RedHillWorld
{
 // The props, per scene and area: 0 the body, 1 the glow, 2 the far point, 3.. the stripe's segments.
 static constexpr int32 Slots=3+FS47RedHill::StripeSegs;
 TWeakObjectPtr<AS47Web> CacheWeb;FString CacheArea;
 FS47Happenings::FProp* Slot[Slots]={};double TryAt[Slots]={};bool bShown[Slots]={};
 bool bStripePosed=false,bStripeNear=false;
 // The place (the seed's or the test's), worked out again only when either changes.
 int32 PlaceSeed=-1;FString PlaceDev,Place;bool bPlaceSet=false;
 // The mist.
 TWeakObjectPtr<ULocalFogVolumeComponent> Fog[2];TWeakObjectPtr<AS47Web> FogWeb;
 bool bFogShown=false;double FogTick=0,FogSet[2]={-1,-1},GlowSet[2]={-1,-1};FVector FogAt=FVector(1e9);
 // The camera's grade, the lamp, the legs.
 TWeakObjectPtr<UCameraComponent> Cam;TWeakObjectPtr<AActor> CamOf;bool bGrade=false;
 bool bSag=false,bLegs=false;double SagNow=0;
 // What is seen (a few times a second: a line through the world each).
 double SeeTick=0,StripeTick=0;bool bSeen=false,bFarSeen=false,bStripeSeen=false;
 FVector2D Fig=FVector2D::ZeroVector;bool bFig=false;FVector FigW=FVector::ZeroVector;
 FVector FarW=FVector::ZeroVector;bool bFarW=false;
 double StripeSeenFor=0;
 // The faint: 1 dark, 2 the time gone, then the picture back.
 int32 FaintStage=0;double FaintAt=0,FaintMinutes=0,FaintClock=0;
 // Dale's word.
 int32 WordNight=0;double WordTry=0;
 bool bNoBodyLogged=false; // (a build without the body says so once)
 int32 LoggedWarn=0;
 // FIGURE-LIFE-20261122 (S47FigureLife, s47.scen.Life): its breath, its own slow bob over the float, its sway and lean, the capped turn.
 S47FigureLife::FLife Life;
};

namespace S47RedHillPlayLocal
{
 const FString& Kind(int32 Slot)
 {
  static const FString K[FS47RedHillWorld::Slots]={FString(TEXT("glimpse_flatwoods")),FString(TEXT("rh_glow")),FString(TEXT("rh_far")),
   FString(TEXT("rh_stripe0")),FString(TEXT("rh_stripe1")),FString(TEXT("rh_stripe2")),FString(TEXT("rh_stripe3")),FString(TEXT("rh_stripe4")),FString(TEXT("rh_stripe5"))};
  return K[FMath::Clamp(Slot,0,FS47RedHillWorld::Slots-1)];
 }
 constexpr int32 BodySlot=0,GlowSlot=1,FarSlot=2,StripeSlot=3;
 static_assert(StripeSlot+FS47RedHill::StripeSegs==FS47RedHillWorld::Slots,"every segment has its slot");
 const FString& SagKey(){static const FString K(TEXT("redhill"));return K;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("redhill_%s_d%d"),What,Night);}
 // SCEN-DOSSIER-JN-20261122: into the dossier, once a key (FS47FreeformSession::TagEvidence refuses one it has)
 void DossierTag(FS47FreeformSession* F,const FString& K,S47Dossier::EType Type,int32 Night){if(F&&S47Dossier::LaterOwn())F->TagEvidence(K,S47Dossier::EKind::RedMist,Type,Night);}
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 double Facing(const FVector& From,const FVector& To){return FMath::Atan2(To.X-From.X,To.Z-From.Z);}
 // The mist's thickness and its red light (the farm visit's ground haze, S47FarmSite: 60 m across and low; here sick-coloured).
 float Radial(int32 I,double K){return float(I==0?.03+.07*K:.06+.12*K);}
 float Height(int32 I,double K){return float(I==0?.12+.25*K:.2+.3*K);}
 FLinearColor Glow(int32 I,double K,double Pulse){return FLinearColor(.010f,.0012f,.0006f)*float((I==0?1.:1.6)*(.35+.65*Pulse)*(.5+.5*K));}
}

// ---------------------------------------------------------------- the place, for the test and F10
FString FS47Happenings::RedHillPlace() const
{
 if(!RedHillDevPlace.IsEmpty())return RedHillDevPlace;
 return M&&M->Freeform?FS47RedHill::PlaceFor(M->Freeform->Seed()):FString(FS47RedHill::Places[0]);
}
static bool S47RedHillTopOf(const US47Main* M,const FString& Id,double& OutX,double& OutZ)
{
 if(!M||!M->Freeform)return false;
 // Saucer Rock and the cairn are the land's own places (the cairn drifts: where it stands today); the bench is the catalogue's.
 if(M->Freeform->Places&&FS47Places::Def(Id)&&M->Freeform->Places->Spot(Id,OutX,OutZ))return true;
 const FS47EventPlace* Pl=M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Id):nullptr;if(!Pl)return false;
 OutX=Pl->X;OutZ=Pl->Z;return true;
}
bool FS47Happenings::RedHillTopAt(double& OutX,double& OutZ) const{return S47RedHillTopOf(M,RedHillPlace(),OutX,OutZ);}
bool FS47Happenings::RedHillFigure(double& OutX,double& OutZ) const
{
 if(!RHill.Up()||!RHillW||!RHillW->bFig)return false;
 OutX=RHillW->Fig.X;OutZ=RHillW->Fig.Y;return true;
}
bool FS47Happenings::RedHillFarAt(FVector& Out) const
{
 if(!RHillW||!RHillW->bFarW)return false;
 Out=RHillW->FarW;return true;
}
void FS47Happenings::DevRedHill(const FString& Place,bool bTest,int32 StripeOn)
{
 RedHillStop();
 bRedHillForced=true;bRedHillTest|=bTest;RedHillDevPlace=Place;RHill.Reset();
 if(StripeOn>0)RHill.LayStripe(StripeOn);
 UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill forced (%s) at %s"),bTest?TEXT("the game test"):TEXT("F10"),Place.IsEmpty()?TEXT("the seed's place"):*Place);
}
bool FS47Happenings::RedHillSource(FVector& OutAt,float& OutK) const
{
 if(RHill.MetNight()<=0||!M||!M->Freeform||!FS47RedHill::Enabled())return false;
 const double Clock=M->Freeform->Clock();
 const float K=FS47RedHill::SourceK(RHill.Up(),RHill.UpFor(),RHill.MetNight(),FS47FreeformSession::NightOf(Clock),NightHour(Clock));
 if(K<=0)return false;
 double Tx=0,Tz=0;
 const bool bTop=RHillW&&RHillW->bPlaceSet?S47RedHillTopOf(M,RHillW->Place,Tx,Tz):RedHillTopAt(Tx,Tz);
 if(!bTop||!WorldOf(Tx,Tz,OutAt))return false;
 OutK=K;return true;
}

// ---------------------------------------------------------------- tidying up
void FS47Happenings::RedHillStop()
{
 if(!RHillW)return;
 FS47RedHillWorld& W=*RHillW;
 if(IsEngineExitRequested()||GExitPurge){RHillW.Reset();return;}
 for(TWeakObjectPtr<ULocalFogVolumeComponent>& Fg:W.Fog)if(ULocalFogVolumeComponent* C=Fg.Get()){C->SetVisibility(false);C->SetHiddenInGame(true);}
 W.bFogShown=false;
 if(W.bGrade)if(UCameraComponent* C=W.Cam.Get())
 {
  FPostProcessSettings& S=C->PostProcessSettings;
  S.bOverride_ColorSaturationShadows=S.bOverride_ColorSaturationMidtones=S.bOverride_ColorSaturationHighlights=S.bOverride_ColorGainMidtones=false;
  S.ColorSaturationShadows=S.ColorSaturationMidtones=S.ColorSaturationHighlights=S.ColorGainMidtones=FVector4(1,1,1,1);
 }
 W.bGrade=false;
 const bool bM=IsValid(M);
 if(W.bSag&&bM&&IsValid(M->Night)&&M->Night->Flashlight)M->Night->Flashlight->Sag(0,S47RedHillPlayLocal::SagKey());
 W.bSag=false;W.SagNow=0;
 if(W.bLegs&&bM&&IsValid(M->Player))M->Player->MoveScale=1;
 W.bLegs=false;
 if(W.FaintStage>0&&bM&&IsValid(M->UI))M->UI->Fade(false);
 W.FaintStage=0;
 // The props, while the scene they were found in is the one there is.
 if(bM&&IsValid(M->Web.Get())&&W.CacheWeb.Get()==M->Web.Get())
  for(int32 I=0;I<FS47RedHillWorld::Slots;++I)if(W.Slot[I]&&W.bShown[I]){ShowProp(*W.Slot[I],false);W.bShown[I]=false;}
 W.bStripePosed=false;W.bFig=W.bFarW=false;W.Life.Reset();
}

// ---------------------------------------------------------------- scenario M
void FS47Happenings::StepRedHill(double Dt)
{
 using namespace S47RedHillPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!M->World||!M->Web||!M->Player)return;
 if(!RHillW)RHillW=MakeShared<FS47RedHillWorld>();
 FS47RedHillWorld& W=*RHillW;
 const double Clock=F->Clock(),H=NightHour(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const int32 Seed=F->Seed();
 US47Audio* A=M->Audio?M->Audio.Get():nullptr;
 // ---- the faint: dark, the time gone, the picture back (whatever else happens meanwhile) ----
 if(W.FaintStage==1&&M->T-W.FaintAt>1.4)
 {
  W.FaintStage=2;
  F->SpendTime(W.FaintMinutes*60.);
  const FString K=S47RedHillPlayLocal::Key(TEXT("faint"),FS47FreeformSession::NightOf(W.FaintClock));
  if(!F->HasFinding(K))F->RecordEvidence(K,FS47RedHill::FaintRecord(S47Hap::ClockText(W.FaintClock),S47Hap::ClockText(F->Clock()),int32(W.FaintMinutes)));
  if(F->NightLog)F->NightLog->Note(FS47RedHill::NightLogLine(2,S47Hap::ClockText(W.FaintClock)));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: down in the mist at %s, %.0f minutes gone: %s now"),*S47Hap::ClockText(W.FaintClock),W.FaintMinutes,*S47Hap::ClockText(F->Clock()));
  M->RequestAutosave();
 }
 else if(W.FaintStage==2&&M->T-W.FaintAt>4.5)
 {
  W.FaintStage=0;
  if(M->UI&&!(F->Taken&&F->Taken->Busy()))M->UI->Fade(false);
  if(A)A->Beep(220.f,.5f,.02f,0.f,TEXT("sine")); // (a ringing in the ears as the picture comes back)
 }
 // Nothing to do outside its nights with nothing of it drawn or held (the stripe's days and the counter's source aside: DoseAt asks that).
 {
  bool bAnyShown=false;for(const bool B:W.bShown)bAnyShown|=B;
  const bool bOpenNow=FS47RedHill::Enabled()&&(bRedHillTest||bRedHillForced||(F->RulesLive()&&!F->InTutorial()&&FS47RedHill::NightOpen(Night)));
  if(!bOpenNow&&!RHill.Up()&&!bAnyShown&&!W.bFig&&!W.bFarW&&!W.bFogShown&&!W.bGrade&&!W.bSag&&!W.bLegs&&W.FaintStage==0&&!FS47RedHill::StripeShown(RHill.StripeNight(),Night,H))return;
 }
 // ---- the props of this scene and area, found once ----
 if(W.CacheWeb.Get()!=M->Web.Get()||W.CacheArea!=LastArea)
 {
  W.CacheWeb=M->Web.Get();W.CacheArea=LastArea;
  for(int32 I=0;I<FS47RedHillWorld::Slots;++I){W.Slot[I]=nullptr;W.TryAt[I]=0;W.bShown[I]=false;}
  W.bStripePosed=W.bStripeNear=false;W.FogAt=FVector(1e9);
 }
 const auto Get=[this,&W](int32 Slot)->FProp*
 {
  if(W.Slot[Slot])return W.Slot[Slot];
  if(M->T<W.TryAt[Slot])return nullptr;
  W.TryAt[Slot]=M->T+3.;
  W.Slot[Slot]=Prop(S47RedHillPlayLocal::Kind(Slot));
  if(!W.Slot[Slot]&&Slot==BodySlot&&!W.bNoBodyLogged)
  {
   W.bNoBodyLogged=true;
   UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: no body for it in this build (Tom's private Tripo5 figure), the light and the mist are drawn without it, and nothing tall is seen or recorded"));
  }
  return W.Slot[Slot];
 };
 const auto Show=[this,&W](int32 Slot,bool bOn){if(W.Slot[Slot]&&W.bShown[Slot]!=bOn){ShowProp(*W.Slot[Slot],bOn);W.bShown[Slot]=bOn;}};
 // ---- the place ----
 if(!W.bPlaceSet||W.PlaceSeed!=Seed||W.PlaceDev!=RedHillDevPlace)
 {
  W.PlaceSeed=Seed;W.PlaceDev=RedHillDevPlace;W.Place=RedHillDevPlace.IsEmpty()?FS47RedHill::PlaceFor(Seed):RedHillDevPlace;W.bPlaceSet=true;
 }
 double TopX=0,TopZ=0;
 if(!S47RedHillTopOf(M,W.Place,TopX,TopZ))return;
 const FVector2D Top(TopX,TopZ);
 // ---- what the rules ask ----
 FS47RedHill::FIn In;In.Seed=Seed;In.Night=Night;In.Hour=H;In.bForced=bRedHillTest||bRedHillForced;
 In.bLive=bRedHillTest||bRedHillForced||(F->RulesLive()&&!F->InTutorial());
 const bool bMay=FS47RedHill::Enabled()&&In.bLive&&(In.bForced||FS47RedHill::ItsNight(Seed,Night))&&FS47RedHill::HourOpen(H);
 double Px=0,Pz=0;const bool bWhere=bMay&&PlayerRoad(Px,Pz);
 const FVector2D Me2(Px,Pz);
 const bool bDrive=Driving();
 if(bWhere)
 {
  In.TopM=FVector2D::Distance(Me2,Top);In.Player=Me2-Top;
  In.bOutside=bDrive||(Outdoors()&&!FS47FieldRadio::InSaroBuilding(M));
  In.bOnFoot=In.bOutside&&!bDrive;
  const FVector Me3=PlayerAt();
  const bool bAway=S47NightTiers::AwayOutdoors(LastArea,Me3.X,Me3.Z,bDrive,[&In]{return !In.bOutside;});
  In.bTierOk=S47NightTiers::AllowsAt(ES47Allowed::Full,FMath::Fmod(Clock,86400.)/3600.,Night,bAway);
 }
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(F->Taken&&F->Taken->Busy())&&W.FaintStage==0;
 // What is seen: the far point and the figure, each by its own light, a few times a second. The figure only with its body there: the glow
 // and the mist alone are not something tall going round (no record of it, no colour lost, nothing through the finder).
 W.SeeTick-=FMath::IsFinite(Dt)?Dt:0.;
 if(W.SeeTick<=0)
 {
  W.SeeTick=.1;
  W.bFarSeen=W.bFarW&&SeenLit(W.FarW,FS47RedHill::FarMaxM+80.,32,LitOwn);
  W.bSeen=RHill.Up()&&W.bFig&&W.bShown[BodySlot]&&SeenLit(W.FigW+FVector(0,2.3,0),FS47RedHill::SeenM,32,LitOwn);
 }
 In.bFarSeen=W.bFarSeen;In.bSeen=W.bSeen;
 In.FigureM=W.bFig&&bWhere?FVector2D::Distance(Me2,W.Fig):1e9;
 In.bFinder=M->FieldCamera&&M->FieldCamera->bRaised;
 const FS47Flashlight* Lamp=M->Night&&M->Night->Flashlight?M->Night->Flashlight.Get():nullptr;
 In.bLamp=Lamp&&Lamp->bOn&&!Lamp->Dead()&&!bDrive;
 In.bGeiger=GeigerBuilt()&&(GeigerUpFor>0||bGeigerHeld);In.GeigerDose=FMath::Max(0.f,Dose-(Survey.SleeveFrom>=0&&M&&M->Freeform?BodyExcess(M->Freeform->Clock()-Survey.SleeveFrom):0.f));
 // SNEAK-STAGED-20261202 (s47.scen.SneakStaged with s47.scen.Sneak): how plainly it makes the player out, on foot (crouched, lamp off: less)
 // (the player's own feet, measured here: faster than a creep and the bonus is gone, as ScenSeen has it)
 static FVector2D FeetWas(1e9,1e9);static double FeetMps=0;
 const FVector2D FeetNow=M->Player?FVector2D(M->Player->Pos.X,M->Player->Pos.Z):FVector2D(1e9,1e9);
 if(FeetWas.X<1e8&&FeetNow.X<1e8&&Dt>0)FeetMps+=(FVector2D::Distance(FeetNow,FeetWas)/Dt-FeetMps)*FMath::Min(1.,Dt*6.);
 FeetWas=FeetNow;
 In.SeenK=In.bOnFoot&&M->Player?S47Sneak::ScenSeen(M->Player->Sneak(),In.bLamp,FeetMps,S47Sneak::ScenOn()&&S47Sneak::StagedOn()):1.;
 // The night's danger count (the faint and the taking are the night's dangerous meeting), asked only while it is there.
 if(RHill.Up())
 {
  int32 Limit=1;
  if(F->Director&&M->Rhythm){FS47RhythmNow Rn;F->Director->FillRhythm(Rn);Limit=M->Rhythm->Data().DangerLimit(Rn.Day,Rn.AssessDay);}
  const int32 Tonight=F->Director?F->Director->DangerTonight():0;
  In.bDangerOk=Limit<0||Tonight<Limit;
  // The taking's gate, only when it is due (it logs each refusal); SCEN-JN-EARLY-20261122: never before night 22 (week two: no taking).
  if(RHill.TakeDue(Dt)&&S47EarlyJN::MayTake(Night)&&F->Taken)In.bTakeOk=F->Taken->Gate(false);
 }
 const FS47RedHill::EPhase Was=RHill.Phase();
 const FS47RedHill::FOut O=RHill.Step(Dt,In);
 // CRYPTID-QUIET-20261203 (S47Cryptid): the quiet round the hill while it is out, and the crew keeps off it
 if(bWhere&&In.TopM<600&&(RHill.Phase()==FS47RedHill::EPhase::Far||RHill.Phase()==FS47RedHill::EPhase::Up)){FVector CqAt;if(WorldOf(Top.X,Top.Y,CqAt))S47Cryptid::Hold(TEXT("redhill"),CqAt,uint8(S47Cryptid::FYield));}
 if(RHill.Phase()!=Was)
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill phase %s -> %s, night %d %s, at %s, the player %.0f m from the top%s"),FS47RedHill::PhaseName(Was),FS47RedHill::PhaseName(RHill.Phase()),Night,*S47Hap::ClockText(Clock),*W.Place,In.TopM,
   In.bOutside?TEXT(""):TEXT(" (not out of doors)"));
 const FString Clk=O.bStripeLaid||O.bFarSeenNow||O.bAppear||O.bSeenNow||O.bShapeFoot||O.bShapeClose||O.bFogIn||O.bLampNow||O.bGeigerNow||O.bWarn||O.bFaint||O.bTake||O.bLetBe||O.End!=FS47RedHill::EEnd::None?S47Hap::ClockText(Clock):FString();
 // ---- 1 the far point ----
 if(O.bFar&&bWhere)
 {
  double Frac=1;const FVector2D App=FS47RedHill::FarApparent(Me2,Top,Frac);
  FVector G,T3;
  if(WorldOf(App.X,App.Y,G)&&WorldOf(Top.X,Top.Y,T3))
  {
   const FVector EyeAt=Eye();
   W.FarW=FVector(G.X,FMath::Max(EyeAt.Y+(T3.Y+FS47RedHill::TopUpM-EyeAt.Y)*Frac,G.Y+2.5),G.Z);W.bFarW=true;
   if(FProp* P=Get(FarSlot)){PoseProp(*P,W.FarW,0);Show(FarSlot,O.bFarLit);}
  }
 }
 else if(W.bFarW){W.bFarW=false;Show(FarSlot,false);}
 if(O.bFarSeenNow)
 {
  F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("far"),Night),FS47RedHill::FarRecord(Clk,W.Place));
  if(F->Places&&FS47Places::Def(W.Place))F->Places->Hear(W.Place);
  if(F->NightLog)F->NightLog->Note(FS47RedHill::NightLogLine(0,Clk));
  Deed(TEXT("You saw a red light on the high ground."));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the far point seen from %.0f m (drawn %.0f m off)"),In.TopM,W.bFarW?FVector::Dist(W.FarW,Eye()):0.);
  M->RequestAutosave();
 }
 // ---- Dale's word, once on its night in the evening, on the walkie ----
 if(bMay&&W.WordNight!=Night&&H>=21.5&&H<23.5&&M->T>=W.WordTry&&M->FieldRadio.IsValid()&&!FS47FieldRadio::DaleOnAir(M))
 {
  W.WordTry=M->T+5.;
  const FString WordKey=S47RedHillPlayLocal::Key(TEXT("word"),Night);
  if(F->HasFinding(WordKey))W.WordNight=Night; // (said before a restart or a load this night: the record is kept, not said again)
  else if(M->FieldRadio->Message(TEXT("DALE: ")+FS47RedHill::DaleLine(W.Place),true))
  {
   W.WordNight=Night;
   F->RecordEvidence(WordKey,FString::Printf(TEXT("Dale on the walkie: \"%s\""),*FS47RedHill::DaleLine(W.Place)));
   if(F->Places&&FS47Places::Def(W.Place))F->Places->Hear(W.Place);
   UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: Dale's word on the walkie, night %d"),Night);
  }
 }
 // ---- 2 the stripe, from ten on its night and for two days after; found with the lamp by night, plainly by day ----
 const bool bStripe=FS47RedHill::StripeShown(RHill.StripeNight(),Night,H)&&FS47RedHill::Enabled()&&PlayerRoad(Px,Pz)&&FVector2D::Distance(FVector2D(Px,Pz),Top)<900.;
 if(bStripe)
 {
  // Laid once on the ground as the land has it from afar, and once more when the player comes near (their own floor under it).
  const bool bNearNow=FVector2D::Distance(FVector2D(Px,Pz),Top)<300.;
  if(!W.bStripePosed||(bNearNow&&!W.bStripeNear))
  {
   bool bAll=true;W.bStripeNear=bNearNow;
   for(int32 S=0;S<FS47RedHill::StripeSegs;++S)
   {
    FProp* P=Get(StripeSlot+S);if(!P){bAll=false;continue;}
    const FVector2D Mid=FS47RedHill::StripeSegAt(Seed,Top,S),Dir=FS47RedHill::StripeDir(Seed,Top)*(FS47RedHill::StripeSegM*.5);
    FVector Mw,Aw,Bw;
    if(!WorldOf(Mid.X,Mid.Y,Mw)||!WorldOf(Mid.X-Dir.X,Mid.Y-Dir.Y,Aw)||!WorldOf(Mid.X+Dir.X,Mid.Y+Dir.Y,Bw)){bAll=false;continue;}
    PoseProp(*P,Mw,Facing(Aw,Bw),FS47RedHill::SlopeTilt(Aw,Bw));Show(StripeSlot+S,true);
   }
   W.bStripePosed=bAll;
  }
  // Found: on foot, near a segment, seen in the lamp (by night) or by the day.
  W.StripeTick-=Dt;
  if(W.StripeTick<=0)
  {
   W.StripeTick=.2;W.bStripeSeen=false;
   if(!bDrive&&M->Night)for(int32 S=0;S<FS47RedHill::StripeSegs&&!W.bStripeSeen;++S)
   {
    const FVector2D Mid=FS47RedHill::StripeSegAt(Seed,Top,S);FVector Mw;
    if(FVector2D::Distance(Mid,FVector2D(Px,Pz))<FS47RedHill::StripeSegM*.5+5.&&WorldOf(Mid.X,Mid.Y,Mw))W.bStripeSeen=SeenLit(Mw+FVector(0,.15,0),14,45,LitGround);
   }
  }
  W.StripeSeenFor=W.bStripeSeen?W.StripeSeenFor+Dt:0.;
  if(W.StripeSeenFor>=1.)
  {
   const int32 SN=RHill.StripeNight();
   const bool bDay=Daylight(Clock);
   const FString K=S47RedHillPlayLocal::Key(bDay?TEXT("morning"):TEXT("stripe"),SN);
   if(!F->HasFinding(K))
   {
    F->RecordEvidence(K,bDay?FS47RedHill::MorningRecord(S47Hap::ClockText(Clock)):FS47RedHill::StripeRecord(S47Hap::ClockText(Clock)));
    S47RedHillPlayLocal::DossierTag(F,K,S47Dossier::EType::Ground,SN);
    Deed(bDay?TEXT("You walked the line of dead grass up the slope by daylight."):TEXT("You found a line of dead grass up the slope."));
    UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the stripe found %s (laid night %d)"),bDay?TEXT("by daylight"):TEXT("in the lamp"),SN);
    M->RequestAutosave();
   }
  }
 }
 else
 {
  for(int32 S=0;S<FS47RedHill::StripeSegs;++S)Show(StripeSlot+S,false);
  W.bStripePosed=W.bStripeNear=false;W.StripeSeenFor=0;
 }
 if(O.bStripeLaid)UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the stripe laid at %s, night %d, at %s"),*Clk,Night,*W.Place);
 // ---- 3 the figure, its red face, the mist ----
 if(RHill.Up()&&bWhere)
 {
  const double R=FS47RedHill::OrbitFor(W.Place);
  const FVector2D Off=FS47RedHill::OrbitAt(RHill.Angle(),R);
  W.Fig=Top+Off;
  const FVector2D Ahead=W.Fig+FVector2D(-Off.Y,Off.X).GetSafeNormal()*RHill.OrbitWay();
  FVector Foot,AheadW;
  if(WorldOf(W.Fig.X,W.Fig.Y,Foot)&&WorldOf(Ahead.X,Ahead.Y,AheadW))
  {
   Foot.Y+=FS47RedHill::BobAt(RHill.Age());W.FigW=Foot;W.bFig=true;
   const double YawT=Facing(Foot,AheadW),YawP=Facing(Foot,PlayerAt());
   const double Yaw=YawT+RHill.FaceK()*FMath::UnwindRadians(YawP-YawT);
   // FIGURE-LIFE-20261122: with the eye near (and s47.scen.Life), its breath, a slow bob of its own over the float (3 to 6 cm, another
   // period than BobAt's), a slow sway and a small lean into its round, the turn held to its rate (its sweep turns in a second; the cap
   // takes the jump out of the blend when the two ways cross behind it); its red face where the face is drawn, swelling a little with
   // the breath. Worked out at most 30 times a second (it moves each frame, as before). Otherwise exactly as before.
   FProp* Bp=Get(BodySlot);
   const bool bLife=Bp&&S47FigureLife::Live(S47FigureLife::Enabled(),true,FVector::Distance(PlayerAt(),Foot));
   if(bLife)W.Life.Use(S47FigureLife::EKind::Flatwoods,S47FigureLife::SeedFor(Seed,S47FigureLife::EKind::Flatwoods,0));
   else W.Life.Reset();
   const bool bLifePose=bLife&&W.Life.Step(Dt,Foot,Yaw);
   if(FProp* P=Bp)
   {
    if(bLife){if(bLifePose){const S47FigureLife::FPose& L=W.Life.Pose();PoseLife(*P,L.Foot,L.Yaw,L.Tilt,L.Scale);}}
    else PoseProp(*P,Foot,Yaw);
    Show(BodySlot,true);
    PropSheen(*P,0x6a1c12,float(.06+.10*O.Pulse)); // (its own red, coming and going with the light: it reads in the dark)
   }
   if(FProp* G=Get(GlowSlot))
   {
    if(bLife)
    {
     const S47FigureLife::FPose& L=W.Life.Pose();
     PoseLife(*G,L.On(FVector(0,FS47RedHill::FaceUpM,FS47RedHill::FaceOutM)),L.Yaw,FQuat::Identity,FVector(1));Show(GlowSlot,true);
     PropLamps(*G,float((.15+1.1*O.Pulse)*(1.+.1*L.Breath)));
    }
    else
    {
     const FVector Face=Foot+FVector(0,FS47RedHill::FaceUpM,0)+FVector(FMath::Sin(Yaw),0,FMath::Cos(Yaw))*FS47RedHill::FaceOutM;
     PoseProp(*G,Face,Yaw);Show(GlowSlot,true);PropLamps(*G,float(.15+1.1*O.Pulse));
    }
   }
   // The mist round the top: two volumes of its own, made once in this scene, set a few times a second.
   AS47Web* Wb=M->Web.Get();
   if(W.FogWeb.Get()!=Wb){W.Fog[0].Reset();W.Fog[1].Reset();W.FogWeb=Wb;W.FogSet[0]=W.FogSet[1]=W.GlowSet[0]=W.GlowSet[1]=-1;}
   for(int32 I=0;I<2;++I)if(!W.Fog[I].IsValid())
   {
    auto* C=NewObject<ULocalFogVolumeComponent>(Wb,MakeUniqueObjectName(Wb,ULocalFogVolumeComponent::StaticClass(),FName(I==0?TEXT("S47RedHillMist"):TEXT("S47RedHillMistCore"))));
    C->SetupAttachment(Wb->GetRootComponent());C->SetMobility(EComponentMobility::Movable);
    C->SetHeightFogFalloff(400.f);C->SetFogAlbedo(FLinearColor(.62f,.60f,.48f));C->SetFogPhaseG(.35f);
    C->SetVisibility(false);C->SetHiddenInGame(true);C->RegisterComponent();W.Fog[I]=C;W.FogSet[I]=W.GlowSet[I]=-1;W.FogAt=FVector(1e9);
   }
   FVector TopW;
   if(WorldOf(Top.X,Top.Y,TopW))
   {
    TopW.Y+=1.;
    if(!TopW.Equals(W.FogAt,.05))
    {
     W.FogAt=TopW;
     if(ULocalFogVolumeComponent* C=W.Fog[0].Get()){C->SetWorldLocation(S47Three::ToUE(TopW));C->SetWorldScale3D(FVector(FS47RedHill::FogM*1.25/5.,FS47RedHill::FogM*1.25/5.,1.1));}
     if(ULocalFogVolumeComponent* C=W.Fog[1].Get()){C->SetWorldLocation(S47Three::ToUE(TopW));C->SetWorldScale3D(FVector(FS47RedHill::CoreM*2.6/5.,FS47RedHill::CoreM*2.6/5.,.9));}
    }
    if(!W.bFogShown){W.bFogShown=true;for(TWeakObjectPtr<ULocalFogVolumeComponent>& Fg:W.Fog)if(ULocalFogVolumeComponent* C=Fg.Get()){C->SetHiddenInGame(false);C->SetVisibility(true);}}
    W.FogTick-=Dt;
    if(W.FogTick<=0)
    {
     W.FogTick=.125;
     for(int32 I=0;I<2;++I)if(ULocalFogVolumeComponent* C=W.Fog[I].Get())
     {
      if(FMath::Abs(W.FogSet[I]-O.Fog)>.01){W.FogSet[I]=O.Fog;C->SetRadialFogExtinction(Radial(I,O.Fog));C->SetHeightFogExtinction(Height(I,O.Fog));}
      if(FMath::Abs(W.GlowSet[I]-O.Pulse)>.04){W.GlowSet[I]=O.Pulse;C->SetFogEmissive(Glow(I,O.Fog,O.Pulse));}
     }
    }
   }
  }
 }
 else if(W.bFig||W.bFogShown||W.bShown[BodySlot]||W.bShown[GlowSlot])
 {
  W.bFig=false;W.bSeen=false;W.Life.Reset();
  Show(BodySlot,false);Show(GlowSlot,false);
  for(TWeakObjectPtr<ULocalFogVolumeComponent>& Fg:W.Fog)if(ULocalFogVolumeComponent* C=Fg.Get()){C->SetVisibility(false);C->SetHiddenInGame(true);}
  W.bFogShown=false;
 }
 if(O.bAppear)
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: it is there at %s, going round %s at %.0f m, the player %.0f m off (night %d %s)%s"),*W.Place,RHill.OrbitWay()>0?TEXT("one way"):TEXT("the other"),FS47RedHill::OrbitFor(W.Place),In.TopM,Night,*Clk,
   W.Slot[BodySlot]?TEXT(""):TEXT(" (no body in this build yet)"));
 // The light's beat, felt more than heard, the nearer the stronger.
 if(O.bThump&&A&&In.TopM<260.)
 {
  const float G=float(.055*(1.-In.TopM/260.));
  // SCEN-SOUNDS-20261122: the double heartbeat of the approved scenario pack, low-passed so it is felt (nearer, stronger); s47.scen.OwnSounds 0: the two sine beats.
  const FString Own=S47ScenSounds::Own(A,TEXT("scenHeartbeatPair"));
  if(!Own.IsEmpty()){FS47Sound S;S.Gain=float(.9*(1.-In.TopM/260.));S.Rate=1.f;S.Lp=420;A->Sfx(Own,S);}
  else{A->Beep(46.f,.16f,G,0.f,TEXT("sine"));A->Beep(46.f,.12f,G*.6f,.26f,TEXT("sine"));}
 }
 // ---- 4 the choices and what they leave ----
 if(O.bSeenNow)
 {
  F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("seen"),Night),FS47RedHill::SeenRecord(Clk,W.Place));
  S47RedHillPlayLocal::DossierTag(F,S47RedHillPlayLocal::Key(TEXT("seen"),Night),S47Dossier::EType::Shape,Night);
  Deed(TEXT("You saw something tall going round the top of the hill in a red mist."));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: seen at %.0f m (night %d %s)"),In.FigureM,Night,*Clk);
  M->RequestAutosave();
 }
 if(O.bShapeFoot){F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("shape"),Night),FS47RedHill::ShapeFootRecord(Clk));S47RedHillPlayLocal::DossierTag(F,S47RedHillPlayLocal::Key(TEXT("shape"),Night),S47Dossier::EType::Shape,Night);Deed(TEXT("You looked at the light on the hill through the camera from the foot of the slope."));UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the outline through the finder at %.0f m (SHAPE)"),In.FigureM);}
 // SNEAK-STAGED-20261202: its light turned on the player and passed over them: felt (a held heartbeat), and the colour stays
 if(O.bPassedOver)
 {
  S47Felt::DangerThought(M,TEXT("Its light went over me and on. It didn't see me."));
  S47Rumble::Pulse(M,.4f,.6f,S47Rumble::Heartbeat);
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: its look passed over the low, dark player at %.0f m (share %.2f, reach %.0f m)"),In.FigureM,In.SeenK,FS47RedHill::ColourFor(In.SeenK));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: scen M seen late (low, dark): share %.2f (s47.scen.SneakStaged)"),In.SeenK); // SNEAK-REST-20261204: the shared line for N-14's test
 }
 if(O.bShapeClose){F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("collar"),Night),FS47RedHill::CollarRecord(Clk));S47RedHillPlayLocal::DossierTag(F,S47RedHillPlayLocal::Key(TEXT("collar"),Night),S47Dossier::EType::Shape,Night);Deed(TEXT("You looked at it close through the camera, in the mist."));UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the collar through the finder at %.0f m (SHAPE)"),In.FigureM);}
 if(O.bFogIn)
 {
  if(F->Attention)F->Attention->Add(1.5,TEXT("red mist"));
  if(F->NightLog)F->NightLog->Note(FS47RedHill::NightLogLine(1,Clk));
  Deed(TEXT("You walked up into the red mist."));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: into the mist at %.0f m from the top (night %d %s)"),In.TopM,Night,*Clk);
 }
 if(O.bLampNow){F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("lamp"),Night),FS47RedHill::LampRecord(Clk));S47RedHillPlayLocal::DossierTag(F,S47RedHillPlayLocal::Key(TEXT("lamp"),Night),S47Dossier::EType::Lamp,Night);UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the lamp sagged in the mist (LAMP)"));}
 if(O.bGeigerNow){F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("geiger"),Night),FS47RedHill::GeigerRecord(Clk));S47RedHillPlayLocal::DossierTag(F,S47RedHillPlayLocal::Key(TEXT("geiger"),Night),S47Dossier::EType::Geiger,Night);UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the counter near the top reads %.2f (GEIGER)"),Dose);}
 if(O.bWarn)
 {
  // 1.5 s before: the light stops beating and holds (FOut::Pulse), a low tone under it, the edges close in (below; not with the sickness switched off).
  // SCEN-SOUNDS-20261122: the low tone stays; over it the pack's rising warning (1.6 s, as long as the warning) in place of the 110 Hz sine; s47.scen.OwnSounds 0: both sines as before.
  if(A)
  {
   A->Beep(55.f,float(FS47RedHill::WarnSeconds),.07f,0.f,TEXT("sine"));
   const FString Own=S47ScenSounds::Own(A,TEXT("scenWarningRise"));
   if(!Own.IsEmpty()){FS47Sound S;S.Gain=.7f;S.Rate=1.f;A->Sfx(Own,S);}
   else A->Beep(110.f,float(FS47RedHill::WarnSeconds),.035f,0.f,TEXT("sine"));
  }
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the warning (%s), %.1f s in the mist"),O.WarnKind==2?TEXT("the middle"):TEXT("the sickness"),RHill.Dose());
 }
 if(O.bWarnOff)UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: out of it in time, the warning called off"));
 if(O.bLetBe)
 {
  F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("letbe"),Night),FS47RedHill::LetBeRecord(Clk));
  if(F->NightLog)F->NightLog->Note(FS47RedHill::NightLogLine(3,Clk));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: the middle's taking not allowed (danger %s, gate %s): it goes on round"),In.bDangerOk?TEXT("open"):TEXT("spent"),In.bTakeOk?TEXT("open"):TEXT("shut"));
 }
 if(O.bFaint)
 {
  W.FaintStage=1;W.FaintAt=M->T;W.FaintClock=Clock;
  W.FaintMinutes=FMath::RoundToDouble(FMath::Lerp(FS47RedHill::FaintMinMinutes,FS47RedHill::FaintMaxMinutes,double(FS47NightRhythm::Roll(Seed,Night,0x52484654u))));
  if(M->UI)M->UI->Fade(true);
  if(A)A->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.8f,.Rate=.8f});
  if(F->Director)F->Director->NoteDanger(); // the night's dangerous meeting
  if(F->Attention)F->Attention->Add(2.5,TEXT("down in the red mist"));
  Deed(TEXT("You went down in the red mist on the hill."));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: down in the mist (night %d %s), %.0f minutes to go, counted as tonight's dangerous meeting (%d tonight)"),Night,*Clk,W.FaintMinutes,F->Director?F->Director->DangerTonight():0);
 }
 if(O.bTake)
 {
  const int32 DangerBefore=F->Director?F->Director->DangerTonight():0;
  const bool bTook=F->Taken&&F->Taken->TakeNow(ES47Taker::Ridge,TEXT("The high ground, in the red mist"),false);
  if(bTook&&F->Director&&F->Director->DangerTonight()==DangerBefore)F->Director->NoteDanger(); // (TakeNow counts it through the rhythm; if that did not, it is counted here)
  Deed(TEXT("You stood in the middle of the red mist."));
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill: from the middle of the mist (%s) at night %d %s"),bTook?TEXT("FS47Taken::TakeNow(Ridge)"):TEXT("the taking was refused: nothing taken"),Night,*Clk);
  M->RequestAutosave();
 }
 if(O.End!=FS47RedHill::EEnd::None)
 {
  UE_LOG(LogS47RedHill,Display,TEXT("S47: red hill over (%s), night %d %s"),FS47RedHill::EndName(O.End),Night,*Clk);
  if(O.End==FS47RedHill::EEnd::Spared&&!F->HasFinding(S47RedHillPlayLocal::Key(TEXT("spared"),Night))){F->RecordEvidence(S47RedHillPlayLocal::Key(TEXT("spared"),Night),FS47RedHill::SparedRecord(Clk));M->RequestAutosave();}
 }
 // ---- the sickness and the look on the player: the picture, the breath and the edges, the legs, the lamp ----
 // s47.scen.RedHillNausea 0 takes the sickness off the player (the tint, the breath and edges, the warnings' too, the legs); the colour
 // going while it looks at them is its look, not the sickness, and stays.
 const bool bNausea=FS47RedHill::Nausea();
 const double Sick=bNausea?O.Sick:0.,Desat=O.Desat;
 const bool bTakenNow=F->Taken&&F->Taken->Busy();
 if(!W.Cam.IsValid()||W.CamOf.Get()!=M->Player.Get()){W.Cam=M->Player->FindComponentByClass<UCameraComponent>();W.CamOf=M->Player.Get();}
 if(UCameraComponent* C=W.Cam.Get())
 {
  FPostProcessSettings& S=C->PostProcessSettings;
  if((Sick>.004||Desat>.004)&&!bTakenNow)
  {
   // The midtones', shadows' and highlights' saturation multiply the station's own (S47StationLook sets the global one): the look is kept.
   const double Sat=(1.-.9*Desat)*(1.-.35*Sick);
   S.bOverride_ColorSaturationShadows=S.bOverride_ColorSaturationMidtones=S.bOverride_ColorSaturationHighlights=S.bOverride_ColorGainMidtones=true;
   S.ColorSaturationShadows=S.ColorSaturationMidtones=S.ColorSaturationHighlights=FVector4(Sat,Sat,Sat,1);
   S.ColorGainMidtones=FVector4(1.-.04*Sick,1.+.05*Sick,1.-.10*Sick,1); // a sick yellow-green
   W.bGrade=true;
  }
  else if(W.bGrade)
  {
   S.bOverride_ColorSaturationShadows=S.bOverride_ColorSaturationMidtones=S.bOverride_ColorSaturationHighlights=S.bOverride_ColorGainMidtones=false;
   S.ColorSaturationShadows=S.ColorSaturationMidtones=S.ColorSaturationHighlights=S.ColorGainMidtones=FVector4(1,1,1,1);
   W.bGrade=false;
  }
 }
 if(M->Stress&&!bTakenNow&&bNausea)
 {
  if(RHill.Warning())M->Stress->Startle(.95);
  else if(Sick>.05)M->Stress->Startle(.3+.6*Sick);
 }
 if(W.FaintStage>0&&!bTakenNow){M->Player->MoveScale=0;W.bLegs=true;} // (down: nobody walks)
 else if(Sick>.05&&!bTakenNow&&!bDrive){M->Player->MoveScale=1.-.45*Sick;W.bLegs=true;}
 else if(W.bLegs){if(!bTakenNow)M->Player->MoveScale=1;W.bLegs=false;}
 if(M->Night&&M->Night->Flashlight)
 {
  const double Want=RHill.Up()&&In.bOnFoot&&In.TopM<=FS47RedHill::FogM*1.3?.7*O.Fog:0.;
  if(FMath::Abs(Want-W.SagNow)>.02||(Want==0&&W.bSag))
  {
   M->Night->Flashlight->Sag(Want,SagKey());W.SagNow=Want;W.bSag=Want>0;
  }
 }
}
