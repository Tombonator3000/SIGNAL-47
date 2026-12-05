#include "S47Thoughts.h"
#include "HAL/PlatformTime.h"
#include "S47Dossier.h"
#include "S47FieldRadio.h"
#include "S47LoopLedger.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47M1Follow.h"
#include "S47UI.h"
#include "S47Weather.h"
#include "S47World.h"

// D46-5-20261110
namespace
{
 TAutoConsoleVariable<int32> CvQuietReal(TEXT("s47.thought.QuietReal"),1,
  TEXT("N-32: 1 the quiet-walkie thought needs 90 game minutes since his last line, no hail out and nothing queued; on the evening his bench is empty before the big night it comes after 25 minutes (own pool, no name). 0: after 20 game minutes, as before."));
}
namespace
{
 using FPool=TArray<FString>;
 const TMap<FString,FPool>& Pools()
 {
  static const TMap<FString,FPool> P=[]
  {
   TMap<FString,FPool> R;
   // Heard or felt as it starts.
   R.Add(TEXT("car_dies"),{TEXT("No. Not now."),TEXT("Come on. Come on."),TEXT("Everything just quit."),TEXT("That's not the battery.")});
   R.Add(TEXT("dogs_hush"),{TEXT("Why did the dogs stop?"),TEXT("Too quiet out there."),TEXT("Not a bark. Nothing."),TEXT("Even the dogs went quiet.")});
   R.Add(TEXT("phone_empty"),{TEXT("Hello? Hello?"),TEXT("Who was that?"),TEXT("Somebody was on the line."),TEXT("Nobody there. Again.")});
   R.Add(TEXT("town_blackout"),{TEXT("Whole town just went dark."),TEXT("Power's out. Great."),TEXT("Every window, gone at once."),TEXT("Now what?")});
   R.Add(TEXT("array_burst"),{TEXT("What was that on the trace?"),TEXT("That wasn't on the chart."),TEXT("The dishes picked up something."),TEXT("Is it the gear, or is it me?")});
   R.Add(TEXT("am_caller"),{TEXT("Who calls a radio at this hour?"),TEXT("What did he see out there?"),TEXT("Hope he's just had a few.")});
   R.Add(TEXT("cb_stranded"),{TEXT("Somebody's out there."),TEXT("Hope he's all right."),TEXT("Who's out on the road this late?")});
   R.Add(TEXT("cb_echo"),{TEXT("That's not right."),TEXT("That sounded familiar."),TEXT("Who is this?")});
   R.Add(TEXT("room6_tv"),{TEXT("Who left that on?"),TEXT("Just static. It's just static."),TEXT("Turn it off. Please.")});
   R.Add(TEXT("cinema_film"),{TEXT("Nobody's running that projector."),TEXT("Who's showing a picture at this hour?"),TEXT("The doors were locked.")});
   R.Add(TEXT("house_lit"),{TEXT("Nobody lives there."),TEXT("Whose light is that?"),TEXT("That house was dark."),TEXT("Was that on before?")});
   R.Add(TEXT("animals_flee"),{TEXT("What spooked them?"),TEXT("They felt it first."),TEXT("Whatever it was, they ran.")});
   R.Add(TEXT("car_light"),{TEXT("Headlights, but no engine."),TEXT("Is somebody following me?"),TEXT("Who's out here?")});
   R.Add(TEXT("dust_devil"),{TEXT("Wind. Just wind."),TEXT("Where did that come from?"),TEXT("Funny, there's no breeze.")});
   // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp): the nine at their places that hold the ground; the marks are found later.
   R.Add(TEXT("windmill_knock"),{TEXT("Who's working that pump at this hour?"),TEXT("There's no wind for that."),TEXT("That's the rod. Has to be the rod.")});
   R.Add(TEXT("school_swing"),{TEXT("Who's on the swings this late?"),TEXT("No wind. So what's moving it?"),TEXT("Kids. Has to be kids.")});
   R.Add(TEXT("mine_knock"),{TEXT("That's coming from the shaft."),TEXT("Rocks settling. Just rocks."),TEXT("Somebody down there?")});
   R.Add(TEXT("bay_door"),{TEXT("Who opened the bay?"),TEXT("The station's shut. Isn't it?"),TEXT("Wind caught it. Must have.")});
   R.Add(TEXT("cemetery_lamp"),{TEXT("Who visits graves at this hour?"),TEXT("Somebody with a lantern."),TEXT("A mourner. This late?")});
   R.Add(TEXT("shack_lamp"),{TEXT("Who's out at the line shack?"),TEXT("Somebody lit a lamp out there."),TEXT("A rider, maybe. This late?")});
   R.Add(TEXT("road_flare"),{TEXT("Somebody broke down?"),TEXT("A flare, and no car."),TEXT("Who sets a flare and leaves?")});
   // Seen, far or near; the hours decide what comes (S47NightTiers), these only say what a tired man says.
   R.Add(TEXT("landing"),{TEXT("Those lights. What are those?"),TEXT("I swear I saw something."),TEXT("That's no plane."),TEXT("Did anybody else see that?")});
   R.Add(TEXT("horizon_figure"),{TEXT("I swear I saw something."),TEXT("Probably a post. Probably."),TEXT("Too far off to be anybody.")});
   R.Add(TEXT("road_glimpse"),{TEXT("What was that in the road?"),TEXT("A deer. It was a deer."),TEXT("I swear I saw something.")});
   R.Add(TEXT("hitchhiker"),{TEXT("Who walks out here?"),TEXT("I swear I saw somebody."),TEXT("Don't stop. Don't stop.")});
   R.Add(TEXT("figure_near"),{TEXT("Is somebody out there?"),TEXT("No. Not again."),TEXT("I swear I saw something."),TEXT("Keep walking.")});
   R.Add(TEXT("big_night"),{TEXT("Okay. This is different."),TEXT("No. Not again."),TEXT("Everybody's seeing it tonight."),TEXT("Stay calm. Stay calm.")});
   // The places' own: a face at a window or a door, something over the ceiling, any noise.
   R.Add(TEXT("peek"),{TEXT("What was that noise?"),TEXT("Something at the window?"),TEXT("I'm just tired. That's all."),TEXT("Don't look. Don't look.")});
   R.Add(TEXT("roof"),{TEXT("Is somebody on the roof?"),TEXT("What was that noise?"),TEXT("Birds. Has to be birds.")});
   R.Add(TEXT("noise"),{TEXT("What was that noise?"),TEXT("Did you hear that?"),TEXT("I swear I heard something.")});
   // UI-20261112 (Tom): something found out on the land and kept; the clock passing two; a chart that does not agree; tired.
   R.Add(TEXT("find"),{TEXT("That goes in the book."),TEXT("Write it down. All of it."),TEXT("Huh. Would you look at that."),TEXT("Somebody ought to see this."),TEXT("Now who left that out here?"),TEXT("Worth the walk, I guess.")});
   // FIND-THOUGHT-20261115 (Tom): a plain place described for the first time is no find: a quiet line of its own, never "Would you look at that".
   R.Add(TEXT("place"),{TEXT("Just a place. Nothing in it."),TEXT("Nothing here but the wind."),TEXT("Quiet out here."),TEXT("Nothing out of the way.")});
   R.Add(TEXT("two"),{TEXT("Two o'clock. Should be in bed."),TEXT("Past two. The long hours now."),TEXT("Two already. Where did the night go?"),TEXT("Two in the morning. Nobody up but me.")});
   R.Add(TEXT("anomaly"),{TEXT("That's not supposed to be there."),TEXT("Count them again. Same number."),TEXT("The gear checks out. So what is it?"),TEXT("That's not on any chart I know."),TEXT("Okay. That one's not routine.")});
   R.Add(TEXT("tired"),{TEXT("Read that line again. It did not go in."),TEXT("Coffee. There has to be a pot somewhere."),TEXT("Long night. Longer than most."),TEXT("Should have slept this afternoon.")});
   // M5 (13 November): once a night out on foot, what the moon or the sand does to being seen (S47Weather::NightThoughtKey)
   R.Add(TEXT("moonbright"),{TEXT("Moon's bright. My shadow's on the dirt."),TEXT("Bright out. Anyone could see me here."),TEXT("Full moon. Stay off the open ground."),TEXT("Light enough to read by. Too light.")});
   R.Add(TEXT("moondark"),{TEXT("No moon. Can't see my own feet."),TEXT("Dark as a pocket out here."),TEXT("Black night. Nobody sees far in this."),TEXT("Nights like this, things move.")});
   R.Add(TEXT("sandnight"),{TEXT("Sand in the air. Can't see ten yards."),TEXT("Wind's got the sand up. Nobody sees far."),TEXT("Can't see past the fence posts.")});
   R.Add(TEXT("exhausted"),{TEXT("Eyes keep closing on their own."),TEXT("Just rest them a second. No."),TEXT("A cot would do. Anything flat."),TEXT("Can't think straight anymore."),TEXT("Dead on my feet.")});
   // MORE-THOUGHTS-20261115 (Tom, d74): the receiver crawling with part of the array down, and the take after a repair. They point
   // at the dishes, never at what is wrong with them.
   R.Add(TEXT("slow_rx"),{TEXT("This is crawling. Half the dishes must be down."),TEXT("Slow tonight. I should check the array."),TEXT("The count barely moves. Something's offline."),
    TEXT("Too slow. The array's not all there tonight."),TEXT("Molasses. Some dishes aren't pulling weight.")});
   // PLAYLOG-20261124 (Tom's play, day 1 10:14): the same, in daylight, without "tonight" (the array starts at twelve of 27, so it is true by day too)
   R.Add(TEXT("slow_rx_day"),{TEXT("This is crawling. Half the dishes must be down."),TEXT("Slow today. I should check the array."),TEXT("The count barely moves. Something's offline."),
    TEXT("Too slow. The array's not all there today."),TEXT("Molasses. Some dishes aren't pulling weight.")});
   R.Add(TEXT("rx_better"),{TEXT("Better. That was it."),TEXT("There. Now it's moving."),TEXT("That's more like it.")});
   // The everyday ones (Ambient): a take ending, a card filed, back from the land, three o'clock, rain, a quiet walkie, fresh marks.
   R.Add(TEXT("take_clean"),{TEXT("Clean take. Nothing to write home about."),TEXT("Routine. Just how I like it."),TEXT("Textbook. Off to the printer.")});
   R.Add(TEXT("take_odd"),{TEXT("That one didn't sound right."),TEXT("I'll want to hear that again."),TEXT("Funny. The tape never sounds like that.")});
   R.Add(TEXT("filed"),{TEXT("One more off the pile."),TEXT("Filed. Nobody can say I sat on my hands."),TEXT("Signed, stamped, gone.")});
   R.Add(TEXT("back"),{TEXT("Back inside. Lock the door."),TEXT("Good to see the lights on."),TEXT("Back. Nothing moved. I think.")});
   R.Add(TEXT("three"),{TEXT("Three o'clock. Just me and the hum."),TEXT("Nobody for miles. Just me."),TEXT("The whole valley's asleep but me.")});
   R.Add(TEXT("rain"),{TEXT("Rain. Out here. Would you believe it."),TEXT("Smell that? Rain on the dirt."),TEXT("The roads are going to be soup.")});
   R.Add(TEXT("walkie_quiet"),{TEXT("Dale's been quiet a long while."),TEXT("Nothing on the walkie. Not a word."),TEXT("Is this thing even on?")});
   // N-32: the same quiet on the evening before the big night, when the other end is empty: no name
   R.Add(TEXT("walkie_hush"),{TEXT("Nothing on the walkie. Not even a click."),TEXT("The other end is empty tonight."),TEXT("Just hiss. Nobody is picking up.")});
   // M1-FOLLOW-20261122: what a small sound at SARO (a tap, a ring, a creak, a hush) leaves in the player's head once it has been written down: no marks, a sound
   R.Add(TEXT("heard_small"),{TEXT("Noted. Whatever that was."),TEXT("Not the wind. Pencil it in."),TEXT("Nobody there. I'd still swear to it.")});
   R.Add(TEXT("trace_first"),{TEXT("Fresh. Those weren't here yesterday."),TEXT("Those marks are new. Real new."),TEXT("Something was here tonight.")});
   return R;
  }();
  return P;
 }
 int32 Last_(const FString& K,int32 Set=-2)
 {
  static TMap<FString,int32> L;
  if(Set>=-1){L.Add(K,Set);return Set;}
  const int32* F=L.Find(K);return F?*F:-1;
 }
 double LastAt=-1e9,LastAmbientAt=-1e9;
 // UI-20261112: the thoughts that wait (Later), and the clock as it was a frame ago for 02:00 (per session: a new game starts over)
 struct FDue{FString Key;double After=0,Life=150;};
 TArray<FDue> Due;
 const void* ClockOf=nullptr;
 double PrevClock=-1;
 int32 TwoNight=0;
 // MORE-THOUGHTS-20261115: what the receiver and the night were a frame ago (per session, like the clock above)
 struct FThoughtWatch
 {
  TMap<FString,uint8> Stages;   // each job's stage as last seen
  FString SlowTake;             // the job whose take had the slow thought (cleared as the take ends)
  double SlowClock=-1e9,SaidRate=-1,AwayFor=0,StartClock=0;
  int32 ThreeNight=0,RainDay=-1,WalkieNight=0;
  int32 SlowWeek=0; // LOOP-ARRAYPULLS-20261124: the week of nights the slow thought was last said (0 never)
  bool bWasSaro=true,bTraceSaid=false;
 } ThoughtWatch;
 void WatchNight(US47Main* M,FS47FreeformSession& F,double Clock);
}

