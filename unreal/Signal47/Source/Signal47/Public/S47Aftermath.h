#pragma once
#include "CoreMinimal.h"
#include "S47Body.h"
#include "S47CowLift.h"
#include "S47Json.h"
class US47Main;
struct FS47HiveEmission;
class FS47DreadBlink;

// Freeform only: small things that are a little wrong after a night with them, and put themselves right. Nothing here
// moves the clock, a job or a payment, and nothing here can hold anything up. Without one of these nights the save has no
// field at all, and everything is as it always was.
//
// The workstation's clock stands at the last time the player is sure of, until they have been on OPS a few seconds or a
// day has gone. A cow is gone from the pasture from the next morning, for a few days. A line sits in the player's own
// notes that they did not write: no slip, no sound, and no word about it ever. PHOTO-02: if the player stands out at the pasture
// the night she is to go, after 02:00, she can be seen to go (S47CowLift); otherwise it stays as quiet as it was.
class FS47Aftermath
{
public:
 explicit FS47Aftermath(US47Main* Main):M(Main),Lift(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 // Kind as FS47Taken has it: 0 Roswell, 1 crab, 2 tall. SafeClock is the last time they are sure of.
 void AfterTaken(int32 Kind,double SafeClock);
 void AfterFarmVisit(double Clock);
 // LOOP-R4C (the horror critic, 16 November): the take comes back. The next night, at the clock it took them (SafeClock), something
 // is sure to happen where they are (FS47Happenings::EchoUnease), and a thought goes in the notebook. EchoWindow: how long past its
 // minute it may still come; past that, only the thought.
 static double EchoClock(double SafeClock){return SafeClock>0&&FMath::IsFinite(SafeClock)?SafeClock+86400.:-1.;}
 static FString EchoLine(double SafeClock);
 static constexpr double EchoWindow=20*60.;
 double EchoDue() const{return EchoAt;}
 // The night the player was last taken (FS47FreeformSession::NightOf of SafeClock), 0 never.
 int32 TakenOn() const;
 // N-73 (s47.body.Nosebleed, S47Nosebleed.h): strange lights came within reach; with a figure seen near (S47Body::NearMeeting) it is what makes the nose bleed again
 // in the three nights after a taking. DevNose: F10, brings it on tonight at once. Nothing here is saved: the record it keeps is.
 void NoseLight();
 bool DevNose();
 FString NoseReadout() const;

 bool PcStuck() const{return PcAt>=0;}
 double PcShown() const{return PcAt;}
 bool CowOut() const{return bCowOut;}
 bool CowPlanned() const{return CowFrom>0;}
 FString CowFindingId() const;
 const FString& LastLine() const{return Line;}
 // PHOTO-02 (N1110): the cow lifted before the player's eyes (S47CowLift); the photo desk asks whether it is really up there to be seen.
 const FS47CowLift& CowLifting() const{return Lift;}

 // What is decided, apart from the game. Have: the notes as they stand; a line already there is not written twice.
 static FString NoteFor(int32 Kind,double SafeClock,float Roll,const TArray<FString>& Have);
 // The morning after a night that ended at this clock: 06:00, or now if it is already past that. Evenings: the next day's.
 static double NextMorning(double Clock);
 static bool SelfTest(TArray<FString>& Lines);

 static constexpr double LogOnSeconds=6,PcDays=1;
 static constexpr float NoteChance=.4f,CowChance=.5f;
 static constexpr int32 MaxCows=2;
 // Tests: the dice, -1 for the usual. A developer run draws none unless a test asks, so older fixtures stay as they were.
 void TestDice(float Note,float Cow){TestNote=Note;TestCow=Cow;}

 // ---- DREAD-HOLE-20261202 (horror master plan, slice B: the hole) ----
 // The station's honest records disagree with the player. Each part behind its own switch, 1 by default; 0 = exactly as before.
 //  s47.dread.QuietGap  From the second taking on (the first stays as it was, the lesson) nothing tells the gap: the waking toast says
 //                      only where they come to, and the taking's record (kept, as the station's rules count it) has no clock in it. The
 //                      gap is written, and paid as a field record, only when the player sets two clocks side by side: their watch
 //                      against the OPS clock still standing at the last sure time (logging on, LogOnSeconds), the tape counter (the
 //                      gap's cassette played back, s47.dread.GapTape) or the camera's back (a frame dated inside the gap, developed).
 //                      An unmeasured gap is never filed and pays nothing. Once in week three, one gap is exactly 47 minutes.
 //  s47.dread.GapTape   (FS47Taken::Apply writes it.) Kept here: which cassette has the hole on it; played back, a record for Dr. Ward.
 //  s47.dread.AheadNote After the first taking, once a week from week two, in the evening: a line in the player's own notes in their
 //                      own hand, dated tomorrow, naming a place and a minute of tonight's planned act (S47Hive, read only). Being
 //                      there at that minute is the best record a night can give (its own record, paid twice).
 static bool QuietGapOn();
 static bool GapTapeOn();
 static bool AheadNoteOn();
 enum class EMeasure:uint8{Ops,Tape,Camera};
 struct FGap
 {
  double Safe=0,Wake=0;  // the last clock sure of, the waking
  FString Place,Record;  // the taking's place words, its record's key ("taken-...")
  int32 TapeN=0;         // the cassette that ran through it (FS47Tape::FTake::N), 0 none
  bool bErased=false;    // the tape has nothing on it over the gap
  bool bMeasured=false;  // the gap is already written (the first taking's own note, or measured since)
  bool bTapeFiled=false; // its cassette has been played back and filed
  bool bNear=false;      // DREAD-QUIET-20261202: a near gap (a hunt got away from), not a taking
  bool bPlace=false;     // N-83: the place of a taking took it (also bNear); measured, the near line with Place's words; never paid
 };
 static constexpr int32 MostGaps=8;
 // ---- pure (tested) ----
 static bool QuietFor(bool bOn,int32 TakenBefore){return bOn&&TakenBefore>=1;}
 static bool Exact47Due(bool bOn,int32 Night,bool bDone){return bOn&&!bDone&&Night>=15&&Night<=21;}
 static int32 GapMinutes(double Safe,double Wake){return FMath::Max(0,FMath::RoundToInt((Wake-Safe)/60.));}
 static FString MeasuredLine(EMeasure How,const FString& Place,double Safe,double Wake,double Shown);
 static FString TapeLine(const FString& Place,double Safe,double Wake,int32 TapeN,bool bErased);
 // The span on tape is gone (no wind, no breath, nothing) from week four once the mind has learned the player tapes everything.
 static bool TapeErased(bool bOn,int32 Week,bool bHiveLearns,int32 TapedNights){return bOn&&Week>=4&&bHiveLearns&&TapedNights>=3;}
 static FString AheadLine(const FDateTime& Date,double ActClock,const FString& Title);
 static int32 AheadPick(const TArray<FS47HiveEmission>& Ems,int32 Night,double Now);
 static bool AheadDue(bool bOn,int32 Night,int32 TakenOn,int32 LastWeek,double Clock);
 static bool AheadArrived(double Now,double Act,double Dist,double Radius){return Dist>=0&&Dist<=Radius+25.&&FMath::Abs(Now-Act)<=AheadWindow;}
 static constexpr double AheadWindow=20*60.;
 // its own key: not the land's same-minute question (minute_yes_ would rule out the wind and open the direction finder), paid here
 static FString AheadKey(int32 Night){return FString::Printf(TEXT("ahead-minute-%d"),Night);}
 // ---- DREAD-QUIET-20261202 (s47.dread.NearGap; horror critique 2, 7: the gap needed a taking, so a careful player never met it) ----
 // From week 3, after 22:00, when a hunt ends with the player got away (FS47FarmSite's aftermath arming), on a ledger night ("NearGap",
 // twice a game at most): the clock jumps two to four minutes with no fade and no word, the OPS clock stands at the minute they got
 // clear (as after a taking), and the gap is written only when measured (MeasureOps), in its own plain line. Never paid with
 // s47.dread.Quiet. 0 = none.
 static bool NearGapOn();
 static constexpr int32 NearGapMost=2;
 static constexpr double NearGapFromHour=22.;
 static bool NearGapDue(bool bOn,int32 Night,double NightHour,int32 Had,bool bClockStuck);
 static double NearGapMinutes(int32 Seed,int32 Night);
 static FString NearLine(double Wake,double Shown);
 int32 NearGapsHad() const{return NearGaps;}
 // A dread beat's trace (S47Dread30::QuietTrace: dread_, gap-, gaptape-, ahead-) with s47.dread.Quiet: kept with no find sound
 // (FS47FreeformSession::RecordEvidence asks; S47Freeform.cpp does not include the ledger)
 static bool QuietFind(const FString& Id);
 // ---- N-83 (s47.dread.PlaceGap): the place keeps minutes ----
 // In the PlaceNights after a taking, from 22:00, back within PlaceGapM of where they were taken (on foot or in the truck: the player's
 // road position, S47OpenLand::RoadOf), on the step into the ring only, the clock jumps three to six minutes with no fade and no word,
 // and the OPS clock stands at the minute they came into the ring (as after a near gap; if the taking's own clock still stands, it stays
 // at that, held long enough for this one too, and logging on measures each gap by its own minute). Written only when measured
 // (MeasureOps, MeasureFrame), in the near gap's line with the taking's place words; never paid. PlaceGapMost a taking, once a night;
 // never at SARO's core, with another gap holding the OPS clock, in a one-at-a-time moment, an unease or near the take's echo. A
 // consequence of the taking in the ledger ("PlaceGap": Record, never in a night's plan). 0 = none.
 static bool PlaceGapOn();
 static constexpr int32 PlaceGapMost=2,PlaceNights=3;
 static constexpr double PlaceGapM=120.;
 // bOtherHeld: a near, black-moment or place gap holds the OPS clock (a taking's own clock does not count)
 static bool PlaceGapDue(bool bOn,int32 Night,int32 TakenOn,double NightHour,double DistM,int32 Had,bool bOtherHeld,bool bHadTonight=false,bool bSaroCore=false);
 static bool RingEntered(int8 Was,bool bIn){return Was==0&&bIn;} // Was: -1 not yet known (a load, a new place), 0 outside, 1 inside
 // N-91 (s47.body.Budget): an entry the body's budget deferred is kept: inside the ring on a later qualifying night it fires without a new step in
 static bool PlaceRingFires(bool bEntered,bool bIn,bool bDeferred){return bEntered||(bDeferred&&bIn);}
 static bool EchoClose(double EchoDueAt,double Clock){return EchoDueAt>0&&Clock>=EchoDueAt-EchoWindow;} // the take's echo due within its window or waiting
 static double PlaceGapMinutes(int32 Seed,int32 Night);
 static FString PlaceLine(const FString& Place,double Wake,double Shown);
 // S47Taken, after AfterTaken: where the taking happened in road terms and its place words. Kept whatever the switch (N-87 and N-89 read
 // it), saved ("takenAt"); a new taking forgets the last one's; an older save has none, and then nothing comes.
 void NoteTakenPlace(double RoadX,double RoadZ,const FString& Words);
 // The last taking's place (road terms, S47OpenLand::RoadOf) and its words: true when it left one and Night is one of the PlaceNights
 // after it (Night<=0: any night since).
 bool TakenPlace(int32 Night,FVector2D& OutRoad,FString* OutWords=nullptr) const;
 int32 PlaceGapsHad() const{return PlaceGaps;}
 // F10: as if taken here last night (when no taking's place is live), and the place takes its minutes now.
 bool DevPlaceGap();
 FString PlaceReadout() const;
 // ---- BLACK-MOMENT-20261204 (s47.dread.Blink, S47DreadBlink.h) ----
 // The black moment's hole: the OPS clock stands at Safe until logged on, and the gap is kept as a near gap with the place words
 // FS47DreadBlink::Place (measured, it is written in the black moment's own line). The game's count is saved ("blinks").
 void KeepBlink(double Safe,double Wake);
 int32 BlinksHad() const{return Blinks;}
 void NoteBlink(){++Blinks;}
 FS47DreadBlink* DreadBlink() const{return Blink.Get();}
 // ---- N-63 (s47.body.RingBack, S47TakenWake.h) ----
 // The nights after a taking, the ringing comes back in silence. The count tonight is saved ("ringNight", "ringN"); this is
 // the count for this night (0 when it is another night's).
 int32 RingBacksTonight(int32 Night) const{return RingNight==Night?RingN:0;}
 void DevRingBack();
 // ---- live ----
 void KeepGap(const FGap& Gap);
 // A clock set beside the watch: the OPS clock that showed Shown, a cassette (its N), a frame dated FrameClock. True: a gap was written.
 bool MeasureOps(double Shown);
 bool MeasureFrame(double FrameClock);
 bool Exact47Done() const{return bExact47;}
 void MarkExact47(){bExact47=true;}
 const TArray<FGap>& Gaps() const{return GapList;}
 int32 AheadNight() const{return Ahead.Night;}
 // ---- N-62 HANDS-REMEMBER-20261205 (s47.body.Aftershake, S47Body.h) ----
 // The hands' floor: from the last taking (LastTaken), a figure seen near (S47Gaze's records: S47Body::NearMeeting), a cup (the
 // fatigue's cups going up) and a real sleep (its hours awake going down). Saved (nearShake, coffeeUntil, sleptAt); S47Body::SetShake
 // each step for the beam, the finder, the photo hand and the notebook.
 void NoteNearMeeting(double Clock,const FString& Id,double DistM);
 double BodyFloor() const;
 FString BodyReadout() const;
 // F10: the clocks as a test sets them (negative: left as they are)
 void BodyDevSet(double NearClock,double CoffeeTill,double Slept){if(NearClock>=0)NearShakeAt=NearClock;if(CoffeeTill>=0)CoffeeUntil=CoffeeTill;if(Slept>=0){SleptAt=Slept;bLegacyHands=false;}}
 double TakenClock() const{return LastTaken;}
 // ---- N-87 (s47.body.WatchSlow) ----
 // From 18:00 of the night after a taking, for two nights, the watch on the screen loses 3 minutes an hour (12 at most); the real clock,
 // the OPS clock, the printer and the radio stay right. Sitting at OPS for LogOnSeconds sets it (WatchSetAt, saved "watchSet").
 static bool WatchSlowOn();
 static constexpr int32 WatchMost=12,WatchNights=2,WatchPerHour=3;
 static constexpr double WatchToastHold=3.; // seconds the watch toast waits when the OPS log-on lands the same frame
 bool bOpsLoggedNow=false;int32 WatchPending=0;double WatchHold=0;
 static constexpr double WatchFromHour=18.;
 // FromNight: the night after the taking it starts on (1; N-91's s47.body.Budget: 2, so the night of the echo has no slow watch)
 static int32 WatchSlowMinutes(double TakenClock,double Clock,double SetAt,bool bOn=true,int32 FromNight=1);
 static int32 WatchFromNight(){return S47Body::BudgetOn()?2:1;}
 // N-91: what the watch shows: on the night the place kept minutes (with the budget) no new loss, but what it had lost when the place
 // jumped stays (Held) until it is set at OPS; else Raw
 static int32 WatchShown(int32 Raw,bool bBudget,bool bPlaceNight,int32 Held){return bBudget&&bPlaceNight?FMath::Max(0,Held):Raw;}
 static FString WatchLine(int32 Slow);
 int32 WatchSlowNow() const;
 bool DevWatchSlow();
 FString WatchReadout() const;
 // ---- N-91 BODY-BUDGET-20261205 (s47.body.Budget, S47Body.h) ----
 // BodyMay: may the beat be told now (the ledger's count tonight, the echo's kept slot, the waking's one; bWake: asked in a waking)?
 // Always true with the switch or the ledger off and off the three nights. BodyTold: it is told (the ledger's row on its night, the
 // waking taken). BodyTell: both, with a log line when it is held back (Then: what happens instead, "waits" or "told without words").
 bool BodyMay(S47Body::EBeat B,double Clock,bool bWake=false) const;
 void BodyTold(S47Body::EBeat B,double Clock,bool bWake=false);
 bool BodyTell(S47Body::EBeat B,double Clock,bool bWake=false,const TCHAR* Then=TEXT("told without words"));
 bool BodyHad(S47Body::EBeat B,int32 Night) const;
 FString BudgetReadout() const;
private:
 double WatchSetAt=0,WatchSit=0;
 void StepWatch(double Dt,double Clock);
 int32 WatchSlowAt(double Clock) const; // N-91: WatchShown for this clock
 int32 WatchHeld=0; // N-91: the watch's loss when the place jumped (saved "watchHeld"), until set at OPS
 void WatchSayNow(int32 Slow,double Clock);
 double NearShakeAt=0,CoffeeUntil=0,SleptAt=0,LastAwake=-1,LastCups=-1,GazeSeenTo=0,GazeLoadAt=0; // N-62: the gaze records looked at so far, and the load (FPlatformTime)
 FString ShakeWhy;
 // a save from before N-62 with a taking in it (lastTaken, no sleptAt): slept since (SleptAt just past it), and saved as it came
 bool bLegacyHands=false;
 void StepBody(double Clock);
 struct FAhead{int32 Night=0;double Act=0;FString PlaceId,Title;};
 TArray<FGap> GapList;
 bool bExact47=false;
 FAhead Ahead;
 int32 AheadWeek=0;
 double AheadTry=0;
 bool Measure(int32 Index,EMeasure How,double Shown);
 void StepTape();
 void StepAhead(double Clock);
 int32 NearGaps=0;bool bNearArmedWas=false; // DREAD-QUIET-20261202
 int32 Blinks=0;TSharedPtr<FS47DreadBlink> Blink; // BLACK-MOMENT-20261204
 void StepNearGap(double Clock);
 // N-83 (s47.dread.PlaceGap)
 bool bHasPlace=false;double TakenRoadX=0,TakenRoadZ=0,PlaceTry=0;FString TakenWords;int32 TakenPlaceNight=0,PlaceGaps=0,PlaceGapNight=0;bool bPlaceDeferred=false; // (N-91: saved "wait")
 void StepPlaceGap(double Clock);
 int8 RingWas=-1;
 double PlaceDistance() const;
 bool OtherGapHolds() const;
 void MeasurePlaceSince(double Shown);
 void PlaceJump(double Clock,double DistM,const TCHAR* Why);
 void StepRing(double Dt,double Clock);
 int32 RingNight=0,RingN=0;double RingQuiet=0,RingCool=0; // N-63 (the last two are not saved)

 US47Main* M=nullptr;
 double PcAt=-1,PcUntil=0,LogOn=0;
 double CowFrom=0,CowUntil=0;
 bool bCowOut=false,bCowNoted=false;
 FS47CowLift Lift;
 int32 Cows=0;
 FString Line;
 double EchoAt=-1,EchoSafe=0,LastTaken=0,EchoTry=0; // LOOP-R4C
 int32 NoseLightNight=0;double NoseTry=0; // N-73
 void StepNose(double Clock);
 bool BleedTonight(int32 Night) const;
 bool Bleed(double Clock,const TCHAR* What,double DistM);
 float TestNote=-1,TestCow=-1;
 void StepEcho(double Clock);
 float Roll(float Test) const;
 void StepCow(double Clock);
 void StepLift(double Dt,double Clock);
 bool CowWatched() const;
};
