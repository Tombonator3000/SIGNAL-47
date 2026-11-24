#pragma once
#include "CoreMinimal.h"

// ROSWELL-TOWNPEEK-20261124 (PLAY-31-37: the small curious one's peek, until now only at SARO's control windows and wherever the indoor
// search happened to find a sill, at the four places in town that had none: the Feed & Seed, the church, the gas station and the motel;
// the Plaza cinema keeps none). The SARO peek as it is (FS47IndoorDread's: the head rises from behind a sill or leans round a corner from
// where the player cannot see it, holds while it is not looked at, ducks or pulls back once it has been looked at for a moment, a step on
// the ground as it goes, and a line in the notebook when it was seen), at authored spots of these four buildings:
//   window  the ground just outside a window, for a player inside that building: the head comes up over the sill (TryWindow's rules).
//   corner  just outside a corner of the building, for a player out of doors within CornerFarM of it: the head leans out past the corner
//           from behind one of its two walls (each corner offers both; the one hidden from the player's eyes now is the one used).
// Where the spots stand is this one table (S47TownPeek.cpp), in the area's own three-space metres: Caliche's three in the town's area
// ("diner" or "road": x = road-local + 8000, z as the road's), the motel in SARO's (its court is kept there). Every spot is measured in the
// world before it is used (the ground, the sill, the walls), and refused when the world does not bear it out; nothing is built or moved.
//
// A glimpse, never near contact (DECISIONS, the tiers): no chase, no touch, no danger, no taking, nothing counted as met. When (Gate, pure):
// from night FromNight (a window also only in their hours, as the SARO indoor peek), in the glimpse tier where the player is (S47NightTiers::AllowsAt: in the town out of doors from dark, inside a
// building and at the motel from midnight, an hour earlier in the fourth week), on about one night in five by the game's seed (Share:
// TonightShare times the curve's glimpse number for the week, the rhythm's "town_peek" row if the file ever has one), once a night, never
// on a calm night, never while anything else holds the ground, during the rest after a meeting or within the spacing after the last start
// of anything (FS47Rhythm::ReadNow), and only after SettleSeconds within reach of the place. F10 (bForced) leaves out the night, the hour,
// the seed's draw, the once a night and the settling; never the ground, the quiet or the world's measures.
// s47.roswell.TownPeek (1): 0 is the old behaviour: none of this (the indoor peek's own search and draw are as they were either way).
namespace S47TownPeek
{
 SIGNAL47_API bool On();
 enum class EPlace : uint8 { Feed, Church, Gas, Motel, Num };
 SIGNAL47_API const TCHAR* PlaceId(EPlace P);     // "feed", "church", "gas", "motel" (S47LocationCards' ids)
 SIGNAL47_API const TCHAR* PlaceTitle(EPlace P);  // "the feed store", ... (the notebook, F10)
 SIGNAL47_API bool PlaceFromId(const FString& Id, EPlace& Out);
 // Whether a place's spots are in this area (Web->Area()): Caliche's three in "diner" or "road", the motel in "saro".
 SIGNAL47_API bool InArea(EPlace P, const FString& Area);

 struct FSpot
 {
  EPlace Place = EPlace::Feed;
  const TCHAR* Id = TEXT("");
  double X = 0, Z = 0;    // the feet on the ground, the area's three-space metres (Y is measured)
  bool bWindow = false;   // outside a window (a player inside); else outside a corner (a player out of doors)
  int32 SX = 0, SZ = 0;   // a corner's outward signs, +1 east / south, -1 west / north (0 for a window)
  const TCHAR* Sees = TEXT(""); // what the player sees there, for the log and F10
  // PEEK-SPOTS-20261124: used only with s47.roswell.TownPeekFit 1 (a spot the old exact rules could never bear out: an open doorway)
  bool bFitOnly = false;
 };
 SIGNAL47_API TConstArrayView<FSpot> Spots();
 // A corner's two hiding places, behind each of its walls (CoverM along the wall, into the building's side); none for a window.
 inline constexpr double CoverM = 1.6;
 SIGNAL47_API TArray<FVector, TInlineAllocator<2>> CoversOf(const FSpot& S);

