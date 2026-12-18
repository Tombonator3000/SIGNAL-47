#include "S47Happenings.h"
#include "S47DogReal.h"
#include "S47Album.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47ScenSounds.h"
#include "S47Dossier.h"
#include "S47CalicheAccess.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Inter.h"
#include "S47LandLineShack.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTiers.h"
#include "S47Places.h"
#include "S47Rhythm.h"
#include "S47Siege.h"
#include "S47Cryptid.h"
#include "S47Sneak.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Three.h"
#include "S47TownSites.h"
#include "S47Tripo5.h"
#include "S47Truck.h"
#include "S47Visitors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Siege,Log,All);

// SCEN-SIEGE-20261122 (S47Siege.h): scenario L in the world. What FS47Siege says is drawn with what the game has: Tom's static figure
// (the prop glimpse_kelly, S47Tripo5; a second body of the same mesh of its own here, for two at once), the truck's own frame (FS47Truck:
// its windows, its hood, its tailgate) or the line shack's (S47LandLineShack: its window, its doorway, its back door), Baca's place
// (S47TownSites' "baca": his door, his roof, the trough, the field), lamps of its own (the warm light in the field, Baca's kitchen
// window, the flash at his door), the board and plank the player shuts the shack with, the sounds the game has (the gravel steps on
// a roof as S47RoofSteps plays them, the metal tap, the dog, DevWaves' shotgun takes), the album's frames, the tiers, the night's
// danger count, FS47Taken and its gate, the records. Nothing of it is built until a siege's night needs it, and then once.
// SCEN-DOSSIER-JN-20261122: what the player gets of them (SHAPE at the glass and on film, TAPE, GROUND under the openings, ANIMALS: the
// dog) goes in the dossier file of the small ones at the siege (S47Dossier::EKind::Siege; the prints by the night they stood there;
// s47.dossier.Later 0: the night's records only, as before).
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
struct FS47SiegeWorld
{
 using EShelter=FS47Siege::EShelter;
 static constexpr int32 NOpen=FS47Siege::MostOpen,NShown=FS47Siege::MostShown,PrintPieces=2*NOpen*2;
 // The shelter's frame this frame, in the three-space of the area the player is in: where a figure stands at each opening, the point
 // the opening is looked at by, which are there (Exists) and which can be looked at from inside (Sees); the roof over the player.
 EShelter Kind=EShelter::None,FrameKind=EShelter::None,LastKind=EShelter::None;
 FVector Foot[NOpen],Look[NOpen];
 FVector2D RoadFoot[NOpen];
 uint32 Exists=0,Sees=0;
 FVector Roof=FVector::ZeroVector,Eye=FVector::ZeroVector,Fwd=FVector(0,0,-1);
 bool bFrame=false;
 // What is drawn of its own: the second body and its pale; the warm light in the field; Baca's kitchen window (a lit pane and its
 // lamp) and the flash at his door; the hen; the prints; the shack's board and plank (usable: the board over the window, the plank
 // across the back door), wanted shut and how far across (0 open, 1 shut, ShutSeconds to go across).
 TWeakObjectPtr<UStaticMeshComponent> Body2,Pane,Board,Plank;
 TWeakObjectPtr<UMaterialInstanceDynamic> Sheen2;
 TWeakObjectPtr<USpotLightComponent> Key2; // the second body's own night light (its lighting channel 1, as the first body's FarBeam)
 TWeakObjectPtr<UPointLightComponent> Glow,Kitchen,Muzzle;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Hen,Prints;
 bool bBuilt=false,bBuildTried=false,bUsable=false,bBodyMissing=false;
 bool bBoardWant=false,bPlankWant=false;double BoardK=0,PlankK=0;
 // Where each drawn figure stands now (three-space), and whether it is drawn; its jolt (Baca's shot), its light (a flash on it).
 FVector FigAt[NShown];bool bFig[NShown]={false,false};
 double Jolt[NShown]={0,0},LitK[NShown]={0,0};
 // Stillness, the album's count, the flash at the door, the shot's second barrel, the lured picture, the one out in the dark.
 FVector LastFwd=FVector::ZeroVector,LastEye=FVector::ZeroVector;bool bHadLast=false;
 int32 Shots=-1;
 double MuzzleAge=-1,SecondIn=-1,LuredFor=-1;
 FVector OutAt=FVector::ZeroVector;bool bOutAt=false;
 // The taking: asked of the gate once an outing, and ours until it is over (then the porch).
 bool bGateAsked=false,bGateOk=false,bOursTaking=false;
 int32 IdleNight=0,WordNight=0;double CallTry=0,WordTry=0;
 bool bShotLoaded=false,bAny=false;
 // What is looked up once, not every frame: the place (the seed's, or the one forced), Baca's site, where the shack stands tonight.
 FString PlaceNow,PlaceDev;int32 PlaceSeed=-1,SpotNight=-1;bool bPlaceSet=false;
 // The place's catalogue entry, found once for the catalogue it is in (FS47EventPlaces keeps its entries where they are: they only move).
 const FS47EventPlace* Pl=nullptr;TWeakPtr<FS47EventPlaces> PlOf;
 const S47TownSites::FSite* Site=nullptr;bool bSiteLooked=false;
 FVector2D ShackSpot=FVector2D::ZeroVector;
 TSharedPtr<uint8> Alive=MakeShared<uint8>(0);
 // FIGURE-LIFE-20261122 (S47FigureLife, s47.scen.Life): each body's breath, sway and capped turn to the eye (a move to another opening is a
 // cut: there at once, facing in). Not saved: shown again it starts still.
 S47FigureLife::FLife Life[NShown];
 FS47SiegeWorld(){for(int32 J=0;J<NOpen;++J){Foot[J]=Look[J]=FVector::ZeroVector;RoadFoot[J]=FVector2D::ZeroVector;}for(int32 S=0;S<NShown;++S)FigAt[S]=FVector::ZeroVector;}
};
namespace S47SiegePlayLocal
{
 using EShelter=FS47Siege::EShelter;
 const TCHAR* const Body=TEXT("glimpse_kelly");
 // SCEN-JN-LOOK-20261122 (d173, L's 02-window: «a flat uniform grey silhouette, like an unlit cutout»): the figure was drawn with only
 // the added unlit pale over it (PropSheen, .14 of a near-white) and no light on it at a window at night, so the pale was all there
 // was of it. Now Tom's figure keeps its own skin and is lit: a night light on the body alone (lighting channel 1: FProp::FarBeam for
 // the first body, Key2 for the second), from above and on the side of the one looking, NightCd at rest and LitCd more while a light
 // is on it (the flash, the lamp, the truck's lights: LitK); the pale only a trace, so the ears' outline holds against the dark.
 constexpr uint32 Pale=0xb4bbb0;
 constexpr double PaleBase=.02,PaleLit=.06;
 constexpr double NightCd=180,LitCd=2600,KeyBackM=2.4,KeyUpM=4.2,KeyRadiusM=1.1,KeyAimUp=.55;
 const FLinearColor KeyColour(1.f,.9f,.72f); // (the first body's FarBeam has this colour: the two alike)
 // Where the night light comes from for a figure at At seen from Eye, and the point on it aimed at.
 FVector KeyFrom(const FVector& At,const FVector& Eye){const FVector Flat=FVector(Eye.X-At.X,0,Eye.Z-At.Z).GetSafeNormal();return At+Flat*KeyBackM+FVector(0,KeyUpM,0);}
 // A spot on the second body alone from From onto Aim, Cd candelas (0: off), as FS47Happenings::PropBeam aims the first body's.
 void AimKey(USpotLightComponent* Sp,const FVector& From,const FVector& Aim,double Cd)
 {
  if(!Sp)return;
  const bool bLit=Cd>1.&&FMath::IsFinite(Cd);
  if(bLit)
  {
   const double Dist=FMath::Max(1.,(Aim-From).Size());
   const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(KeyRadiusM/Dist)))+1.f;
   Sp->SetWorldLocationAndRotation(S47Three::ToUE(From),(S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
   Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
  }
  else Sp->SetIntensity(0.f);
  if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
 }
 constexpr double ShutSeconds=2.5;                   // the board or the plank going across
 constexpr double LookDeg=26,LookM=8,RoofLookDeg=9,RoofLookM=70;
 constexpr double StillDegPerS=22,StillMps=.3;
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("siege_%s_d%d"),What,Night);}
 // SCEN-DOSSIER-JN-20261122: into the dossier, once a key (FS47FreeformSession::TagEvidence refuses one it has)
 void DossierTag(FS47FreeformSession* F,const FString& K,S47Dossier::EType Type,int32 Night){if(F&&S47Dossier::LaterOwn())F->TagEvidence(K,S47Dossier::EKind::Siege,Type,Night);}
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 double AngleDeg(const FVector& Fwd,const FVector& To){return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Fwd.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)));}
 // Baca's place, the site's own metres (S47TownSites' "baca": the house x -13 to -3, z -4 to 4, its porch side south; the shed; the round
 // stock tank at 4, 13).
 constexpr double RoofX=-6.,RoofZ=3.7,RoofUp=3.6,DoorX=-8.,DoorZ=4.05,KitchenX=-11.3,KitchenZ=4.07,KitchenUp=1.55,PorchX=-8.,PorchZ=5.2;
 constexpr double HenX=6.9,HenZ=13.6,FieldX=-34.,FieldZ=26.,DogX=-8.,DogZ=4.3;
 // The truck's own metres (FS47Truck: origin on the ground at its middle, -z forward, the driver at -x): where a figure stands at its
 // two windows (up on the step), in front of its hood and behind its tailgate (up on the bumper), and the glass looked at.
 constexpr double SideOut=.32,SideUp=.45,SideZ=.1,GlassUp=1.45,EndOut=.3,EndUp=.3,HoodLookUp=1.25,CabRoofUp=1.95;
 // The line shack's (S47LandLineShack: x east, z south, its middle at the place): outside its window (on the foundation stones), in
 // front of its doorway, outside its back door; the board inside the window, the plank inside the back door.
 constexpr double WinOut=.42,WinLift=.32,DoorOut=.38,BackOut=.45,ShackRoofUp=2.6;
 // Sounds: the roof as S47RoofSteps plays its gravel steps, quick and small; the glass.
 const TCHAR* const Gravel[]={TEXT("stepGravel0"),TEXT("stepGravel1"),TEXT("stepGravel2"),TEXT("stepGravel3"),TEXT("stepGravel4")};
 // Baca's shotgun: DevWaves' own takes (Content/DevWaves/Audio, staged), kept here under their own keys; without them the game's thud.
 const TCHAR* const ShotTakes[]={TEXT("shot_transient"),TEXT("shot_body"),TEXT("shot_tail_yard")};
}

