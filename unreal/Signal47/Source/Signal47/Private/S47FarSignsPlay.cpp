#include "S47Happenings.h"
#include "S47AlienAgenda.h"
#include "S47AlienKinds.h"
#include "S47Ambience.h"
#include "S47Arroyo.h"
#include "S47Audio.h"
#include "S47Cairn.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FarSigns.h"
#include "S47FarmSite.h"
#include "S47FreeformDirector.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47MissionFeed.h"
#include "S47MissionTank.h"
#include "S47NightTiers.h"
#include "S47Places.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FarSigns,Log,All);

// M1-FARSIGNS-20261121 (S47FarSigns.h): the far signs of scenarios C, E, F and G in the world. A run is started when the player is where
// it can be heard or seen (SARO outdoors; the road for the feed store's lights), the scenario's own night and hour is on, and nothing
// else holds the ground. Drawn with what there is: the ambience's far recordings, the happenings' figure props and window lamp, the
// alien kinds' signatures. What it leaves is a finding, a dossier tag and a pencilled place on the field map; nothing is counted as met.
namespace S47Hap
{
 FString ClockText(double Clock);
}
namespace S47FarSignsPlayLocal
{
 // The sources a run holds, to cut them short (the coyotes, the dogs): one player, so one set.
 TArray<TSharedPtr<FS47BufferSourceNode>> Held;
 const TCHAR* const Nordic=TEXT("glimpse_nordic");
 const TCHAR* const ChordKey=TEXT("farsign_chord");
}

