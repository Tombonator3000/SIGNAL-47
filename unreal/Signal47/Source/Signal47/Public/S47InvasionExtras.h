#pragma once
#include "CoreMinimal.h"
#include "S47DevWaves.h"
#include "S47InvasionArenas.h"
#include "S47FreeformWorld.h"

class US47Main;
class FS47DevEvents;
class FS47EncounterSound;
class SWidget;
class FS47InvasionSneakRun;
class UNiagaraComponent;
class UPointLightComponent;
class USceneComponent;
class USpotLightComponent;
class UStaticMeshComponent;
struct FS47InvasionExtrasHud;

// INVASION-EXTRAS-20261116 (Tom 16 Nov: ja til alle ekstraidéene). What comes round a round of INVASION besides the waves, owned by
// FS47DevWaves while it runs (made at Start, gone at Stop), hooked in by a few lines there:
//   the boss wave   every fifth wave a craft comes down over the arena with a beam of light (NS_S47_Ufo, as the stage's craft):
//                   standing in the beam burns and blinds (keep out of it), the wave comes out under it, and it goes up again when
//                   the wave is down. As it comes down the post's power dies.
//   the power       INVASION-SARO-POWER-20261116 (Tom: «SARO-generatoren og lysene som er på SARO til vanlig»). At the SARO yard it is
//                   the station's own: one of them standing at the real standby generator behind the control room long enough
//                   stops it and faults the mains (FS47FreeformWorld::InvasionCut), so SARO's usual lights go as they go in a
//                   Freeform outage (the tubes, the yard's lamps, the windows, the hum: FS47FreeformSession::Step through
//                   AS47Story::ApplyFeederPower); Use at the generator is the generator's own Use (GeneratorUse), heard as it is
//                   in an ordinary night. A quarter of each wave makes for the generator while there is power. The supply as it
//                   stood is given back when the round ends (nothing is saved). The other arenas, with no generator of their own:
//                   a stand-in generator (a box, its lamp, its smoke) whose power the arena's lamps run on; one standing at it
//                   long enough puts the power out; Use held there starts it.
//   the radio       the walkie (SARO's voice, the set's own sound, the words as a caption) calls the next wave's edge before it comes.
//   the flash       the field camera's key fires its flash: what stands in a cone ahead is blinded and held a moment (a short rest).
//   slow motion     the last one of a wave down: the world at .3 of its pace, back to whole over about a second.
//   lightning       at Tafoya Flat (S47StrikeField's field): strikes in the fight, each warned of on the ground first; it hurts
//                   the player standing there and stuns what stands near it.
//   the light       each wave its own (S47InvasionArenas::LightOf): the lamps out, flickering or red; or inside the
//                   control room while the craft's flood sweeps in at the windows (a spot that throws the frames' shadows, and
//                   NS_S47_BeamDust in it). The night's lift is taken away in the dark one.
//   the records     at the end of a round: a top ten per arena (S47InvasionArenas); on the list, three letters are put in as at
//                   an arcade (up and down, left and right, Use: keys or the pad) while the card waits; the list under the card.
// Stand-ins: the generator away from SARO is a plain box; the craft is the saucer when this build has it, else a drum.
namespace S47InvasionExtras
{
 // ---- the boss wave ----
 inline constexpr int32 BossEvery = 5;
 inline bool IsBoss(int32 Wave) { return Wave >= BossEvery && Wave % BossEvery == 0; }
 struct FBossPlan
 {
  bool bBoss = false;
  double DownS = 5.5, UpS = 6, HoverM = 24, HighM = 150, BeamM = 4.5, OrbitM = 11, OrbitS = 46, BurnPerS = 9, BlindPerS = 1.4, BlindBackS = .9;
  int32 Under = 0; // how many of the wave come out under the beam
 };
 SIGNAL47_API FBossPlan BossPlan(int32 Wave);
 // How far down the craft is (0 up and away .. 1 at its hover): Fight seconds since the wave began, Cleared seconds since it was
 // down (below 0: not yet).
 SIGNAL47_API double BossDown(const FBossPlan& P, double Fight, double Cleared);
 // Where it hangs over the arena's middle at T seconds into the fight (metres east, south): a slow round, so the beam moves.
 SIGNAL47_API FVector2D BossOver(const FBossPlan& P, double T);
 // The Serial-th of the wave comes out under the beam (once the craft is down).
 inline bool UnderBeam(const FBossPlan& P, int32 Serial) { return P.bBoss && Serial % 5 < 3; }
 inline bool InBeam(const FVector2D& Feet, const FVector2D& Beam, double R) { return FVector2D::Distance(Feet, Beam) <= R; }

