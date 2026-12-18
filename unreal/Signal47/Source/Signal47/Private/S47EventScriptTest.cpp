#include "S47EventScript.h"
#include "S47PhotoOwn.h"
#include "S47Openings.h"
#include "S47Freeform.h"
#include "S47NightRhythm.h"
#include "S47TubeFlicker.h"
#include "S47Keys.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// D46-20261110 (D46-11): the event scripts' self-test, called from the HUD's (-S47SelfTest). No world: every script there is (built
// in, and every file in the folders it is read from) parses, names only beats and conditions that exist and keeps to the rules; the
// three wired events keep the beats they had in code; the gates and the words, by hand.

namespace S47EventScriptTestLocal
{
 FS47ScriptNow At(int32 Day,double Hour)
 {
  FS47ScriptNow N;N.Day=Day;N.Night=Day;N.Clock=(Day-1)*86400.+Hour*3600.;
  if(Hour<8)N.Clock+=86400.; // the small hours belong to the next calendar day, still this night
  N.bIndoors=true;N.Weather={TEXT("clear"),TEXT("calm")};
  return N;
 }
 int32 CountOf(const FS47EventScript& S,ES47Beat Do){int32 N=0;for(const FS47Beat& B:S.Beats)N+=B.Do==Do;return N;}
 const FS47Beat* First(const FS47EventScript& S,ES47Beat Do){return S.Beats.FindByPredicate([Do](const FS47Beat& B){return B.Do==Do;});}
}

