#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47FarmAnchors.h"
#include "S47FarmBuildings.h"
#include "S47FarmHouse.h"
#include "S47FarmLights.h"
#include "S47Gaze.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47PassCurve.h"
#include "S47RockLanding.h"
#include "S47SaroBeacon.h"
#include "S47UfoClose.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FarmLightsDev, Log, All);

// F10, "Farm lights (T)" (FARM-LIGHTS, Tom 9 November about 13:30): the barn's swinging bulb, the yard's dusk-to-dawn lamp and the old
// house's lit room, each seen at the hour it matters from where a player stands: in the barn and from the yard, by evening and at night,
// the house from the road side as in Tom's picture, close, from inside and on its ground. Lines that push or start something say so;
// each writes what the lights do to the log (LogS47FarmLightsDev). The farm is walked in SARO's terms. Nothing here is saved.
// -S47DevSweep=/tmp/dir "-S47DevSweepGroup=Farm lights (T)" runs the group in turn, a picture after each line.
void FS47DevFreeform::AddFarmLights(FS47DevEvents& E)
{
 static const TCHAR* const Group = TEXT("Farm lights (T)");
 const auto Saro = [](const FVector& Road) { return S47FarmWorld::RoadToArea(TEXT("saro"), Road); };
 // The barn's own metres (x east, y north) and the house's plan metres, on the ground there, in SARO's terms.
 const auto Barn = [Saro](double X, double Y, double Up)
 {
  const FVector2D P = S47FarmBuildings::LocalToRoad(S47FarmBuildings::Sites()[0], X, Y);
  return Saro(FVector(P.X, S47FarmWorld::FloorRoad(P.X, P.Y) + Up, P.Y));
 };
 const auto Plan = [Saro](double X, double Y, double Up) { const FVector P = S47FarmHouse::Point(X, Y); return Saro(FVector(P.X, S47FarmWorld::FloorRoad(P.X, P.Z) + Up, P.Z)); };
 const auto Say = [this](const FString& What)
 {
  const FString State = S47FarmLights::DevState(M);
  UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s; %s"), *What, *State);
  Tell(true, What + TEXT(". ") + State, 9);
 };
 // Stand at Stand at an hour, look at Look, then do Then (after the scene has settled).
 const auto View = [this, Say](double Hour, TFunction<FVector()> Stand, TFunction<FVector()> Look, const FString& What, TFunction<void()> Then)
 {
  FStage S; S.From = Hour; S.To = Hour + .4; S.Area = TEXT("saro"); S.Where = [Stand] { const FVector P = Stand(); return FVector2D(P.X, P.Z); };
  Go(S, [this, Look, What, Then, Say]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(Look());
   if (Then) Then();
   After(1.6, [What, Say] { Say(What); });
  });
 };
 const auto Bulb = [] { return S47FarmWorld::RoadToArea(TEXT("saro"), S47FarmLights::BarnPivot() - FVector(0, S47FarmLights::CordLength + .1, 0)); };
 const auto YardLamp = [this]
 {
  const TOptional<FVector> Mount=S47FarmLights::CurrentYardMount(M);
  if(!Mount)Tell(false,TEXT("Yard lamp placement unavailable."));
  return S47FarmWorld::RoadToArea(TEXT("saro"),Mount.Get(S47FarmLights::YardMount())+S47FarmLights::YardOut()*1.5);
 };
 const auto Window = [Plan] { return Plan(12, 6.85, 1.5); };

 // GAZE-20261203 (S47Gaze.h, s47.gaze.Log): what the player saw of the latest night's watched things (the farm anchors, the lights over
 // places): seen, glimpsed or missed, how long, how far. Here, not under the Hive's lines, so it shows with s47.alien.Hive 0 too.
 E.AddFreeform(Group, TEXT("Gaze tonight"), TEXT("the latest night's watched things: seen, glimpsed or missed, seconds and distance"), [this]
 {
  const FString Said = S47Gaze::Readout();
  UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: gaze readout: %s"), *Said);
  Tell(true, Said, 12);
 });

 // ---- the barn ----
 E.AddFreeform(Group, TEXT("Barn: inside at 21:00"), TEXT("in the aisle by the door, looking up the aisle at the bulb"), [View, Barn, Bulb]
 {
  View(21, [Barn] { return Barn(1.3, -4.6, 0); }, Bulb, TEXT("FARM-LIGHTS: the barn's bulb at 21:00, swinging in the draught"), nullptr);
 });
 E.AddFreeform(Group, TEXT("Barn: the bulb knocked (02:00)"), TEXT("in the aisle; the bulb is pushed and swings, the posts' shadows walking the walls"), [this, View, Barn, Bulb]
 {
  View(2, [Barn] { return Barn(1.3, -4.6, 0); }, Bulb, TEXT("FARM-LIGHTS: the bulb knocked at 02:00"), [this] { S47FarmLights::DevKick(M, .10, .18); });
 });
 E.AddFreeform(Group, TEXT("Barn: something at the door (02:00)"), TEXT("in the aisle; something stands 12 m outside the door for 25 s: the bulb flickers and swings"), [this, View, Barn, Bulb]
 {
  View(2, [Barn] { return Barn(1.3, -3.6, 0); }, Bulb, TEXT("FARM-LIGHTS: something at the barn's door"), [this, Barn]
  {
   if (M->Omen) M->Omen->DevPresence(Barn(1.8, -17.5, 1), .8, 25, true);
  });
 });
 E.AddFreeform(Group, TEXT("Barn: at noon, the bulb dark"), TEXT("in the aisle at 12:00"), [View, Barn, Bulb]
 {
  View(12, [Barn] { return Barn(1.3, -4.6, 0); }, Bulb, TEXT("FARM-LIGHTS: the barn at noon"), nullptr);
 });
 E.AddFreeform(Group, TEXT("Barn: from the yard at 22:00"), TEXT("18 m out from the big door, looking in"), [View, Barn, Bulb]
 {
  View(22, [Barn] { return Barn(1.8, -23.5, 0); }, Bulb, TEXT("FARM-LIGHTS: the barn from the yard"), nullptr);
 });

 // ---- the yard ----
 E.AddFreeform(Group, TEXT("Yard: the lamp comes on (18:50)"), TEXT("in the yard just after the photocell trips: blue and dim, white over some minutes"), [View, Barn, YardLamp]
 {
  View(18.83, [Barn] { return Barn(4, -26, 0); }, YardLamp, TEXT("FARM-LIGHTS: the yard lamp warming up"), nullptr);
 });
 E.AddFreeform(Group, TEXT("Yard: at 23:00 from the house"), TEXT("by the old house's yard side, looking across the yard at the barn's lamp"), [View, Plan, YardLamp]
 {
  View(23, [Plan] { return Plan(-4, 5, 0); }, YardLamp, TEXT("FARM-LIGHTS: the yard at 23:00"), nullptr);
 });
 E.AddFreeform(Group, TEXT("Yard: something near, the lamp goes out"), TEXT("23:00 in the yard; something 20 m off for 30 s: the mercury lamp drops out, and comes back slowly after"), [this, View, Barn, YardLamp]
 {
  View(23, [Barn] { return Barn(4, -26, 0); }, YardLamp, TEXT("FARM-LIGHTS: something near the yard lamp"), [this, Barn]
  {
   if (M->Omen) M->Omen->DevPresence(Barn(14, -14, 1), .85, 30, true);
  });
 });

 // PASS-CURVE-20261203 (s47.night.PassCurve): a made-up craft passes over the yard; the yard lamp and the near heads dim and the crickets
 // stop on one curve, then both come back together. The log has the pass's line ("S47: pass curve dev:pass ... peak K").
 E.AddFreeform(Group, TEXT("Yard: a craft passes, lamps and crickets on one curve"), TEXT("23:00 in the yard; a made-up craft passes overhead in about 50 s: the lamps go down to a fifth with a brownout, the crickets to nothing, both back together"), [this, View, Barn, YardLamp]
 {
  View(23, [Barn] { return Barn(4, -26, 0); }, YardLamp, TEXT("PASS-CURVE: a craft over the yard"), [this]
  {
   S47PassCurve::DevPass(M);
   // PASS-EXPOSURE-20261204: the farm's lamps as they are at that moment too (the line at the start is from before the pass)
   After(25, [this] { const FString Now = S47PassCurve::DevState() + TEXT("; ") + S47FarmLights::DevState(M); UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now); Tell(true, Now, 9); });
   After(55, [this] { const FString Now = S47PassCurve::DevState() + TEXT("; ") + S47FarmLights::DevState(M); UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now); Tell(true, Now, 9); });
  });
 });
 // PASS-EXPOSURE-20261204: a clean before / peak / after of a pass at the farm, in a group of its own so no line before it put a lamp
 // out (the mercury lamp's restrike): "-S47DevSweepGroup=Farm pass (T)". Each line takes its own three pictures in a sweep
 // (pass-<where>-before, -peak, -after.png: 2 s in, at the curve's peak 25 s after the made-up pass starts, and 4 s after it is over)
 // and writes the farm's lamps and the curve at each.
 static const TCHAR* const PassGroup = TEXT("Farm pass (T)");
 const auto PassRun = [this](const FString& Where)
 {
  if (M->Omen) M->Omen->DevClear();
  S47PassCurve::Release(M);
  const FString Dir = SweepDir;
  const auto Moment = [this, Dir, Where](const TCHAR* When)
  {
   const FString Now = FString::Printf(TEXT("PASS %s %s: %s; %s"), *Where, When, *S47PassCurve::DevState(), *S47FarmLights::DevState(M));
   UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now);
   Tell(true, Now, 9);
   if (!Dir.IsEmpty()) FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("pass-%s-%s.png"), *Where, When), false, false);
  };
  After(2, [Moment] { Moment(TEXT("before")); });
  After(3, [this] { S47PassCurve::DevPass(M); });
  After(28, [Moment] { Moment(TEXT("peak")); });
  After(56, [Moment] { Moment(TEXT("after")); }); // (56, not 58: the last After must not share a frame with the sweep's own picture)
 };
 E.AddFreeform(PassGroup, TEXT("Yard: a pass, before, peak and after"), TEXT("23:00 in the yard with the lamps on, looking at the yard lamp and the barn: pictures before, at the peak and after a made-up pass (about a minute)"), [View, Barn, YardLamp, PassRun]
 {
  View(23, [Barn] { return Barn(4, -26, 0); }, YardLamp, TEXT("PASS-EXPOSURE: the yard, a pass"), [PassRun] { PassRun(TEXT("yard")); });
 });
 E.AddFreeform(PassGroup, TEXT("Barn: a pass, before, peak and after"), TEXT("23:00, 18 m out from the barn's big door looking in at the bulb: pictures before, at the peak and after a made-up pass"), [View, Barn, Bulb, PassRun]
 {
  View(23, [Barn] { return Barn(1.8, -23.5, 0); }, Bulb, TEXT("PASS-EXPOSURE: the barn, a pass"), [PassRun] { PassRun(TEXT("barn")); });
 });
 E.AddFreeform(PassGroup, TEXT("House: a pass, before, peak and after"), TEXT("21:00 (the timer's lamp on), 25 m out from the sitting room's window: pictures before, at the peak and after a made-up pass"), [View, Plan, Window, PassRun]
 {
  View(21, [Plan] { return Plan(37, 6.85, 0); }, Window, TEXT("PASS-EXPOSURE: the house, a pass"), [PassRun] { PassRun(TEXT("house")); });
 });
 // PASS-INSIDE-20261205 (s47.saro.PassInside, RANKING N-44): 23:00 in SARO's control room; a made-up craft passes and the station's own lamps
 // (tubes, desk lamps, screens) dim to about a third with the brownout's flicker, never out, and come back exactly: pictures before, at the
 // peak and after (pass-saro-inside-before/peak/after.png), the log's "S47: pass curve dev:pass ... inside SARO dimmed to 0.3x".
 E.AddFreeform(PassGroup, TEXT("SARO control room: a pass, before, peak and after"), TEXT("23:00 in the control room: pictures before, at the peak and after a made-up pass; the room's own lamps dim to a third with a flicker, never out, and come back"), [this, PassRun]
 {
  FStage St; St.From = 23; St.To = 24; St.Area = TEXT("saro"); St.Where = [] { return FVector2D(0, -1.2); }; St.Yaw = UE_DOUBLE_PI;
  Go(St, [PassRun] { PassRun(TEXT("saro-inside")); });
 });

 // CRAFT-HORIZON-20261204 (s47.ufo.CraftHorizon, RANKING N-03): the weekly craft from the horizon, in a group of its own:
 // "-S47DevSweepGroup=Craft horizon (T)". From the yard at 22:30 looking toward the mesa: the craft shows low over the mesa, is looked
 // at (the view is put on it), holds 3 s, comes in and passes over. Pictures in a sweep: horizon-hold.png (on the outline), -coming.png
 // (half way in), -over.png (the view put on it overhead), -after.png; each moment's state in the log ("S47: HORIZON <when>: craft: ...")
 // with the pass curve's. The log has "S47: ufo close: horizon over farm:mesa_light, gaze seen 3.0s, then over".
 static const TCHAR* const HorizonGroup = TEXT("Craft horizon (T)");
 E.AddFreeform(HorizonGroup, TEXT("Yard: the craft over the mesa, then overhead"), TEXT("22:30 in the yard looking toward the mesa: the weekly craft shows low over it, holds while looked at, comes in and passes over (about 40 s)"), [this, View, Barn, Saro]
 {
  const auto Mesa = [Saro]
  {
   const double X = S47FarmAnchors::MesaX, Z = S47FarmAnchors::MesaZ;
   return Saro(FVector(X, S47FarmWorld::FloorRoad(S47FarmAnchors::FarmSeatX, S47FarmAnchors::FarmSeatZ) + 60, Z)); // (the yard's ground: the view first, the craft itself a second later)
  };
  View(22.5, [Barn] { return Barn(4, -26, 0); }, Mesa, TEXT("CRAFT-HORIZON: the yard, toward the mesa"), [this]
  {
   if (M->Omen) M->Omen->DevClear();
   const FString Dir = SweepDir;
   const auto Moment = [this, Dir](const TCHAR* When)
   {
    const FString Now = FString::Printf(TEXT("HORIZON %s: %s; %s"), When, *S47UfoClose::DevState(), *S47PassCurve::DevState());
    UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now);
    Tell(true, Now, 9);
    if (!Dir.IsEmpty()) FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("horizon-%s.png"), When), false, false);
   };
   const auto Look = [this] { FVector At; if (S47UfoClose::DevCraftAt(At)) AimAt(At); };
   After(1, [this, Look] { if (!S47UfoClose::DevHorizon(M)) Tell(false, TEXT("s47.ufo.CraftHorizon 0 or at the wheel: the pass as before")); Look(); });
   After(2, Look);
   After(3.5, [Moment] { Moment(TEXT("hold")); });
   After(10, [Moment] { Moment(TEXT("coming")); });
   After(21.5, Look);
   After(22.5, [Moment] { Moment(TEXT("over")); });
   After(44, [Moment] { Moment(TEXT("after")); });
  });
 });
 E.AddFreeform(HorizonGroup, TEXT("Craft: now"), TEXT("the weekly craft's state: on the horizon (held, seen, coming in) or passing"), [this]
 {
  const FString Now = S47UfoClose::DevState() + TEXT("; ") + S47PassCurve::DevState();
  UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now);
  Tell(true, Now, 12);
 });

 // ROCK-LANDING-20261205 (s47.ufo.RockLanding, RANKING-5 N-45): night 9 at 22:30, on the approach from town 80 m short of the flat-top rock
 // west of Caliche, looking west: the craft is set down past the rock (F10: now, whatever the night), its white light low across the
 // sand, the three in it with their shadows coming at the player. The first line holds it 30 s against the gaze for pictures
 // (rock-set.png 2 s in, rock-set2.png 8 s in), then it goes as in play once looked at (rock-dark, rock-lift, rock-after). The second
 // stands 500 m off on the same approach and looks: seen 3 s, the light goes out and the three with it, then it lifts. Each moment's state
 // in the log ("S47: ROCK <when>: rock landing ..."); the log has "S47: rock landing: the craft down in the wash, three in its light (seen
 // 3.0s, 95 m)" and the gaze line "road:saucer_wash".
 const auto RockRun = [this](double RockX, bool bRockHold, const FString& RockSay)
 {
  FStage S; S.Day = S47RockLanding::FirstNight; S.From = 22.5; S.To = 23.; S.Area = TEXT("road");
  S.Where = [RockX] { const FVector P = S47OpenLand::FromRoad(TEXT("road"), RockX, 2238); return FVector2D(P.X, P.Z); };
  S.Yaw = UE_DOUBLE_HALF_PI; // (west)
  Go(S, [this, bRockHold, RockSay]
  {
   if (M->Omen) M->Omen->DevClear();
   const FString Dir = SweepDir;
   const auto Moment = [this, Dir](const TCHAR* When)
   {
    const FString Now = FString::Printf(TEXT("ROCK %s: %s"), When, *S47RockLanding::DevState());
    UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now);
    Tell(true, Now, 9);
    if (!Dir.IsEmpty()) FScreenshotRequest::RequestScreenshot(Dir / FString::Printf(TEXT("rock-%s.png"), When), false, false);
   };
   const auto Look = [this] { FVector At; if (S47RockLanding::DevFiguresAt(At)) AimAt(At + FVector(0, 1.5, 0)); };
   After(.6, [this, Look, RockSay, bRockHold]
   {
    if (!S47RockLanding::DevArm(M, bRockHold)) { Tell(false, TEXT("s47.ufo.RockLanding 0, not on the land, or no ground traced at the rock: nothing set")); return; }
    Look();
    Tell(true, RockSay, 6);
   });
   After(2.6, [Moment] { Moment(TEXT("set")); });
   if (bRockHold)
   {
    After(8.6, [Moment] { Moment(TEXT("set2")); });
    After(31.6, [Moment] { Moment(TEXT("dark")); });
    After(33.2, [Moment] { Moment(TEXT("lift")); });
    After(38, [Moment] { Moment(TEXT("after")); });
   }
   else
   {
    After(4.2, [Moment] { Moment(TEXT("dark")); });
    After(5.8, [Moment] { Moment(TEXT("lift")); });
    After(10, [Moment] { Moment(TEXT("after")); });
   }
  });
 };
 E.AddFreeform(HorizonGroup, TEXT("Rock landing: night 9, from the approach (held for pictures)"), TEXT("night 9, 22:30, 80 m short of the flat-top rock west of town looking west: the craft down past the rock, its light across the sand, three figures in it with long shadows; held 30 s, then it goes once looked at"), [RockRun]
 {
  RockRun(-680, true, TEXT("ROCK-LANDING: the craft down past the rock, three in its light (held 30 s)"));
 });
 E.AddFreeform(HorizonGroup, TEXT("Rock landing: from 500 m, looked at, it goes"), TEXT("night 9, 22:30, 500 m out on the approach looking west: seen 3 s, the light and the three go out together, then it lifts; the ring is left where it sat"), [RockRun]
 {
  RockRun(-260, false, TEXT("ROCK-LANDING: from 500 m; look at it"));
 });
 E.AddFreeform(HorizonGroup, TEXT("Rock landing: now"), TEXT("the rock landing's state: shown, dark, lifting; gaze, wait, nearest"), [this]
 {
  const FString Now = S47RockLanding::DevState();
  UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now);
  Tell(true, Now, 12);
 });

 E.AddFreeform(Group, TEXT("Pass curve: now"), TEXT("the pass curve's state: K, the lamps held, the crickets' level, the last pass"), [this]
 {
  const FString Now = S47PassCurve::DevState();
  UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now);
  Tell(true, Now, 12);
 });

 // SARO-BEACON-20261204 (s47.look.SaroBeacon, N-06): SARO's red obstruction lamps from the highway 2 km south at 23:00, looking north at
 // the station: two red points over the horizon (the flasher about 33 a minute, the steady lamp). The second line sends a made-up craft
 // over SARO: the lamps dim, drop dark ("S47: beacon dark for pass") and come back out of step. A sweep takes its picture at the end.
 const auto BeaconRoad = [this](const FString& What, bool bPass)
 {
  FStage S; S.From = 23; S.To = 23.4; S.Area = TEXT("road");
  S.Where = [] { const FVector P = S47FarmWorld::RoadToArea(TEXT("road"), FVector(1.8, 0, 1700)); return FVector2D(P.X, P.Z); };
  Go(S, [this, What, bPass]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   FVector At = S47SaroBeacon::FlasherAt(TEXT("road"));
   if (At.IsZero()) At = S47FarmWorld::RoadToArea(TEXT("road"), FVector(24, 18, -300)); // (not placed yet: SARO's place)
   AimAt(At);
   // N-50: the pass line was shot from here with nothing of the pass in view (the made-up craft has no body). Now a real craft shows low
   // over the outline ahead (the same F10 craft as "Craft horizon (T)"), the made-up pass starts a second later, and the picture is
   // taken 8 s in: the red lamps dark under the craft's glow. s47.ufo.CraftHorizon 0: the lamps alone, as before.
   if (bPass) { After(1, [this] { if (!S47UfoClose::DevHorizon(M)) Tell(false, TEXT("s47.ufo.CraftHorizon 0 or at the wheel: no craft, the lamps alone")); }); After(2, [] { S47SaroBeacon::DevPass(); }); }
   After(bPass ? 8. : 2., [this, What] { const FString Now = What + TEXT(": ") + S47SaroBeacon::DevState(); UE_LOG(LogS47FarmLightsDev, Display, TEXT("S47: %s"), *Now); Tell(true, Now, 9); });
  });
 };
 E.AddFreeform(Group, TEXT("SARO beacons from the road, 2 km south (23:00)"), TEXT("23:00 on the highway 2 km south of SARO, looking north: the red flasher and the steady red lamp over the array as a landmark"), [BeaconRoad]
 {
  BeaconRoad(TEXT("SARO-BEACON: from the road 2 km south"), false);
 });
 E.AddFreeform(Group, TEXT("SARO beacons: a craft passes over SARO"), TEXT("as above; a made-up craft passes over SARO: the red lamps die, then come back out of step for a few minutes"), [BeaconRoad]
 {
  BeaconRoad(TEXT("SARO-BEACON: a pass over SARO, seen from the road"), true);
 });

 // ---- the old house ----
 E.AddFreeform(Group, TEXT("House: Tom's view at 21:00"), TEXT("25 m out from the sitting room's window, the road's side"), [View, Plan, Window]
 {
  View(21, [Plan] { return Plan(37, 6.85, 0); }, Window, TEXT("FARM-LIGHTS: the house's window at 21:00, as in Tom's picture"), nullptr);
 });
 E.AddFreeform(Group, TEXT("House: the window close (21:00)"), TEXT("7 m out: the room behind, its blind, the rocking chair against the light"), [View, Plan, Window]
 {
  View(21, [Plan] { return Plan(19, 6.6, 0); }, Window, TEXT("FARM-LIGHTS: the window close"), nullptr);
 });
 E.AddFreeform(Group, TEXT("House: the window's light on the ground"), TEXT("21:00, 6 m off to the side, looking down at the ground under the window"), [View, Plan]
 {
  View(21, [Plan] { return Plan(17, 10.5, 0); }, [Plan] { return Plan(14.2, 6.85, 0); }, TEXT("FARM-LIGHTS: the window's light on the ground"), nullptr);
 });
 E.AddFreeform(Group, TEXT("House: inside the sitting room (21:00)"), TEXT("by the hall door, looking at the window"), [View, Plan, Window]
 {
  View(21, [Plan] { return Plan(7.4, 7.0, 0); }, Window, TEXT("FARM-LIGHTS: the sitting room lit"), nullptr);
 });
 E.AddFreeform(Group, TEXT("House: 23:30, the timer off"), TEXT("Tom's view again: the house dark, nobody lives there"), [View, Plan, Window]
 {
  View(23.5, [Plan] { return Plan(37, 6.85, 0); }, Window, TEXT("FARM-LIGHTS: the house at 23:30"), nullptr);
 });
 E.AddFreeform(Group, TEXT("House: a light where nobody lives (01:30)"), TEXT("70 m off facing it, the night's house_lit started; walk up and it goes out at 18 m"), [this, View, Plan, Window]
 {
  View(1.5, [Plan] { return Plan(82, 6.85, 0); }, Window, TEXT("FARM-LIGHTS: the night's light in the empty house"), [this]
  {
   FString Why;
   FS47FreeformSession* F = Session();
   const bool bOk = F && F->Happenings && F->Happenings->DevStart(TEXT("house_lit"), FString(), Why);
   if (!bOk) Tell(false, Why.IsEmpty() ? FString(TEXT("Freeform only")) : Why);
  });
 });
 E.AddFreeform(Group, TEXT("Farm lights: what each does now"), TEXT("as you are; to the log"), [Say] { Say(TEXT("FARM-LIGHTS: now")); });
}
