#include "S47WorldCmd.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47TextFix.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Omen.h"
#include "S47RoomLights.h"
#include "S47SaroLocks.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WorldCmd,Log,All);

// EVENT-VOCAB-20261204: the shared command vocabulary (S47WorldCmd.h). The built-in routes call what the event scripts and the
// dread beats already called; nothing here changes how a lamp, a room or a lock behaves.

namespace S47WorldCmdLocal
{
 const TCHAR* const VerbNames[int32(ES47Verb::Count)]={TEXT("on"),TEXT("off"),TEXT("flicker"),TEXT("lock"),TEXT("unlock"),TEXT("pulse")};
 struct FAlias { const TCHAR* Name; ES47Verb Verb; };
 // The old words the event scripts and the plan used (show, hide), and the plan's Norwegian (paa, av, flimre, laas).
 const FAlias Aliases[]={
  {TEXT("show"),ES47Verb::On},{TEXT("lit"),ES47Verb::On},{TEXT("paa"),ES47Verb::On},{TEXT("p\u00e5"),ES47Verb::On},
  {TEXT("hide"),ES47Verb::Off},{TEXT("dark"),ES47Verb::Off},{TEXT("out"),ES47Verb::Off},{TEXT("av"),ES47Verb::Off},
  {TEXT("flimre"),ES47Verb::Flicker},{TEXT("laas"),ES47Verb::Lock},{TEXT("l\u00e5s"),ES47Verb::Lock},{TEXT("wave"),ES47Verb::Pulse}};
 constexpr double MostSeconds=600;

 bool CleanKind(const FString& K)
 {
  if(K.IsEmpty())return false;
  for(const TCHAR C:K)if(!((C>='a'&&C<='z')||(C>='0'&&C<='9')||C=='_'))return false;
  return true;
 }
 bool Number(const FString& Word,double& Out)
 {
  if(Word.IsEmpty()||!Word.IsNumeric())return false;
  Out=FCString::Atod(*Word);
  return FMath::IsFinite(Out);
 }
 FString Num(double D){return FString::SanitizeFloat(D,0);}

 TMap<FString,S47WorldCmd::FRoute>& Own(){static TMap<FString,S47WorldCmd::FRoute> R;return R;}