FString FS47Happenings::SiegePlace() const
{
 if(!SiegeDevPlace.IsEmpty())return SiegeDevPlace;
 return M&&M->Freeform?FS47Siege::PlaceFor(M->Freeform->Seed()):FString(FS47Siege::Places[0]);
}
void FS47Happenings::DevSiege(const FString& Place)
{
 bSiegeTest=true;SiegeDevPlace=Place;SiegeS.Reset();bSiegeTaking=false;
 if(SiegeW){SiegeW->bBoardWant=SiegeW->bPlankWant=false;SiegeW->BoardK=SiegeW->PlankK=0;SiegeW->Shots=-1;SiegeW->LuredFor=SiegeW->MuzzleAge=SiegeW->SecondIn=-1;SiegeW->bOutAt=SiegeW->bGateAsked=SiegeW->bOursTaking=false;SiegeW->LastKind=FS47Siege::EShelter::None;}
 UE_LOG(LogS47Siege,Display,TEXT("S47: siege: forced (test or F10), the place %s"),*SiegePlace());
}
FS47Siege::EShelter FS47Happenings::SiegeShelter() const{return SiegeW?SiegeW->Kind:FS47Siege::EShelter::None;}
bool FS47Happenings::SiegeOpening(int32 Opening,FVector& OutFoot,FVector& OutLook) const
{
 if(!SiegeW||!SiegeW->bFrame||Opening<0||Opening>=FS47Siege::MostOpen||!(SiegeW->Exists&(1u<<Opening)))return false;
 OutFoot=SiegeW->Foot[Opening];OutLook=SiegeW->Look[Opening];return true;
}
bool FS47Happenings::SiegeFigure(int32 Slot,FVector& Out) const
{
 if(!SiegeW||Slot<0||Slot>=FS47Siege::MostShown||!SiegeW->bFig[Slot])return false;
 Out=SiegeW->FigAt[Slot];return true;
}
bool FS47Happenings::SiegeShut(int32 Opening) const
{
 if(Opening==1)return S47LandLineShack::Available()&&S47LandLineShack::DoorOpenK()<.1;
 if(!SiegeW)return false;
 return Opening==0?SiegeW->BoardK>=.98:Opening==2?SiegeW->PlankK>=.98:false;
}
void FS47Happenings::SiegeSetShut(int32 Opening,bool bShut)
{
 if(!SiegeW)SiegeW=MakeShared<FS47SiegeWorld>();
 if(Opening==0)SiegeW->bBoardWant=bShut;else if(Opening==2)SiegeW->bPlankWant=bShut;
}
void FS47Happenings::SiegeStop()
{
 bSiegeTaking=false;
 if(!SiegeW||IsEngineExitRequested()||GExitPurge||IsGarbageCollecting())return;
 FS47SiegeWorld& W=*SiegeW;
 const auto Off=[](UPrimitiveComponent* C){if(IsValid(C)){C->SetVisibility(false,true);}};
 Off(W.Body2.Get());Off(W.Pane.Get());
 for(TWeakObjectPtr<UStaticMeshComponent>& C:W.Hen)Off(C.Get());
 for(TWeakObjectPtr<UStaticMeshComponent>& C:W.Prints)Off(C.Get());
 for(UPointLightComponent* L:{W.Glow.Get(),W.Kitchen.Get(),W.Muzzle.Get()})if(IsValid(L)){L->SetVisibility(false);L->SetIntensity(0.f);}
 if(USpotLightComponent* K2=W.Key2.Get();IsValid(K2)){K2->SetVisibility(false);K2->SetIntensity(0.f);}
 // (the board and the plank belong to the shack's room: they are hidden with the road's own area, and stay where they were put)
 // The first body is the shared glimpse prop (Tom's figure): put away here too, or it stays at the window (the frame's own hide asks
 // only while it is drawn).
 if(W.bFig[0]&&IsValid(M)&&IsValid(M->Web.Get()))if(FProp* P=FindProp(FString(S47SiegePlayLocal::Body)))ShowProp(*P,false);
 for(int32 S=0;S<FS47Siege::MostShown;++S){W.bFig[S]=false;W.Life[S].Reset();}
 W.bAny=false;W.bOursTaking=false;
}
void FS47Happenings::SiegeReset()
{
 // A run begun (a save loaded, a new game): what the world side keeps of the last run goes, the built things stay. Its try-timers run on
 // Paced, which starts again at 0 (FS47Happenings::Begin), so the calls and Baca's word are not held back by the old run's clock.
 if(!SiegeW)return;
 FS47SiegeWorld& W=*SiegeW;
 W.CallTry=W.WordTry=0;W.WordNight=W.IdleNight=0;W.Shots=-1;
 W.bBoardWant=W.bPlankWant=false;W.BoardK=W.PlankK=0;W.LuredFor=W.MuzzleAge=W.SecondIn=-1;
 W.bOutAt=W.bGateAsked=W.bGateOk=W.bOursTaking=W.bHadLast=W.bAny=false;
 W.Kind=W.LastKind=W.FrameKind=FS47Siege::EShelter::None;W.bFrame=false;W.Exists=W.Sees=0;
 W.bPlaceSet=false;W.SpotNight=-1;W.Pl=nullptr;W.PlOf.Reset();
 for(int32 S=0;S<FS47Siege::MostShown;++S){W.bFig[S]=false;W.Jolt[S]=W.LitK[S]=0;}
}

