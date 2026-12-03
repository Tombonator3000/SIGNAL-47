#include "S47EventScript.h"
#include "S47PhotoOwn.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47CameraMoment.h"
#include "S47DevEvents.h"
#include "S47FieldRadio.h"
#include "S47Herd.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLog.h"
#include "S47NightRhythm.h"
#include "S47Omen.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47ScriptPlayer.h"
#include "S47Shot.h"
#include "S47EveningPack.h"
#include "S47Three.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldCmd.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47EventScript,Log,All);

// D46-20261110 (D46-11): the event scripts' data, library, gates and runner (S47EventScript.h). Tests: S47EventScriptTest.cpp.

#include "S47EventScriptDefaults.inl"

namespace S47EventScriptLocal
{
 const TCHAR* const Names[int32(ES47Beat::Count)]={TEXT("sound"),TEXT("tone"),TEXT("printer"),TEXT("light"),TEXT("tv"),TEXT("line"),TEXT("thought"),TEXT("toast"),TEXT("evidence"),TEXT("map"),TEXT("prop"),TEXT("show"),TEXT("hide"),TEXT("shake"),TEXT("camera_snap"),TEXT("silence"),TEXT("tube"),TEXT("flag"),TEXT("start"),TEXT("clock"),TEXT("objective"),TEXT("scene"),TEXT("shot"),TEXT("telex"),TEXT("end"),TEXT("cmd")};
 // Besides the scripted events' conditions (S47Script::CondKinds): in the SARO building, and the scene's area by name.
 // STORY-ON-FREEFORM-01 (step 4): and the story's flags, read by every script but let through only by the story store's lint.
 // CALMGATE-20261117: and cow_in_view (S47EventScript::CowInViewNow), the cow alarm's: a real cow in sight.
 bool OwnCond(const FString& If){return If==TEXT("in_saro")||If==TEXT("area")||If==TEXT("cow_in_view")||S47EventScript::StoryOnlyCond(If);}
 // The own conditions in play, as Allows and the runner ask them.
 bool OwnHolds(US47Main* M,const FString& Area,const FS47ScriptCond& C)
 {
  return C.If==TEXT("in_saro")?FS47FieldRadio::InSaroBuilding(M):C.If==TEXT("cow_in_view")?S47EventScript::CowInViewNow(M)
   :S47EventScript::StoryOnlyCond(C.If)?C.If==TEXT("no_story_flag"):C.If==TEXT("area")&&Area==C.Arg;
 }
 // TRIGGERS-20261201: never looked_away (a scripted event's only: an event script has no look of its own to watch)
 bool CondKnown(const FString& If){return If!=TEXT("looked_away")&&(OwnCond(If)||S47Script::CondKinds().Contains(If));}
 // The printer at the rack, where the night's events have always run it (scene metres at SARO).
 const FVector PrinterAt(-4,1,2);
 const TCHAR* const LampFrom=TEXT("eventscript");
 // EVENT-VOCAB-20261204 (S47WorldCmd.h): the beats that act on a thing in the world as one command each, through the one dispatcher.
 // The same calls as before (the routes are the old code), and one "S47: cmd" line each.
 FS47WorldCmd Cmd(const TCHAR* Kind,const FString& Id,ES47Verb Verb,double Duration=0,double Intensity=1)
 {
  FS47WorldCmd C;C.Kind=Kind;C.Id=Id;C.Verb=Verb;C.Duration=Duration;C.Intensity=Intensity;C.Source=LampFrom;
  return C;
 }
 void Steady(US47Main* M){S47WorldCmd::Apply(M,Cmd(TEXT("flashlight"),FString(),ES47Verb::On));}
 constexpr int32 MostRuns=8;
 constexpr double MostSeconds=600;

