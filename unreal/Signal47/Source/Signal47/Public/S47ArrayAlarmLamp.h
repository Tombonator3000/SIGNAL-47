#pragma once
#include "CoreMinimal.h"

// ALARM-LAMP-20261124 (Tom, 24 Nov, 0.9.201: "the alarm lamp by the PC that lights red is just a red square floating a little above
// the PC; it should look proper and be fastened to the side of the ARRAY PC"). s47.look.ArrayAlarmLamp 1 (default): a 1986 panel pilot
// lamp on an angle bracket screwed to the right side of the ARRAY PC's monitor (the side towards the RECEIVER PC and the room), its red
// jewel facing the operator, a cable down the housing and an ARRAY tape label under it. 0: the red box over the PC and its room-wide
// light exactly as before (FS47FreeformWorld::MakeAlarmBeacon). When it is lit, the blink (0.8 s, lit 0.45 s), the alarm's tone, the
// acknowledging and the yard's line are the alarm's own and the same in both (FS47FreeformWorld::StepAlarm).
//
// Everything is placed from the monitor as it stands when the lamp is made: the screen's own rectangle (the CRT's quad), the terminal's
// box, and the housing's side found by a line trace at the bracket's corners (the box's side when nothing is hit). All in three.js
// terms: metres, y up, the monitor's front to +z, its right side (seen from the seat) to +x.
namespace S47AlarmLamp
{
 SIGNAL47_API bool On();      // s47.look.ArrayAlarmLamp
 SIGNAL47_API void SetForTest(bool bEnabled);
 SIGNAL47_API int32 Forced(); // s47.look.ArrayAlarmLampTest: 0 the alarm decides; 1 blinks as a live alarm; 2 lit steadily (pictures). The look only.
 SIGNAL47_API float Lumens(); // s47.look.ArrayAlarmLampLight: the pilot's point light at full glow

 enum class EShape : uint8 { Box, Cylinder, Sphere };
 enum class EMat : uint8 { Paint, Zinc, Bakelite, Chrome, Knurl, Lens, Cable, Tape, Count };
 struct FPart
 {
  const TCHAR* Name = TEXT("");
  EShape Shape = EShape::Box;
  EMat Mat = EMat::Paint;
  FVector At = FVector::ZeroVector;    // its middle
  FVector Size = FVector::ZeroVector;  // a box or a sphere: x, y, z across; a cylinder: X its diameter, Y its length
  FVector Axis = FVector(0, 1, 0);     // a cylinder's direction
  FBox Bounds() const;                 // its axis-aligned box
 };
 // Fixed sizes, metres
 constexpr double PlateThick = .003, PlateTall = .085, PlateDeep = .050, FlangeWide = .075, LampOut = .045, BodyDia = .034, BodyLong = .045;
 constexpr double BezelDia = .050, BezelLong = .006, KnurlDia = .044, KnurlLong = .010, LensDia = .038, LensDeep = .030, CableDia = .005;
 constexpr double FlangeBack = .030;  // the flange's face behind the screen's plane
 constexpr double ScreenUp = .78;     // the lamp's axis this far up the screen's height (its upper third)
 struct FLayout
 {
  TArray<FPart> Parts;
  FVector Lens = FVector::ZeroVector, Light = FVector::ZeroVector, Label = FVector::ZeroVector;
  double SideX = 0;     // the housing's side face the plate lies on
  int32 CableParts = 0;
  bool bValid = false;
 };
 // Side(Y, Z, X): the housing's right side at that height and depth (false: not found there).
 SIGNAL47_API FLayout Layout(const FBox& Body, const FBox& Screen, double SideX, TFunctionRef<bool(double, double, double&)> Side);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