void FS47Happenings::StepFarSigns(double Dt)
{
 using namespace S47FarSignsPlayLocal;
 using EK=FS47FarSigns::EKind;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->Web||!M->Player||!M->World||!M->Audio||!FMath::IsFinite(Dt)||Dt<0)return;
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const int32 Seed=F->Seed();
 // The world's own place of a kind: its id, its title and its road-local point.
 const auto PlaceOf=[&](EK K,FString& Id,FString& Title,FVector2D& At)
 {
  switch(K)
  {
   case EK::Arroyo:Id=FS47Arroyo::PlaceFor(Seed);break;
   case EK::Cairn:Id=CairnPlace();break;
   case EK::Tank:Id=FS47MissionTank::PlaceFor(Seed);break;
   default:Id=FS47MissionFeed::PlaceFor(Seed);break;
  }
  const FS47EventPlace* P=F->EventPlaces->Find(Id);if(!P)return false;
  Title=P->Title;At=FVector2D(P->X,P->Z);
  double Cx=0,Cz=0;if(K==EK::Cairn&&CairnPlaceAt(Cx,Cz))At=FVector2D(Cx,Cz);
  return true;
 };
 const auto Hide=[&]
 {
  for(const TSharedPtr<FS47BufferSourceNode>& S:Held)if(S.IsValid()&&M->Audio->Ctx.IsValid())S->Stop(M->Audio->Ctx->CurrentTime());
  Held.Reset();
  S47AlienKinds::Hush(ChordKey);
  // Only what this kind drew, and never a body another system holds (the cairn's own man, the Shadow Man).
  const int32 Was=FarRun.Active;
  if(Was==int32(EK::Cairn)&&!CMan.Up()){if(FProp* P=FindProp(Nordic)){PropBeam(*P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);PropSheen(*P,0,0.f);ShowProp(*P,false);}}
  if(Was==int32(EK::Tank)){if(FProp* G=FindProp(FString(TEXT("shadeglow"))))ShowProp(*G,false);} // the card belongs to the far sign alone, also when the Shadow Man holds the shade body
  if(Was==int32(EK::Tank)&&!SMan.Up()){if(FProp* P=FindProp(FString(TEXT("shade")))){PropSheen(*P,0,0.f);ShowProp(*P,false);}}
  if(Was==int32(EK::Feed)&&FarRun.bRoad){if(FProp* P=FindProp(TEXT("window"))){PropLamps(*P,0.f);ShowProp(*P,false);}}
 };
 // The run under way.
 if(FarRun.Active>=0)
 {
  const EK K=EK(FarRun.Active);
  const bool bEnd=!FS47FarSigns::Enabled()||!Now.Id.IsEmpty()||(K==EK::Cairn&&CMan.Up())||(F->Taken&&F->Taken->Busy())||(F->FarmSite&&F->FarmSite->VisitWantsGround())||!F->Active()||M->Web->Area()!=(FarRun.bRoad?FString(TEXT("road")):FString(TEXT("saro")));
  FString Id,Title;FVector2D Place;
  if(bEnd||!PlaceOf(K,Id,Title,Place)){Hide();UE_LOG(LogS47FarSigns,Display,TEXT("S47: far sign %s ended early at %.1f s (something else holds the ground)"),FS47FarSigns::Id(K),FarRun.Age);FarRun.Stop();return;}
  const bool bRoad=FarRun.bRoad;
  FVector Ear=PlayerAt();
  const FVector2D A=FarRun.Where;FVector Src;
  if(!WorldOf(A.X,A.Y,Src)){Hide();FarRun.Stop();return;}
  FarRun.Age+=FMath::Min(Dt,.25);
  const double T=FarRun.Age;
  const FString ClockT=S47Hap::ClockText(Clock);
  const auto Keep=[&](bool bFull)
  {
   if(FarRun.bKept)return;
   FarRun.bKept=true;
   double Px=0,Pz=0;const FVector2D From=PlayerRoad(Px,Pz)?FVector2D(Px,Pz):FarRun.Place;
   const FString Key=FS47FarSigns::Key(K,Night,bRoad);
   if(!F->HasFinding(Key))
   {
    F->RecordEvidence(Key,FS47FarSigns::Record(K,ClockT,FS47FarSigns::Compass(From,FarRun.Place),bRoad,bFull));
    using DK=S47Dossier::EKind;using DT=S47Dossier::EType;
    switch(K)
    {
     case EK::Arroyo:F->TagEvidence(Key,DK::Low,DT::Animals,Night);break;
     case EK::Cairn:F->TagEvidence(Key,DK::Silver,DT::Shape,Night);break;
     case EK::Tank:F->TagEvidence(Key,DK::Tall,bFull?DT::Shape:DT::Animals,Night);break;
     default:F->TagEvidence(Key,DK::Low,bRoad?DT::Lamp:DT::Animals,Night);break;
    }
   }
   // The map: the place is heard of where the book has it, and pencilled where it is (the floor's own pencil: one a night).
   if(F->Places&&FS47Places::Def(Id))F->Places->Hear(Id);
   const TCHAR* Like=K==EK::Arroyo?TEXT("mine_knock"):K==EK::Feed?TEXT("dogs_hush"):TEXT("horizon_figure");
   F->FloorTrace(Like,Title,true,FarRun.Place.X,FarRun.Place.Y);
   M->UI->Toast(FS47FarSigns::Toast(K,bRoad),6);
   UE_LOG(LogS47FarSigns,Display,TEXT("S47: far sign %s kept night %d %s from %.0f m, finding %s%s"),FS47FarSigns::Id(K),Night,*ClockT,FVector2D::Distance(From,FarRun.Place),*Key,bRoad?TEXT(" (from the road)"):TEXT(""));
   M->RequestAutosave();
  };
  const FVector Toward=(Ear-Src).GetSafeNormal();
  const double Yaw=FMath::Atan2(Toward.X,Toward.Z);
  switch(K)
  {
   case EK::Arroyo:
   {
    // Coyotes up the wash; a knocking carried up it, two and two; the coyotes cut off in the middle of a howl.
    if(FarRun.Beat<1)
    {
     FarRun.Beat=1;
     const FVector At=Src+FVector(0,1,0);
     if(const TSharedPtr<FS47AudioBuffer> Clip=FS47Ambience::NightClip(TEXT("coyote")))
     {
      TSharedPtr<FS47BufferSourceNode> S=M->Audio->Night->PlayBufferAt(Clip,Ear,At,1.0,1.0,200);
      if(S.IsValid())Held.Add(S);
     }
     else if(M->Audio->Night)M->Audio->Night->CoyotesFrom(Ear,At);
    }
    if(FarRun.Beat<2&&T>=FS47FarSigns::KnockAt)
    {
     FarRun.Beat=2;
     FVector From=Src;From.Y=Ear.Y;FVector Dir=From-Ear;Dir.Y=0;if(Dir.Size()>70)From=Ear+Dir.GetSafeNormal()*70;
     const FString Thud=M->Audio->Or(TEXT("thudSoft"),TEXT("metalTap"));
     for(int32 I=0;I<3;++I)
     {
      FS47Sound O;O.Gain=.7f;O.Rate=.55f;O.Lp=420.f;O.At=From;O.When=float(I*1.15);M->Audio->Sfx(Thud,O);
      O.When=float(I*1.15+.26);O.Gain*=.7f;O.Rate=.5f;M->Audio->Sfx(Thud,O);
     }
    }
    if(FarRun.Beat<3&&T>=FS47FarSigns::CutAt)
    {
     FarRun.Beat=3;
     for(const TSharedPtr<FS47BufferSourceNode>& S:Held)if(S.IsValid()&&M->Audio->Ctx.IsValid())S->Stop(M->Audio->Ctx->CurrentTime()+.03);
     Held.Reset();
     Keep(true);
    }
    break;
   }
   case EK::Cairn:
   {
    // A pale point standing on the rise toward the cairn; a few seconds; then not.
    FProp* P=Prop(Nordic);
    if(!P){Hide();FarRun.Stop();UE_LOG(LogS47FarSigns,Display,TEXT("S47: far sign cairn: no body for him in this build, nothing drawn"));return;}
    const FVector To=Ear-Src;
    PoseProp(*P,Src,FMath::Atan2(To.X,To.Z));ShowProp(*P,true);
    const FVector Flat=FVector(To.X,0,To.Z).GetSafeNormal();
    const FVector From=Src+Flat*(FS47Cairn::PaleM*.6)+FVector(0,FS47Cairn::PaleM*.8,0);
    const double Pale=FS47Cairn::Pale();
    PropBeam(*P,From,Src+FVector(0,1.,0),FS47Cairn::PaleCd*Pale,1.4);
    PropSheen(*P,0xd2dbe8,float(FS47Cairn::PaleGlow*2.*Pale));
    // his chord, faint and far, while he stands (S47AlienKinds' Nordic signature on the SFX bus)
    S47AlienKinds::Follow(M->Audio,ChordKey,true,S47AlienKinds::SignalFrom+FMath::Min(T,S47AlienKinds::SignalSeconds-.2),ES47AlienKind::Nordic,uint32(Seed)^0x46415243u,.25f);
    if(Seen(Src+FVector(0,1.0,0),1200,30))FarRun.SeenFor+=Dt;
    if(!FarRun.bKept&&FarRun.SeenFor>=FS47FarSigns::SeenNeeded)Keep(true);
    break;
   }
   case EK::Tank:
   {
    // A windmill's vane screeching with no wind; once, a tall dark shape on the sky line.
    if(FarRun.Beat<1)
    {
     FarRun.Beat=1;
     if(M->Audio->Night){M->Audio->Night->MillCreak(Ear,Src+FVector(0,6,0),1.0);}
    }
    if(FarRun.Beat<2&&T>=1.9){FarRun.Beat=2;if(M->Audio->Night)M->Audio->Night->MillCreak(Ear,Src+FVector(0,6,0),1.0);}
    S47AlienKinds::Follow(M->Audio,ChordKey,true,S47AlienKinds::SignalFrom+FMath::Min(T,S47AlienKinds::SignalSeconds-.2),ES47AlienKind::Tall,uint32(Seed)^0x46415254u,T<FS47FarSigns::ShapeAt+FS47FarSigns::ShapeFor?.3f:0.f);
    FProp* P=FindProp(FString(TEXT("shade")));
    if(FarRun.Beat<3&&T>=FS47FarSigns::ShapeAt){FarRun.Beat=3;P=Prop(FString(TEXT("shade")));}
    const bool bShape=T>=FS47FarSigns::ShapeAt&&T<FS47FarSigns::ShapeAt+FS47FarSigns::ShapeFor&&P;
    if(P&&FarRun.Beat>=3)
    {
     if(bShape){const FVector To=Ear-Src;PoseProp(*P,Src,FMath::Atan2(To.X,To.Z));ShowProp(*P,true);PropSheen(*P,0x7f89a6,S47M1::ShadeSeen()?.5f:S47M1::FarShade()?.24f:.10f);
      if(S47M1::ShadeSeen()){if(FProp* G=Prop(FString(TEXT("shadeglow")))){PoseProp(*G,Src,FMath::Atan2(To.X,To.Z));ShowProp(*G,true);}}
      if(Seen(Src+FVector(0,1.4,0),1500,30))FarRun.SeenFor+=Dt;}
     else{PropSheen(*P,0,0.f);ShowProp(*P,false);if(FProp* G=FindProp(FString(TEXT("shadeglow"))))ShowProp(*G,false);}
    }
    if(T>=FS47FarSigns::ShapeAt+FS47FarSigns::ShapeFor)Keep(FarRun.SeenFor>=FS47FarSigns::SeenNeeded);
    break;
   }
   default:
   {
    if(!bRoad)
    {
     // From SARO: every dog in town barks at once and stops together.
     if(FarRun.Beat<1)
     {
      FarRun.Beat=1;
      for(int32 I=0;I<4;++I)
      {
       const FVector At=Src+FVector(FMath::Sin(I*1.7)*22,1,FMath::Cos(I*2.3)*22);
       TSharedPtr<FS47BufferSourceNode> S=M->Audio->Night?M->Audio->Night->PlayAt((I&1)?TEXT("dog1"):TEXT("dog0"),Ear,At,.9,.95+I*.04,150,I*.35):nullptr;
       if(S.IsValid())Held.Add(S);
      }
     }
     if(FarRun.Beat<2&&T>=FS47FarSigns::BarkCutAt)
     {
      FarRun.Beat=2;
      for(const TSharedPtr<FS47BufferSourceNode>& S:Held)if(S.IsValid()&&M->Audio->Ctx.IsValid())S->Stop(M->Audio->Ctx->CurrentTime()+.03);
      Held.Reset();
      Keep(true);
     }
    }
    else
    {
     // From the road: the store's lights, breathing (a breath of 0.84 s, and a dark one now and then).
     FProp* P=Prop(TEXT("window"));
     const FVector Point=F->Director?F->Director->LightPlacePoint(Id):FVector::ZeroVector;
     if(!P||Point.IsZero()){Hide();FarRun.Stop();return;}
     const FVector At=Point+FVector(0,2.2,0);
     const FVector To=Ear-At;
     PoseProp(*P,At,FMath::Atan2(To.X,To.Z));
     const double Ph=FMath::Fmod(T,.84)/.84,K2=(int32(T/.84)%4==3)?.05:(Ph<.62?1.:.18);
     ShowProp(*P,K2>.3);PropLamps(*P,float(K2));
     if(Seen(At,FS47FarSigns::FlickerRoadM+100,40))FarRun.SeenFor+=Dt;
     if(!FarRun.bKept&&FarRun.SeenFor>=FS47FarSigns::SeenNeeded)Keep(true);
    }
    break;
   }
  }
  if(FarRun.Age>=FS47FarSigns::Seconds(K,bRoad))
  {
   Hide();
   UE_LOG(LogS47FarSigns,Display,TEXT("S47: far sign %s over after %.1f s, %s"),FS47FarSigns::Id(K),FarRun.Age,FarRun.bKept?TEXT("kept"):TEXT("nobody saw it"));
   FarRun.Stop();
  }
  return;
 }
 // Nothing under way: is one due, and is the player where it can be heard or seen?
 if(!FS47FarSigns::Enabled()||!F->RulesLive()||F->InTutorial()||!F->Active())return;
 if(!Now.Id.IsEmpty()||CMan.Up()||(F->Taken&&F->Taken->Busy())||(F->FarmSite&&F->FarmSite->VisitWantsGround()))return;
 double Px=0,Pz=0;if(!PlayerRoad(Px,Pz))return;
 const FVector2D Player(Px,Pz);
 const FString Area=M->Web->Area();
 const bool bOut=Driving()||!M->World->Indoors(FVector(M->Player->Pos.X,M->Player->FloorY+1,M->Player->Pos.Z));
 if(!bOut)return;
 const FVector2D PlayerV=Player;
 for(int32 I=0;I<FS47FarSigns::Count;++I)
 {
  const EK K=EK(I);
  if(!FS47FarSigns::NightOn(K,Seed,Night)||!FS47FarSigns::HourOn(K,Seed,Night,H))continue;
  FString Id,Title;FVector2D Place;if(!PlaceOf(K,Id,Title,Place))continue;
  const double Away=FVector2D::Distance(PlayerV,Place);
  if(Away<FS47FarSigns::MinPlaceM)continue; // at the place itself the scenario is the real thing
  // A figure is a glimpse: only from the glimpse hour (S47NightTiers), as everywhere at SARO.
  if(FS47FarSigns::Figure(K)&&!S47NightTiers::Allows(ES47Allowed::Glimpse,FMath::Fmod(H,24.),Night))continue;
  bool bRoad=false;
  if(Area==TEXT("saro")){if(FarRunDone(K,Night,false))continue;}
  else if(K==EK::Feed&&Area==TEXT("road")&&Away<=FS47FarSigns::FlickerRoadM){if(FarRunDone(K,Night,true))continue;bRoad=true;}
  else continue;
  // WEEK4-CURVE-20261125 (s47.alien.AgendaFarSigns): in Retrieve the tall shape waits while the Shadow Man holds the shade's body, and the
  // observer's point stands nearer each night (S47AlienAgenda::FarObserverM; 1 to 21 and with the switch 0 as before).
  const bool bRetrieve=S47AlienAgenda::FarSignsTonight(Night);
  if(K==EK::Tank&&bRetrieve&&SMan.Up())continue;
  const double MaxM=K==EK::Cairn?S47AlienAgenda::FarObserverM(FS47FarSigns::MaxFor(K),Night):FS47FarSigns::MaxFor(K);
  const FVector2D Where=bRoad?Place:FS47FarSigns::Apparent(PlayerV,Place,MaxM);
  FVector Probe;if(!WorldOf(Where.X,Where.Y,Probe))continue;
  if(bRoad)FarRun.DoneRoad=Night;else FarRun.Done[I]=Night;
  FarRun.Start(K,bRoad,Where,Place);
  UE_LOG(LogS47FarSigns,Display,TEXT("S47: far sign %s starts night %d %s: the player in %s, %.0f m from %s (%s), the sign %.0f m off to the %s%s"),FS47FarSigns::Id(K),Night,*S47Hap::ClockText(Clock),*Area,Away,*Id,*Title,
   FVector2D::Distance(PlayerV,Where),*FS47FarSigns::Compass(PlayerV,Place),bRoad?TEXT(", from the road"):TEXT(""));
  return;
 }
}
bool FS47Happenings::FarRunDone(FS47FarSigns::EKind K,int32 Night,bool bRoad) const
{
 return bRoad?FarRun.DoneRoad==Night:FarRun.Done[int32(K)]==Night;
}