 // A condition: "outdoors", or { "if": "weather", "is": "clear" } with the scripted events' own fields.
 bool CondFrom(const TSharedPtr<FJsonValue>& V,FS47ScriptCond& C,FString& Why)
 {
  C=FS47ScriptCond();
  FString Word;
  const S47J::FObj* J=nullptr;
  if(V.IsValid()&&V->TryGetString(Word))C.If=Word;
  else if(V.IsValid()&&V->TryGetObject(J)&&J)
  {
   C.If=S47J::Str(*J,TEXT("if"));
   if(C.If==TEXT("finding")||C.If==TEXT("no_finding"))C.Arg=S47J::Str(*J,TEXT("id"));
   else if(C.If.StartsWith(TEXT("case_")))C.Num=S47J::Num(*J,TEXT("case"),-1);
   else if(C.If==TEXT("weather")||C.If==TEXT("area"))C.Arg=S47J::Str(*J,TEXT("is"));
   else if(C.If==TEXT("moon_min")||C.If==TEXT("moon_max"))C.Num=S47J::Num(*J,TEXT("lit"));
   else if(C.If==TEXT("near")||C.If==TEXT("far")){C.Arg=S47J::Str(*J,TEXT("place"));C.Num=S47J::Num(*J,TEXT("m"),100);}
   else if(S47EventScript::StoryOnlyCond(C.If))C.Arg=S47J::Str(*J,TEXT("flag")); // STORY-ON-FREEFORM-01 (step 4)
   else if(C.If==TEXT("still_for"))C.Num=S47J::Num(*J,TEXT("s"),10); // TRIGGERS-20261201 (S47Script's keys)
   else if(C.If==TEXT("looked_away")){C.Num=S47J::Num(*J,TEXT("s"),0);C.Arg=S47J::Str(*J,TEXT("place"));}
   else if(C.If==TEXT("door_shut_behind"))C.Arg=S47J::Str(*J,TEXT("door"));
  }
  // TRIGGERS-20261201: an event script's gates and beats have no look of their own to watch (FS47ScriptPlayer::NowFor is a scripted
  // event's), so looked_away would never hold there: refused by name, for scripted events only
  if(C.If==TEXT("looked_away")){Why=TEXT("condition looked_away is for scripted events only (an event script has no look to watch)");return false;}
  if(!CondKnown(C.If)){Why=FString::Printf(TEXT("condition \"%s\" is not known"),*C.If);return false;}
  return true;
 }
 bool CondsFrom(const S47J::FObj& O,const TCHAR* K,TArray<FS47ScriptCond>& Out,FString& Why)
 {
  for(const TSharedPtr<FJsonValue>& V:S47J::Arr(O,K)){FS47ScriptCond C;if(!CondFrom(V,C,Why))return false;Out.Add(C);}
  return true;
 }
 bool VecFrom(const S47J::FObj& O,const TCHAR* K,FVector& Out)
 {
  const TArray<double> V=S47J::Nums(O,K);
  if(V.Num()!=3||!FMath::IsFinite(V[0])||!FMath::IsFinite(V[1])||!FMath::IsFinite(V[2]))return false;
  Out=FVector(V[0],V[1],V[2]);return true;
 }
 // An hour as a number (23.5) or as text ("23:30").
 double HourFrom(const TSharedPtr<FJsonValue>& V)
 {
  double D=-1;FString S;
  if(V.IsValid()&&V->TryGetNumber(D))return FMath::IsFinite(D)?FMath::Fmod(FMath::Max(0.,D),24.):-1;
  if(V.IsValid()&&V->TryGetString(S))return S47Script::ParseHour(S);
  return -1;
 }
 bool BeatOf(const S47J::FObj& J,FS47Beat& B,FString& Why)
 {
  const FString Do=S47J::Str(J,TEXT("do"));
  if(!S47EventScript::BeatFrom(Do,B.Do)){Why=FString::Printf(TEXT("beat \"%s\" is not known"),*Do);return false;}
  B.At=S47J::Num(J,TEXT("at"));
  B.Name=B.Do==ES47Beat::Sound?S47J::Str(J,TEXT("sound")):B.Do==ES47Beat::Map?S47J::Str(J,TEXT("place")):B.Do==ES47Beat::Scene?S47J::Str(J,TEXT("scene")):S47J::Str(J,TEXT("node"));
  B.Kind=B.Do==ES47Beat::Tone?S47J::Str(J,TEXT("wave"),TEXT("square")):S47J::Str(J,TEXT("kind"));
  B.Who=S47J::Str(J,TEXT("who"));B.Text=S47J::Str(J,TEXT("text"));B.Key=S47J::Str(J,TEXT("key"));B.Point=S47J::Str(J,TEXT("point"));
  FVector V;
  if(VecFrom(J,TEXT("pos"),V))B.Pos=V;
  if(VecFrom(J,TEXT("by"),V))B.By=V;
  B.bTo=S47J::Bool(J,TEXT("to"));
  // The printer's and a tone's own levels, as the events had them.
  B.Gain=S47J::Num(J,TEXT("gain"),B.Do==ES47Beat::Printer?.3:B.Do==ES47Beat::Tone?.12:1.);
  B.Rate=S47J::Num(J,TEXT("rate"),1);B.Lp=S47J::Num(J,TEXT("lp"));B.Delay=S47J::Num(J,TEXT("delay"));B.Stop=S47J::Num(J,TEXT("stop"));
  B.Secs=S47J::Num(J,TEXT("secs"));B.Hz=S47J::Num(J,TEXT("hz"),1200);B.Every=S47J::Num(J,TEXT("every"));
  B.Strength=S47J::Num(J,TEXT("strength"),.5);B.Max=S47J::Num(J,TEXT("max"));B.Repeat=S47J::Int(J,TEXT("repeat"),1);
  // N1110: camera_snap's own words: fov, in, hold, out, shake (its strength, none unless asked) and scare (its kind).
  if(B.Do==ES47Beat::CameraSnap)
  {
   B.Fov=S47J::Num(J,TEXT("fov"),45);B.In=S47J::Num(J,TEXT("in"),.25);B.Hold=S47J::Num(J,TEXT("hold"),1.2);B.Out=S47J::Num(J,TEXT("out"),.9);
   B.Strength=S47J::Num(J,TEXT("shake"),0);B.Kind=S47J::Str(J,TEXT("scare"));
  }
  // SHOT-BEAT-01: shot's own words (see FS47Beat); a second eye and the point looked at as scene metres, node and point as for the others.
  if(B.Do==ES47Beat::Shot)
  {
   B.Fov=S47J::Num(J,TEXT("fov"),55);B.Fov2=S47J::Num(J,TEXT("fov2"),0);B.Secs=S47J::Num(J,TEXT("secs"),4);B.In=S47J::Num(J,TEXT("in"),.6);B.Out=S47J::Num(J,TEXT("out"),.8);
   FVector Eye2,Aim;
   if(VecFrom(J,TEXT("pos2"),Eye2))B.Pos2=Eye2;
   if(VecFrom(J,TEXT("look"),Aim))B.Look=Aim;
  }
  // N1110: silence's level (what is left of the night's sound, as strength) and the tube beat's tube.
  if(B.Do==ES47Beat::Silence)B.Strength=S47J::Num(J,TEXT("level"),.04);
  if(B.Do==ES47Beat::Tube){B.Tube=S47J::Int(J,TEXT("tube"),-1);B.Next=S47J::Int(J,TEXT("next"),0);}
  // STORY-ON-FREEFORM-01 (step 4): the story-only beats' own words.
  if(B.Do==ES47Beat::Flag){B.Flag=S47J::Str(J,TEXT("flag"));B.bSet=S47J::Bool(J,TEXT("set"),true);}
  if(B.Do==ES47Beat::Start){B.Script=S47J::Str(J,TEXT("script"));B.Happening=S47J::Str(J,TEXT("happening"));B.Event=S47J::Str(J,TEXT("event"));B.bForce=S47J::Bool(J,TEXT("force"),false);}
  if(B.Do==ES47Beat::Clock&&!S47EventScript::ParseNightHour(S47J::Str(J,TEXT("at_least")),B.AtLeast))B.AtLeast=-1;
  if(B.Do==ES47Beat::Telex){B.Name=S47J::Str(J,TEXT("title"));B.Kind=S47J::Str(J,TEXT("stamp"));} // STORY steg 6 (the morning act): the sheet's title and stamp
  if(B.Do==ES47Beat::Cmd)B.Cmd=S47J::Str(J,TEXT("cmd")); // EVENT-VOCAB-20261204: one world command (S47WorldCmd.h)
  return CondsFrom(J,TEXT("if"),B.If,Why)&&CondsFrom(J,TEXT("wait"),B.Wait,Why);
 }
 // The words a text asks for: {az} -> az.
 TArray<FString> WordsIn(const FString& Text)
 {
  TArray<FString> Out;
  int32 From=0;
  while(true)
  {
   const int32 Open=Text.Find(TEXT("{"),ESearchCase::CaseSensitive,ESearchDir::FromStart,From);if(Open<0)break;
   const int32 Close=Text.Find(TEXT("}"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Open+1);if(Close<0)break;
   Out.AddUnique(Text.Mid(Open+1,Close-Open-1));From=Close+1;
  }
  return Out;
 }
 // The player's words: the spoiler lint, and never the word for being carried off.
 FString PlayerWords(const FString& Text)
 {
  const FString Why=S47Script::LintText(Text);
  if(!Why.IsEmpty())return Why;
  TArray<FString> Parts;Text.ToLower().ParseIntoArray(Parts,TEXT(" "));
  for(FString P:Parts){P=P.TrimStartAndEnd();while(P.Len()&&!FChar::IsAlpha(P[P.Len()-1]))P.LeftChopInline(1);while(P.Len()&&!FChar::IsAlpha(P[0]))P.RightChopInline(1);if(P==TEXT("taken"))return TEXT("the word \"taken\" is never said to the player");}
  return FString();
 }

 struct FLib
 {
  TArray<FS47EventScript> Scripts;
  TMap<FString,FString> Bad;
  bool bRead=false;
 };
 FLib& Lib(){static FLib L;return L;}
 void ReadOnce(){if(!Lib().bRead)S47EventScript::Reload();}
}

namespace S47EventScript
{
const TCHAR* BeatName(ES47Beat B){return int32(B)<int32(ES47Beat::Count)?S47EventScriptLocal::Names[int32(B)]:TEXT("?");}
bool BeatFrom(const FString& Name,ES47Beat& Out)
{
 for(int32 I=0;I<int32(ES47Beat::Count);++I)if(Name==S47EventScriptLocal::Names[I]){Out=ES47Beat(I);return true;}
 return false;
}
const TArray<FString>& BeatNames()
{
 static const TArray<FString> L=[]{TArray<FString> Out;for(int32 I=0;I<int32(ES47Beat::Count);++I)Out.Add(S47EventScriptLocal::Names[I]);return Out;}();
 return L;
}

bool StoryOnlyBeat(ES47Beat B){return B==ES47Beat::Flag||B==ES47Beat::Start||B==ES47Beat::Clock||B==ES47Beat::Objective||B==ES47Beat::Scene||B==ES47Beat::Telex||B==ES47Beat::End;}
bool StoryOnlyCond(const FString& If){return If==TEXT("story_flag")||If==TEXT("no_story_flag");}

bool Read(const FString& Text,FS47EventScript& Out,FString& Why)
{
 using namespace S47EventScriptLocal;
 Out=FS47EventScript();
 S47J::FObj O;
 if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),O)||!O.IsValid()){Why=TEXT("not JSON");return false;}
 if(S47J::Int(O,TEXT("version"),0)!=FS47EventScript::Version){Why=FString::Printf(TEXT("not version %d"),FS47EventScript::Version);return false;}
 Out.Id=S47J::Str(O,TEXT("id"));Out.Name=S47J::Str(O,TEXT("name"));Out.Notes=S47J::Str(O,TEXT("notes"));
 Out.bEnabled=S47J::Bool(O,TEXT("enabled"),true);
 if(Out.Id.IsEmpty()){Why=TEXT("no id");return false;}
 const S47J::FObj G=S47J::Obj(O,TEXT("gates"));
 if(G.IsValid())
 {
  FS47EventGates& Gt=Out.Gates;
  Gt.DayFrom=FMath::Max(0,S47J::Int(G,TEXT("from_day")));Gt.DayTo=FMath::Max(0,S47J::Int(G,TEXT("to_day")));
  const TArray<TSharedPtr<FJsonValue>> H=S47J::Arr(G,TEXT("hours"));
  if(H.Num()==2){Gt.HourFrom=HourFrom(H[0]);Gt.HourTo=HourFrom(H[1]);}
  else if(H.Num()){Why=TEXT("gates: hours is [from, to]");return false;}
  if(S47J::Has(G,TEXT("tier")))
  {
   if(!S47NightTiers::FromName(S47J::Str(G,TEXT("tier")),Gt.Tier)){Why=TEXT("gates: tier is hint, glimpse or full");return false;}
   Gt.bTier=true;
  }
  Gt.bEarly=S47J::Bool(G,TEXT("early"));
  Gt.Areas=S47J::Strs(G,TEXT("areas"));
  Gt.Odds=S47J::Num(G,TEXT("odds"),1);
  if(!CondsFrom(G,TEXT("if"),Gt.If,Why)){Why=TEXT("gates: ")+Why;return false;}
 }
 const TArray<TSharedPtr<FJsonValue>> Beats=S47J::Arr(O,TEXT("beats"));
 for(int32 I=0;I<Beats.Num();++I)
 {
  const S47J::FObj* J=nullptr;
  if(!Beats[I].IsValid()||!Beats[I]->TryGetObject(J)||!J){Why=FString::Printf(TEXT("beat %d is not an object"),I+1);return false;}
  FS47Beat B;
  if(!BeatOf(*J,B,Why)){Why=FString::Printf(TEXT("beat %d: %s"),I+1,*Why);return false;}
  Out.Beats.Add(B);
 }
 // The order of the clock; the same second keeps the order written.
 Out.Beats.StableSort([](const FS47Beat& X,const FS47Beat& Y){return X.At<Y.At;});
 return true;
}