void FS47Happenings::StepSiege(double Dt)
{
 using namespace S47SiegePlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web||!M->Player||!M->Web->IsLoaded())return;
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bLive=bSiegeTest||(F->RulesLive()&&!F->InTutorial());
 // Nothing of it tonight: no siege's night, no call evening, no prints left from the night before (s47.scen.Siege 0: never).
 // (SCEN-JN-EARLY-20261122: Season has week four's too, with s47.scen.EarlyJN: its call evening before it to the morning after it.)
 if(!bLive||!FS47Siege::Enabled()||!FS47Siege::Season(Night))
 {
  bSiegeTaking=false;
  if(SiegeW&&SiegeW->bAny)SiegeStop();
  return;
 }
 if(!SiegeW)SiegeW=MakeShared<FS47SiegeWorld>();
 FS47SiegeWorld& W=*SiegeW;
 // (looked up when the seed or the forced place changes, not every frame)
 if(!W.bPlaceSet||W.PlaceSeed!=F->Seed()||W.PlaceDev!=SiegeDevPlace){W.PlaceNow=SiegePlace();W.PlaceDev=SiegeDevPlace;W.PlaceSeed=F->Seed();W.bPlaceSet=true;W.SpotNight=-1;W.Pl=nullptr;}
 const FString& PlaceId=W.PlaceNow;
 // (and its catalogue entry with it: found again only for another catalogue, a new game's)
 if(!W.Pl||W.PlOf.Pin().Get()!=F->EventPlaces.Get()){W.PlOf=F->EventPlaces;W.Pl=F->EventPlaces->Find(PlaceId);}
 const FS47EventPlace* Pl=W.Pl;if(!Pl)return;
 const bool bBaca=FS47Siege::HasBaca(PlaceId),bShack=PlaceId==TEXT("shack");
 if(!W.bSiteLooked){W.bSiteLooked=true;W.Site=S47TownSites::Find(TEXT("baca"));}
 const S47TownSites::FSite* Site=bBaca?W.Site:nullptr;
 // The place's point (road-local): the line shack where it stands today, Baca's his house, the trailer its own.
 FVector2D Place(Pl->X,Pl->Z);
 if(bShack&&F->Places)
 {
  if(W.SpotNight!=Night){W.SpotNight=Night;double Sx=Pl->X,Sz=Pl->Z;F->Places->Spot(TEXT("shack"),Sx,Sz);W.ShackSpot=FVector2D(Sx,Sz);}
  Place=W.ShackSpot;
 }
 if(Site)Place=S47TownSites::ToRoad(*Site,-8.,0.);
 const auto SiteRoad=[&](double Lx,double Lz)->FVector2D{return Site?S47TownSites::ToRoad(*Site,Lx,Lz):Place+FVector2D(Lx+8.,Lz);};
 const int32 Forced=bSiegeTest?Night:0;
 // The clock as the records have it ("23:05"), made only when something is kept.
 const auto ClkText=[Clock]{return S47Hap::ClockText(Clock);};
 // The night's danger limit as the rhythm's own question has it (FS47Rhythm::May, with ReadNow's shift day and assessment day: two from
 // night 22); -1 none; one without a director or rules.
 const auto DangerLimitNow=[this,F]()->int32{if(!F->Director||!M->Rhythm)return 1;const FS47RhythmData& Rd=M->Rhythm->Data();return Rd.DangerLimit(F->Day(),Rd.AssessNow());};
 // ---- 1: the calls, in the evening before and the evening of the first siege: on the CB in the caller's words, or Dale passing it on ----
 if(const int32 Due=SiegeS.CallDue(F->Seed(),Night,H,Forced);Due>0&&Paced>=W.CallTry&&Now.Id.IsEmpty())
 {
  W.CallTry=Paced+90;
  SiegeS.CallHeard(Due,Night);
  const TWeakPtr<uint8> Guard=W.Alive;
  const FString K=Key(TEXT("call"),Night),Line=FS47Siege::CallLine(PlaceId,Due),Passed=FS47Siege::CallPassed(PlaceId,Due);
  const auto Keep=[this,Guard,K,Line]{if(!Guard.IsValid()||!M||!M->Freeform)return;if(M->Freeform->HasFinding(K))M->Freeform->AppendFinding(K,TEXT(" ")+Line);else M->Freeform->RecordEvidence(K,Line);M->RequestAutosave();};
  Tip({Line},PlaceId==TEXT("h08")?TEXT("woman"):TEXT("man"),Passed,Keep,Keep);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the call %d from %s, night %d %s"),Due,*PlaceId,Night,*ClkText());
 }
 // ---- the shelter now ----
 double Px=0,Pz=0;const bool bWhere=PlayerRoad(Px,Pz);
 const double PlaceM=bWhere?FVector2D::Distance(FVector2D(Px,Pz),Place):1e9;
 const FS47DriveController* Dc=Driving()?M->World->CabDrive():nullptr;
 FS47Truck* Tr=Driving()?M->World->CabTruck():M->World->TruckHere();
 bool bRoom=false;
 if(bShack&&!Driving()&&bWhere&&S47LandLineShack::Available())
  bRoom=FMath::Abs(Px-Place.X)<S47LandLineShack::HalfX-.12&&FMath::Abs(Pz-Place.Y)<S47LandLineShack::HalfZ-.12;
 const bool bCab=Dc&&Tr&&FMath::Abs(Dc->Speed)<.6;
 W.Kind=bCab?EShelter::Cab:bRoom?EShelter::Room:EShelter::None;
 if(W.Kind!=EShelter::None)W.LastKind=W.Kind;
 // The eye and the view: the cab's camera, or the walker's head.
 if(Dc){W.Eye=Dc->CamPos;W.Fwd=Dc->CamQuat.RotateVector(FVector(0,0,-1));}
 else
 {
  const AS47Walker& Pw=*M->Player;
  W.Eye=FVector(Pw.Pos.X,Pw.FloorY+Pw.Eye,Pw.Pos.Z);
  W.Fwd=FVector(-FMath::Sin(Pw.Yaw)*FMath::Cos(Pw.Pitch),FMath::Sin(Pw.Pitch),-FMath::Cos(Pw.Yaw)*FMath::Cos(Pw.Pitch));
 }
 // The frame: the shelter's (or, out of it, the last one's: the truck standing there, or the shack).
 W.bFrame=false;W.Exists=W.Sees=0;
 const EShelter FrameOf=W.Kind!=EShelter::None?W.Kind:W.LastKind;
 const bool bNearPlace=PlaceM<=FS47Siege::OmenM+60;
 if(bNearPlace&&FrameOf==EShelter::Cab&&Tr)
 {
  const double Hw=Tr->HalfWidth(),Hl=Tr->HalfLength();
  const FVector Feet[4]={FVector(-(Hw+SideOut),SideUp,SideZ),FVector(Hw+SideOut,SideUp,SideZ),FVector(0,EndUp,-(Hl+EndOut)),FVector(0,EndUp,Hl+EndOut)};
  const FVector Looks[4]={FVector(-(Hw+.05),GlassUp,SideZ),FVector(Hw+.05,GlassUp,SideZ),FVector(0,HoodLookUp,-(Hl+.2)),FVector(0,1.2,Hl+.2)};
  for(int32 J=0;J<4;++J){W.Foot[J]=Tr->LocalToWorld(Feet[J]);W.Look[J]=Tr->LocalToWorld(Looks[J]);double Rx=0,Rz=0;W.RoadFoot[J]=RoadOfWorld(W.Foot[J],Rx,Rz)?FVector2D(Rx,Rz):FVector2D::ZeroVector;}
  W.Exists=0xFu;W.Sees=0x7u;W.Roof=Tr->LocalToWorld(FVector(0,CabRoofUp,.2));W.bFrame=true;W.FrameKind=EShelter::Cab;
 }
 else if(bNearPlace&&FrameOf==EShelter::Room&&bShack)
 {
  using namespace S47LandLineShack;
  const FVector2D Feet[3]={Place+FVector2D(-HalfX-WinOut,WinZ),Place+FVector2D(StepX-DoorOut,(DoorZ0+DoorZ1)*.5),Place+FVector2D((BackX0+BackX1)*.5,HalfZ+BackOut)};
  const FVector2D Looks[3]={Place+FVector2D(-HalfX,WinZ),Place+FVector2D(-HalfX,(DoorZ0+DoorZ1)*.5),Place+FVector2D((BackX0+BackX1)*.5,HalfZ)};
  const double LookUp[3]={WinY,1.0,1.0},Lift[3]={WinLift,0.,0.};
  bool bAll=true;
  for(int32 J=0;J<3;++J)
  {
   FVector A,B;bAll&=WorldOf(Feet[J].X,Feet[J].Y,A)&&WorldOf(Looks[J].X,Looks[J].Y,B);
   W.Foot[J]=A+FVector(0,Lift[J],0);W.Look[J]=FVector(B.X,A.Y+LookUp[J],B.Z);W.RoadFoot[J]=Feet[J];
  }
  FVector Mid;bAll&=WorldOf(Place.X,Place.Y,Mid);
  if(bAll){W.Exists=W.Sees=0x7u;W.Roof=Mid+FVector(0,ShackRoofUp,0);W.bFrame=true;W.FrameKind=EShelter::Room;}
 }
 // Baca's roof, seen from where he lives (from the truck in front of his house): its edge on the porch side.
 if(W.bFrame&&Site)
 {
  const FVector2D R=SiteRoad(RoofX,RoofZ);FVector A;
  if(WorldOf(R.X,R.Y,A)){W.Foot[FS47Siege::RoofSlot]=A+FVector(0,RoofUp,0);W.Look[FS47Siege::RoofSlot]=A+FVector(0,RoofUp+.7,0);W.RoadFoot[FS47Siege::RoofSlot]=R;W.Exists|=1u<<FS47Siege::RoofSlot;W.Sees|=1u<<FS47Siege::RoofSlot;}
 }
 // ---- build what is its own, once, when it is first wanted near the place ----
 if(!W.bBuilt&&!W.bBuildTried&&bNearPlace)
 {
  W.bBuildTried=true;
  AS47Web* Wb=M->Web.Get();
  UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  UStaticMesh* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  UMaterialInterface* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(Wb&&Cube&&Ball&&Lit)
  {
   const auto Mat=[Wb,Lit](uint32 Hex,float Glow){auto* D=UMaterialInstanceDynamic::Create(Lit,Wb);D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Hex));D->SetScalarParameterValue(TEXT("Roughness"),.9f);D->SetScalarParameterValue(TEXT("NativeLighting"),1);
    D->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(Hex));D->SetScalarParameterValue(TEXT("EmissivePower"),Glow);return D;};
   const auto Part=[Wb](const TCHAR* Name,UStaticMesh* Mesh,UMaterialInterface* Mt,bool bHit)->UStaticMeshComponent*
   {
    auto* C=NewObject<UStaticMeshComponent>(Wb,MakeUniqueObjectName(Wb,UStaticMeshComponent::StaticClass(),FName(Name)));
    C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Wb->GetRootComponent());C->SetStaticMesh(Mesh);if(Mt)C->SetMaterial(0,Mt);
    C->SetCollisionEnabled(bHit?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
    if(bHit){C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
    C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);C->SetVisibility(false);C->RegisterComponent();
    return C;
   };
   const auto Lamp=[Wb](const TCHAR* Name,uint32 Hex,double Reach)->UPointLightComponent*
   {
    auto* L=NewObject<UPointLightComponent>(Wb,MakeUniqueObjectName(Wb,UPointLightComponent::StaticClass(),FName(Name)));
    L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Wb->GetRootComponent());L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0.f);
    L->SetAttenuationRadius(float(Reach*100.));L->SetLightColor(S47Three::Hex(Hex));L->SetCastShadows(false);L->RegisterComponent();L->SetVisibility(false);
    return L;
   };
   // The second body: Tom's figure again (no rig; a static glimpse, as the first).
   if(const S47Tripo5::FModel* Kelly=S47Tripo5::Find(TEXT("kelly")))
    if(UStaticMesh* Km=LoadObject<UStaticMesh>(nullptr,Kelly->Path,nullptr,LOAD_NoWarn|LOAD_Quiet))
    {
     UStaticMeshComponent* B2=Part(TEXT("S47Siege_Body2"),Km,nullptr,false);
     B2->SetCastShadow(true);B2->bNeverDistanceCull=true;B2->LDMaxDrawDistance=0.f;B2->SetCachedMaxDrawDistance(0.f);
     W.Body2=B2;
     // Its night light, on it alone (SCEN-JN-LOOK-20261122): lighting channel 1, as the glimpse props' FarBeam.
     B2->SetLightingChannels(true,true,false);
     auto* K2=NewObject<USpotLightComponent>(Wb,MakeUniqueObjectName(Wb,USpotLightComponent::StaticClass(),FName(TEXT("S47Siege_Key2"))));
     K2->SetupAttachment(Wb->GetRootComponent());K2->SetMobility(EComponentMobility::Movable);K2->SetIntensityUnits(ELightUnits::Candelas);K2->SetIntensity(0.f);
     K2->SetLightingChannels(false,true,false);K2->SetCastShadows(false);K2->SetIndirectLightingIntensity(0.f);K2->SetVolumetricScatteringIntensity(0.f);
     K2->SetAffectTranslucentLighting(false);K2->SetLightColor(KeyColour);K2->SetVisibility(false);K2->RegisterComponent();
     W.Key2=K2;
     if(UMaterialInterface* Add=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add"),nullptr,LOAD_NoWarn|LOAD_Quiet))
     {
      UMaterialInstanceDynamic* Sh=UMaterialInstanceDynamic::Create(Add,Wb);Sh->SetScalarParameterValue(TEXT("UseMap"),0.f);Sh->SetScalarParameterValue(TEXT("Opacity"),1.f);
      Sh->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Pale));Sh->SetScalarParameterValue(TEXT("Brightness"),float(PaleBase));B2->SetOverlayMaterial(Sh);W.Sheen2=Sh;
     }
    }
   W.bBodyMissing=!W.Body2.IsValid();
   // The lamps: the warm light in the field (no source of it is drawn), Baca's kitchen lamp, the flash at his door.
   W.Glow=Lamp(TEXT("S47Siege_Glow"),0xffb468,9.);
   W.Kitchen=Lamp(TEXT("S47Siege_Kitchen"),0xffc27a,7.);
   W.Muzzle=Lamp(TEXT("S47Siege_Muzzle"),0xfff1d0,18.);
   // Baca's kitchen window: warm glass in a dark frame on his south wall.
   W.Pane=Part(TEXT("S47Siege_Pane"),Cube,Mat(0xffc27a,6.f),false);
   // The hen: a pale body on its side, the bare patch on its back, the head and the legs.
   {
    UMaterialInterface* Feather=Mat(0xd9d0bf,0.f);UMaterialInterface* Bare=Mat(0xc08378,0.f);UMaterialInterface* Leg=Mat(0xc9a23c,0.f);
    W.Hen.Add(Part(TEXT("S47Siege_Hen"),Ball,Feather,false));W.Hen.Add(Part(TEXT("S47Siege_HenBare"),Ball,Bare,false));
    W.Hen.Add(Part(TEXT("S47Siege_HenHead"),Ball,Feather,false));W.Hen.Add(Part(TEXT("S47Siege_HenLeg"),Cube,Leg,false));
   }
   // The prints: a narrow sole and the toes' claw line, two at each opening they stood at.
   {
    UMaterialInterface* Dust=Mat(0x3e3428,0.f);
    for(int32 I=0;I<FS47SiegeWorld::PrintPieces;++I)W.Prints.Add(Part(TEXT("S47Siege_Print"),I%2?Cube:Ball,Dust,false));
   }
   // The shack's board and plank: usable things, drawn and picked as the Web's own (AdoptNode, MarkUsable). Only where the shack is
   // tonight's place; nothing to pick until they are put in the room (their collision comes on with their first pose).
   if(bShack&&S47LandLineShack::Available()&&IsValid(M->Inter))
   {
    const int32 Road=Wb->Handle(TEXT("world.legs.road.area.group"));
    UMaterialInterface* Wood=Mat(0x5a4632,0.f);
    UStaticMeshComponent* Bd=Part(TEXT("S47Siege_Board"),Cube,Wood,true);UStaticMeshComponent* Pk=Part(TEXT("S47Siege_Plank"),Cube,Wood,true);
    Bd->SetCollisionEnabled(ECollisionEnabled::NoCollision);Pk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bd->SetVisibility(true);Pk->SetVisibility(true);Bd->SetHiddenInGame(true);Pk->SetHiddenInGame(true);
    const int32 Nb=Road>=0?Wb->AdoptNode(Bd,Road,TEXT("siege.board")):-1,Np=Road>=0?Wb->AdoptNode(Pk,Road,TEXT("siege.plank")):-1;
    W.Board=Bd;W.Plank=Pk;
    const TWeakPtr<uint8> Guard=W.Alive;
    const auto Use=[this,Guard](bool bBoard)
    {
     if(!Guard.IsValid()||!SiegeW)return;
     bool& bWant=bBoard?SiegeW->bBoardWant:SiegeW->bPlankWant;bWant=!bWant;
     if(M&&M->Audio&&M->Player){FS47Sound S;S.At=FVector(M->Player->Pos.X,M->Player->FloorY+1.,M->Player->Pos.Z);S.Gain=.45f;S.Rate=bWant?.85f:1.f;S.Lp=3200;M->Audio->Sfx(TEXT("doorCreak1"),S);}
    };
    if(Nb>=0)
    {
     FS47Interactable I;I.Id=TEXT("ff:siege:board");I.Object=Wb->ObjAt(Nb);I.Range=2.4;
     I.Label=[this,Guard]{return Guard.IsValid()&&SiegeW?FString(SiegeW->bBoardWant?TEXT("Take the board down"):TEXT("Board up the window")):FString();};
     I.Use=[Use]{Use(true);};
     M->Inter->Add(I);Wb->MarkUsable(Nb,I.Id);
    }
    if(Np>=0)
    {
     FS47Interactable I;I.Id=TEXT("ff:siege:plank");I.Object=Wb->ObjAt(Np);I.Range=2.4;
     I.Label=[this,Guard]{return Guard.IsValid()&&SiegeW?FString(SiegeW->bPlankWant?TEXT("Take the plank down"):TEXT("Bar the back door")):FString();};
     I.Use=[Use]{Use(false);};
     M->Inter->Add(I);Wb->MarkUsable(Np,I.Id);
    }
    W.bUsable=Nb>=0&&Np>=0;
   }
   W.bBuilt=true;
   UE_LOG(LogS47Siege,Display,TEXT("S47: siege: its own things built (the second body %s, the shack's board and plank %s)"),W.bBodyMissing?TEXT("missing: one figure only"):TEXT("drawn"),W.bUsable?TEXT("usable"):TEXT("not here"));
  }
 }
 // Baca's shotgun takes, once.
 if(!W.bShotLoaded&&bBaca&&M->Audio&&M->Audio->Ctx.IsValid())
 {
  W.bShotLoaded=true;
  const FString Ours=FPaths::ProjectContentDir()/TEXT("DevWaves/Audio");
  for(const TCHAR* Name:ShotTakes)
  {
   const FString K=FString(TEXT("siege:"))+Name;
   if(M->Audio->Buf.Contains(K))continue;
   TArray<uint8> Bytes;
   if(FFileHelper::LoadFileToArray(Bytes,*((Ours/Name)+TEXT(".wav")),FILEREAD_Silent))if(TSharedPtr<FS47AudioBuffer> B=S47Wa::DecodeWav(Bytes))M->Audio->Buf.Add(K,B);
  }
 }
 // ---- the inputs ----
 FS47Siege::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.bLive=bLive;In.bForced=bSiegeTest;In.bBaca=bBaca;
 In.PlaceM=PlaceM;In.Shelter=W.Kind;In.bOnFoot=!Driving();
 // A siege's night still to be had (the pure step's own gate): what only such a night has (Baca's kitchen lamp, the begin's questions).
 const bool bOpenTonight=SiegeS.OpenFor(In);
 // The openings open: the cab's always; the shack's window and back door unless boarded or barred, its doorway unless the door is to.
 if(W.bFrame)
 {
  In.OpenMask=W.Exists;In.SeeMask=W.Sees;
  if(W.FrameKind==EShelter::Room){if(W.BoardK>=.98)In.OpenMask&=~1u;if(S47LandLineShack::DoorOpenK()<.1)In.OpenMask&=~2u;if(W.PlankK>=.98)In.OpenMask&=~4u;}
  // Which one the player looks at: the nearest the middle of the view, near enough.
  double Best=1e9;
  for(int32 J=0;J<FS47Siege::MostOpen;++J)
  {
   if(!(W.Sees&(1u<<J)))continue;
   const FVector To=W.Look[J]-W.Eye;const double D=To.Size();
   const bool bRoofSlot=J==FS47Siege::RoofSlot;
   if(D>(bRoofSlot?RoofLookM:LookM))continue;
   const double A=AngleDeg(W.Fwd,To);
   if(A<=(bRoofSlot?RoofLookDeg:LookDeg)&&A<Best){Best=A;In.Looked=J;}
  }
 }
 const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
 const bool bLampOn=Lamp&&Lamp->bOn&&!Lamp->Dead()&&!Driving();
 In.bLit=bLampOn||(W.Kind==EShelter::Cab&&Tr&&Tr->Beam()>.05)||(W.Kind==EShelter::Room&&S47LandLineShack::LampNow()>.05f);
 {
  // Still: no step, the view not turning (both measured over this frame).
  const double Dtc=FMath::Max(1e-3,Dt);
  const bool bStillNow=W.bHadLast&&AngleDeg(W.LastFwd,W.Fwd)/Dtc<StillDegPerS&&FVector::Dist(W.LastEye,W.Eye)/Dtc<StillMps;
  // SCEN-SNEAK-20261201 (s47.scen.Sneak): on foot or in the room (not the cab), how plainly they make out the body, at the pace the eye
  // moved this frame (FS47Siege::PassAfter, OutAfter)
  const double EyeMps=W.bHadLast?FVector::Dist(W.LastEye,W.Eye)/Dtc:0.;
  if(In.bOnFoot&&W.Kind!=EShelter::Cab&&M->Player)In.SeenK=S47Sneak::ScenSeen(M->Player->Sneak(),In.bLit,EyeMps,S47Sneak::ScenOn());
  W.LastFwd=W.Fwd;W.LastEye=W.Eye;W.bHadLast=true;In.bStill=bStillNow;
 }
 FS47Truck* Idle=M->World->IdleTruckNow();
 double IdleM=1e9;if(Idle){double Ix=0,Iz=0;if(RoadOfWorld(Idle->Position,Ix,Iz))IdleM=FVector2D::Distance(FVector2D(Ix,Iz),Place);}
 // Baca's kitchen lamp: only on a siege's night still to be had, from the evening until it is over, and only while he is at home (left
 // to them, he is gone and his door stands open: FS47Visitors::BacaGone, as the game's own kitchen light has it).
 const bool bBacaHome=bBaca&&!(F->Visitors&&F->Visitors->BacaGone());
 const bool bKitchen=bBacaHome&&bOpenTonight&&SiegeS.Ended()!=Night&&H>=FS47Siege::GlowFrom&&H<FS47Siege::UntilHour;
 // (and a few seconds more once they have gone to it: then Baca puts it out)
 const bool bKitchenLit=bKitchen||(bBacaHome&&W.LuredFor>=0&&W.LuredFor<6.&&H<FS47Siege::UntilHour+.5);
 // A light in another room draws them only while the siege is on (the pure step asks it only then).
 In.bLure=SiegeS.On()&&(bKitchen||(W.Kind==EShelter::Room&&Idle&&IdleM<70&&M->World->IdleBeam()>.1)||(W.Kind!=EShelter::None&&PlaceId==TEXT("h08")&&S47CalicheAccess::LampLevel(TEXT("H08"))>.05));
 In.bIdleLure=Idle&&IdleM<70;
 // A frame just taken with one of them in it, and whether it was lit (the flash, the truck's lights on the one over the hood, the lamp).
 if(const FS47Album* Al=M->Night?M->Night->Album.Get():nullptr)
 {
  const int32 N=Al->Shots().Num();
  if(W.Shots<0||N<W.Shots)W.Shots=N;
  else if(N>W.Shots)
  {
   W.Shots=N;
   const FS47AlbumShot& Sh=Al->Shots().Last();
   // Where it was taken from: the frame's own pose on foot; in the cab the cab's view (the walker's pose is not the cab camera's).
   const bool bPose=Sh.Pose.IsSet()&&Sh.Pose->Valid()&&!Driving();
   const FVector PEye=bPose?Sh.Pose->Eye:W.Eye,PFwd=bPose?Sh.Pose->Forward:W.Fwd;
   const double PFov=bPose?Sh.Pose->Fov:US47FieldCamera::PHOTO_FOV;
   {
    double Best=1e9;int32 Of=-1;
    for(int32 S=0;S<FS47Siege::MostShown;++S)
    {
     if(!W.bFig[S])continue;
     const FVector To=W.FigAt[S]+FVector(0,.8,0)-PEye;
     const double A=AngleDeg(PFwd,To);
     if(To.Size()<30&&A<=PFov*.5*1.45&&A<Best){Best=A;Of=S;}
    }
    if(Of>=0)
    {
     const int32 At=SiegeS.UpAt(Of);
     const bool bLitOn=Sh.bFlash||(At==2&&W.FrameKind==EShelter::Cab&&Tr&&Tr->Beam()>.3)||(bLampOn&&AngleDeg(W.Fwd,W.FigAt[Of]+FVector(0,.8,0)-W.Eye)<20);
     if(bLitOn){In.FlashOf=Of;W.LitK[Of]=1.;}
     UE_LOG(LogS47Siege,Display,TEXT("S47: siege: a frame with one of them in it (slot %d at opening %d), %s"),Of,At,bLitOn?TEXT("lit: the one seen is lit up"):TEXT("unlit: too dark to make it out"));
    }
   }
  }
 }
 In.bRecording=F->Tape&&F->Tape->Recording();
 // The begin's questions (the tiers and near contact, the night's danger count, the ground) are asked only where the pure step reads
 // them: in the shelter at the place, in the siege's hours, on a siege's night not yet had (its default no to the first two holds it).
 if(bOpenTonight&&SiegeS.Began()!=Night&&SiegeS.Ended()!=Night&&W.Kind!=EShelter::None&&PlaceM<=FS47Siege::ShelterM&&FS47Siege::HourOpen(H))
 {
  const double HourOfDay=FMath::Fmod(Clock,86400.)/3600.;
  const float WeekDanger=M->Rhythm?M->Rhythm->Data().Week(Night).Danger:1.f;
  In.bMayNear=S47NightTiers::AllowsAt(ES47Allowed::Full,HourOfDay,Night,F->AwayOutdoorsNow())&&S47NightTiers::NearContactMay(HourOfDay,Night,WeekDanger,F->Seed());
  const int32 Limit=DangerLimitNow(),Tonight=F->Director?F->Director->DangerTonight():0;
  In.bDangerOk=Limit<0||Tonight<Limit;
  In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(F->Taken&&F->Taken->Busy())&&!(F->FarmSite&&(F->FarmSite->VisitWantsGround()||F->FarmSite->FieldVisit()))&&!SMan.Up();
 }
 // The taking is asked once an outing, when it is about to be wanted (the gate logs its refusal).
 if(SiegeS.On()&&S47EarlyJN::MayTake(Night)&&SiegeS.OutFor()>=FS47Siege::OutSeconds-.3){if(!W.bGateAsked){W.bGateAsked=true;W.bGateOk=F->Taken&&F->Taken->Gate(false);}In.bTakeOk=W.bGateOk;}
 else W.bGateAsked=false;
 const FS47Siege::EPhase Was=SiegeS.Phase();
 const FS47Siege::FOut O=SiegeS.Step(Dt,In);
 // CRYPTID-QUIET-20261203 (S47Cryptid): the quiet round the place while it is on, and the crew keeps off it
 {
  const FS47Siege::EPhase CqPh=SiegeS.Phase();
  FVector CqAt;
  if(PlaceM<600&&CqPh!=FS47Siege::EPhase::Off&&CqPh!=FS47Siege::EPhase::Waiting&&CqPh!=FS47Siege::EPhase::Done&&WorldOf(Place.X,Place.Y,CqAt))S47Cryptid::Hold(TEXT("siege"),CqAt,uint8(S47Cryptid::FYield));
 }
 if(SiegeS.Phase()!=Was)
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege phase %s -> %s, night %d %s, at %s, the player %.0f m from it, %s"),FS47Siege::PhaseName(Was),FS47Siege::PhaseName(SiegeS.Phase()),Night,*ClkText(),*PlaceId,PlaceM,
   W.Kind==EShelter::Cab?TEXT("in the truck"):W.Kind==EShelter::Room?TEXT("in the shack"):TEXT("in no shelter"));
 W.bAny=true;
 US47Audio* A=M->Audio?M->Audio.Get():nullptr;
 const auto Snd=[A](const TCHAR* Name,const FVector& At,float Gain,float Rate,float Lp,float When){if(!A)return;FS47Sound S;S.At=At;S.Gain=Gain;S.Rate=Rate;S.Lp=Lp;S.When=When;A->Sfx(Name,S);};
 const auto At3=[this](const FVector2D& R,double Up,FVector& Out)->bool{if(!WorldOf(R.X,R.Y,Out))return false;Out.Y+=Up;return true;};
 // What stands at the place is drawn only near it (the road's own points would land anywhere in another area's frame).
 const bool bDraw=PlaceM<400;
 // ---- the signs ----
 // The warm light in the far corner of the field: a pool of light on the grass, nothing making it, breathing a little.
 if(UPointLightComponent* G=W.Glow.Get())
 {
  FVector At;const bool bOn=O.bGlow&&PlaceM<900&&At3(bBaca?SiteRoad(FieldX,FieldZ):Place+FVector2D(bShack?26.:-18.,bShack?-20.:16.),.35,At);
  if(bOn){G->SetWorldLocation(S47Three::ToUE(At));G->SetIntensity(float(900.*(.85+.15*FMath::Sin(M->T*.7))));}
  if(G->IsVisible()!=bOn){G->SetVisibility(bOn);if(!bOn)G->SetIntensity(0.f);}
  if(bOn&&!SiegeS.Has(TEXT("glow"),Night)&&AwayFrom(At)<240&&AngleDeg(W.Fwd,At-W.Eye)<35)
  {
   SiegeS.Found(TEXT("glow"),Night);F->RecordEvidence(Key(TEXT("glow"),Night),FS47Siege::GlowRecord(PlaceId,ClkText()));
   Deed(TEXT("You saw a warm light lying on the ground in a field with nothing making it."));
   UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the warm light in the field seen at %.0f m"),AwayFrom(At));
  }
 }
 // Baca's kitchen window, lit from the evening of a siege's night until it is over (the light in the other room).
 {
  FVector At;const bool bOn=bKitchenLit&&bDraw&&At3(SiteRoad(KitchenX,KitchenZ),KitchenUp,At);
  if(UStaticMeshComponent* Pn=W.Pane.Get())
  {
   if(bOn){double E[16];S47Three::Compose(At,FQuat::Identity,FVector(1.,.75,.04),E);Pn->SetWorldTransform(S47Three::MatToUE(E));}
   if(Pn->IsVisible()!=bOn)Pn->SetVisibility(bOn);
  }
  if(UPointLightComponent* K=W.Kitchen.Get())
  {
   if(bOn){K->SetWorldLocation(S47Three::ToUE(At+FVector(0,0,.6)));K->SetIntensity(1800.f);}
   if(K->IsVisible()!=bOn){K->SetVisibility(bOn);if(!bOn)K->SetIntensity(0.f);}
  }
 }
 // The hen by the trough, by day and on into the night.
 {
  FVector At;const bool bOn=O.bHen&&bDraw&&W.Hen.Num()==4&&At3(SiteRoad(HenX,HenZ),0.,At);
  if(bOn)
  {
   const FQuat Q=S47Three::Euler(0,.6,0);
   const FVector Pc[4]={FVector(0,.1,0),FVector(0,.19,.02),FVector(.2,.07,-.05),FVector(-.17,.05,.06)};
   const FVector Sz[4]={FVector(.34,.2,.24),FVector(.18,.04,.14),FVector(.1,.09,.1),FVector(.14,.02,.02)};
   for(int32 I=0;I<4;++I)if(UStaticMeshComponent* C=W.Hen[I].Get()){double E[16];S47Three::Compose(At+Q.RotateVector(Pc[I]),Q,Sz[I],E);C->SetWorldTransform(S47Three::MatToUE(E));}
  }
  for(TWeakObjectPtr<UStaticMeshComponent>& C:W.Hen)if(UStaticMeshComponent* Cc=C.Get())if(Cc->IsVisible()!=bOn)Cc->SetVisibility(bOn);
  if(bOn&&!SiegeS.Has(TEXT("hen"),Night)&&!Driving()&&AwayFrom(At)<3.5&&AngleDeg(W.Fwd,At-W.Eye)<45&&(Daylight(Clock)||bLampOn))
  {
   SiegeS.Found(TEXT("hen"),Night);F->RecordEvidence(Key(TEXT("hen"),Night),FS47Siege::HenRecord(ClkText()));
   Deed(TEXT("You found a dead hen with the feathers gone from her back."));
   UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the hen found by the trough (%s)"),Daylight(Clock)?TEXT("by day"):TEXT("by the lamp"));
   M->RequestAutosave();
  }
 }
 // The dog: a yelp, high, and then from under the house a whimper that does not come out.
 if(O.bDogs)
 {
  FVector At;
  if(At3(bBaca?SiteRoad(DogX,DogZ):Place,.2,At)){const FString W1=A?S47DogReal::Whimper(A->Buf,TEXT("dog0")):FString(TEXT("dog0")),W2=A?S47DogReal::Whimper(A->Buf,TEXT("dog0")):FString(TEXT("dog0")); // DOG-REAL-20261123: real whimpers under the house; s47.audio.DogReal 0: dog0 as before
   const bool bReal=W1!=TEXT("dog0");
   Snd(TEXT("dog1"),At,.75f,1.55f,0,0);Snd(*W1,At,.28f,bReal?1.f:1.3f,900,1.3f);Snd(*W2,At,.18f,bReal?.95f:1.4f,700,3.4f);}
  F->RecordEvidence(Key(TEXT("dogs"),Night),FS47Siege::DogsRecord(PlaceId,ClkText()));S47SiegePlayLocal::DossierTag(F,Key(TEXT("dogs"),Night),S47Dossier::EType::Animals,Night);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the dog yelps and goes under the house (night %d %s)"),Night,*ClkText());
 }
 // The roof: quick small steps that scratch (gravel steps played high and close together), on the shelter's roof in the siege, on the
 // house's before it; on metal (the cab, the shack's sheets) a faint ring with them.
 if(O.bScrape)
 {
  FVector At=W.Roof;bool bAt=SiegeS.On()&&W.bFrame;
  if(!bAt)bAt=At3(bBaca?SiteRoad(-8.,0.):Place,bBaca?RoofUp+.1:bShack?ShackRoofUp:3.,At);
  if(bAt)
  {
   // SCEN-SOUNDS-20261122: its own claws on the roof (a drag and the weight of it), and on tin (the cab's roof, the shack's sheets) the tin
   // drag with it; heard inside as well, which is the point of it. s47.scen.OwnSounds 0: the gravel steps and the ring as before.
   const FString Own=S47ScenSounds::Own(A,TEXT("scenRoofScrape")),OwnTin=S47ScenSounds::Own(A,TEXT("scenTinScrape"));
   if(!Own.IsEmpty())
   {
    FS47Sound S;S.At=At;S.Gain=.8f;S.Rate=.92f+.16f*float(FMath::Fmod(M->T*3.,1.));S.Lp=4200;A->Sfx(Own,S);
    if(SiegeS.On()&&W.bFrame&&!OwnTin.IsEmpty()){FS47Sound T;T.At=At;T.Gain=.5f;T.Rate=1.f;T.Lp=5200;T.When=.35f;T.Dur=.7f;A->Sfx(OwnTin,T);}
   }
   else
   {
   const int32 Steps=3+int32(FMath::Fmod(M->T*7.,3.));
   for(int32 I=0;I<Steps;++I)Snd(Gravel[(I+int32(M->T))%5],At+FVector(.35*I-.5,0,.15*I),float(.42-.05*I),1.75f+.08f*I,2600,float(.11*I));
   if(SiegeS.On()&&W.bFrame)Snd(TEXT("metalTap"),At,.12f,2.2f,3400,.05f);
   }
  }
 }
 // Claws on the glass where one stands: three and three.
 if(O.Tap>=0&&W.bFrame&&(W.Exists&(1u<<O.Tap)))
 {
  // SCEN-SOUNDS-20261122: three short drags of claws on the tin or the glass's frame (three pieces of the one tin cue); s47.scen.OwnSounds 0: three taps.
  const FString OwnTin=S47ScenSounds::Own(A,TEXT("scenTinScrape"));
  for(int32 I=0;I<3;++I)
  {
   if(!OwnTin.IsEmpty()&&A){FS47Sound S;S.At=W.Look[O.Tap];S.Gain=.45f;S.Rate=1.1f+.1f*(I%2);S.Lp=5200;S.From=.12f*I;S.Dur=.32f;S.When=float(.3*I);A->Sfx(OwnTin,S);}
   else Snd(TEXT("metalTap"),W.Look[O.Tap],.22f,2.7f+.15f*(I%2),5200,float(.17*I));
  }
 }
 // ---- the siege ----
 if(O.bBegin)
 {
  if(F->Director)F->Director->NoteDanger(); // the night's dangerous meeting
  if(F->Attention)F->Attention->Add(1.,TEXT("siege"));
  // The place's own history: the draw weighs it down a while, the town talks of something at the windows there, and at Baca's a night's
  // event may take him by the morning (FS47EventPlaces::Used, FS47Townsfolk::Talk, FS47Visitors::Settle).
  UsedPlace(PlaceId,TEXT("siege_peek"));
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege begins at %s, night %d %s, %d of them (counted as tonight's dangerous meeting: %d tonight), the player %s"),*PlaceId,Night,*ClkText(),SiegeS.Count(),
   F->Director?F->Director->DangerTonight():0,W.Kind==EShelter::Cab?TEXT("in the truck"):TEXT("in the line shack"));
  M->RequestAutosave();
 }
 for(int32 S=0;S<FS47Siege::MostShown;++S)if(O.bCame[S]&&O.Up[S]>=0&&W.bFrame&&(W.Exists&(1u<<O.Up[S])))
 {
  const int32 J=O.Up[S];
  if(!W.RoadFoot[J].IsZero())SiegeS.StoodAt(J,W.RoadFoot[J].X,W.RoadFoot[J].Y);
  // a small weight come onto the step, the bumper, the sill
  Snd(TEXT("thudSoft"),W.Foot[J]+FVector(0,.2,0),.22f,1.5f,2400,0);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: one %s (slot %d, opening %d)"),*FS47Siege::OpeningWords(W.FrameKind,J),S,J);
 }
 if(O.bSeen)
 {
  F->RecordEvidence(Key(TEXT("window"),Night),FS47Siege::WindowRecord(PlaceId,W.FrameKind,O.SeenAt,ClkText()));S47SiegePlayLocal::DossierTag(F,Key(TEXT("window"),Night),S47Dossier::EType::Shape,Night);
  Deed(TEXT("You saw a small face with big pointed ears close to the glass."));
  OtherNoticed(TEXT("visit"),Key(TEXT("window"),Night));
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: seen %s (night %d %s)"),*FS47Siege::OpeningWords(W.FrameKind,O.SeenAt),Night,*ClkText());
  M->RequestAutosave();
 }
 if(O.bSwap&&O.SwapTo>=0)
 {
  const FString K=Key(TEXT("window"),Night);
  if(F->HasFinding(K)&&SiegeS.Swaps()<=3)F->AppendFinding(K,FS47Siege::SwapRecord(W.FrameKind,O.SwapTo,ClkText()));
  if(W.bFrame&&(W.Exists&(1u<<O.SwapTo)))Snd(Gravel[O.SwapTo%5],W.Foot[O.SwapTo],.2f,1.9f,1800,0);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: looked away from, one is %s now (from opening %d to %d)"),*FS47Siege::OpeningWords(W.FrameKind,O.SwapTo),O.SwapFrom,O.SwapTo);
 }
 // Baca's shotgun from his door, both barrels; the flash of it; the one shot at rocks back (or, on his roof, goes over and floats down).
 const auto Barrel=[&](float Gain)
 {
  FVector Door;if(!At3(SiteRoad(DoorX,DoorZ),1.3,Door))return;
  const bool bTakes=A&&A->Buf.Contains(TEXT("siege:shot_body"));
  if(bTakes){Snd(TEXT("siege:shot_transient"),Door,.55f*Gain,.8f,0,0);Snd(TEXT("siege:shot_body"),Door,.8f*Gain,.78f,0,0);Snd(TEXT("siege:shot_tail_yard"),Door,.55f*Gain,.78f,0,0);}
  else{Snd(TEXT("metalTap"),Door,.6f*Gain,.6f,0,0);Snd(TEXT("thudSoft"),Door,1.f*Gain,.55f,0,0);}
  if(UPointLightComponent* Mz=W.Muzzle.Get()){Mz->SetWorldLocation(S47Three::ToUE(Door+FVector(0,0,.9)));Mz->SetVisibility(true);Mz->SetIntensity(60000.f);W.MuzzleAge=0;}
 };
 if(O.bShot&&bBaca)
 {
  Barrel(1.f);W.SecondIn=.38;
  if(O.ShotAt>=0&&!O.bFloat)W.Jolt[O.ShotAt]=1.;
  if(!SiegeS.Has(TEXT("shot"),Night)){SiegeS.Found(TEXT("shot"),Night);F->RecordEvidence(Key(TEXT("shot"),Night),FS47Siege::ShotRecord(ClkText(),O.bFloat));}
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: Baca's shotgun from his door (%s), nothing falls"),O.bFloat?TEXT("the one on his roof floats down"):TEXT("the one at the truck rocks and stands"));
 }
 if(W.SecondIn>0){W.SecondIn-=Dt;if(W.SecondIn<=0){Barrel(.85f);W.SecondIn=-1;}}
 if(W.MuzzleAge>=0){W.MuzzleAge+=Dt;if(UPointLightComponent* Mz=W.Muzzle.Get()){if(W.MuzzleAge>.11){Mz->SetIntensity(0.f);Mz->SetVisibility(false);W.MuzzleAge=-1;}}}
 if(O.bShape)
 {
  F->RecordEvidence(Key(TEXT("shape"),Night),FS47Siege::ShapeRecord(ClkText(),O.bMore));S47SiegePlayLocal::DossierTag(F,Key(TEXT("shape"),Night),S47Dossier::EType::Shape,Night);
  Deed(TEXT("You photographed a small figure at the glass with the light on it."));
  M->RequestAutosave();
 }
 if(O.bMore)
 {
  if(F->Attention)F->Attention->Add(3.,TEXT("siege flash"));
  // the light on it: from round the back a scuff, quick, and another coming
  if(W.bFrame)Snd(Gravel[1],W.Foot[3]+FVector(0,.2,0),.3f,1.6f,2000,.6f);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the one in the light is lit up; another comes (%d now)"),SiegeS.Count());
 }
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47Siege::TapeRecord(PlaceId,ClkText()));S47SiegePlayLocal::DossierTag(F,Key(TEXT("tape"),Night),S47Dossier::EType::Tape,Night);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the roof and the glass on the field recorder (night %d)"),Night);
 }
 // The idling truck stirs them: once a night, their attention.
 if(SiegeS.On()&&In.bIdleLure&&W.Kind==EShelter::None&&W.IdleNight!=Night){W.IdleNight=Night;if(F->Attention)F->Attention->Add(3.,TEXT("siege idle truck"));UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the truck idling draws them"));}
 // ---- the end, and what it leaves ----
 if(O.End!=FS47Siege::EEnd::None)
 {
  using EEnd=FS47Siege::EEnd;
  EEnd How=O.End;
  if(How==EEnd::Taken)
  {
   const FString Title=FS47Siege::PlaceWords(PlaceId);
   bSiegeTaking=true; // the same meeting: the rhythm and the taking's own count have it once (FS47Happenings::HoldsTaking)
   const bool bTook=F->Taken&&F->Taken->TakeNow(ES47Taker::Roswell,Title.Left(1).ToUpper()+Title.Mid(1),false);
   if(bTook)W.bOursTaking=true;
   else{bSiegeTaking=false;SiegeS.Untook();How=EEnd::Scared;}
   UE_LOG(LogS47Siege,Display,TEXT("S47: siege: out alone at %s: %s"),*PlaceId,bTook?TEXT("FS47Taken::TakeNow(Roswell), 35 to 70 minutes; they come to on the porch"):TEXT("the taking was refused: they stop, and go back into the dark"));
  }
  F->RecordEvidence(Key(TEXT("end"),Night),FS47Siege::EndRecord(PlaceId,How,SiegeS.Count(),ClkText()));
  switch(How)
  {
   case EEnd::Dawn:
    // Safe, and the night is over: what it had of danger is spent (nothing dangerous comes after it tonight).
    if(F->Director&&M->Rhythm){const int32 Limit=DangerLimitNow();for(int32 I=0;I<4&&Limit>=0&&F->Director->DangerTonight()<Limit;++I)F->Director->NoteDanger();}
    Deed(TEXT("You sat out the night where you were until they were gone."));break;
   case EEnd::Passed:case EEnd::Sealed:if(F->Attention)F->Attention->Ease(How==EEnd::Passed?1800.:1200.);Deed(How==EEnd::Passed?TEXT("You kept dark and still until they went by."):TEXT("You shut everything until there was only the roof."));break;
   case EEnd::Lured:W.LuredFor=0;Deed(TEXT("You kept dark and still, and they went to the light in the other room."));break;
   case EEnd::Left:
    // Driven off from Baca's with them at the place: he is left to them, and is gone some days (his door stands open).
    if(bBaca&&SiegeS.Comes()>0&&F->Visitors&&F->Visitors->VanishBaca())UE_LOG(LogS47Siege,Display,TEXT("S47: siege: left at the Baca place, and Baca is gone"));
    Deed(TEXT("You drove off and left the place to them."));break;
   case EEnd::Scared:if(F->Attention)F->Attention->Add(2.,TEXT("siege out"));Deed(TEXT("You went out to them, and they turned back."));break;
   default:break;
  }
  for(int32 S=0;S<FS47Siege::MostShown;++S)W.LitK[S]=W.Jolt[S]=0;
  W.bOutAt=false;
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege over (%s) at %s, night %d %s, %d came, %d moves"),FS47Siege::EndName(How),*PlaceId,Night,*ClkText(),SiegeS.Comes(),SiegeS.Swaps());
  M->RequestAutosave();
 }
 // The taking over: they come to on the porch.
 if(W.bOursTaking&&F->Taken&&!F->Taken->Busy())
 {
  W.bOursTaking=false;bSiegeTaking=false;
  const FVector2D Porch=bBaca?SiteRoad(PorchX,PorchZ):bShack?Place+FVector2D(S47LandLineShack::StepX-.5,S47LandLineShack::StepZ):FVector2D(Pl->EntryX,Pl->EntryZ);
  FVector At;
  if(!Driving()&&WorldOf(Porch.X,Porch.Y,At))
  {
   AS47Walker& Pw=*M->Player;Pw.FloorY=At.Y;Pw.Place(At.X,At.Z,Pw.Yaw);
   UE_LOG(LogS47Siege,Display,TEXT("S47: siege: come to on the porch at %s"),*PlaceId);
  }
 }
 // ---- the bodies: where the openings say, facing the player; the one shot off Baca's roof floating down; the one out in the dark ----
 for(int32 S=0;S<FS47Siege::MostShown;++S){W.Jolt[S]=FMath::Max(0.,W.Jolt[S]-Dt*2.6);W.LitK[S]=FMath::Max(0.,W.LitK[S]-Dt*.9);}
 if(W.LuredFor>=0)W.LuredFor+=Dt;
 if(O.OutNear<=0)W.bOutAt=false;
 const bool bLifeOn=S47FigureLife::Enabled(); // (FIGURE-LIFE-20261122: read once a frame)
 for(int32 S=0;S<FS47Siege::MostShown;++S)
 {
  bool bShow=false;FVector At=FVector::ZeroVector;
  const int32 J=O.Up[S];
  if(J>=0&&W.bFrame&&(W.Exists&(1u<<J)))
  {
   At=W.Foot[J];bShow=true;
   const double Fl=SiegeS.Floating(S);
   if(Fl>=0&&J==FS47Siege::RoofSlot)
   {
    // over backwards and down, slow, the way a leaf comes down, drifting off the porch side
    const double E=FMath::SmoothStep(0.,1.,Fl);
    At=At+FVector(0,-RoofUp*E,0)+(W.Eye-At).GetSafeNormal2D()*(1.6*E);
   }
  }
  else if(S==0&&W.LuredFor>=0&&W.LuredFor<6.&&bBaca)
  {
   // Lured: at Baca's lit kitchen window, looking in.
   FVector Kw;if(At3(SiteRoad(KitchenX,KitchenZ+.5),.3,Kw)){At=Kw;bShow=true;}
  }
  else if(S==0&&O.OutNear>0&&SiegeS.On())
  {
   // Out alone: the one that comes for the player, nearer each time it is not looked at, from behind and to the left.
   const FVector Flat=FVector(W.Fwd.X,0,W.Fwd.Z).GetSafeNormal();
   const FVector Away=FQuat(FVector(0,1,0),FMath::DegreesToRadians(40.)).RotateVector(-Flat);
   const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
   const FVector Want=Feet+Away*FMath::Lerp(9.,2.4,O.OutNear);
   const bool bInView=W.bOutAt&&AngleDeg(W.Fwd,W.OutAt+FVector(0,.6,0)-W.Eye)<40;
   if(!bInView){double Rx=0,Rz=0;FVector G;if(RoadOfWorld(Want,Rx,Rz)&&WorldOf(Rx,Rz,G)){W.OutAt=G;W.bOutAt=true;}}
   if(W.bOutAt){At=W.OutAt;bShow=true;}
  }
  // Facing the eye; rocked back by the shot.
  const FVector To=W.Eye-At;const double Yaw=FMath::Atan2(To.X,To.Z);
  const FQuat Tilt=W.Jolt[S]>0?FQuat(FVector(FMath::Cos(Yaw),0,-FMath::Sin(Yaw)),-.32*W.Jolt[S]):FQuat::Identity;
  // FIGURE-LIFE-20261122: with the eye near (and s47.scen.Life), its breath and quick, small sway, its head (its whole body) coming round
  // to the eye at the glass no faster than its own rate, and the shot's rock about the way it is drawn facing; worked out at most 30 times
  // a second and posed only then (or while the shot rocks it). Otherwise exactly as before.
  S47FigureLife::FLife& Lf=W.Life[S];
  const bool bLife=bShow&&!(S==0&&W.bBodyMissing)&&S47FigureLife::Live(bLifeOn,true,FVector::Distance(W.Eye,At));
  bool bLifePose=false;
  if(bLife)
  {
   Lf.Use(S47FigureLife::EKind::Kelly,S47FigureLife::SeedFor(F->Seed(),S47FigureLife::EKind::Kelly,S));
   const double Faced=Lf.Ready()?Lf.Pose().Yaw:Yaw;
   const FQuat LifeTilt=W.Jolt[S]>0?FQuat(FVector(FMath::Cos(Faced),0,-FMath::Sin(Faced)),-.32*W.Jolt[S]):FQuat::Identity;
   bLifePose=Lf.Step(Dt,At,Yaw,LifeTilt);
  }
  else Lf.Reset();
  const float Glow=float(PaleBase+PaleLit*W.LitK[S]);
  // Its night light (SCEN-JN-LOOK-20261122): from above, on the side of the one looking; more while a light is on it.
  const FVector KeyAt=KeyFrom(At,W.Eye),KeyAim=At+FVector(0,KeyAimUp,0);
  const double KeyCd=NightCd+LitCd*W.LitK[S];
  if(S==0)
  {
   static const FString BodyKind(Body);
   FProp* P=W.bBodyMissing||(!bShow&&!W.bFig[S])?nullptr:bShow?Prop(BodyKind):FindProp(BodyKind); // (Tom's figure is private: a build without it asks no more)
   if(P)
   {
    if(bShow&&bLife){if(bLifePose){const S47FigureLife::FPose& L=Lf.Pose();PoseLife(*P,L.Foot,L.Yaw,L.Tilt,L.Scale);}}
    else if(bShow)PoseProp(*P,At,Yaw,Tilt);
    ShowProp(*P,bShow); // (hidden: its beam and its pale are put out with it)
    if(bShow){PropSheen(*P,Pale,Glow);PropBeam(*P,KeyAt,KeyAim,KeyCd,KeyRadiusM);}
   }
   else if(bShow&&!W.bBodyMissing){W.bBodyMissing=true;UE_LOG(LogS47Siege,Display,TEXT("S47: siege: no body for them in this build (Tom's figure is private): nothing is drawn, only heard"));}
   W.bFig[S]=bShow&&P!=nullptr;
  }
  else if(UStaticMeshComponent* B2=W.Body2.Get())
  {
   if(bShow&&bLife)
   {
    if(bLifePose){const S47FigureLife::FPose& L=Lf.Pose();double E[16];S47Three::Compose(L.Foot,L.Turn(),L.Scale,E);B2->SetWorldTransform(S47Three::MatToUE(E));}
    if(UMaterialInstanceDynamic* Sh=W.Sheen2.Get())Sh->SetScalarParameterValue(TEXT("Brightness"),Glow);
   }
   else if(bShow)
   {
    double E[16];S47Three::Compose(At,Tilt*S47Three::Euler(0,Yaw,0),FVector(1),E);B2->SetWorldTransform(S47Three::MatToUE(E));
    if(UMaterialInstanceDynamic* Sh=W.Sheen2.Get())Sh->SetScalarParameterValue(TEXT("Brightness"),Glow);
   }
   if(B2->IsVisible()!=bShow)B2->SetVisibility(bShow,true);
   AimKey(W.Key2.Get(),KeyAt,KeyAim,bShow?KeyCd:0.);
   W.bFig[S]=bShow;
  }
  else W.bFig[S]=false;
  if(W.bFig[S])W.FigAt[S]=At;
 }
 // ---- the shack's board and plank: they go across in their own time (ShutSeconds), leaning by the wall when open ----
 if(W.bUsable&&bShack&&bDraw)
 {
  W.BoardK=FMath::Clamp(W.BoardK+(W.bBoardWant?1.:-1.)*Dt/ShutSeconds,0.,1.);
  W.PlankK=FMath::Clamp(W.PlankK+(W.bPlankWant?1.:-1.)*Dt/ShutSeconds,0.,1.);
  // Walked out through a barred door: the plank falls (the building's two ways out stay ways out).
  if(W.PlankK>.5&&!bRoom&&bWhere&&FVector2D::Distance(FVector2D(Px,Pz),Place)<S47LandLineShack::HalfZ+1.2&&Pz>Place.Y+S47LandLineShack::HalfZ-.2){W.bPlankWant=false;W.PlankK=0;}
  using namespace S47LandLineShack;
  FVector Gnd;
  if(WorldOf(Place.X,Place.Y,Gnd))
  {
   const double Fl=Gnd.Y+Floor;
   const FVector2D BoardOpen=Place+FVector2D(-HalfX+WallIn+.08,WinZ+.75),BoardShut=Place+FVector2D(-HalfX+WallIn+.03,WinZ);
   const FVector2D PlankOpen=Place+FVector2D((BackX0+BackX1)*.5+.85,HalfZ-WallIn-.08),PlankShut=Place+FVector2D((BackX0+BackX1)*.5,HalfZ-WallIn-.03);
   const double Bk=FMath::SmoothStep(0.,1.,W.BoardK),Pk=FMath::SmoothStep(0.,1.,W.PlankK);
   const auto Put=[&](UStaticMeshComponent* C,const FVector2D& From,const FVector2D& To2,double K,double UpFrom,double UpTo,const FVector& Size,double LeanFrom)
   {
    if(!C)return;
    FVector A0;if(!WorldOf(FMath::Lerp(From.X,To2.X,K),FMath::Lerp(From.Y,To2.Y,K),A0))return;
    const FVector Mid(A0.X,Fl+FMath::Lerp(UpFrom,UpTo,K),A0.Z);
    double E[16];S47Three::Compose(Mid,S47Three::Euler(0,0,LeanFrom*(1.-K)),Size,E);C->SetWorldTransform(S47Three::MatToUE(E));
    if(C->bHiddenInGame){C->SetHiddenInGame(false);C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);}
   };
   Put(W.Board.Get(),BoardOpen,BoardShut,Bk,.48,WinY-Floor,FVector(.04,.92,.92),.22);
   Put(W.Plank.Get(),PlankOpen,PlankShut,Pk,.55,.98,FVector(1.05,.2,.05),0.);
  }
 }
 // ---- the prints where they stood, from the end until the next evening; found close, by day or by the lamp ----
 {
  int32 Piece=0;bool bNearPrint=false;FVector NearAt=FVector::ZeroVector;
  if(O.bPrints&&bDraw&&W.Prints.Num()==FS47SiegeWorld::PrintPieces)
  {
   for(int32 J=0;J<FS47Siege::MostOpen;++J)
   {
    FVector2D R;if(!SiegeS.StoodPoint(J,R))continue;
    const FVector2D Toward=(Place-R).GetSafeNormal();
    const double Yaw=FMath::Atan2(Toward.X,Toward.Y);
    for(int32 K=0;K<2;++K)
    {
     const FVector2D Side(Toward.Y,-Toward.X);
     const FVector2D P2=R+Side*(K?.16:-.16)+Toward*(K?.22:-.1);
     FVector G;if(!WorldOf(P2.X,P2.Y,G))continue;
     if(UStaticMeshComponent* Sole=W.Prints[Piece].Get()){double E[16];S47Three::Compose(G+FVector(0,.004,0),S47Three::Euler(0,Yaw,0),FVector(.07,.012,.15),E);Sole->SetWorldTransform(S47Three::MatToUE(E));if(!Sole->IsVisible())Sole->SetVisibility(true);}
     if(UStaticMeshComponent* Claw=W.Prints[Piece+1].Get()){double E[16];S47Three::Compose(G+FVector(Toward.X*.11,.005,Toward.Y*.11),S47Three::Euler(0,Yaw,0),FVector(.11,.01,.02),E);Claw->SetWorldTransform(S47Three::MatToUE(E));if(!Claw->IsVisible())Claw->SetVisibility(true);}
     Piece+=2;
     if(!Driving()&&AwayFrom(G)<4.&&AngleDeg(W.Fwd,G-W.Eye)<50){bNearPrint=true;NearAt=G;}
    }
   }
  }
  for(int32 I=Piece;I<W.Prints.Num();++I)if(UStaticMeshComponent* C=W.Prints[I].Get())if(C->IsVisible())C->SetVisibility(false);
  const int32 Of=SiegeS.Ended();
  if(bNearPrint&&Of>0&&!SiegeS.Has(TEXT("prints"),Of)&&(Daylight(Clock)||bLampOn))
  {
   SiegeS.Found(TEXT("prints"),Of);
   const bool bCabPrints=W.LastKind!=EShelter::Room;
   FString Text=FS47Siege::PrintsRecord(PlaceId,bCabPrints?EShelter::Cab:EShelter::Room);
   if(bCabPrints&&(SiegeS.UsedMask()&4u))Text+=TEXT(" ")+FS47Siege::HoodRecord();
   F->RecordEvidence(Key(TEXT("prints"),Of),Text);S47SiegePlayLocal::DossierTag(F,Key(TEXT("prints"),Of),S47Dossier::EType::Ground,Of);
   Deed(TEXT("You found small clawed prints in the dust under the windows."));
   UE_LOG(LogS47Siege,Display,TEXT("S47: siege: the prints found at %.1f m (%s)"),AwayFrom(NearAt),Daylight(Clock)?TEXT("by day"):TEXT("by the lamp"));
   M->RequestAutosave();
  }
 }
 // ---- the evening after, at Baca's: his word on the CB (or Dale's), once ----
 if(bBaca&&SiegeS.Ended()==Night-1&&W.WordNight!=Night&&H>=FS47Siege::CallFrom&&H<FS47Siege::CallUntil&&Paced>=W.WordTry&&Now.Id.IsEmpty()&&!(F->Visitors&&F->Visitors->BacaGone()))
 {
  W.WordNight=Night;W.WordTry=Paced+120;
  const FString Word=FS47Siege::BacaAfter(SiegeS.How());
  Tip({Word},TEXT("man"),TEXT("Eloy Baca called about last night."),nullptr,nullptr);
  UE_LOG(LogS47Siege,Display,TEXT("S47: siege: Baca's word the evening after (%s)"),FS47Siege::EndName(SiegeS.How()));
 }
}
