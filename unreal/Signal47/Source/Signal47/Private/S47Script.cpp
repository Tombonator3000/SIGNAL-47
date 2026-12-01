#include "S47Script.h"
#include "HAL/IConsoleManager.h"

// DIRECTOR-TOOL-20261109: the scripted events' data, rules and lint (S47Script.h). The player is S47ScriptPlayer.cpp, the editor
// SS47ScriptEditor.cpp, the tests S47ScriptTest.cpp.

namespace S47ScriptLocal
{
 const TCHAR* const ActNames[int32(ES47ScriptAct::Count)]={TEXT("figure"),TEXT("sky"),TEXT("sound"),TEXT("dish"),TEXT("fault"),TEXT("line"),TEXT("toast"),TEXT("note"),TEXT("evidence"),TEXT("look"),TEXT("wait"),TEXT("shot")};
 S47J::FObj PointJson(const FS47ScriptPoint& P)
 {
  const S47J::FObj O=S47J::New();
  S47J::Set(O,TEXT("x"),FMath::RoundToDouble(P.X*10)/10);S47J::Set(O,TEXT("z"),FMath::RoundToDouble(P.Z*10)/10);
  if(P.Up!=0)S47J::Set(O,TEXT("up"),P.Up);
  return O;
 }
 FS47ScriptPoint PointFrom(const S47J::FObj& O)
 {
  FS47ScriptPoint P;
  if(!O.IsValid()||!S47J::Has(O,TEXT("x"))||!S47J::Has(O,TEXT("z")))return P;
  P.X=S47J::Num(O,TEXT("x"));P.Z=S47J::Num(O,TEXT("z"));P.Up=S47J::Num(O,TEXT("up"));
  P.bSet=FMath::IsFinite(P.X)&&FMath::IsFinite(P.Z);
  return P;
 }
 void Range(const S47J::FObj& O,const TCHAR* K,int32 From,int32 To)
 {
  if(From<=0&&To<=0)return;
  O->SetArrayField(K,{MakeShared<FJsonValueNumber>(From),MakeShared<FJsonValueNumber>(To)});
 }
 void RangeFrom(const S47J::FObj& O,const TCHAR* K,int32& From,int32& To)
 {
  const TArray<double> V=S47J::Nums(O,K);
  From=V.Num()>0?FMath::Max(0,int32(V[0])):0;To=V.Num()>1?FMath::Max(0,int32(V[1])):From;
 }
 bool In(const TArray<FString>& List,const FString& What){return List.Contains(What);}
 // DIRECTOR-MODE-01 (slice 3): story_flag and no_story_flag, and a story flag's id (as FS47StoryDirector::ValidId: a to z, 0 to 9, _).
 bool StoryCond(const FString& If){return If==TEXT("story_flag")||If==TEXT("no_story_flag");}
 bool FlagId(const FString& Id)
 {
  if(Id.IsEmpty()||Id.Len()>48)return false;
  for(const TCHAR C:Id)if(!((C>='a'&&C<='z')||(C>='0'&&C<='9')||C=='_'))return false;
  return true;
 }
 // The volume around Mid (its place's middle, or its point): the circle or the turned box, and the height band.
 bool InsideAround(const FS47ScriptTrigger& T,const FVector2D& Mid,const FS47ScriptPoint& P)
 {
  if(T.Height>0&&!(P.Up>=T.Point.Up-S47Script::HeightSlack&&P.Up<=T.Point.Up+T.Height+S47Script::HeightSlack))return false;
  const FVector2D D=P.Road()-Mid;
  if(T.Shape!=ES47ScriptShape::Box)return D.Size()<=T.Radius;
  // Into the box's own frame: turned back by its Yaw (Outline turns its own frame forward by the same).
  const double C=FMath::Cos(T.Yaw),S=FMath::Sin(T.Yaw);
  const double LX=D.X*C+D.Y*S,LZ=-D.X*S+D.Y*C;
  return FMath::Abs(LX)<=T.HalfX&&FMath::Abs(LZ)<=T.HalfZ;
 }
 // Where the volume is: its place's middle, or its point. False when its place is not on the list.
 bool MidOf(const FS47ScriptTrigger& T,const FS47ScriptNow& Now,FVector2D& Mid)
 {
  Mid=T.Point.Road();double R=0;
  return T.Place.IsEmpty()||(Now.PlaceAt&&Now.PlaceAt(T.Place,Mid,R));
 }
 FS47ScriptPoint PlayerPoint(const FS47ScriptNow& Now){FS47ScriptPoint P;P.X=Now.Road.X;P.Z=Now.Road.Y;P.Up=Now.FloorUp;P.bSet=true;return P;}
 const TCHAR* ModeName(ES47ScriptMode M){return M==ES47ScriptMode::Look?TEXT("look"):M==ES47ScriptMode::Leave?TEXT("leave"):TEXT("enter");}

 // ---------- the lint's words ----------
 // A word: letters (with the accented ones), digits, and a point or comma between two digits ("8.15").
 struct FWord{FString Low,Raw;int32 Start=0;};
 bool WordChar(TCHAR C){return FChar::IsAlnum(C)||C>=0xC0;}
 TArray<FWord> Words(const FString& Text)
 {
  TArray<FWord> Out;
  const int32 N=Text.Len();
  for(int32 I=0;I<N;)
  {
   if(!WordChar(Text[I])){++I;continue;}
   const int32 S=I;
   while(I<N&&(WordChar(Text[I])||((Text[I]=='.'||Text[I]==',')&&I>S&&I+1<N&&FChar::IsDigit(Text[I-1])&&FChar::IsDigit(Text[I+1]))))++I;
   FWord W;W.Raw=Text.Mid(S,I-S);W.Low=W.Raw.ToLower();W.Start=S;
   // Tomás, Tomas: the accent goes for the comparison.
   W.Low.ReplaceInline(TEXT("á"),TEXT("a"));W.Low.ReplaceInline(TEXT("Á"),TEXT("a"));
   Out.Add(W);
  }
  return Out;
 }
 bool AnyOf(const FString& W,std::initializer_list<const TCHAR*> List){for(const TCHAR* L:List)if(W==L)return true;return false;}
 bool StartsAny(const FString& W,std::initializer_list<const TCHAR*> List){for(const TCHAR* L:List)if(W.StartsWith(L))return true;return false;}
 // Within Span words after I (or before, Span negative) one of these.
 bool Near(const TArray<FWord>& W,int32 I,int32 Span,std::initializer_list<const TCHAR*> List,bool bPrefix=false)
 {
  const int32 A=Span>0?I+1:FMath::Max(0,I+Span),B=Span>0?FMath::Min(W.Num()-1,I+Span):I-1;
  for(int32 K=A;K<=B;++K)if(bPrefix?StartsAny(W[K].Low,List):AnyOf(W[K].Low,List))return true;
  return false;
 }
}

bool FS47Script::HasFigure() const
{
 return Actions.ContainsByPredicate([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure;});
}

bool FS47Script::HasSky() const
{
 return Actions.ContainsByPredicate([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Sky;});
}

ES47Allowed FS47Script::Need() const
{
 const ES47Allowed Own=HasFigure()||bTierSet?Tier:ES47Allowed::Hint;
 return HasSky()&&uint8(Own)<uint8(ES47Allowed::Glimpse)?ES47Allowed::Glimpse:Own;
}

double FS47Script::Length() const
{
 // DIRECTOR-MODE-01, step 4: each action's own time is S47Script::OnFor (the same numbers as before, shared with the timeline); a wait
 // adds its seconds at the end, as it always has.
 double End=0,Waits=0;
 for(const FS47ScriptAction& A:Actions)
 {
  const bool bWait=A.Do==ES47ScriptAct::Wait;
  if(bWait)Waits+=A.Secs;
  End=FMath::Max(End,A.At+(bWait?0.:S47Script::OnFor(A)));
 }
 return End+Waits;
}

S47J::FObj FS47ScriptMemory::Save() const
{
 const S47J::FObj O=S47J::New();
 for(const auto& P:Count)
 {
  const S47J::FObj E=S47J::New();
  S47J::Set(E,TEXT("count"),P.Value);S47J::Set(E,TEXT("night"),LastNight.FindRef(P.Key));S47J::Set(E,TEXT("clock"),LastClock.FindRef(P.Key));
  O->SetObjectField(P.Key,E);
 }
 return O;
}

void FS47ScriptMemory::Load(const S47J::FObj& O)
{
 Count.Reset();LastNight.Reset();LastClock.Reset();
 if(!O.IsValid())return;
 for(const auto& P:O->Values)
 {
  const S47J::FObj* E=nullptr;
  if(!P.Value.IsValid()||!P.Value->TryGetObject(E)||!E)continue;
  const FString Id(*P.Key);
  Count.Add(Id,S47J::Int(*E,TEXT("count")));LastNight.Add(Id,S47J::Int(*E,TEXT("night")));LastClock.Add(Id,S47J::Num(*E,TEXT("clock")));
 }
}

