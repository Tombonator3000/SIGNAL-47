#include "S47MidnightDressing.h"

#include "Components/LocalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "S47CalicheLift.h"
#include "S47MidnightBackrooms.h" // MODELS5: the emergency heads' aim (pure)
#include "S47Three.h"
#include "S47Web.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightDressing, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47MidnightDressingLocal
{
	using S47MidnightDressing::EPart;
	using S47MidnightDressing::EFit;
	using S47MidnightDressing::ERoomId;
	using S47MidnightDressing::FItem;
	using S47MidnightDressing::FRoute;

	TAutoConsoleVariable<float> CvBackroom(TEXT("s47.look.GasModels.Backroom"), 1.f,
		TEXT("BACKROOMS-3A (times s47.look.GasModels), every mode: the back rooms' light as tube-sized downward sources at the shop's density "
			"(not bare point lights), the modelled tube fixture, real shelving, extinguishers on brackets, cartons, a hand truck, calendar, conduit "
			"and joists, the wall pack over the receiving door, the shop's cleaner fridge, the cube faces tiled at the station's texture spans; "
			"live; 0: the back rooms exactly as d319."));
	TAutoConsoleVariable<float> CvEmergency(TEXT("s47.look.GasModels.Emergency"), 1.f,
		TEXT("BACKROOMS-3A (times s47.look.GasModels), every mode: the five battery emergency lights as wall units (housing, two heads, "
			"lenses, charge lamp, conduit), the same red cones at a power cut; live; 0: the five red cubes as d319."));
	TAutoConsoleVariable<float> CvLockers(TEXT("s47.look.GasModels.Lockers"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the staff room's row of ten modelled steel lockers in green with the hero hide "
			"unit (its door on its hinge) and the workshop's bank of nine in blue, padlocks and name strips varied; live; 0: the code-built "
			"lockers and the workshop's cube bank exactly as before."));
	TAutoConsoleVariable<float> CvTimeClock(TEXT("s47.look.GasModels.TimeClock"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the staff room's modelled punch clock (hands showing the game's time, the lever "
			"on a punch, the card from rack to throat) and its card racks; live; 0: the code-built clock board exactly as before."));
	TAutoConsoleVariable<float> CvJanitor(TEXT("s47.look.GasModels.Janitor"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the janitor closet's modelled floor sink, supply shelf and bottles, tool rack, "
			"mop, push broom and wet-floor sign; live; 0: the closet's cubes exactly as before."));
	TAutoConsoleVariable<float> CvLumens(TEXT("s47.look.BackroomLumens"), 1.f,
		TEXT("BACKROOMS-3A: a trim on the back rooms' new lights (s47.look.GasModels.Backroom), live; 1: the shop's own density (5.25 lm/m2 x 0.8)."));

	TAutoConsoleVariable<float>& SwitchOf(EPart P)
	{
		switch (P)
		{
		case EPart::Emergency: return CvEmergency;
		case EPart::Lockers: return CvLockers;
		case EPart::TimeClock: return CvTimeClock;
		case EPart::Janitor: return CvJanitor;
		case EPart::Backroom:
		case EPart::Count:
			break;
		}
		return CvBackroom;
	}

	// (MODELS5 review: never destroyed, so a swap held by a long-lived static, the staff room's RoomState, that goes after the function
	// statics at exit does not reach a destroyed list)
	TArray<S47MidnightDressing::FSwap*>& Live() { static TArray<S47MidnightDressing::FSwap*>* List = new TArray<S47MidnightDressing::FSwap*>(); return *List; }

	constexpr double SF = 5.446, BAY = 6.158;
	double FloorOf(ERoomId R)
	{
		switch (R)
		{
		case ERoomId::Parts:
		case ERoomId::Bay: return BAY;
		case ERoomId::Stock:
		case ERoomId::Janitor:
		case ERoomId::Hall:
		case ERoomId::Yard: break;
		}
		return SF;
	}

	// Mesh packages (own in Git unless marked bought: bought ones are absent in a copy without them, and their item is then not made)
	const TCHAR* Bracket = TEXT("/Game/RecordsRoom/SM_Rec_ExtBracket");                                    // own: the wall plane at its back, foot 0.10 under its plate
	const TCHAR* Extinguisher = TEXT("/Game/Rocket/RPS_FireExtinguisher/SM_RPS_FireExtinguisher_02_c1_LOD1"); // bought (Rocket, as the records room)
	const TCHAR* ExtinguisherOwn = TEXT("/Game/EastWing/Props/Workshop/SM_EW_FireExtinguisher");          // own
	const TCHAR* Shelving = TEXT("/Game/EastWing/Props/Workshop/SM_EW_GalvanizedShelving");                 // own: 1.25 x 0.57 x 2.0, decks' tops .1325 .5725 1.0125 1.4525 1.8925
	const TCHAR* Stocked = TEXT("/Game/EastWing/Props/Workshop/SM_EW_ShelvingStocked");                     // own: 3.1 x 0.514 x 2.3, cartons on it
	const TCHAR* Relays = TEXT("/Game/EastWing/Props/Workshop/SM_EW_CrateRelays");                          // own: 0.66 x 0.485 x 0.335
	const TCHAR* Fuses = TEXT("/Game/EastWing/Props/Workshop/SM_EW_CrateFuses");                            // own: the same crate
	const TCHAR* Calendar = TEXT("/Game/EastWing/Props/Extras/SM_EW_Calendar1986");                         // own: 0.30 x 0.52
	const TCHAR* Notice = TEXT("/Game/EastWing/Props/Extras/SM_EW_NoticeBoard");                            // own: 1.21 x 0.91
	const TCHAR* Conduit = TEXT("/Game/EastWing/Props/Extras/SM_EW_CeilingConduit");                        // own: 5.0 x 0.22, hangs 2 to 10 cm under its pivot's plane
	const TCHAR* Joist = TEXT("/Game/EastWing/Props/Extras/SM_EW_SteelJoist");                              // own: 10.4 x 0.1 x 0.2
	const TCHAR* Carton(int32 I)                                                                          // bought (Cosmos hospital)
	{
		static const TCHAR* const Names[] = { TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox01"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox02"),
			TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox04"),
			TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox05") };
		return Names[FMath::Clamp(I, 0, 4)];
	}
	const TCHAR* RecBox(int32 I)                                                                          // own (records room cartons)
	{
		static const TCHAR* const Names[] = { TEXT("/Game/RecordsRoom/SM_Rec_BoxA"), TEXT("/Game/RecordsRoom/SM_Rec_BoxB"), TEXT("/Game/RecordsRoom/SM_Rec_BoxC"),
			TEXT("/Game/RecordsRoom/SM_Rec_BoxD"), TEXT("/Game/RecordsRoom/SM_Rec_BoxE"), TEXT("/Game/RecordsRoom/SM_Rec_BoxF"), TEXT("/Game/RecordsRoom/SM_Rec_BoxG") };
		return Names[FMath::Clamp(I, 0, 6)];
	}

	// Decks of SM_EW_GalvanizedShelving over its floor (build_workshop.py: centres .12 .56 1.0 1.44 1.88, 2.5 cm thick)
	constexpr double D0 = .1325, D1 = .5725, D2 = 1.0125, D3 = 1.4525, D4 = 1.8925;

	// Every place is in three metres. Walls' inner faces: stockroom x 7965.76 (west), z 2072.265 (south), 2077.91 (north);
	// janitor x 7965.76..7968.36, z 2066.145..2072.135; hall x 7970.67..7972.975, z ..2072.135; parts x 7965.76..7972.95,
	// z 2078.04..2087.855; the bay's east wall x 7982.40; the rear wall's outside x 7965.60 (its paint band 7965.582).
	// Brackets: foot F over the floor (.62: the extinguisher's top at 1.05, its FIRE sign at 1.22..1.32), the extinguisher's top
	// .43 over the foot and .52 tall, its back .008 off the wall (as S47RecordsRoom BuildExtras).
	const FItem Items[] = {
		// ---- stockroom (SF): the receiving door's 1.5 m inside, the centre and the stair's foot kept clear
		{ TEXT("stock-ext-bracket"), Bracket, nullptr, { 7965.76, 7965.82, SF + .72, SF + 1.32, 2074.775, 2074.925 }, 1, 0, EFit::Native, 0, false, -1, ERoomId::Stock },
		{ TEXT("stock-ext"), Extinguisher, ExtinguisherOwn, { 7965.768, 7966.00, SF + .53, SF + 1.05, 2074.73, 2074.97 }, 1, 0, EFit::Fit, 0, false, -1, ERoomId::Stock },
		{ TEXT("stock-carton-a"), Carton(0), RecBox(0), { 7965.80, 7966.40, SF, SF + .45, 2077.30, 2077.88 }, 0, -1, EFit::Fit, 0, true, -1, ERoomId::Stock },
		{ TEXT("stock-carton-b"), Carton(1), RecBox(1), { 7966.42, 7966.95, SF, SF + .40, 2077.30, 2077.88 }, 0, -1, EFit::Fit, 2, true, -1, ERoomId::Stock },
		{ TEXT("stock-carton-c"), Carton(2), RecBox(2), { 7965.80, 7966.35, SF, SF + .38, 2076.92, 2077.28 }, 0, -1, EFit::Fit, 4, true, -1, ERoomId::Stock },
		{ TEXT("stock-carton-d"), Carton(3), RecBox(3), { 7965.84, 7966.36, 0, .34, 2077.36, 2077.84 }, 0, -1, EFit::Fit, 7, false, 2, ERoomId::Stock },
		{ TEXT("stock-carton-e"), Carton(4), RecBox(4), { 7966.46, 7966.92, 0, .30, 2077.36, 2077.84 }, 0, -1, EFit::Fit, -5, false, 3, ERoomId::Stock },
		{ TEXT("stock-flat-cartons"), TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_DebrisCardBoard_01"), nullptr, { 7966.40, 7966.95, SF, SF + .10, 2076.92, 2077.28 }, 0, -1, EFit::Fit, 0, false, -1, ERoomId::Stock },
		{ TEXT("stock-hand-truck"), TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_TrolleyCart_01"), nullptr, { 7970.55, 7971.75, SF, SF + 1.15, 2077.30, 2077.88 }, 0, -1, EFit::Fit, 0, true, -1, ERoomId::Stock },
		{ TEXT("stock-calendar"), Calendar, nullptr, { 7968.75, 7969.07, SF + 1.25, SF + 1.78, 2077.885, 2077.91 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Stock },
		{ TEXT("stock-notices"), Notice, nullptr, { 7969.88, 7971.12, SF + 1.25, SF + 2.17, 2077.88, 2077.91 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Stock },
		{ TEXT("stock-crate-a"), Relays, nullptr, { 7971.20, 7971.90, SF, SF + .34, 2072.28, 2072.80 }, 0, 1, EFit::Native, 0, true, -1, ERoomId::Stock },
		{ TEXT("stock-crate-b"), Fuses, nullptr, { 7971.20, 7971.90, 0, .34, 2072.28, 2072.80 }, 0, 1, EFit::Native, 3, false, 11, ERoomId::Stock },
		{ TEXT("stock-crate-c"), Relays, nullptr, { 7971.95, 7972.65, SF, SF + .34, 2072.28, 2072.80 }, 0, 1, EFit::Native, 0, true, -1, ERoomId::Stock },
		{ TEXT("stock-conduit"), Conduit, nullptr, { 7966.00, 7971.00, 8.32, 8.40, 2077.44, 2077.66 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Stock },
		// ---- janitor closet (SF): shelving north of the sink, its goods on the decks
		{ TEXT("jan-shelving"), Shelving, nullptr, { 7965.76, 7966.34, SF, SF + 2.0, 2069.96, 2071.22 }, 1, 0, EFit::Native, 0, true, -1, ERoomId::Janitor },
		{ TEXT("jan-bottle-1"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Bottle01"), nullptr, { 7965.92, 7966.17, SF + D2, SF + D2 + .28, 2070.06, 2070.22 }, 1, 0, EFit::Fit, 0, false, -1, ERoomId::Janitor },
		{ TEXT("jan-bottle-2"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Bottle02"), nullptr, { 7965.92, 7966.17, SF + D2, SF + D2 + .25, 2070.26, 2070.42 }, 1, 0, EFit::Fit, 10, false, -1, ERoomId::Janitor },
		{ TEXT("jan-bottle-3"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Bottle03"), nullptr, { 7965.92, 7966.17, SF + D2, SF + D2 + .29, 2070.46, 2070.62 }, 1, 0, EFit::Fit, -8, false, -1, ERoomId::Janitor },
		{ TEXT("jan-can-1"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Can01"), nullptr, { 7965.90, 7966.20, SF + D3, SF + D3 + .22, 2070.70, 2070.90 }, 1, 0, EFit::Fit, 0, false, -1, ERoomId::Janitor },
		{ TEXT("jan-can-2"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Can02"), nullptr, { 7965.90, 7966.20, SF + D3, SF + D3 + .20, 2070.94, 2071.14 }, 1, 0, EFit::Fit, 15, false, -1, ERoomId::Janitor },
		{ TEXT("jan-rolls-1"), TEXT("/Game/SaroToiletV2/Meshes/SM_SaroToiletV2_Paper"), nullptr, { 7965.90, 7966.12, SF + D1, SF + D1 + .13, 2070.10, 2070.26 }, 1, 0, EFit::Fit, 0, false, -1, ERoomId::Janitor },
		{ TEXT("jan-rolls-2"), TEXT("/Game/SaroToiletV2/Meshes/SM_SaroToiletV2_Paper"), nullptr, { 7965.90, 7966.12, SF + D1, SF + D1 + .13, 2070.30, 2070.46 }, 1, 0, EFit::Fit, 20, false, -1, ERoomId::Janitor },
		{ TEXT("jan-bucket"), TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Bucket01"), TEXT("/Game/SaroToiletV2/Meshes/SM_SaroToiletV2_Bucket"), { 7965.84, 7966.26, SF + D0, SF + D0 + .32, 2070.55, 2070.95 }, 1, 0, EFit::Fit, 0, false, -1, ERoomId::Janitor },
		{ TEXT("jan-carton"), Carton(1), RecBox(5), { 7965.82, 7966.28, SF + D4, SF + D4 + .25, 2070.20, 2070.75 }, 1, 0, EFit::Fit, 3, false, -1, ERoomId::Janitor },
		// ---- the restroom hall (SF): its dead end
		{ TEXT("hall-ext-bracket"), Bracket, nullptr, { 7972.225, 7972.375, SF + .72, SF + 1.32, 2072.08, 2072.135 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Hall },
		{ TEXT("hall-ext"), Extinguisher, ExtinguisherOwn, { 7972.18, 7972.42, SF + .53, SF + 1.05, 2071.903, 2072.127 }, 0, -1, EFit::Fit, 0, false, -1, ERoomId::Hall },
		{ TEXT("hall-bin"), TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_TrashCan"), nullptr, { 7970.74, 7971.24, SF, SF + .60, 2071.60, 2072.10 }, 1, 0, EFit::Fit, 0, true, -1, ERoomId::Hall },
		// ---- the parts room (BAY), pshared-: what stands the same in the d319 layout and the staff room's (wave 4, claude/staffroom-20261208,
		//      s47.look.StaffRoom): shelving on exactly that layout's two rack footprints (parts-north x 7969.87..7972.83, z 2087.045..the
		//      north wall; parts-east x 7972.47..the east wall, z 2079.17..2083.43), their goods, the south wall's extinguisher (clear of the
		//      CORE RETURNS cage at x 7970.20..7971.40), the joists and the conduit. FS47MidnightBackrooms::DressPartsShared places them.
		{ TEXT("pshared-shelving-n1"), Shelving, nullptr, { 7969.87, 7971.35, BAY, BAY + 2.0, 2087.045, 2087.855 }, 0, -1, EFit::Native, 0, true, -1, ERoomId::Parts },
		{ TEXT("pshared-shelving-n2"), Shelving, nullptr, { 7971.35, 7972.83, BAY, BAY + 2.0, 2087.045, 2087.855 }, 0, -1, EFit::Native, 0, true, -1, ERoomId::Parts },
		{ TEXT("pshared-n1-relays"), Relays, nullptr, { 7970.27, 7970.95, BAY + D1, BAY + D1 + .34, 2087.32, 2087.81 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-n1-fuses"), Fuses, nullptr, { 7970.27, 7970.95, BAY + D2, BAY + D2 + .34, 2087.32, 2087.81 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-n1-box-a"), RecBox(0), nullptr, { 7970.05, 7970.55, BAY + D3, BAY + D3 + .30, 2087.33, 2087.80 }, 0, -1, EFit::Fit, 3, false, -1, ERoomId::Parts },
		{ TEXT("pshared-n1-box-c"), RecBox(2), nullptr, { 7970.65, 7971.15, BAY + D3, BAY + D3 + .26, 2087.33, 2087.80 }, 0, -1, EFit::Fit, -4, false, -1, ERoomId::Parts },
		// (n2 stands 0.20 further east than in the first 3A: centred in its half of the footprint, x 7971.46..7972.72 at 1.26 m)
		{ TEXT("pshared-n2-fuses"), Fuses, nullptr, { 7971.75, 7972.43, BAY + D1, BAY + D1 + .34, 2087.32, 2087.81 }, 0, -1, EFit::Native, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-n2-box-b"), RecBox(1), nullptr, { 7971.55, 7972.05, BAY + D2, BAY + D2 + .30, 2087.33, 2087.80 }, 0, -1, EFit::Fit, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-n2-box-d"), RecBox(3), nullptr, { 7972.15, 7972.65, BAY + D2, BAY + D2 + .28, 2087.33, 2087.80 }, 0, -1, EFit::Fit, 5, false, -1, ERoomId::Parts },
		{ TEXT("pshared-n2-box-e"), RecBox(4), nullptr, { 7971.60, 7972.60, BAY + D0, BAY + D0 + .38, 2087.33, 2087.80 }, 0, -1, EFit::Fit, 0, false, -1, ERoomId::Parts },
		// (the east footprint is 0.48 deep: the stocked shelf, 0.514 at its own size, is fitted into it)
		{ TEXT("pshared-stocked-e"), Stocked, nullptr, { 7972.47, 7972.95, BAY, BAY + 2.3, 2079.95, 2083.10 }, -1, 0, EFit::Fit, 0, true, -1, ERoomId::Parts },
		{ TEXT("pshared-ext-bracket"), Bracket, nullptr, { 7969.225, 7969.375, BAY + .72, BAY + 1.32, 2078.04, 2078.095 }, 0, 1, EFit::Native, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-ext"), Extinguisher, ExtinguisherOwn, { 7969.18, 7969.42, BAY + .53, BAY + 1.05, 2078.048, 2078.272 }, 0, 1, EFit::Fit, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-joist-1"), Joist, nullptr, { 7965.78, 7972.95, 9.875, 10.075, 2079.35, 2079.45 }, 0, 1, EFit::Stretch, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-joist-2"), Joist, nullptr, { 7965.78, 7972.95, 9.875, 10.075, 2083.65, 2083.75 }, 0, 1, EFit::Stretch, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-joist-3"), Joist, nullptr, { 7965.78, 7972.95, 9.875, 10.075, 2087.15, 2087.25 }, 0, 1, EFit::Stretch, 0, false, -1, ERoomId::Parts },
		{ TEXT("pshared-conduit"), Conduit, nullptr, { 7966.20, 7971.20, 9.995, 10.075, 2080.36, 2080.58 }, 0, 1, EFit::Native, 0, false, -1, ERoomId::Parts },
		// ---- the parts room, parts-: the d319 layout's own (the staff room has its lockers and time clock there instead)
		{ TEXT("parts-shelving-ne"), Shelving, nullptr, { 7972.37, 7972.95, BAY, BAY + 2.0, 2085.62, 2086.88 }, -1, 0, EFit::Native, 0, true, -1, ERoomId::Parts },
		{ TEXT("parts-ne-relays"), Relays, nullptr, { 7972.42, 7972.91, BAY + D1, BAY + D1 + .34, 2085.91, 2086.59 }, -1, 0, EFit::Native, 0, false, -1, ERoomId::Parts },
		{ TEXT("parts-ne-fuses"), Fuses, nullptr, { 7972.42, 7972.91, BAY + D2, BAY + D2 + .34, 2085.91, 2086.59 }, -1, 0, EFit::Native, 0, false, -1, ERoomId::Parts },
		{ TEXT("parts-ne-box-g"), RecBox(6), nullptr, { 7972.45, 7972.90, BAY + D3, BAY + D3 + .28, 2085.75, 2086.20 }, -1, 0, EFit::Fit, -3, false, -1, ERoomId::Parts },
		// ---- the service bay (BAY): an extinguisher by the roll-up door (its compressor, drum, bench and lift are the station's: wave 3B)
		{ TEXT("bay-ext-bracket"), Bracket, nullptr, { 7982.345, 7982.40, BAY + .72, BAY + 1.32, 2085.225, 2085.375 }, -1, 0, EFit::Native, 0, false, -1, ERoomId::Bay },
		{ TEXT("bay-ext"), Extinguisher, ExtinguisherOwn, { 7982.168, 7982.392, BAY + .53, BAY + 1.05, 2085.18, 2085.42 }, -1, 0, EFit::Fit, 0, false, -1, ERoomId::Bay },
		// ---- the yard: the wall pack over the receiving door (its lamp follows the station's power; S47MidnightBackrooms)
		{ TEXT("yard-wallpack"), TEXT("/Game/Signal47/Art/ExteriorFixtures/SM_Exterior_WallPack"), nullptr, { 7965.36, 7965.582, SF + 2.41, SF + 2.71, 2075.82, 2076.18 }, -1, 0, EFit::Native, 0, false, -1, ERoomId::Yard },
	};

	// The ways the clerk and the hunter use, each with its walls (or a fixed obstacle as today) across it and the width it needs.
	struct FRouteDef { FRoute R; double Lo, Hi; ERoomId Room; };
	const FRouteDef Routes[] = {
		// the stockroom from the shop door to the receiving door, between the stock rack's front (2073.01) and the north wall
		{ { TEXT("stockroom: shop door to receiving door (z 2075.9)"), { 7972.25, 2075.90 }, { 7966.55, 2075.90 }, 1.2 }, 2073.01, 2077.91, ERoomId::Stock },
		// the stair's foot to the receiving door, between the west wall and the stockroom's east wall
		{ { TEXT("stockroom: stair foot to receiving door (x 7967.82)"), { 7967.82, 2077.26 }, { 7967.82, 2076.00 }, 1.2 }, 7965.76, 7972.95, ERoomId::Stock },
		// the parts room from the stair top to door 6, between the stair wall and the north wall (the old island stood in it)
		{ { TEXT("parts room: stair top to door 6 (z 2084.48)"), { 7967.82, 2084.48 }, { 7972.27, 2084.48 }, 1.2 }, 2078.04, 2087.855, ERoomId::Parts },
		// door 6's inner approach between the two new east shelves
		{ { TEXT("parts room: door 6 approach (z 2084.48)"), { 7971.40, 2084.48 }, { 7972.95, 2084.48 }, 1.25 }, 2078.04, 2087.855, ERoomId::Parts },
		// the stair top down to the stair (x 7967.82)
		{ { TEXT("parts room: stair top (x 7967.82)"), { 7967.82, 2084.48 }, { 7967.82, 2079.08 }, 1.2 }, 7965.76, 7972.95, ERoomId::Parts },
		// the hall to its dead end past washroom 2 (x 7971.6), between the washrooms' panels and the shop wall
		{ { TEXT("hall: door 3 to the dead end (x 7971.6)"), { 7971.60, 2067.48 }, { 7971.60, 2071.95 }, .9 }, 7970.67, 7972.975, ERoomId::Hall },
		// the janitor closet from its door to the mop hook (x 7966.63), between the west wall and the washrooms' back
		{ { TEXT("janitor: door to mop hook (x 7966.63)"), { 7966.63, 2072.10 }, { 7966.63, 2066.40 }, .9 }, 7965.76, 7968.36, ERoomId::Janitor },
		// the bay along its east wall from the breaker to the roll-up door's north end
		{ { TEXT("bay: breaker to the gate's north end (x 7981.6)"), { 7981.60, 2080.20 }, { 7981.60, 2085.60 }, 1.2 }, 7973.20, 7982.40, ERoomId::Bay },
	};
	// Places no floor item may stand on (three x0, x1, z0, z1)
	struct FClear { const TCHAR* Name; double X0, X1, Z0, Z1; };
	const FClear Clears[] = {
		{ TEXT("receiving door, 1.5 m inside"), 7965.76, 7967.26, 2075.25, 2076.75 },
		{ TEXT("stockroom centre"), 7967.20, 7972.00, 2073.30, 2075.50 },
		{ TEXT("stair foot and flight"), 7967.18, 7968.45, 2076.90, 2078.90 },
		{ TEXT("stair top landing"), 7966.90, 7968.70, 2078.04, 2079.30 },
		{ TEXT("stockroom door swing (door 2)"), 7971.66, 7973.01, 2075.135, 2076.485 },
		{ TEXT("parts room door swing (door 6)"), 7971.76, 7973.01, 2083.855, 2085.105 },
		{ TEXT("janitor door swing (door 7)"), 7966.20, 7967.06, 2072.20, 2073.06 },
		{ TEXT("staff room half (wave 4, kept clear)"), 7965.76, 7969.30, 2079.60, 2087.85 },
		{ TEXT("rack marks: cola, crackers, batteries stands"), 7967.42, 7970.56, 2073.95, 2074.45 },
		{ TEXT("hunter stand: stockroom door, inside"), 7972.05, 7972.45, 2075.61, 2076.01 },
		{ TEXT("hunter stand: receiving door, inside"), 7966.35, 7966.75, 2075.80, 2076.20 },
		{ TEXT("hunter stand: parts room door, inside"), 7972.07, 7972.47, 2084.28, 2084.68 },
		{ TEXT("hunter stand: janitor door, stockroom side"), 7966.55, 7966.95, 2072.75, 2073.15 },
		{ TEXT("hunter stand: janitor closet, inside"), 7966.50, 7966.90, 2070.90, 2071.30 },
		{ TEXT("hunter stand: washroom 2, hall"), 7971.10, 7971.50, 2070.37, 2070.77 },
		{ TEXT("BackRampLow, BackRampHigh"), 7967.57, 7968.07, 2077.01, 2079.33 },
		{ TEXT("BackEntry, BackAisle"), 7970.63, 7971.15, 2084.23, 2084.73 },
		{ TEXT("switch stand: LightStock"), 7971.89, 7972.39, 2076.40, 2076.90 },
		{ TEXT("switch stand: LightHall"), 7971.89, 7972.39, 2067.90, 2068.40 },
		{ TEXT("switch stand: LightParts"), 7971.89, 7972.39, 2085.03, 2085.53 },
		{ TEXT("switch stand: LightJanitor"), 7966.99, 7967.49, 2071.15, 2071.65 },
		{ TEXT("sink front"), 7966.39, 7966.85, 2069.18, 2069.68 },
		{ TEXT("mop hook"), 7966.98, 7967.58, 2066.15, 2066.90 },
		{ TEXT("breaker (ShopBreaker)"), 7981.80, 7982.40, 2079.80, 2080.60 },
	};
	bool OnFloor(const FItem& I) { return I.On < 0 && I.Box.Y0 - FloorOf(I.Room) < 1.9; }
	bool Overlap(double A0, double A1, double B0, double B1) { return A0 < B1 && B0 < A1; }

	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }
}
namespace SMD = S47MidnightDressingLocal;

const TCHAR* S47MidnightDressing::Name(EPart P)
{
	switch (P)
	{
	case EPart::Emergency: return TEXT("Emergency");
	case EPart::Lockers: return TEXT("Lockers");
	case EPart::TimeClock: return TEXT("TimeClock");
	case EPart::Janitor: return TEXT("Janitor");
	case EPart::Backroom:
	case EPart::Count:
		break;
	}
	return TEXT("Backroom");
}

bool S47MidnightDressing::Wanted(EPart P)
{
	static IConsoleVariable* const Master = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels"));
	return S47CalicheLift::OnAt(S47CalicheLift::StrengthOf(Master ? Master->GetFloat() : 1.f, SMD::SwitchOf(P).GetValueOnGameThread()));
}

bool S47MidnightDressing::Toggle(EPart P)
{
	IConsoleVariable* V = SMD::SwitchOf(P).AsVariable();
	const bool bOn = V->GetFloat() < .5f;
	V->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

float S47MidnightDressing::LumenScale()
{
	const float V = SMD::CvLumens.GetValueOnGameThread();
	return FMath::IsFinite(V) ? FMath::Clamp(V, 0.f, 8.f) : 1.f;
}

UStaticMeshComponent* S47MidnightDressing::MakeRackMop(AActor* Owner, double ShopFloor)
{
	UStaticMesh* Found = Owner ? Mesh(TEXT("/Game/CalicheService/Lift/JanitorKit/SM_CalicheLift_JK_Mop")) : nullptr;
	if (!Found) return nullptr;
	auto* C = NewObject<UStaticMeshComponent>(Owner);
	Owner->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Owner->GetRootComponent());
	C->SetStaticMesh(Found);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	C->SetWorldLocationAndRotation(S47Three::ToUE(7967.28, ShopFloor, 2066.191), FRotator::ZeroRotator);
	return C;
}

UStaticMesh* S47MidnightDressing::Mesh(const TCHAR* Package)
{
	if (!Package || !FPackageName::DoesPackageExist(Package)) return nullptr;
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *(FString(Package) + TEXT(".") + FPackageName::GetShortName(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
#if WITH_EDITOR
	// A3: an editor build compiles meshes after load; finish it here rather than leave the item out (the game cooks them built)
	if (M && M->IsCompiling()) { TArray<UStaticMesh*> Pending = { M }; FStaticMeshCompilingManager::Get().FinishCompilation(Pending); }
#endif
	return M && !M->IsCompiling() ? M : nullptr;
}

double S47MidnightDressing::YawFor(double Dx, double Dz) { return FMath::RadiansToDegrees(FMath::Atan2(-Dx, Dz)); }

bool S47MidnightDressing::FitInto(const FBox& Local, const FBox3& T, double Dx, double Dz, EFit Fit, FVector& Scale, FVector& Pivot)
{
	if (!Local.IsValid) return false;
	const FVector Size = Local.GetSize().ComponentMax(FVector(.1));
	const FVector TMin(T.X0 * 100., T.Z0 * 100., T.Y0 * 100.), TMax(T.X1 * 100., T.Z1 * 100., T.Y1 * 100.);
	const FVector Want = TMax - TMin;
	if (Want.GetMin() <= 0.) return false;
	switch (Fit)
	{
	case EFit::Fit: Scale = FVector(FMath::Min3(Want.X / Size.X, Want.Y / Size.Y, Want.Z / Size.Z)); break;
	case EFit::Stretch: Scale = Want / Size; break;
	case EFit::Native: Scale = FVector::OneVector; break;
	}
	const FVector Lo = Local.Min * Scale, Hi = Local.Max * Scale;
	auto Along = [](double D, double Min, double Max, double L, double H)
	{
		return D > .5 ? Min - L : D < -.5 ? Max - H : (Min + Max) * .5 - (L + H) * .5;
	};
	Pivot = FVector(Along(Dx, TMin.X, TMax.X, Lo.X, Hi.X), Along(Dz, TMin.Y, TMax.Y, Lo.Y, Hi.Y), TMin.Z - Lo.Z);
	return true;
}

UStaticMeshComponent* S47MidnightDressing::Place(AActor* Owner, UStaticMesh* M, const FBox3& Target, double Dx, double Dz, EFit Fit, double Turn)
{
	if (!Owner || !M) return nullptr;
	const FRotator Rot(0, YawFor(Dx, Dz) + Turn, 0);
	const FBox Local = M->GetBoundingBox().TransformBy(FTransform(Rot));
	FVector Scale, Pivot;
	if (!FitInto(Local, Target, Dx, Dz, Fit, Scale, Pivot)) return nullptr;
	// (FitInto's scale is along the world's axes; a quarter turn swaps the mesh's own x and y: Stretch is used only square to the walls)
	if (FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Rot.Yaw))) > .7) Scale = FVector(Scale.Y, Scale.X, Scale.Z);
	auto* C = NewObject<UStaticMeshComponent>(Owner);
	Owner->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Owner->GetRootComponent());
	C->SetStaticMesh(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetHiddenInGame(true); // (shown by its swap when the switch says so)
	C->RegisterComponent();
	C->SetWorldTransform(FTransform(Rot, Pivot, Scale));
	return C;
}

double S47MidnightDressing::ShopLumensPerM2()
{
	// town.json gasInsideTubes, the seven lamps in the shop's room facing down: 175 162 143 159 113 120 100
	constexpr double ShopTubes = 175. + 162. + 143. + 159. + 113. + 120. + 100.;
	constexpr double ExposureLamps = .6;               // gas_look.json exposure.lamps
	constexpr double ShopFloor = (7982.8 - 7973.2) * (2077.78 - 2066.2);
	return ShopTubes * ExposureLamps / ShopFloor;
}

float S47MidnightDressing::RoomLumens(double FloorM2, int32 Tubes)
{
	constexpr double PaleRooms = .8;
	if (!(FloorM2 > 0.) || Tubes < 1) return 30.f;
	return float(FMath::Max(30., ShopLumensPerM2() * PaleRooms * FloorM2 / Tubes));
}

FVector4 S47MidnightDressing::CubeTiling(const FVector& SizeM, const FVector& MinM, double TileM)
{
	if (!(TileM > 0.)) return FVector4(0, 0, 1, 1);
	const bool bSlab = SizeM.Z <= FMath::Min(SizeM.X, SizeM.Y);
	double U, V, U0, V0;
	if (bSlab) { U = SizeM.X; V = SizeM.Y; U0 = MinM.X; V0 = MinM.Y; }
	else if (SizeM.X >= SizeM.Y) { U = SizeM.X; V = SizeM.Z; U0 = MinM.X; V0 = MinM.Z; }
	else { U = SizeM.Y; V = SizeM.Z; U0 = MinM.Y; V0 = MinM.Z; }
	auto Frac = [](double X) { return X - FMath::FloorToDouble(X); };
	return FVector4(Frac(U0 / TileM), Frac(V0 / TileM), U / TileM, V / TileM);
}

double S47MidnightDressing::TileSpan(const TCHAR* Material)
{
	// Tom's spans: gs_tex.py block()/stucco() 6.0 m, ceiling() 4.8768 m, the roof's 'cube' 4.0 m and the concrete's 3.0 m (gas_station.py)
	struct FSpan { const TCHAR* Name; double Span; };
	static const FSpan Spans[] = { { TEXT("InBlock"), 6.0 }, { TEXT("Block"), 6.0 }, { TEXT("Stucco"), 6.0 }, { TEXT("Ceiling"), 4.8768 },
		{ TEXT("Roof"), 4.0 }, { TEXT("ConcreteClean"), 3.0 } };
	if (!Material) return 0.;
	for (const FSpan& S : Spans) if (FCString::Strcmp(S.Name, Material) == 0) return S.Span;
	return 0.;
}

TConstArrayView<S47MidnightDressing::FItem> S47MidnightDressing::BackroomItems() { return MakeArrayView(SMD::Items); }

TConstArrayView<S47MidnightDressing::FRoute> S47MidnightDressing::KeptRoutes()
{
	static TArray<FRoute> List;
	if (List.IsEmpty()) for (const SMD::FRouteDef& D : SMD::Routes) List.Add(D.R);
	return List;
}

double S47MidnightDressing::ClearWidth(const FRoute& R)
{
	const SMD::FRouteDef* Def = nullptr;
	for (const SMD::FRouteDef& D : SMD::Routes) if (FCString::Strcmp(D.R.Name, R.Name) == 0) Def = &D;
	if (!Def) return 0.;
	const bool bAlongX = FMath::Abs(R.A.X - R.B.X) > FMath::Abs(R.A.Y - R.B.Y);
	const double C = bAlongX ? R.A.Y : R.A.X;
	const double S0 = bAlongX ? FMath::Min(R.A.X, R.B.X) : FMath::Min(R.A.Y, R.B.Y), S1 = bAlongX ? FMath::Max(R.A.X, R.B.X) : FMath::Max(R.A.Y, R.B.Y);
	double Lo = Def->Lo, Hi = Def->Hi;
	for (const FItem& I : SMD::Items)
	{
		if (!SMD::OnFloor(I) || I.Room != Def->Room) continue;
		const double A0 = bAlongX ? I.Box.X0 : I.Box.Z0, A1 = bAlongX ? I.Box.X1 : I.Box.Z1;
		if (!SMD::Overlap(A0, A1, S0, S1)) continue;
		const double P0 = bAlongX ? I.Box.Z0 : I.Box.X0, P1 = bAlongX ? I.Box.Z1 : I.Box.X1;
		if (P1 <= C) Lo = FMath::Max(Lo, P1);
		else if (P0 >= C) Hi = FMath::Min(Hi, P0);
		else return 0.;
	}
	return FMath::Max(0., Hi - Lo);
}

// ---------- the swap ----------
// A5: everything back as it was when the owner goes without Stop
S47MidnightDressing::FSwap::~FSwap()
{
	// (not while the collector runs or the engine exits: the owner then goes with the world, and touching components is unsafe)
	if (!IsEngineExitRequested() && !IsGarbageCollecting()) End();
	// (MODELS5 review: at engine exit the list is left alone; nothing steps it any more)
	if (bRegistered && !IsEngineExitRequested()) SMD::Live().Remove(this);
}

void S47MidnightDressing::FSwap::Begin(AS47Web* InWeb, const TCHAR* InArea)
{
	End();
	Web = InWeb;
	Area = InArea ? InArea : TEXT("");
	SMD::Live().AddUnique(this);
	bRegistered = true;
}

int32 S47MidnightDressing::FSwap::Group() { return Groups.AddDefaulted(); }
void S47MidnightDressing::FSwap::Old(int32 G, USceneComponent* C, bool bKeepCollision)
{
	if (!C || !Groups.IsValidIndex(G)) return;
	Groups[G].Olds.Add(C);
	if (!bKeepCollision) if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C)) Groups[G].Drops.Add({ P, uint8(P->GetCollisionEnabled()) });
}
void S47MidnightDressing::FSwap::New(int32 G, USceneComponent* C) { if (C && Groups.IsValidIndex(G)) { Groups[G].News.Add(C); C->SetHiddenInGame(true); Applied = -1; } }
void S47MidnightDressing::FSwap::NewSolid(int32 G, UPrimitiveComponent* C)
{
	if (!C || !Groups.IsValidIndex(G)) return;
	New(G, C);
	Groups[G].Solids.Add({ C, uint8(C->GetCollisionEnabled()) });
}
void S47MidnightDressing::FSwap::OldRect(int32 G, const FString& Id) { if (Groups.IsValidIndex(G)) Groups[G].OldRects.Add(Id); }
void S47MidnightDressing::FSwap::NewRect(int32 G, const FString& Id) { if (Groups.IsValidIndex(G)) { Groups[G].NewRects.Add(Id); Applied = -1; } }
void S47MidnightDressing::FSwap::NewLight(int32 G, ULocalLightComponent* L, float BaseLumens)
{
	if (!L || !Groups.IsValidIndex(G)) return;
	New(G, L);
	Lights.Add({ L, BaseLumens });
	LumensApplied = -1.f;
}
void S47MidnightDressing::FSwap::Surface(int32 G, UPrimitiveComponent* C, int32 Slot, UMaterialInterface* OldMaterial, UMaterialInterface* NewMaterial)
{
	if (!C || !NewMaterial || !Groups.IsValidIndex(G)) return;
	Groups[G].Surfs.Add({ C, Slot, OldMaterial, NewMaterial });
	Applied = -1;
}

int32 S47MidnightDressing::FSwap::ReadyGroups() const
{
	int32 N = 0;
	for (const FGroup& G : Groups) N += G.Ready() ? 1 : 0;
	return N;
}
int32 S47MidnightDressing::FSwap::NewParts() const
{
	int32 N = 0;
	for (const FGroup& G : Groups) N += G.News.Num();
	return N;
}

void S47MidnightDressing::FSwap::Apply(bool bOn)
{
	const FName Hidden = S47CalicheLift::HiddenOldTag();
	TArray<FS47Rect>* Rects = Web.IsValid() && !Area.IsEmpty() ? &Web->CollidersMutable(Area) : nullptr;
	auto SetRects = [Rects](const TArray<FString>& Ids, bool bEnabled)
	{
		if (Rects) for (FS47Rect& R : *Rects) if (Ids.Contains(R.Id)) R.bEnabled = bEnabled;
	};
	for (FGroup& G : Groups)
	{
		if (!G.Ready()) continue;
		for (const auto& C : G.Olds) if (USceneComponent* O = C.Get())
		{
			O->SetHiddenInGame(bOn);
			const bool bDropped = G.Drops.ContainsByPredicate([O](const FGroup::FDrop& D) { return D.C.Get() == O; });
			if (bOn && !bDropped) O->ComponentTags.AddUnique(Hidden); else O->ComponentTags.Remove(Hidden);
		}
		for (const FGroup::FDrop& D : G.Drops) if (UPrimitiveComponent* P = D.C.Get())
			P->SetCollisionEnabled(bOn ? ECollisionEnabled::NoCollision : ECollisionEnabled::Type(D.Was));
		for (const auto& C : G.News) if (USceneComponent* N = C.Get()) N->SetHiddenInGame(!bOn);
		for (const FGroup::FDrop& D : G.Solids) if (UPrimitiveComponent* P = D.C.Get())
			P->SetCollisionEnabled(bOn ? ECollisionEnabled::Type(D.Was) : ECollisionEnabled::NoCollision);
		SetRects(G.OldRects, !bOn);
		SetRects(G.NewRects, bOn);
		for (const FGroup::FSurf& S : G.Surfs) if (UPrimitiveComponent* P = S.C.Get()) P->SetMaterial(S.Slot, bOn ? S.Now.Get() : S.Was.Get());
	}
	Applied = bOn ? 1 : 0;
}

void S47MidnightDressing::FSwap::Step()
{
	const bool bOn = Wanted(Part);
	if (Applied != (bOn ? 1 : 0))
	{
		Apply(bOn);
		UE_LOG(LogS47MidnightDressing, Display, TEXT("S47: backrooms 3a: %s %s (s47.look.GasModels x .%s): %d of %d groups have their new parts, %d new parts"),
			Name(Part), bOn ? TEXT("on") : TEXT("off"), Name(Part), ReadyGroups(), Groups.Num(), NewParts());
	}
	const float Trim = LumenScale();
	if (Trim != LumensApplied)
	{
		for (const FLight& L : Lights) if (ULocalLightComponent* C = L.L.Get()) C->SetIntensity(L.Base * Trim);
		LumensApplied = Trim;
	}
}

void S47MidnightDressing::FSwap::End()
{
	if (Applied == 1) Apply(false);
	Groups.Reset();
	Lights.Reset();
	Web.Reset();
	Area.Reset();
	Applied = -1;
	LumensApplied = -1.f;
	if (bRegistered) { SMD::Live().Remove(this); bRegistered = false; }
}

void S47MidnightDressing::StepAll()
{
	const TArray<FSwap*> Now = SMD::Live();
	for (FSwap* S : Now) if (S) S->Step();
}

int32 S47MidnightDressing::LiveSwaps(EPart P, int32& Showing)
{
	int32 N = 0;
	Showing = 0;
	for (const FSwap* S : SMD::Live())
		if (S && S->Kind() == P && S->NewParts() > 0) { ++N; Showing += S->Shows() ? 1 : 0; }
	return N;
}

// ---------- self-test (the pure parts) ----------
bool S47MidnightDressing::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s backrooms 3a: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels.Backroom")) && IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels.Emergency"))
		&& IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.BackroomLumens")), TEXT("the switches .Backroom and .Emergency and the lumen trim are registered"));
	// MODELS5: the wave-5 swaps' switches, each its own name
	Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels.Lockers")) && IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels.TimeClock"))
		&& IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasModels.Janitor")) && FCString::Strcmp(Name(EPart::Lockers), TEXT("Lockers")) == 0
		&& FCString::Strcmp(Name(EPart::TimeClock), TEXT("TimeClock")) == 0 && FCString::Strcmp(Name(EPart::Janitor), TEXT("Janitor")) == 0,
		TEXT("MODELS5: the switches .Lockers, .TimeClock and .Janitor are registered under their names"));
	// MODELS5: an emergency head aimed (exit_light.json limits): ahead and 30 down as asked; a target 90 degrees aside stops at 70; one
	// overhead stops 15 up; one under the unit stops 55 down; the head's rest +Y turned by the aim points along the asked direction
	{
		using B = FS47MidnightBackrooms;
		bool bAim = true;
		for (const double UnitYaw : { 0.0, -90.0, 90.0, 180.0 })
		{
			const FVector Front = FRotator(0, UnitYaw, 0).RotateVector(FVector(0, 1, 0)), Side = FRotator(0, UnitYaw, 0).RotateVector(FVector(1, 0, 0));
			const FVector Want = (Front * FMath::Cos(FMath::DegreesToRadians(30.0)) - FVector(0, 0, FMath::Sin(FMath::DegreesToRadians(30.0))) + Side * .3).GetSafeNormal();
			double Y = 0, P = 0;
			const bool bFree = B::EmergencyHeadAim(UnitYaw, Want * 250.0, Y, P);
			bAim &= bFree && B::EmergencyHeadQuat(UnitYaw, Y, P).RotateVector(FVector(0, 1, 0)).Equals(Want, 1e-6);
			bAim &= !B::EmergencyHeadAim(UnitYaw, Side * 100.0, Y, P) && FMath::IsNearlyEqual(FMath::Abs(Y), B::HeadYawLimit) && FMath::IsNearlyEqual(P, 0.0, 1e-9);
			bAim &= !B::EmergencyHeadAim(UnitYaw, Front + FVector(0, 0, 3), Y, P) && FMath::IsNearlyEqual(P, -B::HeadPitchUp);
			bAim &= !B::EmergencyHeadAim(UnitYaw, Front * .1 - FVector(0, 0, 3), Y, P) && FMath::IsNearlyEqual(P, B::HeadPitchDown);
		}
		Check(bAim, TEXT("MODELS5: an emergency head aims at its target within the modeller's limits (yaw 70, 15 up, 55 down), its lens along the aim"));
	}
	// MODELS5 (.Janitor): the closet's new floor things keep the closet's walk (KeptRoutes' janitor route, x 7966.63, 0.9 m): the
	// wet-floor sign (0.30 x 0.30 at 7967.95, 2066.75, turned 25: its corners within 0.21 m) and the broom's head against the south
	// wall (7967.66 +-0.313, 0.13 deep) leave the route's half-width clear to the west wall or the sink's block (7966.39)
	{
		const double Half = .45, Centre = 7966.63, Sign0 = 7967.95 - .2121, WestSink = 7966.39;
		Check(Sign0 - (Centre + Half) > 0. && Centre - Half - WestSink >= -.25 && Sign0 - WestSink >= .9 && 2066.145 + .131 < 2066.75 - .2121,
			FString::Printf(TEXT("MODELS5: the janitor route keeps %.2f m between the sink's block and the wet-floor sign (0.9 needed); the broom stays on the wall"), Sign0 - WestSink));
	}

	// yaw: a front toward +z is 0, +x is -90, -x 90, -z 180 (the east wing's and the records room's convention)
	auto Near = [](double A, double B) { return FMath::Abs(FMath::UnwindDegrees(A - B)) < 1e-6; };
	Check(Near(YawFor(0, 1), 0) && Near(YawFor(1, 0), -90) && Near(YawFor(-1, 0), 90) && Near(YawFor(0, -1), 180), TEXT("a front's yaw for +z, +x, -x, -z"));

	// FitInto: a 1.25 x 0.57 x 2.0 m shelf facing +x against the wall at x 10: its back on the wall, centred along z, on the floor
	{
		const FRotator Rot(0, YawFor(1, 0), 0);
		const FBox Local = FBox(FVector(-62.5, -28.5, 0), FVector(62.5, 28.5, 200)).TransformBy(FTransform(Rot));
		FVector S, P;
		const bool bFit = FitInto(Local, { 10, 10.58, 5, 7, 20, 21.26 }, 1, 0, EFit::Native, S, P);
		const FBox Placed(Local.Min * S + P, Local.Max * S + P);
		Check(bFit && S.Equals(FVector::OneVector) && FMath::IsNearlyEqual(Placed.Min.X, 1000., .01) && FMath::IsNearlyEqual(Placed.Min.Z, 500., .01)
			&& FMath::IsNearlyEqual((Placed.Min.Y + Placed.Max.Y) * .5, 2063., .01), TEXT("a shelf's back on its wall, centred, on its floor"));
		const bool bShrink = FitInto(Local, { 0, .29, 0, 1, 0, .63 }, 1, 0, EFit::Fit, S, P);
		const FBox Shrunk(Local.Min * S + P, Local.Max * S + P);
		Check(bShrink && FMath::IsNearlyEqual(S.X, .5, 1e-6) && Shrunk.Max.X <= 29.0001 && Shrunk.Max.Y <= 63.0001 && Shrunk.Max.Z <= 100.0001,
			TEXT("Fit: one scale, the whole mesh inside its box"));
	}

	// the light budget: the shop's density and each back room's tube
	{
		const double D = ShopLumensPerM2();
		Check(FMath::IsNearlyEqual(D, 5.246, .01), FString::Printf(TEXT("the shop's own downward density %.2f lm/m2 (972 lm x 0.6 over 111.2 m2)"), D));
		struct FRoomLight { const TCHAR* Room; double Floor; int32 Tubes; float Was; };
		const FRoomLight RoomsLit[] = { { TEXT("hall"), 2.305 * 5.99, 1, 335.f }, { TEXT("stockroom"), 7.215 * 5.645, 1, 475.f }, { TEXT("janitor"), 2.6 * 5.99, 1, 310.f },
			{ TEXT("washroom"), 2.2 * 2.24, 1, 175.f }, { TEXT("parts room"), 7.215 * 9.815, 2, 465.f } };
		FString Said;
		bool bDown = true;
		for (const FRoomLight& R : RoomsLit)
		{
			const float L = RoomLumens(R.Floor, R.Tubes);
			bDown &= L >= 30.f && L < R.Was;
			Said += FString::Printf(TEXT(" %s %.0f->%.0f lm (%.1f->%.1f lm/m2);"), R.Room, R.Was, L, R.Was * R.Tubes / R.Floor, L * R.Tubes / R.Floor);
		}
		Check(bDown, TEXT("each back-room tube under its d319 point light, at least 30 lm:") + Said);
	}

	// surfaces: a 9.1 m wall 5.34 m high at Tom's 6 m block span, and a 7.2 x 12 m floor slab at the concrete's 3 m
	{
		const FVector4 W = CubeTiling(FVector(9.1, .16, 5.34), FVector(7965.6, 2066.1, 4.05), 6.0);
		const FVector4 F = CubeTiling(FVector(7.2, 12.0, .8), FVector(7965.6, 2066.0, 4.6), 3.0);
		Check(FMath::IsNearlyEqual(W.Z, 9.1 / 6., 1e-6) && FMath::IsNearlyEqual(W.W, 5.34 / 6., 1e-6) && FMath::IsNearlyEqual(F.Z, 2.4, 1e-6) && FMath::IsNearlyEqual(F.W, 4.0, 1e-6)
			&& W.X >= 0 && W.X < 1 && F.Y >= 0 && F.Y < 1 && TileSpan(TEXT("InBlock")) == 6.0 && TileSpan(TEXT("Galv")) == 0.,
			TEXT("cube faces tiled at the station's spans (a wall along its length and up, a slab across its plan)"));
	}

	// the dressing: every floor item off the kept places, inside its room, and each route as wide as it needs
	{
		FString Hits;
		for (const FItem& I : BackroomItems())
		{
			if (!SMD::OnFloor(I)) continue;
			for (const SMD::FClear& Z : SMD::Clears)
				if (SMD::Overlap(I.Box.X0, I.Box.X1, Z.X0, Z.X1) && SMD::Overlap(I.Box.Z0, I.Box.Z1, Z.Z0, Z.Z1)) Hits += FString::Printf(TEXT(" %s in %s;"), I.Id, Z.Name);
		}
		Check(Hits.IsEmpty(), FString::Printf(TEXT("no floor item on the %d kept places (doors' swings, the receiving door's inside, the stockroom's centre, the stair, the staff room's half, the rack marks, the hunter's stands, the switches, sink, mop hook, breaker)%s"),
			int32(UE_ARRAY_COUNT(SMD::Clears)), *Hits));
		bool bOn = true;
		for (int32 K = 0; K < BackroomItems().Num(); ++K)
		{
			const FItem& I = BackroomItems()[K];
			bOn &= I.On < K && (I.On < 0 || BackroomItems()[I.On].Room == I.Room) && I.Box.X1 > I.Box.X0 && I.Box.Z1 > I.Box.Z0 && I.Box.Y1 > I.Box.Y0;
		}
		Check(bOn, TEXT("each item's box is real and a stacked item stands on an earlier one in its room"));
		FString Widths;
		bool bWide = true;
		for (const FRoute& R : KeptRoutes())
		{
			const double Width = ClearWidth(R);
			bWide &= Width >= R.Needed;
			Widths += FString::Printf(TEXT(" %s %.2f m (needs %.2f);"), R.Name, Width, R.Needed);
		}
		Check(bWide, TEXT("routes as wide as they need with the dressing:") + Widths);
		// DressPartsShared: what both parts-room layouts keep stands where the staff room (claude/staffroom-20261208) has room for it
		struct FFoot { double X0, X1, Z0, Z1; };
		const FFoot North{ 7969.87, 7972.83, 2087.045, 2087.855 }, East{ 7972.47, 7972.95, 2079.17, 2083.43 };
		const FFoot Lockers{ 7969.30, 7969.75, 2081.00, 2085.50 }, Cage{ 7970.20, 7971.40, 2078.04, 2078.70 };
		auto Inside = [](const FItem& I, const FFoot& F) { return I.Box.X0 >= F.X0 - 1e-6 && I.Box.X1 <= F.X1 + 1e-6 && I.Box.Z0 >= F.Z0 - 1e-6 && I.Box.Z1 <= F.Z1 + 1e-6; };
		auto Touches = [](const FItem& I, const FFoot& F) { return SMD::Overlap(I.Box.X0, I.Box.X1, F.X0, F.X1) && SMD::Overlap(I.Box.Z0, I.Box.Z1, F.Z0, F.Z1); };
		FString Out;
		int32 Shared = 0;
		const FItem* Key = nullptr;
		for (const FItem& I : BackroomItems())
		{
			if (FCString::Strncmp(I.Id, TEXT("pshared-"), 8) != 0) continue;
			if (!Key) Key = &I;
			++Shared;
			if (I.bBlock && !Inside(I, North) && !Inside(I, East)) Out += FString::Printf(TEXT(" %s off the rack footprints;"), I.Id);
			if (SMD::OnFloor(I) && (Touches(I, Lockers) || Touches(I, Cage))) Out += FString::Printf(TEXT(" %s on the lockers or the CORE RETURNS cage;"), I.Id);
		}
		Check(Key && FCString::Strcmp(Key->Id, TEXT("pshared-shelving-n1")) == 0 && Shared == 17 && Out.IsEmpty(),
			FString::Printf(TEXT("the %d shared parts-room items (key %s) stand on the staff room's two rack footprints, off its lockers and cage%s"), Shared, Key ? Key->Id : TEXT("none"), *Out));
	}
	return bOk;
}
