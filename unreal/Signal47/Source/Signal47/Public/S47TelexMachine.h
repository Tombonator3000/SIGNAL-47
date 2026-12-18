#pragma once
#include "CoreMinimal.h"

class AS47Web;

// TELEX-V2-20261124 (Tom, 24 Nov, 0.9.203, a photo of the screen: "the telex must look better, and one sheet is always sitting there
// regardless").
//
// THE SHEET (a fault, no switch): the control room's telex is the web scene's group room.objs.telex, six meshes: a cabinet, a head, a
// keyboard slab, its key picture, a roll and a SHEET WITH TEXT standing out of the top (ControlRoom.ts: the Story's telex roll, which
// could always be read). Freeform never took that sheet over: it only added a paper of its own in front of it (S47FreeformTelex.cpp),
// so a sheet stood there whether or not anything waited. That sheet is put away for good here, and the paper on the machine is only
// what the session holds: nothing when nothing waits, a short sheet for one, a longer curl for several, gone when torn off.
// The loose sheet with a roll on the floor in front of the machine is the web scene's clutter (ControlRoomDetail: a dropped printout),
// part of the room's one clutter mesh: with paper now meaning "something waits" it reads as a waiting paper right at the use spot, so
// it is cut out of that mesh (S47SaroLegacyCleanup; s47.look.TelexFloorSheet 1 leaves it lying).
//
// THE MACHINE (a look, s47.look.TelexV2, default 1; 0: the boxes as before): a 1980s office teleprinter of the engine's own shapes,
// standing on the cabinet that was there (the cabinet, the use box, the walk box and the use spot are untouched): a low wide body
// (64 cm wide, 50 cm deep, 25 cm over the cabinet's top with its roll), a keyboard sloped 12 degrees towards the operator with four
// rows of keys, a space bar and two blocks of function keys (instanced boxes), a printer section behind it with a smoked hood over the
// platen, the paper's slot with a serrated tear bar, a paper roll on a spindle at the back, three small lamps (POWER, LINE, a dark
// PAPER one) on a dark strip, a blank maker's plate, vents, and a cable down the back to a jack on the wall behind (where a line trace
// finds that wall). Nothing of it stands outside the old machine's own box (wider, deeper or taller than the cabinet, the head and the
// old sheet were), so what the old one cleared the new one clears.
//
// TELEX-R2-20261125 (the second look, after the pictures of d208: "a beige box with a dark slot, the keys cannot be read, stacked
// boxes, flat colours"). Same size, place, switch and paper; the shape and the materials are new:
//  - the keyboard is light keys (a darker cap on each) on a dark bed that lies ON the deck, not in a well, so the gaps between the
//    keys are what is dark; four staggered rows and a space bar, two blocks of grey function keys (one red); the deck is steeper
//    (16 degrees) and ends in a sloped brow instead of the housing's upright wall, so nothing stands over the keys;
//  - the box is broken up: four rubber feet, a dark steel base set in under a lighter plastic shell, a rounded nose at the deck's
//    front, rails beside the keys, the housing's top edges rounded (cylinders along them), a smoked half-round hood (a cylinder,
//    translucent) with the platen, its paper, the head and its rail seen through it, the platen's shaft out of both ends with a knob
//    on each, the roll's paper running low into the hood's back;
//  - on the brow: the dark strip with the blank maker's plate, a rocker switch, the three lamps (dim);
//  - the single parts wear the control room's own lived-in materials (/Game/Lived/Control: beige and black plastic, rack steel,
//    chrome, ceramic; rubber from the archive props), which have colour and roughness maps; the instanced ones (keys, caps, teeth,
//    vents), the paper, the hood and the lamps keep the web scene's lit material in a colour (the lived-in materials are not made
//    for instances). s47.look.TelexPlainPaint 1: the colours only, everywhere.
//
// All in the machine's own terms: three.js metres, y up, the operator at -z, the wall at +z, the floor at y 0, the group's origin.
namespace S47TelexMachine
{
 SIGNAL47_API bool On();       // s47.look.TelexV2
 SIGNAL47_API void SetForTest(bool bEnabled);
 SIGNAL47_API int32 Forced();  // s47.look.TelexV2Test: -1 the session decides; 0..8 the paper drawn as with that many printed papers waiting (pictures; the look only)
 SIGNAL47_API bool KeepLitter(); // s47.look.TelexFloorSheet