namespace S47Script
{
const TCHAR* ActName(ES47ScriptAct A){return int32(A)<int32(ES47ScriptAct::Count)?S47ScriptLocal::ActNames[int32(A)]:TEXT("?");}
ES47ScriptAct ActFrom(const FString& Name)
{
 for(int32 I=0;I<int32(ES47ScriptAct::Count);++I)if(Name==S47ScriptLocal::ActNames[I])return ES47ScriptAct(I);
 return ES47ScriptAct::Count;
}
const TCHAR* RepeatName(ES47ScriptRepeat R){return R==ES47ScriptRepeat::Nightly?TEXT("nightly"):R==ES47ScriptRepeat::Always?TEXT("always"):TEXT("once");}
ES47ScriptRepeat RepeatFrom(const FString& Name){return Name==TEXT("nightly")?ES47ScriptRepeat::Nightly:Name==TEXT("always")?ES47ScriptRepeat::Always:ES47ScriptRepeat::Once;}
const TArray<FString>& Bodies(){static const TArray<FString> L={TEXT("pale"),TEXT("tall"),TEXT("crab")};return L;}
const TArray<FString>& Forms(){static const TArray<FString> L={TEXT("v"),TEXT("line"),TEXT("triangle"),TEXT("circle"),TEXT("scatter"),TEXT("high_track")};return L;}
const TArray<FString>& Paces(){static const TArray<FString> L={TEXT("slow"),TEXT("fast"),TEXT("out")};return L;}
const TArray<FString>& SoundWhere(){static const TArray<FString> L={TEXT("here"),TEXT("placed"),TEXT("radio"),TEXT("cb"),TEXT("walkie")};return L;}
const TArray<FString>& FaultKinds(){static const TArray<FString> L={TEXT("omen"),TEXT("contact"),TEXT("power")};return L;}
const TArray<FString>& Voices(){static const TArray<FString> L={TEXT("dale"),TEXT("radio"),TEXT("cb"),TEXT("voice")};return L;}
const TArray<FString>& CondKinds(){static const TArray<FString> L={TEXT("finding"),TEXT("no_finding"),TEXT("case_open"),TEXT("case_closed"),TEXT("case_none"),TEXT("weather"),TEXT("moon_min"),TEXT("moon_max"),TEXT("moon_up"),TEXT("indoors"),TEXT("outdoors"),TEXT("in_truck"),TEXT("on_foot"),TEXT("near"),TEXT("far"),TEXT("story_flag"),TEXT("no_story_flag"),
 TEXT("lamp_on"),TEXT("lamp_off"),TEXT("looked_away"),TEXT("engine_off"),TEXT("still_for"),TEXT("door_shut_behind")};return L;} // TRIGGERS-20261201: the last six (S47Tension::TriggerConds)
const TArray<FString>& WeatherWords(){static const TArray<FString> L={TEXT("clear"),TEXT("cloudy"),TEXT("windy"),TEXT("calm"),TEXT("dust"),TEXT("shower"),TEXT("storm")};return L;}
const TArray<FString>& SoundPresets(){static const TArray<FString> L={TEXT("thudSoft"),TEXT("doorCreak0"),TEXT("doorCreak1"),TEXT("doorMetal"),TEXT("gust"),TEXT("phoneRing"),TEXT("switch"),TEXT("engineIdle"),TEXT("printer")};return L;}
// DIRECTOR-MODE-01, step 3: room 6 at the motor court is its own area (US47World::GoRoom6), not on the land (S47OpenLand::RoadOf).
const TArray<FString>& Rooms(){static const TArray<FString> L={TEXT("room6")};return L;}
FString ShotRoom(const FS47Script& S)
{
 for(const FS47ScriptAction& A:S.Actions)if(A.Do==ES47ScriptAct::Shot&&!A.Room.IsEmpty())return A.Room;
 return FString();
}

// ---- DIRECTOR-MODE-01, step 4: the timeline ----

double OnFor(const FS47ScriptAction& A)
{
 switch(A.Do)
 {
 case ES47ScriptAct::Figure:{double Way=0;for(int32 I=1;I<A.Path.Num();++I)Way+=FVector2D::Distance(A.Path[I-1].Road(),A.Path[I].Road());return Way/FMath::Max(.2,A.Speed)+A.Secs;}
 case ES47ScriptAct::Sky:return A.Who==TEXT("fast")?24:95;
 case ES47ScriptAct::Wait:case ES47ScriptAct::Fault:case ES47ScriptAct::Dish:case ES47ScriptAct::Look:case ES47ScriptAct::Toast:return A.Secs;
 case ES47ScriptAct::Shot:return A.In+A.Secs+A.Out; // SHOT-BEAT-01: in, held, back
 default:return 0;
 }
}

void Timeline(const FS47Script& S,FS47ScriptTimeline& Out)
{
 Out.Spans.Reset();Out.Rows.Reset();Out.End=0;Out.bInOrder=true;Out.Clashes=0;
 // In the order they play: FS47ScriptPlayer::Start's stable sort by At (the same At keeps the order written).
 for(int32 I=0;I<S.Actions.Num();++I)
 {
  FS47ScriptSpan& Sp=Out.Spans.AddDefaulted_GetRef();
  Sp.Action=I;Sp.Do=S.Actions[I].Do;Sp.At=S.Actions[I].At;
 }
 Out.Spans.StableSort([](const FS47ScriptSpan& X,const FS47ScriptSpan& Y){return X.At<Y.At;});
 // Each one after the waits before it (FS47ScriptPlayer::Advance: a wait holds the timeline for its seconds, at most as many when it
 // waits for a look), on for its own time. Shots and figures as the player takes them: a shot while another is on is skipped
 // (FS47ShotCamera::Start, "a shot is on"), and a body that is out already is refused (Fire, "that body is already out").
 double Shift=0,ShotUntil=-1;
 int32 ShotBy=INDEX_NONE;
 struct FOut{const FString* Kind=nullptr;double Until=0;int32 By=INDEX_NONE;};
 TArray<FOut,TInlineAllocator<4>> BodiesOut; // each body that has been out: until when, and by which step
 for(int32 K=0;K<Out.Spans.Num();++K)
 {
  FS47ScriptSpan& Sp=Out.Spans[K];
  const FS47ScriptAction& A=S.Actions[Sp.Action];
  Out.bInOrder&=Sp.Action==K;
  Sp.Waited=Shift;
  Sp.Start=Sp.At+Shift;
  Sp.End=Sp.Start+FMath::Max(0.,OnFor(A));
  if(A.Do==ES47ScriptAct::Wait){Shift+=FMath::Max(0.,A.Secs);Sp.bUpTo=A.bFlag&&A.Point.bSet;}
  else if(A.Do==ES47ScriptAct::Shot&&!A.Path.IsEmpty()&&A.Point.bSet)
  {
   if(Sp.Start<ShotUntil-1e-6)Sp.Clash=ShotBy;
   else{ShotUntil=Sp.End;ShotBy=Sp.Action;}
  }
  else if(A.Do==ES47ScriptAct::Figure&&!A.Path.IsEmpty()&&Bodies().Contains(A.Kind))
  {
   FOut* Was=BodiesOut.FindByPredicate([&A](const FOut& O){return *O.Kind==A.Kind;});
   if(Was&&Sp.Start<Was->Until-1e-6)Sp.Clash=Was->By;
   else if(Was){Was->Until=Sp.End;Was->By=Sp.Action;}
   else BodiesOut.Add({&A.Kind,Sp.End,Sp.Action});
  }
  Out.Clashes+=Sp.Clash!=INDEX_NONE?1:0;
  Out.End=FMath::Max(Out.End,Sp.End);
 }
 // The rows: one for each kind the script has, the camera's on top as an editor's picture track, then what is seen, heard and kept,
 // and the waits last; a kind's steps that would overlap on the screen (what is at once drawn at least a fortieth of the run wide)
 // go on more rows of their own.
 static constexpr ES47ScriptAct Order[]={ES47ScriptAct::Shot,ES47ScriptAct::Figure,ES47ScriptAct::Sky,ES47ScriptAct::Look,ES47ScriptAct::Sound,ES47ScriptAct::Line,
  ES47ScriptAct::Dish,ES47ScriptAct::Fault,ES47ScriptAct::Toast,ES47ScriptAct::Note,ES47ScriptAct::Evidence,ES47ScriptAct::Wait};
 static_assert(UE_ARRAY_COUNT(Order)==int32(ES47ScriptAct::Count),"every kind has its row");
 const double Least=FMath::Max(.25,Out.End/40.);
 for(const ES47ScriptAct Kind:Order)
 {
  TArray<double,TInlineAllocator<8>> Free; // each of this kind's rows: where its last step ends on the screen
  const int32 Base=Out.Rows.Num();
  for(FS47ScriptSpan& Sp:Out.Spans)
  {
   if(Sp.Do!=Kind)continue;
   int32 R=0;
   while(R<Free.Num()&&Free[R]>Sp.Start+1e-6)++R;
   if(R==Free.Num())Free.Add(0.);
   Free[R]=FMath::Max(Sp.End,Sp.Start+Least);
   Sp.Row=Base+R;
  }
  for(int32 R=0;R<Free.Num();++R)Out.Rows.Add(Kind);
 }
}

double AtForStart(const FS47Script& S,int32 I,double Start)
{
 if(!S.Actions.IsValidIndex(I))return 0;
 const auto Tenth=[](double X){return FMath::Max(0.,FMath::RoundToDouble(X*10)/10);};
 FS47ScriptTimeline T;
 Timeline(S,T);
 double Shift=0;
 for(const FS47ScriptSpan& Sp:T.Spans)
 {
  if(Sp.Do!=ES47ScriptAct::Wait||Sp.Action==I)continue;
  const double Hold=FMath::Max(0.,S.Actions[Sp.Action].Secs);
  const double Begins=Sp.At+Shift; // this wait's start with the moved step's own wait (if it is one) left out
  if(Start<=Begins+1e-6)break;
  if(Start<Begins+Hold-1e-6)return Tenth(Start-Begins<Hold*.5?Sp.At-.1:Sp.At+.1); // nothing starts while a wait holds the timeline
  Shift+=Hold;
 }
 return Tenth(Start-Shift);
}

double TickEvery(double Secs)
{
 static constexpr double Steps[]={.5,1,2,5,10,15,30,60,120,300,600};
 for(const double Step:Steps)if(Secs/Step<=10)return Step;
 return 600;
}

// ---- DIRECTOR-MODE-01, step 5: playing from a moment ----

bool Lasting(const FS47ScriptAction& A)
{
 return (A.Do==ES47ScriptAct::Dish&&!(A.Secs>0))||(A.Do==ES47ScriptAct::Fault&&A.Kind==TEXT("power"));
}

void CueAt(const FS47Script& S,double At,FS47ScriptCue& Out)
{
 Out.Join.Reset();
 Out.Next=0;Out.T=0;Out.Waited=0;Out.Wait=INDEX_NONE;Out.HoldLeft=0;Out.HoldStart=0;
 FS47ScriptTimeline L;
 Timeline(S,L);
 const double P=FMath::Clamp(FMath::IsFinite(At)?At:0.,0.,L.End);
 Out.At=P;
 constexpr double Eps=1e-6;
 // Each step whose moment has come by P (the timeline's Starts only grow in playing order): a wait is the player's to hold, what is
 // still on is joined part way, what lasts is put as it is, and the rest is over and not played again.
 int32 K=0;
 for(;K<L.Spans.Num();++K)
 {
  const FS47ScriptSpan& Sp=L.Spans[K];
  if(Sp.Start>=P-Eps)break; // still to come: the player fires it when its moment comes, as in any run
  const FS47ScriptAction& A=S.Actions[Sp.Action];
  if(A.Do==ES47ScriptAct::Wait)
  {
   Out.Waited+=FMath::Max(0.,A.Secs);
   if(Sp.End>P+Eps){Out.Wait=Sp.Action;Out.HoldLeft=Sp.End-P;Out.HoldStart=Sp.Start;}
   continue;
  }
  const bool bOn=Sp.End>P+Eps,bLast=!bOn&&Lasting(A);
  if(bOn||bLast)Out.Join.Add({Sp.Action,P-Sp.Start,bLast});
 }
 Out.Next=K;
 // The player's clock stands while a wait holds (at the wait's own At); otherwise it is the moment less every wait before it, so
 // that the next step fires exactly at its Start.
 Out.T=Out.Wait!=INDEX_NONE?S.Actions[Out.Wait].At:FMath::Max(0.,P-Out.Waited);
}

void FigureAt(const FS47ScriptAction& A,double Into,FS47ScriptPoint& At,int32& Seg,double& StandLeft)
{
 At=A.Path.Num()?A.Path[0]:FS47ScriptPoint();
 Seg=A.Path.Num()?1:0;
 StandLeft=FMath::Max(0.,A.Secs);
 if(A.Path.IsEmpty())return;
 const double Mps=FMath::Clamp(A.Speed,.2,6.); // as FS47ScriptPlayer::Fire holds it
 double Way=Mps*FMath::Max(0.,FMath::IsFinite(Into)?Into:0.);
 for(;Seg<A.Path.Num();++Seg)
 {
  const FS47ScriptPoint& From=A.Path[Seg-1];
  const FS47ScriptPoint& To=A.Path[Seg];
  const double Len=FVector2D::Distance(From.Road(),To.Road());
  if(Way<Len)
  {
   const double K=Way/Len;
   At=From;At.X=FMath::Lerp(From.X,To.X,K);At.Z=FMath::Lerp(From.Z,To.Z,K);At.Up=FMath::Lerp(From.Up,To.Up,K);
   return;
  }
  Way-=Len;
 }
 // at its path's end, standing: what is left of the time is the time it has stood
 At=A.Path.Last();
 StandLeft=FMath::Max(0.,A.Secs-Way/Mps);
}

S47J::FObj ToJson(const FS47Script& S)
{
 using namespace S47ScriptLocal;
 const S47J::FObj O=S47J::New();
 S47J::Set(O,TEXT("version"),FS47Script::Version);
 S47J::Set(O,TEXT("id"),S.Id);S47J::Set(O,TEXT("name"),S.Name);S47J::Set(O,TEXT("enabled"),S.bEnabled);
 S47J::Set(O,TEXT("repeat"),RepeatName(S.Repeat));
 if(S.Repeat==ES47ScriptRepeat::Always)S47J::Set(O,TEXT("cooldown_min"),S.CooldownMin);
 if(S.Tier!=ES47Allowed::Full||S.bTierSet)S47J::Set(O,TEXT("tier"),S47NightTiers::Name(S.Tier));
 if(S.bEarly)S47J::Set(O,TEXT("early"),true);
 const S47J::FObj T=S47J::New();
 const FS47ScriptTrigger& Tr=S.Trigger;
 Range(T,TEXT("days"),Tr.DayFrom,Tr.DayTo);Range(T,TEXT("nights"),Tr.NightFrom,Tr.NightTo);
 if(Tr.HourFrom>=0&&Tr.HourTo>=0)S47J::Set(T,TEXT("hours"),TArray<double>{Tr.HourFrom,Tr.HourTo});
 if(!Tr.Place.IsEmpty())S47J::Set(T,TEXT("place"),Tr.Place);
 else if(Tr.Point.bSet)S47J::Set(T,TEXT("point"),PointJson(Tr.Point));
 if(Tr.HasWhere())S47J::Set(T,TEXT("radius"),Tr.Radius);
 // DIRECTOR-MODE-01 (slice 3): the volume, each field only when it is not the default (an older file writes back as it was).
 if(Tr.Shape==ES47ScriptShape::Box){S47J::Set(T,TEXT("shape"),TEXT("box"));S47J::Set(T,TEXT("half"),TArray<double>{Tr.HalfX,Tr.HalfZ});if(Tr.Yaw!=0)S47J::Set(T,TEXT("yaw"),Tr.Yaw);}
 if(Tr.Height!=0)S47J::Set(T,TEXT("height"),Tr.Height);
 if(Tr.Mode!=ES47ScriptMode::Enter)S47J::Set(T,TEXT("mode"),ModeName(Tr.Mode));
 if(Tr.Mode==ES47ScriptMode::Look){S47J::Set(T,TEXT("degrees"),Tr.Degrees);S47J::Set(T,TEXT("range"),Tr.LookRange);}
 if(Tr.Dwell!=0)S47J::Set(T,TEXT("dwell"),Tr.Dwell);
 TArray<TSharedPtr<FJsonValue>> Cs;
 for(const FS47ScriptCond& C:Tr.Conds)
 {
  const S47J::FObj J=S47J::New();S47J::Set(J,TEXT("if"),C.If);
  if(C.If==TEXT("finding")||C.If==TEXT("no_finding"))S47J::Set(J,TEXT("id"),C.Arg);
  else if(C.If.StartsWith(TEXT("case_")))S47J::Set(J,TEXT("case"),int32(C.Num));
  else if(C.If==TEXT("weather"))S47J::Set(J,TEXT("is"),C.Arg);
  else if(C.If==TEXT("moon_min")||C.If==TEXT("moon_max"))S47J::Set(J,TEXT("lit"),C.Num);
  else if(C.If==TEXT("near")||C.If==TEXT("far")){S47J::Set(J,TEXT("place"),C.Arg);S47J::Set(J,TEXT("m"),C.Num);}
  else if(StoryCond(C.If))S47J::Set(J,TEXT("flag"),C.Arg); // DIRECTOR-MODE-01, as the event scripts' (S47EventScript.cpp)
  // TRIGGERS-20261201: still_for's and looked_away's seconds ("s"), looked_away's place and door_shut_behind's door (when set)
  else if(C.If==TEXT("still_for"))S47J::Set(J,TEXT("s"),C.Num);
  else if(C.If==TEXT("looked_away")){if(C.Num!=0)S47J::Set(J,TEXT("s"),C.Num);if(!C.Arg.IsEmpty())S47J::Set(J,TEXT("place"),C.Arg);}
  else if(C.If==TEXT("door_shut_behind"))S47J::Set(J,TEXT("door"),C.Arg);
  Cs.Add(MakeShared<FJsonValueObject>(J));
 }
 if(Cs.Num())T->SetArrayField(TEXT("conditions"),Cs);
 S47J::Set(O,TEXT("trigger"),T);
 TArray<TSharedPtr<FJsonValue>> As;
 for(const FS47ScriptAction& A:S.Actions)
 {
  const S47J::FObj J=S47J::New();
  S47J::Set(J,TEXT("at"),A.At);S47J::Set(J,TEXT("do"),ActName(A.Do));
  switch(A.Do)
  {
  case ES47ScriptAct::Figure:
  {
   S47J::Set(J,TEXT("body"),A.Kind);S47J::Set(J,TEXT("speed"),A.Speed);S47J::Set(J,TEXT("stand"),A.Secs);
   if(A.bFlag)S47J::Set(J,TEXT("vanish_seen"),true);
   TArray<TSharedPtr<FJsonValue>> P;for(const FS47ScriptPoint& Pt:A.Path)P.Add(MakeShared<FJsonValueObject>(PointJson(Pt)));
   J->SetArrayField(TEXT("path"),P);break;
  }
  case ES47ScriptAct::Sky:S47J::Set(J,TEXT("form"),A.Kind);S47J::Set(J,TEXT("pace"),A.Who);break;
  case ES47ScriptAct::Sound:S47J::Set(J,TEXT("name"),A.Text);S47J::Set(J,TEXT("where"),A.Who);S47J::Set(J,TEXT("gain"),A.Gain);if(A.Point.bSet)S47J::Set(J,TEXT("point"),PointJson(A.Point));break;
  case ES47ScriptAct::Dish:S47J::Set(J,TEXT("az"),A.Az);S47J::Set(J,TEXT("el"),A.El);S47J::Set(J,TEXT("slew"),A.Slew);S47J::Set(J,TEXT("hold"),A.Secs);if(A.Index>=0)S47J::Set(J,TEXT("dish"),A.Index);break;
  case ES47ScriptAct::Fault:S47J::Set(J,TEXT("kind"),A.Kind);S47J::Set(J,TEXT("severity"),A.Gain);S47J::Set(J,TEXT("secs"),A.Secs);if(A.Point.bSet)S47J::Set(J,TEXT("point"),PointJson(A.Point));break;
  case ES47ScriptAct::Line:S47J::Set(J,TEXT("who"),A.Who);S47J::Set(J,TEXT("text"),A.Text);break;
  case ES47ScriptAct::Toast:S47J::Set(J,TEXT("text"),A.Text);S47J::Set(J,TEXT("secs"),A.Secs);break;
  case ES47ScriptAct::Note:S47J::Set(J,TEXT("title"),A.Title);S47J::Set(J,TEXT("text"),A.Text);break;
  case ES47ScriptAct::Evidence:S47J::Set(J,TEXT("id"),A.Kind);S47J::Set(J,TEXT("text"),A.Text);break;
  case ES47ScriptAct::Look:S47J::Set(J,TEXT("secs"),A.Secs);if(A.Point.bSet)S47J::Set(J,TEXT("point"),PointJson(A.Point));break;
  case ES47ScriptAct::Wait:S47J::Set(J,TEXT("secs"),A.Secs);if(A.bFlag){S47J::Set(J,TEXT("until_look"),true);if(A.Point.bSet)S47J::Set(J,TEXT("point"),PointJson(A.Point));}break;
  case ES47ScriptAct::Shot: // SHOT-BEAT-01
   if(A.Path.Num()>0)S47J::Set(J,TEXT("eye"),PointJson(A.Path[0]));
   if(A.Path.Num()>1)S47J::Set(J,TEXT("eye2"),PointJson(A.Path[1]));
   if(A.Point.bSet)S47J::Set(J,TEXT("point"),PointJson(A.Point));
   S47J::Set(J,TEXT("fov"),A.Fov);if(A.Fov2>0)S47J::Set(J,TEXT("fov2"),A.Fov2);
   S47J::Set(J,TEXT("secs"),A.Secs);S47J::Set(J,TEXT("in"),A.In);S47J::Set(J,TEXT("out"),A.Out);
   if(!A.Room.IsEmpty())S47J::Set(J,TEXT("room"),A.Room); // DIRECTOR-MODE-01, step 3: only when it is in a room of its own
   break;
  default:break;
  }
  As.Add(MakeShared<FJsonValueObject>(J));
 }
 O->SetArrayField(TEXT("actions"),As);
 return O;
}

bool FromJson(const S47J::FObj& O,FS47Script& Out,FString& Why)
{
 using namespace S47ScriptLocal;
 Out=FS47Script();
 if(!O.IsValid()){Why=TEXT("does not parse");return false;}
 if(S47J::Int(O,TEXT("version"))!=FS47Script::Version){Why=TEXT("version is not 1");return false;}
 Out.Id=S47J::Str(O,TEXT("id"));Out.Name=S47J::Str(O,TEXT("name"),Out.Id);Out.bEnabled=S47J::Bool(O,TEXT("enabled"));
 if(Out.Id.IsEmpty()){Why=TEXT("no id");return false;}
 Out.Repeat=RepeatFrom(S47J::Str(O,TEXT("repeat"),TEXT("once")));Out.CooldownMin=FMath::Max(0.,S47J::Num(O,TEXT("cooldown_min"),60));
 {const FString TierName=S47J::Str(O,TEXT("tier"),TEXT("full"));if(!S47NightTiers::FromName(TierName,Out.Tier)){Why=TEXT("tier is hint, glimpse or full");return false;}}
 Out.bTierSet=O->HasField(TEXT("tier"));
 Out.bEarly=S47J::Bool(O,TEXT("early"));
 const S47J::FObj T=S47J::Obj(O,TEXT("trigger"));
 FS47ScriptTrigger& Tr=Out.Trigger;
 RangeFrom(T,TEXT("days"),Tr.DayFrom,Tr.DayTo);RangeFrom(T,TEXT("nights"),Tr.NightFrom,Tr.NightTo);
 const TArray<double> H=S47J::Nums(T,TEXT("hours"));
 if(H.Num()==2&&FMath::IsFinite(H[0])&&FMath::IsFinite(H[1])){Tr.HourFrom=FMath::Fmod(FMath::Max(0.,H[0]),24.);Tr.HourTo=FMath::Fmod(FMath::Max(0.,H[1]),24.);}
 Tr.Place=S47J::Str(T,TEXT("place"));Tr.Point=PointFrom(S47J::Obj(T,TEXT("point")));
 Tr.Radius=FMath::Max(1.,S47J::Num(T,TEXT("radius"),40));
 // DIRECTOR-MODE-01 (slice 3): the volume; without these fields, the circle entered at once. Read as written: the lint judges them.
 {
  const FString Shape=S47J::Str(T,TEXT("shape"),TEXT("circle")),Mode=S47J::Str(T,TEXT("mode"),TEXT("enter"));
  if(Shape==TEXT("box"))Tr.Shape=ES47ScriptShape::Box;
  else if(Shape!=TEXT("circle")){Why=TEXT("trigger: shape is circle or box");return false;}
  if(Mode==TEXT("look"))Tr.Mode=ES47ScriptMode::Look;
  else if(Mode==TEXT("leave"))Tr.Mode=ES47ScriptMode::Leave;
  else if(Mode!=TEXT("enter")){Why=TEXT("trigger: mode is enter, look or leave");return false;}
  const TArray<double> Half=S47J::Nums(T,TEXT("half"));
  if(Half.Num()==2){Tr.HalfX=Half[0];Tr.HalfZ=Half[1];}
  Tr.Yaw=S47J::Num(T,TEXT("yaw"),0);Tr.Height=S47J::Num(T,TEXT("height"),0);
  Tr.Degrees=S47J::Num(T,TEXT("degrees"),12);Tr.LookRange=S47J::Num(T,TEXT("range"),60);Tr.Dwell=S47J::Num(T,TEXT("dwell"),0);
 }
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(T,TEXT("conditions")))
 {
  const S47J::FObj* J=nullptr;if(!V.IsValid()||!V->TryGetObject(J)||!J)continue;
  FS47ScriptCond C;C.If=S47J::Str(*J,TEXT("if"));
  if(C.If==TEXT("finding")||C.If==TEXT("no_finding"))C.Arg=S47J::Str(*J,TEXT("id"));
  else if(C.If.StartsWith(TEXT("case_")))C.Num=S47J::Num(*J,TEXT("case"),-1);
  else if(C.If==TEXT("weather"))C.Arg=S47J::Str(*J,TEXT("is"));
  else if(C.If==TEXT("moon_min")||C.If==TEXT("moon_max"))C.Num=S47J::Num(*J,TEXT("lit"));
  else if(C.If==TEXT("near")||C.If==TEXT("far")){C.Arg=S47J::Str(*J,TEXT("place"));C.Num=S47J::Num(*J,TEXT("m"),100);}
  else if(StoryCond(C.If))C.Arg=S47J::Str(*J,TEXT("flag")); // DIRECTOR-MODE-01
  else if(C.If==TEXT("still_for"))C.Num=S47J::Num(*J,TEXT("s"),10); // TRIGGERS-20261201
  else if(C.If==TEXT("looked_away")){C.Num=S47J::Num(*J,TEXT("s"),0);C.Arg=S47J::Str(*J,TEXT("place"));}
  else if(C.If==TEXT("door_shut_behind"))C.Arg=S47J::Str(*J,TEXT("door"));
  Tr.Conds.Add(C);
 }
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(O,TEXT("actions")))
 {
  const S47J::FObj* JP=nullptr;if(!V.IsValid()||!V->TryGetObject(JP)||!JP)continue;
  const S47J::FObj& J=*JP;
  FS47ScriptAction A;A.Do=ActFrom(S47J::Str(J,TEXT("do")));
  if(A.Do==ES47ScriptAct::Count){Why=FString::Printf(TEXT("an action does \"%s\", which is not known"),*S47J::Str(J,TEXT("do")));return false;}
  A.At=FMath::Max(0.,S47J::Num(J,TEXT("at")));
  A.Point=PointFrom(S47J::Obj(J,TEXT("point")));
  switch(A.Do)
  {
  case ES47ScriptAct::Figure:
   A.Kind=S47J::Str(J,TEXT("body"),TEXT("pale"));A.Speed=S47J::Num(J,TEXT("speed"),1);A.Secs=S47J::Num(J,TEXT("stand"),6);A.bFlag=S47J::Bool(J,TEXT("vanish_seen"));
   for(const TSharedPtr<FJsonValue>& P:S47J::Arr(J,TEXT("path"))){const S47J::FObj* PO=nullptr;if(P.IsValid()&&P->TryGetObject(PO)&&PO){const FS47ScriptPoint Pt=PointFrom(*PO);if(Pt.bSet)A.Path.Add(Pt);}}
   break;
  case ES47ScriptAct::Sky:A.Kind=S47J::Str(J,TEXT("form"),TEXT("v"));A.Who=S47J::Str(J,TEXT("pace"),TEXT("slow"));break;
  case ES47ScriptAct::Sound:A.Text=S47J::Str(J,TEXT("name"));A.Who=S47J::Str(J,TEXT("where"),TEXT("here"));A.Gain=S47J::Num(J,TEXT("gain"),1);break;
  case ES47ScriptAct::Dish:A.Az=S47J::Num(J,TEXT("az"),26);A.El=S47J::Num(J,TEXT("el"),40);A.Slew=S47J::Num(J,TEXT("slew"),9);A.Secs=S47J::Num(J,TEXT("hold"));A.Index=S47J::Int(J,TEXT("dish"),-1);break;
  case ES47ScriptAct::Fault:A.Kind=S47J::Str(J,TEXT("kind"),TEXT("omen"));A.Gain=S47J::Num(J,TEXT("severity"),.5);A.Secs=S47J::Num(J,TEXT("secs"),15);break;
  case ES47ScriptAct::Line:A.Who=S47J::Str(J,TEXT("who"),TEXT("dale"));A.Text=S47J::Str(J,TEXT("text"));break;
  case ES47ScriptAct::Toast:A.Text=S47J::Str(J,TEXT("text"));A.Secs=S47J::Num(J,TEXT("secs"),4);break;
  case ES47ScriptAct::Note:A.Title=S47J::Str(J,TEXT("title"));A.Text=S47J::Str(J,TEXT("text"));break;
  case ES47ScriptAct::Evidence:A.Kind=S47J::Str(J,TEXT("id"));A.Text=S47J::Str(J,TEXT("text"));break;
  case ES47ScriptAct::Look:A.Secs=S47J::Num(J,TEXT("secs"),1.5);break;
  case ES47ScriptAct::Wait:A.Secs=S47J::Num(J,TEXT("secs"),5);A.bFlag=S47J::Bool(J,TEXT("until_look"));break;
  case ES47ScriptAct::Shot: // SHOT-BEAT-01: the second eye only after a first
  {
   const FS47ScriptPoint Eye=PointFrom(S47J::Obj(J,TEXT("eye")));
   if(Eye.bSet){A.Path.Add(Eye);const FS47ScriptPoint Eye2=PointFrom(S47J::Obj(J,TEXT("eye2")));if(Eye2.bSet)A.Path.Add(Eye2);}
   A.Fov=S47J::Num(J,TEXT("fov"),60);A.Fov2=S47J::Num(J,TEXT("fov2"),0);
   A.Secs=S47J::Num(J,TEXT("secs"),6);A.In=S47J::Num(J,TEXT("in"),.6);A.Out=S47J::Num(J,TEXT("out"),.8);
   A.Room=S47J::Str(J,TEXT("room")); // DIRECTOR-MODE-01, step 3 (read as written: the lint judges it)
   break;
  }
  default:break;
  }
  Out.Actions.Add(A);
 }
 // The timeline in order; the same start keeps the file's order.
 Out.Actions.StableSort([](const FS47ScriptAction& A,const FS47ScriptAction& B){return A.At<B.At;});
 return true;
}

