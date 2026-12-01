#include "S47FreeformDirector.h"
#include "S47ArrayOrbs.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47MissionAlderete.h"
#include "S47NightRhythm.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47ArrayOrbs,Log,All);

// SCEN-ARRAYORBS-20261121 (S47ArrayOrbs.h): scenario A in the world. What FS47ArrayOrbs says is drawn with what the Director has: the
// dusk orb's visit (its flight, its flight from a person, its photograph and claim), the low lights over a place for the flat north,
// the close pass; the array PC's dish status and the cabinets' pilots read ArrayOrbsDropout (FS47FreeformWorld), the one over the
// truck is drawn in the Director's orb pass (ArrayOrbsTruck); here its records, sounds, Earl's line, the tape, the bearing, the
// morning's log and scorch, and the attention.
namespace S47ArrayOrbsPlayLocal
{
 FString ClockText(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 double HourOfDay(double Clock){return FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("array_orbs_%s_d%d"),What,Night);}
}

bool FS47FreeformDirector::ArrayOrbsLive() const
{
 return M&&M->Freeform&&FS47ArrayOrbs::Enabled()&&(bAOrbsTest||(M->Freeform->RulesLive()&&!M->Freeform->InTutorial()));
}
FString FS47FreeformDirector::ArrayOrbsPlace() const
{
 if(!AOrbsPlace.IsEmpty())return AOrbsPlace;
 return M&&M->Freeform?FS47ArrayOrbs::PlaceFor(M->Freeform->Seed()):FString(FS47ArrayOrbs::Places[0]);
}

bool FS47FreeformDirector::ArrayOrbsTake(const FString& Id)
{
 using namespace S47ArrayOrbsPlayLocal;
 bAOrbsVisit=bAOrbsTruck=false;AOrbsLights=0;AOrbsDrop=0;
 if(!ArrayOrbsLive()||(Id!=TEXT("dusk_orb")&&Id!=TEXT("farm_lights")))return false;
 const double Clock=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!FS47ArrayOrbs::NightOpen(Night)||!FS47ArrayOrbs::HourOpen(HourOfDay(Clock)))return false;
 // The flat's low lights are the scenario's only at that place (StartArrayOrbsFlat); any other farm_lights is the Director's own.
 if(Id==TEXT("farm_lights")&&ArrayOrbsPlace()!=TEXT("land:flat_north"))return false;
 const int32 E=AOrbs.VisitBegan(Night,Clock);
 bAOrbsVisit=true;bAOrbsWasOut=bAOrbsTold=false;AOrbsVisitClock=Clock;
 if(Id==TEXT("dusk_orb"))
 {
  AOrbsLights=FS47ArrayOrbs::OverTruck(E)?FS47ArrayOrbs::FlightLights(E,DuskOrb.VisitLights()):0;
  // The fourth over the truck: where the truck stands in the yard tonight.
  bAOrbsTruck=FS47ArrayOrbs::OverTruck(E)&&M->World&&M->World->TruckAt==TEXT("saro");
 }
 UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs visit, evening %d, night %d %s, %s at %s%s"),E,Night,*ClockText(Clock),*Id,*ArrayOrbsPlace(),bAOrbsTruck?TEXT(", four lights, one over the truck"):TEXT(""));
 return true;
}

void FS47FreeformDirector::ArrayOrbsSite(FVector2D& InOutShift,bool& bInOutHome,FString& InOutPair)
{
 // The array: over S-02 and S-03, their first spot (the brief: seen from the control room). The yard: the same flight over it.
 InOutShift=FVector2D::ZeroVector;bInOutHome=true;InOutPair=TEXT("S-02 and S-03");
 if(ArrayOrbsPlace()!=TEXT("saro_yard")||!M||!M->Freeform||!M->Freeform->EventPlaces)return;
 const FS47EventPlace* Yard=M->Freeform->EventPlaces->Find(TEXT("saro_yard"));const FS47EventPlace* Array=M->Freeform->EventPlaces->Find(TEXT("array"));
 if(!Yard||!Array)return;
 InOutShift=FVector2D(Yard->X-Array->X,Yard->Z-Array->Z);bInOutHome=false;InOutPair=TEXT("the yard");
}

