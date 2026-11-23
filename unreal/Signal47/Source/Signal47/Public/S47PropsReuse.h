#pragma once

#include "CoreMinimal.h"

class US47Main;

// PROPS-REUSE-20261113 (→ M6; Tom, 13 November: «3D-objekter må kunne brukes flere steder»). The good small models the game already
// has, set down by code where somebody lives or works, so the same lantern, cup, pack and ashtray turn up across the map:
//   Gear20261122 (today's own models: the lantern, the enamel cup, the cigarette pack; s47.gear.Models as the held gear has them),
//   the free office sets (the retro mug, the brown pack, the glass ashtray with its ash and two ends: Content/Free), the Mesa Diner's
//   own cream mug (the web diner's world.diner.objs.cup, its mesh and materials taken as they are), and an old lantern of the mine
//   cave's pack where the Gear lantern is not in the build. Everything is load-if-present: a missing model is a missing prop.
// Where (one table in S47PropsReuse.cpp, each row seeded so that it stands the same in every game):
//   the trailer court    the coolers by the lawn chairs (a cup, a pack, an ashtray on the lid), the door steps, the ground by the
//                        chairs, and two lanterns lit in the evening (dark on a night something big came there, as the court's lamps);
//   Caliche's homes      beside each door on the porch plinth (H01 to H07): ashtrays, cups, packs, the waitress's Mesa mug, and the
//                        radio woman's lantern left lit all night while she is out on her bench;
//   room 6               Reyes's table: a cup by his thermos, his pack, two ends in the room's own tin dish, his lantern on the floor;
//   the records room     a cup and a pack on the work table, and a plug-in emergency lantern that lights when SARO's power goes;
//   the substation       the Caliche Junction control front, where the service journal is read: a lineman's lantern on the ramp
//                        and his cup and pack on the cabinet's top (on the ramp beside the lantern where the top is not flat).
// The floors (the building rule): every piece stands on the walker's own floor (the chain AS47Walker::FloorAt asks: the substation's
// shoulder, the props' floors, Caliche's rooms and porches, the land, the area's floor) and, out of doors, on the surface a trace
// down finds there, all of its footprint within a hand of it; on a porch on the plinth's top, its whole footprint on the walker's
// porch floor, nothing standing over it. A spot that fails waits and is tried again a few times, then is left out (the log says why).
// Nothing collides: no walk box, no truck obstacle, no trace answers to them, so no door and no route is ever blocked.
// s47.look.PropsReuse (1, default; 0: none of it, as before; read live). Freeform only. Nothing is saved.
namespace S47PropsReuse
{
	SIGNAL47_API bool On();
	/** FS47FreeformSession::Begin: the places looked at twice a second until each piece stands (then only the lanterns). */
	void Begin(US47Main* M);
	/** FS47FreeformSession::Stop: everything out of sight, the lanterns out. */
	void Stop(US47Main* M);
	/** How many pieces stand now, and how many lanterns are lit. */
	SIGNAL47_API int32 PlacedCount();
	SIGNAL47_API int32 LitCount();
	/** The table: each row on its place's surface (inside the table top, the cooler lid, the step, the porch plinth beside the
	 *  doorway, the ramp), clear of what stands there already, a model chain for each kind, the hours of each lantern. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
