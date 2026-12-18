#include "S47Happenings.h"
#include "S47AlienKinds.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Cairn.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47LandCairn.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Sneak.h"
#include "S47Tape.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CairnMan,Log,All);

// SCEN-CAIRN-20261121 (S47Cairn.h): scenario E in the world. What FS47Cairn says is drawn with what the happenings have: the man's own
// body (the prop glimpse_nordic, Tom's figure, which the camera claims as strange.nordic as it does on the rise), his chord
// (S47AlienKinds' Nordic signature) on the car radio, the field recorder, the cairn's top stone (S47LandCairn); the records, the
// dossier's tags (Silver) and the attention.
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
namespace S47CairnPlayLocal
{
 const TCHAR* const Body=TEXT("glimpse_nordic");
 const TCHAR* const ChordKey=TEXT("cairn_radio");
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("cairn_%s_d%d"),What,Night);}
}

FString FS47Happenings::CairnPlace() const
{
 if(!CairnDevPlace.IsEmpty())return CairnDevPlace;
 return M&&M->Freeform?FS47Cairn::PlaceFor(M->Freeform->Seed()):FString(FS47Cairn::Places[0]);
}
bool FS47Happenings::CairnPlaceAt(double& OutX,double& OutZ) const
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FString Id=CairnPlace();
 // The cairn drifts (FS47Places::Stand): where it stands today.
 if(Id==TEXT("cairn")&&M->Freeform->Places&&M->Freeform->Places->Spot(Id,OutX,OutZ))return true;
 const FS47EventPlace* Pl=M->Freeform->EventPlaces->Find(Id);if(!Pl)return false;
 OutX=Pl->X;OutZ=Pl->Z;return true;
}
bool FS47Happenings::CairnFigure(double& OutX,double& OutZ) const
{
 if(!CMan.Up())return false;
 OutX=CairnAtX;OutZ=CairnAtZ;return true;
}