// Freeform's (bStory false) and the story store's (true) lint; see Lint and LintStory in the header.
static TArray<FString> LintAs(const FS47EventScript& S,TArray<FString>* Warnings,bool bStory)
{
 using namespace S47EventScriptLocal;
 TArray<FString> E;
 const auto Warn=[Warnings](const FString& W){if(Warnings)Warnings->Add(W);};
 // STORY-ON-FREEFORM-01 (step 4): the story's conditions, refused in Freeform's folders and checked for a flag's id in the story's.
 const auto CondsLint=[&E,bStory](const TArray<FS47ScriptCond>& Conds,const FString& Where)
 {
  for(const FS47ScriptCond& C:Conds)
  {
   if(!StoryOnlyCond(C.If))continue;
   if(!bStory)E.Add(FString::Printf(TEXT("%s: condition %s is story-only (Content/Director/Story/beats)"),*Where,*C.If));
   else if(!S47EventScript::ValidFlagId(C.Arg))E.Add(FString::Printf(TEXT("%s: %s needs flag, a story flag's id"),*Where,*C.If));
  }
 };
 CondsLint(S.Gates.If,TEXT("gates"));
 if(S.Id.IsEmpty()||S47Script::CleanId(S.Id)!=S.Id)E.Add(TEXT("id: a to z, 0 to 9 and _ only"));
 const FS47EventGates& G=S.Gates;
 if(G.DayTo>0&&G.DayFrom>G.DayTo)E.Add(TEXT("gates: the days run backwards"));
 if((G.HourFrom<0)!=(G.HourTo<0))E.Add(TEXT("gates: an hour window needs both ends"));
 if(!(G.Odds>=0&&G.Odds<=1))E.Add(TEXT("gates: odds are 0 to 1"));
 for(const FString& A:G.Areas)if(A.IsEmpty())E.Add(TEXT("gates: an empty area"));
 if(G.Odds<=0)Warn(TEXT("gates: odds 0, it never starts"));
 const bool bWired=Wired().Contains(S.Id);
 if(!bWired&&!bStory)Warn(TEXT("no event's code plays this one: it runs from F10 only"));
 if(!S.bEnabled&&bWired)Warn(TEXT("switched off: the built-in beats play instead"));
 TArray<FString> Words={TEXT("clock"),TEXT("day"),TEXT("night"),TEXT("map_key")};Words.Append(WordsOf(S.Id));
 TArray<FString> Points={TEXT("here")};Points.Append(PointsOf(S.Id));
 for(int32 I=0;I<S.Beats.Num();++I)
 {
  const FS47Beat& B=S.Beats[I];
  const FString At=FString::Printf(TEXT("beat %d (%s)"),I+1,BeatName(B.Do));
  const auto Need=[&E,&At](bool bOk,const TCHAR* What){if(!bOk)E.Add(At+TEXT(": ")+What);};
  CondsLint(B.If,At);CondsLint(B.Wait,At);
  if(!bStory&&StoryOnlyBeat(B.Do)){E.Add(At+TEXT(": a story-only beat (Content/Director/Story/beats); Freeform's events cannot play it"));continue;}
  Need(B.At>=0&&B.At<=MostSeconds,TEXT("at is 0 to 600 seconds"));
  Need(B.Gain>=0&&B.Gain<=2,TEXT("gain is 0 to 2"));
  Need(B.Delay>=0&&B.Delay<=30,TEXT("delay is 0 to 30 seconds"));
  Need(B.Stop>=0&&B.Stop<=MostSeconds&&B.Secs>=0&&B.Secs<=MostSeconds,TEXT("stop and secs are 0 to 600 seconds"));
  Need(B.Strength>=0&&B.Strength<=1,TEXT("strength is 0 to 1"));
  Need(B.Wait.IsEmpty()||B.Max>0,TEXT("a wait needs max, the most seconds it waits"));
  switch(B.Do)
  {
  case ES47Beat::Sound:Need(!B.Name.IsEmpty(),TEXT("needs sound, the recording's name"));Need(B.Who.IsEmpty()||B.Who==TEXT("radio")||B.Who==TEXT("cb")||B.Who==TEXT("walkie"),TEXT("who is radio, cb or walkie"));Need(B.Rate>=.25&&B.Rate<=4,TEXT("rate is 0.25 to 4"));break;
  case ES47Beat::Tone:Need(B.Hz>=20&&B.Hz<=8000,TEXT("hz is 20 to 8000"));Need(B.Repeat>=1&&B.Repeat<=32,TEXT("repeat is 1 to 32"));Need(B.Kind==TEXT("square")||B.Kind==TEXT("sine")||B.Kind==TEXT("sawtooth")||B.Kind==TEXT("triangle"),TEXT("wave is square, sine, sawtooth or triangle"));break;
  case ES47Beat::Light:Need(B.Kind==TEXT("town")||B.Kind==TEXT("lamp")||B.Kind==TEXT("gear"),TEXT("kind is town, lamp or gear"));break;
  case ES47Beat::Line:Need(B.Who==TEXT("dale")||B.Who==TEXT("voice")||B.Who==TEXT("cb")||B.Who==TEXT("radio"),TEXT("who is dale, voice, cb or radio"));Need(!B.Text.IsEmpty(),TEXT("needs text"));break;
  case ES47Beat::Thought:case ES47Beat::Toast:Need(!B.Text.IsEmpty(),TEXT("needs text"));break;
  case ES47Beat::Evidence:Need(!B.Key.IsEmpty()&&!B.Text.IsEmpty(),TEXT("needs key and text"));break;
  case ES47Beat::Map:Need(!B.Name.IsEmpty(),TEXT("needs place"));break;
  case ES47Beat::Prop:case ES47Beat::Show:case ES47Beat::Hide:Need(!B.Name.IsEmpty(),TEXT("needs node, the scene's key"));break;
  case ES47Beat::CameraSnap: // N1110
   Need(B.Pos.IsSet()||!B.Point.IsEmpty(),TEXT("needs pos or point, what it looks at"));
   Need(B.Fov>=S47CameraMoment::FovMin&&B.Fov<=S47CameraMoment::FovMax,TEXT("fov is 20 to 90 degrees"));
   Need(B.In>0&&B.Out>0&&B.Hold>=0&&B.In+B.Hold+B.Out>=S47CameraMoment::LeastSeconds&&B.In+B.Hold+B.Out<=S47CameraMoment::MostSeconds,TEXT("in and out above 0, hold 0 or more, in + hold + out 0.3 to 5 seconds"));
   Need(B.Kind.IsEmpty()||B.Kind==TEXT("soft")||B.Kind==TEXT("hard")||B.Kind==TEXT("braam")||B.Kind==TEXT("swell"),TEXT("scare is soft, hard, braam or swell"));
   break;
  case ES47Beat::Shot: // SHOT-BEAT-01: the limits of S47Shot.h
   Need(B.Look.IsSet()||!B.Point.IsEmpty()||!B.Name.IsEmpty(),TEXT("needs look, point or node, what it looks at"));
   Need(B.Fov>=S47Shot::FovMin&&B.Fov<=S47Shot::FovMax&&(B.Fov2==0||(B.Fov2>=S47Shot::FovMin&&B.Fov2<=S47Shot::FovMax)),TEXT("fov and fov2 are 20 to 90 degrees"));
   Need(B.Secs>0&&B.Secs<=S47Shot::MaxSecs,TEXT("secs, the hold, is above 0 and at most 30"));
   Need(B.In>=S47Shot::LeastFade&&B.In<=S47Shot::MostFade&&B.Out>=S47Shot::LeastFade&&B.Out<=S47Shot::MostFade,TEXT("in and out, the ease in and back, are 0.3 to 3 seconds (never a cut)"));
   Need(!B.Pos2.IsSet()||B.Pos.IsSet(),TEXT("pos2, a second eye, needs pos, the first"));
   Need(!B.Pos.IsSet()||!B.Pos2.IsSet()||FVector::Dist(B.Pos.GetValue(),B.Pos2.GetValue())<=S47Shot::MostTravel,TEXT("the two eyes are at most 200 m apart"));
   Need(!B.Pos.IsSet()||!B.Look.IsSet()||FVector::Dist(B.Pos.GetValue(),B.Look.GetValue())>=S47Shot::LeastReach,TEXT("the eye is on the point it looks at"));
   break;
  case ES47Beat::Cmd: // EVENT-VOCAB-20261204: a command with {words} is read when they are filled (S47WorldCmd::ApplyText logs it if it does not read)
  {
   FS47WorldCmd Parsed;FString CmdWhy;
   if(B.Cmd.Contains(TEXT("{")))break;
   Need(S47WorldCmd::Parse(B.Cmd,Parsed,CmdWhy),TEXT("needs cmd, a world command: <kind>[:<id>] <verb> [duration] [intensity] [seed] (S47WorldCmd.h)"));
   if(CmdWhy.IsEmpty()&&!S47WorldCmd::Routed(Parsed.Kind))Warn(FString::Printf(TEXT("%s: cmd target kind \"%s\" is not routed: it does nothing"),*At,*Parsed.Kind));
   break;
  }
  case ES47Beat::Silence:Need(B.Secs>=.5&&B.Secs<=30,TEXT("needs secs, 0.5 to 30: how long the night holds still"));break; // N1110 (level is checked as strength)
  case ES47Beat::Flag:Need(S47EventScript::ValidFlagId(B.Flag),TEXT("needs flag, a story flag's id (a to z, 0 to 9 and _)"));break; // STORY-ON-FREEFORM-01 (step 4)
  case ES47Beat::Start:
   Need(int32(!B.Script.IsEmpty())+int32(!B.Happening.IsEmpty())+int32(!B.Event.IsEmpty())==1,TEXT("needs one of script (a story script), happening (a night happening) or event (a Freeform Director event)"));
   Need(B.Script.IsEmpty()||(S47Script::CleanId(B.Script)==B.Script&&B.Script!=S.Id),TEXT("script is another story script's id"));
   Need(!B.bForce||!B.Happening.IsEmpty(),TEXT("force is for a happening only (a script is the story's own, an event is always started for the story)")); // STORY steg 6
   break;
  case ES47Beat::Clock:Need(B.AtLeast>=8,TEXT("needs at_least, \"HH:MM\""));break;
  case ES47Beat::Scene:Need(S47EventScript::SceneKnown(B.Name),TEXT("needs scene, a scene id of the EveningShift pack (Narrative/EveningShift)"));break; // STORY-ON-FREEFORM-01 (step 5)
  case ES47Beat::Telex: // STORY steg 6 (the morning act): the limits of FS47FreeformSession::QueueTelex
  {
   const FString Paper=B.Key.Replace(TEXT("-"),TEXT("_"));
   Need(!B.Key.IsEmpty()&&S47Script::CleanId(Paper)==Paper,TEXT("needs key, the paper's id (a to z, 0 to 9, _ and -, at most 48)"));
   Need(!B.Text.IsEmpty(),TEXT("needs text, the page"));
   Need(!B.Name.IsEmpty()&&B.Name.Len()<=200&&B.Kind.Len()<=96,TEXT("needs title (at most 200 characters); stamp is at most 96"));
   break;
  }
  case ES47Beat::Tube:Need((B.Tube>=2&&B.Tube<=7&&B.Next==0)||(B.Tube<0&&B.Next>=1&&B.Next<=6),TEXT("needs tube, 2 to 7, or next, 1 to 6, not both (tubes 0 and 1 are the working light and are never put out)"));
   Need(B.Kind.IsEmpty()||B.Kind==TEXT("worn"),TEXT("kind is worn (burned out of age, back from the day shift at 08:00) or none (out for good)"));break; // N1110; PLAY-31-34 (14 Nov)
  default:break;
  }
  // The story's text by its own check (it may carry the story's words, which Freeform's refuses); an objective may be empty (it clears).
  if(bStory){const TArray<FString> StoryWhy=B.Text.IsEmpty()?TArray<FString>():S47EventScript::LintStoryText(B.Text);if(StoryWhy.Num())E.Add(At+TEXT(": text ")+StoryWhy[0]);}
  else{const FString Why=PlayerWords(B.Text);if(!Why.IsEmpty())E.Add(At+TEXT(": ")+Why);}
  if(bStory&&B.Do==ES47Beat::Telex) // STORY steg 6: the telex's title and stamp are read by the player too
  {
   for(const FString* Part:{&B.Name,&B.Kind})
   {
    if(Part->IsEmpty())continue;
    const TArray<FString> PartWhy=S47EventScript::LintStoryText(*Part);
    if(PartWhy.Num())E.Add(At+TEXT(": title or stamp ")+PartWhy[0]);
   }
  }
  for(const FString* T:{&B.Text,&B.Key,&B.Name,&B.Cmd})for(const FString& W:WordsIn(*T))if(!Words.Contains(W))Warn(FString::Printf(TEXT("%s: {%s} is not a word this event gives"),*At,*W));
  if(!B.Point.IsEmpty()&&!Points.Contains(B.Point))Warn(FString::Printf(TEXT("%s: point \"%s\" is not one this event gives"),*At,*B.Point));
 }
 return E;
}

