#pragma once

#include "CoreMinimal.h"
#include "S47OrbBuzz.h"

class AS47Web;
class US47Audio;
class US47Main;
class UNiagaraComponent;
class UPointLightComponent;
class FS47SkyFlare;
class FS47GainNode;
class FS47PannerNode;
class FS47OscillatorNode;
class FS47BufferSourceNode;
class FS47BiquadFilterNode;

// SKY-FX-20261115 (Tom, d74: «Fikk low lights over Motor Court. Må virke bedre, FX. ... La oss gjøre lyseffekt og lyder til UFO,
// drone-lys, alt.»). One look and one sound for every light that should not be there, with its own kind:
//   Low     the lights low over a place (farm_lights / town_lights, the FarmSite's «lights site»), and the response/flyover lamps
//   Orb     the dusk orbs over the array (FS47FreeformDirector, dusk_orb)
//   Craft   the craft's lamps (FS47HighwayUfo, close_pass): its own presentation lights the ground; this adds the sound
//   Sky     the high formations (FS47SkyVisitors): far points, no ground light; the low drone only, and only when low enough
//
// The look (FS47StrangeLights): each light is NS_S47_Orb (a hot core over a wide soft halo, Tools/fx/import_night.py) and, for the
// nearest few, a second, much larger and fainter NS_S47_Orb as the air lit round it; and a real point light with a bounded radius
// that lights the ground, the roof and the brush under it, with volumetric scattering so the height fog glows round it where the
// quality has volumetric fog. Only the nearest ShadowBudget lights cast shadows (re-picked twice a second, with hysteresis); the
// lights drift, so those shadows move. A slow uneven breath, a rare flicker (a dip of a fifth of a second, about once in half a
// minute, never with Calm flashes), and a colour of its own about warm white, pale amber or a cold blue, never saturated. Going,
// a light shrinks and dims (LeaveSize, LeaveGlow), it does not switch off. Everything is made behind the loading screen (S47Fx::Make
// warms and precaches each system), pooled, and turned off beyond its range or behind the eye when it cannot light what is seen.
// The physical meshes the owners keep for sight and photographs (PhotoParts, PhotoIncidentId) are untouched by any of this.
//
// The sound (FS47StrangeSound), one per group, all of it made of what is already in the game: a low drone, nearly under hearing
// (the sound workshop's electrical_hum recording an octave down through a 150 Hz low-pass, or without the bank the mains an octave
// and a half under the cabinets'), the only part heard beyond about 200 m; the orbs' electrical hum and crackle (FS47OrbBuzz, the
// radio_crackle_long recording) at the nearest two lights, its reach stretched for big lights; and, the first time the lights come
// within ReactRange, the world answering: the mains in whatever is wired nearby swells and spits (the cabinets' hum harmonics and
// the shared noise, placed on the ground under the lights), the dogs on the place bark a few times far off and stop (dog0, dog1,
// then the night's hush). The walkie's and the truck's noise, the lamp's flicker and the cattle walking off are FS47Omen's, which
// already reads these events; the group posts what Omen would not otherwise know (the formation, low).
enum class ES47StrangeKind : uint8 { Low, Orb, Craft, Sky, Num };

