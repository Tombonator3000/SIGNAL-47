#include "S47AlienAI.h"
#include "S47Sneak.h"
#include "S47TripoCreature.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// ALIEN-AI-20261116: see S47AlienAI.h. Pure: no world, no body; the self-test drives it.
namespace S47AlienAILocal
{
 using namespace S47AlienAI;
 inline double Smooth(double X) { const double T = FMath::Clamp(X, 0., 1.); return T * T * (3. - 2. * T); }
 inline double Wrap(double A) { return FMath::UnwindRadians(A); }
 // a body's own number 0..1 from its serial, so two of a kind never weave or spread alike
 inline double SeedOf(int32 Serial) { return FMath::Frac(FMath::Sin(double(Serial) * 12.9898 + 4.1) * 43758.5453); }
 void Set(FBrain& B, EState S) { if (B.State != S) { B.State = S; B.StateT = 0; } }
 void Play(FBrain& B, ES47Clip Clip, double Seconds) { if (Clip != ES47Clip::Num) { B.Act = Clip; B.ActLeft = Seconds; } }
}

const S47AlienAI::FProfile& S47AlienAI::Profile(EKind K)
{
 // Name, body, height, radius, pace, health, score, sight, hearing, weave, flank, cover, ambush, group, low, rush; death, hit, attack, watch.
 // The clips are the ones each Tripo body came with (Content/Licensed/TripoNPC): the small Roswell has afraid, fall, listen, run, sneak,
 // walk; the Pale One angry, frustrated, idle, walk (no fall); the Tall One fall, freeze, idle, listen, observe, run, sneak, walk.
 static const FProfile All[int32(EKind::Num)] = {
  { TEXT("small Roswell"), EBody::Skinned, 1.2, .32, 1.15, 2, 100, 30, 60, .55, .6, .85, 0, .3, .3, 7, ES47Clip::Fall, ES47Clip::Afraid, ES47Clip::Num, ES47Clip::Listen },
  { TEXT("Pale One"), EBody::Skinned, 2.0, .4, 1.0, 4, 200, 34, 70, .75, .95, .2, 0, .2, 0, 8, ES47Clip::Num, ES47Clip::Frustrated, ES47Clip::Angry, ES47Clip::Idle },
  { TEXT("Tall One"), EBody::Skinned, 2.5, .4, .85, 10, 600, 45, 90, .15, .4, .3, 9, 0, 0, 12, ES47Clip::Fall, ES47Clip::Num, ES47Clip::Num, ES47Clip::Observe },
  { TEXT("crab"), EBody::Crab, .95, .6, 1.3, 3, 250, 28, 60, 1., .7, 0, 0, .4, 1, 10, ES47Clip::Num, ES47Clip::Num, ES47Clip::Num, ES47Clip::Num },
  { TEXT("Nordic"), EBody::Statue, 1.96, .38, .9, 5, 300, 40, 70, .05, .3, 0, 0, 1, 0, 7, ES47Clip::Num, ES47Clip::Num, ES47Clip::Num, ES47Clip::Num },
  { TEXT("Cosmic one"), EBody::Statue, 2.3, .4, .8, 6, 400, 50, 80, .2, .5, 0, 3, 0, 0, 6, ES47Clip::Num, ES47Clip::Num, ES47Clip::Num, ES47Clip::Num },
 };
 return All[FMath::Clamp(int32(K), 0, int32(EKind::Num) - 1)];
}

const TCHAR* S47AlienAI::KindName(EKind K) { return Profile(K).Name; }

const TCHAR* S47AlienAI::StateName(EState S)
{
 static const TCHAR* const Names[] = { TEXT("lurk"), TEXT("watch"), TEXT("stalk"), TEXT("flank"), TEXT("cover"), TEXT("ambush"), TEXT("encircle"),
  TEXT("rush"), TEXT("attack"), TEXT("recoil"), TEXT("flee"), TEXT("vanish"), TEXT("dead") };
 static_assert(UE_ARRAY_COUNT(Names) == int32(EState::Num), "a name for every state");
 return Names[FMath::Clamp(int32(S), 0, int32(EState::Num) - 1)];
}

bool S47AlienAI::MayEverHurt(EUse Use) { return Use == EUse::Invasion; }

void S47AlienAI::Begin(FBrain& B, EKind K, int32 Serial, EUse Use)
{
 B = FBrain();
 B.Serial = Serial;
 B.Seed = S47AlienAILocal::SeedOf(Serial);
 // In INVASION they know roughly where the player is (they came for him); in Freeform they have to find him.
 B.Aware = Use == EUse::Invasion ? .5 : 0.;
 B.Wait = .3 + .6 * B.Seed;
 (void)K;
}

double S47AlienAI::SightRange(EKind K, const FSense& S)
{
 if (!S.bCanSee) return 0.;
 const double Lit = FMath::Clamp(S.PlayerLit, 0., 1.);
 const double Upright = Profile(K).SightM * FMath::Lerp(DarkSight, 1., Lit);
 const double Low = S47Sneak::SightReach(S.PlayerLowness) / S47Sneak::SightReach(0.);
 // A lamp makes low movement easier to see. Even with the INVASION gun lamp, the lower silhouette still matters.
 return Upright * FMath::Lerp(Low, 1., Lit * .75);
}

bool S47AlienAI::Perceives(EKind K, const FSense& S)
{
 // As Think has it: the player seen (the lamp makes him plain, the dark hides him), a shot heard, a round taken.
 const FProfile& P = Profile(K);
 const double Sight = SightRange(K, S);
 return S.Dist < Sight || (S.Noise > 0 && S.Dist < P.HearM * FMath::Clamp(S.Noise, 0., 1.)) || S.bStruck;
}

S47AlienAI::FSense S47AlienAI::InvasionTrueReading(const FSense& Real)
{
 // They came for him (Begin: aware from the start). Named, so that a search for the exception finds it here and only here.
 return Real;
}

S47AlienAI::FSense S47AlienAI::Observed(FKnown& Mem, EKind K, const FSense& Real, const FVector2D& Body, const FVector2D& Player, double BodyYaw, EUse Use)
{
 // INVASION: they came for the player and know where he is (Begin), seen or not. The true reading, on purpose: the named exception.
 if (Use == EUse::Invasion) return InvasionTrueReading(Real);
 if (Perceives(K, Real)) { Mem.At = Player; Mem.bHas = true; return Real; }
 // Freeform, and it neither sees nor hears the player now: it goes by where it last did, and cannot tell whether it is looked at.
 // With nothing to go on yet, the player is nowhere (far off, the way it happens to face). The lamp on it (Light) it still feels.
 FSense S = Real;
 S.bCanSee = false; S.Noise = 0; S.PlayerLook = 0; S.bCover = false;
 const FVector2D To = Mem.At - Body;
 S.Dist = Mem.bHas ? To.Size() : 100.;
 S.Face = Mem.bHas && S.Dist > .01 ? FMath::Atan2(To.Y, To.X) : BodyYaw;
 return S;
}