 // ---- the radio ----
 // What the walkie says before a wave: the edge it comes over (S47InvasionArenas::WaveEdge), how many, the way in.
 SIGNAL47_API FString RadioLine(const S47InvasionArenas::FArenaDef& A, int32 Wave, int32 Count);
 inline constexpr double RadioIntoBanner = 2.2; // seconds into the banner it is said

 // ---- the flash ----
 inline constexpr double FlashRangeM = 16, FlashHalfDeg = 28, FlashCoolS = 6, FlashDazeNear = 2.4, FlashDazeFar = 1.;
 // Seconds a body at At (x, z) is held by a flash fired from Eye facing Yaw (the walker's: 0 north): 0 outside the cone.
 SIGNAL47_API double FlashDaze(const FVector2D& Eye, double Yaw, const FVector2D& At);
 struct FFlash
 {
  double Cool = 0;
  bool Fire() { if (Cool > 0) return false; Cool = FlashCoolS; return true; }
  void Step(double Dt) { Cool = FMath::Max(0., Cool - Dt); }
  double Ready() const { return 1. - Cool / FlashCoolS; }
 };

 // ---- slow motion ----
 inline constexpr double SlowLow = .3, SlowHold = .12, SlowRamp = 1.;
 // The world's pace at RealT seconds (the player's) after the last one fell: SlowLow, held a moment, then eased back to 1.
 SIGNAL47_API double SlowK(double RealT);
 inline double SlowSeconds() { return SlowHold + SlowRamp; }

 // ---- the power ----
 inline constexpr double GenReachM = 2.4, SabotageS = 1.8, RestartS = 3.2;
 struct FPower
 {
  bool bOn = true;
  double Sabotage = 0, Crank = 0;
  // A step: something at the generator, the player at it holding Use. Returns +1 the step the power comes back, -1 the step it goes.
  int32 Step(double Dt, bool bFoeAtGen, bool bPlayerAtGen, bool bHoldingUse);
  void Cut() { bOn = false; Sabotage = 0; Crank = 0; }
 };
 // At SARO (the station's own power): a step with the power as the station has it. Returns -1 the step the sabotage takes it
 // (one of them at the generator SabotageS), +1 the step the player's Use at it should start the generator (never with one there).
 struct FSaroPower
 {
  double Sabotage = 0;
  int32 Step(double Dt, bool bOn, bool bFoeAtGen, bool bPlayerAtGen, bool bUsePressed);
 };
 // Which of a wave makes for the generator (while there is power): a quarter.
 inline bool Saboteur(int32 Serial) { return Serial % 4 == 1; }

 // ---- the lightning (Tafoya Flat) ----
 inline constexpr double BoltWarnS = 1.4, BoltHurtM = 3.5, BoltDazeM = 5, BoltDazeS = 2.4, BoltNearShare = .45;
 inline constexpr int32 BoltDamage = 30;
 // Seconds to the next strike for a draw 0..1 (fewer with Calm flashes).
 SIGNAL47_API double BoltGap(double Rand01, bool bCalm);