FString Write(const FS47Script& S){return S47J::Write(ToJson(S),true);}
bool Read(const FString& Text,FS47Script& Out,FString& Why){return FromJson(S47J::Read(Text),Out,Why);}

double ParseHour(const FString& Text)
{
 const FString T=Text.TrimStartAndEnd();
 if(T.IsEmpty())return -1;
 FString H,Mi;
 if(T.Split(TEXT(":"),&H,&Mi))
 {
  if(!H.IsNumeric()||!Mi.IsNumeric())return -1;
  const double V=FCString::Atod(*H)+FCString::Atod(*Mi)/60.;
  return V>=0&&V<=24?FMath::Fmod(V,24.):-1;
 }
 if(!T.IsNumeric())return -1;
 const double V=FCString::Atod(*T);
 return V>=0&&V<=24?FMath::Fmod(V,24.):-1;
}

FString HourText(double Hour)
{
 if(Hour<0)return TEXT("--:--");
 const int32 M=FMath::RoundToInt(FMath::Fmod(Hour,24.)*60);
 return FString::Printf(TEXT("%02d:%02d"),(M/60)%24,M%60);
}

FString CleanId(const FString& Text)
{
 FString Out;
 for(const TCHAR C:Text.ToLower())
 {
  if((C>='a'&&C<='z')||(C>='0'&&C<='9')||C=='_')Out.AppendChar(C);
  else if((C==' '||C=='-')&&!Out.IsEmpty()&&!Out.EndsWith(TEXT("_")))Out.AppendChar('_');
  if(Out.Len()>=48)break;
 }
 while(Out.EndsWith(TEXT("_")))Out.LeftChopInline(1);
 return Out;
}

