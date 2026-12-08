#pragma once

#include "CoreMinimal.h"

class US47Main;

// ONE-STATION-20261208 (Tom 8 Dec: «Er det ikke lurt at ALT som finnes i en modus når det gjelder modeller og utseende er med i ALLE
// modusene»; «Bensinstasjonen må fremdeles beholde alt av plassering og utseende i alle spillmoduser SARO og Dead Air»). Caliche Motor
// Service is one station in every mode (Freeform/SARO, INVASION, Dead Air County, County Desk, Caliche Night Shift): its models, lamps,
// fixtures, surfaces and rooms are the same; only the gameplay differs. play-20261208/modes/RAPPORT.md lists what differed (D1 to D13).
//
// The master s47.look.OneStation (default 1; 0: every mode exactly as before, each its own station) times one switch per part:
//   .Gate      the look layer (S47CalicheLift's modelled parts, StationLook, Dressing, Surfaces, Exterior, Shelves, Window, Grime) drawn
//              wherever the station stands, not only in Freeform and the Night Shift: Dead Air's errand no longer opens the shop on the
//              stripped _Lift station with nothing in it (D1). Grime is one build for every mode (no rebuild on a mode change). Live.
//   .Fixtures  the Night Shift's fixed things as static dressing in every other mode (FS47MidnightStation::Dress): the checkout kit
//              (pad, scanner, card reader, terminal, pistol tray, PAY HERE card), the breaker box, the locker bank with the first-aid box
//              and the bell switch, the shop's air intake, the yard bin, the oil on the forecourt, the shop's bin liner and the goods as
//              units with their shelf labels at a fresh shop's counts. The Night Shift builds its own (and plays with them); this one is
//              taken down before it does. Live.
//   .Rear      the FAB drum, cartons, cone and two drums that stood behind the old west wall (now inside the back hall and the parts
//              room, D6) moved out to the rear yard. Read when the town's FAB pieces are first built.
//   .Shelf     the SARO FIELD SUPPLIES rack off the workshop doorway (D7): 1.59 m east along the shop's north wall, its Freeform use the
//              same; in the other modes the same rack as static dressing. Read when Freeform's parts are built; the static rack live.
//   .Insects   the moths under the canopy in every mode (D11), not only in Freeform's play. Live.
//   .Town      the town's FAB pieces (the bay's tyre stack and two drums, the rear yard's drums, bin, cartons and cone, the sheriff's and
//              the radio station's backs) in every mode, not only Freeform's (S47FabFactory::ReconcileTown, D12). Their walk blocks with
//              them; the self-test holds every Night Shift mark, hunter seed, patrol and customer point 0.14 m clear of them. Live.
// At the title (the main menu, Dead Air before its errand) the fixtures, the static rack and the moths are built only once the camera is in
// the town within 60 m of the shop (ShopSeen): the menu's shots are at SARO, so the menu pays for none of them.
// S47Fab1123B's FAB pump stands on Tom's Tripo pump only ("FreeformTripoRegularPump"): with .RegularPump 1 there is none, and that
// option (S47Fab1123B::PumpOn) shows nothing; the modelled pump is the REGULAR pump then.
// s47.look.GasModels.RegularPump (default 1; read only with the master on): 1 the modelled REGULAR pump (pump_island.json) in every mode,
// 0 Tom's Tripo pump in every mode. Tom's choice 8 Dec: the modelled pump in every mode (1); 0 is the way back. Freeform keeps its fuel
// either way. Tom 8 Dec also: Dead Air County gets the same shop dressing (the Cosmos pieces of FS47StationDressing and its clean-fridge
// swap), which .Gate gives it.
namespace S47OneStation
{
	enum class EPart : uint8 { Gate, Fixtures, Rear, Shelf, Insects, Town, Count };

	/** the master (s47.look.OneStation) */
	bool On();
	/** the master and the part's own switch */
	bool Wants(EPart P);

	/** pure: the look layer's gate (before: Freeform or the Night Shift only) */
	bool DrawnFor(bool bOne, bool bFreeform, bool bNightShift);
	/** the look layer's gate for this game: every mode with .Gate, else Freeform or the Night Shift as before */
	bool LookDrawn(const US47Main* M);
	/** pure: the canopy's moths (before: Freeform's play only) */
	bool InsectsFor(bool bOne, bool bFreeform, bool bPlay);
	bool InsectsWanted(const US47Main* M);

	/** s47.look.GasModels.RegularPump as now set, -1 with the master off (each mode as before) */
	int32 RegularPump();
	/** pure: whether this mode stands the Tripo pump (Choice -1: Freeform only, as before; 0 every mode; 1 none) */
	bool TripoFor(int32 Choice, bool bFreeform);
	/** Freeform installs its Tripo pump and trims the station (as before unless .RegularPump is 1) */
	bool FreeformTripo();
	/** Freeform, before it trims the station for its Tripo pump: the station another mode trimmed is given back first */
	void BeforeFreeformPump(US47Main* M);

	/** .Rear: where a FAB town piece stands instead (three metres x, z); false: where its table has it */
	bool RearSpot(const TCHAR* Id, double& X, double& Z);
	/** .Shelf: the SARO rack's move along x (metres), 0 with the switch off */
	double ShelfShiftX();
	// (1.44: x 7975.95 to 7978.63, between the workshop doorway's edge and the prize wheel's frame, 7978.65; 1.59 overlapped the frame)
	constexpr double ShelfMoveX = 1.44;
	/** pure: a floor point (three x, z) in front of the moved rack set back 0.45 m from its front (z 2076.99); others as given */
	FVector2D OffRack(const FVector2D& P);
	/** OffRack while .Shelf is on (the rack drawn in every mode), else the point as given (the Night Shift's figures and tokens) */
	FVector2D AroundRack(const FVector2D& P);
	FVector AroundRack(const FVector& P);
	/** the shop can be seen: any mode but the title, or the title's camera in the town within 60 m of the shop */
	bool ShopSeen(const US47Main* M);

	/** Each frame in every mode (S47Main, both the Night Shift's step and the rest): the fixtures outside the Night Shift, the static
	 *  SARO rack outside Freeform, the REGULAR pump's choice outside Freeform, and the per-mode check (-S47OneStationCheck) */
	void Step(US47Main* M);
	/** Before the Night Shift (bNightShift) or Dead Air's errand opens the back rooms: the REGULAR pump's choice on the plain station,
	 *  and, for the Night Shift, the static fixtures taken down so its own can be built */
	void BeforeRooms(US47Main* M, bool bNightShift);

	/** "Freeform", "INVASION", "Night Shift", "County Desk", "Dead Air", "title" */
	FString ModeName(const US47Main* M);
	/** The look parts present now; false (and the missing ones named) when a part this mode should draw is not there */
	bool Check(US47Main* M, const FString& Mode, TArray<FString>& Parts, TArray<FString>& Missing);
	/** pure parts: the gates, the pump's choice, the rear spots, the rack's place and its clearance from every Night Shift point, the
	 *  town's FAB walk blocks clear of every Night Shift point */
	bool SelfTest(TArray<FString>& Lines);

	/** the SARO rack's slots as Freeform's table has them (S47FreeformWorld.cpp) */
	void ForEachSupplySlot(TFunctionRef<void(const TCHAR* Label, const FVector& Centre, const FVector& Size, uint32 Colour)> Visit);
}