 // ---------- the paper (pure) ----------
 constexpr int32 MostSheets = 8;                 // FS47FreeformSession::MostTelex
 constexpr double SheetStub = .025, SheetEach = .11, SheetMost = .47, SheetWide = .21, SheetThin = .0012;
 constexpr int32 FeedSteps = 12;                 // a paper comes out in this many steps (the lines' feed), not in a glide
 constexpr double SegLong = .018;                // the curl is drawn of flat pieces this long
 constexpr int32 MostSegs = 27;
 // the slot the paper comes out of, its lean back from upright, how far it stands before it curls, the curl's first radius and how
 // fast it tightens (per metre)
 constexpr double SlotY = .888, SlotZ = -.02, SheetLean = .35, SheetRise = .10, CurlRadius = .07, CurlTighten = 2.5;
 SIGNAL47_API bool SheetShown(int32 Waiting);                    // a paper is seen exactly when something is on the machine
 // Metres of paper out of the slot: Printed papers lie printed, the next is Share (0..1) through its print. 0 when nothing is there.
 SIGNAL47_API double SheetLength(int32 Waiting, int32 Printed, double Share);
 // The paper's line from the slot, a point every SegLong (and its end): up and back, then curling back over the hood into a scroll.
 SIGNAL47_API void SheetPath(double Length, TArray<FVector>& Out);

 // ---------- the machine (pure) ----------
 enum class EShape : uint8 { Box, Cylinder };
 // Beige: the shell (plastic). Trim: the base under it (dark painted steel). KeyLight/KeyCap: a letter key and the darker cap on it.
 // KeyDark: a function key (grey).
 enum class EMat : uint8 { Beige, Trim, Dark, KeyDark, KeyLight, KeyRed, Metal, Hood, Paper, Cable, Ivory, LampPower, LampLine, LampPaper, KeyCap, Rubber, Count };
 struct FPart
 {
  const TCHAR* Name = TEXT("");
  EShape Shape = EShape::Box;
  EMat Mat = EMat::Beige;
  FVector At = FVector::ZeroVector;    // its middle
  FVector Size = FVector::ZeroVector;  // a box: x, y, z across; a cylinder: X its diameter, Y its length (along its own y)
  FQuat Rot = FQuat::Identity;         // three.js terms
  bool bMany = false;                  // one of many alike (keys, teeth, vents): drawn as instances
  bool bWire = false;                  // the cable and the jack: outside the machine's own box
  FBox Bounds() const;                 // its axis-aligned box
 };
 constexpr double CabinetTop = .72, Wide = .64, Front = -.27, Back = .235, Top = .98, KeyTilt = .28;
 // The old machine's own box (the cabinet 72 cm wide and 50 cm deep, the keyboard slab's front, the old sheet's top), from the
 // export's own measure of the thing (manifest items "telex": x -.36...36, y 0..1.277, z -.343...25).
 constexpr double OldHalfWide = .36, OldFront = -.343, OldBack = .25, OldTop = 1.277;
 struct FLayout
 {
  TArray<FPart> Parts;
  FBox Body = FBox(ForceInit);         // every part but the cable and the jack
  int32 Keys = 0;
  bool bJack = false;
  // TELEX-R2-20261125: the most the housing behind the keyboard rises over the top row's keys, as a slope from a key's top to the
  // housing's front top edge (rise over run): what could stand between the keys and the room's light
  double KeyShade = 0;
 };
 // WallZ: the wall's face behind the machine (0 or less: not found, the cable drops to the floor and there is no jack).
 SIGNAL47_API FLayout Layout(double WallZ);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

 // ---------- in the world ----------
 // Every frame of a Freeform session (FS47FreeformSession::StepTelex). True: the new machine stands and draws the paper itself
 // (the caller's own old paper is to be put away). False: the old boxes stand (the switch is 0, or the machine could not be made).
 SIGNAL47_API bool Step(AS47Web* Web, int32 Waiting, int32 Printed, double Share, bool bPower, bool bPrinting);
 SIGNAL47_API void Stop(AS47Web* Web); // the session is over: no paper
 // For -S47TelexShots: the machine as it stands against what it should be, a line for each thing looked at; false when one is wrong.
 SIGNAL47_API bool WorldCheck(AS47Web* Web, bool bNew, int32 Waiting, TArray<FString>& Lines);
}
