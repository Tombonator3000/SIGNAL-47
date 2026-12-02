#include "S47InvasionSneak.h"
#include "S47Audio.h"
#include "S47DevWaves.h"
#include "S47Flashlight.h"
#include "S47FieldCamera.h"
#include "S47Gamepad.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Rumble.h"
#include "S47Sneak.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "HAL/IConsoleManager.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47InvasionSneak, Log, All);

namespace S47InvasionSneakLocal
{
 TAutoConsoleVariable<int32> CvSneak(TEXT("s47.inv.Sneak"), 1,
  TEXT("INV-SNEAK-20261202 (FELT-0212): 1 INVASION's figures go by what they perceive: unseen, unheard and untouched while the player keeps low or has the gun's lamp off (the light key), a figure loses them after 2.5 s and searches slowly round where it last had them, unable to hurt, for 14 s; a thought, a heartbeat on the pad while a lost one is near, a thump when found. The light key puts the gun's lamp out and on. 0: as before (they always know where the player is, the lamp always on)."));
 TAutoConsoleVariable<int32> CvSneakQuiet(TEXT("s47.inv.SneakQuiet"), 1,
  TEXT("HORROR-SETS-20261202: 1 in INVASION what a figure knows is heard from it, not said: lost, its steps slow and spread out as it searches; found again, a short vocal; coming on again after the search, a burst of radio from it; a thought only for the first lost and the first found of a session. 0: the thoughts every time ('It's lost me.', 'It's seen me.', 'They're coming again.'), as before."));
 bool GSaidLost = false, GSaidFound = false; // (once a session, s47.inv.SneakQuiet)
 // a search step's spread, 0 to 1, the same for the same body and step
 double StepRoll(int32 Body, int32 Step)
 {
  uint32 H = HashCombine(GetTypeHash(Body), GetTypeHash(Step * 7919 + 13));
  H ^= H >> 13; H *= 0x5bd1e995u; H ^= H >> 15;
  return double(H % 10000u) / 10000.;
 }
 FS47InvasionSneakRun*& LiveRun() { static FS47InvasionSneakRun* R = nullptr; return R; }
 TWeakObjectPtr<US47Main>& KeyedFor() { static TWeakObjectPtr<US47Main> W; return W; }
 bool Finite(const FVector2D& V) { return FMath::IsFinite(V.X) && FMath::IsFinite(V.Y); }
}

bool S47InvasionSneak::On() { return S47InvasionSneakLocal::CvSneak.GetValueOnGameThread() != 0; }

bool S47InvasionSneak::Perceives(S47AlienAI::EKind K, const S47AlienAI::FSense& S, const FPlayer& P)
{
 if (!FMath::IsFinite(S.Dist)) return true;
 if (S.Dist < FoundM || S.bStruck) return true;
 if (S.Dist < S47AlienAI::SightRange(K, S)) return true;
 if (S.Noise > 0 && S.Dist < S47AlienAI::Profile(K).HearM * FMath::Clamp(S.Noise, 0., 1.)) return true;
 return S.Dist < S47Sneak::StepReach(P.FeetMps, P.Lowness);
}

bool S47InvasionSneak::MayLose(const FPlayer& P) { return !P.bLamp || S47Sneak::QuietOf(P.Lowness) > S47Sneak::LowDarkQuiet; }