TArray<FString> Lint(const FS47EventScript& S,TArray<FString>* Warnings){return LintAs(S,Warnings,false);}
TArray<FString> LintStory(const FS47EventScript& S,TArray<FString>* Warnings){return LintAs(S,Warnings,true);}

FString Fill(const FString& Text,const TMap<FString,FString>& Words)
{
 if(!Text.Contains(TEXT("{")))return Text;
 FString Out=Text;
 for(const auto& W:Words)Out.ReplaceInline(*(TEXT("{")+W.Key+TEXT("}")),*W.Value,ESearchCase::CaseSensitive);
 return Out;
}

bool GatesHold(const FS47EventGates& G,const FS47ScriptNow& Now,const FString& Area,double Roll,FString& Why,TFunction<bool(const FS47ScriptCond&)> Extra)
{
 using namespace S47EventScriptLocal;
 if(G.DayFrom>0&&Now.Day<G.DayFrom){Why=FString::Printf(TEXT("the script waits for day %d"),G.DayFrom);return false;}
 if(G.DayTo>0&&Now.Day>G.DayTo){Why=FString::Printf(TEXT("the script ended on day %d"),G.DayTo);return false;}
 if(G.HourFrom>=0&&G.HourTo>=0&&!S47Script::InHours(Now.Hour(),G.HourFrom,G.HourTo)){Why=TEXT("not the script's hours");return false;}
 // DARK-OUT-20261117: the tier by the player's place (S47NightTiers::AtPlace); a script held to SARO's area alone keeps SARO's (as FS47Rhythm::HeldToSaro)
 const bool bOutThere=Now.bAwayOutdoors&&!(G.Areas.Num()==1&&G.Areas[0]==TEXT("saro"));
 if(G.bTier&&!S47NightTiers::AllowsAt(G.Tier,Now.Hour(),Now.Night,bOutThere,G.bEarly)){Why=FString::Printf(TEXT("the night's tier is not %s yet"),S47NightTiers::Name(G.Tier));return false;}
 if(Roll>=G.Odds){Why=TEXT("the script's odds say not tonight");return false;}
 return HereHolds(G,Now,Area,Why,Extra);
}

bool HereHolds(const FS47EventGates& G,const FS47ScriptNow& Now,const FString& Area,FString& Why,TFunction<bool(const FS47ScriptCond&)> Extra)
{
 using namespace S47EventScriptLocal;
 if(G.Areas.Num()&&!G.Areas.Contains(Area)){Why=TEXT("not in the script's areas");return false;}
 for(const FS47ScriptCond& C:G.If)
 {
  const bool bOk=OwnCond(C.If)?(Extra&&Extra(C)):S47Script::CondHolds(C,Now);
  if(!bOk){Why=FString::Printf(TEXT("the script's condition %s"),*C.If);return false;}
 }
 return true;
}

bool PlaceHolds(const FS47EventGates& G,const FS47ScriptNow& Now,const FString& Area,FString& Why)
{
 if(G.Areas.Num()&&!G.Areas.Contains(Area)){Why=TEXT("not in the script's areas");return false;}
 for(const FS47ScriptCond& C:G.If)
 {
  if(C.If!=TEXT("indoors")&&C.If!=TEXT("outdoors"))continue;
  if(!S47Script::CondHolds(C,Now)){Why=FString::Printf(TEXT("the script's condition %s"),*C.If);return false;}
 }
 return true;
}

bool EndsQuietly(ES47Beat Do,bool bKeepGates,bool bPlaceHolds)
{
 return bKeepGates&&!bPlaceHolds&&(Do==ES47Beat::Sound||Do==ES47Beat::Tone||Do==ES47Beat::Thought||Do==ES47Beat::Line||Do==ES47Beat::Toast);
}

FVector CowSightTarget(const FVector& Cow){return Cow+FVector(0,1,0);} // CowAt is 1.1 m over her ground: a metre over her back

bool CowInView(const FVector& Eye,const TArray<FVector>& Cows,double MostM,TFunctionRef<bool(const FVector&,const FVector&)> Clear,FVector* Where)
{
 double Best=MostM;bool bSeen=false;
 for(const FVector& Cow:Cows)
 {
  if(!FMath::IsFinite(Cow.X)||!FMath::IsFinite(Cow.Z))continue;
  const double D=FVector2D::Distance(FVector2D(Eye.X,Eye.Z),FVector2D(Cow.X,Cow.Z));
  if(D>Best||!Clear(Eye,CowSightTarget(Cow)))continue;
  Best=D;bSeen=true;
  if(Where)*Where=Cow;
 }
 return bSeen;
}

bool CowInViewNow(US47Main* M,FVector* Where)
{
 if(!M||!M->Player||!M->Web||!M->TownLayer||(M->World&&M->World->bDriving))return false;
 const FString Here=M->Web->Area();
 TArray<FVector> Cows;
 for(const TSharedPtr<FS47Herd>& H:M->TownLayer->Herds)
 {
  if(!H||H->Area!=Here)continue;
  const bool bLift=H->LiftHeight()>.05;const FVector Lifted=bLift?H->LiftGround():FVector::ZeroVector;
  for(int32 I=0;I<H->Count();++I){FVector At;if(H->CowAt(I,At)&&!(bLift&&FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Lifted.X,Lifted.Z))<.5))Cows.Add(At);} // (not the one in the air)
 }
 UWorld* W=M->Web->GetWorld();
 if(Cows.IsEmpty()||!W)return false;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+1.6,M->Player->Pos.Z);
 return CowInView(Eye,Cows,CowViewM,[W](const FVector& From,const FVector& To)
 {
  // Simple collision, over the wire and the posts (To is a metre over her back): the barn, a wall or the ground between blocks it.
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47CowInView),false);
  return !W->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Q);
 },Where);
}