static TAutoConsoleVariable<int32> CVarNo47Guard(TEXT("s47.story.No47Guard"),1,TEXT("NO47-GUARD-20261127 (Tom 27 Nov, «Fjern 47 vern», TOM-1127-01): 1 the lint no longer refuses 47 and 1947 in Freeform text (the 47 seconds, forty-seven, 1947, '47, a clock ending :47); every other limit stands. 0 = the guard stands, as before."),ECVF_Default);
bool No47Guard(){return CVarNo47Guard.GetValueOnAnyThread()!=0;}
FString LintText(const FString& Text){return LintTextWith(Text,!No47Guard());}
FString LintTextWith(const FString& Text,bool bGuard47)
{
 using namespace S47ScriptLocal;
 if(Text.IsEmpty())return FString();
 const TArray<FWord> W=Words(Text);
 // A clock with seconds that end on :47 (05:29:47).
 if(bGuard47)for(int32 I=0;I+2<Text.Len();++I)
  if(Text[I]==':'&&Text[I+1]=='4'&&Text[I+2]=='7'&&(I+3>=Text.Len()||!FChar::IsDigit(Text[I+3]))&&I>=5&&Text[I-3]==':'&&FChar::IsDigit(Text[I-1]))
   return TEXT("a clock ending on :47 points at the 47 seconds (Story's)");
 for(int32 I=0;I<W.Num();++I)
 {
  const FString& L=W[I].Low;
  if(bGuard47)
  {
   if(L==TEXT("47")&&Near(W,I,1,{TEXT("s"),TEXT("sec"),TEXT("secs"),TEXT("second"),TEXT("seconds"),TEXT("sekund"),TEXT("sekunder")}))return TEXT("the 47 seconds are Story's");
   if(L==TEXT("forty")&&Near(W,I,1,{TEXT("seven")}))return TEXT("forty-seven points at the 47 seconds or 1947 (Story's)");
   if(L==TEXT("fortyseven")||L==TEXT("1947")||L==TEXT("47s"))return TEXT("1947 and its photograph are Story's");
   if(L==TEXT("47")&&W[I].Start>0&&(Text[W[I].Start-1]=='\''||Text[W[I].Start-1]==0x2019))return TEXT("'47 points at 1947 (Story's)");
  }
  if(W[I].Raw.Equals(TEXT("C"),ESearchCase::CaseSensitive)&&(W[I].Start+1>=Text.Len()||(Text[W[I].Start+1]!='-'&&Text[W[I].Start+1]!='\''&&Text[W[I].Start+1]!=0x2019))&&(W[I].Start==0||(Text[W[I].Start-1]!=0xB0&&!FChar::IsDigit(Text[W[I].Start-1]))))return TEXT("C is Story's");
  if(L==TEXT("c")&&Near(W,I,-1,{TEXT("point"),TEXT("crossing"),TEXT("marker"),TEXT("mark")}))return TEXT("point C is Story's");
  if(StartsAny(L,{TEXT("cable"),TEXT("kabel")})&&(Near(W,I,5,{TEXT("cut"),TEXT("cuts"),TEXT("cutting"),TEXT("severed"),TEXT("snipped"),TEXT("sliced"),TEXT("deliberate"),TEXT("deliberately"),TEXT("kuttet"),TEXT("kutt")})||Near(W,I,-5,{TEXT("cut"),TEXT("cuts"),TEXT("cutting"),TEXT("severed"),TEXT("snipped"),TEXT("sliced"),TEXT("deliberate"),TEXT("deliberately"),TEXT("kuttet"),TEXT("kutt")})))
   return TEXT("the cut cable is Story's");
  if(L==TEXT("tomas"))return TEXT("Tomas is Story's");
  if(StartsAny(L,{TEXT("silhouette"),TEXT("silhuett")})&&Near(W,I,-3,{TEXT("third"),TEXT("three"),TEXT("3rd"),TEXT("tredje"),TEXT("tre")}))return TEXT("the third silhouette is Story's");
  if(AnyOf(L,{TEXT("third"),TEXT("tredje")})&&Near(W,I,2,{TEXT("figure"),TEXT("shape"),TEXT("silhouette"),TEXT("figur")}))return TEXT("the third figure is Story's");
  if(L==TEXT("8.15")||L==TEXT("8,15")||(L==TEXT("eight")&&Near(W,I,1,{TEXT("fifteen")})))return TEXT("8.15 is Story's");
  if(L==TEXT("how")&&Near(W,I,6,{TEXT("taken"),TEXT("abducted"),TEXT("abduction"),TEXT("lifted"),TEXT("beamed"),TEXT("grabbed")}))return TEXT("how anyone was taken is never told");
  if(L==TEXT("took")&&Near(W,I,2,{TEXT("him"),TEXT("her"),TEXT("them"),TEXT("reyes"),TEXT("ortiz"),TEXT("mara")})&&Near(W,I,-4,{TEXT("how"),TEXT("they"),TEXT("it"),TEXT("light"),TEXT("something"),TEXT("what")}))return TEXT("how anyone was taken is never told");
  if(AnyOf(L,{TEXT("reyes"),TEXT("ortiz"),TEXT("mara")})&&(Near(W,I,6,{TEXT("taken"),TEXT("took"),TEXT("abducted"),TEXT("abduction"),TEXT("lifted"),TEXT("beamed"),TEXT("grabbed"),TEXT("pulled")})||Near(W,I,-6,{TEXT("taken"),TEXT("took"),TEXT("abducted"),TEXT("abduction"),TEXT("lifted"),TEXT("beamed"),TEXT("grabbed"),TEXT("pulled")})))
   return TEXT("how Reyes or Ortiz was taken is never told");
  if(L==TEXT("beamed")||(L==TEXT("beam")&&Near(W,I,1,{TEXT("up"),TEXT("him"),TEXT("her"),TEXT("them")})))return TEXT("how anyone was taken is never told");
 }
 return FString();
}

