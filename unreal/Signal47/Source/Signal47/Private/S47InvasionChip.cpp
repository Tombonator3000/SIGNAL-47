#include "S47InvasionChip.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47InvasionChip, Log, All);

// INVASION-CHIP-20261126: see S47InvasionChip.h.
static TAutoConsoleVariable<int32> CVarS47InvasionChip(TEXT("s47.invasion.Chip"), 1,
 TEXT("INVASION's chip dress (Tom 26 Nov): the SID theme, boss loop and jingles, and the bought 8-bit layers. 0: INVASION's audio as before. Read as a round begins and each frame."),
 ECVF_Default);

namespace S47InvasionChipLocal
{
 using S47DevWaves::EPhase;
 const TCHAR* const Prefix = TEXT("chip:");
 const TCHAR* const KeyTheme = TEXT("chip:m_theme");
 const TCHAR* const KeyBoss = TEXT("chip:m_boss");
 const TCHAR* const KeyClear = TEXT("chip:m_clear");
 const TCHAR* const KeyOver = TEXT("chip:m_over");
 // the music (Content/InvasionChip/Music, in Git): file, key
 const TPair<const TCHAR*, const TCHAR*> MusicFiles[] = {
  { TEXT("invasion_theme"), KeyTheme }, { TEXT("invasion_boss"), KeyBoss }, { TEXT("wave_clear"), KeyClear }, { TEXT("game_over"), KeyOver } };
 // the bought takes (Content/Licensed/InvasionChip, never in Git), as Tools/invasionchip/chip_sounds.py names them
 const TCHAR* const BoughtFiles[] = {
  TEXT("chip_shot_1"), TEXT("chip_shot_2"), TEXT("chip_explosion_1"), TEXT("chip_explosion_2"), TEXT("chip_damage_1"), TEXT("chip_damage_2"),
  TEXT("chip_alarm"), TEXT("chip_goal"), TEXT("chip_coin"), TEXT("chip_gameover") };
 FString MusicDir() { return FPaths::ProjectContentDir() / TEXT("InvasionChip/Music"); }
 FString BoughtDir() { return FPaths::ProjectContentDir() / TEXT("Licensed/InvasionChip"); }
 TSharedPtr<FS47AudioBuffer> Read(const FString& Path)
 {
  TArray<uint8> Bytes;
  if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent)) return nullptr;
  return S47Wa::DecodeWav(Bytes);
 }
 inline double Smooth(double X) { const double T = FMath::Clamp(X, 0., 1.); return T * T * (3. - 2. * T); }
 const TCHAR* MusicName(S47InvasionChip::EMusic E) { return E == S47InvasionChip::EMusic::Theme ? TEXT("theme") : E == S47InvasionChip::EMusic::Boss ? TEXT("boss") : TEXT("none"); }
}

bool S47InvasionChip::On() { return CVarS47InvasionChip.GetValueOnGameThread() != 0; }

S47InvasionChip::EMusic S47InvasionChip::MusicFor(S47DevWaves::EPhase Phase, int32 Wave)
{
 using S47DevWaves::EPhase;
 switch (Phase)
 {
 case EPhase::Fight: return S47DevWaves::WaveDef(FMath::Max(1, Wave)).bBoss ? EMusic::Boss : EMusic::Theme;
 case EPhase::Banner: return EMusic::Theme;
 default: return EMusic::None;
 }
}

double S47InvasionChip::MusicLevel(S47DevWaves::EPhase Phase, double BannerLeft, double Progress)
{
 using S47DevWaves::EPhase;
 if (Phase == EPhase::Banner)
 {
  const double Left = FMath::Clamp(BannerLeft, 0., S47DevWaves::BannerSeconds);
  return Left > 1.5 ? .6 : .25 + .35 * S47InvasionChipLocal::Smooth((Left - .3) / 1.2);
 }
 if (Phase == EPhase::Fight) return FMath::Lerp(.85, 1., S47InvasionChipLocal::Smooth(Progress));
 return 0.;
}

