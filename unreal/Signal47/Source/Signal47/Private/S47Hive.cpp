#include "S47Hive.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "S47AlienAgenda.h"
#include "S47Cryptid.h"
#include "S47ArrayOrbs.h"
#include "S47Arroyo.h"
#include "S47Cairn.h"
#include "S47CattleGuard.h"
#include "S47EarlyJN.h"
#include "S47Exposed.h"
#include "S47GeigerSurvey.h"
#include "S47Grade.h"
#include "S47Haulroad.h"
#include "S47MissionFeed.h"
#include "S47MissionTank.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "S47StrikeField.h"
#include "S47Pump.h"
#include "S47RedHill.h"
#include "S47Rhythm.h"
#include "S47SchoolYard.h"
#include "S47ShadowMan.h"
#include "S47Siege.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47HiveAuthor.h"
#include "S47HiveLures.h"
#include "S47UfoTropes.h" // STUDY-20261205 (N-74a)

// HIVE-20261125: see the header. The planner is S47HiveCore.h's; this is the catalog from the code, the live mind, the switches, the
// words and the save. The game's step is S47HiveGame.cpp's.
namespace S47HiveLocal
{
 using namespace S47HiveCore;
 TAutoConsoleVariable<int32> CvHive(TEXT("s47.alien.Hive"),1,TEXT("HIVE-20261125 (Tom 25 Nov, Docs/Design/World/HIVE.md): 1 the hive plans each night (2 to 6 acts of what already exists, in the week's phase, by a seeded mind a save: temperament, memory of the player, what has worked) and feeds the plan to the existing pickers as a factor on an act's chance (S47AlienAgenda::EventWeight; never 0, never certain, every gate and danger cap as it is). One log line a night (S47: hive: night N ...). Needs s47.alien.Agenda 1. Default 1 since Tom 26 Nov (16: slå på). 0: everything exactly as before."));
 TAutoConsoleVariable<int32> CvSeed(TEXT("s47.alien.HiveSeed"),0,TEXT("HIVE-20261125: 0 the hive's mind is drawn from the game's seed. Another number: that mind instead (for testing: the same number and the same play give the same month). Read when a game begins."));
 TAutoConsoleVariable<int32> CvJournal(TEXT("s47.alien.HiveJournal"),1,TEXT("HIVE-20261125: 1 with s47.alien.Hive the hive writes its journal, one JSON object a line, to Saved/S47Hive/game-<seed>.jsonl (the plan and why, each act as it came or why not, what came of it, what it learned; capped, one older file kept). 0: no file."));
 TAutoConsoleVariable<int32> CvLearn(TEXT("s47.alien.HiveLearn"),1,TEXT("HIVE-20261125: 1 with s47.alien.Hive what has worked on this player (a reaction number an act and a tactic) moves the hive's scores a little, within fixed bounds; the week's reveal caps and every safety rule hold either way. 0: the beliefs are still kept and logged, but not used."));
 int32 ForceOn=-1,ForceLearn=-1;
 // FELT-0212 (S47Hive.h): the place remembers you, and what it learned comes back on the air
 TAutoConsoleVariable<int32> CvPlaceMemory(TEXT("s47.hive.PlaceMemory"),1,TEXT("FELT-0212 (Tom 2 Dec; six-map F): 1 with s47.alien.Hive the hive keeps a ledger of the land's places the player has been at (nights, photographs, casts; saved in the hive's block as \"places\"). A place visited on two earlier nights or more: a planned act there comes a little more readily (times 1.2, within the hive's bounds and the danger cap), a land act prefers it (the hive lies in wait), walking into fresh marks there counts the earlier nights for attention, and coming back on a later night shows one sign something was there after the player (tracks ringed with stones, a stone circle where they took photographs, their cast hole dug out). 0: none of it, nothing saved; the plan is the same."));
 TAutoConsoleVariable<int32> CvLearnEcho(TEXT("s47.hive.LearnEcho"),1,TEXT("FELT-0212 (Tom 2 Dec; audit 14): 1 with s47.alien.Hive when the hive learns the player reacts to something (a belief set), the next time the player is in the station a CROSSTALK echo of their own behaviour is on the monitor (their flash charging, their light pattern, their pace, their squelch): text and sound, from week two, at most once in three nights. 0: nothing."));
 int32 ForcePlace=-1,ForceEcho=-1;
 // HORROR-MEMORY-20261202 (S47Hive.h; horror critique 12 to 14)
 TAutoConsoleVariable<int32> CvMemoryGrow(TEXT("s47.hive.MemoryGrow"),1,TEXT("HORROR-MEMORY-20261202 (horror critique 13): 1 with s47.hive.PlaceMemory the sign at a place the player keeps coming back to grows with the nights there and the week (their tracks ringed, then a ring where they stood, then a line of stones pointing at SARO, in week four a ring round where the truck is parked now; the night after they hid there, a ring round the hiding spot), and it is found with the eyes: their thought, a tick on the pad and the record only when they see it within about 8 m in the lamp or by day (the hid ring without the lamp); nothing in the arrival panel. 0: as before (by what was done there, said at 30 m and in the panel)."));
 TAutoConsoleVariable<int32> CvEchoQuiet(TEXT("s47.hive.EchoQuiet"),1,TEXT("HORROR-MEMORY-20261202 (horror critique 14): 1 the hive's echo of what it learned is heard, not explained: only while the player sits at the receiver in a quiet stretch (no carrier on the air for 6 s), no toast, the record says only a carrier on no card; sometimes it is the player's own last cassette played back on the monitor, its meter kicking at the same counter. 0: as before (in the station, a toast that explains it)."));
 int32 ForceGrow=-1,ForceEchoQuiet=-1,ForceSurvey=-1,ForceSaro=-1;
 TAutoConsoleVariable<int32> CvSaroSurvey(TEXT("s47.hive.SaroSurvey"),1,TEXT("N-81 (theme: your measurements are copied, at home): 1 with s47.hive.SurveyCopy from night 22, once in week 4, back at SARO after 20 minutes and a mile away, after 22:00, on a night nothing else measured or followed them: their newest counter survey lies in small stones on SARO's gravel, the same steps, the first by the control room's door; found with the lamp (a thought, a notebook line, a little attention); taken away next evening out of sight; the counter ticks over a stone (sound only, never in a reading, a background, a level or a payment). 0: nothing laid."));
 // N-70 (S47Hive.h): theirs measured, copied in stones
 TAutoConsoleVariable<int32> CvSurveyCopy(TEXT("s47.hive.SurveyCopy"),1,TEXT("N-70 (theme: your measurements are copied and answered): 1 with s47.hive.MemoryGrow a counter survey walked at a place is laid out in small stones on a later night (from night 8, once a place, one such thing a night): one stone on each point measured, the whole pattern; held over a stone the counter ticks a little (sound only, never in a survey, level or payment). 0: nothing kept, no such sign, no ticks."));
 struct FLedgerState{TMap<FString,S47Hive::FPlaceMem> Ledger;FString Here;FString EchoWord;int32 LastEcho=0;int32 ThemeNight=0;FString ThemeBy;S47Hive::FSaroSurvey Saro;};
 FLedgerState Book;

 struct FCat
 {
  TArray<FString> Ids;
  TArray<FAct> Acts;
  TMap<FName,int32> ByName;
 };
 uint8 SourceOf(const FString& System)
 {
  return System==TEXT("director")?uint8(SDirector):System==TEXT("night")?uint8(SNight):System==TEXT("indoor")?uint8(SIndoor):System==TEXT("site")?uint8(SSite)
   :System==TEXT("sky")?uint8(SSky):System==TEXT("highway")?uint8(SHighway):System==TEXT("taken")?uint8(STaken):System==TEXT("week")?uint8(SWeek):uint8(SOther);
 }
 // An event of the rhythm as the planner's raw row (Tools/hive/harness/gen_catalog.py does the same from the same data).
 FRaw RawOf(const FS47RhythmEvent& E,const TCHAR* Id)
 {
  FRaw R;
  R.Id=Id;R.Source=SourceOf(E.System);R.Level=uint8(E.Level);
  ES47AgendaPull Pull;
  R.Pull=S47AlienAgenda::PullOf(E.Id,Pull)?uint8(Pull):uint8(255);
  R.bSaroOnly=FS47Rhythm::HeldToSaro(&E);
  R.bDriving=E.Needs.Contains(FName(TEXT("driving")));R.bOnFoot=E.Needs.Contains(FName(TEXT("on_foot")));
  R.bOutdoors=E.Needs.Contains(FName(TEXT("outdoors")));R.bIndoors=E.Needs.Contains(FName(TEXT("indoors")));
  R.bFixedTable=E.bFixedTable;
  R.FromNight=int16(FMath::Clamp(E.FromDay,1,30000));R.CoolMin=int16(FMath::Clamp(E.CoolMin,0,1000));R.CoolMax=int16(FMath::Clamp(E.CoolMax,0,1000));R.MinNights=int16(FMath::Clamp(E.MinNights,0,1000));
  R.HourFrom=E.DrawFrom>=0?float(E.DrawFrom):-1.f;R.HourTo=E.DrawFrom>=0?float(E.DrawTo):-1.f;R.PerNight=float(E.PerNight);
  return R;
 }
 FCat Build()
 {
  FCat C;
  FS47Rhythm Rhythm(nullptr);
  Rhythm.UseEmbedded();
  const TArray<FS47RhythmEvent>& Events=Rhythm.Data().Events;
  C.Ids.Reserve(MaxActs);C.Acts.Reserve(MaxActs);
  for(const FS47RhythmEvent& E:Events)
  {
   if(C.Acts.Num()>=MaxActs-int32(UE_ARRAY_COUNT(Scens)))break;
   C.Ids.Add(E.Id.ToString());
   C.Acts.Add(ActOf(RawOf(E,*C.Ids.Last())));
   // HIVE-NEXT-20261203 (s47.cryptid.FigureShade, TOTAL-PAKKE.md 7.3): the figure that comes nearer on foot and the woman by the road are
   // the cryptids' with it: out of the hive's notes (no intents, never planned, not the crew's), catalogued as the world's own. 0: as before.
   if(S47Cryptid::ShadeOn()&&(C.Ids.Last()==TEXT("figure_near")||C.Ids.Last()==TEXT("hitchhiker")))
   {FAct& Out=C.Acts.Last();Out.Intents=0;Out.bCrew=false;Out.bPlannable=false;}
  }
  // the scenarios and the rest: the nights from each one's own header, the crew's or not from the agenda
  for(const FScen& S:Scens)
  {
   FAct A=ActOf(S);
   const FString Id(S.Id);
   if(A.Source==SScenario)A.bCrew=!S47AlienAgenda::IsCryptid(Id);
   const auto Nights=[&A](int32 From,int32 To){A.FromNight=int16(From);A.ToNight=int16(To);};
   if(Id==TEXT("scen_arrayorbs"))Nights(FS47ArrayOrbs::FirstNight,FS47ArrayOrbs::LastNight);
   else if(Id==TEXT("scen_cattleguard"))Nights(FS47CattleGuard::FirstNight,FS47CattleGuard::LastNight);
   else if(Id==TEXT("scen_arroyo"))Nights(FS47Arroyo::FirstNight,FS47Arroyo::LastNight);
   else if(Id==TEXT("scen_schoolyard"))Nights(FS47SchoolYard::FirstNight,FS47SchoolYard::LastNight);
   else if(Id==TEXT("scen_cairn"))Nights(FS47Cairn::FirstNight,FS47Cairn::LastNight);
   else if(Id==TEXT("scen_tank"))Nights(FS47MissionTank::FirstNight,FS47MissionTank::LastNight);
   else if(Id==TEXT("scen_feed"))Nights(FS47MissionFeed::FirstNight,FS47MissionFeed::LastNight);
   else if(Id==TEXT("scen_ce5"))Nights(FS47Ce5Lights::FirstNight,FS47Ce5Lights::LastNight);
   else if(Id==TEXT("shadow_man"))Nights(FS47ShadowMan::FirstNight,FS47ShadowMan::LastNight);
   else if(Id==TEXT("grade"))Nights(S47EarlyJN::WeekFrom(ES47Jn::Grade),S47EarlyJN::WeekTo(ES47Jn::Grade));
   else if(Id==TEXT("pump"))Nights(S47EarlyJN::WeekFrom(ES47Jn::Pump),S47EarlyJN::WeekTo(ES47Jn::Pump));
   else if(Id==TEXT("siege"))Nights(S47EarlyJN::WeekFrom(ES47Jn::Siege),S47EarlyJN::WeekTo(ES47Jn::Siege));
   else if(Id==TEXT("redhill"))Nights(S47EarlyJN::WeekFrom(ES47Jn::RedHill),S47EarlyJN::WeekTo(ES47Jn::RedHill));
   else if(Id==TEXT("haulroad"))Nights(S47EarlyJN::WeekFrom(ES47Jn::Haulroad),S47EarlyJN::WeekTo(ES47Jn::Haulroad));
   else if(Id==TEXT("leaving"))Nights(S47AlienAgenda::LastNight,S47AlienAgenda::LastNight);
   C.Acts.Add(A);
  }
  for(int32 I=0;I<C.Acts.Num();++I)C.ByName.Add(FName(C.Acts[I].Id),I);
  return C;
 }
 // HIVE-NEXT-20261203: the catalog is built again when what it reads of the cryptids changes (s47.cryptid.FigureShade: the notes' rows;
 // s47.cryptid.Arc: the grade's nights), in place: the same rows in the same order (the minds' arrays are by row), their ids kept.
 // (s47.scen.EarlyJN too: the scenarios' fixed nights read it.) The key is set only once the new rows are in, and a call made while one is
 // being built (Build reads the agenda and the rhythm) gets the rows as they were.
 uint32 CatKeyNow(){return (S47Cryptid::ShadeOn()?1u:0u)|(S47Cryptid::ArcOn()?2u:0u)|(S47EarlyJN::Early()?4u:0u);}
 FCat CatHeld;uint32 CatHeldKey=~0u;bool bCatBuilding=false;
 const FCat& Cat()
 {
  const uint32 Key=CatKeyNow();
  if(Key==CatHeldKey||bCatBuilding)return CatHeld;
  bCatBuilding=true;
  FCat Next=Build();
  bCatBuilding=false;
  const bool bFirst=CatHeldKey==~0u;
  if(bFirst||Next.Acts.Num()!=CatHeld.Acts.Num())CatHeld=MoveTemp(Next);
  else for(int32 I=0;I<CatHeld.Acts.Num();++I){const TCHAR* const KeepId=CatHeld.Acts[I].Id;CatHeld.Acts[I]=Next.Acts[I];CatHeld.Acts[I].Id=KeepId;}
  CatHeldKey=Key;
  if(!bFirst)UE_LOG(LogTemp,Display,TEXT("S47: hive: catalog read again (figure shade %d, cryptid arc %d, early J-N %d)"),int32(Key&1u),int32((Key>>1)&1u),int32((Key>>2)&1u));
  return CatHeld;
 }

 // the live mind
 FMind Live;bool bLive=false;int32 LiveGameSeed=0;
 // CROSSTALK-20261125 (SetActPlace): the acts' real places tonight, as the game's side said them
 struct FActPlace{double X=0,Z=0;FString Id;bool bNone=false;}; // bNone: HIVE-PLACES-20261201, no one place (SetActNoPlace)
 TMap<FName,FActPlace> ActPlaces;int32 ActPlacesNight=0;
 double HourNow=0;
 TArray<int32> ShownQueue;
 TArray<FString> JournalQueue;
 // REVIEW5-20261125: a self-test's hold (S47Hive::FLiveHold): Begin leaves the game's side alone while one lives
 int32 HoldDepth=0;
 // REVIEW5-20261125: TonightEmissions' cache (filled again in place when its key changes); the places' version moves when one changes
 uint32 ActPlacesVersion=0,LiveVersion=0;
 TArray<FS47HiveEmission> EmitCache;uint32 EmitKey=0;bool bEmitKeyed=false;

