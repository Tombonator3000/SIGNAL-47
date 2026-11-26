#pragma once
// Original, engine-independent synthesis kernel. No models, samples or network access.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace S47Cosmic
{
struct State
{
    double Level = 0, Wonder = 0, Mystery = 0;
};

class Synth
{
public:
    explicit Synth(double SampleRate = 48000, uint32_t Seed = 4701986)
        : Rate(std::isfinite(SampleRate) ? std::clamp(SampleRate, 8000., 192000.) : 48000.), Rng(Seed ? Seed : 1),
          DelayL(size_t(Rate * .719), 0), DelayR(size_t(Rate * .937), 0)
    { Smooth[0].Design(Rate, 1600., .5411961); Smooth[1].Design(Rate, 1600., 1.3065630); // Butterworth 4. orden
      Attack = 1 - std::exp(-1 / (Rate * 7.)); Release = 1 - std::exp(-1 / (Rate * .18));
      HoldRelease = 1 - std::exp(-1 / (Rate * .025)); Colour = 1 - std::exp(-1 / (Rate * 4.)); }

    void Set(State S)
    {
        auto Safe = [](double X) { return std::isfinite(X) ? std::clamp(X, 0., 1.) : 0.; };
        Target = { Safe(S.Level), Safe(S.Wonder), Safe(S.Mystery) };
    }
    void Pause(bool On) { Frozen = On; }
    bool Paused() const { return Frozen; }
    double Seconds() const { return double(Frames) / Rate; }
    double Gain() const { return Envelope; }
    // Detail is an optional pre-cleared reference recording. It shares every hold/fade.
    void Next(float& Left, float& Right, double DetailL = 0, double DetailR = 0)
    {
        Left = Right = 0;
        if (Frozen) return; // No timeline, random source, delay or reference transport advances.
        const double Fade = Target.Level == 0 ? HoldRelease : Target.Level < Envelope ? Release : Attack;
        Envelope += (Target.Level - Envelope) * Fade;
        Wonder += (Target.Wonder - Wonder) * Colour;
        Mystery += (Target.Mystery - Mystery) * Colour;
        if (Target.Level == 0 && Envelope < 1e-7) Envelope = 0;
        // Slowly moving broad bands, not tuned notes or the gameplay's four/seven pulses.
        if ((Frames & 127) == 0)
        {
            const double T = Seconds();
            Breath = .64 + .16 * std::sin(T * .103) + .12 * std::sin(T * .071 + 1.7);
            const double Cutoff = 210 + 390 * Wonder + 140 * std::sin(T * .047);
            LowAlpha = 1 - std::exp(-6.283185307179586 * 65 / Rate);
            MidAlpha = 1 - std::exp(-6.283185307179586 * Cutoff / Rate);
            HighAlpha = 1 - std::exp(-6.283185307179586 * 1900 / Rate);
            Pan = .36 * std::sin(T * .037);
            Cloud = std::pow(std::max(0., std::sin(T * .151 + .6) * std::sin(T * .089)), 2.);
        }
        const double N = Noise();
        Low += LowAlpha * (N - Low);
        Mid += MidAlpha * (N - Mid);
        High += HighAlpha * (N - High);
        // Gains compensate filtered-noise energy. Long unequal echoes create width.
        const double Horizon = Low * 3.1 * (1 - .25 * Mystery);
        const double Plasma = (Mid - Low) * (1.4 + Mystery) * Breath;
        const double Dust = (High - Mid) * (.12 + .25 * Wonder) * Cloud;
        const double Dry = .12 * (Horizon + Plasma + Dust);
        const double EchoL = DelayL[IndexL], EchoR = DelayR[IndexR];
        DelayL[IndexL] = float(Dry + .48 * EchoR);
        DelayR[IndexR] = float(Dry + .44 * EchoL);
        IndexL = (IndexL + 1) % DelayL.size(); IndexR = (IndexR + 1) % DelayR.size();
        // Avhiss: 4. ordens lavpass (24 dB/okt, ca. 1,6 kHz) fjerner det hvite stoyets luft over 4 kHz.
        // Kun syntesen filtreres; referanseopptaket legges til etterpaa urort.
        const double L = Smooth[0].Run(0, Smooth[1].Run(0, (Dry * (.8 - Pan) + .55 * EchoL) * .32)) + SafeDetail(DetailL) * .012;
        const double R = Smooth[0].Run(1, Smooth[1].Run(1, (Dry * (.8 + Pan) + .55 * EchoR) * .32)) + SafeDetail(DetailR) * .012;
        Left = float(Envelope * .18 * std::tanh(L / .18));
        Right = float(Envelope * .18 * std::tanh(R / .18));
        ++Frames;
    }
private:
    // Biquad lavpass (RBJ), to kanaler. To kaskaderte ledd med Butterworth-Q gir 4. orden.
    struct Biquad
    {
        double B0 = 1, B1 = 0, B2 = 0, A1 = 0, A2 = 0, Z1[2] = {0, 0}, Z2[2] = {0, 0};
        void Design(double Fs, double Hz, double Q)
        {
            const double W = 6.283185307179586 * std::min(Hz, Fs * .45) / Fs, Al = std::sin(W) / (2 * Q), C = std::cos(W);
            const double A0 = 1 + Al;
            B0 = (1 - C) / 2 / A0; B1 = (1 - C) / A0; B2 = B0; A1 = -2 * C / A0; A2 = (1 - Al) / A0;
        }
        double Run(int Ch, double X)
        {
            const double Y = B0 * X + Z1[Ch];
            Z1[Ch] = B1 * X - A1 * Y + Z2[Ch]; Z2[Ch] = B2 * X - A2 * Y;
            return Y;
        }
    };
    Biquad Smooth[2];
    static double SafeDetail(double X) { return std::isfinite(X) ? std::clamp(X, -1., 1.) : 0.; }
    double Noise() { Rng ^= Rng << 13; Rng ^= Rng >> 17; Rng ^= Rng << 5; return double(Rng) / 2147483648. - 1.; }
    double Rate;
    double Attack = 0, Release = 0, HoldRelease = 0, Colour = 0;
    uint32_t Rng;
    State Target;
    bool Frozen = false;
    uint64_t Frames = 0;
    double Envelope = 0, Wonder = 0, Mystery = 0, Low = 0, Mid = 0, High = 0;
    double LowAlpha = 0, MidAlpha = 0, HighAlpha = 0, Breath = 0, Pan = 0, Cloud = 0;
    std::vector<float> DelayL, DelayR;
    size_t IndexL = 0, IndexR = 0;
};

// COSMIC-MIX2-20261126 (Tom 26 Nov: "bare demp susing i begynnelsen til nesten stille, og demp stemmer bittelitt så er det godkjent";
// the approved reference is cosmic-astronaut-v3.wav). The mix around the synthesis, for s47.audio.CosmicMix2 1: the bed (the Synth's
// output) through two more 2-pole low-passes at 1.8 kHz and a 40 Hz high-pass, 13 dB down, at 5 % until 6 s after the layer became
// audible and rising to full by 16 s; the NASA references (Earth chorus first at 14 s, Cassini 28 s later) at fixed gains with 6 s
// edges; and the NASA astronaut radio clips as a far voice now and then (first at 9 s, then 15 to 25 s apart, a random clip but never
// the same twice running, a slight pan and a 300 ms echo at 0.18). Nothing here reads game state; Open false (a listening hold, the
// receiver's duck, a cue without the layer) lets the playing clips fade out in a few hundredths of a second and starts none.
struct Clip
{
    const float* L = nullptr; const float* R = nullptr; // R may equal L (mono)
    int64_t Length = 0; double Rate = 48000;
    bool Valid() const { return L && R && Length > 0 && std::isfinite(Rate) && Rate > 0; }
};

class Mix2
{
public:
    // The listening file's scale (cosmic-astronaut-v3.wav) against the game's: every gain below is the v3 file's gain divided by this,
    // so the game keeps the layer's own (quiet) place under the music and the preview multiplies it back to compare with v3.
    // Fitted to v3 (cosmic-astronaut-v3.wav): its bed from 0 to 6 s and 18 to 60 s, the references above 2.5 kHz (where the bed is
    // all but silent) and the voices' windows; v3's 12 s staged references played once each (chorus 14 to 26 s, Cassini 42 to 54 s).
    static constexpr double Listen = 100.;
    static constexpr double BedGain = .2238721; // -13 dB against the layer as it was
    // The game's default trim (s47.audio.CosmicMix2Gain): the whole mix up by the difference between the old layer's overall RMS and
    // this mix's at game scale over preview.py's 72 s render (-51.40 against -62.79 dBFS), so it is as loud as the layer was and v3's
    // balance inside it is kept.
    static constexpr double GameGainDb = 11.4;
    static constexpr double RefGain[2] = { .85 / Listen, 1.1 / Listen }; // Earth chorus, Cassini
    static constexpr double RefWindow[2] = { 30., 24. }, RefEdge = 6.;   // at most; a shorter recording plays once, its edges halved
    static constexpr double VoiceGain = 2.25 / Listen, EchoSeconds = .3, EchoGain = .18;
    static constexpr double QuietFrom = 6., QuietTo = 16., QuietFloor = .05, FirstVoice = 9., FirstRef = 14., SecondRef = 28.;

    explicit Mix2(double SampleRate = 48000, uint32_t Seed = 4711261)
        : Rate(std::isfinite(SampleRate) ? std::clamp(SampleRate, 8000., 192000.) : 48000.), Rng(Seed ? Seed : 1),
          Echo(size_t(Rate * EchoSeconds), 0)
    {
        for (int I = 0; I < 2; ++I) { Low[I].Low(Rate, 1800.); }
        High.HighPass(Rate, 40.);
        Gate = 1 - std::exp(-1 / (Rate * .02));
        Reset();
    }
    // [0] the Earth chorus, [1] Cassini; a missing one (an invalid Clip) is skipped in its turn.
    void SetReferences(const std::vector<Clip>& In) { Refs.assign(2, Clip()); for (size_t I = 0; I < In.size() && I < 2; ++I) if (In[I].Valid()) Refs[I] = In[I]; }
    void SetVoices(const std::vector<Clip>& In) { Voices.clear(); for (const Clip& C : In) if (C.Valid() && Voices.size() < 16) Voices.push_back(C); }
    size_t NumReferences() const { return size_t(std::count_if(Refs.begin(), Refs.end(), [](const Clip& C) { return C.Valid(); })); }
    size_t NumVoices() const { return Voices.size(); }
    double Since() const { return Audible; }       // seconds since the layer last became audible
    double BedFactor() const { return Quiet(); }   // the quiet start's part now (.05 to 1)
    int Voice() const { return ActiveVoice; }      // the playing voice clip, -1 none
    int Reference() const { return ActiveRef; }    // the playing reference, -1 none
    int VoicesStarted() const { return Started; }
    int LastVoice() const { return Last; }
    // Bed: the Synth's output this sample; Envelope: Synth::Gain() (exactly 0 once a hold has released: the quiet start begins again).
    // Paused: nothing advances and the output is silent, as the Synth's own pause.
    void Next(float BedL, float BedR, double Envelope, bool Open, bool Paused, float& Left, float& Right)
    {
        Left = Right = 0;
        if (Paused) return;
        if (!(Envelope > 0)) { if (Dirty) Reset(); return; } // released: silent, reset once, the quiet start waits for the next audible sample
        Dirty = true; Audible += 1 / Rate;
        Presence += ((Open && Envelope > 0 ? 1. : 0.) - Presence) * Gate;
        if (!Open)
        {   // nothing starts at once when it opens again: the first voice and reference wait as after the layer's start
            NextVoice = std::max(NextVoice, Audible + FirstVoice); NextRef = std::max(NextRef, Audible + FirstRef);
            if (Presence < 1e-4) { Presence = 0; ActiveVoice = ActiveRef = -1; }
        }
        const double Q = Quiet();
        double L = BedGain * Q * High.Run(0, Low[0].Run(0, Low[1].Run(0, Safe(BedL))));
        double R = BedGain * Q * High.Run(1, Low[0].Run(1, Low[1].Run(1, Safe(BedR))));
        if (Open && Envelope > 0)
        {
            if (ActiveRef < 0 && NumReferences() && Audible >= NextRef)
            {
                ActiveRef = int(RefTurn++ % 2); RefCursor = 0;
                if (!Refs[ActiveRef].Valid()) ActiveRef = -1;
                NextRef = Audible + (RefTurn == 1 ? SecondRef : 61 + Uniform() * 28);
            }
            if (ActiveVoice < 0 && !Voices.empty() && Audible >= NextVoice)
            {
                int Pick = int(Uniform() * Voices.size()) % int(Voices.size());
                if (Voices.size() > 1 && Pick == Last) Pick = (Pick + 1 + int(Uniform() * (Voices.size() - 1))) % int(Voices.size());
                ActiveVoice = Last = Pick; VoiceCursor = 0; ++Started;
                VoicePan = (Uniform() * 2 - 1) * .2;
                const double Length = Voices[Pick].Length / Voices[Pick].Rate;
                NextVoice = Audible + std::max(15 + Uniform() * 10, Length + 4);
            }
        }
        if (ActiveRef >= 0)
        {
            const Clip& C = Refs[ActiveRef];
            const double Window = std::min(RefWindow[ActiveRef % 2], C.Length / C.Rate), Edge = std::min(RefEdge, Window / 2);
            const double At = RefCursor / C.Rate;
            if (At < Window)
            {
                const double Fade = std::min({1., At / Edge, (Window - At) / Edge});
                const double G = RefGain[ActiveRef % 2] * Fade * Presence;
                L += G * Read(C.L, C, RefCursor); R += G * Read(C.R, C, RefCursor);
                RefCursor += C.Rate / Rate;
            }
            else ActiveRef = -1;
        }
        double Dry = 0;
        if (ActiveVoice >= 0)
        {
            const Clip& C = Voices[ActiveVoice];
            if (VoiceCursor < C.Length) { Dry = VoiceGain * Presence * .5 * (Read(C.L, C, VoiceCursor) + Read(C.R, C, VoiceCursor)); VoiceCursor += C.Rate / Rate; }
            else ActiveVoice = -1;
        }
        const double Wet = Echo[EchoAt]; Echo[EchoAt] = float(Dry); EchoAt = (EchoAt + 1) % Echo.size();
        const double V = Dry + EchoGain * Wet * Presence;
        L += V * (1 - VoicePan); R += V * (1 + VoicePan);
        Left = float(std::isfinite(L) ? std::clamp(L, -1., 1.) : 0.);
        Right = float(std::isfinite(R) ? std::clamp(R, -1., 1.) : 0.);
    }
private:
    struct Filter
    {
        double B0 = 1, B1 = 0, B2 = 0, A1 = 0, A2 = 0, Z1[2] = {0, 0}, Z2[2] = {0, 0};
        void Design(double Fs, double Hz, bool bHigh)
        {
            const double W = 6.283185307179586 * std::min(Hz, Fs * .45) / Fs, Al = std::sin(W) / (2 * .7071067811865476), C = std::cos(W);
            const double A0 = 1 + Al;
            B0 = (bHigh ? (1 + C) : (1 - C)) / 2 / A0; B1 = (bHigh ? -(1 + C) : (1 - C)) / A0; B2 = B0; A1 = -2 * C / A0; A2 = (1 - Al) / A0;
        }
        void Low(double Fs, double Hz) { Design(Fs, Hz, false); }
        void HighPass(double Fs, double Hz) { Design(Fs, Hz, true); }
        double Run(int Ch, double X)
        {
            const double Y = B0 * X + Z1[Ch];
            Z1[Ch] = B1 * X - A1 * Y + Z2[Ch]; Z2[Ch] = B2 * X - A2 * Y;
            return Y;
        }
    };
    static double Safe(double X) { return std::isfinite(X) ? std::clamp(X, -1., 1.) : 0.; }
    static double Read(const float* D, const Clip& C, double Cursor)
    {
        const int64_t At = int64_t(Cursor); if (At < 0 || At >= C.Length) return 0;
        const int64_t Next = std::min(At + 1, C.Length - 1); const double F = Cursor - double(At);
        return Safe(D[At] + (D[Next] - D[At]) * F);
    }
    double Quiet() const
    { return Audible < QuietFrom ? QuietFloor : Audible < QuietTo ? QuietFloor + (1 - QuietFloor) * (Audible - QuietFrom) / (QuietTo - QuietFrom) : 1.; }
    double Uniform() { Rng ^= Rng << 13; Rng ^= Rng >> 17; Rng ^= Rng << 5; return double(Rng % 1000000u) / 1000000.; }
    void Reset()
    {
        for (Filter* F : {&Low[0], &Low[1], &High}) { F->Z1[0] = F->Z1[1] = F->Z2[0] = F->Z2[1] = 0; }
        std::fill(Echo.begin(), Echo.end(), 0.f);
        Dirty = false; Audible = 0; NextVoice = FirstVoice; NextRef = FirstRef; RefTurn = 0;
        ActiveVoice = ActiveRef = -1; Presence = 0;
    }
    double Rate; uint32_t Rng;
    Filter Low[2], High;
    double Gate = 0, Audible = 0, Presence = 0, NextVoice = FirstVoice, NextRef = FirstRef, RefCursor = 0, VoiceCursor = 0, VoicePan = 0;
    int ActiveVoice = -1, ActiveRef = -1, Last = -1, Started = 0; size_t RefTurn = 0;
    bool Dirty = true; // something since the last Reset (an audible sample): a silent layer resets once, not every sample
    std::vector<Clip> Refs, Voices;
    std::vector<float> Echo; size_t EchoAt = 0;
};
}