S47AlienAI::FSense S47InvasionSneak::Step(FTrack& T, S47AlienAI::EKind K, const S47AlienAI::FSense& S, const FVector2D& Body, const FVector2D& Player,
 const FPlayer& P, double Dt, bool bRule, int32 Serial, EEvent* Ev)
{
 if (Ev) *Ev = EEvent::None;
 const double D = FMath::IsFinite(Dt) ? FMath::Clamp(Dt, 0., .25) : 0.;
 if (!bRule || !S47InvasionSneakLocal::Finite(Player) || !S47InvasionSneakLocal::Finite(Body))
 {
  T = FTrack(); T.Last = Player; T.bHas = S47InvasionSneakLocal::Finite(Player);
  return S;
 }
 // They came for the player: the first step they know where he is.
 if (!T.bHas) { T.Last = Player; T.bHas = true; T.Unseen = 0; }
 // Found (or never to be lost now: standing with the lamp on, or still in the hunt after a search): the true reading, as before.
 const bool bHunting = T.Unseen < 0.;
 // A shot gives the shooter away (the review of 2 Dec: shooting from the dark must not lose them again 2.5 s later): found for
 // RevealSeconds, and for as long as the player stays within RevealM of the muzzle; moved away, they come to the muzzle first.
 if (S.Noise > 0) { T.Reveal = RevealSeconds; T.ShotAt = Player; T.bShotAt = true; }
 const bool bRevealed = T.Reveal > 0.;
 T.Reveal = FMath::Max(0., T.Reveal - D);
 const bool bAtMuzzle = T.bShotAt && FVector2D::Distance(Player, T.ShotAt) < RevealM;
 if (T.bShotAt && !bAtMuzzle && !bRevealed) T.bShotAt = false; // (away from where they fired: only the muzzle is left to go to, as Last)
 const bool bSensed = Perceives(K, S, P);
 if (bSensed || !MayLose(P) || bHunting || bRevealed || bAtMuzzle)
 {
  if (T.bLost && Ev) *Ev = EEvent::Found;
  // (given away only by the shot, it remembers the muzzle: the player moving off from it is looked for there)
  T.Last = !bSensed && MayLose(P) && !bHunting && (bRevealed || bAtMuzzle) ? T.ShotAt : Player; T.bLost = false; T.LostFor = 0;
  T.Unseen = bHunting ? FMath::Min(0., T.Unseen + D) : 0.;
  return S;
 }
 T.Unseen += D;
 if (T.bLost)
 {
  T.LostFor += D;
  if (T.LostFor >= SearchSeconds)
  {
   // the search is over: they come on again, knowing where the player is for a while (the round must go on)
   T.bLost = false; T.LostFor = 0; T.Unseen = -ReHuntSeconds; T.Last = Player;
   if (Ev) *Ev = EEvent::Resumed;
   return S;
  }
 }
 else if (T.Unseen >= LoseSeconds) { T.bLost = true; T.LostFor = 0; if (Ev) *Ev = EEvent::Lost; }
 // Where it goes on: where it last had the player; lost and come there, a point of its ring round it, turning slowly.
 FVector2D Goal = T.Last;
 if (T.bLost && FVector2D::Distance(Body, T.Last) < SearchArriveM + SearchR)
 {
  const double A = double(Serial % 7) * .9 + T.LostFor * .45;
  Goal = T.Last + FVector2D(FMath::Cos(A), FMath::Sin(A)) * SearchR;
 }
 S47AlienAI::FSense R = S;
 const FVector2D To = Goal - Body;
 R.Dist = FMath::Max(To.Size(), S47AlienAI::TouchReach * 2.);
 R.Face = To.SizeSquared() > 1e-6 ? FMath::Atan2(To.Y, To.X) : S.Face;
 R.bCanSee = false; R.PlayerLook = 0; R.Noise = 0; R.bReloading = false;
 return R;
}

void S47InvasionSneak::Shape(S47AlienAI::FIntent& I, const FTrack& T, bool bRule)
{
 if (!bRule || !T.bLost) return;
 I.Pace = FMath::Min(I.Pace, SearchPace); I.bRun = false; I.bMayHurt = false;
}

S47InvasionSneak::FLights S47InvasionSneak::LightsToggle(const FLights& Now, FLights& Saved, bool bTorchUsable)
{
 if (Now.Any()) { Saved = Now; return FLights(); }
 FLights Back = Saved; Back.bTorch &= bTorchUsable;
 if (!Back.Any()) Back.bGun = true;
 return Back;
}

