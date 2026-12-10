#include "S47Aftermath.h"
#include "S47AlienAgenda.h"
#include "S47Taken.h"
#include "S47Audio.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47HiveAuthor.h"
#include "S47Happenings.h"
#include "S47Taken.h"
#include "S47Herd.h"
#include "S47Main.h"
#include "S47Story.h"
#include "S47TownLayer.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47EventPlaces.h"
#include "S47Feedback.h"
#include "S47FreeformCases.h"
#include "S47GameStyle.h"
#include "S47Hive.h"
#include "S47Dread30.h"
#include "S47Gaze.h"
#include "S47Nosebleed.h"
#include "S47Cryptid.h"
#include "S47Sideband.h"
#include "S47DreadBlink.h"
#include "S47FarmSite.h"
#include "S47TakenWake.h"
#include "S47Tape.h"
#include "S47Thoughts.h"
#include "S47Body.h"
#include "S47Fatigue.h"
#include "S47Gaze.h"
#include "S47OpenLand.h"
#include "HAL/PlatformTime.h"
#include "S47TakenGlimpse.h"
#include "S47TakenPrint.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "UObject/GarbageCollection.h"

namespace
{
 constexpr double AftermathDay=86400;
 constexpr double CowOutOfSight=90; // metres from the middle of the pasture: nothing changes where it could be watched
 constexpr double CowCloseEnough=40;
 // DREAD-HOLE-20261202 (S47Aftermath.h)
 TAutoConsoleVariable<int32> CVarS47QuietGap(TEXT("s47.dread.QuietGap"),1,TEXT("DREAD-HOLE-20261202: from the second taking on the waking says only where you come to; the gap is written (and paid as a field record) only when two clocks are set side by side: the OPS clock at log-on, the gap's cassette played back, a frame dated inside it developed. Once in week 3 a gap is exactly 47 minutes. 0 = the clock and the note at every waking, as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47GapTape(TEXT("s47.dread.GapTape"),1,TEXT("DREAD-HOLE-20261202: a recorder running when you are taken keeps the hole: wind, the night stopping, a call, a held tone, slow breathing, footsteps where you stood still; from week 4, once the mind has learned you tape everything, nothing at all. Played back, a record. 0 = as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarS47AheadNote(TEXT("s47.dread.AheadNote"),1,TEXT("DREAD-HOLE-20261202: after the first taking, once a week from week 2, a line in your own notes dated tomorrow names a place and a minute of tonight's planned act; being there at that minute is a paid same-minute record. 0 = none."),ECVF_Default);
 // DREAD-QUIET-20261202 (S47Aftermath.h)
 TAutoConsoleVariable<int32> CVarS47NearGap(TEXT("s47.dread.NearGap"),1,TEXT("DREAD-QUIET-20261202 (horror critique 2, 7): from week 3, after 22:00, a hunt the player got away from may leave two to four minutes missing: the clock jumps, the OPS clock stands at the minute they got clear until logged on, and the gap is written only when measured as the quiet gap is. Drawn through s47.dread.Ledger, twice a game at most. 0 = none."),ECVF_Default);
 // N-83 (S47Aftermath.h)
 TAutoConsoleVariable<int32> CVarS47PlaceGap(TEXT("s47.dread.PlaceGap"),1,TEXT("N-83: the place keeps minutes: the three nights after a taking, from 22:00, back within 120 m of where you were taken the clock jumps three to six minutes with no fade and no word; the OPS clock stands at the minute you came back until logged on, and the gap is written (never paid) only when measured. Twice a taking, once a night, through s47.dread.Ledger. 0 = none."),ECVF_Default);
 // N-87 (S47Aftermath.h)
 TAutoConsoleVariable<int32> CVarS47WatchSlow(TEXT("s47.body.WatchSlow"),1,TEXT("N-87: from 18:00 of the night after a taking, for two nights, the watch on the screen loses 3 minutes an hour (12 at most, never showing :47); the real clock, the OPS clock, the printer and the radio stay right. Six seconds at OPS sets it, with one line. 0 = the watch shows the real clock."),ECVF_Default);
 FString DreadHm(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),AftermathDay));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 FString DreadCapital(FString S){S.TrimStartAndEndInline();if(!S.IsEmpty())S[0]=FChar::ToUpper(S[0]);return S;}
}

bool FS47Aftermath::WatchSlowOn(){return CVarS47WatchSlow.GetValueOnAnyThread()!=0;}
bool FS47Aftermath::QuietGapOn(){return CVarS47QuietGap.GetValueOnAnyThread()!=0;}
bool FS47Aftermath::GapTapeOn(){return CVarS47GapTape.GetValueOnAnyThread()!=0;}
bool FS47Aftermath::AheadNoteOn(){return CVarS47AheadNote.GetValueOnAnyThread()!=0;}
bool FS47Aftermath::QuietFind(const FString& Id){return S47Dread30::QuietTrace(Id)||Id.StartsWith(TEXT("ufo_close_"));} // UFO-CLOSE-20261203: the craft's quiet marks (S47UfoClose)
bool FS47Aftermath::NearGapOn(){return CVarS47NearGap.GetValueOnAnyThread()!=0;}
bool FS47Aftermath::PlaceGapOn(){return CVarS47PlaceGap.GetValueOnAnyThread()!=0;}
bool FS47Aftermath::PlaceGapDue(bool bOn,int32 Night,int32 TakenOn,double NightHour,double DistM,int32 Had,bool bOtherHeld,bool bHadTonight,bool bSaroCore)
{
 return bOn&&TakenOn>0&&Night>TakenOn&&Night<=TakenOn+PlaceNights&&NightHour>=NearGapFromHour&&NightHour<30.&&DistM>=0&&DistM<=PlaceGapM
  &&Had<PlaceGapMost&&!bHadTonight&&!bOtherHeld&&!bSaroCore;
}
double FS47Aftermath::PlaceGapMinutes(int32 Seed,int32 Night)
{
 const uint32 H=HashCombine(GetTypeHash(Seed),GetTypeHash(Night*6151+0x5083));
 return 3.+3.*double(H%1000u)/999.;
}
FString FS47Aftermath::PlaceLine(const FString& Place,double Wake,double Shown)
{
 const FString Near=NearLine(Wake,Shown);
 return Place.TrimStartAndEnd().IsEmpty()?Near:DreadCapital(Place)+TEXT(". ")+Near;
}
bool FS47Aftermath::NearGapDue(bool bOn,int32 Night,double NightHour,int32 Had,bool bClockStuck)
{
 return bOn&&S47TakenWake::WeekOf(Night)>=3&&NightHour>=NearGapFromHour&&NightHour<30.&&Had<NearGapMost&&!bClockStuck;
}
double FS47Aftermath::NearGapMinutes(int32 Seed,int32 Night)
{
 const uint32 H=HashCombine(GetTypeHash(Seed),GetTypeHash(Night*7919+0x4e47));
 return 2.+2.*double(H%1000u)/999.;
}
FString FS47Aftermath::NearLine(double Wake,double Shown)
{
 return FString::Printf(TEXT("The OPS clock stood at %s when I logged on: the minute I got clear out there. My watch said %s the next time I looked at it. %d minutes between them."),*DreadHm(Shown),*DreadHm(Wake),GapMinutes(Shown,Wake));
}

FString FS47Aftermath::NoteFor(int32 Kind,double SafeClock,float InRoll,const TArray<FString>& Have)
{
 if((Kind!=1&&Kind!=2)||InRoll>=NoteChance)return FString();
 // In the player's own hand, and each one tidies away something their field record says cannot be explained.
 TArray<FString> Pool;
 if(Kind==1)Pool={TEXT("Fell on the way back. Nothing broken."),TEXT("Walked it off. Did not need the truck."),TEXT("Stay off the soft ground.")};
 else
 {
  const int32 S=int32(FMath::Fmod(FMath::Max(0.,SafeClock),AftermathDay));
  Pool={FString::Printf(TEXT("Back at SARO by %02d:%02d. Nothing to report."),S/3600,(S/60)%60),TEXT("Tied them myself."),TEXT("Parked it straight this time.")};
 }
 Pool.RemoveAll([&Have](const FString& Text){return Have.Contains(Text);});
 if(Pool.IsEmpty())return FString();
 return Pool[FMath::Clamp(int32(InRoll/NoteChance*Pool.Num()),0,Pool.Num()-1)];
}

double FS47Aftermath::NextMorning(double Clock)
{
 const double Start=FMath::FloorToDouble(Clock/AftermathDay)*AftermathDay,Time=Clock-Start;
 return Time<6*3600?Start+6*3600:Time<12*3600?Clock:Start+AftermathDay+6*3600;
}

float FS47Aftermath::Roll(float Test) const
{
 if(Test>=0)return Test;
 return M&&M->Flow&&!M->Flow->bDevRun?FMath::FRand():1.f;
}

FString FS47Aftermath::CowFindingId() const{return FString::Printf(TEXT("farm_cow_%d_visit"),int32(CowFrom/AftermathDay));}

void FS47Aftermath::Begin(const S47J::FObj& Saved)
{
 Line.Empty();LogOn=0;
 PcAt=Saved.IsValid()?S47J::Num(Saved,TEXT("pcAt"),-1):-1;PcUntil=S47J::Num(Saved,TEXT("pcUntil"));
 if(!FMath::IsFinite(PcAt)||!FMath::IsFinite(PcUntil)||PcAt<0||PcUntil<=PcAt)PcAt=-1;
 CowFrom=S47J::Num(Saved,TEXT("cowFrom"));CowUntil=S47J::Num(Saved,TEXT("cowUntil"));
 if(!FMath::IsFinite(CowFrom)||!FMath::IsFinite(CowUntil)||CowFrom<=0||CowUntil<=CowFrom)CowFrom=CowUntil=0;
 bCowOut=CowFrom>0&&S47J::Bool(Saved,TEXT("cowOut"));bCowNoted=S47J::Bool(Saved,TEXT("cowNoted"));
 Cows=FMath::Max(0,S47J::Int(Saved,TEXT("cows")));
 // LOOP-R4C: the take's echo the next night, and the night of the last take (both absent in older saves: nothing comes back)
 EchoAt=S47J::Num(Saved,TEXT("echoAt"),-1);EchoSafe=S47J::Num(Saved,TEXT("echoSafe"));LastTaken=S47J::Num(Saved,TEXT("lastTaken"));EchoTry=0;
 if(!FMath::IsFinite(EchoAt)||EchoAt<=0||!FMath::IsFinite(EchoSafe)||EchoSafe<=0)EchoAt=-1,EchoSafe=0;
 if(!FMath::IsFinite(LastTaken)||LastTaken<0)LastTaken=0;
 // DREAD-HOLE-20261202: the gaps kept, the week-three 47 and the note ahead (all absent in an older save: none of them)
 GapList.Reset();
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("gaps")))
 {
  const TSharedPtr<FJsonObject>* G=nullptr;
  if(!V.IsValid()||!V->TryGetObject(G)||!G||!G->IsValid())continue;
  FGap X;X.Safe=S47J::Num(*G,TEXT("safe"));X.Wake=S47J::Num(*G,TEXT("wake"));
  if(!FMath::IsFinite(X.Safe)||!FMath::IsFinite(X.Wake)||X.Safe<0||X.Wake<=X.Safe)continue;
  X.Place=S47J::Str(*G,TEXT("place")).Left(80);X.Record=S47J::Str(*G,TEXT("record")).Left(64);
  X.TapeN=FMath::Max(0,S47J::Int(*G,TEXT("tape")));X.bErased=S47J::Bool(*G,TEXT("erased"));X.bMeasured=S47J::Bool(*G,TEXT("measured"));X.bTapeFiled=S47J::Bool(*G,TEXT("tapeFiled"));
  X.bNear=S47J::Bool(*G,TEXT("near")); // DREAD-QUIET-20261202 (optional)
  X.bPlace=X.bNear&&S47J::Bool(*G,TEXT("atPlace")); // N-83 (optional)
  GapList.Add(X);if(GapList.Num()>=MostGaps)break;
 }
 bExact47=S47J::Bool(Saved,TEXT("exact47"));
 NearGaps=FMath::Clamp(S47J::Int(Saved,TEXT("nearGaps")),0,NearGapMost);bNearArmedWas=false; // DREAD-QUIET-20261202 (optional)
 Blinks=FMath::Clamp(S47J::Int(Saved,TEXT("blinks")),0,FS47DreadBlink::Most); // BLACK-MOMENT-20261204 (optional)
 WatchSetAt=FMath::Max(0.,S47J::Num(Saved,TEXT("watchSet")));WatchSit=0; // N-87 (optional)
 WatchHeld=FMath::Clamp(S47J::Int(Saved,TEXT("watchHeld")),0,WatchMost); // N-91 (optional)
 RingNight=FMath::Max(0,S47J::Int(Saved,TEXT("ringNight")));RingN=FMath::Clamp(S47J::Int(Saved,TEXT("ringN")),0,S47TakenWake::RingBackMost);RingQuiet=RingCool=0; // N-63 (optional)
 // N-83 (s47.dread.PlaceGap): the last taking's place (absent in an older save: no place, nothing comes)
 bHasPlace=false;TakenRoadX=TakenRoadZ=0;TakenWords.Empty();TakenPlaceNight=PlaceGaps=PlaceGapNight=0;PlaceTry=0;RingWas=-1;bPlaceDeferred=false;
 if(const S47J::FObj P=S47J::Obj(Saved,TEXT("takenAt")))
 {
  TakenRoadX=S47J::Num(P,TEXT("x"));TakenRoadZ=S47J::Num(P,TEXT("z"));TakenPlaceNight=S47J::Int(P,TEXT("night"));
  bHasPlace=FMath::IsFinite(TakenRoadX)&&FMath::IsFinite(TakenRoadZ)&&TakenPlaceNight>0&&TakenPlaceNight==TakenOn();
  if(bHasPlace)
  {
   TakenWords=S47J::Str(P,TEXT("place")).Left(80);
   PlaceGaps=FMath::Clamp(S47J::Int(P,TEXT("n")),0,PlaceGapMost);PlaceGapNight=FMath::Max(0,S47J::Int(P,TEXT("last")));
   bPlaceDeferred=S47J::Bool(P,TEXT("wait")); // N-91 (optional)
  }
  else{TakenRoadX=TakenRoadZ=0;TakenPlaceNight=0;}
 }
 if(!Blink.IsValid())Blink=MakeShared<FS47DreadBlink>(M);
 Ahead=FAhead();AheadTry=0;AheadWeek=FMath::Max(0,S47J::Int(Saved,TEXT("aheadWeek")));
 if(const S47J::FObj A=S47J::Obj(Saved,TEXT("ahead")))
 {
  Ahead.Night=FMath::Max(0,S47J::Int(A,TEXT("night")));Ahead.Act=S47J::Num(A,TEXT("act"));Ahead.PlaceId=S47J::Str(A,TEXT("place")).Left(64);Ahead.Title=S47J::Str(A,TEXT("title")).Left(80);
  if(Ahead.Night<=0||!FMath::IsFinite(Ahead.Act)||Ahead.Act<=0||Ahead.PlaceId.IsEmpty())Ahead=FAhead();
 }
 // N-62 HANDS-REMEMBER-20261205 (all absent in an older save: steady hands)
 NearShakeAt=FMath::Max(0.,S47J::Num(Saved,TEXT("nearShake")));CoffeeUntil=FMath::Max(0.,S47J::Num(Saved,TEXT("coffeeUntil")));SleptAt=FMath::Max(0.,S47J::Num(Saved,TEXT("sleptAt")));
 if(!FMath::IsFinite(NearShakeAt))NearShakeAt=0;
 if(!FMath::IsFinite(CoffeeUntil))CoffeeUntil=0;
 if(!FMath::IsFinite(SleptAt))SleptAt=0;
 // an older save's taking (no sleptAt written beside it): the hands count as slept since, so no shake comes back from before N-62
 bLegacyHands=LastTaken>0&&!(Saved.IsValid()&&Saved->HasField(TEXT("sleptAt")));
 if(bLegacyHands)SleptAt=LastTaken+1.;
 LastAwake=LastCups=-1;GazeSeenTo=GazeLoadAt=FPlatformTime::Seconds();ShakeWhy.Empty();S47Body::SetShake(0);
 // (a gaze watch opened before this load is not this game's meeting: StepBody asks its BeganAt against GazeLoadAt)
 // Only a lift that goes with a cow still planned: a lift under way without her plan is nothing.
 Lift.Begin(CowFrom>0&&!bCowOut?S47J::Obj(Saved,TEXT("lift")):S47J::FObj());
}

