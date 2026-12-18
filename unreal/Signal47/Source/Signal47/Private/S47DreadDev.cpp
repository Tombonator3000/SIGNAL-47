#include "S47DevFreeform.h"
#include "S47Audio.h"
#include "S47DevEvents.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Predecessor.h"
#include "S47Main.h"
#include "S47TrailCamera.h"
#include "S47UfoTropes.h"
#include "S47DreadBlink.h"
#include "S47TruckVisited.h"
#include "S47TakenPrint.h"
#include "S47GateLight.h"
#include "S47MissedPrints.h"
#include "S47Legs.h"
#include "S47RoadAnchors.h"
#include "S47SaroAnchors.h"

// F10 "Dread sound (T)" (DREAD-20261110, Tom: Horror Ambience as the ground under a scary meeting, Horror Screamers cut in the
// moment something is seen). Each line plays one part by itself, whatever was heard last, so that the levels in
// S47EncounterSound.cpp (namespace Dread) can be set by ear. The sounds are the private clone's (lic:dread_*, lic:scare_*,
// lic:sky_*): a line says so when its file is not there. Nothing here is saved and nothing in the night is moved.
void FS47DevFreeform::AddDread(FS47DevEvents& E)
{
 static const TCHAR* const Group=TEXT("Dread sound (T)");
 const auto Bed=[this](double Low,double High,const TCHAR* What)
 {
  if(!M->FieldRadio||!M->Audio){Tell(false,TEXT("no sound yet"));return;}
  const bool bHave=M->Audio->Lic(TEXT("dread_low")).IsValid()&&(High<=0||M->Audio->Lic(TEXT("dread_high")).IsValid());
  if(bHave)M->FieldRadio->DreadAudition(Low,High,12);
  Tell(bHave,bHave?FString::Printf(TEXT("%s, 12 seconds, then it sinks away"),What):FString(TEXT("the bought ground is not in this build (Content/Licensed)")));
 };
 const auto Hit=[this](int32 Kind,const TCHAR* What)
 {
  const bool bOk=M->FieldRadio&&M->FieldRadio->Scare(Kind,1.,true,true); // (F10: heard as a planned scare is, out of the vacuum)
  Tell(bOk,bOk?FString(What):FString(TEXT("that bought hit is not in this build (Content/Licensed)")));
 };
 E.AddFreeform(Group,TEXT("Dread: the ground alone"),TEXT("the low loop that comes up when something is near and unseen"),[Bed]{Bed(1,0,TEXT("the ground alone"));});
 E.AddFreeform(Group,TEXT("Dread: the ground with the layer over it"),TEXT("as when it is seen close, or hunts"),[Bed]{Bed(1,1,TEXT("the ground and the layer over it"));});
 E.AddFreeform(Group,TEXT("Dread: hit, something seen"),TEXT("the softer hit at a first sight; two recordings in turn"),[Hit]{Hit(0,TEXT("the hit at a sight"));});
 E.AddFreeform(Group,TEXT("Dread: hit, hunted"),TEXT("the hard hit when one comes for you; three recordings in turn"),[Hit]{Hit(1,TEXT("the hit at a hunt"));});
 E.AddFreeform(Group,TEXT("Dread: a light near"),TEXT("the braam when a landing or the big night is first seen close"),[Hit]{Hit(2,TEXT("the braam for a light near"));});
 E.AddFreeform(Group,TEXT("Dread: a light far off"),TEXT("the swell when a light or a figure is first seen at a distance"),[Hit]{Hit(3,TEXT("the swell for a light far off"));});
 // TRAIL-BEHIND-20261205 (N-21, s47.photo.TrailBehind): the trail camera's frame of the player, now (any night or hour, its once aside)
 E.AddFreeform(Group,TEXT("Dread: the trail camera takes you now"),TEXT("stand in front of your trail camera, out of the truck: one frame of you, the outline behind you in it only; collect, develop; the next night after dusk it lies knocked over; log 'took ... of the player'"),[this]
 {
  FS47TrailCamera* T=M->Freeform?M->Freeform->TrailCamera.Get():nullptr;
  const bool bOk=T&&FS47TrailCamera::TrailBehind()&&T->TakeBehindNow();
  Tell(bOk,bOk?FString(TEXT("one frame of you on its roll at the next step (shut the menu), the counter unchanged")):FString(TEXT("no trail camera out here, it is down or full, s47.photo.TrailBehind is 0, or no clear ground behind you")));
 });
 // RETRACE-20261205 (N-68, s47.ufo.Retrace): the low light on last night's route now (else tonight's so far), any night or hour
 E.AddFreeform(Group,TEXT("Dread: last night's route, now"),TEXT("one low light drives your route from last night (or tonight's so far), stands a quarter as long where you stood longest; never within 300 m of you; watch from the SARO roof; log 'S47: retrace: last night's route'"),[this]
 {
  const bool bOk=S47UfoTropes::RetraceNow(M);
  Tell(bOk,bOk?FString(TEXT("the light is on the route now, from where it began")):FString(TEXT("no route of four points kept (drive at night from 19:00), another light is out, or s47.ufo.Retrace is 0")));
 });
 // STUDY-20261205 (N-74b, s47.dossier.YouFile): a study log of five entries from three nights, then the return that brings UNKNOWN 0
 for(const bool bLamp:{false,true})
  E.AddFreeform(Group,bLamp?TEXT("Study: three nights in the log with the lamp (HABITS), leave SARO"):TEXT("Study: three nights in the log, leave SARO"),
   bLamp?TEXT("as the line above, with the lamp among them: the file is at HABITS (FILED. COPY 2 TO ROUTING 7.)")
    :TEXT("five entries from three nights in the study log (MARKS); drive 2 km out, come back after 21 game minutes (any night or hour), open the binder in the records room: UNKNOWN 0 behind UNKNOWNS; log 'S47: study: the operator's file in the binder'"),
   [this,bLamp]
  {
   const bool bOk=S47UfoTropes::YouDev(M,bLamp);
   Tell(bOk,bOk?FString(TEXT("the log is filled: leave SARO for 20 game minutes and a mile, then come back")):FString(TEXT("no Freeform game, or s47.dossier.YouFile is 0")));
  });
 // N-75 (s47.ward.YouOnFile): what Ward's letter and ROUTING 7's telex would say about the operator's file right now
 E.AddFreeform(Group,TEXT("Ward: the operator on file"),TEXT("shows the stage of UNKNOWN 0 now, the sheets with a light, Ward's paragraph and ROUTING 7's point 7 (a game with HABITS: use the study lines above); log 'S47: ward: the operator on file'"),[this]
 {
  const bool bOk=M&&M->Freeform;
  Tell(bOk,bOk?FS47Predecessor::YouNote(M):FString(TEXT("no Freeform game")));
 });
 // BLACK-MOMENT-20261204 (s47.dread.Blink): forced for pictures (any night or hour, the count and the ledger aside), once the menu is shut
 E.AddFreeform(Group,TEXT("Dread: the black moment now"),TEXT("shut the menu: 0.3 s of black, the clock on one to three minutes, the OPS clock standing, the lamp turned; log 'S47: dread blink'"),[this]
 {
  FS47DreadBlink* B=FS47DreadBlink::Of(M);
  const bool bOk=B&&FS47DreadBlink::On();
  if(bOk)FS47DreadBlink::Near(M,FS47DreadBlink::EWhy::Forced);
  Tell(bOk,bOk?FString(TEXT("the black moment comes a second after the menu is shut")):FString(TEXT("no Freeform game, or s47.dread.Blink is 0")));
 });
 // TRUCK-VISITED-20261205 (N-20, s47.dread.TruckVisited): forced for pictures (the night, the hour, the draw, the distance and the unseen time aside)
 E.AddFreeform(Group,TEXT("Dread: the truck has had a visit"),TEXT("the parked truck now: headlights on, the radio on a carrier, turned toward tonight's Hive place if clear; the first key turn fails; log 'S47: truck visited'"),[this]
 {
  FString Out;
  const bool bOk=S47TruckVisited::Force(M,Out);
  Tell(bOk,bOk?FString::Printf(TEXT("FORCED: %s"),*Out):Out);
 });
 // PRINT-TAKEN-20261205 (s47.dread.PrintTaken): forced for pictures (any night or hour, away or not); it lies at the rock at once
 E.AddFreeform(Group,TEXT("Dread: a print off the wall now"),TEXT("one pinned print (SEEN first) comes down, a pale square and its pin left; it lies face down in the ring at Saucer Rock at once; log 'S47: print taken'"),[this]
 {
  FS47TakenPrint* T=FS47TakenPrint::Of(M);
  const bool bOk=T&&T->Force();
  Tell(bOk,bOk?FString::Printf(TEXT("%s is off the wall and lies at Saucer Rock now"),*T->State().Id)
   :FString(TEXT("no Freeform game, s47.dread.PrintTaken is 0, a print was taken already this game, or no print is pinned up")));
 });
 // GATE-LIGHT-20261205 (s47.night.GateLight; RANKING-2 N-16): the two forms for pictures, whatever the night's book says. On foot at SARO
 // the light comes up the highway from the south as if behind a truck coming home; driving home, it takes its place behind the truck.
 static const TCHAR* const GateGroup=TEXT("Gate light (N-16)");
 const auto GateGo=[this](S47GateLight::EForm Form,int32 Night,const FVector2D& At,const FVector& Aim,const TCHAR* Say)
 {
  FStage Stage;Stage.Day=Night;Stage.From=23;Stage.To=23.5;Stage.Area=TEXT("saro");Stage.Where=[At]{return At;};
  Go(Stage,[this,Form,Aim,Say]
  {
   AimAt(Aim);
   FString Why;
   const bool bOk=S47GateLight::DevForce(M,Form,Why);
   if(!bOk){Tell(false,Why,9);return;}
   if(Form!=S47GateLight::EForm::Break){Tell(true,Say,9);return;}
   // N-49 (d269 picture 04: the sweep's picture came 4 s into the 16 s way over, the light still behind the building): the line waits
   // until it stands at the glass, looks at it there, and the picture is taken then (the sweep waits for the line's wait)
   const FString Said(Say);
   WaitFor([]{const TCHAR* P=S47GateLight::PhaseNow();return P&&FCString::Strcmp(P,TEXT("stand"))==0;},30.,
    [this,Said]{AimAt(S47GateLight::StandScene());Tell(true,Said,9);},
    [this]{const TCHAR* P=S47GateLight::PhaseNow();Tell(false,FString::Printf(TEXT("the light never came to stand at the glass in 30 s (it is %s)"),P?P:TEXT("gone")),9);});
  });
 };
 E.AddFreeform(GateGroup,TEXT("Gate light: night 11, it turns at the gate"),TEXT("23:00 on the yard by the truck, looking down the service road: a light comes up the highway, stops over the road outside the gate 3-5 s and goes straight up; log 'S47: gate light'"),[GateGo]
 {
  const FVector Aim(S47GateLight::GateSiteX,S47Legs::SaroFloorAt(9.8,7.9)+28.,S47GateLight::GateSiteZ+S47GateLight::HaltOutM);
  GateGo(S47GateLight::EForm::Learn,11,FVector2D(9.8,7.9),Aim,TEXT("a light comes up the highway behind you and stops over the gate"));
 });
 E.AddFreeform(GateGroup,TEXT("Gate light: night 15, it does not turn"),TEXT("23:00 at the control room desk, facing the north glass: the light comes over the gate and the fence and stands outside the glass until looked at from the desk, then goes out; log 'S47: gate light: night 15 did not turn'"),[GateGo]
 {
  // N-49: the aim is the stand the light itself uses (S47GateLight::StandScene: outside the glass at the desk's eye height)
  const S47SaroAnchors::FAnchor& W=S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow);
  GateGo(S47GateLight::EForm::Break,15,FVector2D(W.SeatX,W.SeatZ),S47GateLight::StandScene(),TEXT("the light came over the gate and the fence; it stands outside the glass until it is looked at"));
 });
 // MISSED-PRINTS-20261205 (s47.anchor.MissedPrints; RANKING-5 N-46): for pictures, a trail of bare long prints laid at once from 14 m
 // ahead of the player toward where they stand (as a missed act's would be), out of doors in the road's scenes; then the list now.
 static const TCHAR* const MissedGroup=TEXT("Missed prints (N-46)");
 E.AddFreeform(MissedGroup,TEXT("Missed prints: a trail ahead of you now"),TEXT("out of doors, facing open ground: 6-10 bare long prints from 14 m ahead toward where you stand, castable; log 'S47: missed prints: dev:missed, N prints toward where the player stood'"),[this]
 {
  FString Why;
  const bool bOk=S47MissedPrints::DevLay(M,Why);
  Tell(bOk,Why,9);
 });
 E.AddFreeform(MissedGroup,TEXT("Missed prints: what stands now"),TEXT("the trails kept now (id and night) and the cards laid; the same in the log"),[this]
 {
  const FString R=S47MissedPrints::Readout();
  UE_LOG(LogTemp,Display,TEXT("S47: %s"),*R);
  Tell(true,R,9);
 });
 // N-42 (s47.road.MirrorStart): for pictures, night 11 at 23:00 on the yard by the truck, armed for the next engine start whatever the
 // night's nearness or the game's one time say (the mirrors, the truck and the rest as in play). Get in (that starts it), or turn the key.
 E.AddFreeform(TEXT("Start mirror (N-42)"),TEXT("Start mirror: night 11, the pale one behind the truck"),TEXT("23:00 on the yard by the truck: get in (the engine starts) or turn the key, look in the mirror: the pale one stands 6-9 m behind, red in the tail lights; turn round and it is gone; log 'S47: anchor road:start_mirror'"),[this]
 {
  FStage Stage;Stage.Day=11;Stage.From=23;Stage.To=23.5;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(9.8,7.9);};
  Go(Stage,[this]
  {
   FString Why;
   const bool bOk=S47RoadAnchors::DevStartMirror(M,Why);
   Tell(bOk,bOk?FString(TEXT("get in the truck (or turn the key) and look in the mirror")):Why,9);
  });
 });
}
