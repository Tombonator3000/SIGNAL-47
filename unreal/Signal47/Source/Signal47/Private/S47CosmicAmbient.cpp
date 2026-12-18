#include "S47CosmicAmbient.h"
#include "S47Score.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"

namespace
{
TAutoConsoleVariable<int32> CVarS47CosmicMix2(TEXT("s47.audio.CosmicMix2"), 1,
    TEXT("COSMIC-MIX2-20261126 (Tom approved cosmic-astronaut-v3.wav): 1 the cosmic layer's hiss 13 dB down and low-passed at 1.8 kHz, a quiet start "
         "(5 % until 6 s after it becomes audible, full by 16 s), the Earth chorus and Cassini at the approved levels, and the NASA astronaut "
         "radio clips now and then as a far voice; 0 the layer as it was."), ECVF_Default);

TAutoConsoleVariable<float> CVarS47CosmicMix2Gain(TEXT("s47.audio.CosmicMix2Gain"), float(S47Cosmic::Mix2::GameGainDb),
    TEXT("COSMIC-MIX2-20261126: dB on the whole mix2 layer (bed, NASA references and voices together, v3's balance kept). The default makes it as "
         "loud overall as the old layer (preview.py --game-level); trim to taste. Clamped to -40..+24."), ECVF_Default);

S47Cosmic::Clip View(const TSharedPtr<FS47AudioBuffer>& B)
{
    if (!B.IsValid() || B->Length() <= 0 || B->NumberOfChannels() < 1) return {};
    return { B->GetChannelData(0), B->GetChannelData(B->NumberOfChannels() > 1 ? 1 : 0), int64_t(B->Length()), double(B->SampleRate()) };
}
}

FS47CosmicAmbient::FS47CosmicAmbient(const TSharedRef<FS47AudioContext>& InCtx)
    : FS47AudioNode(InCtx), Synth(InCtx->SampleRate), Mix(InCtx->SampleRate) {}

bool FS47CosmicAmbient::Mix2On() { return CVarS47CosmicMix2.GetValueOnAnyThread() != 0; }

float FS47CosmicAmbient::Mix2GainDb()
{
    const float Db = CVarS47CosmicMix2Gain.GetValueOnAnyThread();
    return FMath::IsFinite(Db) ? FMath::Clamp(Db, -40.f, 24.f) : float(S47Cosmic::Mix2::GameGainDb);
}

void FS47CosmicAmbient::AddReference(const TSharedPtr<FS47AudioBuffer>& Buffer, const FString& Key)
{
    FS47AudioContext::FBatch Batch(*Ctx);
    if (Buffer && Buffer->Length() > 0 && References.Num() < 3 && !References.Contains(Buffer)) References.Add(Buffer);
    const int32 Slot = Key == TEXT("nasa_earth_chorus") ? 0 : Key == TEXT("nasa_cassini_jupiter") ? 1 : INDEX_NONE;
    if (Slot != INDEX_NONE && Buffer && Buffer->Length() > 0) { Mix2Refs[Slot] = Buffer; RefreshMix2Clips(); }
}

void FS47CosmicAmbient::AddVoice(const TSharedPtr<FS47AudioBuffer>& Buffer)
{
    FS47AudioContext::FBatch Batch(*Ctx);
    if (Buffer && Buffer->Length() > 0 && Voices.Num() < 16 && !Voices.Contains(Buffer)) { Voices.Add(Buffer); RefreshMix2Clips(); }
}

void FS47CosmicAmbient::RefreshMix2Clips()
{
    // under the caller's batch: the views point into buffers this node holds
    Mix.SetReferences({ View(Mix2Refs[0]), View(Mix2Refs[1]) });
    std::vector<S47Cosmic::Clip> V;
    for (const auto& B : Voices) V.push_back(View(B));
    Mix.SetVoices(V);
}

int32 FS47CosmicAmbient::LoadVoices(const FString& InDir)
{
    // Disk and decoding first, without the context's lock (FBatch holds the render); only AddVoices takes it.
    const TArray<TSharedPtr<FS47AudioBuffer>> Loaded = LoadVoiceBuffers(InDir);
    AddVoices(Loaded);
    return Loaded.Num();
}

