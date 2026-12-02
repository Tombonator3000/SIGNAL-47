#pragma once
#include "CoreMinimal.h"
#include "S47WebAudio.h"
#include "S47HiveMark.h"

class US47Audio;

// ALIEN-VOICES-20261118 (Tom, 18 November: «aliens skal ha noe stemmer/lyder som skulle vært implementert»). Until now a body out
// there made no sound of its own: the set's hiss and crackle (FS47EncounterSound), a low tone cue that was not placed, the bought
// hits, and the signatures on tape (S47AlienKinds). Now each kind breathes and moves where it stands, so that it is heard before it
// is seen (felt, not fired):
//   Grey     the small ones (glimpses, the door, the loop outside, the errand, a farm visit of kind 0, the indoor peek): quick, shallow,
//            wet breaths through a small nose, close to (16 m), and now and then a dry chitter of clicks that ends higher, as if
//            it asked. Spatial, from where it stands.
//   Tall     the Tall One (a farm visit of kind 2, the screen, the light of a taking): a hum under the floor, 17 Hz with its 34 and 51,
//            two tones beating and a faint octave for small speakers, from 45 m; and close (under 10 m) a long breath in that sinks
//            as it fills and stops dead, with no breath out.
//   Pale     the Pale One and the crab (a farm visit of kind 1, the hunter): quick rasping breath, low, from 22 m.
//   Contact  the moment it answers (CE-3, CE-4; the made voice at the door stays FS47EncounterSound::Talk): a made almost-voice,
//            a throat too slow, mouths no person makes, each syllable swelled, cut and lifted. No words, no real person's voice.
//   Bleed    the same almost-voice as the walkie or the CB picks it up when one is near, from night 5 (near contact's night): squelch,
//            a piece of it in the set's band breaking up, squelch (FS47EncounterSound::Bleed, under the radio slider).
// Everything is made here in code, the same on every machine; nothing bought (the bought library's monster voices are not used:
// the game never says what they are). Tools/alienvoice/alien_voice.py is the ear's copy (keep in step).
enum class ES47AlienVoice : uint8 { Grey, Tall, Pale, Num };
// Every appearance of one the game has. The table in FS47FieldRadio::AlienSources gives each a place each frame (its body);
// the moments call S47AlienVoice::Moment. SelfTest fails when one is missing from both.
enum class ES47Appearance : uint8
{
 Glimpse,      // the small Roswells of the night's glimpses (FS47Glimpses' individuals)
 DoorVisit,    // the one at SARO's door (FS47DoorVisit)
 DoorLoop,     // the one that circles outside (FS47DoorLoop)
 GreyErrand,   // the errand at a building (FS47GreyErrand)
 FarmRoswell,  // a farm visit of kind 0 (FS47FarmSite)
 FarmPale,     // a farm visit of kind 1: the crab, the Pale One's body
 FarmTall,     // a farm visit of kind 2: the Tall One (before its body, the warning on the place has its kind's voice)
 ScreenTall,   // the Tall One at the PC screen (FS47ScreenTall)
 Hunter,       // the hunter of SC04/SC08/SC11 and the horror threat: the Pale One
 IndoorPeek,   // the one that looks in (FS47IndoorDread)
 Taken,        // the figure when one is taken (FS47Taken)
 Contact,      // CE-3 and CE-4: it answers (a moment, S47AlienVoice::Moment)
 WalkieAnswer, // CE-5: channel 3 answers the keys (a moment)
 Num
};

namespace S47AlienVoice
{
 // The clips, made once and kept (deterministic).
 enum class EClip : uint8 { GreyBreath, GreyChitter, TallHum, TallInhale, PaleRasp, ContactVoice, RadioBleed, Num };
 SIGNAL47_API int32 Variants(EClip Clip);
 SIGNAL47_API const TCHAR* ClipName(EClip Clip);
 // The clip itself, mono at 48 kHz, levelled. Variant wraps. Made on the calling thread if Prewarm has not made it yet.
 // Prewarm: every clip made once on a worker thread (about 2 s of audio maths), so that the game thread never waits for one;
 // Ready: that one is made. The bodies' voices start a bed only once its clip is ready.
 SIGNAL47_API void Prewarm();
 SIGNAL47_API bool Ready(EClip Clip,int32 Variant=0);
 SIGNAL47_API TSharedPtr<FS47AudioBuffer> Clip(EClip Clip,int32 Variant=0);
 SIGNAL47_API void Render(EClip Clip,int32 Variant,TArray<float>& Out);