TArray<FString> Lint(const FS47Script& S,TArray<FString>* Warnings)
{
 TArray<FString> E;
 const auto Words=[&E](const FString& Where,const FString& Text){const FString Why=LintText(Text);if(!Why.IsEmpty())E.Add(FString::Printf(TEXT("%s: %s"),*Where,*Why));};
 if(S.Id.IsEmpty()||CleanId(S.Id)!=S.Id)E.Add(TEXT("id: a to z, 0 to 9 and _ only"));
 Words(TEXT("name"),S.Name);
 const FS47ScriptTrigger& T=S.Trigger;
 if(T.DayTo>0&&T.DayFrom>T.DayTo)E.Add(TEXT("trigger: the days run backwards"));
 if(T.NightTo>0&&T.NightFrom>T.NightTo)E.Add(TEXT("trigger: the nights run backwards"));
 if((T.HourFrom<0)!=(T.HourTo<0))E.Add(TEXT("trigger: an hour window needs both ends"));
 for(const FS47ScriptCond& C:T.Conds)
 {
  if(!CondKinds().Contains(C.If))E.Add(FString::Printf(TEXT("condition \"%s\" is not known"),*C.If));
  else if((C.If==TEXT("finding")||C.If==TEXT("no_finding")||C.If==TEXT("near")||C.If==TEXT("far"))&&C.Arg.IsEmpty())E.Add(FString::Printf(TEXT("condition %s needs an id"),*C.If));
  else if(C.If==TEXT("weather")&&!WeatherWords().Contains(C.Arg))E.Add(FString::Printf(TEXT("condition weather: \"%s\" is not a weather word"),*C.Arg));
  else if(C.If.StartsWith(TEXT("case_"))&&(C.Num<0||C.Num>7))E.Add(TEXT("condition case: a case line is 0 to 7"));
  else if(C.If==TEXT("door_shut_behind")&&C.Arg.IsEmpty())E.Add(TEXT("condition door_shut_behind needs a door's id")); // TRIGGERS-20261201
  else if(C.If==TEXT("still_for")&&!(C.Num>=S47Tension::StillLeastS&&C.Num<=600))E.Add(TEXT("condition still_for: its seconds are 1 to 600"));
  else if(C.If==TEXT("looked_away")&&!(C.Num>=0&&C.Num<=600))E.Add(TEXT("condition looked_away: its seconds are 0 to 600"));
  else if(S47ScriptLocal::StoryCond(C.If)&&!S47ScriptLocal::FlagId(C.Arg))E.Add(FString::Printf(TEXT("condition %s needs a story flag's id (a to z, 0 to 9 and _)"),*C.If)); // DIRECTOR-MODE-01
 }
 // DIRECTOR-MODE-01 (slice 3): the volume's limits, written as what must hold so that a number that is not one fails.
 {
  const bool bOwnPoint=T.Point.bSet&&T.Place.IsEmpty();
  if(T.Shape==ES47ScriptShape::Box)
  {
   if(!bOwnPoint)E.Add(TEXT("trigger: a box needs a point of its own (not a place)"));
   if(!(T.HalfX>=.5&&T.HalfX<=500&&T.HalfZ>=.5&&T.HalfZ<=500))E.Add(TEXT("trigger: a box's half sizes are 0.5 to 500 m"));
   if(!FMath::IsFinite(T.Yaw))E.Add(TEXT("trigger: a box's yaw is a number"));
  }
  if(!(T.Height>=0&&T.Height<=300))E.Add(TEXT("trigger: height is 0 to 300 m (0: any)"));
  if(T.Mode!=ES47ScriptMode::Enter&&!bOwnPoint)E.Add(FString::Printf(TEXT("trigger: %s needs a point of its own (not a place)"),S47ScriptLocal::ModeName(T.Mode)));
  if(T.Mode==ES47ScriptMode::Look&&!(T.Degrees>=1&&T.Degrees<=60))E.Add(TEXT("trigger: look within 1 to 60 degrees"));
  if(T.Mode==ES47ScriptMode::Look&&!(T.LookRange>=1&&T.LookRange<=400))E.Add(TEXT("trigger: look from 1 to 400 m"));
  if(!(T.Dwell>=0&&T.Dwell<=600))E.Add(TEXT("trigger: dwell is 0 to 600 s"));
  if(!T.HasWhere()&&(T.Height!=0||T.Dwell!=0))E.Add(TEXT("trigger: height and dwell need a place or a point"));
 }
 if(S.Actions.IsEmpty())E.Add(TEXT("no actions"));
 // A figure is never only a hint; a glimpse is one that goes when it is looked at (TIERS-20261109).
 if(S.HasFigure()&&S.Tier==ES47Allowed::Hint)E.Add(TEXT("tier: a figure is a glimpse at least"));
 if(S.Tier==ES47Allowed::Glimpse&&S.Actions.ContainsByPredicate([](const FS47ScriptAction& A){return A.Do==ES47ScriptAct::Figure&&!A.bFlag;}))
  E.Add(TEXT("tier: a glimpse vanishes when looked at; every figure needs vanish_seen"));
 for(int32 I=0;I<S.Actions.Num();++I)
 {
  const FS47ScriptAction& A=S.Actions[I];
  const FString Where=FString::Printf(TEXT("action %d (%s)"),I+1,ActName(A.Do));
  Words(Where,A.Text);Words(Where,A.Title);
  switch(A.Do)
  {
  case ES47ScriptAct::Figure:if(!Bodies().Contains(A.Kind))E.Add(Where+TEXT(": not a body")); if(A.Path.IsEmpty())E.Add(Where+TEXT(": no path"));break;
  case ES47ScriptAct::Sky:if(!Forms().Contains(A.Kind))E.Add(Where+TEXT(": not a formation"));break;
  case ES47ScriptAct::Sound:if(A.Text.IsEmpty())E.Add(Where+TEXT(": no recording named"));if(!SoundWhere().Contains(A.Who))E.Add(Where+TEXT(": not a place for a sound"));if(A.Who==TEXT("placed")&&!A.Point.bSet)E.Add(Where+TEXT(": placed, but no point"));break;
  case ES47ScriptAct::Fault:if(!FaultKinds().Contains(A.Kind))E.Add(Where+TEXT(": not a fault"));break;
  case ES47ScriptAct::Dish:if(A.Index<-1||A.Index>26)E.Add(Where+TEXT(": an antenna is 0 to 26, or -1 for all"));break;
  case ES47ScriptAct::Line:if(A.Text.IsEmpty())E.Add(Where+TEXT(": nothing to say"));if(!Voices().Contains(A.Who))E.Add(Where+TEXT(": not a voice"));break;
  case ES47ScriptAct::Toast:case ES47ScriptAct::Note:if(A.Text.IsEmpty())E.Add(Where+TEXT(": no text"));break;
  case ES47ScriptAct::Evidence:if(A.Kind.IsEmpty()||A.Text.IsEmpty())E.Add(Where+TEXT(": a finding needs an id and a text"));break;
  case ES47ScriptAct::Look:if(!A.Point.bSet)E.Add(Where+TEXT(": no point to look at"));break;
  case ES47ScriptAct::Wait:if(A.bFlag&&!A.Point.bSet)E.Add(Where+TEXT(": until looked at, but no point"));break;
  case ES47ScriptAct::Shot:
  {
   // SHOT-BEAT-01: the limits of S47Shot.h (MaxSecs, FovMin/FovMax, LeastFade/MostFade, LeastReach, MostTravel), written as what
   // must hold so that a number that is not one fails. The distances here are road-local with Up; in play each is over its ground.
   if(A.Path.IsEmpty())E.Add(Where+TEXT(": no eye"));
   if(A.Path.Num()>2)E.Add(Where+TEXT(": two eyes at most"));
   if(!A.Point.bSet)E.Add(Where+TEXT(": no point to look at"));
   if(!(A.Secs>=1&&A.Secs<=30))E.Add(Where+TEXT(": held 1 to 30 s"));
   if(!(A.Fov>=20&&A.Fov<=90)||!(A.Fov2==0||(A.Fov2>=20&&A.Fov2<=90)))E.Add(Where+TEXT(": a lens is 20 to 90 degrees (fov2 0: the same)"));
   if(!(A.In>=.3&&A.In<=3&&A.Out>=.3&&A.Out<=3))E.Add(Where+TEXT(": in and out 0.3 to 3 s"));
   // DIRECTOR-MODE-01, step 3: a little under the land's line too (ShotLeastUp), for a floor indoors that lies under it.
   const auto Up=[](const FS47ScriptPoint& P){return P.Up>=ShotLeastUp&&P.Up<=ShotMostUp;};
   const auto At=[](const FS47ScriptPoint& P){return FVector(P.X,P.Up,P.Z);};
   bool bUp=!A.Point.bSet||Up(A.Point);
   for(const FS47ScriptPoint& P:A.Path)bUp&=Up(P);
   if(!bUp)E.Add(Where+FString::Printf(TEXT(": up %.0f to %.0f m"),ShotLeastUp,ShotMostUp));
   // DIRECTOR-MODE-01, step 3: a room of its own is one the game has, and every shot of a script is in the same one (or all on the land):
   // the script starts only in that room (Ready), where the land's points are not.
   if(!A.Room.IsEmpty()&&!Rooms().Contains(A.Room))E.Add(Where+FString::Printf(TEXT(": \"%s\" is not a room of its own (%s)"),*A.Room,*FString::Join(Rooms(),TEXT(", "))));
   {
    const FString First=ShotRoom(S);
    if(A.Room!=First)E.Add(Where+FString::Printf(TEXT(": in %s, but another shot is in %s (one script, one room)"),A.Room.IsEmpty()?TEXT("the land"):*A.Room,First.IsEmpty()?TEXT("the land"):*First));
   }
   if(A.Point.bSet&&A.Path.ContainsByPredicate([&At,&A](const FS47ScriptPoint& P){return !(FVector::Dist(At(P),At(A.Point))>=.5);}))E.Add(Where+TEXT(": an eye on the point it looks at (0.5 m at least)"));
   if(A.Path.Num()>1&&!(FVector::Dist(At(A.Path[0]),At(A.Path[1]))<=200))E.Add(Where+TEXT(": the two eyes 200 m apart at most"));
   break;
  }
  default:break;
  }
 }
 if(Warnings)
 {
  Warnings->Reset();
  // Its tier's hour in the first week, and the soonest of any week (the fourth): what a figure waits for.
  const double First=FigureFrom(S,1),Soonest=FigureFrom(S,S47NightTiers::LateFromNight);
  const FString When=FMath::IsNearlyEqual(First,Soonest)?HourText(First):FString::Printf(TEXT("%s (%s in the fourth week)"),*HourText(First),*HourText(Soonest));
  // What holds it to the night's hours: a figure, a tier the file sets, or a formation in the sky (Need, CRIT6-20261109).
  const bool bHeld=S.Need()!=ES47Allowed::Hint;
  const FString What=S.HasFigure()?FString::Printf(TEXT("a figure (%s)"),S47NightTiers::Name(S.Need())):S.bTierSet&&S.Need()==S.Tier?FString::Printf(TEXT("its tier (%s)"),S47NightTiers::Name(S.Need())):FString(TEXT("a light in the sky (a glimpse)"));
  if(bHeld&&T.HourFrom>=0)
  {
   // Does the window reach the hours it may start in at all, in any week? Look at every quarter hour of it.
   bool bAny=false;for(double H=0;H<24&&!bAny;H+=.25)bAny=InHours(H,T.HourFrom,T.HourTo)&&InHours(H,Soonest,AlienUntil);
   if(!bAny)Warnings->Add(FString::Printf(TEXT("%s only starts from %s to %s, and these hours never reach them: it will never play"),*What,*When,*HourText(AlienUntil)));
  }
  if(bHeld&&T.HourFrom<0)Warnings->Add(FString::Printf(TEXT("%s: it waits for %s whatever the trigger says"),*What,*When));
  if(bHeld&&S.bEarly)Warnings->Add(FString::Printf(TEXT("early: set on purpose, it may start from %s"),*HourText(AlienEarlyFrom)));
  // CRIT6-20261109: a tier and no figure: it now holds what the script does (its sounds, lines and findings) to that tier's hours.
  if(S.bTierSet&&!S.HasFigure())Warnings->Add(S.Tier==ES47Allowed::Hint
   ?(S.HasSky()?FString(TEXT("tier hint, but a light in the sky is a glimpse at least: it waits for the glimpse's hour")):FString(TEXT("tier hint and no figure: it plays at any hour its trigger allows")))
   :FString::Printf(TEXT("tier %s and no figure: everything it does waits for %s"),S47NightTiers::Name(S.Tier),*When));
  if(!S.bTierSet&&!S.HasFigure()&&S.HasSky())Warnings->Add(FString::Printf(TEXT("no tier set, but a light in the sky is a glimpse at least: it waits for %s"),*When));
  if(!S.bEnabled)Warnings->Add(TEXT("switched off: it plays only from PREVIEW"));
  // DIRECTOR-MODE-01, step 3: a script with its shots in a room of its own starts only in that room, where the land's points are not.
  if(const FString Room=ShotRoom(S);!Room.IsEmpty())
  {
   Warnings->Add(FString::Printf(TEXT("its shots are in %s: it starts only while the player is there"),*Room));
   if(T.HasWhere())Warnings->Add(FString::Printf(TEXT("its trigger's place or point is on the land, never in %s: it will never play (leave WHERE anywhere)"),*Room));
   const bool bLandPoints=S.Actions.ContainsByPredicate([](const FS47ScriptAction& X)
   {
    return X.Do!=ES47ScriptAct::Shot&&(X.Do==ES47ScriptAct::Figure||(X.Do==ES47ScriptAct::Sound&&X.Who==TEXT("placed"))||((X.Do==ES47ScriptAct::Fault||X.Do==ES47ScriptAct::Look||(X.Do==ES47ScriptAct::Wait&&X.bFlag))&&X.Point.bSet));
   });
   if(bLandPoints)Warnings->Add(FString::Printf(TEXT("its figures, placed sounds, looks and waits are on the land, not in %s"),*Room));
  }
 }
 return E;
}

