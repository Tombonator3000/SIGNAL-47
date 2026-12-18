#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Web.h"
#include "S47FarmShedDoor.h"
#include "S47CaseShot.h"
#include "S47ShedGlow.h"
#include "S47WeekCase.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47World.h"
#include "HAL/PlatformTime.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WeekCaseDev,Log,All);

// F10, "Week case (T)" (WEEKLY-CASE-20261109, patch 1): the week's case started now at the farm, way out A carried to its morning, and
// stopped and cleaned up; patch 3: the truck dying on the yard, a turn of its key heard, and catching now; patch 2: phase one's rattling, a knock and its answer, phase two's light and kicks, the door bursting. Each line says what the case is in afterwards (LogS47WeekCaseDev too). Nothing here is saved; a stop gives
// the case back as it was before F10 touched it. -S47DevSweep=/tmp/dir "-S47DevSweepGroup=Week case (T)" runs the group in turn.
void FS47DevFreeform::AddWeekCase(FS47DevEvents& E)
{
 static const TCHAR* const Group=TEXT("Week case (T)");
 const auto Case=[this]()->FS47WeekCase*{auto* F=Session();return F&&F->WeekCase?F->WeekCase.Get():nullptr;};
 const auto Say=[this,Case](bool bOk,const FString& What)
 {
  FS47WeekCase* C=Case();
  const FString State=C?C->StateText():FString(TEXT("no case"));
  UE_LOG(LogS47WeekCaseDev,Display,TEXT("S47: week case F10: %s; %s"),*What,*State);
  Tell(bOk,What+TEXT(". Now: ")+State,8);
 };
 // A few metres in front of the shed's door, facing it, at 02:50 (past Story's minute, so the escalation is not held).
 const auto AtShed=[]{const FVector D=FS47WeekCase::ShedDoor();return FVector2D(D.X,D.Z+14.);};
 E.AddFreeform(Group,TEXT("Week case: start now"),TEXT("02:50 at the Alderete place, in front of the feed shed: the case on the ground at once (phase one), as on arrival"),[this,Case,Say,AtShed]
 {
  FStage Stage;Stage.From=2+50/60.;Stage.To=3.5;Stage.Area=TEXT("saro");Stage.Where=AtShed;Stage.Yaw=0;
  Go(Stage,[this,Case,Say]
  {
   FS47WeekCase* C=Case();FString Why;
   if(!C||!C->DevStart(Why)){Say(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
   WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->HoldsGround();},6,[Say]{Say(true,TEXT("the week's case is on the ground"));},
    [Say]{Say(false,TEXT("it did not begin at the shed (not within reach of the door?)"));});
  });
 });
 // CASE-SHOT-20261204 (N-11, s47.week.CaseShot): each of the two camera grabs forced, with the player facing away from the place.
 {
  struct FShot{S47CaseShot::EKind K;const TCHAR* Name;const TCHAR* Help;};
  static const FShot Shots[]=
  {
   {S47CaseShot::EKind::Door,TEXT("Case shot: the door"),TEXT("02:50 14 m from the feed shed, facing away: the view eased onto the door for 1.2 s, the field of view narrowed 15 % (log: S47: case shot door 1.2s); move or turn to break it")},
   {S47CaseShot::EKind::Light,TEXT("Case shot: the light over the hiding place"),TEXT("02:50 14 m from the feed shed, facing away: the view eased onto the place the light sweeps, 1 s (log: S47: case shot light 1.0s)")},
  };
  for(const FShot& Sh:Shots)
  {
   E.AddFreeform(Group,Sh.Name,Sh.Help,[this,Sh,Say,AtShed]
   {
    FStage Stage;Stage.From=2+50/60.;Stage.To=3.5;Stage.Area=TEXT("saro");Stage.Where=AtShed;Stage.Yaw=UE_DOUBLE_PI;
    Go(Stage,[this,Sh,Say]
    {
     FString Why;
     const FVector At=FS47WeekCase::ShedDoor()+FVector(0,Sh.K==S47CaseShot::EKind::Door?1.2:.9,0);
     if(!S47CaseShot::Force(M,Sh.K,At,Why)){Say(false,FString(TEXT("no grab: "))+Why);return;}
     Say(true,FString::Printf(TEXT("the %s grab is on"),S47CaseShot::KindName(Sh.K)));
    });
   });
  }
 }
 E.AddFreeform(Group,TEXT("Week case: force A → morning"),TEXT("way out A (let be), then 09:00 the next morning in the control room: Dale on the walkie and a faint line in case 8"),[this,Case,Say]
 {
  FS47WeekCase* C=Case();FString Why;
  if(!C||!C->DevForceA(Why)){Say(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
  // The set in hand, so that Dale is heard; the slip by the phone otherwise.
  if(M->FieldRadio.IsValid()&&!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
  FStage Stage;Stage.From=9;Stage.To=11;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(0,-1.2);};Stage.Yaw=UE_DOUBLE_PI;
  Go(Stage,[this,Case,Say]
  {
   WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->Phase()==FS47WeekCase::EPhase::Done;},40,[Say]{Say(true,TEXT("way out A: its morning has come"));},
    [Say]{Say(false,TEXT("its morning did not come (a panel open, or the set off Dale's channel?)"));});
  });
 });
 // WEEKPATCH5-20261202 (UKESAKER patch 5): ways out B to E the same way: 09:00 the next morning in the control room first, then the
 // way out settled for the night before (FS47WeekCase::DevForce, the state a real one settles in), so its morning runs its own path
 // on being at SARO: the trace in the case's records, his morning lines on the walkie (the slip by the phone otherwise), the case closed.
 struct FForce{FS47WeekCase::EOutcome O;const TCHAR* Name;const TCHAR* Help;};
 static const FForce Forces[]=
 {
  {FS47WeekCase::EOutcome::B,TEXT("Week case: force B → morning"),TEXT("way out B (drove off before the breach) for last night, at 09:00 in the control room: its trace, the morning's lines on the walkie, the case closed")},
  {FS47WeekCase::EOutcome::C,TEXT("Week case: force C → morning"),TEXT("way out C (hid, then drove off) for last night, at 09:00 in the control room: its trace, the morning's lines on the walkie, the case closed")},
  {FS47WeekCase::EOutcome::D,TEXT("Week case: force D → morning"),TEXT("way out D (got away on foot) for last night, at 09:00 in the control room: its trace, the morning's lines on the walkie, the case closed")},
  {FS47WeekCase::EOutcome::E,TEXT("Week case: force E → morning"),TEXT("way out E (taken) for last night, at 09:00 in the control room: its trace, the morning's lines on the walkie, the case closed")},
 };
 const auto MorningStage=[]{FStage Stage;Stage.From=9;Stage.To=11;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(0,-1.2);};Stage.Yaw=UE_DOUBLE_PI;return Stage;};
 for(const FForce& Fc:Forces)
 {
  const FS47WeekCase::EOutcome Out=Fc.O;
  E.AddFreeform(Group,Fc.Name,Fc.Help,[this,Case,Say,MorningStage,Out]
  {
   if(!Case()){Say(false,TEXT("Freeform only"));return;}
   if(M->FieldRadio.IsValid()&&!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
   Go(MorningStage(),[this,Case,Say,Out]
   {
    FS47WeekCase* C=Case();FString Why;
    if(!C||!C->DevForce(Out,Why)){Say(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
    const FString Way=FS47WeekCase::OutcomeName(Out);
    WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->Phase()==FS47WeekCase::EPhase::Done;},40,[Say,Way,Why]{Say(true,TEXT("way out ")+Way+TEXT(": its morning has come")+(Why.IsEmpty()?FString():TEXT(" (")+Why+TEXT(")")));},
     [Say]{Say(false,TEXT("its morning did not come (a panel open, or the set off his channel?)"));});
   });
  });
 }
 // Patch 2: the shed. Each starts the case on the ground at 02:50 in front of the door first (as "start now"), then goes on.
 const auto AtTheDoor=[this,Case,Say,AtShed](TFunction<void(FS47WeekCase*)> Then)
 {
  FStage Stage;Stage.From=2+50/60.;Stage.To=3.5;Stage.Area=TEXT("saro");Stage.Where=AtShed;Stage.Yaw=0;
  Go(Stage,[this,Case,Say,Then]
  {
   FS47WeekCase* C=Case();FString Why;
   if(!C||!C->DevStart(Why)){Say(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
   WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->HoldsGround()&&W->DoorNow()&&W->DoorNow()->Drawn();},8,[Case,Then]{if(FS47WeekCase* W=Case())Then(W);},
    [Say]{Say(false,TEXT("it did not begin at the shed, or its door is not drawn (the farm buildings missing?)"));});
  });
 };
 E.AddFreeform(Group,TEXT("Week case: phase 1 (rattle)"),TEXT("02:50 in front of the feed shed, phase one: uneven rattling inside, the yard's lamp blinking; E on the door tries it, then knocks"),[AtTheDoor,Say]
 {
  AtTheDoor([Say](FS47WeekCase* C){Say(C->Phase()==FS47WeekCase::EPhase::Phase1,TEXT("phase one at the shed: listen for the rattling; E tries the door, then knocks"));});
 });
 E.AddFreeform(Group,TEXT("Week case: knock and answer"),TEXT("phase one at the shed, a knock in tonight's rhythm, a long silence, and the same rhythm back from inside"),[this,AtTheDoor,Case,Say]
 {
  AtTheDoor([this,Case,Say](FS47WeekCase* C)
  {
   FString Why;
   if(!C->DevKnock(Why)){Say(false,Why);return;}
   WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->DoorNow()&&W->DoorNow()->Answers()>0;},20,[Say]{Say(true,TEXT("knocked, and it answered in the same rhythm"));},
    [Say]{Say(false,TEXT("nothing answered within twenty seconds"));});
  });
 });
 E.AddFreeform(Group,TEXT("Week case: phase 2 (light and kicks)"),TEXT("phase two at the shed: the stripe under the door, then the shafts; kicks at uneven pauses, the door bulging; the lamp and lantern flickering"),[this,AtTheDoor,Case,Say]
 {
  AtTheDoor([this,Case,Say](FS47WeekCase* C)
  {
   FString Why;
   if(!C->DevPhase(FS47WeekCase::EPhase::Phase2,Why)){Say(false,Why);return;}
   WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->GlowNow()&&W->GlowNow()->Lit();},6,[Say]{Say(true,TEXT("phase two: the light is coming, the kicks begin"));},
    [Say]{Say(false,TEXT("phase two began but the light did not come"));});
  });
 });
 E.AddFreeform(Group,TEXT("Week case: the door breaks"),TEXT("phase two, then the breach after a few kicks: the door bursts outward, the pieces in the yard, the padlock still locked on its chain"),[this,AtTheDoor,Case,Say]
 {
  AtTheDoor([this,Case,Say](FS47WeekCase* C)
  {
   FString Why;
   if(!C->DevPhase(FS47WeekCase::EPhase::Phase2,Why)){Say(false,Why);return;}
   After(12,[this,Case,Say]
   {
    FS47WeekCase* W=Case();FString Why2;
    if(!W||!W->DevPhase(FS47WeekCase::EPhase::Phase3,Why2)){Say(false,Why2.IsEmpty()?FString(TEXT("the case is gone")):Why2);return;}
    WaitFor([Case]{FS47WeekCase* X=Case();return X&&X->DoorNow()&&X->DoorNow()->State()==FS47FarmShedDoor::EState::Broken;},4,[Say]{Say(true,TEXT("the door broke outward"));},
     [Say]{Say(false,TEXT("the breach did not break the door"));});
   });
  });
 });
 // Patch 3: the truck. Outside a developer run these need the player in the truck at the Alderete place; in a dev run / sweep, seat the truck onto the "saro" leg at the yard cleanly first.
 const auto InTruck=[this,Case,Say](TFunction<void(FS47WeekCase*)> Then)
 {
  FS47WeekCase* C=Case();
  if(!C||!M->World){Say(false,TEXT("Freeform only"));return;}
  const auto StartAtYard=[this,Case,Say,Then](FS47WeekCase* W)
  {
   if(W->HoldsGround()){Then(W);return;}
   FString Why;
   if(!W->DevStart(Why)){Say(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
   WaitFor([Case]{FS47WeekCase* X=Case();return X&&X->HoldsGround();},6,[Case,Then]{if(FS47WeekCase* X=Case())Then(X);},
    [Say]{Say(false,TEXT("the case did not begin: the truck is not at the farm (within reach of the feed shed)"));});
  };
  if(!M->World->bDriving)
  {
   if(!DevRun()){Say(false,TEXT("get in the truck and drive it to the Alderete yard first"));return;}
  }
  else if(!DevRun()||(M->Web&&M->Web->Area()==TEXT("saro")&&C->PlayerAtSite(M)))
  {
   StartAtYard(C);return;
  }
  if(M->World->bBusy){Say(false,TEXT("a trip is already starting"));return;}
  ClearRunning();
  if(M->World->bDriving)M->World->StopDriving();
  ToHour(2+50/60.,3.5);
  FS47TripOpts O;O.Legs={TEXT("saro"),TEXT("road"),TEXT("station01")};O.Places={TEXT("diner")};O.Leg=TEXT("saro");
  O.AtPos=FS47WeekCase::CabYard();O.AtHeading=-UE_DOUBLE_HALF_PI;
  M->World->StartTrip(TEXT("saro"),FString(),O);
  WaitFor([this]{return M->World&&M->World->bDriving&&!M->World->bBusy&&M->Web&&M->Web->Area()==TEXT("saro");},6,
   [Case,Say,StartAtYard]
   {
    FS47WeekCase* W=Case();
    if(!W){Say(false,TEXT("Freeform only"));return;}
    StartAtYard(W);
   },
   [Say]{Say(false,TEXT("could not seat the truck on the Alderete yard"));});
 };
 const auto WaitKeyReady=[this,Say](bool bAllowCranking,TFunction<void()> Ready)
 {
  WaitFor([this,bAllowCranking]
  {
   if(!M->World||!M->World->bDriving||M->World->Trouble.Kind()!=ES47Trouble::Stall)return true;
   return M->World->Trouble.Stage()!=TEXT("dying")&&(bAllowCranking||!M->World->Trouble.Cranking());
  },4,MoveTemp(Ready),[Say]{Say(false,TEXT("the engine did not finish dying in time for the key"));});
 };
 E.AddFreeform(Group,TEXT("Week case: truck dies on the yard"),TEXT("in the truck at the Alderete place: the case on the ground and the engine dead, wanting the key; it will not catch until it is far off and you have been quiet 20 s, or after five minutes"),[this,Case,InTruck,Say,WaitKeyReady]
 {
  FS47WeekCase* Before=Case();
  const bool bWasDead=Before&&Before->HoldsGround()&&Before->CabNow().bStalled&&!Before->CabNow().bCaught&&M->World&&M->World->Trouble.Kind()==ES47Trouble::Stall;
  InTruck([this,Case,Say,WaitKeyReady,bWasDead](FS47WeekCase* C)
  {
   FString Why;
   const bool bNowDead=!bWasDead&&C->CabNow().bStalled&&!C->CabNow().bCaught&&M->World&&M->World->Trouble.Kind()==ES47Trouble::Stall;
   const bool bOk=bNowDead||C->DevStall(Why);
   if(!bOk){Say(false,Why);return;}
   WaitKeyReady(true,[Case,Say]{FS47WeekCase* W=Case();Say(true,FString(TEXT("the engine died on the yard: E turns the key. "))+(W?W->CabText():FString()));});
  });
 });
 E.AddFreeform(Group,TEXT("Week case: start attempt heard"),TEXT("the dead truck: a turn of the key, the starter cranking and not catching; heard at the truck (a noise for whatever listens, where the searcher goes first)"),[this,InTruck,Case,Say,WaitKeyReady]
 {
  InTruck([this,Case,Say,WaitKeyReady](FS47WeekCase* C)
  {
   FString Why;
   if(!C->CabNow().bStalled||C->CabNow().bCaught||!M->World||M->World->Trouble.Kind()!=ES47Trouble::Stall)
   {
    if(!C->DevStall(Why)){Say(false,Why);return;}
   }
   WaitKeyReady(false,[this,Case,Say]
   {
    FS47WeekCase* W0=Case();FString Why2;
    if(!W0){Say(false,TEXT("Freeform only"));return;}
    const double Was=W0->LastSoundTime();
    if(!W0->DevTurnKey(Why2)){Say(false,Why2);return;}
    WaitFor([Case,Was]{FS47WeekCase* W=Case();return W&&W->LastSoundTime()>Was;},4,[Case,Say]{FS47WeekCase* W=Case();Say(true,TEXT("the starter was heard at the truck. ")+(W?W->CabText():FString()));},
     [Say]{Say(false,TEXT("the turn was not heard (the case let go of the truck?)"));});
   });
  });
 });
 E.AddFreeform(Group,TEXT("Week case: truck catches now"),TEXT("the dead truck catches on this turn of the key, whatever the rules say (not while it is at the cab)"),[this,InTruck,Case,Say,WaitKeyReady]
 {
  InTruck([this,Case,Say,WaitKeyReady](FS47WeekCase* C)
  {
   WaitKeyReady(true,[this,Case,Say]
   {
    FS47WeekCase* W0=Case();FString Why;
    if(!W0){Say(false,TEXT("Freeform only"));return;}
    if(!W0->DevCatch(Why)){Say(false,Why);return;}
    WaitFor([this]{return M->World&&M->World->Trouble.Kind()==ES47Trouble::None;},6,[Case,Say]{FS47WeekCase* W=Case();Say(true,TEXT("the engine caught. ")+(W?W->CabText():FString()));},
     [Say]{Say(false,TEXT("it cranked but did not catch"));});
   });
  });
 });
 // PLAN-CHECK-1 (UKESAKER patch 4, s47.week.Searcher): the searcher in phase three, from the truck or from the door, and where the farm's
 // hiding places are.
 E.AddFreeform(Group,TEXT("Week case: phase 3 from the truck"),TEXT("in the truck at the Alderete place: the breach now, the searcher going first to the truck (a turn of its key the last sound), then the hiding places; it gives up after ninety seconds or four looks"),[this,InTruck,Case,Say]
 {
  InTruck([this,Case,Say](FS47WeekCase* C)
  {
   FString Why;
   if(!C->DevSearchFrom(true,Why)){Say(false,Why);return;}
   WaitFor([Case]{FS47WeekCase* W=Case();return W&&W->Phase()==FS47WeekCase::EPhase::Phase3&&W->SearchText().StartsWith(TEXT("searcher "));},6,[Say]{Say(true,TEXT("the searcher is out and going to the truck"));},
    [Say]{Say(false,TEXT("no searcher came out (s47.week.Searcher 0, or not at the farm?)"));});
  });
 });
 E.AddFreeform(Group,TEXT("Week case: phase 3 from the door"),TEXT("02:50 in front of the feed shed: the breach now and the searcher straight to the hiding places (no sound to go to first); a thought says where to hide"),[AtTheDoor,Say]
 {
  AtTheDoor([Say](FS47WeekCase* C)
  {
   FString Why;
   if(!C->DevSearchFrom(false,Why)){Say(false,Why);return;}
   Say(true,TEXT("the door burst and it is out: get low and dark behind something"));
  });
 });
 E.AddFreeform(Group,TEXT("Week case: show hiding places"),TEXT("the farm's hiding places for the searcher (behind the tractor, the hay stack, the stock tank, the chicken coop), how far each is, and what the searcher is doing"),[Case,Say]
 {
  FS47WeekCase* C=Case();
  if(!C){Say(false,TEXT("Freeform only"));return;}
  Say(true,C->HidesText());
 });
 E.AddFreeform(Group,TEXT("Week case: stop and clean"),TEXT("over at once: the stall, the view and whatever is drawn given back; the case as it was before F10"),[Case,Say]
 {
  FS47WeekCase* C=Case();
  if(!C){Say(false,TEXT("Freeform only"));return;}
  C->DevStop();
  Say(true,TEXT("stopped and cleaned up"));
 });
 // PLAN-CHECK-3 (s47.week.Case2): the week-two case at the church in Caliche. Start: 01:50 a little before the church's front, the case
 // waiting there (walk up to it: the bell, the altar's lamp); phase 3 on the ground: the back door goes and the search begins.
 const auto Church=[this]()->FS47WeekCaseChurch*{auto* F=Session();return F&&F->WeekChurch?F->WeekChurch.Get():nullptr;};
 const auto SayChurch=[this,Church](bool bOk,const FString& What)
 {
  FS47WeekCaseChurch* C=Church();
  const FString State=C?C->StateText():FString(TEXT("no case"));
  UE_LOG(LogS47WeekCaseDev,Display,TEXT("S47: week two case F10: %s; %s"),*What,*State);
  Tell(bOk,What+TEXT(". Now: ")+State,8);
 };
 E.AddFreeform(Group,TEXT("Week two case: start now at the church"),TEXT("01:50, 50 m before the church's front door in Caliche, the case waiting there: walk up to it (the bell, the altar's lamp, the back pew)"),[this,Church,SayChurch]
 {
  FStage Stage;Stage.From=1+50/60.;Stage.To=3.5;Stage.Area=TEXT("road");
  Stage.Where=[]{const FVector At=S47OpenLand::FromRoad(TEXT("road"),S47ChurchCase::OriginX-50.,S47ChurchCase::OriginZ);return FVector2D(At.X,At.Z);};
  Stage.Yaw=-UE_DOUBLE_HALF_PI;
  Go(Stage,[Church,SayChurch]
  {
   FS47WeekCaseChurch* C=Church();FString Why;
   const bool bOk=C&&C->DevStart(Why);
   SayChurch(bOk,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);
  });
 });
 E.AddFreeform(Group,TEXT("Week two case: phase 3 now (the back door)"),TEXT("on the ground at the church: the sacristy's back door goes in, the altar's lamp out, and it looks through the church; get low and dark behind the screen, the curtains or the back pews"),[this,Church,SayChurch]
 {
  FS47WeekCaseChurch* C=Church();FString Why;
  if(!C){SayChurch(false,TEXT("Freeform only"));return;}
  if(!S47ChurchCase::On()){SayChurch(false,TEXT("s47.week.Case2 is 0"));return;}
  if(C->HoldsGround()){const bool bOk=C->DevPhase3(Why);SayChurch(bOk,Why);return;}
  FStage Stage;Stage.From=1+50/60.;Stage.To=3.5;Stage.Area=TEXT("road");
  Stage.Where=[]{const FVector At=S47OpenLand::FromRoad(TEXT("road"),S47ChurchCase::OriginX+3.,S47ChurchCase::OriginZ);return FVector2D(At.X,At.Z);};
  Stage.Yaw=-UE_DOUBLE_HALF_PI;
  Go(Stage,[this,Church,SayChurch]
  {
   FS47WeekCaseChurch* W=Church();FString Why2;
   if(!W||!W->DevStart(Why2)){SayChurch(false,Why2.IsEmpty()?FString(TEXT("Freeform only")):Why2);return;}
   WaitFor([Church]{FS47WeekCaseChurch* X=Church();return X&&X->HoldsGround();},6,[Church,SayChurch]
   {
    FS47WeekCaseChurch* X=Church();FString Why3;
    const bool bOk=X&&X->DevPhase3(Why3);
    SayChurch(bOk,Why3.IsEmpty()?FString(TEXT("Freeform only")):Why3);
   },[SayChurch]{SayChurch(false,TEXT("it did not begin at the church (out of reach?)"));});
  });
 });
 E.AddFreeform(Group,TEXT("Week two case: show hiding places"),TEXT("the church's three places to hide, each with its two doors out, and how far each is"),[Church,SayChurch]
 {
  FS47WeekCaseChurch* C=Church();
  if(!C){SayChurch(false,TEXT("Freeform only"));return;}
  SayChurch(true,C->HidesText());
 });
 E.AddFreeform(Group,TEXT("Week two case: stop"),TEXT("over at once and cleaned up (the church's lamps back); the case as it was before F10 touched it"),[Church,SayChurch]
 {
  FS47WeekCaseChurch* C=Church();
  if(!C){SayChurch(false,TEXT("Freeform only"));return;}
  C->DevStop();
  SayChurch(true,TEXT("stopped and cleaned up"));
 });
 // WEEKPATCH5-20261202 (UKESAKER patch 5): the church's ways out A to E to their morning, as the shed's above (FS47WeekCaseChurch::
 // DevForce): A for last night is due at once at 09:00; B to E on being at SARO. C and E have his take on the walkie, the rest the note.
 for(const FS47WeekCase::EOutcome Out:{FS47WeekCase::EOutcome::A,FS47WeekCase::EOutcome::B,FS47WeekCase::EOutcome::C,FS47WeekCase::EOutcome::D,FS47WeekCase::EOutcome::E})
 {
  const FString Way=FS47WeekCase::OutcomeName(Out);
  E.AddFreeform(Group,TEXT("Week two case: force ")+Way+TEXT(" → morning"),TEXT("the church's way out ")+Way+TEXT(" for last night, at 09:00 in the control room: its trace, the morning's take on the walkie or the note by the phone, the case closed"),
   [this,Church,SayChurch,MorningStage,Out,Way]
  {
   if(!Church()){SayChurch(false,TEXT("Freeform only (or s47.week.Case2 0)"));return;}
   if(M->FieldRadio.IsValid()&&!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
   Go(MorningStage(),[this,Church,SayChurch,Out,Way]
   {
    FS47WeekCaseChurch* C=Church();FString Why;
    if(!C||!C->DevForce(Out,Why)){SayChurch(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
    WaitFor([Church]{FS47WeekCaseChurch* W=Church();return W&&W->Phase()==FS47WeekCase::EPhase::Done;},40,[SayChurch,Way,Why]{SayChurch(true,TEXT("way out ")+Way+TEXT(": its morning has come")+(Why.IsEmpty()?FString():TEXT(" (")+Why+TEXT(")")));},
     [SayChurch]{SayChurch(false,TEXT("its morning did not come (a panel open, or the set off his channel?)"));});
   });
  });
 }
 // WEEK4-CASE-20261202 (s47.week.Case4): the week-four case on SARO's antenna field. Start: 01:10 in the yard north of the control
 // room, facing the field: the array goes dark dish by dish, then the station; the tall one between the dishes, the green pilot at the
 // far cabinet (S-08). Phase 3: it looks through the field. Power back: as if held at the far cabinet.
 const auto Field=[this]()->FS47WeekCaseField*{auto* F=Session();return F&&F->WeekField?F->WeekField.Get():nullptr;};
 const auto ClearStaleFault=[this](const FS47WeekCaseField* C)
 {
  if(!C||!S47FieldCase::On())return;
  if(FS47FreeformSession* F=Session();F&&F->PowerFault())F->SetPowerFault(false);
 };
 const auto SayField=[this,Field](bool bOk,const FString& What)
 {
  FS47WeekCaseField* C=Field();
  const FString State=C?C->StateText():FString(TEXT("no case"));
  UE_LOG(LogS47WeekCaseDev,Display,TEXT("S47: week four case F10: %s; %s"),*What,*State);
  Tell(bOk,What+TEXT(". Now: ")+State,8);
 };
 E.AddFreeform(Group,TEXT("Week four case: start now on the field"),TEXT("01:10 in the yard north of the control room, facing the antenna field: the array's lamps die dish by dish, the station's power goes, something tall stands between the dishes, and a green pilot shows the far cabinet"),[this,Field,ClearStaleFault,SayField]
 {
  FStage Stage;Stage.From=1+10/60.;Stage.To=3.5;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(4.,-22.);};Stage.Yaw=0;
  Go(Stage,[Field,ClearStaleFault,SayField]
  {
   FS47WeekCaseField* C=Field();FString Why;
   // Clear any unrelated feeder fault before starting so the field case's cut owns the outage for "power back now".
   ClearStaleFault(C);
   const bool bOk=C&&C->DevStart(Why);
   SayField(bOk,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);
  });
 });
 E.AddFreeform(Group,TEXT("Week four case: phase 3 now (the search)"),TEXT("on the ground on the field: it looks through the dishes one by one; low and dark with the lamp off, or get inside"),[this,Field,ClearStaleFault,SayField]
 {
  FS47WeekCaseField* C=Field();FString Why;
  if(!C){SayField(false,TEXT("Freeform only"));return;}
  if(!S47FieldCase::On()){SayField(false,TEXT("s47.week.Case4 is 0"));return;}
  if(C->HoldsGround())
  {
   if(!C->PowerBack()&&!C->StateText().Contains(TEXT(", power out")))ClearStaleFault(C);
   const bool bOk=C->DevPhase3(Why);SayField(bOk,Why);return;
  }
  FStage Stage;Stage.From=1+10/60.;Stage.To=3.5;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(4.,-22.);};Stage.Yaw=0;
  Go(Stage,[this,Field,ClearStaleFault,SayField]
  {
   FS47WeekCaseField* W=Field();FString Why2;
   ClearStaleFault(W);
   if(!W||!W->DevStart(Why2)){SayField(false,Why2.IsEmpty()?FString(TEXT("Freeform only")):Why2);return;}
   WaitFor([Field]{FS47WeekCaseField* X=Field();return X&&X->HoldsGround();},6,[Field,SayField]
   {
    FS47WeekCaseField* X=Field();FString Why3;
    const bool bOk=X&&X->DevPhase3(Why3);
    SayField(bOk,Why3.IsEmpty()?FString(TEXT("Freeform only")):Why3);
   },[SayField]{SayField(false,TEXT("it did not begin on the field (out of reach?)"));});
  });
 });
 E.AddFreeform(Group,TEXT("Week four case: power back now"),TEXT("as if the breaker at the far cabinet were held: the relays back across the field, the station up, and one dish turning high on 026"),[Field,SayField]
 {
  FS47WeekCaseField* C=Field();FString Why;
  if(!C){SayField(false,TEXT("Freeform only"));return;}
  const bool bOk=C->DevRestore(Why);
  SayField(bOk,Why);
 });
 E.AddFreeform(Group,TEXT("Week four case: stop"),TEXT("over at once and cleaned up (the lamps, the figure, the station's power if the case cut it); the case as it was before F10 touched it"),[Field,SayField]
 {
  FS47WeekCaseField* C=Field();
  if(!C){SayField(false,TEXT("Freeform only"));return;}
  C->DevStop();
  SayField(true,TEXT("stopped and cleaned up"));
 });
 for(const FS47WeekCase::EOutcome Out:{FS47WeekCase::EOutcome::A,FS47WeekCase::EOutcome::B,FS47WeekCase::EOutcome::C,FS47WeekCase::EOutcome::D,FS47WeekCase::EOutcome::E})
 {
  const FString Way=FS47WeekCase::OutcomeName(Out);
  E.AddFreeform(Group,TEXT("Week four case: force ")+Way+TEXT(" → morning"),TEXT("the antenna field's way out ")+Way+TEXT(" for last night, at 09:00 in the control room: its trace, the morning's take on the walkie or the note by the phone, the dish on 026, the case closed"),
   [this,Field,SayField,MorningStage,Out,Way]
  {
   if(!Field()){SayField(false,TEXT("Freeform only (or s47.week.Case4 0)"));return;}
   if(M->FieldRadio.IsValid()&&!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
   Go(MorningStage(),[this,Field,SayField,Out,Way]
   {
    FS47WeekCaseField* C=Field();FString Why;
    if(!C||!C->DevForce(Out,Why)){SayField(false,Why.IsEmpty()?FString(TEXT("Freeform only")):Why);return;}
    WaitFor([Field]{FS47WeekCaseField* W=Field();return W&&W->Phase()==FS47WeekCase::EPhase::Done;},40,[SayField,Way,Why]{SayField(true,TEXT("way out ")+Way+TEXT(": its morning has come")+(Why.IsEmpty()?FString():TEXT(" (")+Why+TEXT(")")));},
     [SayField]{SayField(false,TEXT("its morning did not come (a panel open, or the set off his channel?)"));});
   });
  });
 }
}
