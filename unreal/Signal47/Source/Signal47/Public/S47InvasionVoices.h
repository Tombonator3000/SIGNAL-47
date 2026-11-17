#pragma once
#include "CoreMinimal.h"
#include "S47AlienAI.h"

class US47Audio;

// INVASION-VOICES-20261116 (Tom 16 Nov: «Monsters, Boss & Zombies er 'stemmer' som kanskje kan brukes til INVASION på aliens»).
// The aliens' own voices in INVASION: worked from Tom's bought takes by Tools/music/invasion_voices.py (never a take as it is),
// staged outside Git in Content/Audio/Raw/sound_design/invasion_voices/ with manifest.json. Per kind (the Pale One's clicks and
// breath, the small Roswell's quicker ones, the Tall One's deep growl, the crab's scrape and chirp, the Nordic's low harmonic tone,
// the Cosmic one's glassy ring) four events, two takes each. Heard from where the body stands: further off quieter and duller,
// past VoiceReach not at all, and never more than MostVoices at once (a death or an attack takes the place of the oldest lesser
// one). Without the staged files nothing here plays and the shooter keeps its own stand-ins (alienRadio, alien_hit, alien_death).
namespace S47InvasionVoice
{
 enum class EEvent : uint8 { Notice, Attack, Hit, Death, Num };
 inline constexpr int32 MostVoices=4, Takes=2;
 inline constexpr double VoiceReach=48., NearM=8., Gap=.35; // metres; Gap: one body's voices no closer together (seconds)
 SIGNAL47_API const TCHAR* KindFile(S47AlienAI::EKind K);   // "pale", "small", "tall", "crab", "nordic", "cosmic"
 SIGNAL47_API const TCHAR* EventFile(EEvent E);             // "notice", "attack", "hit", "death"
 // The Buf key of a take ("iv:pale_hit_1"): the file's name without .wav.
 SIGNAL47_API FString Key(S47AlienAI::EKind K, EEvent E, int32 Take);
 // How a voice is heard at Dist metres: a gain over the panner's own (1 near, 0 at VoiceReach) and the air's low-pass (Hz).
 inline double DistanceGain(double Dist) { const double T=FMath::Clamp((Dist-NearM*2.5)/(VoiceReach-NearM*2.5),0.,1.); return 1.-T*T*(3.-2.*T); }
 inline double AirLp(double Dist) { return FMath::Lerp(9000.,1600.,FMath::Clamp((Dist-NearM)/(VoiceReach-NearM),0.,1.)); }
 // A death or an attack may take the place of a notice or a hit when all the voices are speaking; never the other way round.
 inline int32 Rank(EEvent E) { return E==EEvent::Death?3:E==EEvent::Attack?2:E==EEvent::Hit?1:0; }
 // AMBIENT2-20261116 (Tom 16 Nov: the INVASION voices in ordinary play too): Freeform's figures (S47AlienAI's Freeform use) speak
 // sparingly: at most one voice in FreeformGap seconds, FreeformChance of the times they could, at FreeformScale of INVASION's
 // level, and not from nearer than FreeformNearM (a voice out in the dark, never in your ear), with the same distance and air.
 inline constexpr double FreeformGap=25., FreeformChance=.5, FreeformScale=.6, FreeformNearM=6.;
 inline bool FreeformMay(double Now, double LastSaid, double Dist, double Roll) { return Now-LastSaid>=FreeformGap&&Dist>=FreeformNearM&&Dist<VoiceReach&&Roll<FreeformChance; }
 // LOOP-R4C (the horror critic): the first voice of a game is never in front of you: FirstFromM or more off, and out of sight (Look,
 // how squarely the player faces it, 0 away .. 1 straight at it, under FirstLookMax: behind or well off to the side).
 inline constexpr double FirstFromM=15., FirstLookMax=.2;
 inline bool FreeformFirstMay(double Dist, double Look) { return Dist>=FirstFromM&&Look<FirstLookMax; }
}

class SIGNAL47_API FS47InvasionVoices
{
public:
 // Reads manifest.json and its files into the audio's buffers (keys iv:...); false: none staged.
 bool Load(US47Audio* Audio);
 void Drop();
 bool Loaded() const { return Keys.Num()>0; }
 // A body of kind K at At (three metres; Ear: where the player hears from) says E. Now: the shooter's clock. False: not voiced
 // (no take, too far, the body spoke a moment ago, or every voice is busy with something weightier). Small ones speak higher.
 bool Say(S47AlienAI::EKind K, S47InvasionVoice::EEvent E, const FVector& At, const FVector& Ear, double Now, int32 Body, double Scale=1.);
 int32 Speaking(double Now) const;
 static bool SelfTest(TArray<FString>& Lines);
private:
 TWeakObjectPtr<US47Audio> Au;
 TArray<FString> Keys;
 TMap<FString, double> Seconds;
 struct FVoice { double Until=0; int32 Rank=0, Body=-1; TSharedPtr<class FS47BufferSourceNode> Src; };
 TArray<FVoice> Live;
 TMap<int32, double> LastBy;
 int32 Turn=0;
 // the slot a new voice of rank R takes at Now: a free one, else the oldest of a lower rank; INDEX_NONE: none
 int32 Slot(double Now, int32 R) const;
};
