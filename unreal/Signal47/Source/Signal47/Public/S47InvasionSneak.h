#pragma once
#include "CoreMinimal.h"
#include "S47AlienAI.h"

class US47Main;

// INV-SNEAK-20261202 (FELT-0212, Tom 2 Dec: «mye skjer, men merkes ikke»; TODO «Sniking for alle skapningsmøter», INVASION). Until now
// INVASION's figures were given where the player is, seen or not (S47AlienAI::InvasionTrueReading: they came for him), so keeping low did
// nothing there. s47.inv.Sneak (1): a figure that neither sees (S47AlienAI::SightRange: the lamp, the dark, how low the player keeps,
// a line of sight), hears (a shot within its hearing, the feet within S47Sneak::StepReach) nor touches the player goes by where it last
// perceived them, and once that has lasted LoseSeconds while the player keeps low or has the gun's lamp off (the light key: F, D-pad Up)
// it has lost them: it walks a ring round that place, slowly, unable to hurt, for SearchSeconds, then they come on again as before
// (ReHuntSeconds of the old true reading). Never invisible: within FoundM, a shot, standing up with the lamp on, a lamp in its face: found.
// Felt (S47Rumble, S47Felt): the moment it loses the player a thought and one soft heartbeat on the pad; a lost one within CloseM, the
// heartbeat goes on, quicker the nearer; found again, a thump and a start of the view. Hidden under a table (AS47Walker::bHideLock,
// S47Sneak::HiddenSight) the sight is a few metres. 0: exactly as before (the true reading, the lamp always on, the light key Freeform's).
namespace S47InvasionSneak
{
 SIGNAL47_API bool On(); // s47.inv.Sneak
 inline constexpr double LoseSeconds = 2.5;    // unperceived this long, low or dark: lost
 inline constexpr double FoundM = 2.4;         // nearer than this it finds the player whatever
 inline constexpr double SearchArriveM = 2.5;  // come this near to where it last perceived the player: it searches round there
 inline constexpr double SearchR = 4.5;        // ... in a ring this wide
 inline constexpr double SearchPace = .45;     // ... at this share of its pace, at a walk
 inline constexpr double SearchSeconds = 14.;  // lost this long: they come on again
 inline constexpr double ReHuntSeconds = 8.;   // ... knowing where the player is for this long before they may lose them again
 inline constexpr double CloseM = 7.;          // a lost one this near: the heartbeat
 inline constexpr double TellM = 24.;          // the thoughts only for one this near
 inline constexpr double ThoughtGap = 6.;      // a thought at most this often
 inline constexpr double RevealSeconds = 6.;   // a shot: found this long, wherever the player goes
 inline constexpr double RevealM = 5.;         // ... and for as long as they stay this near where they fired

 struct FTrack
 {
  FVector2D Last = FVector2D::ZeroVector; // where it last perceived the player (three-space ground: x, z)
  bool bHas = false, bLost = false;
  double Unseen = 0, LostFor = 0;
  // a shot gives the shooter away: found for RevealSeconds wherever the player goes, and while they stay within RevealM of the muzzle
  // (ShotAt) however long; moved away, it goes to the muzzle before it may lose them
  double Reveal = 0; FVector2D ShotAt = FVector2D::ZeroVector; bool bShotAt = false;
 };
 // The player as the figures may take them in: how low (S47Sneak scale), the lamp (the gun's, or a flashlight), the feet's speed (m/s).
 struct FPlayer { double Lowness = 0; bool bLamp = true; double FeetMps = 0; };
 enum class EEvent : uint8 { None, Lost, Found, Resumed };