S47InvasionChip::ECue S47InvasionChip::CueOf(S47DevWaves::EPhase Was, S47DevWaves::EPhase Now)
{
 using S47DevWaves::EPhase;
 if (Was == Now) return ECue::None;
 if (Now == EPhase::Dead) return ECue::GameOver;
 if (Was == EPhase::Banner && Now == EPhase::Fight) return ECue::WaveBegins;
 if (Was == EPhase::Fight && Now == EPhase::Banner) return ECue::WaveCleared;
 return ECue::None;
}

bool S47InvasionChip::Layer(US47Audio* A, const TCHAR* Name, float Gain, float When)
{
 if (!A || !On()) return false;
 const FString Base = FString(S47InvasionChipLocal::Prefix) + Name;
 int32 N = 0;
 while (A->Buf.Contains(FString::Printf(TEXT("%s_%d"), *Base, N + 1))) ++N;
 const FString Key = N > 0 ? FString::Printf(TEXT("%s_%d"), *Base, FMath::RandRange(1, N)) : Base;
 if (!A->Buf.Contains(Key)) return false;
 return A->Sfx(Key, FS47Sound{ .Gain = Gain, .When = When, .Dest = TEXT("sfx") }).IsValid();
}

bool FS47InvasionChip::Load(US47Audio* A)
{
 using namespace S47InvasionChipLocal;
 Drop();
 if (!A || !A->Ctx.IsValid() || !S47InvasionChip::On()) return false;
 Audio = A;
 int32 NumMusic = 0, NumBought = 0;
 for (const TPair<const TCHAR*, const TCHAR*>& F : MusicFiles)
 {
  const TSharedPtr<FS47AudioBuffer> B = Read(MusicDir() / F.Key + TEXT(".wav"));
  if (!B.IsValid()) continue;
  A->Buf.Add(F.Value, B); Keys.Add(F.Value); ++NumMusic;
 }
 for (const TCHAR* F : BoughtFiles)
 {
  const TSharedPtr<FS47AudioBuffer> B = Read(BoughtDir() / F + TEXT(".wav"));
  if (!B.IsValid()) continue;
  const FString Key = FString(Prefix) + FString(F).RightChop(5); // chip_shot_1 -> chip:shot_1
  A->Buf.Add(Key, B); Keys.Add(Key); ++NumBought;
 }
 bTheme = A->Buf.Contains(KeyTheme); bBoss = A->Buf.Contains(KeyBoss); bClear = A->Buf.Contains(KeyClear); bOver = A->Buf.Contains(KeyOver);
 const TSharedPtr<FS47AudioBuffer> T = A->Buf.FindRef(KeyTheme);
 UE_LOG(LogS47InvasionChip, Display, TEXT("S47: INVASION chip: %d of 4 music files (theme %s, %.2f s), %d of %d bought 8-bit takes"), NumMusic, bTheme ? TEXT("on") : TEXT("missing"),
  T.IsValid() ? T->Duration() : 0., NumBought, int32(UE_ARRAY_COUNT(BoughtFiles)));
 return bTheme;
}

void FS47InvasionChip::FadeOut(double Tau)
{
 US47Audio* A = Audio.Get();
 if (Loop && Loop.Gain && A && A->Ctx.IsValid())
 {
  FS47AudioContext::FBatch Batch(*A->Ctx);
  const double T = A->Ctx->CurrentTime();
  Loop.Gain->Gain.CancelScheduledValues(T);
  Loop.Gain->Gain.SetTargetAtTime(0, T, Tau);
  Loop.Src->Stop(T + Tau * 8);
 }
 Loop = FS47Play();
 Playing = S47InvasionChip::EMusic::None;
 LevelNow = -1;
}