bool FS47FreeformDirector::ArrayOrbsTruck(FVector& OutAt,double& OutShow) const
{
 OutShow=0;
 // TOM-1127-22 (s47.spine.Weeks24b): or night 19's spine visit, whose light over the truck the spine's step asks for (bSpineTruck)
 if(!((bAOrbsVisit&&bAOrbsTruck)||bSpineTruck)||Event!=TEXT("dusk_orb")||!M||!M->World||!M->Web||M->Web->Area()!=TEXT("saro"))return false;
 const FS47Truck* T=M->World->TruckHere();if(!T)return false;
 const double Flee=OrbFleeAge>=0?FMath::Max(0.,OrbFleeAge-.2):-1;
 OutAt=T->Position+FS47ArrayOrbs::TruckOffset(Age)+FVector(0,Flee>=0?FS47DuskOrb::FleeRise(Flee):0.,0);
 // There for the whole visit as the first is, fading with it; going up it dims as the others do.
 OutShow=FS47DuskOrb::Visibility(Age,DuskOrb.VisitSeconds())*.8*(Flee>=0?FMath::Clamp(1.-Flee/FS47DuskOrb::FleeSeconds,0.,1.):1.);
 return OutShow>0;
}

bool FS47FreeformDirector::DevArrayOrbsVisit()
{
 // The test's own start: the visit as the schedule starts it (not forced, so the scenario is asked as a real evening asks it), but
 // past the schedule's dice and the save block (the test stands the player in the yard).
 if(!M||!M->Freeform||!Event.IsEmpty())return false;
 if(ArrayOrbsPlace()==TEXT("land:flat_north")&&StartArrayOrbsFlat())return true;
 return Start(TEXT("dusk_orb"),true);
}

bool FS47FreeformDirector::SpineVisit(const FString& Id,const FString& OverPlace)
{
 // TOM-1127-22 (s47.spine.Weeks24b): as the scenario's owed visit asks for one (not forced: every rule of Eligible holds).
 if(!M||!M->Freeform||!Event.IsEmpty()||(Id!=TEXT("dusk_orb")&&Id!=TEXT("farm_lights")))return false;
 if(Id==TEXT("farm_lights"))NextLightPlace=OverPlace;
 const bool bOk=Start(Id,false);
 if(!bOk&&Id==TEXT("farm_lights"))NextLightPlace.Empty();
 if(bOk)Changed();
 return bOk;
}

bool FS47FreeformDirector::ArrayOrbsHoldsDusk() const
{
 // M1-ORBS-NIGHT-20261122: the Director's own dusk visit (its schedule) does not run the night before the scenario's first; the one it
 // would have had moves on to the next dusk (DuskOrb.Update), which on night 2 is inside the scenario's hours and counts as its visit.
 // Lead 22 Nov: not held after all. The d165 critic's night 1 had nothing else to see, and Tom wants something every night (17 Nov):
 // the old dusk lights stay as the first sign before the scenario. Its own nights still get their owed visit (StepArrayOrbs).
 return false;
}

bool FS47FreeformDirector::StartArrayOrbsFlat(bool bOwed)
{
 // The flat north's evening: when a visit would come now (the dusk's or the night's own), the low lights over the flat take its place.
 if(!Event.IsEmpty()||!ArrayOrbsLive()||ArrayOrbsPlace()!=TEXT("land:flat_north")||!M->Freeform||M->Freeform->InTutorial())return false;
 const double Clock=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!FS47ArrayOrbs::NightOpen(Night)||!FS47ArrayOrbs::HourOpen(S47ArrayOrbsPlayLocal::HourOfDay(Clock)))return false;
 const bool bDue=bAOrbsTest||bOwed||DuskOrb.Ready(Clock)||((bTestOrbNight||(M->Flow&&!M->Flow->bDevRun&&!M->Freeform->QuietNight(M->Freeform->Day())))&&DuskOrb.ReadyNight(Clock));
 if(!bDue)return false;
 NextLightPlace=TEXT("land:flat_north");
 if(!Start(TEXT("farm_lights"),bAOrbsTest)){NextLightPlace.Empty();return false;} // (refused, before dark or on a held night: the visit comes at the array)
 DuskOrb.Started(Clock); // the visit's opportunity is spent, as the dusk orb's own would be
 if(!bAOrbsVisit)ArrayOrbsTake(TEXT("farm_lights"));
 Changed();
 return true;
}

