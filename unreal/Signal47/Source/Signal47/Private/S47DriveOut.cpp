#include "S47Happenings.h"
#include "S47ReadableFar.h"
#include "S47PhotoLoop.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47Places.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DriveOut,Log,All);

// PHOTO-LOOP-20261122 (S47PhotoLoop.h, (d); Tom 22 November: «Én harmløs hendelse du kjører ut til, for eksempel to lys som rygger en
// tilhenger»; the critics' change 5, FOTO_LOKKE_KRITIKK_2026-11-20.md). Once in each four nights from night 3 somebody on the highway
// sees two lights low by a gate far out and calls it in, the ANYWHERE way: on the CB in his own words, or passed on by Dale on the walkie.
// Heard on its night, a note and a vague circle on the map. Out there a pickup is backing a stock trailer up to a pipe gate, its two red
// lamps the lights he saw. It is harmless, and nothing says so: no claim, no fasit, no dread; seen it is a night record like any other,
// so its print is a field record at OPS, and made out close the record says what it was. Made of what is there: the happenings' props
// (S47Happenings.cpp: the rig, its reverse lamps, the gate), the call (Tip), the circle (FS47Places::CallCircle) and the records.

namespace
{
 // The props' kinds, made once (FindProp takes an FString: none made in the frame's step).
 const FString& RigKindStr(){static const FString K(S47PhotoLoop::RigKind);return K;}
 const FString& ReverseKindStr(){static const FString K(S47PhotoLoop::ReverseKind);return K;}
 const FString& GateKindStr(){static const FString K(S47PhotoLoop::GateKind);return K;}
 // The way the gate is turned (the rig's nose from it), by the seed and the day: the same after a Continue.
 double GateYaw(int32 Seed,int32 Day){return double(FS47NightRhythm::Roll(Seed,Day,0x44524f59u))*2.*UE_DOUBLE_PI;}
 // The gate stands this far to the side of the place's own spot, off whatever is drawn there (a windmill's tower, a tank).
 constexpr double AsideM=25.;
 // Today's called-in circle (its To is the gate), the newest.
 const FS47Places::FBearing* CallOf(const FS47Places& P,int32 Day)
 {
  const FS47Places::FBearing* Out=nullptr;
  for(const FS47Places::FBearing& B:P.Bearings())if(B.Why==FS47Places::NoteCall&&B.Day==Day&&B.bTo)Out=&B;
  return Out;
 }
 // A place's words from its id: the land's, the catalogue's, or the land itself.
 FString TitleOf(const FS47FreeformSession& F,const FString& PlaceId)
 {
  if(const FS47Places::FDef* D=FS47Places::Def(PlaceId))return D->Title;
  if(F.EventPlaces)if(const FS47EventPlace* E=F.EventPlaces->Find(PlaceId))return E->Title;
  return TEXT("the land out there");
 }
}

void FS47Happenings::HideDriveOut()
{
 DriveOutAge=-1;
 S47ReadableFar::Show(M,TEXT("driveout"),{}); // READABLE-FAR-20261127
 if(!bDriveOutShown)return;
 bDriveOutShown=false;
 if(FProp* P=FindProp(RigKindStr()))ShowProp(*P,false);
 if(FProp* P=FindProp(ReverseKindStr()))ShowProp(*P,false);
 if(FProp* P=FindProp(GateKindStr()))ShowProp(*P,false);
}

