#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
struct FS47Sound;

// TAPE-20261108 (Tom, 8 November: "kassettspiller og opptak ... noen ganger er det noe på båndet du ikke hørte"). The portable recorder on
// the desk by the array's PC is the station's field recorder. Take it off the desk, record with U (S47Keys "tape") out in the night, bring it back and
// play the cassette on the desk.
//
// What is on the tape is what really sounded near the microphone while it ran: every recording the game played there, at its
// distance, under cassette hiss and the wind. Sometimes there is more. When something was out there (FS47Omen: a real source, never a
// roll) within what a microphone picks up, but too far or too faint for the player to notice anything (no flicker, no silence), the
// tape has it, at the moment it was nearest: a low hum, a pulse, something like voices too far off to make out. Nothing says what it
// is. Played back past that moment on the desk, it becomes a field record: the night log, the case file and Dr. Ward's assessment read
// it (FS47Predecessor counts the tapes with something on them). Freeform only; saved under "tape".
class FS47Tape
{
public:
 explicit FS47Tape(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;

 struct FSound{float At=0;FString Name;float Gain=1,Rate=1,Lp=0;};
 struct FTake
 {
  int32 N=0,Day=0;double Clock=0;FString Where;bool bOutdoors=true;float Seconds=0;
  double RoadX=0,RoadZ=0;bool bPlaced=false; // where it ran, road-local metres (the case board's place for it)
  TArray<FSound> Sounds;
  FString Odd;float OddAt=-1,OddGain=0; // what is on it that nobody heard: its sound, where on the tape, how loud
  // EVIDENCE-DOSSIER slice 2 (14 November): which one it was, where the source knew (S47Dossier::KindOfOmen: a site visit's kind, the
  // small ones' bodies, at the door and the window): the dossier's id ("roswell", "pale", "tall"); empty for anything else. Played
  // back, it is that one's own signature (S47AlienKinds::Render) in place of the plain sound. Saved as "oddKind"; older tapes have none.
  FString OddKind;
  bool bPlayed=false,bOddHeard=false;
 // N-71 (s47.body.SelfSource): the odd is the player's own (S47SelfSource::Id): heard back and logged, never in the records, never paid,
 // never counted (OddHeardCount). Saved as "oddSelf" (only when true).
 bool bSelf=false;
  // DREAD-HOLE-20261202 (s47.dread.GapTape, WriteHole): a span of the take with nothing on it, not even the hiss; -1: none. Saved as
  // "blankFrom"/"blankTo" (optional: older tapes have none).
  float BlankFrom=-1,BlankTo=-1;
  bool InBlank(float T) const{return BlankFrom>=0&&T>=BlankFrom&&T<BlankTo;}
  // SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape): a take the player never made: the recorder on the dresser ran while they slept
  // (AddUnbidden). Saved as "unbidden"; not a cassette the player bought for the week (FS47FreeformSession's tape cost skips it).
  bool bUnbidden=false;
 };
 // One side of a C-60: about two minutes as the player lives them, half an hour of the night's clock.
 static constexpr float SideSeconds=120;
 static constexpr int32 MostTakes=12,MostSounds=400;
 bool Carried() const{return bCarried;}
 // FIX-20261110 (Tom, point 8): the recorder's place is the dresser in the hall inside the visitor entrance (Config/Props/saro.json
 // "hallDresser"); in a build without that model it is back on the desk by the array's PC. What it is called follows where it is.
 bool InHall() const{return bHall;}
 const TCHAR* Top() const{return bHall?TEXT("dresser"):TEXT("desk");}
 const TCHAR* Where() const{return bHall?TEXT("on the dresser in the hall"):TEXT("on the desk by the array's PC");}
 bool Recording() const{return bRec;}
 // TAPE-LULL-20261124 review: the running take's own start on the session's clock and its number (-1 and 0 when nothing records), so a
 // stop and a fresh start are told apart by the tape itself, whoever looks and however seldom.
 double RecordingSince() const{return bRec?Rec.Clock:-1.;}
 int32 RecordingTake() const{return bRec?Rec.N:0;}
 bool Playing() const{return PlayIndex!=INDEX_NONE;}
 const TArray<FTake>& Takes() const{return Kept;}
 // Tapes played back with something on them nobody heard out there: what Dr. Ward's assessment counts.
 int32 OddHeardCount() const;
 // The key (S47Keys "tape"): start or stop recording. False: nothing to record with.
 bool ToggleRecord();
 // The desk: take the recorder, put it back, play a cassette, stop it.
 void UseDesk();
 bool PlayTake(int32 Index);
 void StopPlay();
 // The microphone: US47Audio calls this for every recording it plays while the tape runs (US47Audio::Tap).
 void Heard(const FString& Name,const FS47Sound& O);
 // DREAD-HOLE-20261202 (S47Aftermath.h, s47.dread.GapTape; FS47Taken::Apply): the time away written onto the running take from now on.
 // Block's sounds (At: seconds from now, within Span) go in at their places, in order; the take is held open to the end of it (a stop
 // before then still keeps it whole); squeezed to fit what is left of the side. bBlank: nothing at all over Span (sounds heard in it
 // are dropped, the hiss stops on playback). False: not recording, or less than MinHole seconds left on the side.
 static constexpr float MinHole=8.f;
 bool WriteHole(const TArray<FSound>& Block,float Span,bool bBlank);
 // Pure: where a clip at At goes in Sounds (after any at the same time), so the take stays in order of its times.
 static int32 SortedSlot(const TArray<FSound>& Sounds,float At);

 // ---------- the pure rules (tested) ----------
 // How loud a sound this far from the microphone is on the tape (0 to 1 of its own gain): close is as loud, far is faint, past 70 m nothing.
 static float GainAt(double Metres);
 // The tape has what the player did not notice: something within the microphone's reach (Sense, widened) while the player's own
 // reading (Level, what makes the lamp flicker) stayed low.
 static bool Unheard(double Sense,double Level);
 // N-71 (s47.body.SelfSource): the player's own odd is due on a recording now: a night after the taking (S47SelfSource::SelfDue) and not
 // yet given for that taking (GivenFor, SelfOddFor). Pure but for the switch.
 static bool SelfOddDue(int32 TakenNight,int32 Night,int32 GivenFor);
 // What it sounds like on the tape, from the kind of thing it was: a buffer the game has. Never words.
 static FString OddSound(const FString& SourceId);
 // N-61 (s47.save.TapeLive): a running take is saved as a finished one. 0: only finished tapes.
 static bool LiveOn();
 static FString OddWords(const FString& Sound);
 // EVIDENCE-DOSSIER slice 2: the words for a known one's signature (the table's TAPE column, as heard); else OddWords(Sound).
 static FString OddWordsOf(const FString& Sound,const FString& KindId);
 // Played back far enough past it to have heard it through: then it is in the record (and in its file, when the kind is known).
 static bool HeardThrough(double PlayT,float OddAt){return OddAt>=0&&PlayT>=OddAt+4;}
 // FELT-0212 (s47.field.TapeFeel): the stop's words: something the meter took on its own is on the tape, or only what was heard.
 // HORROR-MEMORY-20261202 (s47.signal.ArrivalQuiet; critique 15): bQuiet: the caught stop says only "The meter jumped. Nothing I heard."
 static FString StopLine(int32 N,const FString& Counter,const FString& Top,bool bCaught,bool bQuiet=false);
 // HORROR-MEMORY-20261202 (s47.hive.EchoQuiet "taped"; critique 14): the receiver's monitor plays back the player's own last cassette,
 // EchoLead seconds before its meter kick to EchoTail after (its sounds, through the monitor's small speaker), the kick at the same
 // counter: the recorder's needle (S47FieldInstruments) and a tick on the pad. Nothing is said. False: no cassette, or one is playing.
 static constexpr float EchoLead=6.f,EchoTail=4.f;
 bool PlayEcho();
 bool Echoing() const{return EchoIndex!=INDEX_NONE;}
 // The needle while it echoes (0 to 1), -1: not echoing. The receiver's TUNE zoom shows it.
 float EchoLevel() const;
 // Where on a cassette its meter kicked: where the tape took what was not heard, else its loudest sound, else its middle. Pure.
 static float EchoKickAt(const FTake& Tk);
 // SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape, default 1; 0: no take is ever added while the player sleeps, as before).
 // From week 3 (night 15), once a game (twice with s47.dread.Rhythm), a rest at the station with the recorder on the dresser (not
 // carried, nothing recording, playing or echoing on it): the cassette has one take more than the player made, dated in the middle of
 // the sleep (SleepClock), in "the hall": breathing close to the microphone, then steps coming nearer (FS47Taken::SleepTapeCues). Its
 // own seeded draw (S47NightTally::DrawWith, SaltSleepTape), and through the dread ledger (row SleepTape) on the sleep's night and hour:
 // not on a barred night, not on a night that had the night operator's take or any other signature beat. Odd stays empty: it is never
 // paid as evidence. FS47FreeformSession::WaitUntil calls AfterSleep after every rest at the station.
 static bool SleepTapeOn();
 static constexpr uint32 SaltSleepTape=0x534c5450u; // 'SLTP' (S47NightTally's rule: one salt a call site)
 static constexpr double SleepMin=2*3600.;          // a sleep of two hours or more
 static constexpr int32 SleepFromNight=15;          // week 3
 static constexpr float SleepChance=.55f;
 // Pure: when in a sleep from From to To the take is dated (Draw 0 to 1: from a third to two thirds of the way through).
 static double SleepClock(double From,double To,float Draw);
 // Pure: the own gates (the ledger asked after): night, hour (22:00 to 06:00, FS47Happenings::NightHour), the sleep's length, how many the
 // game has had (one, two with the rhythm) and the draw.
 static bool SleepTapeDue(int32 Night,double Hour,double Slept,int32 Had,bool bRhythm,float Draw);
 // A take nobody made, after the last one: N the next number, outdoors false, Odd empty. False (nothing changed): a take is recording
 // (a running take is never touched), the cassette is full (MostTakes: nothing of the player's is taped over), no sounds, or Span not
 // within MinHole to SideSeconds.
 bool AddUnbidden(double Clock,const TArray<FSound>& Sounds,float Span,const FString& Where);
 bool AfterSleep(double From,double To);
 int32 UnbiddenCount() const{return Unbidden;}
 // F10 "rest now (sleep tape)": the next AfterSleep skips the night, the hour, the count, the draw and the ledger (not the recorder's
 // own state), and needs only half an hour of sleep.
 void DevSleepTape(bool bOn){bForceSleep=bOn;}
 // F10 and tests.
 void DevGive();
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 bool bCarried=false,bRec=false,bHooked=false,bKeyed=false,bHall=false;
 TArray<FTake> Kept;
 int32 Next=1;
 int32 Unbidden=0;bool bForceSleep=false; // SLEEP-TAPE-20261205: takes made while the player slept this game (saved "slept"); the F10 force (not saved)
 // The take being recorded.
 FTake Rec;
 mutable int32 LiveLogged=0; // N-61: the take whose save was logged
 // N-71 (s47.body.SelfSource): the taking's night whose self odd is on a tape already (once for its two nights). Saved as "selfOddFor".
 int32 SelfOddFor=0;
 static constexpr double SelfOddAfter=5; // seconds into the first recording of those nights
 double RecT=0,SenseTry=0,BestSense=0;
 FString BestSource,BestKind; // BestKind: EVIDENCE-DOSSIER slice 2, the dossier's id for the source at its nearest, when known
 // FELT-0212 (s47.field.TapeFeel): the meter's level (what the microphone hears now, falling back) and its kick when the tape takes
 // what the player did not hear (not saved: a take's own moment)
 float MeterLevel=0,MeterKick=0;
 // The take being played on the desk.
 int32 PlayIndex=INDEX_NONE,PlayNext=0;
 double PlayT=0;
 bool bOddPlayed=false;
 // HORROR-MEMORY-20261202: the echo on the monitor (not saved)
 int32 EchoIndex=INDEX_NONE,EchoNext=0;double EchoT=0,EchoEnd=0;float EchoKick=0,EchoNeedle=0;bool bEchoKicked=false;
 void StepEcho(double Dt);
 TSharedPtr<uint8> Life;
 float HoleEnd=0;        // DREAD-HOLE-20261202: the running take is held open to here (WriteHole)
 bool bBlankHush=false;  // DREAD-HOLE-20261202: playing inside a blank span, the hiss stopped
 bool Hook();
 void Show();
 FVector Desk() const;
 FVector Ear() const;
 void Finish();
 TArray<FTake> TakesToSave(int32& NextOut) const; // N-31 (s47.save.TapeTake)
 void OpenDesk();
 FString PlaceTitle() const;
};
