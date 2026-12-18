#include "S47Script.h"
#include "S47ScriptPlayer.h"
#include "S47Sky.h"
#include "S47Weather.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <limits>

// DIRECTOR-TOOL-20261109: the scripted events' self-test, called from the HUD's (-S47SelfTest): the JSON both ways, the trigger,
// the night's tiers (S47NightTiers: a figure waits for two, a glimpse for midnight, sooner in the fourth week, early only when set),
// the lock against a big event, and the lint. No world: FS47ScriptNow is filled by hand (and the sky's words by FS47ScriptPlayer::SkyNow,
// which is pure).

namespace S47ScriptTestLocal
{
 FS47Script Sample()
 {
  FS47Script S;S.Id=TEXT("test_all");S.Name=TEXT("Everything once");S.bEnabled=true;S.Repeat=ES47ScriptRepeat::Nightly;
  S.Trigger.DayFrom=3;S.Trigger.DayTo=20;S.Trigger.HourFrom=23.5;S.Trigger.HourTo=4;S.Trigger.Place=TEXT("farm");S.Trigger.Radius=60;
  FS47ScriptCond C1;C1.If=TEXT("finding");C1.Arg=TEXT("cattle_ring*");
  FS47ScriptCond C2;C2.If=TEXT("case_open");C2.Num=3;
  FS47ScriptCond C3;C3.If=TEXT("weather");C3.Arg=TEXT("clear");
  FS47ScriptCond C4;C4.If=TEXT("moon_max");C4.Num=.4;
  FS47ScriptCond C5;C5.If=TEXT("outdoors");
  FS47ScriptCond C6;C6.If=TEXT("near");C6.Arg=TEXT("church");C6.Num=900;
  S.Trigger.Conds={C1,C2,C3,C4,C5,C6};
  const auto Add=[&S](ES47ScriptAct Do,double At)->FS47ScriptAction&{FS47ScriptAction A;A.Do=Do;A.At=At;return S.Actions.Add_GetRef(A);};
  FS47ScriptPoint P;P.X=120.5;P.Z=-40;P.Up=2;P.bSet=true;
  {FS47ScriptAction& A=Add(ES47ScriptAct::Sky,0);A.Kind=TEXT("triangle");A.Who=TEXT("slow");}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Sound,3);A.Text=TEXT("thudSoft");A.Who=TEXT("placed");A.Point=P;A.Gain=.8;}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Line,5);A.Who=TEXT("dale");A.Text=TEXT("You seeing that? Over.");}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Dish,6);A.Az=200;A.El=12;A.Slew=6;A.Secs=30;A.Index=4;}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Fault,8);A.Kind=TEXT("omen");A.Gain=.5;A.Secs=12;A.Point=P;}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Wait,9);A.Secs=10;A.bFlag=true;A.Point=P;}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Toast,10);A.Text=TEXT("The crickets have stopped.");A.Secs=4;}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Note,11);A.Title=TEXT("On the door");A.Text=TEXT("Back at six. D.");}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Evidence,12);A.Kind=TEXT("script_test_all");A.Text=TEXT("Lights over the farm, three, slow.");}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Look,13);A.Point=P;A.Secs=1.5;}
  {FS47ScriptAction& A=Add(ES47ScriptAct::Figure,14);A.Kind=TEXT("tall");A.Speed=.9;A.Secs=5;A.bFlag=true;A.Path={P,P};A.Path[1].X+=20;A.Path[0].Up=0;A.Path[1].Up=0;}
  return S;
 }
 FS47ScriptNow NightAt(double Hour,int32 Day=5)
 {
  FS47ScriptNow N;N.Day=Day;N.Night=Day;N.Clock=(Day-1)*86400.+Hour*3600.;
  if(Hour<8)N.Clock+=86400.; // the small hours belong to the next calendar day, still this night
  N.bHasRoad=true;N.Road=FVector2D(10,10);
  N.Weather={TEXT("clear"),TEXT("calm")};N.MoonLit=.2;
  N.HasFinding=[](const FString& Id){return Id==TEXT("cattle_ring*")||Id.StartsWith(TEXT("cattle_ring"));};
  N.CaseState=[](int32 L){return L==3?1:0;};
  N.PlaceAt=[](const FString& Id,FVector2D& At,double& R){if(Id==TEXT("farm")){At=FVector2D(0,0);R=12;return true;}if(Id==TEXT("church")){At=FVector2D(500,500);R=12;return true;}return false;};
  return N;
 }
}

