#pragma once
#include "CoreMinimal.h"
#include "S47Audio.h"
#include "S47DevWaves.h"

// INVASION-CHIP-20261126 (Tom 26 Nov: «Veldig bra sid musikk, men bare litt mer skummel action aktig», then «Godkjenner de sid der»):
// INVASION's chip dress, behind s47.invasion.Chip (1; 0: INVASION sounds exactly as before).
//   the music   our own SID score (Tools/invasionchip/chip_sounds.py, in Git as Content/InvasionChip/Music): the theme loop in the
//               waves and between them, the boss loop in a boss wave, crossed in a fraction of a second; the wave-clear jingle as a
//               wave is cleared (the theme stands back under it) and the game-over jingle as the player goes down. While it plays the
//               old INVASION score is ducked to nothing (FS47Score::InvasionDuck), never stacked.
//   the layers  the bought 8-bit takes (Ultimate SFX, Content/Licensed/InvasionChip, never in Git) on top of the shooter's own sounds:
//               shot, explosion (an alien dies), damage (the player is hit), alarm (a wave begins), goal (a wave cleared), coin (a
//               crate taken), gameover. Absent: no layer, the shooter's own sounds as before.
// Read from disk as each round of INVASION begins and let go when it ends (as FS47DevWaves's own sounds are).
namespace S47InvasionChip
{
 SIGNAL47_API bool On();
 enum class EMusic : uint8 { None, Theme, Boss };
 // Which loop a moment of the round wants: the boss loop in a boss wave's fight, the theme in the other fights and between the
 // waves, none once the player is down (the game-over jingle) or when INVASION is off.
 SIGNAL47_API EMusic MusicFor(S47DevWaves::EPhase Phase, int32 Wave);
 // How loud the loop stands (0..1 of its own level): under the fight's at the banner, held back in its last second and a half
 // (the breath before the wave, as the old score did), building through the fight.
 SIGNAL47_API double MusicLevel(S47DevWaves::EPhase Phase, double BannerLeft, double Progress);
 enum class ECue : uint8 { None, WaveBegins, WaveCleared, GameOver };
 // What a change of phase is to the ear: a wave begins (banner to fight), a wave is cleared (fight to banner), the player goes down.
 SIGNAL47_API ECue CueOf(S47DevWaves::EPhase Was, S47DevWaves::EPhase Now);
 // A bought 8-bit take as a layer on the effects bus (chip:<Name>_<n>, one at random, or chip:<Name>), when the dress is on and the
 // take is in this build. False: nothing played.
 SIGNAL47_API bool Layer(US47Audio* A, const TCHAR* Name, float Gain, float When = 0.f);
}

class SIGNAL47_API FS47InvasionChip
{
public:
 ~FS47InvasionChip() { Drop(); }
 // Reads the music and the bought takes into A's recordings (nothing when the dress is off). True: the theme is there.
 bool Load(US47Audio* A);
 // The music stops and the recordings are let go.
 void Drop();
 // The dress is on and its theme is in this build: INVASION's old score stands back to nothing.
 bool MusicOn() const;
 // The dress plays its own wave-clear jingle (the shooter's own wave_clear sting is left out then).
 bool ClearJingleOn() const;
 void Step(double Dt, S47DevWaves::EPhase Phase, int32 Wave, double BannerLeft, double Progress);
 static bool SelfTest(TArray<FString>& Lines);

 // The loop's own level at 1 (the SID mix is at -14 LUFS, as loud as the old score's loudest pieces).
 static constexpr double ThemeGain = .5, BossGain = .55, JingleGain = .6, UnderJingle = .3, CrossTau = .12;

private:
 TWeakObjectPtr<US47Audio> Audio;
 TArray<FString> Keys;
 bool bTheme = false, bBoss = false, bClear = false, bOver = false;
 S47InvasionChip::EMusic Playing = S47InvasionChip::EMusic::None;
 FS47Play Loop;
 double LevelNow = -1, Age = 0, JingleUntil = -1;
 S47DevWaves::EPhase PrevPhase = S47DevWaves::EPhase::Off;
 bool bPrevSet = false;
 void Play(S47InvasionChip::EMusic Want);
 void FadeOut(double Tau);
};