 // Which body voice an appearance has (Num: none, a moment only), and whether it is a moment (Contact, WalkieAnswer).
 SIGNAL47_API ES47AlienVoice VoiceOf(ES47Appearance Who);
 SIGNAL47_API bool IsMoment(ES47Appearance Who);
 SIGNAL47_API const TCHAR* Name(ES47Appearance Who);
 // How far it is heard (m), and full from Near (m). Every reach is longer than the sight it comes before.
 SIGNAL47_API double Reach(ES47AlienVoice Voice);
 SIGNAL47_API double Near(ES47AlienVoice Voice);
 // 0 to 1 by distance: 1 inside Near, 0 at Reach, smooth.
 SIGNAL47_API double Heard(ES47AlienVoice Voice,double DistM);
 // Near contact's night (Tom 17 November: near contact rare before 22 and from night 5): the set's bleed waits for it.
 inline constexpr int32 BleedFromNight=5;

 // A moment, once, placed at At (unset: at the player). Contact: the almost-voice. WalkieAnswer: the bleed through the set.
 // False when the audio is not running. Counted (Moments) for the self-test and the log.
 SIGNAL47_API bool Moment(US47Audio* Audio,ES47Appearance Who,TOptional<FVector> AtThree={},double Strength=1.);
 SIGNAL47_API int32 Moments(ES47Appearance Who);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// One per player (FS47FieldRadio keeps it): the bodies' own voices, at most one bed of each kind (the nearest), the one-shots at
// any of them near. Step each frame with what is out there; it fades itself in and out.
class SIGNAL47_API FS47AlienVoices
{
public:
 struct FBody { FVector At=FVector::ZeroVector; ES47Appearance Who=ES47Appearance::Num; bool bHunting=false; };
 FS47AlienVoices()=default;
 ~FS47AlienVoices();
 FS47AlienVoices(const FS47AlienVoices&)=delete;
 FS47AlienVoices& operator=(const FS47AlienVoices&)=delete;
 // Eye: the listener (Three metres). bHeld: a menu, a cinematic: everything fades out quickly and nothing new starts.
 void Step(US47Audio* Audio,const FVector& Eye,const TArray<FBody>& Bodies,double Dt,bool bHeld);
 void Reset();
 // 0 to 1: how near the nearest body is, as its voice hears it (the set's bleed asks it).
 double Nearest() const { return NearestNow; }
 // What sounds now, for the self-test and F10: the bed's level of each kind, the one-shots started.
 bool BedPlaying(ES47AlienVoice V) const { return Beds[FMath::Clamp(int32(V),0,int32(ES47AlienVoice::Num)-1)].Src.IsValid(); }
 // Seconds a bed is kept after it has gone quiet, then freed.
 static constexpr double FreeAfter=4.;
 double BedLevel(ES47AlienVoice V) const { return Beds[FMath::Clamp(int32(V),0,int32(ES47AlienVoice::Num)-1)].Level; }
 int32 Shots() const { return NShots; }
 // HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md W9): set by the owner before Step (S47HiveMark::ForAct, the sound channel):
 // when shown, the greys' clicks carry the motif, the pale one's breath has a double pulse (two of the three) and the tall one's inhale
 // comes as only the three (the fourth beat is the silence after). MarkPlayed: one of them played in the last Step (for NoteShown).
 S47HiveMark::FMark Mark;
 bool MarkPlayed() const { return bMarkPlayed; }
private:
 struct FBed { TSharedPtr<FS47BufferSourceNode> Src; TSharedPtr<FS47GainNode> Gain; TSharedPtr<FS47PannerNode> Pan; double Level=0,NextShot=0,GoneSince=-1; };
 FBed Beds[int32(ES47AlienVoice::Num)];
 TSharedPtr<FS47AudioContext> Context;
 TWeakObjectPtr<US47Audio> Owner;
 double NearestNow=0; int32 NShots=0; uint32 Turn=0;
 bool bMarkPlayed=false;
 // When: seconds from now; Rate: the playback rate (unset: a little random as before); Dur: only this long of it (unset: all)
 void Shot(US47Audio* A,S47AlienVoice::EClip Clip,const FVector& At,double Gain,double Rolloff,double When=0,double Rate=-1,double Dur=-1);
 // The motif's beats as shots of Clip at At (Period between them; Piece: seconds of the clip a beat). False: a variant it needs is not
 // made yet (Prewarm makes every variant on its worker; nothing is built on the game thread for the mark): the caller plays as before.
 bool MarkShots(US47Audio* A,S47AlienVoice::EClip Clip,S47HiveMark::EVoice V,const FVector& At,double Gain,double Rolloff,double Period,double Piece);
};
