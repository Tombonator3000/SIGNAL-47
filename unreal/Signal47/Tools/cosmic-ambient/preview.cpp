// Compile/run with preview.py. Tests the exact kernel used by the Unreal node.
#include "S47CosmicDSP.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <cstring>
#include <cstdio>
#include <vector>
#include <iterator>

static void Check(bool Ok, const char* Name)
{
    if (!Ok) throw std::runtime_error(Name);
    std::cout << "PASS " << Name << '\n';
}
static void Tests()
{
    for (double Rate : {8000., 44100., 48000.})
    {
        S47Cosmic::Synth S(Rate), Same(Rate);
        S.Set({1, .8, .6}); Same.Set({1, .8, .6});
        double Energy = 0, Width = 0, Peak = 0, Jump = 0; float Previous = 0;
        bool Finite = true, Deterministic = true;
        for (int I = 0; I < int(Rate * 12); ++I)
        {
            float L, R, L2, R2; S.Next(L, R); Same.Next(L2, R2);
            Deterministic &= L == L2 && R == R2;
            Finite &= std::isfinite(L) && std::isfinite(R);
            Energy += L * L + R * R; Width += (L - R) * (L - R);
            Peak = std::max({Peak, double(std::abs(L)), double(std::abs(R))});
            Jump = std::max(Jump, double(std::abs(L - Previous))); Previous = L;
        }
        Check(Finite && Energy > .001 && Width > .001 && Peak < .18, "finite, audible, bounded stereo at 8/44.1/48 kHz");
        Check(Deterministic, "same seed renders sample-identical audio");
        std::cout << "rate=" << Rate << " peak=" << Peak << " jump=" << Jump << "\n";
        Check(Jump < .08, "sample steps remain below eight percent full scale");
        const double At = S.Seconds(), Gain = S.Gain();
        S.Pause(true);
        for (int I = 0; I < 5000; ++I) { float L, R; S.Next(L, R); if (L || R) throw std::runtime_error("pause silence"); }
        Check(S.Seconds() == At && S.Gain() == Gain, "pause emits silence and freezes synthesis transport");
        S.Pause(false); float L, R; S.Next(L, R);
        Check(S.Seconds() > At, "resume advances the retained transport");
        S.Set({0, 0, 0});
        for (int I = 0; I < int(Rate * .5); ++I) S.Next(L, R, 1, -1);
        Check(L == 0 && R == 0 && S.Gain() == 0, "listening hold silences texture and reference within half a second");
        S.Set({std::numeric_limits<double>::quiet_NaN(), 100, -100});
        S.Next(L, R, std::numeric_limits<double>::infinity(), 0);
        Check(L == 0 && R == 0, "non-finite controls and reference samples are contained");
    }
}