namespace S47StrangeLook
{
 struct FTune
 {
  double CoreCm;        // NS_S47_Orb User.Size for a light of size one
  double Candela;       // the point light at full show
  double RadiusM;       // its attenuation radius
  double Scatter;       // volumetric scattering
  double SeeM;          // Niagara on within this distance
  double LightM;        // the point light on within this distance
  int32 MaxLights;      // at most this many point lights on (Low quality: half, at least one)
  int32 ShadowBudget;   // of those, at most this many cast shadows (Low quality: at most one)
  double ShadowM;       // and only within this distance
  int32 HazeSlots;      // the first this many slots have the air-glow
  double NearReachM;    // the near hum and crackle heard within this
  double DroneReachM;   // the low drone heard within this
  double DroneGain;     // and this loud at its loudest
  double ReactM;        // the world answers once when the nearest light comes within this
  // MISSION-LIGHT-20261116: what an owner's own tune (FS47StrangeLights::Build's Own) may set; the kinds keep these.
  double CoreGlow = 1;  // on the core's brightness
  double HazeGlow = .045; // the air-glow's brightness at full show
  double DriftM = -1;   // the point light's wander (Wander); below zero: the kind's (Low 1.5 m, the rest .3 m)
  // NIAGARA-PASS-20261116: with NS_S47_Glow in place of NS_S47_Orb, its short rays (0..6), the motes it sheds per second and how
  // often they catch a cold glint (0..1). Below zero: the kind's (Low 4 and 10, Orb 3 and 6, Craft 2 and 0, Sky none).
  double Rays = -1, Motes = -1, Glint = 0;
 };
 SIGNAL47_API const FTune& Tune(ES47StrangeKind Kind);
 SIGNAL47_API const TCHAR* Name(ES47StrangeKind Kind);
 // A light's own colour, from its seed: about warm white, pale amber or a cold blue, drifting slowly a little towards its
 // neighbour on that line and back. Never saturated: the strongest channel at most 1.6 times the weakest.
 SIGNAL47_API FLinearColor Tint(int32 Seed, double Time);
 // .78 to 1.12, slow and uneven (periods 4 to 11 s), one on average.
 SIGNAL47_API double Pulse(double Time, int32 Seed);
 // 1 almost always; now and then (about once in 25 to 40 s, its own times) a dip to .2 to .45 for under a fifth of a second.
 SIGNAL47_API double Flicker(double Time, int32 Seed);
 // Going (Show falling from 1 to 0): the size falls slower than the glow, so a light shrinks to a point as it dims.
 SIGNAL47_API double LeaveSize(double Show);
 SIGNAL47_API double LeaveGlow(double Show);
 // The point light may matter to what is seen: in range, and either in front (Facing, the cosine to the view, above -.2) or near
 // enough that its pool of light reaches round the eye.
 SIGNAL47_API bool LightWanted(double Dist, double Facing, double RadiusM, double RangeM);
 // The lights to cast shadows: the Budget nearest within RangeM. A light that has one keeps it unless another is a fifth nearer.
 SIGNAL47_API void PickShadows(const TArray<double>& Dist, int32 Budget, double RangeM, TArray<bool>& InOut);
 // The point light's place round the light's centre: a slow wander of up to a metre and a half (Low) so the shadows it throws move.
 SIGNAL47_API FVector Wander(double Time, int32 Seed, double Metres);
 // UFO-SEEN-20261122 (Tom, 9 November: "UFO lights bigger with colour twinkle"; the critics found the lights too weak to notice).
 // s47.ufo.Seen (default 1; 0 is the old look) draws every strange light and every sky light SeenScale times as big (s47.ufo.SeenScale,
 // default 4, clamped 1 to 5), with a slow colour twinkle. Only the lights' own sprites, Niagara and point lights are touched: the
 // sky dome, the stars and every sky parameter are not read or written here (the self-test holds the sky's rules equal with Seen on and off).
 SIGNAL47_API bool SeenOn();
 SIGNAL47_API double SeenScale();       // 1 with Seen off
 // The twinkle's rate in swells a second for a seed: .25 to .6, never past the strobe rule's 2.
 SIGNAL47_API double SeenRate(int32 Seed);
 // The light's colour now: Base drifting towards a partner (cold blue for the warm ones, pale amber for the cold ones) and back.
 // Base itself with Seen off. Swell: a brightness factor, .85 to 1.15, on the same slow wave.
 SIGNAL47_API FLinearColor SeenColour(const FLinearColor& Base, int32 Seed, double Time, double& Swell);
}

class SIGNAL47_API FS47StrangeLights
{
public:
 struct FSlot
 {
  FVector At = FVector::ZeroVector;     // three-space metres
  double Show = 0;                       // 0 to 1: 0 is off
  double Size = 1;                       // times the kind's core
  int32 Seed = 0;
  TOptional<FLinearColor> Color;         // the owner's colour (the response lamps' red); else Tint(Seed)
  double Boost = 1;                      // on the light and the core (an orb that looks, one fleeing)
  int32 Role = -1;                       // SKY-FLICKER-20261125: the owner's hint, 0 steady, 1 beacon, 2 strobe (S47SkyFlicker::ERole); -1 from its colour
 };
 ~FS47StrangeLights();
 // Behind the loading screen. False with -S47FxOff or without NS_S47_Orb: then the owner keeps drawing its meshes.
 // Own: the owner's look in place of the kind's (a light close in a building, not over a town); the sound keeps the kind's.
 bool Build(AS47Web* W, int32 Count, ES47StrangeKind Kind, const TCHAR* Name, const S47StrangeLook::FTune* Own = nullptr);
 const S47StrangeLook::FTune& Tuned() const { return Own.IsSet() ? Own.GetValue() : S47StrangeLook::Tune(Type); }
 bool Ready() const { return bReady; }
 int32 Num() const { return Slots.Num(); }
 // Every frame while shown. EyeUE and ForwardUE: the camera. Slots beyond the pool are ignored; missing ones are off.
 void Frame(const TArray<FSlot>& In, const FVector& EyeUE, const FVector& ForwardUE, double Time, bool bLowFx, bool bCalm);
 void Hide();
 // Read back (tests, F10, the log).
 int32 LitLights() const;
 int32 ShadowLights() const;
 int32 ActiveFx() const;
 UPointLightComponent* Light(int32 I) const;
 UNiagaraComponent* Fx(int32 I) const;
 ES47StrangeKind Kind() const { return Type; }
private:
 struct FRig
 {
  TWeakObjectPtr<UNiagaraComponent> Core, Haze;
  TWeakObjectPtr<UPointLightComponent> Light;
  bool bShadow = false, bOn = false, bGlow = false; // bGlow: the core is NS_S47_Glow (NIAGARA-PASS-20261116)
 };
 TArray<FRig> Slots;
 TArray<bool> Shadowed;
 // SKY-FLICKER-20261125 (S47SkyFlicker.h): the flare layer, one per slot, when NS_S47_SkyFlare is in the build and s47.fx.SkyFlare is on
 TSharedPtr<FS47SkyFlare> Flare;
 FString FlareName;
 TWeakObjectPtr<AS47Web> Web;
 ES47StrangeKind Type = ES47StrangeKind::Low;
 TOptional<S47StrangeLook::FTune> Own;
 double ShadowPickIn = 0;
 bool bReady = false;
};