bool S47InvasionSneak::QuietOn() { return S47InvasionSneakLocal::CvSneakQuiet.GetValueOnGameThread() != 0; }
double S47InvasionSneak::SearchStepEvery(double LostFor, double Roll)
{
 const double K = FMath::Clamp(FMath::IsFinite(LostFor) ? LostFor / SearchSeconds : 0., 0., 1.);
 const double R = FMath::IsFinite(Roll) ? FMath::Clamp(Roll, 0., 1.) : .5;
 // a walk's step at first, then slower, with pauses: the spread grows as it goes
 return FMath::Lerp(.6, 1.6, K) * (1. + (R - .5) * FMath::Lerp(.2, 1.1, K));
}
bool S47InvasionSneak::SayFor(EEvent Ev, bool bQuiet, bool bSaidBefore)
{
 if (Ev == EEvent::None) return false;
 if (!bQuiet) return true;
 return Ev != EEvent::Resumed && !bSaidBefore;
}
double S47InvasionSneak::BeatEvery(double Dist) { return FMath::Lerp(.55, 1.25, FMath::Clamp(FMath::IsFinite(Dist) ? Dist / CloseM : 1., 0., 1.)); }
double S47InvasionSneak::BeatStrength(double Dist) { return FMath::Lerp(.75, .25, FMath::Clamp(FMath::IsFinite(Dist) ? Dist / CloseM : 1., 0., 1.)); }