void FS47FreeformDirector::ArrayOrbsEnded()
{
 using namespace S47ArrayOrbsPlayLocal;
 if(bAOrbsPass&&Event==TEXT("close_pass"))
 {
  bAOrbsPass=false;
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs close pass over%s"),bSeen?TEXT(", seen"):TEXT(", not seen"));
  return;
 }
 if(!bAOrbsVisit||(Event!=TEXT("dusk_orb")&&Event!=TEXT("farm_lights"))||!M||!M->Freeform)return;
 bAOrbsVisit=false;AOrbsDrop=0;
 auto& F=*M->Freeform;
 const double Clock=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 // Photographed: the field record (CE-1, S47CloseEncounter::OfRecord) beside the Director's own claim for the frame.
 const FString Seen=Key(TEXT("seen"),Night);
 if(bPhoto&&!F.HasFinding(Seen))
 {
  const int32 Lights=Event==TEXT("dusk_orb")?DuskOrb.VisitLights()+(bAOrbsTruck?1:0):3;
  F.RecordEvidence(Seen,FS47ArrayOrbs::SeenRecord(ClockText(AOrbsVisitClock>=0?AOrbsVisitClock:Clock),FS47ArrayOrbs::PlaceWords(ArrayOrbsPlace()),Lights,bAOrbsTruck));
 }
 const int32 Drops=AOrbs.VisitDropCount();
 if(AOrbs.VisitEnded(Night,Clock,bAOrbsWasOut)&&F.Field)
 {
  // The morning's scorch at S-03 (DuskOrb's remains: found on foot by daylight or not, from seven, for a day and a half).
  const FVector Cab=F.Field->CabinetPoint(TEXT("S-03"));
  if(!Cab.IsNearlyZero())DuskOrb.LeaveFor(TEXT("scorch"),TEXT("S-03"),Cab,Clock,AOrbsVisitClock);
 }
 UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs visit over night %d %s: %d drop-outs, %s, %s%s"),Night,*ClockText(Clock),Drops,bPhoto?TEXT("photographed"):TEXT("no photograph"),
  bAOrbsWasOut?TEXT("the player was out"):TEXT("nobody went out"),AOrbs.LogDue()>0&&!bAOrbsWasOut?TEXT(": the morning log will show the holes"):TEXT(""));
 Changed();
}