S47AlienAI::FIntent S47AlienAI::Think(FBrain& B, EKind K, const FSense& S, EUse Use, double Dt)
{
 using namespace S47AlienAILocal;
 const FProfile& P = Profile(K);
 FIntent I;
 Dt = FMath::Clamp(FMath::IsFinite(Dt) ? Dt : 0., 0., .25);
 B.Clock += Dt; B.StateT += Dt; B.Wait = FMath::Max(0., B.Wait - Dt);
 I.Heading = S.Face; I.Stand = P.Watch; I.Low = P.Low;
 if (B.State == EState::Dead) { I.Act = P.Death; return I; }
 // ---- what it perceives: the player seen (the lamp makes him plain, the dark hides him), a shot heard, a round taken ----
 const double Sight = SightRange(K, S);
 const bool bSees = S.Dist < Sight, bHears = S.Noise > 0 && S.Dist < P.HearM * FMath::Clamp(S.Noise, 0., 1.);
 if (bSees || bHears || S.bStruck) B.Aware = FMath::Min(1., B.Aware + Dt * (bSees ? 1.2 : 0.) + (bHears ? .25 : 0.) + (S.bStruck ? 1. : 0.));
 else B.Aware = FMath::Max(0., B.Aware - Dt * .08);
 B.LookedAt = S47Stare::Look(B.LookedAt, bSees && S.PlayerLook > .93, Dt);
 B.ActLeft -= Dt;
 if (B.ActLeft <= 0) B.Act = ES47Clip::Num;
 const double Sign = B.Serial % 2 ? 1. : -1.;
 const double Zig = FMath::Sin(B.Clock * (2.2 + B.Seed) + B.Seed * 6.283) * P.Zig;
 const auto Away = [&](double Spread) { return S.Face + PI + Spread; };

 // ---------------- Freeform: watch, keep low, slip away, be gone; never touch ----------------
 if (Use == EUse::Freeform)
 {
  if (S.bStruck) { Play(B, P.Hit, .6); Set(B, EState::Flee); }
  // LOOP-R4C: from the fifth night it holds its ground when stared at, and comes in while you look away (BoldFrom)
  const bool bBold = S47Stare::Bold(S.Night);
  const double NearM = bBold ? BoldNearM : FreeformNearM, KeepM = bBold ? BoldKeepM : WatchKeepM;
  const bool bWatched = bSees && S.PlayerLook > .93;
  switch (B.State)
  {
  case EState::Lurk:
   if (B.Aware > .4 && B.Wait <= 0) Set(B, EState::Watch);
   break;
  case EState::Watch:
   // stands where it is and looks; too near, or looked at too long, and it goes (from night five: it freezes instead)
   if (S.Dist < NearM || (!bBold && S47Stare::Caught(B.LookedAt))) Set(B, EState::Flee);
   else if (bBold && S47Stare::Caught(B.LookedAt)) Set(B, EState::Ambush);
   else if (S.Dist < KeepM) Set(B, EState::Stalk);
   else if (B.StateT > 8. && S.Dist > 16.) Set(B, EState::Stalk);
   else if (bBold && B.StateT > 3. && S.PlayerLook < LookAwayBelow) Set(B, EState::Stalk);
   break;
  case EState::Stalk:
   if (S.Dist < NearM || (!bBold && S47Stare::Caught(B.LookedAt))) Set(B, EState::Flee);
   else if (bBold && S47Stare::Caught(B.LookedAt)) Set(B, EState::Ambush);
   else if (!bBold && S.Dist >= 10. && S.Dist <= 16. && B.StateT > 1.5) Set(B, EState::Watch);
   else if (bBold && B.StateT > 40.) Set(B, EState::Vanish); // (it has stood at the edge of the light long enough)
   break;
  case EState::Ambush:
   // LOOP-R4C: frozen where the stare caught it, FreezeSeconds at least; then in again the moment the player looks away
   if (S.Dist < NearM) Set(B, EState::Flee);
   else if (S47Stare::LetGo(B.StateT, S.PlayerLook < LookAwayBelow)) { B.LookedAt = 0; Set(B, EState::Stalk); }
   break;
  case EState::Flee:
   if (B.StateT > 2.5) Set(B, EState::Vanish);
   break;
  case EState::Vanish: break;
  default: Set(B, EState::Watch); break;
  }
  switch (B.State)
  {
  case EState::Stalk:
   if (bBold)
   {
    // LOOP-R4C: straight in, low and slow, only while it is not looked at; at KeepM it stands
    I.Heading = S.Face + Zig * .15;
    I.Pace = bWatched || S.Dist <= KeepM ? 0. : .45; I.Low = FMath::Max(P.Low, .6);
    break;
   }
   // round the side, low: away when too near, in a little when far
   I.Heading = S.Dist < KeepM ? Away(Sign * .6 + Zig * .4) : S.Face + Sign * 1.15;
   I.Pace = .55; I.Low = FMath::Max(P.Low, .5);
   break;
  case EState::Ambush: I.Heading = S.Face; I.Pace = 0; break;
  case EState::Flee: I.Heading = Away(Sign * .35); I.Pace = 1.05; I.bRun = true; break;
  case EState::Vanish: I.Heading = Away(0); I.Pace = .3; I.Shown = FMath::Max(0., 1. - B.StateT); break;
  default: I.Pace = 0; break;
  }
  I.bMayHurt = false;
  I.Act = B.Act;
  B.LastHeading = I.Heading;
  B.Goal = FVector2D(FMath::Cos(I.Heading), FMath::Sin(I.Heading)) * FMath::Min(S.Dist, 12.);
  return I;
 }

 // ---------------- INVASION: each kind comes its own way ----------------
 if (S.bStruck)
 {
  Play(B, P.Hit, .5);
  if (K == EKind::Small && S.HealthK < .6) Set(B, S.bCover && S.CoverDist < 9. ? EState::Cover : EState::Recoil);
  else if (B.State == EState::Ambush || B.State == EState::Encircle) Set(B, EState::Rush); // fired on: it is found, and comes
 }
 const bool bNear = S.Dist < P.RushM;
 if (B.State == EState::Lurk && B.Wait <= 0)
 {
  switch (K)
  {
  case EKind::Tall: Set(B, EState::Ambush); break;
  case EKind::Nordic: Set(B, EState::Encircle); break;
  case EKind::Pale: case EKind::Crab: Set(B, EState::Flank); break;
  default: Set(B, S.bCover && S.CoverDist < 14. ? EState::Cover : EState::Stalk); break;
  }
 }
 if (S.Dist <= TouchReach * 1.05) Set(B, EState::Attack);
 switch (B.State)
 {
 case EState::Attack: if (S.Dist > TouchReach * 1.7) Set(B, EState::Rush); break;
 case EState::Stalk: case EState::Flank:
  if (bNear) { if (K == EKind::Pale) Play(B, P.Attack, .7); Set(B, EState::Rush); }
  // the small ones go from cover to cover on the way in
  else if (K == EKind::Small && S.bCover && S.CoverDist > 1.5 && S.CoverDist < 10. && FMath::Abs(Wrap(S.CoverHeading - S.Face)) < 1.2 && B.Wait <= 0) Set(B, EState::Cover);
  break;
 case EState::Cover:
  // at its cover it crouches and waits a moment, then goes on to the next
  if (!S.bCover || bNear) Set(B, bNear ? EState::Rush : EState::Stalk);
  else if (S.CoverDist < 1.3 && B.Wait <= 0 && B.StateT > .2) { B.Wait = .8 + 1.4 * B.Seed; }
  else if (S.CoverDist < 1.3 && B.StateT > 2.4) { B.Wait = 3.; Set(B, EState::Stalk); }
  break;
 case EState::Ambush:
  // the Tall One stands in the dark and waits: the gun down, too long a wait, or the player too near, and it comes
  if (S.bReloading || B.StateT > P.Ambush || S.Dist < P.RushM) Set(B, EState::Rush);
  break;
 case EState::Encircle:
  if ((S.Dist < 8. && (S.Allies >= 1 || B.StateT > 6.)) || B.StateT > 14.) Set(B, EState::Rush);
  break;
 case EState::Recoil: if (B.StateT > 1.2) Set(B, EState::Stalk); break;
 case EState::Lurk: break;
 default: break;
 }
 switch (B.State)
 {
 case EState::Lurk: I.Pace = 0; break;
 case EState::Stalk:
  I.Heading = S.Face + Zig * .6 + (K == EKind::Small ? Sign * .35 * Smooth((S.Dist - 6.) / 12.) : 0.);
  I.Pace = K == EKind::Cosmic ? .7 : .85;
  break;
 case EState::Flank:
  I.Heading = S.Face + Sign * P.Flank * Smooth((S.Dist - 6.) / 14.) + Zig * .45;
  I.Pace = 1.; I.bRun = true;
  break;
 case EState::Cover:
  I.Heading = S.CoverDist < 1.3 ? S.Face : S.CoverHeading;
  I.Pace = S.CoverDist < 1.3 ? 0. : 1.; I.bRun = S.CoverDist >= 1.3; I.Low = S.CoverDist < 1.3 ? .8 : .45;
  break;
 case EState::Ambush:
  // stands; far off it creeps nearer, in the lamp's light it freezes and steps aside into the dark again
  if (S.Light > .5) { if (B.Act == ES47Clip::Num) Play(B, ES47Clip::Freeze, .9); I.Heading = S.Face + Sign * PI * .5; I.Pace = B.Act == ES47Clip::Freeze ? 0. : .5; }
  else if (S.Dist > 26.) { I.Pace = .4; }
  else I.Pace = 0;
  I.Stand = P.Watch;
  break;
 case EState::Encircle:
 {
  // the Nordics close round in a ring that tightens, each its own place on it (by their index among their own)
  const double R = FMath::Max(6., 16. - B.StateT * .9);
  const double Theta = S.Face + PI + (double(S.Index % 3) - 1.) * 1.15 + Sign * .2;
  const FVector2D Player = FVector2D(FMath::Cos(S.Face), FMath::Sin(S.Face)) * S.Dist;
  const FVector2D Spot = Player + FVector2D(FMath::Cos(Theta), FMath::Sin(Theta)) * R;
  I.Heading = FMath::Atan2(Spot.Y, Spot.X);
  I.Pace = Spot.Size() > 1. ? .8 : 0.;
  B.Goal = Spot;
  break;
 }
 case EState::Rush:
  I.Heading = S.Face + Zig * .25 * Smooth((S.Dist - 3.) / 6.);
  I.Pace = S.Dist < 6. && K != EKind::Tall ? LungeTimes : 1.;
  I.bRun = true;
  if (B.Act == P.Attack && P.Attack != ES47Clip::Num) I.Pace = .15; // the Pale One stops a moment to rage before it comes
  break;
 case EState::Attack: I.Pace = .3; I.bRun = true; I.bMayHurt = true; break;
 case EState::Recoil: I.Heading = Away(Sign * .5); I.Pace = .9; I.bRun = true; break;
 default: break;
 }
 // the Cosmic one is not where you looked: looked at squarely a moment, it is somewhere else
 if (K == EKind::Cosmic && B.LookedAt > 1.1 && S.Dist > 6.) { B.bBlink = true; B.LookedAt = 0; }
 if (K == EKind::Cosmic && S.Light > .6) I.Pace *= .5;
 I.Act = B.Act;
 B.LastHeading = I.Heading;
 if (B.State != EState::Encircle) B.Goal = FVector2D(FMath::Cos(I.Heading), FMath::Sin(I.Heading)) * FMath::Min(S.Dist, 10.);
 return I;
}