// COSMIC-MIX2-20261126: a mono/stereo PCM16 or float WAV, for the references and the astronaut clips.
struct Wav { std::vector<float> L, R; double Rate = 0; S47Cosmic::Clip View() const { return {L.data(), R.data(), int64_t(L.size()), Rate}; } };
static bool ReadWav(const std::string& Path, Wav& W)
{
    std::ifstream I(Path, std::ios::binary); if (!I) return false;
    std::vector<char> B((std::istreambuf_iterator<char>(I)), std::istreambuf_iterator<char>());
    auto U32At = [&](size_t P) { uint32_t X; std::memcpy(&X, &B[P], 4); return X; };
    auto U16At = [&](size_t P) { uint16_t X; std::memcpy(&X, &B[P], 2); return X; };
    if (B.size() < 12 || std::memcmp(B.data(), "RIFF", 4) || std::memcmp(&B[8], "WAVE", 4)) return false;
    int Format = 0, Channels = 0, Bits = 0; size_t P = 12;
    while (P + 8 <= B.size())
    {
        const uint32_t Size = U32At(P + 4); const size_t Body = P + 8;
        if (!std::memcmp(&B[P], "fmt ", 4) && Size >= 16) { Format = U16At(Body); Channels = U16At(Body + 2); W.Rate = U32At(Body + 4); Bits = U16At(Body + 14); }
        if (!std::memcmp(&B[P], "data", 4) && Channels > 0)
        {
            const size_t Bytes = std::min<size_t>(Size, B.size() - Body), Step = size_t(Bits / 8) * Channels;
            if (!Step || !((Format == 1 && Bits == 16) || (Format == 3 && Bits == 32))) return false;
            for (size_t F = 0; F + Step <= Bytes; F += Step)
            {
                auto Sample = [&](int C) { const size_t At = Body + F + size_t(C) * (Bits / 8);
                    if (Format == 3) { float X; std::memcpy(&X, &B[At], 4); return X; }
                    int16_t X; std::memcpy(&X, &B[At], 2); return float(X / 32768.); };
                W.L.push_back(Sample(0)); W.R.push_back(Sample(Channels > 1 ? 1 : 0));
            }
            return !W.L.empty() && W.Rate > 0;
        }
        P = Body + Size + (Size & 1);
    }
    return false;
}
static void MixTests()
{
    // Synthetic fixtures: a 1 s 8 kHz reference and three short voices, so the checks do not depend on the staged recordings.
    std::vector<float> Ref(8000, .5f), V0(48000 * 2, .3f), V1(48000 * 3, -.3f), V2(48000, .2f);
    std::vector<S47Cosmic::Clip> Voices = {{V0.data(), V0.data(), int64_t(V0.size()), 48000}, {V1.data(), V1.data(), int64_t(V1.size()), 48000},
        {V2.data(), V2.data(), int64_t(V2.size()), 48000}};
    S47Cosmic::Mix2 M(48000), Same(48000);
    for (auto* X : {&M, &Same}) { X->SetReferences({{Ref.data(), Ref.data(), 8000, 8000}}); X->SetVoices(Voices); }
    double First = -1, PrevStart = -1, MinGap = 1e9, MaxGap = 0, Peak = 0; int Repeats = 0, Prev = -1, Starts = 0; bool Deterministic = true, RefSeen = false;
    for (int I = 0; I < 48000 * 400; ++I)
    {
        float L, R, L2, R2; M.Next(.01f, -.01f, .55, true, false, L, R); Same.Next(.01f, -.01f, .55, true, false, L2, R2);
        Deterministic &= L == L2 && R == R2; Peak = std::max({Peak, double(std::abs(L)), double(std::abs(R))});
        RefSeen |= M.Reference() == 0;
        if (M.VoicesStarted() != Starts)
        {
            Starts = M.VoicesStarted(); const double At = M.Since();
            if (First < 0) First = At; else { MinGap = std::min(MinGap, At - PrevStart); MaxGap = std::max(MaxGap, At - PrevStart); }
            Repeats += M.LastVoice() == Prev; Prev = M.LastVoice(); PrevStart = At;
        }
    }
    Check(Deterministic && Peak < .2, "mix2: same seed renders sample-identical, bounded audio");
    std::cout << "mix2 voices=" << Starts << " first=" << First << " gaps=" << MinGap << ".." << MaxGap << '\n';
    Check(std::abs(First - 9) < .01 && MinGap >= 15 - 1e-6 && MaxGap <= 25 + 1e-6 && Starts >= 16, "mix2: first voice at 9 s, then 15 to 25 s apart");
    Check(Repeats == 0, "mix2: a random voice clip, never the same one twice running");
    Check(RefSeen, "mix2: the reference recording plays (8 kHz fixture)");
    // Quiet start, hold, re-open, pause, non-finite input
    S47Cosmic::Mix2 Q(48000); float L, R;
    Q.Next(1, 1, .55, true, false, L, R);
    Check(Q.BedFactor() == S47Cosmic::Mix2::QuietFloor, "mix2: the bed starts at 5 percent");
    for (int I = 0; I < 48000 * 11; ++I) Q.Next(0, 0, .55, true, false, L, R);
    Check(std::abs(Q.BedFactor() - (.05 + .95 * .5)) < 1e-3, "mix2: halfway up its 6 to 16 s rise at 11 s");
    Q.SetVoices(Voices);
    for (int I = 0; I < 48000; ++I) Q.Next(0, 0, .55, true, false, L, R); // a voice is due at 9 s: it plays now
    const bool Playing = Q.Voice() >= 0;
    double Tail = 0; for (int I = 0; I < 48000 / 2; ++I) { Q.Next(0, 0, .55, false, false, L, R); if (I > 48000 * .4) Tail += L * L + R * R; }
    Check(Playing && Tail < 1e-12 && Q.Voice() < 0, "mix2: a listening hold fades the voice out within half a second");
    const double Since = Q.Since();
    Q.Next(0, 0, .55, true, false, L, R);
    Check(Q.Voice() < 0, "mix2: no voice starts the moment the hold lets go");
    for (int I = 0; I < 5000; ++I) { Q.Next(1, 1, .55, true, true, L, R); if (L || R) throw std::runtime_error("mix2 pause silence"); }
    Check(Q.Since() > Since && Q.Since() < Since + .001, "mix2: pause emits silence and freezes the layer's clock");
    Q.Next(0, 0, 0, false, false, L, R);
    Check(Q.Since() == 0 && Q.BedFactor() == S47Cosmic::Mix2::QuietFloor, "mix2: a released hold starts the quiet start again");
    Q.Next(std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), .55, true, false, L, R);
    Check(std::isfinite(L) && std::isfinite(R), "mix2: non-finite bed samples are contained");
}
static void U16(std::ofstream& O, uint16_t X) { O.put(char(X)); O.put(char(X >> 8)); }
static void U32(std::ofstream& O, uint32_t X) { U16(O, uint16_t(X)); U16(O, uint16_t(X >> 16)); }
static double Db(const std::vector<float>& X, size_t From, size_t To)
{
    double E = 0; To = std::min(To, X.size()); for (size_t I = From; I < To; ++I) E += double(X[I]) * X[I];
    return 10 * std::log10(E / double(std::max<size_t>(1, To - From)) + 1e-20);
}
// preview [output.wav] [--mix2 0|1] [--ref file.wav]... [--voice file.wav]...
int main(int Argc, char** Argv)
{
    try
    {
        Tests();
        MixTests();
        std::string Output; bool Mix2 = true, GameLevel = false; std::vector<Wav> Refs, Voices;
        for (int A = 1; A < Argc; ++A)
        {
            const std::string Arg = Argv[A];
            if ((Arg == "--ref" || Arg == "--voice") && A + 1 < Argc)
            {
                Wav W; if (!ReadWav(Argv[++A], W)) throw std::runtime_error("cannot read WAV " + std::string(Argv[A]));
                (Arg == "--ref" ? Refs : Voices).push_back(std::move(W));
            }
            else if (Arg == "--mix2" && A + 1 < Argc) Mix2 = std::string(Argv[++A]) != "0";
            else if (Arg == "--game-level") GameLevel = true;
            else Output = Arg;
        }
        constexpr int Rate = 48000, Seconds = 72;
        S47Cosmic::Synth S(Rate);
        S47Cosmic::Mix2 M(Rate);
        std::vector<S47Cosmic::Clip> RefViews, VoiceViews;
        for (auto& W : Refs) RefViews.push_back(W.View());
        for (auto& W : Voices) VoiceViews.push_back(W.View());
        M.SetReferences(RefViews); M.SetVoices(VoiceViews);
        // Mix2 is written at the v3 listening file's scale (Mix2::Listen); the old layer as it always was.
        // --game-level: the game's own scale with its default trim (Mix2::GameGainDb), to compare with the old layer's loudness.
        const double Gain = !Mix2 ? 1. : GameLevel ? std::pow(10., S47Cosmic::Mix2::GameGainDb / 20) : S47Cosmic::Mix2::Listen;
        S47Cosmic::Synth OldLayer(Rate); double OldEnergy = 0, NewGameEnergy = 0;
        const double GameTrim = std::pow(10., S47Cosmic::Mix2::GameGainDb / 20);
        std::vector<float> Samples(size_t(Rate) * Seconds * 2);
        double Peak = 0;
        for (int I = 0; I < Rate * Seconds; ++I)
        {
            const double T = double(I) / Rate;
            const bool Held = T >= 60;
            if (I % 800 == 0)
                S.Set(T < 20 ? S47Cosmic::State{.55, .55, .2} : T < 40 ? S47Cosmic::State{.65, .3, .65}
                    : !Held ? S47Cosmic::State{.45, .9, .1} : S47Cosmic::State{});
            if (I % 800 == 0)
                OldLayer.Set(T < 20 ? S47Cosmic::State{.55, .55, .2} : T < 40 ? S47Cosmic::State{.65, .3, .65}
                    : !Held ? S47Cosmic::State{.45, .9, .1} : S47Cosmic::State{});
            float OL, OR; OldLayer.Next(OL, OR); OldEnergy += double(OL) * OL + double(OR) * OR;
            float L, R; S.Next(L, R);
            if (Mix2) { float BL = L, BR = R; M.Next(BL, BR, S.Gain(), !Held, false, L, R);
                NewGameEnergy += GameTrim * GameTrim * (double(L) * L + double(R) * R); }
            L = float(std::clamp(L * Gain, -1., 1.)); R = float(std::clamp(R * Gain, -1., 1.));
            Samples[size_t(I) * 2] = L; Samples[size_t(I) * 2 + 1] = R;
            Peak = std::max({Peak, double(std::abs(L)), double(std::abs(R))});
        }
        const double First6 = Db(Samples, 0, size_t(Rate) * 6 * 2), All = Db(Samples, 0, Samples.size());
        std::cout << "mix2=" << Mix2 << " refs=" << RefViews.size() << " voices=" << VoiceViews.size() << " voice starts=" << M.VoicesStarted()
                  << " peak=" << Peak << " rms_dbfs=" << All << " first6_dbfs=" << First6 << '\n';
        for (int W = 0; W < Seconds; W += 2) std::printf("%s%.0f", W ? " " : "rms2s ", Db(Samples, size_t(W) * Rate * 2, size_t(W + 2) * Rate * 2));
        std::printf("\n");
        const double N = double(Rate) * Seconds * 2;
        const double OldDb = 10 * std::log10(OldEnergy / N + 1e-20), NewDb = 10 * std::log10(NewGameEnergy / N + 1e-20);
        std::cout << "game level: old layer rms_dbfs=" << OldDb << " mix2 with default trim rms_dbfs=" << NewDb << '\n';
        if (Mix2) Check(First6 - (GameLevel ? 20 * std::log10(GameTrim / S47Cosmic::Mix2::Listen) : 0.) < -45, "mix2: the first 6 s are below -45 dBFS RMS (listening scale)");
        if (Mix2) Check(std::abs(NewDb - OldDb) < .5, "mix2: with the default trim as loud overall as the old layer (within 0.5 dB)");
        Check(Peak < (Mix2 ? .99 : .18), "listening file stays below full scale");
        if (Output.empty()) return 0;
        std::ofstream O(Output, std::ios::binary);
        O.write("RIFF", 4); U32(O, 36 + Rate * Seconds * 4); O.write("WAVEfmt ", 8);
        U32(O, 16); U16(O, 1); U16(O, 2); U32(O, Rate); U32(O, Rate * 4); U16(O, 4); U16(O, 16);
        O.write("data", 4); U32(O, Rate * Seconds * 4);
        for (float X : Samples) U16(O, uint16_t(int16_t(X * 32767)));
        Check(O.good(), "72-second stereo listening file written");
    }
    catch (const std::exception& E) { std::cerr << "FAIL " << E.what() << '\n'; return 1; }
}
