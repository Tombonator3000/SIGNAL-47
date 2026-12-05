// TOM-1127-22, slice 2's rest (s47.spine.Weeks24b, S47SpineBeats.h): the chain's beats on nights 10, 19, 21 and 25 in the world, as
// FS47Happenings' own (its spine rows, its plan, its sites and slips). The rules and the words are S47SpineBeats'.
#include "S47Happenings.h"
#include "S47SpineBeats.h"
#include "S47SpineWeek1.h"
#include "S47EventsWait.h"
#include "S47EventPlaces.h"
#include "S47LoudSlots.h"
#include "S47NightTally.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47HiveAuthor.h"
#include "S47Main.h"
#include "S47Radio.h"
#include "S47Townsfolk.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SpineBeats,Log,All);

namespace S47Hap
{
 FString ClockText(double Clock);
}

namespace S47SpineBeatsPlayLocal
{
 using EBeat=S47SpineBeats::EBeat;
 const TCHAR* const MissKind=TEXT("spinemiss"); // S47Hap::SpineMissKind: pencilled "<pin>, missed" on the map (FillMap)
 const TCHAR* Name(EBeat B)
 {
  switch(B)
  {
  case EBeat::Drone10: return TEXT("n10 low lights over the dishes");
  case EBeat::Truck19: return TEXT("n19 light over the truck");
  case EBeat::Drown19: return TEXT("n19 1420 drowned");
  case EBeat::Flat21: return TEXT("n21 lights over the flat-top rock");
  case EBeat::Attendant21: return TEXT("n21 the attendant watches");
  case EBeat::Desk25: return TEXT("n25 two strips at the desk");
  default: return TEXT("?");
  }
 }
 // NIGHT-TALLY-20261203 (s47.night.OneTally): the loud beats' names in the night's tally (ESys::Spine); the attendant's and the desk's are
 // words on the screen, quiet, never claimed. And the Director's visit each one is while it is up (nullptr: none).
 const TCHAR* TallyId(EBeat B)
 {
  switch(B)
  {
  case EBeat::Drone10: return TEXT("drone10");
  case EBeat::Truck19: return TEXT("truck19");
  case EBeat::Drown19: return TEXT("drown19");
  case EBeat::Flat21: return TEXT("flat21");
  default: return nullptr;
  }
 }
 const TCHAR* TallyVisit(EBeat B){return B==EBeat::Drone10||B==EBeat::Truck19?TEXT("dusk_orb"):B==EBeat::Flat21?TEXT("farm_lights"):nullptr;}
}

bool FS47Happenings::SpineBeatLive(const S47SpineBeats::FBeat& B,int32 Night) const
{
 return S47SpineBeats::Live(S47SpineBeats::On(),B,Night,B.bNeedsRow&&SpineRowOf(Night)!=nullptr,BigLive());
}

TArray<FString> FS47Happenings::SpineHeldPlaces(int32 Night) const
{
 if(!S47SpineBeats::HoldPlaceOn()||Night<=0)return TArray<FString>();
 return S47SpineBeats::PlacesTonight(S47SpineBeats::On(),SpineBeats,Night,SpineRowOf(Night)!=nullptr,BigLive());
}

FString FS47Happenings::SpineBeatRow(double Clock) const
{
 // Tonight's beats as the step last found them (live, not refused): no row promises lights that cannot come.
 const auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||F->InTutorial()||!S47SpineBeats::On())return FString();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(SpineCacheNight!=Night||!SpineLiveBits)return FString();
 const double Hour=NightHour(Clock);
 for(const S47SpineBeats::FBeat& B:S47SpineBeats::All())
 {
  const uint32 Bt=S47SpineBeats::Bit(B.Beat);
  if(B.Night!=Night||!B.Row||!(SpineLiveBits&Bt)||(SpineRefusedBits&Bt))continue;
  if(Hour>=B.RowFrom&&Hour<B.Until&&S47SpineBeats::Ready(SpineBeats,B))return B.Row;
 }
 return FString();
}