void FS47Aftermath::Stop()
{
 // Story's cattle stand where Story left them. Not while the owner or the scene is going away.
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->TownLayer.Get());
 if(bLive)for(const auto& H:M->TownLayer->Herds)if(H)H->SetAway(-1);
 Lift.Stop();
 if(Blink.IsValid())Blink->Stop(); // BLACK-MOMENT-20261204
 S47Body::SetShake(0); // N-62
}

S47J::FObj FS47Aftermath::Save() const
{
 const auto O=S47J::New();
 if(PcAt>=0){S47J::Set(O,TEXT("pcAt"),PcAt);S47J::Set(O,TEXT("pcUntil"),PcUntil);}
 if(CowFrom>0){S47J::Set(O,TEXT("cowFrom"),CowFrom);S47J::Set(O,TEXT("cowUntil"),CowUntil);if(bCowOut)S47J::Set(O,TEXT("cowOut"),true);if(bCowNoted)S47J::Set(O,TEXT("cowNoted"),true);}
 if(Cows>0)S47J::Set(O,TEXT("cows"),Cows);
 if(EchoAt>0){S47J::Set(O,TEXT("echoAt"),EchoAt);S47J::Set(O,TEXT("echoSafe"),EchoSafe);}
 if(LastTaken>0)S47J::Set(O,TEXT("lastTaken"),LastTaken);
 // DREAD-HOLE-20261202 (optional fields: a game without them saves as before)
 if(!GapList.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> A;
  for(const FGap& G:GapList)
  {
   const auto X=S47J::New();S47J::Set(X,TEXT("safe"),G.Safe);S47J::Set(X,TEXT("wake"),G.Wake);S47J::Set(X,TEXT("place"),G.Place);S47J::Set(X,TEXT("record"),G.Record);
   if(G.TapeN>0)S47J::Set(X,TEXT("tape"),G.TapeN);
   if(G.bErased)S47J::Set(X,TEXT("erased"),true);
   if(G.bMeasured)S47J::Set(X,TEXT("measured"),true);
   if(G.bTapeFiled)S47J::Set(X,TEXT("tapeFiled"),true);
   if(G.bNear)S47J::Set(X,TEXT("near"),true);
   if(G.bPlace)S47J::Set(X,TEXT("atPlace"),true); // N-83
   A.Add(MakeShared<FJsonValueObject>(X));
  }
  O->SetArrayField(TEXT("gaps"),A);
 }
 if(bExact47)S47J::Set(O,TEXT("exact47"),true);
 if(NearGaps>0)S47J::Set(O,TEXT("nearGaps"),NearGaps);
 if(Blinks>0)S47J::Set(O,TEXT("blinks"),Blinks); // BLACK-MOMENT-20261204
 if(bHasPlace) // N-83
 {
  const auto P=S47J::New();S47J::Set(P,TEXT("x"),TakenRoadX);S47J::Set(P,TEXT("z"),TakenRoadZ);S47J::Set(P,TEXT("night"),TakenPlaceNight);S47J::Set(P,TEXT("place"),TakenWords);
  if(PlaceGaps>0){S47J::Set(P,TEXT("n"),PlaceGaps);S47J::Set(P,TEXT("last"),PlaceGapNight);}
  if(bPlaceDeferred)S47J::Set(P,TEXT("wait"),true); // N-91
  S47J::Set(O,TEXT("takenAt"),P);
 }
 if(WatchSetAt>0)S47J::Set(O,TEXT("watchSet"),WatchSetAt); // N-87
 if(WatchHeld>0)S47J::Set(O,TEXT("watchHeld"),WatchHeld); // N-91
 if(NearShakeAt>0)S47J::Set(O,TEXT("nearShake"),NearShakeAt); // N-62 HANDS-REMEMBER-20261205
 if(CoffeeUntil>0)S47J::Set(O,TEXT("coffeeUntil"),CoffeeUntil);
 // (written beside a taking even as 0, so a load tells a new save from one made before N-62; an older save's stays as it came)
 if(!bLegacyHands&&(SleptAt>0||LastTaken>0))S47J::Set(O,TEXT("sleptAt"),SleptAt);
 if(RingNight>0&&RingN>0){S47J::Set(O,TEXT("ringNight"),RingNight);S47J::Set(O,TEXT("ringN"),RingN);} // N-63
 if(AheadWeek>0)S47J::Set(O,TEXT("aheadWeek"),AheadWeek);
 if(Ahead.Night>0){const auto A=S47J::New();S47J::Set(A,TEXT("night"),Ahead.Night);S47J::Set(A,TEXT("act"),Ahead.Act);S47J::Set(A,TEXT("place"),Ahead.PlaceId);S47J::Set(A,TEXT("title"),Ahead.Title);S47J::Set(O,TEXT("ahead"),A);}
 {const auto L=Lift.Save();if(L->Values.Num()>0)S47J::Set(O,TEXT("lift"),L);}
 return O;
}

void FS47Aftermath::AfterTaken(int32 Kind,double SafeClock)
{
 bHasPlace=false;TakenWords.Empty();TakenPlaceNight=PlaceGaps=PlaceGapNight=0; // N-83: a new taking forgets the last one's place (S47Taken notes its own)
 if(!M||!M->Freeform||!FMath::IsFinite(SafeClock))return;
 WatchSetAt=WatchSit=0;WatchPending=0; // N-87: a new taking starts the watch afresh
 PcAt=FMath::Max(0.,SafeClock);PcUntil=M->Freeform->Clock()+PcDays*AftermathDay;LogOn=0;
 // LOOP-R4C: the next night at the same minute (EchoClock)
 LastTaken=FMath::Max(0.,SafeClock);EchoSafe=LastTaken;bLegacyHands=false;EchoAt=EchoClock(SafeClock);EchoTry=0; // (N-62: bLegacyHands, a new taking is this build's)
 if(!S47AlienAgenda::IsCryptid(ES47Taker(Kind)))S47AlienAgenda::Answer(M->Freeform->Clock(),true); // ALIEN-AGENDA-20261124: the light answers the crew's taking (S47SkyVisitors); AGENDA-CARDS-20261125: always her night
 if(EchoAt>0)UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the take comes back at clock %.0f"),EchoAt);
 Line.Empty();
 if(!M->Story)return;
 Line=NoteFor(Kind,SafeClock,Roll(TestNote),M->Story->Notes());
 // Past Note on purpose: no slip on the HUD. It is simply there the next time they read back.
 if(!Line.IsEmpty()){M->Story->NotesMutable().Add(Line);UE_LOG(LogTemp,Display,TEXT("S47: aftermath: a line in the notes: %s"),*Line);}
}

void FS47Aftermath::AfterFarmVisit(double Clock)
{
 // One at a time, and not often in one game: if every visit cost a cow it would be a rule, not something wrong.
 if(CowFrom>0||Cows>=MaxCows||Roll(TestCow)>=CowChance)return;
 CowFrom=NextMorning(Clock);CowUntil=CowFrom+FMath::FRandRange(2.5f,4.5f)*AftermathDay;bCowOut=bCowNoted=false;++Cows;
 UE_LOG(LogTemp,Display,TEXT("S47: aftermath: a cow from clock %.0f to %.0f"),CowFrom,CowUntil);
}

void FS47Aftermath::Step(double Dt)
{
 if(!M||!M->Freeform||!M->Freeform->Active()){S47Body::SetShake(0);return;}
 const double Clock=M->Freeform->Clock();
 StepBody(Clock); // N-62 HANDS-REMEMBER-20261205 (s47.body.Aftershake)
 if(PcAt>=0)
 {
  // Logging on is what puts it right: being at OPS, seeing it wrong for a moment, and the small click as it corrects.
  bool bDone=Clock>=PcUntil;
  if(!bDone&&M->Freeform->OpsOnGlass()&&!M->bPausedByMenu){LogOn+=Dt;bDone=LogOn>=LogOnSeconds;}
  if(bDone)
  {
   if(LogOn>=LogOnSeconds&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.4f});
   // (a near gap is not a taking: THE LOST HOURS' clue is a taking's)
   if(LogOn>=LogOnSeconds&&!GapList.ContainsByPredicate([this](const FGap& G){return G.bNear&&!G.bMeasured&&FMath::Abs(G.Safe-PcAt)<1.;}))M->Freeform->LostTimeTrace(0);
   if(LogOn>=LogOnSeconds)bOpsLoggedNow=true; // N-87: the watch toast waits
   if(LogOn>=LogOnSeconds)MeasureOps(PcAt); // DREAD-HOLE-20261202 (s47.dread.QuietGap): the OPS clock beside the watch
   if(LogOn>=LogOnSeconds)MeasurePlaceSince(PcAt); // N-83: the place's minutes that went while the taking's clock stood
   PcAt=-1;PcUntil=LogOn=0;M->RequestAutosave();
   UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the workstation clock is right again"));
  }
 }
 StepWatch(Dt,Clock); // N-87 (s47.body.WatchSlow)
 StepLift(Dt,Clock);
 StepCow(Clock);
 StepEcho(Clock);
 StepTape();       // DREAD-HOLE-20261202 (s47.dread.GapTape)
 StepAhead(Clock); // DREAD-HOLE-20261202 (s47.dread.AheadNote)
 StepNearGap(Clock); // DREAD-QUIET-20261202 (s47.dread.NearGap)
 StepPlaceGap(Clock); // N-83 (s47.dread.PlaceGap)
 StepNose(Clock);    // N-73 (s47.body.Nosebleed)
 StepRing(Dt,Clock); // N-63 (s47.body.RingBack)
 if(Blink.IsValid())Blink->Step(Dt); // BLACK-MOMENT-20261204 (s47.dread.Blink)
 FS47TakenPrint::StepFor(M,Dt); // PRINT-TAKEN-20261205 (s47.dread.PrintTaken)
 if(FS47TakenGlimpse* G=FS47TakenGlimpse::Of(M))G->StepChair(Dt); // DREAD-HOLE-20261202 (s47.dread.EmptyChair)
}

FString FS47Aftermath::EchoLine(double SafeClock)
{
 const int32 S=int32(FMath::Fmod(FMath::Max(0.,SafeClock),AftermathDay));
 return FString::Printf(TEXT("%02d:%02d again. Last night is gone from there on."),S/3600,(S/60)%60);
}

// N-73 (s47.body.Nosebleed): the nose bleeds again, once a night, for three nights after a taking, when something really comes near.
// It reads what the night already brought (a figure seen near, by S47Body::NearMeeting, strange lights within reach); it brings nothing.
void FS47Aftermath::NoseLight()
{
 if(M&&M->Freeform&&S47Nosebleed::On())NoseLightNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
}

bool FS47Aftermath::BleedTonight(int32 Night) const
{
 if(!M||!M->Freeform)return false;
 for(const TPair<FString,int32>& K:M->Freeform->FindingDayMap())
  if(S47Nosebleed::IsKey(K.Key)&&FS47FreeformSession::NightOf(S47Nosebleed::ClockOf(K.Key))==Night)return true;
 return false;
}

bool FS47Aftermath::Bleed(double Clock,const TCHAR* What,double DistM)
{
 if(!M||!M->Freeform)return false;
 const FString Key=S47Nosebleed::Key(M->Freeform->Day(),Clock);
 if(M->Freeform->HasFinding(Key))return false;
 M->Freeform->RecordEvidence(Key,S47Nosebleed::Line());
 // N-91 (s47.body.Budget): the toast in fresh words, and only with room in the body's budget tonight (the record and the drops stand)
 if(!S47Body::BudgetOn()){if(M->UI)M->UI->Toast(S47Nosebleed::Line(),5);}
 else if(BodyTell(S47Body::EBeat::Nose,Clock)&&M->UI)M->UI->Toast(S47Nosebleed::FreshLine(),5);
 UE_LOG(LogTemp,Display,TEXT("S47: body: nosebleed again (night %d, %s at %.0f m)"),FS47FreeformSession::NightOf(Clock),What,DistM);
 M->RequestAutosave();
 return true;
}

