#include "S47DevFreeform.h"
#include "S47FabFactory.h"
#include "S47ArrayFence.h"
#include "S47Blockers.h"
#include "S47CalicheGround.h"
#include "S47DevEvents.h"
#include "S47FarmWorld.h"
#include "S47Look86.h"
#include "S47LampLift.h"
#include "S47Props.h"
#include "S47Truck.h"
#include "S47Main.h"
#include "S47TownRemodel.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "S47SaroClip.h"
#include "S47StationLook.h"
#include "S47StationExterior.h"
#include "S47StationGrime.h"
#include "S47StationShelves.h"
#include "S47StationWindow.h"
#include "S47CalicheLift.h"
#include "S47MidnightDressing.h"
#include "S47StationSeam.h"
#include "S47Station01Fix.h"
#include "S47Geo.h"
#include "S47StreetLamps.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47Three.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "S47World.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "HAL/IConsoleManager.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Looks, Log, All);

// F10, M6 (SARO-CLIP, DALE-WINDOW, FENCES-INVISIBLE, STREETLAMPS, 8 November): what goes into SARO's walls, measured from every place
// inside the buildings; what stops one where nothing is drawn, at SARO and on the road by the substation; how far each street lamp's
// foot stands from the ground; and the views before and after: Dale's window from both sides, the substation by day and night, the
// lamps by day and night. The measuring lines write their whole list to the log (LogS47Looks). Nothing here is saved.
// -S47DevSweep=/tmp/dir -S47DevSweepGroup="Looks (M6)" runs the group in turn, a picture after each line.
void FS47DevFreeform::AddLooks(FS47DevEvents& E)
{
 // LOOK86-20261117: the 1986 test look (S47Look86.h) on and off, in a group of its own so the Looks (M6) sweep never switches it
 E.AddFreeform(TEXT("Look 86"), TEXT("Look 86: on / off"), TEXT("the 1986 film look for testing (s47.Look86 0/1; .Grade .Film .Lens 0..1 in the console); nothing saved"), [this]
 {
  const bool bOn = FS47Look86::Toggle();
  Tell(true, bOn ? TEXT("Look 86 on: grade, film and lens over the game's picture.") : TEXT("Look 86 off: the picture as before."), 4);
 });
 // FAB-FACTORY-20261120: the FAB pack's props (S47FabFactory.h) or the old ones, at once at SARO and on the farm; the farm's solids follow
 // at the next area load. Nothing saved; s47.fab.Factory in the console does the same.
 E.AddFreeform(TEXT("FAB props"), TEXT("FAB factory props: on / off"), TEXT("SARO's diesel generator, drums and cable runs at the array, wall panels, drums in the garage, the farm's wheelbarrow, crate and drums, Caliche's bay, backs and roofs, or the old look (s47.fab.Factory 1/0); nothing saved"), [this]
 {
  const bool bOn = S47FabFactory::Toggle();
  Tell(true, bOn ? TEXT("FAB props on: the diesel generator, drums, cables, panels, pallet jack, wheelbarrow, crate and Caliche's dressing.") : S47FabFactory::PackPresent() ? TEXT("FAB props off: the old look.") : TEXT("FAB pack not here: the old look either way."), 4);
 });
 // GAS-EXPOSURE-20261123 (GAS-STATION-LIFT-01): the gas station's shop brought down by its own light (S47StationLook.h FExposure), on and
 // off in a group of its own; and the two framings of Tom's 1980s targets (town.json's gas-in-shop-night and gas-in-counter-night, 02:00)
 // before and after, in that order, so -S47DevSweep=<dir> -S47DevSweepGroup="Gas station shop (M6)" gives the pairs and ends on.
 E.AddFreeform(TEXT("Gas exposure"), TEXT("Gas station shop exposure: on / off"), TEXT("the shop's ceiling tubes, their glow and the cooler brought down, or as before (s47.look.GasExposure 1/0; .Lamps .Colour .Glow 0..1 in the console); nothing saved"), [this]
 {
  const bool bOn = FS47StationLook::ToggleExposure();
  Tell(true, bOn ? TEXT("Gas station shop: the tubes down, whiter, their glow and the cooler's softer.") : TEXT("Gas station shop: the light as before."), 4);
 });
 // GAS-COOL-20261123 (GAS-STATION-LIFT-02): the shop's cool tubes and its own photograph drawn at last (S47StationLook.h FCool), on and
 // off in a group of its own
 E.AddFreeform(TEXT("Gas cool"), TEXT("Gas station shop cool: on / off"), TEXT("the tubes cool white and the shop's own grade drawn (the sky kept), or exactly as d184 (s47.look.GasCool 1/0; .Light .Grade 0..1 in the console); nothing saved"), [this]
 {
  const bool bOn = FS47StationLook::ToggleCool();
  Tell(true, bOn ? TEXT("Gas station shop: cool white tubes, the shop's own photograph drawn (the star sky kept).") : TEXT("Gas station shop: the light and picture as d184."), 4);
 });
 // GAS-PHOTO-20261207 (LOOK-PLAN L-01 to L-09): the gas station and its shop toward a real 1986 night photograph, the master switch over
 // every part (the shop's tubes and fixtures, its surfaces, the canopy, the neon, the tubes' own flicker), and the forecourt's two alone
 E.AddFreeform(TEXT("Gas photo"), TEXT("Gas station photo look: on / off"), TEXT("the shop's tubes, fixtures, spill and cooler, its floor and wood, the canopy and the neon toward a 1986 night photograph, or exactly as d312 (s47.look.GasPhoto 1/0; each part's own s47.look.GasPhoto.<part> in the console); nothing saved"), [this]
 {
  const bool bOn = FS47StationLook::TogglePhoto();
  Tell(true, bOn ? TEXT("Gas station: the 1986 photo look on (shop lights, surfaces, canopy, neon).") : TEXT("Gas station: exactly as d312."), 4);
 });
 E.AddFreeform(TEXT("Gas canopy"), TEXT("Gas station canopy: on / off"), TEXT("the canopy's lamps warm white in pools with thinner haze, or the sodium wash as before (s47.look.GasPhoto.Canopy 1/0, under s47.look.GasPhoto); nothing saved"), [this]
 {
  const bool bOn = S47StationExterior::ToggleCanopy();
  Tell(true, bOn ? TEXT("Gas station canopy: warm white pools.") : TEXT("Gas station canopy: as before."), 4);
 });
 E.AddFreeform(TEXT("Gas neon"), TEXT("Gas station neon: on / off"), TEXT("the roadside sign's neon colouring its box, pole and ground, the DIESEL tube's flutter and the yellowed price board, or as before (s47.look.GasPhoto.Neon 1/0, under s47.look.GasPhoto); nothing saved"), [this]
 {
  const bool bOn = S47StationExterior::ToggleNeon();
  Tell(true, bOn ? TEXT("Gas station neon: lighting its sign and the ground.") : TEXT("Gas station neon: as before."), 4);
 });
 E.AddFreeform(TEXT("Gas grime"), TEXT("Gas station grime: on / off"), TEXT("wear and grime with a cause at the gas station: traffic lanes to the till and the cooler, the door's threshold, dust at the skirting and gondola feet, scuffed plinth, the vent's water stain, oil at the pumps and the hopper, tyre darkening (s47.look.GasPhoto.Grime 1/0, under s47.look.GasPhoto); nothing saved"), [this]
 {
  const bool bOn = S47StationGrime::Toggle();
  Tell(true, bOn ? TEXT("Gas station grime: worn lanes, dust, scuffs and stains.") : TEXT("Gas station grime: off, clean as before."), 4);
 });
 E.AddFreeform(TEXT("Gas shelves"), TEXT("Gas station shelves: on / off"), TEXT("the shop's shelves used: crooked price tags, packages knocked over or pulled askew in the gaps, overstock cartons on the gondola tops, or as before (s47.look.GasPhoto.Shelves 1/0, under s47.look.GasPhoto); nothing saved"), [this]
 {
  const bool bOn = S47StationShelves::Toggle();
  Tell(true, bOn ? TEXT("Gas station shelves: used, crooked tags and overstock.") : TEXT("Gas station shelves: as before."), 4);
 });
 E.AddFreeform(TEXT("Gas models"), TEXT("Gas station models: on / off"), TEXT("the modelled counter-top kit, counter, gondolas, cooler wall, ceiling fixtures and yard hopper, or the old cubes and the station's own faces (s47.look.GasModels 1/0, each object its own s47.look.GasModels.<Name>; the counter, gondolas, cooler and fixtures only on the stripped station, the night opened with the master on); nothing saved"), [this]
 {
  const bool bOn = S47CalicheLift::Toggle();
  Tell(true, bOn ? TEXT("Gas station models: the modelled objects where they are imported.") : TEXT("Gas station models: as d312."), 4);
 });
 // MODEL-LIFT wave 2 (8 Dec): the four new objects' own switches beside the master (each times s47.look.GasModels; live; nothing saved)
 {
  struct FGasModel { const TCHAR* Label; const TCHAR* Title; const TCHAR* Note; S47CalicheLift::EObject Object; const TCHAR* On; const TCHAR* Off; };
  static const FGasModel GasModels[] = {
   { TEXT("Gas models canopy"), TEXT("Gas station canopy model: on / off"), TEXT("the modelled canopy (deck, fascia and sign boxes, columns, fixtures, lenses on the canopy tubes' own glow), or the station's own canopy (s47.look.GasModels.Canopy 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::Canopy, TEXT("Gas station canopy: modelled."), TEXT("Gas station canopy: the station's own.") },
   { TEXT("Gas models doors"), TEXT("Gas station door models: on / off"), TEXT("the modelled front door and frame and the seven back-room doors (the blocks, hinges, prompts and brace unchanged), or the old door and the cube doors (s47.look.GasModels.Doors 1/0); nothing saved"),
     S47CalicheLift::EObject::Doors, TEXT("Gas station doors: modelled."), TEXT("Gas station doors: the old door and the cubes.") },
   { TEXT("Gas models goods"), TEXT("Gas station goods: on / off"), TEXT("the stocked sections' real counts as modelled units on the modelled caps and cooler shelf, the section cartons modelled, or the baked goods and today's packages (s47.look.GasModels.Goods 1/0; with .Gondola and .Cooler on); nothing saved"),
     S47CalicheLift::EObject::Goods, TEXT("Gas station goods: the counts as units on the shelves."), TEXT("Gas station goods: the baked goods as before.") },
   { TEXT("Gas models pumps"), TEXT("Gas station pump island: on / off"), TEXT("the modelled pump island, dispensers (the second DIESEL), hoses, nozzles and kit, or the station's own (s47.look.GasModels.Pumps 1/0; the REGULAR pump not beside Freeform's own); nothing saved"),
     S47CalicheLift::EObject::Pumps, TEXT("Gas station pumps: modelled."), TEXT("Gas station pumps: the station's own.") },
   // MODELS5 (wave 5, 8 Dec): every mode
   { TEXT("Gas models car lift"), TEXT("Gas station car lift: on / off"), TEXT("the service bay's modelled two-post lift (columns, carriages, rams, arms, overhead, power unit), on some nights and days with a car raised on it, or the station's own blue lift (s47.look.GasModels.CarLift 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::CarLift, TEXT("Gas station car lift: modelled."), TEXT("Gas station car lift: the station's own.") },
   { TEXT("Gas models soda machine"), TEXT("Gas station soda machine: on / off"), TEXT("the forecourt's modelled soda machine with its lit panel on the shop's power, or the station's own red box (s47.look.GasModels.SodaMachine 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::SodaMachine, TEXT("Gas station soda machine: modelled."), TEXT("Gas station soda machine: the station's own box.") },
   { TEXT("Gas models shop kit"), TEXT("Gas station extinguisher and bucket: on / off"), TEXT("the shop's modelled extinguisher on its bracket, FIRE EXTINGUISHER sign and mop bucket with wringer by the stair, or the station's own (s47.look.GasModels.ShopKit 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::ShopKit, TEXT("Gas station shop kit: modelled."), TEXT("Gas station shop kit: the station's own.") },
   { TEXT("Gas models ice box"), TEXT("Gas station ice box: on / off"), TEXT("an outdoor ice box on the shop's front wall by the night window, its doors opened with a use, or none as before (s47.look.GasModels.IceBox 1/0); nothing saved"),
     S47CalicheLift::EObject::IceBox, TEXT("Gas station ice box: standing by the night window."), TEXT("Gas station ice box: none, as before.") },
   { TEXT("Gas models bay kit"), TEXT("Gas station bay kit: on / off"), TEXT("the service bay's modelled drums, pump, caddy, tyre rack, balancer, jack stands, creeper and pegboard tools, with the EastWing bench, pegboards, tool chest, tyre stack, jack, compressor and hose reel, or the station's own bench, boards, chest, tyres and drum (s47.look.GasModels.BayKit 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::BayKit, TEXT("Gas station bay kit: modelled."), TEXT("Gas station bay kit: the station's own.") },
   // SIGNS-20261208 (wave 6, every mode)
   { TEXT("Gas models neon"), TEXT("Gas station neon signs: on / off"), TEXT("the 1980s neon signs in the window and over the cooler wall, the neon clock, the lit beer sign, the cigarette prices, the door's stickers (the window signs only with the shop front), or none as before (s47.look.GasModels.NeonSigns 1/0); nothing saved"),
     S47CalicheLift::EObject::NeonSigns, TEXT("Gas station neon signs: lit."), TEXT("Gas station neon signs: none, as before.") },
   { TEXT("Gas models shop front"), TEXT("Gas station shop front: on / off"), TEXT("the aluminium shop front with its painted transoms, the night window's pay sash, the folded gate and the door's transom and guard, or the station's own white frame (s47.look.GasModels.StoreFront 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::StoreFront, TEXT("Gas station shop front: modelled."), TEXT("Gas station shop front: the station's own frame.") },
   { TEXT("Gas models station signs"), TEXT("Gas station signs: on / off"), TEXT("the MESA pole sign with the day's prices and letter board and its flashing arrow, the name board with four gooseneck lamps, the bay's sign and the small signs, or the old GAS / DIESEL sign (s47.look.GasModels.StationSigns 1/0; on the stripped station only); nothing saved"),
     S47CalicheLift::EObject::StationSigns, TEXT("Gas station signs: the MESA pole sign and the name board."), TEXT("Gas station signs: the old GAS / DIESEL sign.") },
  };
  for (const FGasModel& G : GasModels)
   E.AddFreeform(G.Label, G.Title, G.Note, [this, &G]
   {
    const bool bOn = S47CalicheLift::ToggleObject(G.Object);
    Tell(true, bOn ? G.On : G.Off, 4);
   });
 }
 // BACKROOMS-3A (8 Dec): the Night Shift's back rooms and emergency lights (each times s47.look.GasModels; live; nothing saved)
 E.AddFreeform(TEXT("Gas models backrooms"), TEXT("Gas station back rooms: on / off"), TEXT("Night Shift: the back rooms' light as downward tube sources at the shop's density, the modelled tube fixtures, real shelving, extinguishers, cartons and the rest, the tiled walls and floors, the cleaner fridge, or d319's rooms (s47.look.GasModels.Backroom 1/0; s47.look.BackroomLumens trims the light); nothing saved"), [this]
 {
  const bool bOn = S47MidnightDressing::Toggle(S47MidnightDressing::EPart::Backroom);
  Tell(true, bOn ? TEXT("Gas station back rooms: dressed and lit as the shop.") : TEXT("Gas station back rooms: as d319."), 4);
 });
 E.AddFreeform(TEXT("Gas models emergency"), TEXT("Gas station emergency lights: on / off"), TEXT("Night Shift: the five battery emergency lights as wall units with heads, lenses, charge lamp and conduit, or the red cubes of d319 (s47.look.GasModels.Emergency 1/0; the same red cones at a power cut); nothing saved"), [this]
 {
  const bool bOn = S47MidnightDressing::Toggle(S47MidnightDressing::EPart::Emergency);
  Tell(true, bOn ? TEXT("Gas station emergency lights: wall units.") : TEXT("Gas station emergency lights: the red cubes as d319."), 4);
 });
 // MODELS5 (wave 5, 8 Dec): the staff room's lockers and clock, the closet's kit (every mode; each times s47.look.GasModels; live; nothing saved)
 {
  struct FDressModel { const TCHAR* Label; const TCHAR* Title; const TCHAR* Note; S47MidnightDressing::EPart Part; const TCHAR* On; const TCHAR* Off; };
  static const FDressModel DressModels[] = {
   { TEXT("Gas models lockers"), TEXT("Gas station lockers: on / off"), TEXT("the staff room's row of ten modelled steel lockers in green with the hero hide unit and the workshop's bank in blue, or the code-built lockers and the cube bank (s47.look.GasModels.Lockers 1/0); nothing saved"),
     S47MidnightDressing::EPart::Lockers, TEXT("Gas station lockers: modelled."), TEXT("Gas station lockers: as before.") },
   { TEXT("Gas models time clock"), TEXT("Gas station time clock: on / off"), TEXT("the staff room's modelled punch clock (hands on the game's time, the lever and card on a punch) and its card racks, or the code-built clock board (s47.look.GasModels.TimeClock 1/0); nothing saved"),
     S47MidnightDressing::EPart::TimeClock, TEXT("Gas station time clock: modelled."), TEXT("Gas station time clock: as before.") },
   { TEXT("Gas models janitor"), TEXT("Gas station janitor closet: on / off"), TEXT("the janitor closet's modelled floor sink, supply shelf and bottles, tool rack, mop, push broom and wet-floor sign, or the closet's cubes (s47.look.GasModels.Janitor 1/0); nothing saved"),
     S47MidnightDressing::EPart::Janitor, TEXT("Gas station janitor closet: modelled."), TEXT("Gas station janitor closet: as before.") },
  };
  for (const FDressModel& G : DressModels)
   E.AddFreeform(G.Label, G.Title, G.Note, [this, &G]
   {
    const bool bOn = S47MidnightDressing::Toggle(G.Part);
    Tell(true, bOn ? G.On : G.Off, 4);
   });
 }
 E.AddFreeform(TEXT("Gas window"), TEXT("Gas station night window: on / off"), TEXT("at night the shop's window and door glass faintly reflect the tubes and shelves over the dark forecourt, or plain dark glass as before (s47.look.GasPhoto.Window 1/0, under s47.look.GasPhoto; off by day and at a power cut); nothing saved"), [this]
 {
  const bool bOn = S47StationWindow::Toggle();
  Tell(true, bOn ? TEXT("Gas station window: reflects the room at night.") : TEXT("Gas station window: plain dark glass as before."), 4);
 });
 {
  // Each view three times: before both (d184's before), d184's after (the exposure only) and GAS-COOL's (the exposure and the cool), so
  // the sweep gives aisles 000-002 and counter 003-005 and ends on both on (the defaults). (LOOK-VOLUMES-20261123: the forecourt's
  // sphere reaches into the shop; it is off in the two d184 lines, on in the cool one, as the defaults are. FORECOURT-HANDOVER-20261123:
  // in the cool line the forecourt hands over to the shop's box, so the room is the shop's grade alone, as Tom's targets; each line says
  // what the engine weighs at the eye, PASS when that is as the switches say: in the cool line the shop's box 1 and the forecourt drawn
  // 0, in d184's two the forecourt not drawn. With GasCool 0 the shop's box has no body, so the forecourt would be whole in the room:
  // d184's lines keep it off.)
  static const TCHAR* const GasGroup = TEXT("Gas station shop (M6)");
  struct FGasView { const TCHAR* Label; const TCHAR* Note; double X, Z, Yaw, Pitch; double Exposure, Cool; };
  static const FGasView GasViews[] = {
   { TEXT("Gas shop, the aisles: before"), TEXT("02:00 inside the door, looking over the aisles to the back (Tom's target_room); s47.look.GasExposure 0, s47.look.GasCool 0, s47.look.PPForecourt 0"), 7982.3, 2067.3, 2.19, -0.12, 0, 0 },
   { TEXT("Gas shop, the aisles: after"), TEXT("the same, s47.look.GasExposure 1, s47.look.GasCool 0, s47.look.PPForecourt 0 (d184's after)"), 7982.3, 2067.3, 2.19, -0.12, 1, 0 },
   { TEXT("Gas shop, the aisles: cool"), TEXT("the same, s47.look.GasExposure 1, s47.look.GasCool 1, s47.look.PPForecourt 1: the defaults (GAS-STATION-LIFT-02), the forecourt handed over to the shop at the door, the shop's grade alone"), 7982.3, 2067.3, 2.19, -0.12, 1, 1 },
   { TEXT("Gas shop, the counter: before"), TEXT("02:00 behind the aisles, looking at the counter and the night window (Tom's target_counter); s47.look.GasExposure 0, s47.look.GasCool 0, s47.look.PPForecourt 0"), 7980.7, 2076.6, -0.32, -0.2, 0, 0 },
   { TEXT("Gas shop, the counter: after"), TEXT("the same, s47.look.GasExposure 1, s47.look.GasCool 0, s47.look.PPForecourt 0 (d184's after)"), 7980.7, 2076.6, -0.32, -0.2, 1, 0 },
   { TEXT("Gas shop, the counter: cool"), TEXT("the same, s47.look.GasExposure 1, s47.look.GasCool 1, s47.look.PPForecourt 1: the defaults (GAS-STATION-LIFT-02), the forecourt handed over to the shop at the door, the shop's grade alone"), 7980.7, 2076.6, -0.32, -0.2, 1, 1 },
  };
  for (const FGasView& V : GasViews)
   E.AddFreeform(GasGroup, V.Label, V.Note, [this, &V]
   {
    FS47StationLook::SetExposureMaster(V.Exposure);
    FS47StationLook::SetCoolMaster(V.Cool);
    FS47StationLook::SetForecourt(V.Cool > 0);
    FStage S; S.From = 2; S.To = 3.5; S.Area = TEXT("diner"); S.Yaw = V.Yaw; S.Pitch = V.Pitch;
    const FVector2D At(V.X, V.Z);
    S.Where = [At] { return At; };
    Go(S, [this, &V] { After(1.2, [this, &V]
    {
     // FORECOURT-HANDOVER-20261123: what the engine weighs at the eye (S47StationLook.h FHandOver)
     const FVector Eye = M->Player ? M->Player->EyeUE() : FVector::ZeroVector;
     const FS47StationLook::FHandOver H = FS47StationLook::HandOver(Eye);
     const bool bFore = FS47StationLook::ForecourtWanted();
     const bool bQuiet = H.ForecourtDrawn <= 1e-4;
     const bool bAsSaid = M->Player && H.Shop + H.ForecourtDrawn <= 1 + 1e-4
      && (V.Cool > 0 ? bFore && H.bShop && H.bForecourt && H.Shop >= .999 && bQuiet : !bFore && bQuiet);
     const FString Said = FString::Printf(TEXT("%s (s47.look.GasExposure %.0f, s47.look.GasCool %.0f, s47.look.PPForecourt %d): the shop's box %.2f, the forecourt %.2f times its look's %.2f, drawn %.2f%s"),
      V.Label, V.Exposure, V.Cool, bFore ? 1 : 0, H.Shop, H.Forecourt, H.Share, H.ForecourtDrawn,
      V.Cool <= 0 ? TEXT(" (the forecourt off, as d184)") : bQuiet ? TEXT(" (handed over: the shop's grade alone)") : TEXT(" (NOT handed over: the forecourt drawn over the shop's grade)"));
     UE_LOG(LogS47Looks, Display, TEXT("S47: M6 gas shop: %s%s"), *Said, bAsSaid ? TEXT("") : TEXT(" (NOT as the switches say)"));
     Tell(bAsSaid, Said, 8);
    }); });
   });
 }
 // LOOK-VOLUMES-20261123 (Tom 23 Nov: «ja»): the four post-process volumes UE 5.8 never drew (the forecourt's sphere, the cinema's,
 // the Feed & Seed's and the sheriff's exposure boxes), each the same view with its switch 0 (before: as it has been, never drawn) and
 // then 1 (after: drawn), so -S47DevSweep=<dir> -S47DevSweepGroup="Look volumes (M6)" gives the pairs 000-007 and ends with each on (the
 // defaults). Each line says what the engine finds there: the volume's body, the eye in it (UPostProcessComponent::EncompassesPoint),
 // the sky kept; PASS when that is as the switch says.
 {
  static const TCHAR* const LookGroup = TEXT("Look volumes (M6)");
  // Building: the town remodel's id (none: the forecourt); View: the picture tour's contract view to stand in (S47TownRemodel::TourViews)
  struct FLookView { const TCHAR* Label; const TCHAR* Note; const TCHAR* Cvar; const TCHAR* Building; const TCHAR* View; double Hour; int32 On; };
  static const FLookView LookViews[] = {
   { TEXT("Forecourt: before"), TEXT("02:00 on the road south-east of the gas station, looking at the canopy and the shop (as Tom's target_exterior); s47.look.PPForecourt 0: as before, never drawn"), TEXT("s47.look.PPForecourt"), nullptr, nullptr, 2, 0 },
   { TEXT("Forecourt: after"), TEXT("the same, s47.look.PPForecourt 1: the forecourt's warm 1980s grade drawn (24 m round the canopy, 8 m blend), the star sky kept"), TEXT("s47.look.PPForecourt"), nullptr, nullptr, 2, 1 },
   { TEXT("Cinema hall: before"), TEXT("21:00, the house open, from the hall's door (the contract's view hall-from-door); s47.look.PPCinema 0: as before, never drawn"), TEXT("s47.look.PPCinema"), TEXT("cinema"), TEXT("cinema-view-hall-from-door-day"), 21, 0 },
   { TEXT("Cinema hall: after"), TEXT("the same, s47.look.PPCinema 1: the hall's +0.3 EV drawn (a gamma after the tone pass: the mids up, black and white held), the sky kept"), TEXT("s47.look.PPCinema"), TEXT("cinema"), TEXT("cinema-view-hall-from-door-day"), 21, 1 },
   { TEXT("Feed & Seed: before"), TEXT("11:00, open, from the door to the counter (the contract's view counter-from-door); s47.look.PPFeed 0: as before, never drawn"), TEXT("s47.look.PPFeed"), TEXT("feed"), TEXT("feed-view-counter-from-door-day"), 11, 0 },
   { TEXT("Feed & Seed: after"), TEXT("the same, s47.look.PPFeed 1: the building's +0.3 EV drawn (a gamma after the tone pass), the sky through the windows kept"), TEXT("s47.look.PPFeed"), TEXT("feed"), TEXT("feed-view-counter-from-door-day"), 11, 1 },
   { TEXT("Sheriff's office: before"), TEXT("22:00 in the lobby (the contract's view sheriff-lobby); s47.look.PPSheriff 0: as before, never drawn"), TEXT("s47.look.PPSheriff"), TEXT("sheriff"), TEXT("sheriff-view-sheriff-lobby-day"), 22, 0 },
   { TEXT("Sheriff's office: after"), TEXT("the same, s47.look.PPSheriff 1: the building's -0.2 EV drawn (a gain after the tone pass: white and the mids down, black kept), the sky through the windows kept"), TEXT("s47.look.PPSheriff"), TEXT("sheriff"), TEXT("sheriff-view-sheriff-lobby-day"), 22, 1 },
  };
  for (const FLookView& V : LookViews)
   E.AddFreeform(LookGroup, V.Label, V.Note, [this, &V]
   {
    if (IConsoleVariable* Sw = IConsoleManager::Get().FindConsoleVariable(V.Cvar)) Sw->Set(V.On, ECVF_SetByConsole);
    // where to stand and what to look at (three-space, the diner's area: Caliche); the forecourt's from the road, the rooms' the contract's
    FVector Feet(8000, 0, 2040), Look(7988, 0, 2058);
    bool bFloor = false, bLookY = false;
    if (V.Building)
    {
     const TArray<S47TownRemodel::FTourView> Tour = S47TownRemodel::TourViews();
     const S47TownRemodel::FTourView* T = Tour.FindByPredicate([&V](const S47TownRemodel::FTourView& O) { return O.Name == V.View; });
     if (!T) { Tell(false, FString::Printf(TEXT("%s: the %s does not stand in this world (no view %s)"), V.Label, V.Building, V.View)); return; }
     Feet = T->Feet; Look = T->Look; bFloor = FMath::IsFinite(Feet.Y); bLookY = true;
    }
    FStage S; S.From = V.Hour; S.To = V.Hour + 1.5; S.Area = TEXT("diner");
    S.Where = [Feet] { return FVector2D(Feet.X, Feet.Z); };
    Go(S, [this, &V, Feet, Look, bFloor, bLookY]
    {
     if (!M->Player) { Tell(false, TEXT("no player")); return; }
     if (bFloor) { M->Player->FloorY = Feet.Y; M->Player->Place(Feet.X, Feet.Z, 0); }
     AimAt(bLookY ? Look : FVector(Look.X, M->Player->FloorY + M->Player->Eye + .6, Look.Z));
     After(1.2, [this, &V]
     {
      if (!M->Player) { Tell(false, TEXT("no player")); return; }
      const FVector Eye = M->Player->EyeUE();
      FString Said; bool bAsSaid = false;
      if (!V.Building)
      {
       const FS47StationLook::FVolumeState F = FS47StationLook::Forecourt(Eye);
       bAsSaid = F.bBuilt && (V.On ? F.bAlive && F.bBody && F.bEyeIn && F.SkyKeep >= 100 : !F.bBody);
       Said = FString::Printf(TEXT("%s (%s %d): the volume %s, %s; the sphere %s a body, the eye %s it (%.0f cm), SkyKeep %.0f"), V.Label, V.Cvar, V.On,
        F.bBuilt ? TEXT("built") : TEXT("NOT built"), F.bAlive ? TEXT("drawn") : TEXT("not drawn"), F.bBody ? TEXT("has") : TEXT("has no"), F.bEyeIn ? TEXT("in") : TEXT("not in"), F.Distance, F.SkyKeep);
      }
      else
      {
       Said = FString::Printf(TEXT("%s (%s %d): no exposure box"), V.Label, V.Cvar, V.On);
       for (const S47TownRemodel::FLookVolume& L : S47TownRemodel::LookVolumes(Eye))
        if (L.Building == V.Building)
        {
         bAsSaid = V.On ? L.bAlive && L.bBody && L.bEyeIn && L.SkyKeep >= 100 && !L.bBias : !L.bBody;
         Said = FString::Printf(TEXT("%s (%s %d): the box in %s %+.2f EV %s (gain %.3f, gamma %.3f); %s a body, the eye %s it (%.0f cm), SkyKeep %.0f"), V.Label, V.Cvar, V.On, *L.Room, L.Ev,
          L.bAlive ? TEXT("drawn") : TEXT("not drawn"), L.Gain, L.Gamma, L.bBody ? TEXT("has") : TEXT("has no"), L.bEyeIn ? TEXT("in") : TEXT("not in"), L.Distance, L.SkyKeep);
         if (L.bEyeIn || !V.On) break;
        }
      }
      UE_LOG(LogS47Looks, Display, TEXT("S47: M6 look volumes: %s%s"), *Said, bAsSaid ? TEXT("") : TEXT(" (NOT as the switch says)"));
      Tell(bAsSaid, Said, 10);
     });
    });
   });
 }
 // CALICHE-GROUND-20261112 (s47.town.GroundFeedSheriff): the Feed & Seed and the sheriff's substation at their footing, 11:00, from the
 // street, the front corner and the back corner, standing on the land (S47TownRemodel::GroundViews). The switch is read when a building
 // stands, so before and after are two runs: -ini:Engine:[ConsoleVariables]:s47.town.GroundFeedSheriff=0 (or =1) -S47DevSweep=<dir>
 // "-S47DevSweepGroup=Caliche ground (M6)" gives 000-005 for each. Each line says the land under the floor at the footprint's corners
 // and out from each exterior door (S47TownRemodel::GroundReport); PASS when no corner hangs more than the skirt's 2 m over the land
 // and no corner or door is under it.
 {
  static const TCHAR* const GroundGroup = TEXT("Caliche ground (M6)");
  struct FGroundView { const TCHAR* Label; const TCHAR* Building; const TCHAR* View; };
  static const FGroundView GroundViewList[] = {
   { TEXT("Feed & Seed ground: street"), TEXT("feed"), TEXT("feed-ground-street") },
   { TEXT("Feed & Seed ground: front corner"), TEXT("feed"), TEXT("feed-ground-front-corner") },
   { TEXT("Feed & Seed ground: back corner"), TEXT("feed"), TEXT("feed-ground-back-corner") },
   { TEXT("Sheriff ground: street"), TEXT("sheriff"), TEXT("sheriff-ground-street") },
   { TEXT("Sheriff ground: front corner"), TEXT("sheriff"), TEXT("sheriff-ground-front-corner") },
   { TEXT("Sheriff ground: back corner"), TEXT("sheriff"), TEXT("sheriff-ground-back-corner") },
  };
  for (const FGroundView& V : GroundViewList)
   E.AddFreeform(GroundGroup, V.Label, TEXT("11:00 at the footing, standing on the land; the land under the floor at the corners and doors to the log (s47.town.GroundFeedSheriff, read when the building stands)"), [this, &V]
   {
    const TArray<S47TownRemodel::FTourView> Views = S47TownRemodel::GroundViews(V.Building);
    const S47TownRemodel::FTourView* T = Views.FindByPredicate([&V](const S47TownRemodel::FTourView& O) { return O.Name == V.View; });
    if (!T) { Tell(false, FString::Printf(TEXT("%s: the %s does not stand in this world"), V.Label, V.Building)); return; }
    const FVector Feet = T->Feet, Look = T->Look;
    FStage S; S.From = T->Hour; S.To = T->Hour + 1.5; S.Area = TEXT("diner");
    S.Where = [Feet] { return FVector2D(Feet.X, Feet.Z); };
    Go(S, [this, &V, Look]
    {
     if (!M->Player) { Tell(false, TEXT("no player")); return; }
     AimAt(Look);
     After(1.2, [this, &V]
     {
      bool bOk = false;
      const FString Said = FString::Printf(TEXT("%s: %s"), V.Label, *S47TownRemodel::GroundReport(V.Building, bOk));
      UE_LOG(LogS47Looks, Display, TEXT("S47: M6 Caliche ground: %s%s"), *Said, bOk ? TEXT("") : TEXT(" (NOT seated)"));
      Tell(bOk, Said, 10);
     });
    });
   });
 }
 static const TCHAR* const Group = TEXT("Looks (M6)");
 const auto Log = [](const TArray<FString>& Lines) { for (const FString& L : Lines) UE_LOG(LogS47Looks, Display, TEXT("S47: M6 %s"), *L); };
 // Stand at a place given in the road's terms (as the relief probe's views are), at an hour, and look at another, Lift metres over the eye.
 const auto View = [this](const FString& Area, double Hour, const FVector2D& EyeRoad, const FVector& LookRoad, const FString& Say)
 {
  const FVector Eye = S47FarmWorld::RoadToArea(Area, FVector(EyeRoad.X, 0, EyeRoad.Y));
  const FVector Look = S47FarmWorld::RoadToArea(Area, FVector(LookRoad.X, 0, LookRoad.Z));
  FStage S; S.From = Hour; S.To = Hour + 1.5; S.Area = Area; S.Where = [Eye] { return FVector2D(Eye.X, Eye.Z); };
  Go(S, [this, Look, LookRoad, Say]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(FVector(Look.X, M->Player->FloorY + M->Player->Eye + LookRoad.Y, Look.Z));
   After(1.2, [this, Say] { Tell(true, Say, 8); });
  });
 };
 // SARO's own terms to the road's.
 const auto Saro = [](double X, double Z) { return FVector2D(X + 24, Z - 300); };
 const auto Saro3 = [](double X, double Lift, double Z) { return FVector(X + 24, Lift, Z - 300); };

 // ---- SARO-CLIP: from every room in turn, since a room's things are drawn only while one is near them ----
 E.AddFreeform(Group, TEXT("SARO: things in the walls"), TEXT("11:00, from each room of the station in turn: every drawn vertex further than 2 cm into a wall; the list goes to the log"), [this, Log]
 {
  struct FPlace { const TCHAR* Name; double X, Z; };
  static const FPlace Places[] = { { TEXT("control room"), 0, 0 }, { TEXT("corridor"), -3, 5.7 }, { TEXT("records"), -3, 8.7 }, { TEXT("office"), .5, 8.5 },
   { TEXT("photo lab"), 16, -2.5 }, { TEXT("wing lab"), 23, 0 }, { TEXT("wing storage"), 28.8, -2.5 }, { TEXT("wing calibration"), 28.8, 3 }, { TEXT("garage"), 35, 0 } };
  FStage S; S.From = 11; S.To = 12.5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(0, 0); };
  Go(S, [this, Log]
  {
   TSharedRef<TMap<FString, S47SaroClip::FHit>> All = MakeShared<TMap<FString, S47SaroClip::FHit>>();
   TSharedRef<TFunction<void(int32)>> Next = MakeShared<TFunction<void(int32)>>();
   // (critic round 4: every run wrote some 400 MB of vertices; now only on -S47SaroClipDump)
   const FString Dir = FParse::Param(FCommandLine::Get(), TEXT("S47SaroClipDump")) ? (SweepDir.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Looks") : SweepDir) / TEXT("saro-clip") : FString();
   *Next = [this, All, Next, Dir, Log](int32 I)
   {
    if (I >= int32(UE_ARRAY_COUNT(Places)))
    {
     TArray<S47SaroClip::FHit> Every; All->GenerateValueArray(Every);
     Every.Sort([](const S47SaroClip::FHit& A, const S47SaroClip::FHit& B) { return A.Depth > B.Depth; });
     // What is built into a wall by design is listed apart: the export's own walls, frames and sills (its unnamed batches), door and
     // window frames, trims, the room shells and partitions, the outside skin, floor grime that runs under a wall, weeds at its foot,
     // conduit through a partition, and REEL047's fire drawer, which stands in the wall until it is pulled out (archive047.ts).
     static const TCHAR* const BuiltIn[] = { TEXT("Frame"), TEXT("frame"), TEXT("Bead"), TEXT("Trim"), TEXT("Door"), TEXT("authoredRoom"), TEXT("Overlay"),
      // SARO's own architectural shells, window wells and exterior arch from S47Lived.cpp and S47SaroV2.cpp
      TEXT("LivedSaroExterior"), TEXT("LivedSaroShell"), TEXT("saro:v2:exteriorArch"), TEXT("saro:v2:controlShell"),
      TEXT("rampEntrance"), TEXT("AccessDressing"), TEXT("weeds"), TEXT("Conduit"), TEXT("Reel047"), TEXT("partition"), TEXT("Skirting"),
      // the photo lab's service entry at the floor and its safelight, recessed in the north wall (S47PhotoLabDetail)
      TEXT("UtilityDetail"), TEXT("SafelightHousing") };
     const auto IsBuiltIn = [](const FString& Thing)
     {
      for (const TCHAR* Word : BuiltIn) if (Thing.Contains(Word, ESearchCase::CaseSensitive)) return true;
      int32 At = Thing.Find(TEXT("[N")); // an unnamed node of the export: [N123]
      return At >= 0 && At + 2 < Thing.Len() && FChar::IsDigit(Thing[At + 2]);
     };
     // LOOKS-M6-20261125: known, with the reason, and only while the thing was read by its bounding box alone (the package: no CPU data);
     // read vertex by vertex (the editor) it is measured as anything else.
     struct FKnownClip { const TCHAR* Word; const TCHAR* Why; };
     static const FKnownClip KnownRough[] = {
      // the garage's three drums (S47FabFactory Garage: x 38.0 z 4.86 yaw 70, x 37.98 z 4.16 yaw 200, x 36.72 z -4.88 yaw 15): a turned
      // box's corner reaches up to 0.41 r past a round drum; the corners met put r at 0.33 m, so the drums stand 20 to 40 mm off the walls
      { TEXT("SM_Barrel_02"), TEXT("a round drum measured by its turned bounding box: the box's corner, not the drum, is in the wall (the drum stands 20-40 mm clear)") } };
     const auto KnownOf = [](const S47SaroClip::FHit& H) -> const TCHAR*
     {
      if (H.bExact) return nullptr;
      for (const FKnownClip& K : KnownRough) if (H.Thing.Contains(K.Word, ESearchCase::CaseSensitive)) return K.Why;
      return nullptr;
     };
     TArray<S47SaroClip::FHit> Hits, Built, Known;
     for (const auto& H : Every) (IsBuiltIn(H.Thing) ? Built : KnownOf(H) ? Known : Hits).Add(H);
     TArray<FString> Lines; Lines.Add(FString::Printf(TEXT("SARO walls, all rooms: %d things into a wall deeper than 20 mm (and %d parts built into walls by design, %d known, listed after)"), Hits.Num(), Built.Num(), Known.Num()));
     for (const auto& H : Hits) Lines.Add(FString::Printf(TEXT("  %.0f mm into %s: %s, %d vertices at x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f"), H.Depth * 1000, *H.Wall, *H.Thing, H.Count,
      H.Where.Min.X, H.Where.Max.X, H.Where.Min.Y, H.Where.Max.Y, H.Where.Min.Z, H.Where.Max.Z));
     for (const auto& H : Built) Lines.Add(FString::Printf(TEXT("  built in: %.0f mm into %s: %s"), H.Depth * 1000, *H.Wall, *H.Thing));
     for (const auto& H : Known) Lines.Add(FString::Printf(TEXT("  known: %.0f mm into %s: %s: %s"), H.Depth * 1000, *H.Wall, *H.Thing, KnownOf(H)));
     Log(Lines);
     FString Worst; for (int32 K = 0; K < FMath::Min(3, Hits.Num()); ++K) Worst += FString::Printf(TEXT("; %.0f mm %s in %s"), Hits[K].Depth * 1000, *Hits[K].Thing.Left(60), *Hits[K].Wall);
     Tell(Hits.IsEmpty(), FString::Printf(TEXT("%d things go into SARO's walls (the log has each)%s"), Hits.Num(), *Worst), 12);
     return;
    }
    M->Player->Place(Places[I].X, Places[I].Z, 0);
    After(.8, [this, All, Next, Dir, Log, I]
    {
     TArray<FString> Lines; Lines.Add(FString::Printf(TEXT("from the %s:"), Places[I].Name));
     for (const auto& H : S47SaroClip::Run(M->Web->GetWorld(), .02, Lines, Dir / FString::FromInt(I)))
     {
      const FString Key = H.Thing + TEXT("|") + H.Wall;
      if (S47SaroClip::FHit* Kept = All->Find(Key)) { if (H.Depth > Kept->Depth) *Kept = H; }
      else All->Add(Key, H);
     }
     Log(Lines);
     (*Next)(I + 1);
    });
   };
   (*Next)(0);
  });
 });

 // ---- FENCES-INVISIBLE: at SARO, and on the road by the substation (Caliche, the motel and the farm are the same walk) ----
 const auto Blockers = [this, Log](const FString& Area, const FVector2D& At, const FString& Where)
 {
  FStage S; S.From = 11; S.To = 12.5; S.Area = Area; S.Where = [At] { return At; };
  Go(S, [this, Log, Where]
  {
   After(1.0, [this, Log, Where]
   {
    TArray<FString> Lines;
    const TArray<S47Blockers::FBlocker> Found = S47Blockers::Run(M, .35, Lines);
    Log(Lines);
    FString First; for (int32 K = 0; K < FMath::Min(3, Found.Num()); ++K) First += FString::Printf(TEXT("; %s %s"), *Found[K].Kind, *Found[K].Id.Left(70));
    Tell(Found.IsEmpty(), FString::Printf(TEXT("%s: %d blockers with nothing drawn by them (the log has each)%s"), *Where, Found.Num(), *First), 12);
   });
  });
 };
 E.AddFreeform(Group, TEXT("Invisible blockers at SARO"), TEXT("11:00 in SARO's yard: every walk collider, drive obstacle and kept-out box here whose edge has nothing drawn by it"), [Blockers]
 { Blockers(TEXT("saro"), FVector2D(10, 14), TEXT("SARO")); });
 E.AddFreeform(Group, TEXT("Invisible blockers on Main Street"), TEXT("11:00 on Main Street: the same for Caliche, measured where it is drawn"), [Blockers]
 { Blockers(TEXT("diner"), FVector2D(8000 - 2, 2140), TEXT("Main Street")); });
 E.AddFreeform(Group, TEXT("Invisible blockers on the road"), TEXT("11:00 by the substation: the same for the road's walk, which holds Caliche, the motel, the substation and the farm"), [Blockers]
 { Blockers(TEXT("diner"), FVector2D(7896, 520), TEXT("the road")); });
 E.AddFreeform(Group, TEXT("Invisible blockers at the motel"), TEXT("11:00 at the motel in SARO: every walk collider, drive obstacle and kept-out box here whose edge has nothing drawn by it"), [Blockers]
 { Blockers(TEXT("saro"), FVector2D(-40.6, 675.0), TEXT("the motel")); });
 E.AddFreeform(Group, TEXT("Invisible blockers in the array field"), TEXT("11:00 out in the array field: the same past z -200 out to the perimeter"), [Blockers]
 { Blockers(TEXT("saro"), FVector2D(0.0, -290.0), TEXT("the array field")); });

 // ---- STREETLAMPS: each lamp's foot against the ground under it, where the lamps are drawn ----
 const auto Feet = [this, Log](const FString& Area, const FVector2D& At)
 {
  FStage S; S.From = 11; S.To = 12.5; S.Area = Area; S.Where = [At] { return At; };
  Go(S, [this, Log]
  {
   After(.8, [this, Log]
   {
    TArray<FString> Lines;
    const int32 Bad = S47StreetLamps::MeasureFeet(M->Web, Lines);
    Log(Lines);
    Tell(Bad == 0 && Lines.Num() > 1, Lines.Num() ? Lines[0] : FString(TEXT("no street lamps")), 12);
   });
  });
 };
 E.AddFreeform(Group, TEXT("Highway lamps: feet on the ground"), TEXT("11:00 on the highway by SARO: each lamp's foot measured against what is under it"), [Feet]
 { Feet(TEXT("saro"), FVector2D(-14, 36)); });
 E.AddFreeform(Group, TEXT("Caliche's lamps: feet on the ground"), TEXT("11:00 on Main Street: each lamp's foot measured against its footing and the sidewalk"), [Feet]
 { Feet(TEXT("diner"), FVector2D(8000 - 2, 2140)); });

 // ---- STREETLAMP-GLOW: each lamp's spot in its head under the bowl, and its bowl and halo lit exactly with it ----
 const auto Glow = [this, Log](const FString& Area, const FVector2D& At, double Hour, bool bNight)
 {
  FStage S; S.From = Hour; S.To = Hour + 1.5; S.Area = Area; S.Where = [At] { return At; };
  Go(S, [this, Log, bNight]
  {
   After(1.0, [this, Log, bNight]
   {
    TArray<FString> Lines; int32 Lit = 0;
    const int32 Bad = S47StreetLamps::MeasureGlow(M->Web, Lines, Lit);
    Log(Lines);
    Tell(Bad == 0 && Lines.Num() > 1 && (bNight ? Lit > 0 : Lit == 0), Lines.Num() ? Lines[0] : FString(TEXT("no street lamps")), 12);
   });
  });
 };
 E.AddFreeform(Group, TEXT("Highway lamps: glow at night"), TEXT("22:00 on the highway by SARO: each lamp's spot in its head, its bowl and halo lit with it (the log has each)"), [Glow]
 { Glow(TEXT("saro"), FVector2D(-14, 36), 22, true); });
 E.AddFreeform(Group, TEXT("Highway lamps: dark by day"), TEXT("11:00 on the highway by SARO: no bowl or halo lit"), [Glow]
 { Glow(TEXT("saro"), FVector2D(-14, 36), 11, false); });
 E.AddFreeform(Group, TEXT("Caliche's lamps: glow at night"), TEXT("22:00 on Main Street: the same for Caliche's seven"), [Glow]
 { Glow(TEXT("diner"), FVector2D(8000 - 2, 2140), 22, true); });

 // ---- the views ----
 E.AddFreeform(Group, TEXT("Dale's window from outside, day"), TEXT("11:00 south of the annex, looking at the office's window"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(.4, 17), Saro3(.4, .55, 10.8), TEXT("Dale's window from the yard: glass, frame and sill, the blind and the room behind it")); });
 E.AddFreeform(Group, TEXT("Dale's window from inside"), TEXT("11:00 in the office, looking out of the window"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(1.0, 8.0), Saro3(.4, .1, 10.8), TEXT("Dale's window from the office: the same opening, the yard outside")); });
 E.AddFreeform(Group, TEXT("The records room"), TEXT("11:00 in the records room, looking at its south wall: what the walk colliders there stand for"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-3.0, 7.4), Saro3(-3.6, -.6, 10.2), TEXT("The records room: shelves and boxes against the south wall")); });
 E.AddFreeform(Group, TEXT("The substation by day"), TEXT("11:00 at the gate, looking in"), [View]
 { View(TEXT("diner"), 11, FVector2D(-104, 516), FVector(-110, -.4, 537), TEXT("The substation: fence and its wire, transformers on their pads, insulators, signs, gravel")); });
 E.AddFreeform(Group, TEXT("The substation from the east"), TEXT("11:00 east of the fence"), [View]
 { View(TEXT("diner"), 11, FVector2D(-94, 540), FVector(-110, -.4, 537), TEXT("The substation from the side: the yard's walk edge should be the fence")); });
 E.AddFreeform(Group, TEXT("Highway lamps by day"), TEXT("11:00 on the highway west of SARO"), [View]
 { View(TEXT("saro"), 11, FVector2D(11, -254), FVector(5.5, 4.5, -264), TEXT("A highway lamp: pole, arm and cobra head")); });
 E.AddFreeform(Group, TEXT("A lamp's foot"), TEXT("11:00 close to a highway lamp's foot"), [View]
 { View(TEXT("saro"), 11, FVector2D(8.5, -261), FVector(5.5, -1.6, -264), TEXT("A highway lamp's foot on its concrete, on the ground")); });
 E.AddFreeform(Group, TEXT("Caliche's lamps by day"), TEXT("11:00 on Main Street"), [View]
 { View(TEXT("diner"), 11, FVector2D(3, 2138), FVector(-6, 4.5, 2150), TEXT("Main Street's lamps by day")); });
 E.AddFreeform(Group, TEXT("Dale's window from outside, night"), TEXT("22:00 south of the annex"), [View, Saro, Saro3]
 { View(TEXT("saro"), 22, Saro(.4, 17), Saro3(.4, .55, 10.8), TEXT("Dale's window at night from the yard")); });
 E.AddFreeform(Group, TEXT("The substation at night"), TEXT("22:00 at the gate"), [View]
 { View(TEXT("diner"), 22, FVector2D(-104, 516), FVector(-110, -.4, 537), TEXT("The substation at night")); });
 E.AddFreeform(Group, TEXT("Highway lamps at night"), TEXT("22:00 on the highway west of SARO"), [View]
 { View(TEXT("saro"), 22, FVector2D(11, -254), FVector(5.5, 4.5, -264), TEXT("Highway lamps at night: sodium yellow, a warm cone on the road")); });
 E.AddFreeform(Group, TEXT("SARO's yard lamps at night"), TEXT("22:00 in the service yard"), [View]
 { View(TEXT("saro"), 22, FVector2D(41, -291), FVector(35.25, 2.2, -298.4), TEXT("The service yard's lamps at night")); });
 // ---- ARRAY-LAMPS: the field's eleven posts are cobra heads now; the one by S-02 from the spine, and every one measured ----
 E.AddFreeform(Group, TEXT("Array field lamps at night"), TEXT("22:00 on the spine by S-02, looking at its lamp: no old post or glow left, each lamp's head, lens, halo and spot in the head (the log has each)"), [this, Log, Saro, Saro3]
 {
  const FVector2D EyeRoad = Saro(-1.5, -36);
  const FVector Eye = S47FarmWorld::RoadToArea(TEXT("saro"), FVector(EyeRoad.X, 0, EyeRoad.Y));
  const FVector LookRoad = Saro3(-11.1, 2.5, -44);
  const FVector Look = S47FarmWorld::RoadToArea(TEXT("saro"), FVector(LookRoad.X, 0, LookRoad.Z));
  FStage S; S.From = 22; S.To = 23.5; S.Area = TEXT("saro"); S.Where = [Eye] { return FVector2D(Eye.X, Eye.Z); };
  Go(S, [this, Log, Look, LookRoad]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(FVector(Look.X, M->Player->FloorY + M->Player->Eye + LookRoad.Y, Look.Z));
   After(1.2, [this, Log]
   {
    TArray<FString> Lines; int32 Lit = 0;
    const int32 Bad = S47StreetLamps::MeasureField(M->Web, Lines);
    const FString Field = Lines.Num() ? Lines[0] : FString(TEXT("no field lamps"));
    const int32 Glow = S47StreetLamps::MeasureGlow(M->Web, Lines, Lit);
    Log(Lines);
    Tell(Bad == 0 && Glow == 0 && Lit > 0, FString::Printf(TEXT("%s; %d street lamps lit here, %d glow wrong (the log has each)"), *Field, Lit, Glow), 12);
   });
  });
 });
 E.AddFreeform(Group, TEXT("Caliche's lamps at night"), TEXT("22:00 on Main Street"), [View]
 { View(TEXT("diner"), 22, FVector2D(3, 2138), FVector(-6, 4.5, 2150), TEXT("Main Street's lamps at night")); });
 // ---- D45-20261110 (D45-14): the array's wired fence (S47ArrayFence), measured from the yard by the walk gate, and seen by day and night ----
 E.AddFreeform(Group, TEXT("Array fence: as built"), TEXT("11:00 in the yard by the array gate: the old planes and posts gone, the panels per run, each foot on the ground, the gate leaf on its hinge (the log has each)"), [this, Log, Saro, Saro3]
 {
  const FVector2D EyeRoad = Saro(-4, -15.5);
  const FVector Eye = S47FarmWorld::RoadToArea(TEXT("saro"), FVector(EyeRoad.X, 0, EyeRoad.Y));
  const FVector LookRoad = Saro3(-1, .2, -20);
  const FVector Look = S47FarmWorld::RoadToArea(TEXT("saro"), FVector(LookRoad.X, 0, LookRoad.Z));
  FStage S; S.From = 11; S.To = 12.5; S.Area = TEXT("saro"); S.Where = [Eye] { return FVector2D(Eye.X, Eye.Z); };
  Go(S, [this, Log, Look, LookRoad]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(FVector(Look.X, M->Player->FloorY + M->Player->Eye + LookRoad.Y, Look.Z));
   After(1.2, [this, Log]
   {
    TArray<FString> Lines;
    const int32 Bad = S47ArrayFence::Audit(M->Web, Lines);
    Log(Lines);
    Tell(Bad == 0 && Lines.Num() > 1, Lines.Num() ? Lines[0] : FString(TEXT("no array fence")), 12);
   });
  });
 });
 E.AddFreeform(Group, TEXT("Array fence by day"), TEXT("11:00 in the yard west of the array gate, looking along the fence"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-9, -14), Saro3(-1.5, .4, -20), TEXT("The array fence: wired panels on posts, barbed strands on the arms, the gate leaf, on the ground")); });
 E.AddFreeform(Group, TEXT("Array fence at night"), TEXT("22:00 in the yard west of the array gate"), [View, Saro, Saro3]
 { View(TEXT("saro"), 22, Saro(-9, -14), Saro3(-1.5, .4, -20), TEXT("The array fence at night: lit by the yard's lamps and the moon, not glowing")); });

 // ---- M6 part 2 (9 November): the motel, the farm's and the motel's lamps, Caliche's glows and its buildings' feet ----
 // The motel stands in SARO's terms (S47Geo::MOTEL_AT, the court group at x -2.5, z 650): the reception x -48.1..-43.7, z 672.3..677.5,
 // its door at x -43.7, z 674.1; the television at (-47.77, floor + 1.5, 676.85), turned to the counter and the door.
 E.AddFreeform(Group, TEXT("Motel office from the door"), TEXT("11:00 in the motel office's doorway, looking in"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-43.9, 674.1), Saro3(-48.0, -.15, 675.6), TEXT("The motel office from the door: walls, counter, shelves and the television")); });
 E.AddFreeform(Group, TEXT("Motel office, south wall"), TEXT("11:00 inside the office, looking at its south wall and window"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-45.6, 676.6), Saro3(-45.0, -.2, 672.3), TEXT("The office's south wall from inside: the right side of every face")); });
 E.AddFreeform(Group, TEXT("Motel office from outside"), TEXT("11:00 on the walk south-east of the office"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-40.6, 671.6), Saro3(-43.8, -.25, 674.4), TEXT("The office from the walk: the window and the door in their wall")); });
 // MOTEL-REAL: what the office's front is made of, ray by ray from the walk: mesh, material, where each ray stops and which side
 // of the face it meets (the window reads as a box standing out of the wall). The list goes to the log.
 E.AddFreeform(Group, TEXT("Motel office window: what is drawn"), TEXT("11:00 on the walk: a fan of rays over the office's window and door; the list goes to the log"), [this, Log]
 {
  FStage S; S.From = 11; S.To = 12.5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(-40.6, 671.6); };
  Go(S, [this, Log]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(FVector(-43.8, M->Player->FloorY + M->Player->Eye - .25, 674.4));
   After(1.0, [this, Log]
   {
    AS47Walker* P = M->Player; UWorld* World = M->Web->GetWorld();
    TArray<FString> Lines; TMap<FString, int32> Seen;
    for (int32 Y = -6; Y <= 6; ++Y) for (int32 Pi = -2; Pi <= 2; ++Pi)
    {
     const double Yaw = P->Yaw + Y * FMath::DegreesToRadians(5.), Pitch = P->Pitch + Pi * FMath::DegreesToRadians(5.);
     const FVector Fwd(-FMath::Sin(Yaw) * FMath::Cos(Pitch), FMath::Sin(Pitch), -FMath::Cos(Yaw) * FMath::Cos(Pitch));
     const FVector Start = P->EyeUE(), End = Start + S47Three::DirToUE(Fwd) * 2500;
     FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47LooksMotelRay), true, P); Q.bReturnFaceIndex = true;
     if (!World->LineTraceSingleByChannel(H, Start, End, ECC_Visibility, Q)) continue;
     UStaticMeshComponent* C = Cast<UStaticMeshComponent>(H.GetComponent()); int32 Section = INDEX_NONE;
     UMaterialInterface* Mat = C ? C->GetMaterialFromCollisionFaceIndex(H.FaceIndex, Section) : nullptr;
     const FS47WebNode* N = M->Web->Node(M->Web->NodeOf(H.GetComponent()));
     const FVector At = S47Three::ToThree(H.ImpactPoint);
     const double Dot = FVector::DotProduct(H.ImpactNormal, (End - Start).GetSafeNormal());
     const FString Key = FString::Printf(TEXT("%s | %s | %s"), N ? *N->Name : *GetNameSafe(H.GetComponent()), C && C->GetStaticMesh() ? *C->GetStaticMesh()->GetName() : TEXT("-"), *GetNameSafe(Mat));
     ++Seen.FindOrAdd(Key);
     Lines.Add(FString::Printf(TEXT("  ray yaw %+d pitch %+d: %s at x %.3f y %.3f z %.3f, %.2f m, %s face (normal.ray %+.2f), %s"), Y * 5, Pi * 5, *Key, At.X, At.Y, At.Z, H.Distance / 100,
      Dot > 0 ? TEXT("BACK") : TEXT("front"), Dot, Mat && Mat->IsTwoSided() ? TEXT("two-sided") : TEXT("one-sided")));
    }
    TArray<FString> Head; Head.Add(FString::Printf(TEXT("Motel office front: %d rays, %d things met:"), Lines.Num(), Seen.Num()));
    for (const auto& K : Seen) Head.Add(FString::Printf(TEXT("  %d x %s"), K.Value, *K.Key));
    Head.Append(Lines); Log(Head);
    Tell(true, Head[0], 10);
   });
  });
 });
 // MOTEL-FACADE-20261109: the office has one front, V2's: the export's wear layer (node 769, g529) no longer meets a ray on the office's
 // front (x -43.6 and out, z 672.0..677.8). The same fan of rays as above; PASS when none of them stops on it there.
 E.AddFreeform(Group, TEXT("Motel office: one front"), TEXT("11:00 on the walk: the fan of rays over the office's front; none may stop on the export's wear layer there"), [this, Log]
 {
  FStage S; S.From = 11; S.To = 12.5; S.Area = TEXT("saro"); S.Where = [] { return FVector2D(-40.6, 671.6); };
  Go(S, [this, Log]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(FVector(-43.8, M->Player->FloorY + M->Player->Eye - .25, 674.4));
   After(1.0, [this, Log]
   {
    AS47Walker* P = M->Player; UWorld* World = M->Web->GetWorld();
    int32 Rays = 0, Wear = 0, Office = 0, Ground = 0; FString First;
    for (int32 Y = -6; Y <= 6; ++Y) for (int32 Pi = -2; Pi <= 2; ++Pi)
    {
     const double Yaw = P->Yaw + Y * FMath::DegreesToRadians(5.), Pitch = P->Pitch + Pi * FMath::DegreesToRadians(5.);
     const FVector Fwd(-FMath::Sin(Yaw) * FMath::Cos(Pitch), FMath::Sin(Pitch), -FMath::Cos(Yaw) * FMath::Cos(Pitch));
     const FVector Start = P->EyeUE(), End = Start + S47Three::DirToUE(Fwd) * 2500;
     FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47LooksMotelFront), true, P);
     if (!World->LineTraceSingleByChannel(H, Start, End, ECC_Visibility, Q)) continue;
     ++Rays;
     const FVector At = S47Three::ToThree(H.ImpactPoint);
     if (At.X < -43.6 || At.Z < 672.0 || At.Z > 677.8) continue;
     ++Office;
     // A front stands: the layer's flat band of dust on the walk at the wall's foot (g529, 1.5 cm over the ground, layer x -41.0 to
     // -40.5, z 24.8 to 27.8: the sweep of 9 November met it once, at y -2.084, 30 cm out from the wall) is ground, not a second front.
     if (M->Web->NodeOf(H.GetComponent()) == 769)
     {
      if (FMath::Abs(H.ImpactNormal.Z) > .7) { ++Ground; continue; }
      ++Wear; if (First.IsEmpty()) First = FString::Printf(TEXT(" (first at x %.3f y %.3f z %.3f)"), At.X, At.Y, At.Z);
     }
    }
    // what the layer draws: 648 triangles as the trim has it, 596 with the old office front cut out (S47MotelV2 CutOut; without the
    // trim's CPU data it stays 648 and the layer is only set back 3 cm)
    const FS47WebNode* Layer = M->Web->Node(769);
    const UStaticMeshComponent* LayerMesh = Layer ? Cast<UStaticMeshComponent>(Layer->Comp.Get()) : nullptr;
    const UStaticMesh* Drawn = LayerMesh ? LayerMesh->GetStaticMesh() : nullptr;
    const int32 Drawing = Drawn && Drawn->GetRenderData() && Drawn->GetNumLODs() > 0 ? Drawn->GetNumTriangles(0) : -1;
    TArray<FString> Lines; Lines.Add(FString::Printf(TEXT("Motel office front: %d rays hit, %d on the office's front, %d of them on a standing face of the export's wear layer (node 769)%s, %d on its dust on the walk; the layer draws %d triangles (%s)"), Rays, Office, Wear, *First, Ground,
     Drawing, Drawing == 596 ? TEXT("the old front cut out") : Drawing == 648 ? TEXT("not cut: no CPU data on the trim? run Tools/streetlamps/prepare_motel_cpu.py") : TEXT("unexpected")));
    Log(Lines);
    Tell(Wear == 0 && Office > 0, Lines[0], 10);
   });
  });
 });
 E.AddFreeform(Group, TEXT("Motel office window, close"), TEXT("11:00 on the walk by the office, looking along its front at the window"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-41.4, 673.2), Saro3(-43.5, -.1, 676.2), TEXT("The office's window from the walk: frame and sill in V2's wall, one face behind them")); });
 E.AddFreeform(Group, TEXT("Invisible blockers at the farm"), TEXT("11:00 at the farm's turn-off: the same for the farm's yard, barn and road (the road's walk)"), [Blockers]
 { Blockers(TEXT("diner"), FVector2D(8000 + 26, 181), TEXT("the farm")); });
 E.AddFreeform(Group, TEXT("Motel television at night"), TEXT("23:00 in front of the office's television"), [View, Saro, Saro3]
 { View(TEXT("saro"), 23, Saro(-46.3, 675.6), Saro3(-47.77, .05, 676.85), TEXT("The office television at night: what is on the screen")); });
 E.AddFreeform(Group, TEXT("Motel lot lamps by day"), TEXT("11:00 in the motel's lot"), [View, Saro, Saro3]
 { View(TEXT("saro"), 11, Saro(-38.5, 662), Saro3(-32.05, 3.2, 668), TEXT("The motel's lot lamp: pole, arm and head")); });
 E.AddFreeform(Group, TEXT("Motel lot lamps at night"), TEXT("22:00 in the motel's lot"), [View, Saro, Saro3]
 { View(TEXT("saro"), 22, Saro(-38.5, 662), Saro3(-32.05, 3.2, 668), TEXT("The motel's lot lamps at night")); });
 E.AddFreeform(Group, TEXT("Farm lamp by day"), TEXT("11:00 at the farm's turn-off from the highway (SARO's terms, where the farm is drawn)"), [View]
 { View(TEXT("saro"), 11, FVector2D(26, 181), FVector(15, 4.5, 190), TEXT("The lamp on the pole at the farm's turn-off")); });
 E.AddFreeform(Group, TEXT("Farm lamp at night"), TEXT("22:00 at the farm's turn-off"), [View]
 { View(TEXT("saro"), 22, FVector2D(26, 181), FVector(15, 4.5, 190), TEXT("The farm's turn-off lamp at night")); });
 E.AddFreeform(Group, TEXT("Substation track lamp by day"), TEXT("11:00 where the service track leaves the highway"), [View]
 { View(TEXT("diner"), 11, FVector2D(-1, 503), FVector(-10, 4.5, 512), TEXT("The lamp where the substation's track leaves the highway")); });
 E.AddFreeform(Group, TEXT("SARO's yard lamps by day"), TEXT("11:00 in the service yard"), [View]
 { View(TEXT("saro"), 11, FVector2D(41, -291), FVector(35.25, 2.2, -298.4), TEXT("The service yard's lamps by day")); });
 E.AddFreeform(Group, TEXT("A Caliche lamp close, night"), TEXT("22:00 under a lamp on Main Street"), [View]
 { View(TEXT("diner"), 22, FVector2D(1.5, 2143), FVector(-5.2, 5.5, 2150), TEXT("One of Caliche's lamps close at night: a small glow at the bowl, a pool on the ground")); });
 E.AddFreeform(Group, TEXT("Caliche from the highway, day"), TEXT("11:00 on the highway south of Caliche"), [View]
 { View(TEXT("diner"), 11, FVector2D(4, 2005), FVector(-4, 6, 2120), TEXT("Main Street's lamps from the south by day: no glows")); });
 // ---- WORLD-01 / SURVEY-01: STATION 01 and the route there, for a picture (road terms; the station's are turned a quarter round) ----
 static const TCHAR* const StationGroup = TEXT("Station 01 (WORLD-01)");
 E.AddFreeform(StationGroup, TEXT("Station 01: the gate, down the track"), TEXT("13:30 on the pad by the gate looking east down the track, where Tom's picture of 1 November had the black bands (S47StationSeam; s47.StationSeam 0 for the old trench)"), [View]
 { View(TEXT("station01"), 13.5, FVector2D(-601.4, 536.75), FVector(-564.4, -1.2, 529.75), FString(TEXT("Down the track from the gate: the ground whole across it, no black band. ")) + S47StationSeam::Describe()); });
 E.AddFreeform(StationGroup, TEXT("Station 01: leaving on the track"), TEXT("11:00 on the track 100 m out from the gate, looking east the way home: the road's piece of ground and the station's own land meet"), [View]
 { View(TEXT("station01"), 11, FVector2D(-534.4, 527.55), FVector(-400, -1.0, 520), TEXT("The track east from STATION 01: the road's piece of ground, its verges, the land beside it")); });
 E.AddFreeform(StationGroup, TEXT("Station 01: the north edge"), TEXT("11:00 north-east of the compound, looking along the north edge of the road's piece of ground (the trench there was 0.6 m deep)"), [View]
 { View(TEXT("station01"), 11, FVector2D(-574.4, 592.75), FVector(-434.4, -1.4, 614.75), TEXT("Along the north edge of the track's ground: one surface, no dark line")); });
 E.AddFreeform(StationGroup, TEXT("Station 01 from the track, arriving"), TEXT("11:00 on the track 150 m out (the road's area), looking at the station the way one drives in"), [View]
 { View(TEXT("diner"), 11, FVector2D(-481.4, 518.85), FVector(-634.4, 1.0, 512.75), TEXT("STATION 01 from the track: the hut, the yard light, the land round it")); });
 E.AddFreeform(StationGroup, TEXT("Station 01 at night, from the gate"), TEXT("23:00 on the pad by the gate, looking at the hut"), [View]
 { View(TEXT("station01"), 23, FVector2D(-601.4, 536.75), FVector(-630.4, .2, 522.75), TEXT("The hut from the gate at night: its lamps, the dark round it")); });
 // ---- SURVEY-01 (Tom 1 Nov: worse graphics at Survey Station01, old models): the gate, the hut and the field, each with
 // s47.look.Station01Fix 0 (before: the web's sand, its low-poly scatter, the kit on its own LODs) and then 1 (after: SARO's desert
 // ground on the sand, the scatter hidden under Freeform's plants, the native kit at LOD0). -S47DevSweep=<dir>
 // -S47DevSweepGroup="Station 01 (SURVEY-01)" gives the pairs and ends with the fix on. Places in the station's own terms (Station01.ts,
 // origin z 8000), turned into the road's for View.
 {
  static const TCHAR* const SurveyGroup = TEXT("Station 01 (SURVEY-01)");
  struct FSurveyView { const TCHAR* Label; const TCHAR* Note; double EyeX, EyeZ, LookX, LookLift, LookZ; };
  static const FSurveyView SurveyViews[] = {
   { TEXT("gate"), TEXT("13:30 on the pad outside the walk gate (Tom's picture of 1 November), looking in at the hut over the gate"), -21.4, 8030.2, -11.0, -.3, 8004.5 },
   { TEXT("hut"), TEXT("13:30 on the path east of the hut, looking at its door, window and wall lamp"), -7.0, 8008.0, -11.0, -.2, 8003.3 },
   { TEXT("field"), TEXT("13:30 on the path by the cable, looking out over the transit, the field and the land beyond"), -3.2, 8002.2, 14.0, -.6, 7990.0 },
  };
  for (const FSurveyView& V : SurveyViews)
   for (const int32 On : { 0, 1 })
    E.AddFreeform(SurveyGroup, FString::Printf(TEXT("Station 01 %s: %s"), V.Label, On ? TEXT("after") : TEXT("before")),
     FString::Printf(TEXT("%s; s47.look.Station01Fix %d%s"), V.Note, On, On ? TEXT(" (the fix)") : TEXT(" (as before)")), [&V, On, View]
    {
     if (IConsoleVariable* Sw = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.Station01Fix"))) Sw->Set(On, ECVF_SetByConsole);
     const S47Geo::FXZ Eye = S47Geo::StationToRoad(V.EyeX, V.EyeZ - 8000), Look = S47Geo::StationToRoad(V.LookX, V.LookZ - 8000);
     View(TEXT("station01"), 13.5, FVector2D(Eye.X, Eye.Z), FVector(Look.X, V.LookLift, Look.Z),
      FString::Printf(TEXT("Station 01 %s %s (s47.look.Station01Fix %d; what it changed: LogS47Station01Fix in the log)"), V.Label, On ? TEXT("after") : TEXT("before"), On));
    });
 }
 // ---- LAMP-LIFT-20261125 (Tom 25 Nov: the lamps look glued on; «a weak cone of fog in the light»): each view at night with
 // s47.look.LampLift 0 (before) and then 1 (after, the default), so -S47DevSweep=<dir> -S47DevSweepGroup="Lamps (lift)" gives the pairs and
 // ends with the lift on. Each line logs the lamps lifted there (LogS47LampLift) and says how many, and how many halos are drawn.
 {
  static const TCHAR* const LampGroup = TEXT("Lamps (lift)");
  enum class ELampView : uint8 { Walk, Sheriff, Truck };
  struct FLampView { const TCHAR* Label; const TCHAR* Note; const TCHAR* Area; double Hour, X, Z, LX, LY, LZ; ELampView Kind; };
  static const FLampView LampViews[] = {
   { TEXT("SARO yard lamp"), TEXT("23:00 at the yard's end on the walk, looking along the path under the four sodium heads (Tom's picture)"), TEXT("saro"), 23, 9.5, 16, 9.5, .8, -6, ELampView::Walk },
   { TEXT("SARO wall lamp"), TEXT("23:00 west of the entrance, looking at the west wall packs over the door"), TEXT("saro"), 23, -14, 8.2, -6.7, -.37, 5.7, ELampView::Walk },
   { TEXT("Caliche street lamps"), TEXT("22:30 on Main Street, looking north up the street under the cobra heads"), TEXT("diner"), 22.5, 8000, 2052, 8000.5, 6, 2120, ELampView::Walk },
   { TEXT("Gas station canopy"), TEXT("22:30 on the road, looking at the canopy (only its air changes: s47.look.LampLiftGas)"), TEXT("diner"), 22.5, 8000, 2052, 7989.75, 3, 2054.99, ELampView::Walk },
   { TEXT("Sheriff's car lights"), TEXT("23:00 twelve metres from the town patrol car's light bar, a little over it, the bar lit for the picture (it stays lit until another Lamps line); FAILs when the bar is not in the frame"), TEXT("diner"), 23, 0, 0, 0, 0, 0, ELampView::Sheriff },
   { TEXT("Truck headlights"), TEXT("23:15 in SARO 07's cab on its pad, headlights on, looking out along the beams toward the road"), TEXT("saro"), 23.25, 0, 0, 0, 0, 0, ELampView::Truck },
  };
  // FX-LOOSE-20261125 (1): rounds 1 and 2 had only a red wash at the bottom left: the player was put 5.6 m off the car's own place on both
  // axes and aimed at that place, which says nothing of whether the bar is in sight from there. Now: the bar's middle (between its two
  // lenses, S47Props::PatrolBar), the eye 12 m out from it on the side that sees it, broadside first, a little over the bar
  // (the eye raised: EyeGlintClear sets it back when the next line starts), looking a little under the bar so the flash on the ground is
  // in the picture; then the camera as it renders is read back and the line FAILs, saying why, when the bar is out of the frame or hidden.
  const auto SheriffShot = [this](const FString& Label, int32 On)
  {
   // (the d216 sweep: "the patrol car is not drawn now": in Freeform the deputy sleeps at home at night and his car with him; the line
   // parks it at the office as the town does while he is on duty, S47Town::PlaceCar; ClearRunning gives the town its own state back)
   if (M->TownLayer && M->TownLayer->Town) M->TownLayer->Town->SetDevCar(true);
   UStaticMeshComponent* Car = nullptr; FVector BarUE = FVector::ZeroVector; bool bShown = false;
   UWorld* World = M->Player ? M->Player->GetWorld() : nullptr;
   if (!World || !AS47Props::PatrolBar(Car, BarUE, bShown) || !Car) { UE_LOG(LogS47Looks, Error, TEXT("S47: %s FAIL: no patrol car with a light bar"), *Label); Tell(false, TEXT("FAIL: no patrol car with a light bar is placed in this world")); return; }
   const FVector Bar = S47Three::ToThree(BarUE);
   if (!bShown) { UE_LOG(LogS47Looks, Error, TEXT("S47: %s FAIL: the patrol car is not drawn (at x %.1f z %.1f)"), *Label, Bar.X, Bar.Z); Tell(false, FString::Printf(TEXT("FAIL: the patrol car is not drawn now (its place x %.1f z %.1f: the deputy off duty and the car not out?)"), Bar.X, Bar.Z)); return; }
   // a line from the eye to a point, through what is drawn: a hidden area's mesh keeps its collision (AS47Web::OutOfArea) and is passed
   const TWeakObjectPtr<UStaticMeshComponent> CarW = Car;
   const auto Blocker = [this, CarW](const FVector& FromUE, const FVector& ToUE) -> FString
   {
    UWorld* Wd = M->Player ? M->Player->GetWorld() : nullptr;
    if (!Wd) return FString();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(S47LampLiftSheriff), true, M->Player);
    const UStaticMeshComponent* Body = CarW.Get();
    if (Body) Q.AddIgnoredComponent(Body);
    for (int32 Try = 0; Try < 8; ++Try)
    {
     FHitResult H;
     if (!Wd->LineTraceSingleByChannel(H, FromUE, ToUE, ECC_Visibility, Q)) return FString();
     const UPrimitiveComponent* C = H.GetComponent();
     if (!C) return FString();
     if (!C->IsVisible() || (Body && C->GetAttachParent() == Body) || FVector::Dist(H.ImpactPoint, ToUE) < 40.0) { Q.AddIgnoredComponent(C); continue; }
     return FString::Printf(TEXT("%s at %.1f m"), *C->GetName(), H.Distance / 100.0);
    }
    return FString();
   };
   // the car's long axis from its bounds (it stands along x or z): broadside is across it
   const FVector Ext = Car->Bounds.BoxExtent;
   const double Long = Ext.X >= Ext.Y ? 0.0 : UE_DOUBLE_HALF_PI; // (three's x is Unreal's x, three's z Unreal's y)
   const double Ground = Bar.Y - FMath::Max(1.0, Ext.Z * 2.0 / 100.0 - .1);
   struct FSpot { FVector2D At = FVector2D::ZeroVector; double Floor = 0; FString Why; int32 Score = -1; };
   FSpot Best;
   TArray<FString> Tried;
   static const double Turns[] = { 90, -90, 70, -70, 110, -110, 50, -50, 130, -130, 30, -30, 150, -150, 0, 180 };
   for (const double T : Turns)
   {
    const double A = Long + FMath::DegreesToRadians(T);
    const FVector2D Want(Bar.X + FMath::Cos(A) * 12.0, Bar.Z + FMath::Sin(A) * 12.0);
    M->Player->Place(Want.X, Want.Y, 0);
    const FVector2D Got(M->Player->Pos.X, M->Player->Pos.Z);
    const double Floor = M->Player->FloorY;
    if (FMath::IsNaN(Floor) || FVector2D::Distance(Got, Want) > 1.0 || FMath::Abs(Floor - Ground) > 3.0) { Tried.Add(FString::Printf(TEXT("%+.0f: no floor"), T)); continue; }
    const double EyeY = FMath::Clamp(Bar.Y + 1.4, Floor + 1.62, Floor + 4.5);
    const FVector EyeUE = S47Three::ToUE(Got.X, EyeY, Got.Y);
    const FString ToBar = Blocker(EyeUE, BarUE);
    // the ground by the car on the eye's side (where the wash throws the flash)
    const FVector2D Side = (Got - FVector2D(Bar.X, Bar.Z)).GetSafeNormal();
    const FString ToGround = Blocker(EyeUE, S47Three::ToUE(Bar.X + Side.X * 2.2, Ground + .05, Bar.Z + Side.Y * 2.2));
    const int32 Score = (ToBar.IsEmpty() ? 4 : 0) + (ToGround.IsEmpty() ? 2 : 0) + (FMath::Abs(FMath::Abs(T) - 90) <= 20 ? 1 : 0);
    Tried.Add(FString::Printf(TEXT("%+.0f: %s%s"), T, ToBar.IsEmpty() ? TEXT("bar clear") : *(TEXT("bar behind ") + ToBar), ToGround.IsEmpty() ? TEXT(", ground clear") : TEXT(", ground hidden")));
    if (Score > Best.Score || (Score == Best.Score && Floor > Best.Floor + .3)) { Best.At = Got; Best.Floor = Floor; Best.Score = Score; Best.Why = Tried.Last(); }
    if (Score >= 7) break;
   }
   UE_LOG(LogS47Looks, Display, TEXT("S47: %s: bar at x %.2f y %.2f z %.2f; spots tried: %s"), *Label, Bar.X, Bar.Y, Bar.Z, *FString::Join(Tried, TEXT("; ")));
   if (Best.Score < 4) { UE_LOG(LogS47Looks, Error, TEXT("S47: %s FAIL: no spot 12 m out sees the bar"), *Label); Tell(false, FString::Printf(TEXT("FAIL: from no spot 12 m round the patrol car is its light bar in sight (%s)"), *FString::Join(Tried, TEXT("; ")))); return; }
   M->Player->Place(Best.At.X, Best.At.Y, 0);
   M->Player->Eye = FMath::Clamp(Bar.Y + 1.4 - M->Player->FloorY, 1.62, 4.5);
   // a little under the bar: the bar in the upper middle, the car and the flash on the ground under it
   const FVector Look(Bar.X, Bar.Y - .8, Bar.Z);
   AimAt(Look);
   After(.8, [this, Look] { if (M->Player) AimAt(Look); }); // (again once the player stands, as round 2)
   After(1.6, [this, Label, On, BarUE, Bar, Blocker, Spot = Best.Why]
   {
    // the camera as it renders, against the bar
    UWorld* Wd = M->Player ? M->Player->GetWorld() : nullptr;
    const APlayerController* Pc = Wd ? Wd->GetFirstPlayerController() : nullptr;
    if (!Pc || !Pc->PlayerCameraManager) { UE_LOG(LogS47Looks, Error, TEXT("S47: %s FAIL: no camera"), *Label); Tell(false, TEXT("FAIL: no camera to check the frame against")); return; }
    const FVector Cam = Pc->PlayerCameraManager->GetCameraLocation();
    const FRotator Rot = Pc->PlayerCameraManager->GetCameraRotation();
    const double HFov = FMath::Clamp(double(Pc->PlayerCameraManager->GetFOVAngle()), 10.0, 170.0);
    FVector2D Size(16, 9);
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
    const double Aspect = Size.Y > 0 ? Size.X / Size.Y : 16.0 / 9.0;
    const double VFov = FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(HFov) * .5) / Aspect));
    const FVector Local = Rot.UnrotateVector(BarUE - Cam);
    const double Right = FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X)), Up = FMath::RadiansToDegrees(FMath::Atan2(Local.Z, Local.X));
    const bool bFrame = Local.X > 0 && FMath::Abs(Right) < HFov * .5 * .85 && FMath::Abs(Up) < VFov * .5 * .85;
    const FString Hid = Blocker(Cam, BarUE);
    const FVector C3 = S47Three::ToThree(Cam);
    const double Off = FVector::Dist(Cam, BarUE) / 100.0;
    const FString Where = FString::Printf(TEXT("bar at x %.1f y %.1f z %.1f, %.1f m from the camera (x %.1f y %.1f z %.1f), %.1f deg right and %.1f deg up of the middle (the frame +-%.0f by +-%.0f deg); spot %s"),
     Bar.X, Bar.Y, Bar.Z, Off, C3.X, C3.Y, C3.Z, Right, Up, HFov * .5, VFov * .5, *Spot);
    if (!bFrame || !Hid.IsEmpty())
    {
     const FString Why = !bFrame ? FString(TEXT("the light bar is not in the frame")) : FString::Printf(TEXT("the light bar is hidden behind %s"), *Hid);
     UE_LOG(LogS47Looks, Error, TEXT("S47: %s FAIL: %s: %s"), *Label, *Why, *Where);
     Tell(false, FString::Printf(TEXT("FAIL %s: %s (%s)"), *Label, *Why, *Where), 10);
     return;
    }
    S47LampLift::LogLifted(Label);
    UE_LOG(LogS47Looks, Display, TEXT("S47: %s: the bar in the frame: %s"), *Label, *Where);
    Tell(true, FString::Printf(TEXT("%s (s47.look.LampLift %d): the bar in the frame, %.1f m off, %.0f deg right, %.0f deg up; %d lamps lifted, %d halos, %d air pockets (the list in the log)"),
     *Label, On, Off, Right, Up, S47LampLift::Lifted(), S47LampLift::HalosShown(), S47LampLift::AirShown()), 8);
   });
  };
  for (const FLampView& V : LampViews)
   for (const int32 On : { 0, 1 })
    E.AddFreeform(LampGroup, FString::Printf(TEXT("%s: %s"), V.Label, On ? TEXT("after") : TEXT("before")),
     FString::Printf(TEXT("%s; s47.look.LampLift %d%s"), V.Note, On, On ? TEXT(" (the default)") : TEXT(" (as before)")), [this, &V, On, SheriffShot]
    {
     if (IConsoleVariable* Sw = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.LampLift"))) Sw->Set(On, ECVF_SetByConsole);
     FVector CarUE = FVector::ZeroVector;
     const bool bCar = AS47Props::ForceBeacons(V.Kind == ELampView::Sheriff, CarUE);
     if (V.Kind == ELampView::Sheriff && !bCar) { Tell(false, TEXT("no patrol car with a light bar is placed in this world")); return; }
     const FString Label = FString::Printf(TEXT("%s %s"), V.Label, On ? TEXT("after") : TEXT("before"));
     const auto Report = [this, Label, On]
     {
      After(1.5, [this, Label, On]
      {
       S47LampLift::LogLifted(Label);
       Tell(true, FString::Printf(TEXT("%s (s47.look.LampLift %d): %d lamps lifted, %d halos drawn, %d air pockets (the list in the log)"), *Label, On, S47LampLift::Lifted(), S47LampLift::HalosShown(), S47LampLift::AirShown()), 8);
      });
     };
     FStage S; S.From = V.Hour; S.To = V.Hour + 1.5; S.Area = V.Area;
     if (V.Kind == ELampView::Sheriff)
     {
      // (near the car first, where the town's floor is loaded; SheriffShot finds the spot that sees the bar)
      S.Where = [] { UStaticMeshComponent* C = nullptr; FVector Ue; bool bS = false; if (!AS47Props::PatrolBar(C, Ue, bS)) return FVector2D(8000, 2052); const FVector T = S47Three::ToThree(Ue); return FVector2D(T.X + 8.5, T.Z + 8.5); };
      Go(S, [Label, On, SheriffShot] { SheriffShot(Label, On); });
      return;
     }
     if (V.Kind == ELampView::Truck)
     {
      S.Where = [] { return FVector2D(0, 0); };
      Go(S, [this, Report]
      {
       if (!M->World) { Tell(false, TEXT("no world")); return; }
       M->World->PlaceTruck(TEXT("saro")); M->World->Roam(TEXT("saro"));
       WaitFor([this] { return M->World && M->World->bDriving; }, 20, [this, Report]
       {
        M->World->HoldTruck(1);
        if (FS47Truck* T = M->World->CabTruck()) { T->SetLightLevel(1); T->SetHeadlights(true); }
        Report();
       }, [this] { Tell(false, TEXT("the cab was not entered within 20 seconds")); });
      });
      return;
     }
     const FVector2D At(V.X, V.Z);
     S.Where = [At] { return At; };
     Go(S, [this, &V, Report]
     {
      if (!M->Player) { Tell(false, TEXT("no player")); return; }
      AimAt(FVector(V.LX, M->Player->FloorY + M->Player->Eye + V.LY, V.LZ));
      Report();
     });
    });
 }
 // CALICHE-REAL: every building shell's feet against the land, the list to the log; the picture is the worst corner, if one floats.
 E.AddFreeform(Group, TEXT("Caliche: buildings in the ground"), TEXT("11:00 on Main Street: each building's corners and edge middles against the ground outside them; the list goes to the log"), [this, Log]
 {
  FStage S; S.From = 11; S.To = 12.5; S.Area = TEXT("diner"); S.Where = [] { return FVector2D(8000 - 2, 2140); };
  Go(S, [this, Log]
  {
   After(1.0, [this, Log]
   {
    TArray<FString> Lines; FVector Worst = FVector::ZeroVector;
    const int32 Bad = S47CalicheGround::Measure(M->Web, Lines, &Worst);
    Log(Lines);
    if (!Worst.IsZero() && M->Player)
    {
     // eight metres out from the worst corner, toward the street, looking at its foot
     const FVector2D From(Worst.X + (Worst.X < 8000 - 5 ? -6. : 6.), Worst.Z - 5);
     M->Player->Place(From.X, From.Y, 0);
     After(.6, [this, Worst] { AimAt(FVector(Worst.X, Worst.Y + .4, Worst.Z)); });
    }
    After(1.8, [this, Bad, Lines] { Tell(Bad == 0 && Lines.Num() > 1, Lines.Num() ? Lines[0] : FString(TEXT("no buildings")), 12); });
   });
  });
 });
}
