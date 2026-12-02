#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "S47WebAudio.h"
class US47Main;
class US47Audio;

// SOUND-SPACE-20261202 (sound audit item 12, s47.audio.UnderBed): a low rumble under everything while something dangerous is near.
// Brown noise band-passed to about 24..40 Hz with a sub sine (28..40 Hz, lower the worse it is) and its 2nd harmonic for small
// speakers, breathing on a slow LFO. Its level is the dread (the strongest of FS47Omen::Level, what is out there by distance, and
// the field radio's encounter bed, FS47FieldRadio::DreadNow): silent under FloorDread, ducked under speech (a call, Dale on the set).
// On the ambience bus (the vacuum before a scare takes it too), not on the safety bed. Made only while wanted; let go after a quiet
// while. Made sound, no recordings. Freeform only. s47.audio.UnderBed 0: none (as before).
namespace S47UnderBed
{
 constexpr double FloorDread=.08,MaxLevel=.3,SpeechDuck=.3,LfoHz=.06,LowHz=28.,HighHz=40.;
 double LevelFor(double Dread01,bool bSpeech,bool bOn); // the bed's level (pure): 0 at no dread, off, or under FloorDread
 double FreqFor(double Dread01);                        // the sub's pitch: HighHz at the floor .. LowHz at full dread
 double Breath(double Seconds);                         // the slow LFO's factor, 0.7..1
 double DreadOf(US47Main* M);                           // the dread now, 0..1 (0 outside a live Freeform game)
 bool Enabled();                                        // s47.audio.UnderBed

 // DREAD-SETS-20261202 (horror critique 2, weakness 5; s47.audio.UnderBedDrift 1): the bed is no longer a danger meter. It comes and goes
 // on its own slow schedule (DriftPresence: two slow swells, present about a third of the time, on an empty night as on a bad one) at a
 // pitch that wanders by itself (DriftFreq, 28..40 Hz, never the danger's). Before something real it goes completely silent: a hush
 // before the last step of a ladder (S47Felt::Hush, 1.5 to 2.5 s ahead), a source only coming (its sign before it), or the dread past
 // DropDread drop it to nothing at once (DropTau) and hold it silent HoldAfter seconds after the last of them: the silence is the tell,
 // not the rumble. Still ducked under speech. 0: the level and the pitch follow the dread, as before (LevelFor, FreqFor).
 constexpr double DropDread=.45,HoldAfter=20.,DropTau=.12,DriftShare=.75;
 bool DriftOn();                                            // s47.audio.UnderBedDrift
 double DriftPresence(double Seconds,uint32 Seed);          // pure, 0..1: its own schedule, nothing of the danger
 double DriftFreq(double Seconds,uint32 Seed);              // pure: its own pitch, 28..40 Hz
 struct FDrift { double Silent=0; };                        // seconds of held silence left
 // pure: the drifting bed's level now (bBefore: a hush, a coming source; Dread past DropDread counts the same)
 double DriftLevel(FDrift& S,double Seconds,uint32 Seed,double Dread01,bool bBefore,bool bSpeech,double Dt);
 bool BeforeOf(US47Main* M);                                // a hush, a source only coming, or a planned act due near the player, now
 // A contact that posts no omen before it: the hive's plan knows when each of tonight's acts is due (FS47HiveEmission::ActClock) and
 // where (a place, SARO, or wherever the player is). Due within DueLead real seconds (the game clock's own pace measured as it runs)
 // and near the player (DueNearM of its place, SARO while there, anywhere for an act with no place): silent, from then until DueAfter
 // real seconds past it. Unknown: the dread past DropDread is still the instant drop.
 constexpr double DueLead=2.5,DueAfter=12.,DueNearM=250.;
 bool ActDue(double NowClock,double ActClock,double GameRate,bool bNear); // pure

 // One bed on one audio.
 class SIGNAL47_API FBed
 {
 public:
  void Set(US47Audio* A,double Level,double Freq,double Tau=.6);
  void Stop(US47Audio* A,float Fade=1.f);
  bool Running() const { return Out.IsValid(); }
  double Want() const { return WantNow; }
  double QuietFor=0;
 private:
  TSharedPtr<FS47GainNode> Out;
  TSharedPtr<FS47OscillatorNode> Sub,Second;
  TSharedPtr<FS47BufferSourceNode> Noise;
  TWeakObjectPtr<US47Audio> For;
  double WantNow=-1,FreqNow=-1;
  void Build(US47Audio* A);
 };

 void Step(US47Main* M,double Dt); // every frame (from S47IndoorAudio::Step)
 bool SelfTest(TArray<FString>& Lines);
}