void FS47Happenings::StepCairn(double Dt)
{
 using namespace S47CairnPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web)return;
 double PlX=0,PlZ=0;if(!CairnPlaceAt(PlX,PlZ))return;
 const FString PlaceId=CairnPlace();
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 FS47Cairn::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.bForced=bCairnTest;
 // A real game's night (or the test's), never in the first shift.
 In.bLive=bCairnTest||(F->RulesLive()&&!F->InTutorial());
 double Px=0,Pz=0;const bool bWhere=PlayerRoad(Px,Pz);
 const FVector2D Player(Px,Pz),Place(PlX,PlZ);
 In.PlaceM=bWhere?FVector2D::Distance(Player,Place):1e9;
 In.FigureM=bWhere&&CMan.Up()?FVector2D::Distance(Player,FVector2D(CairnAtX,CairnAtZ)):1e9;
 In.bOutside=bWhere&&(Driving()||(Outdoors()&&!FS47FieldRadio::InSaroBuilding(M)));
 // Nothing else holds the ground: no happening under way (a danger above all), no week's case on its place.
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M);
 // He comes only unseen: where he would stand is not in the player's view.
 const FVector2D Spot=FS47Cairn::StandAt(Player,Place,CMan.Sightings());
 FVector SpotAt;
 In.bSpotInView=!bWhere||!WorldOf(Spot.X,Spot.Y,SpotAt)||Seen(SpotAt+FVector(0,1,0),2000,38);
 FVector FigAt=FVector::ZeroVector;const bool bFigAt=CMan.Up()&&WorldOf(CairnAtX,CairnAtZ,FigAt);
 // Seen: in the view, nothing solid between. He is pale as moonlight on chalk (Tom's figure: «silver, or only the moon on him»), so he
 // shows by his own pale within SeenM even in the dark, where the shade needs the sky or a light.
 In.bSeen=bFigAt&&FindProp(Body)&&SeenLit(FigAt+FVector(0,1.6,0),FS47Cairn::SeenM,24,LitOwn,Body);
 In.bRadioNear=Driving()&&M->CarRadio&&M->CarRadio->Live();
 In.bRecording=F->Tape&&F->Tape->Recording();
 // PHOTO-SNEAK-20261130 (5): on foot, crouched with the lamp off (FS47Cairn::MinFor, HoldFor; s47.sneak.CairnClose)
 In.bLowDark=bWhere&&!Driving()&&M->Player&&S47Sneak::LowAndDark(M->Player->Sneak(),M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
 const FS47Cairn::EPhase Was=CMan.Phase();
 const FS47Cairn::FOut O=CMan.Step(Dt,In);
 if(CMan.Phase()!=Was)
  UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man phase %s -> %s, night %d %s, at %s, the player %.0f m from it%s"),FS47Cairn::PhaseName(Was),FS47Cairn::PhaseName(CMan.Phase()),Night,*S47Hap::ClockText(Clock),*PlaceId,
   In.PlaceM,In.bOutside?TEXT(""):TEXT(" (not out of doors)"));
 // 1 and 3: he stands, at the standoff for the times he has been seen, turned to the player.
 if(O.bAppear)
 {
  CairnAtX=Spot.X;CairnAtZ=Spot.Y;
  const bool bBody=Prop(Body)!=nullptr;
  UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man stands at %.0f %.0f, %.0f m from the player (time %d tonight, seen %d before)%s"),CairnAtX,CairnAtZ,FVector2D::Distance(Player,Spot),CMan.Tonight(),CMan.Sightings(),
   bBody?TEXT(""):TEXT(": no body for him in this build, nothing is drawn"));
 }
 if(FProp* P=FindProp(Body))
 {
  if(CMan.Up()&&Now.Id.IsEmpty())
  {
   FVector At;
   if(WorldOf(CairnAtX,CairnAtZ,At))
   {
    const FVector To=PlayerAt()-At;PoseProp(*P,At,FMath::Atan2(To.X,To.Z));ShowProp(*P,true);
    // SCEN-READABLE-20261121: his pale, a moonlight on him alone, high on the player's side (lighting channel 1: the land and the
    // sky are not lifted). Read in the dark at 75 m as a pale still figure; by day it is lost in the sun.
    const FVector Flat=FVector(To.X,0,To.Z).GetSafeNormal();
    const FVector From=At+Flat*(FS47Cairn::PaleM*.6)+FVector(0,FS47Cairn::PaleM*.8,0);
    const double Pale=FS47Cairn::Pale()*(Daylight(F->Clock())?0.:1.);
    PropBeam(*P,From,At+FVector(0,1.,0),FS47Cairn::PaleCd*Pale,1.4);
    PropSheen(*P,0xd2dbe8,float(FS47Cairn::PaleGlow*Pale));
   }
   bCairnShown=true;
  }
  else if(bCairnShown)
  {
   bCairnShown=false;
   PropBeam(*P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);
   PropSheen(*P,0,0.f);
   if(Now.Id.IsEmpty())ShowProp(*P,false);
  }
 }
 if(O.bSeenNow)
 {
  const double Away=FVector2D::Distance(Player,FVector2D(CairnAtX,CairnAtZ));
  const FString K=Key(TEXT("man"),Night);
  const FString Text=FS47Cairn::SeenRecord(PlaceId,S47Hap::ClockText(Clock),CMan.Sightings(),Away);
  if(!F->HasFinding(K))F->RecordEvidence(K,Text);
  else F->AppendFinding(K,FString::Printf(TEXT(" At %s he was there again, %s."),*S47Hap::ClockText(Clock),Away>=100?TEXT("nearer"):TEXT("nearer still")));
  // EVIDENCE-DOSSIER: seen, his SHAPE (on film only with a photograph: the claim strange.nordic does that at OPS).
  F->TagEvidence(K,S47Dossier::EKind::Silver,S47Dossier::EType::Shape,Night);
  Deed(FString::Printf(TEXT("You saw a man standing by %s."),*FS47Cairn::PlaceWords(PlaceId)));
  UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man seen at %.0f m (%d times in the game)"),Away,CMan.Sightings());
  M->RequestAutosave();
 }
 if(O.Gone!=FS47Cairn::EGone::None)
 {
  UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man gone (%s), night %d %s"),FS47Cairn::GoneName(O.Gone),Night,*S47Hap::ClockText(Clock));
  if(O.Gone==FS47Cairn::EGone::Approached&&!F->HasFinding(Key(TEXT("near"),Night)))
  {
   F->RecordEvidence(Key(TEXT("near"),Night),FS47Cairn::NearRecord(S47Hap::ClockText(Clock),Daylight(Clock)));
   Deed(TEXT("You walked out to where the man had stood."));
   M->RequestAutosave();
  }
 }
 // 1: his chord on the car radio near the place, looping round the signature's window (S47AlienKinds::Follow starts it again).
 if(O.Chord>0)
 {
  if(CairnChordAt<S47AlienKinds::SignalFrom||CairnChordAt>=S47AlienKinds::SignalFrom+S47AlienKinds::SignalSeconds-.1)CairnChordAt=S47AlienKinds::SignalFrom;
  S47AlienKinds::Follow(M->Audio,ChordKey,true,CairnChordAt,ES47AlienKind::Nordic,uint32(F->Seed())^0x43484f52u,O.Chord>.7?.6f:.4f); // (stepped: a new level starts it again)
  CairnChordAt+=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.25):0.;
  if(!bCairnChord){bCairnChord=true;UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man chord on the car radio, %.0f m from the place"),In.PlaceM);}
  if(O.Chord>.5&&!F->HasFinding(Key(TEXT("chord"),Night)))F->RecordEvidence(Key(TEXT("chord"),Night),FS47Cairn::ChordRecord(S47Hap::ClockText(Clock)));
 }
 else if(bCairnChord){bCairnChord=false;S47AlienKinds::Hush(ChordKey);CairnChordAt=0;}
 // 4 and 5: what the player did, and what it leaves.
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47Cairn::TapeRecord(S47Hap::ClockText(Clock)));
  F->TagEvidence(Key(TEXT("tape"),Night),S47Dossier::EKind::Silver,S47Dossier::EType::Tape,Night);
  UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man on the field recorder (night %d)"),Night);
  M->RequestAutosave();
 }
 if(O.bEase&&F->Attention)
 {
  const double Before=F->Attention->Score();
  F->Attention->Ease(FS47Cairn::EaseSeconds);
  UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man left be: the attention eases %.1f -> %.1f"),Before,F->Attention->Score());
 }
 // The cairn's top stone (wherever he stands this game, the cairn is his once he has been seen).
 if(S47LandCairn::Available()&&F->Places)
 {
  double Cx=0,Cz=0;FVector CairnAt;
  if(F->Places->Spot(TEXT("cairn"),Cx,Cz)&&bWhere)
  {
   const double CairnM=FVector2D::Distance(Player,FVector2D(Cx,Cz));
   const bool bAt=WorldOf(Cx,Cz,CairnAt);
   const bool bInView=bAt&&CairnM<600&&Seen(CairnAt+FVector(0,.8,0),600,40);
   if(CMan.StoneStep(Night,H,S47LandCairn::CapOff()>.5,CairnM,bInView))
   {
    F->RecordEvidence(Key(TEXT("stone"),Night),FS47Cairn::StoneRecord(S47Hap::ClockText(Clock)));
    Deed(TEXT("You left the cairn's top stone off."));
    UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man: the top stone left off the cairn (night %d)"),Night);
    M->RequestAutosave();
   }
   if(CMan.RightNow())
   {
    S47LandCairn::SetBack();CMan.Righted(Night);
    UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man: the top stone is set back on the cairn by morning (left off night %d, now night %d %s)"),CMan.StoneNight(),Night,*S47Hap::ClockText(Clock));
    M->RequestAutosave();
   }
   // Found set back: close to, by day or by the lamp, the cairn in view.
   const int32 R=CMan.RightedOn();
   if(R>0&&R>=CMan.StoneNight()&&!F->HasFinding(Key(TEXT("righted"),CMan.StoneNight()))&&!Driving()&&CairnM<12&&bAt&&SeenLit(CairnAt+FVector(0,1.1,0),14,40,LitGround))
   {
    F->RecordEvidence(Key(TEXT("righted"),CMan.StoneNight()),FS47Cairn::RightedRecord(S47Hap::ClockText(Clock)));
    Deed(TEXT("You found the cairn's top stone set back on."));
    UE_LOG(LogS47CairnMan,Display,TEXT("S47: cairn man: the set-back top stone found at %.1f m"),CairnM);
    M->RequestAutosave();
   }
  }
 }
}
