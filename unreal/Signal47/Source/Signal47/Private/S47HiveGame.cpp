#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47LoudSlots.h"
#include "S47Gaze.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47AlienAgenda.h"
#include "S47Attention.h"
#include "S47DevEvents.h"
#include "S47EventPlaces.h"
#include "S47PlasterCast.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47TextFix.h"
#include "S47NightTiers.h"
#include "S47Rhythm.h"
#include "S47SaroSave.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"

// HIVE-20261125 (S47Hive.h): the game's side of the hive. Each step of a Freeform session with the rules live: the evening's plan when a
// new night begins, what the player is doing into tonight's count (where they are in the dark, the lights, the visits held off, the
// originals kept, a taking), a watch on each act as it comes for what comes of it (the existing signals only: the attention's rise, a
// photograph, going to it, going in, the lights, a call to Dale, an answer to their lights), the journal's file, and F10's lines.
// Nothing here starts or stops anything in the world.
namespace S47HiveGameLocal
{
 using namespace S47HiveCore;
 // an act that has just come, watched for WatchSeconds of the game's clock
 struct FWatch
 {
  int32 Act=-1,Night=0;
  double Until=0,Attention0=0;
  int32 Photos0=0,Invest0=0,Calls0=0,Answers0=0;float Provoke0=0;
  bool bInside0=false,bLit0=false,bReach=false;
 };
 constexpr double WatchSeconds=1800.; // half an hour of the clock: about a minute of play in the night
 constexpr double VerdictHour=27.;    // 03:00: what of the plan has not come is asked why, once
 TArray<FWatch> Watches;
 int32 ForSeed=0,SeenVisits=-1,SeenSabs=-1,SeenTaken=-1,VerdictNight=0,PhotoReplanNight=0,CameTonight=0;
 double LastClock=-1;
 // FELT-0212 (s47.hive.PlaceMemory): the next ask of where the player is (seconds), and the casts already looked at
 double PlaceAsk=0;int32 SeenCasts=-1;
 constexpr double PlaceNear=45.;
 bool LedgerPlace(const FS47EventPlace& P){return P.Region==TEXT("land");}
 FString SkipWhy[MaxPlan];
 TArray<FString> NightSaid,Recent;
 // REVIEW5-20261125: F10's lines are added to one US47Main's DevEvents; another (a new world, a new DevEvents) gets them again
 TWeakObjectPtr<US47Main> LinesMain;TWeakPtr<FS47DevEvents> LinesEvents;
 bool LinesAddedTo(const US47Main* M){return M&&M->DevEvents.IsValid()&&LinesMain.Get()==M&&LinesEvents.Pin()==M->DevEvents;}