void FS47Aftermath::StepNose(double Clock)
{
 if(!M||!M->Freeform||LastTaken<=0||!S47Nosebleed::On()||Clock<NoseTry)return;
 NoseTry=Clock+1.;
 const int32 Night=FS47FreeformSession::NightOf(Clock),Taken=TakenOn();
 if(Night<=Taken||Night>Taken+S47Nosebleed::NightsAfter)return;
 if(M->ModalOpen()||M->bPausedByMenu||M->Freeform->InTutorial()||(M->Freeform->Taken&&M->Freeform->Taken->Busy()))return;
 const TCHAR* What=nullptr;double Dist=-1;
 for(const S47Gaze::FRecord& R:S47Gaze::Records())
  // N-62's near-meeting rule (S47Body::NearMeeting: a figure or a cryptid body seen within its NearM) and its load guard: a watch begun before this load is not this game's
  if(R.Night==Night&&R.BeganAt>=GazeLoadAt&&S47Body::NearMeeting(R.Kind,R.Verdict==S47Gaze::EVerdict::Seen,R.Dist)){What=TEXT("a figure");Dist=R.Dist;break;}
 if(!What&&NoseLightNight==Night){What=TEXT("strange lights in reach");Dist=-1;}
 if(S47Nosebleed::BleedDue(Taken,Night,What!=nullptr,BleedTonight(Night)))Bleed(Clock,What,Dist);
}

bool FS47Aftermath::DevNose()
{
 if(!M||!M->Freeform||!S47Nosebleed::On())return false;
 const double Clock=M->Freeform->Clock();
 if(LastTaken<=0)LastTaken=FMath::Max(1.,Clock-AftermathDay); // F10 only: as if taken last night
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!S47Nosebleed::BleedDue(TakenOn(),Night,true,BleedTonight(Night)))return false;
 return Bleed(Clock,TEXT("a figure (F10)"),12.);
}

FString FS47Aftermath::NoseReadout() const
{
 if(!S47Nosebleed::On())return TEXT("off (s47.body.Nosebleed 0)");
 if(!M||!M->Freeform)return TEXT("no session");
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 return FString::Printf(TEXT("taken night %d, tonight %d, bled tonight %d, lights near %d"),TakenOn(),Night,BleedTonight(Night)?1:0,NoseLightNight==Night?1:0);
}

// N-63: in the silence of the next two nights the ringing from the waking comes back: 4 s, half the level, at most three a night. Silence is dead
// air, a cryptid's hush, or (for 20 s) a quiet night at SARO with the radio off and nobody talking. Not in a menu, a take or the first shift.
void FS47Aftermath::StepRing(double Dt,double Clock)
{
 if(!M||!IsValid(M->Audio)||!S47TakenWake::RingBackOn()||!M->Freeform||!FMath::IsFinite(Clock))return;
 const int32 Night=FS47FreeformSession::NightOf(Clock),Taken=TakenOn();
 if(RingNight!=Night){RingNight=Night;RingN=0;}
 if(RingCool>0)RingCool-=Dt;
 if(Taken<=0||Night<=Taken||Night>Taken+2){RingQuiet=0;return;}
 if(!S47Body::ChannelOn(S47Body::EChannel::Ears,Taken,Night)){RingQuiet=0;return;} // N-91 (s47.body.Budget): the ears are T+1's channel
 const bool bBusy=M->ModalOpen()||M->bPausedByMenu||M->Freeform->InTutorial()||(M->Freeform->Taken&&M->Freeform->Taken->Busy());
 US47Audio* A=M->Audio;
 const bool bHush=A->InDeadAir()||S47Cryptid::Hush();
 // A quiet SARO: after dusk (19:00 to 06:00), at the station, radio off, nobody talking, not driving, no scene or call or event going, the score near silent.
 bool bSaro=false;
 if(!bHush&&M->Freeform->AtSaroNow()&&!A->RadioOn()&&!A->SpeechNow())
 {
  const double Hour=FMath::Fmod(Clock,AftermathDay)/3600.;
  const bool bDark=Hour>=19.||Hour<6.;
  const bool bDriving=M->World&&M->World->bDriving;
  const bool bScore=M->Sideband.IsValid()&&(M->Sideband->SceneRunning()||M->Sideband->GroundNear()>.1);
  bSaro=bDark&&!bDriving&&!bScore&&!M->OneAtATime();
 }
 if(bBusy||(!bHush&&!bSaro)||!S47TakenWake::SoundOn()){RingQuiet=0;return;}
 RingQuiet+=Dt;
 if(RingQuiet<(bHush?3.:20.)||RingCool>0||!S47TakenWake::RingBackDue(Taken,Night,true,RingN))return;
 RingCool=90.; // (tried: a muted bus is tried again in 90 s, not every frame)
 RingQuiet=0;
 if(!S47TakenWake::Ring(M,S47TakenWake::RingBackGain(!bHush),S47TakenWake::RingBackSeconds()))return;
 ++RingN;M->RequestAutosave();
 UE_LOG(LogTemp,Display,TEXT("S47: body: the ringing again (night %d, %d of %d)"),Night,RingN,S47TakenWake::RingBackMost);
}

void FS47Aftermath::DevRingBack()
{
 if(!M||!M->Freeform)return;
 const double Clock=M->Freeform->Clock();
 LastTaken=FMath::Max(1.,Clock-AftermathDay);RingNight=FS47FreeformSession::NightOf(Clock);RingN=0;RingCool=0;RingQuiet=100;
 if(IsValid(M->Audio))M->Audio->DeadAir(8.);
}

// N-87: WatchPerHour minutes an hour from WatchFromHour of the night after the taking (from the last set, if later) to the end of the second night, at most WatchMost
int32 FS47Aftermath::WatchSlowMinutes(double TakenClock,double Clock,double SetAt,bool bOn,int32 FromNight)
{
 if(!bOn||!(TakenClock>0)||!FMath::IsFinite(TakenClock)||!FMath::IsFinite(Clock))return 0;
 const int32 Taken=FS47FreeformSession::NightOf(TakenClock),Night=FS47FreeformSession::NightOf(Clock);
 FromNight=FMath::Clamp(FromNight,1,WatchNights);
 if(Night<Taken+FromNight||Night>Taken+WatchNights)return 0;
 const double Start=(Taken+FromNight-1)*AftermathDay+WatchFromHour*3600.; // (18:00 of night Taken+FromNight)
 const double From=FMath::Max(Start,FMath::IsFinite(SetAt)?SetAt:0.);
 if(Clock<From)return 0;
 return FMath::Clamp(int32(FMath::FloorToDouble((Clock-From)/3600.))*WatchPerHour,0,WatchMost);
}

FString FS47Aftermath::WatchLine(int32 Slow)
{
 return FString::Printf(TEXT("Your watch is %d minute%s slow. You set it by the station clock."),Slow,Slow==1?TEXT(""):TEXT("s"));
}

int32 FS47Aftermath::WatchSlowNow() const
{
 if(!WatchSlowOn()||!M||!M->Freeform)return 0;
 return WatchSlowAt(M->Freeform->Clock());
}

int32 FS47Aftermath::WatchSlowAt(double Clock) const
{
 // N-91 (s47.body.Budget): one clock lie a night: no new loss on a night the place kept minutes, and no jump back either (WatchHeld)
 const int32 Raw=WatchSlowMinutes(LastTaken,Clock,WatchSetAt,WatchSlowOn(),WatchFromNight());
 return WatchShown(Raw,S47Body::BudgetOn(),PlaceGapNight>0&&PlaceGapNight==FS47FreeformSession::NightOf(Clock),WatchHeld);
}

void FS47Aftermath::StepWatch(double Dt,double Clock)
{
 const bool bLogged=bOpsLoggedNow;bOpsLoggedNow=false;
 if(WatchPending>0&&(WatchHold-=Dt)<=0){WatchSayNow(WatchPending,Clock);WatchPending=0;}
 const int32 Slow=WatchSlowOn()?WatchSlowAt(Clock):0; // (N-91: the place night's held loss included)
 if(Slow<=0||!M->Freeform->OpsOnGlass()||M->bPausedByMenu){WatchSit=0;return;} // its own count: it does not need the OPS clock to stand
 WatchSit+=Dt;
 if(WatchSit<LogOnSeconds)return;
 WatchSit=0;WatchSetAt=Clock;WatchHeld=0;
 if(bLogged){WatchPending=Slow;WatchHold=WatchToastHold;return;} // N-87: the OPS log-on's own toast and click come first; ours about 3 s later
 WatchSayNow(Slow,Clock);
}

void FS47Aftermath::WatchSayNow(int32 Slow,double Clock)
{
 if(M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.4f});
 // N-91 (s47.body.Budget): the words only with room in the body's budget tonight; without, the click alone sets it
 if(M->UI&&BodyTell(S47Body::EBeat::Watch,Clock))M->UI->Toast(WatchLine(Slow),5);
 UE_LOG(LogTemp,Display,TEXT("S47: body: the watch %d min slow, set at OPS (night %d)"),Slow,FS47FreeformSession::NightOf(Clock));
 M->RequestAutosave();
}

bool FS47Aftermath::DevWatchSlow()
{
 if(!M||!M->Freeform||!WatchSlowOn())return false;
 const double Clock=M->Freeform->Clock();
 if(WatchSlowNow()<=0)
 {
  // F10 only: as if taken two nights ago and it is four hours past 18:00 of the night after
  const double TakenOnN=FMath::Max(1.,FMath::FloorToDouble((Clock-22*3600.)/AftermathDay)-(WatchFromNight()-1)); // (N-91: a night further back with the budget)
  LastTaken=(TakenOnN-1)*AftermathDay+20*3600.;WatchSetAt=0;WatchSit=0;
  if(WatchSlowMinutes(LastTaken,Clock,WatchSetAt,true,WatchFromNight())<=0){return false;}
 }
 return true;
}

FString FS47Aftermath::WatchReadout() const
{
 if(!WatchSlowOn())return TEXT("off (s47.body.WatchSlow 0)");
 const double Clock=M&&M->Freeform?M->Freeform->Clock():0;
 return FString::Printf(TEXT("watch %d min slow, last set %s, taken night %d, tonight %d"),WatchSlowNow(),WatchSetAt>0?*DreadHm(WatchSetAt):TEXT("never"),TakenOn(),FS47FreeformSession::NightOf(Clock));
}

int32 FS47Aftermath::TakenOn() const{return LastTaken>0?FS47FreeformSession::NightOf(LastTaken):0;}

// ---- N-91 BODY-BUDGET-20261205 (S47Body.h) ----
bool FS47Aftermath::BodyHad(S47Body::EBeat B,int32 Night) const{return S47Dread30::Live().HadOn(Night,S47Body::BeatRow(B));}
bool FS47Aftermath::BodyMay(S47Body::EBeat B,double Clock,bool bWake) const
{
 if(!S47Body::BudgetOn()||!S47Dread30::On()||!FMath::IsFinite(Clock))return true; // (the ledger off: every beat by its own gates, as before)
 const int32 Night=FS47FreeformSession::NightOf(Clock),Taken=TakenOn();
 if(S47Body::BeatCap(Taken,Night)<=0)return true;
 // the echo still due tonight keeps its slot (it is the anchor); once told it is in the count
 const int32 Held=B!=S47Body::EBeat::Wake&&EchoAt>0&&FS47FreeformSession::NightOf(EchoAt)==Night&&!BodyHad(S47Body::EBeat::Wake,Night)?1:0;
 return S47Body::BeatMay(true,B,Taken,Night,S47Dread30::Live().BodyOn(Night),bWake&&S47Body::WakeTaken(Clock),Held);
}
void FS47Aftermath::BodyTold(S47Body::EBeat B,double Clock,bool bWake)
{
 if(!S47Body::BudgetOn()||!FMath::IsFinite(Clock))return;
 if(bWake)S47Body::WakeTake(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 // only on the three nights; the place's minutes keep their own row (S47Aftermath::StepPlaceGap); nothing with the ledger off (Record)
 if(S47Body::BeatCap(TakenOn(),Night)<=0||B==S47Body::EBeat::Place)return;
 const FName Row=S47Body::BeatRow(B);
 S47Dread30::Record(Night,Row,S47Dread30::Live().CountOf(Row));
 UE_LOG(LogTemp,Display,TEXT("S47: body budget: %s told (night %d, %d of %d)"),S47Body::BeatName(B),Night,S47Dread30::Live().BodyOn(Night),S47Body::BeatCap(TakenOn(),Night));
}
bool FS47Aftermath::BodyTell(S47Body::EBeat B,double Clock,bool bWake,const TCHAR* Then)
{
 if(!BodyMay(B,Clock,bWake))
 {
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  UE_LOG(LogTemp,Display,TEXT("S47: body budget: %s %s (night %d, %d of %d told%s)"),S47Body::BeatName(B),Then?Then:TEXT(""),Night,S47Dread30::Live().BodyOn(Night),
   S47Body::BeatCap(TakenOn(),Night),bWake&&S47Body::WakeTaken(Clock)?TEXT(", the waking had its one"):TEXT(""));
  return false;
 }
 BodyTold(B,Clock,bWake);
 return true;
}
FString FS47Aftermath::BudgetReadout() const
{
 if(!S47Body::BudgetOn())return TEXT("off (s47.body.Budget 0)");
 if(!M||!M->Freeform)return TEXT("Freeform only");
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock()),Taken=TakenOn(),Cap=S47Body::BeatCap(Taken,Night);
 if(Cap<=0)return FString::Printf(TEXT("no budget tonight (night %d, taken night %d: only T+1 to T+3)"),Night,Taken);
 TArray<FString> Had;
 for(int32 I=1;I<=8;++I)if(BodyHad(S47Body::EBeat(I),Night))Had.Add(S47Body::BeatName(S47Body::EBeat(I)));
 const bool bEcho=EchoAt>0&&FS47FreeformSession::NightOf(EchoAt)==Night&&!BodyHad(S47Body::EBeat::Wake,Night);
 return FString::Printf(TEXT("night %d is T+%d: %d of %d told%s%s%s; felt: %s%s"),Night,Night-Taken,S47Dread30::Live().BodyOn(Night),Cap,Had.Num()?TEXT(" ("):TEXT(""),*FString::Join(Had,TEXT(", ")),Had.Num()?TEXT(")"):TEXT(""),
  *S47Body::ChannelsOn(Taken,Night),bEcho?TEXT("; a slot kept for the echo"):S47Dread30::On()?TEXT(""):TEXT("; the dread ledger is off: nothing counted"));
}