 const TCHAR* PhaseWord(uint8 Phase){return S47AlienAgenda::PhaseName(ES47AgendaPhase(FMath::Min<int32>(Phase,int32(ES47AgendaPhase::Gone))));}
 FString Line(const S47J::FObj& O)
 {
  FString Out;
  const TSharedRef<TJsonWriter<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>> W=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
  FJsonSerializer::Serialize(O.ToSharedRef(),W);
  return Out;
 }
 double R2x(double V){return FMath::RoundToDouble(V*100.)/100.;}
 // (bRound: two decimals for the journal; the save keeps the numbers as they are, so that a Continue plans the same)
 S47J::FObj MemJson(const FMind& M,bool bRound)
 {
  auto O=S47J::New();
  const auto R2=[bRound](double V){return bRound?FMath::RoundToDouble(V*100.)/100.:V;};
  S47J::Set(O,TEXT("atSaro"),R2(M.Mem.AtSaro));S47J::Set(O,TEXT("away"),R2(M.Mem.Away));S47J::Set(O,TEXT("hidesLit"),R2(M.Mem.HidesLit));
  S47J::Set(O,TEXT("photographs"),R2(M.Mem.Photographs));S47J::Set(O,TEXT("provokes"),R2(M.Mem.Provokes));S47J::Set(O,TEXT("keepsOriginals"),R2(M.Mem.KeepsOriginals));
  S47J::Set(O,TEXT("investigates"),R2(M.Mem.Investigates));S47J::Set(O,TEXT("callsDale"),R2(M.Mem.CallsDale));S47J::Set(O,TEXT("answers"),R2(M.Mem.Answers));S47J::Set(O,TEXT("listens"),R2(M.Mem.Listens));
  return O;
 }
 TArray<FString> WhyWords(uint32 Why)
 {
  TArray<FString> W;
  if(Why&YReplan)W.Add(TEXT("thought over in the night"));
  if(Why&YQuiet)W.Add(TEXT("a calm night: lying low"));
  if(Why&YRest)W.Add(TEXT("the sample is taken: resting"));
  if(Why&YHidesLit)W.Add(TEXT("the operator sits their visits out with the lights on"));
  if(Why&YKeeps)W.Add(TEXT("originals are kept at the station"));
  if(Why&YHome)W.Add(TEXT("the operator stays at the station"));
  if(Why&YAway)W.Add(TEXT("the operator is out on the land"));
  if(Why&YNoticed)W.Add(TEXT("they have been seen too much"));
  if(Why&YPhotographed)W.Add(TEXT("they were photographed"));
  if(Why&YProvoked)W.Add(TEXT("they were stared at and chased"));
  if(Why&YAnswers)W.Add(TEXT("the operator answers their lights"));
  if(Why&YInvestigates)W.Add(TEXT("the operator goes to what is left out there"));
  if(Why&YCallsDale)W.Add(TEXT("the operator calls Dale"));
  if(Why&YYield)W.Add(TEXT("something that is not theirs is out: keeping off its ground"));
  if(Why&YForeshadow)W.Add(TEXT("one thing ahead of its week"));
  if(Why&YLearned)W.Add(TEXT("it has worked on this operator before"));
  if(Why&YLureSignal)W.Add(TEXT("a signal sent out to be found"));
  if(Why&YListens)W.Add(TEXT("the operator listens for them"));
  if(Why&YMoreLure)W.Add(TEXT("the month wears on: a night to draw the operator out")); // LURES-20261203
  return W;
 }
}

bool S47Hive::On()
{
 using namespace S47HiveLocal;
 return (ForceOn>=0?ForceOn!=0:CvHive.GetValueOnGameThread()!=0)&&S47AlienAgenda::On();
}
bool S47Hive::JournalOn(){return On()&&S47HiveLocal::CvJournal.GetValueOnGameThread()!=0;}
bool S47Hive::PlaceMemoryOn(){using namespace S47HiveLocal;return (ForcePlace>=0?ForcePlace!=0:CvPlaceMemory.GetValueOnGameThread()!=0)&&On();}
bool S47Hive::LearnEchoOn(){using namespace S47HiveLocal;return (ForceEcho>=0?ForceEcho!=0:CvLearnEcho.GetValueOnGameThread()!=0)&&On();}
bool S47Hive::MemoryGrowOn(){using namespace S47HiveLocal;return (ForceGrow>=0?ForceGrow!=0:CvMemoryGrow.GetValueOnGameThread()!=0)&&PlaceMemoryOn();}
bool S47Hive::SurveyCopyOn(){using namespace S47HiveLocal;return (ForceSurvey>=0?ForceSurvey!=0:CvSurveyCopy.GetValueOnGameThread()!=0)&&MemoryGrowOn();}
bool S47Hive::SaroSurveyOn(){using namespace S47HiveLocal;return (ForceSaro>=0?ForceSaro!=0:CvSaroSurvey.GetValueOnGameThread()!=0)&&SurveyCopyOn();}
bool S47Hive::EchoQuietOn(){using namespace S47HiveLocal;return ForceEchoQuiet>=0?ForceEchoQuiet!=0:CvEchoQuiet.GetValueOnGameThread()!=0;}
S47Hive::FTestHold::FTestHold(int32 bOn,int32 bLearn)
{
 WasOn=S47HiveLocal::ForceOn;WasLearn=S47HiveLocal::ForceLearn;
 S47HiveLocal::ForceOn=bOn;if(bLearn>=0)S47HiveLocal::ForceLearn=bLearn;
}
S47Hive::FTestHold::~FTestHold(){S47HiveLocal::ForceOn=WasOn;S47HiveLocal::ForceLearn=WasLearn;}
struct S47Hive::FLiveState
{
 S47HiveCore::FMind Live;bool bLive=false;int32 GameSeed=0;double Hour=0;
 TArray<int32> Shown;TArray<FString> Journal;
 TMap<FName,S47HiveLocal::FActPlace> Places;int32 PlacesNight=0;
 S47HiveLocal::FLedgerState Mem; // FELT-0212
};
S47Hive::FLiveHold::FLiveHold():Was(MakeUnique<FLiveState>())
{
 using namespace S47HiveLocal;
 Was->Live=Live;Was->bLive=bLive;Was->GameSeed=LiveGameSeed;Was->Hour=HourNow;Was->Shown=ShownQueue;Was->Journal=JournalQueue;Was->Places=ActPlaces;Was->PlacesNight=ActPlacesNight;Was->Mem=Book;
 ++HoldDepth;
}
S47Hive::FLiveHold::~FLiveHold()
{
 using namespace S47HiveLocal;
 Live=Was->Live;bLive=Was->bLive;LiveGameSeed=Was->GameSeed;HourNow=Was->Hour;ShownQueue=MoveTemp(Was->Shown);JournalQueue=MoveTemp(Was->Journal);
 ActPlaces=MoveTemp(Was->Places);ActPlacesNight=Was->PlacesNight;++ActPlacesVersion;++LiveVersion;Book=MoveTemp(Was->Mem);
 --HoldDepth;
}

const TArray<S47HiveCore::FAct>& S47Hive::Catalog(){return S47HiveLocal::Cat().Acts;}
int32 S47Hive::Find(FName Id){const int32* I=S47HiveLocal::Cat().ByName.Find(Id);return I?*I:-1;}
const TCHAR* S47Hive::SourceName(uint8 Source)
{
 static const TCHAR* const Names[]={TEXT("director"),TEXT("night"),TEXT("indoor"),TEXT("site"),TEXT("sky"),TEXT("highway"),TEXT("taken"),TEXT("week"),TEXT("scenario"),TEXT("attention"),TEXT("agenda"),TEXT("other")};
 return Names[FMath::Min<int32>(Source,UE_ARRAY_COUNT(Names)-1)];
}
const TCHAR* S47Hive::TacticName(uint8 Tactic)
{
 static const TCHAR* const Names[]={TEXT("watch from afar"),TEXT("work the station"),TEXT("work the land"),TEXT("draw the operator out"),TEXT("test the operator"),TEXT("cover the tracks"),TEXT("take what is kept")};
 return Tactic<S47HiveCore::TacticN?Names[Tactic]:TEXT("none");
}
const TCHAR* S47Hive::MoodName(uint8 Mood){return Mood==S47HiveCore::MCautious?TEXT("cautious"):Mood==S47HiveCore::MCurious?TEXT("curious"):TEXT("bold");}
const TCHAR* S47Hive::RoleName(uint8 Role){return Role==S47HiveCore::RBeat?TEXT("beat"):Role==S47HiveCore::RHint?TEXT("hint"):TEXT("quiet");}
FString S47Hive::IntentWords(uint8 Intents)
{
 using namespace S47HiveCore;
 static const TCHAR* const Names[]={TEXT("survey"),TEXT("sample"),TEXT("listen"),TEXT("retrieve"),TEXT("scare"),TEXT("lure"),TEXT("hide")};
 TArray<FString> W;
 for(int32 B=0;B<7;++B)if(Intents&(1<<B))W.Add(Names[B]);
 return W.IsEmpty()?FString(TEXT("-")):FString::Join(W,TEXT(" "));
}
FString S47Hive::WhereWords(uint8 Where)
{
 using namespace S47HiveCore;
 TArray<FString> W;
 if(Where&WSaro)W.Add(TEXT("saro"));
 if(Where&WLand)W.Add(TEXT("land"));
 if(Where&WRoad)W.Add(TEXT("road"));
 if(Where&WTown)W.Add(TEXT("town"));
 if(Where&WAny)W.Add(TEXT("any"));
 return FString::Join(W,TEXT(" "));
}
FString S47Hive::CatalogRow(int32 I)
{
 const TArray<S47HiveCore::FAct>& A=Catalog();
 if(!A.IsValidIndex(I))return FString();
 const S47HiveCore::FAct& X=A[I];
 const FString Nights=X.ToNight>0?FString::Printf(TEXT("%d-%d"),X.FromNight,X.ToNight):FString::Printf(TEXT("%d-"),X.FromNight);
 const FString Hours=X.HourFrom>=0?FString::Printf(TEXT("%.1f-%.1f"),X.HourFrom,X.HourTo):FString(TEXT("-"));
 return FString::Printf(TEXT("| %s | %s | %d | %s | %s | %s | %s | %.2f | %.2f %.2f %.2f | %s |"),X.Id,SourceName(X.Source),X.Tier,*IntentWords(X.Intents),*WhereWords(X.Where),*Nights,*Hours,
  X.Risk,X.Attention,X.Fear,X.Evidence,X.bPlannable?TEXT("plans"):X.bFixed?(X.bCrew?TEXT("own nights"):TEXT("cryptid")):TEXT("no"));
}
void S47Hive::FixedOn(int32 Seed,int32 Night,bool* On)
{
 const TArray<S47HiveCore::FAct>& A=Catalog();
 for(int32 I=0;I<A.Num();++I)
 {
  if(!A[I].bFixed){On[I]=false;continue;}
  const FString Id(A[I].Id);bool B=false;
  if(Id==TEXT("scen_arrayorbs"))B=FS47ArrayOrbs::NightOpen(Night);
  else if(Id==TEXT("scen_cattleguard"))B=FS47CattleGuard::NightOpen(Night);
  else if(Id==TEXT("scen_arroyo"))B=FS47Arroyo::LowNight(Seed,Night);
  else if(Id==TEXT("scen_schoolyard"))B=FS47SchoolYard::SmallNight(Seed,Night);
  else if(Id==TEXT("scen_cairn"))B=FS47Cairn::HisNight(Seed,Night);
  else if(Id==TEXT("scen_tank"))B=Night>=FS47MissionTank::OpenNight(Seed)&&Night<=FS47MissionTank::LastNight;
  else if(Id==TEXT("scen_feed"))B=Night>=FS47MissionFeed::OpenNight(Seed)&&Night<=FS47MissionFeed::LastNight;
  else if(Id==TEXT("scen_ce5"))B=FS47Ce5Lights::ItsNight(Seed,Night);
  else if(Id==TEXT("shadow_man"))B=FS47ShadowMan::HisNight(Seed,Night);
  else if(Id==TEXT("grade"))B=FS47Grade::HisNight(Seed,Night);
  else if(Id==TEXT("pump"))B=FS47Pump::HisNight(Seed,Night);
  else if(Id==TEXT("siege"))B=FS47Siege::SiegeNight(Seed,Night);
  else if(Id==TEXT("redhill"))B=FS47RedHill::ItsNight(Seed,Night);
  else if(Id==TEXT("haulroad"))B=FS47Haulroad::TheirNight(Seed,Night);
  else if(Id==TEXT("leaving"))B=S47AlienAgenda::LeavingNight(Night);
  else if(Id==TEXT("eyes_away"))B=S47AlienAgenda::EyesAwayNight(Seed,Night);
  On[I]=B;
 }
}