bool S47Script::SelfTest(TArray<FString>& Lines)
{
 using namespace S47ScriptTestLocal;
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("scripts: ")+What);};
 {
  // REVIEW-20261113: tape seconds in player text never read 47, whatever the take or the marks; a counter shows the value before
  bool bClean=true,bNear=true;
  for(int32 I=0;I<=180;++I)
  {
   const double S=I/10.;
   for(const bool bRun:{false,true})for(const bool bPad:{false,true})for(int32 Dec=0;Dec<=2;++Dec)
   {
    const FString Shown=TapeSeconds(S+(Dec==2?.003:0.),Dec,bRun,bPad);
    bClean&=!SaysFortySeven(Shown);
    bNear&=FMath::Abs(FCString::Atod(*Shown)-S)<=(Dec==0?1.:.35);
   }
   // the lines the tape's text is made of, with two marks and a counter
   for(int32 J=0;J<=180;J+=7)
   {
    const FString Line=FString::Printf(TEXT("EXTRA TICKS %s TO %s SECONDS / MARK %s-%s s / REFERENCE %s / 8 s / Not heard yet (%s of 18 s) / %s/18"),*TapeSeconds(S),*TapeSeconds(J/10.),*TapeSeconds(S),*TapeSeconds(J/10.),*TapeSeconds(FMath::Min(S,8.),1,true),*TapeSeconds(S,1,true),*TapeSeconds(S,1,true,true));
    bClean&=!SaysFortySeven(Line);
   }
  }
  Check(bClean&&bNear&&TapeSeconds(4.7,1,true)==TEXT("4.6")&&TapeSeconds(4.8,1,true)==TEXT("4.8")&&TapeSeconds(14.7)==TEXT("14.6")&&TapeSeconds(4.66,1,true,true)==TEXT("04.6")&&TapeSeconds(9.3)==TEXT("9.3"),
   TEXT("tape seconds 0.0 to 18.0 (and every formatted tape line) never read 47; a counter shows 4.6 then 4.8; only the shown value moves (REVIEW 13 Nov)"));
 }

 // ---- the JSON both ways ----
 {
  const FS47Script S=Sample();
  const FString A=Write(S);
  FS47Script R;FString Why;
  const bool bRead=Read(A,R,Why);
  Check(bRead&&Write(R)==A,TEXT("written, read and written again: the same text"));
  Check(bRead&&R.Actions.Num()==S.Actions.Num()&&R.Trigger.Conds.Num()==6&&R.Trigger.Place==TEXT("farm")&&R.Repeat==ES47ScriptRepeat::Nightly,TEXT("every action and condition, the place and the repeat survive"));
  const FS47ScriptAction* Fig=R.Actions.FindByPredicate([](const FS47ScriptAction& X){return X.Do==ES47ScriptAct::Figure;});
  Check(Fig&&Fig->Kind==TEXT("tall")&&Fig->Path.Num()==2&&FMath::IsNearlyEqual(Fig->Path[1].X,140.5)&&Fig->bFlag,TEXT("a figure keeps its body, its path and gone-when-seen"));
  const FS47ScriptAction* Wt=R.Actions.FindByPredicate([](const FS47ScriptAction& X){return X.Do==ES47ScriptAct::Wait;});
  const FS47ScriptAction* Di=R.Actions.FindByPredicate([](const FS47ScriptAction& X){return X.Do==ES47ScriptAct::Dish;});
  Check(Di&&Di->Index==4&&FMath::IsNearlyEqual(Di->Az,200.)&&FMath::IsNearlyEqual(Di->Secs,30.),TEXT("an antenna turned on its own keeps its number, bearing and hold"));
  Check(Wt&&Wt->bFlag&&Wt->Point.bSet&&FMath::IsNearlyEqual(Wt->Point.Up,2.),TEXT("a wait until looked at keeps its point and its height"));
  FS47Script Bad;
  Check(!Read(TEXT("{\"version\":2,\"id\":\"x\"}"),Bad,Why)&&!Read(TEXT("not json"),Bad,Why),TEXT("another version or broken text is refused"));
  Check(!Read(TEXT("{\"version\":1,\"id\":\"x\",\"actions\":[{\"at\":0,\"do\":\"explode\"}]}"),Bad,Why)&&Why.Contains(TEXT("explode")),TEXT("an unknown action is refused by name"));
  Check(FMath::IsNearlyEqual(ParseHour(TEXT("23:30")),23.5)&&FMath::IsNearlyEqual(ParseHour(TEXT("2.25")),2.25)&&ParseHour(TEXT("x"))<0&&HourText(1.5)==TEXT("01:30"),TEXT("hours read as 23:30 or 2.25, and written back"));
  Check(CleanId(TEXT("Lights over the Playa!"))==TEXT("lights_over_the_playa"),TEXT("an id from a name"));
  // The example that comes with the game: there, and switched off.
  const FString Example=FPaths::ProjectContentDir()/TEXT("Director/scripted/example_lights_over_playa.json");
  FString Text;
  if(FFileHelper::LoadFileToString(Text,*Example))
  {
   FS47Script E;
   const bool bOk=Read(Text,E,Why);
   Check(bOk&&!E.bEnabled&&Lint(E).Num()==0,TEXT("the example reads, keeps to the limits, and is off"));
  }
  else Lines.Add(TEXT("NOTE scripts: the example file is not in this build (Content/Director/scripted)"));
 }

 // ---- the trigger ----
 {
  FS47Script S=Sample();
  // (a light in the sky is a glimpse at least, CRIT6-20261109: the trigger is tried on the plain hints)
  S.Actions.RemoveAll([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure||A.Do==ES47ScriptAct::Sky;});
  FS47ScriptMemory Mem;FString Why;
  Check(Ready(S,NightAt(23.75),Mem,Why),TEXT("in its hours, days, place and conditions it starts")+(Why.IsEmpty()?FString():TEXT(" (")+Why+TEXT(")")));
  Check(Ready(S,NightAt(3.5),Mem,Why),TEXT("its hours run past midnight"));
  Check(!Ready(S,NightAt(22),Mem,Why)&&Why.Contains(TEXT("hours")),TEXT("before its hours it waits"));
  Check(!Ready(S,NightAt(23.75,2),Mem,Why)&&!Ready(S,NightAt(23.75,21),Mem,Why),TEXT("outside its days it waits"));
  FS47ScriptNow Far=NightAt(23.75);Far.Road=FVector2D(200,0);
  Check(!Ready(S,Far,Mem,Why)&&Why.Contains(TEXT("place")),TEXT("away from its place it waits"));
  FS47ScriptNow In=NightAt(23.75);In.bIndoors=true;
  Check(!Ready(S,In,Mem,Why)&&Why.Contains(TEXT("outdoors")),TEXT("a condition that does not hold (outdoors) keeps it back"));
  FS47ScriptNow Moon=NightAt(23.75);Moon.MoonLit=.9;
  Check(!Ready(S,Moon,Mem,Why),TEXT("too much moon keeps it back"));
  FS47ScriptNow Closed=NightAt(23.75);Closed.CaseState=[](int32){return 2;};
  Check(!Ready(S,Closed,Mem,Why),TEXT("a closed case is not an open one"));
  FS47ScriptNow Cloud=NightAt(23.75);Cloud.Weather={TEXT("cloudy")};
  Check(!Ready(S,Cloud,Mem,Why),TEXT("the weather has to be the one asked for"));
  FS47ScriptNow NoFind=NightAt(23.75);NoFind.HasFinding=[](const FString&){return false;};
  Check(!Ready(S,NoFind,Mem,Why),TEXT("a finding it needs, missing, keeps it back"));
  // How often.
  Mem.Played(S.Id,5,NightAt(23.75).Clock);
  Check(!Ready(S,NightAt(1),Mem,Why)&&Why.Contains(TEXT("tonight")),TEXT("nightly: once a night"));
  Check(Ready(S,NightAt(23.75,6),Mem,Why),TEXT("nightly: again the next night"));
  S.Repeat=ES47ScriptRepeat::Once;
  Check(!Ready(S,NightAt(23.75,6),Mem,Why),TEXT("once: never again"));
  S.Repeat=ES47ScriptRepeat::Always;S.CooldownMin=60;
  Check(!Ready(S,NightAt(0.25),Mem,Why)&&Ready(S,NightAt(1),Mem,Why),TEXT("always: again after its cooldown"));
  S.bEnabled=false;
  Check(!Ready(S,NightAt(1),Mem,Why)&&Ready(S,NightAt(1),Mem,Why,true),TEXT("switched off it does not start, but plays as a preview"));
  S.bEnabled=true;
  FS47ScriptNow Big=NightAt(1);Big.bBigEvent=true;Big.BigWhy=TEXT("the Director's event close_pass");
  Check(!Ready(S,Big,Mem,Why)&&Why.Contains(TEXT("close_pass")),TEXT("never while another big event holds the night"));
  // The memory is saved and read back.
  FS47ScriptMemory Back;Back.Load(S47J::Read(S47J::Write(Mem.Save())));
  Check(Back.Count.FindRef(S.Id)==1&&Back.LastNight.FindRef(S.Id)==5,TEXT("what has been played is saved and read back"));
 }

 // ---- nothing alien before two ----
 {
  FS47Script S=Sample();
  S.Trigger.HourFrom=23;S.Trigger.HourTo=5;
  FS47ScriptMemory Mem;FString Why;
  Check(!Ready(S,NightAt(23.5),Mem,Why)&&Why.Contains(TEXT("02:00")),TEXT("a figure at 23:30 waits for 02:00"));
  Check(!Ready(S,NightAt(1.9),Mem,Why),TEXT("a figure at 01:54 still waits"));
  Check(Ready(S,NightAt(2.1),Mem,Why),TEXT("a figure at 02:06 plays"));
  S.Trigger.HourFrom=-1;S.Trigger.HourTo=-1;
  Check(!Ready(S,NightAt(14),Mem,Why)&&!Ready(S,NightAt(6.5),Mem,Why),TEXT("a figure with no hours of its own waits for 02:00 too, by day as well"));
  Check(Ready(S,NightAt(23.5),Mem,Why,true)&&Why.Contains(TEXT("02:00")),TEXT("a preview plays now and says that in play it would wait"));
  FS47Script NoFig=Sample();NoFig.Actions.RemoveAll([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure||A.Do==ES47ScriptAct::Sky;});
  Check(Ready(NoFig,NightAt(23.75),Mem,Why),TEXT("a sound and a voice are not held for 02:00"));
  // CRIT6-20261109: a formation in the sky with no figure is a glimpse: not before midnight.
  FS47Script Lights=Sample();Lights.Actions.RemoveAll([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure;});
  Check(Lights.Need()==ES47Allowed::Glimpse&&!Ready(Lights,NightAt(23.75),Mem,Why)&&Why.Contains(TEXT("00:00"))&&Ready(Lights,NightAt(.5),Mem,Why),TEXT("CRIT6: lights in the sky without a figure are a glimpse: they wait at 23:45 and play at 00:30"));
  TArray<FString> Warn;
  FS47Script Never=Sample();Never.Trigger.HourFrom=19;Never.Trigger.HourTo=23;
  Check(Lint(Never,&Warn).Num()==0&&Warn.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("never play"));}),TEXT("a figure whose hours never reach 02:00 gets a warning"));
 }

 // ---- the night's tiers (TIERS-20261109) ----
 {
  FS47ScriptMemory Mem;FString Why;
  FS47Script S=Sample();S.Trigger.DayTo=0;S.Trigger.HourFrom=22;S.Trigger.HourTo=5;
  Check(!Ready(S,NightAt(23+10/60.,22),Mem,Why)&&Ready(S,NightAt(1+10/60.,22),Mem,Why),TEXT("in the fourth week a full figure waits at 23:10 and plays at 01:10"));
  Check(!Ready(S,NightAt(1+10/60.,8),Mem,Why)&&Why.Contains(TEXT("02:00")),TEXT("in the second week it still waits for 02:00 at 01:10"));
  FS47Script G=S;G.Tier=ES47Allowed::Glimpse;
  Check(Lint(G).Num()==0&&!Ready(G,NightAt(23.5),Mem,Why)&&Ready(G,NightAt(.5),Mem,Why)&&!Ready(G,NightAt(22.9,22),Mem,Why)&&Ready(G,NightAt(23+10/60.,22),Mem,Why),TEXT("a glimpse: not at 23:30, at 00:30; in the fourth week from 23:00"));
  FS47Script Stays=G;for(FS47ScriptAction& A:Stays.Actions)if(A.Do==ES47ScriptAct::Figure)A.bFlag=false;
  FS47Script OnlyHint=S;OnlyHint.Tier=ES47Allowed::Hint;
  Check(Lint(Stays).Num()>0&&Lint(OnlyHint).Num()>0,TEXT("a glimpse whose figure stays is refused, and a figure is never only a hint"));
  FS47Script Early=S;Early.Trigger.HourFrom=-1;Early.Trigger.HourTo=-1;Early.bEarly=true;
  FS47Script NotEarly=Early;NotEarly.bEarly=false;
  Check(!Ready(NotEarly,NightAt(23.5),Mem,Why)&&Ready(Early,NightAt(23.5),Mem,Why)&&!Ready(Early,NightAt(14),Mem,Why),TEXT("an authored early start plays at 23:30 only when it is set, and never by day"));
  FS47Script Back;FS47Script EG=Early;EG.Tier=ES47Allowed::Glimpse;
  Check(Read(Write(EG),Back,Why)&&Back.bEarly&&Back.Tier==ES47Allowed::Glimpse&&!Write(S).Contains(TEXT("\"tier\""))&&!Write(S).Contains(TEXT("\"early\"")),TEXT("tier and early are written when set, and read back"));
  Check(!Read(Write(S).Replace(TEXT("\"id\""),TEXT("\"tier\": \"near\", \"id\"")),Back,Why),TEXT("an unknown tier is turned away"));
  // CRIT6-20261109: a tier the file sets holds for a script without a figure too, is written back, and the lint says what it does.
  FS47Script Plain=S;Plain.Actions.RemoveAll([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure||A.Do==ES47ScriptAct::Sky;});
  FS47Script Set=Plain;Set.Tier=ES47Allowed::Full;Set.bTierSet=true;
  TArray<FString> Warn;
  Check(Plain.Need()==ES47Allowed::Hint&&Ready(Plain,NightAt(23.5),Mem,Why)&&Set.Need()==ES47Allowed::Full&&!Ready(Set,NightAt(23.5),Mem,Why)&&Why.Contains(TEXT("02:00"))&&Ready(Set,NightAt(2.5),Mem,Why),TEXT("CRIT6: \"tier\": \"full\" with no figure waits for 02:00; with no tier set it is a hint at any hour"));
  Check(Read(Write(Set),Back,Why)&&Back.bTierSet&&Back.Tier==ES47Allowed::Full&&Write(Set).Contains(TEXT("\"tier\""))&&Read(Write(Plain),Back,Why)&&!Back.bTierSet,TEXT("CRIT6: a tier set on purpose is written and read back as set, even full"));
  Check(Lint(Set,&Warn).Num()==0&&Warn.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("no figure"));}),TEXT("CRIT6: the lint warns that a tier with no figure holds everything the script does"));
  FS47Script Sky=Sample();Sky.Actions.RemoveAll([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure;});
  Check(Lint(Sky,&Warn).Num()==0&&Warn.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("light in the sky"));}),TEXT("CRIT6: the lint warns that a light in the sky waits for the glimpse's hour"));
 }

 // ---- the weather and the moon in the small hours (CRIT6-20261109) ----
 {
  // 01:00 on the fourth calendar day is still the third shift day: a script reads the night's sky, as the world draws it.
  const double Clock=3*86400.+3600.;
  const FDateTime Date4(1986,4,24);
  int32 Wrong=0,OldWrong=0;
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   FS47ScriptNow N;FS47ScriptPlayer::SkyNow(Seed,Clock,3,Date4,N);
   const bool bCloudy=FMath::Clamp(FS47Sky::CloudCoverAt(3600.)+S47Weather::Now(Seed,4,3600.).CloudBias,0.,.9)>=.5;
   Wrong+=N.Weather.Contains(TEXT("cloudy"))!=bCloudy;
   OldWrong+=(S47Weather::Day(Seed,3).CloudAm>=.5f)!=bCloudy;
  }
  Check(Wrong==0&&FS47ScriptPlayer::CalendarDayOf(Clock)==4&&FS47ScriptPlayer::CalendarDayOf(3*86400.-1)==3,FString::Printf(TEXT("CRIT6: at 01:00 the cover is the night's on the calendar day, not the shift day's morning (the old reading was wrong on %d of 300 games)"),OldWrong));
  FS47ScriptNow N;FS47ScriptPlayer::SkyNow(47,Clock,3,Date4,N);
  const S47Weather::FMoon Mo=S47Weather::Moon(Date4,3600.);
  Check(FMath::IsNearlyEqual(N.MoonLit,Mo.Lit)&&N.bMoonUp==(Mo.El>0)&&N.Weather.Num()>=2,TEXT("CRIT6: the moon a script reads at 01:00 is the calendar date's, as the sky draws it"));
 }

 // ---- the lint ----
 {
  // NO47-GUARD-20261127: the 47 and 1947 lines are refused with the guard (s47.story.No47Guard 0) and pass without it (1, the default).
  const TCHAR* const Refused47[]={
   TEXT("It lasted 47 seconds."),TEXT("forty-seven seconds of nothing"),TEXT("The clock said 05:29:47."),
   TEXT("the photograph from 1947"),TEXT("back in '47")};
  bool bGuard=true,bFreed=true;FString Guarded;
  for(const TCHAR* T:Refused47){if(LintTextWith(T,true).IsEmpty()){bGuard=false;Guarded+=FString(T)+TEXT(" | ");}if(!LintTextWith(T,false).IsEmpty()){bFreed=false;Guarded+=FString(T)+TEXT(" (still refused) | ");}}
  Check(bGuard&&bFreed&&LintText(TEXT("back in '47")).IsEmpty()==No47Guard(),TEXT("NO47-GUARD: 47 and 1947 refused only with the guard on, freed by s47.story.No47Guard")+(Guarded.IsEmpty()?FString():TEXT(": ")+Guarded));
  const TCHAR* const Refused[]={
   TEXT("Meet me at C."),TEXT("Point C, east of the station"),
   TEXT("Somebody cut the cable."),TEXT("the cable was severed"),
   TEXT("Tomás is still out there"),TEXT("Tomas Vega"),
   TEXT("a third silhouette on the print"),TEXT("the third figure"),
   TEXT("the bolt at 8.15"),TEXT("eight fifteen miles out"),
   TEXT("This is how they took him."),TEXT("Reyes was taken by the light"),TEXT("they beamed him up")};
  bool bAllRefused=true;FString Missed;
  for(const TCHAR* T:Refused)if(LintTextWith(T,true).IsEmpty()||LintTextWith(T,false).IsEmpty()){bAllRefused=false;Missed+=FString(T)+TEXT(" | ");}
  Check(bAllRefused,TEXT("every spoiler is refused")+(Missed.IsEmpty()?FString():TEXT(": missed ")+Missed));
  const TCHAR* const Kept[]={
   TEXT("1420.405 MHz, 27 antennas, az 026."),TEXT("SIGNAL / 47"),TEXT("CB 19, anybody out there?"),
   TEXT("Check the S-03 cable junction."),TEXT("Somebody took the truck into town."),TEXT("It was 23:47 when the lights came."),
   TEXT("Reyes was on nights before you."),TEXT("C'mon, it's cold."),TEXT("How long it took you to get here."),TEXT("The cattle stand in a ring."),TEXT("It's 41 degrees out.")};
  bool bAllKept=true;FString Wrong;
  for(const TCHAR* T:Kept)if(!LintText(T).IsEmpty()){bAllKept=false;Wrong+=FString(T)+TEXT(" (")+LintText(T)+TEXT(") | ");}
  Check(bAllKept,TEXT("ordinary words and the canon numbers pass")+(Wrong.IsEmpty()?FString():TEXT(": refused ")+Wrong));
  FS47Script S=Sample();
  S.Actions[2].Text=TEXT("Tomás says hello.");
  FS47ScriptMemory Mem;FString Why;
  Check(Lint(S).Num()==1&&!Ready(S,NightAt(23.75),Mem,Why)&&!Ready(S,NightAt(23.75),Mem,Why,true),TEXT("a script that says a spoiler is neither played nor previewed"));
  FS47Script Empty;Empty.Id=TEXT("Bad Id");
  Check(Lint(Empty).Num()>=2,TEXT("a bad id and no actions are refused"));
 }

 // ---- the shot (SHOT-BEAT-01) ----
 {
  FS47Script One;One.Id=TEXT("test_shot");One.Name=TEXT("A shot at the array");
  FS47ScriptPoint Eye;Eye.X=36;Eye.Z=-318;Eye.Up=1.7;Eye.bSet=true;
  FS47ScriptPoint Eye2=Eye;Eye2.X=28;Eye2.Z=-332;Eye2.Up=2.5;
  FS47ScriptPoint Mark;Mark.X=18;Mark.Z=-370;Mark.Up=9;Mark.bSet=true;
  {FS47ScriptAction A;A.Do=ES47ScriptAct::Shot;A.At=10;A.Path={Eye};A.Point=Mark;A.Fov=55;A.Secs=6;A.In=.6;A.Out=.8;One.Actions.Add(A);}
  FS47Script Two=One;Two.Actions[0].Path.Add(Eye2);Two.Actions[0].Fov2=40;
  FString Why;FS47Script R1,R2;
  const FString T1=Write(One),T2=Write(Two);
  const bool bR1=Read(T1,R1,Why),bR2=Read(T2,R2,Why);
  Check(bR1&&Write(R1)==T1&&R1.Actions.Num()==1&&R1.Actions[0].Do==ES47ScriptAct::Shot&&R1.Actions[0].Path.Num()==1&&FMath::IsNearlyEqual(R1.Actions[0].Path[0].Up,1.7)
   &&R1.Actions[0].Point.bSet&&FMath::IsNearlyEqual(R1.Actions[0].Point.Up,9.)&&FMath::IsNearlyEqual(R1.Actions[0].Fov,55.)&&R1.Actions[0].Fov2==0&&FMath::IsNearlyEqual(R1.Actions[0].Secs,6.)
   &&T1.Contains(TEXT("\"eye\""))&&!T1.Contains(TEXT("eye2"))&&!T1.Contains(TEXT("fov2")),TEXT("SHOT: a shot with one eye is written, read and written again the same, without eye2 or fov2"));
  Check(bR2&&Write(R2)==T2&&R2.Actions[0].Path.Num()==2&&FMath::IsNearlyEqual(R2.Actions[0].Path[1].X,28.)&&FMath::IsNearlyEqual(R2.Actions[0].Path[1].Up,2.5)&&FMath::IsNearlyEqual(R2.Actions[0].Fov2,40.)
   &&FMath::IsNearlyEqual(R2.Actions[0].In,.6)&&FMath::IsNearlyEqual(R2.Actions[0].Out,.8),TEXT("SHOT: a shot with a second eye keeps both eyes, both lenses and its ease in and out"));
  FS47Script Dflt;
  Check(Read(TEXT("{\"version\":1,\"id\":\"x\",\"actions\":[{\"at\":0,\"do\":\"shot\",\"eye2\":{\"x\":1,\"z\":2},\"point\":{\"x\":9,\"z\":9}}]}"),Dflt,Why)&&Dflt.Actions.Num()==1&&Dflt.Actions[0].Path.IsEmpty()
   &&FMath::IsNearlyEqual(Dflt.Actions[0].Fov,60.)&&FMath::IsNearlyEqual(Dflt.Actions[0].Secs,6.)&&FMath::IsNearlyEqual(Dflt.Actions[0].In,.6)&&Lint(Dflt).Num()>0,TEXT("SHOT: the defaults, and no second eye without a first (then refused: no eye)"));
  Check(Lint(One).Num()==0&&Lint(Two).Num()==0,TEXT("SHOT: the lint takes a good shot with one eye and with two"));
  Check(FMath::IsNearlyEqual(One.Length(),10+.6+6+.8),FString::Printf(TEXT("SHOT: the script lasts until the shot has eased back (%.1f s)"),One.Length()));
  // Each rule refuses on its own.
  struct FRule{const TCHAR* What;TFunction<void(FS47ScriptAction&)> Spoil;};
  const TArray<FRule> Rules={
   {TEXT("no eye"),[](FS47ScriptAction& X){X.Path.Reset();}},
   {TEXT("three eyes"),[](FS47ScriptAction& X){const FS47ScriptPoint First=X.Path[0];X.Path.Add(First);}},
   {TEXT("no point"),[](FS47ScriptAction& X){X.Point=FS47ScriptPoint();}},
   {TEXT("held 0.5 s"),[](FS47ScriptAction& X){X.Secs=.5;}},
   {TEXT("held 31 s"),[](FS47ScriptAction& X){X.Secs=31;}},
   {TEXT("fov 15"),[](FS47ScriptAction& X){X.Fov=15;}},
   {TEXT("fov 95"),[](FS47ScriptAction& X){X.Fov=95;}},
   {TEXT("fov2 10"),[](FS47ScriptAction& X){X.Fov2=10;}},
   {TEXT("in 0.2 s"),[](FS47ScriptAction& X){X.In=.2;}},
   {TEXT("out 4 s"),[](FS47ScriptAction& X){X.Out=4;}},
   {TEXT("an eye on the point"),[](FS47ScriptAction& X){X.Path[1]=X.Point;X.Path[1].X+=.2;}},
   {TEXT("eyes 250 m apart"),[](FS47ScriptAction& X){X.Path[1].X=X.Path[0].X+250;}},
   // (DIRECTOR-MODE-01, step 3: a floor indoors may lie a little under the land's line, so "under the ground" is past ShotLeastUp)
   {TEXT("an eye under the ground"),[](FS47ScriptAction& X){X.Path[0].Up=ShotLeastUp-1;}},
   {TEXT("a point under the ground"),[](FS47ScriptAction& X){X.Point.Up=ShotLeastUp-.5;}},
   {TEXT("a room the game lacks"),[](FS47ScriptAction& X){X.Room=TEXT("room9");}},
   {TEXT("a point 301 m up"),[](FS47ScriptAction& X){X.Point.Up=301;}}};
  FString Let;
  for(const FRule& Rule:Rules){FS47Script B=Two;Rule.Spoil(B.Actions[0]);if(Lint(B).Num()==0)Let+=FString(Rule.What)+TEXT(" | ");}
  Check(Let.IsEmpty(),TEXT("SHOT: the lint refuses each rule on its own")+(Let.IsEmpty()?FString():TEXT(": let through ")+Let));
  // An older file, without a shot: read and written as before, nothing of the shot's in it.
  const FString Old=TEXT("{\"version\":1,\"id\":\"old\",\"name\":\"old\",\"enabled\":false,\"repeat\":\"once\",\"trigger\":{},\"actions\":[{\"at\":0,\"do\":\"look\",\"secs\":1.5,\"point\":{\"x\":4,\"z\":5}},{\"at\":2,\"do\":\"toast\",\"text\":\"Wind.\",\"secs\":4}]}");
  FS47Script O1,O2;
  const bool bOld=Read(Old,O1,Why)&&Read(Write(O1),O2,Why);
  const FString W1=Write(O1);
  Check(bOld&&Write(O2)==W1&&!W1.Contains(TEXT("\"fov\""))&&!W1.Contains(TEXT("\"eye\""))&&!W1.Contains(TEXT("\"in\""))&&!W1.Contains(TEXT("\"out\""))&&!Write(Sample()).Contains(TEXT("\"fov\""))
   &&O1.Actions.Num()==2&&FMath::IsNearlyEqual(O1.Actions[0].Secs,1.5)&&FMath::IsNearlyEqual(O1.Length(),6.),TEXT("SHOT: an older file without a shot reads and writes as before, with nothing of the shot's in it"));
  // DIRECTOR-MODE-01, step 3: a shot in room 6 (its own area, not on the land) keeps its room through the file; one on the land
  // writes none; the script then starts only while the player is in that room, and a preview elsewhere says its shots are left out.
  {
   FS47Script InRoom=One;InRoom.Id=TEXT("test_room");InRoom.bEnabled=true;InRoom.Actions[0].Room=TEXT("room6");
   FS47Script R3;
   const FString T3=Write(InRoom);
   const bool bR3=Read(T3,R3,Why);
   Check(bR3&&Write(R3)==T3&&R3.Actions[0].Room==TEXT("room6")&&ShotRoom(R3)==TEXT("room6")&&T3.Contains(TEXT("\"room\""))&&!T1.Contains(TEXT("\"room\""))&&ShotRoom(One).IsEmpty()&&Lint(InRoom).Num()==0,
    TEXT("DIRECTOR-5: a shot in room 6 keeps its room through the file; a shot on the land writes none"));
   FS47ScriptMemory Mem;
   FS47ScriptNow Land=NightAt(23.75);Land.bHasRoad=false;
   FS47ScriptNow Room6=Land;Room6.Room=TEXT("room6");
   const bool bWaits=!Ready(InRoom,Land,Mem,Why)&&Why.Contains(TEXT("room6"));
   const bool bStarts=Ready(InRoom,Room6,Mem,Why);
   const bool bPreview=Ready(InRoom,Land,Mem,Why,true)&&Why.Contains(TEXT("left out"));
   FS47Script OnLand=One;OnLand.Id=TEXT("test_land");OnLand.bEnabled=true;
   Check(bWaits&&bStarts&&bPreview&&Ready(OnLand,Land,Mem,Why)&&Ready(OnLand,Room6,Mem,Why),TEXT("DIRECTOR-5: a script with its shots in room 6 starts only there (a preview elsewhere says they are left out); one on the land is not held by it"));
   TArray<FString> Warn;
   FS47Script Where=InRoom;Where.Trigger.Place=TEXT("farm");
   Check(Lint(Where,&Warn).Num()==0&&Warn.ContainsByPredicate([](const FString& W){return W.Contains(TEXT("never play"));}),TEXT("DIRECTOR-5: shots in room 6 with a trigger on the land get the warning that it will never play"));
  }
  // The example that comes with the game: there, and switched off.
  const FString Example=FPaths::ProjectContentDir()/TEXT("Director/scripted/example_shot_array.json");
  FString Text;
  if(FFileHelper::LoadFileToString(Text,*Example))
  {
   FS47Script E;
   const bool bOk=Read(Text,E,Why);
   Check(bOk&&!E.bEnabled&&Lint(E).Num()==0&&E.Actions.ContainsByPredicate([](const FS47ScriptAction& X){return X.Do==ES47ScriptAct::Shot&&X.Path.Num()==2;}),TEXT("SHOT: the shot example reads, keeps to the limits, has a moving shot, and is off"));
  }
  else Lines.Add(TEXT("NOTE scripts: the shot example is not in this build (Content/Director/scripted)"));
 }

 // ---- the trigger volumes (DIRECTOR-MODE-01, slice 3) ----
 {
  FString Why;
  FS47ScriptMemory Mem;
  // A hint (no figure, no sky) at a point of its own at 0, 0; NightAt has the player at 10, 10 and every other test holding.
  const auto Vol=[]()
  {
   FS47Script S;S.Id=TEXT("test_volume");S.Name=TEXT("A volume");S.bEnabled=true;
   S.Trigger.Point.bSet=true;
   FS47ScriptAction A;A.Do=ES47ScriptAct::Toast;A.At=0;A.Text=TEXT("The wind drops.");A.Secs=3;S.Actions.Add(A);
   return S;
  };
  const TCHAR* const NewKeys[]={TEXT("\"shape\""),TEXT("\"half\""),TEXT("\"yaw\""),TEXT("\"height\""),TEXT("\"mode\""),TEXT("\"degrees\""),TEXT("\"range\""),TEXT("\"dwell\"")};
  const auto NoNewKeys=[&NewKeys](const FString& Text){for(const TCHAR* K:NewKeys)if(Text.Contains(K))return false;return true;};
  // An older file with a point and a radius: read as the plain circle entered at once, written back without a new field, and it
  // starts where it started and waits where it waited.
  const FString Old=TEXT("{\"version\":1,\"id\":\"old_point\",\"name\":\"old\",\"enabled\":true,\"repeat\":\"once\",\"trigger\":{\"point\":{\"x\":0,\"z\":0},\"radius\":40},\"actions\":[{\"at\":0,\"do\":\"toast\",\"text\":\"Wind.\",\"secs\":4}]}");
  FS47Script O1,O2;
  const bool bOld=Read(Old,O1,Why)&&Read(Write(O1),O2,Why);
  const FS47ScriptTrigger& OT=O1.Trigger;
  FS47ScriptNow Near=NightAt(23.75),Far=NightAt(23.75);Far.Road=FVector2D(41,0);
  Check(bOld&&Write(O2)==Write(O1)&&NoNewKeys(Write(O1))&&NoNewKeys(Write(Sample()))&&!OT.HasVolume()&&OT.Shape==ES47ScriptShape::Circle&&OT.Mode==ES47ScriptMode::Enter&&OT.Height==0&&OT.Dwell==0
   &&Ready(O1,Near,Mem,Why)&&!Ready(O1,Far,Mem,Why)&&Why.Contains(TEXT("place")),TEXT("DIRECTOR-3: an older file reads as the plain circle, writes back without a new field, and starts and waits as before"));
  // Every new field, written and read back.
  const FString New=TEXT("{\"version\":1,\"id\":\"new_box\",\"trigger\":{\"point\":{\"x\":3,\"z\":4},\"radius\":40,\"shape\":\"box\",\"half\":[4,2],\"yaw\":0.5,\"height\":3,\"mode\":\"look\",\"degrees\":12,\"range\":60,\"dwell\":2},\"actions\":[{\"at\":0,\"do\":\"toast\",\"text\":\"Wind.\",\"secs\":4}]}");
  FS47Script N1,N2;
  const bool bNew=Read(New,N1,Why)&&Read(Write(N1),N2,Why);
  const FS47ScriptTrigger& NT=N1.Trigger;
  Check(bNew&&Write(N2)==Write(N1)&&NT.Shape==ES47ScriptShape::Box&&NT.HalfX==4&&NT.HalfZ==2&&NT.Yaw==.5&&NT.Height==3&&NT.Mode==ES47ScriptMode::Look&&NT.Degrees==12&&NT.LookRange==60&&NT.Dwell==2&&NT.HasVolume()&&Lint(N1).Num()==0,
   TEXT("DIRECTOR-3: shape, half, yaw, height, mode, degrees, range and dwell are written and read back"));
  FS47Script Junk;
  Check(!Read(New.Replace(TEXT("\"box\""),TEXT("\"sphere\"")),Junk,Why)&&!Read(New.Replace(TEXT("\"look\""),TEXT("\"stare\"")),Junk,Why),TEXT("DIRECTOR-3: an unknown shape or mode is turned away"));
  // The circle's edge.
  {
   FS47ScriptTrigger T;T.Point.bSet=true;T.Radius=40;
   FS47ScriptPoint On;On.X=40;On.bSet=true;FS47ScriptPoint Off=On;Off.X=40.01;FS47ScriptPoint High=On;High.Up=500;
   Check(Inside(T,On)&&!Inside(T,Off)&&Inside(T,High),TEXT("DIRECTOR-3: a circle holds its edge at Radius, not a centimetre past it, at any height"));
  }
  // The turned box: long along x unturned, along z turned a quarter.
  {
   FS47ScriptTrigger T;T.Point.bSet=true;T.Shape=ES47ScriptShape::Box;T.HalfX=10;T.HalfZ=1;
   FS47ScriptTrigger Turned=T;Turned.Yaw=UE_HALF_PI;
   FS47ScriptPoint South;South.Z=8;South.bSet=true;FS47ScriptPoint East;East.X=8;East.bSet=true;
   Check(Inside(Turned,South)&&!Inside(T,South)&&Inside(T,East)&&!Inside(Turned,East),TEXT("DIRECTOR-3: a box turned by its yaw holds what the unturned one does not, and the reverse"));
   FS47ScriptTrigger Off=Turned;Off.Point.X=100;Off.Point.Z=50;FS47ScriptPoint Moved=South;Moved.X+=100;Moved.Z+=50;
   Check(Inside(Off,Moved)&&!Inside(Off,South),TEXT("DIRECTOR-3: the box is around its own point"));
  }
  // The height band.
  {
   FS47ScriptTrigger T;T.Point.bSet=true;T.Point.Up=2;T.Height=3;T.Radius=10;
   FS47ScriptPoint P;P.bSet=true;
   P.Up=3;const bool bIn=Inside(T,P);P.Up=6;const bool bOver=Inside(T,P);P.Up=1;const bool bUnder=Inside(T,P);
   T.Height=0;P.Up=100;const bool bAny=Inside(T,P);
   Check(bIn&&!bOver&&!bUnder&&bAny,TEXT("DIRECTOR-3: with a height the player's height over the ground is within [up, up+height]; with none, any height"));
  }
  // Look: only when looked at, and only within its range.
  {
   FS47Script S=Vol();S.Trigger.Mode=ES47ScriptMode::Look;
   FS47ScriptNow N=NightAt(23.75);
   const bool bNotLooked=!Ready(S,N,Mem,Why)&&Why.Contains(TEXT("looked"));
   N.bLooking=true;const bool bLooked=Ready(S,N,Mem,Why);
   N.Road=FVector2D(100,0);const bool bTooFar=!Ready(S,N,Mem,Why)&&Why.Contains(TEXT("far"));
   N.Road=FVector2D(500,0);S.Trigger.LookRange=400;const bool bFar=!Ready(S,N,Mem,Why);
   Check(bNotLooked&&bLooked&&bTooFar&&bFar,TEXT("DIRECTOR-3: a look trigger starts only when it is looked at, and only from within its range"));
  }
  // Leave: only after having been inside, and only once out.
  {
   FS47Script S=Vol();S.Trigger.Mode=ES47ScriptMode::Leave;S.Trigger.Shape=ES47ScriptShape::Box;S.Trigger.HalfX=5;S.Trigger.HalfZ=5;
   FS47ScriptNow N=NightAt(23.75); // at 10, 10: outside
   const bool bNever=!Ready(S,N,Mem,Why);
   N.bWasInside=true;const bool bLeft=Ready(S,N,Mem,Why);
   N.Road=FVector2D(1,1);const bool bStill=!Ready(S,N,Mem,Why)&&Why.Contains(TEXT("still"));
   Check(bNever&&bLeft&&bStill&&!InVolume(S.Trigger,NightAt(23.75))&&InVolume(S.Trigger,N),TEXT("DIRECTOR-3: a leave trigger starts only once the player is out after having been inside"));
  }
  // Dwell: the test has to have held the time.
  {
   FS47Script S=Vol();S.Trigger.Dwell=2;
   FS47ScriptNow N=NightAt(23.75);
   N.Held=1;const bool bShort=!Ready(S,N,Mem,Why)&&Why.Contains(TEXT("held"));
   N.Held=2;const bool bLong=Ready(S,N,Mem,Why);
   N.Road=FVector2D(100,0);const bool bOut=!Ready(S,N,Mem,Why);
   Check(bShort&&bLong&&bOut&&ModeHolds(S.Trigger,NightAt(23.75))&&S.Trigger.HasVolume(),TEXT("DIRECTOR-3: a dwell starts only once its test has held that long"));
  }
  // The lint, each rule on its own.
  {
   FS47Script Good=Vol();Good.Trigger.Shape=ES47ScriptShape::Box;Good.Trigger.Mode=ES47ScriptMode::Look;Good.Trigger.Height=4;Good.Trigger.Dwell=1;Good.Trigger.Yaw=.3;
   FS47ScriptCond Flag;Flag.If=TEXT("story_flag");Flag.Arg=TEXT("met_dale");Good.Trigger.Conds.Add(Flag);
   struct FRule{const TCHAR* What;TFunction<void(FS47ScriptTrigger&)> Spoil;};
   const TArray<FRule> Rules={
    {TEXT("half x 0.4"),[](FS47ScriptTrigger& T){T.HalfX=.4;}},
    {TEXT("half z 501"),[](FS47ScriptTrigger& T){T.HalfZ=501;}},
    {TEXT("yaw not a number"),[](FS47ScriptTrigger& T){T.Yaw=std::numeric_limits<double>::quiet_NaN();}},
    {TEXT("yaw infinite"),[](FS47ScriptTrigger& T){T.Yaw=std::numeric_limits<double>::infinity();}},
    {TEXT("height -1"),[](FS47ScriptTrigger& T){T.Height=-1;}},
    {TEXT("height 301"),[](FS47ScriptTrigger& T){T.Height=301;}},
    {TEXT("degrees 0.5"),[](FS47ScriptTrigger& T){T.Degrees=.5;}},
    {TEXT("degrees 61"),[](FS47ScriptTrigger& T){T.Degrees=61;}},
    {TEXT("range 0.5"),[](FS47ScriptTrigger& T){T.LookRange=.5;}},
    {TEXT("range 401"),[](FS47ScriptTrigger& T){T.LookRange=401;}},
    {TEXT("dwell -1"),[](FS47ScriptTrigger& T){T.Dwell=-1;}},
    {TEXT("dwell 601"),[](FS47ScriptTrigger& T){T.Dwell=601;}},
    {TEXT("a box with no point"),[](FS47ScriptTrigger& T){T.Mode=ES47ScriptMode::Enter;T.Point=FS47ScriptPoint();T.Place=TEXT("farm");}},
    {TEXT("a look with no point"),[](FS47ScriptTrigger& T){T.Shape=ES47ScriptShape::Circle;T.Point=FS47ScriptPoint();T.Place=TEXT("farm");}},
    {TEXT("a leave at a place"),[](FS47ScriptTrigger& T){T.Shape=ES47ScriptShape::Circle;T.Mode=ES47ScriptMode::Leave;T.Place=TEXT("farm");}},
    {TEXT("a story flag with no id"),[](FS47ScriptTrigger& T){T.Conds[0].Arg.Reset();}},
    {TEXT("a story flag that is not an id"),[](FS47ScriptTrigger& T){T.Conds[0].Arg=TEXT("Met Dale!");}},
    {TEXT("no_story_flag with no id"),[](FS47ScriptTrigger& T){T.Conds[0].If=TEXT("no_story_flag");T.Conds[0].Arg.Reset();}}};
   FString Let;
   for(const FRule& Rule:Rules){FS47Script B=Good;Rule.Spoil(B.Trigger);if(Lint(B).Num()==0)Let+=FString(Rule.What)+TEXT(" | ");}
   Check(Lint(Good).Num()==0&&Let.IsEmpty(),TEXT("DIRECTOR-3: the lint takes a good volume and refuses each rule on its own")+(Lint(Good).Num()?TEXT(": the good one is refused: ")+Lint(Good)[0]:FString())+(Let.IsEmpty()?FString():TEXT(": let through ")+Let));
  }
  // The story's flags.
  {
   FS47ScriptCond Has;Has.If=TEXT("story_flag");Has.Arg=TEXT("met_dale");
   FS47ScriptCond Not=Has;Not.If=TEXT("no_story_flag");
   FS47ScriptNow NoDirector=NightAt(23.75);
   FS47ScriptNow Set=NightAt(23.75);Set.HasStoryFlag=[](const FString& F){return F==TEXT("met_dale");};
   FS47ScriptNow Other=NightAt(23.75);Other.HasStoryFlag=[](const FString& F){return F==TEXT("other_flag");};
   Check(CondKinds().Contains(TEXT("story_flag"))&&CondKinds().Contains(TEXT("no_story_flag"))&&!CondHolds(Has,NoDirector)&&CondHolds(Not,NoDirector)&&CondHolds(Has,Set)&&!CondHolds(Not,Set)&&!CondHolds(Has,Other)&&CondHolds(Not,Other),
    TEXT("DIRECTOR-3: story_flag holds only with the flag set, no_story_flag only without; with no Story night's director no flag is set"));
   FS47Script S=Vol();S.Trigger.Conds={Has};
   FS47Script R;
   const FString Text=Write(S);
   Check(Text.Contains(TEXT("\"flag\": \"met_dale\""))||Text.Contains(TEXT("\"flag\":\"met_dale\"")),TEXT("DIRECTOR-3: a story flag is written as flag"));
   Check(Read(Text,R,Why)&&R.Trigger.Conds.Num()==1&&R.Trigger.Conds[0].Arg==TEXT("met_dale")&&Ready(R,Set,Mem,Why)&&!Ready(R,NoDirector,Mem,Why),TEXT("DIRECTOR-3: a story flag reads back and holds a script back until it is set"));
  }
  // TRIGGERS-20261201 (slice 5, s47.tension.Triggers): the six conditions at the player, as the player fills them (bTriggers on), and
  // never with the switch off (bTriggers false: a script that asks for one waits, as for an unknown condition before)
  {
   const auto Cond=[](const TCHAR* If,const TCHAR* Arg,double Num){FS47ScriptCond Cn;Cn.If=If;Cn.Arg=Arg;Cn.Num=Num;return Cn;};
   FS47ScriptNow On=NightAt(23.75);On.bTriggers=true;
   FS47ScriptNow Off=NightAt(23.75);
   bool bKnown=true;for(const FString& K:S47Tension::TriggerConds())bKnown&=CondKinds().Contains(K);
   On.bLampOn=true;
   const bool bLampOn=CondHolds(Cond(TEXT("lamp_on"),TEXT(""),0),On)&&!CondHolds(Cond(TEXT("lamp_off"),TEXT(""),0),On);
   On.bLampOn=false;
   const bool bLampOff=CondHolds(Cond(TEXT("lamp_off"),TEXT(""),0),On)&&!CondHolds(Cond(TEXT("lamp_on"),TEXT(""),0),On)&&!CondHolds(Cond(TEXT("lamp_off"),TEXT(""),0),Off);
   On.bEngineOn=true;
   const bool bEngine=!CondHolds(Cond(TEXT("engine_off"),TEXT(""),0),On);
   On.bEngineOn=false;
   const bool bEngineOff=CondHolds(Cond(TEXT("engine_off"),TEXT(""),0),On)&&!CondHolds(Cond(TEXT("engine_off"),TEXT(""),0),Off);
   On.StillFor=9;
   const bool bStillShort=!CondHolds(Cond(TEXT("still_for"),TEXT(""),10),On);
   On.StillFor=10;
   const bool bStill=CondHolds(Cond(TEXT("still_for"),TEXT(""),10),On);
   On.DoorShut=[](const FString& D){return D==TEXT("doorSouth");};On.bIndoors=true;
   const bool bDoor=CondHolds(Cond(TEXT("door_shut_behind"),TEXT("doorSouth"),0),On)&&!CondHolds(Cond(TEXT("door_shut_behind"),TEXT("doorNorth"),0),On);
   On.bIndoors=false;
   const bool bDoorOut=!CondHolds(Cond(TEXT("door_shut_behind"),TEXT("doorSouth"),0),On);
   On.LookAway.Step(true,1.2);On.LookAway.Step(false,2.5);
   const bool bAway=CondHolds(Cond(TEXT("looked_away"),TEXT(""),0),On)&&!CondHolds(Cond(TEXT("looked_away"),TEXT(""),5),On);
   Off.LookAway=On.LookAway;
   const bool bAwayOff=!CondHolds(Cond(TEXT("looked_away"),TEXT(""),0),Off);
   Check(bKnown&&bLampOn&&bLampOff&&bEngine&&bEngineOff&&bStillShort&&bStill&&bDoor&&bDoorOut&&bAway&&bAwayOff,
    TEXT("TRIGGERS: lamp_on, lamp_off, engine_off, still_for, door_shut_behind and looked_away hold as the player is, and never with s47.tension.Triggers 0"));
   FS47Script S=Vol();S.Id=TEXT("test_triggers");S.Trigger.Conds={Cond(TEXT("lamp_off"),TEXT(""),0),Cond(TEXT("still_for"),TEXT(""),5)};
   FS47ScriptNow N=NightAt(23.75);N.bTriggers=true;N.bLampOn=true;N.StillFor=6;
   const bool bWaits=!Ready(S,N,Mem,Why)&&Why==TEXT("condition lamp_off");
   N.bLampOn=false;
   const bool bGoes=Ready(S,N,Mem,Why);
   N.bTriggers=false;
   const bool bOffWaits=!Ready(S,N,Mem,Why);
   FS47Script R;
   const bool bBack=Read(Write(S),R,Why)&&R.Trigger.Conds.Num()==2&&R.Trigger.Conds[1].If==TEXT("still_for")&&R.Trigger.Conds[1].Num==5&&!R.Trigger.Watches();
   S.Trigger.Conds={Cond(TEXT("door_shut_behind"),TEXT(""),0)};
   const bool bNoDoor=Lint(S).Num()==1;
   S.Trigger.Conds={Cond(TEXT("still_for"),TEXT(""),0)};
   const bool bNoSecs=Lint(S).Num()==1;
   S.Trigger.Conds={Cond(TEXT("looked_away"),TEXT("church"),3)};
   FS47Script R2;
   const bool bWatched=S.Trigger.Watches()&&!S.Trigger.HasVolume()&&Lint(S).Num()==0&&Read(Write(S),R2,Why)&&R2.Trigger.Conds.Num()==1&&R2.Trigger.Conds[0].Arg==TEXT("church")&&R2.Trigger.Conds[0].Num==3;
   Check(bWaits&&bGoes&&bOffWaits&&bBack&&bNoDoor&&bNoSecs&&bWatched,
    TEXT("TRIGGERS: a script waits for the player's lamp and stillness (and never with the switch off), reads back, a door needs its id and still_for its seconds, a looked_away is watched as a volume is"));
  }
  // The outline: closed, the points asked for, every one on the boundary.
  {
   FS47ScriptTrigger C;C.Point.X=5;C.Point.Z=-3;C.Point.Up=2;C.Point.bSet=true;C.Radius=40;
   const TArray<FS47ScriptPoint> Ring=Outline(C,24);
   bool bOnRing=Ring.Num()==24;
   for(const FS47ScriptPoint& P:Ring)bOnRing&=FMath::IsNearlyEqual(FVector2D::Distance(P.Road(),C.Point.Road()),40.,1e-6)&&P.Up==2&&P.bSet;
   const bool bRingClosed=Ring.Num()>1&&Ring[0].X==Ring.Last().X&&Ring[0].Z==Ring.Last().Z;
   Check(bOnRing&&bRingClosed,TEXT("DIRECTOR-3: a circle's outline is closed, has the points asked for and every one at Radius"));
   FS47ScriptTrigger B=C;B.Shape=ES47ScriptShape::Box;B.HalfX=4;B.HalfZ=2;B.Yaw=.5;
   bool bOnEdges=true;
   for(const int32 Segs:{24,9,5})
   {
    const TArray<FS47ScriptPoint> Box=Outline(B,Segs);
    bOnEdges&=Box.Num()==Segs&&Box[0].X==Box.Last().X&&Box[0].Z==Box.Last().Z;
    const double Co=FMath::Cos(B.Yaw),Si=FMath::Sin(B.Yaw);
    for(const FS47ScriptPoint& P:Box)
    {
     const FVector2D D=P.Road()-B.Point.Road();
     const double LX=D.X*Co+D.Y*Si,LZ=-D.X*Si+D.Y*Co;
     const bool bOnX=FMath::IsNearlyEqual(FMath::Abs(LX),4.,1e-6)&&FMath::Abs(LZ)<=2+1e-6;
     const bool bOnZ=FMath::IsNearlyEqual(FMath::Abs(LZ),2.,1e-6)&&FMath::Abs(LX)<=4+1e-6;
     bOnEdges&=bOnX||bOnZ;
    }
   }
   Check(bOnEdges,TEXT("DIRECTOR-3: a turned box's outline is closed, has the points asked for (24, 9, 5) and every one on an edge"));
  }
 }
 // DIRECTOR-MODE-01, step 4 (Tom 11 November: "tidslinje med alle steg"): every step on one timeline as the player plays it.
 {
  FS47Script T;T.Id=TEXT("test_timeline");T.Name=TEXT("Timeline");
  const auto Add=[&T](ES47ScriptAct Do,double At)->FS47ScriptAction&{FS47ScriptAction A;A.Do=Do;A.At=At;return T.Actions.Add_GetRef(A);};
  FS47ScriptPoint Eye;Eye.X=10;Eye.Z=10;Eye.Up=1.7;Eye.bSet=true;
  FS47ScriptPoint Far=Eye;Far.X=20;Far.Up=0;
  FS47ScriptPoint Near=Eye;Near.Up=0;
  {FS47ScriptAction& A=Add(ES47ScriptAct::Toast,3);A.Text=TEXT("Wind.");A.Secs=4;}                          // 0: plays 8 to 12
  {FS47ScriptAction& A=Add(ES47ScriptAct::Wait,2);A.Secs=5;}                                                // 1: holds 2 to 7
  {FS47ScriptAction& A=Add(ES47ScriptAct::Sound,0);A.Text=TEXT("thudSoft");A.Who=TEXT("here");}             // 2: at 0
  {FS47ScriptAction& A=Add(ES47ScriptAct::Shot,2);A.Path={Eye};A.Point=Far;A.Secs=6;A.In=.6;A.Out=.8;}      // 3: after the wait, 7 to 14.4
  {FS47ScriptAction& A=Add(ES47ScriptAct::Shot,4);A.Path={Eye};A.Point=Far;A.Secs=6;A.In=.6;A.Out=.8;}      // 4: 9, while 3 is on
  {FS47ScriptAction& A=Add(ES47ScriptAct::Figure,1);A.Kind=TEXT("pale");A.Path={Near,Far};A.Speed=1;A.Secs=6;} // 5: walks 10 m, stands 6: 1 to 17
  {FS47ScriptAction& A=Add(ES47ScriptAct::Figure,10);A.Kind=TEXT("pale");A.Path={Near};A.Secs=2;}           // 6: 15, while 5 is out
  {FS47ScriptAction& A=Add(ES47ScriptAct::Shot,0);A.Secs=6;A.In=.6;A.Out=.8;}                               // 7: no eye, skipped in play
  FS47ScriptTimeline L;
  S47Script::Timeline(T,L);
  const auto Of=[&L](int32 Action)->const FS47ScriptSpan*{return L.Spans.FindByPredicate([Action](const FS47ScriptSpan& X){return X.Action==Action;});};
  TArray<int32> Played;for(const FS47ScriptSpan& S:L.Spans)Played.Add(S.Action);
  Check(Played==TArray<int32>({2,7,5,1,3,0,4,6})&&!L.bInOrder,TEXT("DIRECTOR-6: the timeline plays in the order of At, the same At keeping the order written, and says the rows are not in that order"));
  const auto Near2=[](double A,double B){return FMath::IsNearlyEqual(A,B,1e-9);};
  const FS47ScriptSpan* S0=Of(0);const FS47ScriptSpan* S1=Of(1);const FS47ScriptSpan* S3=Of(3);const FS47ScriptSpan* S5=Of(5);
  Check(S0&&S1&&S3&&S5&&Near2(S1->Start,2)&&Near2(S1->End,7)&&Near2(S3->Start,7)&&Near2(S3->End,14.4)&&Near2(S0->Start,8)&&Near2(S0->End,12)&&Near2(S0->Waited,5)&&Near2(S5->Start,1)&&Near2(S5->End,17)&&Near2(L.End,17),
   TEXT("DIRECTOR-6: a wait holds what comes after it (8 s for a toast written at 3 behind a 5 s wait), while a figure already out walks on (1 to 17 s)"));
  const FS47ScriptSpan* S2=Of(2);const FS47ScriptSpan* S4=Of(4);const FS47ScriptSpan* S6=Of(6);const FS47ScriptSpan* S7=Of(7);
  const bool bAllEight=S0&&S1&&S2&&S3&&S4&&S5&&S6&&S7;
  Check(bAllEight&&S4->Clash==3&&S6->Clash==5&&S7->Clash==INDEX_NONE&&S3->Clash==INDEX_NONE&&L.Clashes==2,
   TEXT("DIRECTOR-6: a shot while another is on, and the pale body while it is out, are the steps the game refuses; a shot with no eye takes no room"));
  Check(L.Rows==TArray<ES47ScriptAct>({ES47ScriptAct::Shot,ES47ScriptAct::Shot,ES47ScriptAct::Figure,ES47ScriptAct::Figure,ES47ScriptAct::Sound,ES47ScriptAct::Toast,ES47ScriptAct::Wait})
   &&bAllEight&&S7->Row==0&&S3->Row==1&&S4->Row==0&&S5->Row==2&&S6->Row==3&&S2->Row==4&&S0->Row==5&&S1->Row==6,
   TEXT("DIRECTOR-6: a row for each kind it has, the shots on top and the waits last, and more rows where steps of a kind overlap"));
  Check(Near2(T.Length(),22)&&Near2(S47Script::OnFor(T.Actions[3]),7.4)&&Near2(S47Script::OnFor(T.Actions[5]),16)&&Near2(S47Script::OnFor(T.Actions[2]),0),
   TEXT("DIRECTOR-6: Length is as it was (the last At and what it holds, then every wait: 22 s), each step's own time shared with the timeline"));
  Check(Near2(AtForStart(T,0,20),15)&&Near2(AtForStart(T,0,1),1)&&Near2(AtForStart(T,0,3),1.9)&&Near2(AtForStart(T,0,6.5),2.1)&&Near2(AtForStart(T,1,4),4)&&Near2(AtForStart(T,0,-3),0)&&AtForStart(T,99,5)==0,
   TEXT("DIRECTOR-6: dragged to a moment of the run, a step gets the At that starts it there: the waits before it taken off, inside a wait to its nearer side"));
  Check(Near2(TickEvery(17),2)&&Near2(TickEvery(3),.5)&&Near2(TickEvery(95),10)&&Near2(TickEvery(0),.5)&&Near2(TickEvery(4000),600),TEXT("DIRECTOR-6: the ruler's step gives at most ten marks"));
  // The sample, written in the order it plays: its wait until looked at holds at most its seconds.
  FS47ScriptTimeline LS;
  S47Script::Timeline(Sample(),LS);
  const FS47ScriptSpan* W=LS.Spans.FindByPredicate([](const FS47ScriptSpan& X){return X.Do==ES47ScriptAct::Wait;});
  const FS47ScriptSpan* After=LS.Spans.FindByPredicate([](const FS47ScriptSpan& X){return X.Do==ES47ScriptAct::Toast;});
  Check(LS.bInOrder&&LS.Clashes==0&&W&&W->bUpTo&&Near2(W->End-W->Start,10)&&After&&Near2(After->Start,20)&&Near2(After->Waited,10),
   TEXT("DIRECTOR-6: a script written in order reads in order; a wait until looked at is drawn at its most, and what follows waits behind it"));
  // Filled again into the same timeline: nothing of the one before is left.
  S47Script::Timeline(T,LS);
  Check(LS.Spans.Num()==T.Actions.Num()&&LS.Rows.Num()==7&&!LS.bInOrder&&LS.Clashes==2,TEXT("DIRECTOR-6: a timeline filled again has nothing of the one before"));
  // DIRECTOR-MODE-01, step 5: this script, unsorted, played from 10 s: what is joined is named by its own rows
  FS47ScriptCue Q;
  S47Script::CueAt(T,10,Q);
  TArray<int32> Joined;for(const FS47ScriptCue::FJoin& J:Q.Join)Joined.Add(J.Action);
  Check(Joined==TArray<int32>({5,3,0,4})&&Q.Next==7&&Near2(Q.T,5)&&Near2(Q.Waited,5)&&Q.Wait==INDEX_NONE,
   TEXT("DIRECTOR-7: played from a moment, what is under way is named by its own row (written out of order), the next step by its place in playing order"));
 }
 // DIRECTOR-MODE-01, step 5 (Tom 11 November: "spill av fra valgt punkt, pause og tilbake"): a preview played from a moment, as the
 // script player puts it there (S47Script::CueAt), and a figure part way along its path (S47Script::FigureAt).
 {
  FS47Script C;C.Id=TEXT("test_cue");C.Name=TEXT("From a moment");
  const auto Add=[&C](ES47ScriptAct Do,double At)->FS47ScriptAction&{FS47ScriptAction A;A.Do=Do;A.At=At;return C.Actions.Add_GetRef(A);};
  const auto Pt=[](double X,double Z,double Up){FS47ScriptPoint P;P.X=X;P.Z=Z;P.Up=Up;P.bSet=true;return P;};
  const FS47ScriptPoint Near=Pt(10,10,0),Far=Pt(20,10,2),Eye=Pt(10,10,1.7);
  {FS47ScriptAction& A=Add(ES47ScriptAct::Sound,0);A.Text=TEXT("thudSoft");A.Who=TEXT("here");}             // 0: at 0
  {FS47ScriptAction& A=Add(ES47ScriptAct::Figure,1);A.Kind=TEXT("pale");A.Path={Near,Far};A.Speed=1;A.Secs=6;} // 1: walks 10 m, 1 to 11, stands to 17
  {FS47ScriptAction& A=Add(ES47ScriptAct::Wait,2);A.Secs=5;}                                                // 2: holds 2 to 7
  {FS47ScriptAction& A=Add(ES47ScriptAct::Shot,2);A.Path={Eye};A.Point=Far;A.Secs=6;A.In=.6;A.Out=.8;}      // 3: 7 to 14.4
  {FS47ScriptAction& A=Add(ES47ScriptAct::Toast,3);A.Text=TEXT("Wind.");A.Secs=4;}                          // 4: 8 to 12
  {FS47ScriptAction& A=Add(ES47ScriptAct::Dish,4);A.Az=200;A.El=12;A.Secs=0;}                               // 5: at 9, and it stays
  {FS47ScriptAction& A=Add(ES47ScriptAct::Fault,4);A.Kind=TEXT("power");}                                   // 6: at 9, the feeder cut
  {FS47ScriptAction& A=Add(ES47ScriptAct::Line,5);A.Who=TEXT("dale");A.Text=TEXT("Over.");}                 // 7: at 10
  const auto Near2=[](double A,double B){return FMath::IsNearlyEqual(A,B,1e-9);};
  FS47ScriptCue Q;
  S47Script::CueAt(C,0,Q);
  Check(Q.Next==0&&Q.T==0&&Q.Waited==0&&Q.Join.IsEmpty()&&Q.Wait==INDEX_NONE&&Q.At==0,TEXT("DIRECTOR-7: from 0 the run starts as it always has: nothing joined, the first step next"));
  S47Script::CueAt(C,4,Q);
  Check(Q.Wait==2&&Near2(Q.HoldLeft,3)&&Near2(Q.HoldStart,2)&&Near2(Q.T,2)&&Near2(Q.Waited,5)&&Q.Next==3&&Q.Join.Num()==1&&Q.Join[0].Action==1&&Near2(Q.Join[0].Into,3)&&!Q.Join[0].bLasting,
   TEXT("DIRECTOR-7: from inside a wait it holds for what it has left (3 of 5 s), the figure out since 1 s is joined 3 s in, and the shot after the wait comes next"));
  S47Script::CueAt(C,10,Q);
  TArray<int32> Joined;for(const FS47ScriptCue::FJoin& J:Q.Join)Joined.Add(J.Action);
  const bool bJoins=Joined==TArray<int32>({1,3,4,5,6})&&Near2(Q.Join[0].Into,9)&&Near2(Q.Join[1].Into,3)&&Near2(Q.Join[2].Into,2)&&!Q.Join[1].bLasting&&Q.Join[3].bLasting&&Q.Join[4].bLasting;
  Check(bJoins&&Q.Next==7&&Near2(Q.T,5)&&Q.Wait==INDEX_NONE,
   TEXT("DIRECTOR-7: from 10 s the figure (9 s in), the shot (3 s) and the line on the screen (2 s) are joined, the array turned for good and the feeder cut are put, the sound at 0 is not played again, and the line said at 10 s comes next"));
  S47Script::CueAt(C,40,Q);
  Joined.Reset();for(const FS47ScriptCue::FJoin& J:Q.Join)Joined.Add(J.Action);
  Check(Near2(Q.At,17)&&Joined==TArray<int32>({5,6})&&Q.Next==8&&Near2(Q.T,12),TEXT("DIRECTOR-7: past its end it is held at its end (17 s): only what lasts is put, nothing is left to come"));
  S47Script::CueAt(C,-3,Q);
  Check(Q.At==0&&Q.Next==0&&Q.Join.IsEmpty(),TEXT("DIRECTOR-7: before 0 is 0"));
  Check(Lasting(C.Actions[5])&&Lasting(C.Actions[6])&&!Lasting(C.Actions[4])&&!Lasting(C.Actions[3])&&[&]{FS47ScriptAction D=C.Actions[5];D.Secs=30;FS47ScriptAction O=C.Actions[6];O.Kind=TEXT("omen");return !Lasting(D)&&!Lasting(O);}(),
   TEXT("DIRECTOR-7: what lasts once it has fired: the array turned with nothing to hold it (it stays) and the feeder cut, not an array held for its seconds nor a sign"));
  {
   // review of step 5: taken back to a moment, the feeder stands cut only from its Fault power on (before it, Seek gives back a cut the preview made)
   bool bCut[5]={};const double Moment[5]={0,4,9,10,40};
   for(int32 I=0;I<5;++I){S47Script::CueAt(C,Moment[I],Q);bCut[I]=FS47ScriptPlayer::CutsFeeder(C,Q);}
   Check(!bCut[0]&&!bCut[1]&&!bCut[2]&&bCut[3]&&bCut[4],
    TEXT("DIRECTOR-7: taken back to 0, 4 or 9 s the feeder cut at 9 s is still to come (the preview's own cut is given back), from 10 s and past the end it stands"));
  }
  // the figure: 10 m at 1 m/s from (10, 10) to (20, 10), rising 2 m, then 6 s standing
  const FS47ScriptAction& Fig=C.Actions[1];
  FS47ScriptPoint On;int32 Seg=0;double Left=0;
  S47Script::FigureAt(Fig,3,On,Seg,Left);
  const bool bWalking=Near2(On.X,13)&&Near2(On.Z,10)&&Near2(On.Up,.6)&&Seg==1&&Near2(Left,6);
  S47Script::FigureAt(Fig,13,On,Seg,Left);
  const bool bStanding=Near2(On.X,20)&&Near2(On.Up,2)&&Seg==2&&Near2(Left,3);
  S47Script::FigureAt(Fig,0,On,Seg,Left);
  const bool bStart=Near2(On.X,10)&&Seg==1&&Near2(Left,6);
  S47Script::FigureAt(Fig,30,On,Seg,Left);
  const bool bGone=Seg==2&&Left==0;
  FS47ScriptAction Fast=Fig;Fast.Speed=10;
  S47Script::FigureAt(Fast,1,On,Seg,Left);
  Check(bWalking&&bStanding&&bStart&&bGone&&Near2(On.X,16),TEXT("DIRECTOR-7: a figure joined part way is where its walk has it (13 m along at 3 s, 0.6 m up), at its end standing what it has left (3 of 6 s at 13 s), gone once that is over, at most 6 m/s"));
 }
 return bAll;
}