 // Review of f675ee536: a flicker asked by a command ends by itself after its duration (1.5 s when none is given), per source,
 // the latest end winning; "flashlight on" from the same source ends it at once. The clock is the game's (US47Main::T).
 struct FFlick { double Until=0; TWeakObjectPtr<US47Main> M; };
 TMap<FString,FFlick>& Flicks(){static TMap<FString,FFlick> F;return F;}
 FTSTicker::FDelegateHandle& FlickTicker(){static FTSTicker::FDelegateHandle H;return H;}
 void EndFlick(US47Main* M,const FString& Source,const TCHAR* Why)
 {
  if(M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,Source);
  UE_LOG(LogS47WorldCmd,Display,TEXT("S47: cmd flashlight on (from %s): the flicker ends (%s)"),*Source,Why);
 }
 bool TickFlicks(float)
 {
  TArray<FString> Due;
  for(const TPair<FString,FFlick>& P:Flicks())
  {
   US47Main* Main=P.Value.M.Get();
   if(!Main||Main->T>=P.Value.Until)Due.Add(P.Key);
  }
  for(const FString& Src:Due){US47Main* Main=Flicks()[Src].M.Get();Flicks().Remove(Src);if(Main)EndFlick(Main,Src,TEXT("its duration is over"));}
  if(Flicks().IsEmpty()){FlickTicker().Reset();return false;}
  return true;
 }
 // Pure (self-tested): when a flicker asked at Now for Duration ends, given the end already booked (below zero: none).
 double FlickUntil(double Now,double Duration,double Booked){return FMath::Max(Booked,Now+(Duration>0?Duration:S47WorldCmd::DefaultFlickerSecs));}
 void BookFlick(US47Main* M,const FString& Source,double Duration)
 {
  FFlick& F=Flicks().FindOrAdd(Source);
  const bool bNew=!F.M.IsValid();
  F.Until=FlickUntil(M->T,Duration,bNew?-1.:F.Until);F.M=M;
  if(!FlickTicker().IsValid())FlickTicker()=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickFlicks));
 }
 // Review of f675ee536: what a shipped player must not do by a command (unlock a door): only in a developer build, and there only
 // in a developer run when the F10 menu locks its developer lines (the same test as FS47DevEvents, TOM-1127-20).
 bool DevAllowed(const US47Main* M)
 {
#if UE_BUILD_SHIPPING
  (void)M;
  return false;
#else
  return !S47TextFixOn()||(M&&M->Flow&&M->Flow->bDevRun);
#endif
 }

 using S47WorldCmd::EResult;
 // The built-in routes: each calls the implementation that was there before.
 bool BuiltIn(const FString& Kind)
 {
  return Kind==TEXT("flashlight")||Kind==TEXT("town")||Kind==TEXT("node")||Kind==TEXT("room")||Kind==TEXT("door")||Kind==TEXT("gear");
 }
 EResult Route(US47Main* M,const FS47WorldCmd& C,FString& What)
 {
  if(!M){What=TEXT("no game");return EResult::NotHere;}
  if(C.Kind==TEXT("flashlight"))
  {
   // The event script's lamp beat (FS47EventBeats::Fire, light kind lamp) and its end (Step, Stop).
   FS47Flashlight* L=M->Night?M->Night->Flashlight.Get():nullptr;
   if(!L){What=TEXT("no flashlight");return EResult::NotHere;}
   if(C.Verb==ES47Verb::Flicker)
   {
    L->Flicker(FMath::Clamp(C.Intensity,0.,1.),C.Source);BookFlick(M,C.Source,C.Duration);
    What=FString::Printf(TEXT("the flashlight, until %.1f s"),Flicks()[C.Source].Until);
    return EResult::Done;
   }
   if(C.Verb==ES47Verb::On){L->Flicker(0,C.Source);Flicks().Remove(C.Source);What=TEXT("the flashlight steady");return EResult::Done;}
   return EResult::NoVerb;
  }
  if(C.Kind==TEXT("town"))
  {
   // The event script's town beat (light kind town): Caliche's lamps go out one by one and come back (FS47Town::WAVE_HOLD).
   if(!C.Id.IsEmpty()&&C.Id!=TEXT("lamps")){What=TEXT("the town has only its lamps");return EResult::NoTarget;}
   if(C.Verb!=ES47Verb::Pulse)return EResult::NoVerb;
   FS47Town* T=M->TownLayer?M->TownLayer->Town.Get():nullptr;
   if(T)T->LampWave(M->T);
   What=T?TEXT("Caliche's lamps"):TEXT("no town here");
   return T?EResult::Done:EResult::NotHere;
  }
  if(C.Kind==TEXT("node"))
  {
   // The event script's show and hide beats.
   if(C.Verb!=ES47Verb::On&&C.Verb!=ES47Verb::Off)return EResult::NoVerb;
   const int32 Node=M->Web?M->Web->Handle(C.Id):-1;
   if(Node<0){What=C.Id+TEXT(": not in this scene");return EResult::NoTarget;}
   M->Web->SetVisible(Node,C.Verb==ES47Verb::On);
   What=C.Id;
   return EResult::Done;
  }
  if(C.Kind==TEXT("room"))
  {
   // FELT-0212's lights-fail beat (S47NightOperator): a SARO room out for a moment by itself, nothing saved.
   if(C.Verb!=ES47Verb::On&&C.Verb!=ES47Verb::Off)return EResult::NoVerb;
   if(!M->RoomLights||!M->RoomLights->SetDark(C.Id,C.Verb==ES47Verb::Off)){What=C.Id+TEXT(": no such room, or the room lights are not running");return EResult::NotHere;}
   What=C.Verb==ES47Verb::Off?C.Id+TEXT(" dark"):C.Id+TEXT(" as its switch says");
   return EResult::Done;
  }
  if(C.Kind==TEXT("door"))
  {
   if(C.Verb!=ES47Verb::Lock&&C.Verb!=ES47Verb::Unlock)return EResult::NoVerb;
   if(!DevAllowed(M)){What=TEXT("a developer run only");return EResult::NotHere;}
   if(!S47SaroLocks::SetLocked(C.Id,C.Verb==ES47Verb::Lock)){What=C.Id+TEXT(": not a SARO door with a lock");return EResult::NoTarget;}
   What=C.Id;
   return EResult::Done;
  }
  if(C.Kind==TEXT("gear"))
  {
   // The event script's gear beat (light kind gear) at the player: the lamp, the walkie, the truck and the screens answer (FS47Omen).
   if(C.Verb!=ES47Verb::Pulse)return EResult::NoVerb;
   if(!M->Omen){What=TEXT("no signs here");return EResult::NotHere;}
   FS47OmenSource Src;Src.Id=TEXT("cmd:")+C.Source;
   Src.At=M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector;
   Src.Severity=FMath::Clamp(C.Intensity,0.,1.);Src.Reach=FS47Omen::ReachFor(Src.Severity);
   M->Omen->Post(Src,FMath::Max(1.,C.Duration));
   What=TEXT("the gear");
   return EResult::Done;
  }
  What=TEXT("no such target");
  return EResult::NoTarget;
 }
}