 // PEEK-SPOTS-20261124 (s47.roswell.TownPeekFit, 1): the F10 sweep of 24 November found a spot at one stand of eight. The table's points
 // are where the contracts say the windows and corners are, but the world they are measured in differs: the Feed & Seed's sills are
 // 0.75 m over its veranda, lower than the small one's crouched head (0.82 m), so nothing can rise over them unseen; the mission church's
 // tall windows are high and of glass that stops a sight line (MI_GlassNoTransparency); the gas station's storefront sill is about 1.75 m
 // over the forecourt; a parked car, the ice machine, the payphone or the stock tank stands at or between a corner's points. With Fit on
 // each spot is fitted to the world round its table point before it is refused: a window's point slides along its wall (+-0.5, 1, 1.5 m)
 // and may also be stepped into from beside it (the head seen through the glass, the body hidden behind the wall beside the opening, as a
 // corner); a corner's point stands a little further out and its cover nearer or farther; a corner needs its head and shoulders in sight
 // (not its knees: a deck's edge or a rail may hide those). Every one of these is measured by the same sight lines as before, so nothing
 // is seen through a wall. The bFitOnly spots (an open front door from inside) come in too. 0 is the old behaviour: the table's points
 // exactly, the old rules.
 SIGNAL47_API bool FitOn();
 // A window spot's wall (the nearest side of its place's inside boxes): the unit vector along it, in the ground plane.
 SIGNAL47_API FVector WallAlong(const FSpot& S);
 // Where a window is stepped into from (Fit): beside it along its wall, the spot's signs' side only when it has them, else both.
 SIGNAL47_API TArray<FVector, TInlineAllocator<2>> SidesOf(const FSpot& S);

 // How far from the eyes a spot is used: a sill hides a crouched head only from near it; a corner is seen from across a lot.
 inline constexpr double WindowNearM = 2.3, WindowFarM = 9., CornerNearM = 7., CornerFarM = 22.;
 // Within this of any spot of a place (on the ground) counts as being at that place.
 inline constexpr double ReachM = 26.;
 // The building's own inside (pure boxes, the area's metres): where a window spot is for.
 SIGNAL47_API bool Inside(EPlace P, double X, double Z);
 // Cheap, no roof asked: whether the player may be at any place (inside its boxes, or within ReachM of a corner). Asked first, every step.
 SIGNAL47_API bool NearAny(const FString& Area, double X, double Z);
 // The place the player is at, in its area: in its rooms (Inside, a roof over the eyes: bUnderRoof) for its windows, or outside its walls
 // within ReachM of one of its corners for its corners, the nearest place's (under a roof out of its walls only the gas canopy counts:
 // not the motel's covered walk, a porch or another building's room). Inside(P) says which.
 SIGNAL47_API TOptional<EPlace> PlaceAt(const FString& Area, double X, double Z, bool bUnderRoof);

 // The spot choice (pure): the spots of this place that suit where the eyes are (windows for one inside it, corners for one out of
 // doors), in their distance band, in front of the eyes (never behind: it is there to be seen), best first. Best: at the edge of what
 // they look at, not dead ahead (that is a little too much of a gift), a little nearer better, the seed's jitter last (Salt).
 struct FEye { FVector Pos = FVector::ZeroVector, Forward = FVector(0, 0, -1); bool bIndoors = false; };
 // Fit: -1 the cvar (s47.roswell.TownPeekFit), 0 or 1 as asked (the self-test): with 0 the bFitOnly spots are left out.
 SIGNAL47_API TArray<int32> Order(EPlace P, const FEye& Eye, int32 Salt, int32 Fit = -1);
 SIGNAL47_API double ScoreOf(const FSpot& S, const FEye& Eye, int32 Salt, bool* bOutUsable = nullptr);

 // The gates (pure).
 inline constexpr int32 FromNight = 2;
 inline constexpr float TonightShare = .2f;
 inline constexpr double SettleSeconds = 20.;
 SIGNAL47_API bool Tonight(int32 Seed, int32 Night, float Share);
 // A glimpse may be had now (pure): in the dark and in the glimpse tier where the player is (S47NightTiers::AllowsAt). The town peek's
 // tier gate, and ALIEN-GOALS-20261124's for a small one showing itself (FS47SmallOne::MayShow).
 SIGNAL47_API bool GlimpseHour(double Hour, int32 Night, bool bAwayOutdoors);
 struct FGate
 {
  bool bOn = true, bLive = true, bQuiet = true, bCalm = false, bForced = false, bAwayOutdoors = false;
  FName Busy = NAME_None;         // what holds the ground (FS47RhythmNow::Busy)
  double RestLeft = 0, SinceStart = 1e9, StartGap = 0;
  int32 Seed = 0, Night = 1, ShownNight = 0;
  double Hour = 12, NearFor = 0;  // hour of the day 0 to 24; seconds at the place this time
  float Share = TonightShare;
  bool bAtPlace = false;
  bool bWindow = false, bTheirHours = false; // a window peek (the player inside) also needs their hours (TheirHoursNow), as the SARO one
 };
 enum class EWhy : uint8 { Go, Off, NotLive, NotQuiet, Busy, NotHere, FirstNights, Tier, Calm, NotTonight, Shown, Rest, Spacing, Settle };
 SIGNAL47_API const TCHAR* WhyName(EWhy W);
 // bPureOnly: the clock, the seed and the place alone (asked first, before the quiet and the rhythm are read); Go then means only those pass.
 SIGNAL47_API EWhy Gate(const FGate& In, bool bPureOnly = false);

 // The notebook's line when it was seen (plain, no kind named).
 SIGNAL47_API FString Record(EPlace P, bool bWindow);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