bool S47InvasionSneak::SelfTest(TArray<FString>& Lines)
{
 using namespace S47AlienAI;
 bool Ok = true;
 auto Check = [&](bool Pass, const FString& What) { Lines.Add(FString::Printf(TEXT("%s INV-SNEAK: %s"), Pass ? TEXT("OK") : TEXT("FAIL"), *What)); Ok &= Pass; };
 FSense S; S.Dist = 18; S.Face = 0; S.PlayerLit = .35; S.PlayerLowness = 1; S.bCanSee = true; S.Noise = 0;
 const FVector2D Body(0, 0), Player(18, 0);
 FPlayer Low; Low.Lowness = 1; Low.bLamp = false; Low.FeetMps = .6;
 FPlayer Stand; Stand.Lowness = 0; Stand.bLamp = true; Stand.FeetMps = 1.4;
 // the dark and the crouch shorten the small one's sight below 18 m; standing lit it sees the player there
 FSense Lit = S; Lit.PlayerLit = 1; Lit.PlayerLowness = 0;
 Check(!Perceives(EKind::Small, S, Low) && Perceives(EKind::Small, Lit, Stand), FString::Printf(TEXT("the small one sees a standing, lit player at 18 m (reach %.1f m), not a crouched one in the dark (reach %.1f m)"), SightRange(EKind::Small, Lit), SightRange(EKind::Small, S)));
 {
  FSense Near = S; Near.Dist = 2; FSense Shot = S; Shot.Noise = 1; FSense Hit = S; Hit.bStruck = true;
  Check(Perceives(EKind::Small, Near, Low) && Perceives(EKind::Small, Shot, Low) && Perceives(EKind::Small, Hit, Low), TEXT("never invisible: within 2.4 m, a shot, a round taken"));
  FSense Behind = Lit; Behind.bCanSee = false; Behind.Dist = 5;
  Check(Perceives(EKind::Small, Behind, Stand) && !Perceives(EKind::Small, Behind, Low), TEXT("behind cover 5 m off a walk is heard, a crouched creep is not"));
 }
 // a track: lost after LoseSeconds unperceived, low and dark; the reading toward where it last had the player
 {
  FTrack T; EEvent Ev = EEvent::None; int32 LostAt = -1;
  // seen once at 18 m standing lit (Lit), then crouched in the dark, moved 6 m aside
  Step(T, EKind::Small, Lit, Body, Player, Stand, .1, true, 1, &Ev);
  const FVector2D Moved(18, 6);
  FSense Now = S; Now.Dist = Moved.Size(); Now.Face = FMath::Atan2(6., 18.);
  FSense Got;
  for (int32 F = 0; F < 40; ++F) { Got = Step(T, EKind::Small, Now, Body, Moved, Low, .1, true, 1, &Ev); if (Ev == EEvent::Lost && LostAt < 0) LostAt = F; }
  Check(T.bLost && LostAt >= 23 && LostAt <= 25 && FMath::IsNearlyEqual(Got.Face, 0., 1e-6) && FMath::IsNearlyEqual(Got.Dist, 18., 1e-6) && !Got.bCanSee,
   FString::Printf(TEXT("crouched in the dark and unperceived it loses the player after %.1f s (at %.1f s) and goes to where it last had them, 18 m on its old heading"), LoseSeconds, (LostAt + 1) * .1));
  FIntent I; I.Pace = 1; I.bRun = true; I.bMayHurt = true;
  Shape(I, T, true);
  FIntent Off; Off.Pace = 1; Off.bRun = true; Off.bMayHurt = true; Shape(Off, T, false);
  Check(I.Pace == SearchPace && !I.bRun && !I.bMayHurt && Off.Pace == 1 && Off.bRun && Off.bMayHurt, TEXT("lost, it searches at a walk and cannot hurt; the rule off, the intent untouched"));
  // stands up with the lamp on: found at once, the true reading again
  FSense Up = Lit; Up.Dist = Moved.Size(); Up.Face = Now.Face; Up.bCanSee = false;
  const FSense Back = Step(T, EKind::Small, Up, Body, Moved, Stand, .1, true, 1, &Ev);
  Check(Ev == EEvent::Found && !T.bLost && Back.Dist == Up.Dist && Back.Face == Up.Face, TEXT("standing up with the lamp on, it has the player again at once"));
 }
 // the search ends and they come on again, the true reading for ReHuntSeconds
 {
  FTrack T; EEvent Ev = EEvent::None; bool bResumed = false;
  for (int32 F = 0; F < int32((LoseSeconds + SearchSeconds) / .1) + 5; ++F) { Step(T, EKind::Small, S, Body, Player, Low, .1, true, 2, &Ev); bResumed |= Ev == EEvent::Resumed; }
  const FSense After = Step(T, EKind::Small, S, Body, Player, Low, .1, true, 2, &Ev);
  Check(bResumed && !T.bLost && T.Unseen < 0 && After.Dist == S.Dist, FString::Printf(TEXT("after %.0f s of search they come on again, knowing where the player is for %.0f s"), SearchSeconds, ReHuntSeconds));
 }
 // standing with the lamp on, unperceived behind a wall: never lost (as before); the rule off: S to the bit
 {
  FTrack T; EEvent Ev = EEvent::None; FSense Wall = Lit; Wall.bCanSee = false; Wall.Dist = 20;
  bool bEver = false; FSense Got;
  for (int32 F = 0; F < 60; ++F) { Got = Step(T, EKind::Tall, Wall, Body, FVector2D(20, 0), Stand, .1, true, 3, &Ev); bEver |= T.bLost; }
  FTrack T2; bool bSame = true;
  for (int32 F = 0; F < 60; ++F) { const FSense G = Step(T2, EKind::Tall, S, Body, Player, Low, .1, false, 3); bSame &= G.Dist == S.Dist && G.Face == S.Face && G.bCanSee == S.bCanSee; }
  Check(!bEver && Got.Dist == Wall.Dist && bSame && !T2.bLost, TEXT("standing lit behind a wall it is never lost (as before); s47.inv.Sneak 0: the reading exactly as given"));
 }
 // a shot from the dark gives the shooter away: never lost while they stay by the muzzle; moved off, it goes to the muzzle, then loses them
 {
  FTrack T; EEvent Ev = EEvent::None; bool bEverLost = false;
  FSense Shot = S; Shot.Noise = 1;
  Step(T, EKind::Small, Shot, Body, Player, Low, .1, true, 4, &Ev);
  for (int32 F = 0; F < 200; ++F) { Step(T, EKind::Small, S, Body, Player, Low, .1, true, 4, &Ev); bEverLost |= T.bLost; }
  const FVector2D Off(18, 12);
  FSense Away = S; Away.Dist = Off.Size(); Away.Face = FMath::Atan2(12., 18.);
  const FSense First = Step(T, EKind::Small, Away, Body, Off, Low, .1, true, 4, &Ev);
  int32 LostAt = -1;
  for (int32 F = 0; F < 60; ++F) { Step(T, EKind::Small, Away, Body, Off, Low, .1, true, 4, &Ev); if (Ev == EEvent::Lost && LostAt < 0) LostAt = F; }
  Check(!bEverLost && FMath::IsNearlyEqual(First.Dist, 18., 1e-6) && FMath::IsNearlyEqual(First.Face, 0., 1e-6) && LostAt >= 20 && T.bLost,
   FString::Printf(TEXT("a shot from the dark: never lost in 20 s by the muzzle; moved 12 m off it goes to the muzzle and loses them after %.1f s"), (LostAt + 1) * .1));
  FTrack R; Step(R, EKind::Small, Shot, Body, Player, Low, .1, true, 5, &Ev);
  bool bHeld = true; for (int32 F = 0; F < 55; ++F) { Step(R, EKind::Small, Away, Body, Off, Low, .1, true, 5, &Ev); bHeld &= !R.bLost; }
  Check(bHeld, FString::Printf(TEXT("fired and run off at once: found for %.0f s wherever the player goes"), RevealSeconds));
 }
 // the light key's one toggle: dark and back, round trip, whatever was on
 {
  bool bTrip = true;
  for (int32 Mask = 1; Mask < 4; ++Mask)
  {
   FLights Saved; FLights On; On.bGun = (Mask & 1) != 0; On.bTorch = (Mask & 2) != 0;
   const FLights Dark = LightsToggle(On, Saved, true), Back = LightsToggle(Dark, Saved, true);
   bTrip &= !Dark.Any() && Back.bGun == On.bGun && Back.bTorch == On.bTorch;
  }
  FLights Fresh; const FLights First = LightsToggle(FLights(), Fresh, true);
  FLights Saved2; FLights Both; Both.bGun = Both.bTorch = true;
  const FLights Dark2 = LightsToggle(Both, Saved2, true), NoTorch = LightsToggle(Dark2, Saved2, false);
  FLights Saved3; FLights TorchOnly; TorchOnly.bTorch = true;
  const FLights Dark3 = LightsToggle(TorchOnly, Saved3, true), Dead = LightsToggle(Dark3, Saved3, false);
  Check(bTrip && First.bGun && !First.bTorch && NoTorch.bGun && !NoTorch.bTorch && Dead.bGun && !Dead.bTorch,
   TEXT("the light key: anything on and all go dark; again and exactly what was on comes back (the gun's lamp, the flashlight, both); nothing before: the gun's lamp; a flashlight gone dead: the gun's lamp instead"));
 }
 Check(BeatEvery(1) < BeatEvery(6) && BeatStrength(1) > BeatStrength(6) && BeatEvery(std::numeric_limits<double>::quiet_NaN()) == BeatEvery(CloseM), TEXT("the heartbeat is quicker and stronger the nearer a lost one is"));
 // HORROR-SETS-20261202 (critique 11): s47.inv.SneakQuiet
 Check(QuietOn(), TEXT("HORROR-SETS: s47.inv.SneakQuiet is 1 as shipped"));
 Check(SayFor(EEvent::Lost, true, false) && !SayFor(EEvent::Lost, true, true) && SayFor(EEvent::Found, true, false) && !SayFor(EEvent::Found, true, true)
  && !SayFor(EEvent::Resumed, true, false) && !SayFor(EEvent::None, true, false),
  TEXT("HORROR-SETS (11): only the first lost and the first found of a session are said; coming on again never (it is heard)"));
 Check(SayFor(EEvent::Lost, false, true) && SayFor(EEvent::Found, false, true) && SayFor(EEvent::Resumed, false, true), TEXT("HORROR-SETS (11): s47.inv.SneakQuiet 0: every one said, as before"));
 {
  bool bSlower = SearchStepEvery(0., .5) < SearchStepEvery(SearchSeconds * .5, .5) && SearchStepEvery(SearchSeconds * .5, .5) < SearchStepEvery(SearchSeconds, .5);
  const double EarlySpread = SearchStepEvery(0., 1.) - SearchStepEvery(0., 0.), LateSpread = SearchStepEvery(SearchSeconds, 1.) - SearchStepEvery(SearchSeconds, 0.);
  bool bSane = true;
  for (double L = 0; L <= SearchSeconds * 1.5; L += .5) for (double R = 0; R <= 1.; R += .1) { const double E = SearchStepEvery(L, R); bSane &= E >= .3 && E <= 2.6; }
  Check(bSlower && LateSpread > EarlySpread * 2. && bSane && SearchStepEvery(std::numeric_limits<double>::quiet_NaN(), .5) == SearchStepEvery(0., .5),
   TEXT("HORROR-SETS (11): a lost one's steps slow down and spread out as it searches"));
 }
 Check(MayLose(Low) && !MayLose(Stand) && MayLose(FPlayer{ 0, false, 1 }) && MayLose(FPlayer{ 1, true, 0 }), TEXT("lost only with the player low or the lamp off"));
 return Ok;
}