// ---- the live mind ----
int32 S47Hive::GameSeed(){return S47HiveLocal::LiveGameSeed;}
S47HiveCore::FMind* S47Hive::LiveMind(){return S47HiveLocal::bLive&&On()?&S47HiveLocal::Live:nullptr;}
void S47Hive::SetNightHour(double NightHour){S47HiveLocal::HourNow=NightHour;}
void S47Hive::Begin(int32 InGameSeed,const S47J::FObj& Saved)
{
 using namespace S47HiveLocal;
 const TArray<FAct>& A=Catalog();
 const int32 Forced=ForceOn>=0?0:CvSeed.GetValueOnGameThread(); // (a self-test's hold: the seed asked for)
 const int32 Seed=Forced!=0?Forced:InGameSeed;
 if(HoldDepth==0)StopGame(); // (what the game's step held of another game; REVIEW5-20261125: never from a self-test, the live game's stays)
 Reset(Live,Seed);
 Live.bMoreLures=S47HiveLures::On(); // LURES-20261203: as Plan sets it (a mind copied before a save plans as the loaded one)
 bLive=true;LiveGameSeed=InGameSeed;HourNow=0;ShownQueue.Reset();JournalQueue.Reset();ActPlaces.Reset();ActPlacesNight=0;++ActPlacesVersion;++LiveVersion;
 Book=FLedgerState(); // FELT-0212
 if(HoldDepth==0)S47HiveAuthor::Begin(Saved.IsValid()&&S47J::Int(Saved,TEXT("seed"))==Seed?S47J::Obj(Saved,TEXT("author")):S47J::FObj()); // HIVE-AUTHOR-20261203 (optional)
 // A save's block: only this mind's (another seed, a testing seed set since: a fresh one). Every field optional and held to its bounds.
 if(!Saved.IsValid()||S47J::Int(Saved,TEXT("seed"))!=Seed)return;
 FMind& M=Live;
 LedgerLoad(S47J::Obj(Saved,TEXT("places")),Book.Ledger); // FELT-0212 (optional: an older save has none)
 Book.ThemeNight=FMath::Clamp(S47J::Int(Saved,TEXT("themeN")),0,1000000);Book.ThemeBy=S47J::Str(Saved,TEXT("themeBy")).Left(64); // N-70 (optional)
 if(const S47J::FObj Sv=S47J::Obj(Saved,TEXT("saroSv"));Sv.IsValid()) // N-81 (optional)
 {
  FSaroSurvey& R=Book.Saro;R.Night=FMath::Clamp(S47J::Int(Sv,TEXT("n")),0,1000000);R.Week=FMath::Clamp(S47J::Int(Sv,TEXT("w")),0,9);R.At=FMath::Max(0.,S47J::Num(Sv,TEXT("at"),0.));
  R.bSeen=Sv->HasField(TEXT("s"))&&Sv->GetBoolField(TEXT("s"));
  const TArray<double> P=S47J::Nums(Sv,TEXT("p"));
  for(int32 I=0;I+1<P.Num()&&R.Pts.Num()<S47Geiger::MaxWalkPts;I+=2)if(FMath::IsFinite(P[I])&&FMath::IsFinite(P[I+1]))R.Pts.Add(FVector2D(P[I],P[I+1]));
  if(R.Pts.IsEmpty())R.Night=0;
 }
 const TArray<double> T=S47J::Nums(Saved,TEXT("temper"));
 if(T.Num()==3&&T[0]>0&&T[1]>0&&T[2]>0){const double S=FMath::Abs(T[0]+T[1]+T[2]-1.)<1e-3?1.:T[0]+T[1]+T[2];M.Cautious=float(T[0]/S);M.Curious=float(T[1]/S);M.Bold=float(T[2]/S);}
 const auto F01=[](const S47J::FObj& O,const TCHAR* K,float D){const double V=S47J::Num(O,K,D);return FMath::IsFinite(V)?float(FMath::Clamp(V,0.,1.)):D;};
 if(const S47J::FObj Mem=S47J::Obj(Saved,TEXT("mem"));Mem.IsValid())
 {
  M.Mem.AtSaro=F01(Mem,TEXT("atSaro"),.5f);M.Mem.Away=F01(Mem,TEXT("away"),.5f);M.Mem.HidesLit=F01(Mem,TEXT("hidesLit"),0);M.Mem.Photographs=F01(Mem,TEXT("photographs"),0);
  M.Mem.Provokes=F01(Mem,TEXT("provokes"),0);M.Mem.KeepsOriginals=F01(Mem,TEXT("keepsOriginals"),0);M.Mem.Investigates=F01(Mem,TEXT("investigates"),0);
  M.Mem.CallsDale=F01(Mem,TEXT("callsDale"),0);M.Mem.Answers=F01(Mem,TEXT("answers"),0);M.Mem.Listens=F01(Mem,TEXT("listens"),0);
 }
 M.Noticed=F01(Saved,TEXT("noticed"),0);
 M.EmitReact=F01(Saved,TEXT("emitReact"),.5f);M.EmitTrials=uint8(FMath::Clamp(S47J::Int(Saved,TEXT("emitTrials")),0,250));
 M.ForeshadowNight=FMath::Clamp(S47J::Int(Saved,TEXT("aheadNight")),0,1000000);M.TakenNight=FMath::Clamp(S47J::Int(Saved,TEXT("takenNight")),0,1000000);
 const int32 LastT=S47J::Int(Saved,TEXT("lastTactic"),255);M.LastTactic=LastT>=0&&LastT<TacticN?uint8(LastT):uint8(255);M.TacticRun=uint8(FMath::Clamp(S47J::Int(Saved,TEXT("tacticRun")),0,200));
 {
  const TArray<double> R=S47J::Nums(Saved,TEXT("tacticReact")),N=S47J::Nums(Saved,TEXT("tacticTrials"));
  for(int32 I=0;I<TacticN&&I<R.Num()&&I<N.Num();++I){M.TacticReact[I]=FMath::IsFinite(R[I])?float(FMath::Clamp(R[I],0.,1.)):.5f;M.TacticTrials[I]=uint8(FMath::Clamp(int32(N[I]),0,250));}
 }
 if(const S47J::FObj Acts=S47J::Obj(Saved,TEXT("acts"));Acts.IsValid())for(const auto& KV:Acts->Values)
 {
  const int32 I=Find(FName(*FString(*KV.Key)));
  const TSharedPtr<FJsonObject>* One=nullptr;
  if(I<0||I>=MaxActs||!KV.Value.IsValid()||!KV.Value->TryGetObject(One)||!One)continue;
  M.LastShown[I]=int16(FMath::Clamp(S47J::Int(*One,TEXT("shown")),0,30000));M.LastPlanned[I]=int16(FMath::Clamp(S47J::Int(*One,TEXT("planned")),0,30000));
  M.Times[I]=uint8(FMath::Clamp(S47J::Int(*One,TEXT("times")),0,250));M.Trials[I]=uint8(FMath::Clamp(S47J::Int(*One,TEXT("trials")),0,250));
  M.React[I]=F01(*One,TEXT("react"),.5f);M.Belief[I]=uint8(FMath::Clamp(S47J::Int(*One,TEXT("belief")),0,2));
 }
 if(const S47J::FObj P=S47J::Obj(Saved,TEXT("plan"));P.IsValid())
 {
  FPlan Pl;
  Pl.Night=FMath::Clamp(S47J::Int(P,TEXT("night")),0,1000000);Pl.Phase=uint8(FMath::Clamp(S47J::Int(P,TEXT("phase")),0,PhaseGone));
  Pl.Mood=uint8(FMath::Clamp(S47J::Int(P,TEXT("mood")),0,2));Pl.Tactic=uint8(FMath::Clamp(S47J::Int(P,TEXT("tactic")),0,TacticN-1));
  Pl.Replans=uint8(FMath::Clamp(S47J::Int(P,TEXT("replans")),0,MaxReplans));{const double Wv=S47J::Num(P,TEXT("why"));Pl.Why=Wv>=0.&&Wv<=double(YAll)?uint32(Wv)&YAll:0u;} // (LURES-20261203 review: never clamped into every bit)
  Pl.bLure=S47J::Bool(P,TEXT("lure"));
  {const TArray<double> H=S47J::Nums(P,TEXT("heard"));for(int32 K=0;K<=MaxPlan&&K<H.Num();++K)Pl.EmitHeard[K]=uint8(FMath::Clamp(int32(H[K]),0,int32(EHIgnored)));}
  const int32 Ahead=Find(FName(*S47J::Str(P,TEXT("ahead"))));
  for(const TSharedPtr<FJsonValue>& V:S47J::Arr(P,TEXT("acts")))
  {
   const TSharedPtr<FJsonObject>* One=nullptr;
   if(Pl.Count>=MaxPlan||!V.IsValid()||!V->TryGetObject(One)||!One)continue;
   const int32 I=Find(FName(*S47J::Str(*One,TEXT("id"))));
   if(I<0||I>=MaxActs||!A[I].bPlannable)continue;
   Pl.Act[Pl.Count]=int16(I);Pl.Role[Pl.Count]=uint8(FMath::Clamp(S47J::Int(*One,TEXT("role")),0,2));Pl.bShown[Pl.Count]=S47J::Bool(*One,TEXT("shown"));
   if(I==Ahead)Pl.Foreshadow=int16(I);
   ++Pl.Count;
  }
  // a plan that would break the week's cap (a hand-edited save) is not taken: the night is planned again
  bool bFits=Pl.Phase<PhaseGone;
  for(int32 K=0;K<Pl.Count;++K)bFits&=int32(A[Pl.Act[K]].Tier)<=CapOf(Pl.Phase)+(Pl.Act[K]==Pl.Foreshadow?1:0);
  if(bFits&&Pl.Count>=MinPlan)M.Plan=Pl;
 }
}
S47J::FObj S47Hive::Save()
{
 using namespace S47HiveLocal;
 if(!bLive||!On())return S47J::FObj();
 const TArray<FAct>& A=Catalog();const FMind& M=Live;
 auto O=S47J::New();
 S47J::Set(O,TEXT("seed"),M.Seed);
 S47J::Set(O,TEXT("temper"),TArray<double>{double(M.Cautious),double(M.Curious),double(M.Bold)});
 S47J::Set(O,TEXT("mem"),MemJson(M,false));
 S47J::Set(O,TEXT("noticed"),double(M.Noticed));
 if(M.EmitTrials>0){S47J::Set(O,TEXT("emitReact"),double(M.EmitReact));S47J::Set(O,TEXT("emitTrials"),int32(M.EmitTrials));}
 if(M.ForeshadowNight>0)S47J::Set(O,TEXT("aheadNight"),M.ForeshadowNight);
 if(M.TakenNight>0)S47J::Set(O,TEXT("takenNight"),M.TakenNight);
 S47J::Set(O,TEXT("lastTactic"),int32(M.LastTactic));S47J::Set(O,TEXT("tacticRun"),int32(M.TacticRun));
 {TArray<double> R,N;for(int32 I=0;I<TacticN;++I){R.Add(M.TacticReact[I]);N.Add(M.TacticTrials[I]);}S47J::Set(O,TEXT("tacticReact"),R);S47J::Set(O,TEXT("tacticTrials"),N);}
 auto Acts=S47J::New();
 for(int32 I=0;I<A.Num()&&I<MaxActs;++I)if(M.LastShown[I]>0||M.LastPlanned[I]>0||M.Trials[I]>0)
 {
  auto One=S47J::New();
  if(M.LastShown[I]>0)S47J::Set(One,TEXT("shown"),int32(M.LastShown[I]));
  if(M.LastPlanned[I]>0)S47J::Set(One,TEXT("planned"),int32(M.LastPlanned[I]));
  if(M.Times[I]>0)S47J::Set(One,TEXT("times"),int32(M.Times[I]));
  if(M.Trials[I]>0){S47J::Set(One,TEXT("trials"),int32(M.Trials[I]));S47J::Set(One,TEXT("react"),double(M.React[I]));if(M.Belief[I])S47J::Set(One,TEXT("belief"),int32(M.Belief[I]));}
  S47J::Set(Acts,A[I].Id,One);
 }
 S47J::Set(O,TEXT("acts"),Acts);
 if(Book.Ledger.Num())S47J::Set(O,TEXT("places"),LedgerSave(Book.Ledger)); // FELT-0212 (optional)
 if(Book.ThemeNight>0){S47J::Set(O,TEXT("themeN"),Book.ThemeNight);S47J::Set(O,TEXT("themeBy"),Book.ThemeBy);} // N-70 (optional)
 if(Book.Saro.Night>0||Book.Saro.Week>0) // N-81 (optional)
 {
  auto Sv=S47J::New();const FSaroSurvey& R=Book.Saro;S47J::Set(Sv,TEXT("n"),R.Night);S47J::Set(Sv,TEXT("w"),R.Week);
  if(R.Night>0){S47J::Set(Sv,TEXT("at"),R.At);S47J::Set(Sv,TEXT("s"),R.bSeen);TArray<double> P;for(const FVector2D& V:R.Pts){P.Add(V.X);P.Add(V.Y);}S47J::Set(Sv,TEXT("p"),P);}
  S47J::Set(O,TEXT("saroSv"),Sv);
 }
 if(const S47J::FObj Au=S47HiveAuthor::Save();Au.IsValid())S47J::Set(O,TEXT("author"),Au); // HIVE-AUTHOR-20261203 (optional)
 if(M.Plan.Night>0)
 {
  const FPlan& Pl=M.Plan;
  auto P=S47J::New();
  S47J::Set(P,TEXT("night"),Pl.Night);S47J::Set(P,TEXT("phase"),int32(Pl.Phase));S47J::Set(P,TEXT("mood"),int32(Pl.Mood));S47J::Set(P,TEXT("tactic"),int32(Pl.Tactic));
  S47J::Set(P,TEXT("replans"),int32(Pl.Replans));S47J::Set(P,TEXT("why"),double(Pl.Why));
  if(Pl.bLure)S47J::Set(P,TEXT("lure"),true);
  {TArray<double> H;bool bAny=false;for(int32 K=0;K<=MaxPlan;++K){H.Add(Pl.EmitHeard[K]);bAny|=Pl.EmitHeard[K]!=0;}if(bAny)S47J::Set(P,TEXT("heard"),H);}
  if(Pl.Foreshadow>=0&&Pl.Foreshadow<A.Num())S47J::Set(P,TEXT("ahead"),A[Pl.Foreshadow].Id);
  TArray<TSharedPtr<FJsonValue>> Rows;
  for(int32 K=0;K<Pl.Count;++K)
  {
   auto One=S47J::New();
   S47J::Set(One,TEXT("id"),A[Pl.Act[K]].Id);S47J::Set(One,TEXT("role"),int32(Pl.Role[K]));if(Pl.bShown[K])S47J::Set(One,TEXT("shown"),true);
   Rows.Add(MakeShared<FJsonValueObject>(One));
  }
  P->SetArrayField(TEXT("acts"),Rows);
  S47J::Set(O,TEXT("plan"),P);
 }
 return O;
}
float S47Hive::EventBoost(FName Id,int32 Night)
{
 using namespace S47HiveLocal;
 if(!bLive||Night<=0||Live.Plan.Night!=Night||!On())return 1.f;
 const int32 I=Find(Id);
 if(I<0)return 1.f;
 const TArray<FAct>& A=Catalog();
 float B=Boost(A.GetData(),A.Num(),Live,I,Night,float(HourNow));
 // HIVE-AUTHOR-20261203 (s47.hive.LureHook): the lure's hook, its lure caught or followed, comes as a planned beat would
 if(float Hb=1.f;S47HiveAuthor::HookBoost(Id,Night,Hb)&&Hb>B)B=Hb;
 // FELT-0212 (s47.hive.PlaceMemory): a planned act at a place the player keeps coming back to comes more readily, within the bounds
 if(B>1.f&&ActPlacesNight==Night&&PlaceMemoryOn())if(const FActPlace* P=ActPlaces.Find(Id);P&&!P->bNone&&!P->Id.IsEmpty())
  return PlaceBoost(B,A[I].Level==LDanger,PlaceNightsBefore(P->Id,Night));
 return B;
}
void S47Hive::NoteShown(FName Id)
{
 using namespace S47HiveLocal;
 if(!bLive||Live.Plan.Night<=0||!On())return;
 const int32 I=Find(Id);
 if(I<0)return;
 S47HiveCore::NoteShown(Live,I,Live.Plan.Night);
 S47HiveAuthor::NoteShownId(Id,Live.Plan.Night); // HIVE-AUTHOR-20261203
 if(ShownQueue.Num()<64)ShownQueue.Add(I);
}
TArray<int32> S47Hive::TakeShown(){TArray<int32> Out=MoveTemp(S47HiveLocal::ShownQueue);S47HiveLocal::ShownQueue.Reset();return Out;}
void S47Hive::NoteDeed(const TCHAR* Why,double Points)
{
 using namespace S47HiveLocal;
 if(!bLive||!Why||!(Points>0)||!On())return;
 const FString W(Why);
 FTonight& T=Live.Now;
 if(W.Contains(TEXT("recorded"))||W.Contains(TEXT("array held")))T.Listen+=float(FMath::Min(Points,10.)); // the player's own listening (the listener's week answers it)
 else if(W.Contains(TEXT("photograph")))
 {
  ++T.Photos;
  if(PlaceMemoryOn()&&!Book.Here.IsEmpty())if(FPlaceMem* L=Book.Ledger.Find(Book.Here))L->Photos=FMath::Min(L->Photos+1,99); // FELT-0212: where
 }
 else if(W.Contains(TEXT("sent back out"))||W.Contains(TEXT("at their lights"))){++T.Answers;S47HiveAuthor::NoteAnswer();} // (HIVE-AUTHOR: s47.hive.AnswerBack)
 else if(W.Contains(TEXT("walkie"))||W.Contains(TEXT("Dale")))++T.Calls;
 else if(W.Contains(TEXT("fresh marks"))||W.Contains(TEXT("walked up"))||W.Contains(TEXT("approach")))++T.Investigates;
 else if(W.Contains(TEXT("long look"))||W.Contains(TEXT("flashlight on"))||W.Contains(TEXT("lamp on"))||W.Contains(TEXT("closing on"))||W.Contains(TEXT("chase"))||W.Contains(TEXT("went for"))||W.Contains(TEXT("flash")))
  T.Provoke+=float(FMath::Min(Points,50.));
}
bool S47Hive::Plan(int32 Night,bool bReplan,uint32 Why)
{
 using namespace S47HiveLocal;
 if(!bLive||Night<=0||!On())return false;
 const TArray<FAct>& A=Catalog();
 bool Fixed[MaxActs]={};
 FixedOn(LiveGameSeed,Night,Fixed);
 const uint8 Phase=uint8(S47AlienAgenda::Phase(Night));
 // HIVE-NEXT-20261203 (s47.hive.CryptidQuiet): a cryptid's night of weeks 2-3 is planned as a calm one (the cap, no lure)
 const bool bQuiet=FS47NightRhythm::Quiet(LiveGameSeed,Night)||S47HiveAuthor::CryptidNight(LiveGameSeed,Night);
 Live.bLearn=ForceLearn>=0?ForceLearn!=0:CvLearn.GetValueOnGameThread()!=0;
 Live.bMoreLures=S47HiveLures::On(); // LURES-20261203 (s47.hive.MoreLures): more lures by the week
 // HIVE-AUTHOR-20261203: a lure of the author's own keeps what the player made of it through a replan (the planner's own lure does)
 const uint8 LureHeard=Live.Plan.Night==Night?Live.Plan.EmitHeard[MaxPlan]:uint8(EHNone);
 if(bReplan){if(!Replan(A.GetData(),A.Num(),Live,Night,Phase,bQuiet,Fixed,Why))return false;if(!Live.Plan.bLure&&S47HiveAuthor::Live().HookNight==Night&&S47HiveAuthor::Live().bHookForced)Live.Plan.EmitHeard[MaxPlan]=LureHeard;}
 else{PlanNight(A.GetData(),A.Num(),Live,Night,Phase,bQuiet,Fixed);S47HiveAuthor::OnPlan(Night);}
 ++LiveVersion; // REVIEW5-20261125: (the emissions' cache)
 UE_LOG(LogTemp,Display,TEXT("S47: hive: %s%s"),bReplan?TEXT("replan: "):TEXT(""),*PlanLine(A,Live));
 Journal(JournalPlan(A,Live));
 return true;
}