void FS47InvasionChip::Play(S47InvasionChip::EMusic Want)
{
 using namespace S47InvasionChipLocal;
 if (Want == Playing) return;
 FadeOut(CrossTau);
 US47Audio* A = Audio.Get();
 const TCHAR* Key = Want == S47InvasionChip::EMusic::Boss ? (bBoss ? KeyBoss : KeyTheme) : KeyTheme;
 if (Want == S47InvasionChip::EMusic::None || !A || !A->Buf.Contains(Key)) return;
 // in from nothing over the same fraction of a second the other goes out in: a short cross, both loops on the music bus
 Loop = A->Sfx(Key, FS47Sound{ .Gain = 0.f, .Dest = TEXT("music"), .bLoop = true });
 if (!Loop) return;
 Playing = Want;
 UE_LOG(LogS47InvasionChip, Display, TEXT("S47: INVASION chip: the %s loop plays (%s)"), MusicName(Want), Key);
}

bool FS47InvasionChip::MusicOn() const { return bTheme && Audio.IsValid() && S47InvasionChip::On(); }
bool FS47InvasionChip::ClearJingleOn() const { return bClear && Audio.IsValid() && S47InvasionChip::On(); }

void FS47InvasionChip::Step(double Dt, S47DevWaves::EPhase Phase, int32 Wave, double BannerLeft, double Progress)
{
 using namespace S47InvasionChipLocal;
 using S47InvasionChip::ECue;
 US47Audio* A = Audio.Get();
 if (!A || !A->Ctx.IsValid()) return;
 Age += Dt;
 if (!S47InvasionChip::On()) { if (Playing != S47InvasionChip::EMusic::None) FadeOut(.25); bPrevSet = false; return; }
 // the cue of the change of phase: the jingles and the 8-bit layers
 const ECue Cue = bPrevSet ? S47InvasionChip::CueOf(PrevPhase, Phase) : ECue::None;
 PrevPhase = Phase; bPrevSet = true;
 if (Cue == ECue::WaveBegins)
 {
  const bool bAlarm = S47InvasionChip::Layer(A, TEXT("alarm"), .4f);
  UE_LOG(LogS47InvasionChip, Display, TEXT("S47: INVASION chip: wave %d begins (alarm %s)"), Wave, bAlarm ? TEXT("played") : TEXT("not in this build"));
 }
 else if (Cue == ECue::WaveCleared)
 {
  const bool bJingle = bClear && A->Sfx(KeyClear, FS47Sound{ .Gain = float(JingleGain), .When = .35f, .Dest = TEXT("music") }).IsValid();
  const bool bGoal = S47InvasionChip::Layer(A, TEXT("goal"), .4f, .2f);
  if (bJingle) JingleUntil = Age + .35 + A->Buf.FindRef(KeyClear)->Duration();
  UE_LOG(LogS47InvasionChip, Display, TEXT("S47: INVASION chip: wave %d cleared (jingle %s, goal %s)"), Wave - 1, bJingle ? TEXT("played") : TEXT("missing"), bGoal ? TEXT("played") : TEXT("not in this build"));
 }
 else if (Cue == ECue::GameOver)
 {
  FadeOut(.15);
  const bool bJingle = bOver && A->Sfx(KeyOver, FS47Sound{ .Gain = float(JingleGain), .When = .25f, .Dest = TEXT("music") }).IsValid();
  const bool bOverSfx = S47InvasionChip::Layer(A, TEXT("gameover"), .45f);
  UE_LOG(LogS47InvasionChip, Display, TEXT("S47: INVASION chip: game over at wave %d (jingle %s, gameover %s)"), Wave, bJingle ? TEXT("played") : TEXT("missing"), bOverSfx ? TEXT("played") : TEXT("not in this build"));
 }
 if (!bTheme) return;
 // the loop of the moment, crossed in when it changes, and its level
 Play(S47InvasionChip::MusicFor(Phase, Wave));
 if (!Loop || !Loop.Gain) return;
 const double Own = Playing == S47InvasionChip::EMusic::Boss && bBoss ? BossGain : ThemeGain;
 const double Want = Own * S47InvasionChip::MusicLevel(Phase, BannerLeft, Progress) * (Age < JingleUntil ? UnderJingle : 1.);
 if (LevelNow >= 0 && FMath::Abs(Want - LevelNow) < .005) return;
 FS47AudioContext::FBatch Batch(*A->Ctx);
 Loop.Gain->Gain.SetTargetAtTime(Want, A->Ctx->CurrentTime(), LevelNow < 0 ? CrossTau : .1);
 LevelNow = Want;
}