// ---------- the round's side ----------

FS47InvasionSneakRun::FS47InvasionSneakRun(US47Main* InM) : M(InM) {}
FS47InvasionSneakRun::~FS47InvasionSneakRun() { if (S47InvasionSneakLocal::LiveRun() == this) S47InvasionSneakLocal::LiveRun() = nullptr; }
FS47InvasionSneakRun* FS47InvasionSneakRun::Live() { return S47InvasionSneakLocal::LiveRun(); }

void FS47InvasionSneakRun::Begin()
{
 S47InvasionSneakLocal::LiveRun() = this;
 Bodies.Reset(); Clock = 0; BeatWait = 0; ThoughtAt = -1e9; bFeetWas = false; FeetMps = 0; bLampDark = false; Losses = 0;
 S47InvasionSneakLocal::GSaidLost = S47InvasionSneakLocal::GSaidFound = false; // (s47.inv.SneakQuiet: the first of each said again per round's session)
 if (!M) return;
 // The light key in INVASION: the gun's lamp (first in the list, so the flashlight's own handler is not asked). Registered once.
 if (S47InvasionSneakLocal::KeyedFor().Get() != M)
 {
  S47InvasionSneakLocal::KeyedFor() = M;
  M->Keys.Insert(US47Main::FKeyHandler{ FKey(), [] { FS47InvasionSneakRun* R = Live(); return R && R->ToggleLamp(); }, false, FName(TEXT("light")) }, 0);
 }
 static bool bToldLamp = false; // (once a session)
 if (S47InvasionSneak::On() && !bToldLamp && M->UI)
 {
  bToldLamp = true;
  const FString Key = S47Gamepad::Hint(S47Keys::Label(TEXT("light")), S47Gamepad::Label(TEXT("light")));
  const FS47DevWaves::FSpeaks Mine;
  M->UI->Toast(FString::Printf(TEXT("Keep low and put the lamp out (%s): out of their sight and hearing, they lose you."), *Key), 5.f);
 }
}

