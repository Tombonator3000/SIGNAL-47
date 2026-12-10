#include "S47Happenings.h"
#include "S47CaseTokens.h"
#include "S47ReadableFar.h"
#include "S47PhotoLoop.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47FarmNight.h"
#include "S47WebAudio.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47Places.h"
#include "S47FreeformDirector.h"
#include "S47SpineBeats.h"
#include "S47Three.h"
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
 // PLAY-1126-08 (s47.events.CattleRig2): the new rig's kinds, its engine's loop
 const FString& Rig2KindStr(){static const FString K(S47PhotoLoop::Rig2Kind);return K;}
 const FString& Reverse2KindStr(){static const FString K(S47PhotoLoop::Reverse2Kind);return K;}
 const FString& DriverKindStr(){static const FString K(S47PhotoLoop::DriverKind);return K;}
 // The engine is heard within these (its own panner: RefDistance IdleRef, the inverse fall); the cattle, their kicks and the gate's
 // chain within the farm cows' own reach (FS47FarmNight::MooReach), beyond which the moos are cut too.
 constexpr double IdleOnM=140.,IdleOffM=170.,IdleRef=6.,IdleGain=.9,KickM=FS47FarmNight::MooReach;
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
 StopDriveOutIdle(.8);bDriveOutIdleTried=false;DriveOutNearFor=0;DriveOutSightAsks=0;
 if(!bDriveOutShown)return;
 bDriveOutShown=false;
 HideDriveOutSet(false);HideDriveOutSet(true);
 if(FProp* P=FindProp(GateKindStr()))ShowProp(*P,false);
}

// PLAY-1126-08: the pickup's idle let go (a fade, then its source stops); nothing when it is not playing. Also from Stop and a held night.
void FS47Happenings::StopDriveOutIdle(double Fade)
{
 if(DriveOutIdleSrc.IsValid()&&DriveOutIdleGain.IsValid()&&!IsEngineExitRequested()&&M&&IsValid(M->Audio)&&M->Audio->Ctx.IsValid())
 {
  FS47AudioContext::FBatch Batch(*M->Audio->Ctx);
  const double T=M->Audio->Ctx->CurrentTime();
  DriveOutIdleGain->Gain.SetTargetAtTime(0,T,FMath::Max(.01,Fade));DriveOutIdleSrc->Stop(T+FMath::Max(.01,Fade)*6);
 }
 DriveOutIdleSrc.Reset();DriveOutIdleGain.Reset();DriveOutIdlePan.Reset();bDriveOutIdle=false;
}

// PLAY-1126-08: one of the two rigs put away (bNew: the rig of real models with its driver; else the drawn one).
void FS47Happenings::HideDriveOutSet(bool bNew)
{
 for(const FString* K:bNew?TArray<const FString*>{&Rig2KindStr(),&Reverse2KindStr(),&DriverKindStr()}:TArray<const FString*>{&RigKindStr(),&ReverseKindStr()})
  if(FProp* P=FindProp(*K))ShowProp(*P,false);
}