 // ---- the waves' light on SARO's own lamps (INVASION-R4-20261116) ----
 // At the SARO yard the light of a wave (S47InvasionArenas::LightOf) is laid on the station's real lights through FS47SaroPower:
 // Inner the room's lamps, tubes and screens (the tubes strike above .5), Sodium the yard's and the array's sodium lamps; Red the
 // emergency tint (SARO's lamps coloured and dimmed red). Powered: the station has power (the mains, or its generator carrying it);
 // unpowered it is the feeder's battery level (.12 inside, the yard dark) or less. Tom (16 Nov, «mastene ALT for lyse»): never the
 // sodium at more than SaroMostSodium in INVASION, so the dark has the yard.
 //   Night    the station as it is, the yard's sodium at SaroMostSodium
 //   Dark     the feeder goes as the wave is called (SARO dark from its start); the generator started again brings a weak light
 //   Flicker  everything of SARO's drops out and comes back with the arena's flicker (S47InvasionArenas::FlickerK: no more than three
 //            changes a second), the tubes with it
 //   Red      on the generator: the tubes out, the lamps a slow red turn; unpowered the battery lamps red
 //   Indoor   the control room near dark and the yard's lamps all but out: the craft's flood is the light
 inline constexpr double SaroMostSodium = .45, SaroBattery = .12;
 inline const FLinearColor SaroRedTint = FLinearColor(1.f, .07f, .035f, 1.f);
 struct FSaroMood { double Inner = 1, Sodium = SaroMostSodium; bool bRed = false; };
 // MoodK: the stage's lamp factor this step (0 out .. 1 lit: FlickerK in the flicker, the slow red turn in the emergency light).
 SIGNAL47_API FSaroMood SaroMood(S47InvasionArenas::ELight L, double MoodK, bool bPowered);
 // What is done to SARO's lights a step and at the end. INVASION takes them (FS47SaroPower::Cut, a snapshot) the first step, sets
 // its levels when they change, and gives them back at the end: Restore when the feeder holds nothing, else the feeder's own
 // emergency level (its ApplyFeederPower(false) restores them when the mains come back), the tint off either way.
 struct SIGNAL47_API FSaroLights
 {
  bool bTaken = false; double Inner = -1, Sodium = -1; bool bRed = false;
  struct FDo { bool bCut = false, bSet = false, bRestore = false; double Inner = 1, Sodium = 1; bool bRed = false; };
  // bOut: FS47SaroPower is out already (the feeder's outage, or another's cut): no new snapshot is taken.
  FDo Step(const FSaroMood& Want, bool bOut);
  FDo End(bool bFeederHeld);
 };
 // LOOP-R3C-20261116: the Dark wave's cut of SARO's feeder, a moment after the wave's call (RadioWave == the wave), once a wave; a new
 // round after the card (Dead to Banner) forgets the last round's, so its dark wave cuts again. True: cut the feeder now.
 struct SIGNAL47_API FDarkCut
 {
  int32 Wave = 0;
  bool Step(S47DevWaves::EPhase Last, S47DevWaves::EPhase Now, bool bSaro, int32 RoundWave, int32 RadioWave, double Wait, bool bDark);
 };
 // LOOP-R3C-20261116: what is given back at a round's end at SARO, in order: the lights first (the round's snapshot, judged by the
 // feeder's hold as it stands), then the station's supply (generator, tank, feeder), then the fault flag; nothing when it was not
 // taken (or is given back already) or the game is closing.
 enum class EGiveBack : uint8 { Lights, Supply, Fault };
 SIGNAL47_API TArray<EGiveBack> GiveBackPlan(bool bTaken, bool bClosing);

 SIGNAL47_API TArray<FString> Words();
}

