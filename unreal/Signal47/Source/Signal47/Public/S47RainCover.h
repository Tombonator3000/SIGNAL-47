#pragma once
#include "CoreMinimal.h"

class US47Main;
class UNiagaraComponent;

// RAIN-INDOOR-20261124 (Tom 24 Nov: «I INVASION hadde en bølge regn, og regnet kom inn gjennom taket»). NS_S47_Rain (S47FxPass::Rain,
// Tools/fx/import_storm.py) spawns its streaks in a box round its component (User.Extent, 22 x 22 x 14 m by default) and kills them
// only at User.GroundZ: no depth or scene collision, so whatever stands over the player, roofs included, the drops fall through it.
// Its two owners (FS47InvasionStage, FS47StrikeField) kept the component at the player's feet, so in SARO's control room it rained on
// the desks.
//
// What this does, for both owners, with s47.weather.RainOcclusion 1 (default; 0 is the old box at the feet, as before):
//   in a building  the rain fades out by the game's own interior (S47IndoorAudio::Current, the same "how far inside" the outdoor
//                  sounds and the room tone follow: SARO's rooms 1, Caliche's rooms by their doors, the rays elsewhere): out by
//                  Interior .85, whole by .35, followed at most 1/FadeOutS a second down (1/FadeInS up). The streaks' tint fades
//                  with it, so a drop already falling goes dim at once.
//   under a roof   the box is moved and cut to the sky-open columns round the player: a world-snapped grid of Grid x Grid cells
//                  of CellCm, one ray up from each (from 1.5 m over the feet, 16 m, ECC_Visibility, as the interior's roof ray),
//                  remembered per cell (TraceBudget rays a frame, new cells only; a cell not yet seen counts as roofed), and the
//                  best rectangle of open cells (Pick) is where the box goes: at a door the rain falls outside it only. Rates are
//                  scaled by the rectangle's share of the full box, so the rain stays as thick where it falls.
//   the sound      unchanged: FS47Ambience already plays the drops "on the roof" in its shelter bus past the wall's low-pass
//                  (IndoorLp, S47IndoorAudio::CutOf) under a roof, on the ground outdoors.
// The asset itself is untouched; what it would want (depth-buffer collision, kill on collision) is in the commit's report.
namespace S47RainCover
{
 constexpr int32 Grid = 15;            // cells across (odd: the player's cell in the middle)
 constexpr double CellCm = 300.;       // 15 x 3 m = 45 m across, about NS_S47_Rain's default 44 m box
 constexpr double BoxHighCm = 1400.;   // the box's height (User.Extent.z as the asset has it)
 constexpr double RayFromCm = 150., RayLenCm = 1600.;
 constexpr int32 TraceBudget = 20;     // rays a frame at most
 constexpr int32 NearCells = 3;        // a roofed cell within 3 cells (9 m) of the player's is never under the rain's box
 constexpr double RoofPenalty = 8.;    // further off a roofed cell costs as much as eight open ones (a tree's crown is let be)
 constexpr double EdgeCells = .25;     // a rectangle's side against a roofed cell is pulled back a quarter cell (the eaves)
 constexpr double FadeOutS = .35, FadeInS = .6;

 SIGNAL47_API bool Enabled(); // s47.weather.RainOcclusion
 // PAIL-RAIN-20261125: s47.weather.RainNightLit (default 0.55; 0 = no floor): the least light the rain catches in Drive, so the storm's streaks show at night without lightning
 SIGNAL47_API double NightLit();
 // SHOWER-RAIN-20261125: the owners that drive their own NS_S47_Rain (FS47InvasionStage's storm, FS47StrikeField's Tafoya Flat, the F10
 // sweep's storm rig) Claim each frame they rain; FS47WeatherLive's shower rain stands aside while Claimed (this frame or the last two),
 // so the rain is never drawn twice over the player.
 SIGNAL47_API void Claim();
 SIGNAL47_API bool Claimed();

 // ---- the rules (pure) ----
 /** The rain's share for an interior 0 (open) .. 1 (shut in): 1 to .35, 0 from .85. */
 SIGNAL47_API double AimOf(double Interior);
 /** Alpha followed toward Aim over Dt: down at 1/FadeOutS a second, up at 1/FadeInS. */
 SIGNAL47_API double FadeStep(double Alpha, double Aim, double Dt);
 /** The rectangle the rain falls in, in cells of a Grid x Grid map (0 .. Grid-1, the player's cell Grid/2), the edges as fractions
  *  of a cell (pulled in at a roofed neighbour), and its share of the full box; Share 0 when nowhere is open. */
 struct FRect { double X0 = 0, X1 = Grid, Y0 = 0, Y1 = Grid, Share = 1; int32 Roofed = 0; };
 /** Roofed: Grid*Grid flags, [Y * Grid + X], true for a roofed (or not yet seen) cell. */
 SIGNAL47_API FRect Pick(const TArray<bool>& Roofed);

 // ---- the world ----
 struct FCell { bool bRoof = true; float Z = 0; };
 struct FState
 {
  TMap<FIntPoint, FCell> Cells;
  FRect Rect;
  FIntPoint At = FIntPoint(MAX_int32, MAX_int32);
  double Alpha = 1, Interior = 0, OwnLook = 0, PickIn = 0;
  bool bDirty = true, bBoxOut = false; // bBoxOut: a box of ours is on the component
 };
 /** Where the rain's component goes and how much of it: Loc (UE), Extent (cm, half box), Alpha (the indoor fade, for the tint),
  *  K (Alpha times the rectangle's share, for the rates); bBox false when the old box at the feet is meant (the switch off). */
 struct FPlace { FVector Loc = FVector::ZeroVector; FVector Extent = FVector(2200., 2200., BoxHighCm); double Alpha = 1, K = 1; bool bBox = false; };
 /** Each frame while it rains: FeetThree the player's feet (three metres, the floor). */
 SIGNAL47_API FPlace Step(FState& S, US47Main* M, const FVector& FeetThree, double Dt);
 /** Step, then the component placed and its rates, tint and box written (the owners' one call). */
 SIGNAL47_API void Drive(FState& S, US47Main* M, UNiagaraComponent* C, const FVector& FeetThree, double Dt, float Cpu, float Gpu, float Splash, const FVector& WindCmS, double Lit);
 /** A line for the shot run's log: the interior, alpha, the rectangle and its roofed cells. */
 SIGNAL47_API FString Describe(const FState& S);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