void FS47Happenings::StepDriveOut(double Dt)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Places||!F->RulesLive()||F->InTutorial()){HideDriveOut();return;}
 StepDriveOutRig(Dt);
 // the call: asked every two seconds, once a night on its night
 DriveOutTry-=Dt;if(DriveOutTry>0)return;DriveOutTry=2.;
 const double Clock=F->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!S47PhotoLoop::DriveOut()||DriveOutCalled==Night||!S47PhotoLoop::Tonight(F->Seed(),Night))return;
 // called before tonight: its note, or its circle (a Continue never calls it again)
 if(F->HasFinding(FString::Printf(TEXT("%s%d"),S47PhotoLoop::CallKey,F->Day()))||F->Places->HasNote(FS47Places::NoteCall,F->Day())){DriveOutCalled=Night;return;}
 const double H=HourOfNight(Clock);
 if(H<S47PhotoLoop::CallHour(F->Seed(),Night))return;
 if(H>=S47PhotoLoop::CallLast||BigOwns(Night))
 {
  DriveOutCalled=Night;
  UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out night %d: no call tonight (%s)"),Night,BigOwns(Night)?TEXT("the big night owns it"):TEXT("too late, nothing to hear it on all evening"));
  return;
 }
 // never over a danger holding the ground, a panel, or another word still waiting for a set; and only where it can be heard (the CB in
 // the truck, Dale on the walkie in hand): until then it waits, as a call from out there does
 if((!Now.Id.IsEmpty()&&Now.bDanger)||M->ModalOpen()||!HeldTips.IsEmpty()||CallNow()==0)return;
 const uint32 Not=uint32(ES47PlaceTrait::Town)|uint32(ES47PlaceTrait::Saro)|uint32(ES47PlaceTrait::Indoors);
 const FSpot S=Where(S47PhotoLoop::EventId,uint32(ES47PlaceTrait::Far),uint32(ES47PlaceTrait::Open)|uint32(ES47PlaceTrait::Road),Not,600.,0,1.f,0x44524f55u^uint32(Night));
 DriveOutCalled=Night;
 if(!S.bSet||S.Place.IsEmpty()){UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out night %d: nowhere far out for it"),Night);return;}
 // the gate beside the place's own spot, across the rig's way (the rig backs along its yaw)
 const double Yaw=GateYaw(F->Seed(),F->Day());
 const double GateX=S.X+FMath::Cos(Yaw)*AsideM,GateZ=S.Z-FMath::Sin(Yaw)*AsideM;
 const FString Named=Spoken(S.Title.IsEmpty()?TitleOf(*F,S.Place):S.Title);
 const TWeakObjectPtr<US47Main> WeakMain=M;const uint32 Gen=CallGen;const FString Place=S.Place,Title=Named;
 Tip(S47PhotoLoop::CbLines(Named),FS47NightRhythm::Roll(F->Seed(),Night,0x44524f56u)<.5f?TEXT("man"):TEXT("old"),S47PhotoLoop::DaleLine(Named),
  [WeakMain,Gen,Night,Place,Title,GateX,GateZ]{if(WeakMain.IsValid()&&WeakMain->Freeform&&WeakMain->Freeform->Happenings)WeakMain->Freeform->Happenings->DriveOutHeard(Night,Gen,Place,Title,GateX,GateZ);});
 UsedPlace(S.Place,S47PhotoLoop::EventId);
 UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out night %d: two lights by a gate out past %s (%.0f %.0f) called in %s"),Night,*S.Place,GateX,GateZ,CallNow()==1?TEXT("on the CB"):TEXT("through Dale on the walkie"));
}