// ---------------- the death ----------------

S47AlienAI::FCollapse S47AlienAI::CollapseAt(EKind K, double T, double Side)
{
 using namespace S47AlienAILocal;
 FCollapse C;
 const FProfile& P = Profile(K);
 const double Sd = Side < 0 ? -1. : 1.;
 T = FMath::Max(0., T);
 const bool bCrab = P.Body == EBody::Crab;
 if (T < KneelSeconds)
 {
  // the knees go: it sinks a little and leans
  const double U = Smooth(T / KneelSeconds);
  C.Bend = U; C.Sink = .14 * P.Height * U; C.Pitch = (bCrab ? 4. : 9.) * U; C.Roll = Sd * 4. * U;
  return C;
 }
 const double Over = T - KneelSeconds;
 if (Over < OverSeconds)
 {
  // over with its weight: slow off its feet, fast onto the ground (the crab rolls onto its side)
  const double U = Over / OverSeconds, G = U * U;
  C.Bend = 1; C.Sink = .14 * P.Height * (1. - U);
  C.Pitch = bCrab ? 4. + 10. * G : 9. + 79. * G;
  C.Roll = Sd * (bCrab ? 4. + 76. * G : 4. + 12. * G);
  return C;
 }
 const double After = Over - OverSeconds;
 C.bDown = true; C.Bend = 1;
 // one small give as it lands, then still
 const double Give = 7. * FMath::Exp(-After * 9.) * FMath::Sin(After * 22.);
 C.Pitch = bCrab ? 14. : 88. - Give;
 C.Roll = Sd * (bCrab ? 80. - Give : 16.);
 if (After < LieSeconds) { C.bLying = true; return C; }
 // only then it goes: sinking into the ground and thinning away
 const double F = (After - LieSeconds) / FadeSeconds;
 C.Thin = FMath::Max(0., 1. - F * F);
 C.Sink = .3 * FMath::Min(1., F);
 C.bGone = F >= 1.;
 return C;
}

S47AlienAI::FCollapse S47AlienAI::AfterClipAt(double T, double ClipSeconds)
{
 FCollapse C;
 T = FMath::Max(0., T);
 const double Clip = FMath::Max(.2, ClipSeconds);
 if (T < Clip) return C;
 C.bDown = true;
 const double After = T - Clip;
 if (After < LieSeconds) { C.bLying = true; return C; }
 const double F = (After - LieSeconds) / FadeSeconds;
 C.Thin = FMath::Max(0., 1. - F * F);
 C.Sink = .3 * FMath::Min(1., F);
 C.bGone = F >= 1.;
 return C;
}

