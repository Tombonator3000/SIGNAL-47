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