// ---- words ----
FString S47Hive::PlanLine(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M)
{
 using namespace S47HiveLocal;
 const FPlan& P=M.Plan;
 TArray<FString> Rows;
 for(int32 K=0;K<P.Count;++K)if(Acts.IsValidIndex(P.Act[K]))Rows.Add(FString::Printf(TEXT("%s (%s%s)"),Acts[P.Act[K]].Id,RoleName(P.Role[K]),P.Act[K]==P.Foreshadow?TEXT(", ahead"):TEXT("")));
 TArray<FString> Because;
 if(P.Phase>=PhaseGone)Because.Add(TEXT("the crew is gone"));
 else{Because.Add(TacticName(P.Tactic));Because.Append(WhyWords(P.Why));}
 TArray<FString> Out;
 for(int32 K=0;K<P.FixedCount;++K)if(Acts.IsValidIndex(P.Fixed[K]))Out.Add(Acts[P.Fixed[K]].Id);
 return FString::Printf(TEXT("night %d (%s, mood %s): plan = [%s] because [%s]%s%s"),P.Night,PhaseWord(P.Phase),P.Phase>=PhaseGone?TEXT("none"):MoodName(P.Mood),*FString::Join(Rows,TEXT(", ")),
  *FString::Join(Because,TEXT("; ")),Out.IsEmpty()?TEXT(""):TEXT("; also out: "),*FString::Join(Out,TEXT(", ")));
}
FString S47Hive::BeliefLine(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I)
{
 using namespace S47HiveLocal;
 if(!Acts.IsValidIndex(I)||I>=MaxActs)return FString();
 FString L=M.Belief[I]==0?FString::Printf(TEXT("no longer sure of %s (%.2f after %d)"),Acts[I].Id,M.React[I],int32(M.Trials[I]))
  :FString::Printf(TEXT("the operator %s %s (%.2f after %d)"),M.Belief[I]==1?TEXT("ignores"):TEXT("reacts to"),Acts[I].Id,M.React[I],int32(M.Trials[I]));
 // what it leans on instead: the act this player has reacted to most
 if(M.Belief[I]==1)
 {
  int32 Best=-1;
  for(int32 J=0;J<Acts.Num()&&J<MaxActs;++J)if(J!=I&&M.Belief[J]==2&&(Best<0||M.React[J]>M.React[Best]))Best=J;
  if(Best>=0)L+=FString::Printf(TEXT(", prefers %s: shifting to it (%s, %s)"),Acts[Best].Id,*WhereWords(Acts[Best].Where),*IntentWords(Acts[Best].Intents));
 }
 return L;
}
FString S47Hive::MindLine(const S47HiveCore::FMind& M)
{
 return FString::Printf(TEXT("temper cautious %.2f curious %.2f bold %.2f; noticed %.2f; the operator: at SARO %.2f, out %.2f, lights on through visits %.2f, photographs %.2f, provokes %.2f, keeps originals %.2f, investigates %.2f, calls Dale %.2f, answers %.2f"),
  M.Cautious,M.Curious,M.Bold,M.Noticed,M.Mem.AtSaro,M.Mem.Away,M.Mem.HidesLit,M.Mem.Photographs,M.Mem.Provokes,M.Mem.KeepsOriginals,M.Mem.Investigates,M.Mem.CallsDale,M.Mem.Answers);
}

// ---- the journal ----
FString S47Hive::JournalPlan(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M)
{
 using namespace S47HiveLocal;
 const FPlan& P=M.Plan;
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("plan"));S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("seed"),M.Seed);S47J::Set(O,TEXT("night"),P.Night);
 S47J::Set(O,TEXT("phase"),PhaseWord(P.Phase));S47J::Set(O,TEXT("mood"),MoodName(P.Mood));S47J::Set(O,TEXT("tactic"),P.Phase>=PhaseGone?TEXT("none"):TacticName(P.Tactic));
 S47J::Set(O,TEXT("replan"),int32(P.Replans));
 TArray<TSharedPtr<FJsonValue>> Rows;
 for(int32 K=0;K<P.Count;++K)if(Acts.IsValidIndex(P.Act[K]))
 {
  const FAct& X=Acts[P.Act[K]];
  auto One=S47J::New();
  S47J::Set(One,TEXT("id"),X.Id);S47J::Set(One,TEXT("role"),RoleName(P.Role[K]));S47J::Set(One,TEXT("tier"),int32(X.Tier));S47J::Set(One,TEXT("system"),SourceName(X.Source));
  if(P.Act[K]==P.Foreshadow)S47J::Set(One,TEXT("ahead"),true);
  if(P.bShown[K])S47J::Set(One,TEXT("shown"),true);
  Rows.Add(MakeShared<FJsonValueObject>(One));
 }
 O->SetArrayField(TEXT("acts"),Rows);
 TArray<FString> Out;
 for(int32 K=0;K<P.FixedCount;++K)if(Acts.IsValidIndex(P.Fixed[K]))Out.Add(Acts[P.Fixed[K]].Id);
 S47J::Set(O,TEXT("alsoOut"),Out);
 S47J::Set(O,TEXT("why"),WhyWords(P.Why));
 {
  // HIVE-SIGNALS: what the plan leaks on the air (hours of the night)
  FEmission Em[MaxEmit];const int32 EmN=Emissions(Acts.GetData(),Acts.Num(),M,Em);
  TArray<TSharedPtr<FJsonValue>> Leaks;
  for(int32 K=0;K<EmN;++K)
  {
   auto One=S47J::New();
   S47J::Set(One,TEXT("slot"),int32(Em[K].Slot));S47J::Set(One,TEXT("act"),Acts.IsValidIndex(Em[K].Act)?Acts[Em[K].Act].Id:TEXT(""));
   S47J::Set(One,TEXT("from"),R2x(Em[K].StartH));S47J::Set(One,TEXT("to"),R2x(Em[K].EndH));S47J::Set(One,TEXT("strength"),R2x(Em[K].Strength));
   S47J::Set(One,TEXT("pattern"),PatternName(ES47HivePattern(Em[K].Pattern)));S47J::Set(One,TEXT("bearing"),Em[K].bBearing);if(Em[K].bLure)S47J::Set(One,TEXT("lure"),true);
   Leaks.Add(MakeShared<FJsonValueObject>(One));
  }
  O->SetArrayField(TEXT("emissions"),Leaks);
 }
 S47J::Set(O,TEXT("temper"),TArray<double>{R2x(M.Cautious),R2x(M.Curious),R2x(M.Bold)});
 S47J::Set(O,TEXT("noticed"),R2x(M.Noticed));
 S47J::Set(O,TEXT("mem"),MemJson(M,true));
 return Line(O);
}
FString S47Hive::JournalAct(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I,int32 Night,double NightHour,const FString& Place,float Boost)
{
 using namespace S47HiveLocal;
 if(!Acts.IsValidIndex(I))return FString();
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("act"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("hour"),R2x(NightHour));S47J::Set(O,TEXT("id"),Acts[I].Id);
 S47J::Set(O,TEXT("system"),SourceName(Acts[I].Source));S47J::Set(O,TEXT("tier"),int32(Acts[I].Tier));S47J::Set(O,TEXT("place"),Place);
 bool bPlanned=false;const TCHAR* Role=TEXT("");
 if(M.Plan.Night==Night)for(int32 K=0;K<M.Plan.Count;++K)if(M.Plan.Act[K]==I){bPlanned=true;Role=RoleName(M.Plan.Role[K]);}
 S47J::Set(O,TEXT("planned"),bPlanned);if(bPlanned)S47J::Set(O,TEXT("role"),Role);
 S47J::Set(O,TEXT("boost"),R2x(Boost));
 return Line(O);
}
FString S47Hive::JournalSkip(const TArray<S47HiveCore::FAct>& Acts,int32 I,int32 Night,const FString& Why)
{
 if(!Acts.IsValidIndex(I))return FString();
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("skip"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("id"),Acts[I].Id);S47J::Set(O,TEXT("system"),SourceName(Acts[I].Source));
 S47J::Set(O,TEXT("why"),Why.IsEmpty()?FString(TEXT("never_came")):Why);
 return S47HiveLocal::Line(O);
}
FString S47Hive::JournalOutcome(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I,int32 Night,const FString& Outcome,float Score,double AttentionUp,bool bReach)
{
 using namespace S47HiveLocal;
 if(!Acts.IsValidIndex(I)||I>=MaxActs)return FString();
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("outcome"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("id"),Acts[I].Id);S47J::Set(O,TEXT("tactic"),TacticName(M.Plan.Tactic));
 S47J::Set(O,TEXT("outcome"),Outcome);S47J::Set(O,TEXT("score"),R2x(Score));S47J::Set(O,TEXT("attention"),R2x(AttentionUp));S47J::Set(O,TEXT("reach"),bReach);
 S47J::Set(O,TEXT("react"),R2x(M.React[I]));S47J::Set(O,TEXT("trials"),int32(M.Trials[I]));
 return Line(O);
}
FString S47Hive::JournalLearn(const TArray<S47HiveCore::FAct>& Acts,const S47HiveCore::FMind& M,int32 I,int32 Night)
{
 using namespace S47HiveLocal;
 if(!Acts.IsValidIndex(I)||I>=MaxActs)return FString();
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("learn"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("id"),Acts[I].Id);
 S47J::Set(O,TEXT("belief"),M.Belief[I]==1?TEXT("ignores"):M.Belief[I]==2?TEXT("reacts"):TEXT("unsure"));
 S47J::Set(O,TEXT("react"),R2x(M.React[I]));S47J::Set(O,TEXT("trials"),int32(M.Trials[I]));S47J::Set(O,TEXT("said"),BeliefLine(Acts,M,I));
 return Line(O);
}
FString S47Hive::JournalNight(const S47HiveCore::FMind& M,int32 Night,int32 Planned,int32 Shown)
{
 using namespace S47HiveLocal;
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("night"));S47J::Set(O,TEXT("night"),Night);S47J::Set(O,TEXT("planned"),Planned);S47J::Set(O,TEXT("shown"),Shown);
 S47J::Set(O,TEXT("noticed"),R2x(M.Noticed));S47J::Set(O,TEXT("mem"),MemJson(M,true));
 TArray<double> R;for(int32 I=0;I<TacticN;++I)R.Add(R2x(M.TacticReact[I]));
 S47J::Set(O,TEXT("tacticReact"),R);
 return Line(O);
}
void S47Hive::Journal(const FString& InLine)
{
 using namespace S47HiveLocal;
 if(InLine.IsEmpty()||!JournalOn())return;
 if(JournalQueue.Num()>=512)JournalQueue.RemoveAt(0,128); // never written (no game stepping): the oldest go
 JournalQueue.Add(InLine);
}
TArray<FString> S47Hive::TakeJournal(){TArray<FString> Out=MoveTemp(S47HiveLocal::JournalQueue);S47HiveLocal::JournalQueue.Reset();return Out;}
FString S47Hive::JournalPath(int32 Seed){return FPaths::ProjectSavedDir()/TEXT("S47Hive")/FString::Printf(TEXT("game-%08x.jsonl"),uint32(Seed));}

// ---- HIVE-SIGNALS-20261125: the emissions ----
const TCHAR* S47Hive::PatternName(ES47HivePattern P)
{
 switch(P){case ES47HivePattern::Sample:return TEXT("sample");case ES47HivePattern::Listen:return TEXT("listen");case ES47HivePattern::Retrieve:return TEXT("retrieve");
  case ES47HivePattern::Lure:return TEXT("lure");default:return TEXT("survey");}
}
const TArray<FS47HiveEmission>& S47Hive::TonightEmissions()
{
 using namespace S47HiveLocal;
 // REVIEW5-20261125: the answer is pure on these; worked out again only when one of them changes (the plan's own bytes cover its night,
 // replans, acts, roles, mood and what was heard)
 const bool bOn=bLive&&Live.Plan.Night>0&&On();
 uint32 Key=FCrc::MemCrc32(&Live.Plan,sizeof(Live.Plan),uint32(bOn));
 {
  const uint32 Trail=bOn?uint32(S47AlienAgenda::TrailOf(LiveGameSeed)):0u;
  const float Pull=bOn?S47AlienAgenda::TrailPull(Live.Plan.Night):0.f,Listens=Live.Mem.Listens;
  const uint32 More[]={uint32(Live.Seed),uint32(LiveGameSeed),uint32(ActPlacesNight),ActPlacesVersion,LiveVersion,Trail,S47HiveAuthor::Version()};
  Key=FCrc::MemCrc32(More,sizeof(More),Key);Key=FCrc::MemCrc32(&Pull,sizeof(Pull),Key);Key=FCrc::MemCrc32(&Listens,sizeof(Listens),Key);
 }
 if(bEmitKeyed&&Key==EmitKey)return EmitCache;
 bEmitKeyed=true;EmitKey=Key;
 TArray<FS47HiveEmission>& Out=EmitCache;
 Out.Reset();Out.Reserve(MaxEmit); // (in place: the buffer is kept)
 if(!bOn)return Out;
 const TArray<FAct>& A=Catalog();
 FEmission Em[MaxEmit];
 int32 EmN=Emissions(A.GetData(),A.Num(),Live,Em);
 EmN=S47HiveAuthor::Shape(A,Live,Em,EmN); // HIVE-AUTHOR-20261203: the lure's hook, a lure of the author's own, none from night 28
 const int32 Night=Live.Plan.Night;
 // The night's hours as the world clock: hour h of night N (12 to 36) is (N-1) days and h hours from the first day's midnight.
 const double Base=double(Night-1)*86400.;
 const S47AlienAgenda::ETrail Trail=S47AlienAgenda::TrailOf(LiveGameSeed);
 const FVector2D TrailAt=S47AlienAgenda::TrailAt(Trail);
 const float Pull=S47AlienAgenda::TrailPull(Night);
 for(int32 K=0;K<EmN;++K)
 {
  const FEmission& E=Em[K];
  FS47HiveEmission X;
  X.Night=Night;X.Slot=E.Slot;X.StartClock=Base+double(E.StartH)*3600.;X.EndClock=Base+double(E.EndH)*3600.;X.ActClock=Base+double(E.ActH)*3600.;
  if(A.IsValidIndex(E.Act))X.ActId=FName(A[E.Act].Id);
  X.Strength=E.Strength;X.Pattern=ES47HivePattern(E.Pattern);X.Tier=E.Tier;X.bLure=E.bLure;X.Heard=ES47HiveHeard(E.Heard);
  X.bBearing=E.bBearing;X.bAtSaro=E.bAtSaro;
  if(!E.bAtSaro)
  {
   // CROSSTALK-20261125: where its act really is, when the game's side knows it (a scenario's place); else the save's place from 1947 as
   // the search closes in on it (the agenda's own pull), else the seed's direction
   const FActPlace* Real=ActPlacesNight==Night&&!X.ActId.IsNone()?ActPlaces.Find(X.ActId):nullptr;
   // HIVE-PLACES-20261201: an act the game's side says has no one place: no bearing, said so (not the seed's way, which points nowhere)
   if(Real&&Real->bNone){X.bBearing=false;X.bNoPlace=true;}
   else if(Real&&FMath::IsFinite(Real->X)&&FMath::IsFinite(Real->Z))
   {
    const double DX=Real->X-S47StrikeField::SaroX,DZ=Real->Z-S47StrikeField::SaroZ;
    X.BearingDeg=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ))+360.,360.);X.DistanceM=FMath::Sqrt(DX*DX+DZ*DZ);
    if(!(X.BearingDeg>=0&&X.BearingDeg<360.))X.BearingDeg=0;
    X.PlaceId=FString(TEXT("place:"))+Real->Id;
   }
   else if(E.Far<Pull)
   {
    const double DX=TrailAt.X-S47StrikeField::SaroX,DZ=TrailAt.Y-S47StrikeField::SaroZ;
    X.BearingDeg=FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(DX,-DZ))+360.,360.);X.DistanceM=FMath::Sqrt(DX*DX+DZ*DZ);
    X.PlaceId=FString(TEXT("trail:"))+S47AlienAgenda::TrailName(Trail);
   }
   else{X.BearingDeg=double(E.Dir)*360.;X.DistanceM=400.+double(E.Far)*2200.;}
  }
  Out.Add(X);
 }
 S47HiveAuthor::ShapeGame(Out,Live,LiveGameSeed); // HIVE-AUTHOR-20261203: the mask, the answer's bearing, the habit spot
 Out.StableSort([](const FS47HiveEmission& L,const FS47HiveEmission& R){return L.StartClock<R.StartClock;});
 return Out;
}
TArray<FS47HiveEmission> S47Hive::EmissionsAt(double Clock)
{
 TArray<FS47HiveEmission> Out;
 for(const FS47HiveEmission& E:TonightEmissions())if(Clock>=E.StartClock&&Clock<E.EndClock)Out.Add(E);
 return Out;
}
void S47Hive::NoteEmission(int32 Slot,ES47HiveHeard Heard)
{
 using namespace S47HiveLocal;
 if(!bLive||Live.Plan.Night<=0||Heard==ES47HiveHeard::None||!On())return;
 for(const FS47HiveEmission& Cached:TonightEmissions())if(Cached.Slot==Slot)
 {
  const FS47HiveEmission E=Cached; // (REVIEW5-20261125: its own copy; the cache is filled again once the plan's heard moves)
  if(E.Heard==Heard)return; // said already
  S47HiveCore::NoteEmission(Live,Slot,uint8(Heard));
  S47HiveAuthor::NoteHeard(E,Heard); // HIVE-AUTHOR-20261203: the bait learned per pattern and place; a lure followed draws the operator away
  UE_LOG(LogTemp,Display,TEXT("S47: hive: emission %s (%s%s, strength %.2f): %s; they believe the operator follows their signals %.2f after %d"),*E.ActId.ToString(),PatternName(E.Pattern),E.bLure?TEXT(", a lure"):TEXT(""),E.Strength,
   Heard==ES47HiveHeard::Caught?TEXT("caught at the receiver"):Heard==ES47HiveHeard::Followed?TEXT("followed out to its bearing"):TEXT("ignored"),Live.EmitReact,int32(Live.EmitTrials));
  Journal(JournalEmission(E,Heard));
  return;
 }
}
void S47Hive::SetActPlace(int32 Night,FName ActId,double RoadX,double RoadZ,const FString& PlaceId)
{
 using namespace S47HiveLocal;
 if(Night<=0||ActId.IsNone()||!FMath::IsFinite(RoadX)||!FMath::IsFinite(RoadZ))return;
 if(ActPlacesNight!=Night){ActPlaces.Reset();ActPlacesNight=Night;++ActPlacesVersion;}
 FActPlace& P=ActPlaces.FindOrAdd(ActId);
 const FString Id=PlaceId.Left(64);
 if(P.bNone||P.X!=RoadX||P.Z!=RoadZ||P.Id!=Id){P.X=RoadX;P.Z=RoadZ;P.Id=Id;P.bNone=false;++ActPlacesVersion;} // REVIEW5-20261125: (the emissions' cache)
}
void S47Hive::SetActNoPlace(int32 Night,FName ActId)
{
 using namespace S47HiveLocal;
 if(Night<=0||ActId.IsNone())return;
 if(ActPlacesNight!=Night){ActPlaces.Reset();ActPlacesNight=Night;++ActPlacesVersion;}
 FActPlace& P=ActPlaces.FindOrAdd(ActId);
 if(!P.bNone){P=FActPlace();P.bNone=true;++ActPlacesVersion;}
}
void S47Hive::NotePlayerSignal(bool bSending,double Points)
{
 using namespace S47HiveLocal;
 if(!bLive||!(Points>0)||!On())return;
 if(bSending){++Live.Now.Answers;S47HiveAuthor::NoteAnswer();}else Live.Now.Listen+=float(FMath::Min(Points,10.));
}
FString S47Hive::JournalEmission(const FS47HiveEmission& E,ES47HiveHeard Heard)
{
 using namespace S47HiveLocal;
 auto O=S47J::New();
 S47J::Set(O,TEXT("t"),TEXT("emission"));S47J::Set(O,TEXT("night"),E.Night);S47J::Set(O,TEXT("slot"),E.Slot);S47J::Set(O,TEXT("id"),E.ActId.IsNone()?FString(TEXT("lure")):E.ActId.ToString());
 S47J::Set(O,TEXT("pattern"),PatternName(E.Pattern));S47J::Set(O,TEXT("strength"),R2x(E.Strength));S47J::Set(O,TEXT("tier"),E.Tier);S47J::Set(O,TEXT("lure"),E.bLure);
 S47J::Set(O,TEXT("bearing"),E.bBearing);if(E.bBearing)S47J::Set(O,TEXT("deg"),R2x(E.BearingDeg));if(!E.PlaceId.IsEmpty())S47J::Set(O,TEXT("place"),E.PlaceId);
 S47J::Set(O,TEXT("heard"),Heard==ES47HiveHeard::Caught?TEXT("caught"):Heard==ES47HiveHeard::Followed?TEXT("followed"):Heard==ES47HiveHeard::Ignored?TEXT("ignored"):TEXT("none"));
 return Line(O);
}

