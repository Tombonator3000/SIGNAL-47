#pragma once
#include "CoreMinimal.h"

// PARTS-AT-HAND-20261124 (Tom, playing 0.9.201 on 24 November: two drive relays in the truck five metres off and the east branch's box
// said "have 0 ... unpack the parcel at GARAGE RECEIVING"; "yes, remove unnecessary extra steps if the player has the parts").
//
//   s47.loop.PartsAtHand 1 (default) a repair part counts as at hand when it is in the pouch (SARO's stock: one map, it goes everywhere
//                          with the operator), in the parcel carried, in the parcel set down within DownReach, or in the parcel in the
//                          service truck's rack with the truck parked (engine on or off) within TruckReach of the operator at the box.
//                          A repair that starts takes what it needs out of the parcel into the pouch first (pouch first, then the
//                          parcel), and says so in one line. Over the counter, parts and the small things used by hand (HandItem) are
//                          paid straight into the pouch; only bulky supplies make a parcel. A parcel opens anywhere in one go. The
//                          words that count parts say where they are and, when they are truly missing, the nearest real source.
//                        0 exactly as before.
//
// Costs, the parts a repair consumes, repair times and the count of dishes are not changed by it.
namespace S47PartsAtHand
{
 SIGNAL47_API bool On();
 inline constexpr double TruckReach=40; // metres from the operator (at the box) to the parked truck
 inline constexpr double DownReach=10;  // metres to a parcel set down on the ground
 // What goes straight into the pouch over the counter: the repair parts and the small things used by hand (parts, film, cells,
 // cigarettes, the trail camera's film, flagging, gloves). Bulky supplies (fuel cans, water, the spare wheel, rope, wire, salt, feed,
 // the tubes, the jars, plaster, bags, the trail camera, a donor controller of 8 kg, a used recorder) stay a parcel.
 SIGNAL47_API bool HandItem(const FString& Id);
 // PARTS-COUNTER-20261125: the shop's promise in one place ("Parts ... go straight in your pouch"): On() and a HandItem. Every
 // counter that sells (Purchase, the requisition, the town baskets, the price list's tags) asks this.
 SIGNAL47_API bool CounterToPouch(const FString& Id);
 // PARTS-COUNTER-20261125: the notebook's line for a paid parcel at Stage (1 on the counter, 2 carried, 3 in the truck, 4 set down);
 // Item its look (a service case or logger parcel keeps the old line); with the switch off the old line ("... Unpack it at GARAGE RECEIVING.")
 SIGNAL47_API FString ParcelNote(int32 Stage,const FString& Item);
 // "two" for 2, up to twelve; digits after
 SIGNAL47_API FString CountWord(int32 N);
}