bool FS47InvasionSneakRun::LampDark() const { return bLampDark && S47InvasionSneak::On(); }

bool FS47InvasionSneakRun::ToggleLamp()
{
 if (!S47InvasionSneak::On() || !M || !FS47DevWaves::On(M) || M->Mode != US47Main::EMode::Play || M->ModalOpen()) return false;
 // (the review of 2 Dec) the camera raised: the key is its flash. Otherwise one "lights" toggle for the gun's lamp and the flashlight:
 // anything on and all go dark; all dark and what was on comes back (S47InvasionSneak::LightsToggle)
 if (M->FieldCamera && M->FieldCamera->bRaised) return false;
 FS47Flashlight* Torch = M->Night && M->Night->Flashlight ? M->Night->Flashlight.Get() : nullptr;
 S47InvasionSneak::FLights Now; Now.bGun = !bLampDark; Now.bTorch = Torch && Torch->bOn;
 const S47InvasionSneak::FLights Next = S47InvasionSneak::LightsToggle(Now, SavedLights, Torch && Torch->bHave && !Torch->Dead());
 bLampDark = !Next.bGun;
 if (Torch && Torch->bOn != Next.bTorch) Torch->bOn = Next.bTorch;
 if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .45f, .Rate = Next.Any() ? 1.2f : .85f });
 UE_LOG(LogS47InvasionSneak, Display, TEXT("S47: INVASION: lights %s (gun's lamp %s, flashlight %s)"), Next.Any() ? TEXT("back") : TEXT("out"), Next.bGun ? TEXT("on") : TEXT("out"), Next.bTorch ? TEXT("on") : TEXT("out"));
 return true;
}