void FS47CosmicAmbient::AddVoices(const TArray<TSharedPtr<FS47AudioBuffer>>& Buffers)
{
    FS47AudioContext::FBatch Batch(*Ctx);
    bVoicesTried = true;
    for (const auto& B : Buffers)
        if (B && B->Length() > 0 && Voices.Num() < 16 && !Voices.Contains(B)) Voices.Add(B);
    RefreshMix2Clips();
}

TArray<TSharedPtr<FS47AudioBuffer>> FS47CosmicAmbient::LoadVoiceBuffers(const FString& InDir)
{
    TArray<TSharedPtr<FS47AudioBuffer>> Out;
    const FString Dir = InDir.IsEmpty() ? FPaths::ProjectContentDir() / TEXT("Audio/Raw/cosmic") : InDir;
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.wav")), true, false);
    Files.Sort();
    for (const FString& F : Files)
    {
        TArray<uint8> Bytes;
        if (Out.Num() >= 16 || IFileManager::Get().FileSize(*(Dir / F)) > 16 * 1024 * 1024 || !FFileHelper::LoadFileToArray(Bytes, *(Dir / F))) continue;
        auto B = S47Wa::DecodeWav(Bytes);
        if (B.IsValid() && B->Length() > 0) Out.Add(B);
    }
    return Out;
}

void FS47CosmicAmbient::Set(const FString& Cue, bool bHeld, double Duck)
{
    FS47AudioContext::FBatch Batch(*Ctx);
    S47Cosmic::State S;
    if (Cue == TEXT("night") || Cue == TEXT("calm")) S = {.55, .55, .2};
    else if (Cue == TEXT("eerie")) S = {.65, .3, .65};
    else if (Cue == TEXT("tension")) S = {.5, .15, .9};
    else if (Cue == TEXT("dawn")) S = {.45, .9, .1};
    else if (Cue == TEXT("drive")) S = {.35, .6, .2};
    else if (Cue == TEXT("recovery")) S = {.35, .7, .25};
    // Town, motel and action keep their established identity. Unknown cues stay silent.
    // D76-RECEIVER (Tom, d76: the music went all but silent at the receiver PC): ducked, the texture stays faintly there instead
    // of the hold it had there; the reference recordings wait as under a hold.
    const double D = FMath::IsFinite(Duck) ? FMath::Clamp(Duck, 0., 1.) : 1.;
    bListening = bHeld || S.Level == 0 || D < 1.;
    if (bHeld || D <= 0.) S.Level = 0;
    else S.Level *= D;
    if (bListening)
    {
        ActiveReference = INDEX_NONE; Cursor = 0;
        NextAt = Synth.Seconds() + 37; // No new reference immediately after a listening hold.
    }
    Synth.Set(S);
}

void FS47CosmicAmbient::Pause(bool On)
{
    FS47AudioContext::FBatch Batch(*Ctx);
    Synth.Pause(On);
}

void FS47CosmicAmbient::Process(int64 Quantum)
{
    Out.Zero(2);
    if (ForceMix2 > 0 || (ForceMix2 < 0 && Mix2On()))
    {
        // COSMIC-MIX2-20261126: the synthesis alone is the bed; the references and voices are mixed after it (S47Cosmic::Mix2)
        const float Trim = float(FMath::Pow(10., double(Mix2GainDb()) / 20.));
        for (int32 I = 0; I < S47Quantum; ++I)
        {
            float BL, BR; Synth.Next(BL, BR);
            Mix.Next(BL, BR, Synth.Gain(), !bListening, Synth.Paused(), Out.D[0][I], Out.D[1][I]);
            Out.D[0][I] *= Trim; Out.D[1][I] *= Trim;
        }
        return;
    }
    for (int32 I = 0; I < S47Quantum; ++I)
    {
        if (!Synth.Paused() && !bListening && References.Num() && Synth.Seconds() >= NextAt && ActiveReference == INDEX_NONE)
        {
            ActiveReference = NextReference++ % References.Num(); Cursor = 0;
            NextAt = Synth.Seconds() + 61 + (NextReference * 17 % 29);
        }
        double L = 0, R = 0;
        if (!Synth.Paused() && ActiveReference != INDEX_NONE)
        {
            const auto& B = References[ActiveReference];
            const int32 At = int32(Cursor);
            if (At < B->Length())
            {
                const int32 Next = FMath::Min(At + 1, B->Length() - 1);
                const double Fraction = Cursor - At;
                // Original playback rate; soft edge fade only, no loops or evidence gating.
                const double Edge = FMath::Min(1., FMath::Min(Cursor / B->SampleRate(), (B->Length() - Cursor) / B->SampleRate()));
                auto Sample = [&](int32 Channel)
                {
                    const float* Data = B->GetChannelData(Channel);
                    return Edge * FMath::Lerp(double(Data[At]), double(Data[Next]), Fraction);
                };
                L = Sample(0); R = Sample(B->NumberOfChannels() > 1 ? 1 : 0);
                Cursor += B->SampleRate() / double(Ctx->SampleRate);
            }
            else { ActiveReference = INDEX_NONE; Cursor = 0; }
        }
        Synth.Next(Out.D[0][I], Out.D[1][I], L, R);
    }
}

