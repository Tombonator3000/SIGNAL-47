#include "S47OneStation.h"

#include "HAL/IConsoleManager.h"
#include "S47Main.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47OneStation, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47OneStationLocal
{
	TAutoConsoleVariable<int32> CvOne(TEXT("s47.look.OneStation"), 1,
		TEXT("ONE-STATION-20261208 (Tom 8 Dec): 1 Caliche Motor Service is one station in every mode (its models, lamps, fixtures and rooms the same; only the gameplay differs), times .Gate .Fixtures .Rear .Shelf .Insects; 0 every mode exactly as before (S47OneStation.h)."));
	TAutoConsoleVariable<int32> CvGate(TEXT("s47.look.OneStation.Gate"), 1,
		TEXT("ONE-STATION: 1 the station's look layer (modelled parts, look, dressing, surfaces, exterior, shelves, window, grime) wherever the station stands, Dead Air included; 0 Freeform and the Night Shift only, as before. Live."));
	TAutoConsoleVariable<int32> CvFixtures(TEXT("s47.look.OneStation.Fixtures"), 1,
		TEXT("ONE-STATION: 1 the Night Shift's fixed things (checkout kit, breaker box, locker bank, air intake, yard bin, oil stain, goods as units with labels) as static dressing in every other mode; 0 the Night Shift only, as before. Live."));
	TAutoConsoleVariable<int32> CvRear(TEXT("s47.look.OneStation.Rear"), 1,
		TEXT("ONE-STATION: 1 the FAB drum, cartons, cone and two drums that stood behind the old west wall moved out of the back hall and parts room to the rear yard; 0 where they stood, as before. Read when the town's FAB pieces are built."));
	TAutoConsoleVariable<int32> CvShelf(TEXT("s47.look.OneStation.Shelf"), 1,
		TEXT("ONE-STATION: 1 the SARO FIELD SUPPLIES rack 1.59 m east along the shop's north wall, off the workshop doorway (its Freeform use the same), and the same rack as static dressing in the other modes; 0 in front of the doorway in Freeform only, as before. Freeform reads it when its parts are built."));
	TAutoConsoleVariable<int32> CvInsects(TEXT("s47.look.OneStation.Insects"), 1,
		TEXT("ONE-STATION: 1 the moths under the canopy in every mode; 0 Freeform's play only, as before. Live."));
	TAutoConsoleVariable<int32> CvRegular(TEXT("s47.look.GasModels.RegularPump"), 1,
		TEXT("ONE-STATION (Tom's choice, not decided): 1 the modelled REGULAR pump (pump_island.json) in every mode; 0 Tom's Tripo pump in every mode. Read only with s47.look.OneStation 1 (0: Freeform the Tripo pump, the other modes the modelled one, as before); Freeform reads it when its parts are built, the other modes when the back rooms open."));

	IConsoleVariable* Switch(S47OneStation::EPart P)
	{
		switch (P)
		{
		case S47OneStation::EPart::Gate: return CvGate.AsVariable();
		case S47OneStation::EPart::Fixtures: return CvFixtures.AsVariable();
		case S47OneStation::EPart::Rear: return CvRear.AsVariable();
		case S47OneStation::EPart::Shelf: return CvShelf.AsVariable();
		case S47OneStation::EPart::Insects: return CvInsects.AsVariable();
		case S47OneStation::EPart::Count: return nullptr;
		}
		return nullptr;
	}
}
namespace SOS = S47OneStationLocal;

bool S47OneStation::On() { return SOS::CvOne.GetValueOnGameThread() != 0; }

bool S47OneStation::Wants(EPart P)
{
	const IConsoleVariable* V = SOS::Switch(P);
	return On() && V && V->GetInt() != 0;
}

bool S47OneStation::DrawnFor(bool bOne, bool bFreeform, bool bNightShift) { return bOne || bFreeform || bNightShift; }

bool S47OneStation::LookDrawn(const US47Main* M)
{
	return M && DrawnFor(Wants(EPart::Gate), M->IsFreeform(), M->Midnight.IsValid());
}

bool S47OneStation::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s one station: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// the gate: with it every mode draws the look; without it exactly the old rule (Freeform or the Night Shift)
	bool bGate = true;
	for (int32 I = 0; I < 4; ++I)
	{
		const bool bFree = (I & 1) != 0, bNight = (I & 2) != 0;
		bGate &= DrawnFor(true, bFree, bNight) && DrawnFor(false, bFree, bNight) == (bFree || bNight);
	}
	Check(bGate, TEXT("the look layer's gate: every mode at 1 (Dead Air, the title's town), Freeform or the Night Shift at 0 as before"));
	return bOk;
}
