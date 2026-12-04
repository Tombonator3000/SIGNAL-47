#include "S47DevFreeform.h"
#include "S47Audio.h"
#include "S47DevEvents.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47Main.h"
#include "S47DreadBlink.h"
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
 // BLACK-MOMENT-20261204 (s47.dread.Blink): forced for pictures (any night or hour, the count and the ledger aside), once the menu is shut
 E.AddFreeform(Group,TEXT("Dread: the black moment now"),TEXT("shut the menu: 0.3 s of black, the clock on one to three minutes, the OPS clock standing, the lamp turned; log 'S47: dread blink'"),[this]
 {
  FS47DreadBlink* B=FS47DreadBlink::Of(M);
  const bool bOk=B&&FS47DreadBlink::On();
  if(bOk)FS47DreadBlink::Near(M,FS47DreadBlink::EWhy::Forced);
  Tell(bOk,bOk?FString(TEXT("the black moment comes a second after the menu is shut")):FString(TEXT("no Freeform game, or s47.dread.Blink is 0")));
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
   Tell(bOk,bOk?FString(Say):Why,9);
  });
 };
 E.AddFreeform(GateGroup,TEXT("Gate light: night 11, it turns at the gate"),TEXT("23:00 on the yard by the truck, looking down the service road: a light comes up the highway, stops over the road outside the gate 3-5 s and goes straight up; log 'S47: gate light'"),[GateGo]
 {
  const FVector Aim(S47GateLight::GateSiteX,S47Legs::SaroFloorAt(9.8,7.9)+28.,S47GateLight::GateSiteZ+S47GateLight::HaltOutM);
  GateGo(S47GateLight::EForm::Learn,11,FVector2D(9.8,7.9),Aim,TEXT("a light comes up the highway behind you and stops over the gate"));
 });
 E.AddFreeform(GateGroup,TEXT("Gate light: night 15, it does not turn"),TEXT("23:00 at the control room desk, facing the north glass: the light comes over the gate and the fence and stands outside the glass until looked at from the desk, then goes out; log 'S47: gate light: night 15 did not turn'"),[GateGo]
 {
  const S47SaroAnchors::FAnchor& W=S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow);
  const FVector Aim(W.StageX,S47Legs::SaroFloorAt(W.StageX,W.StageZ)+W.StageUp,W.StageZ);
  GateGo(S47GateLight::EForm::Break,15,FVector2D(W.SeatX,W.SeatZ),Aim,TEXT("the light comes over the gate; it stands outside the glass until it is looked at"));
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
