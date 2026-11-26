#pragma once
#include "S47WebAudio.h"
#include "S47CosmicDSP.h"

// Non-diegetic music texture. Reference recordings never become receiver evidence.
class SIGNAL47_API FS47CosmicAmbient : public FS47AudioNode
{
public:
    explicit FS47CosmicAmbient(const TSharedRef<FS47AudioContext>& InCtx);
    // Duck (0 to 1): the texture keeps playing at that part of its level (the receiver PC, FS47Score::MusicDuck). No reference
    // recording starts under a duck, so nothing that sounds like a signal comes in under the search.
    void Set(const FString& Cue, bool bHeld, double Duck = 1.);
    double Level() const { return Synth.Gain(); }
    void Pause(bool On);
    // Key: the bank's name (nasa_earth_chorus, nasa_cassini_jupiter are the approved mix's two references, COSMIC-MIX2-20261126)
    void AddReference(const TSharedPtr<FS47AudioBuffer>& Buffer, const FString& Key = FString());
    // COSMIC-MIX2-20261126: the NASA astronaut radio clips (unreal/ArtSource/Audio/AstronautNight, public domain) as staged in
    // Content/Audio/Raw/cosmic by Tools/cosmic-ambient/stage_astronaut.py; absent: the mix plays without its far voice. Returns how many.
    int32 LoadVoices(const FString& Dir = FString());
    void AddVoice(const TSharedPtr<FS47AudioBuffer>& Buffer);
    void AddVoices(const TArray<TSharedPtr<FS47AudioBuffer>>& Buffers);
    // reads and decodes Content/Audio/Raw/cosmic/*.wav (or Dir) without touching any node or lock
    static TArray<TSharedPtr<FS47AudioBuffer>> LoadVoiceBuffers(const FString& Dir = FString());
    bool VoicesTried() const { return bVoicesTried; }
    // s47.audio.CosmicMix2 (1: Tom's approved mix, cosmic-astronaut-v3.wav; 0: the layer as it was)
    static bool Mix2On();
    // s47.audio.CosmicMix2Gain in dB (default S47Cosmic::Mix2::GameGainDb: as loud overall as the old layer)
    static float Mix2GainDb();
    static bool SelfTest(TArray<FString>& Lines);
    static bool Mix2SelfTest(TArray<FString>& Lines);
    static bool RenderPreview(const FString& Path);
protected:
    virtual void Process(int64 Quantum) override;
private:
    S47Cosmic::Synth Synth;
    S47Cosmic::Mix2 Mix;
    bool bVoicesTried = false;
    int32 ForceMix2 = -1; // the self test's own choice; -1: the console variable
    TSharedPtr<FS47AudioBuffer> Mix2Refs[2];
    TArray<TSharedPtr<FS47AudioBuffer>> Voices;
    void RefreshMix2Clips();
    TArray<TSharedPtr<FS47AudioBuffer>> References;
    int32 NextReference = 0, ActiveReference = INDEX_NONE;
    double Cursor = 0, NextAt = 37;
    bool bListening = true;
};