class SIGNAL47_API FS47StrangeSound
{
public:
 // Pure: the drone's level (before the panner, which only pans) for the nearest light Dist metres off, shown at Show.
 static double DroneLevel(ES47StrangeKind Kind, double Dist, double Show = 1.0);
 // Pure: what of the near hum reaches the ear from a light Dist metres off (FS47OrbBuzz's curve stretched to the kind's reach).
 static double NearHeard(ES47StrangeKind Kind, double Dist);
 // Pure: where the near layer places a light Dist off so FS47OrbBuzz's 26 m reach becomes the kind's: Dist times this.
 static double NearScale(ES47StrangeKind Kind);

 explicit FS47StrangeSound(ES47StrangeKind InKind = ES47StrangeKind::Low, bool bInNear = true, bool bInDrone = true) : Kind(InKind), bNear(bInNear), bDrone(bInDrone) {}
 ~FS47StrangeSound();
 // Every frame. Lights: three-space, with their Show. Ear: three-space. bOn false fades it all out (and stops it after a while).
 // ReactAt: where the wired things are that answer (unset: the ground under the nearest light, Ground metres down).
 void Frame(US47Main* M, bool bOn, const TArray<FVector>& Lights, const TArray<double>& Shows, const FVector& Ear, double Dt, TOptional<FVector> ReactAt = TOptional<FVector>(), double Ground = 20);
 void Stop(double Fade = .4);
 bool DronePlaying() const { return bDroneBuilt; }
 double LastDrone() const { return Drone; }
 bool Reacted() const { return bReacted; }
 int32 Reactions() const { return ReactCount; }
 // The near layer's two voices (tests).
 const FS47OrbBuzz& NearVoice(int32 I) const { return Near[FMath::Clamp(I, 0, 1)]; }
private:
 bool BuildDrone(US47Audio* A);
 void React(US47Main* M, const FVector& At, const FVector& Ear);
 void StepBarks(US47Main* M, const FVector& Ear, double Dt);
 ES47StrangeKind Kind;
 bool bNear, bDrone;
 TWeakObjectPtr<US47Audio> Owner;
 bool bDroneBuilt = false, bReacted = false;
 double Drone = 0, OffFor = 0, FarFor = 0;
 int32 ReactCount = 0, NearIdx[2] = { -1, -1 }, BarksLeft = 0;
 double BarkIn = 0;
 FVector BarkFrom = FVector::ZeroVector;
 TSharedPtr<FS47GainNode> DroneGain;
 TSharedPtr<FS47PannerNode> DronePan;
 TArray<TSharedPtr<FS47OscillatorNode>> Tones;
 TSharedPtr<FS47BufferSourceNode> DroneSrc;
 FS47OrbBuzz Near[2];
 FRandomStream Rng;
};

namespace S47StrangeLight
{
 // -S47SelfTest: the look's pure rules, the sound's falloff, a bare pool and a bare sound.
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
 // -S47StrangeLightPreview (with -S47GraphicsReview or alone, in Play): lights low over the Sierra Motor Court and a V formation
 // overhead, for pictures. Ticked by S47GraphicsReview and the Director's frame; nothing saved, no incident.
 SIGNAL47_API void PreviewTick(US47Main* M, double Dt);
 SIGNAL47_API bool PreviewWanted();
}