class SIGNAL47_API FS47InvasionExtras
{
public:
 FS47InvasionExtras(US47Main* InM, int32 InArena);
 ~FS47InvasionExtras();
 void Begin();
 // Each step of the round, after the stage (the round's health may be taken here: the beam, a strike).
 void Step(double Dt, S47DevWaves::FRound& Round);
 // A body of the wave this step: how long it is held from now (a flash or a strike this step); and it is counted at the generator.
 double DazeAt(const FVector& Feet, double Height);
 // INVASION-SARO-POWER: where the Serial-th of the wave is going instead of at the player (the generator), or false.
 bool Goal(int32 Serial, FVector2D& Out) const;
 // Where the next one comes out (three metres) when the arena's ways in or the craft say so; false: the shooter's own choice.
 bool SpawnPoint(int32 Serial, const FVector& PlayerFeet, FVector& Out);
 // The words added to the card of a round lost: the arena's best.
 FString CardTail() const;
 // INVASION-R3: the card of a round lost is held back (the player is being taken, S47InvasionTaken): no list, no letters yet.
 void HoldCard(bool bHold) { bHoldCard = bHold; }
 // The round is over (stopped or lost): its record kept (once a round).
 void End(int32 Wave, int32 Score);
 void Stop();
 // INV-SNEAK-20261202 (S47InvasionSneak.h, s47.inv.Sneak): what the wave's figures perceive of a player who keeps low and dark, and the
 // gun's lamp put out with the light key. Null before Begin.
 FS47InvasionSneakRun* SneakRun() const { return SneakRunPtr.Get(); }
 // F10: the arena to fight in next.
 static void AddEntries(FS47DevEvents& E, const TCHAR* Group, US47Main* InM);
 static bool SelfTest(TArray<FString>& Lines);

private:
 US47Main* M = nullptr;
 int32 Arena = 0;
 bool bBegun = false, bRecorded = false, bNewBest = false, bDilated = false, bHoldCard = false;
 FString RadioText; double RadioLeft = 0;
 S47DevWaves::EPhase LastPhase = S47DevWaves::EPhase::Off;
 int32 LastWave = 0, RadioWave = 0, BestWaveWas = 0, BestScoreWas = 0;
 double Fight = 0, Cleared = -1, SlowT = -1, HurtLeft = 0, BlindK = 0, BurnK = 0, BoltWait = 6, ShotFlash = 0, BoltFlash = 0;
 FVector Middle = FVector::ZeroVector, PostAt = FVector::ZeroVector; // three metres, on the ground
 S47InvasionExtras::FBossPlan Boss;
 S47InvasionExtras::FFlash Flash;
 S47InvasionExtras::FPower Power;
 // INVASION-SARO-POWER: the SARO yard fights over the station's own power (FS47FreeformWorld); its supply as it stood before the round
 bool bSaro = false, bSaroTaken = false, bSaroFaultWas = false;
 double SaroSkyWas = 0;
 FS47FreeformWorld::FInvasionPower SaroWas;
 S47InvasionExtras::FSaroPower SaroPower;
 S47InvasionExtras::FSaroLights SaroLights; // INVASION-R4: the waves' light on SARO's own lamps
 S47InvasionExtras::FDarkCut DarkCut;       // the Dark wave whose feeder has been put out at its call (LOOP-R3C: per round)
 void StepSaroLight(S47InvasionArenas::ELight L);
 void GiveSaroLightsBack();
 bool bFoeAtGen = false, bFoeAtGenNext = false;
 // this step's events, read by DazeAt
 bool bFlashNow = false; FVector2D FlashEye = FVector2D::ZeroVector; double FlashYaw = 0;
 TArray<FVector> StruckNow;
 // the bolts on their way: where, and the warning's time left
 struct FBolt { FVector At = FVector::ZeroVector; double Warn = 0, Life = 0; bool bStruck = false; TWeakObjectPtr<UNiagaraComponent> Fx; TWeakObjectPtr<UPointLightComponent> Glow; };
 TArray<FBolt> Bolts;
 // the world
 TArray<TWeakObjectPtr<USceneComponent>> Parts;
 TWeakObjectPtr<UPointLightComponent> GenLamp, FlashLight, BoltLight;
 TWeakObjectPtr<UNiagaraComponent> GenSmoke;
 TWeakObjectPtr<UStaticMeshComponent> Hull;
 TArray<TWeakObjectPtr<UPointLightComponent>> Rim;
 TWeakObjectPtr<USpotLightComponent> Beam;
 TWeakObjectPtr<UNiagaraComponent> BeamFx;
 TArray<TWeakObjectPtr<UNiagaraComponent>> BoltPool;
 // the arena's lamps as built (their own light), for the waves' light
 struct FLampRef { TWeakObjectPtr<UPointLightComponent> L; double Candela = 0; FLinearColor Colour = FLinearColor::White; };
 TArray<FLampRef> ArenaLamps;
 S47InvasionArenas::ELight LightNow = S47InvasionArenas::ELight::Night;
 double MoodT = 0, MoodK = 1, FadeT = -1, LampPower = 1; // LampPower: the power's share of the arena's lamps (0 out, a stutter at .4 as it comes back)
 bool bMoodRed = false, bInside = false, bMoved = false;
 FVector2D FadeTo = FVector2D::ZeroVector; double FadeYaw = 0;
 TWeakObjectPtr<USpotLightComponent> Flood;
 TWeakObjectPtr<UNiagaraComponent> FloodDust;
 // the list: a place on it waits for three letters
 bool bEntering = false;
 S47InvasionArenas::FInitials Initials;
 int32 Place = 0, PendingWave = 0, PendingScore = 0;
 double EnterLeft = 0;
 TSharedPtr<FS47EncounterSound> Set;
 TSharedPtr<FS47InvasionExtrasHud> HudData;
 TSharedPtr<SWidget> Hud;
 bool bGenSound = false, bCraftSound = false;
 TSharedPtr<FS47InvasionSneakRun> SneakRunPtr;
 void Build();
 UStaticMeshComponent* Shape(const TCHAR* Mesh, const FVector& AtUE, const FVector& Scale, const FLinearColor& Colour, const FRotator& Rot = FRotator::ZeroRotator);
 UPointLightComponent* Lamp(const FVector& AtUE, double Candela, const FLinearColor& Colour, double Reach, bool bShadow);
 double GroundY(double X, double Z, double Near) const;
 void Say(const FString& Words, float Seconds = 5.f);
 void StepWave(S47DevWaves::FRound& Round);
 void StepFlash(double Dt);
 void StepPost(double Dt);
 void StepSaroPower(double Dt);
 void GiveSaroBack();
 void StepBoss(double Dt, S47DevWaves::FRound& Round);
 void StepBolts(double Dt, S47DevWaves::FRound& Round);
 void StepSlow(double RealDt);
 void StepLight(double Dt, const S47DevWaves::FRound& Round);
 void StepFade(double RealDt);
 void BeginEntry(int32 Wave, int32 Score);
 void StepEntry(S47DevWaves::FRound& Round, double RealDt);
 void Confirm();
 void Hurt(S47DevWaves::FRound& Round, int32 Damage);
 void SetDilation(double K);
 void WriteHud(double Dt);
};
