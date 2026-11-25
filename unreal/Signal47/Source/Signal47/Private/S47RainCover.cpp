#include "S47RainCover.h"
#include "S47FxPass.h"
#include "S47IndoorAudio.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "CollisionQueryParams.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"

// RAIN-INDOOR-20261124: see S47RainCover.h.
namespace S47RainCoverLocal
{
 TAutoConsoleVariable<int32> CvRainOcclusion(TEXT("s47.weather.RainOcclusion"), 1,
  TEXT("RAIN-INDOOR-20261124: 1 (default) the rain (NS_S47_Rain, INVASION's storm wave and Tafoya Flat's storms) fades out inside a building by the interior the indoor sounds use, and falls only in the sky-open columns round the player (roof rays, cached), so at a door it rains outside only; 0: as before, the box at the feet whatever is over it."));
 TAutoConsoleVariable<float> CvRainNightLit(TEXT("s47.weather.RainNightLit"), .55f,
  TEXT("PAIL-RAIN-20261125 (Tom 25 Nov: the storm's rain must show at night without lightning): the least light (0..1) the rain catches, for INVASION's storm and Tafoya Flat's storms; 0.55 (the default) lifts the streaks' tint alpha from about .23 to .45; 0 is the old floor (INVASION .1, Tafoya Flat none). At once."),
  ECVF_Default);
 constexpr int32 Half = S47RainCover::Grid / 2;
 // the grid's cells, nearest the player first (the rays go out from the middle)
 const TArray<FIntPoint>& Order()
 {
  static TArray<FIntPoint> O;
  if (O.IsEmpty())
  {
   for (int32 Y = -Half; Y <= Half; ++Y) for (int32 X = -Half; X <= Half; ++X) O.Add(FIntPoint(X, Y));
   O.StableSort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.X + A.Y * A.Y < B.X * B.X + B.Y * B.Y; });
  }
  return O;
 }
}

double S47RainCover::NightLit() { return FMath::Clamp(double(S47RainCoverLocal::CvRainNightLit.GetValueOnGameThread()), 0.0, 1.0); }
static uint64 GS47RainClaimFrame = 0;
void S47RainCover::Claim() { GS47RainClaimFrame = GFrameCounter + 1; } // +1: 0 is "never"
bool S47RainCover::Claimed() { return GS47RainClaimFrame != 0 && GFrameCounter + 1 - GS47RainClaimFrame <= 2; }
bool S47RainCover::Enabled() { return S47RainCoverLocal::CvRainOcclusion.GetValueOnGameThread() != 0; }

double S47RainCover::AimOf(double Interior)
{
 return FMath::Clamp((.85 - FMath::Clamp(Interior, 0.0, 1.0)) / .5, 0.0, 1.0);
}

double S47RainCover::FadeStep(double Alpha, double Aim, double Dt)
{
 const double A = FMath::Clamp(Alpha, 0.0, 1.0), T = FMath::Clamp(Aim, 0.0, 1.0), D = FMath::Max(0.0, Dt);
 return T < A ? FMath::Max(T, A - D / FadeOutS) : FMath::Min(T, A + D / FadeInS);
}