double FigureFrom(const FS47Script& S,int32 Night)
{
 return S.bEarly?AlienEarlyFrom:S47NightTiers::FromClockHour(S.Need(),Night);
}

bool InHours(double Hour,double From,double To)
{
 if(From<0||To<0)return true;
 if(FMath::IsNearlyEqual(From,To))return true;
 return From<To?(Hour>=From&&Hour<To):(Hour>=From||Hour<To);
}

bool CondHolds(const FS47ScriptCond& C,const FS47ScriptNow& Now)
{
 const FString& I=C.If;
 const auto Found=[&Now](const FString& Id)
 {
  if(!Now.HasFinding)return false;
  return Now.HasFinding(Id);
 };
 if(I==TEXT("finding"))return Found(C.Arg);
 if(I==TEXT("no_finding"))return !Found(C.Arg);
 if(I.StartsWith(TEXT("case_")))
 {
  const int32 St=Now.CaseState?Now.CaseState(int32(C.Num)):0;
  return I==TEXT("case_open")?St==1:I==TEXT("case_closed")?St==2:St==0;
 }
 if(I==TEXT("weather"))return Now.Weather.Contains(C.Arg);
 if(I==TEXT("moon_min"))return Now.MoonLit>=C.Num;
 if(I==TEXT("moon_max"))return Now.MoonLit<=C.Num;
 if(I==TEXT("moon_up"))return Now.bMoonUp;
 if(I==TEXT("indoors"))return Now.bIndoors;
 if(I==TEXT("outdoors"))return !Now.bIndoors;
 if(I==TEXT("in_truck"))return Now.bInTruck;
 if(I==TEXT("on_foot"))return !Now.bInTruck;
 if(S47Tension::TriggerCond(I)) // TRIGGERS-20261201 (slice 5): only with s47.tension.Triggers; off they never hold
 {
  if(!Now.bTriggers)return false;
  if(I==TEXT("lamp_on"))return Now.bLampOn;
  if(I==TEXT("lamp_off"))return !Now.bLampOn;
  if(I==TEXT("engine_off"))return !Now.bEngineOn;
  if(I==TEXT("still_for"))return Now.StillFor>=FMath::Max(S47Tension::StillLeastS,C.Num);
  if(I==TEXT("looked_away"))return Now.LookAway.Holds(C.Num);
  return Now.bIndoors&&!C.Arg.IsEmpty()&&Now.DoorShut&&Now.DoorShut(C.Arg); // door_shut_behind
 }
 if(S47ScriptLocal::StoryCond(I)) // DIRECTOR-MODE-01: as FS47StoryDirector::CondHolds, no director no flag
 {
  const bool bHas=Now.HasStoryFlag&&Now.HasStoryFlag(C.Arg);
  return I==TEXT("story_flag")?bHas:!bHas;
 }
 if(I==TEXT("near")||I==TEXT("far"))
 {
  FVector2D At;double R=0;
  if(!Now.bHasRoad||!Now.PlaceAt||!Now.PlaceAt(C.Arg,At,R))return false;
  const double D=FVector2D::Distance(At,Now.Road);
  return I==TEXT("near")?D<=C.Num:D>=C.Num;
 }
 return false;
}