// N1110: eyes_window, beam_figure and dish_lights are the camera moments' (FS47Happenings::BeginMore), each with one named point.
// N1110-5: and the beats of four more happenings, each in the stages the code calls them at (horizon_figure, figure_near, landing, car_light).
const TArray<FString>& Wired()
{
 static const TArray<FString> L={TEXT("array_burst"),TEXT("town_blackout"),TEXT("hood_warm"),TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights"),
  TEXT("array_burst_told"),TEXT("beam_figure_gone"), // PHOTO-OWN-20261120
  TEXT("horizon_figure"),TEXT("horizon_figure_gone"),TEXT("figure_near"),TEXT("figure_near_steps"),TEXT("figure_near_close"),TEXT("figure_near_light"),TEXT("figure_near_end"),
  TEXT("landing_warning"),TEXT("landing_seen_log"),TEXT("landing_logged"),TEXT("car_light"),TEXT("car_light_end"),
  TEXT("roof_steps"),TEXT("roof_steps_yard"),TEXT("roof_steps_end"),TEXT("s03_failure"),TEXT("s03_failure_mended")}; // N1110: the Director's two
 return L;
}
const TArray<FString>& WordsOf(const FString& Id)
{
 static const TArray<FString> Burst={TEXT("az"),TEXT("spread"),TEXT("target"),TEXT("burst_night"),TEXT("target_title")},Gone={TEXT("dir")},Ended={TEXT("place"),TEXT("seen"),TEXT("end")},
  Land={TEXT("az"),TEXT("spread"),TEXT("landing_night")},Lit={TEXT("outcome")},None;
 return Id==TEXT("array_burst")||Id==TEXT("array_burst_told")?Burst:Id==TEXT("horizon_figure_gone")?Gone:Id==TEXT("figure_near_end")?Ended:Id==TEXT("landing_seen_log")||Id==TEXT("landing_logged")?Land:Id==TEXT("car_light_end")?Lit:None;
}
const TArray<FString>& PointsOf(const FString& Id)
{
 static const TArray<FString> Truck={TEXT("truck")},Eyes={TEXT("eyes")},Figure={TEXT("figure")},Lights={TEXT("lights")},Roof={TEXT("roof")},Cow={TEXT("cow")},None; // CALMGATE-20261117: cow, FS47Calm's alarm_cow
 return Id==TEXT("hood_warm")?Truck:Id==TEXT("eyes_window")?Eyes:Id==TEXT("beam_figure")||Id==TEXT("figure_near_steps")||Id==TEXT("figure_near_close")||Id==TEXT("figure_near_light")?Figure:Id==TEXT("dish_lights")?Lights:Id==TEXT("roof_steps_yard")?Roof:Id==TEXT("alarm_cow")?Cow:None;
}
const TArray<TPair<FString,FString>>& BuiltIn()
{
 static const TArray<TPair<FString,FString>> L=[]{TArray<TPair<FString,FString>> Out;for(const auto& P:S47EventScriptBuiltIn)Out.Add(TPair<FString,FString>(P[0],P[1]));return Out;}();
 return L;
}

TArray<FString> ReadDirs()
{
 TArray<FString> Dirs={FPaths::ProjectContentDir()/TEXT("Director/Events"),FPaths::ProjectSavedDir()/TEXT("Director/Events")};
 FString Own;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47EventDir="),Own)&&!Own.IsEmpty())Dirs.Add(Own);
 TArray<FString> Out;
 for(FString D:Dirs){FPaths::NormalizeDirectoryName(D);FPaths::CollapseRelativeDirectories(D);Out.AddUnique(D);}
 return Out;
}

void Reload()
{
 using namespace S47EventScriptLocal;
 FLib& L=Lib();
 L.bRead=true;L.Bad.Reset();
 TMap<FString,FS47EventScript> ById;
 for(const auto& P:BuiltIn())
 {
  FS47EventScript S;FString Why;
  if(!Read(P.Value,S,Why)||S.Id!=P.Key){L.Bad.Add(TEXT("built in ")+P.Key,Why.IsEmpty()?TEXT("its id"):Why);continue;}
  S.Source=TEXT("built in");
  ById.Add(S.Id,S);
 }
 for(const FString& Dir:ReadDirs())
 {
  TArray<FString> Files;
  IFileManager::Get().FindFiles(Files,*(Dir/TEXT("*.json")),true,false);
  Files.Sort();
  for(const FString& File:Files)
  {
   const FString Path=Dir/File;
   FString Text,Why;FS47EventScript S;
   if(!FFileHelper::LoadFileToString(Text,*Path)){L.Bad.Add(Path,TEXT("could not be read"));continue;}
   if(!Read(Text,S,Why)){L.Bad.Add(Path,Why);UE_LOG(LogS47EventScript,Warning,TEXT("S47: event script %s refused: %s"),*Path,*Why);continue;}
   const TArray<FString> Errors=Lint(S);
   if(Errors.Num()){L.Bad.Add(Path,Errors[0]);UE_LOG(LogS47EventScript,Warning,TEXT("S47: event script %s will not play: %s"),*Path,*Errors[0]);continue;}
   // Switched off: an event with built-in beats keeps them.
   if(!S.bEnabled&&ById.Contains(S.Id)&&ById.FindChecked(S.Id).Source==TEXT("built in")){UE_LOG(LogS47EventScript,Display,TEXT("S47: event script %s is switched off: the built-in beats play"),*Path);continue;}
   S.Source=Path;
   ById.Add(S.Id,S);
  }
 }
 L.Scripts.Reset();
 for(auto& P:ById)L.Scripts.Add(P.Value);
 L.Scripts.Sort([](const FS47EventScript& A,const FS47EventScript& B){return A.Id<B.Id;});
 UE_LOG(LogS47EventScript,Display,TEXT("S47: event scripts: %d (%d from files), %d refused"),L.Scripts.Num(),L.Scripts.FilterByPredicate([](const FS47EventScript& S){return S.Source!=TEXT("built in");}).Num(),L.Bad.Num());
}

const TArray<FS47EventScript>& Library(){S47EventScriptLocal::ReadOnce();return S47EventScriptLocal::Lib().Scripts;}
const FS47EventScript* Find(const FString& Id){return Library().FindByPredicate([&Id](const FS47EventScript& S){return S.Id==Id;});}
const TMap<FString,FString>& Refused(){S47EventScriptLocal::ReadOnce();return S47EventScriptLocal::Lib().Bad;}

bool Allows(US47Main* M,const FString& Id,FString& Why)
{
 const FS47EventScript* S=Find(Id);
 if(!S||!S->Gates.Any())return true;
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 if(!F||!P)return true;
 const FS47ScriptNow Now=P->Now();
 const double Roll=FS47NightRhythm::Roll(F->Seed(),Now.Night,GetTypeHash(Id)^0x45565453u);
 const FString Area=M->Web?M->Web->Area():FString();
 return GatesHold(S->Gates,Now,Area,Roll,Why,[M,&Area](const FS47ScriptCond& C){return S47EventScriptLocal::OwnHolds(M,Area,C);});
}

bool Play(US47Main* M,const FString& Id,const FS47EventCtx& Ctx)
{
 const FS47EventScript* S=Find(Id);
 FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 FS47EventBeats* Runner=P?P->EventBeats():nullptr;
 if(!S||!Runner)
 {
  UE_LOG(LogS47EventScript,Display,TEXT("S47: event %s has %s"),*Id,!S?TEXT("no script"):TEXT("no runner here"));
  return false;
 }
 return Runner->Start(*S,Ctx);
}

bool CameraSnap(US47Main* M,const FS47CameraSnap& Snap,FString& Why)
{
 FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 FS47EventBeats* Runner=P?P->EventBeats():nullptr;
 if(!Runner){Why=TEXT("no runner here");return false;}
 return Runner->Snap(Snap,Why);
}
}

// ---------- the runner ----------

bool FS47EventBeats::Start(const FS47EventScript& S,const FS47EventCtx& Ctx){return Resume(S,Ctx,0,0);}

TArray<FS47EventBeats::FProgress> FS47EventBeats::Progress() const
{
 TArray<FProgress> Out;
 for(const FRun& R:Runs)Out.Add({R.S.Id,R.T,R.Next});
 return Out;
}

bool FS47EventBeats::Resume(const FS47EventScript& S,const FS47EventCtx& Ctx,double At,int32 Played)
{
 if(!M||Runs.Num()>=S47EventScriptLocal::MostRuns)return false;
 FRun R;R.S=S;R.Ctx=Ctx;
 if(S47PhotoOwn::KeepsView(S.Id,S47PhotoOwn::OwnFind()))R.Ctx.bOwnFind=true; // PHOTO-OWN-20261120: the finding is the player's
 // STORY-ON-FREEFORM-01 (step 4): taken up where a save left it (Start: from the beginning).
 R.T=FMath::Clamp(FMath::IsFinite(At)?At:0.,0.,S47EventScriptLocal::MostSeconds);R.Next=FMath::Clamp(Played,0,S.Beats.Num());
 // The words every event gives, unless its code gave its own.
 const FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F?F->Clock():0;
 const int32 Sec=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));
 if(R.Ctx.Words.FindRef(TEXT("clock")).IsEmpty())R.Ctx.Words.Add(TEXT("clock"),FString::Printf(TEXT("%02d:%02d"),Sec/3600,(Sec/60)%60));
 if(!R.Ctx.Words.Contains(TEXT("day")))R.Ctx.Words.Add(TEXT("day"),FString::FromInt(F?F->Day():1));
 if(!R.Ctx.Words.Contains(TEXT("night")))R.Ctx.Words.Add(TEXT("night"),FString::FromInt(FS47FreeformSession::NightOf(Clock)));
 if(!R.Ctx.Words.Contains(TEXT("map_key")))R.Ctx.Words.Add(TEXT("map_key"),S47Keys::MapSaid());
 UE_LOG(LogS47EventScript,Display,TEXT("S47: event script %s starts (%s, %d beats%s)"),*S.Id,*S.Source,S.Beats.Num(),R.Next>0||R.T>0?*FString::Printf(TEXT(", taken up at %.1f s after %d"),R.T,R.Next):TEXT(""));
 Runs.Add(R);
 // What comes at once comes now, before the event's code goes on.
 if(Advance(Runs.Last(),0))Runs.RemoveAt(Runs.Num()-1);
 return true;
}