S47RainCover::FRect S47RainCover::Pick(const TArray<bool>& Roofed)
{
 constexpr int32 N = Grid;
 FRect Out;
 if (Roofed.Num() != N * N) { Out.Share = 0; return Out; }
 // a summed table of the roofed cells: Sum[(Y+1)*(N+1)+(X+1)] counts those in [0..X] x [0..Y]
 // (and of those near the player, NearCells round its cell: none of them is ever in the rectangle, so a porch, a canopy or the room
 // behind a door keeps its roof dry however much open land lies beyond; further off a roof only costs RoofPenalty)
 int32 Sum[(N + 1) * (N + 1)] = {}, Near[(N + 1) * (N + 1)] = {};
 constexpr int32 Mid = N / 2;
 for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; X < N; ++X)
 {
  const int32 R = Roofed[Y * N + X] ? 1 : 0, Nr = R && FMath::Max(FMath::Abs(X - Mid), FMath::Abs(Y - Mid)) <= NearCells ? 1 : 0;
  Sum[(Y + 1) * (N + 1) + X + 1] = R + Sum[Y * (N + 1) + X + 1] + Sum[(Y + 1) * (N + 1) + X] - Sum[Y * (N + 1) + X];
  Near[(Y + 1) * (N + 1) + X + 1] = Nr + Near[Y * (N + 1) + X + 1] + Near[(Y + 1) * (N + 1) + X] - Near[Y * (N + 1) + X];
 }
 const auto In = [](const int32* T, int32 X0, int32 Y0, int32 X1, int32 Y1) // inclusive
 { return T[(Y1 + 1) * (N + 1) + X1 + 1] - T[Y0 * (N + 1) + X1 + 1] - T[(Y1 + 1) * (N + 1) + X0] + T[Y0 * (N + 1) + X0]; };
 const auto Count = [&In, &Sum](int32 X0, int32 Y0, int32 X1, int32 Y1) { return In(Sum, X0, Y0, X1, Y1); };
 // every rectangle (120 x 120 of them) clear of the near roofs: the open cells it holds less RoofPenalty for each roofed one; the biggest of the best
 double Best = 0; int32 BestArea = 0, BX0 = 0, BY0 = 0, BX1 = -1, BY1 = -1, BR = 0;
 for (int32 Y0 = 0; Y0 < N; ++Y0) for (int32 Y1 = Y0; Y1 < N; ++Y1) for (int32 X0 = 0; X0 < N; ++X0) for (int32 X1 = X0; X1 < N; ++X1)
 {
  if (In(Near, X0, Y0, X1, Y1) > 0) continue;
  const int32 Area = (X1 - X0 + 1) * (Y1 - Y0 + 1), R = Count(X0, Y0, X1, Y1);
  const double Score = double(Area - R) - RoofPenalty * double(R);
  if (Score > Best + 1e-9 || (Score > Best - 1e-9 && Score > 0 && Area > BestArea)) { Best = Score; BestArea = Area; BX0 = X0; BY0 = Y0; BX1 = X1; BY1 = Y1; BR = R; }
 }
 if (BX1 < 0) { Out.Share = 0; Out.X0 = Out.X1 = Out.Y0 = Out.Y1 = S47RainCoverLocal::Half + .5; return Out; }
 // a side with a roofed cell just beyond it is pulled in a little: the roof's edge is rarely on the cell's line
 const bool bW = BX0 > 0 && Count(BX0 - 1, BY0, BX0 - 1, BY1) > 0, bE = BX1 < N - 1 && Count(BX1 + 1, BY0, BX1 + 1, BY1) > 0;
 const bool bS = BY0 > 0 && Count(BX0, BY0 - 1, BX1, BY0 - 1) > 0, bN = BY1 < N - 1 && Count(BX0, BY1 + 1, BX1, BY1 + 1) > 0;
 Out.X0 = BX0 + (bW ? EdgeCells : 0.); Out.X1 = BX1 + 1 - (bE ? EdgeCells : 0.);
 Out.Y0 = BY0 + (bS ? EdgeCells : 0.); Out.Y1 = BY1 + 1 - (bN ? EdgeCells : 0.);
 Out.Share = FMath::Max(0.0, (Out.X1 - Out.X0) * (Out.Y1 - Out.Y0)) / double(N * N);
 Out.Roofed = BR;
 return Out;
}