void FS47FreeformDirector::StepArrayOrbs(double Dt)
{
 using namespace S47ArrayOrbsPlayLocal;
 if(!M||!M->Freeform||!M->Web||!M->Player)return;
 auto& F=*M->Freeform;
 const double Clock=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);const double H=HourOfDay(Clock);
 FS47ArrayOrbs::FIn In;In.Night=Night;In.Hour=H;In.Clock=Clock;
 In.bLive=ArrayOrbsLive();
 // A visit that is not up any more (an F10 clear, a stop) is over for the scenario as well.
 if(bAOrbsVisit&&Event!=TEXT("dusk_orb")&&Event!=TEXT("farm_lights")){bAOrbsVisit=false;AOrbsDrop=0;}
 In.bVisit=bAOrbsVisit;In.Age=FMath::Max(0.,Age);In.Seed=Event==TEXT("dusk_orb")?DuskOrb.VisitSeed():IncidentSerial;
 In.bFled=OrbFleeAge>=0;
 In.bAtSaro=M->Web->Area()==TEXT("saro");
 const bool bDriving=M->World&&M->World->bDriving;
 In.bOutside=In.bAtSaro&&!bDriving&&!(F.Taken&&F.Taken->Indoors());
 if(F.Field)for(const TCHAR* D:{TEXT("S-02"),TEXT("S-03")})
 {
  const FVector Cab=F.Field->CabinetPoint(D);
  if(!Cab.IsNearlyZero()&&In.bOutside&&FVector2D::Distance(FVector2D(Cab.X,Cab.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<=FS47ArrayOrbs::CabinetNearM)In.bNearCabinet=true;
 }
 In.bRecording=F.Tape&&F.Tape->Recording();
 In.GameSeed=F.Seed();
 In.bGroundFree=Event.IsEmpty()&&!FS47WeekCase::Holds(M)&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(Missions&&Missions->HoldsSlot())&&!bDriving&&!F.PowerFault()&&!(F.Taken&&F.Taken->Busy());
 if(In.bVisit&&In.bOutside)bAOrbsWasOut=true;
 const FS47ArrayOrbs::EPhase Was=AOrbs.Phase();
 // (The test's night takes the close pass's draw as given, so that every phase is seen.)
 const FS47ArrayOrbs::FOut O=AOrbs.Step(Dt,In,bAOrbsTest?0.f:FS47NightRhythm::Roll(F.Seed(),Night,0x414f5354u));
 if(AOrbs.Phase()!=Was)
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs phase %s -> %s, night %d %s, at %s, evening %d%s"),FS47ArrayOrbs::PhaseName(Was),FS47ArrayOrbs::PhaseName(AOrbs.Phase()),Night,*ClockText(Clock),*ArrayOrbsPlace(),AOrbs.Evenings(),
   In.bOutside?TEXT(", the player out on the ground at SARO"):In.bAtSaro?TEXT(", the player inside at SARO"):TEXT(", the player away from SARO"));
 // M1-ORBS-NIGHT-20261122: an evening that closes with no visit says why (it was the critic's night 2).
 if(AOrbs.Phase()!=Was&&Was==FS47ArrayOrbs::EPhase::Forewarning&&AOrbs.LastVisitNight()!=Night)
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: night %d's forewarning closed with no visit, %d tries to start it, %s"),Night,AOrbsTriesNight==Night?AOrbsTries:0,
   In.bAtSaro?TEXT("the player was at SARO"):TEXT("the player was away from SARO at the end (a visit needs the player at SARO)"));
 AOrbsDrop=O.Drop;
 // M1-ORBS-NIGHT-20261122: the forewarning's promise. Its hour is come, the player is at SARO (yard or inside) and no visit has been tonight: start
 // it, as the schedule would (not forced: the save block, a held place and the rest are asked), and ask again every ten seconds until the
 // window shuts. Over S-02 and S-03 (or the flat's low lights), seen from the yard and the control room window.
 if(AOrbs.Phase()==FS47ArrayOrbs::EPhase::Forewarning&&AOrbsTriesNight!=Night){AOrbsTriesNight=Night;AOrbsTries=0;}
 if(O.bOwed&&Event.IsEmpty()&&ActiveTime>=AOrbsOwedTry)
 {
  AOrbsOwedTry=ActiveTime+10;++AOrbsTries;
  bool bOk=false;
  if(ArrayOrbsPlace()==TEXT("land:flat_north"))bOk=StartArrayOrbsFlat(true);
  if(!bOk&&Event.IsEmpty())bOk=Start(TEXT("dusk_orb"),false);
  if(AOrbsTries==1||bOk)
   UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: night %d %s the forewarning's visit is owed (hour %.2f) %s"),Night,*ClockText(Clock),FS47ArrayOrbs::OwedHour(F.Seed(),Night),
    bOk?TEXT("and starts now, over the dishes, seen from the yard and the control room"):TEXT("and the Director refused it for now; asked again every ten seconds until 23:15"));
  if(bOk)Changed();
 }
 // 1: the drop-out: a relay click and a short crackle in that dish's cabinet (the field recorder hears it there), the pilot dark and the
 // PC's NO SIGNAL for as long as it lasts (FS47FreeformWorld reads AOrbsDrop). From inside, the first one of a visit is said.
 if(O.bDropStart&&M->Audio&&F.Field)
 {
  const FVector Cab=F.Field->CabinetPoint(FS47ArrayOrbs::DishOf(O.Drop));
  if(!Cab.IsNearlyZero())
  {
   FS47Sound S;S.At=Cab+FVector(0,1.,0);S.Gain=.5f;M->Audio->Sfx(TEXT("click"),S);
   FS47Sound C=S;C.Gain=.32f;C.When=.05f;C.Lp=2600.f;M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),C);
  }
  if(!bAOrbsTold&&In.bAtSaro&&!In.bOutside&&M->UI)
  {
   bAOrbsTold=true;
   M->UI->Toast(FString::Printf(TEXT("%s dropped out on the receiver for a second. Nothing on the others."),FS47ArrayOrbs::DishOf(O.Drop)),6);
  }
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs drop-out %s at %.1f s%s"),FS47ArrayOrbs::DishOf(O.Drop),In.Age,In.bRecording&&In.bNearCabinet?TEXT(", on the tape"):TEXT(""));
 }
 // 1: Earl on 1420 in the evening, once a game (the program carries it whoever is listening).
 if(O.bCaller&&ActiveTime>=AOrbsCallTry&&M->Radio&&M->Story)
 {
  AOrbsCallTry=ActiveTime+30;
  const TSharedPtr<FS47Station>* St=M->Radio->Stations.Find(TEXT("caliche"));
  if(St&&St->IsValid())
  {
   TArray<FS47RadioLine> Lines;Lines.Add(FS47RadioLine(FS47ArrayOrbs::CallerLine()));
   if((*St)->Slot(Lines,M->Story->Clock())){AOrbs.CallerAired(Night);UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: Earl on 1420 night %d %s, the lights over the dishes"),Night,*ClockText(Clock));Changed();}
  }
 }
 // 3: walked right up to them: they went up (the Director's flight), the hum stopped dead (its orb pass); kept, and from night 5 noticed.
 if(O.bClose)
 {
  F.RecordEvidence(Key(TEXT("close"),Night),FS47ArrayOrbs::CloseRecord(ClockText(Clock)));
  if(O.Attention>0&&F.Attention)F.Attention->Add(O.Attention,TEXT("walked up to the lights over the dishes"),FS47Attention::EKind::Lights);
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: walked up to them, they went up; attention +%d (night %d)"),O.Attention,Night);
  Changed();
 }
 // 3: the drop-outs on the tape at the cabinet: the pattern, and the strip's bearing toward the next place (the night's one pointing-out
 // when it is still to be had).
 if(O.bTape)
 {
  const FString Target=FS47ArrayOrbs::NextTarget(F.Seed());
  const FS47EventPlace* P=F.EventPlaces?F.EventPlaces->Find(Target):nullptr;
  const FString Title=P?P->Title:FString(TEXT("the Alderete place"));
  F.RecordEvidence(Key(TEXT("tape"),Night),FS47ArrayOrbs::TapeRecord(ClockText(Clock),FS47ArrayOrbs::TapeDrops,Title));
  const bool bBearing=P&&F.Places&&F.Places->PointAt(Target,P->X,P->Z);
  if(M->UI)M->UI->Toast(TEXT("The drop-outs are on the tape: a relay click each, S-02 and S-03 by turns."),6);
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: the drop-out pattern on the field recorder, toward %s%s"),*Target,bBearing?TEXT(", a bearing on the map"):TEXT(" (no bearing tonight: the night's pointing-out is spent)"));
  M->RequestAutosave();
 }
 // 4: stayed inside: the morning log at seven shows the holes.
 if(O.bLog)
 {
  F.RecordEvidence(Key(TEXT("log"),FS47FreeformSession::NightOf(AOrbs.LogUntil())),FS47ArrayOrbs::LogRecord(ClockText(AOrbs.LogFrom()),ClockText(AOrbs.LogUntil()),AOrbs.LogDrops()));
  if(M->UI)M->UI->Toast(TEXT("The night's log has holes in it: S-02 and S-03, by turns."),6);
  UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: the morning log shows %d holes"),AOrbs.LogDrops());
  M->RequestAutosave();
 }
 // 2: the close pass, once, from night 5 after 22 (asked past the major family's own hours and spacing, which keep it to the small
 // hours: the scenario's last of it; its sag at the mains and the generator's turn as any close pass has them). Never on top of anything.
 if(O.bPass&&ActiveTime>=AOrbsPassTry&&Event.IsEmpty())
 {
  AOrbsPassTry=ActiveTime+20;
  bSkyCutNext=true;
  if(Start(TEXT("close_pass"),true))
  {
   bForcedEvent=false; // (a natural one: its record, its summary, its leave-taking as the Director's own)
   AOrbs.PassStarted(Night);bAOrbsPass=true;
   UE_LOG(LogS47ArrayOrbs,Display,TEXT("S47: array orbs: the close pass over the station, night %d %s"),Night,*ClockText(Clock));
   Changed();
  }
  else{bSkyCutNext=false;UE_LOG(LogS47ArrayOrbs,Verbose,TEXT("S47: array orbs: the close pass not now"));}
 }
}