 struct FNow{bool bAtSaro=false,bAway=false,bDriving=false,bInside=false,bLit=false;FString Area;};
 FNow Read(US47Main* M,const FS47FreeformSession& S)
 {
  FNow N;
  N.Area=M->Web?M->Web->Area():FString();
  N.bDriving=M->World&&M->World->bDriving;
  N.bAway=S.AwayOutdoorsNow();
  N.bAtSaro=N.Area==TEXT("saro")&&!N.bAway;
  N.bInside=S47SaroSave::InStation(M);
  N.bLit=N.bInside&&S.HasPowerForReactiveLight();
  return N;
 }
 bool Reach(uint8 Where,const FNow& N)
 {
  return (Where&WAny)||((Where&WSaro)&&N.bAtSaro)||((Where&WLand)&&N.bAway&&!N.bDriving)||((Where&WRoad)&&N.bDriving)||((Where&WTown)&&!N.bAtSaro&&!N.bAway);
 }
 void Write(int32 Seed)
 {
  const TArray<FString> Lines=S47Hive::TakeJournal();
  if(Lines.IsEmpty())return;
  const FString Path=S47Hive::JournalPath(Seed);
  IFileManager& Files=IFileManager::Get();
  // capped: past the size the file becomes the one older file kept, and a new one begins
  if(Files.FileSize(*Path)>S47Hive::JournalMaxBytes)Files.Move(*(FPaths::ChangeExtension(Path,TEXT("old.jsonl"))),*Path,true,true);
  FFileHelper::SaveStringToFile(FString::Join(Lines,TEXT("\n"))+TEXT("\n"),*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&Files,FILEWRITE_Append);
 }
 // What came of a watched act: the outcome's word and its score, from what the player did since it came.
 void Close(const FWatch& W,FMind& Mind,const FNow& N,double AttentionNow)
 {
  const TArray<FAct>& A=S47Hive::Catalog();
  const FTonight& T=Mind.Now;
  const double Up=FMath::Max(0.,AttentionNow-W.Attention0);
  const int32 Photos=T.Photos-W.Photos0,Invest=T.Investigates-W.Invest0,Calls=T.Calls-W.Calls0,Answers=T.Answers-W.Answers0;
  const float Provoke=T.Provoke-W.Provoke0;
  const bool bOut=W.bInside0&&!N.bInside,bIn=!W.bInside0&&N.bInside,bLightsOn=!W.bLit0&&N.bLit&&W.bInside0;
  const TCHAR* Word=TEXT("ignored");float Score=0;
  if(Photos>0){Word=TEXT("photographed");Score=1.f;}
  else if(Answers>0){Word=TEXT("answered");Score=.95f;}
  else if(Invest>0||bOut){Word=TEXT("came_closer");Score=.9f;}
  else if(bIn){Word=TEXT("went_in");Score=.8f;}
  else if(Provoke>3.f||Up>=2.){Word=TEXT("watched");Score=.7f;}
  else if(Calls>0){Word=TEXT("called_dale");Score=.6f;}
  else if(bLightsOn){Word=TEXT("lights_on");Score=.5f;}
  else if(Up>=.5){Word=TEXT("noticed");Score=.4f;}
  const bool bReach=W.bReach||Score>0;
  if(!bReach)Word=TEXT("unseen"); // the player was not where it showed: nothing is learned of it
  const bool bChanged=bReach&&NoteOutcome(Mind,W.Act,Score);
  S47Hive::Journal(S47Hive::JournalOutcome(A,Mind,W.Act,W.Night,Word,Score,Up,bReach));
  if(A.IsValidIndex(W.Act))NightSaid.Add(FString::Printf(TEXT("%s: %s"),A[W.Act].Id,Word));
  if(bChanged)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: hive: learned: %s"),*S47Hive::BeliefLine(A,Mind,W.Act));
   S47Hive::Journal(S47Hive::JournalLearn(A,Mind,W.Act,W.Night));
   // FELT-0212 (s47.hive.LearnEcho): it learned the player reacts to this: what they did comes back on the air (S47Crosstalk)
   if(W.Act>=0&&W.Act<MaxActs&&Mind.Belief[W.Act]==2)S47Hive::NoteLearned(Word,W.Night);
  }
 }
 // The night that was: every watch closed, what of the plan never came said with its reason, tonight's count into the memory.
 void EndOf(FMind& Mind,const FNow& N,double AttentionNow)
 {
  const TArray<FAct>& A=S47Hive::Catalog();
  for(const FWatch& W:Watches)Close(W,Mind,N,AttentionNow);
  Watches.Reset();
  const FPlan P=Mind.Plan;
  for(int32 K=0;K<P.Count;++K)if(!P.bShown[K])
  {
   S47Hive::Journal(S47Hive::JournalSkip(A,P.Act[K],P.Night,SkipWhy[K]));
   if(A.IsValidIndex(P.Act[K]))NightSaid.Add(FString::Printf(TEXT("%s: never came (%s)"),A[P.Act[K]].Id,SkipWhy[K].IsEmpty()?TEXT("never_came"):*SkipWhy[K]));
  }
  EndNight(Mind,A.GetData(),A.Num());
  S47Hive::Journal(S47Hive::JournalNight(Mind,P.Night,P.Count,CameTonight));
  Recent.Add(FString::Printf(TEXT("night %d (%s): %s"),P.Night,P.Phase>=PhaseGone?TEXT("gone"):S47Hive::TacticName(P.Tactic),NightSaid.IsEmpty()?TEXT("nothing"):*FString::Join(NightSaid,TEXT(", "))));
  if(Recent.Num()>6)Recent.RemoveAt(0,Recent.Num()-6);
  UE_LOG(LogTemp,Display,TEXT("S47: hive: %s"),*Recent.Last());
  NightSaid.Reset();CameTonight=0;VerdictNight=0;
  for(FString& W:SkipWhy)W.Empty();
 }
 void AddDevLines(US47Main* M)
 {
  if(!M||!M->DevEvents)return; // (none yet: tried again next step)
  LinesMain=M;LinesEvents=M->DevEvents;
  static const TCHAR* const Group=TEXT("Hive journal (HIVE-20261125)");
  US47Main* Main=M;
  const TWeakObjectPtr<US47Main> WeakMain(M); // (REVIEW5-20261125: the line may outlive this world)
  const auto Add=[Main,WeakMain](const TCHAR* Label,const TCHAR* Note,TFunction<FString(FMind&)> Fn)
  {
   const FString Name(Label);
   if(Main->DevEvents->Events().ContainsByPredicate([&Name](const FS47DevEvents::FEvent& E){return E.Group==Group&&E.Label==Name;}))return;
   Main->DevEvents->AddFreeform(Group,Label,Note,[WeakMain,Fn]
   {
    US47Main* Live=WeakMain.Get();
    if(!Live)return;
    FMind* Mind=S47Hive::LiveMind();
    const FString Said=Mind?Fn(*Mind):FString(TEXT("the hive is off (s47.alien.Hive 1, s47.alien.Agenda 1)"));
    UE_LOG(LogTemp,Display,TEXT("S47: hive: F10: %s"),*Said);
    // PLAY-1127-B (6): developer text is for the log unless this is a developer run
    if(Live->UI&&(!S47TextFixOn()||(Live->Flow&&Live->Flow->bDevRun)))Live->UI->Toast(TEXT("Hive: ")+Said,14);
   });
  };
  Add(TEXT("Hive: tonight's plan"),TEXT("the night's acts in order, why, and which have come"),[](FMind& Mind)
  {
   const TArray<FAct>& A=S47Hive::Catalog();
   TArray<FString> Came;
   for(int32 K=0;K<Mind.Plan.Count;++K)if(Mind.Plan.bShown[K]&&A.IsValidIndex(Mind.Plan.Act[K]))Came.Add(A[Mind.Plan.Act[K]].Id);
   // HIVE-SIGNALS: what the plan leaks on the air tonight (the receiver's hook)
   TArray<FString> Air;
   for(const FS47HiveEmission& E:S47Hive::TonightEmissions())Air.Add(FString::Printf(TEXT("%s %s %.2f h-%.2f h, %.2f%s%s"),E.ActId.IsNone()?TEXT("lure"):*E.ActId.ToString(),S47Hive::PatternName(E.Pattern),
    FMath::Fmod(E.StartClock/3600.,24.),FMath::Fmod(E.EndClock/3600.,24.),E.Strength,E.bBearing?*FString::Printf(TEXT(", bearing %03.0f"),E.BearingDeg):TEXT(", no bearing"),E.Heard!=ES47HiveHeard::None?TEXT(", heard"):TEXT("")));
   return S47Hive::PlanLine(A,Mind)+TEXT(" / came so far: ")+(Came.IsEmpty()?FString(TEXT("none")):FString::Join(Came,TEXT(", ")))+TEXT(" / on the air: ")+(Air.IsEmpty()?FString(TEXT("nothing")):FString::Join(Air,TEXT("; ")));
  });
  Add(TEXT("Hive: the last nights"),TEXT("what came of each act the last nights: watched, photographed, went in, ignored, never came"),[](FMind&)
  {
   return Recent.IsEmpty()?FString(TEXT("no night finished yet in this session (the file has the rest: Saved/S47Hive)")):FString::Join(Recent,TEXT(" / "));
  });
  Add(TEXT("Hive: mood and beliefs"),TEXT("the temperament, what it remembers of the player, and what it has learned works"),[](FMind& Mind)
  {
   const TArray<FAct>& A=S47Hive::Catalog();
   TArray<FString> B;
   for(int32 I=0;I<A.Num()&&I<MaxActs&&B.Num()<10;++I)if(Mind.Belief[I]!=0)B.Add(FString::Printf(TEXT("%s %s (%.2f)"),Mind.Belief[I]==1?TEXT("ignores"):TEXT("reacts to"),A[I].Id,Mind.React[I]));
   TArray<FString> T;
   for(int32 I=0;I<TacticN;++I)if(Mind.TacticTrials[I]>0)T.Add(FString::Printf(TEXT("%s %.2f"),S47Hive::TacticName(uint8(I)),Mind.TacticReact[I]));
   return FString::Printf(TEXT("mood %s; %s / learned: %s / tactics: %s"),S47Hive::MoodName(Mind.Plan.Mood),*S47Hive::MindLine(Mind),B.IsEmpty()?TEXT("nothing yet"):*FString::Join(B,TEXT(", ")),T.IsEmpty()?TEXT("none tried"):*FString::Join(T,TEXT(", ")));
  });
  // LOUD-SLOTS-20261203 (s47.hive.LoudSlots): tonight's one loud budget, what took it, what holds it, what was refused
  Add(TEXT("Hive: loud slots tonight"),TEXT("the night's shared loud budget: used of slots, what came, the plan's holds near their hour, what was refused"),[](FMind&)
  {
   return S47LoudSlots::Readout();
  });
  // GAZE-20261203 (S47Gaze.h, s47.gaze.Log): what the player saw of tonight's watched things: seen, glimpsed or missed, how long, how far
  Add(TEXT("Hive: gaze tonight"),TEXT("tonight's watched things (the farm anchors, the lights over places): seen, glimpsed or missed"),[](FMind&)
  {
   return S47Gaze::Readout();
  });
  Add(TEXT("Hive: think again now"),TEXT("the rest of tonight's plan thought over (at most twice a night)"),[](FMind& Mind)
  {
   return S47Hive::Plan(Mind.Plan.Night,true,0)?S47Hive::PlanLine(S47Hive::Catalog(),Mind):FString(TEXT("not replanned (no plan tonight, or twice already)"));
  });
 }
}