S47InvasionSneak::FPlayer FS47InvasionSneakRun::PlayerNow() const
{
 S47InvasionSneak::FPlayer P;
 const AS47Walker* W = M ? M->Player.Get() : nullptr;
 P.Lowness = W ? W->Sneak() : 0.;
 const bool bTorch = M && M->Night && M->Night->Flashlight && M->Night->Flashlight->bOn;
 P.bLamp = !LampDark() || bTorch;
 P.FeetMps = FeetMps;
 return P;
}

bool FS47InvasionSneakRun::Think(const FString& Text, bool bForce)
{
 if (!M || (!bForce && Clock - ThoughtAt < S47InvasionSneak::ThoughtGap)) return false;
 ThoughtAt = Clock;
 S47Felt::DangerThought(M, Text, 3.5f);
 return true;
}

S47AlienAI::FSense FS47InvasionSneakRun::Sense(int32 Serial, S47AlienAI::EKind K, const S47AlienAI::FSense& S, const FVector2D& Body, const FVector2D& Player, double Dt, const FVector* At3)
{
 const bool bRule = S47InvasionSneak::On();
 FBodyNow& B = Bodies.FindOrAdd(Serial);
 S47InvasionSneak::EEvent Ev = S47InvasionSneak::EEvent::None;
 const S47AlienAI::FSense Out = S47InvasionSneak::Step(B.T, K, S, Body, Player, PlayerNow(), Dt, bRule, Serial, &Ev);
 B.Dist = S.Dist; B.At = Clock;
 if (At3) { B.Pos = *At3; B.bPos = true; }
 if (!bRule || !M) return Out;
 using S47InvasionSneak::EEvent;
 using namespace S47InvasionSneakLocal;
 const bool bQuiet = S47InvasionSneak::QuietOn();
 if (Ev == EEvent::Lost)
 {
  ++Losses;
  B.StepWait = .4; B.Steps = 0; // (s47.inv.SneakQuiet: its search steps begin)
  UE_LOG(LogS47InvasionSneak, Display, TEXT("S47: INVASION: the %s lost the player %.1f m off (low %.2f, lamp %s)"), S47AlienAI::KindName(K), S.Dist, PlayerNow().Lowness, PlayerNow().bLamp ? TEXT("on") : TEXT("out"));
  if (S.Dist < S47InvasionSneak::TellM)
  {
   if (S47InvasionSneak::SayFor(Ev, bQuiet, GSaidLost)) { if (Think(S.Dist < S47InvasionSneak::CloseM ? TEXT("It walked right past me. Stay down.") : TEXT("It's lost me. Stay low, stay dark.")) && bQuiet) GSaidLost = true; }
   S47Rumble::Pulse(M, .35f, .5f, S47Rumble::Heartbeat);
   BeatWait = FMath::Max(BeatWait, .6);
  }
 }
 else if (Ev == EEvent::Found)
 {
  UE_LOG(LogS47InvasionSneak, Display, TEXT("S47: INVASION: the %s found the player again %.1f m off"), S47AlienAI::KindName(K), S.Dist);
  if (S.Dist < S47InvasionSneak::TellM)
  {
   if (S47InvasionSneak::SayFor(Ev, bQuiet, GSaidFound)) { if (Think(TEXT("It's seen me."), true) && bQuiet) GSaidFound = true; }
   if (bQuiet) B.bFoundVoice = true; // (the shooter voices it from the body: TakeFoundVoice)
   S47Rumble::Pulse(M, .7f, .3f, S47Rumble::Thump);
   S47Felt::Shake(M, .35);
  }
 }
 else if (Ev == EEvent::Resumed && S.Dist < S47InvasionSneak::TellM * 1.5)
 {
  if (S47InvasionSneak::SayFor(Ev, bQuiet, false)) Think(TEXT("They're coming again. They know where I am."));
  S47Rumble::Pulse(M, .4f, .6f, S47Rumble::Low);
  // (s47.inv.SneakQuiet) a burst of radio from where it stands
  if (bQuiet && B.bPos && M->Audio) M->Audio->Sfx(TEXT("alienRadio"), FS47Sound{ .Gain = .5f, .Rate = .85f, .At = B.Pos + FVector(0, 1.6, 0), .Dur = .6f });
 }
 return Out;
}