bool S47EventScript::SelfTest(TArray<FString>& Lines)
{
 using namespace S47EventScriptTestLocal;
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("event scripts: ")+What);};

 // ---- every built-in one: it parses, it is clean, it is wired and asks only for what its event gives ----
 TMap<FString,FS47EventScript> Built;
 for(const auto& P:BuiltIn())
 {
  FS47EventScript S;FString Why;TArray<FString> Warn;
  const bool bRead=Read(P.Value,S,Why);
  const TArray<FString> Errors=bRead?Lint(S,&Warn):TArray<FString>();
  Check(bRead&&S.Id==P.Key&&Errors.IsEmpty()&&Warn.IsEmpty()&&Wired().Contains(S.Id),FString::Printf(TEXT("built in %s parses, is clean and is played by its event%s"),*P.Key,
   !bRead?*(TEXT(": ")+Why):Errors.Num()?*(TEXT(": ")+Errors[0]):Warn.Num()?*(TEXT(": ")+Warn[0]):TEXT("")));
  if(bRead)Built.Add(S.Id,S);
 }
 for(const FString& Id:Wired())Check(Built.Contains(Id),FString::Printf(TEXT("%s, wired, has its beats built in"),*Id));

 // ---- the three that were code: the same beats ----
 if(const FS47EventScript* S=Built.Find(TEXT("array_burst")))
 {
  const FS47Beat* Tone=First(*S,ES47Beat::Tone);const FS47Beat* Pr=First(*S,ES47Beat::Printer);const FS47Beat* Ev=First(*S,ES47Beat::Evidence);const FS47Beat* To=First(*S,ES47Beat::Toast);const FS47Beat* Mp=First(*S,ES47Beat::Map);
  Check(Tone&&Tone->Repeat==6&&FMath::IsNearlyEqual(Tone->Hz,1400.)&&FMath::IsNearlyEqual(Tone->Every,.12)&&FMath::IsNearlyEqual(Tone->Gain,.06)&&Tone->Kind==TEXT("square"),TEXT("array_burst: six square beeps at 1400 Hz, .12 s apart"));
  Check(Pr&&FMath::IsNearlyEqual(Pr->Gain,.3)&&FMath::IsNearlyEqual(Pr->Delay,1.)&&FMath::IsNearlyEqual(Pr->Stop,3.),TEXT("array_burst: the printer from one second, stopped at three"));
  Check(Ev&&Ev->At==0&&Ev->Key==TEXT("array_burst_d{burst_night}")&&Ev->Text.Contains(TEXT("{az} degrees from SARO, give or take {spread}")),TEXT("array_burst: the finding at once, under the burst's night, with the bearing and the spread"));
  // PHOTO-OWN-20261120 (cut 2): the burst itself says nothing on the screen and thinks nothing; the old line and thought are array_burst_told's
  Check(!To&&CountOf(*S,ES47Beat::Toast)==0&&CountOf(*S,ES47Beat::Thought)==0&&CountOf(*S,ES47Beat::Line)==0,TEXT("array_burst: no line on the screen and no thought (the bearing is in the finding and on the map)"));
  const FS47EventScript* Told=Built.Find(TEXT("array_burst_told"));
  To=Told?First(*Told,ES47Beat::Toast):nullptr;
  Check(Told&&To&&Told->Beats.Num()==2&&FMath::IsNearlyEqual(To->At,.8)&&FMath::IsNearlyEqual(To->Secs,5.)&&To->Text.Contains(TEXT("{map_key}")),TEXT("array_burst_told (s47.photo.QuietBurst 0): the line on the screen after .8 s, for 5 s"));
  Check(Mp&&Mp->At==0&&Mp->Name==TEXT("{target}")&&S->Beats[0].Do==ES47Beat::Map,TEXT("array_burst: the place is heard of on the map first"));
  // BURST-FOLLOW-20261115 (Tom's log: the toast at .8 s logged with no words): filled with the words S47Happenings gives, the toast and
  // the thought after it have text and no word left in braces; the thought names the place.
  {
   TMap<FString,FString> Words;Words.Add(TEXT("az"),TEXT("173"));Words.Add(TEXT("spread"),TEXT("18"));Words.Add(TEXT("target"),TEXT("windmill"));Words.Add(TEXT("target_title"),TEXT("The windmill on the Baca lease"));
   Words.Add(TEXT("burst_night"),TEXT("1"));Words.Add(TEXT("clock"),TEXT("22:58"));Words.Add(TEXT("map_key"),S47Keys::MapSaid());
   const FS47Beat* Th=Told?First(*Told,ES47Beat::Thought):nullptr;
   const FString Toast=To?S47EventScript::Fill(To->Text,Words):FString(),Thought=Th?S47EventScript::Fill(Th->Text,Words):FString();
   Check(!S47Keys::MapSaid().IsEmpty()&&To&&Toast.Contains(TEXT("about 173 degrees"))&&!Toast.Contains(TEXT("{"))&&Th&&Th->At>To->At&&Th->At<5&&Thought==TEXT("It's on my map. The windmill on the Baca lease."),TEXT("array_burst_told: the toast has its words, and a thought after it names the place on the map"));
  }
 }
 if(const FS47EventScript* S=Built.Find(TEXT("town_blackout")))
 {
  const FS47Beat* L=First(*S,ES47Beat::Light);
  Check(L&&L->Kind==TEXT("town")&&CountOf(*S,ES47Beat::Tone)==2&&CountOf(*S,ES47Beat::Evidence)==1&&First(*S,ES47Beat::Evidence)->Key==TEXT("blackout_d{day}"),TEXT("town_blackout: the lamps, the two hums and the finding"));
  const FS47Beat* Hum=First(*S,ES47Beat::Tone);
  Check(Hum&&FMath::IsNearlyEqual(Hum->Hz,60.)&&FMath::IsNearlyEqual(Hum->Secs,40.)&&FMath::IsNearlyEqual(Hum->Delay,1.)&&Hum->Kind==TEXT("sine"),TEXT("town_blackout: the 60 Hz hum, forty seconds from one"));
 }
 if(const FS47EventScript* S=Built.Find(TEXT("hood_warm")))
 {
  const int32 Ticks=CountOf(*S,ES47Beat::Sound);const FS47Beat* T=First(*S,ES47Beat::Sound);
  Check(Ticks==2&&T&&T->Name==TEXT("hap:tick")&&T->Point==TEXT("truck")&&S->Beats.ContainsByPredicate([](const FS47Beat& B){return B.Do==ES47Beat::Sound&&FMath::IsNearlyEqual(B.Delay,2.6)&&FMath::IsNearlyEqual(B.Rate,.9);}),TEXT("hood_warm: two ticks at the truck, the second slower after 2.6 s"));
 }

 // ---- N1110 (N1110-3): the camera moments' three, and the camera_snap beat ----
 for(const TCHAR* Id:{TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights")})
 {
  const FS47EventScript* S=Built.Find(Id);
  const FS47Beat* C=S?First(*S,ES47Beat::CameraSnap):nullptr;
  const double Whole=C?C->In+C->Hold+C->Out:0;
  Check(S&&C&&CountOf(*S,ES47Beat::CameraSnap)==1&&!C->Point.IsEmpty()&&PointsOf(Id).Contains(C->Point)&&Whole>=.6&&Whole<=2.5&&C->Fov>=30&&C->Fov<=45&&!C->Kind.IsEmpty()&&CountOf(*S,ES47Beat::Evidence)==(FCString::Strcmp(Id,TEXT("beam_figure"))==0?0:1)&&S->Gates.Any(),
   FString::Printf(TEXT("%s: one snap of the view at its point, 0.6 to 2.5 s, to 30 to 45 degrees, with a sting, a finding (beam_figure's in beam_figure_gone) and gates"),Id));
 }
 if(const FS47EventScript* S=Built.Find(TEXT("eyes_window")))
 {
  const FS47Beat* C=First(*S,ES47Beat::CameraSnap);
  Check(S->Gates.bTier&&S->Gates.Tier==ES47Allowed::Full&&S->Gates.HourFrom==2&&C&&C->Kind==TEXT("hard")&&FMath::IsNearlyEqual(C->Hold,1.2)&&C->Strength>0,TEXT("eyes_window: after two, in the full tier, a hard hit, held 1.2 s with a little shake"));
 }
 if(const FS47EventScript* S=Built.Find(TEXT("dish_lights")))
 {
  const FS47Beat* C=First(*S,ES47Beat::CameraSnap);
  Check(C&&FMath::IsNearlyEqual(C->At,4.2)&&C->Kind==TEXT("swell")&&S->Gates.Areas.Contains(TEXT("saro")),TEXT("dish_lights: the lights hold four seconds before the view goes up to them (N1110 critic); SARO only"));
 }
 if(const FS47EventScript* S=Built.Find(TEXT("beam_figure")))
 {
  const FS47Beat* C=First(*S,ES47Beat::CameraSnap);
  Check(C&&FMath::IsNearlyEqual(C->In,.3)&&C->Kind==TEXT("soft"),TEXT("beam_figure: a soft sting and the view in over 0.3 s (the code leaves the snap out before 02:00)"));
 }
 // ---- N1110 (SOUNDSCAPE, GEAR-FLICKER, PLAY-31-34): the silence beat before the sight, the gear answering, the tube beat ----
 for(const TCHAR* Id:{TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights")})
 {
  const FS47EventScript* S=Built.Find(Id);
  const FS47Beat* Quiet=S?First(*S,ES47Beat::Silence):nullptr;const FS47Beat* C=S?First(*S,ES47Beat::CameraSnap):nullptr;const FS47Beat* Gear=S?First(*S,ES47Beat::Light):nullptr;
  Check(Quiet&&C&&Gear&&CountOf(*S,ES47Beat::Silence)==1&&Quiet->At==0&&Quiet->At+2.<C->At&&Quiet->Secs>=C->At&&Quiet->Strength<=.1,
   FString::Printf(TEXT("%s: the night goes quiet first, stays quiet through the sight, and the gear answers with it"),Id));
 }
 {
  FS47EventScript S;FString Why;
  const bool bRead=Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"silence\",\"secs\":6,\"level\":0.03},{\"at\":1,\"do\":\"silence\",\"secs\":3},{\"at\":2,\"do\":\"tube\",\"tube\":3}]}"),S,Why);
  Check(bRead&&S.Beats.Num()==3&&S.Beats[0].Do==ES47Beat::Silence&&FMath::IsNearlyEqual(S.Beats[0].Strength,.03)&&FMath::IsNearlyEqual(S.Beats[1].Strength,.04)&&S.Beats[2].Do==ES47Beat::Tube&&S.Beats[2].Tube==3&&Lint(S).IsEmpty(),TEXT("silence and tube: read with their level (0.04 as made) and tube, and clean"));
  FS47EventScript T=S;
  if(bRead){T.Beats[0].Secs=0;Check(Lint(T).Num()>0,TEXT("silence: no length is refused"));
  T=S;T.Beats[0].Secs=99;Check(Lint(T).Num()>0,TEXT("silence: a minute and a half is refused"));
  T=S;T.Beats[2].Tube=1;Check(Lint(T).Num()>0,TEXT("tube: the working light (tube 1) is refused"));
  T=S;T.Beats[2].Tube=-1;Check(Lint(T).Num()>0,TEXT("tube: no tube is refused"));}
 }
 {
  // EVENT-VOCAB-20261204: the cmd beat carries one world command (S47WorldCmd.h); a good one is clean, a bad one refused, an unrouted kind warned.
  FS47EventScript S;FString Why;
  const bool bRead=Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"cmd\",\"cmd\":\"room:control off 10\"},{\"at\":1,\"do\":\"cmd\",\"cmd\":\"door:{door} lock\"}]}"),S,Why);
  Check(bRead&&S.Beats.Num()==2&&S.Beats[0].Do==ES47Beat::Cmd&&S.Beats[0].Cmd==TEXT("room:control off 10")&&Lint(S).IsEmpty(),TEXT("cmd beat: read with its command, and clean (a command with {words} is read when filled)"));
  if(bRead)
  {
   FS47EventScript T=S;T.Beats[0].Cmd=TEXT("room:control sideways");Check(Lint(T).Num()>0,TEXT("cmd beat: an unknown verb is refused"));
   T=S;T.Beats[0].Cmd=FString();Check(Lint(T).Num()>0,TEXT("cmd beat: no command is refused"));
   T=S;T.Beats[0].Cmd=TEXT("lamp:farm_yard flicker 2.5");TArray<FString> Warns;Check(Lint(T,&Warns).IsEmpty()&&Warns.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("not routed"));}),TEXT("cmd beat: a kind nobody routes yet is clean but warned"));
  }
  ES47Beat Do=ES47Beat::Count;
  Check(BeatFrom(TEXT("cmd"),Do)&&Do==ES47Beat::Cmd&&BeatFrom(TEXT("show"),Do)&&Do==ES47Beat::Show&&BeatFrom(TEXT("hide"),Do)&&Do==ES47Beat::Hide&&BeatFrom(TEXT("light"),Do)&&Do==ES47Beat::Light,TEXT("cmd is a beat, and the old show, hide and light keep their names"));
 }
 {
  // N1110: every sabotage (relay, mains, lamp, truck) puts out the next two working ceiling tubes, and each script is clean.
  bool bSabs=true,bFound=false;
  for(const TCHAR* Sab:{TEXT("relay"),TEXT("mains"),TEXT("lamp"),TEXT("truck"),TEXT("relay_b"),TEXT("mains_b"),TEXT("lamp_b"),TEXT("truck_b")}) // N1110 (sabvar): both wordings
  {
   FString Text;FS47EventScript S;FString Why;
   if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/Events/attention_sab_")+Sab+TEXT(".json")))||!Read(Text,S,Why))continue;
   bFound=true;const FS47Beat* T=First(S,ES47Beat::Tube);
   bSabs&=T&&CountOf(S,ES47Beat::Tube)==1&&T->Next==2&&T->Tube<0&&Lint(S).IsEmpty();
  }
  if(bFound)Check(bSabs,TEXT("attention_sab_*: every sabotage puts out the next two working ceiling tubes (tube beat, next 2), and the scripts are clean"));
  FS47EventScript N;FString NoWhy;
  const bool bNext=Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"tube\",\"next\":2}]}"),N,NoWhy);
  Check(bNext&&N.Beats.Num()==1&&N.Beats[0].Next==2&&N.Beats[0].Tube<0&&Lint(N).IsEmpty(),TEXT("tube beat: next 2 is read and clean"));
  if(bNext)
  {
   FS47EventScript T=N;T.Beats[0].Next=0;Check(Lint(T).Num()>0,TEXT("tube beat: neither tube nor next is refused"));
   T=N;T.Beats[0].Next=7;Check(Lint(T).Num()>0,TEXT("tube beat: next 7 is refused (six tubes can go)"));
   T=N;T.Beats[0].Tube=3;Check(Lint(T).Num()>0,TEXT("tube beat: tube and next together are refused"));
  }
  // PLAY-31-34: the breaking tube's sputter (FS47TubeFlicker::BreakLevel): at most three flashes, never faster than 3 a second,
  // dark for good after; with calm flashes one fade that never brightens again.
  {
   int32 Flashes=0;double LastRise=-10,MinGap=10;float PrevLevel=0,CalmPrev=2;bool bCalmOk=true;
   for(double Ts=0;Ts<2.;Ts+=.005)
   {
    const float Lv=FS47TubeFlicker::BreakLevel(Ts,false);
    if(Lv>0&&PrevLevel<=0){++Flashes;MinGap=FMath::Min(MinGap,Ts-LastRise);LastRise=Ts;}
    PrevLevel=Lv;
    const float Cv=FS47TubeFlicker::BreakLevel(Ts,true);bCalmOk&=Cv<=CalmPrev;CalmPrev=Cv;
   }
   const bool bDarkAfter=FS47TubeFlicker::BreakLevel(FS47TubeFlicker::BreakSecs(false),false)==0&&FS47TubeFlicker::BreakLevel(FS47TubeFlicker::BreakSecs(true),true)==0;
   Check(Flashes==3&&MinGap>=1./3.&&bCalmOk&&bDarkAfter&&FS47TubeFlicker::BreakLevel(0,true)>.9f,FString::Printf(TEXT("tube break: %d flashes at least %.2f s apart (3 a second at most), a calm fade, then dark for good"),Flashes,MinGap>9?0.:MinGap));
  }
 }
 {
  FS47EventScript S;FString Why;
  const bool bRead=Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":1,\"do\":\"camera_snap\",\"point\":\"eyes\",\"fov\":38,\"in\":0.2,\"hold\":1.2,\"out\":0.9,\"shake\":0.25,\"scare\":\"hard\"},{\"at\":2,\"do\":\"camera_snap\",\"pos\":[1,2,3]}]}"),S,Why);
  Check(bRead&&S.Beats.Num()==2&&S.Beats[0].Do==ES47Beat::CameraSnap&&S.Beats[0].Point==TEXT("eyes")&&S.Beats[0].Fov==38&&FMath::IsNearlyEqual(S.Beats[0].In,.2)&&FMath::IsNearlyEqual(S.Beats[0].Hold,1.2)&&FMath::IsNearlyEqual(S.Beats[0].Out,.9)&&FMath::IsNearlyEqual(S.Beats[0].Strength,.25)&&S.Beats[0].Kind==TEXT("hard"),TEXT("camera_snap: its point, degrees, seconds, shake and sting are read"));
  Check(bRead&&S.Beats[1].Pos.IsSet()&&S.Beats[1].Fov==45&&FMath::IsNearlyEqual(S.Beats[1].In,.25)&&FMath::IsNearlyEqual(S.Beats[1].Hold,1.2)&&FMath::IsNearlyEqual(S.Beats[1].Out,.9)&&S.Beats[1].Strength==0&&S.Beats[1].Kind.IsEmpty(),TEXT("camera_snap: as made, 45 degrees in .25 s, held 1.2 s, back in .9 s, no shake and no sting"));
  Check(bRead&&Lint(S).IsEmpty(),TEXT("camera_snap: both are clean"));
  FS47EventScript T=S;if(bRead){T.Beats[0].Fov=10;Check(Lint(T).Num()>0,TEXT("camera_snap: 10 degrees is refused"));
  T=S;T.Beats[0].Hold=6;Check(Lint(T).Num()>0,TEXT("camera_snap: six seconds held is refused"));
  T=S;T.Beats[0].Kind=TEXT("loud");Check(Lint(T).Num()>0,TEXT("camera_snap: an unknown sting is refused"));
  T=S;T.Beats[0].Point.Reset();Check(Lint(T).Num()>0,TEXT("camera_snap: without a point or a pos it is refused"));
  T=S;T.Beats[0].In=0;Check(Lint(T).Num()>0,TEXT("camera_snap: no way in is refused"));}
 }

 // ---- SHOT-BEAT-01: the shot beat, in event scripts and in the story's ----
 {
  FS47EventScript S;FString Why;
  const bool bRead=Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":1,\"do\":\"shot\",\"pos\":[2,1.7,3],\"pos2\":[4,2,3],\"look\":[10,1.2,-8],\"fov\":55,\"fov2\":38,\"secs\":5,\"in\":1,\"out\":1.2},{\"at\":9,\"do\":\"shot\",\"node\":\"room.objs.phone\"}]}"),S,Why);
  Check(bRead&&S.Beats.Num()==2&&S.Beats[0].Do==ES47Beat::Shot&&S.Beats[0].Pos.IsSet()&&S.Beats[0].Pos2.IsSet()&&S.Beats[0].Look.IsSet()&&S.Beats[0].Fov==55&&S.Beats[0].Fov2==38&&S.Beats[0].Secs==5&&S.Beats[0].In==1&&S.Beats[0].Out==1.2,TEXT("shot: read with both eyes, the point, both lenses and the seconds"));
  Check(bRead&&!S.Beats[1].Pos.IsSet()&&S.Beats[1].Name==TEXT("room.objs.phone")&&S.Beats[1].Fov==55&&S.Beats[1].Secs==4&&FMath::IsNearlyEqual(S.Beats[1].In,.6)&&FMath::IsNearlyEqual(S.Beats[1].Out,.8),TEXT("shot: as made, from the player's head to a scene node, 55 degrees, 4 s, in .6 s, out .8 s"));
  Check(bRead&&Lint(S).IsEmpty()&&LintStory(S).IsEmpty(),TEXT("shot: both are clean, for Freeform's scripts and the story's"));
  if(bRead)
  {
   const auto Spoiled=[&S](TFunctionRef<void(FS47Beat&)> Spoil){FS47EventScript T=S;Spoil(T.Beats[0]);return Lint(T).Num()>0;};
   Check(Spoiled([](FS47Beat& B){B.Fov=10;})&&Spoiled([](FS47Beat& B){B.Fov2=95;}),TEXT("shot: a lens outside 20 to 90 degrees is refused"));
   Check(Spoiled([](FS47Beat& B){B.Secs=0;})&&Spoiled([](FS47Beat& B){B.Secs=31;}),TEXT("shot: held for nothing or for more than 30 s is refused"));
   Check(Spoiled([](FS47Beat& B){B.In=.1;})&&Spoiled([](FS47Beat& B){B.Out=0;})&&Spoiled([](FS47Beat& B){B.In=5;}),TEXT("shot: a cut in or out, or an ease over 3 s, is refused"));
   Check(Spoiled([](FS47Beat& B){B.Look.Reset();B.Point.Reset();B.Name.Reset();}),TEXT("shot: without a point to look at it is refused"));
   Check(Spoiled([](FS47Beat& B){B.Pos.Reset();})&&Spoiled([](FS47Beat& B){B.Pos2=B.Pos.GetValue()+FVector(300,0,0);})&&Spoiled([](FS47Beat& B){B.Look=B.Pos;}),TEXT("shot: a second eye without a first, eyes 300 m apart, or an eye on the point is refused"));
  }
 }

 // ---- N1110-5: four more happenings in the script layer (horizon_figure, figure_near, landing, car_light) ----
 {
  const auto Evid=[&Built](const TCHAR* Id,const TCHAR* Key,const TCHAR* Part)
  {
   const FS47EventScript* S=Built.Find(Id);const FS47Beat* E=S?First(*S,ES47Beat::Evidence):nullptr;
   return S&&E&&CountOf(*S,ES47Beat::Evidence)==1&&E->At==0&&E->Key==Key&&E->Text.Contains(Part);
  };
  Check(Evid(TEXT("horizon_figure_gone"),TEXT("horizon_figure_d{day}"),TEXT("stood on the rise to the {dir}, a long way off, dead still")),TEXT("horizon_figure_gone: the finding the code kept, with the direction"));
  Check(Evid(TEXT("figure_near_end"),TEXT("figure_near_d{day}"),TEXT("out on {place}: {seen}{end}")),TEXT("figure_near_end: the finding the code kept, built from what was seen and how it ended"));
  Check(Evid(TEXT("landing_seen_log"),TEXT("landing_seen_d{landing_night}"),TEXT("{az} degrees from SARO, give or take {spread}, and went out on the ground")),TEXT("landing_seen_log: the finding the code kept (the ledger and the same-minute check read its key)"));
  Check(Evid(TEXT("landing_logged"),TEXT("landing_logged_d{landing_night}"),TEXT("the array logged something low on the horizon coming down")),TEXT("landing_logged: the array's finding the code kept"));
  Check(Evid(TEXT("car_light_end"),TEXT("car_light_d{day}"),TEXT("the engine died under it.{outcome}")),TEXT("car_light_end: the finding the code kept, with what the player did"));
  // the quiet before: a start script opens with the night going still, and nothing else comes before it
  for(const TCHAR* Id:{TEXT("horizon_figure"),TEXT("car_light")})
  {
   const FS47EventScript* S=Built.Find(Id);
   Check(S&&S->Beats.Num()>=3&&S->Beats[0].Do==ES47Beat::Silence&&S->Beats[0].At==0&&CountOf(*S,ES47Beat::Silence)==1&&CountOf(*S,ES47Beat::Tone)==1&&First(*S,ES47Beat::Light)&&S->Beats[0].Strength<=.1,
    FString::Printf(TEXT("%s: the night goes still first, then a low hum, and the gear answers"),Id));
  }
  // steps and a step: heard at the figure's point
  if(const FS47EventScript* S=Built.Find(TEXT("figure_near_steps")))
  {
   int32 Steps=0;double Last=-1;bool bAt=true;
   for(const FS47Beat& B:S->Beats)if(B.Do==ES47Beat::Sound){++Steps;bAt&=B.Point==TEXT("figure")&&B.Name.StartsWith(TEXT("stepGravel"))&&B.Delay>Last;Last=B.Delay;}
   Check(Steps==3&&bAt&&FMath::IsNearlyEqual(Last,1.1),TEXT("figure_near_steps: three steps in the gravel at the figure, .55 s apart"));
  }
  if(const FS47EventScript* S=Built.Find(TEXT("figure_near_close")))
  {
   const FS47Beat* Step=First(*S,ES47Beat::Sound);const FS47Beat* C=First(*S,ES47Beat::CameraSnap);
   Check(Step&&C&&CountOf(*S,ES47Beat::Sound)==1&&Step->At<C->At&&C->Point==TEXT("figure")&&C->Kind==TEXT("soft")&&C->In+C->Hold+C->Out<=2.5,TEXT("figure_near_close: one step, then the view turns to it (a soft sting, under 2.5 s)"));
  }
  // the view is taken only where it is earned: one place in all of them, and the code leaves it out before 02:00
  int32 Snaps=0;
  for(const TCHAR* Id:{TEXT("horizon_figure"),TEXT("horizon_figure_gone"),TEXT("figure_near"),TEXT("figure_near_steps"),TEXT("figure_near_close"),TEXT("figure_near_light"),TEXT("figure_near_end"),TEXT("landing_warning"),TEXT("landing_seen_log"),TEXT("landing_logged"),TEXT("car_light"),TEXT("car_light_end")})
   if(const FS47EventScript* S=Built.Find(Id))Snaps+=CountOf(*S,ES47Beat::CameraSnap);
  Check(Snaps==1,TEXT("N1110-5: the camera is taken in one place only (figure_near_close, after 02:00)"));
  if(const FS47EventScript* S=Built.Find(TEXT("landing_logged")))
  {
   const FS47Beat* Beep=First(*S,ES47Beat::Tone);const FS47Beat* Pr=First(*S,ES47Beat::Printer);const FS47Beat* To=First(*S,ES47Beat::Toast);
   Check(Beep&&Pr&&To&&Beep->Repeat==4&&FMath::IsNearlyEqual(Beep->Hz,1320.)&&FMath::IsNearlyEqual(Beep->Every,.18)&&FMath::IsNearlyEqual(Pr->Delay,.9)&&FMath::IsNearlyEqual(Pr->Stop,3.)&&Beep->If.Num()==1&&Pr->If.Num()==1&&To->If.Num()==1&&To->Text.Contains(TEXT("{map_key}")),
    TEXT("landing_logged: four beeps, the printer from .9 s and the line on the screen, for one in the building, as the code did"));
  }
  if(const FS47EventScript* S=Built.Find(TEXT("landing_warning")))
  {
   const FS47Beat* Dale=First(*S,ES47Beat::Line);
   Check(Dale&&Dale->Who==TEXT("dale")&&Dale->At>=6&&CountOf(*S,ES47Beat::Thought)==2&&CountOf(*S,ES47Beat::Tone)==1&&First(*S,ES47Beat::Tone)->At==0,TEXT("landing_warning: a hum at once, a thought by where the player is, and Dale on the walkie after the power falters"));
  }
  // the gates stay where they were: the rhythm and the code's own (a start script has none of its own, nor any of the stages)
  bool bNoGates=true;
  for(const TCHAR* Id:{TEXT("horizon_figure"),TEXT("horizon_figure_gone"),TEXT("figure_near"),TEXT("figure_near_steps"),TEXT("figure_near_close"),TEXT("figure_near_light"),TEXT("figure_near_end"),TEXT("landing_warning"),TEXT("landing_seen_log"),TEXT("landing_logged"),TEXT("car_light"),TEXT("car_light_end")})
   if(const FS47EventScript* S=Built.Find(Id))bNoGates&=!S->Gates.Any()&&S->bEnabled;
  Check(bNoGates,TEXT("N1110-5: the twelve scripts add no gates of their own (the rhythm, the tiers and the code's rules are as they were)"));
 }

 // ---- PHOTO-OWN-20261120 (S47PhotoOwn.h): the finding in a photo moment is the player's. Each check holds the new behaviour with
 // its setting at 1, and the old one with it at 0 ----
 {
  using namespace S47PhotoOwn;
  // the settings as shipped
  Check(OwnFind()&&QuietBurst()&&LateTitle(),TEXT("PHOTO-OWN: s47.photo.OwnFind, QuietBurst and LateTitle are 1 as shipped"));
  // cut 1: the four photo moments keep the view; no other event with a snap does
  bool bFour=true,bOld=true,bOthers=true;int32 Moments=0;
  for(const TCHAR* Id:{TEXT("beam_figure"),TEXT("eyes_window"),TEXT("dish_lights"),TEXT("figure_near_close")})
  {
   const FS47EventScript* S=Built.Find(Id);const FS47Beat* C=S?First(*S,ES47Beat::CameraSnap):nullptr;
   bFour&=KeepsView(Id,true)&&C&&!C->Kind.IsEmpty(); // (the beat stays for its sting)
   bOld&=!KeepsView(Id,false);
  }
  for(const TPair<FString,FS47EventScript>& P:Built)
  {
   if(Moment(P.Key)){++Moments;continue;}
   bOthers&=!KeepsView(P.Key,true);
   // nothing outside the four is a photo moment with a snap of its own that this would have to cover
   if(P.Key.StartsWith(TEXT("beam_figure"))||P.Key.StartsWith(TEXT("eyes_window"))||P.Key.StartsWith(TEXT("dish_lights")))bOthers&=CountOf(P.Value,ES47Beat::CameraSnap)==0;
  }
  Check(bFour&&Moments==4,TEXT("PHOTO-OWN cut 1: beam_figure, eyes_window, dish_lights and figure_near_close leave the view to the player, and keep the beat for its sting"));
  Check(bOld,TEXT("PHOTO-OWN cut 1: with s47.photo.OwnFind 0 the view snaps in all four, as before"));
  Check(bOthers&&!KeepsView(TEXT("attention_visit"),true)&&!KeepsView(TEXT("roof_steps"),true),TEXT("PHOTO-OWN cut 1: no other event's camera is touched"));
  // what is to be seen stands long enough to be found
  const double Fig=SightSecs(TEXT("beam_figure"),true);
  Check(Fig>=5.&&Fig<=8.&&SightSecs(TEXT("beam_figure"),false)==1.7,TEXT("PHOTO-OWN cut 1: the figure in the beam stands 5 to 8 s for the player to find (1.7 s with the view taken)"));
  Check(SightSecs(TEXT("eyes_window"),true)>1.9&&SightSecs(TEXT("eyes_window"),true)<=2.8&&SightSecs(TEXT("eyes_window"),false)==1.9
   &&SightSecs(TEXT("dish_lights"),true)>5.45&&SightSecs(TEXT("dish_lights"),true)<7.&&SightSecs(TEXT("dish_lights"),false)==5.45&&SightSecs(TEXT("figure_near_close"),true)==0,
   TEXT("PHOTO-OWN cut 1: the eyes and the lights stand a little longer, each gone by its thought (2.8 s and 7 s after they come)"));
  Check(!FigureGone(0,24,-1,true)&&!FigureGone(4.9,24,-1,true)&&FigureGone(Fig,24,-1,true)&&!FigureGone(2,FigureNearM+1,-1,true)&&FigureGone(2,FigureNearM-1,-1,true)
   &&!FigureGone(2,24,FlashGoneS*.5,true)&&FigureGone(2,24,FlashGoneS,true),
   TEXT("PHOTO-OWN cut 1: it waits out its stand, and is gone sooner when the player closes in or a moment after a flash"));
  Check(!FigureGone(1.6,5,1,false)&&FigureGone(1.7,24,-1,false),TEXT("PHOTO-OWN cut 1: with the setting 0 it is gone at 1.7 s whatever the player does"));
  Check(InView(FVector(0,1.6,0),FVector(0,0,-1),FVector(0,1.4,-24))&&InView(FVector(0,1.6,0),FVector(0,0,-1),FVector(12,1.4,-24))&&!InView(FVector(0,1.6,0),FVector(0,0,-1),FVector(24,1.4,-12))
   &&!InView(FVector(0,1.6,0),FVector(0,0,-1),FVector(0,1.4,24)),TEXT("PHOTO-OWN cut 1: seen is in the view (within some 35 degrees of its middle), never behind"));
  {
   const FS47EventScript* Beam=Built.Find(TEXT("beam_figure"));const FS47EventScript* Gone=Built.Find(TEXT("beam_figure_gone"));
   const FS47Beat* E=Gone?First(*Gone,ES47Beat::Evidence):nullptr;
   Check(Beam&&Gone&&CountOf(*Beam,ES47Beat::Thought)==0&&CountOf(*Beam,ES47Beat::Evidence)==0&&CountOf(*Gone,ES47Beat::Thought)==1&&E&&E->Key==TEXT("beam_figure_d{day}")&&CountOf(*Gone,ES47Beat::CameraSnap)==0&&!Gone->Gates.Any(),
    TEXT("PHOTO-OWN cut 1: beam_figure's thought and finding wait in beam_figure_gone (the code plays it once the figure is gone and was seen)"));
  }
  // cut 2: the burst keeps its answer
  Check(BurstRow(TEXT("22:58"),173,TEXT("the windmill on the Baca lease"),true).IsEmpty()
   &&BurstRow(TEXT("22:58"),173,TEXT("the windmill on the Baca lease"),false)==TEXT("ARRAY BURST / Off the main beam at 22:58, about 173 degrees: the windmill on the Baca lease, marked on your map. Drive out and look before noon."),
   TEXT("PHOTO-OWN cut 2: no ARRAY BURST row in NOW (with s47.photo.QuietBurst 0 the old row)"));
  {
   const FString Same=BurstSame(TEXT("22:58"),TEXT("the windmill on the Baca lease"),true);
   Check(Same==TEXT("ARRAY / The same bearing as the burst at 22:58.")&&!Same.Contains(TEXT("windmill"))&&!Same.Contains(TEXT("Drive out"))&&BurstSame(TEXT("22:58"),TEXT("the windmill"),false).EndsWith(TEXT("It points at the windmill, marked on your map. Drive out and look before noon.")),
    TEXT("PHOTO-OWN cut 2: the first day's turning dishes say the bearing is the burst's, not where it points nor what to do"));
  }
  // cut 3: no name at the shutter, no pay in the flash's guidance
  Check(ShutterLine(26,true)==(PayText()||PayAtOps()?TEXT("Photo exposed."):TEXT("Photograph taken."))&&ShutterLine(26,false)==(PayAtOps()?TEXT("Photo exposed. Develop it at the wet bench, then file it for pay at the OPS PC, up to $26."):PayAtBench()?TEXT("Photo exposed. Develop it at the wet bench. It pays there, up to $26."):TEXT("Photograph taken. Develop it in the PHOTO LAB, then register it at OPS for $26.")),
   TEXT("PHOTO-OWN cut 3: at the shutter only that a photograph was taken (with s47.photo.LateTitle 0 the old line)"));
  Check(CollectLine(TEXT("tall figure"),26)==(PayAtOps()?TEXT("On the print: tall figure. File it for pay at the OPS PC, up to $26."):PayAtBench()?TEXT("On the print: tall figure. The bench pays it, up to $26."):TEXT("On the print: tall figure. Register it at OPS for $26."))&&CollectLine(FString(),26).IsEmpty(),TEXT("PHOTO-OWN cut 3: what the print shows is said when it is collected"));
  // the shutter does not coach: a frame too dark to make out is a photograph taken; the print says so, with no advice
  {
   bool bPlain=DarkShutterLine(true)==ShutterLine(26,true)&&DarkShutterLine(false)==TEXT("Too dark or too small to make out. Try a closer, better-lit frame.");
   for(const FString& L:{DarkShutterLine(true),EmptyLine(1,1),EmptyLine(1,3),EmptyLine(2,3),EmptyLine(3,3),FString(EmptyCaption(true))})
    bPlain&=!L.IsEmpty()&&!L.Contains(TEXT("Try"))&&!L.Contains(TEXT("closer"))&&!L.Contains(TEXT("lit"))&&!L.Contains(TEXT("dark"),ESearchCase::IgnoreCase)&&!L.Contains(TEXT("$"));
   Check(bPlain&&EmptyLine(1,1)==TEXT("Nothing came out.")&&EmptyLine(0,3).IsEmpty()&&EmptyLine(2,3)==TEXT("Nothing came out on 2 of them.")&&EmptyLine(3,3)==TEXT("Nothing came out on any of them.")
    &&FString(EmptyCaption(true))==TEXT("Nothing came out.")&&FString(EmptyCaption(false))==TEXT("Too dark. Nothing came out."),
    TEXT("PHOTO-OWN cut 3: a frame too dark is \"Photograph taken.\" at the shutter and \"Nothing came out.\" on the print, with no advice in either (with s47.photo.LateTitle 0 the old toast and caption)"));
  }
  const FS47KitOffer* Flash=FS47Openings::Def(TEXT("flash"));
  Check(!FString(FirstArmLine(true)).Contains(TEXT("$"))&&!FString(FlashBlurb(true)).Contains(TEXT("$"))&&FString(FirstArmLine(true)).Contains(TEXT("knows exactly where you are"))&&FString(FlashBlurb(true)).Contains(TEXT("knows exactly where you are"))
   &&Flash&&!FString(Flash->What).Contains(TEXT("$"))&&FString(FS47Openings::WhatOf(*Flash))==FlashBlurb(true),
   TEXT("PHOTO-OWN cut 3: the first arming's line and the catalog say what the flash costs you in being seen, not what it pays"));
  Check(FString(FirstArmLine(false)).EndsWith(PayAtOps()?TEXT("A figure lit by it pays $5 more at the OPS PC."):PayAtBench()?TEXT("A figure lit by it pays $5 more at the wet bench."):TEXT("A figure lit by it pays $5 more at OPS."))&&FString(FlashBlurb(false)).Contains(PayAtOps()?TEXT("pays $5 more at the OPS PC"):PayAtBench()?TEXT("pays $5 more at the wet bench"):TEXT("pays $5 more at OPS")),TEXT("PHOTO-OWN cut 3: with s47.photo.LateTitle 0 the pay is in both again"));
  Check(!PayAtBench()||(!ShutterLine(26,false).Contains(TEXT("OPS"))&&!CollectLine(TEXT("x"),5).Contains(TEXT("OPS"))&&!FString(FirstArmLine(false)).Contains(TEXT("OPS"))&&FS47FreeformSession::CapUsedLine().Contains(TEXT("of $"))&&FS47FreeformSession::CapUsedLine().EndsWith(TEXT("Resets Monday."))),TEXT("PLAY-1126-11: with s47.econ.PhotoPayText 1 a photograph pays at the wet bench in every line and the cap says when it resets"));
  Check(!PayAtOps()||(ShutterLine(26,false).Contains(TEXT("OPS PC"))&&CollectLine(TEXT("x"),5).Contains(TEXT("OPS PC"))&&FString(FirstArmLine(false)).Contains(TEXT("OPS PC"))&&!ShutterLine(26,false).Contains(TEXT("taken"))&&!ShutterLine(26,true).Contains(TEXT("taken"))),
   TEXT("PAY-AT-OPS-20261127: with s47.econ.PayAtOps 1 a photograph is paid at the OPS PC in every line, and no line says \"taken\""));
 }

 // ---- N1110: roof_steps and s03_failure, the Director's two, in stages ----
 {
  const TCHAR* const Ids[]={TEXT("roof_steps"),TEXT("roof_steps_yard"),TEXT("roof_steps_end"),TEXT("s03_failure"),TEXT("s03_failure_mended")};
  int32 DirSnaps=0;bool bFive=true,bNoGate=true,bNoFind=true;
  for(const TCHAR* Id:Ids)
  {
   const FS47EventScript* S=Built.Find(Id);
   bFive&=S!=nullptr&&Wired().Contains(FString(Id));
   if(!S)continue;
   DirSnaps+=CountOf(*S,ES47Beat::CameraSnap);bNoGate&=!S->Gates.Any()&&S->bEnabled;
   bNoFind&=CountOf(*S,ES47Beat::Evidence)==0; // the findings (keys roof_steps and s03_failure) stay the Director's own
  }
  Check(bFive,TEXT("N1110: the five Director stages are wired and built in"));
  Check(bNoFind,TEXT("N1110: roof_steps and s03_failure keep their finding keys in the code (no evidence beat in any stage)"));
  Check(DirSnaps<=1,TEXT("N1110: at most one camera snap across roof_steps and s03_failure (none here: nothing is earned)"));
  Check(bNoGate,TEXT("N1110: the five add no gates of their own"));
  for(const TCHAR* Id:{TEXT("roof_steps"),TEXT("roof_steps_yard"),TEXT("s03_failure")})
  {
   const FS47EventScript* S=Built.Find(Id);
   Check(S&&S->Beats.Num()>=3&&S->Beats[0].Do==ES47Beat::Silence&&S->Beats[0].At==0&&CountOf(*S,ES47Beat::Silence)==1&&First(*S,ES47Beat::Light),FString::Printf(TEXT("%s: the night goes still first, and the gear answers"),Id));
  }
  if(const FS47EventScript* S=Built.Find(TEXT("roof_steps_yard")))
  {
   int32 Steps=0;bool bAt=true;for(const FS47Beat& B:S->Beats)if(B.Do==ES47Beat::Sound){++Steps;bAt&=B.Point==TEXT("roof")&&B.Name==TEXT("stepConcrete0");}
   Check(Steps==3&&bAt&&PointsOf(TEXT("roof_steps_yard")).Contains(TEXT("roof")),TEXT("roof_steps_yard: three steps heard at the roof point"));
  }
  if(const FS47EventScript* S=Built.Find(TEXT("s03_failure")))
  {
   Check(CountOf(*S,ES47Beat::Sound)==2&&First(*S,ES47Beat::Printer)&&CountOf(*S,ES47Beat::Thought)==1,TEXT("s03_failure: two relay clicks in the rack, the printer and one thought"));
  }
 }

 // ---- every file it reads: parses, known beats, clean; a wired one as it is built in, or said ----
 // (only the shipped folder is held to it: a draft in Saved/Director/Events or under -S47EventDir is the user's, and is said in a NOTE)
 int32 Files=0;
 FString Shipped=FPaths::ProjectContentDir()/TEXT("Director/Events");FPaths::NormalizeDirectoryName(Shipped);FPaths::CollapseRelativeDirectories(Shipped);
 for(const FString& Dir:ReadDirs())
 {
  const bool bShipped=Dir==Shipped;
  TArray<FString> Names;
  IFileManager::Get().FindFiles(Names,*(Dir/TEXT("*.json")),true,false);
  for(const FString& Name:Names)
  {
   FString Text,Why;FS47EventScript S;
   if(!bShipped)
   {
    const bool bOwnRead=FFileHelper::LoadFileToString(Text,*(Dir/Name))&&Read(Text,S,Why);
    const TArray<FString> OwnErrors=bOwnRead?Lint(S):TArray<FString>();
    if(!bOwnRead||OwnErrors.Num()||S.Id+TEXT(".json")!=Name)
     Lines.Add(FString::Printf(TEXT("NOTE event scripts: %s in %s (not shipped) does not parse or keep to the rules%s"),*Name,*Dir,!bOwnRead?*(TEXT(": ")+Why):OwnErrors.Num()?*(TEXT(": ")+OwnErrors[0]):TEXT("")));
    continue;
   }
   ++Files;
   if(!FFileHelper::LoadFileToString(Text,*(Dir/Name))){Check(false,Name+TEXT(" could not be read"));continue;}
   const bool bRead=Read(Text,S,Why);
   const TArray<FString> Errors=bRead?Lint(S):TArray<FString>();
   Check(bRead&&Errors.IsEmpty()&&S.Id+TEXT(".json")==Name,FString::Printf(TEXT("%s parses, names only known beats, keeps to the rules and is named by its id%s"),*Name,!bRead?*(TEXT(": ")+Why):Errors.Num()?*(TEXT(": ")+Errors[0]):TEXT("")));
   for(const auto& P:BuiltIn())
    if(P.Key==S.Id&&Text.Replace(TEXT("\r"),TEXT("")).TrimStartAndEnd()!=FString(P.Value).Replace(TEXT("\r"),TEXT("")).TrimStartAndEnd())
     Lines.Add(FString::Printf(TEXT("NOTE event scripts: %s differs from the built-in copy (edited: the file plays; S47EventScriptDefaults.inl keeps the old beats)"),*Name));
  }
 }
 if(!Files)Lines.Add(TEXT("NOTE event scripts: no files beside this build (Content/Director/Events): the built-in copies play"));
 const FString Example=FPaths::ProjectContentDir()/TEXT("Director/Events/example_every_beat.json");
 FString ExampleText;
 if(FFileHelper::LoadFileToString(ExampleText,*Example))
 {
  FS47EventScript S;FString Why;
  bool bEvery=Read(ExampleText,S,Why)&&!S.bEnabled;
  for(const TCHAR* B:{TEXT("sound"),TEXT("tone"),TEXT("printer"),TEXT("light"),TEXT("tv"),TEXT("line"),TEXT("thought"),TEXT("toast"),TEXT("evidence"),TEXT("shake"),TEXT("camera_snap"),TEXT("silence"),TEXT("tube")}){ES47Beat Do=ES47Beat::Count;bEvery&=BeatFrom(B,Do)&&CountOf(S,Do)>0;}
  Check(bEvery&&S.Gates.Any(),TEXT("the example shows the beats and the gates, and is switched off"));
 }

 // ---- reading: what is not known is refused by name; the order of the clock ----
 {
  FS47EventScript S;FString Why;
  Check(!Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"explode\"}]}"),S,Why)&&Why.Contains(TEXT("explode")),TEXT("an unknown beat is refused by name"));
  Check(!Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"toast\",\"text\":\"a\",\"if\":[\"upside_down\"]}]}"),S,Why)&&Why.Contains(TEXT("upside_down")),TEXT("an unknown condition is refused by name"));
  // TRIGGERS-20261201: looked_away is a scripted event's only (no look to watch here), refused in a gate and in a beat's if and wait;
  // the other player conditions read as any other
  Check(!Read(TEXT("{\"version\":1,\"id\":\"x\",\"gates\":{\"if\":[\"looked_away\"]}}"),S,Why)&&Why.Contains(TEXT("looked_away"))
   &&!Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"toast\",\"text\":\"a\",\"if\":[\"looked_away\"]}]}"),S,Why)&&Why.Contains(TEXT("looked_away"))
   &&!Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"toast\",\"text\":\"a\",\"wait\":[{\"if\":\"looked_away\",\"s\":2}],\"max\":9}]}"),S,Why)&&Why.Contains(TEXT("looked_away"))
   &&Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":0,\"do\":\"toast\",\"text\":\"a\",\"if\":[\"lamp_off\",{\"if\":\"still_for\",\"s\":5}]}]}"),S,Why)&&S.Beats.Num()==1&&S.Beats[0].If.Num()==2&&S.Beats[0].If[1].Num==5,
   TEXT("TRIGGERS: looked_away is refused by name in an event script's gates, ifs and waits (it could never hold there); lamp_off and still_for read"));
  Check(!Read(TEXT("{\"version\":2,\"id\":\"x\"}"),S,Why)&&!Read(TEXT("not json"),S,Why)&&!Read(TEXT("{\"version\":1,\"id\":\"x\",\"gates\":{\"tier\":\"soon\"}}"),S,Why),TEXT("another version, broken text or an unknown tier is refused"));
  const bool bRead=Read(TEXT("{\"version\":1,\"id\":\"x\",\"beats\":[{\"at\":5,\"do\":\"toast\",\"text\":\"b\"},{\"at\":1,\"do\":\"toast\",\"text\":\"a\"},{\"at\":5,\"do\":\"thought\",\"text\":\"c\",\"wait\":[{\"if\":\"area\",\"is\":\"saro\"}],\"max\":9}]}"),S,Why);
  Check(bRead&&S.Beats.Num()==3&&S.Beats[0].Text==TEXT("a")&&S.Beats[1].Text==TEXT("b")&&S.Beats[2].Do==ES47Beat::Thought&&S.Beats[2].Wait.Num()==1&&S.Beats[2].Wait[0].Arg==TEXT("saro"),TEXT("beats in the order of the clock, the same second as written; a wait keeps its condition"));
 }

 // ---- the lint ----
 {
  FS47EventScript S;S.Id=TEXT("lint_test");
  FS47Beat B;B.Do=ES47Beat::Thought;B.Text=TEXT("No. Not again.");S.Beats.Add(B);
  TArray<FString> Warn;
  Check(Lint(S,&Warn).IsEmpty()&&Warn.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("F10 only"));}),TEXT("a clean script for no event is clean, and said to run from F10 only"));
  for(const TCHAR* Bad:{TEXT("They were taken."),TEXT("The radio said 1947."),TEXT("Forty seven seconds on the tape.")})
  {
   if(S47Script::No47Guard()&&!FString(Bad).Contains(TEXT("taken")))continue; // NO47-GUARD-20261127: 1947 and forty-seven pass with s47.story.No47Guard 1
   FS47EventScript T=S;T.Beats[0].Text=Bad;
   Check(Lint(T).Num()>0,FString::Printf(TEXT("refused: \"%s\""),Bad));
  }
  FS47EventScript T=S;T.Beats[0].Do=ES47Beat::Line;T.Beats[0].Who=TEXT("ghost");
  Check(Lint(T).Num()>0,TEXT("a line needs dale, voice, cb or radio"));
  T=S;T.Beats[0].Wait.Add(FS47ScriptCond());T.Beats[0].Max=0;
  Check(Lint(T).Num()>0,TEXT("a wait needs its most seconds"));
  T=S;T.Id=TEXT("array_burst");T.Beats[0].Text=TEXT("About {azimuth} degrees.");Warn.Reset();Lint(T,&Warn);
  Check(Warn.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("{azimuth}"));}),TEXT("a word the event does not give is warned about"));
 }

 // ---- the words ----
 {
  const TMap<FString,FString> W={{TEXT("az"),TEXT("120")},{TEXT("clock"),TEXT("22:40")}};
  Check(Fill(TEXT("At {clock}, about {az} degrees ({az}); {nothing}."),W)==TEXT("At 22:40, about 120 degrees (120); {nothing}."),TEXT("words filled in, an unknown one left as written"));
 }

 // ---- N1110 (pace, critic 2) ----
 {
  // the odds roll a script is asked with is seeded by the seed, the night and the script: the same every time that night is asked
  const uint32 Salt=GetTypeHash(FString(TEXT("animals_warn_birds")))^0x45565453u;
  bool bSame=true;int32 Yes=0;
  for(int32 N=1;N<=200;++N){const float A=FS47NightRhythm::Roll(47,N,Salt);bSame&=A==FS47NightRhythm::Roll(47,N,Salt);Yes+=A<.25f;}
  Check(bSame&&Yes>25&&Yes<75,TEXT("a script's odds are rolled once per night (seeded), so .25 means about a quarter of the nights"));
  for(const TCHAR* Id:{TEXT("animals_warn_birds"),TEXT("animals_warn_coyote")})
  {
   const FS47EventScript* W=Find(Id);
   Check(W&&W->Gates.DayFrom==3,FString::Printf(TEXT("%s: from the third night (N1110 pace, critic 3)"),Id));
  }
  const FS47EventScript* Nt=Find(TEXT("attention_hint_dale_neutral"));
  Check(Nt&&Nt->bEnabled&&Lint(*Nt).Num()==0,TEXT("attention_hint_dale_neutral: there, enabled and clean"));
  Check(FS47FreeformSession::LessonRecordKey(TEXT("attention_rule"))&&FS47FreeformSession::LessonRecordKey(TEXT("rule-still-held"))&&FS47FreeformSession::LessonRecordKey(TEXT("rule-pale-broken"))&&!FS47FreeformSession::LessonRecordKey(TEXT("attention_rule_still"))&&!FS47FreeformSession::LessonRecordKey(TEXT("place_windmill")),TEXT("the stare rule and the still rule's records are the lessons that pay a field record"));
 }
 // ---- the gates ----
 {
  FS47EventGates G;FString Why;
  Check(!G.Any()&&GatesHold(G,At(1,21),TEXT("saro"),.99,Why),TEXT("no gates: it always may"));
  G.DayFrom=3;G.HourFrom=22;G.HourTo=4;
  Check(!GatesHold(G,At(2,23),TEXT("saro"),0,Why)&&GatesHold(G,At(3,23),TEXT("saro"),0,Why)&&GatesHold(G,At(3,3),TEXT("saro"),0,Why)&&!GatesHold(G,At(3,21),TEXT("saro"),0,Why),TEXT("days and hours past midnight"));
  G=FS47EventGates();G.bTier=true;G.Tier=ES47Allowed::Full;
  Check(!GatesHold(G,At(5,23.5),TEXT("road"),0,Why)&&GatesHold(G,At(5,2.5),TEXT("road"),0,Why)&&GatesHold(G,At(22,1.5),TEXT("road"),0,Why),TEXT("a full tier waits for two, one in the fourth week"));
  {FS47ScriptNow Out=At(5,.5);Out.bAwayOutdoors=true;FS47ScriptNow Before=At(5,23.5);Before.bAwayOutdoors=true;
   Check(GatesHold(G,Out,TEXT("road"),0,Why)&&!GatesHold(G,At(5,.5),TEXT("road"),0,Why)&&!GatesHold(G,Before,TEXT("road"),0,Why),TEXT("DARK-OUT-20261117: out in the county a full tier from midnight in the first week, at SARO from two"));
   FS47EventGates Held=G;Held.Areas={TEXT("saro")};
   Check(!GatesHold(Held,Out,TEXT("saro"),0,Why),TEXT("DARK-OUT-20261117: a script held to SARO's area keeps SARO's tier with the player out past its ground"));}
  G.bEarly=true;
  Check(GatesHold(G,At(5,23.5),TEXT("road"),0,Why),TEXT("early, on purpose, lets it come sooner"));
  G=FS47EventGates();G.Areas={TEXT("saro")};G.Odds=.4;
  Check(GatesHold(G,At(5,23),TEXT("saro"),.39,Why)&&!GatesHold(G,At(5,23),TEXT("saro"),.4,Why)&&!GatesHold(G,At(5,23),TEXT("road"),.1,Why),TEXT("areas and odds"));
  G=FS47EventGates();FS47ScriptCond C;C.If=TEXT("outdoors");G.If.Add(C);
  Check(!GatesHold(G,At(5,23),TEXT("saro"),0,Why)&&Why.Contains(TEXT("outdoors")),TEXT("a condition holds it back, and says which"));
  G.If[0].If=TEXT("area");G.If[0].Arg=TEXT("saro");
  Check(GatesHold(G,At(5,23),TEXT("saro"),0,Why,[](const FS47ScriptCond& X){return X.Arg==TEXT("saro");})&&!GatesHold(G,At(5,23),TEXT("saro"),0,Why),TEXT("its own conditions are asked of the game, and fail without it"));
 }
 return bAll;
}