void FS47InvasionChip::Drop()
{
 FadeOut(.2);
 if (US47Audio* A = Audio.Get()) for (const FString& K : Keys) A->Buf.Remove(K);
 Keys.Reset();
 Audio.Reset();
 bTheme = bBoss = bClear = bOver = false;
 bPrevSet = false; Age = 0; JingleUntil = -1;
}

bool FS47InvasionChip::SelfTest(TArray<FString>& Lines)
{
 using namespace S47InvasionChipLocal;
 using S47InvasionChip::EMusic;
 using S47InvasionChip::ECue;
 bool bOk = true;
 const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s invasion chip: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
 using S47InvasionChip::MusicFor;
 Check(MusicFor(EPhase::Fight, 1) == EMusic::Theme && MusicFor(EPhase::Fight, 4) == EMusic::Theme && MusicFor(EPhase::Fight, 5) == EMusic::Boss && MusicFor(EPhase::Fight, 10) == EMusic::Boss
  && MusicFor(EPhase::Banner, 5) == EMusic::Theme && MusicFor(EPhase::Dead, 3) == EMusic::None && MusicFor(EPhase::Off, 3) == EMusic::None,
  TEXT("the theme in the waves and between them, the boss loop in every boss wave, none once down or off"));
 using S47InvasionChip::MusicLevel;
 const double Early = MusicLevel(EPhase::Banner, S47DevWaves::BannerSeconds - .5, 0), Late = MusicLevel(EPhase::Banner, .2, 0);
 Check(Early > Late && Late > 0 && MusicLevel(EPhase::Fight, 0, 0) > Early && FMath::IsNearlyEqual(MusicLevel(EPhase::Fight, 0, 1), 1.) && MusicLevel(EPhase::Dead, 0, 0) == 0,
  TEXT("the loop stands back between the waves, breathes in before the next, builds through the fight, and is gone once down"));
 using S47InvasionChip::CueOf;
 Check(CueOf(EPhase::Banner, EPhase::Fight) == ECue::WaveBegins && CueOf(EPhase::Fight, EPhase::Banner) == ECue::WaveCleared && CueOf(EPhase::Fight, EPhase::Dead) == ECue::GameOver
  && CueOf(EPhase::Banner, EPhase::Dead) == ECue::GameOver && CueOf(EPhase::Dead, EPhase::Banner) == ECue::None && CueOf(EPhase::Fight, EPhase::Fight) == ECue::None,
  TEXT("the alarm as a wave begins, the jingle as it is cleared, game over as the player goes down; a new round is no cue"));
 // (loose lengths, so a re-rendered master does not fail the test) the masters are staged with the build (Config/DefaultGame.ini, InvasionChip) and read as the game reads them
 {
  const TSharedPtr<FS47AudioBuffer> Theme = Read(MusicDir() / TEXT("invasion_theme.wav")), Boss = Read(MusicDir() / TEXT("invasion_boss.wav"));
  const TSharedPtr<FS47AudioBuffer> Clear = Read(MusicDir() / TEXT("wave_clear.wav")), Over = Read(MusicDir() / TEXT("game_over.wav"));
  Check(Theme && Boss && Clear && Over && Theme->Duration() > 8 && Boss->Duration() > 4 && Clear->Duration() > .2 && Clear->Duration() < 6 && Over->Duration() > .2 && Over->Duration() < 8,
   FString::Printf(TEXT("the SID masters are in this build and decode (theme %.2f s, boss %.2f s loops)"), Theme ? Theme->Duration() : 0., Boss ? Boss->Duration() : 0.));
 }
 return bOk;
}