namespace S47Thoughts
{
 const TArray<FString>& Pool(const FString& Key)
 {
  static const TArray<FString> None;
  const FPool* P=Pools().Find(Key);return P?*P:None;
 }
 const TArray<FString>& Keys()
 {
  static TArray<FString> K;
  if(K.Num()==0)Pools().GetKeys(K);
  return K;
 }
 int32 PickIndex(int32 Count,int32 Last,double Roll)
 {
  if(Count<=0)return -1;
  if(Count==1)return 0;
  // Roll over the lines but the last one shown.
  const int32 N=Count-1;
  int32 I=FMath::Clamp(int32(FMath::Clamp(Roll,0.,.9999)*N),0,N-1);
  if(Last>=0&&Last<Count&&I>=Last)++I;
  return I;
 }
 bool May(double NowReal,double LastReal){return NowReal-LastReal>=Cooldown;}
 bool Think(US47Main* M,const FString& Key)
 {
  if(!IsValid(M)||!M->UI||M->ModalOpen())return false;
  const FPool& P=Pool(Key);if(P.Num()==0)return false;
  const double Now=FPlatformTime::Seconds();
  const bool bAmbient=Ambient(Key);
  if(!MayKind(bAmbient,Now,LastAt,LastAmbientAt))return false;
  const int32 I=PickIndex(P.Num(),Last_(Key),FMath::FRand());
  if(I<0)return false;
  LastAt=Now;Last_(Key,I);if(bAmbient)LastAmbientAt=Now;
  M->UI->Thought(P[I],4.f);
  UE_LOG(LogTemp,Display,TEXT("S47: thought (%s): %s"),*Key,*P[I]);
  return true;
 }
 bool ThinkLine(US47Main* M,const FString& Line,const TCHAR* Tag)
 {
  // REVIEW (14 Nov): not while the night is held either (the queue in Step waits for the same)
 if(!IsValid(M)||!M->UI||M->ModalOpen()||Line.IsEmpty()||M->Mode!=US47Main::EMode::Play||(M->IsFreeform()&&M->Freeform&&M->Freeform->Held()))return false;
  const double Now=FPlatformTime::Seconds();
  if(!May(Now,LastAt))return false;
  LastAt=Now;
  M->UI->Thought(Line,4.f);
  UE_LOG(LogTemp,Display,TEXT("S47: thought (%s): %s"),Tag?Tag:TEXT("line"),*Line);
  return true;
 }
 const TCHAR* TiredKey(double Tired){return !FMath::IsFinite(Tired)||Tired<=TiredFrom?TEXT(""):Tired<ExhaustedFrom?TEXT("tired"):TEXT("exhausted");}
 const TCHAR* FindKey(const FString& Id)
 {
  // what was found by going there: a place, what a place shows, a trace on the ground. Not the desk's records, a case's, or lost time.
  if(Id.StartsWith(TEXT("taken-"))||Id.Contains(TEXT("needle")))return TEXT("");
  if(Id.Contains(TEXT("_trace")))return TEXT("find");
  if(!Id.StartsWith(TEXT("place_")))return TEXT("");
  // "place_<id>" alone is the place described the first time: "place". What the visit then shows (marks, a moved thing, night, an
  // unsettled needle), a carcass and the balloon's records are real finds: "find".
  const FString Rest=Id.Mid(6);
  for(const TCHAR* Mark:{TEXT("_moved"),TEXT("_night"),TEXT("_unsettled"),TEXT("_daylight")})if(Rest.Contains(Mark))return TEXT("find");
  return Rest==TEXT("cow")||Rest.StartsWith(TEXT("balloon_"))?TEXT("find"):TEXT("place");
 }
 bool PassedHour(double Prev,double Now,int32 Hour)
 {
  if(!FMath::IsFinite(Prev)||!FMath::IsFinite(Now)||Prev<0||Now<=Prev||Now-Prev>600||Hour<0||Hour>23)return false;
  const double At=Hour*3600.;
  return FMath::FloorToDouble((Prev-At)/86400.)<FMath::FloorToDouble((Now-At)/86400.);
 }
 bool PassedTwo(double Prev,double Now){return PassedHour(Prev,Now,2);}
 bool Slow(double Rate){return FMath::IsFinite(Rate)&&Rate>0&&Rate<SlowRate;}
 bool SlowSays(bool bIntegrating,double Rate,double Elapsed,bool bSaidThisTake,double ClockNow,double LastSlowClock)
 {
  return bIntegrating&&Slow(Rate)&&FMath::IsFinite(Elapsed)&&Elapsed>=SlowAfter&&!bSaidThisTake&&FMath::IsFinite(ClockNow)&&ClockNow-LastSlowClock>=SlowGapClock;
 }
 const TCHAR* SlowKey(double Clock)
 {
  const double Hour=FMath::IsFinite(Clock)?FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.:0.;
  return Hour>=6&&Hour<19?TEXT("slow_rx_day"):TEXT("slow_rx");
 }
 bool Better(double SaidRate,double RateNow)
 {
  if(!FMath::IsFinite(SaidRate)||!FMath::IsFinite(RateNow)||SaidRate<=0||RateNow<=SaidRate)return false;
  return RateNow>=SaidRate+BetterBy||!Slow(RateNow);
 }
 bool Ambient(const FString& Key)
 {
  static const TSet<FString> A={TEXT("take_clean"),TEXT("take_odd"),TEXT("filed"),TEXT("back"),TEXT("three"),TEXT("rain"),TEXT("walkie_quiet"),TEXT("walkie_hush"),TEXT("trace_first"),TEXT("heard_small")};
  return A.Contains(Key);
 }
 bool QuietDue(double Since,bool bHush,bool bHailing,int32 Waiting,bool bReal)
 {
  if(!bReal)return Since>=WalkieQuiet;
  if(bHailing||Waiting>0)return false;
  return Since>=(bHush?WalkieQuietHush:WalkieQuietLong);
 }
 bool MayKind(bool bAmbient,double NowReal,double LastAny,double LastAmbient){return May(NowReal,LastAny)&&(!bAmbient||NowReal-LastAmbient>=AmbientGap);}
 const TCHAR* StageKey(uint8 Was,uint8 Now,bool bAnomaly)
 {
  using EStage=FS47FreeformSession::EJobStage;
  if(Was==Now)return TEXT("");
  if(Was==uint8(EStage::Integrating)&&Now==uint8(EStage::Chart))return bAnomaly?TEXT("take_odd"):TEXT("take_clean");
  if(Was==uint8(EStage::Integrating)&&Now==uint8(EStage::Recorded))return bAnomaly?TEXT("take_odd"):TEXT("take_clean"); // LOOP-SIMPLE-20261124: a routine take kept by itself (s47.loop.AutoFile)
  if(Now==uint8(EStage::Filed)&&Was<Now)return TEXT("filed");
  return TEXT("");
 }
 void Found(const FString& Id)
 {
  const FString Key=FindKey(Id);
  if(Key.IsEmpty())return;
  // M1-FOLLOW-20261122: a small sound's own line is a sound, never "fresh marks": its own thought, a couple of seconds after the line
  if(S47M1::Follow()&&Id.StartsWith(TEXT("small_trace_d"))){Later(TEXT("heard_small"),2.);return;}
  if(!ThoughtWatch.bTraceSaid&&Id.Contains(TEXT("_trace"))){ThoughtWatch.bTraceSaid=true;Later(TEXT("trace_first"));return;}
  Later(Key);
 }
 void Later(const FString& Key,double After)
 {
  if(Pool(Key).Num()==0||Due.ContainsByPredicate([&](const FDue& D){return D.Key==Key;}))return;
  if(Due.Num()>=4)Due.RemoveAt(0);
  FDue D;D.Key=Key;D.After=FMath::Max(0.,After);Due.Add(D);
 }
 void Step(US47Main* M,double Dt)
 {
  if(!IsValid(M)||!FMath::IsFinite(Dt)||Dt<=0)return;
  S47M1Follow::Step(M,Dt); // M1-FOLLOW-20261122: a small sound's line and mark, a few seconds after its cue
  const bool bFree=M->IsFreeform()&&M->Freeform;
  if(bFree)
  {
   const double Clock=M->Freeform->Clock();
   if(ClockOf!=M->Freeform.Get()){ClockOf=M->Freeform.Get();PrevClock=Clock;TwoNight=0;Due.Reset();ThoughtWatch=FThoughtWatch();ThoughtWatch.StartClock=Clock;}
   if(PassedTwo(PrevClock,Clock))
   {
    const int32 Night=FS47FreeformSession::NightOf(Clock);
    if(Night!=TwoNight){TwoNight=Night;Later(TEXT("two"),2.);}
   }
   WatchNight(M,*M->Freeform,Clock); // MORE-THOUGHTS-20261115
   PrevClock=Clock;
   M->Freeform->DossierHabitStep(); // EVIDENCE-DOSSIER slice 3: a file's dark hour coming up, on a night out
  }
  else if(ClockOf){ClockOf=nullptr;Due.Reset();}
  if(Due.Num()==0||M->Mode!=US47Main::EMode::Play||M->ModalOpen()||(bFree&&M->Freeform->Held()))return;
  for(int32 I=0;I<Due.Num();)
  {
   FDue& D=Due[I];
   if((D.After-=Dt)>0){++I;continue;}
   // its turn: said if the cooldown allows (an everyday one: and the longer gap); otherwise it waits a while for it and is then let go
   if(MayKind(Ambient(D.Key),FPlatformTime::Seconds(),LastAt,LastAmbientAt)){const FString Key=D.Key;Due.RemoveAt(I);Think(M,Key);continue;}
   if((D.Life-=Dt)<=0){Due.RemoveAt(I);continue;}
   ++I;
  }
 }
 double DriftAngle(double LastDeg,double Roll)
 {
  const double L=FMath::IsFinite(LastDeg)?LastDeg:0.;
  const double A=FMath::Fmod(L+DriftApart+FMath::Clamp(Roll,0.,1.)*(360.-2.*DriftApart),360.);
  return A<0?A+360.:A;
 }
 FVector2D DriftOffset(double Deg,double K,bool bStill)
 {
  if(bStill||!FMath::IsFinite(Deg))return FVector2D::ZeroVector;
  const double X=FMath::Clamp(K,0.,1.),E=X*X*(3.-2.*X),R=FMath::DegreesToRadians(Deg);
  return FVector2D(FMath::Cos(R),FMath::Sin(R))*DriftPx*E;
 }
 bool SelfTest(TArray<FString>& Lines)
 {
  bool bOk=true;
  auto Check=[&](bool C,const FString& What){Lines.Add(FString(C?TEXT("PASS "):TEXT("FAIL "))+What);bOk&=C;};
  static const TCHAR* const Banned[]={TEXT("47"),TEXT("1947"),TEXT("cable"),TEXT("tomas"),TEXT("taken"),TEXT("silhouette"),TEXT("8.15"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("martian"),TEXT("third")};
  FString Bad;int32 Lines_=0;bool bSize=true,bShort=true;
  for(const FString& K:Keys())
  {
   const FPool& P=Pool(K);Lines_+=P.Num();
   if(P.Num()<3||P.Num()>6)bSize=false;
   TSet<FString> Seen;
   for(const FString& L:P)
   {
    if(L.Len()>MaxLen||L.Len()<8||L.TrimStartAndEnd()!=L||S47Thought::Is(L)){bShort=false;Bad=L;}
    if(Seen.Contains(L)){bShort=false;Bad=L;}
    Seen.Add(L);
    const FString Lo=L.ToLower();
    for(const TCHAR* B:Banned)if(Lo.Contains(B))Bad=L;
    for(const TCHAR C:L)if(C<32||C>126)Bad=L;
    // a standalone capital C is a spoiler too
    for(int32 X=0;X<L.Len();++X)if(L[X]=='C'&&(X==0||!FChar::IsAlpha(L[X-1]))&&(X+1>=L.Len()||!FChar::IsAlpha(L[X+1])))Bad=L;
   }
  }
  Check(Keys().Num()>=20&&bSize,FString::Printf(TEXT("D46-5: %d pools of 3 to 6 lines (%d lines)"),Keys().Num(),Lines_));
  Check(bShort,TEXT("D46-5: every line is short, plain, once in its pool: ")+Bad);
  Check(Bad.IsEmpty(),TEXT("D46-5: no spoiler word, no odd character: ")+Bad);
  // the cooldown and the pick
  Check(!May(100.,60.)&&May(150.,60.)&&May(1e6,-1e9),TEXT("D46-5: one thought in 90 real seconds"));
  bool bPick=true;
  for(int32 N=2;N<=6;++N)for(int32 L=-1;L<N;++L)for(int32 R=0;R<=10;++R){const int32 I=PickIndex(N,L,R/10.);if(I<0||I>=N||I==L)bPick=false;}
  Check(bPick&&PickIndex(0,-1,.5)==-1&&PickIndex(1,0,.5)==0,TEXT("D46-5: a pick is in range and never the last line"));
  Check(Pool(TEXT("no_such")).Num()==0&&Pool(TEXT("peek")).Num()>0&&!Think(nullptr,TEXT("peek")),TEXT("D46-5: unknown key or no game: nothing"));
  // UI-20261112: the new occasions
  bool bNew=true;
  for(const TCHAR* K:{TEXT("find"),TEXT("place"),TEXT("two"),TEXT("anomaly"),TEXT("tired"),TEXT("exhausted")})bNew&=Pool(K).Num()>=4;
  Check(bNew,TEXT("UI-1112: a pool of four or more for a find, two o'clock, a discrepancy, tired and exhausted"));
  Check(FString(TiredKey(.2)).IsEmpty()&&FString(TiredKey(TiredFrom)).IsEmpty()&&FString(TiredKey(.6))==TEXT("tired")&&FString(TiredKey(ExhaustedFrom))==TEXT("exhausted")&&FString(TiredKey(1.))==TEXT("exhausted"),
   TEXT("UI-1112: tired over .55, exhausted from .8, nothing under"));
  Check(FString(FindKey(TEXT("place_windmill")))==TEXT("place")&&FString(FindKey(TEXT("place_saucer_rock")))==TEXT("place")&&FString(FindKey(TEXT("place_cow")))==TEXT("find")&&FString(FindKey(TEXT("place_tank_moved_d3")))==TEXT("find")&&FString(FindKey(TEXT("place_windmill_unsettled_d2")))==TEXT("find")
   &&!Pool(TEXT("place")).ContainsByPredicate([](const FString& L){return Pool(TEXT("find")).Contains(L);})&&FString(FindKey(TEXT("farm_trace_daylight_d3")))==TEXT("find")&&FString(FindKey(TEXT("place_trace_d2")))==TEXT("find")
   &&FString(FindKey(TEXT("taken-3-100"))).IsEmpty()&&FString(FindKey(TEXT("pulse-review"))).IsEmpty()&&FString(FindKey(TEXT("place_windmill_needle"))).IsEmpty()&&FString(FindKey(TEXT("carrier_saro"))).IsEmpty(),
   TEXT("UI-1112: a find is a place or a trace out on the land, not the desk's records or lost time"));
  const double Two=86400.+7200.;
  Check(PassedTwo(Two-1,Two+1)&&PassedTwo(7199.5,7200.)&&!PassedTwo(Two+1,Two+2)&&!PassedTwo(Two-3600,Two-1800)&&!PassedTwo(Two-3600,Two+3600)&&!PassedTwo(Two+1,Two-1)&&!PassedTwo(-1,Two),
   TEXT("UI-1112: two o'clock is passed once, while played; a rest that jumps over it is not it"));
  // MORE-THOUGHTS-20261115: the new lines pass the dossier's word check, and the receiver's slow thought comes only when it should
  {
   TArray<FString> All;for(const FString& K:Keys())All.Append(Pool(K));
   const FString Lint=S47Dossier::LintWords(All);
   Check(Lint.IsEmpty(),TEXT("MT-1115: every thought passes S47Dossier::LintWords: ")+Lint.Left(200));
   int32 New=0;bool bPools=true;
   for(const TCHAR* K:{TEXT("take_clean"),TEXT("take_odd"),TEXT("filed"),TEXT("back"),TEXT("three"),TEXT("rain"),TEXT("walkie_quiet"),TEXT("trace_first")}){New+=Pool(K).Num();bPools&=Pool(K).Num()>=3&&Ambient(K);}
   Check(bPools&&New>=15&&New<=25&&Pool(TEXT("slow_rx")).Num()>=4&&Pool(TEXT("slow_rx")).Num()<=6&&Pool(TEXT("rx_better")).Num()>=1&&!Ambient(TEXT("slow_rx"))&&!Ambient(TEXT("find")),
    FString::Printf(TEXT("MT-1115: %d everyday lines in eight pools, 4 to 6 slow-receiver lines, the slow one not held back as everyday"),New));
   // PLAYLOG-20261124: the slow thought by day has no "tonight" in it, by night it is the night's pool
   {
    bool bDayPlain=Pool(TEXT("slow_rx_day")).Num()>=4&&!Ambient(TEXT("slow_rx_day"));
    for(const FString& L:Pool(TEXT("slow_rx_day")))bDayPlain&=!L.ToLower().Contains(TEXT("tonight"))&&!L.ToLower().Contains(TEXT("night"));
    Check(bDayPlain&&FString(SlowKey(10*3600.+14*60.))==TEXT("slow_rx_day")&&FString(SlowKey(86400.+18.9*3600.))==TEXT("slow_rx_day")&&FString(SlowKey(19*3600.))==TEXT("slow_rx")
     &&FString(SlowKey(86400.+2*3600.))==TEXT("slow_rx")&&FString(SlowKey(5.9*3600.))==TEXT("slow_rx"),
     TEXT("PLAYLOG-1124: the slow-receiver thought at 10:14 says today, never tonight; from 19:00 to 06:00 the night's lines"));
   }
   // slow: the whole array or a light loss is not slow; a third of it gone is; blocked is not slow, it stops
   const double Full=1.,Light=650./702.,Half=.45;
   Check(!Slow(Full)&&!Slow(Light)&&!Slow(SlowRate)&&Slow(SlowRate-.01)&&Slow(Half)&&!Slow(0.)&&!Slow(-1.)&&!Slow(FMath::Sqrt(-1.)),
    TEXT("MT-1115: slow is a take more than 1.5 times its normal time, not a full or blocked array"));
   const double C0=5000.;
   Check(SlowSays(true,Half,5.,false,C0,-1e9)&&!SlowSays(false,Half,5.,false,C0,-1e9)&&!SlowSays(true,Full,5.,false,C0,-1e9)&&!SlowSays(true,Light,30.,false,C0,-1e9)
    &&!SlowSays(true,Half,1.,false,C0,-1e9)&&!SlowSays(true,Half,5.,true,C0,-1e9),
    TEXT("MT-1115: the slow thought comes in a slow take a few seconds in, not in a normal one, not before it has run, not twice a take"));
   Check(!SlowSays(true,Half,5.,false,C0+SlowGapClock-1.,C0)&&SlowSays(true,Half,5.,false,C0+SlowGapClock,C0)&&SlowGapClock>=600.,
    TEXT("MT-1115: at most one slow thought in ten minutes of the game's clock"));
   Check(Better(Half,Half+BetterBy)&&Better(Half,Full)&&Better(SlowRate-.01,SlowRate+.01)&&!Better(Half,Half+.01)&&!Better(Half,Half)&&!Better(-1.,Full)&&!Better(Half,Half-.1),
    TEXT("MT-1115: the faster take after a repair is felt once it is clearly faster, never with none said"));
   // the cap: an everyday one waits for the longer gap, a night's event only for the cooldown
   Check(MayKind(false,1000.,900.,990.)&&!MayKind(true,1000.,900.,990.)&&!MayKind(true,1000.,900.,1000.-AmbientGap+1.)&&MayKind(true,1000.,900.,1000.-AmbientGap)&&!MayKind(true,1000.,950.,0.)&&AmbientGap>=Cooldown,
    TEXT("MT-1115: an everyday thought at most once in three minutes, and never inside the 90-second cooldown"));
   using EStage=FS47FreeformSession::EJobStage;
   auto SK=[](EStage A,EStage B,bool bAn){return FString(StageKey(uint8(A),uint8(B),bAn));};
   Check(SK(EStage::Integrating,EStage::Chart,false)==TEXT("take_clean")&&SK(EStage::Integrating,EStage::Chart,true)==TEXT("take_odd")&&SK(EStage::Integrating,EStage::Recorded,true)==TEXT("take_odd")
    &&SK(EStage::Packet,EStage::Filed,false)==TEXT("filed")&&SK(EStage::Filed,EStage::Filed,false).IsEmpty()&&SK(EStage::Pointed,EStage::Integrating,false).IsEmpty()&&SK(EStage::Integrating,EStage::New,false).IsEmpty(),
    TEXT("MT-1115: a take ending clean or odd and a card filed have their thought; a take starting or broken off has none"));
   const double Three=86400.+3*3600.;
   Check(PassedHour(Three-1,Three+1,3)&&!PassedHour(Three+1,Three+2,3)&&!PassedHour(Three-3600,Three+3600,3)&&!PassedHour(Three-1,Three+1,2)&&!PassedHour(Three-1,Three+1,24),
    TEXT("MT-1115: three o'clock is passed once, while played"));
  }
  // the drift: a new way each time, a short way, nothing with reduced motion
  bool bApart=true,bNear=true;double LastWay=0;TSet<int32> Ways;
  for(int32 I=0;I<200;++I)
  {
   const double A=DriftAngle(LastWay,FMath::Frac(I*.61803398875));
   double Diff=FMath::Abs(A-LastWay);Diff=FMath::Min(Diff,360.-Diff);
   bApart&=A>=0&&A<360&&Diff>=DriftApart-1e-6;
   const FVector2D End=DriftOffset(A,1.,false),Mid=DriftOffset(A,.5,false);
   bNear&=FMath::IsNearlyEqual(End.Size(),DriftPx,1e-6)&&Mid.Size()<End.Size()&&Mid.Size()>0&&DriftOffset(A,0.,false).IsNearlyZero()&&DriftOffset(A,1.,true).IsNearlyZero();
   Ways.Add(int32(A/45.));LastWay=A;
  }
  Check(bApart&&Ways.Num()==8,FString::Printf(TEXT("UI-1112: the drift goes a new way each time, at least %.0f degrees from the last, all round (%d of 8 ways in 200)"),DriftApart,Ways.Num()));
  Check(bNear&&DriftPx<=60&&DriftSecs>=1.&&DriftSecs<=2.,TEXT("UI-1112: the drift is short and smooth, and none with reduced motion"));
  // M1-FOLLOW-20261122: a small sound's thought is its own, a sound, and passes the same word check
  Check(Pool(TEXT("heard_small")).Num()>=3&&Ambient(TEXT("heard_small"))&&S47Dossier::LintWords(Pool(TEXT("heard_small"))).IsEmpty()&&!Pool(TEXT("heard_small")).ContainsByPredicate([](const FString& L){return Pool(TEXT("trace_first")).Contains(L)||L.Contains(TEXT("mark"));}),
   TEXT("M1-FOLLOW-20261122: a small sound has its own thought pool, no trace line, no marks"));
  // N-32: the quiet walkie is felt only after a long silence; the hush evening is the one place it comes early; cvar 0 is the old 20 minutes
  Check(!QuietDue(1200.,false,false,0)&&!QuietDue(3000.,false,false,0)&&QuietDue(5400.,false,false,0)&&!QuietDue(5400.,false,true,0)&&!QuietDue(5400.,false,false,1)
   &&QuietDue(1500.,true,false,0)&&!QuietDue(1499.,true,false,0)&&!QuietDue(1500.,true,true,0)&&QuietDue(1200.,false,false,0,false)&&!QuietDue(1199.,false,false,0,false),
   TEXT("N-32: QuietDue false at 20 and 50 min, true at 90 min with no hail and nothing queued; with the hush true at 25 min; cvar off the old 20 min"));
  Check(Pool(TEXT("walkie_hush")).Num()>=3&&Ambient(TEXT("walkie_hush"))&&S47Dossier::LintWords(Pool(TEXT("walkie_hush"))).IsEmpty()
   &&!Pool(TEXT("walkie_hush")).ContainsByPredicate([](const FString& L){return L.ToLower().Contains(TEXT("dale"))||L.Contains(TEXT("47"));}),
   TEXT("N-32: the hush pool is its own, everyday, nameless and passes the word check"));
  bOk&=S47M1Follow::SelfTest(Lines);
  return bOk;
 }
}

namespace
{
 // MORE-THOUGHTS-20261115: the receiver's pace and the night's small things, a frame at a time (Freeform only, from Step).
 void WatchNight(US47Main* M,FS47FreeformSession& F,double Clock)
 {
  using EStage=FS47FreeformSession::EJobStage;
  FThoughtWatch& T=ThoughtWatch;
  // each job's stage: a take that ends, a card filed (the first sight of a job only remembers it)
  for(const FS47FreeformSession::FJob& Each:F.Jobs())
  {
   const uint8 Stage=uint8(Each.Stage);
   if(const uint8* Was=T.Stages.Find(Each.Id)){const TCHAR* K=S47Thoughts::StageKey(*Was,Stage,Each.bAnomaly);if(*K)S47Thoughts::Later(K,1.5);}
   T.Stages.Add(Each.Id,Stage);
  }
  // the take crawling: once a take, at most once in ten minutes of the clock; then the first take clearly faster (this one or a later), once
  const FS47FreeformSession::FJob* J=F.CurrentJob();
  if(!J||J->Stage!=EStage::Integrating)T.SlowTake.Empty();
  else
  {
   const double Rate=F.ArrayMeasurementRate();
   // LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): once a week of nights, not every night (off: as before)
   const int32 Night=FS47FreeformSession::NightOf(Clock);
   if(S47Thoughts::SlowSays(true,Rate,J->Elapsed,T.SlowTake==J->Id,Clock,T.SlowClock)&&S47LoopLedger::WeekDue(S47LoopLedger::ArrayPulls(),Night,T.SlowWeek))
   {T.SlowTake=J->Id;T.SlowClock=Clock;T.SaidRate=Rate;T.SlowWeek=S47LoopLedger::WeekOf(Night);S47Thoughts::Later(S47Thoughts::SlowKey(Clock),1.);}
   else if(J->Elapsed>=S47Thoughts::SlowAfter&&S47Thoughts::Better(T.SaidRate,Rate)){T.SaidRate=-1;S47Thoughts::Later(TEXT("rx_better"),1.);}
  }
  // back at SARO after a while out on the land
  if(M->World)
  {
   const bool bSaro=M->World->Area==TEXT("saro");
   if(!bSaro)T.AwayFor+=FMath::Clamp(Clock-PrevClock,0.,600.);
   else if(!T.bWasSaro&&T.AwayFor>=S47Thoughts::BackAway)S47Thoughts::Later(TEXT("back"),2.5);
   if(bSaro)T.AwayFor=0;
   T.bWasSaro=bSaro;
  }
  // three o'clock, once a night
  if(S47Thoughts::PassedHour(PrevClock,Clock,3)){const int32 Night=FS47FreeformSession::NightOf(Clock);if(Night!=T.ThreeNight){T.ThreeNight=Night;S47Thoughts::Later(TEXT("three"),2.);}}
  // the day's first rain
  const S47Weather::FLive& Sky=S47Weather::Live();
  const int32 Today=int32(FMath::FloorToDouble(Clock/86400.));
  if(Sky.bOn&&Sky.Rain>=S47Thoughts::RainFrom&&Today!=T.RainDay){T.RainDay=Today;S47Thoughts::Later(TEXT("rain"),2.);}
  // the walkie carried on Dale's channel and nothing from him for a long while at night: once a night
  const double Hour=FMath::Fmod(Clock,86400.)/3600.;
  const bool bReal=CvQuietReal.GetValueOnGameThread()!=0;
  const bool bHush=bReal&&M->Freeform&&M->Freeform->Happenings.IsValid()&&M->Freeform->Happenings->DaleHushedForBig();
  if(M->FieldRadio&&M->FieldRadio->HearsDale()&&(Hour>=21||Hour<5||bHush))
  {
   const double Since=Clock-FMath::Max(M->FieldRadio->LastDaleAt(),T.StartClock);
   const int32 Night=FS47FreeformSession::NightOf(Clock);
   if(S47Thoughts::QuietDue(Since,bHush,M->FieldRadio->Hailing(),M->FieldRadio->TipsWaiting()+M->FieldRadio->CallsWaiting(),bReal)&&Night!=T.WalkieNight){T.WalkieNight=Night;S47Thoughts::Later(bHush?TEXT("walkie_hush"):TEXT("walkie_quiet"),1.);}
  }
 }
}