void FS47Happenings::DriveOutHeard(int32 Night,uint32 Gen,const FString& Place,const FString& Title,double X,double Z)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(Gen!=CallGen||!F||!F->Places){UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out call heard from an earlier session: let go"));return;}
 const double Clock=F->Clock();
 if(FS47FreeformSession::NightOf(Clock)!=Night){UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out call of night %d heard after its night: let go"),Night);return;}
 F->RecordEvidence(FString::Printf(TEXT("%s%d"),S47PhotoLoop::CallKey,F->Day()),S47PhotoLoop::CallNote(PlaceClock(Clock),Title));
 // ANYWHERE: vague, off the true line by the seed, never on it; after two trips out for nothing a step narrower, never under its floor
 const bool bNarrow=F->Places->NarrowDue();
 const double Spread=bNarrow?S47PhotoLoop::Narrower(CallSpread,S47PhotoLoop::CallFloor):CallSpread;
 const float Roll=FS47NightRhythm::Roll(F->Seed(),Night,0x44524f46u);
 const bool bMapped=F->Places->CallCircle(Place,X,Z,Clock,F->Day(),Spread,CallOffset(Roll,Spread),FS47NightRhythm::Roll(F->Seed(),Night,0x44524f52u),S47PhotoLoop::LiveS);
 const bool bTighter=bMapped&&Spread<CallSpread-.5;
 if(bTighter)F->Places->NarrowSpent(TEXT("the drive-out's call"));
 if(bMapped)Say(S47PhotoLoop::MapSaid(S47Keys::MapSaid())+(bTighter?S47PhotoLoop::NarrowSaid():FString()),3,5);
 UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out night %d: the call was heard, %s"),Night,bMapped?*FString::Printf(TEXT("its circle on the map, give or take %.0f"),Spread):TEXT("no circle (off the map, or one today already)"));
 M->RequestAutosave();
}

void FS47Happenings::StepDriveOutRig(double Dt)
{
 auto* F=M->Freeform.Get();
 const FS47Places::FBearing* B=S47PhotoLoop::DriveOut()?CallOf(*F->Places,F->Day()):nullptr;
 FVector Gate;
 if(!B||!WorldOf(B->ToX,B->ToZ,Gate)){HideDriveOut();return;}
 const double Clock=F->Clock(),Away=AwayFrom(Gate);
 // in the dark while its circle is live; and once it is over, while the player is still out by it (StayNearM: not seen to vanish)
 const bool bLive=FS47Places::Live(*B,Clock)&&HourOfNight(Clock)<S47PhotoLoop::DarkUntil;
 // READABLE-FAR-20261127 (PLAY-1126-03): its two red lamps as far points from FarFromM out (where the rig stops being drawn, faded in) (from every area: WorldOf is this area's
 // terms), while its circle is live in the dark; the rig itself is drawn within DrawnM as before.
 {
  TArray<S47ReadableFar::FPoint> Far;
  if(bLive&&Away>=0&&S47ReadableFar::OnLeg(M)&&S47ReadableFar::FarWanted(S47ReadableFar::On(),false,Away,S47ReadableFar::FarFromM))
  {
   const double Yaw=GateYaw(F->Seed(),B->Day),Off=S47PhotoLoop::RestM;
   const FVector Rig=Gate+FVector(FMath::Sin(Yaw)*Off,1.2,FMath::Cos(Yaw)*Off),Side(FMath::Cos(Yaw)*.8,0,-FMath::Sin(Yaw)*.8);
   for(const FVector& At:{Rig+Side,Rig-Side}){S47ReadableFar::FPoint P;P.At=At;P.Colour=FLinearColor(1.f,.12f,.06f);P.Glow=.9*S47ReadableFar::HandIn(Away,S47ReadableFar::FarFromM);Far.Add(P);}
  }
  if(Away<0||Away>S47PhotoLoop::DrawnM||!(bLive||(bDriveOutShown&&Away<S47PhotoLoop::StayNearM))){HideDriveOut();S47ReadableFar::Show(M,TEXT("driveout"),Far);return;}
  S47ReadableFar::Show(M,TEXT("driveout"),Far);
 }
 FProp* Rig=Prop(RigKindStr());FProp* Gt=Prop(GateKindStr());FProp* Rev=Prop(ReverseKindStr());
 if(!Rig||!Gt){HideDriveOut();return;}
 const double Yaw=GateYaw(F->Seed(),B->Day);
 // it backs the last metres to the gate once the player comes within ApproachM (not saved: after a Continue it backs again)
 if(DriveOutAge<0&&Away<S47PhotoLoop::ApproachM)DriveOutAge=0;
 const double WasAge=DriveOutAge;
 if(DriveOutAge>=0&&DriveOutAge<S47PhotoLoop::BackS+1)DriveOutAge+=Dt;
 const double Off=S47PhotoLoop::RestM+S47PhotoLoop::BackOffset(DriveOutAge<0?0.:DriveOutAge);
 FVector RigAt;
 if(!WorldOf(B->ToX+FMath::Sin(Yaw)*Off,B->ToZ+FMath::Cos(Yaw)*Off,RigAt))RigAt=Gate+FVector(FMath::Sin(Yaw)*Off,0,FMath::Cos(Yaw)*Off);
 PoseProp(*Gt,Gate,Yaw);ShowProp(*Gt,true);
 PoseProp(*Rig,RigAt,Yaw);ShowProp(*Rig,true);
 const bool bBack=DriveOutAge>=0&&S47PhotoLoop::Backing(DriveOutAge);
 if(Rev){PoseProp(*Rev,RigAt,Yaw);ShowProp(*Rev,bBack);if(bBack)PropLamps(*Rev,1.f);}
 PropLamps(*Rig,bBack?1.f:.8f);
 bDriveOutShown=true;
 // backed up to the gate: a door, then the trailer's gate on its chain (the recordings the night places use), heard within earshot
 if(WasAge>=0&&WasAge<S47PhotoLoop::BackS&&DriveOutAge>=S47PhotoLoop::BackS&&Away<S47PhotoLoop::HeardM&&M->Audio)
 {
  const FVector Tail=RigAt+FVector(-FMath::Sin(Yaw)*7.4,1.,-FMath::Cos(Yaw)*7.4);
  FS47Sound Door;Door.At=RigAt+FVector(0,1.,0);Door.Gain=.3f;Door.Rate=.9f;Door.Lp=1600;Door.When=.6f;M->Audio->Sfx(TEXT("thudSoft"),Door);
  for(int32 K=0;K<3;++K){FS47Sound Chain;Chain.At=Tail;Chain.Gain=.18f;Chain.Rate=1.5f+.1f*K;Chain.Lp=2600;Chain.When=2.2f+.16f*K;M->Audio->Sfx(TEXT("metalTap"),Chain);}
 }
 // seen by its own lamps (twice a second): a night record; made out near, the record says what it was
 DriveOutSeeIn-=Dt;if(DriveOutSeeIn>0)return;DriveOutSeeIn=.5;
 if(DriveOutKeyDay!=B->Day){DriveOutKeyDay=B->Day;DriveOutKey=FString::Printf(TEXT("%s%d"),S47PhotoLoop::RecordKey,B->Day);}
 const bool bNear=Away<S47PhotoLoop::MakeOutM;
 if(!F->HasFinding(DriveOutKey))
 {
  // (looked at over the gate's rails: the lamps' height, the rig's own parts not in the way)
  // READABLE-FAR-20261127 (PLAY-1126-04, Tom 26 Nov: «seen from 892 m», the circle grey with nothing seen): within 40 m, or 400 m in view
  double SeeRange=S47PhotoLoop::SeenM,SeeDeg=PlaceSeenDeg;S47ReadableFar::SeenAsk(S47ReadableFar::On(),Away,SeeRange,SeeDeg);
  if(bLive&&(!S47ReadableFar::On()||Away<=SeeRange)&&SeenLit(RigAt+FVector(0,1.8,0),SeeRange,SeeDeg,LitOwn,S47PhotoLoop::RigKind))
  {
   F->RecordEvidence(DriveOutKey,S47PhotoLoop::Record(PlaceClock(Clock),TitleOf(*F,B->Target),bNear));
   if(bNear)DriveOutNear=B->Day;
   UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out: the two lights by the gate seen from %.0f m%s"),Away,bNear?TEXT(", made out"):TEXT(""));
   M->RequestAutosave();
  }
 }
 else if(bNear&&DriveOutNear!=B->Day)
 {
  DriveOutNear=B->Day;F->AppendFinding(DriveOutKey,S47PhotoLoop::NearLine());
  UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out: made out from %.0f m"),Away);
 }
}