bool FS47InvasionSneakRun::TakeFoundVoice(int32 Serial)
{
 FBodyNow* B = Bodies.Find(Serial);
 if (!B || !B->bFoundVoice) return false;
 B->bFoundVoice = false;
 return S47InvasionSneak::On() && S47InvasionSneak::QuietOn();
}

void FS47InvasionSneakRun::Shape(int32 Serial, S47AlienAI::FIntent& I) const
{
 if (const FBodyNow* B = Bodies.Find(Serial)) S47InvasionSneak::Shape(I, B->T, S47InvasionSneak::On());
}

void FS47InvasionSneakRun::Step(double Dt)
{
 const double D = FMath::IsFinite(Dt) ? FMath::Clamp(Dt, 0., .25) : 0.;
 Clock += D;
 const AS47Walker* W = M ? M->Player.Get() : nullptr;
 if (!W) return;
 const FVector2D Feet(W->Pos.X, W->Pos.Z);
 if (bFeetWas && D > 0) FeetMps += (FVector2D::Distance(Feet, FeetWas) / D - FeetMps) * FMath::Min(1., D * 8.);
 FeetWas = Feet; bFeetWas = true;
 if (!S47InvasionSneak::On()) return;
 // the heartbeat: the nearest lost one still out (asked this last half second), within CloseM
 double Near = 1e9;
 for (const TPair<int32, FBodyNow>& P : Bodies) if (P.Value.T.bLost && Clock - P.Value.At < .5) Near = FMath::Min(Near, P.Value.Dist);
 // HORROR-SETS-20261202 (s47.inv.SneakQuiet): a lost one's search is heard: its steps, slowing and spreading out as it goes
 if (S47InvasionSneak::QuietOn() && M && M->Audio)
 {
  static const TCHAR* const StepKeys[] = { TEXT("stepConcrete1"), TEXT("stepConcrete2"), TEXT("stepConcrete3") };
  for (TPair<int32, FBodyNow>& P : Bodies)
  {
   FBodyNow& B = P.Value;
   if (!B.T.bLost || !B.bPos || Clock - B.At >= .5 || B.Dist >= S47InvasionSneak::TellM) continue;
   B.StepWait -= D;
   if (B.StepWait > 0) continue;
   const double Roll = S47InvasionSneakLocal::StepRoll(P.Key, B.Steps);
   B.StepWait = S47InvasionSneak::SearchStepEvery(B.T.LostFor, Roll);
   const float Fade = float(FMath::Lerp(.5, .28, FMath::Clamp(B.T.LostFor / S47InvasionSneak::SearchSeconds, 0., 1.)));
   M->Audio->Sfx(StepKeys[B.Steps % 3], FS47Sound{ .Gain = Fade, .Rate = float(.78 + .08 * Roll), .At = B.Pos + FVector(0, .05, 0) });
   ++B.Steps;
  }
 }
 BeatWait -= D;
 if (Near < S47InvasionSneak::CloseM && BeatWait <= 0)
 {
  BeatWait = S47InvasionSneak::BeatEvery(Near);
  S47Rumble::Pulse(M, float(S47InvasionSneak::BeatStrength(Near)), .4f, S47Rumble::Heartbeat);
 }
}