S47RainCover::FPlace S47RainCover::Step(FState& S, US47Main* M, const FVector& FeetThree, double Dt)
{
 using namespace S47RainCoverLocal;
 FPlace P;
 const FVector Feet = S47Three::ToUE(FeetThree);
 P.Loc = Feet;
 if (!Enabled() || !M) { S.Alpha = 1; S.bDirty = true; return P; }
 // how far inside: the indoor sounds' own measure (looked at here, at five a second, only when that switch is off)
 if (S47IndoorAudio::Enabled()) S.Interior = S47IndoorAudio::Current();
 else if ((S.OwnLook -= Dt) <= 0) { S.OwnLook = .2; S.Interior = S47IndoorAudio::Interior01(M, FeetThree).Interior; }
 S.Alpha = FadeStep(S.Alpha, AimOf(S.Interior), Dt);
 // the roofs round about: a ray up from each cell not yet seen at this height, nearest first, a few a frame
 const FIntPoint At(FMath::FloorToInt(Feet.X / CellCm), FMath::FloorToInt(Feet.Y / CellCm));
 if (At != S.At) { S.At = At; S.bDirty = true; }
 if (S.Cells.Num() > 6000) { S.Cells.Reset(); S.bDirty = true; }
 if (UWorld* World = M->Web ? M->Web->GetWorld() : nullptr)
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47RainCover), true);
  if (M->Player) Q.AddIgnoredActor(M->Player);
  int32 Rays = 0;
  for (const FIntPoint& O : Order())
  {
   if (Rays >= TraceBudget) break;
   const FIntPoint K = At + O;
   FCell* C = S.Cells.Find(K);
   if (C && FMath::Abs(C->Z - Feet.Z) <= 200.) continue;
   const FVector From((K.X + .5) * CellCm, (K.Y + .5) * CellCm, Feet.Z + RayFromCm);
   FHitResult H;
   const bool bHit = World->LineTraceSingleByChannel(H, From, From + FVector(0, 0, RayLenCm), ECC_Visibility, Q);
   // a ray that starts inside something (ground higher than the feet there) is not a roof
   const bool bRoof = bHit && !H.bStartPenetrating;
   ++Rays;
   if (!C || C->bRoof != bRoof) S.bDirty = true;
   FCell& New = S.Cells.FindOrAdd(K);
   New.bRoof = bRoof; New.Z = float(Feet.Z);
  }
 }
 if ((S.PickIn -= Dt) <= 0 && S.bDirty)
 {
  S.PickIn = .2; S.bDirty = false;
  TArray<bool> Roofed; Roofed.SetNumUninitialized(Grid * Grid);
  for (int32 Y = 0; Y < Grid; ++Y) for (int32 X = 0; X < Grid; ++X)
  {
   const FCell* C = S.Cells.Find(At + FIntPoint(X - Half, Y - Half));
   Roofed[Y * Grid + X] = !C || C->bRoof;
  }
  S.Rect = Pick(Roofed);
 }
 // the box over the rectangle (in the grid round the player's cell), at the feet's height
 const double BaseX = (At.X - Half) * CellCm, BaseY = (At.Y - Half) * CellCm;
 P.Loc = FVector(BaseX + .5 * (S.Rect.X0 + S.Rect.X1) * CellCm, BaseY + .5 * (S.Rect.Y0 + S.Rect.Y1) * CellCm, Feet.Z);
 P.Extent = FVector(FMath::Max(50.0, .5 * (S.Rect.X1 - S.Rect.X0) * CellCm), FMath::Max(50.0, .5 * (S.Rect.Y1 - S.Rect.Y0) * CellCm), BoxHighCm);
 P.Alpha = S.Alpha;
 P.K = S.Alpha * S.Rect.Share;
 P.bBox = true;
 return P;
}

void S47RainCover::Drive(FState& S, US47Main* M, UNiagaraComponent* C, const FVector& FeetThree, double Dt, float Cpu, float Gpu, float Splash, const FVector& WindCmS, double Lit)
{
 if (!C) return;
 const FPlace P = Step(S, M, FeetThree, Dt);
 C->SetWorldLocation(P.Loc);
 S47FxPass::FRain R; R.Cpu = Cpu * float(P.K); R.Gpu = Gpu * float(P.K); R.Splash = Splash * float(P.K);
 S47FxPass::Apply(C, S47FxPass::RainFrame(R, WindCmS, FMath::Max(Lit, NightLit()), P.Alpha));
 // the box: the rectangle's, or the asset's own again once the switch is off
 static const FVector Default(2200., 2200., BoxHighCm);
 if (P.bBox) { S47FxPass::Apply(C, S47FxPass::RainBox(P.Extent)); S.bBoxOut = true; }
 else if (S.bBoxOut) { S47FxPass::Apply(C, S47FxPass::RainBox(Default)); S.bBoxOut = false; }
}

FString S47RainCover::Describe(const FState& S)
{
 return FString::Printf(TEXT("rain cover %s: interior %.2f, alpha %.2f, box cells x %.2f..%.2f y %.2f..%.2f (player cell %d), share %.2f, %d roofed cells in it, %d cells seen"),
  Enabled() ? TEXT("on") : TEXT("off"), S.Interior, S.Alpha, S.Rect.X0, S.Rect.X1, S.Rect.Y0, S.Rect.Y1, S47RainCoverLocal::Half, S.Rect.Share, S.Rect.Roofed, S.Cells.Num());
}