bool Ready(const FS47Script& S,const FS47ScriptNow& Now,const FS47ScriptMemory& Mem,FString& Why,bool bPreview)
{
 Why.Reset();
 const TArray<FString> Errors=Lint(S);
 if(Errors.Num()){Why=Errors[0];return false;}
 // The night's tier (S47NightTiers): a full figure from two, a glimpse from midnight, an hour sooner in the fourth week; early, from
 // the evening, only when the file says so.
 const double From=FigureFrom(S,Now.Night);
 // CRIT6-20261109: what a script needs is its Need (a figure, a tier set, a light in the sky); a plain hint at any hour.
 const bool bAlienHours=S.Need()==ES47Allowed::Hint||InHours(Now.Hour(),From,AlienUntil);
 // DIRECTOR-MODE-01, step 3: shots in a room of its own (room 6) are seen only from in there.
 const FString Room=ShotRoom(S);
 const bool bRoomHere=Room.IsEmpty()||Now.Room==Room;
 if(bPreview)
 {
  if(!bAlienHours)Why=FString::Printf(TEXT("in play this waits for %s (%s, %s)"),*HourText(From),S.HasFigure()?TEXT("a figure"):TEXT("its tier"),S47NightTiers::Name(S.Need()));
  if(Now.bBigEvent)Why+=(Why.IsEmpty()?FString():FString(TEXT("; ")))+TEXT("in play this waits: ")+Now.BigWhy;
  if(!bRoomHere)Why+=(Why.IsEmpty()?FString():FString(TEXT("; ")))+FString::Printf(TEXT("its shots are in %s, so here they are left out"),*Room);
  return true;
 }
 if(!S.bEnabled){Why=TEXT("switched off");return false;}
 const int32 Times=Mem.Count.FindRef(S.Id);
 if(S.Repeat==ES47ScriptRepeat::Once&&Times>0){Why=TEXT("played once already");return false;}
 if(S.Repeat==ES47ScriptRepeat::Nightly&&Times>0&&Mem.LastNight.FindRef(S.Id)==Now.Night){Why=TEXT("played tonight already");return false;}
 if(S.Repeat==ES47ScriptRepeat::Always&&Times>0&&Now.Clock-Mem.LastClock.FindRef(S.Id)<S.CooldownMin*60){Why=TEXT("cooling down");return false;}
 const FS47ScriptTrigger& T=S.Trigger;
 if(T.DayFrom>0&&Now.Day<T.DayFrom){Why=TEXT("too early a day");return false;}
 if(T.DayTo>0&&Now.Day>T.DayTo){Why=TEXT("its days are over");return false;}
 if(T.NightFrom>0&&Now.Night<T.NightFrom){Why=TEXT("too early a night");return false;}
 if(T.NightTo>0&&Now.Night>T.NightTo){Why=TEXT("its nights are over");return false;}
 if(!InHours(Now.Hour(),T.HourFrom,T.HourTo)){Why=TEXT("outside its hours");return false;}
 if(!bAlienHours){Why=FString::Printf(TEXT("%s (%s) waits for %s"),S.HasFigure()?TEXT("a figure"):TEXT("its tier"),S47NightTiers::Name(S.Need()),*HourText(From));return false;}
 if(!bRoomHere){Why=FString::Printf(TEXT("its shots are in %s, the player is not"),*Room);return false;}
 if(T.HasWhere())
 {
  // DIRECTOR-MODE-01 (slice 3): the volume's mode (the plain circle entered: within Radius, as before), then how long it has held.
  // The player asks every 2 s (every 0.25 s for a script whose trigger HasVolume): a plain circle crossed between two asks is missed.
  if(!ModeHolds(T,Now,&Why))return false;
  if(!(Now.Held>=T.Dwell)){Why=FString::Printf(TEXT("held %.1f of its %.1f s"),Now.Held,T.Dwell);return false;}
 }
 for(const FS47ScriptCond& C:T.Conds)if(!CondHolds(C,Now)){Why=FString::Printf(TEXT("condition %s"),*C.If);return false;}
 if(Now.bBigEvent){Why=TEXT("waits: ")+Now.BigWhy;return false;}
 return true;
}