void FS47EventBeats::Step(double Dt)
{
 if(LampLeft>0&&(LampLeft-=Dt)<=0)
 {
  LampLeft=0;
  if(M&&M->Night&&M->Night->Flashlight)S47EventScriptLocal::Steady(M); // EVENT-VOCAB-20261204: "flashlight on", Flicker(0) as before
 }
 for(int32 I=Runs.Num()-1;I>=0;--I)if(Advance(Runs[I],Dt))Runs.RemoveAt(I);
}

void FS47EventBeats::Stop()
{
 Runs.Reset();
 if(Camera)Camera->Stop();
 if(ShotCam)ShotCam->Stop(); // SHOT-BEAT-01: the camera as it was
 if(LampLeft>0&&M&&M->Night&&M->Night->Flashlight)S47EventScriptLocal::Steady(M); // EVENT-VOCAB-20261204
 LampLeft=0;
 if(M)S47WorldCmd::EndFlickers(M,TEXT("event:")); // review of f675ee536: the cmd beats' flickers end with their runner
}

bool FS47EventBeats::Advance(FRun& R,double Dt)
{
 R.T+=Dt;
 while(R.Next<R.S.Beats.Num())
 {
  const FS47Beat B=R.S.Beats[R.Next];
  if(B.At>R.T)return false;
  if(B.Wait.Num()&&!Holds(B.Wait))
  {
   // A beat that waits holds the ones after it; past its most it is left out.
   R.Waited+=Dt;
   if(R.Waited<B.Max)return false;
   UE_LOG(LogS47EventScript,Display,TEXT("S47: event script %s: beat %d (%s) waited %.0f s and is left out"),*R.S.Id,R.Next+1,S47EventScript::BeatName(B.Do),B.Max);
   ++R.Next;R.Waited=0;continue;
  }
  // CALMGATE-20261117: a run that keeps its gates asks its place again before the player hears or is told anything; gone: it ends here.
  if(R.Ctx.bKeepGates&&S47EventScript::EndsQuietly(B.Do,true,false))
  {
   FString Why;
   if(S47EventScript::EndsQuietly(B.Do,true,PlaceHoldsNow(R.S.Gates,Why)))
   {
    UE_LOG(LogS47EventScript,Display,TEXT("S47: event script %s ends quietly at %.1f s before beat %d (%s): %s"),*R.S.Id,R.T,R.Next+1,S47EventScript::BeatName(B.Do),*Why);
    return true;
   }
  }
  ++R.Next;R.Waited=0;
  if(B.If.IsEmpty()||Holds(B.If))Fire(B,R);
 }
 return true;
}

bool FS47EventBeats::Holds(const TArray<FS47ScriptCond>& Conds) const
{
 const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 if(!P)return false;
 const FS47ScriptNow Now=P->Now();
 const FString Area=M->Web?M->Web->Area():FString();
 for(const FS47ScriptCond& C:Conds)
 {
  const bool bOk=S47EventScriptLocal::OwnCond(C.If)?S47EventScriptLocal::OwnHolds(M,Area,C):S47Script::CondHolds(C,Now); // STORY-ON-FREEFORM-01 (step 4); CALMGATE-20261117
  if(!bOk)return false;
 }
 return true;
}

bool FS47EventBeats::PlaceHoldsNow(const FS47EventGates& G,FString& Why) const
{
 const FS47ScriptPlayer* P=FS47ScriptPlayer::Of(M);
 if(!P){Why=TEXT("no player");return false;}
 return S47EventScript::PlaceHolds(G,P->Now(),M->Web?M->Web->Area():FString(),Why);
}

bool FS47EventBeats::PosOf(const FS47Beat& B,const FRun& R,FVector& Out) const
{
 if(B.Pos.IsSet()){Out=B.Pos.GetValue();return true;}
 if(B.Point.IsEmpty())return false;
 if(const FVector* P=R.Ctx.Points.Find(B.Point)){Out=*P;return true;}
 if(B.Point==TEXT("here")&&M->Player){Out=FVector(M->Player->Pos.X,M->Player->FloorY+1,M->Player->Pos.Z);return true;}
 return false;
}