// COSMIC-MIX2-20261126: the approved mix through the real graph, the old layer beside it for the hiss.
bool FS47CosmicAmbient::Mix2SelfTest(TArray<FString>& Lines)
{
    auto Run = [](int32 Mode, double Seconds) -> double
    {
        auto C = FS47AudioContext::Make(48000);
        auto Node = MakeShared<FS47CosmicAmbient>(C); Node->ForceMix2 = Mode; Node->Connect(C->Destination);
        Node->Set(TEXT("night"), false);
        float Samples[S47Quantum * 2]; double Energy = 0; int64 Count = 0;
        for (int32 I = 0; I < int32(Seconds * 48000 / S47Quantum); ++I)
        { C->Render(Samples, S47Quantum, 2); for (float X : Samples) { Energy += double(X) * X; ++Count; } }
        Node->Disconnect(); C->Close();
        return 10. * FMath::LogX(10., Energy / FMath::Max<int64>(1, Count) + 1e-20);
    };
    // The bed from 20 to 26 s (full level after the quiet start) against the old layer's: 13 dB and the low-passes down.
    const double Old26 = Run(0, 26), New26 = Run(1, 26);
    const double Old6 = Run(0, 6), New6 = Run(1, 6);
    // measured with the trim as set (s47.audio.CosmicMix2Gain); the balance checks take it out again
    const double Trim = Mix2GainDb(), Bed6 = New6 - Trim, Bed26 = New26 - Trim;
    const double First6 = Bed6 + 20. * FMath::LogX(10., S47Cosmic::Mix2::Listen);
    const bool QuietOk = Bed6 < Old6 - 30. && First6 < -45. && Bed26 < Old26 - 4.;
    Lines.Add(FString::Printf(TEXT("%s cosmic mix2: quiet start, first 6 s %.1f dB against the old layer before the %.1f dB trim (%.1f dBFS at the v3 listening scale, under -45), first 26 s %.1f dB"),
        QuietOk ? TEXT("PASS") : TEXT("FAIL"), Bed6 - Old6, Trim, First6, Bed26 - Old26));
    // A voice fixture: the first one at 9 s, the hold fades it out within half a second, nothing new starts when the hold lets go.
    auto C = FS47AudioContext::Make(48000);
    auto Node = MakeShared<FS47CosmicAmbient>(C); Node->ForceMix2 = 1; Node->Connect(C->Destination);
    for (int32 V = 0; V < 2; ++V)
    {
        auto B = C->CreateBuffer(2, 48000 * 3, 48000);
        for (int32 Ch = 0; Ch < 2; ++Ch) for (int32 I = 0; I < B->Length(); ++I) B->GetChannelData(Ch)[I] = (V ? -.2f : .2f) * FMath::Sin(I * .05f);
        Node->AddVoice(B);
    }
    Node->Set(TEXT("night"), false);
    float Samples[S47Quantum * 2];
    for (int32 I = 0; I < int32(8.9 * 48000 / S47Quantum); ++I) C->Render(Samples, S47Quantum, 2);
    bool VoiceOk = Node->Mix.Voice() < 0;
    for (int32 I = 0; I < int32(.3 * 48000 / S47Quantum); ++I) C->Render(Samples, S47Quantum, 2);
    VoiceOk &= Node->Mix.Voice() >= 0 && FMath::Abs(Node->Mix.Since() - 9.2) < .05;
    Node->Set(TEXT("night"), false, FS47Score::ReceiverDuck()); // the receiver's duck: the voice goes, the bed stays faintly
    for (int32 I = 0; I < int32(.5 * 48000 / S47Quantum); ++I) C->Render(Samples, S47Quantum, 2);
    VoiceOk &= Node->Mix.Voice() < 0;
    Node->Set(TEXT("night"), false);
    C->Render(Samples, S47Quantum, 2);
    VoiceOk &= Node->Mix.Voice() < 0;
    Node->Pause(true); C->Render(Samples, S47Quantum, 2);
    for (float X : Samples) VoiceOk &= X == 0;
    Node->Pause(false);
    Node->Set(TEXT("night"), true);
    for (int32 I = 0; I < 1500; ++I) C->Render(Samples, S47Quantum, 2);
    for (float X : Samples) VoiceOk &= X == 0;
    VoiceOk &= Node->Mix.Since() == 0;
    Node->Disconnect(); C->Close();
    Lines.Add(FString::Printf(TEXT("%s cosmic mix2: far astronaut voice first at 9 s, gone under the receiver's duck and a hold, none at once after it, pause silent, quiet start again after a hold"),
        VoiceOk ? TEXT("PASS") : TEXT("FAIL")));
    return QuietOk && VoiceOk;
}