S47AlienAI::FCollapse S47AlienAI::CrumpleAt(double T, double Side)
{
 using namespace S47AlienAILocal;
 FCollapse C;
 T = FMath::Max(0., T);
 const double Sd = Side < 0 ? -1. : 1.;
 C.Bend = Smooth(FMath::Min(1., T / CrumpleKneesSeconds));
 // the torso starts over as the knees are half gone, slow off the hips and fast at the end (its weight)
 const double F = FMath::Clamp((T - .5 * CrumpleKneesSeconds) / (CrumpleSeconds - .5 * CrumpleKneesSeconds), 0., 1.);
 C.Fold = F * F;
 C.Roll = Sd * 9. * C.Fold;
 if (T < CrumpleSeconds) return C;
 const double After = T - CrumpleSeconds;
 C.bDown = true; C.Bend = 1;
 // one small give as it settles, then still
 C.Fold = 1. - .06 * FMath::Exp(-After * 9.) * FMath::Sin(After * 22.);
 C.Roll = Sd * 9.;
 if (After < LieSeconds) { C.bLying = true; return C; }
 const double Fd = (After - LieSeconds) / FadeSeconds;
 C.Thin = FMath::Max(0., 1. - Fd * Fd);
 C.Sink = .3 * FMath::Min(1., Fd);
 C.bGone = Fd >= 1.;
 return C;
}

double S47AlienAI::DeathSeconds(double ClipSeconds) { return (ClipSeconds > 0 ? FMath::Max(.2, ClipSeconds) : KneelSeconds + OverSeconds) + LieSeconds + FadeSeconds; }

// ---------------- INVASION-R2: the Cosmic one's end, the figures' motion ----------------

S47AlienAI::FDissolve S47AlienAI::DissolveAt(double T, bool bCalm)
{
 using namespace S47AlienAILocal;
 FDissolve D;
 T = FMath::Max(0., T);
 const double U = FMath::Clamp(T / DissolveSeconds, 0., 1.);
 // three dark beats a second at most, short ones (70 ms), from the first half second to near the end; none with calm flashes
 if (!bCalm && T > .15 && U < .85)
 {
  const double Beat = FMath::Fmod(T - .15, 1. / 3.);
  D.Shown = Beat < .07 ? .15 : 1.;
 }
 D.Rise = .55 * Smooth(U);
 // it flares as it goes (soft, never a flash: up over a second), then its light thins with it
 D.Glow = U < .45 ? 1. + 1.6 * Smooth(U / .45) : 2.6 * (1. - Smooth((U - .45) / .55));
 D.Thin = U < .35 ? 1. : 1. - Smooth((U - .35) / .65);
 D.Spin = 40. * U * U; // degrees: it turns faster as it comes apart
 D.bGone = U >= 1.;
 return D;
}

S47AlienAI::FFigurePose S47AlienAI::FigurePose(EKind K, double Clock, double Travelled, double Speed, double FaceOff)
{
 FFigurePose P;
 const double Pace = FMath::Clamp(Speed / 1.6, 0., 1.4);
 if (K == EKind::Cosmic)
 {
  // a hand over the ground, slow up and down (one breath in about five seconds), a slow turn about itself, tilted into its glide
  P.Up = .22 + .07 * FMath::Sin(Clock * 1.25);
  P.Yaw = FMath::Fmod(Clock * 14., 360.); // 14 degrees a second: it turns, it does not spin
  P.Pitch = -6. * FMath::Min(1., Pace);
  P.Roll = 2.5 * FMath::Sin(Clock * .7);
  P.Squash = 1. + .012 * FMath::Sin(Clock * 1.9);
  P.Glow = .8 + .35 * (.5 + .5 * FMath::Sin(Clock * 1.9));
  return P;
 }
 // the Nordic: a stride about 1.5 m (two steps), the body rising on each step, its weight going from foot to foot
 const double Step = Travelled * PI / .75; // one step every 0.75 m
 const double Walk = FMath::Min(1., Pace * 2.);
 P.Up = Walk * .035 * FMath::Abs(FMath::Sin(Step)) - Walk * .012;
 P.Side = Walk * .028 * FMath::Sin(Step);
 P.Roll = Walk * 2.2 * FMath::Sin(Step);
 P.Pitch = -(2. + 4. * Pace) * Walk; // leans into the walk (UE pitch: negative forward over the root's +X)
 P.Yaw = Walk * 1.8 * FMath::Sin(Step); // the hips turn with each step
 // standing: it breathes, shifts its weight slowly, and turns its front to the player (how far off it is, FaceOff radians)
 const double Still = 1. - Walk;
 P.Squash = 1. + Still * .006 * FMath::Sin(Clock * 1.6);
 P.Roll += Still * 1.1 * FMath::Sin(Clock * .45);
 P.Yaw += Still * FMath::RadiansToDegrees(FMath::Clamp(FaceOff, -1.2, 1.2));
 return P;
}

double S47AlienAI::CrumpleSquash(const FCollapse& C) { return C.bDown ? .78 : 1. - .22 * FMath::Clamp(C.Bend, 0., 1.); }

bool S47AlienAI::SpawnOk(const FSpawnSpot& S, double MinM, int32 Tier)
{
 if (S.Dist < MinM || S.bIndoors || S.bSeen || S.LookCos > SpawnConeCos) return false;
 return Tier >= 1 || S.bWalkable;
}

int32 S47AlienAI::RoomAt(const TArray<FRoom>& Rooms, const FVector2D& P)
{
 for (int32 I = 0; I < Rooms.Num(); ++I) if (Rooms[I].Box.IsInsideOrOn(P)) return I;
 return -1;
}

void S47AlienAI::LinkPortals(TArray<FPortal>& Portals, const TArray<FRoom>& Rooms)
{
 for (FPortal& P : Portals)
 {
  P.Through = P.Through.GetSafeNormal();
  P.A = RoomAt(Rooms, P.Mid - P.Through * .6);
  P.B = RoomAt(Rooms, P.Mid + P.Through * .6);
 }
}

bool S47AlienAI::Route(const TArray<FPortal>& Portals, int32 From, int32 To, TArray<int32>& Out)
{
 Out.Reset();
 if (From == To) return true;
 // breadth first over the rooms (out is -1, kept as key -1)
 TMap<int32, int32> Via; // room -> the portal it was reached by
 TArray<int32> Open; Open.Add(From); Via.Add(From, -1);
 for (int32 Head = 0; Head < Open.Num(); ++Head)
 {
  const int32 R = Open[Head];
  for (int32 I = 0; I < Portals.Num(); ++I)
  {
   const FPortal& P = Portals[I];
   if (P.A == P.B) continue;
   const int32 Next = P.A == R ? P.B : P.B == R ? P.A : INT32_MIN;
   if (Next == INT32_MIN || Via.Contains(Next)) continue;
   Via.Add(Next, I); Open.Add(Next);
   if (Next == To)
   {
    for (int32 At = To; At != From;)
    {
     const int32 Pi = Via[At];
     Out.Insert(Pi, 0);
     At = Portals[Pi].A == At ? Portals[Pi].B : Portals[Pi].A;
    }
    return true;
   }
  }
 }
 return false;
}