void FS47Happenings::StepDriveOut(double Dt)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Places||F->InTutorial()){HideDriveOut();return;}
 if(!F->RulesLive()&&!bDriveOutDev){HideDriveOut();return;}
 StepDriveOutRig(Dt);
 if(!F->RulesLive())return;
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
 // integration review (1 Dec, s47.spine.HoldPlace): it waits while the Director has something on the ground, as the happenings do, and
 // never draws the place a spine beat holds tonight (night 21: the flat-top rock under farm_lights)
 // (review: the wait only on a night a spine beat holds a place)
 const TArray<FString> SpineHeld=SpineHeldPlaces(Night); // (empty with s47.spine.HoldPlace 0)
 if(!SpineHeld.IsEmpty()&&F->Director&&F->Director->Busy())return;
 const uint32 Not=uint32(ES47PlaceTrait::Town)|uint32(ES47PlaceTrait::Saro)|uint32(ES47PlaceTrait::Indoors);
 // CASE-TOKENS-20261202 (s47.case.Tokens): nor where a recovery team held a day is still to come
 TArray<FString> Skip=SpineHeld;for(const FString& P:S47CaseTokens::HeldTonight(*F))Skip.AddUnique(P);
 const FSpot S=Where(S47PhotoLoop::EventId,uint32(ES47PlaceTrait::Far),uint32(ES47PlaceTrait::Open)|uint32(ES47PlaceTrait::Road),Not,600.,0,1.f,0x44524f55u^uint32(Night),false,Skip.IsEmpty()?nullptr:&Skip);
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
   // (PLAY-1126-08: where the rig drawn now stands: the new one waits Rig2BackM further out until it backs)
   const bool bFarNew=S47PhotoLoop::CattleRig2()&&!bDriveOutNoRig2;
   const double Yaw=GateYaw(F->Seed(),B->Day),Off=S47PhotoLoop::RestM+(bFarNew?S47PhotoLoop::BackOffsetFor(DriveOutAge<0?0.:DriveOutAge,S47PhotoLoop::Rig2BackS,S47PhotoLoop::Rig2BackM):S47PhotoLoop::BackOffset(DriveOutAge<0?0.:DriveOutAge));
   const FVector Rig=Gate+FVector(FMath::Sin(Yaw)*Off,1.2,FMath::Cos(Yaw)*Off),Side(FMath::Cos(Yaw)*.8,0,-FMath::Sin(Yaw)*.8);
   for(const FVector& At:{Rig+Side,Rig-Side}){S47ReadableFar::FPoint P;P.At=At;P.Colour=FLinearColor(1.f,.12f,.06f);P.Glow=.9*S47ReadableFar::HandIn(Away,S47ReadableFar::FarFromM);Far.Add(P);}
  }
  if(Away<0||Away>S47PhotoLoop::DrawnM||!(bLive||(bDriveOutShown&&Away<S47PhotoLoop::StayNearM))){HideDriveOut();S47ReadableFar::Show(M,TEXT("driveout"),Far);return;}
  S47ReadableFar::Show(M,TEXT("driveout"),Far);
 }
 // PLAY-1126-08 (s47.events.CattleRig2): the rig of real models with its driver where this build has them, else the drawn one; the other
 // put away (the switch may be turned while it stands).
 FProp* Rig=nullptr;FProp* Rev=nullptr;FProp* Drv=nullptr;
 if(S47PhotoLoop::CattleRig2()&&!bDriveOutNoRig2)
 {
  Rig=Prop(Rig2KindStr());
  // (a prop not made now may be the area still loading: only the packages missing from the build put the new rig away for good)
  if(!Rig&&!DriveOutModelsHere(false)){bDriveOutNoRig2=true;UE_LOG(LogS47DriveOut,Warning,TEXT("S47: drive-out: the pickup or the stock trailer is not in this build: the drawn rig"));}
  if(Rig){Rev=Prop(Reverse2KindStr());if(!bDriveOutNoDriver){Drv=Prop(DriverKindStr());bDriveOutNoDriver=!Drv&&!DriveOutModelsHere(true);}}
 }
 const bool bNew=Rig!=nullptr;
 if(!bNew){Rig=Prop(RigKindStr());Rev=Prop(ReverseKindStr());}
 if(bNew!=bDriveOutNew){HideDriveOutSet(!bNew);bDriveOutNew=bNew;if(!bNew)StopDriveOutIdle(.3);}
 FProp* Gt=Prop(GateKindStr());
 if(!Rig||!Gt){HideDriveOut();return;}
 const double Yaw=GateYaw(F->Seed(),B->Day);
 const double Secs=bNew?S47PhotoLoop::Rig2BackS:S47PhotoLoop::BackS,Metres=bNew?S47PhotoLoop::Rig2BackM:S47PhotoLoop::BackM;
 const double Off=S47PhotoLoop::RestM+S47PhotoLoop::BackOffsetFor(DriveOutAge<0?0.:DriveOutAge,Secs,Metres);
 FVector RigAt;
 if(!WorldOf(B->ToX+FMath::Sin(Yaw)*Off,B->ToZ+FMath::Cos(Yaw)*Off,RigAt))RigAt=Gate+FVector(FMath::Sin(Yaw)*Off,0,FMath::Cos(Yaw)*Off);
 const FQuat Turn=S47Three::Euler(0,Yaw,0);
 // it backs the last metres to the gate once the player comes: the old rig within ApproachM; the new one only near with it in sight (asked
 // four times a second), or close whichever way they look: an event waits for the player (not saved: after a Continue it backs again)
 const double WasAge=DriveOutAge; // (before it starts: the first pull's jolt is heard)
 if(DriveOutAge<0)
 {
  bool bSight=false;
  if(bNew&&Away>=0&&Away<S47PhotoLoop::Rig2StartM)DriveOutNearFor+=Dt;
  if(bNew&&Away<S47PhotoLoop::Rig2StartM&&Away>=S47PhotoLoop::Rig2CloseM&&(DriveOutSightIn-=Dt)<=0)
  {
   DriveOutSightIn=.25;++DriveOutSightAsks;
   // (over the pickup's bed, at a cab roof's height: neither the rig nor its driver in the way of the line)
   bSight=bLive&&SeenLit(RigAt+FVector(0,1.8,0),S47PhotoLoop::Rig2StartM,60.,LitOwn,S47PhotoLoop::Rig2Kind,S47PhotoLoop::DriverKind);
  }
  if(S47PhotoLoop::BackStarts(bNew,Away,bSight,DriveOutNearFor))
  {
   DriveOutAge=0;DriveOutKickIn=1.5;DriveOutMooIn=.4;
   UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out: the %s starts backing to the gate, the player %.0f m off%s"),bNew?TEXT("pickup and stock trailer"):TEXT("drawn rig"),Away,!bNew?TEXT(""):bSight?TEXT(" with it in sight"):Away<S47PhotoLoop::Rig2CloseM?TEXT(" and close"):TEXT(", near it five minutes without seeing it"));
  }
 }
 if(DriveOutAge>=0&&DriveOutAge<Secs+S47PhotoLoop::Rig2HoldS+1)DriveOutAge+=Dt;
 PoseProp(*Gt,Gate,Yaw);ShowProp(*Gt,true);
 PoseProp(*Rig,RigAt,Yaw);ShowProp(*Rig,true);
 const bool bBack=DriveOutAge>=0&&S47PhotoLoop::BackingFor(DriveOutAge,Secs);
 const bool bRevLit=bNew?S47PhotoLoop::ReverseLit(DriveOutAge):bBack;
 if(Rev){PoseProp(*Rev,RigAt,Yaw);ShowProp(*Rev,bRevLit);if(bRevLit)PropLamps(*Rev,1.f);}
 // the new rig's tail lamps flare as he stands on the brake between the pulls and at the gate
 PropLamps(*Rig,bBack?1.f:bNew&&bRevLit?1.4f:.8f);
 if(Drv)
 {
  PoseProp(*Drv,RigAt+Turn.RotateVector(FVector(S47PhotoLoop::Rig2SeatX,S47PhotoLoop::Rig2SeatY,S47PhotoLoop::Rig2SeatZ)),Yaw+S47PhotoLoop::Rig2DriverTurn);
  ShowProp(*Drv,true);PropLamps(*Drv,bRevLit?1.f:.45f);
 }
 bDriveOutShown=true;
 if(bNew)StepDriveOutSounds(Dt,RigAt,Turn,WasAge,Away);
 // backed up to the gate: a door, then the trailer's gate on its chain (the recordings the night places use), heard within earshot
 else if(WasAge>=0&&WasAge<S47PhotoLoop::BackS&&DriveOutAge>=S47PhotoLoop::BackS&&Away<S47PhotoLoop::HeardM&&M->Audio)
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
  if(bLive&&(!S47ReadableFar::On()||Away<=SeeRange)&&SeenLit(RigAt+FVector(0,1.8,0),SeeRange,SeeDeg,LitOwn,bNew?S47PhotoLoop::Rig2Kind:S47PhotoLoop::RigKind,bNew?S47PhotoLoop::DriverKind:nullptr))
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