bool FS47CosmicAmbient::SelfTest(TArray<FString>& Lines)
{
    auto C = FS47AudioContext::Make(48000);
    auto Node = MakeShared<FS47CosmicAmbient>(C); Node->ForceMix2 = 0; Node->Connect(C->Destination); // the layer as it was (below: Mix2SelfTest)
    Node->Set(TEXT("night"), false);
    float Samples[S47Quantum * 2]; double Energy = 0, Peak = 0;
    for (int32 I = 0; I < 750; ++I)
    {
        C->Render(Samples, S47Quantum, 2);
        for (float X : Samples) { Energy += X * X; Peak = FMath::Max(Peak, double(FMath::Abs(X))); }
    }
    bool Ok = FMath::IsFinite(Energy) && Energy > .00001 && Peak < .18;
    // A one-second 8 kHz reference fixture checks rate conversion and exact pause.
    auto Ref = C->CreateBuffer(1, 8000, 8000);
    for (int32 I = 0; I < Ref->Length(); ++I) Ref->GetChannelData(0)[I] = .25f;
    Node->AddReference(Ref); Node->NextAt = 0;
    C->Render(Samples, S47Quantum, 2);
    const double Cursor = Node->Cursor, Time = Node->Synth.Seconds();
    Ok &= Node->ActiveReference == 0 && FMath::Abs(Cursor - S47Quantum / 6.) < 1e-6;
    Node->Pause(true);
    C->Render(Samples, S47Quantum, 2);
    for (float X : Samples) Ok &= X == 0;
    Ok &= Node->Cursor == Cursor && Node->Synth.Seconds() == Time;
    Node->Pause(false);
    C->Render(Samples, S47Quantum, 2); Ok &= Node->Cursor > Cursor;
    // D76-RECEIVER: under the receiver's duck the texture settles at the duck's part of its level, not at silence
    bool DuckOk = true;
    {
        const double Full = .55; // the night's own level (Set)
        Node->Set(TEXT("night"), false, FS47Score::ReceiverDuck());
        DuckOk &= Node->ActiveReference == INDEX_NONE;
        for (int32 I = 0; I < 750; ++I) C->Render(Samples, S47Quantum, 2);
        const double Ducked = Node->Level();
        double DuckEnergy = 0; for (float X : Samples) DuckEnergy += X * X;
        const double Db = Full > 0 && Ducked > 0 ? 20. * FMath::LogX(10., Ducked / Full) : -999.;
        DuckOk &= Db < -11. && Db > -15.5 && DuckEnergy > 0;
        Lines.Add(FString::Printf(TEXT("%s cosmic ambient: under the receiver's duck %.1f dB, still sounding, no reference recording"), DuckOk ? TEXT("PASS") : TEXT("FAIL"), Db));
        Ok &= DuckOk;
    }
    Node->Set(TEXT("night"), true);
    for (int32 I = 0; I < 1500; ++I) C->Render(Samples, S47Quantum, 2);
    for (float X : Samples) Ok &= X == 0;
    Node->Disconnect(); C->Close();
    Ok &= Mix2SelfTest(Lines);
    Lines.Add(FString::Printf(TEXT("%s cosmic ambient graph: stereo synthesis, bounded output, 8k reference rate, pause/resume, listening release"), Ok ? TEXT("PASS") : TEXT("FAIL")));
    return Ok;
}