void FS47Happenings::SpineOrbSaw()
{
 // The low lights fled from the player (FS47FreeformDirector::OrbSawPlayer): on night 10, in the beat's hours, they have seen them.
 const auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||F->InTutorial()||SpineBeats.bReported)return;
 const S47SpineBeats::FBeat& B=S47SpineBeats::Of(S47SpineBeats::EBeat::Drone10);
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double Hour=NightHour(F->Clock());
 if(!SpineBeatLive(B,Night)||Hour<B.From||Hour>=B.Until+.25)return;
 SpineReport(TEXT("they fled from the player"));
}

void FS47Happenings::SpineReport(const TCHAR* How)
{
 using namespace S47SpineBeats;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 SpineBeats.bReported=true;
 SpineBeats.Done|=Bit(EBeat::Drone10);SpineBeats.Came|=Bit(EBeat::Drone10);
 const FString K=Key(EBeat::Drone10);
 if(!F->HasFinding(K))F->RecordEvidence(K,ReportRecord(ClockSafe(Clock)));
 UE_LOG(LogS47SpineBeats,Display,TEXT("S47: spine night 10: the low lights saw the player (%s) at %s: reported, the pale one planned from %s"),How,*S47Hap::ClockText(Clock),
  *S47Hap::ClockText(FMath::Max(0.,PaleFrom(NightHour(Clock)))*3600.));
 M->RequestAutosave();
}

void FS47Happenings::MissSpineBeat(const S47SpineBeats::FBeat& B)
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 FString Title;
 // Pencilled at its place on the survey sheet, as a spine row's miss (MissSpineRow).
 if(const FS47EventPlace* E=B.Place&&F->EventPlaces?F->EventPlaces->Find(B.Place):nullptr)
 {
  Title=E->Title;
  FSite P;P.Kind=S47SpineBeatsPlayLocal::MissKind;P.Variant=B.Pin?B.Pin:TEXT("lead");P.Place=E->Id;P.Title=E->Title;P.Night=B.Night;P.Serial=++Serial;P.X=E->X;P.Z=E->Z;
  P.MissedAt=Clock;P.bDone=true;P.Until=Clock+S47EventsWait::MissedKeepS;
  Sites.Add(P);
  S47HiveAuthor::DebtNoteSpineMissed(B.Night,E->X,E->Z); // SPINE-DEBT-20261205 (s47.hive.SpineDebt): the place never gone to comes back
 }
 SpineBeats.Missed|=S47SpineBeats::Bit(B.Beat);
 UE_LOG(LogS47SpineBeats,Display,TEXT("S47: spine night %d: %s not met by %s: missed, pencilled at '%s'"),B.Night,S47SpineBeatsPlayLocal::Name(B.Beat),*S47Hap::ClockText(Clock),*Title);
 M->RequestAutosave();
}

