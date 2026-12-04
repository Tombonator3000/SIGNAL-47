#include "S47DevFreeform.h"
#include "S47Audio.h"
#include "S47DevEvents.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47TrailCamera.h"
#include "S47DreadBlink.h"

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
 // BLACK-MOMENT-20261204 (s47.dread.Blink): forced for pictures (any night or hour, the count and the ledger aside), once the menu is shut
 E.AddFreeform(Group,TEXT("Dread: the black moment now"),TEXT("shut the menu: 0.3 s of black, the clock on one to three minutes, the OPS clock standing, the lamp turned; log 'S47: dread blink'"),[this]
 {
  FS47DreadBlink* B=FS47DreadBlink::Of(M);
  const bool bOk=B&&FS47DreadBlink::On();
  if(bOk)FS47DreadBlink::Near(M,FS47DreadBlink::EWhy::Forced);
  Tell(bOk,bOk?FString(TEXT("the black moment comes a second after the menu is shut")):FString(TEXT("no Freeform game, or s47.dread.Blink is 0")));
 });
}
