#include "S47Happenings.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47CattleGuard.h"
#include "S47Dossier.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Radio.h"
#include "S47Sneak.h"
#include "S47RoadGlimpse.h"
#include "S47Story.h"
#include "S47Tape.h"
#include "S47Trouble.h"
#include "S47Truck.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CattleGuard,Log,All);

// SCEN-CATTLEGUARD-20261121 (S47CattleGuard.h): scenario B in the world. What FS47CattleGuard says is drawn with what the happenings
// have: their props (a dead coyote, the cattle along the fence, two coyotes at a run, the strand on the wire), the road glimpse for
// the crossing itself (its crawler, its far beam, its record and its prints in fours as a roadtracks site), the truck's soft blink for
// the lamps' sag, the truck radio for the beat and 1420's program for the caller; the records, the dossier's tags and the attention.
namespace S47Hap
{
 FString ClockText(double Clock);
 bool Exists(const TCHAR* Path);
 double HourOf(double Clock);
}
namespace S47CattleGuardPlayLocal
{
 // Day or dusk, as LitBy has it: a record says "by the lamp" only in the dark.
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 // The area the highway's ground is drawn in (a prop belongs to the area it was made in: made only there).
 // (SCEN-READABLE-20261121: and the diner's, the area the road's land is walked in: on foot by the fence the strand was never made.)
 bool OnRoadGround(const FString& Area){return Area==TEXT("road")||Area==TEXT("diner");}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("cattle_guard_%s_d%d"),What,Night);}
}

FString FS47Happenings::CattleGuardPlace() const
{
 if(!GuardPlace.IsEmpty())return GuardPlace;
 return M&&M->Freeform?FS47CattleGuard::PlaceFor(M->Freeform->Seed()):FString(FS47CattleGuard::Places[0]);
}

// Its prints: the low roadtracks site at the place (the road glimpse lays one, and only one stands at a time), while it stands.
bool FS47Happenings::CattleGuardPrints(double& OutX,double& OutZ) const
{
 if(CGuard.CrossNight()<=0||!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FS47EventPlace* Pl=M->Freeform->EventPlaces->Find(CattleGuardPlace());if(!Pl)return false;
 for(const FSite& S:Sites)if(S.Kind==TEXT("roadtracks")&&S.Variant==TEXT("low")&&FMath::Abs(S.Z-Pl->Z)<30&&M->Freeform->Clock()<S.Until){OutX=S.X;OutZ=S.Z;return true;}
 return false;
}
bool FS47Happenings::CattleGuardStrand(double& OutX,double& OutZ) const
{
 // Past the prints (6.5 m out on the far shoulder), at the fence line.
 double X=0,Z=0;if(!CattleGuardPrints(X,Z))return false;
 OutX=(X<0?-1.:1.)*10.5;OutZ=Z+1.5;return true;
}
bool FS47Happenings::RoadGlimpseStanding() const
{
 if(Now.Id!=TEXT("road_glimpse"))return false;
 bool bOn=false,bStand=false;S47RoadGlimpse::CrossX(Glimpse,Now.Age,&bOn,&bStand);
 return bOn&&bStand;
}
FString FS47Happenings::CattleGuardStrandWhy() const
{
 double Sx=0,Sz=0;if(!CattleGuardStrand(Sx,Sz))return TEXT("no strand tonight");
 if(!FindProp(TEXT("cg_strand")))return TEXT("no strand prop made (area ")+(M&&M->Web?M->Web->Area():FString())+TEXT(")");
 FVector At;if(!WorldOf(Sx,Sz,At))return TEXT("no world point for it");
 if(Driving())return TEXT("in the truck");
 const double Away=AwayFrom(At);
 if(Away>=4.5)return FString::Printf(TEXT("%.1f m away (4.5)"),Away);
 if(!Seen(At+FVector(0,.5,0),6,45))return FString::Printf(TEXT("not in view at %.1f m"),Away);
 if(!SeenLit(At+FVector(0,.5,0),6,45,LitGround,TEXT("cg_strand")))return FString::Printf(TEXT("in view at %.1f m but not lit or not clear of things between"),Away);
 return FString();
}

void FS47Happenings::GuardBeat(double Beat)
{
 // The radio's hiss going to a double beat like a heart: two soft knocks low and muffled, closer together as it comes on. Through the
 // truck's speaker while the radio plays; with it off, quieter from the dash all the same.
 if(!M||!IsValid(M->Audio)||Beat<=0||Paced<GuardBeatAt)return;
 const double Period=FMath::Lerp(1.5,.8,FMath::Clamp(Beat,0.,1.));
 GuardBeatAt=Paced+Period;
 FS47Sound O;O.Gain=float(.1+.3*Beat);O.Rate=.55f;O.Lp=420.f;
 const bool bRadio=M->CarRadio&&M->CarRadio->Live()&&Driving();
 if(bRadio)O.Dest=TEXT("radio");
 else O.At=PlayerAt()+FVector(0,1,0);
 if(!bGuardHiss){bGuardHiss=true;FS47Sound H=O;H.Gain=.3f;H.Rate=1.f;H.Lp=0;M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),H);}
 const FString Thud=M->Audio->Or(TEXT("thudSoft"),TEXT("metalTap"));
 M->Audio->Sfx(Thud,O);
 O.When=.24f;O.Gain*=.7f;O.Rate=.5f;M->Audio->Sfx(Thud,O);
}