void FS47Happenings::StepSpineBeats(double Dt)
{
 using namespace S47SpineBeats;
 auto* F=M->Freeform.Get();
 // NIGHT-TALLY-20261203 (s47.night.OneTally): the spine's row tonight (its lead happening, S47SpineWeek1), begun and holding the ground,
 // is the night's own act: one counted claim and one slot more in the loud slots (S47LoudSlots::TookOwn), never refused, and in
 // progress while it holds the ground. Whatever
 // s47.spine.Weeks24b says (the rows are s47.story.NightSpine's).
 if(!Now.Id.IsEmpty()&&!Now.bForced&&!Now.bDone&&S47NightTally::OneTallyOn())
 {
  const int32 TallyNight=FS47FreeformSession::NightOf(F->Clock());
  const TCHAR* TallyLead=FS47FreeformSession::NightOf(Now.Clock)==TallyNight?SpineLeadOf(TallyNight):nullptr;
  if(TallyLead&&Now.Id==TallyLead)
  {
   S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,TallyNight,TallyLead); // (review 2: the night's own act, one claim, one slot more)
   S47NightTally::Keep(S47LoudSlots::ESys::Spine,TallyNight,TallyLead,true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));
  }
 }
 if(!On())return;
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // Review (1 Dec): nothing to do on most nights. A beat's own night, or a miss still to book or a slip still to read.
 const uint32 Pending=(SpineBeats.Opened&~SpineBeats.Done&~SpineBeats.Missed&~SpineBeats.Came)|(SpineBeats.Missed&~SpineBeats.Slips);
 bool bBeatNight=false;
 for(const FBeat& B:All())bBeatNight|=B.Night==Night;
 if(!bBeatNight&&!Pending){SpineSeesFor=0;return;}
 FS47FreeformDirector* Dir=F->Director.Get();
 const double Hour=NightHour(Clock);
 const FString Area=M->Web?M->Web->Area():FString();
 static const FString NoEvent;
 const FString& DirEvent=Dir?Dir->ActiveEvent():NoEvent;
 const auto LogBeat=[&](EBeat B,const TCHAR* What){UE_LOG(LogS47SpineBeats,Display,TEXT("S47: spine night %d: %s %s at %s"),Night,S47SpineBeatsPlayLocal::Name(B),What,*S47Hap::ClockText(Clock));};

 // A beat whose window closed with nobody there (it may have closed in a rest): pencilled missed, its slip owed.
 for(const FBeat& B:All())if(MissNow(SpineBeats,B,Clock))MissSpineBeat(B);

 // Tonight's beats: live (their row, the big night, the mission) and what the Director's own rules refuse, every two seconds of the
 // night's pace and on a new night; a refused visit is never opened (so never missed) and shows no row.
 if(bBeatNight&&(SpineCacheNight!=Night||Paced>=SpineCacheAt))
 {
  const uint32 WasRefused=SpineRefusedBits;
  SpineCacheNight=Night;SpineCacheAt=Paced+2.;SpineLiveBits=SpineRefusedBits=0;
  for(const FBeat& B:All())
  {
   if(B.Night!=Night||!Ready(SpineBeats,B)||!SpineBeatLive(B,Night))continue;
   SpineLiveBits|=Bit(B.Beat);
   const TCHAR* VisitId=B.Beat==EBeat::Drone10||B.Beat==EBeat::Truck19?TEXT("dusk_orb"):B.Beat==EBeat::Flat21?TEXT("farm_lights"):nullptr;
   // (the rock's lights are asked from the gas station, where the beat waits for the player: its distance there, as the draw would)
   FVector2D GasAt=FVector2D::ZeroVector;
   const FS47EventPlace* GasP=B.Beat==EBeat::Flat21&&F->EventPlaces?F->EventPlaces->Find(TEXT("gas")):nullptr;
   if(GasP)GasAt=FVector2D(GasP->X,GasP->Z);
   const TCHAR* Why=VisitId?(Dir?Dir->SpineVisitRefusal(VisitId,B.Beat==EBeat::Flat21?FString(B.Place):FString(),GasP?&GasAt:nullptr):TEXT("no Director")):nullptr;
   if(Why)
   {
    SpineRefusedBits|=Bit(B.Beat);
    if(!(WasRefused&Bit(B.Beat))&&InWindow(B,Hour))LogBeat(B.Beat,*FString::Printf(TEXT("held back by the Director's rules (%s)"),Why));
   }
  }
 }
 else if(!bBeatNight){SpineLiveBits=SpineRefusedBits=0;}

 // Night 10: once the lights are over the dishes, the player out on the ground near them a few seconds has been seen.
 {
  const FBeat& Drone=Of(EBeat::Drone10);
  const bool bWatch=Night==Drone.Night&&!SpineBeats.bReported&&SpineBeats.IsDone(EBeat::Drone10)&&Hour<Drone.Until+.25&&DirEvent==TEXT("dusk_orb")&&M->Player&&SpineBeatLive(Drone,Night);
  if(bWatch)
  {
   const bool bOut=Area==TEXT("saro")&&Outdoors();
   const FVector At=Dir->EventAnchor();
   const double DistM=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
   SpineSeesFor=bOut&&DistM<=DroneSeesM?SpineSeesFor+Dt:0.;
   if(DroneSees(bOut,DistM,SpineSeesFor))SpineReport(TEXT("out on the ground near them"));
  }
  else SpineSeesFor=0;
  // Reported: a figure_near the night drew stays on its hour (its forewarnings point there); none drawn, one is added from 23:00 (or at the
  // danger slot's hour, where the dogs and the animals already lead) only with no other danger planned and not on a calm night. It still
  // asks the rhythm when it would start (MayStart): tiers, the near-contact hour, the night's one danger.
  if(SpineBeats.bReported&&Night==Drone.Night&&PlanNight==Night&&LastDays.FindRef(TEXT("figure_near"))!=Night&&!Plan.Contains(TEXT("figure_near")))
  {
   bool bOtherDanger=false;
   for(const TPair<FString,double>& KV:Plan)if(IsDanger(KV.Key)){bOtherDanger=true;break;}
   if(Dir&&Dir->DangerTonight()>0)bOtherDanger=true; // (one already met tonight, any system)
   const double Want=PalePlanned(-1.,PaleFrom(Hour),DangerAt,bOtherDanger,F->QuietNight(Night));
   if(Want>=0)
   {
    Plan.Add(TEXT("figure_near"),Want);
    UE_LOG(LogS47SpineBeats,Display,TEXT("S47: spine night 10: figure_near planned from %s: the lights reported"),*S47Hap::ClockText(Want*3600.));
   }
   else if(!SpinePaleSaid){SpinePaleSaid=true;UE_LOG(LogS47SpineBeats,Display,TEXT("S47: spine night 10: the lights reported, no figure_near added (%s)"),bOtherDanger?TEXT("another danger is planned tonight"):TEXT("a calm night, or too late"));}
  }
 }

 if(bBeatNight)for(const FBeat& B:All())
 {
  const uint32 Bt=Bit(B.Beat);
  if(B.Night!=Night||!(SpineLiveBits&Bt)||!InWindow(B,Hour)||!Ready(SpineBeats,B))continue;
  const bool bRefused=(SpineRefusedBits&Bt)!=0;
  switch(B.Beat)
  {
  case EBeat::Drone10:
  case EBeat::Truck19:
  {
   // Over the dishes (10) or over the truck in the yard (19): the player at SARO (19: with the truck in the yard), the Director free.
   if(B.Beat==EBeat::Drone10&&DirEvent==TEXT("dusk_orb")&&Area==TEXT("saro")){SpineBeats.Done|=Bt;SpineBeats.Came|=Bt;LogBeat(B.Beat,TEXT("came (a visit already up)"));M->RequestAutosave();break;}
   const bool bDirFree=Dir&&DirEvent.IsEmpty()&&!ScenarioHolds()&&!bRefused;
   // The player at SARO has come, truck or no truck: what follows is never booked as missed nor slipped as "nobody was here".
   if(Area==TEXT("saro"))SpineBeats.Came|=Bt;
   const bool bHere=Area==TEXT("saro")&&(B.Beat==EBeat::Drone10||(M->World&&M->World->TruckAt==TEXT("saro")));
   if(!bHere){if(bDirFree&&Area!=TEXT("saro")&&!(SpineBeats.Opened&Bt)){SpineBeats.Opened|=Bt;LogBeat(B.Beat,TEXT("open for the player"));}break;}
   if(!bDirFree||Paced<SpineVisitTry||(M->World&&M->World->bDriving))break;
   SpineVisitTry=Paced+10.;
   if(Dir->SpineVisit(TEXT("dusk_orb"),FString(),B.Beat==EBeat::Truck19)){SpineBeats.Done|=Bt;LogBeat(B.Beat,TEXT("came"));M->RequestAutosave();}
   break;
  }
  case EBeat::Drown19:
  {
   // 1420 drowns: the carrier on a set on 1420 the player can hear (the truck's, at the wheel or by it; the diner's, in the diner), or
   // else the walkie opening on nobody; asked until one of them is heard. After four 1420 is off the air: its dead air drowns.
   if(Paced<SpineDrownTry||BigLive()||!M->UI||M->ModalOpen())break;
   SpineDrownTry=Paced+DrownTryS;
   bool bCar=false;
   if(M->World&&M->Player&&M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche"))
   {
    const FS47Truck* T=M->World->TruckHere();
    const bool bCarNear=M->World->bDriving||(T&&FVector::Dist(T->Position,M->Player->Pos)<=CarHearM);
    if(bCarNear){M->CarRadio->Carrier(DrownS);bCar=true;}
   }
   if(!bCar&&Area==TEXT("diner")&&M->DinerRadio&&M->DinerRadio->Live()&&M->DinerRadio->Station==TEXT("caliche")){M->DinerRadio->Carrier(DrownS);bCar=true;}
   if(!bCar&&!(M->FieldRadio.IsValid()&&M->FieldRadio->EmptyHiss()))break;
   const bool bOffAir=Hour>=SignOffHour;
   SpineBeats.Done|=Bt;
   M->UI->Toast(DrownToast(bCar,bOffAir),8);
   if(!F->HasFinding(Key(B.Beat)))F->RecordEvidence(Key(B.Beat),DrownRecord(ClockSafe(Clock),bCar,bOffAir,SpineBeats.IsDone(EBeat::Truck19)));
   LogBeat(B.Beat,bCar?TEXT("heard on 1420"):TEXT("heard on the walkie"));
   M->RequestAutosave();
   break;
  }
  case EBeat::Flat21:
  case EBeat::Attendant21:
  {
   const FS47EventPlace* Gas=F->EventPlaces?F->EventPlaces->Find(TEXT("gas")):nullptr;
   double Px=0,Pz=0;
   const double DGas=Gas&&PlayerRoad(Px,Pz)?FVector2D::Distance(FVector2D(Gas->X,Gas->Z),FVector2D(Px,Pz)):1e9;
   const bool bUp=Dir&&DirEvent==TEXT("farm_lights")&&Dir->EventPlace()==TEXT("saucer_rock");
   if(B.Beat==EBeat::Attendant21)
   {
    // The attendant at his post sees them too: he stops and watches, and says nothing (no voice: words on the screen and a record).
    if(!AttendantSees(bUp,DGas,FS47Townsfolk::AwayNow(TEXT("attendant")))||!M->UI||M->ModalOpen()||!M->UI->ToastsQuiet())break;
    SpineBeats.Done|=Bt;
    M->UI->Toast(AttendantToast(),9);
    if(!F->HasFinding(Key(B.Beat)))F->RecordEvidence(Key(B.Beat),AttendantRecord(ClockSafe(Clock)));
    LogBeat(B.Beat,TEXT("seen"));
    M->RequestAutosave();
    break;
   }
   if(bUp){SpineBeats.Done|=Bt;SpineBeats.Came|=Bt;LogBeat(B.Beat,TEXT("came (already up)"));M->RequestAutosave();break;}
   const bool bDirFree=Dir&&DirEvent.IsEmpty()&&!ScenarioHolds()&&!bRefused;
   const bool bHere=(Area==TEXT("road")||Area==TEXT("diner"))&&DGas<=FlatNearM;
   if(!bHere){if(bDirFree&&!(SpineBeats.Opened&Bt)){SpineBeats.Opened|=Bt;LogBeat(B.Beat,TEXT("open for the player"));}break;}
   SpineBeats.Came|=Bt;
   if(!bDirFree||Paced<SpineVisitTry)break;
   SpineVisitTry=Paced+10.;
   if(Dir->SpineVisit(TEXT("farm_lights"),FString(B.Place))){SpineBeats.Done|=Bt;LogBeat(B.Beat,TEXT("came"));M->RequestAutosave();}
   break;
  }
  case EBeat::Desk25:
  {
   // In the building in the afternoon: the desk tidied by someone, the two strips (before the big night's round 3, never during it).
   const bool bHeld=ScenarioHolds()||BigLive();
   const bool bIn=Area==TEXT("saro")&&FS47FieldRadio::InSaroBuilding(M)&&!Outdoors();
   if(!bIn){if(!bHeld&&!(SpineBeats.Opened&Bt)){SpineBeats.Opened|=Bt;LogBeat(B.Beat,TEXT("open for the player"));}break;}
   SpineBeats.Came|=Bt;
   if(bHeld||!M->UI||M->ModalOpen()||!M->UI->ToastsQuiet()||SpineVoicesBusy())break;
   SpineBeats.Done|=Bt;
   M->UI->Toast(DeskToast(),12);
   if(!F->HasFinding(Key(B.Beat)))F->RecordEvidence(Key(B.Beat),DeskRecord());
   LogBeat(B.Beat,TEXT("found"));
   M->RequestAutosave();
   break;
  }
  default:break;
  }
 }

 // NIGHT-TALLY-20261203 (s47.night.OneTally): tonight's loud beats, once come, are the night's own act in the loud slots (one claim with
 // its row, one slot more; never refused) and are in progress while the Director has their visit up (1420's drowning: its few seconds, from when it was heard).
 if(bBeatNight&&S47NightTally::OneTallyOn())
  for(const FBeat& B:All())
  {
   const TCHAR* TallyBeat=S47SpineBeatsPlayLocal::TallyId(B.Beat);
   if(B.Night!=Night||!TallyBeat||!SpineBeats.IsDone(B.Beat))continue;
   const bool bFirst=!S47LoudSlots::Had(S47LoudSlots::ESys::Spine,Night,TallyBeat);
   const TCHAR* Visit=S47SpineBeatsPlayLocal::TallyVisit(B.Beat);
   const bool bUp=Visit&&DirEvent==Visit&&(B.Beat!=EBeat::Flat21||(Dir&&Dir->EventPlace()==TEXT("saucer_rock")));
   if(bFirst)S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,Night,TallyBeat); // (review 2: shares the night's own claim with its row)
   if(bUp||(bFirst&&B.Beat==EBeat::Drown19))S47NightTally::Keep(S47LoudSlots::ESys::Spine,Night,TallyBeat,true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));
  }

 // The slip by the phone the morning after a miss, read at the station indoors with nobody talking, one at a time; one not read by
 // 20:00 the next day is let go (as a row's), so that nothing stays pending.
 for(const FBeat& B:All())
 {
  if(!B.Slip||!SpineBeats.IsMissed(B.Beat)||SpineBeats.Has(SpineBeats.Slips,B.Beat))continue;
  if(Clock>=SlipGoneAt(B)){SpineBeats.Slips|=Bit(B.Beat);continue;}
  if(!S47SpineWeek1::SlipDue(B.Night,Clock))continue;
  if(!M->UI||M->ModalOpen()||Area!=TEXT("saro")||Outdoors()||SpineVoicesBusy()||!M->UI->ToastsQuiet())break;
  M->UI->Toast(B.Slip,11);
  SpineBeats.Slips|=Bit(B.Beat);
  UE_LOG(LogS47SpineBeats,Display,TEXT("S47: spine night %d: the slip about %s read"),B.Night,S47SpineBeatsPlayLocal::Name(B.Beat));
  M->RequestAutosave();
  break;
 }
}