// ---- N-62 HANDS-REMEMBER-20261205 (S47Body.h) ----
void FS47Aftermath::NoteNearMeeting(double Clock,const FString& Id,double DistM)
{
 if(!FMath::IsFinite(Clock)||Clock<=0)return;
 NearShakeAt=Clock;
 UE_LOG(LogTemp,Display,TEXT("S47: body: a figure seen at %.0f m (%s, night %d): the hands remember it until sleep"),DistM,*Id,FS47FreeformSession::NightOf(Clock));
}

double FS47Aftermath::BodyFloor() const
{
 if(!M||!M->Freeform)return 0.;
 return S47Body::ShakeFloor(S47Body::On(),LastTaken,M->Freeform->Clock(),NearShakeAt,CoffeeUntil,SleptAt);
}

FString FS47Aftermath::BodyReadout() const
{
 if(!S47Body::On())return TEXT("off (s47.body.Aftershake 0)");
 if(!M||!M->Freeform)return TEXT("Freeform only");
 const double Clock=M->Freeform->Clock(),F=BodyFloor();
 const FString Why=S47Body::Cause(LastTaken,Clock,NearShakeAt,SleptAt);
 return FString::Printf(TEXT("hands %.2f%s%s; taken night %d, near %s, slept %s, coffee %s"),F,Why.IsEmpty()?TEXT(""):*(TEXT(" (")+Why+TEXT(")")),
  Clock<CoffeeUntil?TEXT(", halved by coffee"):TEXT(""),TakenOn(),NearShakeAt>0?*DreadHm(NearShakeAt):TEXT("never"),SleptAt>0?*DreadHm(SleptAt):TEXT("never"),Clock<CoffeeUntil?*DreadHm(CoffeeUntil):TEXT("none"));
}

void FS47Aftermath::StepBody(double Clock)
{
 // a real sleep (the hours awake went down: FS47Fatigue::Slept, not a nap) and a cup (the day's cups went up), read off the fatigue
 if(const FS47Fatigue* Fa=M->Freeform->Fatigue.Get())
 {
  const double Awake=Fa->AwakeHours(),Cups=Fa->CupsToday();
  // (nothing kept with the switch 0; a cup: the count goes up, or the day's count started over at 06:00 and the first is in it)
  if(S47Body::On())
  {
   if(LastAwake>=0&&FMath::IsFinite(Awake)&&Awake<LastAwake-.25){SleptAt=Clock;bLegacyHands=false;}
   if(LastCups>=0&&FMath::IsFinite(Cups)&&(Cups>LastCups+.2||(Cups<LastCups&&Cups>0)))CoffeeUntil=Clock+S47Body::CoffeeHours*3600.;
  }
  LastAwake=FMath::IsFinite(Awake)?Awake:-1;LastCups=FMath::IsFinite(Cups)?Cups:-1;
 }
 // a figure or a cryptid body seen within 15 m (the gaze check's records ended since the last look)
 double Newest=GazeSeenTo;
 for(const S47Gaze::FRecord& R:S47Gaze::Records())
 {
  if(!(R.EndedAt>GazeSeenTo))continue;
  Newest=FMath::Max(Newest,R.EndedAt);
  if(!(R.BeganAt>=GazeLoadAt))continue; // begun before the load (or with no start): not this game's
  if(S47Body::On()&&S47Body::NearMeeting(R.Kind,R.Verdict==S47Gaze::EVerdict::Seen,R.Dist))NoteNearMeeting(Clock,R.Id,R.Dist);
 }
 GazeSeenTo=Newest;
 const double F=S47Body::ShakeFloor(S47Body::On(),LastTaken,Clock,NearShakeAt,CoffeeUntil,SleptAt);
 S47Body::SetShake(F);
 // one line as it begins, changes cause or is halved by a cup, and as it ends
 FString Why=F>0?S47Body::Cause(LastTaken,Clock,NearShakeAt,SleptAt):FString();
 if(F>0&&Clock<CoffeeUntil)Why+=TEXT(", coffee");
 if(Why!=ShakeWhy)
 {
  UE_LOG(LogTemp,Display,TEXT("%s"),*S47Body::LogLine(F,F>0?Why:(SleptAt>0&&Clock-SleptAt<60.?FString(TEXT("slept")):FString(TEXT("it passed")))));
  ShakeWhy=Why;
 }
}

void FS47Aftermath::StepEcho(double Clock)
{
 if(EchoAt<=0||Clock<EchoAt||!M||!M->Freeform)return;
 // Not in the middle of another take, a menu or the first shift: it waits, within its window.
 const bool bBusy=M->ModalOpen()||M->bPausedByMenu||M->Freeform->InTutorial()||(M->Freeform->Taken&&M->Freeform->Taken->Busy());
 bool bCame=false;
 if(!bBusy&&Clock>=EchoTry&&Clock<EchoAt+EchoWindow&&M->Freeform->Happenings)
 {
  EchoTry=Clock+5;FString Why;
  bCame=M->Freeform->Happenings->EchoUnease(Why);
  if(!bCame)UE_LOG(LogTemp,Verbose,TEXT("S47: aftermath: the take's echo waits: %s"),*Why);
 }
 if(!bCame&&Clock<EchoAt+EchoWindow)return;
 // The thought, in the player's own notes: the time, and nothing that explains it.
 const FString Text=EchoLine(EchoSafe);
 if(M->Story&&!M->Story->Notes().Contains(Text))M->Story->NotesMutable().Add(Text);
 // N-91 (s47.body.Budget): the echo and N-82's waking are one beat: woken at the minute, that line was said (the note stands)
 const int32 EchoNight=FS47FreeformSession::NightOf(Clock);
 const bool bSaid=S47Body::BudgetOn()&&BodyHad(S47Body::EBeat::Wake,EchoNight);
 if(!bSaid)BodyTold(S47Body::EBeat::Wake,Clock);
 if(M->UI&&!bSaid)M->UI->Toast(Text,5);
 UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the take came back at %.0f (%s): %s"),Clock,bCame?TEXT("something where they are"):TEXT("nothing could come there"),*Text);
 EchoAt=-1;EchoTry=0;M->RequestAutosave();
}

bool FS47Aftermath::CowWatched() const
{
 if(!M||!M->TownLayer||!M->Web||!M->Player)return false;
 const FString Here=M->Web->Area()==TEXT("diner")?FString(TEXT("road")):M->Web->Area();
 for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==Here&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(H->Middle().X,H->Middle().Z))<CowOutOfSight)return true;
 return false;
}

void FS47Aftermath::StepLift(double Dt,double Clock)
{
 if(!M||!M->TownLayer||!M->Web||!M->Player||!M->Freeform)return;
 // Standing at the pasture: the herd is in the area the player is in, and the player is where the light can be seen from.
 const FString Here=M->Web->Area()==TEXT("diner")?FString(TEXT("road")):M->Web->Area();
 double Distance=1e9;
 for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==Here)Distance=FMath::Min(Distance,FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(H->Middle().X,H->Middle().Z)));
 const bool bAway=M->bPausedByMenu||M->ModalOpen();
 const bool bWatching=!bAway&&Distance<=FS47CowLift::MaxDistance+10;
 const bool bPlanned=CowFrom>0&&!bCowOut&&Clock<CowFrom;
 const double Hour=FMath::Fmod(Clock,AftermathDay)/3600.;
 const bool bBusy=M->Freeform->InTutorial()||(M->Freeform->Director.IsValid()&&!M->Freeform->Director->ActiveEvent().IsEmpty());
 const bool bMay=FS47CowLift::MayBegin(Hour,CowFrom-Clock,Distance,bPlanned,bBusy);
 // HIVE-AUTHOR-20261203 (s47.hive.Author): the plan opens the lift; closed tonight, tonight's planned lift is called off cleanly
 // (the cow stays in the herd, nothing goes missing in the morning), unless it has already begun
 if(bPlanned&&!Lift.Active()&&CowFrom-Clock<=4*3600.&&!S47HiveAuthor::Opens(S47HiveAuthor::DCowLift,FS47FreeformSession::NightOf(Clock)))
 {
  CowFrom=CowUntil=0;bCowOut=bCowNoted=false;
  UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the hive keeps the cow lift closed tonight: the ninth cow's night is called off"));
  M->RequestAutosave();
  return;
 }
 if(bAway&&!Lift.Active())return;
 switch(Lift.Step(bAway?0.:Dt,bMay,bWatching))
 {
 case FS47CowLift::EStep::Done:
  // Seen to go: from now on she is simply not there, as for the silent track, and the finding says what was seen instead of a count.
  CowFrom=Clock;CowUntil=Clock+FMath::FRandRange(2.5f,4.5f)*AftermathDay;bCowOut=true;bCowNoted=true;
  if(M->Freeform)M->Freeform->RecordEvidence(CowFindingId(),TEXT("The Alderete pasture, after two in the morning. A pale light over the cattle, a beam down on one cow. She went up turning, slowly, and did not come down. Tag 25. The light went up after her."));
  M->RequestAutosave();
  UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the ninth cow was lifted before the player, until clock %.0f"),CowUntil);
  break;
 case FS47CowLift::EStep::LetDown:M->RequestAutosave();break;
 default:break;
 }
}

void FS47Aftermath::StepCow(double Clock)
{
 if(CowFrom>0)
 {
  const bool bDue=Clock>=CowFrom&&Clock<CowUntil;
  if(bDue!=bCowOut&&!CowWatched())
  {
   bCowOut=bDue;
   if(!bCowOut){CowFrom=CowUntil=0;bCowNoted=false;}
   M->RequestAutosave();
   UE_LOG(LogTemp,Display,TEXT("S47: aftermath: the ninth cow is %s"),bCowOut?TEXT("gone"):TEXT("back"));
  }
  else if(!bCowOut&&Clock>=CowUntil){CowFrom=CowUntil=0;bCowNoted=false;M->RequestAutosave();}
 }
 if(!M->TownLayer)return;
 for(const auto& H:M->TownLayer->Herds)if(H)H->SetAway(bCowOut?S47Herd::MISSING:-1);
 if(!bCowOut||bCowNoted||!M->Web||!M->Player||M->ModalOpen())return;
 // Counted once, on the spot: the same words Story has for it. It is a record of a count, not of where she went.
 const FString Here=M->Web->Area()==TEXT("diner")?FString(TEXT("road")):M->Web->Area();
 for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==Here&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(H->Middle().X,H->Middle().Z))<CowCloseEnough)
 {
  bCowNoted=true;
  M->Freeform->RecordEvidence(CowFindingId(),TEXT("The Alderete pasture. Eight head where there were nine. Tag 25 is not with them. Cattle stray."));
  if(M->UI)M->UI->Toast(TEXT("Eight of them. There were nine."),5);
  M->RequestAutosave();
  return;
 }
}

// ---------------------------------------------------------------- DREAD-HOLE-20261202 (S47Aftermath.h)
FString FS47Aftermath::MeasuredLine(EMeasure How,const FString& Place,double Safe,double Wake,double Shown)
{
 const FString Where=DreadCapital(Place.IsEmpty()?FString(TEXT("Out there")):Place);
 const int32 Min=GapMinutes(Safe,Wake);
 switch(How)
 {
 case EMeasure::Tape:
  return FString::Printf(TEXT("%s. The cassette that was running has the night on it up to %s and me again from %s. %d minutes on the tape that I was not there for."),*Where,*DreadHm(Safe),*DreadHm(Wake),Min);
 case EMeasure::Camera:
  return FString::Printf(TEXT("%s. The camera's back dates a frame I did not take to %s. The last time I am sure of is %s, and I came to at %s. %d minutes I cannot account for."),*Where,*DreadHm(Shown),*DreadHm(Safe),*DreadHm(Wake),Min);
 default:
  return FString::Printf(TEXT("%s. The OPS clock stood at %s when I logged on, the last time I am sure of. I came to at %s by my watch. %d minutes between the two that I cannot account for."),*Where,*DreadHm(Shown>0?Shown:Safe),*DreadHm(Wake),Min);
 }
}

FString FS47Aftermath::TapeLine(const FString& Place,double Safe,double Wake,int32 TapeN,bool bErased)
{
 const FString Where=Place.IsEmpty()?FString(TEXT("out there")):Place;
 if(bErased)return FString::Printf(TEXT("Cassette %d, %s. Over the time I lost, %s to %s, there is nothing on it. Not the wind, not the night, not me. The counter runs on through it."),TapeN,*Where,*DreadHm(Safe),*DreadHm(Wake));
 return FString::Printf(TEXT("Cassette %d, %s. It ran through the time I lost, %s to %s. On it: the wind, then the night going quiet all at once, a call, a tone held a long time, somebody breathing slowly as if asleep, and footsteps walking where I stood still."),TapeN,*Where,*DreadHm(Safe),*DreadHm(Wake));
}

FString FS47Aftermath::AheadLine(const FDateTime& Date,double ActClock,const FString& Title)
{
 // the game's own date line, as the clocks and the calendars have it ("FRI NOV 21")
 return FString::Printf(TEXT("%s, %s. %s. I was there."),*S47Game::DateLine(Date),*DreadHm(ActClock),*DreadCapital(Title.IsEmpty()?FString(TEXT("out there")):Title));
}