namespace S47WorldCmd
{
const TCHAR* VerbName(ES47Verb V){return int32(V)<int32(ES47Verb::Count)?S47WorldCmdLocal::VerbNames[int32(V)]:TEXT("?");}

bool VerbFrom(const FString& Name,ES47Verb& Out)
{
 const FString L=Name.ToLower();
 for(int32 I=0;I<int32(ES47Verb::Count);++I)if(L==S47WorldCmdLocal::VerbNames[I]){Out=ES47Verb(I);return true;}
 for(const S47WorldCmdLocal::FAlias& A:S47WorldCmdLocal::Aliases)if(L==A.Name){Out=A.Verb;return true;}
 return false;
}

bool Parse(const FString& Text,FS47WorldCmd& Out,FString& Why)
{
 using namespace S47WorldCmdLocal;
 TArray<FString> Words;
 Text.TrimStartAndEnd().ParseIntoArrayWS(Words);
 if(Words.Num()<2){Why=TEXT("needs a target and a verb: <kind>[:<id>] <verb> [duration] [intensity] [seed]");return false;}
 if(Words.Num()>5){Why=TEXT("too many words: at most duration, intensity and seed after the verb");return false;}
 FS47WorldCmd C;
 FString Kind=Words[0],Id;
 int32 Colon=INDEX_NONE;
 if(Words[0].FindChar(TEXT(':'),Colon))
 {
  Kind=Words[0].Left(Colon);Id=Words[0].Mid(Colon+1);
  if(Id.IsEmpty()){Why=TEXT("an empty id after the colon");return false;}
 }
 Kind=Kind.ToLower();
 if(!CleanKind(Kind)){Why=FString::Printf(TEXT("kind \"%s\": a to z, 0 to 9 and _ only"),*Kind);return false;}
 C.Kind=Kind;C.Id=Id;
 if(!VerbFrom(Words[1],C.Verb)){Why=FString::Printf(TEXT("verb \"%s\" is not one of on, off, flicker, lock, unlock, pulse"),*Words[1]);return false;}
 double D=0;
 if(Words.Num()>2){if(!Number(Words[2],D)||D<0||D>MostSeconds){Why=TEXT("duration is 0 to 600 seconds");return false;}C.Duration=D;}
 if(Words.Num()>3){if(!Number(Words[3],D)||D<0||D>1){Why=TEXT("intensity is 0 to 1");return false;}C.Intensity=D;}
 if(Words.Num()>4){if(!Number(Words[4],D)||D!=FMath::RoundToDouble(D)||FMath::Abs(D)>2147483647.){Why=TEXT("seed is a whole number");return false;}C.Seed=int32(D);}
 C.Source=Out.Source.IsEmpty()?FString(TEXT("cmd")):Out.Source;
 Out=C;
 return true;
}

FString Format(const FS47WorldCmd& C)
{
 using namespace S47WorldCmdLocal;
 FString S=C.Target()+TEXT(" ")+VerbName(C.Verb);
 const bool bSeed=C.Seed!=0,bK=bSeed||C.Intensity!=1,bD=bK||C.Duration!=0;
 if(bD)S+=TEXT(" ")+Num(C.Duration);
 if(bK)S+=TEXT(" ")+Num(C.Intensity);
 if(bSeed)S+=FString::Printf(TEXT(" %d"),C.Seed);
 return S;
}

const TCHAR* ResultName(EResult R)
{
 return R==EResult::Done?TEXT("done"):R==EResult::NoTarget?TEXT("no such target"):R==EResult::NotHere?TEXT("not here"):TEXT("the target does not take this verb");
}

void AddRoute(const FString& Kind,FRoute Route){S47WorldCmdLocal::Own().Add(Kind,MoveTemp(Route));}
void RemoveRoute(const FString& Kind){S47WorldCmdLocal::Own().Remove(Kind);}
bool Routed(const FString& Kind){return S47WorldCmdLocal::Own().Contains(Kind)||S47WorldCmdLocal::BuiltIn(Kind);}

bool Apply(US47Main* M,const FS47WorldCmd& C,FString* OutWhat,EResult* OutResult)
{
 FString What;
 EResult R=EResult::NoTarget;
 if(const FRoute* Mine=S47WorldCmdLocal::Own().Find(C.Kind))R=(*Mine)(M,C,What);
 else if(S47WorldCmdLocal::BuiltIn(C.Kind))R=S47WorldCmdLocal::Route(M,C,What);
 else What=TEXT("no such target, nothing done");
 UE_LOG(LogS47WorldCmd,Display,TEXT("S47: cmd %s (from %s): %s%s%s"),*Format(C),*C.Source,ResultName(R),What.IsEmpty()?TEXT(""):TEXT(", "),*What);
 if(OutWhat)*OutWhat=What;
 if(OutResult)*OutResult=R;
 return R==EResult::Done;
}

bool Apply(UWorld* World,const FS47WorldCmd& C,FString* OutWhat)
{
 return Apply(World?US47Main::Get(World):nullptr,C,OutWhat);
}

bool ApplyText(US47Main* M,const FString& Text,const FString& Source,FString* OutWhat)
{
 FS47WorldCmd C;C.Source=Source;
 FString Why;
 if(!Parse(Text,C,Why))
 {
  UE_LOG(LogS47WorldCmd,Display,TEXT("S47: cmd \"%s\" (from %s) not read: %s; nothing done"),*Text,*Source,*Why);
  if(OutWhat)*OutWhat=Why;
  return false;
 }
 return Apply(M,C,OutWhat);
}

int32 EndFlickers(US47Main* M,const FString& Prefix)
{
 TArray<FString> Mine;
 for(const TPair<FString,S47WorldCmdLocal::FFlick>& P:S47WorldCmdLocal::Flicks())if(P.Key.StartsWith(Prefix)&&P.Value.M.Get()==M)Mine.Add(P.Key);
 for(const FString& Src:Mine){S47WorldCmdLocal::Flicks().Remove(Src);S47WorldCmdLocal::EndFlick(M,Src,TEXT("its runner stopped"));}
 return Mine.Num();
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool b,const FString& What){bOk&=b;Lines.Add(FString::Printf(TEXT("%s world cmd: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 // The text: every verb round-trips, the aliases read as their verbs, the numbers keep.
 bool bTrip=true;
 for(int32 I=0;I<int32(ES47Verb::Count);++I)
 {
  FS47WorldCmd C;C.Kind=TEXT("lamp");C.Id=TEXT("farm_yard");C.Verb=ES47Verb(I);C.Duration=2.5;C.Intensity=.7;C.Seed=I*7-3;
  FS47WorldCmd Back;FString Why;
  bTrip&=Parse(Format(C),Back,Why)&&Back.Kind==C.Kind&&Back.Id==C.Id&&Back.Verb==C.Verb&&FMath::IsNearlyEqual(Back.Duration,C.Duration)&&FMath::IsNearlyEqual(Back.Intensity,C.Intensity)&&Back.Seed==C.Seed&&Format(Back)==Format(C);
 }
 Check(bTrip,TEXT("each verb round-trips through its text with duration, intensity and seed"));
 {
  FS47WorldCmd C;FString Why;
  Check(Parse(TEXT("lamp:farm_yard flicker 2.5"),C,Why)&&C.Kind==TEXT("lamp")&&C.Id==TEXT("farm_yard")&&C.Verb==ES47Verb::Flicker&&C.Duration==2.5&&C.Intensity==1&&C.Seed==0&&Format(C)==TEXT("lamp:farm_yard flicker 2.5"),
   TEXT("\"lamp:farm_yard flicker 2.5\" reads as the plan writes it, and is written back the same"));
  Check(Parse(TEXT("  Flashlight   ON "),C,Why)&&C.Kind==TEXT("flashlight")&&C.Id.IsEmpty()&&C.Verb==ES47Verb::On&&Format(C)==TEXT("flashlight on"),TEXT("a target without an id, any case and spacing"));
  Check(Parse(TEXT("node:room.objs.mug hide"),C,Why)&&C.Id==TEXT("room.objs.mug")&&C.Verb==ES47Verb::Off,TEXT("the old show and hide are on and off (a web key keeps its dots)"));
  ES47Verb V=ES47Verb::Count;
  Check(VerbFrom(TEXT("show"),V)&&V==ES47Verb::On&&VerbFrom(TEXT("av"),V)&&V==ES47Verb::Off&&VerbFrom(TEXT("flimre"),V)&&V==ES47Verb::Flicker&&VerbFrom(TEXT("laas"),V)&&V==ES47Verb::Lock&&VerbFrom(TEXT("wave"),V)&&V==ES47Verb::Pulse,TEXT("the aliases"));
  Check(!Parse(TEXT("lamp"),C,Why)&&!Parse(TEXT("lamp: on"),C,Why)&&!Parse(TEXT("lamp blink"),C,Why)&&!Parse(TEXT("lamp on -1"),C,Why)&&!Parse(TEXT("lamp on 1 1.5"),C,Why)&&!Parse(TEXT("lamp on 1 .5 x"),C,Why)
   &&!Parse(TEXT("la-mp on"),C,Why)&&!Parse(TEXT("lamp on 1 1 1 1"),C,Why)&&!Parse(TEXT("lamp on 601"),C,Why),TEXT("no verb, an empty id, an unknown verb, numbers out of range, a bad kind or too many words are refused"));
 }
 // The dispatcher: each verb reaches the route of its kind, with what it said; an unknown kind does nothing.
 {
  TArray<ES47Verb> Got;
  AddRoute(TEXT("selftest"),[&Got](US47Main*,const FS47WorldCmd& C,FString& What){Got.Add(C.Verb);What=TEXT("stub");return EResult::Done;});
  bool bAll=true;
  for(int32 I=0;I<int32(ES47Verb::Count);++I)
  {
   FS47WorldCmd C;C.Kind=TEXT("selftest");C.Id=TEXT("one");C.Verb=ES47Verb(I);C.Source=TEXT("self test");
   FString What;
   bAll&=Apply((US47Main*)nullptr,C,&What)&&What==TEXT("stub")&&Got.Num()==I+1&&Got.Last()==ES47Verb(I);
  }
  Check(bAll,TEXT("on, off, flicker, lock, unlock and pulse each reach the route of their kind"));
  const int32 Before=Got.Num();
  EResult R=EResult::Done;
  FS47WorldCmd U;U.Kind=TEXT("nosuch");U.Verb=ES47Verb::Off;
  Check(!Apply((US47Main*)nullptr,U,nullptr,&R)&&R==EResult::NoTarget&&Got.Num()==Before&&!Routed(TEXT("nosuch")),TEXT("an unknown target is logged and nothing is done"));
  Check(!ApplyText(nullptr,TEXT("selftest:one sideways"),TEXT("self test"))&&Got.Num()==Before,TEXT("a text that does not read is logged and nothing is done"));
  RemoveRoute(TEXT("selftest"));
  Check(!Routed(TEXT("selftest")),TEXT("a route of one's own can be taken away"));
  bool bQuiet=true;
  for(const TCHAR* K:{TEXT("flashlight"),TEXT("town"),TEXT("node"),TEXT("room"),TEXT("door"),TEXT("gear")})
  {
   FS47WorldCmd C;C.Kind=K;C.Verb=ES47Verb::Off;
   bQuiet&=Routed(K)&&!Apply((US47Main*)nullptr,C,nullptr,&R)&&R==EResult::NotHere;
  }
  Check(bQuiet,TEXT("every built-in kind is routed, and with no game nothing is done"));
 }
 {
  // Review of f675ee536: a commanded flicker ends after its duration, 1.5 s when none is given, the latest end winning.
  using S47WorldCmdLocal::FlickUntil;
  const double A=FlickUntil(10,2.5,-1),B=FlickUntil(10,0,-1),Cx=FlickUntil(11,1,A),D=FlickUntil(11,5,A);
  Check(A==12.5&&B==10+DefaultFlickerSecs&&Cx==12.5&&D==16,TEXT("a flicker ends after its duration (1.5 s when 0), and a shorter one asked later does not cut a longer one short"));
  Check(EndFlickers(nullptr,TEXT("event:"))==0,TEXT("ending a runner's flickers when it started none does nothing"));
 }
 return bOk;
}
}

namespace
{
 // F10's console and the dev menu: s47.cmd <kind>[:<id>] <verb> [duration] [intensity] [seed], e.g. "s47.cmd room:control off".
 FAutoConsoleCommandWithWorldAndArgs GS47Cmd(TEXT("s47.cmd"),TEXT("EVENT-VOCAB-20261204: one world command, <kind>[:<id>] <verb> [duration] [intensity] [seed]. Kinds: flashlight, town, node, room, door, gear. Verbs: on, off, flicker, lock, unlock, pulse."),
  FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
  {
   US47Main* M=World?US47Main::Get(World):nullptr;
   if(!S47WorldCmdLocal::DevAllowed(M)){UE_LOG(LogS47WorldCmd,Display,TEXT("S47: cmd from the console refused: a developer run only (-S47DevRun)"));return;}
   S47WorldCmd::ApplyText(M,FString::Join(Args,TEXT(" ")),TEXT("console"));
  }));
}