void S47Hive::StopGame()
{
 using namespace S47HiveGameLocal;
 Watches.Reset();NightSaid.Reset();Recent.Reset();
 ForSeed=0;SeenVisits=SeenSabs=SeenTaken=-1;VerdictNight=PhotoReplanNight=CameTonight=0;LastClock=-1;PlaceAsk=0;SeenCasts=-1;
 for(FString& W:SkipWhy)W.Empty();
 S47HiveAuthor::StopGame(); // HIVE-AUTHOR-20261203
}

void S47Hive::StepGame(US47Main* M,FS47FreeformSession& S,double Dt)
{
 using namespace S47HiveGameLocal;
 if(!M||!FMath::IsFinite(Dt)||Dt<=0||!On()||!S.RulesLive()||S.InTutorial())return;
 FMind* Mind=LiveMind();
 if(!Mind||GameSeed()!=S.Seed())return; // (a session that is not the game the mind was begun for)
 if(ForSeed!=S.Seed()){StopGame();ForSeed=S.Seed();}
 if(!LinesAddedTo(M))AddDevLines(M);
 const TArray<FAct>& A=Catalog();
 const double Clock=S.Clock(),Hour=FS47Happenings::NightHour(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const FNow N=Read(M,S);
 FS47Attention* Heed=S.Attention.Get();
 const double Score=Heed?Heed->Score():0.;
 SetNightHour(Hour);
 // a new night: the one before is closed, tonight is planned
 if(Mind->Plan.Night!=Night)
 {
  if(Mind->Plan.Night>0&&Mind->Plan.Night<Night)EndOf(*Mind,N,Score);
  else{Watches.Reset();NightSaid.Reset();CameTonight=0;}
  Mind->Now=FTonight();
  S47HiveAuthor::PrepareNight(M,S,Night); // HIVE-AUTHOR-20261203: the job card's night, the habit spot
  Plan(Night);
 }
 // what the player is doing, into tonight's count
 const double Step=LastClock>=0?Clock-LastClock:0.;LastClock=Clock;
 FTonight& T=Mind->Now;
 if(Step>0&&Step<=600.&&S47NightTiers::Dark(FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.))
 {
  if(N.bAtSaro)T.SaroSeconds+=float(Step);else T.AwaySeconds+=float(Step);
  if(N.bLit)T.LitSeconds+=float(Step);
 }
 T.Kept=S.AgendaKept();
 // FELT-0212 (s47.hive.PlaceMemory): where the player is on foot out on the land (a visit, once a night), and casts poured at a place
 if(PlaceMemoryOn()&&S.EventPlaces&&(PlaceAsk-=Dt)<=0)
 {
  PlaceAsk=1.;
  FString Here;
  if(N.bAway&&!N.bDriving)if(const FS47EventPlace* P=S.EventPlaces->Nearest(PlaceNear);P&&LedgerPlace(*P))Here=P->Id;
  NotePlaceHere(Here,Night);
  const TArray<FS47PlasterCasts::FCast>& Casts=S.Casts.All();
  if(SeenCasts<0||Casts.Num()<SeenCasts)SeenCasts=Casts.Num();
  for(;SeenCasts<Casts.Num();++SeenCasts)
  {
   const FS47PlasterCasts::FCast& C=Casts[SeenCasts];
   if(const FS47EventPlace* P=S.EventPlaces->NearestTo(FVector2D(C.RoadX,C.RoadZ),PlaceNear+20.);P&&LedgerPlace(*P))NotePlaceCast(P->Id);
  }
 }
 uint32 Again=0;
 if(Heed)
 {
  const int32 V=Heed->Visits(),Sb=Heed->Sabotages();
  if(SeenVisits<0||V<SeenVisits)SeenVisits=V;
  else if(V>SeenVisits&&!Heed->Visiting())
  {
   SeenVisits=V;
   if(Heed->LastVisitOutcome()==FS47Attention::EOutcome::Held){++T.Held;Again|=YHidesLit;}
  }
  if(SeenSabs<0||Sb<SeenSabs)SeenSabs=Sb;
  else if(Sb>SeenSabs){T.Sabotages+=Sb-SeenSabs;SeenSabs=Sb;}
 }
 {
  const int32 Tk=S.TimesTaken();
  if(SeenTaken<0||Tk<SeenTaken)SeenTaken=Tk;
  else if(Tk>SeenTaken){SeenTaken=Tk;++T.Taken;Mind->TakenNight=Night;Again|=YRest;}
 }
 if(T.Photos>0&&PhotoReplanNight!=Night){PhotoReplanNight=Night;Again|=YPhotographed;}
 // something big: the rest of the night thought over
 if(Again!=0&&Mind->Plan.Phase<PhaseGone)Plan(Night,true,Again);
 // what has just come: said in the journal, and watched
 for(const int32 I:TakeShown())
 {
  if(!A.IsValidIndex(I))continue;
  ++CameTonight;
  float Fed=1.f;
  for(int32 K=0;K<Mind->Plan.Count;++K)if(Mind->Plan.Act[K]==I)Fed=Mind->Plan.Role[K]==RBeat?BoostBeat:Mind->Plan.Role[K]==RHint?BoostHint:BoostQuiet;
  Journal(JournalAct(A,*Mind,I,Night,Hour,N.Area,Fed));
  FWatch W;
  W.Act=I;W.Night=Night;W.Until=Clock+WatchSeconds;W.Attention0=Score;
  W.Photos0=T.Photos;W.Invest0=T.Investigates;W.Calls0=T.Calls;W.Answers0=T.Answers;W.Provoke0=T.Provoke;
  W.bInside0=N.bInside;W.bLit0=N.bLit;W.bReach=Reach(A[I].Where,N);
  if(Watches.Num()<32)Watches.Add(W);
 }
 for(int32 K=Watches.Num()-1;K>=0;--K)if(Clock>=Watches[K].Until){const FWatch W=Watches[K];Watches.RemoveAt(K);Close(W,*Mind,N,Score);}
 // late in the night, once: what of the plan has not come, and what holds it (the rhythm's own answer)
 if(Hour>=VerdictHour&&VerdictNight!=Night&&M->Rhythm)
 {
  VerdictNight=Night;
  const FS47RhythmNow Now=M->Rhythm->ReadNow();
  for(int32 K=0;K<Mind->Plan.Count;++K)if(!Mind->Plan.bShown[K]&&A.IsValidIndex(Mind->Plan.Act[K]))
  {
   const FS47Verdict Vd=M->Rhythm->May(FName(A[Mind->Plan.Act[K]].Id),Now);
   SkipWhy[K]=Vd.bMay?FString(TEXT("allowed_not_drawn")):Vd.Why.ToString();
  }
 }
 S47HiveAuthor::StepGame(M,S,Dt); // HIVE-AUTHOR-20261203: what came of the dread beats, the answer's bearing, the craft over a lure site
 if(JournalOn())Write(S.Seed());else TakeJournal();
}