int32 FS47Aftermath::AheadPick(const TArray<FS47HiveEmission>& Ems,int32 Night,double Now)
{
 int32 Best=INDEX_NONE;
 for(int32 I=0;I<Ems.Num();++I)
 {
  const FS47HiveEmission& E=Ems[I];
  // an act of tonight at one place out there, some way off yet, and past midnight: the note is dated tomorrow
  if(E.Night!=Night||E.ActId.IsNone()||!E.PlaceId.StartsWith(TEXT("place:"))||E.PlaceId.Len()<=6||E.bAtSaro||E.bNoPlace)continue;
  if(!FMath::IsFinite(E.ActClock)||E.ActClock<Now+45*60.||FMath::FloorToDouble(E.ActClock/AftermathDay)<=FMath::FloorToDouble(Now/AftermathDay))continue;
  if(Best==INDEX_NONE||E.ActClock<Ems[Best].ActClock)Best=I;
 }
 return Best;
}

bool FS47Aftermath::AheadDue(bool bOn,int32 Night,int32 TakenOn,int32 LastWeek,double Clock)
{
 if(!bOn||TakenOn<=0||TakenOn>=Night||!FMath::IsFinite(Clock))return false;
 const int32 Week=S47TakenWake::WeekOf(Night);
 const double Hour=FMath::Fmod(FMath::Max(0.,Clock),AftermathDay)/3600.;
 return Week>=2&&Week>LastWeek&&Hour>=19.;
}

void FS47Aftermath::KeepGap(const FGap& Gap)
{
 if(!FMath::IsFinite(Gap.Safe)||!FMath::IsFinite(Gap.Wake)||Gap.Wake<=Gap.Safe)return;
 if(Gap.bMeasured&&Gap.TapeN<=0)return; // nothing left to find in it
 GapList.Add(Gap);
 // REVIEW-QUIET-20261202 (4): over the most kept, a near gap goes first (the oldest of them), never a taking's while a near one is left
 while(GapList.Num()>MostGaps)
 {
  const int32 Near=GapList.IndexOfByPredicate([](const FGap& X){return X.bNear;});
  GapList.RemoveAt(Near!=INDEX_NONE?Near:0);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: dread: a gap kept, %s to %s (%d min), %s, cassette %d%s"),*DreadHm(Gap.Safe),*DreadHm(Gap.Wake),GapMinutes(Gap.Safe,Gap.Wake),Gap.bMeasured?TEXT("written"):TEXT("not measured"),Gap.TapeN,Gap.bErased?TEXT(" (erased)"):TEXT(""));
}

bool FS47Aftermath::Measure(int32 Index,EMeasure How,double Shown)
{
 if(!M||!M->Freeform||!GapList.IsValidIndex(Index)||GapList[Index].bMeasured)return false;
 FS47FreeformSession* F=M->Freeform.Get();
 FGap& G=GapList[Index];
 const int32 Min=GapMinutes(G.Safe,G.Wake);
 const FString Key=FString::Printf(TEXT("gap-measured-%d-%d"),FS47FreeformSession::NightOf(G.Safe),int32(G.Safe));
 G.bMeasured=true;
 if(F->HasFinding(Key))return false;
 // DREAD-WIRE-20261202: the ledger had the quiet gap at the taking (S47Taken.cpp, Record); written only now, by what the player set side by side
 // BLACK-MOMENT-20261204: a black moment's hole has its own line (its place words mark it)
 const bool bBlink=G.bNear&&G.Place==FS47DreadBlink::Place;
 F->RecordEvidence(Key,bBlink?FS47DreadBlink::Line(G.Wake,Shown>0?Shown:G.Safe,Min):G.bPlace?PlaceLine(G.Place,G.Wake,Shown>0?Shown:G.Safe):G.bNear?NearLine(G.Wake,Shown>0?Shown:G.Safe):MeasuredLine(How,G.Place,G.Safe,G.Wake,Shown));
 if(!G.Record.IsEmpty())F->AppendFinding(G.Record,FString::Printf(TEXT(" Measured since: %d minutes."),Min));
 // DREAD-QUIET-20261202 (s47.dread.Quiet): horror never pays, and the clocks side by side say it themselves: no toast
 const bool bQuiet=S47Dread30::Quiet();
 // N-83: the place's minutes are a find, never pay
 const int32 Paid=!bQuiet&&!G.bPlace&&F->RulesLive()?F->EarnSide(FS47FreeformSession::FieldRecordPay,TEXT("field record, missing time")):0;
 if(M->UI&&!bQuiet)
 {
  FString Said=How==EMeasure::Tape?FString::Printf(TEXT("The counter says %d minutes."),Min):How==EMeasure::Camera?FString::Printf(TEXT("The back of the frame says %s. %d minutes."),*DreadHm(Shown),Min):FString::Printf(TEXT("%s on the screen. %d minutes between them."),*DreadHm(Shown>0?Shown:G.Safe),Min);
  const FString Pay=S47Feedback::RecordPayLine(Paid,true);
  if(!Pay.IsEmpty())Said+=TEXT(" ")+Pay;
  M->UI->Toast(Said,6);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: dread: the gap measured by the %s: %d minutes (%s), paid %d"),How==EMeasure::Tape?TEXT("tape counter"):How==EMeasure::Camera?TEXT("camera's back"):TEXT("OPS clock"),Min,*Key,Paid);
 GapList.RemoveAll([](const FGap& X){return X.bMeasured&&(X.TapeN<=0||X.bTapeFiled);});
 M->RequestAutosave();
 return true;
}

bool FS47Aftermath::MeasureOps(double Shown)
{
 if(!QuietGapOn()||Shown<0)return false;
 for(int32 I=GapList.Num()-1;I>=0;--I)if(!GapList[I].bMeasured&&FMath::Abs(GapList[I].Safe-Shown)<1.)return Measure(I,EMeasure::Ops,Shown);
 return false;
}

bool FS47Aftermath::MeasureFrame(double FrameClock)
{
 if(!QuietGapOn()||!FMath::IsFinite(FrameClock))return false;
 for(int32 I=GapList.Num()-1;I>=0;--I)if(!GapList[I].bMeasured&&FrameClock>=GapList[I].Safe&&FrameClock<=GapList[I].Wake)return Measure(I,EMeasure::Camera,FrameClock);
 return false;
}

void FS47Aftermath::StepTape()
{
 if(!M||!M->Freeform||!M->Freeform->Tape)return;
 const FS47Tape& Tape=*M->Freeform->Tape;
 bool bChanged=false;
 for(int32 I=0;I<GapList.Num();++I)
 {
  FGap& G=GapList[I];
  if(G.TapeN<=0||G.bTapeFiled)continue;
  const FS47Tape::FTake* Tk=Tape.Takes().FindByPredicate([&G](const FS47Tape::FTake& T){return T.N==G.TapeN;});
  if(!Tk)
  {
   // still running, or taped over / too short to keep: then nothing is left of it
   if(Tape.RecordingTake()!=G.TapeN){G.TapeN=0;bChanged=true;}
   continue;
  }
  if(!Tk->bPlayed||Tape.Playing())continue;
  // Played back on the desk: the hole on the cassette is a record of its own (Dr. Ward reads the field records), and its counter a clock.
  G.bTapeFiled=true;bChanged=true;
  const FString Key=FString::Printf(TEXT("gaptape-%d-%d"),FS47FreeformSession::NightOf(G.Safe),G.TapeN);
  // DREAD-WIRE-20261202: the ledger had the gap tape at the taking (S47Taken.cpp, Record); this is its payoff, not a beat of its own
  if(!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,TapeLine(G.Place,G.Safe,G.Wake,G.TapeN,G.bErased));
  UE_LOG(LogTemp,Display,TEXT("S47: dread: cassette %d played back over the gap (%s), filed %s"),G.TapeN,G.bErased?TEXT("nothing on it"):TEXT("the hole on it"),*Key);
  if(!G.bMeasured&&QuietGapOn())Measure(I,EMeasure::Tape,G.Wake);
  else if(M->UI&&!S47Dread30::Quiet())M->UI->Toast(G.bErased?FString(TEXT("Nothing on it where the time went. Not even the wind.")):FString(TEXT("Footsteps on the tape. I was standing still.")),5); // DREAD-QUIET: the tape says it
  break; // one a step; the list may have changed
 }
 if(bChanged)
 {
  GapList.RemoveAll([](const FGap& X){return X.bMeasured&&(X.TapeN<=0||X.bTapeFiled);});
  M->RequestAutosave();
 }
}

void FS47Aftermath::StepAhead(double Clock)
{
 if(!AheadNoteOn()||!M||!M->Freeform||!M->Freeform->RulesLive()||M->Freeform->InTutorial())return;
 FS47FreeformSession* F=M->Freeform.Get();
 if(Ahead.Night>0)
 {
  if(Clock>Ahead.Act+AheadWindow)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: dread: the note ahead's minute went by (%s at %s), the line stays"),*Ahead.Title,*DreadHm(Ahead.Act));
   Ahead=FAhead();M->RequestAutosave();return;
  }
  const FS47EventPlace* P=F->EventPlaces?F->EventPlaces->Find(Ahead.PlaceId):nullptr;
  if(!P||M->ModalOpen()||M->bPausedByMenu||!AheadArrived(Clock,Ahead.Act,F->EventPlaces->DistanceFromPlayer(*P),P->Radius))return;
  // There at the minute the note gave: a record of its own (not the land's same-minute question), the best a night gives, paid twice.
  const FString Key=AheadKey(Ahead.Night);
  if(!F->HasFinding(Key))
  {
   // DREAD-WIRE-20261202: the ledger had the note on the night it was written (below); being there is its payoff
   F->RecordEvidence(Key,FString::Printf(TEXT("%s, %s. My notebook had this place and this minute in my own hand, dated a day I had not reached when I found it. I was here at that minute."),*DreadCapital(Ahead.Title),*DreadHm(Clock)));
   // DREAD-QUIET-20261202 (s47.dread.Quiet): being there is not a reward: no pay, no toast; the record is simply in the notebook
   const bool bQuiet=S47Dread30::Quiet();
   const int32 Paid=bQuiet?0:F->EarnSide(2*FS47FreeformSession::FieldRecordPay,TEXT("field record, the same minute"));
   if(M->UI&&!bQuiet){FString Said=TEXT("This is the minute in the notebook.");const FString Pay=S47Feedback::RecordPayLine(Paid,true);if(!Pay.IsEmpty())Said+=TEXT(" ")+Pay;M->UI->Toast(Said,6);}
   UE_LOG(LogTemp,Display,TEXT("S47: dread: at %s at the note's minute (%s), filed %s, paid %d"),*Ahead.Title,*DreadHm(Ahead.Act),*Key,Paid);
  }
  Ahead=FAhead();M->RequestAutosave();
  return;
 }
 if(Clock<AheadTry)return;
 AheadTry=Clock+120.;
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!AheadDue(true,Night,TakenOn(),AheadWeek,Clock)||!S47Hive::On()||!M->Story||!F->EventPlaces)return;
 const TArray<FS47HiveEmission>& Ems=S47Hive::TonightEmissions();
 const int32 I=AheadPick(Ems,Night,Clock);
 if(I==INDEX_NONE)return;
 const FString Id=Ems[I].PlaceId.Mid(6);
 const FS47EventPlace* P=F->EventPlaces->Find(Id);
 if(!P)return;
 // DREAD-WIRE-20261202 (s47.dread.Ledger): its own gates AND the night's ledger; the note written is the night's beat
 int32 DreadV=-1;
 if(!S47Dread30::Allow(true,S47Dread30::On(),[&]{return S47Dread30::Want(*F,FName(TEXT("AheadNote")),DreadV);}))return;
 if(S47Dread30::On()){S47Dread30::Did(FName(TEXT("AheadNote")),FMath::Clamp(S47TakenWake::WeekOf(Night)-2,0,2));S47Dread30::End(FName(TEXT("AheadNote")),TEXT("written"));}
 Ahead.Night=Night;Ahead.Act=Ems[I].ActClock;Ahead.PlaceId=Id;Ahead.Title=P->Title;AheadWeek=S47TakenWake::WeekOf(Night);
 const FDateTime Date=F->DateOfDay(1)+FTimespan::FromDays(FMath::Clamp(FMath::FloorToDouble(Ahead.Act/AftermathDay),0.,36500.));
 const FString Text=AheadLine(Date,Ahead.Act,Ahead.Title);
 // In the player's own notes, past the HUD as the other lines here; only a thought says something is there.
 if(!M->Story->Notes().Contains(Text))M->Story->NotesMutable().Add(Text);
 if(!S47Dread30::Quiet())S47Thoughts::ThinkLine(M,TEXT("There is a line in my notebook in my own hand. I don't remember writing it."),TEXT("ahead")); // DREAD-QUIET: found when read
 UE_LOG(LogTemp,Display,TEXT("S47: dread: the note ahead: %s (act %s, night %d)"),*Text,*Ems[I].ActId.ToString(),Night);
 M->RequestAutosave();
}

void FS47Aftermath::KeepBlink(double Safe,double Wake)
{
 // BLACK-MOMENT-20261204 (S47DreadBlink.h): as the near gap's (StepNearGap), with its own place words
 if(!FMath::IsFinite(Safe)||!FMath::IsFinite(Wake)||Wake<=Safe)return;
 PcAt=FMath::Max(0.,Safe);PcUntil=Wake+PcDays*AftermathDay;LogOn=0;
 FGap G;G.Safe=PcAt;G.Wake=Wake;G.bNear=true;G.Place=FS47DreadBlink::Place;KeepGap(G);
}