FVector2D S47AlienAI::PortalPoint(const FPortal& P, int32 From, bool bFar)
{
 // from A the near side is behind the opening; from B it is ahead of it
 const double Sign = (From == P.A ? -1. : 1.) * (bFar ? -1. : 1.);
 return P.Mid + P.Through * (Sign * PortalStepM);
}

S47AlienAI::EStuck S47AlienAI::StepStuck(FStuck& S, const FVector2D& At, bool bWants, double Dt)
{
 if (!bWants || FVector2D::Distance(At, S.Mark) > StuckMoveM) { S.Mark = At; S.Since = 0; if (!bWants) S.Tries = 0; return EStuck::None; }
 S.Since += FMath::Clamp(Dt, 0., .25);
 if (S.Since < StuckSeconds) return EStuck::None;
 S.Since = 0; S.Mark = At;
 return ++S.Tries >= 3 ? (S.Tries = 0, EStuck::Skip) : EStuck::Side;
}

// ---------------- switches and the debug view ----------------

bool S47AlienAI::FreeformOn()
{
 static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("S47AlienAI")) && !FParse::Param(FCommandLine::Get(), TEXT("S47SelfTest"));
 return bOn;
}

bool S47AlienAI::DebugOn()
{
 static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("S47AlienAIDebug"));
 return bOn;
}

FString S47AlienAI::DebugLine(EKind K, const FBrain& B, const FIntent& I)
{
 return FString::Printf(TEXT("%s: %s %.1fs  aware %.2f  pace %.2f%s%s"), KindName(K), StateName(B.State), B.StateT, B.Aware, I.Pace,
  I.bMayHurt ? TEXT("  TOUCH") : TEXT(""), I.Act != ES47Clip::Num ? TEXT("  act") : TEXT(""));
}

// ---------------- the self-test ----------------