// ---------- DIRECTOR-MODE-01 (slice 3): the trigger volume ----------

bool Inside(const FS47ScriptTrigger& T,const FS47ScriptPoint& P){return S47ScriptLocal::InsideAround(T,T.Point.Road(),P);}

TArray<FS47ScriptPoint> Outline(const FS47ScriptTrigger& T,int32 Segments)
{
 TArray<FS47ScriptPoint> Out;
 const bool bBox=T.Shape==ES47ScriptShape::Box;
 const int32 N=FMath::Max(Segments,bBox?5:4),Open=N-1; // Open points, then the first again
 // The box's own frame turned forward by its Yaw (InsideAround turns back by the same); a circle is not turned.
 const double Turn=bBox?T.Yaw:0.,TC=FMath::Cos(Turn),TS=FMath::Sin(Turn);
 const auto Add=[&Out,&T,TC,TS](double LX,double LZ)
 {
  FS47ScriptPoint P;P.X=T.Point.X+LX*TC-LZ*TS;P.Z=T.Point.Z+LX*TS+LZ*TC;P.Up=T.Point.Up;P.bSet=true;
  Out.Add(P);
 };
 if(!bBox)for(int32 I=0;I<Open;++I){const double A=UE_TWO_PI*I/Open;Add(T.Radius*FMath::Cos(A),T.Radius*FMath::Sin(A));}
 else
 {
  // Its four corners, and the other points shared out along the edges, the longest stretch first.
  const double HX=T.HalfX,HZ=T.HalfZ;
  const FVector2D Corner[4]={FVector2D(-HX,-HZ),FVector2D(HX,-HZ),FVector2D(HX,HZ),FVector2D(-HX,HZ)};
  int32 On[4]={1,1,1,1};
  for(int32 K=4;K<Open;++K)
  {
   int32 Best=0;double Most=-1;
   for(int32 E=0;E<4;++E){const double Gap=(E%2==0?2*HX:2*HZ)/On[E];if(Gap>Most){Most=Gap;Best=E;}}
   ++On[Best];
  }
  for(int32 E=0;E<4;++E)
  {
   const FVector2D A=Corner[E],B=Corner[(E+1)%4];
   for(int32 K=0;K<On[E];++K){const FVector2D P=A+(B-A)*(double(K)/On[E]);Add(P.X,P.Y);}
  }
 }
 if(Out.Num()){const FS47ScriptPoint First=Out[0];Out.Add(First);}
 return Out;
}

bool InVolume(const FS47ScriptTrigger& T,const FS47ScriptNow& Now)
{
 FVector2D Mid;
 return Now.bHasRoad&&T.HasWhere()&&S47ScriptLocal::MidOf(T,Now,Mid)&&S47ScriptLocal::InsideAround(T,Mid,S47ScriptLocal::PlayerPoint(Now));
}

bool ModeHolds(const FS47ScriptTrigger& T,const FS47ScriptNow& Now,FString* Why)
{
 using namespace S47ScriptLocal;
 const auto No=[Why](const TCHAR* What){if(Why)*Why=What;return false;};
 if(!T.HasWhere())return true;
 if(!Now.bHasRoad)return No(TEXT("no player on the land"));
 FVector2D Mid;
 if(!MidOf(T,Now,Mid))return No(TEXT("its place is not on the list"));
 const bool bIn=InsideAround(T,Mid,PlayerPoint(Now));
 switch(T.Mode)
 {
 case ES47ScriptMode::Look:
  // Seen from anywhere within its range (along the ground); the view's test itself is the player's (bLooking).
  if(!(FVector2D::Distance(Mid,Now.Road)<=T.LookRange))return No(TEXT("too far to see its place"));
  if(!Now.bLooking)return No(TEXT("its place is not looked at"));
  return true;
 case ES47ScriptMode::Leave:
  if(!Now.bWasInside)return No(TEXT("not been at its place yet"));
  if(bIn)return No(TEXT("still at its place"));
  return true;
 default:
  if(!bIn)return No(TEXT("not at its place"));
  return true;
 }
}
}

bool S47Script::SaysFortySeven(const FString& Shown)
{
 return Shown.Replace(TEXT("."),TEXT("")).Contains(TEXT("47"));
}

FString S47Script::TapeSeconds(double Seconds, int32 Decimals, bool bRunning, bool bPad)
{
 Decimals=FMath::Clamp(Decimals,0,2);
 const double Step=Decimals==0?1.:Decimals==1?.1:.01;
 const auto Say=[Decimals,bPad](double V)
 {
  V=FMath::Max(0.,V);
  FString Out=Decimals==0?FString::Printf(TEXT("%.0f"),V):Decimals==1?FString::Printf(TEXT("%.1f"),V):FString::Printf(TEXT("%.2f"),V);
  if(bPad&&V<9.95)Out=TEXT("0")+Out;
  return Out;
 };
 const FString Plain=Say(Seconds);
 if(!SaysFortySeven(Plain))return Plain;
 for(int32 K=1;K<=3;++K)
 {
  const FString Down=Say(Seconds-K*Step);if(!SaysFortySeven(Down))return Down;
  if(!bRunning){const FString Up=Say(Seconds+K*Step);if(!SaysFortySeven(Up))return Up;}
 }
 return Say(FMath::FloorToDouble(Seconds)-1);
}

FString S47Script::PlayerClock(double Clock)
{
 int32 S=FMath::IsFinite(Clock)?int32(FMath::Fmod(FMath::Fmod(Clock,86400.)+86400.,86400.)):0;
 S=S/60*60;
 FString T;
 for(int32 Try=0;Try<4;++Try)
 {
  T=FString::Printf(TEXT("%02d:%02d"),(S/3600)%24,(S/60)%60);
  if(!SaysFortySeven(T.Replace(TEXT(":"),TEXT("")))&&T!=TEXT("08:15")&&T!=TEXT("20:15"))break;
  S+=60;
 }
 return T;
}

FString S47Script::PlayerCounter(double Seconds)
{
 int32 Whole=FMath::IsFinite(Seconds)?FMath::Clamp(FMath::RoundToInt(Seconds),0,99*60):0;
 if(Whole/60==47)Whole=48*60; // forty-seven minutes on the counter: past them
 FString T;
 for(int32 Try=0;Try<4;++Try)
 {
  T=FString::Printf(TEXT("%d:%02d"),Whole/60,Whole%60);
  if(!SaysFortySeven(T.Replace(TEXT(":"),TEXT("")))&&T!=TEXT("8:15"))break;
  ++Whole;
 }
 return T;
}