void FS47Aftermath::StepNearGap(double Clock)
{
 // DREAD-QUIET-20261202 (s47.dread.NearGap): a hunt the player got away from (FS47FarmSite's aftermath arming: survived, not taken)
 const bool bArmed=M&&M->Freeform&&M->Freeform->FarmSite&&M->Freeform->FarmSite->AftermathArmed();
 const bool bEdge=bArmed&&!bNearArmedWas;
 bNearArmedWas=bArmed;
 if(!bEdge||!NearGapOn())return;
 FS47FreeformSession* F=M->Freeform.Get();
 if(!F->RulesLive()||F->InTutorial()||M->ModalOpen())return;
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double Hour=FS47Happenings::NightHour(Clock);
 // its own gates (with the ledger off, the night's own one in two); AND the night's ledger
 const bool bOwn=NearGapDue(true,Night,Hour,NearGaps,PcAt>=0)&&(S47Dread30::On()||(HashCombine(GetTypeHash(F->Seed()),GetTypeHash(Night*31+7))%2u)==0u);
 int32 DreadV=-1;
 if(!S47Dread30::Allow(bOwn,S47Dread30::On(),[&]{return S47Dread30::Want(*F,FName(TEXT("NearGap")),DreadV);}))return;
 // the clock jumps by the minutes nobody saw go; the OPS clock stays at the minute they got clear, as after a taking
 const double Minutes=NearGapMinutes(F->Seed(),Night);
 // REVIEW-QUIET-20261202 (3): only the clock moves (SpendTime): an integration under way, the sound and the fatigue go on untouched
 F->SpendTime(Minutes*60.);
 const double Wake=F->Clock();
 PcAt=FMath::Max(0.,Clock);PcUntil=Wake+PcDays*AftermathDay;LogOn=0;
 FGap G;G.Safe=PcAt;G.Wake=Wake;G.bNear=true;KeepGap(G);
 if(S47Dread30::On()){S47Dread30::Did(FName(TEXT("NearGap")),FMath::Clamp(NearGaps,0,1));S47Dread30::End(FName(TEXT("NearGap")),TEXT("gap spent"));}
 ++NearGaps;
 M->RequestAutosave();
 UE_LOG(LogTemp,Display,TEXT("S47: dread: a near gap after a hunt got away from, %s to %s (%.1f min), night %d (%d of %d)"),*DreadHm(PcAt),*DreadHm(Wake),Minutes,Night,NearGaps,NearGapMost);
}

// N-83 (s47.dread.PlaceGap): the place they were taken from keeps taking minutes
void FS47Aftermath::NoteTakenPlace(double RoadX,double RoadZ,const FString& Words)
{
 const int32 Night=TakenOn();
 if(Night<=0||!FMath::IsFinite(RoadX)||!FMath::IsFinite(RoadZ))return;
 bHasPlace=true;TakenRoadX=RoadX;TakenRoadZ=RoadZ;TakenWords=Words.Left(80);TakenPlaceNight=Night;PlaceGaps=PlaceGapNight=0;PlaceTry=0;RingWas=-1;bPlaceDeferred=false;
 UE_LOG(LogTemp,Display,TEXT("S47: dread: the taking's place kept (road %.0f %.0f, %s, night %d)"),RoadX,RoadZ,*TakenWords,Night);
}

bool FS47Aftermath::TakenPlace(int32 Night,FVector2D& OutRoad,FString* OutWords) const
{
 if(!bHasPlace||TakenPlaceNight<=0||TakenPlaceNight!=TakenOn())return false;
 if(Night>0&&(Night<=TakenPlaceNight||Night>TakenPlaceNight+PlaceNights))return false;
 OutRoad=FVector2D(TakenRoadX,TakenRoadZ);
 if(OutWords)*OutWords=TakenWords;
 return true;
}

double FS47Aftermath::PlaceDistance() const
{
 // the player's road position, on foot or in the truck (as FS47EventPlaces::PlayerRoad); -1 off the land's legs
 if(!bHasPlace||!M||!M->Player||!IsValid(M->Web.Get()))return -1;
 double Rx=0,Rz=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Rx,Rz))return -1;
 return FVector2D::Distance(FVector2D(Rx,Rz),FVector2D(TakenRoadX,TakenRoadZ));
}

bool FS47Aftermath::OtherGapHolds() const
{
 // a near gap, a black moment or another place gap holds the OPS clock; a taking's own clock (or one with no gap kept) does not
 return PcAt>=0&&GapList.ContainsByPredicate([this](const FGap& G){return G.bNear&&!G.bMeasured&&FMath::Abs(G.Safe-PcAt)<1.;});
}

void FS47Aftermath::MeasurePlaceSince(double Shown)
{
 // Logged on while the OPS clock stood at the taking's minute: each place gap since is measured by its own minute (its own record)
 if(Shown<0||!QuietGapOn())return;
 for(int32 Guard=0;Guard<MostGaps;++Guard)
 {
  const int32 I=GapList.IndexOfByPredicate([Shown](const FGap& G){return G.bPlace&&!G.bMeasured&&G.Safe>Shown+1.;});
  if(I==INDEX_NONE)return;
  Measure(I,EMeasure::Ops,GapList[I].Safe);
 }
}

void FS47Aftermath::PlaceJump(double Clock,double DistM,const TCHAR* Why)
{
 // As the near gap (StepNearGap): only the clock moves (SpendTime). The OPS clock stands at the minute they came back into the ring;
 // if the taking's own clock still stands, it stays at that, held at least as long as this gap's own would be.
 FS47FreeformSession* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double Minutes=PlaceGapMinutes(F->Seed(),Night);
 // N-91 (s47.body.Budget): what the watch had lost stays until it is set at OPS (the place's night adds no loss of its own)
 if(S47Body::BudgetOn()&&WatchSlowOn())WatchHeld=WatchSlowAt(Clock);
 F->SpendTime(Minutes*60.);
 const double Wake=F->Clock();
 const bool bTakingHeld=PcAt>=0;
 if(!bTakingHeld){PcAt=FMath::Max(0.,Clock);LogOn=0;}
 PcUntil=FMath::Max(PcUntil,Wake+PcDays*AftermathDay);
 FGap G;G.Safe=FMath::Max(0.,Clock);G.Wake=Wake;G.bNear=true;G.bPlace=true;G.Place=TakenWords;KeepGap(G);
 ++PlaceGaps;PlaceGapNight=Night;
 M->RequestAutosave();
 UE_LOG(LogTemp,Display,TEXT("S47: dread: the place keeps minutes, %s to %s (%.1f min), night %d (%d of %d), %.0f m from where they were taken, OPS clock at %s%s"),*DreadHm(G.Safe),*DreadHm(Wake),Minutes,Night,PlaceGaps,PlaceGapMost,DistM,*DreadHm(PcAt),Why);
}

void FS47Aftermath::StepPlaceGap(double Clock)
{
 if(!bHasPlace||!PlaceGapOn()||!M||!M->Freeform){RingWas=-1;return;}
 if(Clock<PlaceTry)return;
 PlaceTry=Clock+1.;
 // only the step from outside into the ring (on foot or in the truck); a load or a new place inside it is not one
 const double Dist=PlaceDistance();
 const bool bIn=Dist>=0&&Dist<=PlaceGapM;
 const bool bEntered=RingEntered(RingWas,bIn);
 RingWas=bIn?1:0;
 if(!PlaceRingFires(bEntered,bIn,bPlaceDeferred))return; // (N-91: a deferred entry fires once inside on a later qualifying night)
 FS47FreeformSession* F=M->Freeform.Get();
 if(!F->RulesLive()||F->InTutorial()||M->ModalOpen()||M->bPausedByMenu||(F->Taken&&F->Taken->Busy())||M->OneAtATime())return;
 if((F->Happenings&&F->Happenings->UneaseLive())||EchoClose(EchoAt,Clock))return;
 const int32 Night=FS47FreeformSession::NightOf(Clock),Taken=TakenOn();
 if(Taken!=TakenPlaceNight)return;
 if(!PlaceGapDue(true,Night,Taken,FS47Happenings::NightHour(Clock),Dist,PlaceGaps,OtherGapHolds(),PlaceGapNight==Night,S47OpenLand::InSaroCore(TakenRoadX,TakenRoadZ)))return;
 // N-91 (s47.body.Budget): no room in the body's budget tonight (the echo still due keeps its slot): the minutes wait for a later night
 // of the three; on the last they come whatever (the jump is the beat, and it is counted below as before)
 if(!BodyMay(S47Body::EBeat::Place,Clock)&&S47Body::CanWait(S47Body::EBeat::Place,Taken,Night))
 {
  // the entry is kept, not spent: still (or again) in the ring on a later night of the three, it fires there
  if(!bPlaceDeferred){UE_LOG(LogTemp,Display,TEXT("S47: body budget: %s waits for a later night (night %d, %d told)"),S47Body::BeatName(S47Body::EBeat::Place),Night,S47Dread30::Live().BodyOn(Night));M->RequestAutosave();}
  bPlaceDeferred=true;
  return;
 }
 bPlaceDeferred=false;
 PlaceJump(Clock,Dist,TEXT(""));
 // a consequence of the taking: recorded on its night (it fills the night as the taking's own do), never asked of the plan; each one its own variant
 const FName Beat(TEXT("PlaceGap"));
 S47Dread30::Record(Night,Beat,S47Dread30::Live().CountOf(Beat));
}

bool FS47Aftermath::DevPlaceGap()
{
 if(!M||!M->Freeform||!PlaceGapOn()||!M->Player||!IsValid(M->Web.Get()))return false;
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 FVector2D At;
 if(!TakenPlace(Night,At))
 {
  // F10 only: as if taken right here last night
  double Rx=0,Rz=0;
  if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Rx,Rz))return false;
  LastTaken=FMath::Max(1.,Clock-AftermathDay);
  NoteTakenPlace(Rx,Rz,TEXT("where I was taken"));
 }
 if(OtherGapHolds()||PlaceGaps>=PlaceGapMost)return false;
 PlaceJump(Clock,FMath::Max(0.,PlaceDistance()),TEXT(" (F10)"));
 return true;
}

FString FS47Aftermath::PlaceReadout() const
{
 if(!PlaceGapOn())return TEXT("off (s47.dread.PlaceGap 0)");
 if(!bHasPlace)return TEXT("no taking's place kept");
 const int32 Night=M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0;
 return FString::Printf(TEXT("taken night %d at %s (road %.0f %.0f), tonight %d, %.0f m off, %d of %d had, OPS clock %s"),TakenPlaceNight,*TakenWords,TakenRoadX,TakenRoadZ,Night,PlaceDistance(),PlaceGaps,PlaceGapMost,PcAt>=0?*DreadHm(PcAt):TEXT("right"));
}