void FS47EventBeats::Fire(const FS47Beat& B,const FRun& R)
{
 using namespace S47EventScriptLocal;
 FS47FreeformSession* F=M->Freeform.Get();
 const FString Text=S47EventScript::Fill(B.Text,R.Ctx.Words),Name=S47EventScript::Fill(B.Name,R.Ctx.Words),Key=S47EventScript::Fill(B.Key,R.Ctx.Words);
 const auto Log=[&R,&B](const FString& What){UE_LOG(LogS47EventScript,Display,TEXT("S47: event script %s at %.1f s: %s %s"),*R.S.Id,B.At,S47EventScript::BeatName(B.Do),*What);};
 FVector At=FVector::ZeroVector;
 const bool bAt=PosOf(B,R,At);
 // A sign the gear, the lamp and the screens answer to (FS47Omen), at the point or the player.
 const auto Sign=[this,&R,&B,bAt,&At](const TCHAR* Tag)
 {
  if(!M->Omen)return false;
  FS47OmenSource Src;Src.Id=FString::Printf(TEXT("event:%s%s"),*R.S.Id,Tag);
  Src.At=bAt?At:(M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector);
  Src.Severity=FMath::Clamp(B.Strength,0.,1.);Src.Reach=FS47Omen::ReachFor(Src.Severity);
  M->Omen->Post(Src,FMath::Max(1.,B.Secs));
  return true;
 };
 switch(B.Do)
 {
 case ES47Beat::Sound:
 case ES47Beat::Printer:
 {
  if(!M->Audio){Log(TEXT("no sound"));break;}
  const bool bPrinter=B.Do==ES47Beat::Printer;
  FS47Sound O;O.Gain=float(FMath::Clamp(B.Gain,0.,2.));O.Rate=float(FMath::Clamp(B.Rate,.25,4.));O.Lp=float(FMath::Max(0.,B.Lp));O.When=float(FMath::Max(0.,B.Delay));
  if(bAt)O.At=At;else if(bPrinter)O.At=PrinterAt;
  if(!bPrinter&&B.Who==TEXT("radio"))O.Dest=TEXT("radio");
  else if(!bPrinter&&B.Who==TEXT("cb")){if(!FS47FieldRadio::CbAtHand(M)){Log(TEXT("not heard: no CB at hand"));break;}O.Dest=TEXT("radioBus");O.Lp=2600;}
  else if(!bPrinter&&B.Who==TEXT("walkie")){if(!M->FieldRadio||!M->FieldRadio->Owned()){Log(TEXT("not heard: no walkie"));break;}O.Lp=2200;O.Gain*=.7f;}
  const FS47Play Played=M->Audio->Sfx(bPrinter?FString(TEXT("printer")):Name,O);
  if(Played&&B.Stop>0&&M->Audio->Ctx.IsValid())Played.Src->Stop(M->Audio->Ctx->CurrentTime()+B.Stop);
  if(bPrinter&&!Text.IsEmpty()&&M->UI)M->UI->Toast(Text,float(B.Secs>0?B.Secs:4));
  Log(bPrinter?FString(TEXT("the rack")):Name);
  break;
 }
 case ES47Beat::Tone:
  if(!M->Audio)break;
  for(int32 K=0;K<FMath::Clamp(B.Repeat,1,32);++K)M->Audio->Beep(float(B.Hz),float(B.Secs>0?B.Secs:.08),float(B.Gain),float(FMath::Max(0.,B.Delay)+K*FMath::Max(0.,B.Every)),B.Kind);
  Log(FString::Printf(TEXT("%.0f Hz x%d"),B.Hz,B.Repeat));
  break;
 case ES47Beat::Light:
  // EVENT-VOCAB-20261204: town is "town:lamps pulse", lamp is "flashlight flicker <secs> <strength>" (the runner keeps the time, as before)
  if(B.Kind==TEXT("town"))
  {
   FString What;
   S47WorldCmd::Apply(M,Cmd(TEXT("town"),TEXT("lamps"),ES47Verb::Pulse),&What);
   Log(What);
  }
  else if(B.Kind==TEXT("lamp"))
  {
   FString What;
   const double Secs=B.Secs>0?B.Secs:1.5;
   if(S47WorldCmd::Apply(M,Cmd(TEXT("flashlight"),FString(),ES47Verb::Flicker,Secs,FMath::Clamp(B.Strength,0.,1.)),&What))LampLeft=FMath::Max(LampLeft,Secs);
   Log(What);
  }
  else Log(Sign(TEXT(""))?TEXT("the gear"):TEXT("no signs here"));
  break;
 case ES47Beat::Tv:
  if(M->Audio)M->Audio->TvHiss(bAt?TOptional<FVector>(At):TOptional<FVector>());
  if(B.Secs>0&&B.Strength>0)Sign(TEXT(":tv"));
  Log(TEXT(""));
  break;
 case ES47Beat::Line:
 {
  bool bSaid=false;
  if(B.Who==TEXT("dale"))bSaid=M->FieldRadio&&M->FieldRadio->Message(FString(TEXT("DALE: "))+Text);
  else if(B.Who==TEXT("voice"))bSaid=M->FieldRadio&&M->FieldRadio->Message(Text);
  else if(B.Who==TEXT("cb"))bSaid=FS47FieldRadio::CbSay(M,{Text},TEXT("man"));
  else if(B.Who==TEXT("radio")&&M->Radio&&F)
  {
   const TSharedPtr<FS47Station>* St=M->Radio->Stations.Find(TEXT("caliche"));
   bSaid=St&&St->IsValid()&&(*St)->CutIn({FS47RadioLine(Text,TEXT("host"),TEXT("the host"))},FMath::Fmod(F->Clock(),86400.))>0;
  }
  Log(bSaid?B.Who:B.Who+TEXT(": not heard (no set, or busy)"));
  break;
 }
 // BURST-FOLLOW-20261115: the log says the words put up (it said nothing, and Tom's log read as an empty toast)
 case ES47Beat::Thought:
  if(M->UI)M->UI->Thought(Text,float(B.Secs>0?B.Secs:4.5));
  Log(TEXT("\"")+Text+TEXT("\""));
  break;
 case ES47Beat::Toast:
  if(M->UI)M->UI->Toast(Text,float(B.Secs>0?B.Secs:4));
  Log(TEXT("\"")+Text+TEXT("\""));
  break;
 case ES47Beat::Evidence:
  if(!F)break;
  if(R.Ctx.bKeep){F->RecordEvidence(Key,Text);Log(Key);}
  else{if(M->UI)M->UI->Toast(FString::Printf(TEXT("(F10: the finding %s is not kept in a real game)"),*Key),3);Log(TEXT("F10: not kept"));}
  break;
 case ES47Beat::Map:
  if(F&&F->Places&&FS47Places::Def(Name)){F->Places->Hear(Name);Log(Name);}
  else Log(Name.IsEmpty()?FString(TEXT("no place")):Name+TEXT(": not a place on the map"));
  break;
 case ES47Beat::Prop:
 case ES47Beat::Show:
 case ES47Beat::Hide:
 {
  if(B.Do!=ES47Beat::Prop)
  {
   // EVENT-VOCAB-20261204: show and hide are "node:<key> on" and "off" (the old names stay the beats' names)
   FString What;
   S47WorldCmd::Apply(M,Cmd(TEXT("node"),Name,B.Do==ES47Beat::Show?ES47Verb::On:ES47Verb::Off),&What);
   Log(What);
   break;
  }
  const int32 Node=M->Web?M->Web->Handle(Name):-1;
  if(Node<0){Log(Name+TEXT(": not in this scene"));break;}
  if(const FS47WebNode* N=M->Web->Node(Node))M->Web->SetPosition(Node,B.bTo?B.By:N->P+B.By);
  Log(Name);
  break;
 }
 case ES47Beat::Shake:
  if(M->Player)M->Player->Shake=FMath::Max(M->Player->Shake,FMath::Clamp(B.Strength,0.,1.));
  Log(TEXT(""));
  break;
 case ES47Beat::CameraSnap:
 {
  // N1110: the sting first (it is the sight that hits: whatever was heard last, as F10's audition), then the view toward the point.
  FString What;
  if(R.Ctx.bNoSnap){Log(TEXT("left out: not the hour for it yet"));break;}
  if(!B.Kind.IsEmpty()&&M->FieldRadio)
  {
   const int32 Scare=B.Kind==TEXT("soft")?int32(FS47EncounterSound::EScare::Soft):B.Kind==TEXT("hard")?int32(FS47EncounterSound::EScare::Hard):B.Kind==TEXT("braam")?int32(FS47EncounterSound::EScare::Braam):int32(FS47EncounterSound::EScare::Swell);
   What=M->FieldRadio->Scare(Scare,1.,true)?B.Kind+TEXT(" hit, "):B.Kind+TEXT(" hit missing (no file), ");
  }
  if(!bAt){Log(What+TEXT("no point to look at"));break;}
  if(R.Ctx.bOwnFind){Log(What+TEXT("the view is left to the player"));break;} // PHOTO-OWN-20261120
  FS47CameraSnap S;S.At=At;S.Fov=B.Fov;S.In=B.In;S.Hold=B.Hold;S.Out=B.Out;S.Shake=FMath::Clamp(B.Strength,0.,1.);
  FString Why;
  Log(What+(Snap(S,Why)?FString::Printf(TEXT("the view to %.0f degrees for %.1f s"),B.Fov,B.In+B.Hold+B.Out):TEXT("the view stays: ")+Why));
  break;
 }
 case ES47Beat::Shot:
 {
  // SHOT-BEAT-01: the same camera shot as the scripted events' (FS47ShotCamera: Camera moments and Head motion settings, no cut, the
  // player never moved). No eye: the player's own head. A refused shot is one line and the beats go on.
  FS47ShotSpec Spec;
  FVector Aim=FVector::ZeroVector;
  bool bAim=false;
  if(B.Look.IsSet()){Aim=B.Look.GetValue();bAim=true;}
  else if(!B.Point.IsEmpty()){FS47Beat Named=B;Named.Pos.Reset();bAim=PosOf(Named,R,Aim);} // (the named point; pos is the eye here)
  else if(!Name.IsEmpty()&&M->Web){const FS47Obj O=M->Web->Obj(Name);if(O){Aim=O.WorldPosition();bAim=true;}}
  if(!bAim||!M->Player){Log(TEXT("left out: nothing to look at"));break;}
  Spec.EyeA=B.Pos.IsSet()?B.Pos.GetValue():FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  Spec.EyeB=B.Pos2.IsSet()?B.Pos2.GetValue():Spec.EyeA;Spec.Target=Aim;
  Spec.FovA=B.Fov;Spec.FovB=B.Fov2>0?B.Fov2:B.Fov;
  Spec.Secs=B.Secs;Spec.In=B.In;Spec.Out=B.Out;
  Spec.bMove=B.Pos2.IsSet()||Spec.FovB!=Spec.FovA;
  if(!ShotCam)ShotCam=MakeShared<FS47ShotCamera>(M);
  FString Why;
  Log(ShotCam->Start(Spec,Why)?FString::Printf(TEXT("%.0f to %.0f degrees, %.1f s"),Spec.FovA,Spec.FovB,Spec.Secs):TEXT("the view stays: ")+Why);
  break;
 }
 case ES47Beat::Silence:
 {
  // N1110 (SOUNDSCAPE): the night's own bed (crickets, wind, the far-off ones) drops at once and comes back slowly after secs.
  FS47Ambience* Bed=M->Audio?M->Audio->Night.Get():nullptr;
  if(Bed)Bed->Hush(FMath::Clamp(B.Secs,.5,30.),FMath::Clamp(B.Strength,0.,1.),.12,3.5);
  Log(Bed?FString::Printf(TEXT("the night holds still for %.1f s"),B.Secs):FString(TEXT("no night bed here")));
  break;
 }
 case ES47Beat::Tube:
 {
  // N1110 (PLAY-31-34): a control room ceiling tube sparks and goes out for good. The light follows the saved break (FS47FreeformSession::
  // TubeBroken, read by AS47Web::TubeLit); an F10 run keeps nothing, so the tube only crackles.
  // {"beat":"tube","next":2}: the next still-working tubes of 2 to 7, lowest first, so each sabotage darkens the room a little more.
  TArray<int32> Hit;
  if(F&&B.Tube<0&&B.Next>=1&&B.Next<=6)Hit=F->NextTubes(B.Next);
  else if(F&&B.Tube>=2&&B.Tube<=7&&!F->TubeBroken(B.Tube))Hit.Add(B.Tube);
  else if(!F||B.Tube<2||B.Tube>7){Log(TEXT("no such tube"));break;}
  for(const int32 K:Hit)
  {
   // PLAY-31-34 (14 Nov): "kind": "worn", a tube burned out of age: one spark, dark until the day shift's new one at 08:00, and a
   // line on tonight's night log (FS47NightLog::Note). Else put out for good, as a sabotage does.
   const bool bWorn=B.Kind==TEXT("worn");
   if(R.Ctx.bKeep&&bWorn&&F->WearTube(K,F->Day())&&F->NightLog)F->NightLog->Note(K==2?TEXT("A ceiling tube over the middle of the control room burned out. Left for the day shift."):TEXT("A ceiling tube in the control room burned out. Left for the day shift."));
   else if(R.Ctx.bKeep&&!bWorn)F->BreakTube(K);
   if(M->Audio&&FS47FieldRadio::InSaroBuilding(M))
   {
    // The spark sounds at the tube itself (AS47Web::TubeLocation): the wall switch's snap (Audio/Raw switch.wav) as the
    // arc goes, and the bought short radio crackle (Licensed/Raw radio_crackle_short.wav) as its fizz. Without that file
    // (a build without the bought library) the old synthesised crackle stands in, unplaced.
    const FVector TubeAt=M->Web?M->Web->TubeLocation(K):FVector::ZeroVector;
    M->Audio->Play(TEXT("switch"),.7f,TubeAt,.8f);
    if(M->Audio->HasRecording(TEXT("radio_crackle_short")))M->Audio->Play(TEXT("radio_crackle_short"),.45f,TubeAt,1.15f);
    else for(int32 J=0;J<10;++J)M->Audio->Beep(float(900+((J*7919+K*131)%1700)),float(.02+.01*(J%3)),.05f,float(J*.045+(J%2)*.03),TEXT("sawtooth"));
   }
   if(!R.Ctx.bKeep&&M->UI)M->UI->Toast(FString::Printf(TEXT("(F10: tube %d crackles but is not put out in a real game)"),K),3);
   Log(FString::Printf(TEXT("tube %d sparks and is out"),K));
  }
  if(Hit.IsEmpty())Log(B.Next>0?TEXT("no working tube is left to put out"):FString::Printf(TEXT("tube %d was already out"),B.Tube));
  break;
 }
 case ES47Beat::Cmd:
 {
  // EVENT-VOCAB-20261204: one world command, its words filled ({...}), through the one dispatcher (S47WorldCmd.h).
  FString What;
  S47WorldCmd::ApplyText(M,S47EventScript::Fill(B.Cmd,R.Ctx.Words),FString(TEXT("event:"))+R.S.Id,&What);
  Log(B.Cmd+TEXT(": ")+What);
  break;
 }
 case ES47Beat::Flag:
 case ES47Beat::Start:
 case ES47Beat::Clock:
 case ES47Beat::Objective:
 case ES47Beat::Scene:
 case ES47Beat::Telex:
 case ES47Beat::End:
 {
  // STORY-ON-FREEFORM-01 (step 4): the story's own beats were the story director's (removed with Story, G2-20261119): they do nothing.
  Log(TEXT("left out: no story director"));
  break;
 }
 default:break;
 }
}