// D164 view test: the same start as the natural one (the apparent source on the line to the place, no further than MaxApparentM), at the player's place, any hour.
bool FS47Happenings::DevFarSign(int32 Kind,FVector& OutSrc,FString& Why)
{
 using EK=FS47FarSigns::EKind;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||Kind<0||Kind>=FS47FarSigns::Count){Why=TEXT("no session");return false;}
 const EK K=EK(Kind);const int32 Seed=F->Seed();
 FString Id;
 switch(K){case EK::Arroyo:Id=FS47Arroyo::PlaceFor(Seed);break;case EK::Cairn:Id=CairnPlace();break;case EK::Tank:Id=FS47MissionTank::PlaceFor(Seed);break;default:Id=FS47MissionFeed::PlaceFor(Seed);break;}
 const FS47EventPlace* P=F->EventPlaces->Find(Id);if(!P){Why=TEXT("no place ")+Id;return false;}
 FVector2D Place(P->X,P->Z);double Cx=0,Cz=0;if(K==EK::Cairn&&CairnPlaceAt(Cx,Cz))Place=FVector2D(Cx,Cz);
 double Px=0,Pz=0;if(!PlayerRoad(Px,Pz)){Why=TEXT("player not on the road frame");return false;}
 const FVector2D Where=FS47FarSigns::Apparent(FVector2D(Px,Pz),Place,FS47FarSigns::MaxFor(K));
 if(!WorldOf(Where.X,Where.Y,OutSrc)){Why=TEXT("source not in this area");return false;}
 FarRun.Start(K,false,Where,Place);
 UE_LOG(LogS47FarSigns,Display,TEXT("S47: far sign %s forced: place %s %.0f m off, source %.0f m off"),FS47FarSigns::Id(K),*Id,FVector2D::Distance(FVector2D(Px,Pz),Place),FVector2D::Distance(FVector2D(Px,Pz),Where));
 return true;
}