// ---- FELT-0212 (s47.hive.PlaceMemory): the place remembers you ----
uint8 S47Hive::SignFor(const FPlaceMem& L,int32 Night,int32 Seed,const FString& Id)
{
 // back on a later night, having been there before: the first return always, later ones one in two (the seed's, the night's, the place's)
 if(Night<2||L.Nights<1||L.LastNight<=0||L.LastNight>=Night)return SignNone;
 if(L.Nights>=2&&S47HiveCore::Roll(Seed,Night,FCrc::StrCrc32(*Id)^0x504c4d53u)>=.5f)return SignNone;
 return L.Casts>0?SignCast:L.Photos>0?SignStones:SignTracks;
}
// HORROR-MEMORY-20261202 (s47.hive.MemoryGrow): see S47Hive.h
int32 S47Hive::WeekOfNight(int32 Night)
{
 if(Night<=0)return 0;
 const ES47AgendaPhase P=S47AlienAgenda::Phase(Night);
 return P>=ES47AgendaPhase::Gone?0:int32(P)+1;
}
uint8 S47Hive::SignStage(const FPlaceMem& L,int32 Night,int32 Week,int32 Seed,const FString& Id)
{
 if(Night<2||L.Nights<1||L.LastNight<=0||L.LastNight>=Night)return SignNone;
 // N-70: a survey they walked here on an earlier night, not answered yet: their own pattern in stones, ahead of the rest
 if(L.WalkNight>0&&!L.bWalkUsed&&L.WalkNight<Night&&Night>=SurveyFrom)return SignSurvey;
 // back after hiding here: always the ring round the hiding spot
 if(L.HidNight>0&&L.HidNight==L.LastNight)return SignHid;
 if(L.Nights>=2&&S47HiveCore::Roll(Seed,Night,FCrc::StrCrc32(*Id)^0x504c4d53u)>=.5f)return SignNone;
 if(Week>=4||Week<=0)return SignTruck;
 const int32 Level=L.Nights+(Week>=3?1:0);
 if(Level>=3)return SignLine;
 if(Level==2)return SignStones;
 return L.Casts>0?SignCast:SignTracks;
}
// N-70: the sign as the switches decide it (the survey sign only with s47.hive.SurveyCopy, and while the night's slot is free)
uint8 S47Hive::DecideSign(const FPlaceMem& L,int32 Night,const FString& Id)
{
 using namespace S47HiveLocal;
 if(!MemoryGrowOn())return SignFor(L,Night,LiveGameSeed,Id);
 FPlaceMem P=L;
 if(!SurveyCopyOn()||!ThemeFree(Night,Id))P.WalkNight=0;
 return SignStage(P,Night,WeekOfNight(Night),LiveGameSeed,Id);
}
// STUDY-20261205 (N-74a, s47.study.OneGate): the slot is the one gate's too: a night something else studied the player is not free,
// unless this place's stones took it (0: the slot as merged)
bool S47Hive::ThemeFree(int32 Night,const FString& Id){using namespace S47HiveLocal;return Book.ThemeNight==Night?Book.ThemeBy==Id:!S47UfoTropes::StudyTaken(Night);}
void S47Hive::NoteSurveyWalk(const FString& Id,int32 Night)
{
 using namespace S47HiveLocal;
 if(Id.IsEmpty()||Night<=0||!bLive||!SurveyCopyOn())return;
 FPlaceMem* L=Book.Ledger.Find(Id.Left(64));
 if(!L||L->bWalkUsed)return; // not a place of the ledger, or already answered once
 L->WalkNight=Night;
 UE_LOG(LogTemp,Display,TEXT("S47: hive: the player's survey at %s on night %d is kept: it can be copied in stones"),*Id,Night);
}
void S47Hive::DropSurveyWalk(const FString& Id)
{
 using namespace S47HiveLocal;
 if(FPlaceMem* L=Book.Ledger.Find(Id.Left(64)))if(!L->bWalkUsed){L->WalkNight=0;if(L->Sign==SignSurvey)L->SignNight=0;} // (a sign already decided on it is decided again)
}
// ---- N-81 (s47.hive.SaroSurvey) ----
bool S47Hive::SaroSurveyDue(int32 Night,int32 LastWeekDone,bool bWatched,double Minutes,double Miles,double Hour)
{
 if(Night<SaroSurveyFrom||(Night-1)/7+1!=4||LastWeekDone==4||bWatched)return false;
 return FMath::IsFinite(Minutes)&&FMath::IsFinite(Miles)&&FMath::IsFinite(Hour)&&Minutes>=SaroAwayMin&&Miles>=SaroAwayMiles&&Hour>=SaroFromHour;
}
TArray<FVector2D> S47Hive::PlaceWalkAt(const TArray<FVector2D>& Walk,FVector2D Door)
{
 TArray<FVector2D> Out;
 if(Walk.IsEmpty()||!FMath::IsFinite(Door.X)||!FMath::IsFinite(Door.Y))return Out;
 for(const FVector2D& P:Walk)Out.Add(FVector2D(FMath::RoundToDouble((Door.X+P.X-Walk[0].X)*10.)/10.,FMath::RoundToDouble((Door.Y+P.Y-Walk[0].Y)*10.)/10.));
 return Out;
}
const S47Hive::FSaroSurvey& S47Hive::SaroSurveyNow(){return S47HiveLocal::Book.Saro;}
bool S47Hive::SaroSurveyFree(int32 Night){return ThemeFree(Night,TEXT("saro"));}
void S47Hive::LaySaroSurvey(int32 Night,double Clock,const TArray<FVector2D>& Pts)
{
 using namespace S47HiveLocal;
 if(!bLive||!SaroSurveyOn()||Night<=0||Pts.IsEmpty())return;
 FSaroSurvey& R=Book.Saro;R.Night=Night;R.Week=(Night-1)/7+1;R.At=Clock;R.bSeen=false;R.Pts=Pts;
 if(R.Pts.Num()>S47Geiger::MaxWalkPts)R.Pts.SetNum(S47Geiger::MaxWalkPts);
 Book.ThemeNight=Night;Book.ThemeBy=TEXT("saro"); // the night's measured thing is this
}
void S47Hive::NoteSaroSurveySeen(){S47HiveLocal::Book.Saro.bSeen=true;}
void S47Hive::ClearSaroSurvey(){using namespace S47HiveLocal;Book.Saro.Night=0;Book.Saro.bSeen=false;Book.Saro.Pts.Reset();}
void S47Hive::NoteSurveySeen(const FString& Id,int32 Night)
{
 using namespace S47HiveLocal;
 if(!bLive)return;
 if(FPlaceMem* L=Book.Ledger.Find(Id.Left(64)))L->bWalkUsed=true;
 Book.ThemeNight=Night;Book.ThemeBy=Id.Left(64);
}
namespace S47HiveLocal
{
 // NoteHid's own part, road-local (the self test calls it with no world)
 bool HidAt(int32 Night,double RoadX,double RoadZ)
 {
  if(Night<=0||Book.Here.IsEmpty()||!bLive||!S47Hive::MemoryGrowOn()||!FMath::IsFinite(RoadX)||!FMath::IsFinite(RoadZ))return false;
  S47Hive::FPlaceMem* L=Book.Ledger.Find(Book.Here);
  if(!L)return false;
  L->HidNight=Night;L->HidX=RoadX;L->HidZ=RoadZ;
  UE_LOG(LogTemp,Display,TEXT("S47: hive: the player hid at %s on night %d (%.0f %.0f road): the next night's sign is a ring round it"),*Book.Here,Night,RoadX,RoadZ);
  return true;
 }
}
void S47Hive::NoteHid(US47Main* M,double X,double Z)
{
 if(!M||!M->Freeform)return;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 S47HiveLocal::HidAt(FS47FreeformSession::NightOf(M->Freeform->Clock()),X-Road.X,Z-Road.Z);
}
void S47Hive::NotePlaceHere(const FString& Id,int32 Night)
{
 using namespace S47HiveLocal;
 Book.Here=Id.Left(64);
 if(Id.IsEmpty()||Night<=0||!bLive||!PlaceMemoryOn())return;
 FPlaceMem* L=Book.Ledger.Find(Book.Here);
 if(!L)
 {
  if(Book.Ledger.Num()>=MaxPlaces) // the one longest not visited goes
  {
   FString Old;int32 OldNight=MAX_int32;
   for(const TPair<FString,FPlaceMem>& Kv:Book.Ledger)if(Kv.Value.LastNight<OldNight){OldNight=Kv.Value.LastNight;Old=Kv.Key;}
   Book.Ledger.Remove(Old);
  }
  L=&Book.Ledger.Add(Book.Here);
 }
 if(L->LastNight==Night)return;
 if(L->SignNight!=Night){L->Sign=DecideSign(*L,Night,Book.Here);L->SignNight=Night;} // (decided from the nights before tonight)
 ++L->Nights;L->LastNight=Night;
 UE_LOG(LogTemp,Display,TEXT("S47: hive: the player is at %s on night %d (%d nights there%s)"),*Book.Here,Night,L->Nights,L->Sign!=SignNone&&L->SignNight==Night?TEXT(", a sign was left for them"):TEXT(""));
}
void S47Hive::NotePlaceCast(const FString& Id)
{
 using namespace S47HiveLocal;
 if(Id.IsEmpty()||!bLive||!PlaceMemoryOn())return;
 if(FPlaceMem* L=Book.Ledger.Find(Id.Left(64)))L->Casts=FMath::Min(L->Casts+1,99);
}
const S47Hive::FPlaceMem* S47Hive::PlaceLedger(const FString& Id){return S47HiveLocal::Book.Ledger.Find(Id);}
int32 S47Hive::PlaceNightsBefore(const FString& Id,int32 Night)
{
 using namespace S47HiveLocal;
 const FPlaceMem* L=PlaceMemoryOn()?Book.Ledger.Find(Id):nullptr;
 return L?FMath::Max(0,L->Nights-(L->LastNight>=Night?1:0)):0;
}
uint8 S47Hive::PlaceSign(const FString& Id,int32 Night)
{
 using namespace S47HiveLocal;
 if(!bLive||!PlaceMemoryOn())return SignNone;
 FPlaceMem* L=Book.Ledger.Find(Id);
 if(!L)return SignNone;
 // (review: with s47.hive.MemoryGrow 0 a grown sign kept from a save is decided again the old way)
 if(L->SignNight!=Night||(L->Sign>SignCast&&!MemoryGrowOn())||(L->Sign==SignSurvey&&(!SurveyCopyOn()||(!ThemeFree(Night,Id)&&!L->bWalkUsed)))){L->Sign=DecideSign(*L,Night,Id);L->SignNight=Night;}
 return L->Sign;
}
S47J::FObj S47Hive::LedgerSave(const TMap<FString,FPlaceMem>& Ledger)
{
 auto O=S47J::New();
 for(const TPair<FString,FPlaceMem>& Kv:Ledger)
 {
  const FPlaceMem& L=Kv.Value;
  if(L.Nights<=0)continue;
  auto One=S47J::New();
  S47J::Set(One,TEXT("n"),L.Nights);S47J::Set(One,TEXT("last"),L.LastNight);
  if(L.Photos>0)S47J::Set(One,TEXT("ph"),L.Photos);
  if(L.Casts>0)S47J::Set(One,TEXT("ca"),L.Casts);
  if(L.SignNight>0){S47J::Set(One,TEXT("sn"),L.SignNight);S47J::Set(One,TEXT("s"),int32(L.Sign));}
  if(L.WalkNight>0){S47J::Set(One,TEXT("wn"),L.WalkNight);if(L.bWalkUsed)S47J::Set(One,TEXT("wu"),true);} // N-70 (optional)
  if(L.HidNight>0){S47J::Set(One,TEXT("hn"),L.HidNight);S47J::Set(One,TEXT("hx"),FMath::RoundToDouble(L.HidX*100.)/100.);S47J::Set(One,TEXT("hz"),FMath::RoundToDouble(L.HidZ*100.)/100.);} // HORROR-MEMORY (optional)
  S47J::Set(O,*Kv.Key,One);
 }
 return O;
}
void S47Hive::LedgerLoad(const S47J::FObj& Saved,TMap<FString,FPlaceMem>& Out)
{
 Out.Reset();
 if(!Saved.IsValid())return;
 for(const auto& Kv:Saved->Values)
 {
  const TSharedPtr<FJsonObject>* One=nullptr;
  const FString Id=FString(*Kv.Key).Left(64);
  if(Id.IsEmpty()||Out.Num()>=MaxPlaces||!Kv.Value.IsValid()||!Kv.Value->TryGetObject(One)||!One)continue;
  FPlaceMem L;
  L.Nights=FMath::Clamp(S47J::Int(*One,TEXT("n")),0,10000);L.LastNight=FMath::Clamp(S47J::Int(*One,TEXT("last")),0,1000000);
  L.Photos=FMath::Clamp(S47J::Int(*One,TEXT("ph")),0,99);L.Casts=FMath::Clamp(S47J::Int(*One,TEXT("ca")),0,99);
  L.SignNight=FMath::Clamp(S47J::Int(*One,TEXT("sn")),0,1000000);L.Sign=uint8(FMath::Clamp(S47J::Int(*One,TEXT("s")),0,int32(SignLast)));
  L.WalkNight=FMath::Clamp(S47J::Int(*One,TEXT("wn")),0,1000000);L.bWalkUsed=L.WalkNight>0&&(*One)->HasField(TEXT("wu"))&&(*One)->GetBoolField(TEXT("wu")); // N-70 (optional)
  L.HidNight=FMath::Clamp(S47J::Int(*One,TEXT("hn")),0,1000000); // HORROR-MEMORY (optional: an older save has none)
  if(L.HidNight>0){L.HidX=S47J::Num(*One,TEXT("hx"));L.HidZ=S47J::Num(*One,TEXT("hz"));if(!FMath::IsFinite(L.HidX)||!FMath::IsFinite(L.HidZ)||FMath::Abs(L.HidX)>1e6||FMath::Abs(L.HidZ)>1e6){L.HidNight=0;L.HidX=L.HidZ=0;}}
  if(L.Nights>0)Out.Add(Id,L);
 }
}
// ---- FELT-0212 (s47.hive.LearnEcho) ----
bool S47Hive::EchoTaped(bool bHasTape,int32 Seed,int32 Night){return bHasTape&&S47HiveCore::Roll(Seed,Night,0x54415045u)<.5f;}
bool S47Hive::EchoDue(bool bOn,int32 Night,int32 LastEcho,int32 Week){return bOn&&Week>=2&&Night>0&&(LastEcho<=0||Night-LastEcho>=EchoGap);}
void S47Hive::NoteLearned(const FString& Word,int32 Night)
{
 using namespace S47HiveLocal;
 if(Word.IsEmpty()||!bLive||!LearnEchoOn())return;
 Book.EchoWord=Word.Left(32);
 UE_LOG(LogTemp,Display,TEXT("S47: hive: learned the operator %s (night %d): an echo waits for the station"),*Book.EchoWord,Night);
}
bool S47Hive::TakeEcho(int32 Night,int32 Week,FString& OutWord)
{
 using namespace S47HiveLocal;
 OutWord.Reset();
 if(Book.EchoWord.IsEmpty()||!EchoDue(LearnEchoOn(),Night,Book.LastEcho,Week))return false;
 OutWord=Book.EchoWord;Book.EchoWord.Reset();Book.LastEcho=Night;
 return true;
}