bool S47AlienAI::SelfTest(TArray<FString>& Lines)
{
 using namespace S47AlienAILocal;
 bool bOk = true;
 const auto Check = [&](bool bGood, const FString& What) { Lines.Add(FString::Printf(TEXT("%s alienAI: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bGood; };
 {
  bool bAll = true;
  for(int32 Index = 0; Index < int32(EKind::Num); ++Index)
  {
   const EKind Kind = EKind(Index);
   FSense S;
   S.PlayerLit = .35;
   S.Dist = SightRange(Kind, S) * .85;
   bAll &= Perceives(Kind, S);
   S.PlayerLowness = 1.;
   bAll &= !Perceives(Kind, S);
   S.PlayerLit = 1.;
   bAll &= Perceives(Kind, S);
   const double DarkDistance = S.Dist;
   S.Dist = Profile(Kind).SightM * .95;
   bAll &= !Perceives(Kind, S);
   S.PlayerLowness = 0.;
   bAll &= Perceives(Kind, S);
   S.Dist = DarkDistance;
   S.bCanSee = false;
   bAll &= !Perceives(Kind, S);
   S.Noise = 1.;
   bAll &= Perceives(Kind, S);
  }
  Check(bAll, TEXT("all six profiles lose sight range for a low player in the dark, keep lamp and shot cues, and respect blocked sight"));
 }
 // every kind goes down and lies before it goes; none is simply gone
 {
  bool bAll = true;
  FString Worst;
  for (int32 Ki = 0; Ki < int32(EKind::Num); ++Ki)
  {
   const EKind K = EKind(Ki);
   if (K == EKind::Cosmic) continue; // it does not fall: it comes apart into light (tested below)
   const FProfile& P = Profile(K);
   const bool bClip = P.Death != ES47Clip::Num;
   bool bDown = false, bLay = false, bGone = false, bWholeUntilLain = true, bOrder = true;
   const double End = DeathSeconds(bClip ? 1.4 : 0.) + .1;
   for (double T = 0; T <= End; T += 1. / 60.)
   {
    const FCollapse C = bClip ? AfterClipAt(T, 1.4) : CollapseAt(K, T, 1);
    bDown |= C.bDown; bLay |= C.bLying;
    if (!bLay && C.Thin < 1.) bWholeUntilLain = false;
    if (C.bGone && !bLay) bOrder = false;
    bGone |= C.bGone;
   }
   const bool bKind = bDown && bLay && bGone && bWholeUntilLain && bOrder && (bClip || CollapseAt(K, KneelSeconds + OverSeconds + .5, 1).Pitch > 10.);
   if (!bKind) Worst = KindName(K);
   bAll &= bKind;
  }
  Check(bAll, FString::Printf(TEXT("every kind dies by a fall clip of its own or a collapse in code, lies %.1f s whole, and only then thins away%s"), LieSeconds, Worst.IsEmpty() ? TEXT("") : *(TEXT(" (not: ") + Worst + TEXT(")"))));
  Check(Profile(EKind::Small).Death == ES47Clip::Fall && Profile(EKind::Tall).Death == ES47Clip::Fall && Profile(EKind::Pale).Death == ES47Clip::Num,
   TEXT("the small Roswell and the Tall One fall by their own clip; the Pale One (no fall clip) collapses in code"));
  const FCollapse Knees = CollapseAt(EKind::Pale, KneelSeconds * .9, 1), Over = CollapseAt(EKind::Pale, KneelSeconds + OverSeconds + .3, 1);
  Check(Knees.Sink > .1 && Knees.Pitch < 12. && !Knees.bDown && Over.bDown && Over.Pitch > 75. && Over.Thin == 1., TEXT("the collapse: the knees go first, then it goes over and lies whole"));
  // PLAY-1126-14: the crumple (s47.invasion.Anim2): knees before torso, down in 0.6 s, the root never tipped, lies whole, then goes
  bool bCrumple = true, bEnds = false;
  for (double T = 0; T <= CrumpleSeconds + LieSeconds + FadeSeconds + .1; T += 1. / 60.)
  {
   const FCollapse Cr = CrumpleAt(T, -1);
   bCrumple &= Cr.Pitch == 0. && FMath::Abs(Cr.Roll) <= 9.01 && (Cr.bLying ? Cr.Thin == 1. : true) && (T < CrumpleSeconds) == !Cr.bDown;
   bEnds |= Cr.bGone;
  }
  const FCollapse Early = CrumpleAt(.5 * CrumpleKneesSeconds, 1), Down = CrumpleAt(CrumpleSeconds + .05, 1);
  Check(bCrumple && bEnds && Early.Bend > .4 && Early.Fold < .01 && Down.bDown && Down.Fold > .9 && Down.Bend == 1.,
   TEXT("the crumple: the knees go first, then the torso folds over them, down in 0.6 s with the root never tipped; it lies whole and only then thins away"));
  // PLAY-1126-14 (F13): the crumple's pose on a made-up chain (cm, +Y ahead, +Z up): the thigh swings ahead, the head goes low, and
  // the lowest it comes is its feet on their ground or another bone MarginCm over it; nothing bent, nothing changes
  {
   const TArray<FName> Names = { TEXT("root"), TEXT("pelvis"), TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"), TEXT("ball_l"), TEXT("thigh_r"), TEXT("calf_r"),
    TEXT("foot_r"), TEXT("ball_r"), TEXT("spine_01"), TEXT("spine_03"), TEXT("neck_01"), TEXT("head") };
   const TArray<int32> Up = { -1, 0, 1, 2, 3, 4, 1, 6, 7, 8, 1, 10, 11, 12 };
   const TArray<FVector> At = { FVector(0, 0, 0), FVector(0, 0, 100), FVector(10, 0, 95), FVector(10, 0, 50), FVector(10, 0, 8), FVector(10, 12, 2),
    FVector(-10, 0, 95), FVector(-10, 0, 50), FVector(-10, 0, 8), FVector(-10, 12, 2), FVector(0, 0, 110), FVector(0, 0, 130), FVector(0, 0, 150), FVector(0, 0, 165) };
   TArray<FTransform> Local;
   for (int32 I = 0; I < At.Num(); ++I) Local.Add(FTransform(Up[I] >= 0 ? At[I] - At[Up[I]] : At[I]));
   const auto World = [&Up](const TArray<FTransform>& L) { TArray<FTransform> P = L; for (int32 I = 0; I < P.Num(); ++I) if (Up[I] >= 0) P[I] = L[I] * P[Up[I]]; return P; };
   const FS47TripoCreature::FCrumpleBones Bones = FS47TripoCreature::FindCrumpleBones(Names);
   TArray<FTransform> Still = Local, Bent = Local;
   const bool bStill = FS47TripoCreature::CrumplePose(Up, Bones, Still, 0, 0, 8);
   const bool bBent = FS47TripoCreature::CrumplePose(Up, Bones, Bent, 1, 1, 8);
   const TArray<FTransform> S = World(Still), D = World(Bent);
   double Moved = 0, Lowest = 1e9;
   for (int32 I = 0; I < S.Num(); ++I) Moved = FMath::Max(Moved, FVector::Dist(S[I].GetLocation(), At[I]));
   for (int32 I = 1; I < D.Num(); ++I) Lowest = FMath::Min(Lowest, D[I].GetLocation().Z - ((I >= 4 && I <= 5) || (I >= 8 && I <= 9) ? 0. : 8.));
   const bool bThigh = D[3].GetLocation().Y > D[2].GetLocation().Y + 20.;
   Check(Bones.bOk && bStill && bBent && Moved < .01 && bThigh && D[13].GetLocation().Z < 165. - 50. && FMath::IsNearlyEqual(Lowest, 2., .01),
    FString::Printf(TEXT("the crumple's pose: knee %.0f cm ahead of the hip, head %.0f cm up (was 165), lowest %.2f cm over the feet's ground with an 8 cm margin (2), unbent moves %.3f cm"),
     D[3].GetLocation().Y - D[2].GetLocation().Y, D[13].GetLocation().Z, Lowest, Moved));
  }
  // PLAY-1126-14 (F13): the run's gate: on from .45 of its clip's speed, off under .38
  Check(!FS47TripoCreature::RunGate(false, .44, 1.) && FS47TripoCreature::RunGate(false, .46, 1.) && FS47TripoCreature::RunGate(true, .40, 1.) && !FS47TripoCreature::RunGate(true, .37, 1.)
   && !FS47TripoCreature::RunGate(false, 5., 0.), TEXT("the run gate: .44 stays off, .46 comes on, .40 stays on, .37 goes off (times its clip's speed)"));
  // PLAY-1126-14 (F13): the nearest clip, and that it asks for nothing else outside INVASION
  {
   const auto HasClip = [](ES47Clip C) { return C == ES47Clip::Idle || C == ES47Clip::Walk || C == ES47Clip::LookAround || C == ES47Clip::Angry; };
   const bool bTable = FS47ClipBank::NearestOf(ES47Clip::Run, HasClip, ES47Clip::Idle) == ES47Clip::Walk && FS47ClipBank::NearestOf(ES47Clip::Sneak, HasClip, ES47Clip::Idle) == ES47Clip::Walk
    && FS47ClipBank::NearestOf(ES47Clip::Observe, HasClip, ES47Clip::Idle) == ES47Clip::LookAround && FS47ClipBank::NearestOf(ES47Clip::Listen, HasClip, ES47Clip::Idle) == ES47Clip::Idle
    && FS47ClipBank::NearestOf(ES47Clip::Frustrated, HasClip, ES47Clip::Idle) == ES47Clip::Angry && FS47ClipBank::NearestOf(ES47Clip::Fall, HasClip, ES47Clip::Idle) == ES47Clip::Num
    && FS47ClipBank::NearestOf(ES47Clip::Climb, HasClip, ES47Clip::Idle) == ES47Clip::Num && FS47ClipBank::NearestOf(ES47Clip::Walk, HasClip, ES47Clip::Idle) == ES47Clip::Walk
    && FS47ClipBank::NearestOf(ES47Clip::Num, HasClip, ES47Clip::Idle) == ES47Clip::Num;
   bool bInert = true;
   for (int32 C = 0; C <= int32(ES47Clip::Num); ++C) bInert &= FS47ClipBank::AskFor(ES47Clip(C), false, HasClip, ES47Clip::Idle) == ES47Clip(C);
   Check(bTable && bInert && FS47ClipBank::AskFor(ES47Clip::Observe, true, HasClip, ES47Clip::Idle) == ES47Clip::LookAround,
    TEXT("the nearest clip: run and sneak to the walk, a watch to look_around, a listen to what it stands in, frustrated to angry, a fall or a climb to none; outside INVASION every clip is asked for as given"));
  }
 }
 // Freeform never touches, whatever it is and however near the player comes
 {
  bool bNever = true, bGoes = true;
  for (int32 Ki = 0; Ki < int32(EKind::Num); ++Ki)
  {
   FBrain B; Begin(B, EKind(Ki), Ki, EUse::Freeform);
   EState Last = B.State;
   for (int32 F = 0; F < 60 * 30; ++F)
   {
    FSense S; S.Dist = FMath::Max(.3, 30. - F * .03); S.PlayerLook = 1; S.Noise = F % 40 == 0 ? 1. : 0.; S.bStruck = F == 900;
    const FIntent I = Think(B, EKind(Ki), S, EUse::Freeform, 1. / 60.);
    bNever &= !I.bMayHurt && B.State != EState::Attack && B.State != EState::Rush;
    Last = B.State;
   }
   bGoes &= Last == EState::Flee || Last == EState::Vanish;
  }
  Check(bNever && bGoes && !MayEverHurt(EUse::Freeform) && MayEverHurt(EUse::Invasion),
   TEXT("in Freeform no kind ever rushes, attacks or touches, and one the player walks up to slips away and is gone"));
 }
 // LOOP-R4C: from night five a stare no longer sends it off. It freezes four seconds, creeps in while the player looks away (and
 // never while looked at), stands at five metres; on night four it still runs. It never touches.
 {
  const auto Run = [](int32 Night, bool& bFled, double& Nearest, double& FrozeFor, bool& bMovedSeen, bool& bHurt)
  {
   FBrain B; Begin(B, EKind::Pale, 3, EUse::Freeform);
   double Dist = 20.; bFled = false; Nearest = Dist; FrozeFor = 0; bMovedSeen = false; bHurt = false;
   for (int32 F = 0; F < 60 * 40; ++F)
   {
    // looked at for the first six seconds, away for six, at it for three, away again
    const double T = F / 60.;
    const bool bLook = T < 6. || (T >= 12. && T < 15.);
    FSense S; S.Dist = Dist; S.PlayerLook = bLook ? 1. : .1; S.Night = Night; S.PlayerLit = 1;
    const FIntent I = Think(B, EKind::Pale, S, EUse::Freeform, 1. / 60.);
    bHurt |= I.bMayHurt;
    if (B.State == EState::Flee || B.State == EState::Vanish) bFled = true;
    if (B.State == EState::Ambush) FrozeFor = FMath::Max(FrozeFor, B.StateT);
    if (bLook && B.State == EState::Stalk && I.Pace > 0) bMovedSeen = true;
    // its pace toward the player (straight in when bold), a metre and a half a second at full pace
    if (B.State == EState::Stalk) Dist = FMath::Max(.5, Dist - I.Pace * 1.5 / 60. * FMath::Cos(I.Heading - S.Face));
    Nearest = FMath::Min(Nearest, Dist);
   }
  };
  bool bFled4, bFled5, bSeen4, bSeen5, bHurt4, bHurt5; double Near4, Near5, Froze4, Froze5;
  Run(4, bFled4, Near4, Froze4, bSeen4, bHurt4); Run(5, bFled5, Near5, Froze5, bSeen5, bHurt5);
  Check(bFled4 && !bFled5 && Froze5 >= FreezeSeconds - .05 && Near5 < 12. && Near5 >= BoldKeepM - .1 && !bSeen5 && !bHurt5 && !bHurt4 && BoldKeepM < WatchKeepM,
   *FString::Printf(TEXT("night four a stare sends it off; from night five it freezes %.1f s, creeps in while unseen to %.1f m (keeps %.0f), never moves while looked at"), Froze5, Near5, BoldKeepM));
 }
 // INVASION: what each does
 {
  // the Tall One waits in the dark, and comes when the gun goes down
  FBrain B; Begin(B, EKind::Tall, 1, EUse::Invasion);
  FSense S; S.Dist = 20; S.PlayerLit = .3;
  double Moved = 0;
  for (int32 F = 0; F < 120; ++F) Moved += Think(B, EKind::Tall, S, EUse::Invasion, 1. / 60.).Pace;
  const bool bWaits = B.State == EState::Ambush && Moved < 60. * .5;
  S.bReloading = true;
  const FIntent I = Think(B, EKind::Tall, S, EUse::Invasion, 1. / 60.);
  Check(bWaits && B.State == EState::Rush && I.Pace >= 1. && I.bRun, TEXT("the Tall One stands in the dark and rushes in the moment the player reloads"));
  // in the lamp it freezes
  FBrain L; Begin(L, EKind::Tall, 2, EUse::Invasion);
  FSense Lit; Lit.Dist = 18; Lit.Light = 1;
  FIntent Li;
  for (int32 F = 0; F < 60; ++F) Li = Think(L, EKind::Tall, Lit, EUse::Invasion, 1. / 60.);
  Check(L.State == EState::Ambush && Li.Act == ES47Clip::Freeze, TEXT("caught in the lamp the Tall One freezes (its own clip)"));
 }
 {
  // the small ones go to cover, crouch behind it, and go on
  FBrain B; Begin(B, EKind::Small, 3, EUse::Invasion);
  FSense S; S.Dist = 22; S.bCover = true; S.CoverHeading = .3; S.CoverDist = 6;
  FIntent I;
  for (int32 F = 0; F < 60; ++F) I = Think(B, EKind::Small, S, EUse::Invasion, 1. / 60.);
  const bool bTo = B.State == EState::Cover && FMath::IsNearlyEqual(I.Heading, .3) && I.Pace > .5;
  S.CoverDist = 1;
  for (int32 F = 0; F < 30; ++F) I = Think(B, EKind::Small, S, EUse::Invasion, 1. / 60.);
  const bool bCrouch = B.State == EState::Cover && I.Pace == 0 && I.Low > .6;
  for (int32 F = 0; F < 60 * 3; ++F) I = Think(B, EKind::Small, S, EUse::Invasion, 1. / 60.);
  Check(bTo && bCrouch && B.State == EState::Stalk, TEXT("a small one runs to cover, crouches behind it a moment, then comes on"));
 }
 {
  // the Nordics take different places on a ring that closes
  FBrain A, C; Begin(A, EKind::Nordic, 4, EUse::Invasion); Begin(C, EKind::Nordic, 6, EUse::Invasion);
  FSense Sa; Sa.Dist = 25; Sa.Index = 0; FSense Sc = Sa; Sc.Index = 2;
  FIntent Ia, Ic;
  for (int32 F = 0; F < 60; ++F) { Ia = Think(A, EKind::Nordic, Sa, EUse::Invasion, 1. / 60.); Ic = Think(C, EKind::Nordic, Sc, EUse::Invasion, 1. / 60.); }
  const bool bRing = A.State == EState::Encircle && C.State == EState::Encircle && FMath::Abs(Wrap(Ia.Heading - Ic.Heading)) > .2 && !Ia.bRun;
  Sa.Dist = 7; Sa.Allies = 2;
  Think(A, EKind::Nordic, Sa, EUse::Invasion, 1. / 60.);
  Check(bRing && A.State == EState::Rush, TEXT("the Nordics walk (never run) to their own places round the player, and close in together"));
 }
 {
  FBrain B; Begin(B, EKind::Crab, 5, EUse::Invasion);
  FSense S; S.Dist = 30;
  double MinH = 10, MaxH = -10; FIntent I;
  for (int32 F = 0; F < 240; ++F) { I = Think(B, EKind::Crab, S, EUse::Invasion, 1. / 60.); MinH = FMath::Min(MinH, Wrap(I.Heading - S.Face)); MaxH = FMath::Max(MaxH, Wrap(I.Heading - S.Face)); }
  Check(I.Low > .9 && I.bRun && MaxH - MinH > .5, TEXT("the crab runs low and weaves"));
  FBrain Co; Begin(Co, EKind::Cosmic, 7, EUse::Invasion);
  FSense Sc; Sc.Dist = 20; Sc.PlayerLook = 1;
  for (int32 F = 0; F < 90 && !Co.bBlink; ++F) Think(Co, EKind::Cosmic, Sc, EUse::Invasion, 1. / 60.);
  Check(Co.bBlink, TEXT("the Cosmic one looked at squarely is soon somewhere else"));
  FBrain At; Begin(At, EKind::Pale, 8, EUse::Invasion);
  FSense Close; Close.Dist = 1;
  const FIntent Ia = Think(At, EKind::Pale, Close, EUse::Invasion, 1. / 60.);
  Check(At.State == EState::Attack && Ia.bMayHurt, TEXT("in INVASION one at touch range attacks"));
 }

 // ---- INVASION-R2 ----
 {
  // the Cosmic one flickers (never more than three dark beats in a second, none with calm flashes), flares, and is gone
  int32 Dark = 0, MostInSecond = 0, CalmDark = 0; bool bWas = false, bFlare = false, bGone = false;
  TArray<double> Beats;
  for (double T = 0; T <= DissolveSeconds + .1; T += 1. / 120.)
  {
   const FDissolve D = DissolveAt(T, false), C = DissolveAt(T, true);
   const bool bDark = D.Shown < .5;
   if (bDark && !bWas) { ++Dark; Beats.Add(T); }
   bWas = bDark;
   CalmDark += C.Shown < .5 ? 1 : 0;
   bFlare |= D.Glow > 2.;
   bGone |= D.bGone;
  }
  for (int32 I = 0; I < Beats.Num(); ++I) { int32 N = 0; for (double B2 : Beats) N += B2 >= Beats[I] && B2 < Beats[I] + .99 ? 1 : 0; MostInSecond = FMath::Max(MostInSecond, N); }
  Check(Dark >= 3 && MostInSecond <= 3 && CalmDark == 0 && bFlare && bGone && DissolveAt(.0, false).Thin == 1.,
   FString::Printf(TEXT("the Cosmic one flickers (%d dark beats, at most %d a second; none with calm flashes), flares and comes apart into light"), Dark, MostInSecond));
  // the figures move as meant: the Nordic walks with a rise and a sway and turns to the player standing; the Cosmic one floats and turns
  double NUp = 0, NDown = 1, NSide = 0, CUpMin = 1, CYaw0 = FigurePose(EKind::Cosmic, 0, 0, 0, 0).Yaw, CYaw1 = FigurePose(EKind::Cosmic, 6, 0, 0, 0).Yaw;
  for (double D = 0; D < 3; D += .05)
  {
   const FFigurePose W = FigurePose(EKind::Nordic, D, D, 1.3, 0);
   NUp = FMath::Max(NUp, W.Up); NDown = FMath::Min(NDown, W.Up); NSide = FMath::Max(NSide, FMath::Abs(W.Side));
   CUpMin = FMath::Min(CUpMin, FigurePose(EKind::Cosmic, D * 3, D, 1.3, 0).Up);
  }
  const FFigurePose Stand = FigurePose(EKind::Nordic, 1, 0, 0, .8);
  Check(NUp - NDown > .02 && NSide > .01 && Stand.Yaw > 30. && FigurePose(EKind::Nordic, 0, 1, 1.3, 0).Pitch < 0,
   TEXT("the Nordic (no rig here) walks with the step's rise, its weight from foot to foot and a lean, and standing turns its front to the player"));
  Check(CUpMin > .1 && FMath::Abs(CYaw1 - CYaw0) > 40. && FigurePose(EKind::Cosmic, 0, 0, 1.5, 0).Pitch < 0,
   TEXT("the Cosmic one floats over the ground, turns slowly about itself and tilts into its glide"));
  FCollapse Over; Over.bDown = true;
  Check(CrumpleSquash(Over) < .9 && CrumpleSquash(FCollapse()) == 1., TEXT("the Nordic folds as it goes down"));
 }
 {
  // where one may come out
  FSpawnSpot Far; Far.Dist = 30; Far.LookCos = -.9;
  FSpawnSpot Near = Far; Near.Dist = 18;
  FSpawnSpot Ahead = Far; Ahead.LookCos = .8;
  FSpawnSpot Edge = Far; Edge.LookCos = .4;
  FSpawnSpot Inside = Far; Inside.bIndoors = true;
  FSpawnSpot Seen = Far; Seen.bSeen = true;
  FSpawnSpot Rough = Far; Rough.bWalkable = false;
  Check(SpawnOk(Far, SpawnMinM, 0) && !SpawnOk(Near, SpawnMinM, 1) && !SpawnOk(Ahead, SpawnMinM, 1) && !SpawnOk(Edge, SpawnMinM, 1)
   && !SpawnOk(Inside, SpawnMinM, 1) && !SpawnOk(Seen, SpawnMinM, 1) && !SpawnOk(Rough, SpawnMinM, 0) && SpawnOk(Rough, SpawnMinM, 1),
   TEXT("none comes out nearer than 25 m, in the player's view (70 degrees each way), in sight, or under a roof; the walker's ground is preferred"));
 }
 {
  // rooms and doors: a building of two rooms off the yard, the door out and the door between; out to the back room goes through both
  TArray<FRoom> Rooms;
  Rooms.Add({ FBox2D(FVector2D(0, 0), FVector2D(6, 5)), TEXT("front") });
  Rooms.Add({ FBox2D(FVector2D(6, 0), FVector2D(12, 5)), TEXT("back") });
  TArray<FPortal> Portals;
  FPortal Out; Out.Mid = FVector2D(3, 5); Out.Through = FVector2D(0, -1); Out.Id = TEXT("out"); Portals.Add(Out);   // from out (z > 5) in
  FPortal Mid; Mid.Mid = FVector2D(6, 2.5); Mid.Through = FVector2D(1, 0); Mid.Id = TEXT("mid"); Portals.Add(Mid); // front to back
  LinkPortals(Portals, Rooms);
  TArray<int32> Way;
  const bool bWay = Route(Portals, -1, 1, Way);
  const FVector2D Near0 = PortalPoint(Portals[0], -1, false), Far0 = PortalPoint(Portals[0], -1, true);
  Check(Portals[0].A == -1 && Portals[0].B == 0 && Portals[1].A == 0 && Portals[1].B == 1 && bWay && Way.Num() == 2 && Way[0] == 0 && Way[1] == 1
   && RoomAt(Rooms, Near0) == -1 && RoomAt(Rooms, Far0) == 0 && RoomAt(Rooms, PortalPoint(Portals[1], 0, true)) == 1,
   TEXT("from the yard to the back room the way goes in at the door, then through the inner door, a point before and after each"));
  TArray<int32> None;
  Check(Route(Portals, 1, 1, None) && None.IsEmpty(), TEXT("in the same room no door is needed"));
  FStuck St; int32 Sides = 0, Skips = 0;
  for (int32 F = 0; F < 60 * 6; ++F) { const EStuck E = StepStuck(St, FVector2D(1, 1), true, 1. / 60.); Sides += E == EStuck::Side; Skips += E == EStuck::Skip; }
  FStuck Go; bool bQuiet = true;
  for (int32 F = 0; F < 60 * 6; ++F) bQuiet &= StepStuck(Go, FVector2D(F * .03, 0), true, 1. / 60.) == EStuck::None;
  Check(Sides >= 2 && Skips >= 1 && bQuiet, TEXT("one held against a wall first steps aside, then goes on to its next point; one that walks is left alone"));
 }
 return bOk;
}