 // It perceives the player this step: seen (SightRange: the lamp, the dark, the lowness, the line), a shot heard, the feet heard, struck, or near.
 SIGNAL47_API bool Perceives(S47AlienAI::EKind K, const S47AlienAI::FSense& S, const FPlayer& P);
 // The player may be lost at all: most of the way down (S47Sneak::LowDarkQuiet) or the lamp off.
 SIGNAL47_API bool MayLose(const FPlayer& P);
 // One step of what a figure knows. Returns the sense it may go on: S itself while it perceives the player (or bRule false: S exactly),
 // else a reading toward where it last did (and, lost and come there, toward a point of its search ring). Ev: what changed.
 SIGNAL47_API S47AlienAI::FSense Step(FTrack& T, S47AlienAI::EKind K, const S47AlienAI::FSense& S, const FVector2D& Body, const FVector2D& Player,
  const FPlayer& P, double Dt, bool bRule, int32 Serial, EEvent* Ev = nullptr);
 // A lost one searches: no faster than SearchPace, never at a run, never able to hurt. Untouched otherwise.
 SIGNAL47_API void Shape(S47AlienAI::FIntent& I, const FTrack& T, bool bRule);
 // The heartbeat's beat for a lost one Dist metres off (seconds between beats) and its strength (0 to 1).
 // The light key in INVASION is one "lights" toggle (the review of 2 Dec): any of the player's lights on (the gun's lamp, the flashlight)
 // and all go out, what was on kept in Saved; all out and what was on before comes back (the flashlight only if there is one to light),
 // or the gun's lamp when nothing was. The camera raised is not asked (its flash).
 struct FLights { bool bGun = false, bTorch = false; bool Any() const { return bGun || bTorch; } };
 SIGNAL47_API FLights LightsToggle(const FLights& Now, FLights& Saved, bool bTorchUsable);
 // HORROR-SETS-20261202 (the horror critique of FELT-0212, 11): s47.inv.SneakQuiet (1): the figures' state is heard from the figure,
 // not said: lost, its steps (SearchStepEvery) slow and spread out as it searches; found again, a short vocal from it (its own notice
 // voice, else the radio's chirp); come on again after the search, a burst of radio from where it stands. A thought only for the first
 // lost and the first found of a session (the lesson), never for coming on again. 0: the thoughts every time, no sounds, as before.
 SIGNAL47_API bool QuietOn();
 // Pure: seconds to the next search step of a figure lost LostFor seconds (Roll 0 to 1: its spread): slower and more uneven as it goes.
 SIGNAL47_API double SearchStepEvery(double LostFor, double Roll);
 // Pure: a thought for this event (Ev) with the rule (bQuiet), and whether one of its kind was said before in this session.
 SIGNAL47_API bool SayFor(EEvent Ev, bool bQuiet, bool bSaidBefore);
 SIGNAL47_API double BeatEvery(double Dist);
 SIGNAL47_API double BeatStrength(double Dist);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// The round's side of it, made by FS47InvasionExtras: the tracks of the wave's figures, the gun's lamp, the felt cues.
class SIGNAL47_API FS47InvasionSneakRun
{
public:
 explicit FS47InvasionSneakRun(US47Main* InM);
 ~FS47InvasionSneakRun();
 void Begin();
 // Each step of the round: the player's feet, the heartbeat for a lost one near.
 void Step(double Dt);
 // The gun's lamp put out with the light key (only with s47.inv.Sneak).
 bool LampDark() const;
 bool ToggleLamp();
 // FS47DevWaves::StepBody, before the brain thinks: what the Serial-th figure may go on; and after: its intent shaped.
 // At3: where the body stands (three-space), for its sounds (s47.inv.SneakQuiet); none: no sounds from it.
 S47AlienAI::FSense Sense(int32 Serial, S47AlienAI::EKind K, const S47AlienAI::FSense& S, const FVector2D& Body, const FVector2D& Player, double Dt, const FVector* At3 = nullptr);
 // HORROR-SETS-20261202 (s47.inv.SneakQuiet): true once after the Serial-th figure found the player again near: the shooter voices it.
 bool TakeFoundVoice(int32 Serial);
 void Shape(int32 Serial, S47AlienAI::FIntent& I) const;
 int32 LostCount() const { return Losses; }
 static FS47InvasionSneakRun* Live();
private:
 US47Main* M = nullptr;
 struct FBodyNow { S47InvasionSneak::FTrack T; double Dist = 1e9, At = -1e9; FVector Pos = FVector::ZeroVector; bool bPos = false, bFoundVoice = false; double StepWait = 0; int32 Steps = 0; };
 TMap<int32, FBodyNow> Bodies;
 double Clock = 0, BeatWait = 0, ThoughtAt = -1e9, FeetMps = 0;
 FVector2D FeetWas = FVector2D::ZeroVector;
 bool bFeetWas = false, bLampDark = false;
 S47InvasionSneak::FLights SavedLights; // what was on before the player went dark
 int32 Losses = 0;
 S47InvasionSneak::FPlayer PlayerNow() const;
 bool Think(const FString& Text, bool bForce = false); // true: shown
};