// ---- the self-test: pure and bounded (thirty-night months for a handful of seeds and four ways of playing; no world, no file) ----
bool S47Hive::SelfTest(TArray<FString>& Lines)
{
 using namespace S47HiveLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s hive: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 const TArray<FAct>& A=Catalog();
 const int32 N=A.Num();
 // the live mind and the queues as they were, after (REVIEW5-20261125: and the acts' places; Begin here leaves the game's side alone)
 const FLiveHold LiveAsItWas;
 // 1 the catalog is the code's: every event of the rhythm is in it once, the scenarios A to N and the rest after them
 {
  FS47Rhythm Rhythm(nullptr);Rhythm.UseEmbedded();
  bool B=N<=MaxActs&&N>=Rhythm.Data().Events.Num()+int32(UE_ARRAY_COUNT(Scens));
  int32 Plannable=0,Tier[5]={},Letters=0;
  for(const FS47RhythmEvent& E:Rhythm.Data().Events){const int32 I=Find(E.Id);B&=I>=0&&A[I].FromNight==FMath::Max(1,E.FromDay)&&A[I].Level==uint8(E.Level)&&A[I].Source!=SScenario;}
  for(int32 I=0;I<N;++I)
  {
   B&=A[I].Tier>=1&&A[I].Tier<=4&&A[I].Risk>=0&&A[I].Risk<=1&&A[I].Attention>=0&&A[I].Attention<=1&&A[I].Fear>=0&&A[I].Fear<=1&&A[I].Evidence>=0&&A[I].Evidence<=1&&Find(FName(A[I].Id))==I;
   B&=!A[I].bPlannable||(A[I].bCrew&&A[I].Intents!=0&&!A[I].bFixed);
   if(A[I].bPlannable){++Plannable;++Tier[A[I].Tier];}
  }
  for(const FScen& S:Scens){const int32 I=Find(FName(S.Id));B&=I>=0&&A[I].bFixed&&!A[I].bPlannable;Letters+=S.Letter[0]?1:0;}
  B&=Find(TEXT("taken"))>=0&&!A[Find(TEXT("taken"))].bPlannable&&!A[Find(TEXT("big_night"))].bPlannable&&!A[Find(TEXT("week_case"))].bPlannable;
  for(const TCHAR* Id:{TEXT("shadow_man"),TEXT("grade"),TEXT("pump"),TEXT("siege"),TEXT("redhill"),TEXT("haulroad")})B&=!A[Find(FName(Id))].bCrew;
  for(const TCHAR* Id:{TEXT("scen_arrayorbs"),TEXT("scen_cattleguard"),TEXT("scen_tafoya"),TEXT("scen_wagon")})B&=A[Find(FName(Id))].bCrew;
  B&=Letters==14&&Plannable>=40&&Tier[1]>=10&&Tier[2]>=8&&Tier[3]>=6&&Tier[4]>=2;
  Check(B,FString::Printf(TEXT("the catalog is the code's: %d acts (every event of the rhythm, the scenarios A to N, Tafoya Flat, wagon 23, the attention's and the agenda's own); the hive plans %d of them (tier 1: %d, 2: %d, 3: %d, 4: %d), never a taking, an authored night, a scenario or a cryptid"),N,Plannable,Tier[1],Tier[2],Tier[3],Tier[4]));
 }
 // 2 to 7: months played (the scenarios' nights by their own rules, the calm nights the rhythm's)
 {
  const S47AlienAgenda::FTestHold AgendaOn(1,1);
  constexpr int32 Seeds=10;
  TArray<FMonth> Mo;Mo.SetNum(Seeds*StyleN);
  bool bRules=true,bSame=true,bBeliefs=true,bEmit=true;double Emits=0,Lures=0,EmitW[4]={};
  double Distinct=0,Planned=0,Came=0,Dead=0,Week[4]={};int32 Nights=0;
  for(int32 S=0;S<Seeds;++S)for(int32 St=0;St<StyleN;++St)
  {
   FMonth& X=Mo[S*StyleN+St];
   const int32 Seed=(S+1)*7919+13;
   FMind End;
   RunMonth(A.GetData(),N,Seed,St,&FS47NightRhythm::Quiet,&S47Hive::FixedOn,X,&End);
   bRules&=X.bCaps&&X.bCount&&X.bNoRepeat&&X.bGone&&X.bBoost;bEmit&=X.bEmit;Emits+=X.Emits;Lures+=X.Lures;for(int32 W=0;W<4;++W)EmitW[W]+=X.WeekEmit[W];
   if(S<3){FMonth Again;RunMonth(A.GetData(),N,Seed,St,&FS47NightRhythm::Quiet,&S47Hive::FixedOn,Again);bSame&=SameMonth(X,Again);}
   Distinct+=X.Distinct;
   for(int32 Night=1;Night<=30;++Night){Planned+=X.Count[Night];Came+=X.Shown[Night];Dead+=X.Shown[Night]==0?1:0;++Nights;}
   for(int32 W=0;W<4;++W)Week[W]+=X.WeekBeat[W];
   for(int32 I=0;I<N;++I)bBeliefs&=End.React[I]>=0&&End.React[I]<=1&&LearnOf(End,I)>=1.f-LearnK-1e-4f&&LearnOf(End,I)<=1.f+LearnK+1e-4f;
   for(int32 T=0;T<TacticN;++T)bBeliefs&=End.TacticReact[T]>=0&&End.TacticReact[T]<=1;
   bBeliefs&=End.Noticed>=0&&End.Noticed<=1&&End.EmitReact>=0&&End.EmitReact<=1;
  }
  const int32 Months=Seeds*StyleN;
  Check(bRules,FString::Printf(TEXT("%d months (%d seeds, four ways of playing), every night with the learning on: tier <= week (one a tier ahead at most every %d nights), %d to %d acts and never an empty night, never the same act two nights running, nothing planned after night 30, every factor within %.2f to %.2f (a danger at most %.2f, what it does not plan exactly 1)"),
   Months,Seeds,ForeshadowGap,MinPlan,MaxPlan,BoostMin,BoostMax,DangerMax));
  Check(bSame,TEXT("the same seed and the same play: the same month, act for act"));
  double ApartSeeds=0,ApartStyles=0;int32 PairsSeeds=0,PairsStyles=0;
  for(int32 S1=0;S1<Seeds;++S1)for(int32 S2=S1+1;S2<Seeds;++S2)for(int32 St=0;St<StyleN;++St){ApartSeeds+=MonthsApart(Mo[S1*StyleN+St],Mo[S2*StyleN+St]);++PairsSeeds;}
  for(int32 S=0;S<Seeds;++S)for(int32 T1=0;T1<StyleN;++T1)for(int32 T2=T1+1;T2<StyleN;++T2){ApartStyles+=MonthsApart(Mo[S*StyleN+T1],Mo[S*StyleN+T2]);++PairsStyles;}
  ApartSeeds/=FMath::Max(1,PairsSeeds);ApartStyles/=FMath::Max(1,PairsStyles);
  Check(ApartSeeds>=.6&&ApartStyles>=.4,FString::Printf(TEXT("another seed or another way of playing is another month: %.0f%% of the planned acts differ between seeds (the same play), %.0f%% between ways of playing (the same seed)"),ApartSeeds*100.,ApartStyles*100.));
  Check(Distinct/Months>=25&&Dead/Nights<=.15,FString::Printf(TEXT("variety and no dead nights: %.1f different acts in a month, %.2f planned a night, %.2f of them came a night in the played months, on %.1f%% of nights none did"),Distinct/Months,Planned/Nights,Came/Nights,100.*Dead/Nights));
  Check(Week[0]<Week[1]&&Week[1]<Week[2]&&Week[2]<Week[3],FString::Printf(TEXT("the reveal rises week by week: the night's highest tier is on average %.2f, %.2f, %.2f, %.2f"),Week[0]/Months,Week[1]/Months,Week[2]/Months,Week[3]/Months));
  Check(bBeliefs,FString::Printf(TEXT("the learning is bounded: every belief 0 to 1, and it moves an act's score by at most %.0f%% and a tactic's by at most %.2f"),LearnK*100.f,TacticLearnK));
  Check(bEmit&&Emits>0&&EmitW[0]<EmitW[1]&&EmitW[1]<EmitW[2]&&EmitW[2]<EmitW[3],FString::Printf(TEXT("the emissions (the receiver's hook): %.1f a month (%.1f of them lures), each from dusk and at most three hours ahead of its act, week one faint and without a bearing, stronger week by week (%.2f, %.2f, %.2f, %.2f)"),Emits/Months,Lures/Months,EmitW[0]/Months,EmitW[1]/Months,EmitW[2]/Months,EmitW[3]/Months));
  // the memory steers: in the listener's week the homebody's nights are at the station more than the roamer's
  int32 Home=0,Roam=0;
  for(int32 S=0;S<Seeds;++S)for(int32 Night=15;Night<=21;++Night)
  {
   for(int32 K=0;K<Mo[S*StyleN].Count[Night];++K)Home+=(A[Mo[S*StyleN].Act[Night][K]].Where&WSaro)?1:0;
   for(int32 K=0;K<Mo[S*StyleN+1].Count[Night];++K)Roam+=(A[Mo[S*StyleN+1].Act[Night][K]].Where&WSaro)?1:0;
  }
  Check(Home>Roam,FString::Printf(TEXT("the memory steers: in week three a player who sits at SARO gets %d acts at the station, one who is out on the land %d"),Home,Roam));
 }
 // 8 the switch: off, nothing is fed whatever the mind holds; on, the plan is; the agenda's own weight is as it was with the hive off
 {
  const S47AlienAgenda::FTestHold AgendaOn(1,1);
  const int32 Seed=4747;
  bool bOff=true,bOn=true,bGone=true,bSignals=true;
  {
   const FTestHold HiveOn(1,1);
   Begin(Seed,S47J::FObj());
   bOn&=Plan(16)&&Live.Plan.Count>=MinPlan;
   float Top=0;
   for(int32 I=0;I<N;++I){const float B=EventBoost(FName(A[I].Id),16);Top=FMath::Max(Top,B);bOn&=B>=BoostMin&&B<=BoostMax&&EventBoost(FName(A[I].Id),17)==1.f;}
   bOn&=Top>1.f&&EventBoost(TEXT("taken"),16)==1.f&&EventBoost(TEXT("no_such_event"),16)==1.f;
   const FName First(A[Live.Plan.Act[Live.Plan.Count-1]].Id);
   bOn&=S47AlienAgenda::EventWeight(First,16)>S47AlienAgenda::EventWeightWith(true,true,First,16)*.99f;
   {const FTestHold HiveOff(0);for(int32 I=0;I<N;++I)bOff&=EventBoost(FName(A[I].Id),16)==1.f;bOff&=!Save().IsValid()&&LiveMind()==nullptr&&!Plan(16);
    for(const TCHAR* Id:{TEXT("door_visit"),TEXT("grey_errand"),TEXT("landing"),TEXT("carcass")})for(int32 Night=1;Night<=40;++Night)bOff&=S47AlienAgenda::EventWeight(Id,Night)==S47AlienAgenda::EventWeightWith(true,true,Id,Night)||Night>=22;}
   // HIVE-SIGNALS: tonight's emissions through the game's side: in order, inside the night, the same every call; a caught one is remembered
   {
    bool bAir=false;
    for(int32 Night=9;Night<=27&&!bAir;++Night)
    {
     Plan(Night);
     const TArray<FS47HiveEmission> Em=TonightEmissions(),Twice=TonightEmissions();
     bSignals&=Em.Num()==Twice.Num()&&Em.Num()<=MaxEmit;
     for(int32 K=0;K<Em.Num();++K)
     {
      const FS47HiveEmission& E=Em[K];
      bSignals&=E.Night==Night&&E.StartClock<E.EndClock&&E.StartClock>=double(Night-1)*86400.+18.*3600.&&E.EndClock<=double(Night)*86400.+7.*3600.&&E.Strength>0&&E.Strength<=1&&E.Tier>=1&&E.Tier<=4;
      bSignals&=E.BearingDeg>=0&&E.BearingDeg<360.&&(!E.bAtSaro||!E.bBearing)&&E.StartClock==Twice[K].StartClock&&E.Slot==Twice[K].Slot&&(K==0||Em[K-1].StartClock<=E.StartClock);
      bSignals&=EmissionsAt((E.StartClock+E.EndClock)*.5).ContainsByPredicate([&E](const FS47HiveEmission& X){return X.Slot==E.Slot;})&&!EmissionsAt(E.EndClock+1.).ContainsByPredicate([&E](const FS47HiveEmission& X){return X.Slot==E.Slot;});
     }
     if(Em.Num()>0)
     {
      bAir=true;
      const int32 WasTrials=Live.EmitTrials;
      NoteEmission(Em[0].Slot,ES47HiveHeard::Caught);NoteEmission(Em[0].Slot,ES47HiveHeard::Caught);
      const TArray<FS47HiveEmission> After=TonightEmissions();
      bSignals&=Live.EmitTrials==WasTrials+1&&After.ContainsByPredicate([&Em](const FS47HiveEmission& X){return X.Slot==Em[0].Slot&&X.Heard==ES47HiveHeard::Caught;});
      TSharedPtr<FJsonObject> O;const TSharedRef<TJsonReader<TCHAR>> R=TJsonReaderFactory<TCHAR>::Create(JournalEmission(Em[0],ES47HiveHeard::Caught));
      bSignals&=FJsonSerializer::Deserialize(R,O)&&O.IsValid()&&S47J::Str(O,TEXT("t"))==TEXT("emission")&&S47J::Str(O,TEXT("heard"))==TEXT("caught");
     }
    }
    bSignals&=bAir;
    {const FTestHold HiveOff(0);bSignals&=TonightEmissions().IsEmpty()&&EmissionsAt(0).IsEmpty();}
   }
   bGone&=Plan(32)&&Live.Plan.Count==0&&Live.Plan.Phase==PhaseGone&&TonightEmissions().IsEmpty();
   for(int32 I=0;I<N;++I)bGone&=EventBoost(FName(A[I].Id),32)==1.f;
  }
  Check(bOn,TEXT("s47.alien.Hive 1: tonight's plan is fed as a factor on its acts' chances, within the bounds, only for the planned night, never on a taking or an unknown id"));
  Check(bOff,TEXT("s47.alien.Hive 0: no effect: every factor exactly 1, the agenda's weights as before, nothing planned, nothing saved"));
  Check(bGone,TEXT("after night 30 the crew is gone: the plan is empty, nothing is fed, nothing is on the air"));
  Check(bSignals,TEXT("S47Hive::TonightEmissions and EmissionsAt: tonight's leaks in order of start, inside the night, the same every call, on the air only between their clocks; one caught is remembered once, written as a journal line, and none with the switch off"));
 }
 // 9 the save: the mind and the plan come back as they were and plan the same next night; a save without the block is a fresh mind from the seed
 {
  const S47AlienAgenda::FTestHold AgendaOn(1,1);
  const FTestHold HiveOn(1,1);
  const int32 Seed=1986;
  Begin(Seed,S47J::FObj());
  const FMind Fresh=Live;
  for(int32 Night=1;Night<=17;++Night){Plan(Night);SimNight(A.GetData(),N,Live,Night,2);}
  Plan(18);
  const FMind Was=Live;
  const S47J::FObj Saved=Save();
  FMind Next=Was;bool Fixed[MaxActs]={};FixedOn(Seed,19,Fixed);
  SimNight(A.GetData(),N,Next,18,2);PlanNight(A.GetData(),N,Next,19,2,false,Fixed);
  Begin(Seed,Saved);
  bool B=Saved.IsValid()&&Live.Plan.Night==18&&Live.Plan.Count==Was.Plan.Count&&Live.Plan.Tactic==Was.Plan.Tactic&&Live.Plan.Mood==Was.Plan.Mood&&Live.LastTactic==Was.LastTactic;
  for(int32 K=0;K<Was.Plan.Count;++K)B&=Live.Plan.Act[K]==Was.Plan.Act[K]&&Live.Plan.Role[K]==Was.Plan.Role[K];
  for(int32 I=0;I<N;++I)B&=Live.LastShown[I]==Was.LastShown[I]&&Live.LastPlanned[I]==Was.LastPlanned[I]&&Live.Times[I]==Was.Times[I]&&Live.Trials[I]==Was.Trials[I]&&Live.Belief[I]==Was.Belief[I]&&FMath::IsNearlyEqual(Live.React[I],Was.React[I],1e-4f);
  B&=FMath::IsNearlyEqual(Live.Cautious,Was.Cautious,1e-4f)&&FMath::IsNearlyEqual(Live.Mem.AtSaro,Was.Mem.AtSaro,1e-4f)&&FMath::IsNearlyEqual(Live.Noticed,Was.Noticed,1e-4f);
  SimNight(A.GetData(),N,Live,18,2);PlanNight(A.GetData(),N,Live,19,2,false,Fixed);
  B&=Live.Plan.Count==Next.Plan.Count&&Live.Plan.Tactic==Next.Plan.Tactic;
  for(int32 K=0;K<Next.Plan.Count;++K)B&=Live.Plan.Act[K]==Next.Plan.Act[K];
  Begin(Seed,S47J::FObj());
  bool bOld=Live.Plan.Night==0&&Live.Cautious==Fresh.Cautious&&Live.Curious==Fresh.Curious&&Live.Bold==Fresh.Bold&&Live.Noticed==0;
  Begin(Seed+1,Saved);bOld&=Live.Plan.Night==0&&Live.Seed==Seed+1; // another game's block is not this game's mind
  Check(B&&bOld,TEXT("the save: the mind and tonight's plan come back as they were and the next night is planned the same; a save without the block (or another game's) is a fresh mind from the seed"));
 }
 // 10 the journal: every line is one JSON object with its kind and night; the same seed and the same outcomes give the same lines
 {
  const S47AlienAgenda::FTestHold AgendaOn(1,1);
  const FTestHold HiveOn(1,1);
  const auto Month=[&A,N](int32 Seed,TArray<FString>& Out)
  {
   FMind M;Reset(M,Seed);
   for(int32 Night=1;Night<=31;++Night)
   {
    bool Fixed[MaxActs]={};S47Hive::FixedOn(Seed,Night,Fixed);
    PlanNight(A.GetData(),N,M,Night,PhaseOfMonth(Night),FS47NightRhythm::Quiet(Seed,Night),Fixed);
    Out.Add(JournalPlan(A,M));
    const FPlan P=M.Plan;bool Shown[MaxPlan];float Score[MaxPlan];int32 Came=0;
    uint8 WasBelief[MaxPlan]={};for(int32 K=0;K<P.Count;++K)WasBelief[K]=M.Belief[P.Act[K]];
    SimNight(A.GetData(),N,M,Night,2,Shown,Score);
    for(int32 K=0;K<P.Count;++K)
    {
     if(!Shown[K]){Out.Add(JournalSkip(A,P.Act[K],Night,TEXT("not_drawn_tonight")));continue;}
     ++Came;
     Out.Add(JournalAct(A,M,P.Act[K],Night,25.5,TEXT("saro"),BoostHint));
     Out.Add(JournalOutcome(A,M,P.Act[K],Night,Score[K]<0?TEXT("unseen"):Score[K]>=.5f?TEXT("watched"):TEXT("ignored"),FMath::Max(0.f,Score[K]),1.5,Score[K]>=0));
     if(M.Belief[P.Act[K]]!=WasBelief[K])Out.Add(JournalLearn(A,M,P.Act[K],Night));
    }
    Out.Add(JournalNight(M,Night,P.Count,Came));
   }
  };
  TArray<FString> One,Two,Other;
  Month(31337,One);Month(31337,Two);Month(31338,Other);
  bool B=One.Num()>90,bKinds[5]={};int64 Bytes=0;
  for(const FString& L:One)
  {
   TSharedPtr<FJsonObject> O;
   const TSharedRef<TJsonReader<TCHAR>> R=TJsonReaderFactory<TCHAR>::Create(L);
   const bool bParsed=FJsonSerializer::Deserialize(R,O)&&O.IsValid();
   B&=bParsed&&!L.Contains(TEXT("\n"))&&L.StartsWith(TEXT("{"))&&L.EndsWith(TEXT("}"))&&L.Len()<4096;
   if(!bParsed)continue;
   const FString T=S47J::Str(O,TEXT("t"));
   B&=S47J::Int(O,TEXT("night"))>=1&&(T==TEXT("plan")||T==TEXT("emission")||T==TEXT("act")||T==TEXT("skip")||T==TEXT("outcome")||T==TEXT("learn")||T==TEXT("night"));
   if(T==TEXT("plan")){bKinds[0]=true;B&=O->HasField(TEXT("acts"))&&O->HasField(TEXT("why"))&&O->HasField(TEXT("tactic"))&&O->HasField(TEXT("mood"))&&O->HasField(TEXT("phase"));}
   else if(T==TEXT("act")){bKinds[1]=true;B&=O->HasField(TEXT("id"))&&O->HasField(TEXT("hour"))&&O->HasField(TEXT("place"))&&O->HasField(TEXT("system"));}
   else if(T==TEXT("skip")){bKinds[2]=true;B&=O->HasField(TEXT("id"))&&!S47J::Str(O,TEXT("why")).IsEmpty();}
   else if(T==TEXT("outcome")){bKinds[3]=true;B&=O->HasField(TEXT("id"))&&O->HasField(TEXT("outcome"))&&S47J::Num(O,TEXT("score"),-1)>=0&&S47J::Num(O,TEXT("score"),2)<=1;}
   else if(T==TEXT("night"))bKinds[4]=true;
   Bytes+=L.Len()+1;
  }
  B&=bKinds[0]&&bKinds[1]&&bKinds[2]&&bKinds[3]&&bKinds[4]&&Bytes<JournalMaxBytes;
  Check(B&&One==Two&&One!=Other,FString::Printf(TEXT("the journal: %d lines for a played month, each one JSON object with its kind and night (plan, act, skip, outcome, learn, night), %lld bytes (the file is capped at %lld); the same seed and the same outcomes write the same lines, another seed others"),One.Num(),Bytes,JournalMaxBytes));
 }
 // 11 a replan in the night keeps what has been shown, holds the cap, and after a taking lies low; at most MaxReplans a night
 {
  FMind M;Reset(M,2026);bool Fixed[MaxActs]={};
  for(int32 Night=1;Night<=23;++Night){PlanNight(A.GetData(),N,M,Night,PhaseOfMonth(Night),false,Fixed);SimNight(A.GetData(),N,M,Night,0);}
  PlanNight(A.GetData(),N,M,24,3,false,Fixed);
  const int32 Kept=M.Plan.Act[0];
  S47HiveCore::NoteShown(M,Kept,24);
  S47HiveCore::NoteEmission(M,0,EHCaught); // REVIEW5-20261125: its emission caught before the replan
  bool B=Replan(A.GetData(),N,M,24,3,false,Fixed,YRest);
  bool bHas=false,bHeard=false,bFresh=true;
  for(int32 K=0;K<M.Plan.Count;++K){bHas|=M.Plan.Act[K]==Kept&&M.Plan.bShown[K];B&=M.Plan.Act[K]==Kept||A[M.Plan.Act[K]].Tier==1;if(M.Plan.Act[K]==Kept)bHeard|=M.Plan.EmitHeard[K]==EHCaught;else bFresh&=M.Plan.EmitHeard[K]==EHNone;}
  B&=bHeard&&bFresh; // REVIEW5-20261125: the act that stays keeps what was heard of it, in its new slot; another act in the slot starts unheard
  B&=bHas&&M.Plan.Count>=MinPlan&&M.Plan.Tactic==TCoverTracks&&(M.Plan.Why&YRest)&&(M.Plan.Why&YReplan);
  B&=Replan(A.GetData(),N,M,24,3,false,Fixed,YPhotographed)&&!Replan(A.GetData(),N,M,24,3,false,Fixed,YPhotographed);
  for(int32 K=0;K<M.Plan.Count;++K)B&=A[M.Plan.Act[K]].Tier<=4;
  Check(B,TEXT("a replan in the night keeps what has already been shown (and what was heard of its emission), after a taking plans only the smallest things (they never take more than they need), and comes at most twice a night"));
 }
 // 12 FELT-0212 (s47.hive.PlaceMemory): the ledger, the bounded bias, the sign, and the switch off planning the same
 {
  // the bias is bounded: never past BoostMax, a danger never past DangerMax, nothing under two earlier nights or for an act not planned
  bool bBound=true;
  for(float B=.5f;B<=BoostMax+1e-4f;B+=.05f)for(int32 Nn=0;Nn<=6;++Nn)for(int32 D=0;D<2;++D)
  {
   const float P=PlaceBoost(B,D!=0,Nn);
   const float Cap=D?DangerMax:BoostMax;
   if(Nn<PlaceFromNights||B<=1.f)bBound&=P==B;
   else bBound&=P>=FMath::Min(B,Cap)-1e-6f&&P<=Cap+1e-6f;
  }
  bBound&=PlaceBoost(2.f,false,2)==2.4f&&PlaceBoost(2.f,false,1)==2.f&&PlaceBoost(1.25f,true,5)==1.25f&&PlaceBoost(.75f,false,5)==.75f&&PlaceBoost(2.6f,false,3)==BoostMax;
  Check(bBound,FString::Printf(TEXT("FELT place memory: a planned act at a place the player came back to on %d earlier nights comes %.2f times as readily, never past %.2f, a danger never past %.2f; an act not planned as it was"),PlaceFromNights,PlaceK,BoostMax,DangerMax));
  // the sign: none the first night, the first return always, by what was done there
  FPlaceMem L;L.Nights=1;L.LastNight=3;
  const uint8 Tracks=SignFor(L,5,77,TEXT("windmill"));FPlaceMem Ph=L;Ph.Photos=2;FPlaceMem Ca=Ph;Ca.Casts=1;
  bool bSign=Tracks==SignTracks&&SignFor(Ph,5,77,TEXT("windmill"))==SignStones&&SignFor(Ca,5,77,TEXT("windmill"))==SignCast&&SignFor(L,3,77,TEXT("windmill"))==SignNone&&SignFor(FPlaceMem(),5,77,TEXT("windmill"))==SignNone;
  int32 Later=0;FPlaceMem Two=L;Two.Nights=3;for(int32 Nt=5;Nt<45;++Nt)Later+=SignFor(Two,Nt,77,TEXT("windmill"))!=SignNone?1:0;
  bSign&=Later>=8&&Later<=32;
  Check(bSign,FString::Printf(TEXT("FELT place memory: back at a place on a later night a sign (tracks ringed, a stone circle where photographs were taken, the cast hole dug out); the first return always, later ones about one in two (%d of 40)"),Later));
  // the ledger's save round trip, an older save none
  TMap<FString,FPlaceMem> Ledger;FPlaceMem W;W.Nights=3;W.LastNight=9;W.Photos=2;W.Casts=1;W.SignNight=9;W.Sign=SignCast;Ledger.Add(TEXT("windmill"),W);FPlaceMem T1;T1.Nights=1;T1.LastNight=4;Ledger.Add(TEXT("land:playa"),T1);
  TMap<FString,FPlaceMem> Back;LedgerLoad(S47J::Read(S47J::Write(LedgerSave(Ledger))),Back);
  TMap<FString,FPlaceMem> None;LedgerLoad(S47J::FObj(),None);
  const FPlaceMem* Wb=Back.Find(TEXT("windmill"));const FPlaceMem* Tb=Back.Find(TEXT("land:playa"));
  Check(Back.Num()==2&&Wb&&Wb->Nights==3&&Wb->LastNight==9&&Wb->Photos==2&&Wb->Casts==1&&Wb->SignNight==9&&Wb->Sign==SignCast&&Tb&&Tb->Nights==1&&Tb->Photos==0&&None.IsEmpty(),
   TEXT("FELT place memory: the ledger (nights, last night, photographs, casts, tonight's sign) survives a Continue; an older save has none"));
  // live: visits on different nights counted once a night; the switch off: nothing kept, the same plan, every factor the core's own
  const S47AlienAgenda::FTestHold AgendaOn(1,1);
  const FTestHold HiveOn(1,1);
  const int32 WasPlace=ForcePlace;
  ForcePlace=1;
  Begin(4242,S47J::FObj());
  for(int32 Nt=3;Nt<=6;++Nt){NotePlaceHere(TEXT("windmill"),Nt);NotePlaceHere(TEXT("windmill"),Nt);}
  NotePlaceHere(FString(),6);
  const bool bCount=PlaceNightsBefore(TEXT("windmill"),6)==3&&PlaceNightsBefore(TEXT("windmill"),7)==4&&PlaceLedger(TEXT("windmill"))&&PlaceLedger(TEXT("windmill"))->Nights==4;
  const S47J::FObj WithBook=Save();
  Begin(4242,WithBook);
  const bool bKept=PlaceNightsBefore(TEXT("windmill"),7)==4&&S47J::Obj(WithBook,TEXT("places")).IsValid();
  bool bSame=true,bFeed=true;
  {
   Plan(14);
   const FPlan On=Live.Plan;
   int32 Planned=-1;for(int32 K=0;K<On.Count&&Planned<0;++K)if(A.IsValidIndex(On.Act[K])&&A[On.Act[K]].Level!=LDanger)Planned=On.Act[K];
   if(Planned>=0)
   {
    SetActPlace(14,FName(A[Planned].Id),170.,720.,TEXT("windmill"));
    const float Core=Boost(A.GetData(),N,Live,Planned,14,float(HourNow)),WithMem=EventBoost(FName(A[Planned].Id),14);
    ForcePlace=0;
    const float Without=EventBoost(FName(A[Planned].Id),14);
    bFeed=Core>1.f&&WithMem>Core&&WithMem<=BoostMax&&Without==Core&&PlaceNightsBefore(TEXT("windmill"),14)==0;
    ForcePlace=1;
   }
   Begin(4242,WithBook);ForcePlace=0;Plan(14);
   bSame=Live.Plan.Count==On.Count&&Live.Plan.Tactic==On.Tactic;for(int32 K=0;K<On.Count;++K)bSame&=Live.Plan.Act[K]==On.Act[K]&&Live.Plan.Role[K]==On.Role[K];
   Begin(4242,S47J::FObj());NotePlaceHere(TEXT("windmill"),3);NotePlaceHere(TEXT("windmill"),4);
   bSame&=PlaceLedger(TEXT("windmill"))==nullptr&&!S47J::Obj(Save(),TEXT("places")).IsValid();
  }
  ForcePlace=WasPlace;
  Check(bCount&&bKept&&bFeed&&bSame,TEXT("FELT place memory: visits counted once a night and saved; a planned act at a place visited on earlier nights is fed more (bounded); s47.hive.PlaceMemory 0: nothing kept or saved, every factor the core's, the same plan for the same seed"));
  // the echo of what it learned: from week two, at most once in three nights, nothing with the switch off
  const int32 WasEcho=ForceEcho;
  ForceEcho=1;
  Begin(4242,S47J::FObj());
  FString Word;
  NoteLearned(TEXT("photographed"),9);
  const bool bWeekOne=!TakeEcho(5,1,Word);
  const bool bFirst=TakeEcho(9,2,Word)&&Word==TEXT("photographed");
  NoteLearned(TEXT("answered"),10);
  const bool bGap=!TakeEcho(10,2,Word)&&!TakeEcho(11,2,Word)&&TakeEcho(12,2,Word)&&Word==TEXT("answered");
  ForceEcho=0;NoteLearned(TEXT("watched"),20);
  const bool bOff=!TakeEcho(20,3,Word);
  ForceEcho=WasEcho;
  Check(bWeekOne&&bFirst&&bGap&&bOff&&EchoDue(true,8,5,2)&&!EchoDue(true,7,5,2)&&!EchoDue(false,9,0,3),TEXT("FELT learn echo: what it learned comes back on the air from week two, at most once in three nights; s47.hive.LearnEcho 0: never"));
  // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow; critique 12, 13): the sign grows with the nights and the week; the hid ring
  {
   FPlaceMem One;One.Nights=1;One.LastNight=3;FPlaceMem Cast1=One;Cast1.Casts=1;
   bool bGrow=SignStage(One,5,1,77,TEXT("windmill"))==SignTracks&&SignStage(Cast1,5,1,77,TEXT("windmill"))==SignCast&&SignStage(One,5,3,77,TEXT("windmill"))==SignStones
    &&SignStage(One,5,4,77,TEXT("windmill"))==SignTruck&&SignStage(One,3,1,77,TEXT("windmill"))==SignNone&&SignStage(FPlaceMem(),5,1,77,TEXT("windmill"))==SignNone;
   int32 Shown2=0,Shown3=0;bool bLevels=true;
   for(int32 Nt=6;Nt<40;++Nt)
   {
    FPlaceMem Twice=One;Twice.Nights=2;Twice.LastNight=Nt-1;FPlaceMem Three=Twice;Three.Nights=4;
    const uint8 S2=SignStage(Twice,Nt,2,77,TEXT("windmill")),S3=SignStage(Three,Nt,2,77,TEXT("windmill"));
    bLevels&=(S2==SignNone||S2==SignStones)&&(S3==SignNone||S3==SignLine)&&S2==SignStage(Twice,Nt,2,77,TEXT("windmill"));
    Shown2+=S2!=SignNone?1:0;Shown3+=S3!=SignNone?1:0;
   }
   bGrow&=bLevels&&Shown2>=6&&Shown2<=28&&Shown3>=6&&Shown3<=28;
   // hid on the last visit: always the ring round it, whatever the roll and the week; hid on an older visit: the usual sign
   FPlaceMem Hid=One;Hid.Nights=3;Hid.LastNight=8;Hid.HidNight=8;Hid.HidX=12;Hid.HidZ=-4;FPlaceMem OldHid=Hid;OldHid.HidNight=5;
   bool bHid=true;for(int32 Nt=9;Nt<30;++Nt)bHid&=SignStage(Hid,Nt,2,77,TEXT("windmill"))==SignHid&&SignStage(OldHid,Nt,2,77,TEXT("windmill"))!=SignHid;
   Check(bGrow&&bHid,FString::Printf(TEXT("HORROR memory grows: tracks ringed (or the cast dug out), then a ring where you stood, then a line at SARO (%d and %d of 34 nights shown), week four a ring round the truck; back after hiding, always a ring round the hiding spot"),Shown2,Shown3));
   // live: NoteHid with no game does nothing; the hiding spot is kept at the place the player is at, saved, and read back; an older save none
   const int32 WasPlace2=ForcePlace,WasGrow=ForceGrow;
   ForcePlace=1;ForceGrow=1;
   Begin(4242,S47J::FObj());
   NoteHid(nullptr,10.,20.);
   NotePlaceHere(TEXT("windmill"),3);
   const bool bNoGame=PlaceLedger(TEXT("windmill"))&&PlaceLedger(TEXT("windmill"))->HidNight==0;
   const bool bHidNow=HidAt(3,14.5,-6.25)&&PlaceLedger(TEXT("windmill"))->HidNight==3;
   const S47J::FObj WithHid=Save();
   Begin(4242,WithHid);
   const FPlaceMem* HidBack=PlaceLedger(TEXT("windmill"));
   const bool bKeptHid=HidBack&&HidBack->HidNight==3&&FMath::IsNearlyEqual(HidBack->HidX,14.5)&&FMath::IsNearlyEqual(HidBack->HidZ,-6.25)&&PlaceSign(TEXT("windmill"),4)==SignHid;
   FPlaceMem Plain;Plain.Nights=1;Plain.LastNight=2;TMap<FString,FPlaceMem> PlainBook;PlainBook.Add(TEXT("x"),Plain);
   const S47J::FObj PlainSaved=LedgerSave(PlainBook);
   bool bOlder=!S47J::Obj(PlainSaved,TEXT("x"))->HasField(TEXT("hn"));
   TMap<FString,FPlaceMem> PlainBack;LedgerLoad(PlainSaved,PlainBack);bOlder&=PlainBack.Contains(TEXT("x"))&&PlainBack[TEXT("x")].HidNight==0;
   // the switch off: the sign as SignFor gives it, never a hid ring
   Begin(4242,WithHid);ForceGrow=0;
   const FPlaceMem* Off=PlaceLedger(TEXT("windmill"));
   bool bOffSign=Off&&PlaceSign(TEXT("windmill"),4)==SignFor(*Off,4,LiveGameSeed,TEXT("windmill"))&&PlaceSign(TEXT("windmill"),4)!=SignHid&&!MemoryGrowOn();
   // (review) a grown sign decided tonight and saved, loaded with the switch off: the old kind; and no hiding spot is kept when off
   ForceGrow=1;Begin(4242,WithHid);const uint8 Grown=PlaceSign(TEXT("windmill"),4);const S47J::FObj GrownSave=Save();
   ForceGrow=0;Begin(4242,GrownSave);
   bOffSign&=Grown==SignHid&&PlaceSign(TEXT("windmill"),4)<=SignCast;
   NotePlaceHere(TEXT("windmill"),5);bOffSign&=!HidAt(5,1.,1.);
   ForcePlace=WasPlace2;ForceGrow=WasGrow;
   Check(bNoGame&&bHidNow&&bKeptHid&&bOlder&&bOffSign,TEXT("HORROR NoteHid: the hiding spot is kept at the place (saved \"hn\", optional; an older save has none) and the next night's sign is the ring round it; s47.hive.MemoryGrow 0: the sign as before"));
   // N-70 (s47.hive.SurveyCopy): their own measured pattern is the first sign on a later night, from night 8, once a place; none without it
   {
    FPlaceMem Walked;Walked.Nights=1;Walked.LastNight=9;Walked.WalkNight=9;
    FPlaceMem Used=Walked;Used.bWalkUsed=true;FPlaceMem HidToo=Walked;HidToo.HidNight=9;FPlaceMem Early=Walked;Early.LastNight=6;Early.WalkNight=6;
    bool bSvFirst=true;for(int32 Nt=10;Nt<31;++Nt)bSvFirst&=SignStage(Walked,Nt,2,77,TEXT("windmill"))==SignSurvey&&SignStage(HidToo,Nt,2,77,TEXT("windmill"))==SignSurvey&&SignStage(Used,Nt,2,77,TEXT("windmill"))!=SignSurvey;
    const bool bSvTime=SignStage(Early,7,1,77,TEXT("windmill"))!=SignSurvey&&SignStage(Early,8,1,77,TEXT("windmill"))==SignSurvey&&SignStage(Walked,9,2,77,TEXT("windmill"))==SignNone&&SignStage(One,10,2,77,TEXT("windmill"))!=SignSurvey&&SignStage(FPlaceMem(),10,2,77,TEXT("windmill"))==SignNone;
    // live: the walk is noted at the place of the ledger, the sign decided on the later night, once; saved and read back (a Continue); 0: as before
    const int32 WasPlace3=ForcePlace,WasGrow3=ForceGrow,WasSurvey=ForceSurvey;
    ForcePlace=1;ForceGrow=1;ForceSurvey=1;
    Begin(4242,S47J::FObj());
    NoteSurveyWalk(TEXT("windmill"),9); // not a place of the ledger yet: nothing
    const bool bSvNone=!PlaceLedger(TEXT("windmill"));
    NotePlaceHere(TEXT("windmill"),9);NoteSurveyWalk(TEXT("windmill"),9);
    const bool bSvNoted=PlaceLedger(TEXT("windmill"))&&PlaceLedger(TEXT("windmill"))->WalkNight==9;
    NotePlaceHere(TEXT("windmill"),10);
    const bool bSvTonight=PlaceSign(TEXT("windmill"),10)==SignSurvey&&ThemeFree(10,TEXT("windmill"))&&ThemeFree(10,TEXT("farm"));
    const S47J::FObj Mid=Save();
    Begin(4242,Mid); // a Continue the same night
    const bool bSvContinue=PlaceSign(TEXT("windmill"),10)==SignSurvey&&PlaceLedger(TEXT("windmill"))->WalkNight==9&&!PlaceLedger(TEXT("windmill"))->bWalkUsed;
    NoteSurveySeen(TEXT("windmill"),10);
    const bool bSvSlot=!ThemeFree(10,TEXT("farm"))&&ThemeFree(10,TEXT("windmill"))&&ThemeFree(11,TEXT("farm"))&&PlaceSign(TEXT("windmill"),10)==SignSurvey;
    const S47J::FObj After=Save();
    Begin(4242,After);
    const bool bSvKept=PlaceLedger(TEXT("windmill"))->bWalkUsed&&!ThemeFree(10,TEXT("farm"))&&PlaceSign(TEXT("windmill"),10)==SignSurvey;
    NotePlaceHere(TEXT("windmill"),11);NoteSurveyWalk(TEXT("windmill"),11);
    const bool bSvOnce=PlaceSign(TEXT("windmill"),11)!=SignSurvey&&PlaceSign(TEXT("windmill"),12)!=SignSurvey; // answered: never again
    // another place the same night: the slot is taken, the old sign
    Begin(4242,S47J::FObj());
    NotePlaceHere(TEXT("windmill"),9);NoteSurveyWalk(TEXT("windmill"),9);NotePlaceHere(TEXT("farm"),9);NoteSurveyWalk(TEXT("farm"),9);
    NoteSurveySeen(TEXT("farm"),12);
    NotePlaceHere(TEXT("windmill"),12);
    const bool bSvOneNight=PlaceSign(TEXT("windmill"),12)!=SignSurvey;
    // the switch at 0: nothing noted, never the sign, a saved sign is decided again the old way
    Begin(4242,Mid);ForceSurvey=0;
    const bool bSvOff=!SurveyCopyOn()&&PlaceSign(TEXT("windmill"),10)!=SignSurvey;
    Begin(4242,S47J::FObj());NotePlaceHere(TEXT("windmill"),9);NoteSurveyWalk(TEXT("windmill"),9);
    const bool bSvOffNote=PlaceLedger(TEXT("windmill"))->WalkNight==0;
    ForcePlace=WasPlace3;ForceGrow=WasGrow3;ForceSurvey=WasSurvey;
    // an older save has none of it, and the ledger round trip keeps the walk and its answer
    FPlaceMem Rt=Walked;Rt.bWalkUsed=true;TMap<FString,FPlaceMem> RtBook;RtBook.Add(TEXT("x"),Rt);RtBook.Add(TEXT("y"),Walked);
    TMap<FString,FPlaceMem> RtBack;LedgerLoad(S47J::Read(S47J::Write(LedgerSave(RtBook))),RtBack);
    const bool bSvRound=RtBack.Contains(TEXT("x"))&&RtBack[TEXT("x")].WalkNight==9&&RtBack[TEXT("x")].bWalkUsed&&RtBack[TEXT("y")].WalkNight==9&&!RtBack[TEXT("y")].bWalkUsed&&!LedgerSave(TMap<FString,FPlaceMem>{{TEXT("z"),One}})->GetObjectField(TEXT("z"))->HasField(TEXT("wn"));
    Check(bSvFirst&&bSvTime,TEXT("N-70 a survey walked here is the first sign on a later night, ahead of the hiding ring and the roll, from night 8, once; nothing without a survey"));
    Check(bSvNone&&bSvNoted&&bSvTonight&&bSvContinue&&bSvSlot&&bSvKept&&bSvOnce&&bSvOneNight,TEXT("N-70 the walk is noted at a ledger place, the sign decided on the later night survives a Continue, answered once a place, and a second place the same night keeps the old sign"));
    Check(bSvOff&&bSvOffNote&&bSvRound,TEXT("N-70 s47.hive.SurveyCopy 0: nothing noted and never the survey sign; the ledger keeps the walk and its answer across a save (optional keys)"));
    // N-81 (s47.hive.SaroSurvey): the pure rule, the walk moved to the door, the state over a save, the switch at 0
    {
     bool bRule=SaroSurveyDue(23,0,false,21,1.5,22.5)&&SaroSurveyDue(22,0,false,20,1.,22.)&&SaroSurveyDue(28,0,false,60,5,30.);
     bRule&=!SaroSurveyDue(21,0,false,60,5,23.)&&!SaroSurveyDue(29,0,false,60,5,23.)&&!SaroSurveyDue(15,0,false,60,5,23.); // not before night 22, and only in week 4
     bRule&=!SaroSurveyDue(23,0,false,19.9,1.5,22.5)&&!SaroSurveyDue(23,0,false,21,.9,22.5)&&!SaroSurveyDue(23,0,false,21,1.5,21.9)&&!SaroSurveyDue(23,0,false,NAN,1.5,22.5);
     bRule&=!SaroSurveyDue(23,0,true,21,1.5,22.5)&&!SaroSurveyDue(24,4,false,60,5,23.)&&SaroSurveyDue(24,3,false,60,5,23.); // not a taken night, once in week 4
     const TArray<FVector2D> Walk={FVector2D(10.2,-3.1),FVector2D(13.3,-3.),FVector2D(16.4,-2.5),FVector2D(19.5,-.9)};
     const TArray<FVector2D> At=PlaceWalkAt(Walk,FVector2D(-5.,7.));
     bool bMoved=At.Num()==4&&FMath::IsNearlyEqual(At[0].X,-5.,1e-9)&&FMath::IsNearlyEqual(At[0].Y,7.,1e-9)&&PlaceWalkAt(TArray<FVector2D>(),FVector2D(0,0)).IsEmpty();
     for(int32 I=1;bMoved&&I<4;++I)bMoved&=FMath::Abs(FVector2D::Distance(At[I],At[I-1])-FVector2D::Distance(Walk[I],Walk[I-1]))<=.15;
     const int32 WasSaro=ForceSaro,WasPlace4=ForcePlace,WasGrow4=ForceGrow,WasSv4=ForceSurvey;
     ForcePlace=1;ForceGrow=1;ForceSurvey=1;ForceSaro=1;
     Begin(4242,S47J::FObj());
     const bool bOnLive=SaroSurveyOn()&&SaroSurveyNow().Night==0&&SaroSurveyFree(23);
     LaySaroSurvey(23,23*86400.+82000.,At);
     const bool bLaid=SaroSurveyNow().Night==23&&SaroSurveyNow().Week==4&&SaroSurveyNow().Pts.Num()==4&&!SaroSurveyNow().bSeen&&!ThemeFree(23,TEXT("other"))&&ThemeFree(24,TEXT("other"));
     NoteSaroSurveySeen();
     Begin(4242,Save()); // a Continue
     const FSaroSurvey& SaBack=SaroSurveyNow();
     const bool bSaKept=SaBack.Night==23&&SaBack.Week==4&&SaBack.bSeen&&SaBack.Pts.Num()==4&&FMath::IsNearlyEqual(SaBack.Pts[3].X,At[3].X,1e-6)&&FMath::IsNearlyEqual(SaBack.Pts[3].Y,At[3].Y,1e-6)&&!ThemeFree(23,TEXT("other"));
     ClearSaroSurvey();
     const bool bGone=SaroSurveyNow().Night==0&&SaroSurveyNow().Week==4; // (taken away: the week stays, so not again)
     Begin(4242,Save());const bool bGoneKept=SaroSurveyNow().Night==0&&SaroSurveyNow().Week==4;
     ForceSaro=0;Begin(4242,S47J::FObj());
     const bool bSaOff=!SaroSurveyOn();LaySaroSurvey(23,1.,At);
     const bool bSaOffNone=SaroSurveyNow().Night==0&&(!Save().IsValid()||!Save()->HasField(TEXT("saroSv")));
     ForceSaro=WasSaro;ForcePlace=WasPlace4;ForceGrow=WasGrow4;ForceSurvey=WasSv4;
     Check(bRule,TEXT("N-81 SaroSurveyDue: from night 22, once in week 4, never under 20 min or 1 mile away, before 22:00 or on a taken night"));
     Check(bMoved&&bOnLive&&bLaid,TEXT("N-81 PlaceWalkAt keeps the steps between the points (within 0.15 m) with the first at the door; laying it takes the night's theme slot"));
     Check(bSaKept&&bGone&&bGoneKept&&bSaOff&&bSaOffNone,TEXT("N-81 the stones' state survives a Continue (night, week, seen, points) and the taking away; s47.hive.SaroSurvey 0: nothing laid, nothing saved"));
    }
   }
   // the echo: taped about half the nights the player has a cassette, never without one
   int32 Taped=0;bool bNoTape=true;for(int32 Nt=1;Nt<=40;++Nt){Taped+=EchoTaped(true,77,Nt)?1:0;bNoTape&=!EchoTaped(false,77,Nt);}
   Check(bNoTape&&Taped>=10&&Taped<=30,FString::Printf(TEXT("HORROR echo: taped (the player's own cassette on the monitor) on %d of 40 nights with a cassette, never without"),Taped));
  }
 }
 return OK;
}