// PLAY-1126-08 (s47.events.CattleRig2): what the new rig is heard by. The pickup idles where it stands (the Jeep's own idle, lower: a
// bigger engine), heard near it. The cattle in the trailer call now and then, every few seconds while it backs, and at each jolt (a pull
// starting or stopping) they shift and kick its sides (a soft heavy knock and a rattle of the slats, from the trailer's middle) and one
// of them calls out. Backed up to the gate, the trailer's gate rattles on its chain as they press against it. All of it recordings the
// game already has (the farm's CC0 cows, the knock, the CC0 tap on metal), placed where the things are and fading with the distance.
void FS47Happenings::StepDriveOutSounds(double Dt,const FVector& RigAt,const FQuat& Turn,double WasAge,double Away)
{
 US47Audio* A=M?M->Audio.Get():nullptr;if(!A)return;
 const FVector Cab=RigAt+Turn.RotateVector(FVector(0,1.,S47PhotoLoop::Rig2PickupZ)),Box=RigAt+Turn.RotateVector(FVector(0,1.3,-4.85)),Tail=RigAt+Turn.RotateVector(FVector(0,1.1,-7.3));
 // the engine: on within IdleOnM, off past IdleOffM (not flickering at one distance); tried once per showing (no recording: silence, not
 // asked every frame), its own loop on the outdoor bus with a panner that follows the cab twice a second as it backs
 if(!bDriveOutIdle&&!bDriveOutIdleTried&&Away>=0&&Away<IdleOnM&&A->Ctx.IsValid()&&A->SfxBus.IsValid())
 {
  bDriveOutIdleTried=true;
  if(const TSharedPtr<FS47AudioBuffer> Rec=A->Buf.FindRef(TEXT("engineIdle")))
  {
   FS47AudioContext::FBatch Batch(*A->Ctx);
   auto Src=A->Ctx->CreateBufferSource();Src->Buffer=Rec;Src->bLoop=true;Src->PlaybackRate.SetValue(.82);
   auto Lp=A->Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(2200);
   auto G=A->Ctx->CreateGain();G->Gain.SetValue(0);G->Gain.SetTargetAtTime(IdleGain,A->Ctx->CurrentTime(),.6);
   auto Pan=A->Ctx->CreatePanner();Pan->PanningModel=TEXT("equalpower");Pan->DistanceModel=ES47DistanceModel::Inverse;Pan->RefDistance=IdleRef;Pan->RolloffFactor=1.;Pan->MaxDistance=1e4;
   Pan->SetPosition(Cab.X,Cab.Y,Cab.Z);
   Src->Connect(Lp);Lp->Connect(G);G->Connect(Pan);Pan->Connect(A->OutdoorBus.IsValid()?A->OutdoorBus:A->SfxBus);Src->Start(A->Ctx->CurrentTime());
   DriveOutIdleSrc=Src;DriveOutIdleGain=G;DriveOutIdlePan=Pan;bDriveOutIdle=true;DriveOutIdleMoveIn=.5;
  }
  else UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out: no engineIdle recording in this build: the pickup is not heard idling"));
 }
 else if(bDriveOutIdle&&(Away<0||Away>IdleOffM)){StopDriveOutIdle(.8);bDriveOutIdleTried=false;}
 if(bDriveOutIdle&&DriveOutIdlePan.IsValid()&&(DriveOutIdleMoveIn-=Dt)<=0){DriveOutIdleMoveIn=.5;DriveOutIdlePan->SetPosition(Cab.X,Cab.Y,Cab.Z);}
 if(Away<0||Away>KickM)return;
 // the ear only when something is heard (Eye reads the camera and its ground)
 FVector EarAt;bool bEar=false;
 auto Ear=[&]()->const FVector&{if(!bEar){EarAt=Eye();bEar=true;}return EarAt;};
 const bool bJolt=S47PhotoLoop::Jolt(WasAge,DriveOutAge,S47PhotoLoop::Rig2BackS);
 const bool bMoving=DriveOutAge>=0&&DriveOutAge<S47PhotoLoop::Rig2BackS+S47PhotoLoop::Rig2HoldS;
 FS47Ambience* Night=A->Night.Get();
 auto Kick=[&](double Gain,double When)
 {
  if(!Night)return;
  const FVector Side=Box+Turn.RotateVector(FVector(FMath::FRandRange(-.9f,.9f),FMath::FRandRange(-.3f,.2f),FMath::FRandRange(-1.8f,1.8f)));
  Night->PlayAt(TEXT("thudSoft"),Ear(),Side,Gain,FMath::FRandRange(.55f,.75f),14.,When);
  if(TSharedPtr<FS47AudioBuffer> Rattle=FS47Ambience::NightClip(TEXT("metaltap")))Night->PlayBufferAt(Rattle,Ear(),Side,Gain*.45,FMath::FRandRange(.7f,.9f),14.,When+.05);
 };
 if(bJolt)
 {
  Kick(1.1,0.);Kick(.8,.35);
  FS47FarmNight::MooAt(A,Box,Ear(),true);DriveOutMooIn=FMath::FRandRange(2.5f,4.f);
 }
 if(bMoving&&(DriveOutKickIn-=Dt)<=0){DriveOutKickIn=FMath::FRandRange(2.5f,6.f);Kick(.75,0.);}
 if((DriveOutMooIn-=Dt)<=0)
 {
  DriveOutMooIn=bMoving?FMath::FRandRange(4.f,8.f):FMath::FRandRange(10.f,22.f);
  FS47FarmNight::MooAt(A,Box+Turn.RotateVector(FVector(0,0,FMath::FRandRange(-1.5f,1.5f))),Ear(),false);
 }
 // at the gate: the trailer's gate on its chain as they lean on it, three times
 if(WasAge>=0&&WasAge<S47PhotoLoop::Rig2BackS&&DriveOutAge>=S47PhotoLoop::Rig2BackS&&Night)
  if(TSharedPtr<FS47AudioBuffer> Chain=FS47Ambience::NightClip(TEXT("metaltap")))
   for(int32 K=0;K<3;++K)Night->PlayBufferAt(Chain,Ear(),Tail,.7,1.4+.1*K,12.,2.+.18*K);
}

// PLAY-1126-08 (-S47CattleRigShots): the call heard now with its gate at RoadX, RoadZ (the windmill's land, its circle given exactly), and
// the call itself not asked again tonight. The rig then stands as it does for a player who heard it (StepDriveOutRig).
bool FS47Happenings::DevDriveOut(double RoadX,double RoadZ,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Places){Why=TEXT("no Freeform session");return false;}
 if(!S47PhotoLoop::DriveOut()){Why=TEXT("s47.photo.DriveOut is 0");return false;}
 const double Clock=F->Clock();
 bDriveOutDev=true;
 DriveOutCalled=FS47FreeformSession::NightOf(Clock);HideDriveOut();
 if(!F->Places->CallCircle(TEXT("windmill"),RoadX,RoadZ,Clock,F->Day(),4.,0.,.5f,S47PhotoLoop::LiveS)){Why=TEXT("the map took no circle (one today already, or off the map)");return false;}
 UE_LOG(LogS47DriveOut,Display,TEXT("S47: drive-out (dev): the call heard, its gate at %.0f %.0f"),RoadX,RoadZ);
 return true;
}