void FS47Happenings::GuardProps(const FS47EventPlace& Pl,bool bSigns,double Dt)
{
 using namespace S47CattleGuardPlayLocal;
 auto* F=M->Freeform.Get();
 const bool bGround=OnRoadGround(M->Web->Area());
 const double Side=GuardSide,Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // Yaw of the way from road-local (X0,Z0) to (X1,Z1), in this area's terms (as the road glimpse faces its way).
 const auto YawOf=[this](double X0,double Z0,double X1,double Z1){FVector A,B;return WorldOf(X0,Z0,A)&&WorldOf(X1,Z1,B)?FMath::Atan2(B.X-A.X,B.Z-A.Z):0.;};
 // The dead coyote on its shoulder and the cattle along the fence across the road, turned to it (the herd faces -z: a half turn).
 {
  FProp* Dead=bGround&&bSigns?Prop(TEXT("cg_carcass")):FindProp(TEXT("cg_carcass"));
  FProp* Cows=bGround&&bSigns?Prop(TEXT("cg_cows")):FindProp(TEXT("cg_cows"));
  FVector DeadAt,CowsAt;
  const bool bDeadAt=WorldOf(Side*7.,Pl.Z-5.,DeadAt),bCowsAt=WorldOf(-Side*24.,Pl.Z+3.,CowsAt);
  if(Dead){if(bDeadAt)PoseProp(*Dead,DeadAt,YawOf(Side*7.,Pl.Z-5.,Side*7.,Pl.Z+5.)+.4);ShowProp(*Dead,bGround&&bSigns&&bDeadAt);}
  if(Cows){if(bCowsAt)PoseProp(*Cows,CowsAt,YawOf(-Side*24.,Pl.Z+3.,-Side*20.,Pl.Z+3.)+UE_DOUBLE_PI);ShowProp(*Cows,bGround&&bSigns&&bCowsAt);}
  // Seen: the coyote on the shoulder in the lights or the lamp, or by day; once a night, a record of the place.
  const FString K=Key(TEXT("signs"),Night);
  if(Dead&&bSigns&&bDeadAt&&!F->HasFinding(K)&&AwayFrom(DeadAt)<80&&SeenLit(DeadAt+FVector(0,.3,0),85,30,LitGround,TEXT("cg_carcass")))
  {
   F->RecordEvidence(K,FS47CattleGuard::SignsRecord(Pl.Id,S47Hap::ClockText(Clock)));
   Deed(FString::Printf(TEXT("You saw a dead coyote on the shoulder at %s."),*FS47CattleGuard::PlaceWords(Pl.Id)));
   UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard signs seen at %.0f m (%s): the dead coyote, the cattle turned to the road"),AwayFrom(DeadAt),*Pl.Id);
  }
 }
 // The coyotes, at a run from its side across to the other, ahead of the truck.
 if(CoyAge>=0)
 {
  CoyAge+=Dt;bool bOn=false;
  const double X=FS47CattleGuard::CoyoteX(Side,CoyAge,&bOn);
  FProp* Coy=bGround?Prop(TEXT("cg_coyotes")):FindProp(TEXT("cg_coyotes"));
  FVector At;const bool bAt=WorldOf(X,CoyZ,At);
  if(Coy){if(bAt)PoseProp(*Coy,At,YawOf(X,CoyZ,X-Side,CoyZ));ShowProp(*Coy,bGround&&bOn&&bAt);}
  const FString K=Key(TEXT("coyotes"),Night);
  if(Coy&&bOn&&bAt&&!F->HasFinding(K)&&SeenLit(At+FVector(0,.5,0),110,40,LitGround,TEXT("cg_coyotes")))
  {
   F->RecordEvidence(K,FS47CattleGuard::CoyotesRecord(S47Hap::ClockText(Clock)));
   // EVIDENCE-DOSSIER: cattle and coyotes run from the low one (its ANIMALS box).
   F->TagEvidence(K,S47Dossier::EKind::Low,S47Dossier::EType::Animals,Night);
   CGuard.SawCoyotes();
   Deed(TEXT("You saw two coyotes run across the highway ahead of the truck."));
   UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard coyotes seen at %.0f m"),AwayFrom(At));
  }
  if(!bOn)CoyAge=-1;
 }
 // The strand on the fence past the prints, while they are there: found on foot close to, by day or by the lamp.
 {
  double Sx=0,Sz=0;const bool bStrand=CattleGuardStrand(Sx,Sz);
  FProp* St=bGround&&bStrand?Prop(TEXT("cg_strand")):FindProp(TEXT("cg_strand"));
  FVector At;const bool bAt=bStrand&&WorldOf(Sx,Sz,At);
  if(St){if(bAt)PoseProp(*St,At,YawOf(Sx,Sz,Sx,Sz+1.));ShowProp(*St,bGround&&bAt);}
  const FString K=Key(TEXT("fence"),CGuard.CrossNight());
  if(St&&bAt&&!Driving()&&!F->HasFinding(K)&&AwayFrom(At)<4.5&&SeenLit(At+FVector(0,.5,0),6,45,LitGround,TEXT("cg_strand")))
  {
   F->RecordEvidence(K,FS47CattleGuard::StrandRecord(S47Hap::ClockText(Clock),Daylight(Clock)));
   F->TagEvidence(K,S47Dossier::EKind::Low,S47Dossier::EType::Ground,CGuard.CrossNight());
   Deed(TEXT("You found something pale caught on the fence by the highway."));
   UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard strand on the fence found at %.1f m"),AwayFrom(At));
   M->RequestAutosave();
  }
 }
}

