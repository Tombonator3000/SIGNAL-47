#pragma once
#include "CoreMinimal.h"
#include "S47DevWaves.h"

class US47Main;
class UNiagaraComponent;
class UPointLightComponent;
class USceneComponent;
class USpotLightComponent;
class UStaticMeshComponent;

// INVASION-20261116 (Tom 16 Nov: «Modusene må skje om natten, men ikke helt bekmørkt: litt blå tone ... Niagara-UFO-effekter for å
// gjøre det guffent. Forskjellige væreffekter som skifter mellom bølgene. Skummel musikk, skygge og lys.»). What is round a round of
// INVASION, owned by FS47DevWaves while it runs and gone with it:
//   the night    the moon and the sky fill lifted to a blue dark the land reads in (FS47Sky::InvasionLift, S47DevWaves::NightLift)
//   the weather  each wave its own (S47DevWaves::WeatherOf): a clear night, wind and dust (the day's sand, FS47WeatherLive::Dev), rain
//                and lightning (NS_S47_Rain round the player, NS_S47_Strike bolts round the arena with their flash on the land and
//                their thunder), fog (the haze, and NS_S47_Smoke mist lying on the ground)
//   the craft    between the waves it comes down over the arena: the saucer (TripoFleet, when this build has it), its rim lights,
//                a beam of light straight down that throws shadows, and NS_S47_Ufo (beam, ring, sparks); in the fight it stands
//                high and far, its lights on
//   the score    still before a wave, a blow as it begins, then a piece that builds with the wave (FS47Score::Own and InvasionDuck)
// Without an asset each part has its stand-in (lights alone, the weather's own), never nothing.
class SIGNAL47_API FS47InvasionStage
{
public:
 explicit FS47InvasionStage(US47Main* InM) : M(InM) {}
 ~FS47InvasionStage();
 void Begin(const FVector& ArenaThree);
 // Each frame of the round: the wave, its phase, the seconds of the banner left, how far the wave is (0 begun .. 1 the last one
 // down), where the player's feet are (three metres).
 void Step(double Dt, int32 Wave, S47DevWaves::EPhase Phase, double BannerLeft, double Progress, const FVector& FeetThree);
 // A wave begins (the blow on the score).
 void WaveBegins(int32 Wave);
 void Stop();

 // ---- the pure rules (tested) ----
 // Which weather the live system shows for a wave's weather.
 static uint8 DevWeatherOf(S47DevWaves::EWeather W);
 // How loud the score stands during the banner (Left of BannerSeconds) and the fight (Progress 0..1): still before, then building.
 static double ScoreLevel(S47DevWaves::EPhase Phase, double BannerLeft, double Progress);
 // The piece for a wave's music (0 the first .. 4 the hardest), in order of choice: the first one that can play is played.
 static const TArray<FString>& PiecesFor(int32 Music);
 // How far the craft is down over the arena (1) or up and away (0) at a moment of the banner, and in the fight.
 static double CraftDown(S47DevWaves::EPhase Phase, double BannerLeft);
 static bool SelfTest(TArray<FString>& Lines);

private:
 US47Main* M = nullptr;
 FVector Arena = FVector::ZeroVector;
 int32 WaveNow = 0, MusicNow = -1;
 bool bBegun = false, bOwned = false;
 double Age = 0, NextBolt = 4, CraftK = 0, Spin = 0, Flash = 0;
 S47DevWaves::EWeather WeatherNow = S47DevWaves::EWeather::Num;
 TArray<TWeakObjectPtr<USceneComponent>> Parts;
 TWeakObjectPtr<UStaticMeshComponent> Hull;
 TWeakObjectPtr<USpotLightComponent> Beam;
 TArray<TWeakObjectPtr<UPointLightComponent>> RimLights;
 TWeakObjectPtr<UPointLightComponent> BoltLight;
 TWeakObjectPtr<UNiagaraComponent> UfoFx, RainFx;
 TArray<TWeakObjectPtr<UNiagaraComponent>> BoltFx, MistFx;
 struct FBolt { TWeakObjectPtr<UNiagaraComponent> Fx; FVector Base = FVector::ZeroVector, Top = FVector::ZeroVector; double Age = 0, Life = .8, Power = 1; };
 TArray<FBolt> Bolts;
 void Build();
 void SetWeather(S47DevWaves::EWeather W);
 void StepCraft(double Dt, S47DevWaves::EPhase Phase, double BannerLeft);
 void StepStorm(double Dt, const FVector& FeetThree);
 void StepMist(const FVector& FeetThree);
 void StepScore(S47DevWaves::EPhase Phase, double BannerLeft, double Progress, int32 Wave);
 void Bolt(const FVector& FeetThree);
};