bool S47RainCover::SelfTest(TArray<FString>& Lines)
{
 using namespace S47RainCoverLocal;
 bool bOk = true;
 const auto Check = [&](bool bGood, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s rain cover: %s"), bGood ? TEXT("PASS") : TEXT("FAIL"), What)); bOk &= bGood; };
 constexpr int32 N = Grid;
 const auto Map = [](TFunctionRef<bool(int32, int32)> Roof) { TArray<bool> R; R.SetNum(N * N); for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; X < N; ++X) R[Y * N + X] = Roof(X, Y); return R; };
 const auto Holds = [](const FRect& R, double X, double Y) { return X > R.X0 && X < R.X1 && Y > R.Y0 && Y < R.Y1; };
 // the fade
 Check(AimOf(0) == 1 && AimOf(.35) == 1 && AimOf(.85) == 0 && AimOf(1) == 0 && AimOf(.6) > 0 && AimOf(.6) < 1, TEXT("the rain's share: whole in the open and on a porch, none from .85 in (a room with its door open)"));
 {
  double A = 1, T = 0; int32 Steps = 0;
  while (A > 0 && Steps < 600) { A = FadeStep(A, AimOf(1), 1. / 60.); T += 1. / 60.; ++Steps; }
  double B = 0; for (int32 I = 0; I < 60; ++I) B = FadeStep(B, AimOf(0), 1. / 60.);
  Check(A == 0 && T <= FadeOutS + .02 && B == 1 && FadeStep(.5, .5, 1) == .5, TEXT("inside: the rain's alpha is 0 within 0.35 s; outside again it is whole within a second; it rests where it is aimed"));
 }
 // the grid
 const FRect Open = Pick(Map([](int32, int32) { return false; }));
 Check(Open.X0 == 0 && Open.X1 == N && Open.Y0 == 0 && Open.Y1 == N && Open.Share == 1 && Open.Roofed == 0, TEXT("open land: the whole box, as before"));
 const FRect Shut = Pick(Map([](int32, int32) { return true; }));
 Check(Shut.Share == 0, TEXT("roofs everywhere (or nothing seen yet): no rain at all"));
 // a doorway: the building west of the door line (the player's cell and every one west of it roofed), the yard east
 const FRect Door = Pick(Map([](int32 X, int32) { return X <= Half; }));
 Check(Door.Roofed == 0 && Door.X0 >= Half + 1 && !Holds(Door, Half + .5, Half + .5) && Holds(Door, Half + 2.5, Half + .5) && Door.Share > .4,
  TEXT("in a doorway: the rain falls outside it only (no roofed cell in the box, not over the player, the yard beyond the door in it)"));
 Check(Door.X0 > Half + 1 && Door.X0 < Half + 1.5, TEXT("the box's side against the roof is pulled back from its edge"));
 // under a canopy (3 x 3 cells over the player) in the open: rain round about, never under it
 const FRect Canopy = Pick(Map([](int32 X, int32 Y) { return FMath::Abs(X - Half) <= 1 && FMath::Abs(Y - Half) <= 1; }));
 Check(Canopy.Roofed == 0 && !Holds(Canopy, Half + .5, Half + .5) && Canopy.Share > .3, TEXT("under a canopy: rain beside it, none under it"));
 // a room in the yard (a 4 x 4 block off to the side): a lone tree is tolerated, a building is not
 const FRect Shed = Pick(Map([](int32 X, int32 Y) { return X >= 10 && X <= 13 && Y >= 2 && Y <= 5; }));
 Check(Shed.Roofed == 0 && !Holds(Shed, 11.5, 3.5) && Holds(Shed, Half + .5, Half + .5), TEXT("a shed nearby: the rain round the player, none through its roof"));
 const FRect Tree = Pick(Map([](int32 X, int32 Y) { return X == 1 && Y == 1; }));
 Check(Tree.Share > .9 && Holds(Tree, Half + .5, Half + .5), TEXT("one tree's crown in a corner does not cut the box"));
 Check(Pick(TArray<bool>()).Share == 0, TEXT("no map, no rain"));
 return bOk;
}