void FS47Happenings::GuardCrossed(bool bSeen)
{
 if(!M||!M->Freeform)return;
 const double Clock=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 CGuard.Crossed(bSeen,Night,HourOfNight(Clock));
 UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard crossing over night %d %s, %s%s"),Night,*S47Hap::ClockText(Clock),bSeen?TEXT("seen"):TEXT("not seen"),
  bSeen?TEXT(": done for the game, its prints on the far shoulder until the next evening"):TEXT(": its prints are there, and it may come another night of the week"));
 M->RequestAutosave();
}

void FS47Happenings::StepCattleGuard(double Dt)
{
 using namespace S47CattleGuardPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web)return;
 const FString PlaceId=CattleGuardPlace();
 const FS47EventPlace* Pl=F->EventPlaces->Find(PlaceId);if(!Pl)return;
 GuardSide=FS47CattleGuard::SideFor(F->Seed());
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 FS47CattleGuard::FIn In;In.Night=Night;In.Hour=H;
 // A real game's night (or the test's), never in the first shift; the week's case keeps the ground to itself (StartEvent's rule).
 In.bLive=bGuardTest||(F->RulesLive()&&!F->InTutorial());
 double Hx=0,Hz=0,Speed=0,Dir=1;
 if(OnHighway(Hx,Hz,Speed))
 {
  const FS47DriveController* D=M->World->CabDrive();
  const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
  Dir=Ahead.Z<0?-1.:1.;
  {double Ax=0,Az=0;if(RoadOfWorld(D->Pos+Ahead*10.,Ax,Az)&&!FMath::IsNearlyEqual(Az,Hz,.5))Dir=Az<Hz?-1.:1.;}
  In.bDriving=true;In.Speed=FMath::Abs(Speed);In.AheadM=(Pl->Z-Hz)*Dir;
 }
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M);
 // The engine running and the truck standing near the place: in the cab stopped, or left idling with the player out of it.
 FVector IdleTruckAt=FVector::ZeroVector;bool bIdleTruck=false; // (SNEAK-REST-20261204: the idling truck, left with the player out of it)
 {
  FVector TruckAt=FVector::ZeroVector;bool bRun=false;
  if(Driving()){if(const FS47DriveController* D=M->World->CabDrive()){bRun=D->bEngine&&FMath::Abs(D->Speed)<.5;TruckAt=D->Pos;}}
  else if(const FS47Truck* T=M->World->IdleTruckNow()){bRun=true;TruckAt=T->Position;IdleTruckAt=TruckAt;bIdleTruck=true;}
  double Tx=0,Tz=0;
  In.bIdleNear=bRun&&RoadOfWorld(TruckAt,Tx,Tz)&&FVector2D::Distance(FVector2D(Tx,Tz),FVector2D(Pl->X,Pl->Z))<=FS47CattleGuard::IdleNearM;
 }
 // SNEAK-REST-20261204 (s47.scen.SneakRest with s47.scen.Sneak): out of the cab by the idling truck, how plainly it makes the person out
 // (crouched, lamp off, at a creep: less; in the cab: 1, as before)
 {
  static S47Sneak::FFeetPace Feet; // (one player, one game: kept here, not saved)
  const bool bFoot=!Driving()&&M->Player;
  const double FeetMps=Feet.Step(bFoot?FVector2D(M->Player->Pos.X,M->Player->Pos.Z):FVector2D::ZeroVector,Dt,bFoot);
  const FS47Flashlight* Lamp=M->Night&&M->Night->Flashlight?M->Night->Flashlight.Get():nullptr;
  // only for a person on foot by the idling truck (within ByTruckM of it), not anywhere on foot near the place
  constexpr double ByTruckM=25.;
  const bool bByTruck=bFoot&&bIdleTruck&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(IdleTruckAt.X,IdleTruckAt.Z))<=ByTruckM;
  In.SeenK=bByTruck&&In.bIdleNear?S47Sneak::RestSeen(M->Player->Sneak(),Lamp&&Lamp->bOn&&!Lamp->Dead(),FeetMps):1.;
 }
 In.bRecording=F->Tape&&F->Tape->Recording()&&(Driving()||In.bIdleNear);
 const FS47CattleGuard::EPhase Was=CGuard.Phase();
 const FS47CattleGuard::FOut O=CGuard.Step(Dt,In,FS47NightRhythm::Roll(F->Seed(),Night,0x43474154u));
 if(CGuard.Phase()!=Was)
  UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard phase %s -> %s, night %d %s, at %s (%s), %s"),FS47CattleGuard::PhaseName(Was),FS47CattleGuard::PhaseName(CGuard.Phase()),Night,*S47Hap::ClockText(Clock),
   *Pl->Id,GuardSide>0?TEXT("from the east"):TEXT("from the west"),In.bDriving?*FString::Printf(TEXT("the truck %.0f m short of it at %.0f m/s"),In.AheadM,In.Speed):TEXT("not on the highway"));
 // 1: forewarning. 1420's caller, the evenings from night 3, in the truck with the radio on the station (once a game, when heard).
 if(In.bLive&&FS47CattleGuard::Enabled()&&CGuard.CallerDue(Night,H)&&Driving()&&Paced>=GuardCallTry&&M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche")&&M->Radio&&M->Story)
 {
  GuardCallTry=Paced+20;
  const TSharedPtr<FS47Station>* St=M->Radio->Stations.Find(TEXT("caliche"));
  if(St&&St->IsValid())
  {
   TArray<FS47RadioLine> Lines;
   Lines.Add(FS47RadioLine(FS47CattleGuard::CallerLine(PlaceId),TEXT("woman"),TEXT("a caller")));
   Lines.Add(FS47RadioLine(TEXT("Well. I'll say what I always say. Slow down out there after dark, folks, and keep your high beams on.")));
   if((*St)->Slot(Lines,M->Story->Clock())){CGuard.CallerHeard(Night);UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard caller on 1420 night %d %s (%s)"),Night,*S47Hap::ClockText(Clock),*PlaceId);M->RequestAutosave();}
  }
 }
 // The signs, the coyotes and the strand.
 if(O.bCoyotes)
 {
  CoyAge=0;CoyZ=Hz+Dir*FS47CattleGuard::CoyoteAheadM;
  UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard coyotes across the highway %.0f m ahead, %.0f m short of the place"),FS47CattleGuard::CoyoteAheadM,In.AheadM);
 }
 GuardProps(*Pl,O.bSigns,Dt);
 // The radio's beat, and once the lamps' sag (the soft blink, half a second dark; never over a stall or other trouble).
 GuardBeat(O.Beat);
 if(O.Beat<=0)bGuardHiss=false;
 if(O.Beat>.5&&!F->HasFinding(Key(TEXT("beat"),Night)))F->RecordEvidence(Key(TEXT("beat"),Night),FS47CattleGuard::BeatRecord(S47Hap::ClockText(Clock),false));
 if(O.bDip&&Driving()&&M->World->Trouble.Kind()==ES47Trouble::None)
 {
  FS47TroubleOpts T;T.Count=1.;T.Per=1.;T.bSoft=true;
  M->World->Trouble.Start(ES47Trouble::Blink,T);
  UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard lamps sag, %.0f m short of the place"),In.AheadM);
 }
 // 2: the glimpse. The road glimpse with the cattle guard's own (BeginMore road_glimpse, bGuardStart): at the place, from its side.
 if(O.bCross&&Paced<GuardTry)CGuard.CrossRefused(); // a refusal a moment ago: asked again in a second, not every frame
 else if(O.bCross)
 {
  GuardAhead=In.AheadM;FString Why;
  bGuardStart=true;
  bool bOk=StartEvent(TEXT("road_glimpse"),TEXT("crawler"),false,Why);
  // The test's night: what the rhythm would hold back is let through (F10's way), so that every phase is seen.
  if(!bOk&&bGuardTest){FString Forced;bOk=StartEvent(TEXT("road_glimpse"),TEXT("crawler"),true,Forced);if(bOk)Why=TEXT("forced by the test after: ")+Why;}
  bGuardStart=false;
  if(bOk&&Now.Id==TEXT("road_glimpse"))
  {
   bGuardLive=true;
   UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard crossing %.0f m ahead at %.0f m/s (%s, %.1f s across, from the %s)%s"),Glimpse.AheadM,In.Speed,*Glimpse.Id,S47RoadGlimpse::CrossSeconds(Glimpse),Glimpse.Side>0?TEXT("right"):TEXT("left"),Why.IsEmpty()?TEXT(""):*(TEXT(", ")+Why));
  }
  else
  {
   CGuard.CrossRefused();GuardTry=Paced+1.;
   if(GuardRefusedNight!=Night){GuardRefusedNight=Night;UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard crossing not now: %s"),*Why);}
  }
 }
 // 3 and 4: what the player did, and what it leaves.
 if(O.bSwell)
 {
  F->RecordEvidence(Key(TEXT("idle"),Night),FS47CattleGuard::IdleRecord(PlaceId,S47Hap::ClockText(Clock)));
  if(F->HasFinding(Key(TEXT("beat"),Night)))F->AppendFinding(Key(TEXT("beat"),Night),TEXT(" Sitting there with the engine running it got louder and closer together."));
  if(O.Attention>0&&F->Attention)F->Attention->Add(O.Attention,TEXT("the engine left running at the cattle guard"),FS47Attention::EKind::Low);
  Deed(FString::Printf(TEXT("You sat with the engine running at %s."),*FS47CattleGuard::PlaceWords(PlaceId)));
  UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard idle: the beat swells, attention +%d (night %d)"),O.Attention,Night);
  if(O.LateS>0)UE_LOG(LogS47CattleGuard,Display,TEXT("S47: scen B seen late (low, dark): the beat swelled after %.1f s by the idling truck, not %.0f (share %.2f)"),O.LateS,FS47CattleGuard::IdleSeconds,In.SeenK);
  M->RequestAutosave();
 }
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47CattleGuard::TapeRecord(S47Hap::ClockText(Clock)));
  F->TagEvidence(Key(TEXT("tape"),Night),S47Dossier::EKind::Low,S47Dossier::EType::Tape,Night);
  UE_LOG(LogS47CattleGuard,Display,TEXT("S47: cattle guard beat on the field recorder (night %d)"),Night);
 }
}