bool FS47CosmicAmbient::RenderPreview(const FString& Path)
{
    TArray<FString> Lines;
    bool Ok = FS47Score::SelfTest(Lines);
    auto C = FS47AudioContext::Make(48000);
    auto Node = MakeShared<FS47CosmicAmbient>(C); Node->Connect(C->Destination);
    for (const TCHAR* Key : { TEXT("nasa_earth_chorus"), TEXT("nasa_cassini_jupiter"), TEXT("space_nebula") })
    {
        TArray<uint8> Bytes;
        if (FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir() / TEXT("Audio/Raw/sound_design") / (FString(Key) + TEXT(".wav")))))
            Node->AddReference(S47Wa::DecodeWav(Bytes), Key);
    }
    const int32 VoiceCount = Node->LoadVoices();
    UE_LOG(LogTemp, Display, TEXT("S47: cosmic preview: mix2 %s, %d staged astronaut clips (Content/Audio/Raw/cosmic)"), Mix2On() ? TEXT("on") : TEXT("off"), VoiceCount);
    constexpr int32 Rate = 48000, Seconds = 72, Step = 800;
    TArray<float> Samples; Samples.SetNumZeroed(Rate * Seconds * 2);
    for (int32 F = 0; F < Rate * Seconds; F += Step)
    {
        const double T = double(F) / Rate;
        Node->Set(T < 20 ? TEXT("night") : T < 40 ? TEXT("eerie") : TEXT("dawn"), T >= 60);
        C->Render(Samples.GetData() + F * 2, Step, 2); C->Tick(1. / 60);
    }
    double Energy = 0, Peak = 0, Tail = 0;
    for (int32 I = 0; I < Samples.Num(); ++I)
    {
        const double X = Samples[I]; Ok &= FMath::IsFinite(X);
        Energy += X * X; Peak = FMath::Max(Peak, FMath::Abs(X));
        if (I >= 61 * Rate * 2) Tail += X * X;
    }
    Ok &= Energy > .001 && Peak < .18 && Tail == 0;
    TArray<uint8> Bytes;
    auto U16 = [&Bytes](uint16 V) { Bytes.Add(uint8(V)); Bytes.Add(uint8(V >> 8)); };
    auto U32 = [&Bytes](uint32 V) { for (int I = 0; I < 4; ++I) Bytes.Add(uint8(V >> (8 * I))); };
    auto Tag = [&Bytes](const char* S) { for (int I = 0; I < 4; ++I) Bytes.Add(uint8(S[I])); };
    Tag("RIFF"); U32(36 + Samples.Num() * 2); Tag("WAVE"); Tag("fmt "); U32(16);
    U16(1); U16(2); U32(Rate); U32(Rate * 4); U16(4); U16(16); Tag("data"); U32(Samples.Num() * 2);
    for (float X : Samples) U16(uint16(int16(FMath::Clamp(X, -1.f, 1.f) * 32767.f)));
    Ok &= FFileHelper::SaveArrayToFile(Bytes, *Path);
    for (const FString& Line : Lines) UE_LOG(LogTemp, Display, TEXT("S47: %s"), *Line);
    UE_LOG(LogTemp, Display, TEXT("S47: cosmic preview %s refs=%d peak=%.6f rms=%.6f tail=%.9f %s"),
        Ok ? TEXT("PASS") : TEXT("FAIL"), Node->References.Num(), Peak, FMath::Sqrt(Energy / Samples.Num()), Tail, *Path);
    Node->Disconnect(); C->Close();
    return Ok;
}