bool FS47EventBeats::Snap(const FS47CameraSnap& S,FString& Why)
{
 if(!M){Why=TEXT("no game");return false;}
 if(!Camera)Camera=MakeShared<FS47CameraMoment>(M);
 return Camera->Start(S,Why);
}

void FS47EventBeats::TickShot(){if(ShotCam)ShotCam->Tick();}

bool FS47EventBeats::DevRun(const FString& Id,FString& Why)
{
 const FS47EventScript* S=S47EventScript::Find(Id);
 if(!S){Why=TEXT("no script ")+Id;return false;}
 if(!M||!M->Freeform||!M->Freeform->Active()){Why=TEXT("not in Freeform");return false;}
 FS47EventCtx Ctx;
 // A real game keeps nothing of an F10 run; a developer's run keeps what it records.
 Ctx.bKeep=M->Flow&&M->Flow->bDevRun;
 // Sample words where the event's code would give its own.
 const FS47FreeformSession* F=M->Freeform.Get();
 Ctx.Words.Add(TEXT("az"),TEXT("120"));Ctx.Words.Add(TEXT("spread"),TEXT("18"));Ctx.Words.Add(TEXT("target"),FString());Ctx.Words.Add(TEXT("target_title"),TEXT("The windmill on the Baca lease"));
 Ctx.Words.Add(TEXT("burst_night"),FString::FromInt(F->Day()));
 // (N1110-5: and for the stages of horizon_figure, figure_near, landing and car_light)
 Ctx.Words.Add(TEXT("dir"),TEXT("north-east"));Ctx.Words.Add(TEXT("place"),TEXT("the open ground"));Ctx.Words.Add(TEXT("seen"),TEXT("a figure stood off to one side, about 60 metres off, dead still."));
 Ctx.Words.Add(TEXT("end"),TEXT(" I walked away fast and kept walking."));Ctx.Words.Add(TEXT("landing_night"),FString::FromInt(F->Day()));Ctx.Words.Add(TEXT("outcome"),TEXT(" I stayed in the cab, and after about twenty seconds it went up."));
 // (N1110: a point a camera moment looks at is put six metres ahead, so that the snap is seen to turn)
 if(M->Player)for(const FString& P:S47EventScript::PointsOf(Id))
 {
  const bool bAhead=P==TEXT("eyes")||P==TEXT("figure")||P==TEXT("lights")||P==TEXT("roof");
  const FVector Ahead=bAhead?FVector(-FMath::Sin(M->Player->Yaw)*6,P==TEXT("lights")?4.:.6,-FMath::Cos(M->Player->Yaw)*6):FVector::ZeroVector;
  Ctx.Points.Add(P,FVector(M->Player->Pos.X,M->Player->FloorY+1,M->Player->Pos.Z)+Ahead);
 }
 if(!Start(*S,Ctx)){Why=TEXT("too many scripts playing");return false;}
 Why=FString::Printf(TEXT("%s, %d beats (%s)"),*Id,S->Beats.Num(),S->Source==TEXT("built in")?TEXT("built in"):TEXT("from its file"));
 return true;
}

void FS47EventBeats::AddDevLines()
{
 if(!M||!M->DevEvents)return;
 static const TCHAR* const Group=TEXT("Event scripts");
 US47Main* Main=M;
 const auto Have=[Main](const FString& Label){return Main->DevEvents->Events().ContainsByPredicate([&Label](const FS47DevEvents::FEvent& E){return E.Group==Group&&E.Label==Label;});};
 // The menu outlives a session: each line is added once.
 const FString Again=TEXT("Read the event scripts again");
 if(!LinesFor.Contains(Again))
 {
  LinesFor.Add(Again);
  if(!Have(Again))M->DevEvents->AddFreeform(Group,Again,TEXT("Content/Director/Events, Saved/Director/Events; a new file gets its own line"),[Main]
  {
   S47EventScript::Reload();
   if(Main->UI)Main->UI->Toast(FString::Printf(TEXT("Developer event: %d event scripts, %d refused%s."),S47EventScript::Library().Num(),S47EventScript::Refused().Num(),S47EventScript::Refused().Num()?*(TEXT(" (first: ")+S47EventScript::Refused().CreateConstIterator().Value()+TEXT(")")):TEXT("")),5);
  });
 }
 for(const FS47EventScript& S:S47EventScript::Library())
 {
  const FString Label=TEXT("Run: ")+S.Id;
  if(LinesFor.Contains(Label))continue;
  LinesFor.Add(Label);
  if(Have(Label))continue;
  const FString Id=S.Id;
  M->DevEvents->AddFreeform(Group,Label,S.Name.IsEmpty()?FString(TEXT("its beats now, with sample words")):S.Name+TEXT("; its beats now, with sample words"),[Main,Id]
  {
   FS47ScriptPlayer* P=FS47ScriptPlayer::Of(Main);
   FS47EventBeats* Runner=P?P->EventBeats():nullptr;
   FString Why=TEXT("no runner here");
   const bool bOk=Runner&&Runner->DevRun(Id,Why);
   if(Main->UI)Main->UI->Toast(FString(TEXT("Developer event: "))+(bOk?TEXT("event script "):TEXT("not now: "))+Why,4);
  });
 }
}

// G2-20261119: the story text's helpers, moved here from FS47StoryDirector and FS47StoryScene when Story mode was removed.
bool S47EventScript::ParseNightHour(const FString& Text,double& OutHour)
{
 if(Text.Len()!=5||Text[2]!=TEXT(':'))return false;
 for(const int32 I:{0,1,3,4})if(!FChar::IsDigit(Text[I]))return false;
 const int32 Hours=(Text[0]-TEXT('0'))*10+(Text[1]-TEXT('0'));
 const int32 Minutes=(Text[3]-TEXT('0'))*10+(Text[4]-TEXT('0'));
 if(Hours>23||Minutes>59)return false;
 const double At=Hours+Minutes/60.;
 OutHour=At<8.?At+24.:At;
 return true;
}

bool S47EventScript::ValidFlagId(const FString& Id)
{
 if(Id.IsEmpty()||Id.Len()>MaxFlagIdLen)return false;
 for(const TCHAR C:Id)if(!((C>='a'&&C<='z')||(C>='0'&&C<='9')||C=='_'))return false;
 return true;
}

TArray<FString> S47EventScript::LintStoryText(const FString& Text)
{
 TArray<FString> Out;
 if(Text.TrimStartAndEnd().IsEmpty()){Out.Add(TEXT("is empty"));return Out;}
 if(Text.Len()>MaxStoryText)Out.Add(FString::Printf(TEXT("is longer than %d characters"),MaxStoryText));
 for(const TCHAR C:Text)
  if((C<0x20&&C!=TEXT('\n'))||(C>=0x7F&&C<=0x9F)||C==0xFFFD||(C>=0xD800&&C<=0xDFFF))
  {Out.Add(TEXT("has a character that does not print"));break;}
 // A short list: real people and other works the game must never name (Dale's temper is his own; no extracted game is used).
 static const TCHAR* const Banned[]={TEXT("kinski"),TEXT("greyhill"),TEXT("x-files"),TEXT("mulder"),TEXT("scully"),TEXT("spielberg"),TEXT("coca-cola"),TEXT("pepsi")};
 const FString Low=Text.ToLower();
 for(const TCHAR* Word:Banned)if(Low.Contains(Word)){Out.Add(FString::Printf(TEXT("names \"%s\", which the game must not use"),Word));break;}
 return Out;
}

bool S47EventScript::SceneKnown(const FString& Id)
{
 static FS47EveningPack Lookup;
 static bool bRead=false,bOk=false;
 if(!bRead){FString Error;bOk=Lookup.Initialize(Error);bRead=true;}
 return bOk&&Lookup.FindScene(Id)!=nullptr;
}