bool FS47Aftermath::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s aftermath: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const TArray<FString> NoNotes;
 Check(NoteFor(0,3*3600,0,NoNotes).IsEmpty()&&!NoteFor(1,3*3600,0,NoNotes).IsEmpty()&&!NoteFor(2,3*3600,0,NoNotes).IsEmpty(),TEXT("only the crab and the tall one leave a line"));
 Check(NoteFor(1,3*3600,NoteChance,NoNotes).IsEmpty()&&NoteFor(2,3*3600,.99f,NoNotes).IsEmpty(),TEXT("most of the time they leave none"));
 Check(NoteFor(2,2*3600+40*60,0,NoNotes)==TEXT("Back at SARO by 02:40. Nothing to report."),TEXT("the tall one's line gives the time they were taken"));
 {
  // Each line once, and then none: however many nights, it never turns into a list.
  TArray<FString> Have;bool bFresh=true;int32 Written=0;
  for(int32 I=0;I<8;++I)
  {
   const FString L=NoteFor(1,0,.1f,Have);if(L.IsEmpty())continue;
   bFresh&=!Have.Contains(L);Have.Add(L);++Written;
  }
  Check(bFresh&&Written==3,TEXT("no line is written twice, and they run out"));
 }
 {
  // Short, and without an explanation: nothing in them names what happened.
  bool bPlain=true;
  for(const int32 Kind:{1,2})for(const float R:{0.f,.15f,.3f})
  {
   const FString L=NoteFor(Kind,0,R,NoNotes);
   bPlain&=!L.IsEmpty()&&L.Len()<=48;
   for(const TCHAR* Word:{TEXT("light"),TEXT("alien"),TEXT("taken"),TEXT("took"),TEXT("lost"),TEXT("remember")})bPlain&=!L.Contains(Word);
  }
  Check(bPlain,TEXT("the lines are short and explain nothing"));
 }
 Check(NextMorning(3*3600)==6*3600&&NextMorning(86400+5*3600)==86400+6*3600&&NextMorning(7*3600)==7*3600&&NextMorning(20*3600)==86400+6*3600,TEXT("the cow goes the morning after, whenever the night ended"));
 {
  // Nothing happened: nothing is saved, and an old save has nothing to come back to.
  FS47Aftermath Quiet(nullptr);Quiet.Begin(S47J::FObj());
  Check(Quiet.Save()->Values.Num()==0&&!Quiet.PcStuck()&&!Quiet.CowOut()&&!Quiet.CowPlanned(),TEXT("an old save or a quiet night has no such field"));
  const auto O=S47J::New();S47J::Set(O,TEXT("pcAt"),3600.);S47J::Set(O,TEXT("pcUntil"),90000.);S47J::Set(O,TEXT("cowFrom"),93600.);S47J::Set(O,TEXT("cowUntil"),300000.);S47J::Set(O,TEXT("cowOut"),true);S47J::Set(O,TEXT("cows"),1);
  FS47Aftermath Back(nullptr);Back.Begin(S47J::Read(S47J::Write(O)));
  Check(Back.PcStuck()&&Back.PcShown()==3600.&&Back.CowOut()&&S47J::Write(Back.Save())==S47J::Write(O),TEXT("a Continue brings back the clock and the cow as they were"));
  const auto Bad=S47J::New();S47J::Set(Bad,TEXT("pcAt"),-5.);S47J::Set(Bad,TEXT("cowFrom"),9.);S47J::Set(Bad,TEXT("cowUntil"),2.);S47J::Set(Bad,TEXT("cowOut"),true);
  FS47Aftermath Broken(nullptr);Broken.Begin(Bad);
  Check(!Broken.PcStuck()&&!Broken.CowOut()&&!Broken.CowPlanned(),TEXT("nonsense in a save means nothing is wrong"));
 }
 {
  // LOOP-R4C: the take comes back the next night at its own minute, saved and loaded; an old save has none, and the line explains nothing
  const double Safe=2*AftermathDay+2*3600.+14*60.;
  const auto E=S47J::New();S47J::Set(E,TEXT("echoAt"),EchoClock(Safe));S47J::Set(E,TEXT("echoSafe"),Safe);S47J::Set(E,TEXT("lastTaken"),Safe);
  FS47Aftermath Echo(nullptr);Echo.Begin(S47J::Read(S47J::Write(E)));
  FS47Aftermath Old(nullptr);Old.Begin(S47J::FObj());
  const FString L=EchoLine(Safe);
  bool bPlain=L.StartsWith(TEXT("02:14"))&&L.Len()<=48;
  for(const TCHAR* Word:{TEXT("light"),TEXT("alien"),TEXT("taken"),TEXT("took"),TEXT("remember")})bPlain&=!L.Contains(Word);
  Check(EchoClock(Safe)==Safe+AftermathDay&&EchoClock(0)<0&&Echo.EchoDue()==Safe+AftermathDay&&Echo.TakenOn()==FS47FreeformSession::NightOf(Safe)&&S47J::Write(Echo.Save())==S47J::Write(E)
   &&Old.EchoDue()<0&&Old.TakenOn()==0&&Old.Save()->Values.Num()==0&&bPlain&&EchoWindow>=10*60.,
   TEXT("LOOP-R4C: the next night at the minute they were taken something comes, with a line in the notes; kept over a Continue, absent in an old save"));
 }
 {
  // PHOTO-02: a lift under way is saved with her plan, and only with her plan.
  const auto Planned=S47J::New();S47J::Set(Planned,TEXT("cowFrom"),93600.);S47J::Set(Planned,TEXT("cowUntil"),300000.);S47J::Set(Planned,TEXT("cows"),1);
  const auto Up=S47J::New();S47J::Set(Up,TEXT("cow"),4);S47J::Set(Up,TEXT("t"),20.);S47J::Set(Planned,TEXT("lift"),Up);
  FS47Aftermath Mid(nullptr);Mid.Begin(S47J::Read(S47J::Write(Planned)));
  Check(Mid.CowLifting().Active()&&S47J::Write(Mid.Save())==S47J::Write(Planned),TEXT("a Continue in the middle of the lift brings the same cow back at the same height"));
  const auto NoPlan=S47J::New();S47J::Set(NoPlan,TEXT("lift"),Up);
  FS47Aftermath Stray(nullptr);Stray.Begin(S47J::Read(S47J::Write(NoPlan)));
  Check(!Stray.CowLifting().Active()&&Stray.Save()->Values.Num()==0,TEXT("a lift without her plan is nothing"));
  Check(FS47CowLift::SelfTest(Lines),TEXT("the lift rules (see the lines above)"));
 }
 // ---- DREAD-HOLE-20261202 ----
 {
  Check(!QuietFor(true,0)&&QuietFor(true,1)&&QuietFor(true,2)&&!QuietFor(false,1)&&!QuietFor(false,5),TEXT("DREAD-HOLE: the first taking keeps its clock and note; from the second the gap is quiet; s47.dread.QuietGap 0 never"));
  bool bWeek3=true;for(int32 N=1;N<=30;++N)bWeek3&=Exact47Due(true,N,false)==(N>=15&&N<=21);
  Check(bWeek3&&!Exact47Due(true,17,true)&&!Exact47Due(false,17,false),TEXT("DREAD-HOLE: the 47-minute gap is due only in week three, once, and never with the switch off"));
  const double Safe=16*AftermathDay+1*3600.+12*60.,Wake=Safe+47*60.;
  const FString Ops=MeasuredLine(EMeasure::Ops,TEXT("the Alderete yard"),Safe,Wake,Safe),Tape=MeasuredLine(EMeasure::Tape,TEXT("the Alderete yard"),Safe,Wake,Wake),Cam=MeasuredLine(EMeasure::Camera,TEXT(""),Safe,Wake,Safe+20*60.);
  Check(GapMinutes(Safe,Wake)==47&&Ops.StartsWith(TEXT("The Alderete yard."))&&Ops.Contains(TEXT("01:12"))&&Ops.Contains(TEXT("01:59"))&&Ops.Contains(TEXT("47 minutes"))&&Tape.Contains(TEXT("47 minutes"))&&Cam.Contains(TEXT("01:32"))&&Cam.StartsWith(TEXT("Out there.")),
   TEXT("DREAD-HOLE: a measured gap says both clocks and the minutes between them, by the OPS clock, the tape counter or the camera's back"));
  bool bClean=true;
  for(const FString& L:{Ops,Tape,Cam,TapeLine(TEXT("the yard"),Safe,Wake,3,false),TapeLine(TEXT("the yard"),Safe,Wake,3,true),AheadLine(FDateTime(1986,11,21),2*3600.+40*60.,TEXT("the church"))})
   for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("taken"),TEXT("light")})bClean&=!L.ToLower().Contains(W);
  Check(bClean,TEXT("DREAD-HOLE: none of the lines names what happened"));
  Check(!TapeErased(true,3,true,5)&&!TapeErased(true,4,false,5)&&!TapeErased(true,4,true,2)&&TapeErased(true,4,true,3)&&!TapeErased(false,4,true,9)&&TapeLine(TEXT("x"),Safe,Wake,3,true).Contains(TEXT("nothing on it"))&&TapeLine(TEXT("x"),Safe,Wake,3,false).Contains(TEXT("footsteps")),
   TEXT("DREAD-HOLE: the hole on tape is erased only from week four, once the mind learns and the player has taped on three nights"));
  Check(AheadLine(FDateTime(1986,11,21),2*3600.+40*60.,TEXT("the church"))==TEXT("FRI NOV 21, 02:40. The church. I was there."),TEXT("DREAD-HOLE: the note ahead is a date, a minute and a place in the player's hand"));
  // the note ahead: tonight's act at one place, past midnight, not too soon; never at SARO, never without a place
  const double Eve=13*AftermathDay+21*3600.;const int32 Night=FS47FreeformSession::NightOf(Eve);
  TArray<FS47HiveEmission> Ems;
  {FS47HiveEmission E;E.Night=Night;E.ActId=TEXT("site_visit");E.PlaceId=TEXT("place:church");E.ActClock=Eve+6*3600.;Ems.Add(E);}
  {FS47HiveEmission E;E.Night=Night;E.ActId=TEXT("door_visit");E.PlaceId=TEXT("place:farm");E.ActClock=Eve+4*3600.;Ems.Add(E);}
  {FS47HiveEmission E;E.Night=Night;E.ActId=TEXT("x");E.PlaceId=TEXT("place:saro");E.bAtSaro=true;E.ActClock=Eve+3.5*3600.;Ems.Add(E);}
  {FS47HiveEmission E;E.Night=Night;E.ActId=TEXT("y");E.PlaceId=TEXT("place:near");E.ActClock=Eve+1800.;Ems.Add(E);}
  {FS47HiveEmission E;E.Night=Night;E.ActId=TEXT("z");E.PlaceId=TEXT("trail:west");E.ActClock=Eve+3.2*3600.;Ems.Add(E);}
  {FS47HiveEmission E;E.Night=Night+1;E.ActId=TEXT("w");E.PlaceId=TEXT("place:mill");E.ActClock=Eve+3*3600.;Ems.Add(E);}
  Check(AheadPick(Ems,Night,Eve)==1&&AheadPick(TArray<FS47HiveEmission>(),Night,Eve)==INDEX_NONE,TEXT("DREAD-HOLE: the note names tonight's first act at a place, past midnight, not at SARO"));
  Check(AheadDue(true,Night,8,1,Eve)&&!AheadDue(true,Night,0,1,Eve)&&!AheadDue(true,Night,8,2,Eve)&&!AheadDue(true,Night,Night,1,Eve)&&!AheadDue(true,Night,8,1,Eve-5*3600.)&&!AheadDue(false,Night,8,1,Eve)&&!AheadDue(true,5,2,0,4*AftermathDay+21*3600.),
   TEXT("DREAD-HOLE: the note comes only after a taking, from week two, once a week, in the evening, not on the taking's night, never with the switch off"));
  Check(AheadArrived(Eve,Eve+600,20,12)&&!AheadArrived(Eve,Eve+AheadWindow+60,20,12)&&!AheadArrived(Eve,Eve,60,12)&&!AheadArrived(Eve,Eve,-1,12)&&!FS47FreeformSession::FieldRecordKey(AheadKey(9))&&FS47FreeformCases::LineForFinding(AheadKey(9))<0&&!AheadKey(9).StartsWith(TEXT("minute_")),TEXT("DREAD-HOLE: being at the place within twenty minutes of the note's minute is a record of its own (no case line, no wind ruled out, no kit opened)"));
  // saved: the gaps, the 47 and the note; an older save has none of it
  FS47Aftermath A(nullptr);A.Begin(S47J::FObj());
  FGap G;G.Safe=Safe;G.Wake=Wake;G.Place=TEXT("the yard");G.Record=TEXT("taken-17-1");G.TapeN=4;G.bErased=true;A.KeepGap(G);
  FGap Done;Done.Safe=Safe;Done.Wake=Wake;Done.bMeasured=true;A.KeepGap(Done); // the first taking's, without a cassette: nothing to keep
  A.MarkExact47();A.Ahead.Night=14;A.Ahead.Act=Eve+6*3600.;A.Ahead.PlaceId=TEXT("church");A.Ahead.Title=TEXT("the church");A.AheadWeek=2;
  FS47Aftermath B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(A.Gaps().Num()==1&&B.Gaps().Num()==1&&B.Gaps()[0].TapeN==4&&B.Gaps()[0].bErased&&!B.Gaps()[0].bMeasured&&B.Exact47Done()&&B.AheadNight()==14&&S47J::Write(A.Save())==S47J::Write(B.Save()),TEXT("DREAD-HOLE: the unmeasured gaps, the 47 and the note ahead survive a Continue"));
  FS47Aftermath Old(nullptr);Old.Begin(S47J::FObj());
  Check(Old.Gaps().IsEmpty()&&!Old.Exact47Done()&&Old.AheadNight()==0&&Old.Save()->Values.Num()==0,TEXT("DREAD-HOLE: an older save has no gaps, no 47 and no note, and saves nothing new"));
  Check(!A.MeasureOps(Safe+5)&&!B.MeasureFrame(Wake+60),TEXT("DREAD-HOLE: a clock or a frame outside the gap measures nothing (and nothing is filed without a game)"));
 }
 // ---- DREAD-QUIET-20261202: the near gap ----
 {
  Check(!NearGapDue(true,14,23,0,false)&&NearGapDue(true,15,23,0,false)&&!NearGapDue(true,16,21.9,0,false)&&NearGapDue(true,26,26.5,1,false)&&!NearGapDue(true,20,23,NearGapMost,false)
   &&!NearGapDue(true,20,23,0,true)&&!NearGapDue(false,20,23,0,false)&&!NearGapDue(true,20,30.5,0,false),
   TEXT("DREAD-QUIET: the near gap from week 3, after 22:00, twice a game at most, never over a clock already standing; s47.dread.NearGap 0 never"));
  bool bSpan=true;for(int32 S=1;S<200;++S){const double Mn=NearGapMinutes(S*7,15+S%14);bSpan&=Mn>=2.&&Mn<=4.;}
  Check(bSpan&&NearGapMinutes(5,17)==NearGapMinutes(5,17),TEXT("DREAD-QUIET: two to four minutes, the same for a seed and a night"));
  const double Safe=17*AftermathDay+1*3600.+40*60.,Wake=Safe+3*60.;
  const FString L=NearLine(Wake,Safe);
  bool bPlain=L.Contains(TEXT("01:40"))&&L.Contains(TEXT("01:43"))&&L.Contains(TEXT("3 minutes"));
  for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("light"),TEXT("came to")})bPlain&=!L.ToLower().Contains(W);
  Check(bPlain,TEXT("DREAD-QUIET: the near gap's line gives both clocks and the minutes, and says nothing of what it was"));
  FS47Aftermath A(nullptr);A.Begin(S47J::FObj());
  FGap G;G.Safe=Safe;G.Wake=Wake;G.bNear=true;A.KeepGap(G);A.NearGaps=1;
  FS47Aftermath B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(B.Gaps().Num()==1&&B.Gaps()[0].bNear&&B.NearGapsHad()==1&&S47J::Write(A.Save())==S47J::Write(B.Save()),TEXT("DREAD-QUIET: a near gap and the count survive a Continue"));
  FS47Aftermath Old(nullptr);Old.Begin(S47J::FObj());
  Check(Old.NearGapsHad()==0&&Old.Save()->Values.Num()==0,TEXT("DREAD-QUIET: an older save has no near gap and saves nothing new"));
  // REVIEW-QUIET (4): near gaps never push a taking's unmeasured gap out
  FS47Aftermath K(nullptr);K.Begin(S47J::FObj());
  FGap Tk;Tk.Safe=Safe-86400.;Tk.Wake=Tk.Safe+40*60.;Tk.Record=TEXT("taken-16-1");K.KeepGap(Tk);
  for(int32 I=0;I<MostGaps+5;++I){FGap Ng;Ng.Safe=Safe+I*3600.;Ng.Wake=Ng.Safe+180.;Ng.bNear=true;K.KeepGap(Ng);}
  int32 Takings=0;for(const FGap& X:K.Gaps())Takings+=X.bNear?0:1;
  Check(K.Gaps().Num()==MostGaps&&Takings==1&&K.Gaps().Last().bNear&&FMath::IsNearlyEqual(K.Gaps().Last().Safe,Safe+(MostGaps+4)*3600.),TEXT("REVIEW-QUIET: a near gap is dropped first (the oldest), never a taking's unmeasured one"));
 }
 // BLACK-MOMENT-20261204 (s47.dread.Blink): the black moment's hole and its count survive a Continue; an older save has neither
 {
  const double Safe=17*AftermathDay+23*3600.+12*60.,Wake=Safe+2*60.;
  FS47Aftermath A(nullptr);A.Begin(S47J::FObj());
  A.KeepBlink(Safe,Wake);A.NoteBlink();
  FS47Aftermath B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(A.PcStuck()&&FMath::IsNearlyEqual(A.PcShown(),Safe)&&B.Gaps().Num()==1&&B.Gaps()[0].bNear&&B.Gaps()[0].Place==FS47DreadBlink::Place&&B.BlinksHad()==1&&B.PcStuck()&&S47J::Write(A.Save())==S47J::Write(B.Save()),
   TEXT("BLACK-MOMENT: the black moment stands the OPS clock, keeps its hole as a near gap with its own words, and both and the count survive a Continue"));
  FS47Aftermath Old(nullptr);Old.Begin(S47J::FObj());
  Check(Old.BlinksHad()==0&&Old.Save()->Values.Num()==0,TEXT("BLACK-MOMENT: an older save has no black moment and saves nothing new"));
  {
   // N-63: the count of rings tonight survives a Continue; an older save has none.
   const auto R=S47J::New();S47J::Set(R,TEXT("lastTaken"),3*3600.);S47J::Set(R,TEXT("ringNight"),11);S47J::Set(R,TEXT("ringN"),2);
   FS47Aftermath RA(nullptr);RA.Begin(R);FS47Aftermath RB(nullptr);RB.Begin(S47J::Read(S47J::Write(RA.Save())));
   Check(RA.RingBacksTonight(11)==2&&RA.RingBacksTonight(12)==0&&RB.RingBacksTonight(11)==2&&S47J::Write(RA.Save())==S47J::Write(RB.Save()),TEXT("N-63: the rings heard tonight survive a Continue, and count only for their own night"));
   FS47Aftermath RZ(nullptr);RZ.Begin(S47J::FObj());Check(RZ.RingBacksTonight(11)==0&&RZ.Save()->Values.Num()==0,TEXT("N-63: an older save has no ring count and saves nothing new"));
  }
  A.KeepBlink(Safe,Safe);
  Check(A.Gaps().Num()==1,TEXT("BLACK-MOMENT: a hole of no length is never kept"));
  OK&=FS47DreadBlink::SelfTest(Lines);
 }
 // ---- N-83 (s47.dread.PlaceGap): the place keeps minutes ----
 {
  // the gates, in parts
  const int32 Tk=17;
  Check(!PlaceGapDue(true,Tk,Tk,23,10,0,false)&&PlaceGapDue(true,Tk+1,Tk,23,10,0,false)&&PlaceGapDue(true,Tk+3,Tk,23,10,0,false)&&!PlaceGapDue(true,Tk+4,Tk,23,10,0,false)&&!PlaceGapDue(true,Tk+1,0,23,10,0,false),
   TEXT("N-83 nights: the place takes minutes only the three nights after the taking, never on its own night, never without one"));
  Check(!PlaceGapDue(true,Tk+1,Tk,21.9,10,0,false)&&PlaceGapDue(true,Tk+1,Tk,22,10,0,false)&&PlaceGapDue(true,Tk+1,Tk,29.5,10,0,false)&&!PlaceGapDue(true,Tk+1,Tk,30.5,10,0,false),
   TEXT("N-83 hours: from 22:00 to the morning"));
  Check(PlaceGapDue(true,Tk+2,Tk,23,PlaceGapM,0,false)&&!PlaceGapDue(true,Tk+2,Tk,23,PlaceGapM+1,0,false)&&!PlaceGapDue(true,Tk+2,Tk,23,-1,0,false),
   TEXT("N-83 ring: within 120 m of where they were taken (on foot or in the truck), nothing off the land"));
  Check(PlaceGapDue(true,Tk+2,Tk,23,10,1,false)&&!PlaceGapDue(true,Tk+2,Tk,23,10,PlaceGapMost,false)&&!PlaceGapDue(true,Tk+2,Tk,23,10,0,false,true)&&!PlaceGapDue(true,Tk+2,Tk,23,10,0,true),
   TEXT("N-83 caps: twice a taking at most, once a night, never with the OPS clock already standing"));
  Check(!PlaceGapDue(true,Tk+2,Tk,23,10,0,false,false,true),TEXT("N-83 SARO: never when the taking's place is in SARO's core"));
  Check(RingEntered(0,true)&&!RingEntered(1,true)&&!RingEntered(-1,true)&&!RingEntered(0,false)&&!RingEntered(1,false),
   TEXT("N-83 edge: only the step from outside into the ring, never a load or a new place already inside it, never standing in it"));
  {
   const double Ec=18*AftermathDay+3*3600.;
   Check(!EchoClose(-1,Ec)&&!EchoClose(Ec,Ec-EchoWindow-60)&&EchoClose(Ec,Ec-EchoWindow+60)&&EchoClose(Ec,Ec+600),TEXT("N-83 echo: not while the take's echo is due or waiting"));
  }
  {
   // the taking's own standing clock does not hold the place back; a near, black-moment or place gap does
   const double Ts=17*AftermathDay+3*3600.;
   const auto H=S47J::New();S47J::Set(H,TEXT("pcAt"),Ts);S47J::Set(H,TEXT("pcUntil"),Ts+AftermathDay+3600.);
   FS47Aftermath Hd(nullptr);Hd.Begin(S47J::Read(S47J::Write(H)));
   FGap Tg;Tg.Safe=Ts;Tg.Wake=Ts+40*60.;Tg.Record=TEXT("taken-17-1");Hd.KeepGap(Tg);
   const bool bTakingFree=Hd.PcStuck()&&!Hd.OtherGapHolds();
   FGap Pg;Pg.Safe=Ts+AftermathDay-5*3600.;Pg.Wake=Pg.Safe+240.;Pg.bNear=Pg.bPlace=true;Hd.KeepGap(Pg);
   const bool bPlaceNotAtClock=!Hd.OtherGapHolds();
   FGap Ng;Ng.Safe=Ts;Ng.Wake=Ts+180.;Ng.bNear=true;Hd.KeepGap(Ng);
   FS47Aftermath Free(nullptr);Free.Begin(S47J::FObj());
   Check(bTakingFree&&bPlaceNotAtClock&&Hd.OtherGapHolds()&&!Free.OtherGapHolds(),TEXT("N-83 OPS clock: a taking's standing clock never holds the place back (night +1 works without a log-on); a near gap at the clock does"));
  }
  bool bOff=true;for(int32 N=Tk;N<=Tk+4;++N)for(double H=20;H<31;H+=.5)bOff&=!PlaceGapDue(false,N,Tk,H,5,0,false);
  Check(bOff,TEXT("N-83 switch: s47.dread.PlaceGap 0 never gives a gap"));
  bool bSpan=true;for(int32 S=1;S<200;++S){const double Mn=PlaceGapMinutes(S*13,16+S%14);bSpan&=Mn>=3.&&Mn<=6.;}
  Check(bSpan&&PlaceGapMinutes(5,18)==PlaceGapMinutes(5,18),TEXT("N-83 minutes: three to six, the same for a seed and a night"));
  const double Safe=18*AftermathDay+22*3600.+31*60.,Wake=Safe+5*60.;
  const FString L=PlaceLine(TEXT("the plaza in Caliche"),Wake,Safe);
  bool bPlain=L.StartsWith(TEXT("The plaza in Caliche. "))&&L.EndsWith(NearLine(Wake,Safe))&&L.Contains(TEXT("22:31"))&&L.Contains(TEXT("22:36"))&&PlaceLine(TEXT(""),Wake,Safe)==NearLine(Wake,Safe);
  for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("light"),TEXT("47")})bPlain&=!L.ToLower().Contains(W);
  Check(bPlain,TEXT("N-83 line: the near gap's line with the place's words, and nothing of what it was"));
  // the place survives a Continue; an older save has none; a new taking forgets it
  const double Taken=17*AftermathDay+3*3600.+12*60.;
  const auto T=S47J::New();S47J::Set(T,TEXT("lastTaken"),Taken);
  FS47Aftermath A(nullptr);A.Begin(S47J::Read(S47J::Write(T)));
  A.NoteTakenPlace(-412.,1860.,TEXT("the plaza in Caliche"));
  const int32 TNight=FS47FreeformSession::NightOf(Taken);
  FGap G;G.Safe=Safe;G.Wake=Wake;G.bNear=true;G.bPlace=true;G.Place=TEXT("the plaza in Caliche");A.KeepGap(G);A.PlaceGaps=1;A.PlaceGapNight=TNight+1;
  FS47Aftermath B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  FVector2D At;FString Words;
  const bool bBack=B.TakenPlace(TNight+1,At,&Words)&&FMath::IsNearlyEqual(At.X,-412.)&&FMath::IsNearlyEqual(At.Y,1860.)&&Words==TEXT("the plaza in Caliche")&&B.PlaceGapsHad()==1
   &&B.Gaps().Num()==1&&B.Gaps()[0].bPlace&&B.Gaps()[0].bNear&&B.Gaps()[0].Place==Words&&S47J::Write(A.Save())==S47J::Write(B.Save());
  Check(bBack,TEXT("N-83 save: the taking's place, the gaps it took and its unmeasured gap survive a Continue"));
  Check(B.TakenPlace(0,At)&&!B.TakenPlace(TNight,At)&&B.TakenPlace(TNight+3,At)&&!B.TakenPlace(TNight+4,At),TEXT("N-83 accessor: TakenPlace(Night) holds the three nights after the taking (0: any night)"));
  FS47Aftermath Old(nullptr);Old.Begin(S47J::Read(S47J::Write(T)));
  Check(!Old.TakenPlace(0,At)&&!Old.TakenPlace(TNight+1,At)&&!Old.Save()->HasField(TEXT("takenAt")),TEXT("N-83 old save: a save without the place has none, and saves none"));
  const auto Stray=S47J::Read(S47J::Write(A.Save()));Stray->SetNumberField(TEXT("lastTaken"),Taken+3*AftermathDay);
  FS47Aftermath C(nullptr);C.Begin(Stray);
  Check(!C.TakenPlace(0,At)&&!C.Save()->HasField(TEXT("takenAt")),TEXT("N-83 stray: a place that is not the last taking's is dropped"));
  FS47Aftermath D(nullptr);D.Begin(S47J::Read(S47J::Write(A.Save())));D.AfterTaken(0,Taken+2*AftermathDay);
  Check(!D.TakenPlace(0,At)&&D.PlaceGapsHad()==0,TEXT("N-83 new taking: forgets the last one's place until it notes its own"));
 }
 { // N-87 (s47.body.WatchSlow)
  const double Taken=17*AftermathDay+3*3600.+12*60.;const int32 TN=FS47FreeformSession::NightOf(Taken);
  const double Eve=TN*AftermathDay+18*3600.; // 18:00 of night +1
  Check(WatchSlowMinutes(Taken,Eve-1,0)==0&&WatchSlowMinutes(Taken,Eve+59,0)==0&&WatchSlowMinutes(Taken,Eve+3600,0)==3&&WatchSlowMinutes(Taken,Eve+2*3600,0)==6&&WatchSlowMinutes(Taken,Eve+3*3600,0)==9,TEXT("N-87: nothing before 18:00 of night +1, then 3 minutes an hour"));
  Check(WatchSlowMinutes(Taken,Eve+20*3600,0)==WatchMost&&WatchSlowMinutes(Taken,Eve+30*3600,0)==WatchMost,TEXT("N-87: twelve minutes at most"));
  Check(WatchSlowMinutes(Taken,Eve+9*3600,Eve+9*3600)==0&&WatchSlowMinutes(Taken,Eve+11*3600,Eve+9*3600)==6&&WatchSlowMinutes(Taken,Eve+9*3600,Eve+10*3600)==0,TEXT("N-87: right after it is set it is 0, and it starts losing again the next hour"));
  Check(WatchSlowMinutes(Taken,(TN+2)*AftermathDay+8*3600.+60,0)==0&&WatchSlowMinutes(Taken,(TN+3)*AftermathDay,0)==0&&WatchSlowMinutes(Taken,Eve+3600,0,false)==0&&WatchSlowMinutes(0,Eve+3600,0)==0&&WatchSlowMinutes(-1,Eve+3600,0)==0,TEXT("N-87: none after night +2, none with the switch at 0, none without a taking"));
  // N-91 (s47.body.Budget): from 18:00 of night +2 instead, so the echo's night (+1) has no slow watch; the end is the same
  const double Eve2=Eve+AftermathDay;
  Check(WatchSlowMinutes(Taken,Eve+5*3600,0,true,2)==0&&WatchSlowMinutes(Taken,Eve2-1,0,true,2)==0&&WatchSlowMinutes(Taken,Eve2+3600,0,true,2)==3&&WatchSlowMinutes(Taken,Eve2+4*3600,0,true,2)==WatchMost
   &&WatchSlowMinutes(Taken,(TN+2)*AftermathDay+8*3600.+60,0,true,2)==0&&WatchSlowMinutes(Taken,Eve+5*3600,0,true,1)==WatchSlowMinutes(Taken,Eve+5*3600,0),
   TEXT("N-91: with the budget the watch starts losing at 18:00 of night +2 (none on night +1, the echo's), 3 an hour, 12 at most, none after night +2"));
  Check(WatchShown(9,true,true,9)==9&&WatchShown(12,true,true,9)==9&&WatchShown(9,true,true,0)==0&&WatchShown(9,true,false,0)==9&&WatchShown(9,false,true,0)==9,
   TEXT("N-91: on the place's night the watch keeps what it had lost when the place jumped (no jump back, no new loss) until set at OPS; other nights and the switch 0 as before"));
  Check(PlaceRingFires(true,true,false)&&!PlaceRingFires(false,true,false)&&PlaceRingFires(false,true,true)&&!PlaceRingFires(false,false,true),
   TEXT("N-91: a ring entry deferred by the body's budget is kept: inside the ring later it fires without a new step in; outside it waits"));
  const FString L=WatchLine(9);bool bPlain=L==TEXT("Your watch is 9 minutes slow. You set it by the station clock.")&&WatchLine(1).Contains(TEXT("1 minute slow"));
  for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("dale"),TEXT("47")})bPlain&=!L.ToLower().Contains(W);
  Check(bPlain,TEXT("N-87: the line"));
  const auto T=S47J::New();S47J::Set(T,TEXT("lastTaken"),Taken);S47J::Set(T,TEXT("watchSet"),Eve+9*3600.);
  FS47Aftermath W(nullptr);W.Begin(S47J::Read(S47J::Write(T)));
  Check(S47J::Num(W.Save(),TEXT("watchSet"))==Eve+9*3600.,TEXT("N-87: watchSet round trip through Save/Begin only (no live clock here)"));
  FS47Aftermath Fresh(nullptr);Fresh.Begin(S47J::Read(S47J::Write(S47J::New())));
  Check(!Fresh.Save()->HasField(TEXT("watchSet")),TEXT("N-87: an older save saves none"));
 }
 OK&=S47Nosebleed::SelfTest(Lines); // N-73
 return OK;
}
