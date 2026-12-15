#include "S47MidnightStation.h"
#include "S47MidnightFootsteps.h"
#include "S47MidnightSpeech.h"
#include "S47MidnightReview.h"
#include "S47MidnightPaper.h"
#include "UnrealClient.h"
#if !UE_BUILD_SHIPPING
#include "S47MidnightShift.h"
#endif

#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Images/SImage.h"
#include "S47GameStyle.h"
#include "S47Image.h"
#include "Components/DecalComponent.h"
#include "S47OneStation.h"
#include "Components/LightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/TVariant.h"
#include "S47Audio.h"
#include "S47Radio.h"
#include "Engine/Texture2D.h"
#include "S47WebAudio.h"
#include "S47GasBayDoor.h"
#include "S47MidnightBackrooms.h"
#include "S47Main.h"
#include "S47MidnightShift.h"
#include "UnrealClient.h"
#include "S47MidnightCounter.h"
#include "S47MidnightRetail.h"
#include "S47StationDressing.h"
#include "S47MidnightPackaging.h"
#include "S47MidnightStoreLook.h"
#include "S47MidnightIsland.h" // PLAY-1208
#include "S47MidnightFocus.h"
#include "S47Props.h"
#include "S47CalicheFx.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47CalicheLift.h"
#include "S47MidnightDressing.h" // MODELS5: the mop's swap
#include "S47Obj.h"
#include "S47ThreatNavigation.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "S47Web.h"
#include "S47TripoCreature.h"
#include "S47MidnightWatch.h"
#include "S47MidnightCloserLook.h"
#include "S47MidnightHide.h"
#include "S47MidnightTurn.h" // S1 TrueForm
#include "S47MidnightGore.h" // S2 GORE
#include "S47MidnightBinPile.h" // BINPILE
#include "S47MidnightTraffic.h" // S4 TRAFFIC
#include "S47MidnightRestless.h" // S5 Restless
#include "S47MidnightGlimpse.h" // S6 Glimpses
#include "S47MidnightOdd.h" // S3 Odd
#include "S47MidnightDeathAnim.h" // DEATHANIM
#include "S47MidnightLocals40.h" // LOCALS40
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "S47MidnightTakeFx.h" // TAKE-FX
#include "S47Fx.h" // TAKE-FX route: -S47FxOff
#include "S47MidnightDressing.h" // MODELS5: the workshop's locker bank swaps its cube (s47.look.GasModels.Lockers)
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightStation, Log, All);

namespace
{
	// G-10 and G-11 (loop audit 7 Dec). Both are read each time they are used; 0 keeps d312 exactly.
	TAutoConsoleVariable<int32> CVarCalicheEchoNights(TEXT("s47.caliche.EchoNights"),1,
		TEXT("G-10: 1 the refuse-bin knock returns on night 7 and the occupant answers with the clerk's own punch and night-one orders; the tall clerk comes on night 3 and again on night 11, the second time behind the counter. 0 as d312 (knock night 3 only, tall clerk night 3 or 11 by seed)."));
	TAutoConsoleVariable<int32> CVarCalicheNight13Mirror(TEXT("s47.caliche.Night13Mirror"),1,
		TEXT("G-11: 1 on night 13 the day driver waits in station coveralls with a badge carrying the clerk's own DESK punch, and the roster result says so. 0 as d312."));
	// G-07 (loop audit 7 Dec, hunt chain). Read when the relief is decided and again at the closing gate.
	TAutoConsoleVariable<int32> CVarCalicheReliefCopyHunts(TEXT("s47.caliche.ReliefCopyHunts"),1,
		TEXT("G-07: 1 a relief signed in with the wrong badge stays standing in the dark service bay and starts the hunt from there, even when every copy at the till was stopped. 0 as d312 (the relief walks into the bay and is gone; only a line in the report)."));
	// Timecard chain (loop audit 7 Dec): G-05 and G-06 carry state between nights on the timecard. Read where they act; 0 keeps 58dc07172.
	TAutoConsoleVariable<int32> CVarCalicheWatcherNights(TEXT("s47.caliche.WatcherNights"),1,
		TEXT("G-05: 1 the red eyes by the road come every night without a knock, one step nearer (road, pump island, window, door) for each signed night the clerk looked at them; from night 7 only the station watch shows them, and the hunt starts where they stand. 0 as d312 (eyes on nights 1 and 2 only, by the road)."));
	TAutoConsoleVariable<int32> CVarCalicheCarryInjury(TEXT("s47.caliche.CarryInjury"),1,
		TEXT("G-06: 1 hits taken tonight leave a stiff shoulder on the timecard: next night starts with a lower health limit until the first-aid tin is used. 0 as d312 (full health every night)."));
	// G-13 (Tom 7 Dec, "Utvid men må ha slutt poenget/win state"). Read where it acts; 0 keeps the 13-night contract and its overtime.
	TAutoConsoleVariable<int32> CVarCalicheContractEnding(TEXT("s47.caliche.ContractEnding"),1,
		TEXT("G-13: 1 on night 10 the contract is extended to 15 shifts with a handover audit; night 14 brings back the knock, the tall clerk and the outage; ")
		TEXT("night 15 always ends in a hunt built from the contract (accounts closed, where the eyes stand, wrong badges, hunts survived) and the audit decides ")
		TEXT("between a clean handover and the day shift taken by whoever wears the clerk's punch. No overtime; a new contract instead. 0 as d312 (13 nights, then overtime)."));
	// CALICHE-SOUNDS-20261208 (Tom 8 Dec: a proper shop ding-dong, cars that honk for fuel, the night's sounds that work). Read each time.
	// PLAY-1208 (Tom's photo 6 after d319: two red dots beside the woman's head at the refuse container): the G-01 eyes on a served copy
	// were put at the figure's feet plus 1.58 m, but a rigged body's idle stands its head off that point (and a short one lower).
	TAutoConsoleVariable<int32> CVarCalicheEyesOnHead(TEXT("s47.caliche.EyesOnHead"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 the two red eyes on a rigged figure (G-01's served copy by the refuse hopper) sit on its head bone, in front of the face, the size of eyes; 0: d319, 1.58 m over its feet, 15 cm apart."));
	TAutoConsoleVariable<int32> CVarCalicheHuntTension(TEXT("s47.caliche.HuntTension"),1,
		TEXT("Night Shift D325: 1 adds Prepare->Hunt arc flicker, outage breaker-reset dread thump, and hunter gunshot agitation (8 s); 0 as before."));
	TAutoConsoleVariable<int32> CVarCalicheUvTells(TEXT("s47.caliche.UvTells"),1,
		TEXT("Night Shift D328: 1 enables inspecting Reyes's UV phosphor notes with E (+50 cents each) and diegetic UV/zoom counter reactions; 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheHuntLure(TEXT("s47.caliche.HuntLure"),1,
		TEXT("Night Shift D328: 1 lets the clerk ring the counter desk bell during a hunt to lure the hunter back to the till; 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheDeskRadio(TEXT("s47.caliche.DeskRadio"),1,
		TEXT("Night Shift D330: 1 enables the interactive spatial AM transceiver on the west checkout counter wing; 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheShopUpgrades(TEXT("s47.caliche.ShopUpgrades"),1,
		TEXT("Night Shift D330: 1 enables persisted shop upgrades (shells, brace wedge, forecourt alert, 365 nm bulb); 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheSounds(TEXT("s47.caliche.Sounds"),1,
		TEXT("1 the station's own made sounds (Scripts/make-caliche-sounds.py, staged in Audio/Raw/night): the door chime rings as a customer or a copy crosses the front door ")
		TEXT("(ding-dong in, one soft note out; never the hunter or the clerk), the driveway hose bell rings once per axle as the fleet car rolls in, the car idles, ")
		TEXT("arrives and pulls away where it is and honks (a tap, then a long blast) while the clerk keeps it waiting at the pump, the nozzle clicks off, the till rings ")
		TEXT("its drawer bell, the cooler hums with the shop's power, the hunter's footfalls are heard, and the outdoors is heard open on the forecourt and in the yard ")
		TEXT("(Night Shift traced the shop's walls once and then held the clerk indoors for good). 0 as d316 (sine beeps, a silent car and hunter, indoors everywhere)."));
	bool CalicheEchoNights() { return CVarCalicheEchoNights.GetValueOnGameThread()!=0; }
	bool CalicheNight13Mirror() { return CVarCalicheNight13Mirror.GetValueOnGameThread()!=0; }
	// G-05: the eyes only bolt when a close clerk has an unobstructed sightline (never through a shop wall or shut door).
	constexpr double WatcherDespawnReach=3.5;
	constexpr double WatcherSpawnClearance=.16;
	constexpr double WatcherSpawnMargin=.35;
	bool WatcherDespawnsForClerk(const FVector2D& ClerkAt,const FVector2D& WatcherAt,TFunctionRef<bool()> LineOfSightClear)
	{
		return FVector2D::DistSquared(ClerkAt,WatcherAt)<WatcherDespawnReach*WatcherDespawnReach && LineOfSightClear();
	}
	// Nudges a hunt spawn point out of any active blocker (including pump-island and its fixtures) past the hunter's path clearance.
	FVector2D ClearPointOfBlocks(FVector2D P,const TArray<FS47Rect>& InBlocks,double Clearance=WatcherSpawnClearance,double Margin=WatcherSpawnMargin)
	{
		for(int32 Pass=0;Pass<3;++Pass)
		{
			bool bMoved=false;
			for(const FS47Rect& R:InBlocks)
			{
				if(!R.bEnabled || P.X<R.MinX-Clearance || P.X>R.MaxX+Clearance || P.Y<R.MinZ-Clearance || P.Y>R.MaxZ+Clearance) continue;
				const double West=P.X-(R.MinX-Clearance), East=(R.MaxX+Clearance)-P.X;
				const double North=P.Y-(R.MinZ-Clearance), South=(R.MaxZ+Clearance)-P.Y;
				const double Least=FMath::Min(FMath::Min(West,East),FMath::Min(North,South));
				if(Least==West) P.X=R.MinX-Margin; else if(Least==East) P.X=R.MaxX+Margin; else if(Least==North) P.Y=R.MinZ-Margin; else P.Y=R.MaxZ+Margin;
				bMoved=true;
			}
			if(!bMoved) break;
		}
		return P;
	}
}

namespace S47MidnightYard
{
	constexpr double ShopFloor = 5.446;
	constexpr double FaceReachCm = 245., FaceMinDot = .78, ClerkEyeHeightM = 1.62;
	inline double AimDotUE(const FVector& EyeUE,const FVector& ForwardUE,const FVector& TargetUE)
	{
		return FVector::DotProduct((TargetUE-EyeUE).GetSafeNormal(),ForwardUE);
	}
	inline bool WithinAimConeUE(const FVector& EyeUE,const FVector& ForwardUE,const FVector& TargetUE,
		double MaxReachCm=FaceReachCm,double MinDot=FaceMinDot)
	{
		const FVector Delta=TargetUE-EyeUE;
		return Delta.SizeSquared()<=FMath::Square(MaxReachCm) && AimDotUE(EyeUE,ForwardUE,TargetUE)>=MinDot;
	}
	// Pure aim-priority check for WasteUse (Tie/Lift): suppresses a peripheral Marks[5]/bag cone hit when the clerk aims
	// more directly at a competing usable target (e.g. Carton at Marks[1] or WholesaleShelf).
	enum class EWaste : uint8 { Filling, Full, Carried, Parked, Tossing, Disposed };
	enum class EWasteUse : uint8 { None, Tie, Lift, Throw };
	inline bool WasteCandidateBeaten(const FVector& EyeUE,const FVector& ForwardUE,const FVector& WasteTargetUE,
		bool bCompetitorUsable,const FVector& CompetitorTargetUE)
	{
		return bCompetitorUsable && AimDotUE(EyeUE,ForwardUE,CompetitorTargetUE)>AimDotUE(EyeUE,ForwardUE,WasteTargetUE);
	}
	inline EWasteUse ResolveShopWasteUse(const FVector& EyeUE,const FVector& ForwardUE,bool bHandsFree,EWaste InWasteState,
		bool bWasteReachable,const FVector& WasteTargetUE,bool bBetterCompetitor)
	{
		if(!bHandsFree || !bWasteReachable) return EWasteUse::None;
		if(InWasteState==EWaste::Full)
		{
			if(!WithinAimConeUE(EyeUE,ForwardUE,WasteTargetUE)) return EWasteUse::None;
			return bBetterCompetitor ? EWasteUse::None : EWasteUse::Tie;
		}
		if(InWasteState==EWaste::Parked)
			return bBetterCompetitor ? EWasteUse::None : EWasteUse::Lift;
		return EWasteUse::None;
	}
	struct FMark { const TCHAR* Name; FVector Stand, Aim; };
	inline FVector ShelfRailNearestUE(const FMark& Mark,const FVector& EyeUE,const FVector& ForwardUE)
	{
		const FVector Point=S47Three::ToUE(Mark.Aim);
		const double Depth=FVector::DotProduct(Point-EyeUE,ForwardUE);
		const FVector Cursor=EyeUE+ForwardUE*Depth;
		return FVector(Point.X,FMath::Clamp(Cursor.Y,Point.Y-31.,Point.Y+31.),Point.Z);
	}
	const FMark Marks[] = {
		{TEXT("Counter"), {7981.15,ShopFloor,2071.55}, {7981.1,6.68,2070.12}},
		{TEXT("Carton"), {7980.55,ShopFloor,2075.05}, {7981.05,5.66,2075.7}},
		{TEXT("Shelf"), {7978.38,ShopFloor,2072.95}, {7977.62,6.80,2072.95}},
		{TEXT("Spill"), {7987.4,4.38,2057.0}, {7987.3,4.385,2055.85}},
		{TEXT("Litter"), {7978.2,ShopFloor,2067.7}, {7978.2,5.55,2068.45}},
		{TEXT("Bin"), {7980.75,ShopFloor,2075.76}, {7981.24,6.05,2076.86}},
		{TEXT("Front"), {7981.75,ShopFloor,2067.21}, {7983.02,6.55,2067.21}},
		{TEXT("Bay"), {7981.55,6.158,2083.1}, {7982.6,7.2,2083.1}},
		{TEXT("Cover"), {7974.18,6.158,2085.51}, {7974.22,7.12,2084.32}},
		{TEXT("PumpService"), {7991.55,4.5,2052.4}, {7992.5,5.49,2052.4}},
		{TEXT("PumpService2"), {7987.95,4.5,2052.4}, {7987.0,5.49,2052.4}},
		{TEXT("ForecourtWatch"), {7987.85,4.7,2063.65}, {7987.4,6.15,2063.65}}
	};
	// The east end of the third original gondola. Heights are the three authored decks.
	const FMark StockDisplay[] = {
		{TEXT("ShelfCola"), {7978.38,ShopFloor,2072.95}, {7977.62,ShopFloor+.76+.065,2072.95}},
		{TEXT("ShelfCrackers"), {7978.38,ShopFloor,2072.95}, {7977.62,ShopFloor+.44+.065,2072.95}},
		{TEXT("ShelfBatteries"), {7978.38,ShopFloor,2072.95}, {7977.62,ShopFloor+.12+.065,2072.95}}
	};
	static_assert(UE_ARRAY_COUNT(StockDisplay)==UE_ARRAY_COUNT(S47Products::Backstock) &&
		UE_ARRAY_COUNT(StockDisplay)==FS47MidnightRetail::RowCount);
	const FS47SaleProduct& StockProduct(int32 Row) { return S47Products::Get(S47Products::Backstock[Row]); }
	// s47.caliche.WholeShop: where each stocked section is worked from, in FS47MidnightShelves::Sections order; section 0 is the
	// grocery endcap above. Every mark is read from the station's collision blocks in Config/Props/town.json (gasStation, at
	// 7983.3441, 2064.9075): the three gondolas are blocks 28 to 30 (x 7975.22 to 7977.77, centres z 2068.75, 2070.85, 2072.95),
	// the west-wall cooler block 26 (front x 7974.03, z 2067.97 to 2071.43) and the south-wall rack block 33 (front z 2066.65,
	// x 7976.92 to 7978.28). Endcap aims sit .15 inside the end face like the grocery endcap; the cooler and rack aims sit
	// .13 inside their fronts so the shelf-edge tags (.133 out) land on the front. Each stand is in open floor, about .6 m or more from any block.
	const FMark SectionMarks[]={
		{TEXT("SectionGrocery"),{7978.38,ShopFloor,2072.95},{7977.62,ShopFloor+.505,2072.95}},
		{TEXT("SectionSnacks"),{7978.38,ShopFloor,2070.85},{7977.62,ShopFloor+.505,2070.85}},
		{TEXT("SectionMotor"),{7978.38,ShopFloor,2068.75},{7977.62,ShopFloor+.505,2068.75}},
		{TEXT("SectionCooler"),{7974.62,ShopFloor,2069.70},{7973.90,ShopFloor+1.05,2069.70}},
		{TEXT("SectionTravel"),{7977.60,ShopFloor,2067.62},{7977.60,ShopFloor+1.05,2066.52}}};
	static_assert(UE_ARRAY_COUNT(SectionMarks)==FS47MidnightShelves::SectionCount);
	const TCHAR* const SectionCartonNames[]={TEXT("SectionCartonGrocery"),TEXT("SectionCartonSnacks"),TEXT("SectionCartonMotor"),
		TEXT("SectionCartonCooler"),TEXT("SectionCartonTravel")};
	static_assert(UE_ARRAY_COUNT(SectionCartonNames)==FS47MidnightShelves::SectionCount);
	// The travel rack faces north into the aisle; the endcaps and the cooler face east.
	bool SectionFacesNorth(int32 Section) { return Section==4; }
	FVector SectionOut(int32 Section,double D) { return SectionFacesNorth(Section) ? FVector(0,0,D) : FVector(D,0,0); }
	FVector SectionAcross(int32 Section,double A) { return SectionFacesNorth(Section) ? FVector(A,0,0) : FVector(0,0,A); }
	// Each facing's goods: height of the shelf edge mark above the floor (deck + .065, as StockDisplay) and offset across the section.
	struct FFacingSpot { double Up, Across; };
	const FFacingSpot FacingSpots[]={
		{.825,0.},{.505,0.},{.185,0.},
		{.185,0.},{.825,-.21},{.825,.21},{.505,-.21},{.505,.21},
		{1.05,0.},
		{1.30,0.},{1.05,0.},{.80,0.}};
	static_assert(UE_ARRAY_COUNT(FacingSpots)==FS47MidnightShelves::FacingCount);
	FVector FacingBase(int32 Facing)
	{
		const int32 Section=FS47MidnightShelves::Facings[Facing].Section;
		const FVector& Aim=SectionMarks[Section].Aim;
		return FVector(Aim.X,ShopFloor+FacingSpots[Facing].Up-.065,Aim.Z)+SectionAcross(Section,FacingSpots[Facing].Across);
	}
	// Section cartons stand on the stockroom rack's middle deck (.64 m against the bins' 1.015 m, S47MidnightBackrooms.cpp), between its posts.
	const double SectionCartonX[]={0.,7967.58,7968.32,7969.80,7970.54};
	static_assert(UE_ARRAY_COUNT(SectionCartonX)==FS47MidnightShelves::SectionCount);
	constexpr double MiddleDeckBelowBins=1.015-.64, SectionCartonHeight=.24;
	bool SectionCartonMark(int32 Section,FVector& Stand,FVector& Aim)
	{
		FVector BinStand,BinAim;
		if (Section<=0 || Section>=FS47MidnightShelves::SectionCount || !FS47MidnightBackrooms::Anchor(TEXT("BackStockCola"),BinStand,BinAim)) return false;
		Stand={SectionCartonX[Section],BinStand.Y,BinStand.Z};
		Aim={SectionCartonX[Section],BinAim.Y-MiddleDeckBelowBins+SectionCartonHeight*.5,BinAim.Z};
		return true;
	}
	// EASY-USE: the old goods parts the use traces may pass (registered as Goods for the model lift)
	FName OldGoodsTag() { static const FName Tag(TEXT("S47MidnightOldGoods")); return Tag; }
	// Code-made units on the section facings. Off until the re-bake clears the baked goods there (see STOCK-DESIGN.md).
	TAutoConsoleVariable<int32> CVarCalicheWholeShopUnits(TEXT("s47.caliche.WholeShopUnits"),0,
		TEXT("Whole shop: 1 draws each section facing's units as separate packages that disappear as they sell; 0 shows the stock on the shelf-edge tags only (the baked goods stay). Read when a shift starts."));
	constexpr double GroceryGrip = .065;
	const FVector OpenCartonFloor(7977.98,ShopFloor,2073.52);
	const FMark GroceryDrops[] = {
		{TEXT("OrderCola"),{7963.34,5.3,2076.35},{7963.34,5.3,2077.23}},
		{TEXT("OrderCrackers"),{7963.82,5.3,2076.35},{7963.82,5.3,2077.23}},
		{TEXT("OrderBatteries"),{7964.30,5.3,2076.35},{7964.30,5.3,2077.23}}
	};
	const FMark MorningRide{TEXT("MorningRide"),{7990.9,4.5,2054.5},{7992.3,5.8,2054.5}};
	const FMark ReaderMark{TEXT("CardReader"), {7981.56,ShopFloor,2071.48}, {7981.48,6.46,2070.32}};
	const FMark GoodsMark{TEXT("Merchandise"), {7980.38,ShopFloor,2071.25}, {7980.58,6.50,2070.16}};
	const FMark GoodsSpots[] = {
		GoodsMark,
		{TEXT("Merchandise2"),GoodsMark.Stand,{7980.27,6.50,2070.27}},
		{TEXT("Merchandise3"),GoodsMark.Stand,{7980.79,6.50,2070.30}}
	};
	static_assert(UE_ARRAY_COUNT(GoodsSpots) == FS47MidnightCounter::MaxBasketSize);
	const FVector BagBottom(7980.70,ShopFloor+.959,2069.88);
	// Supply collection uses the same counter end as the SARO parcel.
	const FMark CountySupply{TEXT("CountySupply"), Marks[0].Stand, {7982.4,6.50,2070.10}};
	const FMark IncidentParcel{TEXT("IncidentParcel"),{7979.76,ShopFloor,2068.64},{7980.53,ShopFloor+.10,2068.61}};
	const FMark IncidentSpill{TEXT("IncidentSpill"),{7982.42,ShopFloor,2068.37},{7981.76,ShopFloor+.025,2068.79}};
	const FMark IncidentMop{TEXT("IncidentMop"),{7967.28,ShopFloor,2068.04},{7967.28,ShopFloor+.95,2066.36}};
	// PLAY-1208 (s47.caliche.MopWater): the janitor closet's utility sink (FS47MidnightBackrooms::DressJanitor, x 7966.10 z 2069.43),
	// where the mop water is changed (the washroom sinks do too); aimed at the basin, stood at from the closet floor
	const FMark JanitorSink{TEXT("JanitorSink"),{7966.95,ShopFloor,2069.43},{7966.10,ShopFloor+.80,2069.43}};
	const FMark RegisterKeys{TEXT("CashRegister"), Marks[0].Stand, {7981.10,6.59,2070.245}};
	// Staff side of the shop, above the back cabinet and clear of the coffee machine.
	const FMark WheelMark{TEXT("PrizeWheel"), {7979.20,ShopFloor,2076.0}, {7979.20,7.13,2077.59}};
	const FMark TokenMarks[] = {
		{TEXT("TokenShelf"), {7977.2,ShopFloor,2070.2}, {7976.9,ShopFloor,2069.55}},
		{TEXT("TokenCarton"), {7980.4,ShopFloor,2074.9}, {7980.5,ShopFloor,2075.6}},
		{TEXT("TokenShop"), {7979.1,ShopFloor,2067.7}, {7979.0,ShopFloor,2068.35}},
		{TEXT("TokenBin"), {7977.4,ShopFloor,2075.9}, {7977.4,ShopFloor,2076.7}},
		{TEXT("TokenBay"), {7980.4,6.158,2082.7}, {7980.5,6.158,2083.5}},
		{TEXT("TokenPump"), {7991.7,4.5,2055.85}, {7991.7,4.5,2055.05}},
		{TEXT("TokenApron"), {7987.9,4.7,2063.2}, {7987.95,4.7,2062.45}}
	};
	// Pin shift papers to the original corkboard on the shop's front wall.
	const FMark BoardMark{TEXT("NoticeBoard"), {7980.66,ShopFloor,2067.54}, {7980.66,7.10,2066.27}};
	const FMark DinerPaper{TEXT("DinerEdition"), {7981.46,ShopFloor,2067.54}, {7981.46,7.02,2066.25}};
	const FRotator BoardPrintRotation(0,90,0);
	constexpr int32 RosterLength=13;
	const FMark PlateMarks[] = {
		{TEXT("Plate1"), {7993.45,4.7,2048.70}, {7993.45,5.38,2050.15}},
		{TEXT("Plate2"), {7986.05,4.7,2048.70}, {7986.05,5.38,2050.15}}
	};
	const FMark DispatchPhoneMark{TEXT("DispatchPhone"),{7981.66,ShopFloor,2071.28},{7981.69,6.48,2070.04}};
	const FMark TerminalMark{TEXT("Terminal"), {7981.91,ShopFloor,2071.48}, {7982.20,6.68,2070.16}};
	// A service call station bolted to the aisle side of the parts cabinets rings the shop till.
	const FMark BellSwitch{TEXT("BellSwitch"), {7976.70,6.158,2085.89}, {7976.70,7.33,2087.03}};
	const FMark FirstAid{TEXT("FirstAid"), {7977.55,6.158,2085.89}, {7977.55,7.49,2087.03}};
	const FMark Vent{TEXT("ShopVent"), {7985.23,4.74,2079.21}, {7984.01,5.49,2079.21}};
	const FMark JumpWatch{TEXT("JumpWatch"), {7988.55,5.3,2083.0}, {7985.6,6.4,2083.0}};
	const FVector2D VentPocket(7983.54,2079.21);
	const FMark Breaker{TEXT("ShopBreaker"), {7981.55,6.158,2080.32}, {7982.26,7.40,2080.20}};
	const FMark WatchPumps{TEXT("WatchPumps"), {7991.7,4.7,2063.65}, {7987.4,6.1,2063.65}};
	// stood at x 7980.28: at 7979.80 the clerk stood inside a walk box behind the counter and every Place put it out to 7980.27 (d320 runs, S47Walker 'out of a collider')
	const FMark SidearmMark{TEXT("Sidearm"), {7980.28,ShopFloor,2071.39}, {7979.81,6.46,2070.28}};
	const FMark DeskRadioMark{TEXT("DeskRadio"), {7981.15,ShopFloor,2071.55}, {7979.58,ShopFloor+1.02,2071.15}};
	const FMark CustomerMark{TEXT("CustomerTarget"), Marks[0].Stand, {7981.10,ShopFloor+1.40,2068.88}};
	const FVector2D Pavement(7987.4,2063.65), AtTill(7981.1,2068.88);
	const FVector2D DoorOutside(7984.8,2067.20), DoorInside(7982.35,2067.20);
	const FVector2D BayOutside(7985.2,2083), BayInside(7981.6,2083);
	const FVector2D ShelfVisit(7977.9,2069.75), ReserveVisit(7978.53,2072.0);
	enum class EVisitor { Away, Browsing, ToTill, Waiting, Leaving };
	enum class ELeap { Patrol, Warn, Air, Recover };
	enum class EPump { Off, Arriving, Parked, Filling, Paid, Leaving, Gone };
	const FMark WholesaleShelf{TEXT("FleetCase"), {7980.45,ShopFloor,2074.15}, {7979.85,ShopFloor+.24,2074.7}};
	const FMark DeliverySlip{TEXT("DeliverySlip"),{7963.52,5.3,2075.28},{7963.52,5.73,2074.33}};
	const FMark ReliefMark{TEXT("Relief"),{7985.15,5.3,2078.80},{7985.15,6.70,2079.87}};
	// After the last ticket closes the merchandise lane is empty and has a clear sightline from the clerk.
	const FMark SensorRack{TEXT("AlarmKit"),GoodsMark.Stand,GoodsMark.Aim};
	const FMark SensorFront{TEXT("FrontAlarmPad"),{7985.18,4.9,2065.75},{7984.83,5.03,2067.14}};
	const FMark SensorBay{TEXT("BayAlarmPad"),{7986.05,5.65,2081.76},{7985.20,5.77,2082.98}};
	enum class ESensorPlace { Off, Rack, Carried, Front, Bay };
	enum class EHand { Empty, StockPack, Carton, Trash, FleetCase, Sensor, SupplyCrate, GroceryCrate, IncidentSack, BraceSlat, PaperRoll, Mop, TrashBag, SectionCarton };
	FVector2D XZ(const FVector& V) { return { V.X,V.Z }; }
	template<class T> T* Asset(const FString& Path)
	{
		FString Folder, Name;
		Path.Split(TEXT("/"), &Folder, &Name, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		return LoadObject<T>(nullptr, *(Path+TEXT(".")+Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	struct FFigure
	{
		TWeakObjectPtr<USceneComponent> Root;
		TUniquePtr<FS47TripoCreature> Rig;
		TWeakObjectPtr<UStaticMeshComponent> Static;
		TWeakObjectPtr<UStaticMeshComponent> DistantEyes[2];
		FVector2D At = FVector2D::ZeroVector;
		double Yaw = 0, Lift = 0;
		double HeadPitch=0., Stature=1.;
		bool Prone=false;
		bool Crawling=false;
		void Remove()
		{
			if(Rig)
			{
				for(auto C:Rig->Glints) if(C.IsValid()) C->DestroyComponent();
				if(Rig->Mesh.IsValid()) Rig->Mesh->DestroyComponent();
				Rig.Reset();
			}
			if(Root.IsValid()) Root->DestroyComponent();
			if(Static.IsValid()) Static->DestroyComponent();
			for(auto Eye:DistantEyes) if(Eye.IsValid()) Eye->DestroyComponent();
			*this = FFigure();
		}
		void Draw(AS47Walker* Walker,bool Moving)
		{
			const double Floor=Walker->GroundAt(At.X,At.Y,ShopFloor);
			const FVector World=S47Three::ToUE(At.X,Floor+Lift,At.Y);
			const FRotator Rot(Prone ? -78. : 0.,Yaw-90.,0);
			if(Rig && Root.IsValid())
			{
				Root->SetWorldTransform(FTransform(Rot,World,FVector(Crawling?.72:Stature)));
				if(Crawling)
				{
					FS47CrabPose Pose;
					Pose.Clock=Walker->GetWorld()->GetTimeSeconds();
					Pose.Mode=Moving?ES47CrabMode::Run:ES47CrabMode::Idle;
					Rig->ApplyCrab(Pose);
					return;
				}
				FS47ClipPose Pose;
				Pose.Clock=Walker->GetWorld()->GetTimeSeconds();
				Pose.Stand=ES47Clip::Idle;
				Pose.HeadPitch=HeadPitch;
				Pose.Move=Moving?ES47Clip::Walk:ES47Clip::Idle;
				Rig->PlayClips(Pose);
			}
			if(Static.IsValid()) Static->SetWorldLocationAndRotation(World,Rot);
			// PLAY-1208 (s47.caliche.EyesOnHead): on a rigged body the eyes go where its head is now, in front of the face
			static const FName HeadBone(TEXT("head"));
			if(CVarCalicheEyesOnHead.GetValueOnGameThread()!=0 && Rig && Rig->Mesh.IsValid() && Rig->Mesh->GetBoneIndex(HeadBone)!=INDEX_NONE)
			{
				const FVector Head=Rig->Mesh->GetBoneLocationByName(HeadBone,EBoneSpaces::WorldSpace);
				const FVector Fwd=Rot.RotateVector(FVector(0,1,0)), Side=Rot.RotateVector(FVector(1,0,0));
				const double K=FMath::Clamp(Stature,.6,1.4);
				for(int32 I=0;I<2;++I) if(auto* Eye=DistantEyes[I].Get())
				{
					Eye->SetWorldLocation(Head+FVector(0,0,EyeUpCm*K)+Fwd*(EyeFwdCm*K)+Side*((I==0?-1.:1.)*EyeHalfCm*K));
					Eye->SetWorldScale3D(FVector(EyeOnHeadScale));
				}
				return;
			}
			for(int32 I=0;I<2;++I) if(auto* Eye=DistantEyes[I].Get())
			{
				Eye->SetWorldLocation(World+FVector(0,0,158.)+Rot.RotateVector(FVector(I==0?-7.5:7.5,0,0)));
				Eye->SetWorldScale3D(FVector(EyeD319Scale)); // PLAY-1208: back to AddRedEyes' size when EyesOnHead goes to 0 mid-shift
			}
		}
		// PLAY-1208: from the head bone (a Tripo body's skull base) up and forward to just in front of the face (outside the mesh, so the
		// glow is never buried), half the gap between them; the glowing sphere's size (d319: .045 at 1.58 m, the same emissive)
		static constexpr double EyeUpCm=8., EyeFwdCm=13., EyeHalfCm=3.4, EyeOnHeadScale=.034, EyeD319Scale=.045;
	};
	template<class T> T* Component(AS47Web* W)
	{
		T* C=NewObject<T>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->RegisterComponent();
		return C;
	}
	void MakeFigure(AS47Web* W, FFigure& Fig, int32 Role, bool Hunter, bool Crawler=false)
	{
		Fig.Remove();
		const TCHAR* Roles[]={TEXT("attendant"),TEXT("deputy"),TEXT("earl"),TEXT("nora"),TEXT("patron"),TEXT("radio_woman"),TEXT("souvenir_man"),TEXT("waitress")};
		const FString Name=Roles[FMath::Clamp(Role,0,7)];
		const FString Folder=Hunter?TEXT("/Game/Licensed/TripoNPC/Animated/"):TEXT("/Game/Licensed/TripoNPC/Rigged/");
		FString Prefix=Folder+(Hunter?FString(TEXT("A_PaleOne_")):TEXT("A_Tripo_")+Name+TEXT("_"));
		const FString MeshName=Hunter?FString(Crawler?TEXT("SK_Tripo_Pale"):TEXT("SK_Tripo_PaleOne")):TEXT("SK_Tripo_")+Name;
		FString Skin=Folder+MeshName+TEXT(".")+MeshName;
		if(Hunter && !Crawler) S47MidnightTurn::HunterBody(Skin,Prefix); // S1 TrueForm: tonight's turned form is the hunter (s47.caliche.TrueForm 0: unchanged)
		if(auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*Skin,nullptr,LOAD_NoWarn|LOAD_Quiet))
		{
			Fig.Root=Component<USceneComponent>(W);
			Fig.Rig=MakeUnique<FS47TripoCreature>();
			const FName Unique=MakeUniqueObjectName(W,UPoseableMeshComponent::StaticClass(),TEXT("CalicheShiftBody"));
			if(Fig.Rig->Build(W,Fig.Root.Get(),Unique.ToString(),*Skin))
			{
				Fig.Rig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
				if(Crawler) { Fig.Crawling=true; return; }
				if(!Fig.Rig->Clips) Fig.Rig->Clips=FS47ClipBank::For(Mesh,*Fig.Rig,*Prefix);
				if(Fig.Rig->Clips) return;
			}
			Fig.Remove();
		}
		const FString Fallback = Hunter?(Crawler?TEXT("/Game/Licensed/TripoNPC/SM_Tripo_crawler"):TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2")):TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")+Name;
		if (auto* Mesh=Asset<UStaticMesh>(Fallback))
		{
			auto* C=Component<UStaticMeshComponent>(W);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Fig.Static=C;
			if(Crawler)
			{
				Fig.Crawling=true;
				C->SetWorldScale3D(FVector(72./FMath::Max(1.,Mesh->GetBoundingBox().GetSize().Z)));
			}
		}
	}
}

// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): where the sounds are and when they come (pure, held by SoundsSelfTest)
namespace S47MidnightYard
{
	// The front door's threshold: halfway between the marks either side of it, a door's width either way along it.
	const double DoorLineX=(DoorInside.X+DoorOutside.X)*.5, DoorHalfWidth=1.2;
	// +1 a step from outside the front door to inside it, -1 the other way, 0 anything else (along the wall, through another door).
	int32 DoorCrossing(const FVector2D& Before,const FVector2D& After)
	{
		if(FMath::Abs(Before.Y-DoorInside.Y)>DoorHalfWidth || FMath::Abs(After.Y-DoorInside.Y)>DoorHalfWidth) return 0;
		if(Before.X>DoorLineX && After.X<=DoorLineX) return 1;
		if(Before.X<=DoorLineX && After.X>DoorLineX) return -1;
		return 0;
	}
	// The driveway's air hose lies across the lane 2.2 m short of the parked car's middle; the fleet sedan's axles are 1.45 m either
	// side of its middle, so at the fleet car's 3.35 m/s the bell rings twice, 0.87 s apart, and both before it stops.
	constexpr double HoseBeforePark=2.2, AxleHalf=1.45;
	int32 AxlesOverHose(double CarMiddleZ,double ParkZ)
	{
		const double HoseZ=ParkZ-HoseBeforePark;
		return (CarMiddleZ+AxleHalf>=HoseZ ? 1 : 0)+(CarMiddleZ-AxleHalf>=HoseZ ? 1 : 0);
	}
	// The driver's patience at the pump (no new penalty: the shift's pump stage simply holds the next visit until the ticket): a tap
	// after HornTapAfter seconds with the clerk away from the car, a long blast at HornLongAfter, and again every HornRepeatEvery.
	// Returns 0 (nothing), 1 (the tap) or 2 (the long blast) for how long the driver has waited and how many times they have honked.
	constexpr double HornTapAfter=20., HornLongAfter=45., HornRepeatEvery=60., HornNear=4.5;
	int32 HornDue(double Waited,int32 Sounded)
	{
		if(Sounded<=0) return Waited>=HornTapAfter ? 1 : 0;
		return Waited>=HornLongAfter+HornRepeatEvery*(Sounded-1) ? 2 : 0;
	}
	// The hunter's stride between footfalls (metres), heavier and slower than a person's.
	constexpr double HunterStride=.82;
	const TCHAR* CarLoopKey=TEXT("midnight:fleet-car");
	const TCHAR* CarDriveKey=TEXT("midnight:fleet-car-drive"); // PLAY-1208: the recorded drive away, on the panner that follows the car, faded out when it is gone
}

using namespace S47MidnightYard;

struct FS47MidnightStation::FState
{
	explicit FState(US47Main* Owner) : M(Owner) {}
	FS47MidnightBackrooms Backrooms;
	US47Main* M;
	TWeakObjectPtr<UStaticMeshComponent> Terminal, PlatePanel;
	TWeakObjectPtr<UTextRenderComponent> PlateType;
	enum class EDouble { Dormant, Armed, Waiting, Watching, Rushing, Leaving, Gone };
	EDouble Double=EDouble::Dormant;
	FFigure TallClerk;
	TArray<FVector2D> DoubleRoute;
	double DoubleClock=0., DoubleRepath=0.;
	bool SawDouble=false, RousedDouble=false, DoubleContact=false;

	static FVector2D DoubleSpot() { return {7981.88,2068.18}; }
	// G-10: on the echo night (11) the tall clerk waits behind the counter, facing the door. 1.29 m behind the till stand
	// (Marks[0] 7981.15,2071.55) so the 1.25-scale body never clips the clerk there (review of 58dc07172, item 6c).
	static FVector2D DoubleCounterSpot() { return {7981.45,2072.80}; }
	FVector2D DoubleHome=DoubleSpot();
	double DoubleHomeYaw=180.;
	bool HasDouble() const { return TallClerk.Root.IsValid() || TallClerk.Static.IsValid(); }
	void PlaceDouble(const FVector2D& At,double Yaw=180.)
	{
		MakeFigure(M->Web,TallClerk,0,false);
		DeathAnim.Preload(TallClerk.Rig.Get()); // DEATHANIM: its hit clips in the background
		TallClerk.At=At; TallClerk.Yaw=Yaw; TallClerk.Stature=1.25;
		if(auto* Mesh=TallClerk.Static.Get()) Mesh->SetWorldScale3D(Mesh->GetComponentScale()*TallClerk.Stature);
		TallClerk.Draw(M->Player,false);
	}
	void DoubleAtDoor()
	{
		if(M->Audio) M->Audio->Play(TEXT("door_metal"),.52f,S47Three::ToUE(DoorInside.X,ShopFloor+1.35,DoorInside.Y),1.16f);
	}
	bool DoubleInSight() const
	{
		if(!HasDouble()) return false;
		const double Floor=M->Player->GroundAt(TallClerk.At.X,TallClerk.At.Y,ShopFloor);
		const FVector To=S47Three::ToUE(TallClerk.At.X,Floor+1.90,TallClerk.At.Y), Eye=M->Player->EyeUE();
		const FVector D=To-Eye;
		if(D.SizeSquared()>FMath::Square(950.) || D.GetSafeNormal().Dot(M->Player->ForwardUE())<.78) return false;
		FHitResult Hit;
		return !VisibleHit(Eye,To,Hit,true);
	}
	void StepDouble(double Dt)
	{
		if(Double==EDouble::Waiting)
		{
			if((DoubleClock-=Dt)>0.) return;
			PlaceDouble(DoubleHome,DoubleHomeYaw);
			Double=HasDouble()?EDouble::Watching:EDouble::Gone;
			if(HasDouble() && !DoubleHome.Equals(DoubleSpot(),.005))
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: echo night %d, tall clerk stands behind the counter"),RosterNight);
			DoubleAtDoor(); DoubleClock=0.;
			return;
		}
		if(!HasDouble()) return;
		if(Double==EDouble::Watching)
		{
			TallClerk.Draw(M->Player,false);
			if(DoubleInSight()) { SawDouble=true; DoubleClock=0.; }
			else if(SawDouble && (DoubleClock+=Dt)>6.) { Double=EDouble::Leaving; DoubleRepath=0.; }
			return;
		}
		const bool Rushing=Double==EDouble::Rushing;
		const FVector2D Clerk=XZ(M->Player->Pos);
		FHitResult Barrier;
		const double Floor=M->Player->GroundAt(TallClerk.At.X,TallClerk.At.Y,ShopFloor);
		const bool Touch=Rushing && FVector2D::Distance(Clerk,TallClerk.At)<.77 &&
			!VisibleHit(S47Three::ToUE(TallClerk.At.X,Floor+1.48,TallClerk.At.Y),M->Player->EyeUE(),Barrier,true);
		if(Rushing && ((DoubleClock-=Dt)<=0. || Touch))
		{
			if(Touch) { Strike(40,TEXT("The clerk in the borrowed uniform hits your shoulder.")); DoubleContact=true; }
			Double=EDouble::Leaving; DoubleRepath=0.; DoubleRoute.Reset(); return;
		}
		const FVector2D Goal=Rushing?Clerk:DoorOutside;
		if(!Rushing && FVector2D::Distance(Goal,TallClerk.At)<.18) { TallClerk.Remove(); Double=EDouble::Gone; return; }
		if((DoubleRepath-=Dt)<=0.)
		{
			DoubleRoute=Path(TallClerk.At,Goal);
			DoubleRepath=Rushing?.30:1.;
		}
		if(!DoubleRoute.IsEmpty()) Move(TallClerk,DoubleRoute,Rushing?3.3:1.55,Dt);
	}
	bool SideTargetFirst(const FFigure& Target) const
	{
		double Depth=0., Other=0.;
		if(!AimHitsFigure(Target,&Depth)) return false;
		auto Nearer=[&](const FFigure& Fig){ return &Fig!=&Target && AimHitsFigure(Fig,&Other) && Other<Depth; };
		return !(Visitor==EVisitor::Waiting && Nearer(Patron)) && !(Threats && Nearer(Alien)) &&
			!(Threats && Duo && Nearer(Leaper)) && !(HasDouble() && Nearer(TallClerk)) &&
			!((BinVisit==EBin::Watching || BinVisit==EBin::Open) && HasBinFigure() && !(BinVisit==EBin::Watching && bWatcherCameraOnly) && Nearer(BinVisitor));
	}
	bool HitDouble()
	{
		if(!HasDouble() || !SideTargetFirst(TallClerk)) return false;
		DeathAnim.Hit(TallClerk.Rig.Get(),M->Player->EyeUE(),.9); // DEATHANIM: it takes the shot (a heavy flinch), then comes on
		if(!RousedDouble)
		{
			SawDouble=RousedDouble=true; Double=EDouble::Rushing; DoubleClock=8.; DoubleRepath=0.;
			Say(TEXT("The tall clerk breaks from the door, straight toward you."));
		}
		else { Double=EDouble::Leaving; DoubleRepath=0.; }
		DoubleRoute.Reset(); return true;
	}
	enum class EBin : uint8 { Quiet, Watching, Rattling, Open, Left };
	EBin BinVisit=EBin::Quiet;
	using EWaste = S47MidnightYard::EWaste;
	EWaste Waste=EWaste::Filling;
	TWeakObjectPtr<UStaticMeshComponent> ShopLiner, ShopBag, BagKnot;
	FVector TossOrigin=FVector::ZeroVector;
	double TossTime=0.;
	FFigure BinVisitor;
	TArray<FVector2D> BinEscape;
	TArray<TWeakObjectPtr<USceneComponent>> YardBinParts;
	TWeakObjectPtr<UStaticMeshComponent> YardLid, YardCoin;
	TWeakObjectPtr<UStaticMeshComponent> YardLiftLid; // MODEL-LIFT F: the modelled lid on its hinge (S47CalicheLift), beside the cube lid
	double YardGround=0., LidAngle=0., BinKnock=0., BinClimb=0.;
	double ClimbSide=-1.; // BINPILE (review 8 Dec): -1 out over the west end as ever, +1 over the east end when the leaned stack is there
	bool SawBinVisitor=false, SpokeAtBin=false, FoundBinToken=false;
	// G-05 (s47.caliche.WatcherNights): the step carried on the timecard, whether the clerk looked at the eyes tonight,
	// and whether tonight they only show on the station watch.
	int32 WatcherStep=0;
	bool SawWatcher=false, bWatcherCameraOnly=false;
	void NoteWatcherSeen(bool bOnCamera)
	{
		// Nights 1 and 2 keep d312's report line; later nights have their own.
		if(RosterNight<=3) SawBinVisitor=true;
		if(!SawWatcher && FS47MidnightStation::WatcherNights())
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: watcher seen night=%d step=%d onCamera=%d at=%.2f,%.2f"),
				RosterNight,WatcherStep,bOnCamera,BinVisitor.At.X,BinVisitor.At.Y);
		SawWatcher=true;
	}

	// Below the pump-side window, clear of the working vent and drinks machine.
	static FVector2D YardCentre() { return {7980.45,2064.87}; }
	FVector AtBin(double X,double Y,double Z) const { return {YardCentre().X+Z,YardGround+Y,YardCentre().Y-X}; }
	bool HasBinFigure() const { return BinVisitor.Root.IsValid() || BinVisitor.Static.IsValid() || BinVisitor.DistantEyes[0].IsValid(); }

	void InstallYardBin()
	{
		if(YardLid.IsValid()) return;
		const auto Centre=YardCentre();
		YardGround=M->Player->GroundAt(Centre.X,Centre.Y,5.3);
		FHitResult Ground;
		if(VisibleHit(S47Three::ToUE(Centre.X,YardGround+.85,Centre.Y),S47Three::ToUE(Centre.X,YardGround-.50,Centre.Y),Ground) && Ground.ImpactNormal.Z>.65)
			YardGround=Ground.ImpactPoint.Z*.01;
		const auto* Paint=TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift");
		const auto* Steel=TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark");
		auto Panel=[&](double X,double Y,double Z,const FVector& Size,const TCHAR* Finish) {
			auto* Mesh=Prop(TEXT("/Engine/BasicShapes/Cube"),AtBin(X,Y,Z),Size,Finish);
			if(Mesh) { Mesh->SetWorldRotation(FRotator(0,-90,0)); YardBinParts.Add(Mesh); }
			return Mesh;
		};
		// Sheet-metal hopper with an open interior and a separate hinged cover.
		Panel(0,.10,0,{94,158,7},Steel);
		for(double X:{-.452,.452}) Panel(X,.16,0,{4,158,77},Paint);
		for(double Z:{-.771,.771}) Panel(0,.16,Z,{89,4,77},Paint);
		for(double Z:{-.54,.54}) Panel(0,.015,Z,{85,15,10},Steel);
		for(double Z:{-.66,.66}) Panel(.482,.17,Z,{2.5,4.5,78},Steel);
		Panel(.34,.902,.37,{27,18,2.3},Steel); // welded latch tab under the token
		YardLid=Panel(0,.93,0,{98,163,4.8},Steel);
		auto* Plate=Component<UTextRenderComponent>(M->Web); YardBinParts.Add(Plate);
		Plate->SetWorldLocationAndRotation(S47Three::ToUE(AtBin(.48,.61,0)),FRotator(0,-90,0));
		Plate->SetHorizontalAlignment(EHTA_Center); Plate->SetWorldSize(6.3f); Plate->SetTextRenderColor(FColor(236,220,175));
		Plate->SetText(FText::FromString(TEXT("CALICHE MOTOR SERVICE\nYARD REFUSE")));
		Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// MODEL-LIFT F (s47.look.GasModels.YardBin): the modelled hopper (its sign in the paint) and lid beside the cubes and plate, one
		// set drawn; at their pivots (the body on the ground, the lid on the hinge), not through Prop(), whose box centring would shift them.
		using S47CalicheLift::EObject;
		if(S47CalicheLift::Mesh(EObject::YardBin,TEXT("SM_CalicheLift_YardBinBody")) && S47CalicheLift::Mesh(EObject::YardBin,TEXT("SM_CalicheLift_YardBinLid")))
		{
			const TArray<TWeakObjectPtr<USceneComponent>> Cubes=YardBinParts;
			auto* Body=S47CalicheLift::MakePart(M->Web,EObject::YardBin,TEXT("SM_CalicheLift_YardBinBody"),FTransform(FRotator(0,-90,0),S47Three::ToUE(AtBin(0,0,0))));
			auto* LiftLid=S47CalicheLift::MakePart(M->Web,EObject::YardBin,TEXT("SM_CalicheLift_YardBinLid"),FTransform(FRotator(0,-90,0),S47Three::ToUE(AtBin(-.49,.954,0))));
			if(Body && LiftLid)
			{
				YardBinParts.Add(Body); YardBinParts.Add(LiftLid); YardLiftLid=LiftLid;
				S47CalicheLift::RegisterNew(EObject::YardBin,Body); S47CalicheLift::RegisterNew(EObject::YardBin,LiftLid);
				for(const auto& Cube:Cubes) if(Cube.IsValid()) S47CalicheLift::RegisterOld(EObject::YardBin,Cube.Get());
			}
			else for(auto* Made:{Body,LiftLid}) if(Made) Made->DestroyComponent();
		}
		FS47Rect R; R.Id=TEXT("midnight:yard-bin"); R.MinX=Centre.X-.79; R.MaxX=Centre.X+.79; R.MinZ=Centre.Y-.47; R.MaxZ=Centre.Y+.47;
		M->Web->CollidersMutable(TEXT("road")).Add(R);
	}
	void ClearYardBin()
	{
		BinVisitor.Remove(); BinEscape.Reset();
		for(auto Part:YardBinParts) if(Part.IsValid()) Part->DestroyComponent();
		YardBinParts.Reset(); YardLid.Reset(); YardCoin.Reset(); YardLiftLid.Reset(); BinClimb=0.;
		if(M && M->Web) M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:yard-bin");});
		BinVisit=EBin::Quiet; LidAngle=0.; BinKnock=0.; FoundBinToken=SpokeAtBin=SawBinVisitor=false;
	}
	void PoseYardLid(double Angle)
	{
		if(!YardLid.IsValid()) return;
		LidAngle=Angle;
		const double Rad=FMath::DegreesToRadians(Angle);
		const FVector Centre=AtBin(-.49+.49*FMath::Cos(Rad),.954+.49*FMath::Sin(Rad),0);
		YardLid->SetWorldLocationAndRotation(S47Three::ToUE(Centre),FRotator(Angle,-90,0));
		// MODEL-LIFT F: the modelled lid turns on its own pivot, the hinge (the same centre as the cube's for every angle: S47CalicheLift's self-test)
		if(YardLiftLid.IsValid()) YardLiftLid->SetWorldLocationAndRotation(S47Three::ToUE(AtBin(-.49,.954,0)),FRotator(Angle,-90,0));
	}
	// Two glowing red points on a figure (the roadside eyes; G-01 reuses them for a served copy by the hopper).
	void AddRedEyes(FFigure& Fig,float Power)
	{
		auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		auto* Base=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque"));
		if(!Mesh || !Base) return;
		auto* Glow=UMaterialInstanceDynamic::Create(Base,M->Web);
		Glow->SetVectorParameterValue(TEXT("Color"),FLinearColor::Black);
		Glow->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.035f,.012f));
		Glow->SetScalarParameterValue(TEXT("EmissivePower"),Power);
		for(auto& Part:Fig.DistantEyes)
		{
			auto* Eye=Component<UStaticMeshComponent>(M->Web);
			Eye->SetStaticMesh(Mesh); Eye->SetMaterial(0,Glow);
			Eye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Eye->SetCastShadow(false); Eye->SetWorldScale3D(FVector(.045));
			Eye->bAffectDynamicIndirectLighting=false;
			Eye->bAffectDistanceFieldLighting=false;
			Part=Eye;
		}
	}
	// G-01 (s47.caliche.CopyLeavesWrong). A served copy walks from the till to the player's stand in front of the hopper,
	// then along the pump-side wall past its west end and stops in the dark there, one body further west per copy.
	FVector2D CopyApproach() const { return XZ(AtBin(1.87,0,.04)); }
	static FVector2D CopyLurkSpot(int32 Index) { return {YardCentre().X-1.30-.62*FMath::Clamp(Index,0,5),YardCentre().Y+.05}; }
	// First lurk spot west of the hopper that no watcher holds and that the walk-collider query finds clear, with the leg
	// along the wall to it (review of 58dc07172, item 6b). Falls back to the plain row only if every spot is taken.
	FVector2D FreeLurkSpot() const
	{
		const TArray<FS47Rect> Walls=Blocks();
		const double WallY=CopyApproach().Y;
		for(int32 I=0;I<6;++I)
		{
			const FVector2D Spot=CopyLurkSpot(I);
			if(CopyWatchers.ContainsByPredicate([&Spot](const FFigure& Other) { return FVector2D::Distance(Other.At,Spot)<.40; })) continue;
			if(FS47ThreatNavigation::SegmentClear(Spot,Spot,Walls,.22) && FS47ThreatNavigation::SegmentClear({Spot.X,WallY},Spot,Walls,.14)) return Spot;
		}
		return CopyLurkSpot(CopyWatchers.Num());
	}
	TArray<FFigure> CopyWatchers;
	bool bCopyLeaving=false;
	int32 RoadExits=0, BinExits=0;
	void StandCopyWatcher()
	{
		bCopyLeaving=false;
		FFigure& Watcher=CopyWatchers.AddDefaulted_GetRef();
		Watcher=MoveTemp(Patron);
		Patron=FFigure();
		AddRedEyes(Watcher,5.f);
		const FVector2D ToShop=DoorOutside-Watcher.At;
		Watcher.Yaw=FMath::RadiansToDegrees(FMath::Atan2(ToShop.Y,ToShop.X));
		Watcher.Draw(M->Player,false);
		++BinExits;
		Say(TEXT("That customer never reached the road. Two red points are standing by the blue refuse hopper, under the window."));
		if(M->Audio) M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.18f,.Rate=.55f,.At=FVector(Watcher.At.X,YardGround+1.5,Watcher.At.Y),.Dur=.5f});
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: copy depart, standing by the refuse hopper at %.2f,%.2f, %.2f m from the bin, eyes %d, watchers %d"),
			Watcher.At.X,Watcher.At.Y,FVector2D::Distance(Watcher.At,YardCentre()),
			int32(Watcher.DistantEyes[0].IsValid())+int32(Watcher.DistantEyes[1].IsValid()),CopyWatchers.Num());
	}
	void StepCopyWatchers(double Dt)
	{
		// They turn slowly to keep the clerk in view.
		for(FFigure& Watcher:CopyWatchers)
		{
			const FVector2D ToClerk=XZ(M->Player->Pos)-Watcher.At;
			Watcher.Yaw=FMath::FixedTurn(Watcher.Yaw,FMath::RadiansToDegrees(FMath::Atan2(ToClerk.Y,ToClerk.X)),25.*Dt);
			Watcher.Draw(M->Player,false);
		}
	}
	void ClearCopyWatchers() { for(FFigure& Watcher:CopyWatchers) Watcher.Remove(); CopyWatchers.Reset(); bCopyLeaving=false; }
	void PlaceBinVisitor(const FVector2D& At,bool BehindBin)
	{
		if(!HasBinFigure() && BehindBin) MakeFigure(M->Web,BinVisitor,0,true);
		if(!HasBinFigure() && !BehindBin) AddRedEyes(BinVisitor,3.5f);
		// G-05: from night 7 the eyes only exist on the station watch.
		if(!BehindBin) for(auto& Eye:BinVisitor.DistantEyes) if(Eye.IsValid()) Eye->SetVisibleInSceneCaptureOnly(bWatcherCameraOnly);
		BinVisitor.At=At; BinVisitor.Yaw=BehindBin ? 94. : 75.; BinVisitor.Lift=BehindBin ? -.52 : 0.;
		BinVisitor.Stature=BehindBin?.81:.94; BinVisitor.Draw(M->Player,false);
	}
	void SetBinOccurrence(int32 Night,int32 Ticket)
	{
		// G-10 (s47.caliche.EchoNights): night 7 repeats the night-3 knock.
		// G-05 (s47.caliche.WatcherNights): the roadside eyes come every night without a knock, not only nights 1 and 2.
		// G-13 (s47.caliche.ContractEnding): night 14 knocks too.
		const bool bKnockNight=FS47MidnightStation::BinKnockNight(Night,CalicheEchoNights()) || FS47MidnightStation::ReturnNight(Night,FS47MidnightStation::ContractEndingOn());
		const bool bWatcher=FS47MidnightStation::WatcherNights();
		if((Night>3 && !bKnockNight && !bWatcher) || !YardLid.IsValid()) return;
		// G-13: on night 14 the eyes still come after the knock, so they can still be looked at (and still count on the audit).
		// From the third ticket they take the hopper's place unless the clerk is at the lid with its occupant.
		const bool bReturnNight=FS47MidnightStation::ReturnNight(Night,FS47MidnightStation::ContractEndingOn());
		const bool bEyesAfterKnock=bReturnNight && bWatcher && Ticket>=2 && (BinVisit==EBin::Rattling || BinVisit==EBin::Watching
			|| ((BinVisit==EBin::Quiet || BinVisit==EBin::Left) && !HasBinFigure()));
		if(bKnockNight && !bEyesAfterKnock)
		{
			if(Ticket==0 && BinVisit==EBin::Quiet)
			{
				BinVisit=EBin::Rattling; BinKnock=.35;
				if(Night!=3) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: echo night %d, knocking in the refuse hopper again"),Night);
			}
			return;
		}
		if(bEyesAfterKnock && BinVisit!=EBin::Watching)
		{
			if(BinVisit==EBin::Rattling) PoseYardLid(0.);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: contract night 14, the eyes come after the knock at ticket %d"),Ticket);
		}
		const FVector2D Spots[]={{8012.3,2074.75},{8012.7,2075.8},{8013.2,2076.9},
			{8013.5,2078.1},{8014.0,2079.4},{8014.2,2080.3}};
		int32 Spot=INDEX_NONE;
		if(Night==1) { if(Ticket==2) Spot=0; else if(Ticket==4) Spot=1; else if(Ticket==5) Spot=2; }
		else { if(!Ticket) Spot=2; else if(Ticket==2) Spot=3; else if(Ticket==3) Spot=4; else if(Ticket==5) Spot=5; }
		if(Spot==INDEX_NONE) return;
		// G-05: same visits as d312; a nearer step (or a camera night) keeps the eyes at one place all night.
		bWatcherCameraOnly=bWatcher && FS47MidnightStation::WatcherCameraOnly(Night);
		const bool bStepped=bWatcher && (WatcherStep>0 || bWatcherCameraOnly);
		const FVector2D At=bStepped ? FS47MidnightStation::WatcherSpot(WatcherStep,bWatcherCameraOnly) : Spots[Spot];
		BinEscape.Reset(); BinVisit=EBin::Watching; PlaceBinVisitor(At,false);
		if(bWatcher && (Night>3 || WatcherStep>0))
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: watcher night=%d ticket=%d step=%d cameraOnly=%d at=%.2f,%.2f"),
				Night,Ticket,WatcherStep,bWatcherCameraOnly,At.X,At.Y);
	}
	void PresentBinToken()
	{
		if(YardCoin.IsValid() || FoundBinToken) return;
		// The token is on the inside lip where the lid had covered it.
		YardCoin=Prop(TEXT("/Engine/BasicShapes/Cylinder"),AtBin(.34,.925,.37),{10.,10.,1.4},TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
		if(YardCoin.IsValid()) YardBinParts.Add(YardCoin.Get());
	}
	bool BinPointed(const FVector& Eye,const FVector& Forward,const FVector& At,double Angle,double Reach) const
	{
		const FVector To=S47Three::ToUE(At)-Eye;
		if(To.SizeSquared()>FMath::Square(Reach) || To.GetSafeNormal().Dot(Forward)<Angle) return false;
		FHitResult Obstacle;
		return !VisibleHit(Eye,Eye+To,Obstacle,true) || Obstacle.Distance+10.>=To.Size();
	}
	int32 LocalBinAction(bool bHandsFree) const
	{
		const int32 Action=BinAction(M->Player->EyeUE(),M->Player->ForwardUE());
		return bHandsFree || (Hand==EHand::TrashBag && Action!=3) ? Action : 0;
	}
	int32 BinAction(const FVector& Eye,const FVector& Forward) const
	{
		if(!YardLid.IsValid() || Threats || Caught) return 0;
		auto Pointed=[&](const FVector& At,double Angle,double Reach) { return BinPointed(Eye,Forward,At,Angle,Reach); };
		if(BinVisit==EBin::Rattling && Pointed(AtBin(.20,.95,0),.94,230.)) return 1;
		if((BinVisit==EBin::Open || BinVisit==EBin::Left) && LidAngle>50. && YardCoin.IsValid() && Pointed(AtBin(.34,.94,.37),.984,205.)) return 3;
		if(BinVisit==EBin::Open && HasBinFigure() && LidAngle>50. && Pointed(AtBin(-.34,1.44,-.42),.967,245.)) return 2;
		return 0;
	}
	static FString BinLabel(int32 Action)
	{
		if(Action==1) return TEXT("Lift the rattling refuse lid");
		if(Action==2) return TEXT("Ask who is in the refuse bin");
		if(Action==3) return TEXT("Pick up the brass token on the rim");
		return {};
	}
	void RunFromBin()
	{
		if(!HasBinFigure()) return;
		const bool Inside=BinVisit==EBin::Open;
		BinVisit=EBin::Left;
		if(Inside) { BinClimb=.55; ClimbSide=BinPile.HasStack() ? 1. : -1.; } // BINPILE: never into the stack
		else BinVisitor.Remove();
	}
	void PlayBinAnswer() const
	{
		if(M->Audio) M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.27f,.Rate=.70f,.At=AtBin(-.34,1.44,-.42),.Dur=.66f});
	}
	FString ActAtBin(int32 Action)
	{
		FString Feedback;
		if(Action==1)
		{
			BinVisit=EBin::Open; SawBinVisitor=true;
			PlaceBinVisitor(XZ(AtBin(-.30,0,-.42)),true);
			PresentBinToken();
			if(M->Audio) M->Audio->Play(TEXT("door_metal"),.42f,S47Three::ToUE(AtBin(0,.96,0)),.76f);
			Feedback=TEXT("The knocking stops. Someone is crouched under the far edge.");
			if(BinPile.Count()>0) Feedback+=TEXT(" The liners have been pushed aside to make room."); // BINPILE
		}
		else if(Action==2)
		{
			SpokeAtBin=true; RunFromBin();
			PlayBinAnswer();
			Feedback=FS47MidnightStation::BinAnswer(RosterNight,Punch,CalicheEchoNights());
			if(RosterNight!=3 && CalicheEchoNights()) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: echo night %d, bin answered with DESK %03d"),RosterNight,Punch);
		}
		else if(Action==3 && YardCoin.IsValid())
		{
			YardCoin->DestroyComponent(); YardCoin.Reset(); FoundBinToken=true; ++Tokens; UpdatePrizePlate();
			if(M->Audio) M->Audio->Beep(1120,.09,.12);
			Feedback=FString::Printf(TEXT("One brass service token from the refuse bin. Wallet: %d."),Tokens);
		}
		return Feedback;
	}
	static constexpr double RattleLidMost=10.; // BINPILE (review 8 Dec): the knocking lid shows nothing inside before it is lifted
	void StepBin(double Dt)
	{
		if(!YardLid.IsValid()) return;
		if(BinVisit==EBin::Rattling)
		{
			BinKnock-=Dt;
			if(BinKnock<=0.)
			{
				if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.53f,.Rate=.82f,.At=AtBin(0,.95,0)});
				BinKnock=8.;
			}
			PoseYardLid(FMath::Min(BinPile.LidRest(),RattleLidMost)+(BinKnock>7.55 ? 7.*FMath::Abs(FMath::Sin((8.-BinKnock)*23.)) : 0.)); // BINPILE: knocks on the propped lid, never open enough to see in
		}
		const bool bVisitLid=BinVisit==EBin::Open || (BinVisit==EBin::Left && SawBinVisitor && (FS47MidnightStation::BinKnockNight(RosterNight,CalicheEchoNights())
			|| FS47MidnightStation::ReturnNight(RosterNight,FS47MidnightStation::ContractEndingOn())));
		if(BinVisit!=EBin::Rattling)
		{
			const double Angle=bVisitLid || Waste==EWaste::Tossing ? 100. : BinPile.LidRest(); // BINPILE: the heap props it open
			if(LidAngle!=Angle) PoseYardLid(FMath::FInterpConstantTo(LidAngle,Angle,Dt,220.));
		}
		if(Waste==EWaste::Tossing) StepBagToss(Dt);
		if(!HasBinFigure()) return;
		if(BinVisit==EBin::Left)
		{
			if(BinClimb>0.)
			{
				BinClimb=FMath::Max(0.,BinClimb-Dt);
				const double T=1.-BinClimb/.55;
				BinVisitor.At=XZ(AtBin(-.30,0,ClimbSide*(.42+1.04*T))); BinVisitor.Lift=.82*FMath::Sin(T*UE_PI); // BINPILE: ClimbSide
				BinVisitor.Draw(M->Player,true);
				if(BinClimb<=0.)
				{
					BinEscape=Path(BinVisitor.At,XZ(AtBin(.98,0,-5.05)));
					// BINPILE (review 8 Dec): the stack's walk block must never strand the occupant in plain view; the way out without it
					if(BinEscape.IsEmpty() && BinPile.HasStack())
						BinEscape=FS47ThreatNavigation::FindPath(BinVisitor.At,XZ(AtBin(.98,0,-5.05)),HuntSeeds(),
							Blocks().FilterByPredicate([](const FS47Rect& R) { return R.Id!=FS47MidnightBinPile::BlockId(); }),.14,
							[](const FVector2D&,const FVector2D&){return true;});
				}
				return;
			}
			if(!BinEscape.IsEmpty()) Move(BinVisitor,BinEscape,2.8,Dt);
			if(BinEscape.IsEmpty()) BinVisitor.Remove();
		}
		else
		{
			if(BinVisit==EBin::Open)
			{
				BinVisitor.Lift=-.52*(1.-FMath::Clamp(LidAngle/80.,0.,1.));
				FVector2D TowardClerk=XZ(M->Player->Pos)-BinVisitor.At;
				if(RemotePresent && (Partner.At-BinVisitor.At).SizeSquared()<TowardClerk.SizeSquared()) TowardClerk=Partner.At-BinVisitor.At;
				BinVisitor.Yaw=FMath::RadiansToDegrees(FMath::Atan2(TowardClerk.Y,TowardClerk.X));
			}
			BinVisitor.Draw(M->Player,false);
			if(BinVisit==EBin::Watching)
			{
				// s47.caliche.CloserLook: through the lens the eyes count from 60 m, so the till can see the road (30 m without it).
				double EyeDepth=0.;
				if(!bWatcherCameraOnly && AimHitsFigure(BinVisitor,&EyeDepth,S47MidnightCloserLook::WatcherReach(M->ZoomK,S47MidnightCloserLook::On())))
				{
					if(!SawWatcher && EyeDepth>S47MidnightCloserLook::EyeReach)
						UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: closer look counted the eyes at %.1f m"),EyeDepth*.01);
					NoteWatcherSeen(false);
				}
				FVector2D Near=XZ(M->Player->Pos);
				if(RemotePresent && FVector2D::DistSquared(Partner.At,BinVisitor.At)<FVector2D::DistSquared(Near,BinVisitor.At)) Near=Partner.At;
				const FVector2D Delta=Near-BinVisitor.At;
				BinVisitor.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
				const FVector WatcherEye=BinVisitor.DistantEyes[0].IsValid()
					? BinVisitor.DistantEyes[0]->GetComponentLocation()
					: S47Three::ToUE(BinVisitor.At.X,M->Player->GroundAt(BinVisitor.At.X,BinVisitor.At.Y,ShopFloor)+1.58,BinVisitor.At.Y);
				auto ClearSight=[&](const FVector& ClerkEye)
				{
					FHitResult TraceHit;
					return !VisibleHit(ClerkEye,WatcherEye,TraceHit,true);
				};
				bool bDespawn=WatcherDespawnsForClerk(XZ(M->Player->Pos),BinVisitor.At,[&]{ return ClearSight(M->Player->EyeUE()); });
				if(!bDespawn && RemotePresent)
					bDespawn=WatcherDespawnsForClerk(Partner.At,BinVisitor.At,[&]{ return ClearSight(CrewEye(1)); });
				if(bDespawn) RunFromBin();
			}
		}
	}

	FFigure ExtraClerk;
	TArray<FVector2D> ExtraRoute;
	TWeakObjectPtr<UStaticMeshComponent> PayEnvelope, FiledSlipPaper;
	TWeakObjectPtr<UTextRenderComponent> SlipText, FiledSlipText;
	double ExtraPause=0.;
	int32 ExtraLeg=0, ExtraAtTicket=0, Punch=0;
	bool bExtraScheduled=false, bExtraPresent=false, bExtraMet=false, bClockChecked=false, bExtraLeft=false;
	enum class EPaySlip : uint8 { Unsigned, Held, Paid };
	EPaySlip PaySlip=EPaySlip::Unsigned;

	static FVector2D PayrollStop(int32 Leg)
	{
		const FVector2D Stops[]={{7978.05,2067.50},{7978.52,2072.35},{7978.35,2075.70}};
		return Stops[Leg%UE_ARRAY_COUNT(Stops)];
	}
	void ShowClaimSlip()
	{
		if(PayEnvelope.IsValid() || !M->Web) return;
		PayEnvelope=Prop(TEXT("/Engine/BasicShapes/Cube"),{ExtraClerk.At.X,ShopFloor+1.03,ExtraClerk.At.Y},
			{16.,1.2,9.},TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
	}
	void LetterSlip()
	{
		if(SlipText.IsValid() || !PayEnvelope.IsValid()) return;
		SlipText=Component<UTextRenderComponent>(M->Web);
		SlipText->SetText(FText::FromString(FString::Printf(TEXT("DRAWER PAY\nDESK %03d"),Punch)));
		SlipText->SetWorldSize(1.65f);
		SlipText->SetTextRenderColor(FColor(35,27,22));
		SlipText->SetHorizontalAlignment(EHTA_Center);
		SlipText->SetVerticalAlignment(EVRTA_TextCenter);
		SlipText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	void DrawClaimSlip()
	{
		if(!PayEnvelope.IsValid()) return;
		const double Heading=FMath::DegreesToRadians(ExtraClerk.Yaw);
		const FVector2D Right(-FMath::Sin(Heading),FMath::Cos(Heading));
		const FVector2D Forward(FMath::Cos(Heading),FMath::Sin(Heading));
		const FVector2D Grip=ExtraClerk.At+Right*.25+Forward*.10;
		const double Floor=M->Player->GroundAt(Grip.X,Grip.Y,ShopFloor);
		PayEnvelope->SetWorldLocationAndRotation(S47Three::ToUE(Grip.X,Floor+.84,Grip.Y),FRotator(0.,ExtraClerk.Yaw+90.,0.));
		LetterSlip();
		if(SlipText.IsValid()) SlipText->SetWorldLocationAndRotation(S47Three::ToUE(Grip.X+Forward.X*.009,Floor+.84,Grip.Y+Forward.Y*.009),FRotator(0.,ExtraClerk.Yaw,0.));
	}
	void FileSlipAtBoard()
	{
		if(FiledSlipText.IsValid()) return;
		const FVector Position=BoardMark.Aim+FVector(.22,-.18,.017);
		FiledSlipPaper=Prop(TEXT("/Engine/BasicShapes/Cube"),Position-FVector(0,.05,0),{24,1.2,12},TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
		if(FiledSlipPaper.IsValid()) BoardParts.Add(FiledSlipPaper.Get());
		FiledSlipText=Component<UTextRenderComponent>(M->Web);
		FiledSlipText->SetWorldLocationAndRotation(S47Three::ToUE(Position+FVector(0,0,.009)),BoardPrintRotation);
		FiledSlipText->SetWorldSize(2.f);
		FiledSlipText->SetText(FText::FromString(FString::Printf(TEXT("HELD  /  DESK %03d\nDUPLICATE PUNCH"),Punch)));
		FiledSlipText->SetHorizontalAlignment(EHTA_Center);
		FiledSlipText->SetTextRenderColor(FColor(109,33,20));
		FiledSlipText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BoardParts.Add(FiledSlipText.Get());
	}
	void ClearFiledSlip()
	{
		if(FiledSlipPaper.IsValid())
		{
			BoardParts.Remove(FiledSlipPaper.Get()); FiledSlipPaper->DestroyComponent(); FiledSlipPaper.Reset();
		}
		if(FiledSlipText.IsValid())
		{
			BoardParts.Remove(FiledSlipText.Get()); FiledSlipText->DestroyComponent(); FiledSlipText.Reset();
		}
	}
	void ClearCarriedSlip()
	{
		if(PayEnvelope.IsValid()) PayEnvelope->DestroyComponent();
		if(SlipText.IsValid()) SlipText->DestroyComponent();
		PayEnvelope.Reset(); SlipText.Reset();
	}
	void ClearExtraClerk()
	{
		ExtraClerk.Remove(); ExtraRoute.Reset(); bExtraPresent=false;
		ClearCarriedSlip();
	}
	void StepExtraClerk(double Dt)
	{
		if(!bExtraPresent) return;
		if(ExtraPause>0.)
		{
			ExtraPause-=Dt; ExtraClerk.Draw(M->Player,false); DrawClaimSlip(); return;
		}
		if(ExtraRoute.IsEmpty())
		{
			if(bExtraLeft && FVector2D::Distance(ExtraClerk.At,DoorOutside)<.10) { ClearExtraClerk(); return; }
			const FVector2D Goal=bExtraLeft ? DoorOutside : PayrollStop(ExtraLeg);
			ExtraRoute=Path(ExtraClerk.At,Goal);
			if(ExtraRoute.IsEmpty()) { ExtraPause=.30; return; }
		}
		Move(ExtraClerk,ExtraRoute,bExtraLeft?1.55:.92,Dt); DrawClaimSlip();
		if(ExtraRoute.IsEmpty() && !bExtraLeft) { ++ExtraLeg; ExtraPause=5.; }
	}
	FFigure MorningDriver;
	TWeakObjectPtr<UStaticMeshComponent> MorningCar, MorningBadge;
	TWeakObjectPtr<UTextRenderComponent> MorningBadgeText;
	TWeakObjectPtr<UStaticMeshComponent> ReaderBase, ReaderLift; // (ReaderLift: MODEL-LIFT A, the focus outline goes to whichever is drawn)
	TArray<TWeakObjectPtr<USceneComponent>> ReaderParts;
	struct FOnBelt {};
	struct FInBag {};
	struct FBagArc { FVector Start; double Elapsed = 0.; };
	struct FCheckoutSlot
	{
		ES47Product Product = ES47Product::None;
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		TVariant<FOnBelt,FBagArc,FInBag> Position;
	};
	FCheckoutSlot Groceries[FS47MidnightCounter::MaxBasketSize];
	TArray<TWeakObjectPtr<USceneComponent>> BagParts, BagWalls, CarriedParts;
	TWeakObjectPtr<USceneComponent> CarryPivot;
	double Handover=0.;
	void ClearCarry()
	{
		for(auto Part:CarriedParts) if(Part.IsValid()) Part->DestroyComponent();
		CarriedParts.Reset(); if(CarryPivot.IsValid()) CarryPivot->DestroyComponent();
		CarryPivot.Reset(); Handover=0.;
	}
	void CarryBag(double Dt)
	{
		if(!CarryPivot.IsValid()) return;
		FVector Grip=S47Three::ToUE(Patron.At.X,M->Player->GroundAt(Patron.At.X,Patron.At.Y,ShopFloor)+.65,Patron.At.Y)
			+FRotator(0,Patron.Yaw-90.,0).RotateVector(FVector(0,30,0));
		if(Patron.Rig && Patron.Rig->Mesh.IsValid())
		{
			auto* Body=Patron.Rig->Mesh.Get();
			if(Body->GetBoneIndex(TEXT("hand_r"))!=INDEX_NONE) Grip=Body->GetSocketLocation(TEXT("hand_r"));
		}
		Handover=FMath::Min(.32,Handover+Dt);
		const double T=Handover/.32;
		CarryPivot->SetWorldLocation(FMath::Lerp(S47Three::ToUE(BagBottom),Grip-FVector(0,0,23),T)
			+FVector(0,0,6.*FMath::Sin(UE_PI*T)));
	}
	TWeakObjectPtr<UTextRenderComponent> TillAmountText;
	int32 DisplayedCount = INDEX_NONE;
	FString TotalOnDisplay;
	void ClearBasket()
	{
		for (FCheckoutSlot& Slot : Groceries)
		{
			if (Slot.Mesh.IsValid()) Slot.Mesh->DestroyComponent();
			Slot = FCheckoutSlot();
		}
		for (auto Part : BagParts) if (Part.IsValid()) Part->DestroyComponent();
		BagParts.Reset(); BagWalls.Reset();
		if (TillAmountText.IsValid()) TillAmountText->DestroyComponent();
		DisplayedCount = INDEX_NONE;
		TotalOnDisplay.Reset();
	}
	void OpenBag()
	{
		// Open kraft sack, set behind the scanned goods with an uninterrupted view from the till (D324: swapped for SM_CalicheLift_PaperBag when imported).
		UStaticMeshComponent* LiftBag = nullptr;
		if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PaperBag")) != nullptr)
		{
			LiftBag = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PaperBag"), BagBottom, {28, 18, 22});
			if (LiftBag)
			{
				BagParts.Add(LiftBag);
				BagWalls.Add(LiftBag);
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, LiftBag, BagBottom.Y);
			}
		}
		const auto Paper = [this, LiftBag](const FVector& Offset, const FVector& Cm)
		{
			if (auto* Side=Prop(TEXT("/Engine/BasicShapes/Cube"),BagBottom+Offset,Cm,TEXT("/Game/Free/Town/gas_station/Materials/M_Cardboard")))
			{
				BagParts.Add(Side); BagWalls.Add(Side);
				if (LiftBag) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Side);
			}
		};
		Paper({0,0,0}, {28,18,.6});
		Paper({-.138,.003,0}, {.45,18,21});
		Paper({.138,.003,0}, {.45,18,21});
		Paper({0,.003,-.088}, {28,.45,22});
		Paper({0,.003,.088}, {28,.45,20});
		TillAmountText=Component<UTextRenderComponent>(M->Web);
		TillAmountText->SetWorldSize(2.7f);
		TillAmountText->SetHorizontalAlignment(EHTA_Center);
		TillAmountText->SetVerticalAlignment(EVRTA_TextCenter);
		TillAmountText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TillAmountText->SetCastShadow(false);
		TillAmountText->SetTextRenderColor(FColor(184,246,158));
		// The low cashier display sits beside the terminal, with space for the reader to its left.
		const FVector Sign(7981.85,ShopFloor+1.065,2070.26);
		auto* Stem=Prop(TEXT("/Engine/BasicShapes/Cube"),Sign-FVector(0,.105,0),{4.,3.,10.5},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
		if (Stem) BagParts.Add(Stem);
		auto* Screen=Prop(TEXT("/Engine/BasicShapes/Cube"),Sign,{23.,3.,6.},TEXT("/Game/Free/Town/gas_station/Materials/M_Black"));
		if (Screen) BagParts.Add(Screen);
		// MODEL-LIFT A (s47.look.GasModels.Checkout): the modelled display, standing where the stem stands; TillAmountText stays
		if (auto* Display=S47CalicheLift::MakePart(M->Web,S47CalicheLift::EObject::Checkout,TEXT("SM_CalicheLift_CashierDisplay"),FTransform(S47Three::ToUE(Sign-FVector(0,.105,0)))))
		{
			BagParts.Add(Display);
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout,Display,Sign.Y-.105); // (stands on the counter top: onto the modelled one with Counter)
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout,Stem);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout,Screen);
		}
		TillAmountText->SetWorldLocationAndRotation(S47Three::ToUE(Sign+FVector(0,.033,.0165)),FRotator(0,90,0));
	}
	static FVector BagPosition(int32 I) { return S47Three::ToUE(BagBottom+FVector((I-1)*.052,.10+I*.025,0)); }
	void BagGroceries(double Dt)
	{
		for (int32 I=0; I<UE_ARRAY_COUNT(Groceries); ++I)
		{
			FCheckoutSlot& Slot=Groceries[I];
			FBagArc* Arc=Slot.Position.TryGet<FBagArc>();
			if (!Arc || !Slot.Mesh.IsValid()) continue;
			Arc->Elapsed+=Dt;
			const double Alpha=FMath::Min(Arc->Elapsed/.32,1.);
			Slot.Mesh->SetWorldLocation(FMath::Lerp(Arc->Start,BagPosition(I),Alpha)+FVector(0,0,27.*FMath::Sin(Alpha*PI)));
			if (Alpha>=1.) Slot.Position.Emplace<FInBag>();
		}
	}

	FString VehiclePlate, CopiedPlate;
	const FMark& PlateMark() const { return PlateMarks[Number-1]; }
	bool On=false, OldFront=false, OldBay=false;
	bool Clean=false, Binned=false, Caught=false;
	FS47MidnightRetail Retail;
	// s47.caliche.WholeShop: the stocked sections beyond the grocery endcap, their stockroom cartons and shelf-edge tags.
	FS47MidnightShelves Shelves;
	int32 HeldSection=INDEX_NONE, SectionPickSerial=INDEX_NONE;
	bool bSectionsBuilt=false;
	bool bDressOnly=false; // ONE-STATION-20261208: built by Dress() as static dressing outside the Night Shift (no shift runs on it)
	bool bRackMopModel=false; int8 CubeMopHidden=-1; // INT-D321: the dress-only cube mop against the back rooms' modelled one (StepDressed)
	TWeakObjectPtr<UStaticMeshComponent> SectionCartons[FS47MidnightShelves::SectionCount];
	TWeakObjectPtr<UTextRenderComponent> SectionCartonLabels[FS47MidnightShelves::SectionCount];
	FTransform SectionCartonHome[FS47MidnightShelves::SectionCount];
	TWeakObjectPtr<UTextRenderComponent> SectionTags[FS47MidnightShelves::FacingCount];
	TArray<TWeakObjectPtr<UStaticMeshComponent>> SectionUnits[FS47MidnightShelves::FacingCount];
	// MODEL-LIFT wave 2 (stock slice 2, s47.look.GasModels.Goods): each stocked facing's count drawn as modelled units, one instanced
	// component per unit mesh; the handles per grocery row and section facing (INDEX_NONE: not drawn, the old look stays)
	S47CalicheLift::FGoodsDrawer Goods;
	TArray<int32> GroceryGoods, SectionGoods;
	FS47MidnightStoreLook StoreLook;
	// S1 TrueForm (S47MidnightTurn, s47.caliche.TrueForm): the turn and what it may touch in the shop; bound before each use.
	FS47MidnightTurn Turn;
	void BindTurn()
	{
		FS47MidnightTurn::FContext C;
		C.M=M; C.Floor=ShopFloor; C.DoorOutside=DoorOutside; C.DoorInside=DoorInside; C.Pavement=Pavement; C.TubeSpot=DoubleSpot(); C.BinAim=AtBin(.42,.95,0);
		C.Power=[this](bool bLit) { if(CircuitOut) return; StoreLook.SetPower(M,bLit); AS47Props::SetLitPower(TEXT("gasInsideTubes"),bLit); };
		C.Strike=[this](int32 Hurt,const TCHAR* Touch) { if(!Caught) Strike(Hurt,Touch); };
		C.Say=[this](const FString& Said) { Say(Said); };
		C.Path=[this](const FVector2D& A,const FVector2D& B) { return Path(A,B); };
		C.HandsFree=[this] { return Hand==EHand::Empty && !Gore.CarryingBody(); }; // PLAY-1208: not with a body in the arms
		C.Binned=[this] { return BinPile.Add(FS47MidnightBinPile::EKind::Skin); }; // BINPILE
		if(Traffic && S47MidnightTraffic::On()) C.Clear=[this](const FVector2D& P) { return ClearOfCars(P); }; // D320: round parked cars
		Turn.Bind(MoveTemp(C));
	}
	// S6 Glimpses (S47MidnightGlimpse, s47.caliche.Glimpses): creatures seen in ordinary play; bound at clock-in.
	FS47MidnightGlimpse Glimpse;
	void BindGlimpse()
	{
		FS47MidnightGlimpse::FContext C;
		C.M=M; C.Floor=ShopFloor; C.WindowSpot=FS47MidnightStation::WatcherSpot(2,false); C.AisleSpot={7976.3,2074.05};
		// D319 fix: CAM 01 looks over the cigarette canopy on the long counter (FLO+2.06..2.44, x 7979.2..7980.0, z 2071.3..2075.3);
		// at the double's spot 7981.45,2072.80 it showed a body only from 0.5 to 1.6 m. Here, 0.6 m in from the counter's back and 1.5 m
		// behind the clerk at the terminal, CAM 01 shows it from 0.8 to 1.8 m (feet hidden by the counter, the canopy over its head).
		C.BehindSpot={7980.60,2072.20}; C.TerminalStand=XZ(TerminalMark.Stand); C.BayInside=BayInside; C.DoorOutside=DoorOutside; C.AtTill=AtTill;
		C.SalesCamera=S47MidnightWatch::Cameras[0].Mount; C.IslandX=IslandX; C.ParkZ=ParkZ;
		// Review 8 Dec: never stacked on the hunt's warning (SensorReady from the closing gate), the closing (the day driver's car), the
		// tall clerk at any stage, the relief sign-in, the payroll visit or the finale.
		C.Calm=[this] { return !Threats && !Caught && !Turn.Busy() && !CircuitOut && !RemotePresent
			&& (Double==EDouble::Dormant || Double==EDouble::Armed || Double==EDouble::Gone) && !SensorReady && !MorningCar.IsValid()
			&& !(ReliefCalled && !ReliefDecided) && !bExtraPresent && FinaleMarks<0
			&& !Restless.CustomerAway() && !RestlessFloor.Present(1) // D321: not with S5's customer away from the till (roaming) or its thief in
			&& !Odd.Busy(); }; // S3 Odd: not with an odd visitor here
		C.Taken=[this](const FVector2D& At) { return HasBinFigure() && FVector2D::Distance(BinVisitor.At,At)<S47MidnightGlimpse::TakenReach; };
		C.ParkedCar=[this](FVector2D& OutCar,int32& OutPump) {
			if(Car.IsValid() && (Pump==EPump::Parked || Pump==EPump::Filling || Pump==EPump::Paid)) { OutCar={CarX(),ParkZ}; OutPump=Number; return true; }
			return Traffic && Traffic->ParkedAtPump(OutCar,OutPump); }; // D321: or a customer's car at a pump (S4) that is not about to leave
		C.ForecourtBusy=[this] { return (Traffic && Traffic->ForecourtMoving()) || Pump==EPump::Arriving || Pump==EPump::Leaving; }; // D321
		C.Say=[this](const FString& Said) { Say(Said); };
		C.Path=[this](const FVector2D& A,const FVector2D& B) { return Path(A,B); };
		Glimpse.Bind(MoveTemp(C));
	}
	// S3 Odd (S47MidnightOdd, s47.caliche.OddVisitors): the odd visitors; bound at clock-in.
	FS47MidnightOdd Odd;
	FS47MidnightStaffRoom StaffRoom; // STAFF ROOM (S47MidnightStaffRoom.h, s47.caliche.StaffRoom): the staff room in the parts room
	void BindOdd()
	{
		FS47MidnightOdd::FContext C;
		C.M=M; C.Floor=ShopFloor; C.ShirtSpot={7980.25,2068.95}; C.TillStand=XZ(Marks[0].Stand); C.Bin=YardCentre();
		C.Yard[0]={7965.0,2075.3}; C.Yard[1]={7963.6,2075.0}; C.Beyond[0]={7979.3,2062.2}; C.Beyond[1]={7978.5,2061.0};
		C.CounterTop=FVector(7980.15,ShopFloor+.959,2069.74);
		C.PumpNozzle[0]=Aim(Marks[9]); C.PumpNozzle[1]=Aim(Marks[10]); C.PumpStand[0]=XZ(Marks[9].Stand); C.PumpStand[1]=XZ(Marks[10].Stand);
		// Never stacked: a hunt, a turn, a glimpse, a power cut, a shared shift, the tall clerk, the relief sign-in, the payroll visit, the
		// closing, the finale, S5's roaming customer or thief; the hunt's warning only for the singer (bWarningOk).
		C.Calm=[this](bool bWarningOk) { return !Threats && !Caught && !Turn.Busy() && !Turn.HoldsQueue() && !Glimpse.Busy() && !CircuitOut && !RemotePresent
			&& !Crew.Active && (Double==EDouble::Dormant || Double==EDouble::Gone) && (bWarningOk || !SensorReady) && !MorningCar.IsValid()
			&& !(ReliefCalled && !ReliefDecided) && !bExtraPresent && FinaleMarks<0 && !Restless.CustomerAway() && !RestlessFloor.Present(1); };
		C.Warning=[this] { return SensorReady && !Threats; };
		C.TillFree=[this] { return Visitor==EVisitor::Away && !RestlessFloor.Present(1) && (AislePhase==EAisle::Before || AislePhase==EAisle::Done)
			&& !(Traffic && Traffic->DriverOnTheWay()); };
		// (G-05's eyes may stand at the road, the island, the window or the door meanwhile: not at the container)
		C.BinFree=[this] { return YardLid.IsValid() && (BinVisit==EBin::Quiet || BinVisit==EBin::Watching) && CopyWatchers.IsEmpty() && LidAngle<BinPile.LidRest()+1.; }; // BINPILE: at rest on the heap
		C.Lid=[this](double Angle) { PoseYardLid(Angle); };
		C.Bell=[this] { if(!CounterBell()) Bell(); };
		C.AimHits=[this](const FVector2D& At,double Height) { FFigure Probe; Probe.At=At; Probe.Stature=FMath::Max(.5,Height/1.85); return AimHitsFigure(Probe); };
		C.Traffic=[this] { return Traffic.Get(); };
		C.Say=[this](const FString& Said) { Say(Said); };
		Odd.Bind(MoveTemp(C));
	}
	// BINPILE (review 8 Dec): a copy watcher standing where the leaned stack's walk block now is steps to a free lurk spot (FreeLurkSpot
	// sees the block, so it is never chosen again), as ClearOfCars moves a figure out of a parked car's block.
	void ClearLurkersFromPile()
	{
		for(int32 I=0;I<CopyWatchers.Num();++I)
		{
			FFigure& Watcher=CopyWatchers[I];
			const bool bInside=M && M->Web && M->Web->Colliders().ContainsByPredicate([&Watcher](const FS47Rect& R) {
				return R.Id==FS47MidnightBinPile::BlockId() && Watcher.At.X>R.MinX-.22 && Watcher.At.X<R.MaxX+.22 && Watcher.At.Y>R.MinZ-.22 && Watcher.At.Y<R.MaxZ+.22; });
			if(!bInside) continue;
			const FVector2D Was=Watcher.At;
			Watcher.At=FVector2D(1e9,1e9); // (not holding its own spot while one is chosen)
			Watcher.At=FreeLurkSpot();
			Watcher.Draw(M->Player,false);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: bin pile moved copy watcher %d from %.2f,%.2f to %.2f,%.2f"),I,Was.X,Was.Y,Watcher.At.X,Watcher.At.Y);
		}
	}
	// BINPILE (S47MidnightBinPile, s47.caliche.BinPile): at clock-in, after the yard bin; S2's thrown bodies go to it (S1's skin: BindTurn).
	FS47MidnightBinPile::FContext BinPileContext()
	{
		FS47MidnightBinPile::FContext C;
		C.M=M; C.Gore=&Gore; C.Centre=YardCentre(); C.DoorOutside=DoorOutside; C.DoorInside=DoorInside;
		C.AtBin=[this](double X,double Y,double Z) { return AtBin(X,Y,Z); };
		C.Say=[this](const FString& Said) { Say(Said); };
		C.Blocked=[this] { ClearLurkersFromPile(); };
		return C;
	}
	void BindBinPile(int32 Night)
	{
		BinPile.Begin(BinPileContext(),Night,S47MidnightBinPile::Signed());
		Gore.OnBinned=[this](bool bCopy) { return BinPile.Add(bCopy ? FS47MidnightBinPile::EKind::Copy : FS47MidnightBinPile::EKind::Local); };
	}
	FS47MidnightFocus Focus;
	TArray<TWeakObjectPtr<USceneComponent>> TillFixtures;
	TWeakObjectPtr<UStaticMeshComponent> ScannerBeam, ScannerBeamLift; // (ScannerBeamLift: MODEL-LIFT A, follows the power as ScannerBeam does)
	int32 RequestedRows=0, PendingShopperRows=0, ReserveRequest=0, UnavailableRows=0;
	int32 DisplaySales=0, ReserveSales=0;
	TArray<FString> StockoutNotes;
	TWeakObjectPtr<UStaticMeshComponent> ReserveUnits[FS47MidnightRetail::RowCount][3];
	bool bUnpacking=false;
	TArray<TWeakObjectPtr<USceneComponent>> StockFixtures;
	TWeakObjectPtr<UStaticMeshComponent> ShelfUnits[FS47MidnightRetail::RowCount][FS47MidnightRetail::RowCapacity];
	TWeakObjectPtr<UStaticMeshComponent> CartonSample, CarriedStockPack;
	FMark StockBins[FS47MidnightRetail::RowCount]={
		{TEXT("BackStockCola"),FVector::ZeroVector,FVector::ZeroVector},
		{TEXT("BackStockCrackers"),FVector::ZeroVector,FVector::ZeroVector},
		{TEXT("BackStockBatteries"),FVector::ZeroVector,FVector::ZeroVector}};
	TWeakObjectPtr<UStaticMeshComponent> BinUnits[FS47MidnightRetail::RowCount][FS47MidnightRetail::BinCapacity];
	TWeakObjectPtr<UTextRenderComponent> PackingSlip;
	FTransform CartonHome;
	int32 Threats=0, AtDoor=0, PendingAppearance=INDEX_NONE, PendingTag=INDEX_NONE, ObservedTag=INDEX_NONE;
	ES47MapPacket Packet=ES47MapPacket::None, PendingPacket=ES47MapPacket::None;
	TArray<TWeakObjectPtr<USceneComponent>> MapParts;
	TArray<TWeakObjectPtr<USceneComponent>> TagParts, PartsCabinets;
	TUniquePtr<S47MidnightDressing::FSwap> CabinetSwap; // MODELS5: the modelled bank against the cube bank
	TWeakObjectPtr<UStaticMeshComponent> Sidearm, SidearmTray, SidearmTrayLift; // (SidearmTrayLift: MODEL-LIFT A)
	bool HoldingSidearm=false, Holstered=false;
	int32 Cartridges=6;
	double ReloadTime = 0.;
	FTransform TrayTransform;
	double ShotStun=0.;
	ESensorPlace SensorPlace=ESensorPlace::Off;
	TWeakObjectPtr<UStaticMeshComponent> PortableSensor;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> SensorPads;
	bool SensorReady=false, SensorFired=false, SensorHitLeaper=false;
	FVector2D DetectionPoint=FVector2D::ZeroVector;
	double ObservedSensorHold=0.;
	TWeakObjectPtr<UStaticMeshComponent> FleetBox, Alarm;
	bool bFleetOrder=false, bCaseDelivered=false;
	EPump Pump=EPump::Off;
	int32 Number=0, Gallons=0;
	double CarZ=2039.0, Fuel=0;
	TWeakObjectPtr<UStaticMeshComponent> Car;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Hose;
	// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): the car's place in the sound (a panner moved with it), the driver's wait and
	// honks, the hose bell rung on this visit, the hunter's stride to its next footfall
	TSharedPtr<FS47AudioNode> CarPan;
	double PumpWait=0., HunterStrideLeft=0.;
	int32 PumpHorns=0, HunterFootfalls=0;
	EPump HornStage=EPump::Off;
	bool HoseRung=false;
	// ---- S4 TRAFFIC (s47.caliche.Traffic): customers come by car (S47MidnightTraffic.cpp). Arrive waits here until the car is parked. ----
	TUniquePtr<FS47MidnightTraffic> Traffic;
	TOptional<FVector2D> TrafficDoor;
	int32 TrafficAppearance=INDEX_NONE, TrafficTag=INDEX_NONE, TrafficRows=0;
	ES47MapPacket TrafficPacket=ES47MapPacket::None;
	void StepTraffic(double Dt)
	{
		if(!Traffic) return;
		FS47MidnightTraffic::FFrame Frame;
		Frame.Clerk=XZ(M->Player->Pos);
		Frame.FleetPump=(Pump==EPump::Off || Pump==EPump::Gone) ? 0 : Number;
		Frame.bFleetMoving=Pump==EPump::Arriving || Pump==EPump::Leaving;
		Frame.bFleetGone=Pump==EPump::Gone;
		Frame.bHunt=Threats>0;
		Frame.bWalker=Visitor!=EVisitor::Away; Frame.Walker=Patron.At;
		for(const FFigure* Fig:{&Alien,&Leaper,&ReliefWorker,&Partner,&ExtraClerk,&TallClerk,&BinVisitor,&AisleWalker,&MorningDriver}) // review 8 Dec
			if((Fig->Root.IsValid() || Fig->Static.IsValid()) && !(Fig==&Alien && Turn.HoldsHunter())) Frame.Others.Add(Fig->At); // D320: not the hidden hunter
		{ FVector2D FormAt; double FormHeight=0.; if(Turn.Target(FormAt,FormHeight)) Frame.Others.Add(FormAt); } // D320: S1's turned customer or form
		for(const FFigure& Fig:CopyWatchers) if(Fig.Root.IsValid() || Fig.Static.IsValid()) Frame.Others.Add(Fig.At);
		if(RestlessFloor.Thief.Root.IsValid() || RestlessFloor.Thief.Static.IsValid()) Frame.Others.Add(RestlessFloor.Thief.At); // D320: S5's local on foot
		{ FVector2D OddAt; if(Odd.FigureAt(OddAt)) Frame.Others.Add(OddAt); } // S3 Odd: the singer at his pump, the hairy one
		Traffic->Step(Dt,Frame);
	}
	static constexpr double IslandX=7989.75, ParkZ=2052.75, ExitZ=2075.;
	double Side() const { return Number==2?-1.:1.; }
	double CarX() const { return IslandX+3.7*Side(); }
	const FMark& PumpMark() const { return Marks[Number==2?10:9]; }
	double HuntTime=0, Repath=0, BrowseTime=0, Lost=0, SpillTime=0;
	int32 ClerkHealth=100;
	// G-06 (s47.caliche.CarryInjury): health limit carried from the timecard, and the lowest health since the clock-in or the dressing.
	int32 HealthCap=100, LowestHealth=100;
	double TrackerRecovery=0., DressingTime=0., NextHealthPoint=0.;
	bool DressingUsed=false;
	TWeakObjectPtr<UStaticMeshComponent> AidCabinet;
	FVector2D PreviousPlayer=FVector2D::ZeroVector;
	int32 Knocks=0, DoorUnderPressure=INDEX_NONE, BrokenDoor=INDEX_NONE;
	double NextKnock=0, DoorRest=0, HeardRest=0;
	FS47MidnightFootsteps Footsteps;
	FFigure Leaper;
	ELeap Leap=ELeap::Patrol;
	FVector2D Launch, Landing, LastShot;
	TArray<FVector2D> CrawlPath;
	double SearchShot=0., LeapTime=0., CrawlRepath=0., VentCheck=0., VentRest=0.;
	int32 Lunges=0, Grazes=0, VentChecks=0;
	bool Duo=false, InVent=false, InspectVent=false, StartedAtBay=true;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Duct;
	bool GazeSensitive=false, GazeHeld=false, GazeHintGiven=false;
	TWeakObjectPtr<UStaticMeshComponent> BreakerBox;
	bool CircuitOut=false;
	double CallCooldown=0., ListenForBell=0., GazeSoundIn=0., AgitatedTime=0.;
	int32 PrepareCue=0;
	struct FUvClue { TWeakObjectPtr<UStaticMeshComponent> Mesh; TWeakObjectPtr<UMaterialInstanceDynamic> Mat; FVector Aim=FVector::ZeroVector; };
	TArray<FUvClue> UvClues;
	int32 UvCluesFoundMask=0;
	int32 ShopUpgradesMask=0;
	TWeakObjectPtr<UStaticMeshComponent> DeskRadioMesh;
	TSharedPtr<FS47Receiver> DeskRadioReceiver;
	bool PatronUvCopy=false;
	bool PatronUvSheenActive=false;
	TWeakObjectPtr<UStaticMeshComponent> PatronUvMarks[2];
	double CopyTellClock=0.;
	double RadioDriftClock=0.;
	void ClearPatronUvMarks()
	{
		for(auto& Mark:PatronUvMarks)
		{
			if(Mark.IsValid()) Mark->DestroyComponent();
			Mark.Reset();
		}
		PatronUvSheenActive=false;
	}
	void InstallUvClues()
	{
		UvClues.Reset(); UvCluesFoundMask=0;
		if(!IsValid(M) || !M->Web) return;
		auto* DecalQuad=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_UvNoteQuad.SM_CalicheLift_UvNoteQuad"),nullptr,LOAD_NoWarn|LOAD_Quiet);
		auto* DecalMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CalicheService/Lift/CounterExtras/Materials/M_CalicheLift_UvNoteDecal.M_CalicheLift_UvNoteDecal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
		auto* FallbackBase=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque"));
		auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
		const bool bHasCustomDecal=(DecalQuad && DecalMat);
		if(!bHasCustomDecal && (!FallbackBase || !Cube)) return;
		UMaterialInstanceDynamic* FallbackPhosphor=nullptr;
		if(!bHasCustomDecal)
		{
			FallbackPhosphor=UMaterialInstanceDynamic::Create(FallbackBase,M->Web);
			FallbackPhosphor->SetVectorParameterValue(TEXT("Color"),FLinearColor(.06f,.22f,.32f));
			FallbackPhosphor->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(.28f,.88f,1.f));
			FallbackPhosphor->SetScalarParameterValue(TEXT("EmissivePower"),3.8f);
		}
		struct FMarkSpec { FVector At; FVector CubeExtent; FRotator Rot; };
		if(YardGround<=0. && IsValid(M->Player))
		{
			const auto Centre=YardCentre();
			YardGround=M->Player->GroundAt(Centre.X,Centre.Y,5.3);
			FHitResult Ground;
			if(VisibleHit(S47Three::ToUE(Centre.X,YardGround+.85,Centre.Y),S47Three::ToUE(Centre.X,YardGround-.50,Centre.Y),Ground) && Ground.ImpactNormal.Z>.65)
				YardGround=Ground.ImpactPoint.Z*.01;
		}
		const FMarkSpec Specs[]={
			// Three 1986 SARO/Caliche handwritten phosphor notes revealed under a 365 nm UV filter beam:
			{{Breaker.Aim.X-.14,Breaker.Aim.Y-.28,Breaker.Aim.Z+.10},{2.,16.,22.},FRotator::ZeroRotator},
			{{7973.85,ShopFloor+1.26,2075.10},{22.,14.,2.},FRotator(0.,0.,-14.)},
			{AtBin(.48,.72,-.22),{2.,12.,16.},FRotator(0.,-90.,8.)},
		};
		for(int32 Idx=0; Idx<UE_ARRAY_COUNT(Specs); ++Idx)
		{
			const FMarkSpec& Spec=Specs[Idx];
			auto* C=Component<UStaticMeshComponent>(M->Web);
			UMaterialInstanceDynamic* ClueMid=nullptr;
			if(bHasCustomDecal)
			{
				C->SetStaticMesh(DecalQuad);
				ClueMid=UMaterialInstanceDynamic::Create(DecalMat,M->Web);
				if(auto* NoteTex=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/CalicheService/Lift/CounterExtras/Materials/Textures/T_CalicheUvNote_%d.T_CalicheUvNote_%d"),Idx,Idx),nullptr,LOAD_NoWarn|LOAD_Quiet))
					ClueMid->SetTextureParameterValue(TEXT("NoteTex"),NoteTex);
				ClueMid->SetScalarParameterValue(TEXT("Reveal"),0.f);
				ClueMid->SetScalarParameterValue(TEXT("GlowStrength"),3.2f);
				C->SetMaterial(0,ClueMid);
				const FRotator QuadRot=(Idx==1) ? FRotator(-90.,180.,0.) : (Idx==2) ? FRotator(0.,-90.,0.) : FRotator(0.,180.,0.);
				C->SetWorldLocationAndRotation(S47Three::ToUE(Spec.At),QuadRot);
				C->SetWorldScale3D(FVector(1.));
			}
			else
			{
				C->SetStaticMesh(Cube); C->SetMaterial(0,FallbackPhosphor);
				C->SetWorldLocationAndRotation(S47Three::ToUE(Spec.At),Spec.Rot);
				C->SetWorldScale3D(Spec.CubeExtent*.01);
			}
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false); C->bAffectDynamicIndirectLighting=false;
			C->SetVisibility(false);
			UvClues.Add({C,ClueMid,Spec.At});
		}
	}
	void StepUvClues()
	{
		const bool bUv=IsValid(M) && M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit();
		const bool bBulb=UpgradesOn() && (ShopUpgradesMask & 8)!=0;
		const FVector Eye=bUv && IsValid(M->Player) ? M->Player->EyeUE() : FVector::ZeroVector;
		const FVector Forward=bUv && IsValid(M->Player) ? M->Player->ForwardUE() : FVector::ForwardVector;
		for(const FUvClue& Clue:UvClues)
		{
			UStaticMeshComponent* C=Clue.Mesh.Get();
			if(!C) continue;
			const FVector Delta=S47Three::ToUE(Clue.Aim)-Eye;
			const double Dist=Delta.Size();
			const double Dot=Dist>1. ? FVector::DotProduct(Delta/Dist,Forward) : 0.;
			const double Reveal=FS47MidnightStation::ComputeUvNoteReveal(bUv,Dist,Dot,bBulb);
			const bool bShow=Reveal>0.02;
			if(auto* Mid=Clue.Mat.Get()) Mid->SetScalarParameterValue(TEXT("Reveal"),float(Reveal));
			if(C->GetVisibleFlag()!=bShow) C->SetVisibility(bShow);
		}
	}
	void InstallDeskRadio()
	{
		if(!IsValid(M) || !M->Web) return;
		if(auto* RadioMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_DeskRadio.SM_CalicheLift_DeskRadio"),nullptr,LOAD_NoWarn|LOAD_Quiet))
		{
			auto* C=Component<UStaticMeshComponent>(M->Web);
			C->SetStaticMesh(RadioMesh);
			C->SetWorldLocationAndRotation(S47Three::ToUE(7979.58,ShopFloor+0.950,2071.15),FRotator(0.,90.,0.));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(true);
			DeskRadioMesh=C;
		}
		if(DeskRadioOn() && M->Radio)
		{
			DeskRadioReceiver=M->Radio->Receiver({0.42,1.8});
			DeskRadioReceiver->Pos=DeskRadioMark.Aim;
			DeskRadioReceiver->Set(true,TEXT("caliche"));
			RadioDriftClock=12.;
		}
	}
	bool CycleRadio()
	{
		if(!DeskRadioOn()) return false;
		if(!DeskRadioReceiver && IsValid(M) && M->Radio)
		{
			DeskRadioReceiver=M->Radio->Receiver({0.42,1.8});
			DeskRadioReceiver->Pos=DeskRadioMark.Aim;
		}
		if(!DeskRadioReceiver) return false;
		bool bNextOn=false;
		const FString Next=FS47MidnightStation::NextRadioStation(DeskRadioReceiver->Station,DeskRadioReceiver->bOn,bNextOn);
		DeskRadioReceiver->Set(bNextOn,Next.IsEmpty()?DeskRadioReceiver->Station:Next);
		if(M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.55f,.At=DeskRadioMark.Aim});
		if(!bNextOn) Say(TEXT("Counter radio switched off."));
		else if(Next==TEXT("caliche")) Say(TEXT("Tuned to 1420 AM — Caliche Night Line."));
		else if(Next==TEXT("roswell")) Say(TEXT("Tuned to 1230 AM — Roswell Night Dispatch."));
		else Say(TEXT("Tuned to 1090 AM — dry static and five-figure tones."));
		return true;
	}
	void StepDeskRadio(double Dt, bool bTalking)
	{
		if(!DeskRadioReceiver) return;
		if(!DeskRadioOn()) { DeskRadioReceiver->Set(false); return; }
		DeskRadioReceiver->Power=CircuitOut ? 0. : (PatronUvCopy && Visitor==EVisitor::Waiting ? .85 : 1.);
		DeskRadioReceiver->Muffle=bTalking ? .78 : (Threats>0 ? .22 : 0.);
		if(!CircuitOut && DeskRadioReceiver->bOn && ((PatronUvCopy && Visitor==EVisitor::Waiting) || Threats>0))
		{
			if((RadioDriftClock-=Dt)<=0.)
			{
				RadioDriftClock=Threats>0 ? 8.5 : 11.5;
				DeskRadioReceiver->Drift(1.4,.58);
			}
		}
		else RadioDriftClock=FMath::Max(RadioDriftClock,PatronUvCopy?2.5:10.);
	}
	void StepPatronUvAndTells(double Dt)
	{
		const bool bAtTill=(Visitor==EVisitor::Waiting) && (Patron.Root.IsValid() || Patron.Static.IsValid());
		const bool bUvLit=IsValid(M) && M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit();
		bool bFocus=false;
		if(bAtTill && IsValid(M) && IsValid(M->Player))
			bFocus=FVector2D::Distance(XZ(M->Player->Pos),Patron.At)<=3.4 && AimHitsFigure(Patron,nullptr,360.);
		const bool bWantSheen=PatronUvCopy && bAtTill && bUvLit && bFocus && UvTellsOn();
		PatronUvSheenActive=bWantSheen;
		if(bWantSheen && !PatronUvMarks[0].IsValid() && IsValid(M) && M->Web)
		{
			if(auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")); auto* Base=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque")))
			{
				auto* SheenMat=UMaterialInstanceDynamic::Create(Base,M->Web);
				SheenMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.08f,.38f,.26f));
				SheenMat->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(.16f,.98f,.68f));
				SheenMat->SetScalarParameterValue(TEXT("EmissivePower"),3.2f);
				for(int32 I=0; I<2; ++I)
				{
					auto* C=Component<UStaticMeshComponent>(M->Web);
					C->SetStaticMesh(Sphere); C->SetMaterial(0,SheenMat);
					C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					C->SetCastShadow(false); C->bAffectDynamicIndirectLighting=false;
					PatronUvMarks[I]=C;
				}
			}
		}
		for(int32 I=0; I<2; ++I)
		{
			UStaticMeshComponent* C=PatronUvMarks[I].Get();
			if(!C) continue;
			if(bWantSheen)
			{
				static const FName HeadBone(TEXT("head"));
				const double Floor=M->Player->GroundAt(Patron.At.X,Patron.At.Y,ShopFloor);
				FVector BaseLoc=S47Three::ToUE(Patron.At.X,Floor+1.38,Patron.At.Y);
				if(Patron.Rig && Patron.Rig->Mesh.IsValid() && Patron.Rig->Mesh->GetBoneIndex(HeadBone)!=INDEX_NONE)
					BaseLoc=Patron.Rig->Mesh->GetBoneLocationByName(HeadBone,EBoneSpaces::WorldSpace)+FVector(0.,0.,-14.);
				const FRotator Rot(0.,Patron.Yaw-90.,0.);
				const FVector Side=Rot.RotateVector(FVector(I==0?-5.5:5.5,7.5,I==0?2.:-3.));
				C->SetWorldLocation(BaseLoc+Side);
				C->SetWorldScale3D(I==0 ? FVector(.032,.018,.012) : FVector(.024,.014,.010));
			}
			if(C->GetVisibleFlag()!=bWantSheen) C->SetVisibility(bWantSheen);
		}
		if(PatronUvCopy && bAtTill)
		{
			CopyTellClock+=Dt;
			// Subtle unblinking downward stare & faint ceiling/counter tell every ~9s while copy stands at counter
			Patron.HeadPitch=-0.04+0.03*FMath::Sin(CopyTellClock*0.7);
		}
		else CopyTellClock=0.;
	}
	int32 UvClueInView() const
	{
		if(CVarCalicheUvTells.GetValueOnGameThread()==0 || !IsValid(M) || !IsValid(M->Player) || !M->Night || !M->Night->Flashlight || !M->Night->Flashlight->IsUvLit())
			return INDEX_NONE;
		const bool bBulb=UpgradesOn() && (ShopUpgradesMask & 8)!=0;
		const double MaxDistSq=FMath::Square(bBulb ? 340. : 240.);
		const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
		int32 Best=INDEX_NONE; double BestDot=.90;
		for(int32 I=0;I<UvClues.Num();++I)
		{
			const FVector Delta=S47Three::ToUE(UvClues[I].Aim)-Eye;
			const double DistSq=Delta.SizeSquared();
			if(DistSq>MaxDistSq || DistSq<1.) continue;
			const double D=FVector::DotProduct(Delta.GetSafeNormal(),Forward);
			if(D>BestDot) { BestDot=D; Best=I; }
		}
		return Best;
	}
	static const TCHAR* UvClueText(int32 Index)
	{
		switch(Index)
		{
		case 0: return TEXT("Reyes (UV ink, Oct '86): 'Circuit 3 isn't overloaded. Something outside is leaning on the meter.'");
		case 1: return TEXT("Reyes (UV ink, Oct '86): 'Count the cans twice. Half the new labels don't cast a shadow.'");
		default: return TEXT("Reyes (UV ink, Oct '86): 'If the pump bell rings with no tires on the hose, lock the restroom.'");
		}
	}
	mutable double LastSpillTrace=-100.;
	FS47MidnightPaper WashroomRolls;
	EHand Hand=EHand::Empty;
	TSet<TWeakObjectPtr<UStaticMeshComponent>> LooseBoxes;
	FTransform FleetCaseHome;
	EVisitor Visitor=EVisitor::Away;
	double DriverLookTime=0., DriverLookYaw=90.;
	bool CheckedSecondShelf=false;
	FFigure Patron, Alien, ReliefWorker;
	FS47MidnightSpeech DriverSpeech;
	FFigure Partner;
	FString MirroredTicket;
	int32 ShopperSerial=0, ShopperRole=0;
	int32 ShopperLook=INDEX_NONE; // LOCALS40
	TArray<ES47Product> LastPackedStock;
	TArray<FVector2D> ReliefExit;
	int32 ExpectedBadge=0, ShownBadge=0;
	ES47CountyReply CountyVisitor=ES47CountyReply::Unanswered;
	bool ReliefCalled=false, ReliefDecided=false, ReliefAdmitted=false;
	// G-13: the handover audit on the final night (FinaleMarks -1 = no finale tonight).
	int32 FinaleMarks=-1;
	bool bFinaleTaken=false, bFinaleUniform=false;
	FString FinaleFaces;
	// G-07: an admitted relief copy stays standing in the bay (decided with s47.caliche.ReliefCopyHunts on).
	bool bReliefCopyStays=false, bReliefCopyInBay=false;
	int32 HuntExtra=0;
	TWeakObjectPtr<UStaticMeshComponent> SupplyPickup, SupplyCrate, SupplyPaper, UniformBadge;
	TWeakObjectPtr<UTextRenderComponent> BadgeNumber;
	TWeakObjectPtr<UStaticMeshComponent> CountySupplyMesh;
	ES47Product ReservedCountySupply=ES47Product::None;
	bool DeliveryDue=false, Unloaded=false, SlipSigned=false;
	int32 GroceryCost=0, GroceryDebit=0, GroceryNight=0, GroceryReceived=0, HeldGrocery=INDEX_NONE;
	bool GroceryUnloaded=false, GroceryGateHint=false;
	TWeakObjectPtr<UStaticMeshComponent> GroceryBoxes[FS47MidnightRetail::RowCount];
	TWeakObjectPtr<UStaticMeshComponent> GroceryContents[FS47MidnightRetail::RowCount];
	TWeakObjectPtr<UTextRenderComponent> GroceryLabels[FS47MidnightRetail::RowCount];
	FVector GroceryBases[FS47MidnightRetail::RowCount];
	FTransform GroceryHome[FS47MidnightRetail::RowCount];
	std::array<int,3> CaseLeft{};
	int CaseSize=0, ParkedCases=0;
	int32 RosterNight=1;
	bool CrateShelved=false, BreakerReset=false;
	TArray<TWeakObjectPtr<USceneComponent>> BoardParts;
	TWeakObjectPtr<UStaticMeshComponent> DinerEdition;
	double TruckAge=0.;
	FVector2D LastSeen, Search, HuntGoal;
	bool HasLast=false;
	TArray<FVector2D> CustomerPath, HuntPath;
	TWeakObjectPtr<USceneComponent> Carton, Rubbish, Stain, Bar;
	double SpillSurface=4.36;
	int32 Incidents=0, DisposedIncidents=0, CarriedIncidents=0, WipedThrough=0;
	double WipeSeconds=0.;
	TArray<TWeakObjectPtr<USceneComponent>> Debris;
	TArray<TWeakObjectPtr<USceneComponent>> CheckoutStains;
	FS47MidnightGore Gore; // S2 GORE (s47.caliche.Gore): blood that stays the night, the trail, the mop, the screen
	// TAKE-FX (S47MidnightTakeFx.h, s47.caliche.TakeFx): the SARO abduction's light and sound on the take moments in the back
	FS47MidnightTakeFx TakeFx;
	bool TakeLockerNear=false;
	// TAKE-FX: the clerk held still and down while a taking runs (as a downed crew clerk is held, ApplyClerkCondition); given back after
	TOptional<double> TakeMoveScale;
	void TakeFreeze(bool bHold)
	{
		AS47Walker* P=IsValid(M) ? M->Player.Get() : nullptr;
		if(!P) { TakeMoveScale.Reset(); return; }
		if(bHold && !TakeMoveScale) { TakeMoveScale=P->MoveScale; P->MoveScale=0.; P->SetCrouch(true); }
		else if(!bHold && TakeMoveScale) { P->MoveScale=TakeMoveScale.GetValue(); TakeMoveScale.Reset(); P->SetCrouch(false); }
	}
	// Who 0: this clerk (its own floor, the camera and the screen); 1: the relief (co-op), seen from here
	void TakeFxPlay(S47MidnightTakeFx::EKind Kind,const FVector2D& At,int32 Who,int32 Door=INDEX_NONE)
	{
		if(!IsValid(M) || !M->Player) return;
		const double Floor=Who==0 ? M->Player->FloorY : M->Player->GroundAt(At.X,At.Y,ShopFloor);
		TakeFx.Play(Kind,At,Floor,Who==0,Who,Door);
	}
	FS47MidnightBinPile BinPile; // BINPILE (s47.caliche.BinPile): what is thrown into the yard bin stays and piles up
	FS47MidnightDeathAnim DeathAnim; // DEATHANIM (s47.caliche.DeathAnims): the shot fall and stay lying, the tall clerk flinches
	TWeakObjectPtr<USceneComponent> Mop;
	TArray<TWeakObjectPtr<USceneComponent>> MopParts;
	FTransform MopHome;
	void PlaceMop()
	{
		Mop=Component<USceneComponent>(M->Web.Get());
		const FVector Floor(IncidentMop.Aim.X,ShopFloor+.02,IncidentMop.Aim.Z);
		Mop->SetWorldLocation(S47Three::ToUE(Floor));
		MopHome=Mop->GetComponentTransform();
		const auto Part=[&](const TCHAR* Shape,const FVector& Offset,const FVector& Size,const TCHAR* Material)
		{
			if (auto* Mesh=Prop(Shape,Floor+Offset,Size,Material))
			{
				Mesh->AttachToComponent(Mop.Get(),FAttachmentTransformRules::KeepWorldTransform);
				MopParts.Add(Mesh);
			}
		};
		Part(TEXT("/Engine/BasicShapes/Cylinder"),{0,.055,0},{3,3,136},TEXT("/Game/Free/Town/gas_station/Materials/M_WoodTop"));
		Part(TEXT("/Engine/BasicShapes/Cylinder"),{0,.075,0},{6,6,9},TEXT("/Game/Free/Town/gas_station/Materials/M_Steel"));
		for (int32 Strand=-3; Strand<=3; ++Strand)
			Part(TEXT("/Engine/BasicShapes/Sphere"),{Strand*.027,0,0},{5,12,8},TEXT("/Game/Free/Town/gas_station/Materials/M_PaintCream"));
		// MODELS5 (s47.look.GasModels.Janitor): the modelled string mop (janitor_kit.json: pivot under its head, the handle up +Z) on the
		// same root, so it hangs, is carried and swings as the cubes did; at home in the tool rack's middle clip (7967.28, 2066.191),
		// 17 cm nearer the wall than the cubes' foot. The cubes are its old side.
		// INT-D321: not on the dress-only station (ONE-STATION Dress): there the back rooms' own hung mop (S47MidnightDressing::MakeRackMop,
		// DressJanitor in every mode) is the modelled one, and StepDressed hides these cubes while it shows: never two mops
		if (bDressOnly) return;
		MopSwap.Begin(M->Web.Get(),nullptr);
		if (UStaticMesh* Model=S47MidnightDressing::Mesh(TEXT("/Game/CalicheService/Lift/JanitorKit/SM_CalicheLift_JK_Mop")))
		{
			auto* C=NewObject<UStaticMeshComponent>(M->Web.Get());
			M->Web->AddInstanceComponent(C);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Model);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(Mop.Get());
			C->RegisterComponent();
			C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(7967.28,ShopFloor,2066.191)),FRotator::ZeroRotator);
			MopModel=C;
			const int32 G=MopSwap.Group();
			MopSwap.New(G,C);
			for (const auto& Old:MopParts) if (Old.IsValid()) MopSwap.Old(G,Old.Get());
			MopSwap.Step();
		}
	}
	S47MidnightDressing::FSwap MopSwap{S47MidnightDressing::EPart::Janitor};
	TWeakObjectPtr<UStaticMeshComponent> MopModel;
	TWeakObjectPtr<UMaterialInstanceDynamic> MopModelTint;
	// PLAY-1208 (s47.caliche.MopWater): the strands (MopParts from the third on) go dark with dirty water
	TWeakObjectPtr<UMaterialInstanceDynamic> MopDirt;
	bool bMopTinted=false;
	void TintMop(bool bDirty)
	{
		if(bDirty==bMopTinted) return;
		bMopTinted=bDirty;
		S47CalicheLift::SetMopWater(bDirty ? 1.f : 0.f); // MODELS5: the shop bucket's water (ShopKit) follows the mop water
		// MODELS5: the modelled mop (one slot, its atlas) darkened as a whole through the lift material's TextureTint
		if(MopModel.IsValid())
		{
			if(!MopModelTint.IsValid()) MopModelTint=MopModel->CreateDynamicMaterialInstance(0);
			if(auto* T=MopModelTint.Get()) T->SetVectorParameterValue(TEXT("TextureTint"),bDirty ? FLinearColor(.42f,.33f,.24f) : FLinearColor::White);
		}
		if(!MopDirt.IsValid())
			if(auto* Base=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
			{
				auto* D=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
				D->SetVectorParameterValue(TEXT("Color"),FLinearColor(.17f,.05f,.04f));
				D->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
				D->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
				MopDirt=D;
			}
		for(int32 I=2;I<MopParts.Num();++I) if(auto* Mesh=Cast<UStaticMeshComponent>(MopParts[I].Get()))
		{
			if(bDirty && MopDirt.IsValid()) Mesh->SetMaterial(0,MopDirt.Get());
			// back to the strands' own material by its path, as PlaceMop gives it (a loaded asset, kept by the component)
			else if(!bDirty) if(auto* CleanMat=Asset<UMaterialInterface>(TEXT("/Game/Free/Town/gas_station/Materials/M_PaintCream"))) Mesh->SetMaterial(0,CleanMat);
		}
	}
	bool UseMopRack()
	{
		if (!Mop.IsValid() || !Faces(IncidentMop)) return false;
		if (Hand==EHand::Mop)
		{
			Mop->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Mop->SetWorldTransform(MopHome);
			Hand=EHand::Empty;
			WipeSeconds=0.;
			return true;
		}
		if (Hand!=EHand::Empty) return false;
		auto* Camera=M->Player->FindComponentByClass<UCameraComponent>();
		if (!Camera) return false;
		Carry(EHand::Mop);
		Mop->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
		Mop->SetRelativeLocationAndRotation(FVector(78,27,-58),FRotator(20,0,20));
		return true;
	}
	void RemoveCheckoutStains()
	{
		for (const auto& Part:CheckoutStains) if (Part.IsValid()) Part->DestroyComponent();
		CheckoutStains.Reset();
	}
	TWeakObjectPtr<UStaticMeshComponent> HeldWasteSack;
	void RemoveDebris()
	{
		for(auto Part:Debris) if(Part.IsValid()) Part->DestroyComponent();
		Debris.Reset();
	}
	void DropBrokenStock(bool bAlien)
	{
		++Incidents;
		WipeSeconds=0.;
		const FVector Floor(IncidentParcel.Aim.X,ShopFloor+.014,IncidentParcel.Aim.Z);
		if (Debris.IsEmpty())
		{
			if (auto* Torn=Prop(TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Box_02"),Floor,{15,10,6}))
			{
				Torn->SetWorldRotation(FRotator(0,-28,0));
				Debris.Add(Torn);
			}
			if (auto* Cup=Prop(TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup"),
				Floor+FVector(.16,.06,-.04),{8,8,12}))
			{
				Cup->SetWorldRotation(FRotator(-80,25,0));
				Debris.Add(Cup);
			}
		}
		// Leave the mess on the customer side until the player mops it up (D327 glossy wet ichor / venous spill).
		const TCHAR* FallbackMat=bAlien ? TEXT("/Game/Free/Town/gas_station/Materials/M_HoseGreen") :
			TEXT("/Game/Free/Town/gas_station/Materials/M_PaintRed");
		UMaterialInterface* SpillMat=nullptr;
		if (UMaterialInterface* LitBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"),nullptr,LOAD_NoWarn|LOAD_Quiet))
			if (auto* Mid=UMaterialInstanceDynamic::Create(LitBase,M))
			{
				Mid->SetVectorParameterValue(TEXT("Color"),bAlien ? FLinearColor(.012f,.042f,.012f,1.f) : FLinearColor(.095f,.008f,.006f,1.f));
				Mid->SetScalarParameterValue(TEXT("Roughness"),.05f);
				Mid->SetScalarParameterValue(TEXT("Specular"),.90f);
				Mid->SetScalarParameterValue(TEXT("NativeLighting"),1.f);
				SpillMat=Mid;
			}
		const FVector Splash(IncidentSpill.Aim.X,ShopFloor+.009,IncidentSpill.Aim.Z);
		FRandomStream Pattern(319+Incidents);
		for (int32 I=0; I<9; ++I)
		{
			const FVector Offset=I==0 ? FVector::ZeroVector : FVector(Pattern.FRandRange(-.35,.32),I*.0003,Pattern.FRandRange(-.26,.28));
			const FVector Size=I==0 ? FVector(37,26,.8) : FVector(Pattern.FRandRange(3,22),Pattern.FRandRange(3,15),.7);
			if (auto* Pool=Prop(TEXT("/Engine/BasicShapes/Sphere"),Splash+Offset,Size,SpillMat ? nullptr : FallbackMat))
			{
				if (SpillMat) Pool->SetMaterial(0,SpillMat);
				Pool->SetWorldRotation(FRotator(0,Pattern.FRandRange(-90,90),0));
				Pool->SetCastShadow(false);
				CheckoutStains.Add(Pool);
			}
		}
	}

	void Carry(EHand Load)
	{
		Hand=Load;
		HolsterForLoad();
	}
	// A load in the arms puts a drawn pistol on the belt (Carry; PLAY-1208: a body rolled up too)
	void HolsterForLoad()
	{
		if(!HoldingSidearm || Holstered) return;
		Holstered=true;
		ReloadTime=0.;
		if(Sidearm.IsValid()) Sidearm->SetVisibility(false);
	}
	// PLAY-1208 review (death-anims run 2): a body can be rolled up with the pistol drawn, as any load is lifted (it goes on the
	// belt); only something else in the hands or the skin stops it. HandsFreeForCarrier also says no to a drawn pistol, and with it
	// a clerk who had just shot a customer saw the next prompt behind the body ("Bag the broken stock") and could not take it up.
	bool BodyHandsFree() const { return Hand==EHand::Empty && !Turn.Carrying(); }
	UStaticMeshComponent* HeldBox() const
	{
		if (Hand==EHand::TrashBag) return ShopBag.Get();
		if (Hand==EHand::Carton) return Cast<UStaticMeshComponent>(Carton.Get());
		if (Hand==EHand::SupplyCrate) return SupplyCrate.Get();
		if (Hand==EHand::FleetCase) return FleetBox.Get();
		if (Hand==EHand::SectionCarton) return HeldSection>0 && HeldSection<FS47MidnightShelves::SectionCount ? SectionCartons[HeldSection].Get() : nullptr;
		return Hand==EHand::GroceryCrate && HeldGrocery!=INDEX_NONE ? GroceryBoxes[HeldGrocery].Get() : nullptr;
	}
	bool CanReachBox(UStaticMeshComponent* Box,const FMark& Home) const
	{
		// EASY-USE: a section carton the goods lift draws as its modelled carton is hidden in game itself (IsVisible() false), so once
		// set down d319 never offered it again; it is there while its own visible flag is
		const bool bEasy=FS47MidnightBackrooms::EasyUse();
		if (!Box || !(Box->IsVisible() || (bEasy && Box->GetVisibleFlag() && Box->ComponentHasTag(S47CalicheLift::HiddenOldTag())))) return false;
		if (!LooseBoxes.Contains(TWeakObjectPtr<UStaticMeshComponent>(Box))) return Faces(Home);
		const FVector Eye=M->Player->EyeUE(), Target=Box->Bounds.Origin;
		const FVector Delta=Target-Eye;
		FHitResult Hit;
		if (bEasy) // EASY-USE: a little further, a wider angle, and a surface touching the box (the floor, a shelf it leans on) is no wall
			return Delta.SizeSquared()<=FMath::Square(EasyBoxReachCm) &&
				FVector::DotProduct(Delta.GetSafeNormal(),M->Player->ForwardUE())>EasyBoxDot &&
				// the 22 cm only for what the box stands on (an up-facing surface) or the box itself: never a door leaf or a wall
				(!VisibleHit(Eye,Target,Hit,true) || (Hit.Distance+EasyBoxSlackCm>=Delta.Size() && (Hit.ImpactNormal.Z>.7 || Hit.GetComponent()==Box)));
		return Delta.SizeSquared()<=FMath::Square(245.) &&
			FVector::DotProduct(Delta.GetSafeNormal(),M->Player->ForwardUE())>.935 &&
			!VisibleHit(Eye,Target,Hit,true);
	}
	static constexpr double EasyBoxReachCm=265., EasyBoxDot=.90, EasyBoxSlackCm=22.;
	bool LiftBox(UStaticMeshComponent* Box,EHand Load,const FVector& Grip,const FRotator& Angle)
	{
		auto* Camera=M->Player->FindComponentByClass<UCameraComponent>();
		if (!Box || !Camera) return false;
		const FVector Offset=Box->GetStaticMesh()->GetBoundingBox().GetCenter()*Box->GetComponentScale();
		Box->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
		Box->SetRelativeLocationAndRotation(Grip-Angle.RotateVector(Offset),Angle);
		LooseBoxes.Remove(TWeakObjectPtr<UStaticMeshComponent>(Box));
		Carry(Load);
		return true;
	}
	bool SetBoxDown()
	{
		UStaticMeshComponent* Box=HeldBox();
		if (!Box) return false;
		const FVector Forward=M->Player->ForwardUE();
		const FVector2D Along=FVector2D(Forward.X,Forward.Y).GetSafeNormal();
		const FVector2D Standing=XZ(M->Player->Pos);
		const double Level=M->Player->FloorY;
		const FRotator Flat(0,FMath::RadiansToDegrees(FMath::Atan2(Along.Y,Along.X)),0);
		FTransform Rest(Flat,FVector::ZeroVector,Box->GetComponentScale());
		const FBox Local=Box->GetStaticMesh()->GetBoundingBox().TransformBy(Rest);
		const auto Put=[&](const TCHAR* Said)
		{
			Box->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Box->SetWorldTransform(Rest);
			LooseBoxes.Add(TWeakObjectPtr<UStaticMeshComponent>(Box));
			const bool bBag=Hand==EHand::TrashBag;
			if(bBag)
			{
				Waste=EWaste::Parked;
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: tied bag set down"));
			}
			Hand=EHand::Empty;
			HeldGrocery=INDEX_NONE;
			Say(Said ? FString(Said) : bBag ? FString(TEXT("Trash bag set down. Look at it to pick it up again.")) : FString(TEXT("Box set down. Look at it and use to pick it up again.")));
			return true;
		};
		// EASY-USE (s47.caliche.EasyUse): when no floor ahead is clear (a shelf, a wall, a shut door, a car's block, another box), the
		// same checks at .32 and .15 m and where the clerk stands; d319 said "Face a clear bit of floor" and kept it in the hands
		const bool bEasy=FS47MidnightBackrooms::EasyUse();
		for (const double Distance : {.90,.72,.58,-.32,-.15,-.001})
		{
			if (Distance<0. && !bEasy) break;
			const bool bFeet=Distance<0.;
			const FVector2D Mark=Standing+Along*FMath::Abs(Distance);
			if (!M->Player->Walkable(Mark.X,Mark.Y)) continue;
			const double Floor=M->Player->GroundAt(Mark.X,Mark.Y,Level);
			if (FMath::Abs(Floor-Level)>.35) continue;
			const FVector Ground=S47Three::ToUE(Mark.X,Floor+.015,Mark.Y);
			Rest.SetLocation(Ground-FVector(Local.GetCenter().X,Local.GetCenter().Y,Local.Min.Z));
			const FBox Footprint=Local.ShiftBy(Rest.GetLocation());
			const auto OverlapsWall=[&](const FS47Rect& R)
			{
				return R.bEnabled && Floor>=R.MinY && Floor<=R.MaxY &&
					Footprint.Min.X<R.MaxX*100. && Footprint.Max.X>R.MinX*100. &&
					Footprint.Min.Y<R.MaxZ*100. && Footprint.Max.Y>R.MinZ*100.;
			};
			if (M->Web->Colliders().ContainsByPredicate(OverlapsWall)) continue;
			FHitResult Hit;
			if (VisibleHit(M->Player->EyeUE(),Footprint.GetCenter(),Hit,true)) continue;
			bool bOnAnotherBox=false;
			for (const auto Other : LooseBoxes)
				if (Other.IsValid() && Other->Bounds.GetBox().Intersect(Footprint)) bOnAnotherBox=true;
			if (bOnAnotherBox) continue;
			if (!bFeet) return Put(nullptr);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: easy use: load set down at the clerk's feet at %.2f,%.2f (no clear floor ahead)"),Mark.X,Mark.Y);
			return Put(Hand==EHand::TrashBag ? TEXT("Trash bag set down at your feet.") : TEXT("Box set down at your feet."));
		}
		Say(TEXT("Face a clear bit of floor to set down your load."));
		return true;
	}
	void DrawShopLiner(bool bFull=false)
	{
		const FVector Bin=Marks[5].Aim;
		const FVector Bottom(Bin.X,ShopFloor+(bFull ? .24 : .26),Bin.Z);
		if(ShopLiner.IsValid()) ShopLiner->DestroyComponent();
		ShopLiner=Prop(TEXT("/Engine/BasicShapes/Sphere"),Bottom,{34,35,bFull ? 33. : 12.},
			TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag"));
		if(Rubbish.IsValid())
		{
			Rubbish->SetVisibility(bFull);
			if(bFull) Rubbish->SetWorldLocation(S47Three::ToUE(Bin-FVector(.045,.057,0.)));
		}
	}
	FVector BoxAimUE(UStaticMeshComponent* Box,const FMark& Home) const
	{
		return Box && LooseBoxes.Contains(TWeakObjectPtr<UStaticMeshComponent>(Box))
			? Box->Bounds.Origin : S47Three::ToUE(Aim(Home));
	}
	bool BetterAimedInteractionBeatsWaste(const FVector& WasteTargetUE) const
	{
		if(Hand!=EHand::Empty) return false;
		const FVector EyeUE=M->Player->EyeUE(), ForwardUE=M->Player->ForwardUE();
		auto Beats=[&](const FVector& TargetUE)
		{
			return WasteCandidateBeaten(EyeUE,ForwardUE,WasteTargetUE,true,TargetUE);
		};
		auto MarkBeats=[&](const FMark& TargetMark)
		{
			return Beats(S47Three::ToUE(Aim(TargetMark))) && Faces(TargetMark);
		};
		if(CartonInReach() && Beats(BoxAimUE(Cast<UStaticMeshComponent>(Carton.Get()),Marks[1]))) return true;
		if(CanReachBox(FleetBox.Get(),WholesaleShelf) && Beats(BoxAimUE(FleetBox.Get(),WholesaleShelf))) return true;
		if(bUnpacking)
		{
			const int32 Row=ShelfInReach();
			if(Row!=INDEX_NONE && Beats(ShelfRailNearestUE(StockDisplay[Row],EyeUE,ForwardUE))) return true;
		}
		if(SectionWorkOpen())
		{
			double SectionDot=0.;
			if(SectionCartonInReach(&SectionDot)!=INDEX_NONE && SectionDot>AimDotUE(EyeUE,ForwardUE,WasteTargetUE)) return true;
		}
		if(const int32 GroceryRow=GroceryInReach(); GroceryRow!=INDEX_NONE
			&& Beats(BoxAimUE(GroceryBoxes[GroceryRow].Get(),GroceryDrops[GroceryRow]))) return true;
		if(const int32 Bin=BinInReach(); Bin!=INDEX_NONE && !SectionCartonBeatsBin(Bin)
			&& Beats(S47Three::ToUE(StockBins[Bin].Aim))) return true;
		if(RosterNight>=5 && SlipSigned && !CrateShelved && SupplyCrate.IsValid()
			&& CanReachBox(SupplyCrate.Get(),DeliverySlip) && Beats(BoxAimUE(SupplyCrate.Get(),DeliverySlip))) return true;
		if(!SlipSigned && SupplyPaper.IsValid() && MarkBeats(DeliverySlip)) return true;
		if(Incidents>DisposedIncidents && MarkBeats(IncidentParcel)) return true;
		if(Mop.IsValid() && MarkBeats(IncidentMop)) return true;
		if(!Binned && MarkBeats(Marks[4])) return true;
		if(!Clean && MarkBeats(Marks[3])) return true;
		if(BrokenDoor!=1 && MarkBeats(Marks[7])) return true;
		if(BrokenDoor!=0 && Visitor==EVisitor::Away && MarkBeats(Marks[6])) return true;
		if(DeskRadioOn() && MarkBeats(DeskRadioMark)) return true;
		if(const int32 UvIdx=UvClueInView(); UvIdx!=INDEX_NONE && Beats(S47Three::ToUE(UvClues[UvIdx].Aim))) return true;
		if(CircuitOut && MarkBeats(Breaker)) return true;
		if((Pump==EPump::Parked || Pump==EPump::Filling || Pump==EPump::Paid) && MarkBeats(PumpMark())) return true;
		if(PlatePanel.IsValid() && (Pump==EPump::Parked || Pump==EPump::Filling || Pump==EPump::Paid) && MarkBeats(PlateMark())) return true;
		if(const FMark* Site=SensorInteraction(); Site && Beats(S47Three::ToUE(Aim(*Site)))) return true;
		return false;
	}
	using EWasteUse = S47MidnightYard::EWasteUse;
	EWasteUse WasteUse(bool bHandsFree) const
	{
		if(Threats || Caught) return EWasteUse::None;
		if(bHandsFree && Waste==EWaste::Full)
		{
			const FVector BinUE=S47Three::ToUE(Aim(Marks[5]));
			return Faces(Marks[5])
				? ResolveShopWasteUse(M->Player->EyeUE(),M->Player->ForwardUE(),true,Waste,true,BinUE,BetterAimedInteractionBeatsWaste(BinUE))
				: EWasteUse::None;
		}
		if(bHandsFree && Waste==EWaste::Parked)
		{
			const FVector BagUE=BoxAimUE(ShopBag.Get(),Marks[5]);
			return CanReachBox(ShopBag.Get(),Marks[5])
				? ResolveShopWasteUse(M->Player->EyeUE(),M->Player->ForwardUE(),true,Waste,true,BagUE,BetterAimedInteractionBeatsWaste(BagUE))
				: EWasteUse::None;
		}
		if(Hand!=EHand::TrashBag || !YardLid.IsValid() || BinVisit==EBin::Rattling || BinVisit==EBin::Open || BinClimb>0.)
			return EWasteUse::None;
		return BinPointed(M->Player->EyeUE(),M->Player->ForwardUE(),AtBin(.42,.95,0),.91,235.)
			? EWasteUse::Throw : EWasteUse::None;
	}
	static FString WastePrompt(EWasteUse Action)
	{
		switch(Action)
		{
			case EWasteUse::Tie: return TEXT("Tie and lift the full trash bag");
			case EWasteUse::Lift: return TEXT("Pick up the trash bag");
			case EWasteUse::Throw: return TEXT("Throw the bag into the refuse container");
			case EWasteUse::None: return {};
		}
		return {};
	}
	bool UseWaste(EWasteUse Action)
	{
		if(Action==EWasteUse::None) return false;
		if(Action==EWasteUse::Throw)
		{
			if(!ShopBag.IsValid()) return false;
			TossOrigin=ShopBag->GetComponentLocation();
			ShopBag->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Hand=EHand::Empty; Waste=EWaste::Tossing; TossTime=0.;
			if(M->Audio) M->Audio->Play(TEXT("door_metal"),.30f,S47Three::ToUE(AtBin(0,.96,0)),.88f);
			return true;
		}
		if(Action==EWasteUse::Tie && !ShopBag.IsValid())
		{
			const FVector Rim=Marks[5].Aim;
			const auto* Finish=TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag");
			const TCHAR* SackAsset = S47CalicheLift::Wanted(S47CalicheLift::EObject::Checkout) ? Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack")) != nullptr ? TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack") : nullptr : nullptr;
			if (SackAsset)
			{
				ShopBag = Prop(SackAsset, Rim - FVector(0., .35, 0.), {36, 34, 38});
			}
			else
			{
				ShopBag=Prop(TEXT("/Engine/BasicShapes/Sphere"),Rim-FVector(0.,.35,0.),{36,34,38},Finish);
				BagKnot=Prop(TEXT("/Engine/BasicShapes/Sphere"),Rim+FVector(0.,.018,0.),{10,5,7},Finish);
				if(ShopBag.IsValid() && BagKnot.IsValid())
				{
					BagKnot->AddWorldRotation(FRotator(12.,32.,-15.));
					BagKnot->AttachToComponent(ShopBag.Get(),FAttachmentTransformRules::KeepWorldTransform);
				}
			}
		}
		if(!LiftBox(ShopBag.Get(),EHand::TrashBag,{61,24,-31},FRotator(0,0,-10))) return false;
		Waste=EWaste::Carried;
		if(Action==EWasteUse::Tie)
		{
			DrawShopLiner();
			if(M->Audio) M->Audio->Sfx(TEXT("paper0"),FS47Sound{.Gain=.33f,.Rate=.79f,.At=Marks[5].Aim});
			Say(TEXT("Bag tied. Take it to the blue refuse container on the pump side."));
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: liner tied and carried"));
		}
		else UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: tied bag lifted from floor"));
		return true;
	}
	void StepBagToss(double Dt)
	{
		TossTime+=Dt;
		const double T=FMath::Clamp((TossTime-.35)/.46,0.,1.);
		const FVector Target=S47Three::ToUE(AtBin(.05,.32,0));
		if(ShopBag.IsValid())
			ShopBag->SetWorldLocation(FMath::Lerp(TossOrigin,Target,T)+FVector(0.,0.,118.*FMath::Sin(UE_PI*T)));
		if(T<1.) return;
		if(BagKnot.IsValid()) BagKnot->DestroyComponent();
		if(ShopBag.IsValid()) ShopBag->DestroyComponent();
		Waste=EWaste::Disposed;
		if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.43f,.Rate=.58f,.At=AtBin(0,.35,0)});
		Say(TEXT("Trash in the outdoor container. Fresh liner in the shop."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: bag landed in pump-side container"));
	}
	FString DropLabel() const
	{
		if(Hand==EHand::TrashBag) return TEXT("Set the trash bag down");
		return HeldBox() ? TEXT("Set the box down") : TEXT("");
	}
	void CarryWasteSack()
	{
		RemoveDebris();
		Carry(EHand::IncidentSack);
		CarriedIncidents=Incidents-DisposedIncidents;
		if (auto* Camera=M->Player->FindComponentByClass<UCameraComponent>())
		{
			const bool bUseSack = S47CalicheLift::Wanted(S47CalicheLift::EObject::Checkout) && Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack")) != nullptr;
			HeldWasteSack = bUseSack
				? Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack"), IncidentParcel.Aim, {25, 20, 34})
				: Prop(TEXT("/Engine/BasicShapes/Sphere"), IncidentParcel.Aim, {25, 20, 34}, TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag"));
			if(HeldWasteSack.IsValid())
			{
				HeldWasteSack->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
				HeldWasteSack->SetRelativeLocationAndRotation(FVector(58,-32, bUseSack ? -45 : -28), FRotator(0,0,-15));
				HeldWasteSack->SetCastShadow(false);
			}
		}
	}
	void WipeCheckout(double Dt)
	{
		if (WipeSeconds<=0.) return;
		if (!Mop.IsValid() || Hand!=EHand::Mop || FVector2D::Distance(XZ(M->Player->Pos),XZ(IncidentSpill.Aim))>2.15) { WipeSeconds=0.; return; }
		WipeSeconds-=Dt;
		Mop->SetRelativeLocation(FVector(78+12.*FMath::Sin(WipeSeconds*18.),27,-58));
		if (WipeSeconds>0.) return;
		WipedThrough=Incidents;
		RemoveCheckoutStains();
		Gore.CleanNear(XZ(IncidentSpill.Aim),FS47MidnightGore::MopReach); // S2 GORE: the checkout wipe takes the blood at the till too
		Mop->SetRelativeLocation(FVector(78,27,-58));
		Say(TEXT("The checkout tiles are dry. Mop goes back on the hook."));
	}
	bool VisibleHit(const FVector& From,const FVector& To,FHitResult& Hit,bool bRequireClearPath=false) const
	{
		return FS47MidnightStation::VisibleSurface(M,From,To,Hit,bRequireClearPath);
	}
	FVector Aim(const FMark& P) const
	{
		FVector A=P.Aim;
		if (&P==&Marks[3]) A.Y=SpillSurface+.022;
		if (&P==&Vent) A.Y=M->Player->GroundAt(VentPocket.X,VentPocket.Y,4.7)+.7;
		if(&P==&SensorFront || &P==&SensorBay) A.Y=M->Player->GroundAt(A.X,A.Z,5.3)+.09;
		for (const FMark& Coin : TokenMarks) if (&P==&Coin) { A.Y=M->Player->GroundAt(A.X,A.Z,A.Y)+.025; return A; }
		if (&P==&MorningRide) A.Y=M->Player->GroundAt(A.X,A.Z,4.5)+1.35;
		for (const auto& Drop:GroceryDrops) if (&P==&Drop) { A.Y=M->Player->GroundAt(A.X,A.Z,5.3)+GroceryGrip; return A; }
		if (&P==&DeliverySlip || &P==&ReliefMark)
			A.Y=M->Player->GroundAt(A.X,A.Z,5.3)+(&P==&DeliverySlip?.54:1.4);
		if (&P==&Marks[9] || &P==&Marks[10]) A.Y=M->Player->GroundAt(A.X,A.Z,4.7)+.99;
		if (&P==&PlateMarks[0] || &P==&PlateMarks[1]) A.Y=M->Player->GroundAt(CarX(),ParkZ,4.7)+.68;
		return A;
	}
	void Say(const FString& S) const
	{
		if(M->UI) M->UI->Toast(S,3.5);
	}
	bool Faces(const FMark& P) const
	{
		const FVector Eye=M->Player->EyeUE(), Target=S47Three::ToUE(Aim(P));
		const FVector Delta=Target-Eye;
		const double Dot=AimDotUE(Eye,M->Player->ForwardUE(),Target);
		const bool Near=Delta.SizeSquared()<=FMath::Square(FaceReachCm);
		const bool TraceSpill=&P==&Marks[3] && FVector2D::Distance(XZ(M->Player->Pos),XZ(P.Aim))<2.1
			&& FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTest")) && FPlatformTime::Seconds()-LastSpillTrace>4.;
		if((!Near || Dot<FaceMinDot) && !TraceSpill) return false;
		// A close item can be on furniture itself. Reject a wall/shelf well in front of it.
		FHitResult Hit;
		const bool Blocked=VisibleHit(Eye,Target,Hit) && Hit.Distance+38.<Delta.Size();
		if(TraceSpill)
		{
			LastSpillTrace=FPlatformTime::Seconds();
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche spill: floor %.2f apron %.2f eye %s target %s range %.2f dot %.3f hit %s at %.1f cm blocked %d"),
				M->Player->FloorY,Aim(P).Y,*S47Three::ToThree(Eye).ToString(),*S47Three::ToThree(Target).ToString(),Delta.Size()*.01,Dot,*GetNameSafe(Hit.GetComponent()),Hit.Distance,Blocked);
		}
		return Near && Dot>=FaceMinDot && !Blocked;
	}
	UStaticMeshComponent* Prop(const FString& Path,const FVector& Bottom,const FVector& Extent,const TCHAR* Material=nullptr)
	{
		auto* Mesh=Asset<UStaticMesh>(Path);
		if(!Mesh) return nullptr;
		auto* C=Component<UStaticMeshComponent>(M->Web);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FBox Box=Mesh->GetBoundingBox();
		const FVector UEExtent=Extent / Box.GetSize().ComponentMax(FVector(.01));
		C->SetWorldScale3D(UEExtent);
		C->SetWorldLocation(S47Three::ToUE(Bottom)-FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*UEExtent);
		if(Material) if(auto* Mat=Asset<UMaterialInterface>(Material)) C->SetMaterial(0,Mat);
		return C;
	}
	UStaticMeshComponent* Package(ES47Product Product,const FVector& Bottom)
	{
		const FS47SaleProduct& Item=S47Products::Get(Product);
		auto* Mesh=Prop(Item.Mesh,Bottom,Item.SizeCm);
		S47MidnightPackaging::Print(Mesh,Product);
		if(Mesh) Mesh->ComponentTags.AddUnique(FName(TEXT("S47StockPackage"))); // D320: S2's blood marks skip units that are hidden or lifted later
		return Mesh;
	}
	// MODEL-LIFT: a stock mark's part moved by Delta (three metres) while its modelled shelf shows, at today's place otherwise
	static void LiftMark(S47CalicheLift::EObject LiftObject,USceneComponent* Part,const FVector& Delta)
	{
		if(!Part) return;
		const FTransform Was=Part->GetComponentTransform();
		FTransform On=Was;
		On.AddToTranslation(S47Three::ToUE(Delta));
		S47CalicheLift::RegisterPose(LiftObject,Part,Was,On);
	}
	// MODEL-LIFT wave 2 (stock slice 2): a facing's slots on its modelled deck or shelf drawn with goods.json's unit for the product (only
	// with Goods imported on the stripped station); its handle, INDEX_NONE when nothing is drawn. Old: what stands for the units today
	// (the code's packages), hidden while the units show. Nothing here changes a count: SetCount draws what the game already says.
	int32 DrawGoods(const TCHAR* Product,bool bCooler,const S47CalicheLift::FShelfFit& Fit,bool bHalf,int32 Capacity,uint32 Seed,const TArray<USceneComponent*>& Old)
	{
		if (!S47CalicheLift::Imported(S47CalicheLift::EObject::Goods)) return INDEX_NONE;
		const FString Unit=S47CalicheLift::GoodsUnitFor(Product,bCooler);
		TArray<S47CalicheLift::FGoodsSlot> Slots;
		FString Why;
		if (Unit.IsEmpty() || !S47CalicheLift::GoodsSlots(Unit,bCooler,Fit,bHalf,Capacity,Seed,Slots,Why))
		{
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: Goods: %s on %s not drawn: %s"),Product,*Fit.Deck,Unit.IsEmpty() ? TEXT("goods.json has no unit for it") : *Why);
			return INDEX_NONE;
		}
		TArray<USceneComponent*> Made;
		const int32 Handle=Goods.Add(M->Web,Unit,Slots,Made);
		for (USceneComponent* C:Made) StockFixtures.Add(C);
		if (Handle==INDEX_NONE) return INDEX_NONE;
		for (USceneComponent* C:Old) { S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Goods,C); C->ComponentTags.AddUnique(OldGoodsTag()); }
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: Goods: %s as %d slots of %s on %s%s%s"),Product,Slots.Num(),*Unit,*Fit.Deck,Why.IsEmpty() ? TEXT("") : TEXT("; "),*Why);
		return Handle;
	}
	UStaticMeshComponent* StockPackage(int32 Row,const FVector& Bottom)
	{
		return Package(S47Products::Backstock[Row],Bottom);
	}
	void UpdateStockDisplay()
	{
		for (int32 Row=0;Row<UE_ARRAY_COUNT(StockBins);++Row)
			for (int32 Unit=0;Unit<FS47MidnightRetail::BinCapacity;++Unit)
				if (BinUnits[Row][Unit].IsValid()) BinUnits[Row][Unit]->SetVisibility(Unit<Retail.Backstock(Row));
		for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
			for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
				if (ShelfUnits[Row][Unit].IsValid()) ShelfUnits[Row][Unit]->SetVisibility(Unit<Retail.Stock(Row));
		for (int32 Row=0; Row<GroceryGoods.Num(); ++Row) Goods.SetCount(GroceryGoods[Row],Retail.Stock(Row));
		for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
			for (int32 Unit=0; Unit<UE_ARRAY_COUNT(ReserveUnits[Row]); ++Unit)
				if (ReserveUnits[Row][Unit].IsValid()) ReserveUnits[Row][Unit]->SetVisibility(Unit<Retail.ReserveStock(Row));
		if (CartonSample.IsValid()) CartonSample->DestroyComponent();
		if (bUnpacking)
		{
			CartonSample=StockPackage(Retail.NextRow(),OpenCartonFloor+FVector(0,.34,0));
		}
		if (PackingSlip.IsValid())
		{
			PackingSlip->SetVisibility(bUnpacking);
			if (bUnpacking) PackingSlip->SetText(FText::FromString(FString::Printf(TEXT("%d LEFT: %s"),Retail.Remaining(),StockProduct(Retail.NextRow()).Name)));
		}
		if (Carton.IsValid()) Carton->SetVisibility(Hand==EHand::Carton || bUnpacking || Retail.Remaining() || Retail.CanPackCarton());
	}
	void InstallStockDisplay()
	{
		for (int32 Row=0;Row<UE_ARRAY_COUNT(StockBins);++Row)
		{
			auto& Bin=StockBins[Row];
			if (!FS47MidnightStation::Anchor(Bin.Name,Bin.Stand,Bin.Aim)) continue;
			for (int32 Unit=0;Unit<FS47MidnightRetail::BinCapacity;++Unit)
			{
				const FVector At=Bin.Aim+FVector((Unit-2)*.17,0,-.01);
				BinUnits[Row][Unit]=StockPackage(Row,At);
				if (BinUnits[Row][Unit].IsValid()) StockFixtures.Add(BinUnits[Row][Unit].Get());
			}
		}
		// MODEL-LIFT (s47.look.GasModels.Gondola): only when the modelled gondolas are imported; the marks move while they show
		const bool bGondolaMarks=S47CalicheLift::Imported(S47CalicheLift::EObject::Gondola);
		GroceryGoods.Init(INDEX_NONE,FS47MidnightRetail::RowCount);
		for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		{
			const FMark& Facing=StockDisplay[Row];
			const FVector Base=Facing.Aim-FVector(0,.065,0);
			const FVector Card=Base+FVector(.123,-.056,0.);
			auto* Rail=Prop(TEXT("/Engine/BasicShapes/Cube"),Card,{1.3,28.,6.8},
				TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
			if(Rail) StockFixtures.Add(Rail);
			auto* Paper=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+FVector(.130,-.050,0.),{.10,25.,5.6},
				TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
			if(Paper) StockFixtures.Add(Paper);
			auto* Price=Component<UTextRenderComponent>(M->Web);
			Price->SetWorldLocationAndRotation(S47Three::ToUE(Base+FVector(.133,-.022,0)),FRotator(0,0,0));
			Price->SetHorizontalAlignment(EHTA_Center); Price->SetVerticalAlignment(EVRTA_TextCenter); Price->SetWorldSize(2.65f);
			Price->SetTextRenderColor(FColor(33,37,38)); Price->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FString Label=Row==0 ? TEXT("CALICHE COLA") : Row==2 ? TEXT("AA BATTERIES") : FString(StockProduct(Row).Name).ToUpper();
			const int32 Cents=StockProduct(Row).Cents;
			Price->SetText(FText::FromString(FString::Printf(TEXT("%s\n$%d.%02d"),*Label,Cents/100,Cents%100)));
			StockFixtures.Add(Price);
			const FRotator TowardAisle(0.,90.,0.);
			for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
			{
				const FVector At=Base+FVector(0,0,(Unit-1)*.215);
				auto* Package=StockPackage(Row,At);
				if(Package)
				{
					const FVector Pivot=S47Three::ToUE(At);
					Package->SetWorldLocationAndRotation(Pivot+TowardAisle.RotateVector(Package->GetComponentLocation()-Pivot),TowardAisle);
				}
				ShelfUnits[Row][Unit]=Package;
			}
			// MODEL-LIFT: on gondola C's modelled east cap the holder's back sits on the deck's price strip and the cans' fronts on the
			// facing line (the interaction mark, Facing.Aim, stays)
			S47CalicheLift::FShelfFit Fit;
			if(bGondolaMarks && S47CalicheLift::FitGondolaCap(Facing.Aim.Z,0.,Base.Y-ShopFloor,.14,Fit))
			{
				const FVector Holder(Fit.HolderX-(Base.X+.123),ShopFloor+Fit.DeckUp-Base.Y,Fit.Across);
				for(USceneComponent* Part:{static_cast<USceneComponent*>(Rail),static_cast<USceneComponent*>(Paper),static_cast<USceneComponent*>(Price)})
					LiftMark(S47CalicheLift::EObject::Gondola,Part,Holder);
				const double Front=Fit.FrontX-StockProduct(Row).SizeCm.Y*.005-Base.X;
				for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
					LiftMark(S47CalicheLift::EObject::Gondola,ShelfUnits[Row][Unit].Get(),FVector(Front,Holder.Y,Holder.Z));
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: stock display row %d on %s at %.2f (was %.2f), holder %+.1f cm, goods %+.1f cm toward the aisle"),
					Row,*Fit.Deck,Fit.DeckUp,Base.Y-ShopFloor,Holder.X*100.,Front*100.);
				// MODEL-LIFT wave 2 (.Goods): the row's count as modelled units on the same deck; today's packages are the old look
				TArray<USceneComponent*> Old;
				for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit) if (ShelfUnits[Row][Unit].IsValid()) Old.Add(ShelfUnits[Row][Unit].Get());
				GroceryGoods[Row]=DrawGoods(StockProduct(Row).Name,false,Fit,false,FS47MidnightRetail::RowCapacity,0x47C0u+uint32(Row),Old);
			}
		}
		// The second aisle has a finite set of the same products in its low reserve bin.
		const FVector ReserveBase(ReserveVisit.X+.56,ShopFloor,ReserveVisit.Y+.02);
		if (auto* Bin=Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"),ReserveBase,{56,34,42})) StockFixtures.Add(Bin);
		for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
			for (int32 Unit=0; Unit<UE_ARRAY_COUNT(ReserveUnits[Row]); ++Unit)
				ReserveUnits[Row][Unit]=StockPackage(Row,ReserveBase+FVector((Row-1)*.17,.42,(Unit-1)*.15));
		PackingSlip=Component<UTextRenderComponent>(M->Web); StockFixtures.Add(PackingSlip.Get());
		PackingSlip->SetWorldLocationAndRotation(S47Three::ToUE(OpenCartonFloor+FVector(0,.38,-.14)),FRotator(0,0,0));
		PackingSlip->SetHorizontalAlignment(EHTA_Center); PackingSlip->SetWorldSize(2.9f);
		PackingSlip->SetTextRenderColor(FColor(245,225,170)); PackingSlip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		UpdateStockDisplay();
	}
	int32 BinInReach() const
	{
		if (!On || Caught || Threats) return INDEX_NONE;
		const auto Eye=M->Player->EyeUE(), Look=M->Player->ForwardUE();
		for (int32 Row=0;Row<UE_ARRAY_COUNT(StockBins);++Row)
		{
			const auto& Bin=StockBins[Row];
			if (!BinUnits[Row][0].IsValid()) continue;
			const FVector Delta=S47Three::ToUE(Bin.Aim)-Eye;
			if (FVector::DotProduct(Look,Delta.GetSafeNormal())>.965 && Faces(Bin)) return Row;
		}
		return INDEX_NONE;
	}
	void ReleaseStockPack()
	{
		Hand=EHand::Empty;
		if (CarriedStockPack.IsValid()) CarriedStockPack->DestroyComponent();
		CarriedStockPack.Reset(); UpdateStockDisplay();
	}
	int32 ShelfInReach() const
	{
		const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
		int32 Closest=INDEX_NONE;
		double Best=.979;
		for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		{
			const FMark& Mark=StockDisplay[Row];
			if (!Faces(Mark)) continue;
			// Select the whole width of the rail, including visibly empty positions.
			const FVector Nearest=ShelfRailNearestUE(Mark,Eye,Forward);
			const double Dot=AimDotUE(Eye,Forward,Nearest);
			if (Dot>Best) { Closest=Row; Best=Dot; }
		}
		return Closest;
	}
	bool CartonInReach() const
	{
		return !bUnpacking && (Retail.Remaining() || Retail.CanPackCarton()) && CanReachBox(Cast<UStaticMeshComponent>(Carton.Get()),Marks[1]);
	}
	void LiftCarton()
	{
		if (!Carton.IsValid() || !M->Player->FindComponentByClass<UCameraComponent>()) return;
		if (!Retail.Remaining() && !Retail.PackCarton()) return;
		if (LiftBox(Cast<UStaticMeshComponent>(Carton.Get()),EHand::Carton,{70,-36,-48},{0,3,0}))
			Say(TEXT("Mixed stock. Open at the grocery display, or set down on clear floor."));
	}
	void OpenStockCarton()
	{
		Hand=EHand::Empty; bUnpacking=true;
		if (Carton.IsValid())
		{
			Carton->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			const FVector From(Marks[1].Aim.X,ShopFloor,Marks[1].Aim.Z);
			Carton->SetWorldTransform(CartonHome);
			Carton->AddWorldOffset(S47Three::ToUE(OpenCartonFloor-From));
		}
		UpdateStockDisplay();
	}
	void ShelvePack(int32 Row)
	{
		const FString Product=StockProduct(Retail.NextRow()).Name;
		if (!Retail.Place(Row))
		{
			Say(FString::Printf(TEXT("This row is marked %s. Look for the %s label."),StockProduct(Row).Name,*Product));
			return;
		}
		if (M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.27f,.At=StockDisplay[Row].Aim});
		if (!Retail.Remaining())
		{
			bUnpacking=false;
			if (Carton.IsValid()) Carton->SetWorldTransform(CartonHome);
			Say(TEXT("Carton empty. Stock sheet signed."));
		}
		else Say(FString::Printf(TEXT("%s shelved. Next in carton: %s (%d left)."),*Product,StockProduct(Retail.NextRow()).Name,Retail.Remaining()));
		UpdateStockDisplay();
	}
	// ---- s47.caliche.WholeShop: stocked sections (S47MidnightRetail.h, FS47MidnightShelves) ----
	static const TCHAR* SectionLabel(int32 Section) { return FS47MidnightShelves::Sections[FMath::Clamp(Section,0,FS47MidnightShelves::SectionCount-1)].Label; }
	static FString FacingName(int32 Facing) { return S47Products::Get(FS47MidnightShelves::Facings[Facing].Product).Name; }
	bool SectionCartonAtHome(int32 Section) const
	{
		const auto& Box=SectionCartons[Section];
		return Box.IsValid() && !(Hand==EHand::SectionCarton && HeldSection==Section) && !LooseBoxes.Contains(Box);
	}
	void InstallSections()
	{
		if (bSectionsBuilt || !FS47MidnightShelves::Enabled()) return;
		bSectionsBuilt=true;
		const bool bUnits=CVarCalicheWholeShopUnits.GetValueOnGameThread()!=0;
		// MODEL-LIFT: the marks follow the modelled gondola caps and cooler only where those are imported, and only while they show
		const bool bGondolaMarks=S47CalicheLift::Imported(S47CalicheLift::EObject::Gondola), bCoolerMarks=S47CalicheLift::Imported(S47CalicheLift::EObject::Cooler);
		int32 NLifted=0;
		SectionGoods.Init(INDEX_NONE,FS47MidnightShelves::FacingCount);
		for (int32 F=0; F<FS47MidnightShelves::FacingCount; ++F)
		{
			const auto& Facing=FS47MidnightShelves::Facings[F];
			const int32 Section=Facing.Section;
			const bool bNorth=SectionFacesNorth(Section), bHalf=FacingSpots[F].Across!=0.;
			const double Width=bHalf ? 18. : 28.;
			const FVector Base=FacingBase(F);
			// The same blue price rail and paper strip as the grocery endcap, with the facing's count on the paper.
			auto* Rail=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+SectionOut(Section,.123)+FVector(0,-.056,0),
				bNorth ? FVector(Width,1.3,6.8) : FVector(1.3,Width,6.8),TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
			if(Rail) StockFixtures.Add(Rail);
			auto* Paper=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+SectionOut(Section,.130)+FVector(0,-.050,0),
				bNorth ? FVector(Width-3.,.10,5.6) : FVector(.10,Width-3.,5.6),TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
			if(Paper) StockFixtures.Add(Paper);
			auto* Tag=Component<UTextRenderComponent>(M->Web);
			Tag->SetWorldLocationAndRotation(S47Three::ToUE(Base+SectionOut(Section,.133)+FVector(0,-.022,0)),FRotator(0,bNorth ? 90 : 0,0));
			Tag->SetHorizontalAlignment(EHTA_Center); Tag->SetVerticalAlignment(EVRTA_TextCenter); Tag->SetWorldSize(bHalf ? 2.1f : 2.5f);
			Tag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SectionTags[F]=Tag; StockFixtures.Add(Tag);
			const FS47SaleProduct& Item=S47Products::Get(Facing.Product);
			if (bUnits)
			{
				const double Pitch=(Item.SizeCm.X+1.5)*.01;
				const FRotator TowardAisle(0.,bNorth ? 180. : 90.,0.);
				for (int32 Unit=0; Unit<Facing.Capacity; ++Unit)
				{
					const FVector At=Base+SectionAcross(Section,(Unit-(Facing.Capacity-1)*.5)*Pitch);
					auto* Pack=Package(Facing.Product,At);
					if (!Pack) continue;
					const FVector Pivot=S47Three::ToUE(At);
					Pack->SetWorldLocationAndRotation(Pivot+TowardAisle.RotateVector(Pack->GetComponentLocation()-Pivot),TowardAisle);
					SectionUnits[F].Add(Pack); StockFixtures.Add(Pack);
				}
			}
			// MODEL-LIFT: on the snack and motor caps (gondola.json) and the cooler's wire shelves (cooler_wall.json): the deck's height, the
			// holder's back on the deck's price strip (or the wire shelf's front, inside the glass, clear of the door handles), a half tag on
			// a facing's centre, the goods' fronts on the facing line. The travel rack (north-facing) is not modelled. The stand and aim stay.
			const S47CalicheLift::EObject LiftObject=Section==3 ? S47CalicheLift::EObject::Cooler : S47CalicheLift::EObject::Gondola;
			S47CalicheLift::FShelfFit Fit;
			const double OldUp=FacingSpots[F].Up-.065, Across=FacingSpots[F].Across;
			if (bNorth || !(Section==3 ? bCoolerMarks && S47CalicheLift::FitCooler(SectionMarks[Section].Aim.Z,Across,OldUp,Fit)
				: bGondolaMarks && S47CalicheLift::FitGondolaCap(SectionMarks[Section].Aim.Z,Across,OldUp,Width*.005,Fit))) continue;
			const FVector Holder(Fit.HolderX-(Base.X+.123),Fit.DeckUp-OldUp,Fit.Across-Across);
			for (USceneComponent* Part:{static_cast<USceneComponent*>(Rail),static_cast<USceneComponent*>(Paper),static_cast<USceneComponent*>(Tag)})
				LiftMark(LiftObject,Part,Holder);
			for (const auto& Pack:SectionUnits[F]) LiftMark(LiftObject,Pack.Get(),FVector(Fit.FrontX-Item.SizeCm.Y*.005-Base.X,Holder.Y,Holder.Z));
			++NLifted;
			// MODEL-LIFT wave 2 (.Goods): the facing's count as modelled units on its deck or wire shelf; the code's packages (with
			// s47.caliche.WholeShopUnits) are the old look
			{
				TArray<USceneComponent*> Old;
				for (const auto& Pack:SectionUnits[F]) if (Pack.IsValid()) Old.Add(Pack.Get());
				SectionGoods[F]=DrawGoods(Item.Name,Section==3,Fit,bHalf,Facing.Capacity,0x5EC0u+uint32(F)*31u,Old);
			}
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: %s mark %d on %s at %.2f (was %.2f), across %+.3f (was %+.3f), holder %+.1f cm toward the aisle"),
				SectionLabel(Section),F,*Fit.Deck,Fit.DeckUp,OldUp,Fit.Across,Across,Holder.X*100.);
		}
		for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
		{
			if (bDressOnly) break; // ONE-STATION: the section cartons are the stock game's, the Night Shift's alone
			FVector Stand,Aim;
			if (!SectionCartonMark(Section,Stand,Aim)) continue;
			const FVector Bottom(Aim.X,Aim.Y-SectionCartonHeight*.5,Aim.Z);
			auto* Box=Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"),Bottom,{34,30,SectionCartonHeight*100.});
			if (!Box) continue;
			SectionCartons[Section]=Box; SectionCartonHome[Section]=Box->GetComponentTransform(); StockFixtures.Add(Box);
			auto* Label=Component<UTextRenderComponent>(M->Web);
			Label->SetWorldLocationAndRotation(S47Three::ToUE(Bottom+FVector(0,.13,.157)),FRotator(0,90,0));
			Label->SetHorizontalAlignment(EHTA_Center); Label->SetVerticalAlignment(EVRTA_TextCenter); Label->SetWorldSize(4.f);
			Label->SetTextRenderColor(FColor(40,32,24)); Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Label->SetText(FText::FromString(SectionLabel(Section)));
			SectionCartonLabels[Section]=Label; StockFixtures.Add(Label);
			// MODEL-LIFT wave 2 (.Goods): the section's own carton (marked on its sides and top) riding the box, at home, carried or set
			// down; the box keeps its collision and its part in every carry, only hidden while the carton shows
			if (auto* Lift=S47CalicheLift::MakePart(M->Web,S47CalicheLift::EObject::Goods,*S47CalicheLift::GoodsCartonFor(SectionLabel(Section)),
				FTransform(Box->GetComponentRotation(),S47Three::ToUE(Bottom))))
			{
				Lift->AttachToComponent(Box,FAttachmentTransformRules::KeepWorldTransform);
				StockFixtures.Add(Lift);
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Goods,Lift);
				S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Goods,Box);
				S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Goods,Label);
				Box->ComponentTags.AddUnique(OldGoodsTag()); Label->ComponentTags.AddUnique(OldGoodsTag());
			}
		}
		if (NLifted>0) UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: %d whole-shop marks follow the modelled caps and cooler while they show"),NLifted);
		// MODEL-LIFT wave 2 (.Goods): the baked goods leave only when every stocked facing on the snack and motor caps and the cooler
		// shelf (the shelves the strip pass took them from; the travel rack is not modelled) is drawn as units
		if (S47CalicheLift::Imported(S47CalicheLift::EObject::Goods))
		{
			int32 NStocked=0, NDrawn=0;
			for (int32 F=0; F<FS47MidnightShelves::FacingCount; ++F)
			{
				const int32 Section=FS47MidnightShelves::Facings[F].Section;
				if (Section<=0 || SectionFacesNorth(Section)) continue;
				++NStocked;
				NDrawn+=SectionGoods.IsValidIndex(F) && SectionGoods[F]!=INDEX_NONE ? 1 : 0;
			}
			S47CalicheLift::SetGoodsCovered(NStocked>0 && NDrawn==NStocked);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: Goods: %d of %d stocked facings drawn as units%s"),NDrawn,NStocked,
				NStocked>0 && NDrawn==NStocked ? TEXT("") : TEXT("; the baked goods and the packages stay"));
		}
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop installed %d facings in %d sections, %d section cartons, units %s"),
			FS47MidnightShelves::FacingCount,FS47MidnightShelves::SectionCount-1,FS47MidnightShelves::SectionCount-1,bUnits ? TEXT("drawn") : TEXT("on tags only"));
	}
	FString SectionTagText(int32 F) const
	{
		const auto& Facing=FS47MidnightShelves::Facings[F];
		const int32 Units=Shelves.Shelf(F), Cents=S47Products::Get(Facing.Product).Cents;
		const TCHAR* Mark=Units==0 ? TEXT("OUT  ") : Shelves.Low(F) ? TEXT("LOW  ") : TEXT("");
		return FString::Printf(TEXT("%s\n$%d.%02d   %s%d / %d"),*FacingName(F).ToUpper(),Cents/100,Cents%100,Mark,Units,Facing.Capacity);
	}
	void UpdateSectionDisplay()
	{
		if (!bSectionsBuilt) return;
		for (int32 F=0; F<FS47MidnightShelves::FacingCount; ++F)
		{
			if (SectionTags[F].IsValid())
			{
				SectionTags[F]->SetText(FText::FromString(SectionTagText(F)));
				const int32 Units=Shelves.Shelf(F);
				SectionTags[F]->SetTextRenderColor(Units==0 ? FColor(178,28,22) : Shelves.Low(F) ? FColor(168,92,18) : FColor(33,37,38));
			}
			for (int32 Unit=0; Unit<SectionUnits[F].Num(); ++Unit)
				if (SectionUnits[F][Unit].IsValid()) SectionUnits[F][Unit]->SetVisibility(Unit<Shelves.Shelf(F));
			if (SectionGoods.IsValidIndex(F)) Goods.SetCount(SectionGoods[F],Shelves.Shelf(F));
		}
		for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
			if (SectionCartonLabels[Section].IsValid()) SectionCartonLabels[Section]->SetVisibility(SectionCartonAtHome(Section));
	}
	int32 SectionInReach() const
	{
		const FVector2D Here=XZ(M->Player->Pos);
		int32 Found=INDEX_NONE;
		double Nearest=1.6;
		for (int32 Section=0; Section<FS47MidnightShelves::SectionCount; ++Section)
		{
			const double Distance=FVector2D::Distance(Here,XZ(SectionMarks[Section].Stand));
			if (Distance<Nearest && Faces(SectionMarks[Section])) { Found=Section; Nearest=Distance; }
		}
		return Found;
	}
	int32 SectionCartonInReach(double* Aimed=nullptr) const
	{
		if (Hand!=EHand::Empty || !SectionWorkOpen()) return INDEX_NONE;
		const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
		int32 Found=INDEX_NONE;
		double Best=.965;
		for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
		{
			const auto& Box=SectionCartons[Section];
			if (!Box.IsValid()) continue;
			const FVector Delta=Box->Bounds.Origin-Eye;
			const double Dot=FVector::DotProduct(Delta.GetSafeNormal(),Forward);
			const bool bLoose=LooseBoxes.Contains(Box);
			if (bLoose ? !CanReachBox(Box.Get(),SectionMarks[Section]) : (!SectionCartonAtHome(Section) || Delta.SizeSquared()>FMath::Square(245.) || Dot<=Best)) continue;
			Found=Section; Best=FMath::Max(Best,Dot);
		}
		if (Aimed) *Aimed=Best;
		return Found;
	}
	// The section cartons sit one deck below the grocery bins. The one the clerk looks at more directly wins the prompt.
	bool SectionCartonBeatsBin(int32 Row) const
	{
		double Aimed=0.;
		if (Row<0 || SectionCartonInReach(&Aimed)==INDEX_NONE) return false;
		const FVector Eye=M->Player->EyeUE();
		return Aimed>FVector::DotProduct((S47Three::ToUE(StockBins[Row].Aim)-Eye).GetSafeNormal(),M->Player->ForwardUE());
	}
	// Section work stops once the closing warning is out (the portable alarm leaves the rack) and through the hunt.
	bool SectionWorkOpen() const { return bSectionsBuilt && FS47MidnightShelves::Enabled() && !Caught && !Threats && SensorPlace==ESensorPlace::Off; }
	FString SectionPrompt() const
	{
		if (!SectionWorkOpen()) return {};
		if (Hand==EHand::SectionCarton)
		{
			const int32 At=SectionInReach();
			if (At==INDEX_NONE) return {};
			if (At!=HeldSection) return FString::Printf(TEXT("Wrong shelf: this is %s, the carton is marked %s"),SectionLabel(At),SectionLabel(HeldSection));
			const int32 Next=Shelves.NextFacing();
			if (Next<0) return {};
			return FString::Printf(TEXT("Stock %s shelf: %s x%d   /   %d left in carton"),SectionLabel(At),*FacingName(Next),
				FMath::Min(Shelves.CartonUnits(Next),Shelves.Free(Next)),Shelves.CartonLeft());
		}
		const int32 Section=SectionCartonInReach();
		if (Section==INDEX_NONE) return {};
		if (LooseBoxes.Contains(SectionCartons[Section])) return FString::Printf(TEXT("Pick up the %s carton"),SectionLabel(Section));
		if (Shelves.CartonSection()>=0) return FString::Printf(TEXT("%s carton   /   finish the %s carton first"),SectionLabel(Section),SectionLabel(Shelves.CartonSection()));
		if (Shelves.CanPack(Section)) return FString::Printf(TEXT("Fill %s carton from the stockroom   /   %d gaps on the shelf"),SectionLabel(Section),Shelves.Gaps(Section));
		if (!Shelves.Gaps(Section)) return FString::Printf(TEXT("%s carton   /   shelf full"),SectionLabel(Section));
		return FString::Printf(TEXT("%s carton   /   stockroom empty, order a case on the county PC"),SectionLabel(Section));
	}
	void ReturnSectionCarton(int32 Section)
	{
		if (Section<=0 || Section>=FS47MidnightShelves::SectionCount) return;
		if (auto* Box=SectionCartons[Section].Get())
		{
			Box->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Box->SetWorldTransform(SectionCartonHome[Section]);
			LooseBoxes.Remove(SectionCartons[Section]);
		}
	}
	bool UseSection()
	{
		if (Hand==EHand::SectionCarton)
		{
			const int32 At=SectionInReach();
			if (At==INDEX_NONE) return false;
			if (At!=HeldSection)
			{
				Say(FString::Printf(TEXT("This shelf is %s. The carton is marked %s."),SectionLabel(At),SectionLabel(HeldSection)));
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop wrong shelf %s for %s carton"),SectionLabel(At),SectionLabel(HeldSection));
				return true;
			}
			const int32 Facing=Shelves.NextFacing();
			const int32 Placed=Shelves.Place(At);
			if (Placed>0 && M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.27f,.At=SectionMarks[At].Aim});
			if (Shelves.CartonSection()<0)
			{
				const int32 Section=HeldSection;
				Hand=EHand::Empty; HeldSection=INDEX_NONE;
				ReturnSectionCarton(Section);
				Say(FString::Printf(TEXT("%s shelf stocked. The empty carton goes back on the stockroom rack."),SectionLabel(Section)));
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop restocked %s, gaps left %d, stockroom %d, cartons %d"),
					SectionLabel(Section),Shelves.Gaps(Section),Shelves.BackIn(Section),Shelves.CartonsShelved());
			}
			else if (Facing>=0)
				Say(FString::Printf(TEXT("%s x%d on the shelf. Next: %s (%d left)."),*FacingName(Facing),Placed,*FacingName(Shelves.NextFacing()),Shelves.CartonLeft()));
			UpdateSectionDisplay();
			return true;
		}
		const int32 Section=SectionCartonInReach();
		if (Section==INDEX_NONE) return false;
		auto* Box=SectionCartons[Section].Get();
		if (!LooseBoxes.Contains(SectionCartons[Section]))
		{
			if (Shelves.CartonSection()>=0) { Say(FString::Printf(TEXT("Finish the %s carton first."),SectionLabel(Shelves.CartonSection()))); return true; }
			if (!Shelves.Pack(Section))
			{
				Say(Shelves.Gaps(Section) ? FString::Printf(TEXT("No %s stock left in the stockroom. Order a case on the county PC."),SectionLabel(Section))
					: FString::Printf(TEXT("The %s shelf is full."),SectionLabel(Section)));
				return true;
			}
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop packed %s carton, %d units for %d gaps"),SectionLabel(Section),Shelves.CartonLeft(),Shelves.Gaps(Section));
		}
		if (!LiftBox(Box,EHand::SectionCarton,{70,-36,-48},{0,3,0})) return false;
		HeldSection=Section;
		UpdateSectionDisplay();
		Say(FString::Printf(TEXT("%s carton: %d units. Take it to the %s shelf."),SectionLabel(Section),Shelves.CartonLeft(),SectionLabel(Section)));
		return true;
	}
	FString SectionLine(int32 Section) const
	{
		TArray<FString> Short;
		for (int32 F=FS47MidnightShelves::Sections[Section].First; F<FS47MidnightShelves::Sections[Section].First+FS47MidnightShelves::Sections[Section].Count; ++F)
			if (Shelves.Low(F)) Short.Add(FString::Printf(TEXT("%s %s"),*FacingName(F),Shelves.Shelf(F) ? TEXT("low") : TEXT("out")));
		int32 Capacity=0;
		for (int32 F=FS47MidnightShelves::Sections[Section].First; F<FS47MidnightShelves::Sections[Section].First+FS47MidnightShelves::Sections[Section].Count; ++F)
			Capacity+=FS47MidnightShelves::Facings[F].Capacity;
		return FString::Printf(TEXT("%s   /   %d of %d on the shelf   /   %d in the stockroom%s%s"),SectionLabel(Section),Capacity-Shelves.Gaps(Section),Capacity,
			Shelves.BackIn(Section),Short.IsEmpty() ? TEXT("") : TEXT("   /   "),*FString::Join(Short,TEXT(", ")));
	}
	void FitTillLane()
	{
		// A recessed rubber checkout pad and red optical reader on the original Caliche counter.
		const FVector Base(7980.43,ShopFloor+.960,2070.20);
		const auto Part=[&](const FVector& Offset,const FVector& Size,const TCHAR* Material)
		{
			auto* C=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+Offset,Size,Material);
			if (C) TillFixtures.Add(C);
			return C;
		};
		auto* Frame=Part({}, {93,47,.5},TEXT("/Game/Free/Town/gas_station/Materials/M_Steel"));
		auto* Mat=Part({0,.005,0}, {91.2,45.2,.42},TEXT("/Game/Free/Town/gas_station/Materials/M_Rubber"));
		auto* Window=Part({.325,.010,-.105}, {14,10,.45},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
		ScannerBeam=Part({.325,.015,-.105}, {10.8,.8,.25},TEXT("/Game/Free/Town/gas_station/Materials/M_SodaRedLit"));
		// MODEL-LIFT A (s47.look.GasModels.Checkout): one modelled pad for the three cubes, and its beam on the window's glass (+.0015,
		// not the cube's +.015, which would float over the recessed glass); one set drawn
		using S47CalicheLift::EObject;
		if (auto* Pad=S47CalicheLift::MakePart(M->Web,EObject::Checkout,TEXT("SM_CalicheLift_CheckoutPad"),FTransform(S47Three::ToUE(Base))))
		{
			TillFixtures.Add(Pad);
			S47CalicheLift::RegisterNew(EObject::Checkout,Pad,Base.Y);
			for (auto* Cube:{Frame,Mat,Window}) S47CalicheLift::RegisterOld(EObject::Checkout,Cube);
		}
		if (auto* Beam=S47CalicheLift::MakePart(M->Web,EObject::Checkout,TEXT("SM_CalicheLift_ScannerBeam"),FTransform(S47Three::ToUE(Base+FVector(.325,.0015,-.105)))))
		{
			if (auto* Red=Asset<UMaterialInterface>(TEXT("/Game/Free/Town/gas_station/Materials/M_SodaRedLit"))) Beam->SetMaterial(0,Red);
			Beam->SetVisibility(!ScannerBeam.IsValid() || ScannerBeam->IsVisible());
			ScannerBeamLift=Beam; TillFixtures.Add(Beam);
			S47CalicheLift::RegisterNew(EObject::Checkout,Beam,Base.Y); // (in the pad: sinks with it)
			S47CalicheLift::RegisterOld(EObject::Checkout,ScannerBeam.Get());
		}
		// The original 34 cm PAY HERE card hangs above the till; its paper reverse faces the clerk (D324: SM_CalicheLift_CheckFuelNote swap).
		auto* Card=Component<UTextRenderComponent>(M->Web);
		Card->SetWorldLocationAndRotation(S47Three::ToUE(7981.10,ShopFloor+2.25,2069.775),FRotator(0,90,0));
		Card->SetHorizontalAlignment(EHTA_Center); Card->SetVerticalAlignment(EVRTA_TextCenter);
		Card->SetTextRenderColor(FColor(30,50,43)); Card->SetWorldSize(6.3f);
		Card->SetCollisionEnabled(ECollisionEnabled::NoCollision); Card->SetText(FText::FromString(TEXT("CHECK\nFUEL ID")));
		TillFixtures.Add(Card);
		if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_CheckFuelNote")))
		{
			if (auto* Note = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_CheckFuelNote"), {7981.10, ShopFloor + 2.12, 2069.775}, {34, 2, 26}))
			{
				TillFixtures.Add(Note);
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, Note, ShopFloor + 2.12);
				S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Card);
			}
		}
	}
	void InstallCardReader()
	{
		const FVector Base(ReaderMark.Aim.X, ShopFloor + .959, ReaderMark.Aim.Z);
		ReaderBase = Prop(TEXT("/Engine/BasicShapes/Cube"), Base, {23, 16, 4}, TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
		auto* Rail = Prop(TEXT("/Engine/BasicShapes/Cube"), Base + FVector(0,.04,-.05),
			{23, 2.2, 2.5}, TEXT("/Game/Free/Town/gas_station/Materials/M_Black"));
		if (Rail) ReaderParts.Add(Rail);
		auto* Label = Component<UTextRenderComponent>(M->Web);
		Label->SetText(FText::FromString(TEXT("SLIDE  ID  >")));
		Label->SetWorldSize(2.6f);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetTextRenderColor(FColor(228,230,202));
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetWorldLocationAndRotation(S47Three::ToUE(Base + FVector(0,.042,.045)), FRotator(90,90,0));
		ReaderParts.Add(Label);
		// MODEL-LIFT A: the modelled reader (its rail in the mesh) at the same base; the label lies on its sloped lid (8.8 degrees, its
		// modeller's numbers, checkout_kit.json), not flat over it
		if (auto* Lift = S47CalicheLift::MakePart(M->Web, S47CalicheLift::EObject::Checkout, TEXT("SM_CalicheLift_CardReader"), FTransform(S47Three::ToUE(Base))))
		{
			ReaderParts.Add(Lift); ReaderLift = Lift;
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, Lift, Base.Y);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, ReaderBase.Get());
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Rail);
			S47CalicheLift::RegisterPose(S47CalicheLift::EObject::Checkout, Label, FTransform(FRotator(90,90,0), S47Three::ToUE(Base + FVector(0,.042,.045))),
				FTransform(FRotator(81.2,90,0), S47Three::ToUE(Base + FVector(0,.0285,.045))), Base.Y);
		}
	}
	void PlaceSidearm()
	{
		SidearmTray=Prop(TEXT("/Engine/BasicShapes/Cube"),{SidearmMark.Aim.X,6.405,SidearmMark.Aim.Z},
			{36,24,3},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
		// MODEL-LIFT A: the modelled tray is a real tray (3 cm walls, felt 0.46 cm up): 3 cm toward -x so it clears the pad, the mark unmoved
		auto* LiftTray=S47CalicheLift::MakePart(M->Web,S47CalicheLift::EObject::Checkout,TEXT("SM_CalicheLift_SidearmTray"),
			FTransform(S47Three::ToUE(SidearmMark.Aim.X-.03,6.405,SidearmMark.Aim.Z)));
		if(LiftTray)
		{
			SidearmTrayLift=LiftTray;
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout,LiftTray,6.405);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout,SidearmTray.Get());
		}
		auto* Mesh=Asset<UStaticMesh>(TEXT("/Game/FPSHandguns_VOL4/Meshes/SM_McKelvieSR_00a"));
		if (!Mesh) return;
		auto* Model=Component<UStaticMeshComponent>(M->Web);
		Model->SetStaticMesh(Mesh);
		Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sidearm=Model;
		const FBox Box=Mesh->GetBoundingBox();
		const float K=23.f/FMath::Max(1.,Box.GetSize().GetMax());
		const FRotator Rot(0,0,90.);
		const FBox Resting=Box.TransformBy(FTransform(Rot,FVector::ZeroVector,FVector(K)));
		Model->SetWorldTransform(FTransform(Rot,S47Three::ToUE(SidearmMark.Aim.X,6.437,SidearmMark.Aim.Z) -
			FVector(Resting.GetCenter().X,Resting.GetCenter().Y,Resting.Min.Z),FVector(K)));
		// MODEL-LIFT A: in the modelled tray the pistol lies on the felt (6.405 + .0048), not on the old cube's top (6.437)
		if(LiftTray)
		{
			const FTransform OnCube=Model->GetComponentTransform();
			FTransform OnFelt=OnCube;
			OnFelt.AddToTranslation(FVector(0,0,(6.405+.0048-6.437)*100.));
			S47CalicheLift::RegisterPose(S47CalicheLift::EObject::Checkout,Model,OnCube,OnFelt,6.405);
		}
		UE_LOG(LogS47MidnightStation, Display, TEXT("Caliche shift: pistol tray model %s, native bounds %s"),
			*Mesh->GetName(),*Box.GetSize().ToString());
	}
	// The signed wallet is passed in by the shift. Pickups and spins stay local until the till closes.
	int32 Tokens=0, Pins=0, WheelDollars=0, Spins=0, PrizeSector=0;
	double WheelClock=0., WheelFrom=0., WheelTo=0., WheelAngle=0.;
	FRandomStream PrizeDraw;
	TWeakObjectPtr<UWidgetComponent> WheelDisplay;
	TSharedPtr<SImage> WheelArtwork;
	TWeakObjectPtr<UStaticMeshComponent> TokensInShop[UE_ARRAY_COUNT(TokenMarks)];
	TWeakObjectPtr<UTextRenderComponent> PrizePlate;
	TArray<TWeakObjectPtr<USceneComponent>> WheelParts;
	FString LastWin;
	void UpdatePrizePlate()
	{
		// ONE-STATION: the static wheel outside the Night Shift shows the club's standing plate, no wallet and no pins
		if (PrizePlate.IsValid() && bDressOnly) { PrizePlate->SetText(FText::FromString(TEXT("5 TOKENS / SPIN\nCALICHE SERVICE CLUB"))); return; }
		if (PrizePlate.IsValid()) PrizePlate->SetText(FText::FromString(FString::Printf(
			TEXT("5 TOKENS / SPIN    WALLET %d\n%s"),Tokens,
			Pins==3 ? TEXT("PINS: ROADRUNNER + STAR") : Pins==1 ? TEXT("PIN: ROADRUNNER") : Pins==2 ? TEXT("PIN: STAR") : TEXT("CALICHE SERVICE CLUB"))));
	}
	void PutUpWheel(int32 Seed,int32 Night,int32 Wallet,int32 SavedPins)
	{
		Tokens=Wallet; Pins=SavedPins;
		UTexture2D* Print=S47Image::Art(TEXT("kit_caliche_prize_wheel"));
		if (!Print) return;
		PrizeDraw.Initialize(static_cast<int32>(HashCombineFast(GetTypeHash(Seed),GetTypeHash(Night))));
		const FVector Centre=WheelMark.Aim;
		auto* Frame = Prop(TEXT("/Engine/BasicShapes/Cube"), Centre+FVector(0,-.70,.045), {110,6,122}, TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBrown"));
		if (Frame) WheelParts.Add(Frame);
		if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelStand")))
			if (auto* Stand = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelStand"), Centre+FVector(0,-.70,.045), {110,14,122}))
			{
				WheelParts.Add(Stand);
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, Stand, Centre.Y - .70);
				if (Frame) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Frame);
			}
		auto* Face=Component<UWidgetComponent>(M->Web);
		WheelDisplay=Face;
		Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Face->SetBlendMode(EWidgetBlendMode::Transparent);
		Face->SetDrawSize(FVector2D(512,512));
		Face->SetWorldTransform(FTransform(FRotator(0,-90,0),S47Three::ToUE(Centre),FVector(.17)));
		WheelArtwork=SNew(SImage).Image(S47Game::Picture(Print));
		WheelArtwork->SetRenderTransformPivot(FVector2D(.5,.5));
		Face->SetManuallyRedraw(true); Face->SetSlateWidget(WheelArtwork);
		Face->RequestRenderUpdate();
		auto* Pointer = Prop(TEXT("/Engine/BasicShapes/Cone"), Centre+FVector(0,.38,-.045), {8,4,12}, TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
		if(Pointer) { Pointer->SetWorldRotation(FRotator(180,0,0)); WheelParts.Add(Pointer); }
		if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelPointer")))
			if (auto* LiftPtr = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelPointer"), Centre+FVector(0,.38,-.045), {8,4,12}))
			{
				WheelParts.Add(LiftPtr);
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, LiftPtr, Centre.Y + .38);
				if (Pointer) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Pointer);
			}
		PrizePlate=Component<UTextRenderComponent>(M->Web);
		PrizePlate->SetWorldLocationAndRotation(S47Three::ToUE(Centre+FVector(0,-.49,-.02)),FRotator(0,-90,0));
		PrizePlate->SetHorizontalAlignment(EHTA_Center); PrizePlate->SetWorldSize(4.f);
		PrizePlate->SetTextRenderColor(FColor(255,228,166)); PrizePlate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WheelParts.Add(PrizePlate.Get()); UpdatePrizePlate();
		TArray<int32> Spots;
		for(int32 I=0; I<UE_ARRAY_COUNT(TokenMarks); ++I) Spots.Add(I);
		const bool bTokenModel = S47CalicheLift::Wanted(S47CalicheLift::EObject::Checkout) && Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_TradeToken")) != nullptr;
		for(int32 Count=0; Count<5; ++Count)
		{
			const int32 Pick=PrizeDraw.RandRange(0,Spots.Num()-1), Id=Spots[Pick];
			Spots.RemoveAtSwap(Pick);
			const FVector Point=S47OneStation::AroundRack(Aim(TokenMarks[Id])); // ONE-STATION: off the SARO rack's decks
			TokensInShop[Id] = bTokenModel
				? Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_TradeToken"), Point-FVector(0,.01,0), {7.5,7.5,1.4})
				: Prop(TEXT("/Engine/BasicShapes/Cylinder"), Point-FVector(0,.01,0), {7.5,7.5,1.4}, TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
		}
	}
	int32 AimedToken() const
	{
		for(int32 I=0; I<UE_ARRAY_COUNT(TokenMarks); ++I)
		{
			if (!TokensInShop[I].IsValid()) continue;
			const FVector Toward=S47Three::ToUE(S47OneStation::AroundRack(Aim(TokenMarks[I])))-M->Player->EyeUE(); // ONE-STATION
			if (FVector::DotProduct(Toward.GetSafeNormal(),M->Player->ForwardUE())>.985 && Faces(TokenMarks[I])) return I;
		}
		return INDEX_NONE;
	}
	void Spin()
	{
		if (WheelClock>0.) return;
		if (Tokens<5) { Say(FString::Printf(TEXT("A spin takes five brass tokens. You have %d."),Tokens)); return; }
		Tokens-=5; ++Spins; UpdatePrizePlate();
		PrizeSector=PrizeDraw.RandRange(0,5);
		WheelFrom=FMath::Fmod(WheelAngle,360.);
		const double Final=FMath::Fmod(360.-60.*PrizeSector,360.);
		WheelTo=WheelFrom+1080.+FMath::Fmod(360.+Final-WheelFrom,360.);
		WheelClock=4.;
	}
	void MoveWheel(double Dt)
	{
		if (WheelClock<=0.) return;
		WheelClock=FMath::Max(0.,WheelClock-Dt);
		const double LastAngle=WheelAngle;
		WheelAngle=FMath::Lerp(WheelFrom,WheelTo,1.-FMath::Pow(WheelClock/4.,4.));
		WheelArtwork->SetRenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(static_cast<float>(WheelAngle)))));
		WheelDisplay->RequestRenderUpdate();
		if (FMath::FloorToInt(LastAngle/30.)!=FMath::FloorToInt(WheelAngle/30.) && M->Audio) M->Audio->Beep(520,.035,.055);
		if (WheelClock>0.) return;
		switch (PrizeSector)
		{
			case 0: Tokens+=10; LastWin=TEXT("Ten brass tokens."); break;
			case 1: LastWin=TEXT("No prize this spin."); break;
			case 3: WheelDollars+=10; LastWin=TEXT("Ten dollars credited to the shift till."); break;
			case 4: Tokens+=2; LastWin=TEXT("Two brass tokens."); break;
			default:
				if (!(Pins&1)) { Pins|=1; LastWin=TEXT("Roadrunner service pin."); }
				else if (!(Pins&2)) { Pins|=2; LastWin=TEXT("County star service pin."); }
				else { Tokens+=5; LastWin=TEXT("Pin collection complete. Five tokens returned."); }
				break;
		}
		UpdatePrizePlate(); Say(TEXT("Service club wheel: ")+LastWin);
	}
	void PostNotice()
	{
		const FVector At=BoardMark.Aim;
		if(auto* Sheet=Prop(TEXT("/Engine/BasicShapes/Cube"),At-FVector(0,.28,0),{75,.5,56},TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper")))
			BoardParts.Add(Sheet);
		auto* Type=Component<UTextRenderComponent>(M->Web);
		Type->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.20,.008)),BoardPrintRotation);
		Type->SetWorldSize(3.8f);
		Type->SetHorizontalAlignment(EHTA_Center);
		Type->SetTextRenderColor(FColor(39,30,22));
		// ONE-STATION: outside the Night Shift the board's standing heading only, no contract or night count
		Type->SetText(FText::FromString(bDressOnly ? FString(TEXT("CALICHE MOTOR SERVICE\nNIGHT DESK\n\nMANAGER'S ORDERS"))
			: FString::Printf(TEXT("CALICHE MOTOR SERVICE\nNIGHT DESK\n\n%s\n\nMANAGER'S ORDERS"),*FS47MidnightStation::RosterHeading(RosterNight))));
		Type->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BoardParts.Add(Type);
		if (RosterNight == 2 && !bDressOnly)
		{
			// The folded late edition hangs beside the official shift orders with its front page out.
			const FVector Face = DinerPaper.Aim;
			DinerEdition = Prop(TEXT("/Engine/BasicShapes/Cube"),Face-FVector(0,.21,0),{44,.7,50},
				TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
			if (DinerEdition.IsValid())
			{
				BoardParts.Add(DinerEdition.Get());
				auto* Print = Component<UTextRenderComponent>(M->Web);
				Print->SetWorldLocationAndRotation(S47Three::ToUE(Face+FVector(0,.245,.013)),BoardPrintRotation);
				Print->SetWorldSize(3.f);
				Print->SetHorizontalAlignment(EHTA_Center);
				Print->SetTextRenderColor(FColor(30,25,19));
				Print->SetText(FText::FromString(TEXT("CALICHE RECORD\n______________\nAPRIL 10, 1986\n\nMESA KITCHEN\nGAS SEALED\n\nCOUNTY BRIEFS")));
				Print->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				BoardParts.Add(Print);
			}
		}
	}
	bool AimHitsFigure(const FFigure& Figure, double* Depth=nullptr, double Reach=3000.) const
	{
		const FVector Eye=M->Player->EyeUE(), Direction=M->Player->ForwardUE();
		const double Floor=M->Player->GroundAt(Figure.At.X,Figure.At.Y,ShopFloor);
		const double Height=Figure.Crawling ? .46+Figure.Lift : .96*Figure.Stature;
		const FVector Centre=S47Three::ToUE(Figure.At.X,Floor+Height,Figure.At.Y);
		const FVector Extent=Figure.Crawling ? FVector(38.,38.,40.) : FVector(26.,26.,80.)*Figure.Stature;
		FVector Contact,Normal;
		float Along=0.f;
		if (!FMath::LineExtentBoxIntersection(FBox(Centre-Extent,Centre+Extent),Eye,Eye+Direction*Reach,
			FVector::ZeroVector,Contact,Normal,Along)) return false;
		FHitResult Obstacle;
		if(VisibleHit(Eye,Contact,Obstacle,true)) return false;
		if(Depth) *Depth=FVector::Distance(Eye,Contact);
		return true;
	}
	void SetPartsCabinets(bool Install)
	{
		if(CabinetSwap) { CabinetSwap->End(); CabinetSwap.Reset(); } // MODELS5: the cube bank as it was, then gone with it
		auto& Walk=M->Web->CollidersMutable(TEXT("road"));
		Walk.RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:parts-cabinets") || R.Id==TEXT("midnight:parts-cabinets-lift");});
		for(auto C:PartsCabinets) if(C.IsValid()) C->DestroyComponent();
		PartsCabinets.Reset();
		if(!Install) return;

		// The locker bank faces the bay from the solid north wall, clear of the parts door and the lift.
		constexpr double X=7978.10, Z=2087.40, Floor=6.158;
		auto Box=[&](const FVector& Base,const FVector& Size,const TCHAR* Finish)
		{
			auto* C=Prop(TEXT("/Engine/BasicShapes/Cube"),Base,Size,Finish);
			if(C) PartsCabinets.Add(C);
			return C;
		};
		auto* Body=Box({X,Floor,Z},{326,76,194},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
		if(!Body) return;
		Body->SetCollisionResponseToAllChannels(ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
		Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		FS47Rect R;
		R.Id=TEXT("midnight:parts-cabinets");
		R.MinX=X-1.63; R.MaxX=X+1.63; R.MinZ=Z-.43; R.MaxZ=Z+.38;
		Walk.Add(R);
		if(auto* Aid=Prop(TEXT("/Game/EastWing/Props/Extras/SM_EW_FirstAidBox"),
			{FirstAid.Aim.X,FirstAid.Aim.Y-.15,FirstAid.Aim.Z},{36,14.4,30}))
		{
			Aid->SetWorldRotation(FRotator::ZeroRotator);
			AidCabinet=Aid;
			PartsCabinets.Add(Aid);
		}
		if(auto* Panel=Prop(TEXT("/Game/ArchiveProps/SM_ArchiveProps_Switchboard"),
			{BellSwitch.Aim.X, BellSwitch.Aim.Y-.19, BellSwitch.Aim.Z},{15,44,37}))
		{
			Panel->SetWorldRotation(FRotator(0,90,0));
			PartsCabinets.Add(Panel);
			auto* Label=Component<UTextRenderComponent>(M->Web);
			Label->SetText(FText::FromString(TEXT("SHOP BELL TEST")));
			Label->SetHorizontalAlignment(EHTA_Center);
			Label->SetWorldSize(4.f);
			Label->SetTextRenderColor(FColor(236,216,172));
			Label->SetWorldLocationAndRotation(S47Three::ToUE(BellSwitch.Aim.X,BellSwitch.Aim.Y+.25,BellSwitch.Aim.Z-.08),FRotator(0,-90,0));
			Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PartsCabinets.Add(Label);
		}
		for(int32 Door=0;Door<6;++Door)
		{
			const double DoorX=X+(Door-2.5)*.537;
			Box({DoorX,Floor+.08,Z-.385},{52.6,2,180},TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
			const double LatchX=DoorX+(Door%2==0?.19:-.19);
			Box({LatchX,Floor+1.03,Z-.407},{2.5,3.2,14.},TEXT("/Game/Free/Town/gas_station/Materials/M_Chrome"));
		}
		SetPartsLockers(X,Z,Floor);
	}
	// MODELS5 (s47.look.GasModels.Lockers, live): nine modelled lockers in blue (Locker3A, 3B, 3A, lockers.json workshop_bank) with their
	// backs on the north wall (2087.78), 0.45 m deep where the cube bank is 0.76; padlocks on four; the first-aid box and the bell panel
	// drawn again 0.31 m further in on their new front (their prompts keep their marks). The cube bank is the swap's old side; without
	// the meshes nothing is made.
	void SetPartsLockers(double X,double Z,double Floor)
	{
		namespace SD=S47MidnightDressing;
		const FString Root=TEXT("/Game/CalicheService/Lift/Lockers/");
		UStaticMesh* A=SD::Mesh(*(Root+TEXT("SM_CalicheLift_Locker3A")));
		UStaticMesh* Bm=SD::Mesh(*(Root+TEXT("SM_CalicheLift_Locker3B")));
		UStaticMesh* Lock=SD::Mesh(*(Root+TEXT("SM_CalicheLift_LockerPadlock")));
		if(!A || !Bm) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight: workshop lockers not imported (%s): the cube bank"),*Root); return; }
		CabinetSwap=MakeUnique<SD::FSwap>(SD::EPart::Lockers);
		CabinetSwap->Begin(M->Web,TEXT("road"));
		const int32 G=CabinetSwap->Group();
		for(const auto& C:PartsCabinets) if(C.IsValid()) CabinetSwap->Old(G,C.Get());
		UMaterialInterface* Blue=nullptr;
		if(FPackageName::DoesPackageExist(TEXT("/Game/CalicheService/Lift/Lockers/Materials/M_CalicheLift_LockersBlue")))
			Blue=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CalicheService/Lift/Lockers/Materials/M_CalicheLift_LockersBlue.M_CalicheLift_LockersBlue"),nullptr,LOAD_NoWarn|LOAD_Quiet);
		constexpr double Wall=2087.78, Half=.225, Shift=.31; // (the cube's back on the wall: Z+.38; the model's front Wall-2*Half)
		const double PivotZ=Wall-Half;
		auto Part=[&](UStaticMesh* Mesh)
		{
			auto* C=Component<UStaticMeshComponent>(M->Web);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if(Blue && Mesh!=Lock) C->SetMaterial(0,Blue);
			PartsCabinets.Add(C);
			CabinetSwap->New(G,C);
			return C;
		};
		UStaticMesh* Banks[]={A,Bm,A};
		const TSet<int32> Locked={1,3,4,7};
		for(int32 K=0;K<3;++K)
		{
			// (yaw 180: the front, Unreal +Y, faces south into the bay; the bank's +X runs west)
			auto* Bank=Part(Banks[K]);
			Bank->SetWorldLocationAndRotation(S47Three::ToUE(X+(K-1)*1.08,Floor,PivotZ),FRotator(0,180,0));
			for(int32 U=0;U<3;++U)
				if(Lock && Locked.Contains(K*3+U))
				{
					auto* P=Part(Lock);
					P->AttachToComponent(Bank,FAttachmentTransformRules::KeepRelativeTransform);
					P->SetRelativeLocationAndRotation(FVector((U-1)*36.+11.8,21.6,99.8),FQuat::Identity);
				}
		}
		// the walk block on the new footprint (off until the swap shows it); the cube's own block is the old side's
		FS47Rect R;
		R.Id=TEXT("midnight:parts-cabinets-lift");
		R.MinX=X-1.62; R.MaxX=X+1.62; R.MinZ=Wall-2*Half; R.MaxZ=Wall;
		R.bEnabled=false;
		M->Web->CollidersMutable(TEXT("road")).Add(R);
		CabinetSwap->OldRect(G,TEXT("midnight:parts-cabinets"));
		CabinetSwap->NewRect(G,R.Id);
		// the first-aid box and the bell panel on the new front (flush against door face Z 2087.33, not buried inside metal doors; prompts keep FirstAid and BellSwitch)
		constexpr double DoorClearShift = Shift - 0.09;
		if(auto* Aid=Prop(TEXT("/Game/EastWing/Props/Extras/SM_EW_FirstAidBox"),{FirstAid.Aim.X,FirstAid.Aim.Y-.15,FirstAid.Aim.Z+DoorClearShift},{36,14.4,30}))
		{
			Aid->SetWorldRotation(FRotator::ZeroRotator);
			PartsCabinets.Add(Aid); CabinetSwap->New(G,Aid);
		}
		if(auto* Panel=Prop(TEXT("/Game/ArchiveProps/SM_ArchiveProps_Switchboard"),{BellSwitch.Aim.X,BellSwitch.Aim.Y-.19,BellSwitch.Aim.Z+DoorClearShift},{15,44,37}))
		{
			Panel->SetWorldRotation(FRotator(0,90,0));
			PartsCabinets.Add(Panel); CabinetSwap->New(G,Panel);
			auto* Label=Component<UTextRenderComponent>(M->Web);
			Label->SetText(FText::FromString(TEXT("SHOP BELL TEST")));
			Label->SetHorizontalAlignment(EHTA_Center);
			Label->SetWorldSize(4.f);
			Label->SetTextRenderColor(FColor(236,216,172));
			Label->SetWorldLocationAndRotation(S47Three::ToUE(BellSwitch.Aim.X,BellSwitch.Aim.Y+.25,BellSwitch.Aim.Z-.08+DoorClearShift),FRotator(0,-90,0));
			Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PartsCabinets.Add(Label); CabinetSwap->New(G,Label);
		}
		CabinetSwap->Step();
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: workshop lockers modelled (%d new parts, blue %s); s47.look.GasModels.Lockers %s"),CabinetSwap->NewParts(),Blue?TEXT("yes"):TEXT("no"),CabinetSwap->Shows()?TEXT("shows"):TEXT("off"));
	}
	TArray<FS47Rect> Blocks() const
	{
		TArray<FS47Rect> Local;
		for (const FS47Rect& R:M->Web->Colliders())
			if(R.bEnabled && !(Crew.Active && R.Id==TEXT("midnight:partner")) && R.MaxX>7958.5 && R.MinX<8004 && R.MaxZ>2045 && R.MinZ<2101)
				Local.Add(R);
		// MODELS5 review: the raised car on the lift (its footprint): the figures go round it, not through its belly
		if(FBox2D LiftCar(ForceInit); S47CalicheLift::CarLiftFigureBlock(LiftCar))
		{
			FS47Rect R; R.MinX=LiftCar.Min.X; R.MaxX=LiftCar.Max.X; R.MinZ=LiftCar.Min.Y; R.MaxZ=LiftCar.Max.Y; R.Id=TEXT("lift:car");
			Local.Add(R);
		}
		return Local;
	}
	// D320 (S4 TRAFFIC with S1): a point inside a parked customer's car (its walk block) moved just past the nearest side, so a figure
	// let go there (the true form's run out, the hunter it hands over to) can still find a path. Other blocks are left alone.
	FVector2D ClearOfCars(FVector2D P,double Margin=.35) const
	{
		for(int32 Pass=0;Pass<3;++Pass)
		{
			bool bMoved=false;
			for(const FS47Rect& R:Blocks())
			{
				if(!R.Id.StartsWith(TEXT("midnight:traffic-")) || P.X<=R.MinX || P.X>=R.MaxX || P.Y<=R.MinZ || P.Y>=R.MaxZ) continue;
				const double West=P.X-R.MinX, East=R.MaxX-P.X, North=P.Y-R.MinZ, South=R.MaxZ-P.Y;
				const double Least=FMath::Min(FMath::Min(West,East),FMath::Min(North,South));
				if(Least==West) P.X=R.MinX-Margin; else if(Least==East) P.X=R.MaxX+Margin; else if(Least==North) P.Y=R.MinZ-Margin; else P.Y=R.MaxZ+Margin;
				bMoved=true;
			}
			if(!bMoved) break;
		}
		return P;
	}
	FVector2D ClearOfBlocks(FVector2D P) const
	{
		return (M && M->Web) ? ClearPointOfBlocks(P,Blocks()) : P;
	}
	static const TArray<FVector2D>& HuntSeeds()
	{
		static const TArray<FVector2D> Seeds={DoorOutside,DoorInside,BayInside,BayOutside,
			{7975.45,2077.4},{7975.45,2078.8},{7977.96,2067.55},{7978.60,2076.98},{7978.53,2072.0},
			{7974.8,2074.1},{7980.,2076.95},{7974.47,2067.48},{7972.25,2067.48},{7971.65,2070.57},
			{7974.20,2075.81},{7972.25,2075.81},{7970.30,2075.81},{7966.55,2076.00},{7964.90,2076.00},
			{7962.96,2076.00},{7962.96,2090.20},{7986.69,2090.20},{7986.69,2083.25},
			{7978.1,2080.6},{7981.6,2084.15},{7974.44,2084.48},{7972.27,2084.48},{7967.82,2084.48},
			{7967.82,2079.08},{7967.82,2077.26},{7967.82,2076.10},
			{7971.00,2086.27},{7968.70,2086.27},{7968.70,2080.05}}; // STAFF ROOM: round the locker row's north end (s47.look.StaffRoom)
		// ONE-STATION-20261208 (s47.look.OneStation.Shelf): the seeds in front of the SARO rack 0.45 m off its decks
		static const TArray<FVector2D> OffRack=[]{TArray<FVector2D> C=Seeds; for(FVector2D& P:C) P=S47OneStation::OffRack(P); return C;}();
		return S47OneStation::Wants(S47OneStation::EPart::Shelf) ? OffRack : Seeds;
	}
	TArray<FVector2D> Path(const FVector2D& From,const FVector2D& To,double Clearance=.14) const
	{
		return FS47ThreatNavigation::FindPath(From,To,HuntSeeds(),Blocks(),Clearance,
			[](const FVector2D&,const FVector2D&){return true;});
	}
	bool Move(FFigure& Fig,TArray<FVector2D>& Route,double Speed,double Dt) const
	{
		double Remain=Speed*Dt;
		const FVector2D Old=Fig.At;
		while (Remain>0 && !Route.IsEmpty())
		{
			const FVector2D D=Route[0]-Fig.At;
			const double Dist=D.Size();
			if(Dist>.001) Fig.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
			if(Dist>Remain) { Fig.At+=D*(Remain/Dist); break; }
			Fig.At=Route[0]; Route.RemoveAt(0,1,EAllowShrinking::No); Remain-=Dist;
		}
		const bool Moving=!Old.Equals(Fig.At,.0002);
		Fig.Draw(M->Player,Moving);
		return Moving;
	}
	void Front(bool bOpen)
	{
		if(AS47Props::IsDoorOpen(TEXT("gasDoor"))!=bOpen) AS47Props::UseDoor(TEXT("gasDoor"));
		if(bOpen && Bar.IsValid()) Bar->SetVisibility(false);
	}
	void InstallVent()
	{
		const double Floor=M->Player->GroundAt(VentPocket.X,VentPocket.Y,4.7);
		auto Piece=[&](const TCHAR* Mesh,const FVector2D& At,double Up,const FVector& Size)
		{
			const bool Plain=FCString::Strcmp(Mesh,TEXT("/Engine/BasicShapes/Cube"))==0;
			if(auto* Part=Prop(Mesh,{At.X,Floor+Up,At.Y},Size,Plain?TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"):nullptr))
			{
				Part->SetCollisionResponseToAllChannels(ECR_Ignore);
				Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
				Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				Duct.Add(Part);
			}
		};
		Piece(TEXT("/Engine/BasicShapes/Cube"),VentPocket,1.3,{96,124,7});
		Piece(TEXT("/Engine/BasicShapes/Cube"),VentPocket+FVector2D(0,-.6),0,{96,5,130});
		// The return duct abuts the facade. Its bay-facing service opening lets the clerk slip out
		// along the wall while the tracker works the front grille.
		Piece(TEXT("/Engine/BasicShapes/Cube"),VentPocket+FVector2D(0,.6),1.12,{96,5,18});
		Piece(TEXT("/Game/Signal47/Art/PhotoLab/SM_PhotoLab_Ventilation"),XZ(Vent.Aim),.12,{11,113,110});
		// The front grille and returns provide an actual solid cover and a walk obstacle on the forecourt.
		FS47Rect B; B.Id=TEXT("midnight:shop-air-intake");
		B.MinX=VentPocket.X-.45; B.MaxX=VentPocket.X+.46; B.MinZ=VentPocket.Y-.62; B.MaxZ=VentPocket.Y+.62;
		M->Web->CollidersMutable(TEXT("road")).Add(B);
	}
	void SetVent(bool Enter)
	{
		if(Enter==InVent) return;
		InVent=Enter;
		auto* Clerk=M->Player.Get();
		if(Enter)
		{
			// Enter from the front grate. The clerk can move back outside or use the grate to leave.
			// Keep the exterior collision intact for the hunter; this is a separate sheltered pocket.
			Clerk->Place(Vent.Stand.X,Vent.Stand.Z,-UE_HALF_PI);
			Clerk->Pos.X=VentPocket.X; Clerk->Pos.Z=VentPocket.Y;
			Clerk->SetCrouch(true); Clerk->bHideLock=true;
			if(FVector2D::Distance(Alien.At,XZ(Vent.Stand))<10. || (HasLast && FVector2D::Distance(LastSeen,XZ(Vent.Stand))<3.))
			{
				InspectVent=true;
				ListenForBell=0.; HasLast=false; Repath=0.;
			}
			Say(TEXT("The grille settles. An open service hatch leads out along the wall."));
		}
		else
		{
			Clerk->Place(VentPocket.X+.08,VentPocket.Y+1.20,UE_PI);
			Clerk->SetCrouch(false);
		}
		if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.43f,.At=Vent.Aim});
	}
	bool AtFirstAid() const
	{
		if(!AidCabinet.IsValid() || !Faces(FirstAid)) return false;
		const FVector ToTin=S47Three::ToUE(FirstAid.Aim)-M->Player->EyeUE();
		return FVector::DotProduct(ToTin.GetSafeNormal(),M->Player->ForwardUE())>.97;
	}
	void Strike(int32 Damage, const TCHAR* Contact)
	{
		if(Crew.Active) { Crew.Hit(0,Damage); ClerkHealth=Crew.Clerk[0].Health; }
		else ClerkHealth=FMath::Max(0,ClerkHealth-Damage);
		LowestHealth=FMath::Min(LowestHealth,ClerkHealth);
		{ // S2 GORE: spray, lens spatter, red edge, shake and a snap toward whichever figure is nearest
			TArray<FVector2D,TInlineAllocator<5>> GoreNear;
			for(const FFigure* Fig:{&Alien,&Leaper,&TallClerk,&BinVisitor})
				if((Fig->Root.IsValid() || Fig->Static.IsValid()) && !(Fig==&Alien && Turn.HoldsHunter())) GoreNear.Add(Fig->At);
			FVector2D FormAt; double FormHeight=0.; // S1 TrueForm (D319): the form at the counter struck too
			if(Turn.Target(FormAt,FormHeight)) GoreNear.Add(FormAt);
			Gore.ClerkStruck(Damage,ClerkHealth,GoreNear);
		}
		if(Brace==EBrace::Fitting) { Brace=EBrace::Carried; FitTime=0.; }
		DressingTime=0.;
		NextHealthPoint=5.;
		if(M->Audio) M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.85f});
		if(ClerkHealth>0)
			Say(FString::Printf(TEXT("%s  Health %d/100. %s"),Contact,ClerkHealth,DressingUsed ? TEXT("Break contact.") : TEXT("There's a first-aid tin on the blue parts cabinets.")));
		else
		{
			if(Crew.Active) { ApplyClerkCondition(0); Say(TEXT("You are down. Call your colleague over.")); TakeFxPlay(S47MidnightTakeFx::EKind::Grab,XZ(M->Player->Pos),0); return; }
			Caught=true; Threats=0;
			Say(TEXT("Your knees give way. The footsteps stop beside you."));
		}
		// TAKE-FX: struck in the back, it tries to take the clerk (the light from above); down for good, it does
		TakeFxPlay(Caught ? S47MidnightTakeFx::EKind::Taken : S47MidnightTakeFx::EKind::Grab,XZ(M->Player->Pos),0);
	}
	void StepRecovery(double Dt)
	{
		// G-06: breath comes back only up to tonight's limit (100 unless a stiff shoulder came with the timecard).
		if(!Crew.Active && ClerkHealth<HealthCap)
		{
			NextHealthPoint-=Dt;
			if(NextHealthPoint<=0.)
			{
				const int32 Points=1+FMath::FloorToInt(-NextHealthPoint);
				ClerkHealth=FMath::Min(HealthCap,ClerkHealth+Points);
				NextHealthPoint+=Points;
			}
		}
		if(DressingTime<=0.) return;
		if(ClerkHealth==100)
		{
			DressingTime=0.;
			Say(TEXT("Your breathing settles. The dressing is still sealed."));
			return;
		}
		if(!AtFirstAid())
		{
			DressingTime=0.;
			Say(TEXT("You let the dressing go. The packet is still in the tin."));
			return;
		}
		DressingTime=FMath::Max(0.,DressingTime-Dt);
		if(DressingTime>0.) return;
		DressingUsed=true;
		// G-06: the dressing also takes care of a stiff shoulder from an earlier night; only later hits count toward tomorrow.
		const bool bShoulder=HealthCap<100;
		HealthCap=100; LowestHealth=100;
		ClerkHealth=FMath::Min(100,ClerkHealth+50);
			if(Crew.Active) Crew.Clerk[0].Health=ClerkHealth;
		if(bShoulder) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: stiff shoulder dressed, health %d of 100"),ClerkHealth);
		Say(FString::Printf(TEXT("Dressing secured%s. Health %d/100. The tin is empty."),bShoulder ? TEXT(" over the stiff shoulder") : TEXT(""),ClerkHealth));
	}
	bool InspectGrille(double Dt)
	{
		if(!InspectVent || FVector2D::Distance(Alien.At,XZ(Vent.Stand))>1.2) return false;
		if(VentCheck==0.)
		{
			Say(TEXT("A fingernail drags along the intake grille. The latch starts to turn."));
			if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.78f,.At=Vent.Aim});
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: tracker inspecting the actual service intake"));
		}
		Alien.Yaw=180.; Alien.Draw(M->Player,false);
		VentCheck+=Dt;
		if(VentCheck<2.25) return true;
		++VentChecks; InspectVent=false; VentCheck=0.; VentRest=10.; HuntPath.Reset(); Repath=0.;
		if(InVent)
		{
			SetVent(false);
			Strike(25,TEXT("The tracker rips the grille open. You spill through the service hatch."));
			TrackerRecovery=1.3;
		}
		else Say(TEXT("The grille drops shut. The recess is empty."));
		return true;
	}
	const FMark* SensorSite() const
	{
		if(SensorPlace==ESensorPlace::Front) return &SensorFront;
		if(SensorPlace==ESensorPlace::Bay) return &SensorBay;
		if(SensorPlace==ESensorPlace::Rack) return &SensorRack;
		return nullptr;
	}
	void SetSensorAt(const FMark& Site)
	{
		auto* Device=PortableSensor.Get();
		if(!Device) return;
		Device->AttachToComponent(M->Web->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
		const FVector K=Device->GetComponentScale();
		const FBox Box=Device->GetStaticMesh()->GetBoundingBox();
		const FVector Where=Aim(Site);
		const double Floor=(&Site==&SensorRack)?ShopFloor+.959:M->Player->GroundAt(Where.X,Where.Z,ShopFloor);
		Device->SetWorldTransform(FTransform(FRotator::ZeroRotator,S47Three::ToUE(Where.X,Floor+.028,Where.Z)-
			FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*K,K));
	}
	const FMark* SensorInteraction() const
	{
		if(!SensorReady || !PortableSensor.IsValid() || SensorFired) return nullptr;
		if(Hand==EHand::Sensor)
		{
			for(const FMark* Pad:{&SensorFront,&SensorBay}) if(Faces(*Pad)) return Pad;
		}
		else if(Hand==EHand::Empty)
		{
			const FMark* Site=SensorSite();
			if(Site && Faces(*Site)) return Site;
		}
		return nullptr;
	}
	void UseSensor(const FMark& Site)
	{
		if(Hand==EHand::Sensor)
		{
			Hand=EHand::Empty; SensorPlace=(&Site==&SensorFront)?ESensorPlace::Front:ESensorPlace::Bay;
			SetSensorAt(Site);
			Say(SensorPlace==ESensorPlace::Front?TEXT("Portable alarm armed at the shop entrance."):TEXT("Portable alarm armed at the service shutter."));
		}
		else
		{
			auto* Camera=M->Player->FindComponentByClass<UCameraComponent>();
			if(!Camera) return;
			auto* Device=PortableSensor.Get();
			const FVector K=Device->GetComponentScale();
			Device->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
			Device->SetRelativeLocationAndRotation(FVector(41,-23,-23)-Device->GetStaticMesh()->GetBoundingBox().GetCenter()*K,FRotator::ZeroRotator);
			Carry(EHand::Sensor); SensorPlace=ESensorPlace::Carried;
			Say(TEXT("Portable alarm in hand. Set it on the brass floor pad outside either door."));
		}
	}
	void StepTripAlarm(double Dt)
	{
		if(SensorFired)
		{
			const FVector2D Here=SensorHitLeaper?Leaper.At:Alien.At;
			if(ObservedSensorHold<3. && Here.Equals(DetectionPoint,.02)) ObservedSensorHold+=Dt;
			return;
		}
		if(SensorPlace!=ESensorPlace::Front && SensorPlace!=ESensorPlace::Bay) return;
		const FVector2D Mat=XZ(SensorSite()->Aim);
		const bool WalkerHere=FVector2D::DistSquared(Alien.At,Mat)<=1.55*1.55;
		const bool LeaperHere=Duo && Leaper.Lift<.25 && FVector2D::DistSquared(Leaper.At,Mat)<=1.55*1.55;
		if(!WalkerHere && !LeaperHere) return;
		SensorFired=true;
		SensorHitLeaper=!WalkerHere;
		DetectionPoint=WalkerHere?Alien.At:Leaper.At;
		if(WalkerHere) ShotStun=FMath::Max(ShotStun,3.5);
		else { Leap=ELeap::Recover; LeapTime=3.5; Leaper.Lift=0.; }
		if(M->Audio)
		{
			M->Audio->Beep(1020,.17,.23);
			M->Audio->Beep(760,.25,.22,.21);
		}
		Say(SensorPlace==ESensorPlace::Front ? TEXT("The front floor alarm squeals. The footsteps stop, then turn again.") : TEXT("The bay floor alarm squeals. The footsteps stop, then turn again."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche floor alarm: %s contact %.2f m from %s, sound and 3.5 s hold"),
			WalkerHere?TEXT("walker"):TEXT("leaper"),FVector2D::Distance(DetectionPoint,Mat),SensorPlace==ESensorPlace::Front?TEXT("shop"):TEXT("bay"));
	}
	void StepLeaper(double Dt)
	{
		if(!Duo) return;
		const FVector2D Clerk=XZ(M->Player->Pos);
		const auto OpenLine=[&](const FVector2D& From,const FVector2D& End)
		{
			FHitResult Hit;
			const double Floor=M->Player->GroundAt(From.X,From.Y,ShopFloor);
			const double EndY=M->Player->GroundAt(End.X,End.Y,ShopFloor);
			return FS47ThreatNavigation::SegmentClear(From,End,Blocks(),.12)
				&& !VisibleHit(S47Three::ToUE(From.X,Floor+.7,From.Y),S47Three::ToUE(End.X,EndY+.72,End.Y),Hit);
		};
		const double Range=FVector2D::Distance(Leaper.At,Clerk);
		if(Leap==ELeap::Warn)
		{
			Leaper.Draw(M->Player,false);
			if((LeapTime-=Dt)<=0.) { Leap=ELeap::Air; LeapTime=0.; }
			return;
		}
		if(Leap==ELeap::Air)
		{
			LeapTime=FMath::Min(.64,LeapTime+Dt);
			const double Alpha=LeapTime/.64;
			const FVector2D Previous=Leaper.At;
			const FVector2D Next=FMath::Lerp(Launch,Landing,Alpha);
			const bool Clear=OpenLine(Previous,Next);
			if(Clear) Leaper.At=Next;
			Leaper.Lift=Clear? .9*4.*Alpha*(1.-Alpha):0.;
			Leaper.Draw(M->Player,true);
			const double Span=(Leaper.At-Previous).SizeSquared();
			const double Nearest=Span>.0001 ? FMath::Clamp(FVector2D::DotProduct(Clerk-Previous,Leaper.At-Previous)/Span,0.,1.) : 0.;
			const bool Touched=!InVent && !StaffRoom.InLocker() && FVector2D::Distance(Clerk,FMath::Lerp(Previous,Leaper.At,Nearest))<.65 && OpenLine(Leaper.At,Clerk); // STAFF ROOM
			if(Clear && Alpha<1. && !Touched) return;
			++Lunges;
			Leaper.Lift=0.; Leaper.Draw(M->Player,false);
			Leap=ELeap::Recover; LeapTime=3.5;
			if(Touched)
			{
				++Grazes;
				Strike(15,TEXT("Claws catch your coat. Get behind something before it springs again."));
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: low alien made contact at %s, grazes %d"),*Leaper.At.ToString(),Grazes);
			}
			return;
		}
		if(Leap==ELeap::Recover)
		{
			Leaper.Draw(M->Player,false);
			if((LeapTime-=Dt)<=0.) { Leap=ELeap::Patrol; CrawlRepath=0.; }
			return;
		}
		const bool Sees=!InVent && !StaffRoom.InLocker() && Range<11. && OpenLine(Leaper.At,Clerk); // STAFF ROOM: the leaper does not see or reach into the end locker
		SearchShot=Sees?0.:FMath::Max(0.,SearchShot-Dt);
		if(Sees && Range<6.)
		{
			Launch=Leaper.At; Landing=Clerk;
			const FVector2D D=Landing-Launch;
			Leaper.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
			Leap=ELeap::Warn; LeapTime=.95; Leaper.Lift=-.08;
			Say(TEXT("The low one folds its legs and shrieks. Move out of its line."));
			if(M->Audio) M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.68f,.Rate=1.35f,.At=FVector(Launch.X,M->Player->GroundAt(Launch.X,Launch.Y,ShopFloor)+.5,Launch.Y),.Dur=.62f});
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: leaper warned and committed to the visible position"));
			return;
		}
		if((CrawlRepath-=Dt)<=0.)
		{
			CrawlRepath=1.;
			const FVector2D Patrol=StartedAtBay?BayOutside:DoorOutside;
			if(!Sees && FVector2D::Distance(Leaper.At,Patrol)<1.) StartedAtBay=!StartedAtBay;
			CrawlPath=Path(Leaper.At,Sees?Clerk:(SearchShot>0.?LastShot:Patrol));
		}
		Move(Leaper,CrawlPath,Sees?1.9:1.2,Dt);
	}
	void SetCircuit(bool bPowered,bool bLive=true)
	{
		if(bPowered!=CircuitOut) return;
		CircuitOut=!bPowered;
		Backrooms.Power(bPowered);
		if(bLive) StoreLook.SetPower(M,bPowered);
		if(ScannerBeam.IsValid()) ScannerBeam->SetVisibility(bPowered);
		if(ScannerBeamLift.IsValid()) ScannerBeamLift->SetVisibility(bPowered);
		if(auto* Crt=Terminal.Get())
		{
			const int32 Slot=Crt->GetMaterialIndex(TEXT("display"));
			if(Slot!=INDEX_NONE)
				Crt->SetMaterial(Slot,bPowered ? nullptr : Asset<UMaterialInterface>(TEXT("/Game/Free/Town/gas_station/Materials/M_Black")));
		}
		AS47Props::SetLitPower(TEXT("gasInsideTubes"),bPowered);
	}
	void CallShop()
	{
		if(CallCooldown>0.) return;
		CallCooldown=15.;
		FS47Sound Sound;
		Sound.At=DispatchPhoneMark.Aim;
		Sound.Gain=.88f;
		Sound.Dur=1.4f;
		if(M->Audio) M->Audio->Sfx(TEXT("phoneRing"),Sound);
		Say(TEXT("The shop bell rings at the till, across the wall."));
		if(FVector2D::Distance(Alien.At,AtTill)>22.) return;
		ListenForBell=10.; InspectVent=false; VentCheck=0.;
		Repath=0.;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: shop bell audible at till; investigation pending"));
	}

	bool HoldUnderGaze(double Dt, double Floor)
	{
		if(!GazeSensitive) return false;
		const FVector Head(Alien.At.X, Floor+1.55, Alien.At.Y);
		const FVector Eye=M->Player->EyeUE();
		const FVector Direction=S47Three::ToUE(Head)-Eye;
		FHitResult Hit;
		const bool WasHeld=GazeHeld;
		// The clerk must see the creature itself. Facing the cabinet that conceals it has no effect.
		GazeHeld=Direction.SizeSquared()<FMath::Square(2000.)
			&& FVector::DotProduct(Direction.GetSafeNormal(),M->Player->ForwardUE())>.91
			&& !VisibleHit(Eye,S47Three::ToUE(Head),Hit,true);
		if(GazeHeld)
		{
			if(!WasHeld)
			{
				if(!GazeHintGiven) Say(TEXT("It went still when you looked. The clicking stopped."));
				GazeHintGiven=true;
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: alien held by clerk's line of sight"));
			}
			GazeSoundIn=0.;
			return true;
		}
		if((GazeSoundIn-=Dt)<=0.)
		{
			if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.5f,.Rate=.67f,.At=Head});
			GazeSoundIn=1.85;
		}
		return false;
	}
	void Bell() const { if(M->Audio) M->Audio->Beep(870,.12,.08); }
	// ---- CALICHE-SOUNDS-20261208 (s47.caliche.Sounds; each falls back to the old beep, or to nothing, without its staged file) ----
	// The chime box over the inside of the front door, the driveway bell's box on the front wall beside it (inside: it is the
	// clerk's cue), the car's tailpipe end.
	static FVector ChimeAt() { return FVector(DoorInside.X-.12,ShopFloor+2.2,DoorInside.Y); }
	static FVector HoseBellAt() { return FVector(DoorInside.X+.05,ShopFloor+2.35,DoorInside.Y-1.25); }
	FVector CarSoundAt() const { return FVector(CarX(),M->Player->GroundAt(CarX(),CarZ,4.7)+.45,CarZ-1.9); }
	// +1 someone came in through the front door, -1 went out: ding-dong, or one soft note
	void DoorChime(int32 Way) const
	{
		if(!M->Audio || Way==0) return;
		const FString Name=M->Audio->Recorded(Way>0 ? TEXT("shopchime") : TEXT("shopchimeout"));
		if(Name.IsEmpty()) { if(Way>0) Bell(); return; }
		M->Audio->Sfx(Name,FS47Sound{.Gain=Way>0 ? .62f : .38f,.At=ChimeAt()});
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: door chime %s"),Way>0 ? TEXT("in") : TEXT("out"));
	}
	// a customer, a copy or the aisle shopper moved from Before to where they are: the chime if that crossed the front door
	void ChimeIfCrossed(const FVector2D& Before,const FVector2D& After) const
	{
		if(FS47MidnightStation::SoundsOn()) DoorChime(DoorCrossing(Before,After));
	}
	void HoseBell()
	{
		if(!M->Audio) return;
		const FString Name=M->Audio->Recorded(TEXT("hosebell"));
		if(Name.IsEmpty()) return;
		M->Audio->Sfx(Name,FS47Sound{.Gain=.6f,.Rate=FMath::FRandRange(.99f,1.01f),.At=HoseBellAt()});
		HoseRung=true;
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: driveway bell, pump %d, car at %.2f"),Number,CarZ);
	}
	void MoveCarSound() const
	{
		const TSharedPtr<FS47PannerNode> Pan=StaticCastSharedPtr<FS47PannerNode>(CarPan);
		if(!Pan.IsValid() || !M->Audio || !M->Audio->Ctx.IsValid()) return;
		FS47AudioContext::FBatch Batch(*M->Audio->Ctx);
		const FVector At=CarSoundAt();
		Pan->SetPosition(At.X,At.Y,At.Z);
	}
	// the car rolls in: its in-take now, its idle loop from where the in-take settles, both on the panner that follows it
	void CarSoundStart()
	{
		CarPan.Reset(); HoseRung=false; PumpWait=0.; PumpHorns=0; HornStage=EPump::Off;
		if(!FS47MidnightStation::SoundsOn() || !M->Audio || !M->Audio->Ctx.IsValid()) return;
		// PLAY-1208 (s47.caliche.RealCarSounds, in S47MidnightTraffic.cpp): the game's recorded idle, no made in-take
		const bool bReal=RealCarSounds();
		const FString In=bReal ? FString() : M->Audio->Recorded(TEXT("v8in")), Idle=bReal ? FString(TEXT("engineIdle")) : M->Audio->Recorded(TEXT("v8idle"));
		if(In.IsEmpty() && Idle.IsEmpty()) return;
		CarPan=M->Audio->Spatial(CarSoundAt(),2.f);
		if(!CarPan.IsValid()) return;
		if(!In.IsEmpty()) M->Audio->Sfx(In,FS47Sound{.Gain=.8f,.DestNode=CarPan});
		if(!Idle.IsEmpty()) M->Audio->LoopSfx(CarLoopKey,Idle,FS47Sound{.Gain=.6f,.When=In.IsEmpty() ? 0.f : 4.3f,.DestNode=CarPan});
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: fleet car engine, pump %d"),Number);
	}
	void CarSoundLeave()
	{
		if(!M->Audio || !CarPan.IsValid()) return;
		M->Audio->Stop(CarLoopKey,.35f);
		if(RealCarSounds()) { M->Audio->LoopSfx(CarDriveKey,TEXT("engineDrive"),FS47Sound{.Gain=.5f,.DestNode=CarPan}); return; } // PLAY-1208: the recorded drive away
		const FString Out=M->Audio->Recorded(TEXT("v8out"));
		if(!Out.IsEmpty()) M->Audio->Sfx(Out,FS47Sound{.Gain=.85f,.DestNode=CarPan});
	}
	static bool RealCarSounds()
	{
		static IConsoleVariable* const Real=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.RealCarSounds"));
		return Real && Real->GetInt()!=0;
	}
	void CarSoundStop()
	{
		if(M && M->Audio) { M->Audio->Stop(CarLoopKey,.2f); M->Audio->Stop(CarDriveKey,.2f); }
		CarPan.Reset();
	}
	// the driver waiting at the pump with the clerk away from the car: a tap, then a long blast, again while it lasts
	void StepHorn(double Dt)
	{
		if(!FS47MidnightStation::SoundsOn() || Threats>0 || (Pump!=EPump::Parked && Pump!=EPump::Paid)) { PumpWait=0.; PumpHorns=0; HornStage=Pump; return; }
		if(HornStage!=Pump) { HornStage=Pump; PumpWait=0.; PumpHorns=0; }
		if(FVector2D::Distance(XZ(M->Player->Pos),FVector2D(CarX(),CarZ))<HornNear) { PumpWait=0.; PumpHorns=0; return; }
		PumpWait+=Dt;
		const int32 Due=HornDue(PumpWait,PumpHorns);
		if(Due==0 || !M->Audio) return;
		++PumpHorns;
		const FString Name=M->Audio->Recorded(Due==2 ? TEXT("carhornlong") : TEXT("carhorntap"));
		if(Name.IsEmpty()) return;
		FS47Sound O; O.Gain=Due==2 ? .95f : .8f;
		if(CarPan.IsValid()) O.DestNode=CarPan; else O.At=CarSoundAt()+FVector(0,.3,3.8);
		M->Audio->Sfx(Name,O);
		Say(Due==2 ? FString::Printf(TEXT("The driver at pump %d leans on the horn."),Number) : FString(TEXT("A short honk from the pumps.")));
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: pump horn %s after %.0f s, pump %d, stage %d"),Due==2 ? TEXT("long") : TEXT("tap"),PumpWait,Number,int32(Pump));
	}
	// the customer at the till rings the desk bell on the counter (false: the old beep is for the caller to ring)
	bool CounterBell() const
	{
		const FString Name=FS47MidnightStation::SoundsOn() && M->Audio ? M->Audio->Recorded(TEXT("counterbell")) : FString();
		if(Name.IsEmpty()) return false;
		M->Audio->Sfx(Name,FS47Sound{.Gain=.5f,.Rate=FMath::FRandRange(.985f,1.015f),.At=Marks[0].Aim+FVector(0,.05,-.25)});
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: counter bell"));
		return true;
	}
	// the nozzle's automatic shut-off at the pump (the old cue: the beep)
	void NozzleClick() const
	{
		const FString Name=FS47MidnightStation::SoundsOn() && M->Audio ? M->Audio->Recorded(TEXT("nozzleclick")) : FString();
		if(Name.IsEmpty()) { Bell(); return; }
		M->Audio->Sfx(Name,FS47Sound{.Gain=.75f,.At=Aim(PumpMark())});
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: nozzle click-off, pump %d"),Number);
	}
	// the hunter's footfalls on the concrete, a stride apart, where it walks
	void HunterFootfall(double Moved)
	{
		if(!FS47MidnightStation::SoundsOn() || !M->Audio || Moved<=0.) return;
		HunterStrideLeft-=Moved;
		if(HunterStrideLeft>0.) return;
		HunterStrideLeft+=HunterStride;
		if(HunterStrideLeft<0.) HunterStrideLeft=HunterStride;
		if(HunterFootfalls==0) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hunter footfalls heard at %.2f,%.2f"),Alien.At.X,Alien.At.Y);
		const double Floor=M->Player->GroundAt(Alien.At.X,Alien.At.Y,ShopFloor);
		// s47.caliche.HideRooms: a placed sound behind a shut door is cut to 800 Hz and -8 dB (s47.audio.Obstruct); with the clerk in
		// a washroom or the closet the stride is struck harder, so it still comes through the door about as loud as in the open (HideStepGain)
		const bool bBehindDoor=HideActive() && FS47MidnightBackrooms::HideRoomAt(XZ(M->Player->Pos))!=INDEX_NONE;
		M->Audio->Sfx(FString::Printf(TEXT("stepConcrete%d"),HunterFootfalls++%5),
			FS47Sound{.Gain=bBehindDoor ? HideStepGain : .5f,.Rate=FMath::FRandRange(.74f,.82f),.At=FVector(Alien.At.X,Floor+.05,Alien.At.Y)});
	}
	// ---- s47.caliche.HideRooms with s47.caliche.Sounds (8 Dec): the hunter at a back door is heard at that door ----
	// The base game's door-visit sounds (the recorded knock, else thudSoft; doorCreak0) placed in the doorway, so a clerk behind
	// one door hears which door it is at, muffled by the walls between (s47.audio.Obstruct). With Sounds at 0 the HideRooms knock
	// stays the single door_metal it was; the door's own door_metal (SetDoor) plays either way.
	static constexpr float HideStepGain=.9f;
	static FVector HideDoorSoundAt(int32 Door,double Up)
	{
		const FVector2D C=FS47MidnightBackrooms::DoorCentre(Door);
		return FVector(C.X,ShopFloor+Up,C.Y);
	}
	void HideKnockSound(int32 Door,int32 Knock) const
	{
		if(!M->Audio) return;
		const FVector At=HideDoorSoundAt(Door,1.1);
		if(!FS47MidnightStation::SoundsOn())
		{
			M->Audio->Play(TEXT("door_metal"),.55f,S47Three::ToUE(At),float(.70+.07*Knock));
			return;
		}
		const FString Rap=M->Audio->Recorded(TEXT("knock"),TEXT("thudSoft"));
		const bool bWeight=Knock>=FS47MidnightHide::KnocksBeforeBreak;
		for(int32 K=0;K<(bWeight ? 3 : 2);++K)
			M->Audio->Sfx(Rap,FS47Sound{.Gain=bWeight ? .95f : .75f,.Rate=FMath::FRandRange(.90f,.98f),.At=HideDoorSoundAt(Door,1.25),.When=.26f*K});
		// from the third knock it leans on the door: the latch rattles in its keeper
		if(bWeight) M->Audio->Play(TEXT("door_metal"),.45f,S47Three::ToUE(At),float(.62+.04*Knock));
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide knock sound %d at %s"),Knock,*FS47MidnightBackrooms::DoorName(Door));
	}
	// the hunter opens a back door (or forces the latch): a slow creak in the doorway on top of the door's own sound
	void HideDoorOpenSound(int32 Door) const
	{
		if(!FS47MidnightStation::SoundsOn() || !M->Audio) return;
		M->Audio->Sfx(TEXT("doorCreak0"),FS47Sound{.Gain=.7f,.Rate=.6f,.At=HideDoorSoundAt(Door,1.0)});
	}
	void RemoveTag()
	{
		for(auto Part:TagParts) if(Part.IsValid()) Part->DestroyComponent();
		TagParts.Reset();
	}
	void ClearPacket()
	{
		for(auto Part:MapParts) if(Part.IsValid()) Part->DestroyComponent();
		MapParts.Reset();
	}
	void PutPacketOnCounter()
	{
		ClearPacket();
		if(Packet==ES47MapPacket::None) return;
		// A separate prepaid bundle, on the customer's side of the scanned grocery line.
		const FVector Base(7980.25,6.405,2069.96);
		auto* Paper=Prop(TEXT("/Game/RecordsRoom/SM_Rec_Papers"),Base,{23,17,1.8},
			TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
		if(Paper) MapParts.Add(Paper);
		if(Packet==ES47MapPacket::WithReceipt)
		{
			if(auto* Slip=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+FVector(.03,.02,.08),{9,13,.35},
				TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"))) MapParts.Add(Slip);
		}
		auto* Label=Component<UTextRenderComponent>(M->Web);
		Label->SetText(FText::FromString(Packet==ES47MapPacket::WithReceipt ? TEXT("COUNTY MAPS / PAID") : TEXT("COUNTY MAPS")));
		Label->SetWorldSize(1.9f);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetTextRenderColor(FColor(62,44,29));
		Label->SetWorldLocationAndRotation(S47Three::ToUE(Base+FVector(0,.032,0)),FRotator(90,90,0));
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MapParts.Add(Label);
	}
	void ShowTag()
	{
		RemoveTag();
		if(ObservedTag<0) return;
		// The brass tag is laid on the original counter return, left of the till, facing the clerk.
		const int32 Shape=ObservedTag%4;
		const FVector Base(7981.7,ShopFloor+.959,2070.25);
		const FString Model=Shape==0?TEXT("/Engine/BasicShapes/Cylinder"):TEXT("/Engine/BasicShapes/Cube");
		const FVector Size=Shape==3?FVector(16.,7.5,.85):FVector(11.5,11.5,.85);
		if(auto* Plate=Prop(Model,Base,Size,TEXT("/Game/Free/Town/gas_station/Materials/M_Brass")))
		{
			if(Shape==2) Plate->SetWorldRotation(FRotator(0,45,0));
			TagParts.Add(Plate);
		}
		const FVector Eyelet(Base.X+.048,Base.Y+.0086,Base.Z);
		if(auto* Hole=Prop(TEXT("/Engine/BasicShapes/Cylinder"),Eyelet,{.9,.9,.09},TEXT("/Game/Free/Town/gas_station/Materials/M_Black"))) TagParts.Add(Hole);
		auto* Stamp=Component<UTextRenderComponent>(M->Web);
		Stamp->SetText(FText::FromString(FS47MidnightCounter::TagStamp(ObservedTag)));
		Stamp->SetWorldSize(4.8f);
		Stamp->SetHorizontalAlignment(EHTA_Center);
		Stamp->SetVerticalAlignment(EVRTA_TextCenter);
		Stamp->SetTextRenderColor(FColor(250,234,197));
		Stamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stamp->SetCastShadow(false);
		Stamp->SetWorldLocationAndRotation(S47Three::ToUE(Base.X-.012,Base.Y+.0098,Base.Z),FRotator(90,90,0));
		TagParts.Add(Stamp);
	}
	void CarBlock(bool Parked)
	{
		auto& Walk=M->Web->CollidersMutable(TEXT("road"));
		const FString Id=TEXT("midnight:pump-car");
		Walk.RemoveAll([&](const FS47Rect& B){return B.Id==Id;});
		if(Parked)
		{
			FS47Rect R;
			R.Id=Id; R.MinX=CarX()-.88; R.MaxX=CarX()+.88; R.MinZ=ParkZ-2.45; R.MaxZ=ParkZ+2.45;
			Walk.Add(R);
		}
	}
	void HoseVisible(bool Show)
	{
		for(auto C:Hose) if(C.IsValid()) C->DestroyComponent();
		Hose.Reset();
		// MODEL-LIFT wave 2 (.Pumps): the REGULAR pump's stowed hose and nozzle on this side hide while the code's hose shows
		S47CalicheLift::SetPumpFilling(Show ? (Side()>0. ? 1 : -1) : 0);
		if(!Show) return;
		const double Floor=M->Player->GroundAt(CarX(),ParkZ,4.7);
		const double D=Side();
		const FVector Points[]={{IslandX+.22*D,Floor+1.98,2052.4+.46*D},{IslandX+1.1*D,Floor+.28,2052.48},{IslandX+1.9*D,Floor+.2,2052.5},{IslandX+2.76*D,Floor+.96,2052.4}};
		for(int32 I=1;I<UE_ARRAY_COUNT(Points);++I)
		{
			const FVector A=S47Three::ToUE(Points[I-1]), B=S47Three::ToUE(Points[I]);
			if(auto* C=Prop(TEXT("/Engine/BasicShapes/Cylinder"),Points[I],{4,4,(B-A).Size()},TEXT("/Game/Free/Town/gas_station/Materials/M_Rubber")))
			{
				C->SetWorldLocationAndRotation((A+B)*.5, FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));
				Hose.Add(C);
			}
		}
	}
	void DeliveryBlock(bool Parked)
	{
		auto& Walk=M->Web->CollidersMutable(TEXT("road"));
		const FString Id=TEXT("midnight:supply-pickup");
		Walk.RemoveAll([&](const FS47Rect& R){ return R.Id==Id; });
		if(!Parked) return;
		FS47Rect R;
		R.Id=Id; R.MinX=7961.64; R.MaxX=7963.46; R.MinZ=2077.88; R.MaxZ=2082.62;
		Walk.Add(R);
	}
	enum class EAisle { Before, Entering, Browsing, Outbound, Question, Returning, Leaving, Done };
	EAisle AislePhase=EAisle::Before;
	FFigure AisleWalker;
	TArray<FVector2D> AislePath;
	TWeakObjectPtr<UStaticMeshComponent> AisleCan;
	double AisleDelay=0., AisleRepath=0.;
	bool AisleReturned=false, AisleLost=false, AisleAlarm=false, AisleAtDoor=false, AisleAsked=false, AisleReserve=false, AislePickedReserve=false;

	void ClearAisleVisitor()
	{
		if (AisleCan.IsValid()) AisleCan->DestroyComponent();
		AisleCan.Reset(); AisleWalker.Remove(); AislePath.Reset(); AislePhase=EAisle::Done;
	}
	FVector AisleChest() const
	{
		const auto Pos=AisleWalker.At;
		return FVector(Pos.X,M->Player->GroundAt(Pos.X,Pos.Y,ShopFloor)+1.29,Pos.Y);
	}
	bool CanQuestionAisleVisitor() const
	{
		if (AislePhase!=EAisle::Question && (AislePhase!=EAisle::Outbound || AisleAsked)) return false;
		const FVector At=AisleChest(), Delta=S47Three::ToUE(At)-M->Player->EyeUE();
		if (!AisleCan.IsValid() || Delta.SizeSquared()>FMath::Square(225.) || FVector::DotProduct(Delta.GetSafeNormal(),M->Player->ForwardUE())<.945) return false;
		FHitResult Hit;
		return !VisibleHit(M->Player->EyeUE(),S47Three::ToUE(At),Hit,true) || Hit.Distance+19.>=Delta.Size();
	}
	void SpeakToAisleVisitor()
	{
		if (AislePhase==EAisle::Outbound)
		{
			AisleAsked=true; AislePhase=EAisle::Question; AisleDelay=8.;
			Say(TEXT("The shopper stops, holding a cola. “A receipt? I didn't take this through the till.”"));
			return;
		}
		AislePhase=EAisle::Returning; AisleReserve=AislePickedReserve || !Retail.CanReturnColaToFront();
		AislePath.Reset(); AisleRepath=0.;
		Say(TEXT("“All right. I'll put it back.” The shopper turns toward the groceries."));
	}
	void DrawAisleCan()
	{
		if (!AisleCan.IsValid()) return;
		const FVector At=AisleChest();
		FVector Grip=S47Three::ToUE(At-FVector(0,.40,0))+FRotator(0,AisleWalker.Yaw-90.,0).RotateVector(FVector(8.,26.,0.));
		if (AisleWalker.Rig && AisleWalker.Rig->Mesh.IsValid())
		{
			auto* Body=AisleWalker.Rig->Mesh.Get();
			if (Body->GetBoneIndex(TEXT("hand_r"))!=INDEX_NONE)
			{
				const FVector Facing=FRotator(0,AisleWalker.Yaw,0).Vector();
				if (Body->GetBoneIndex(TEXT("lowerarm_r"))!=INDEX_NONE)
				{
					const FTransform Elbow=Body->GetSocketTransform(TEXT("lowerarm_r"));
					const FVector Forearm=(Body->GetSocketLocation(TEXT("hand_r"))-Elbow.GetLocation()).GetSafeNormal();
					// Bend the carrying arm at the elbow while the walk clip continues to drive the shoulder.
					const FVector Toward=(Facing+FVector::UpVector*.4).GetSafeNormal();
					if (!Forearm.IsNearlyZero())
					{
						const FQuat Aim=FQuat::FindBetweenNormals(Forearm,Toward)*Elbow.GetRotation();
						Body->SetBoneRotationByName(TEXT("lowerarm_r"),Aim.Rotator(),EBoneSpaces::WorldSpace);
						Body->RefreshBoneTransforms();
					}
				}
				Grip=Body->GetSocketLocation(TEXT("hand_r"));
				if (Body->GetBoneIndex(TEXT("middle_01_r"))!=INDEX_NONE)
					Grip=Body->GetSocketLocation(TEXT("middle_01_r"));
				else if (Body->GetBoneIndex(TEXT("lowerarm_r"))!=INDEX_NONE)
					Grip+=(Grip-Body->GetSocketLocation(TEXT("lowerarm_r"))).GetSafeNormal()*8.;
				Grip+=Facing*3.5;
			}
		}
		const auto Box=AisleCan->GetStaticMesh()->GetBoundingBox();
		AisleCan->SetWorldLocation(Grip-Box.GetCenter()*AisleCan->GetComponentScale());
	}
	bool AisleReached(const FVector2D& Goal,double Dt)
	{
		if (AisleWalker.At.Equals(Goal,.09)) return true;
		AisleRepath-=Dt;
		if (AisleRepath<=0.)
		{
			AislePath=Path(AisleWalker.At,Goal); AisleRepath=1.;
		}
		if (!AislePath.IsEmpty() && FS47ThreatNavigation::SegmentClear(AisleWalker.At,AislePath[0],Blocks(),.14))
		{
			const FVector2D Before=AisleWalker.At;
			Move(AisleWalker,AislePath,1.42,Dt);
			ChimeIfCrossed(Before,AisleWalker.At);
		}
		else AisleWalker.Draw(M->Player,false);
		DrawAisleCan();
		return AisleWalker.At.Equals(Goal,.09);
	}
	void AdvanceAisleVisitor(double Dt)
	{
		if (AislePhase==EAisle::Done) return;
		if (AislePhase==EAisle::Before)
		{
			if (RosterNight!=6 || ShopperSerial<4 || Visitor!=EVisitor::Waiting) return;
			if ((AisleDelay-=Dt)>0.) return;
			AislePickedReserve=Retail.Stock(0)<=0;
			if (AislePickedReserve && Retail.ReserveStock(0)<=0) { AislePhase=EAisle::Done; return; }
			MakeFigure(M->Web,AisleWalker,(ShopperRole+3)%8,false);
			if (!AisleWalker.Root.IsValid() && !AisleWalker.Static.IsValid()) { ClearAisleVisitor(); return; }
			AisleWalker.At=Pavement; AisleWalker.Draw(M->Player,false); AislePhase=EAisle::Entering;
			if(!FS47MidnightStation::SoundsOn()) Bell(); // CALICHE-SOUNDS-20261208: the door chime at the threshold instead (AisleReached)
		}
		switch (AislePhase)
		{
		case EAisle::Entering:
			if (AisleReached(AislePickedReserve?ReserveVisit:XZ(Marks[2].Stand),Dt)) { AislePhase=EAisle::Browsing; AisleDelay=2.4; }
			break;
		case EAisle::Browsing:
			{
				const FVector2D To=AislePickedReserve ? FVector2D(.56,.02) : XZ(StockDisplay[0].Aim)-AisleWalker.At;
				AisleWalker.Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)); AisleWalker.Draw(M->Player,false);
			}
			if ((AisleDelay-=Dt)>0.) break;
			if (!AislePickedReserve && Retail.Stock(0)<=0 && Retail.ReserveStock(0)>0)
			{
				AislePickedReserve=true; AislePhase=EAisle::Entering; AislePath.Reset(); AisleRepath=0.; break;
			}
			AisleCan=StockPackage(0,StockDisplay[0].Aim);
			if (!AisleCan.IsValid() || !Retail.TakeUnpaidCola(AislePickedReserve))
			{
				if (AisleCan.IsValid()) AisleCan->DestroyComponent();
				AisleCan.Reset(); AislePhase=EAisle::Leaving; AisleRepath=0.; break;
			}
			UpdateStockDisplay(); DrawAisleCan(); AislePhase=EAisle::Outbound; AisleRepath=0.;
			break;
		case EAisle::Outbound:
			if (!AisleAlarm && FVector2D::Distance(AisleWalker.At,DoorInside)<1.0)
			{
				AisleAlarm=true;
				if(M->Audio)
				{
					auto Source=M->Audio->Spatial(FVector(DoorInside.X,ShopFloor+1.1,DoorInside.Y));
					M->Audio->Beep(1360,.12,.27,0.f,TEXT("square"),Source);
					M->Audio->Beep(1680,.12,.25,.17f,TEXT("square"),Source);
				}
				Say(TEXT("The front-door sensor chirps. Someone is leaving with a cola."));
			}
			if (!AisleAtDoor)
			{
				if (AisleReached(DoorInside,Dt)) { AisleAtDoor=true; AislePath.Reset(); AisleRepath=0.; }
				break;
			}
			if (AisleReached(Pavement,Dt)) { AisleLost=Retail.LoseUnpaidCola(); ClearAisleVisitor(); }
			break;
		case EAisle::Question:
			{
				const FVector2D Toward=XZ(M->Player->Pos)-AisleWalker.At;
				AisleWalker.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Toward.Y,Toward.X));
				AisleWalker.Draw(M->Player,false); DrawAisleCan();
				if ((AisleDelay-=Dt)<=0.) { AislePhase=EAisle::Outbound; AisleRepath=0.; }
			}
			break;
		case EAisle::Returning:
			if (!AisleReserve && !Retail.CanReturnColaToFront()) { AisleReserve=true; AisleRepath=0.; AislePath.Reset(); }
			if (!AisleReached(AisleReserve?ReserveVisit:XZ(Marks[2].Stand),Dt)) break;
			if (!Retail.ReturnUnpaidCola(AisleReserve)) break;
			AisleCan->DestroyComponent(); AisleCan.Reset(); AisleReturned=true; UpdateStockDisplay();
			AislePhase=EAisle::Leaving; AisleRepath=0.;
			Say(TEXT("The cola is back on the display."));
			break;
		case EAisle::Leaving:
			if (AisleReached(Pavement,Dt)) ClearAisleVisitor();
			break;
		default: break;
		}
	}

	// ---- S5 Restless (s47.caliche.Restless, S47MidnightRestless.h): the floor lent to the customers who act. The waiting customer is
	// the station's Patron, moved along CustomerPath by Step; the light-fingered local is RestlessFloor.Thief. ----
	struct FRestlessFloor final : FS47RestlessHost
	{
		explicit FRestlessFloor(FState& InS) : S(InS) {}
		FState& S;
		FFigure Thief;
		TArray<FVector2D> ThiefPath;
		FVector2D PatronGoal=FVector2D(-1.,-1.);
		double ThiefRepath=0.;
		FVector2D ClerkAt() const override { return XZ(S.M->Player->Pos); }
		int32 Serial() const override { return S.ShopperSerial; }
		FVector Chest(int32 Who) const override
		{
			const FVector2D P=At(Who);
			return FVector(P.X,S.M->Player->GroundAt(P.X,P.Y,ShopFloor)+1.29,P.Y);
		}
		bool ClerkSees(const FVector2D& Where,double Reach,double MinDot) const override
		{
			const FVector Target=S47Three::ToUE(FVector(Where.X,S.M->Player->GroundAt(Where.X,Where.Y,ShopFloor)+1.29,Where.Y)), Eye=S.M->Player->EyeUE();
			const FVector Delta=Target-Eye;
			if(Delta.SizeSquared()>FMath::Square(Reach*100.) || FVector::DotProduct(Delta.GetSafeNormal(),S.M->Player->ForwardUE())<MinDot) return false;
			FHitResult Hit;
			return !S.VisibleHit(Eye,Target,Hit,true) || Hit.Distance+19.>=Delta.Size();
		}
		int32 Spawn(int32 Role,bool bExact) override
		{
			// Review 8 Dec: never the coveralls (body 0) for a new thief, and never the body at the till (1 to 7 without it).
			int32 Body=FMath::Clamp(Role,0,7);
			if(!bExact) { Body=FMath::Max(Body,1); if(Body==S.ShopperRole) Body=1+(Body+2)%7; }
			MakeFigure(S.M->Web,Thief,Body,false);
			if(!Thief.Root.IsValid() && !Thief.Static.IsValid()) { Thief.Remove(); return INDEX_NONE; }
			Thief.At=Pavement; Thief.Draw(S.M->Player,false); ThiefPath.Reset(); ThiefRepath=0.;
			return Body;
		}
		bool BodyAtTill(int32 Role) const override { return S.Visitor==EVisitor::Waiting && S.ShopperRole==Role; }
		void Remove() override { Thief.Remove(); ThiefPath.Reset(); }
		bool Present(int32 Who) const override { return Who==0 ? (S.Patron.Root.IsValid() || S.Patron.Static.IsValid()) : (Thief.Root.IsValid() || Thief.Static.IsValid()); }
		FVector2D At(int32 Who) const override { return Who==0 ? S.Patron.At : Thief.At; }
		bool WalkTo(int32 Who,const FVector2D& Goal,double Dt) override
		{
			if(Who==0)
			{
				// Step moves the patron along CustomerPath; a goal with no route is reached at once (out of the clerk's sight).
				if(S.Patron.At.Equals(Goal,.12) && S.CustomerPath.IsEmpty()) { PatronGoal=Goal; return true; }
				if(!PatronGoal.Equals(Goal,.01) || S.CustomerPath.IsEmpty())
				{
					PatronGoal=Goal;
					S.CustomerPath=S.Path(S.Patron.At,Goal);
					if(S.CustomerPath.IsEmpty()) { S.Patron.At=Goal; S.Patron.Draw(S.M->Player,false); return true; }
				}
				return false;
			}
			if(Thief.At.Equals(Goal,.09)) return true;
			if((ThiefRepath-=Dt)<=0.)
			{
				ThiefPath=S.Path(Thief.At,Goal); ThiefRepath=1.;
				if(ThiefPath.IsEmpty()) { Thief.At=Goal; Thief.Draw(S.M->Player,false); return true; }
			}
			if(!ThiefPath.IsEmpty() && FS47ThreatNavigation::SegmentClear(Thief.At,ThiefPath[0],S.Blocks(),.14))
			{
				const FVector2D Before=Thief.At;
				S.Move(Thief,ThiefPath,1.42,Dt);
				S.ChimeIfCrossed(Before,Thief.At);
			}
			else Thief.Draw(S.M->Player,false);
			return Thief.At.Equals(Goal,.09);
		}
		void Face(int32 Who,const FVector2D& Toward) override
		{
			FFigure& Fig=Who==0 ? S.Patron : Thief;
			const FVector2D D=Toward-Fig.At;
			if(D.SizeSquared()<1e-6) return;
			Fig.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
			Fig.Draw(S.M->Player,false);
		}
		FVector2D Spot(ES47RestlessSpot Which,int32 Section) const override
		{
			const int32 Sect=FMath::Clamp(Section,0,FS47MidnightShelves::SectionCount-1);
			FVector Stand, Aim;
			switch(Which)
			{
			case ES47RestlessSpot::Till: return AtTill;
			case ES47RestlessSpot::ClerkStand: return XZ(Marks[0].Stand);
			case ES47RestlessSpot::TillSide: return AtTill+FVector2D(-.85,0.);
			case ES47RestlessSpot::Pavement: return Pavement;
			case ES47RestlessSpot::DoorInside: return DoorInside;
			case ES47RestlessSpot::Section: return XZ(SectionMarks[Sect].Stand);
			case ES47RestlessSpot::Shelf: return XZ(SectionMarks[Sect].Aim);
			case ES47RestlessSpot::BehindCounter: return XZ(Marks[0].Stand);
			case ES47RestlessSpot::StaffHall: return FS47MidnightBackrooms::Anchor(TEXT("BackHall"),Stand,Aim) ? XZ(Stand) : XZ(SectionMarks[3].Stand);
			case ES47RestlessSpot::Cooler: return XZ(SectionMarks[FS47MidnightRestless::CoolerSection].Stand);
			case ES47RestlessSpot::CoolerShelf: return XZ(SectionMarks[FS47MidnightRestless::CoolerSection].Aim);
			}
			return AtTill;
		}
		bool ClearLine(const FVector& From,const FVector& To) const override
		{
			const FVector A=S47Three::ToUE(From), B=S47Three::ToUE(To);
			FHitResult Block;
			return !S.VisibleHit(A+(B-A).GetSafeNormal()*50.,B,Block,true);
		}
		int32 TakeUnit(int32 Section,int32 Pick) override
		{
			if(!S.bSectionsBuilt || !FS47MidnightShelves::Enabled() || Section<=0 || Section>=FS47MidnightShelves::SectionCount) return INDEX_NONE;
			TArray<int32> Stocked;
			const auto& Sect=FS47MidnightShelves::Sections[Section];
			for(int32 F=Sect.First;F<Sect.First+Sect.Count;++F) if(S.Shelves.Shelf(F)>0) Stocked.Add(F);
			if(Stocked.IsEmpty()) return INDEX_NONE;
			const int32 F=Stocked[FMath::Abs(Pick)%Stocked.Num()];
			if(!S.Shelves.Lift(F)) return INDEX_NONE;
			S.UpdateSectionDisplay();
			return F;
		}
		void ReturnUnit(int32 Facing) override { if(S.Shelves.Restore(Facing)) S.UpdateSectionDisplay(); }
		int32 SectionGaps(int32 Section) const override { return S.Shelves.Gaps(Section); }
		int32 FacingCents(int32 Facing) const override
		{
			return Facing>=0 && Facing<FS47MidnightShelves::FacingCount ? S47Products::Get(FS47MidnightShelves::Facings[Facing].Product).Cents : 0;
		}
		int32 FacingProduct(int32 Facing) const override
		{
			return Facing>=0 && Facing<FS47MidnightShelves::FacingCount ? int32(FS47MidnightShelves::Facings[Facing].Product) : -1;
		}
		FString ProductName(int32 Product) const override { return Product>=0 && Product<int32(ES47Product::Count) ? FString(S47Products::Get(ES47Product(Product)).Name).ToLower() : FString(TEXT("item")); }
		FString SectionName(int32 Section) const override { return SectionLabel(Section); }
		void Sound(ES47RestlessSound Which,const FVector2D& Where) override
		{
			switch(Which)
			{
			case ES47RestlessSound::DeskBell: if(!S.CounterBell()) S.Bell(); return;
			case ES47RestlessSound::DoorSensor:
				if(S.M->Audio)
				{
					auto Source=S.M->Audio->Spatial(FVector(Where.X,ShopFloor+1.1,Where.Y));
					S.M->Audio->Beep(1360,.12,.27,0.f,TEXT("square"),Source);
					S.M->Audio->Beep(1680,.12,.25,.17f,TEXT("square"),Source);
				}
				return;
			case ES47RestlessSound::Drawer: S.StoreLook.SaleSound(S.M); return;
			case ES47RestlessSound::Take:
				if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.34f,.Rate=.62f,.At=FVector(Where.X,ShopFloor+1.,Where.Y)});
				return;
			case ES47RestlessSound::Step:
				if(S.M->Audio) S.M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.08f,.Rate=1.7f,.At=FVector(Where.X,ShopFloor+.05,Where.Y)});
				return;
			}
		}
		void Say(const FString& Words) override { S.Say(Words); }
	};
	FRestlessFloor RestlessFloor{*this};
	FS47MidnightRestless Restless;
	// Calm: no hunt, lit shop, no partner on the floor (the co-op shift keeps D318's customers), and no tall clerk in the shop
	// (review 8 Dec: the echo and night-14 figure stands behind the counter, where a roaming copy would stand beside it).
	bool RestlessCalm() const { return !Threats && !CircuitOut && !Caught && !Crew.Active && !RemotePresent && !Partner.Root.IsValid() && !Partner.Static.IsValid() && !HasDouble()
		&& !Turn.Busy() && !Turn.HoldsQueue() // D320: S1, a turn at the till, the bin or the door, the skin coming off, the form in the shop
		&& !Odd.Busy(); } // S3 Odd: not with an odd visitor here
	// Review 8 Dec: work the game asked for at this moment holds the waiting clock (it neither runs nor resets): the spill and the
	// broken stock a shot left at the checkout, the delivery at west receiving and the cases it brings, the door-check shopper of
	// night 6, and a word with the clerk claiming drawer pay or with the relief at the service door.
	bool RestlessExcused() const
	{
		const FVector2D Clerk=XZ(M->Player->Pos);
		const bool bCleanup=WipedThrough<Incidents || DisposedIncidents<Incidents || Hand==EHand::Mop || Hand==EHand::IncidentSack;
		const bool bReceiving=(GroceryGateHint && !GroceryUnloaded && SupplyPickup.IsValid()) || Hand==EHand::GroceryCrate || Hand==EHand::SupplyCrate;
		const bool bDoorCheck=AislePhase!=EAisle::Before && AislePhase!=EAisle::Done;
		const bool bPayroll=bExtraPresent && !bExtraLeft && FVector2D::Distance(Clerk,ExtraClerk.At)<3.;
		const bool bRelief=ReliefCalled && !ReliefDecided && (ReliefWorker.Root.IsValid() || ReliefWorker.Static.IsValid()) && FVector2D::Distance(Clerk,XZ(ReliefMark.Stand))<3.;
		// D320: S1's empty skin in the clerk's hands (the game asks for it in the refuse container), S2's local stopped in the doorway
		// by blood, S4's car honking at the clerk in its way or a driver still on the road or getting out (not yet at the till).
		const bool bSkin=Turn.Carrying();
		const bool bDoorBlood=Gore.HoldingAtDoor();
		const bool bCars=Traffic && (Traffic->ClerkHoldsCar() || Traffic->DriverOnTheWay() || TrafficDoor.IsSet());
		return bCleanup || bReceiving || bDoorCheck || bPayroll || bRelief || bSkin || bDoorBlood || bCars;
	}
	void StepRestless(double Dt)
	{
		// With the switch at 0 nothing starts (Step treats it as a hunt: a customer already away walks back to the till).
		if(!FS47MidnightRestless::On()) { Restless.Step(RestlessFloor,Dt,Visitor==EVisitor::Waiting,false); return; }
		Restless.Step(RestlessFloor,Dt,Visitor==EVisitor::Waiting,RestlessCalm(),RestlessExcused());
	}

	void StartSupplyTruck()
	{
		const TCHAR* Model=TEXT("/Game/Free/Vehicles/pickup_c10_1966/StaticMeshes/pickup_c10_1966");
		if(auto* Mesh=Asset<UStaticMesh>(Model))
		{
			auto* Truck=Component<UStaticMeshComponent>(M->Web);
			Truck->SetStaticMesh(Mesh);
			Truck->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FVector Size=Mesh->GetBoundingBox().GetSize();
			Truck->SetWorldScale3D(FVector(480./FMath::Max(1.,Size.GetMax())));
			Truck->SetWorldRotation(FRotator(0,Size.X>Size.Y?-90.:180.,0));
			SupplyPickup=Truck;
			TruckAge=0.;
			AdvanceShiftEvents(.01);
		}
	}
	void ClearGroceryBox(int32 Row)
	{
		if (auto* Pack=GroceryContents[Row].Get()) Pack->DestroyComponent();
		if (auto* Label=GroceryLabels[Row].Get()) Label->DestroyComponent();
		if (auto* Box=GroceryBoxes[Row].Get())
		{
			LooseBoxes.Remove(TWeakObjectPtr<UStaticMeshComponent>(Box));
			Box->DestroyComponent();
		}
		GroceryContents[Row].Reset(); GroceryLabels[Row].Reset(); GroceryBoxes[Row].Reset();
	}
	void ClearGroceryBoxes()
	{
		for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row) ClearGroceryBox(Row);
	}
	FString CaseLabel(int Row,int Left,int Size) const
	{
		return Size==1 ? FString(StockProduct(Row).Name) : FString::Printf(TEXT("%s\n%d OF %d"),StockProduct(Row).Name,Left,Size);
	}
	static FVector CaseRackOffset(int Row)
	{
		// The prepaid driver's crate occupies the right end of the lower battery rack.
		return FVector(Row==2 ? -.22 : 0.,FS47MidnightBackrooms::LowerShelfOffset(),-.01);
	}
	static FVector ParkedCaseAimOffset(int Row)
	{
		// Aim at the clerk-facing (+Z) front of the parked case on the lower rack so the 0.64 m deck above does not block sight.
		return CaseRackOffset(Row)+FVector(0,.1495,.19);
	}
	FMark ParkedCase(int Row) const
	{
		auto Mark=StockBins[Row];
		Mark.Aim+=ParkedCaseAimOffset(Row);
		return Mark;
	}
	void ParkGroceryBox(int Row)
	{
		auto* Box=GroceryBoxes[Row].Get();
		Box->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Box->SetWorldTransform(GroceryHome[Row]);
		Box->SetWorldRotation(FRotator(0,-90,0));
		const FBox Bounds=Box->GetStaticMesh()->GetBoundingBox().TransformBy(Box->GetComponentTransform());
		// Lower metal rack, directly below the counted bin. The count labels on the upper rack stay accessible.
		const FVector Surface=S47Three::ToUE(StockBins[Row].Aim+CaseRackOffset(Row));
		Box->AddWorldOffset(Surface-FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z));
	}
	bool PrepareGroceryBoxes(const std::array<int,3>& Left,int Size,int Parked=0,bool AtShutter=false)
	{
		for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
		{
			if (!Left[Row]) continue;
			const FVector Base=Aim(GroceryDrops[Row])-FVector(0,GroceryGrip,0);
			const FVector SizeCm=StockProduct(Row).SizeCm;
			const bool Bulk=Size>1;
			const FVector TraySize=Bulk ? FVector(SizeCm.X*3+2,SizeCm.Y*5+2,SizeCm.Z+2) : FVector(SizeCm.Z+7,SizeCm.X+8,3.8);
			auto* Box=Prop(Bulk ? TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox01") :
				TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Crate01"),Base,TraySize);
			if (!Box) { ClearGroceryBoxes(); return false; }
			GroceryBoxes[Row]=Box; GroceryHome[Row]=Box->GetComponentTransform();
			GroceryBases[Row]=S47Three::ToUE(Base);
			auto* Pack=StockPackage(Row,Base);
			if (!Pack) { ClearGroceryBoxes(); return false; }
			// Set the printed side face up on the shallow tray. Use actual mesh bounds for its pivot.
			Pack->SetWorldRotation(FRotator(0,90,90));
			const FBox Bounds=Pack->GetStaticMesh()->GetBoundingBox().TransformBy(Pack->GetComponentTransform());
			const FVector Rest=GroceryBases[Row]+FVector(0,0,TraySize.Z-.4);
			Pack->AddWorldOffset(Rest-FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z));
			Pack->AttachToComponent(Box,FAttachmentTransformRules::KeepWorldTransform);
			GroceryContents[Row]=Pack;
			auto* Label=Component<UTextRenderComponent>(M->Web);
			Label->SetText(FText::FromString(CaseLabel(Row,Left[Row],Size)));
			Label->SetWorldSize(Bulk?2.9f:2.1f); Label->SetHorizontalAlignment(EHTA_Center); Label->SetVerticalAlignment(EVRTA_TextCenter);
			Label->SetTextRenderColor(FColor(255,242,182)); Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Label->SetWorldLocationAndRotation(S47Three::ToUE(Base+FVector(TraySize.X*.005+.003,TraySize.Z*.005,0)),FRotator::ZeroRotator);
			Label->AttachToComponent(Box,FAttachmentTransformRules::KeepWorldTransform);
			GroceryLabels[Row]=Label;
			if(Parked&(1<<Row)) ParkGroceryBox(Row);
			Box->SetVisibility(AtShutter,true);
		}
		return true;
	}
	int32 GroceryInReach() const
	{
		if (!GroceryUnloaded || Hand!=EHand::Empty || Threats) return INDEX_NONE;
		const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
		double Best=.935; int32 Found=INDEX_NONE;
		for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
		{
			const auto Parked=ParkedCase(Row);
			const auto& Mark=(ParkedCases&(1<<Row)) ? Parked : GroceryDrops[Row];
			auto* Box=GroceryBoxes[Row].Get();
			if (!CanReachBox(Box,Mark)) continue;
			const bool Loose=LooseBoxes.Contains(GroceryBoxes[Row]);
			const FVector Point=Loose ? Box->Bounds.Origin : S47Three::ToUE(Aim(Mark));
			const double Dot=FVector::DotProduct(Forward,(Point-Eye).GetSafeNormal());
			if (Dot>Best && (Loose || Dot>.965)) { Best=Dot; Found=Row; }
		}
		return Found;
	}
	int ReceivingNow(int Row) const
	{
		return FMath::Min(CaseLeft[Row],FS47MidnightRetail::BinCapacity-Retail.Backstock(Row));
	}
	void ReceiveGroceryCase(int Row)
	{
		const int Units=Retail.ReceivePurchased(Row,CaseLeft[Row]);
		if (!Units)
		{
			Say(TEXT("Bin full. Pick and shelve stock to make room; the rest stays in the case."));
			return;
		}
		CaseLeft[Row]-=Units;
		if (!CaseLeft[Row])
		{
			GroceryReceived|=1<<Row; ParkedCases&=~(1<<Row);
			ClearGroceryBox(Row);
		}
		else
		{
			ParkedCases|=1<<Row;
			ParkGroceryBox(Row);
			GroceryLabels[Row]->SetText(FText::FromString(CaseLabel(Row,CaseLeft[Row],CaseSize)));
		}
		HeldGrocery=INDEX_NONE; Hand=EHand::Empty; UpdateStockDisplay();
		Say(FString::Printf(TEXT("Received %d %s. %s"),Units,StockProduct(Row).Name,CaseLeft[Row] ?
			*FString::Printf(TEXT("%d still in the case on the lower rack."),CaseLeft[Row]) : TEXT("Case empty; invoice line complete.")));
	}
	bool UseGroceries()
	{
		if (Hand==EHand::GroceryCrate)
		{
			const int32 Bin=BinInReach();
			if (Bin==INDEX_NONE) return false;
			if (Bin!=HeldGrocery) { Say(FString::Printf(TEXT("This pack belongs in the %s bin."),StockProduct(HeldGrocery).Name)); return true; }
			ReceiveGroceryCase(Bin);
			return true;
		}
		const int32 Row=GroceryInReach();
		if (Row==INDEX_NONE) return false;
		if (ParkedCases & (1<<Row)) { ReceiveGroceryCase(Row); return true; }
		if (Retail.Backstock(Row)>=FS47MidnightRetail::BinCapacity && !LooseBoxes.Contains(GroceryBoxes[Row]))
		{
			Say(FString::Printf(TEXT("%s bin full. Stock the shop shelf first. Your paid pack stays here."),StockProduct(Row).Name));
			return true;
		}
		if (!LiftBox(GroceryBoxes[Row].Get(),EHand::GroceryCrate,{56,-16,-15},{-18,180,0})) return false;
		HeldGrocery=Row;
		Say(FString::Printf(TEXT("%s case: %d units. Carry it to its marked backroom bin."),StockProduct(Row).Name,CaseLeft[Row]));
		return true;
	}

	void AdvanceShiftEvents(double Dt)
	{
		if(ReliefCalled && (ReliefWorker.Root.IsValid() || ReliefWorker.Static.IsValid()))
		{
			if(!ReliefDecided) ReliefWorker.Draw(M->Player,false);
			else
			{
				Move(ReliefWorker,ReliefExit,1.55,Dt);
				if(ReliefExit.IsEmpty() && bReliefCopyStays)
				{
					// G-07: it stops just inside the shutter, facing into the dark workshop, and waits.
					if(!bReliefCopyInBay)
					{
						bReliefCopyInBay=true; ReliefWorker.Yaw=180.; ReliefWorker.Draw(M->Player,false);
						UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: relief copy stands in the service bay at %.2f,%.2f"),ReliefWorker.At.X,ReliefWorker.At.Y);
					}
				}
				else if(ReliefExit.IsEmpty()) ReliefWorker.Remove();
			}
		}
		if(!SupplyPickup.IsValid()) return;
		// Use the service lane north of the workshop, clear of the fuel island.
		const FVector2D Lane[]={{8001.5,2092.20},{7973.0,2092.20},{7962.55,2092.20},{7962.55,2080.25}};
		constexpr double Speed=3.2, ServiceSeconds=18.;
		double Length=0.;
		for(int32 I=1;I<UE_ARRAY_COUNT(Lane);++I) Length+=FVector2D::Distance(Lane[I-1],Lane[I]);
		const double Arrive=Length/Speed, Depart=Arrive+ServiceSeconds;
		double NextAge=TruckAge+Dt;
		const bool ReceivingOpen=(Backrooms.DoorBits()&(1<<4))!=0;
		if(GroceryCost && !GroceryUnloaded && NextAge>=Arrive && TruckAge<=Depart && !ReceivingOpen)
		{
			NextAge=FMath::Max(TruckAge,Arrive);
			if(!GroceryGateHint) { GroceryGateHint=true; Bell(); Say(TEXT("Supply truck at the west annex. Open the receiving door for your grocery order.")); }
		}
		const bool Leaving=NextAge>Depart;
		double Left=FMath::Clamp(Leaving?Length-(NextAge-Depart)*Speed:NextAge*Speed,0.,Length);
		FVector2D TruckAt=Lane[0], Direction(1.,0.);
		for(int32 I=1;I<UE_ARRAY_COUNT(Lane);++I)
		{
			const FVector2D Segment=Lane[I]-Lane[I-1];
			Direction=Segment.GetSafeNormal();
			TruckAt=Lane[I-1]+Direction*FMath::Min(Left,Segment.Size());
			if(Left<=Segment.Size() || I==UE_ARRAY_COUNT(Lane)-1)
			{
				// Back out of the receiving pocket, then drive forward along the forecourt.
				if(Leaving && I<UE_ARRAY_COUNT(Lane)-1) Direction*=-1.;
				break;
			}
			Left-=Segment.Size();
		}
		auto InWay=[&](const FVector2D& At){
			const FVector2D Delta=At-TruckAt;
			return FMath::Abs(FVector2D::DotProduct(Delta,Direction))<2.71 &&
				FMath::Abs(FVector2D::DotProduct(Delta,FVector2D(-Direction.Y,Direction.X)))<1.20;
		};
		if(InWay(XZ(M->Player->Pos)) || (Crew.Active && RemotePresent && InWay(Partner.At))) return;
		if(TruckAge<=Depart && NextAge>Depart) DeliveryBlock(false);
		if(TruckAge<Arrive && NextAge>=Arrive) DeliveryBlock(true);
		TruckAge=NextAge;
		auto* Truck=SupplyPickup.Get();
		const FVector Size=Truck->GetStaticMesh()->GetBoundingBox().GetSize();
		const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Direction.Y,Direction.X))+(Size.X>Size.Y?0.:-90.);
		Truck->SetWorldRotation(FRotator(0,Yaw,0));
		const FBox LocalBox=Truck->GetStaticMesh()->GetBoundingBox().TransformBy(FTransform(Truck->GetComponentQuat(),FVector::ZeroVector,Truck->GetComponentScale()));
		Truck->SetWorldLocation(S47Three::ToUE(TruckAt.X,M->Player->GroundAt(TruckAt.X,TruckAt.Y,5.3),TruckAt.Y)
			-FVector(LocalBox.GetCenter().X,LocalBox.GetCenter().Y,LocalBox.Min.Z));
		if(DeliveryDue && !Unloaded && TruckAge>=Arrive)
		{
			const FVector Base(DeliverySlip.Aim.X,M->Player->GroundAt(DeliverySlip.Aim.X,DeliverySlip.Aim.Z,5.3),DeliverySlip.Aim.Z);
			SupplyCrate=Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Crate01"),Base,{55,41,52});
			SupplyPaper=Prop(TEXT("/Game/RecordsRoom/SM_Rec_Papers"),Base+FVector(0,.52,0),{20,27,1.5});
			Unloaded=true;
			DeliveryBlock(TruckAge<=Depart);
			Bell(); Say(TEXT("The supply pickup drops a crate beside west receiving. The prepaid delivery slip is clipped to the lid."));
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche delivery: pickup parked, crate %d and prepaid slip %d at west receiving"),SupplyCrate.IsValid(),SupplyPaper.IsValid());
		}
		if (GroceryCost && !GroceryUnloaded && TruckAge>=Arrive && TruckAge<=Depart && ReceivingOpen)
		{
			for(int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
			{
				if (!GroceryBoxes[Row].IsValid()) continue;
				const FVector Target=Aim(GroceryDrops[Row])-FVector(0,GroceryGrip,0);
				GroceryBoxes[Row]->SetWorldLocation(GroceryBoxes[Row]->GetComponentLocation()+S47Three::ToUE(Target)-GroceryBases[Row]);
				GroceryBoxes[Row]->SetVisibility(true,true);
			}
			GroceryUnloaded=true; Bell(); Say(TEXT("Three paid grocery cases beside the west receiving ramp. Match each label to its backroom bin."));
		}
		if(TruckAge>=Depart+Arrive)
		{
			Truck->DestroyComponent();
			SupplyPickup.Reset();
			if (GroceryCost && !GroceryUnloaded) StartSupplyTruck();
		}
	}
	void RemovePlate()
	{
		if (PlateType.IsValid()) PlateType->DestroyComponent();
		if (PlatePanel.IsValid()) PlatePanel->DestroyComponent();
	}
	void MountPlate()
	{
		if (!Car.IsValid()) return;
		const FVector Center = Aim(PlateMark());
		PlatePanel = Prop(TEXT("/Engine/BasicShapes/Cube"), {Center.X,Center.Y-.078,Center.Z}, {32,1.2,15.6}, TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
		if (!PlatePanel.IsValid()) return;
		PlatePanel->AttachToComponent(Car.Get(), FAttachmentTransformRules::KeepWorldTransform);
		PlateType = Component<UTextRenderComponent>(M->Web);
		PlateType->SetText(FText::FromString(VehiclePlate));
		PlateType->SetWorldSize(6.2f);
		PlateType->SetTextRenderColor(FColor(26,22,18));
		PlateType->SetHorizontalAlignment(EHTA_Center);
		PlateType->SetVerticalAlignment(EVRTA_TextCenter);
		PlateType->SetCastShadow(false);
		PlateType->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PlateType->SetWorldLocationAndRotation(S47Three::ToUE(Center.X,Center.Y,Center.Z-.009), FRotator(0,-90,0));
		PlateType->AttachToComponent(Car.Get(), FAttachmentTransformRules::KeepWorldTransform);
	}
	void DrivePump(double Dt)
	{
		StepHorn(Dt); // CALICHE-SOUNDS-20261208
		if(Pump==EPump::Filling)
		{
			Fuel=FMath::Min(double(Gallons),Fuel+Dt*1.8);
			if(Fuel>=Gallons) { Pump=EPump::Paid; NozzleClick(); Say(TEXT("The nozzle clicked off. Return it and tear off the driver's ticket.")); }
			return;
		}
		if(Pump!=EPump::Arriving && Pump!=EPump::Leaving) return;
		const double Target=Pump==EPump::Arriving?ParkZ:ExitZ;
		const double Next=FMath::Min(Target,CarZ+3.35*Dt);
		const FVector2D P=XZ(M->Player->Pos);
		if(FMath::Abs(P.X-CarX())<1.26 && P.Y>=CarZ-2.8 && P.Y<Next+2.9) return;
		if(Traffic && Traffic->InLane(CarX(),CarZ-2.8,Next+2.9)) return; // S4 TRAFFIC (review 8 Dec): a customer's car crossing the lane
		// CALICHE-SOUNDS-20261208: each axle over the driveway hose rings the bell; the car's sound goes with it
		const int32 AxlesBefore=AxlesOverHose(CarZ,ParkZ);
		CarZ=Next;
		if(Car.IsValid()) Car->SetWorldLocation(S47Three::ToUE(CarX(),M->Player->GroundAt(CarX(),CarZ,4.7),CarZ));
		if(Pump==EPump::Arriving && FS47MidnightStation::SoundsOn()) for(int32 K=AxlesBefore;K<AxlesOverHose(CarZ,ParkZ);++K) HoseBell();
		MoveCarSound();
		if(CarZ<Target) return;
		if(Pump==EPump::Arriving)
		{
			Pump=EPump::Parked; CarBlock(true); MountPlate();
			if(!(HoseRung && FS47MidnightStation::SoundsOn())) Bell();
			Say(FString::Printf(TEXT("The driver rolls down the window. Pump %d, %d gallons of regular."),Number,Gallons));
		}
		else
		{
			Pump=EPump::Gone; RemovePlate();
			if(M->Audio) M->Audio->Stop(CarDriveKey,1.4f); // PLAY-1208: the drive fades down the road, not the whole sample from the pump
			if(Car.IsValid()) Car->DestroyComponent();
		}
	}
	enum class EBrace { None, Loose, Carried, Fitting, Fastened, Spent };
	EBrace Brace=EBrace::None;
	TWeakObjectPtr<UStaticMeshComponent> SpareSlat, SlatRack[2];
	void StockDoorSlats()
	{
		for(int32 D=0;D<2;++D)
		{
			if(SlatRack[D].IsValid()) continue;
			const auto& Socket=Marks[D==0 ? 6 : 7];
			const FVector Stow(Socket.Aim.X-.25,Socket.Stand.Y+.55,Socket.Aim.Z+.70);
			SlatRack[D]=Prop(TEXT("/Engine/BasicShapes/Cube"),Stow,{9.,98.,5.},TEXT("/Game/AldereteV2/Materials/M_Alderete_PlankClean"));
			if(auto* Slat=SlatRack[D].Get()) { Slat->SetWorldRotation(FRotator(0,0,79)); Slat->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		}
	}
	int32 BraceDoor=INDEX_NONE, FittedBraces=0, BraceBlows=0, SplinteredBraces=0;
	double FitTime=0.;
	FVector2D FitStart=FVector2D::ZeroVector;
	FMark SlatMark() const
	{
		const auto& Socket=Marks[BraceDoor==0 ? 6 : 7];
		FMark Mark=Socket;
		Mark.Aim=Socket.Stand+FVector(-.20,0.,.47);
		Mark.Aim.Y=M->Player->GroundAt(Mark.Aim.X,Mark.Aim.Z,Socket.Stand.Y)+.065;
		return Mark;
	}
	void DropSlat(int32 Door)
	{
		BraceDoor=Door; Brace=EBrace::Loose; FitTime=0.; BraceBlows=0;
		const auto At=SlatMark().Aim;
		if(!SpareSlat.IsValid()) { SpareSlat=SlatRack[Door]; SlatRack[Door].Reset(); }
		if(auto* Slat=SpareSlat.Get())
		{
			Slat->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Slat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Slat->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(0,-12,0)); Slat->SetCastShadow(true);
		}
		else Brace=EBrace::Spent;
	}
	void BraceDoorOpen(bool Open)
	{
		if(BraceDoor==0) Front(Open); else S47GasBayDoor::SetOpen(Open,false);
		HuntPath.Reset(); Repath=0.; DoorUnderPressure=INDEX_NONE; DoorRest=1.;
	}
	bool AtBraceSocket() const { return BraceDoor!=INDEX_NONE && Faces(Marks[BraceDoor==0 ? 6 : 7]); }
	bool DoorwayOccupied() const
	{
		const auto Mid=XZ(Marks[BraceDoor==0 ? 6 : 7].Aim);
		const auto BlocksOpening=[Mid](const FVector2D& P){return FMath::Abs(P.X-Mid.X)<.55 && FMath::Abs(P.Y-Mid.Y)<.75;};
		return BlocksOpening(XZ(M->Player->Pos)) || BlocksOpening(Alien.At) || (Duo && BlocksOpening(Leaper.At));
	}
	FString BracePrompt() const
	{
		if(!Threats) return {};
		switch(Brace)
		{
		case EBrace::Loose:
			if(Faces(SlatMark())) return Hand==EHand::Empty ? TEXT("Pick up fallen packing slat") : TEXT("Free a hand to lift the packing slat");
			break;
		case EBrace::Carried:
			if(AtBraceSocket()) return DoorwayOccupied() ? TEXT("Wait for the doorway to clear") : TEXT("Hold use to fit the packing slat");
			break;
		case EBrace::Fitting:
			if(AtBraceSocket()) return FString::Printf(TEXT("Fitting brace   %d%%"),FMath::RoundToInt32(100.*FitTime/2.4));
			break;
		case EBrace::Fastened:
			if(AtBraceSocket()) return TEXT("Lift temporary brace and open exit");
			break;
		default: break;
		}
		return {};
	}
	bool UseBrace()
	{
		if(BracePrompt().IsEmpty()) return false;
		if(Brace==EBrace::Loose && Hand==EHand::Empty)
		{
			if(auto* Camera=M->Player->FindComponentByClass<UCameraComponent>(); Camera && SpareSlat.IsValid())
			{
				Carry(EHand::BraceSlat); Brace=EBrace::Carried;
				SpareSlat->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
				SpareSlat->SetRelativeLocationAndRotation(FVector(58,28,-27),FRotator(8,38,4)); SpareSlat->SetCastShadow(false);
				Say(TEXT("Packing slat in hand. Hold use at the damaged bracket to brace the opening."));
			}
		}
		else if(Brace==EBrace::Carried && !DoorwayOccupied())
		{
			Brace=EBrace::Fitting; FitTime=0.; FitStart=XZ(M->Player->Pos);
		}
		else if(Brace==EBrace::Fastened)
		{
			BraceDoorOpen(true); DropSlat(BraceDoor); Say(TEXT("The slat is loose on the floor. The exit is clear."));
		}
		return true;
	}
	void StepBrace(double Dt)
	{
		if(Brace!=EBrace::Fitting) return;
		const auto* PC=M->Web->GetWorld()->GetFirstPlayerController();
		const bool Held=PC && (S47Keys::Down(PC,TEXT("use")) || PC->IsInputKeyDown(EKeys::LeftMouseButton));
		if(!Held || !AtBraceSocket() || FVector2D::Distance(FitStart,XZ(M->Player->Pos))>.18 || DoorwayOccupied())
		{
			Brace=EBrace::Carried; FitTime=0.; Say(TEXT("Fitting stopped. The slat is still in your hand.")); return;
		}
		if((FitTime+=Dt)<2.4) return;
		Brace=EBrace::Fastened; Hand=EHand::Empty; ++FittedBraces; BraceBlows=0;
		SpareSlat->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		SpareSlat->SetWorldLocationAndRotation(S47Three::ToUE(Marks[BraceDoor==0 ? 6 : 7].Aim),FRotator(0,0,8)); SpareSlat->SetCastShadow(true);
		BraceDoorOpen(false);
		Say(TEXT("The packing slat holds the door shut. You can lift it again to get out."));
	}
	bool HitBrace()
	{
		if(Brace!=EBrace::Fastened || DoorUnderPressure!=BraceDoor) return false;
		const int32 Limit=FS47MidnightStation::BraceBlowLimit(FS47MidnightStation::UpgradesOn() && (ShopUpgradesMask & 2)!=0);
		if(++BraceBlows<Limit) Say(BraceBlows==1 ? TEXT("The temporary brace cracks under the blow.") : TEXT("The reinforced door wedge shudders under the blow."));
		else
		{
			Brace=EBrace::Spent; ++SplinteredBraces; if(SpareSlat.IsValid()) SpareSlat->DestroyComponent();
			BraceDoorOpen(true); Say(TEXT("The packing slat snaps. The opening is clear again."));
		}
		return true;
	}
	void ClearBrace()
	{
		if(SpareSlat.IsValid()) SpareSlat->DestroyComponent();
		for(auto& Stored:SlatRack) if(Stored.IsValid()) Stored->DestroyComponent();
		if(Hand==EHand::BraceSlat) Hand=EHand::Empty;
		Brace=EBrace::None;
	}
	FS47MidnightCrew Crew;
	bool RemotePresent=false, RemoteUse=false, ChasingGuest=false, MirroredGuest=false;
	double RemoteEye=1.62, RemoteYaw=0., RemotePitch=0., RemoteUpdate=0., RemotePace=0.;
	FVector2D AssistFrom=FVector2D::ZeroVector;
	TOptional<double> NormalMoveScale;

	void ApplyClerkCondition(int32 Local)
	{
		const auto Condition=Crew.Clerk[Local].Condition;
		auto* P=M->Player.Get();
		if(Crew.Active && Condition!=ES47ClerkCondition::Working)
		{
			if(!NormalMoveScale) NormalMoveScale=P->MoveScale;
			P->MoveScale=Condition==ES47ClerkCondition::Down && Crew.Helping!=Local ? .20 : 0.;
			P->SetCrouch(true);
		}
		else if(NormalMoveScale)
		{
			P->MoveScale=NormalMoveScale.GetValue(); NormalMoveScale.Reset(); P->SetCrouch(false);
		}
		Partner.Prone=Crew.Active && Crew.Clerk[1-Local].Condition!=ES47ClerkCondition::Working;
	}
	FVector CrewEye(int32 Who) const
	{
		if(!Who) return M->Player->EyeUE();
		const double Floor=M->Player->GroundAt(Partner.At.X,Partner.At.Y,ShopFloor);
		return S47Three::ToUE(Partner.At.X,Floor+RemoteEye,Partner.At.Y);
	}
	FVector2D CrewPosition(int32 Who) const { return Who ? Partner.At : XZ(M->Player->Pos); }
	bool InHelpingReach(int32 Who) const
	{
		const int32 Other=1-Who;
		if(!Crew.Active || Crew.Clerk[Who].Condition!=ES47ClerkCondition::Working || Crew.Clerk[Other].Condition!=ES47ClerkCondition::Down) return false;
		if(!RemotePresent || FPlatformTime::Seconds()-RemoteUpdate>.65) return false;
		const auto Target=CrewPosition(Other);
		const double Floor=M->Player->GroundAt(Target.X,Target.Y,ShopFloor);
		const FVector Eye=CrewEye(Who), At=S47Three::ToUE(Target.X,Floor+.63,Target.Y);
		const double C=FMath::Cos(RemotePitch);
		const FVector Forward=Who ? FVector(-FMath::Sin(RemoteYaw)*C,-FMath::Cos(RemoteYaw)*C,FMath::Sin(RemotePitch)) : M->Player->ForwardUE();
		FHitResult Hit;
		return FVector2D::Distance(CrewPosition(Who),Target)<=1.8 && FVector::DotProduct((At-Eye).GetSafeNormal(),Forward)>.62
			&& (!VisibleHit(Eye,At,Hit,true) || Hit.Distance+15.>=FVector::Distance(Eye,At));
	}
	void StepSharedRescue(double Dt)
	{
		const int32 Down=Crew.Downed();
		bool Assisting=false;
		if(Down!=INDEX_NONE)
		{
			const int32 Who=1-Down;
			const auto* PC=M->Web->GetWorld()->GetFirstPlayerController();
			const bool Held=Who ? RemoteUse : !M->UI->Modal() && PC && S47Keys::Down(PC,TEXT("use"));
			Assisting=Held && InHelpingReach(Who);
			if(Assisting && Crew.Helping==INDEX_NONE) AssistFrom=CrewPosition(Who);
			if(Assisting && FVector2D::Distance(AssistFrom,CrewPosition(Who))>.18) Assisting=false;
		}
		Crew.Step(Dt,Assisting);
		// G-06: the team hunt's own recovery stops at tonight's limit too (100 with the switch off or after the dressing).
		Crew.Clerk[0].Health=FMath::Min(Crew.Clerk[0].Health,HealthCap);
		ClerkHealth=Crew.Clerk[0].Health; LowestHealth=FMath::Min(LowestHealth,ClerkHealth); ApplyClerkCondition(0);
		if(Crew.BothUnable())
		{
			Crew.Close(TEXT("no clerk standing")); Caught=true; Threats=0; ApplyClerkCondition(0); Alien.Remove();
			TakeFxPlay(S47MidnightTakeFx::EKind::Taken,XZ(M->Player->Pos),0); // TAKE-FX
		}
	}
	bool SeesClerk(int32 Which,const FVector& From) const
	{
		if(Crew.Active && Crew.Clerk[Which].Condition!=ES47ClerkCondition::Working) return false;
		if(Which ? (!RemotePresent || FPlatformTime::Seconds()-RemoteUpdate>.7) : InVent) return false;
		if(!Which && StaffRoom.InLocker()) return false; // STAFF ROOM: shut in the end locker
		const auto To=CrewPosition(Which)-Alien.At;
		const double Radians=FMath::DegreesToRadians(Alien.Yaw);
		const bool Facing=FVector2D::DotProduct(To.GetSafeNormal(),{FMath::Cos(Radians),FMath::Sin(Radians)})>-.2;
		const bool Low=Which ? RemoteEye<1.31 : M->Player->CrouchK>.5;
		FHitResult Hit;
		// s47.caliche.HideRooms: a shut back door hides the clerk. The modelled door leaves carry no collision and the cube leaf under
		// them is hidden in game, which VisibleHit skips, so without this the hunter saw through a shut washroom door (d318 hide routes).
		// Only with the round on: at 0 the sight stays exactly as it was.
		// every mode, not only hide rooms: with the modelled doors (s47.look.GasModels x .Doors) the traceable cube leaf is hidden in game
		// and the modelled leaf has no collision, so a shut back door stopped blocking sight; the geometric test restores what the cubes did
		if(Backrooms.ShutDoorBetween(Alien.At,CrewPosition(Which))) return false;
		return To.Size()<(Low?9.:16.) && (Facing || To.Size()<2.8) && !VisibleHit(From,CrewEye(Which),Hit,true);
	}
	bool Shut(int32 Which) const
	{
		return Which==0?!AS47Props::IsDoorOpen(TEXT("gasDoor")):!S47GasBayDoor::IsOpen();
	}
	bool CheckDoors(double Dt)
	{
		DoorRest=FMath::Max(0.,DoorRest-Dt);
		if(DoorUnderPressure==INDEX_NONE && DoorRest<=0)
		{
			for(int32 Door=0;Door<2;++Door)
			{
				if(!Shut(Door)) continue;
				const FVector2D Outside=Door==0?DoorOutside:BayOutside;
				if(FVector2D::Distance(Alien.At,Outside)>1.45) continue;
				DoorUnderPressure=Door; Knocks=0; NextKnock=0;
				break;
			}
		}
		if(DoorUnderPressure==INDEX_NONE) return false;
		const bool FrontDoor=DoorUnderPressure==0;
		if(Shut(DoorUnderPressure))
		{
			Alien.Yaw=180.; Alien.Draw(M->Player,false);
			if((NextKnock-=Dt)>0) return true;
			++Knocks; NextKnock=1.85;
			UE_LOG(LogS47MidnightStation, Display, TEXT("Caliche shift: %s struck at %s (%d); %d admitted"), FrontDoor?TEXT("bar"):TEXT("rail"), FrontDoor?TEXT("shop door"):TEXT("service bay"),Knocks,Threats);
			const FVector At=Aim(Marks[FrontDoor?6:7]);
			if(M->Audio) M->Audio->Play(TEXT("door_metal"),.62f,S47Three::ToUE(At),float(.61+.08*Knocks));
			if(HitBrace()) return true;
			if(Knocks==1) Say(FrontDoor?TEXT("Two blows against the front door. The bar lifts, then catches."):TEXT("A blow outside the bay. The shutter bows against its rails."));
			if(Knocks==2 && Threats>=2 && BrokenDoor==INDEX_NONE)
				Say(FrontDoor?TEXT("The front brackets are tearing loose. Get away from the glass."):TEXT("A shutter rail twists. Get behind the parts cabinets."));
			if(Knocks<3) return true;
			if(Threats>=2 && BrokenDoor==INDEX_NONE)
			{
				BrokenDoor=DoorUnderPressure;
				DropSlat(BrokenDoor);
				if(FrontDoor)
				{
					Front(true);
					if(auto* C=Bar.Get())
					{
						C->SetWorldLocationAndRotation(S47Three::ToUE(7983.47,ShopFloor+.05,2067.2),FRotator(0,25,0));
						C->SetVisibility(true);
					}
				}
				else S47GasBayDoor::SetOpen(true,false);
				Say(FrontDoor?TEXT("The bar hits the step. The front door swings open. A packing slat lies inside."):TEXT("The shutter lifts clear of its bent rail. A packing slat is loose inside."));
				Search=FrontDoor?AtTill:BayInside;
				AtDoor=FrontDoor?1:3;
			}
			else
			{
				Say(FrontDoor?TEXT("The front bar holds. Footsteps head along the wall."):TEXT("The shutter holds. Footsteps move round the corner."));
				Search=FrontDoor?BayOutside:DoorOutside;
				AtDoor=FrontDoor?4:0;
			}
		}
		DoorUnderPressure=INDEX_NONE; DoorRest=6.; Repath=0; HuntPath.Reset();
		return false;
	}
	// s47.caliche.HideRooms (8 Dec, S47MidnightHide.h): the hunter's round of the hiding rooms and the back doors on its way.
	// HideQueue holds back-room doors to work, the first is the current one. With the switch off (or in a shared shift) the
	// queue stays empty and none of this runs: closed back doors stop the hunter as in d316.
	enum class EHide : uint8 { Walk, Knock, Look, Listen };
	TArray<int32> HideQueue;
	EHide HidePhase=EHide::Walk;
	bool HideFromOut=true, HideSeenGoIn=false, HideReachLogged=false;
	int32 HideKnocks=0;
	// The back door OpenTheWay put first in the queue (a door in the way of the current goal), INDEX_NONE when the head is a room check.
	int32 HideWayDoor=INDEX_NONE;
	int32 HideChecks[FS47MidnightBackrooms::DoorCount]={};
	// Tonight's tally, read by the routes: knocks heard, latches that held and gave, rooms where it found the clerk.
	int32 HideKnocksHeard=0, HideHeld=0, HideBroken=0, HideFound=0, HideOpened=0;
	double HideClock=0., HideWayRest=0., HideNow=0., ClerkPace=0., LastSightAt=-100.;
	FVector2D LastSightPos=FVector2D::ZeroVector;
#if !UE_BUILD_SHIPPING
	TOptional<double> HideTryRollForTest, HideBreakRollForTest;
#endif
	// Not in a shared shift on either machine (a partner figure is drawn on both): the latch and the round are not sent over the link.
	bool HideActive() const { return FS47MidnightHide::On() && !Crew.Active && !RemotePresent && !Partner.Root.IsValid() && !Partner.Static.IsValid(); }
	double HideRoll(bool bBreak) const
	{
#if !UE_BUILD_SHIPPING
		const TOptional<double>& Forced=bBreak ? HideBreakRollForTest : HideTryRollForTest;
		if(Forced.IsSet()) return Forced.GetValue();
#endif
		return FMath::FRand();
	}
	static bool InsideBuilding(const FVector2D& P) { return P.X>7965.6 && P.X<7983.3 && P.Y>2065.97 && P.Y<2088.03; }
	void ClearHide(bool bTally)
	{
		HideQueue.Reset(); HidePhase=EHide::Walk; HideFromOut=true; HideSeenGoIn=false;
		HideKnocks=0; HideClock=0.; HideWayRest=0.; LastSightAt=-100.; HideWayDoor=INDEX_NONE;
		for(int32& Checks:HideChecks) Checks=0;
		if(bTally) { HideNow=0.; HideKnocksHeard=HideHeld=HideBroken=HideFound=HideOpened=0; }
	}
	void EndHide()
	{
		if(!HideQueue.IsEmpty()) HideQueue.RemoveAt(0);
		HideWayDoor=INDEX_NONE;
		HidePhase=EHide::Walk; HideFromOut=true; HideKnocks=0; HideClock=0.; HideWayRest=0.;
		HuntPath.Reset(); Repath=0.;
	}
	FVector2D HideGoal() const
	{
		FVector2D Out, In;
		FS47MidnightBackrooms::HunterStands(HideQueue.IsEmpty() ? INDEX_NONE : HideQueue[0],Out,In);
		return (HideFromOut!=(HidePhase==EHide::Look)) ? Out : In;
	}
	// After the till the two washrooms, after the stockroom the janitor closet; each at most MaxChecksPerRoom times a hunt.
	bool QueueRoomsAfter(const FVector2D& Reached)
	{
		TArray<int32> Rooms;
		if(Reached.Equals(AtTill,.01)) Rooms={0,1};
		else if(Reached.Equals(FVector2D(7971.40,2075.81),.01)) Rooms={6};
		for(int32 Door:Rooms) if(HideChecks[Door]<FS47MidnightHide::MaxChecksPerRoom && !HideQueue.Contains(Door)) HideQueue.Add(Door);
		if(HideQueue.IsEmpty()) return false;
		HidePhase=EHide::Walk; HideFromOut=true;
		return true;
	}
	// The way to Goal is shut: take the nearest shut back door whose stand on this side can be reached, and put it first.
	// Only from inside the building, and never the receiving door: the front bar and the bay shutter stay the only ways in
	// (the brace keeps its worth), the building is not left open to the yard after the hunt, and an opened receiving door
	// would let a waiting supply truck unload (review 8 Dec).
	// 1: a door is now first in the queue; 0: looked and found none, or outside the building; -1: resting.
	int32 OpenTheWay(const FVector2D& Goal)
	{
		if(HideWayRest>0.) return -1;
		// Outside, a room it queued inside is out of reach by the back: it is dropped and the patrol (and the front door) takes over.
		if(!InsideBuilding(Alien.At)) return 0;
		HideWayRest=FS47MidnightHide::WayRest;
		TArray<int32> Shut;
		for(int32 Door=0;Door<FS47MidnightBackrooms::DoorCount;++Door)
			if(Door!=4 && !Backrooms.IsOpen(Door) && Door!=HideWayDoor) Shut.Add(Door);
		Shut.Sort([&Goal](int32 A,int32 B){
			return FVector2D::DistSquared(FS47MidnightBackrooms::DoorCentre(A),Goal)<FVector2D::DistSquared(FS47MidnightBackrooms::DoorCentre(B),Goal);
		});
		for(int32 I=0;I<FMath::Min(3,Shut.Num());++I)
		{
			const int32 Door=Shut[I];
			FVector2D Out, In;
			FS47MidnightBackrooms::HunterStands(Door,Out,In);
			for(const bool bOut:{true,false})
			{
				const FVector2D Stand=bOut ? Out : In;
				TArray<FVector2D> Route=FVector2D::Distance(Alien.At,Stand)<.40 ? TArray<FVector2D>{Stand} : Path(Alien.At,Stand);
				if(Route.IsEmpty()) continue;
				// A room already queued for a later check moves to the front (the trail leads into it).
				HideQueue.Remove(Door); HideQueue.Insert(Door,0); HideWayDoor=Door; HidePhase=EHide::Walk; HideFromOut=bOut; HideKnocks=0; HideClock=0.;
				HuntPath=MoveTemp(Route);
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide way through %s from the %s side"),*FS47MidnightBackrooms::DoorName(Door),bOut?TEXT("near"):TEXT("far"));
				return 1;
			}
		}
		return 0;
	}
	// Once a session: can the hunter reach each door's stands with every back door open (the walk blocks of town.json and the shell)?
	void LogHideReach()
	{
		if(HideReachLogged) return;
		HideReachLogged=true;
		TArray<FS47Rect> Open=Blocks();
		Open.RemoveAll([](const FS47Rect& R){ return R.Id.StartsWith(TEXT("midnight:backrooms:door")); });
		for(int32 Door=0;Door<FS47MidnightBackrooms::DoorCount;++Door)
		{
			FVector2D Out, In;
			FS47MidnightBackrooms::HunterStands(Door,Out,In);
			const auto Reach=[&](const FVector2D& From,const FVector2D& To){
				return !FS47ThreatNavigation::FindPath(From,To,HuntSeeds(),Open,.14,[](const FVector2D&,const FVector2D&){return true;}).IsEmpty();
			};
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide reach %s: till to near side %d, near to far side %d"),
				*FS47MidnightBackrooms::DoorName(Door),Reach(AtTill,Out),Reach(Out,In));
		}
	}
	bool StepHideRooms(double Dt)
	{
		HideNow+=Dt; HideWayRest=FMath::Max(0.,HideWayRest-Dt);
		if(HideQueue.IsEmpty()) return false;
		const int32 Door=HideQueue[0];
		FVector2D Out, In;
		FS47MidnightBackrooms::HunterStands(Door,Out,In);
		const FVector2D Stand=HideFromOut ? Out : In, Far=HideFromOut ? In : Out, Centre=FS47MidnightBackrooms::DoorCentre(Door);
		const FVector2D Clerk=XZ(M->Player->Pos);
		const bool Room=FS47MidnightHide::IsHideRoom(Door);
		const bool Inside=Room && FS47MidnightBackrooms::HideRoomAt(Clerk)==Door;
		const bool Quiet=M->Player->CrouchK>.5 && ClerkPace<FS47MidnightHide::StillPace;
		const FString Name=FS47MidnightBackrooms::DoorName(Door);
		const auto Face=[this,&Centre]()
		{
			const FVector2D To=Centre-Alien.At;
			Alien.Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)); Alien.Draw(M->Player,false);
		};
		const auto Found=[&](const TCHAR* How)
		{
			HasLast=true; LastSeen=Clerk; Lost=0.; ++HideFound;
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide found in %s (%s)"),*Name,How);
			TakeFxPlay(S47MidnightTakeFx::EKind::Grab,Clerk,0,Door); // TAKE-FX: found, the light comes through the door behind it
		};
		switch(HidePhase)
		{
		case EHide::Walk:
		{
			// A clerk on the trail comes first: a room check waits until the trail is cold, and a door in the way waits while the
			// clerk is in plain sight (review 8 Dec).
			if(HasLast && (Door!=HideWayDoor || HideNow-LastSightAt<.5)) return false;
			if(FVector2D::Distance(Alien.At,Stand)>.40) return false;
			HuntPath.Reset(); Repath=0.;
			const bool LookIn=Room && HideFromOut;
			if(Backrooms.IsOpen(Door))
			{
				if(LookIn) { HidePhase=EHide::Look; return false; }
				EndHide(); return false;
			}
			Face();
			HideSeenGoIn=Inside && HideNow-LastSightAt<FS47MidnightHide::SeenMemory && FVector2D::Distance(LastSightPos,Centre)<FS47MidnightHide::SeenNear;
			++HideChecks[Door];
			const double Chance=LookIn ? FS47MidnightHide::TryChance(Inside,Quiet,HideSeenGoIn) : 1.;
			const bool Try=HideRoll(false)<Chance;
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide door %s inside=%d quiet=%d seen=%d chance=%.2f try=%d latched=%d"),
				*Name,Inside,Quiet,HideSeenGoIn,Chance,Try,Backrooms.Latched(Door,Clerk));
			if(!Try)
			{
				if(Inside) { Say(TEXT("Footsteps stop outside the door. A long breath. Then they move on.")); TakeFxPlay(S47MidnightTakeFx::EKind::Near,Clerk,0,Door); } // TAKE-FX: near
				HidePhase=EHide::Listen; HideClock=FS47MidnightHide::ListenSeconds; return true;
			}
			if(Backrooms.Latched(Door,Clerk)) { HidePhase=EHide::Knock; HideKnocks=0; HideClock=0.; return true; }
			if(!Backrooms.SetDoor(Door,true,Clerk,TOptional<FVector2D>()))
			{
				// Someone stands in its swing: the clerk is right behind it.
				if(FVector2D::Distance(Clerk,Centre)<1.6) Found(TEXT("held the door"));
				EndHide(); return false;
			}
			++HideOpened; HideDoorOpenSound(Door);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide opened %s"),*Name);
			if(Inside) Say(TEXT("The handle turns. The door opens."));
			if(LookIn) HidePhase=EHide::Look; else EndHide();
			return false;
		}
		case EHide::Look:
			// It walks in to the far stand. A clerk in the room is found there, or as soon as it has sight.
			if(!Inside) { if(FVector2D::Distance(Alien.At,Far)<=.40 || !Backrooms.IsOpen(Door)) EndHide(); return false; }
			if(FVector2D::Distance(Alien.At,Far)>.40 && !HasLast) return false;
			Found(HasLast ? TEXT("seen from the doorway") : TEXT("walked in"));
			Say(TEXT("It steps into the room and turns to you."));
			EndHide(); return false;
		case EHide::Listen:
			Face();
			if((HideClock-=Dt)>0.) return true;
			EndHide(); return false;
		case EHide::Knock:
		{
			Face();
			if(!Backrooms.Latched(Door,Clerk))
			{
				// The clerk lifted the latch with it at the door: it does not walk away, it comes in (review 8 Dec).
				const bool Opened=Backrooms.IsOpen(Door) || Backrooms.SetDoor(Door,true,Clerk,TOptional<FVector2D>());
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide latch lifted at %s after %d knocks, open %d"),*Name,HideKnocks,Opened);
				if(Opened) { HideDoorOpenSound(Door); HidePhase=EHide::Look; return false; }
				EndHide(); return false;
			}
			if((HideClock-=Dt)>0.) return true;
			++HideKnocks; ++HideKnocksHeard; HideClock=FS47MidnightHide::KnockGap;
			HideKnockSound(Door,HideKnocks);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide knock %d at %s quiet=%d"),HideKnocks,*Name,Quiet);
			if(HideKnocks==1) Say(TEXT("Knuckles on the washroom door. The latch rattles in its keeper."));
			else if(HideKnocks==FS47MidnightHide::KnocksBeforeBreak) Say(TEXT("A weight leans on the door. The latch screws creak."));
			if(HideRoll(true)<FS47MidnightHide::BreakChance(HideKnocks,Inside,Quiet,HideSeenGoIn))
			{
				++HideBroken;
				const bool Opened=Backrooms.BreakLatch(Door,Clerk);
				if(Opened) HideDoorOpenSound(Door);
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide latch broke at %s on knock %d, opened %d"),*Name,HideKnocks,Opened);
				Say(Opened ? TEXT("The latch tears out of the frame. The door bangs open.") : TEXT("The latch tears out of the frame. The door shudders against you."));
				if(Inside) Found(TEXT("forced the latch"));
				TrackerRecovery=FMath::Max(TrackerRecovery,FS47MidnightHide::BreakStun);
				EndHide(); return true;
			}
			if(FS47MidnightHide::GivesUp(HideKnocks))
			{
				++HideHeld;
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide latch held at %s after %d knocks"),*Name,HideKnocks);
				Say(TEXT("The knocking stops. Footsteps move away from the door."));
				if(Inside) TakeFxPlay(S47MidnightTakeFx::EKind::Near,Clerk,0,Door); // TAKE-FX: the latch held
				EndHide(); return false;
			}
			return true;
		}
		}
		return false;
	}
	// ONE-STATION-20261208 (FS47MidnightStation::Dress): exactly what Dress built, taken down; the rest of TearDown is the night's
	void UndressOnly()
	{
		if(!bDressOnly) return;
		if(IsValid(M) && M->Web)
		{
			SetPartsCabinets(false);
			M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& B){return B.Id==TEXT("midnight:shop-air-intake");});
			ClearYardBin();
		}
		for(auto C:Duct) if(C.IsValid()) C->DestroyComponent();
		Duct.Reset();
		for(auto Part:TillFixtures) if(Part.IsValid()) Part->DestroyComponent();
		for(auto Part:ReaderParts) if(Part.IsValid()) Part->DestroyComponent();
		for(auto Part:StockFixtures) if(Part.IsValid()) Part->DestroyComponent();
		TillFixtures.Reset(); ReaderParts.Reset(); StockFixtures.Reset();
		for(auto& Row:ReserveUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
		for(auto& Row:ShelfUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
		for(auto C:{ReaderBase,Terminal,BreakerBox,Sidearm,SidearmTray,SidearmTrayLift,ShopLiner}) if(C.IsValid()) C->DestroyComponent();
		if(Stain.IsValid()) Stain->DestroyComponent();
		for(auto Part:BoardParts) if(Part.IsValid()) Part->DestroyComponent();
		BoardParts.Reset();
		for(auto Part:WheelParts) if(Part.IsValid()) Part->DestroyComponent();
		WheelParts.Reset();
		if(WheelDisplay.IsValid()) { WheelDisplay->SetSlateWidget(nullptr); WheelDisplay->DestroyComponent(); }
		WheelArtwork.Reset();
		for(auto& Token:TokensInShop) { if(Token.IsValid()) Token->DestroyComponent(); Token.Reset(); }
		for(const auto& Part:MopParts) if(Part.IsValid()) Part->DestroyComponent();
		MopParts.Reset();
		if(Mop.IsValid()) Mop->DestroyComponent();
		S47CalicheLift::SetGoodsCovered(false); // (the baked goods back where nothing draws the shelves)
		bDressOnly=false;
	}
	void TearDown()
	{
		if(!On) return;
		Turn.Clear(); // S1 TrueForm
		Glimpse.Clear(); // S6 Glimpses
		Odd.Clear(); // S3 Odd
		TakeFx.Stop(); // TAKE-FX: before the rooms, so their lamps, glass and heads are given back while they stand
		TakeFreeze(false);
		StaffRoom.Stop(); // STAFF ROOM
		Backrooms.Stop();
		S47MidnightIsland::Stop(M); // PLAY-1208
		if(InVent) SetVent(false);
		if(IsValid(M) && M->Web) M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& B){return B.Id==TEXT("midnight:shop-air-intake") || B.Id==TEXT("midnight:morning-ride");});
		for(auto C:Duct) if(C.IsValid()) C->DestroyComponent();
		Duct.Reset();
		if(NormalMoveScale && IsValid(M) && M->Player) { M->Player->MoveScale=NormalMoveScale.GetValue(); M->Player->SetCrouch(false); NormalMoveScale.Reset(); }
		ClearBrace(); ClearHide(true);
		Leaper.Remove();
		ClearYardBin(); ClearExtraClerk(); TallClerk.Remove(); DoubleRoute.Reset();
		Partner.Remove();
		if(IsValid(M) && M->Web) M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:partner");});
		ClearAisleVisitor(); ClearCarry(); Patron.Remove(); Alien.Remove(); ReliefWorker.Remove(); RemoveTag(); ClearPacket();
		RestlessFloor.Remove(); // S5 Restless
		ClearCopyWatchers();
		if(Traffic) Traffic->Stop(); // S4 TRAFFIC
		TrafficDoor.Reset(); // D320: no held driver carries over
		for(auto Part:BoardParts) if(Part.IsValid()) Part->DestroyComponent();
		BoardParts.Reset();
		for(auto Token:TokensInShop) if(Token.IsValid()) Token->DestroyComponent();
		for(auto Part:WheelParts) if(Part.IsValid()) Part->DestroyComponent();
		if (WheelDisplay.IsValid()) { WheelDisplay->SetSlateWidget(nullptr); WheelDisplay->DestroyComponent(); }
		WheelArtwork.Reset();
		for(auto Pad:SensorPads) if(Pad.IsValid()) Pad->DestroyComponent();
		ClearGroceryBoxes();
		LooseBoxes.Reset();
		for(auto Part:{SupplyPickup,SupplyCrate,SupplyPaper,UniformBadge,PortableSensor}) if(Part.IsValid()) Part->DestroyComponent();
		for(const auto& Clue:UvClues) if(Clue.Mesh.IsValid()) Clue.Mesh->DestroyComponent();
		UvClues.Reset();
		ClearPatronUvMarks();
		PatronUvCopy=false;
		if(DeskRadioMesh.IsValid()) DeskRadioMesh->DestroyComponent();
		DeskRadioMesh.Reset();
		if(DeskRadioReceiver)
		{
			if(IsValid(M) && M->Radio) { DeskRadioReceiver->Reset(); M->Radio->Receivers.Remove(DeskRadioReceiver); }
			DeskRadioReceiver.Reset();
		}
		ShopUpgradesMask=0;
		if(BadgeNumber.IsValid()) BadgeNumber->DestroyComponent();
		SetCircuit(true,false);
		WashroomRolls.Stop();
		Focus.Stop();
		StoreLook.Stop(M);
		for (auto Part:TillFixtures) if (Part.IsValid()) Part->DestroyComponent();
		if(BreakerBox.IsValid()) BreakerBox->DestroyComponent();
		if(CountySupplyMesh.IsValid()) CountySupplyMesh->DestroyComponent();
		MorningDriver.Remove();
		if(MorningCar.IsValid()) MorningCar->DestroyComponent();
		if(MorningBadge.IsValid()) MorningBadge->DestroyComponent();
		if(MorningBadgeText.IsValid()) MorningBadgeText->DestroyComponent();
		if(ReaderBase.IsValid()) ReaderBase->DestroyComponent();
		for(auto Part:ReaderParts) if(Part.IsValid()) Part->DestroyComponent();
		if(Terminal.IsValid()) Terminal->DestroyComponent();
		ClearBasket();
		RemoveDebris();
		RemoveCheckoutStains();
		Gore.End(); // S2 GORE
		BinPile.End(); // BINPILE
		DeathAnim.End(); // DEATHANIM
		MopSwap.End(); if (MopModel.IsValid()) MopModel->DestroyComponent(); MopModel.Reset(); MopModelTint.Reset(); // MODELS5
		for (const auto& Part:MopParts) if (Part.IsValid()) Part->DestroyComponent();
		MopDirt.Reset(); bMopTinted=false; // PLAY-1208
		if (Mop.IsValid()) Mop->DestroyComponent();
		if(HeldWasteSack.IsValid()) HeldWasteSack->DestroyComponent();
		for(auto Part:{BagKnot,ShopBag,ShopLiner}) if(Part.IsValid()) Part->DestroyComponent();
		RemovePlate();
		if (FleetBox.IsValid()) FleetBox->DestroyComponent();
		if (Alarm.IsValid()) Alarm->DestroyComponent();
		if(CartonSample.IsValid()) CartonSample->DestroyComponent();
		if(CarriedStockPack.IsValid()) CarriedStockPack->DestroyComponent();
		for(auto Part:StockFixtures) if(Part.IsValid()) Part->DestroyComponent();
		S47CalicheLift::SetGoodsCovered(false); // (MODEL-LIFT wave 2: the drawer's units went with the fixtures; the baked goods back)
		for(auto& Row:ReserveUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
		for(auto& Row:ShelfUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
		for(auto C:{Carton,Rubbish,Stain,Bar}) if(C.IsValid()) C->DestroyComponent();
		if(Car.IsValid()) Car->DestroyComponent();
		CarSoundStop();
		if(Sidearm.IsValid()) Sidearm->DestroyComponent();
		if(SidearmTray.IsValid()) SidearmTray->DestroyComponent();
		if(SidearmTrayLift.IsValid()) SidearmTrayLift->DestroyComponent();
		if(M->Audio) M->Audio->Buf.Remove(TEXT("midnight:pistol"));
		HoseVisible(false);
		if(IsValid(M) && M->Web) { SetPartsCabinets(false); CarBlock(false); DeliveryBlock(false); Front(OldFront); S47GasBayDoor::SetOpen(OldBay,true); }
		S47CalicheLift::SetMopWater(0.f); // MODELS5 review: the shop bucket's water clean again after the night
		On=false;
	}
};

FS47MidnightStation::FS47MidnightStation(US47Main* M) : State(MakeUnique<FState>(M)) {}
FS47MidnightStation::~FS47MidnightStation() { Stop(); }
bool FS47MidnightStation::Anchor(FName Key,FVector& Stand,FVector& Aim)
{
	for(const auto& Drop:GroceryDrops) if(Key==FName(Drop.Name)) { Stand=Drop.Stand; Aim=Drop.Aim; return true; }
	if (Key==FName(CountySupply.Name)) { Stand=CountySupply.Stand; Aim=CountySupply.Aim; return true; }
	if(FS47MidnightBackrooms::Anchor(Key,Stand,Aim)) return true;
#if !UE_BUILD_SHIPPING
	if (Key==TEXT("ParkedCola") || Key==TEXT("ParkedBatteries"))
	{
		const int Row=Key==TEXT("ParkedCola") ? 0 : 2;
		if (!FS47MidnightBackrooms::Anchor(Row==0 ? TEXT("BackStockCola") : TEXT("BackStockBatteries"),Stand,Aim)) return false;
		Aim+=FState::ParkedCaseAimOffset(Row); return true;
	}
#endif
	if(Key==FName(FirstAid.Name)) { Stand=FirstAid.Stand; Aim=FirstAid.Aim; return true; }
	for(const auto& Facing:StockDisplay) if(Key==FName(Facing.Name)) { Stand=Facing.Stand; Aim=Facing.Aim; return true; }
	for(const auto& Section:SectionMarks) if(Key==FName(Section.Name)) { Stand=Section.Stand; Aim=Section.Aim; return true; }
	for(int32 Section=1;Section<FS47MidnightShelves::SectionCount;++Section) if(Key==FName(SectionCartonNames[Section])) return SectionCartonMark(Section,Stand,Aim);
	for(const FMark& Coin:TokenMarks) if(Key==FName(Coin.Name)) { Stand=Coin.Stand; Aim=Coin.Aim; return true; }
	if(Key==FName(WheelMark.Name)) { Stand=WheelMark.Stand; Aim=WheelMark.Aim; return true; }
	if(Key==FName(BoardMark.Name)) { Stand=BoardMark.Stand; Aim=BoardMark.Aim; return true; }
	if(Key==FName(DinerPaper.Name)) { Stand=DinerPaper.Stand; Aim=DinerPaper.Aim; return true; }
	if (Key == FName(WholesaleShelf.Name)) { Stand = WholesaleShelf.Stand; Aim = WholesaleShelf.Aim; return true; }
	for (const FMark& P : PlateMarks) if(Key == FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	if (Key == FName(MorningRide.Name)) { Stand=MorningRide.Stand; Aim=MorningRide.Aim; return true; }
#if !UE_BUILD_SHIPPING
	if (Key == FName(TEXT("MorningRideView"))) { Stand={7988.35,4.5,2057.3}; Aim=MorningRide.Aim; return true; }
#endif
	if (Key == FName(ReaderMark.Name)) { Stand=ReaderMark.Stand; Aim=ReaderMark.Aim; return true; }
	for (const FMark& P : GoodsSpots) if (Key == FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	for (const FMark* P : {&IncidentParcel,&IncidentSpill,&IncidentMop}) if (Key==FName(P->Name)) { Stand=P->Stand; Aim=P->Aim; return true; }
	if (Key == FName(RegisterKeys.Name)) { Stand=RegisterKeys.Stand; Aim=RegisterKeys.Aim; return true; }
	if (Key == FName(TerminalMark.Name)) { Stand=TerminalMark.Stand; Aim=TerminalMark.Aim; return true; }
	for(const FMark* P:{&BellSwitch,&WatchPumps,&Breaker,&Vent,&JumpWatch,&DispatchPhoneMark}) if(Key==FName(P->Name)) { Stand=P->Stand; Aim=P->Aim; return true; }
	for(const FMark* P:{&SidearmMark,&DeskRadioMark,&CustomerMark,&DeliverySlip,&ReliefMark,&SensorRack,&SensorFront,&SensorBay}) if(Key==FName(P->Name)) { Stand=P->Stand; Aim=P->Aim; return true; }
	for(const FMark& P:Marks) if(Key==FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	return false;
}
void FS47MidnightStation::Start()
{
	auto* M=State->M;
	Stop();
	if(!IsValid(M) || !M->Web || !M->Player) return;
	S47OneStation::BeforeRooms(M,true); // ONE-STATION-20261208: the static fixtures down before the night builds its own; the REGULAR pump's choice
	State=MakeUnique<FState>(M);
	auto& S=*State;
	S.On=true;
	S.SetPartsCabinets(true);
	S.InstallVent();
	S.PlaceSidearm();
	S.InstallCardReader();
	S.WashroomRolls.Start(M);
	S.FitTillLane();
	S.PlaceMop();
	S.Gore.Begin(M,[&S](const FString& Line){ S.Say(Line); }); // S2 GORE
	S.StoreLook.Start(M,&S.Backrooms); // (BACKROOMS-3A E2: its emergency lamps are the back rooms')
	S.Focus.Start(M->Web.Get());
	// S4 TRAFFIC: the cars, with the pavement the drivers walk round to and the driveway bell's box
	S.Traffic=MakeUnique<FS47MidnightTraffic>(M,FS47MidnightTraffic::FPlaces{Pavement,FState::HoseBellAt()},[M](const FString& Line) { if(IsValid(M) && M->UI) M->UI->Toast(Line,3.5); });
	S.Traffic->OnHeadlights=[&S](const FVector2D& From,const FVector2D& Dir) { S.Glimpse.HeadlightsSweep(From,Dir); }; // D321: S6's road crossing walks through the beam
	S.BreakerBox=S.Prop(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_ElectricalBox"),
		{Breaker.Aim.X,Breaker.Aim.Y-.31,Breaker.Aim.Z},{23.,45.,62.});
	// The 3278 already includes the matching keyboard. Align the model's front with the clerk's side of the counter.
	S.Terminal = S.Prop(TEXT("/Game/Free/Office/terminal_3278/StaticMeshes/terminal_3278"),
		{TerminalMark.Aim.X, ShopFloor+.959, TerminalMark.Aim.Z}, {50.,36.9,35.3});
	if (S.Terminal.IsValid()) S.Terminal->SetWorldRotation(FRotator(0,90,0));
	S.OldFront=AS47Props::IsDoorOpen(TEXT("gasDoor"));
	S47GasBayDoor::Update(M);
	S.OldBay=S47GasBayDoor::IsOpen();
	S.Front(true);
	S47GasBayDoor::SetOpen(true,true);
	S.Backrooms.Start(M);
	S.Backrooms.SetEasyHands(true); // PLAY-1208 (s47.caliche.EasyUse): the Night Shift's doors only
	S.Backrooms.SetRackMopTaken(true); // MODELS5 review: Night Shift's carryable mop hangs on the clip; the closet's look mop gives way
	S47MidnightIsland::Start(M); // PLAY-1208 (s47.caliche.IslandWalk): over the pump island between the pumps
	S.StaffRoom.Start(M); // STAFF ROOM: after the back rooms (it uses their west wall and parts room); the shift puts the clerk at its clock
	S.TakeFx.Start(M,&S.Backrooms); // TAKE-FX
	M->Player->Place(Marks[0].Stand.X,Marks[0].Stand.Z,0);
	S.Carton=S.Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"), {Marks[1].Aim.X,ShopFloor,Marks[1].Aim.Z},{43,37,39});
	if (S.Carton.IsValid()) S.CartonHome=S.Carton->GetComponentTransform();
	S.InstallStockDisplay();
	S.InstallSections();
	S.DrawShopLiner();
	S.Rubbish=S.Prop(TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Medium_Cup_Stacked"), {Marks[4].Aim.X,ShopFloor,Marks[4].Aim.Z},{14,14,14});
	FHitResult Apron;
	const FVector Spot=Marks[3].Aim;
	if(S.VisibleHit(S47Three::ToUE(Spot.X,6.6,Spot.Z),S47Three::ToUE(Spot.X,3.,Spot.Z),Apron))
		S.SpillSurface=Apron.ImpactPoint.Z/100.;
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: visible apron %.3f m on %s, oil placed and aimed on same surface"),S.SpillSurface,*GetNameSafe(Apron.GetComponent()));
	if(auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain")))
	{
		auto* D=Component<UDecalComponent>(M->Web);
		D->SetDecalMaterial(Mat); D->DecalSize=FVector(30,76,51);
		D->SetWorldLocationAndRotation(S47Three::ToUE(S.Aim(Marks[3])),FRotator(-90,22,0));
		S.Stain=D;
	}
	S.InstallDeskRadio();
	S.InstallUvClues();
}
// ONE-STATION-20261208 (s47.look.OneStation.Fixtures, S47OneStation.h): the station's fixed things as Start builds them, static, for every
// mode but the Night Shift's own night: the locker bank, the shop's air intake, the pistol tray (no pistol), the card reader, the till's pad
// and scanner, the breaker box, the 3278 terminal, the yard bin, the goods as units with their labels at a fresh shop's counts (no section
// cartons), the shop bin's liner and the oil on the forecourt. No shift, no prompt, no step: nothing here is used. Walk blocks as the
// Night Shift has them (the locker bank, the air intake, the yard bin).
void FS47MidnightStation::Dress(bool bGoods)
{
	if(!State || State->On) return; // (a night that runs keeps its own)
	Undress();
	auto* M=State->M;
	if(!IsValid(M) || !M->Web || !M->Player) return;
	auto& S=*State;
	S.bDressOnly=true;
	S.SetPartsCabinets(true);
	S.InstallVent();
	S.PlaceSidearm();
	if(S.Sidearm.IsValid()) S.Sidearm->DestroyComponent(); // (the tray stays; the pistol is the Night Shift's)
	S.Sidearm.Reset();
	S.InstallCardReader();
	S.FitTillLane();
	S.BreakerBox=S.Prop(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_ElectricalBox"),
		{Breaker.Aim.X,Breaker.Aim.Y-.31,Breaker.Aim.Z},{23.,45.,62.});
	S.Terminal=S.Prop(TEXT("/Game/Free/Office/terminal_3278/StaticMeshes/terminal_3278"),
		{TerminalMark.Aim.X, ShopFloor+.959, TerminalMark.Aim.Z}, {50.,36.9,35.3});
	if(S.Terminal.IsValid()) S.Terminal->SetWorldRotation(FRotator(0,90,0));
	S.InstallYardBin();
	if(bGoods) // (on the plain station its baked goods stand on the shelves: no second set)
	{
		S.InstallStockDisplay();
		S.InstallSections();
		S.UpdateSectionDisplay();
	}
	S.DrawShopLiner();
	// the mop at home on its clip in the janitor closet
	S.PlaceMop();
	// INT-D321 (the ONE-STATION hook for MODELS5): the modelled mop at its clip (7967.28, 2066.191) is the back rooms' (DressJanitor's
	// MakeRackMop, built wherever the rooms are: Freeform, INVASION, Dead Air's errand; the Night Shift's own takes its place), so Dress
	// makes no second one: PlaceMop leaves out its model here, and StepDressed hides these cubes while that one shows (.Janitor on and
	// the mesh imported); with .Janitor 0 the cubes hang there
	S.bRackMopModel=S47MidnightDressing::Mesh(TEXT("/Game/CalicheService/Lift/JanitorKit/SM_CalicheLift_JK_Mop"))!=nullptr;
	S.CubeMopHidden=-1;
	// the service club's prize wheel on the wall (no tokens: they are the night's) and the corkboard's orders (night 1's heading)
	S.PutUpWheel(47,1,0,0);
	for(auto& Token:S.TokensInShop) { if(Token.IsValid()) Token->DestroyComponent(); Token.Reset(); }
	S.PostNotice();
	FHitResult Apron;
	const FVector Spot=Marks[3].Aim;
	if(S.VisibleHit(S47Three::ToUE(Spot.X,6.6,Spot.Z),S47Three::ToUE(Spot.X,3.,Spot.Z),Apron)) S.SpillSurface=Apron.ImpactPoint.Z/100.;
	if(auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain")))
	{
		auto* D=Component<UDecalComponent>(M->Web);
		D->SetDecalMaterial(Mat); D->DecalSize=FVector(30,76,51);
		D->SetWorldLocationAndRotation(S47Three::ToUE(S.Aim(Marks[3])),FRotator(-90,22,0));
		S.Stain=D;
	}
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47: one station: the Night Shift's fixtures built as static dressing (s47.look.OneStation.Fixtures)"));
}
void FS47MidnightStation::Undress()
{
	if(!State || !State->bDressOnly) return;
	State->UndressOnly();
	auto* M=State->M;
	State=MakeUnique<FState>(M);
}
bool FS47MidnightStation::Dressed() const { return State && State->bDressOnly; }
void FS47MidnightStation::StepDressed()
{
	if(!State || !State->bDressOnly) return;
	auto& S=*State;
	// INT-D321: the dress-only swaps (the workshop lockers) live in modes without back rooms too (the title in the town), and the cube mop
	// gives way to the back rooms' modelled one (S47MidnightDressing::StepAll steps each live swap; a second call in a frame does nothing)
	S47MidnightDressing::StepAll();
	const int8 Hide=int8(S.bRackMopModel && S47MidnightDressing::Wanted(S47MidnightDressing::EPart::Janitor));
	if(Hide==S.CubeMopHidden) return;
	S.CubeMopHidden=Hide;
	for(const auto& Part:S.MopParts) if(Part.IsValid()) Part->SetHiddenInGame(Hide!=0);
}
// ONE-STATION-20261208: the points as the code uses them (HuntSeeds and the patrol off the rack as the switch has it)
void FS47MidnightStation::ForEachPoint(TFunctionRef<void(const TCHAR* Name, const FVector2D& At)> Visit)
{
	auto Stand=[&Visit](const FMark& K) { Visit(K.Name,FVector2D(K.Stand.X,K.Stand.Z)); };
	for(const FMark& K:Marks) Stand(K);
	for(const FMark& K:StockDisplay) Stand(K);
	for(const FMark& K:SectionMarks) Stand(K);
	for(const FMark& K:GroceryDrops) Stand(K);
	for(const FMark& K:GoodsSpots) Stand(K);
	for(const FMark& K:PlateMarks) Stand(K);
	for(const FMark& K:TokenMarks) { Stand(K); const FVector A=S47OneStation::AroundRack(K.Aim); Visit(TEXT("token (where it lies)"),FVector2D(A.X,A.Z)); }
	for(const FMark* K:{&MorningRide,&ReaderMark,&GoodsMark,&CountySupply,&IncidentParcel,&IncidentSpill,&IncidentMop,&JanitorSink,&RegisterKeys,
		&WheelMark,&BoardMark,&DinerPaper,&DispatchPhoneMark,&TerminalMark,&BellSwitch,&FirstAid,&Vent,&JumpWatch,&Breaker,&WatchPumps,
		&SidearmMark,&DeskRadioMark,&CustomerMark,&WholesaleShelf,&DeliverySlip,&ReliefMark,&SensorFront,&SensorBay}) Stand(*K);
	for(const FVector2D& P:{Pavement,AtTill,DoorOutside,DoorInside,BayOutside,BayInside,ShelfVisit,ReserveVisit}) Visit(TEXT("customer or clerk point"),P);
	for(const FVector2D& P:FState::HuntSeeds()) Visit(TEXT("hunter seed"),P);
	for(const FVector2D& P:{FVector2D(7971.42,2084.48),FVector2D(7967.82,2079.08),FVector2D(7971.40,2075.81),S47OneStation::AroundRack(FVector2D(7978.48,2076.78))})
		Visit(TEXT("hunter patrol"),P);
}
static int32 UseTraceDepth=0; // EASY-USE: FS47MidnightStation::FUseTrace
FS47MidnightStation::FUseTrace::FUseTrace() { ++UseTraceDepth; }
FS47MidnightStation::FUseTrace::~FUseTrace() { --UseTraceDepth; }
bool FS47MidnightStation::VisibleSurface(US47Main* M,const FVector& From,const FVector& To,FHitResult& Hit,bool bRequireClearPath)
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MidnightVisibleSurface),true,M->Player.Get());
	for(int32 I=0;I<16;++I)
	{
		if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q)) return false;
		auto* C=Hit.GetComponent();
		if(!C) return false;
		const int32 Node=M->Web->NodeOf(C);
		// D320: an old part the model lift hides in game still stands where the modelled one is drawn (S47CalicheLift::HiddenOldTag;
		// IsVisible() is false for anything hidden in game, so its own visible flag decides: a sold can stays out of the way)
		const bool bStandsIn=C->bHiddenInGame && C->ComponentHasTag(S47CalicheLift::HiddenOldTag()) && C->GetVisibleFlag()
			// EASY-USE (s47.caliche.EasyUse): a prompt's trace passes only the old GOODS (hidden cartons, labels, packages) as in d317;
			// counters, gondolas, the cooler, pumps and every door still stop it as 8ded60ad4 made them
			&& (UseTraceDepth==0 || !C->ComponentHasTag(OldGoodsTag()) || !FS47MidnightBackrooms::EasyUse());
		if(!Hit.bStartPenetrating && (C->IsVisible() || bStandsIn) &&
			(Node<0 || FS47Obj(M->Web.Get(),Node).Shown())) return true;
		Q.AddIgnoredComponent(C);
	}
	return bRequireClearPath;
}
void FS47MidnightStation::Stop() { if(State) { State->DriverSpeech.Stop(); State->TearDown(); } }
void FS47MidnightStation::Arrive(int32 Appearance,int32 ObservedTagIndex,ES47MapPacket Packet,int32 ShelfRequest)
{
	auto& S=*State;
	if(!S.On) return;
	// S4 TRAFFIC: a car brings this customer; the driver gets out when it is parked (Step calls Arrive again with the door)
	if(!S.TrafficDoor.IsSet() && S.Traffic && S.Traffic->Hold()) { S.TrafficAppearance=Appearance; S.TrafficTag=ObservedTagIndex; S.TrafficPacket=Packet; S.TrafficRows=ShelfRequest; return; }
	if(S.Visitor==EVisitor::Leaving) { S.PendingAppearance=Appearance; S.PendingTag=ObservedTagIndex; S.PendingPacket=Packet; S.PendingShopperRows=ShelfRequest; return; }
	S.ClearPatronUvMarks();
	S.Front(true);
	S.RemoveTag();
	if(UpgradesOn() && (S.ShopUpgradesMask & 4)!=0 && IsValid(S.M) && S.M->UI)
	{
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("bell"),FS47Sound{.Gain=.38f,.Rate=1.28f,.At=FVector(Pavement.X,ShopFloor+.4,Pavement.Y)});
		S.M->UI->Toast(TEXT("Forecourt sensor: headlights sweep the apron."),3.0f);
	}
	S.ObservedTag=ObservedTagIndex;
	S.Packet=Packet;
	const int32 Look=Appearance; Appearance=S47MidnightLocals40::Body(Look); // LOCALS40: one of forty locals wears one of the eight bodies (0-7 unchanged)
	MakeFigure(S.M->Web,S.Patron,Appearance,false);
	S47MidnightLocals40::Dress(S.M->Web,S.Patron.Root.Get(),S.Patron.Rig?S.Patron.Rig->Mesh.Get():nullptr,S.Patron.Static.Get(),Look,S.Patron.Stature); // LOCALS40
	S.DeathAnim.Preload(S.Patron.Rig.Get()); // DEATHANIM: this body's clips in the background, nothing loaded on the shot
	++S.ShopperSerial; S.ShopperRole=Appearance; S.ShopperLook=Look; // LOCALS40
	S.Gore.VisitorArrives(); // S2 GORE: a copy (set by the shift) walks through blood; a local stops at it
	S.BinPile.VisitorArrives(); // BINPILE: likewise, a local slows at limbs over the rim
	S.Patron.At=Pavement;
	S.Patron.Draw(S.M->Player,false);
	S.Visitor=EVisitor::Browsing;
	S.CheckedSecondShelf=false;
	S.RequestedRows=ShelfRequest; S.ReserveRequest=0; S.UnavailableRows=0;
	S.CustomerPath.Reset();
	if (S.RequestedRows) S.CustomerPath=S.Path(Pavement,XZ(Marks[2].Stand));
	if (S.CustomerPath.IsEmpty()) S.CustomerPath=S.Path(Pavement,ShelfVisit);
	S.BrowseTime=1.4+(Appearance%3)*.65;
	if(S.TrafficDoor.IsSet() && S.Traffic) // S4 TRAFFIC: out of the car's door and round to the pavement, then the way in as ever
	{
		S.Patron.At=*S.TrafficDoor; S.TrafficDoor.Reset();
		S.CustomerPath.Insert(S.Traffic->WalkIn(),0);
		S.Traffic->DriverPlaced();
		S.Patron.Draw(S.M->Player,false);
	}
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: customer %d leaves pavement for aisle, %d legs; rig %s"),Appearance,S.CustomerPath.Num(),S.Patron.Rig?TEXT("present"):TEXT("static fallback"));
	if(!SoundsOn()) S.Bell(); // CALICHE-SOUNDS-20261208: the door chime rings as they cross the threshold instead
}
void FS47MidnightStation::ShowDriverTurn(bool bWrongWay)
{
	auto& S = *State;
	if (!AtCounter()) return;
	const FVector2D ToDoor = DoorInside - S.Patron.At;
	S.DriverLookYaw = FMath::RadiansToDegrees(FMath::Atan2(ToDoor.Y, ToDoor.X)) + (bWrongWay ? 180. : 0.);
	S.DriverLookTime = 3.;
}

void FS47MidnightStation::RemoveMapPacket()
{
	State->ClearPacket();
	State->Packet=ES47MapPacket::None;
}
void FS47MidnightStation::HandOverGroceries()
{
	auto& S=*State;
	if(!S.On || S.Visitor!=EVisitor::Waiting || S.CarryPivot.IsValid() || S.DisplayedCount<=0) return;
	auto* Pivot=Component<USceneComponent>(S.M->Web.Get()); S.CarryPivot=Pivot; S.Handover=0.;
	Pivot->SetWorldLocation(S47Three::ToUE(BagBottom));
	auto Transfer=[&](USceneComponent* Part)
	{
		if(!Part) return;
		Part->AttachToComponent(Pivot,FAttachmentTransformRules::KeepWorldTransform); S.CarriedParts.Add(Part);
	};
	for(auto Wall:S.BagWalls)
	{
		if(Wall.IsValid()) { S.BagParts.Remove(Wall); Transfer(Wall.Get()); }
	}
	S.BagWalls.Reset();
	for(int32 I=0;I<FS47MidnightCounter::MaxBasketSize;++I)
	{
		auto& Item=S.Groceries[I];
		if(!Item.Mesh.IsValid()) continue;
		Item.Mesh->SetWorldLocation(FState::BagPosition(I));
		Transfer(Item.Mesh.Get()); Item=FState::FCheckoutSlot();
	}
}
bool FS47MidnightStation::ShopperHasBag() const { return State->CarryPivot.IsValid(); }

ES47Product FS47MidnightStation::CountySupplyWaiting() const
{
	return State->CountySupplyMesh.IsValid() ? State->ReservedCountySupply : ES47Product::None;
}
bool FS47MidnightStation::StageCountySupply(ES47Product Product)
{
	auto& S=*State;
	if (!S.On || S.CountySupplyMesh.IsValid() || !MakeArrayView(S47Products::CountySupplies).Contains(Product)) return false;
	S.CountySupplyMesh=S.Package(Product,CountySupply.Aim-FVector(0,.055,0));
	if (!S.CountySupplyMesh.IsValid()) return false;
	S.ReservedCountySupply=Product;
	return true;
}
UPrimitiveComponent* FS47MidnightStation::CountySupplyInReach() const
{
	return State->CountySupplyMesh.IsValid() && State->Faces(CountySupply) ? State->CountySupplyMesh.Get() : nullptr;
}
ES47Product FS47MidnightStation::CollectCountySupply()
{
	if (!CountySupplyInReach() || !HandsFreeForCarrier()) return ES47Product::None;
	State->CountySupplyMesh->DestroyComponent();
	State->CountySupplyMesh.Reset();
	const ES47Product Product=State->ReservedCountySupply;
	State->ReservedCountySupply=ES47Product::None;
	return Product;
}

void FS47MidnightStation::Depart(ES47CheckoutDeparture Outcome)
{
	auto& S=*State;
	if(!S.On || S.Visitor==EVisitor::Away) return;
	S.DriverSpeech.Stop();
	RemoveMapPacket();
	S.RemoveTag();
	S.Restless.Departed(S.RestlessFloor); // S5 Restless
	// Only a shot ends the visit at the till. WalkOut and ServedCopy (G-01) both walk.
	if (Outcome==ES47CheckoutDeparture::ShotLocal || Outcome==ES47CheckoutDeparture::ShotCopy)
	{
		const bool bCopy=Outcome==ES47CheckoutDeparture::ShotCopy;
		if(S.Traffic) S.Traffic->DriverGone(); // S4 TRAFFIC: the car stays where it is parked
		S.DropBrokenStock(bCopy);
		S.Gore.CustomerShot(bCopy,S.Patron.At,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor),S.Patron.Yaw,S.ShopperRole,
			FVector(S.M->Player->Pos.X,S.M->Player->FloorY+S.M->Player->Eye,S.M->Player->Pos.Z)); // S2 GORE
		if (bCopy) S.Say(TEXT("Green all over the tile. That's coming out of the mop, somehow."));
		// DEATHANIM (s47.caliche.DeathAnims): the customer falls by a death clip and lies in place of S2's body (0 or no clip: as d319)
		if(S.DeathAnim.Die(S.Patron.Rig,S.Patron.Root,bCopy,S.M->Player->EyeUE(),uint32(S.ShopperSerial*7919+S.RosterNight)))
			S.DeathAnim.Follow(&S.Gore,S.Gore.LastShotBody());
		S.ClearCarry(); S.Patron.Remove();
		S.CustomerPath.Reset();
		S.Visitor=EVisitor::Away;
		return;
	}
	S.Visitor=EVisitor::Leaving;
	if (Outcome==ES47CheckoutDeparture::ServedCopy)
	{
		// G-01 (s47.caliche.CopyLeavesWrong, chosen by the shift): the copy turns away from the road, follows the
		// pump-side wall to the blue refuse hopper and stops in the dark past its west end.
		TArray<FVector2D> Route=S.Path(S.Patron.At,S.CopyApproach());
		if (!Route.IsEmpty())
		{
			const FVector2D Spot=S.FreeLurkSpot();
			Route.Add({Spot.X,S.CopyApproach().Y});
			Route.Add(Spot);
			S.bCopyLeaving=true;
			if(S.Traffic) S.Traffic->DriverGone(); // S4 TRAFFIC: the copy never goes back to its car
			S.CustomerPath=MoveTemp(Route);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: served copy turns for the refuse hopper, not the road (%d legs, watchers %d)"),S.CustomerPath.Num(),S.CopyWatchers.Num());
			return;
		}
		UE_LOG(LogS47MidnightStation,Warning,TEXT("S47 Midnight: no path to the refuse hopper; the served copy leaves by the road"));
	}
	S.CustomerPath=S.Path(S.Patron.At,Pavement);
	if(S.Traffic) S.CustomerPath.Append(S.Traffic->WalkBack()); // S4 TRAFFIC: a local walks on to the car's door (a copy does not)
}
// S1 TrueForm (S47MidnightTurn): the refused copy stays at the till and turns there; the queue waits while its form is inside.
bool FS47MidnightStation::TurnAtTill(int32 Night,int32 Proven)
{
	auto& S=*State;
	if(!S.On || S.Visitor!=EVisitor::Leaving || S.bCopyLeaving || !S.Turn.CanBegin() || S.RemotePresent || !S47MidnightTurn::TurnsAtTill(Night,Proven)) return false;
	if(S.Odd.Busy()) return false; // S3 Odd: no turn with an odd visitor here (the copy walks, as before night 5)
	if(FVector2D::Distance(S.Patron.At,AtTill)>2.) return false; // D320 (S5 Restless): only a copy at the till turns there, never one met mid-walk
	S.BindTurn();
	S.CustomerPath.Reset(); S.ClearCarry(); S.Visitor=EVisitor::Away;
	if(S.Traffic) S.Traffic->DriverGone(); // D320 (S4 TRAFFIC): the copy turns at the till; its car stays for the day driver's audit note
	return S.Turn.Begin(S47MidnightTurn::TakeFigure(S.Patron),S.ShopperRole,Night,S.Punch,S47MidnightTurn::ESite::Till,Proven);
}
bool FS47MidnightStation::TurnHoldsQueue() const { return State->Turn.HoldsQueue(); }
FS47MidnightStockTake FS47MidnightStation::ClosingStock() const
{
	const auto& S=*State;
	FS47MidnightStockTake Stock;
	S.Retail.CloseStock(Stock);
	Stock.InvoiceNight=S.GroceryNight; Stock.InvoiceCents=S.GroceryCost;
	Stock.ReceivedMask=S.GroceryReceived; Stock.Unloaded=S.GroceryUnloaded;
	Stock.CaseLeft=S.CaseLeft; Stock.CaseSize=S.CaseSize; Stock.ParkedMask=S.ParkedCases;
	// s47.caliche.WholeShop: with the switch off Sections stays unrecorded and the card is written as before.
	if (FS47MidnightShelves::Enabled()) S.Shelves.Close(Stock.Sections);
	return Stock;
}
void FS47MidnightStation::RestoreStock(const FS47MidnightStockTake& Stock)
{
	auto& S=*State;
	// s47.caliche.WholeShop: the sections on the card (a fresh shop without them), then the van, last night's cases and the day shift.
	// Called for every clock-in, also with no handover on the card. The day shift follows the card's punch, so a retry is the same night.
	if (S.On && FS47MidnightShelves::Enabled())
	{
		if (Stock.Sections.Recorded && !S.Shelves.Open(Stock.Sections))
			UE_LOG(LogTemp,Warning,TEXT("S47 Midnight: whole shop sections on the card were out of range; fresh shelves"));
		S.Shelves.DayShift(S.Punch,S.RosterNight);
		S.InstallSections();
		S.UpdateSectionDisplay();
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop night %d, day shift sold %d; gaps snacks %d motor %d cooler %d travel %d; stockroom %d/%d/%d/%d"),
			S.RosterNight,S.Shelves.DayTaken(),S.Shelves.Gaps(1),S.Shelves.Gaps(2),S.Shelves.Gaps(3),S.Shelves.Gaps(4),
			S.Shelves.BackIn(1),S.Shelves.BackIn(2),S.Shelves.BackIn(3),S.Shelves.BackIn(4));
	}
	if (!Stock.Recorded) return;
	S.Retail.OpenStock(Stock);
	if (Stock.Remaining) S.OpenStockCarton();
	else S.UpdateStockDisplay();
	if (!Stock.InvoiceNight) return;
	S.CaseLeft=Stock.CaseLeft; S.CaseSize=Stock.CaseSize; S.ParkedCases=Stock.ParkedMask;
	S.GroceryNight=Stock.InvoiceNight; S.GroceryCost=Stock.InvoiceCents;
	S.GroceryReceived=Stock.ReceivedMask; S.GroceryUnloaded=Stock.Unloaded;
	if (Stock.ReceivedMask!=7 && S.PrepareGroceryBoxes(S.CaseLeft,S.CaseSize,S.ParkedCases,Stock.Unloaded))
		if (!Stock.Unloaded && !S.SupplyPickup.IsValid()) S.StartSupplyTruck();
}
bool FS47MidnightStation::GroceryOrderAllowed() const
{
	return !State->GroceryDebit && (!State->GroceryCost || State->GroceryReceived==7);
}
// Section cases ordered tonight (s47.caliche.WholeShop) are paid from the same shop funds as the grocery lot.
int32 FS47MidnightStation::GroceryOrderCost() const { return State->GroceryDebit+State->Shelves.OrderCents(); }
bool FS47MidnightStation::OrderSection(int32 Section)
{
	auto& S=*State;
	if (!S.On || !FS47MidnightShelves::Enabled() || !S.Shelves.Order(Section)) return false;
	UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop ordered a %s case, %d cents, tonight %d cents"),
		FS47MidnightShelves::Sections[Section].Label,FS47MidnightShelves::Sections[Section].CaseCents,S.Shelves.OrderCents());
	return true;
}
bool FS47MidnightStation::SectionOrdered(int32 Section) const
{
	return Section>0 && Section<FS47MidnightShelves::SectionCount && (State->Shelves.OrderedMask() & (1<<Section));
}
FString FS47MidnightStation::SectionOrderLine(int32 Section) const
{
	if (Section<=0 || Section>=FS47MidnightShelves::SectionCount) return {};
	const auto& Sec=FS47MidnightShelves::Sections[Section];
	return FString::Printf(TEXT("CALICHE SUPPLY / %s case, %d of each line / $%d.%02d%s"),Sec.Label,Sec.CaseUnits,Sec.CaseCents/100,Sec.CaseCents%100,
		SectionOrdered(Section) ? TEXT(" / ordered, on the next van") : TEXT(""));
}
FString FS47MidnightStation::SectionShelfLog() const
{
	const auto& S=*State;
	if (!S.bSectionsBuilt || !FS47MidnightShelves::Enabled()) return {};
	TArray<FString> Lines;
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section) Lines.Add(S.SectionLine(Section));
	return FString::Join(Lines,TEXT("\n"));
}
FString FS47MidnightStation::SectionReport() const
{
	const auto& S=*State;
	if (!S.bSectionsBuilt || !FS47MidnightShelves::Enabled()) return {};
	const int32 Cents=S.Shelves.SoldCents();
	int32 Gaps=0;
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section) Gaps+=S.Shelves.Gaps(Section);
	// Player text never prints the digits 47: a takings figure that would is given in whole dollars, or without a figure.
	FString Takings=FString::Printf(TEXT("$%d.%02d"),Cents/100,Cents%100);
	if (Takings.Contains(TEXT("47"))) Takings=FString::Printf(TEXT("over $%d"),Cents/100);
	if (Takings.Contains(TEXT("47"))) Takings=TEXT("a few dollars");
	return FString::Printf(TEXT("Shop sections: %d units sold for %s, %d asked for at an empty shelf, %d section cartons shelved, %d gaps at relief."),
		S.Shelves.SoldUnits(),*Takings,S.Shelves.ShortUnits(),S.Shelves.CartonsShelved(),Gaps);
}
#if !UE_BUILD_SHIPPING
const FS47MidnightShelves& FS47MidnightStation::ShelvesForTest() const { return State->Shelves; }
int32 FS47MidnightStation::HeldSectionForTest() const { return State->Hand==EHand::SectionCarton ? State->HeldSection : INDEX_NONE; }
FString FS47MidnightStation::SectionTagForTest(int32 Facing) const
{
	const auto& Tag=Facing>=0 && Facing<FS47MidnightShelves::FacingCount ? State->SectionTags[Facing] : TWeakObjectPtr<UTextRenderComponent>();
	return Tag.IsValid() && Tag->IsVisible() ? Tag->Text.ToString() : FString();
}
#endif
bool FS47MidnightStation::OrderGroceries(int32 Price)
{
	auto& S=*State;
	constexpr int Size=FS47MidnightRetail::SupplierCaseSize;
	const std::array<int,3> Full={Size,Size,Size};
	if (!S.On || !GroceryOrderAllowed() || Price<=0 || !S.PrepareGroceryBoxes(Full,Size)) return false;
	if (!S.SupplyPickup.IsValid()) S.StartSupplyTruck();
	if (!S.SupplyPickup.IsValid()) { S.ClearGroceryBoxes(); return false; }
	S.CaseLeft=Full; S.CaseSize=Size; S.ParkedCases=0;
	S.GroceryReceived=0; S.GroceryUnloaded=false; S.GroceryGateHint=false;
	S.GroceryNight=S.RosterNight; S.GroceryDebit=S.GroceryCost=Price;
	return true;
}
FString FS47MidnightStation::GroceryOrderSlip() const
{
	const auto& S=*State;
	if (!S.GroceryCost) return {};
	const FString Status=S.GroceryReceived==7 ? TEXT("Received in full") : S.ParkedCases ? TEXT("Part received") : S.GroceryUnloaded ? TEXT("At west receiving") : S.GroceryGateHint ? TEXT("Awaiting open receiving door") : TEXT("Truck dispatched");
	TArray<FString> Lines;
	for(int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
	{
		const TCHAR* Where=!S.CaseLeft[Row] ? TEXT("received") : S.HeldGrocery==Row ? TEXT("in hand") :
			S.LooseBoxes.Contains(S.GroceryBoxes[Row]) ? TEXT("set down on floor") : (S.ParkedCases&(1<<Row)) ? TEXT("lower rack") :
			S.GroceryUnloaded ? TEXT("awaiting pickup") : TEXT("on truck");
		Lines.Add(FString::Printf(TEXT("%s: %s (%d/%d unreceived)"),StockProduct(Row).Name,Where,S.CaseLeft[Row],S.CaseSize));
	}
	int PendingValue=0,PendingCount=0;
	for(int Row=0;Row<3;++Row)
	{
		PendingCount+=S.CaseLeft[Row];
		PendingValue+=S.CaseLeft[Row]*StockProduct(Row).Cents;
	}
	return FString::Printf(TEXT("Supply invoice G-%02d / paid $%d.%02d / %s. %s. In cases: %d units, shelf value $%d.%02d."),S.GroceryNight,S.GroceryCost/100,S.GroceryCost%100,*Status,*FString::Join(Lines,TEXT(", ")),PendingCount,PendingValue/100,PendingValue%100);
}
void FS47MidnightStation::StartShiftEvents(int32 Seed,int32 Night)
{
	auto& S=*State;
	if(!S.On) return;
	S.RosterNight=Night;
	S.InstallYardBin();
	// One of the existing power calls, fixed for this card. Neither slot overlaps the payroll visits.
	// G-10 (s47.caliche.EchoNights): the tall clerk comes on 3 and again on 11; the second visit waits behind the counter.
	const bool bEcho=CalicheEchoNights();
	// G-13 (s47.caliche.ContractEnding): night 14 brings the tall clerk back behind the counter after the outage.
	const bool bReturn=ReturnNight(Night,ContractEndingOn());
	S.Double=(TallClerkNight(Seed,Night,bEcho) || bReturn) ? FState::EDouble::Armed : FState::EDouble::Dormant;
	const bool bCounterDouble=(bEcho && Night==11) || bReturn;
	if(bReturn) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: contract night 14, knock, outage and tall clerk behind the counter"));
	S.DoubleHome=bCounterDouble ? FState::DoubleCounterSpot() : FState::DoubleSpot();
	S.DoubleHomeYaw=bCounterDouble ? -90. : 180.;
	// Two optional gaps in the early roster. Fixed county shifts and adjacent nights remain free.
	const uint32 CastSeed=uint32(Seed);
	const int32 FirstNight=5+int32(CastSeed&1u);
	const int32 LaterNight=8+int32((CastSeed>>2)&1u);
	S.bExtraScheduled=Night==FirstNight || ((CastSeed&2u)!=0 && Night==LaterNight);
	S.ExtraAtTicket=2+int32(((CastSeed>>3)^uint32(Night))&1u);
	S.Punch=DeskPunch(Seed,Night);
	S.BindGlimpse(); S.Glimpse.Begin(Seed,Night,S.Punch); // S6 Glimpses
	S.BindOdd(); S.Odd.Begin(Seed,Night,S47MidnightOdd::Signed(),S.Traffic && S47MidnightTraffic::On(),BinKnockNight(Night,CalicheEchoNights()) || bReturn,
		S.RemotePresent || bReturn || (ContractEndingOn() && Night>=FinalNight)); // S3 Odd: no knock night for the hairy one; not on 14, 15 or a shared shift
	S.AisleDelay=9.+uint32(Seed)%11;
	S.Restless.StartNight(Seed,Night,S.Punch,FS47MidnightRestless::Signed()); // S5 Restless
	S.BindBinPile(Night); // BINPILE: the heap the card carried, in the bin installed above
	S.PostNotice();
	if(Night%4==1)
	{
		S.DeliveryDue=true;
		S.StartSupplyTruck();
	}
	// G-13: night 14 has no relief at the service door; the tall figure behind the counter is the night's staff decision.
	else if(Night%2==0 && !bReturn)
	{
		FRandomStream Relief(HashCombineFast(GetTypeHash(Seed^0x1cb67),GetTypeHash(Night)));
		S.ExpectedBadge=Relief.RandRange(200,799);
		S.ShownBadge=S.ExpectedBadge+(Relief.RandRange(0,1) ? Relief.RandRange(1,99) : 0);
	}
}
FString FS47MidnightStation::ReliefCall() const
{
	return State->ExpectedBadge ? FString::Printf(TEXT("Dispatch assigned relief badge C-%d to the service door. Compare the visitor's card before you sign them in."),State->ExpectedBadge) : FString();
}
void FS47MidnightStation::CallMorningRide()
{
	auto& S = *State;
	if (!S.On) return;
	// The day driver parks in the vacated road-side fuel lane, leaving both shop exits free.
	const double Floor = S.M->Player->GroundAt(7993.45,2054.5,4.5);
	S.MorningCar = S.Prop(TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78"),
		{7993.45,Floor,2054.5},{512.6,190.9,138.2});
	if (S.MorningCar.IsValid())
	{
		S.MorningCar->SetWorldRotation(FRotator(0,90,0));
		FS47Rect Body;
		Body.Id=TEXT("midnight:morning-ride");
		Body.MinX=7992.5; Body.MaxX=7994.4; Body.MinZ=2052.; Body.MaxZ=2057.;
		S.M->Web->CollidersMutable(TEXT("road")).Add(Body);
	}
	if(S.Traffic) S.Traffic->Morning(); // S4 TRAFFIC: the day driver asks about cars left standing; one at pump 1 is towed
	// G-11 (s47.caliche.Night13Mirror): on the last contract morning the driver wears station coveralls and the clerk's own punch.
	// G-13: on the final night the audit decides: a taken day shift sends the mirrored driver, a clean one the county's own.
	const bool bFinale=S.FinaleMarks>=0;
	const bool bMirror=(!bFinale && MirrorDriverNight(S.RosterNight,CalicheNight13Mirror())) || (bFinale && S.bFinaleTaken);
	MakeFigure(S.M->Web,S.MorningDriver,bMirror ? 0 : 4,false);
	S.MorningDriver.At=XZ(MorningRide.Aim);
	S.MorningDriver.Yaw=180.;
	S.MorningDriver.Draw(S.M->Player,false);
	if(!bMirror)
	{
		S.Say(bFinale ? TEXT("Your ride is here. The day driver waits at the road-side pump with the county handover sheet and an envelope with your name typed on it.")
			: TEXT("Your ride is here. The day driver waits beside the sedan at the road-side pump."));
		if(bFinale) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: handover morning, county driver, marks %d"),S.FinaleMarks);
		return;
	}
	const double DriverFloor=S.M->Player->GroundAt(MorningRide.Aim.X,MorningRide.Aim.Z,4.5);
	const FVector Chest(MorningRide.Aim.X-.19,DriverFloor+1.30,MorningRide.Aim.Z+.09);
	S.MorningBadge=S.Prop(TEXT("/Engine/BasicShapes/Cube"),Chest,FVector(.55,10,6),TEXT("/Game/Free/Town/gas_station/Materials/M_Paper"));
	S.MorningBadgeText=Component<UTextRenderComponent>(S.M->Web);
	S.MorningBadgeText->SetText(FText::FromString(FString::Printf(TEXT("DESK %03d"),S.Punch)));
	S.MorningBadgeText->SetWorldSize(2.5f);
	S.MorningBadgeText->SetHorizontalAlignment(EHTA_Center);
	S.MorningBadgeText->SetVerticalAlignment(EVRTA_TextCenter);
	S.MorningBadgeText->SetTextRenderColor(FColor(34,28,19));
	S.MorningBadgeText->SetWorldLocationAndRotation(S47Three::ToUE(Chest+FVector(-.005,.03,0)),FRotator(0,180,0));
	S.MorningBadgeText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S.Say(bFinale ? FString::Printf(TEXT("The day driver is already at the road-side pump in station coveralls. His badge reads DESK %03d. He has the day shift's keys."),S.Punch)
		: FString::Printf(TEXT("Your ride is here. The day driver waits at the road-side pump in station coveralls. His badge reads DESK %03d."),S.Punch));
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: night %d mirror, day driver in coveralls with badge DESK %03d"),S.RosterNight,S.Punch);
}
bool FS47MidnightStation::MorningRideInReach() const
{
	return State->On && State->Faces(MorningRide);
}
void FS47MidnightStation::StartServiceClub(int32 Seed,int32 Night,int32 Tokens,int32 Pins)
{
	if(State->On) State->PutUpWheel(Seed,Night,Tokens,Pins);
}
int32 FS47MidnightStation::TokenBalance() const { return State->Tokens; }
int32 FS47MidnightStation::PrizePins() const { return State->Pins; }
int32 FS47MidnightStation::WheelCashCents() const { return State->WheelDollars*100; }
bool FS47MidnightStation::WheelTurning() const { return State->WheelClock>0.; }
FString FS47MidnightStation::ClubReport() const
{
	return FString::Printf(TEXT("Service club: wallet %d, spins %d, till prizes $%d.00. %s"),
		State->Tokens,State->Spins,State->WheelDollars,*State->LastWin);
}
FString FS47MidnightStation::ClubPrompt() const
{
	const auto& S=*State;
	if(!S.On || !S.WheelDisplay.IsValid()) return {};
	if(S.AimedToken()!=INDEX_NONE) return TEXT("Pick up brass service token");
	if(!S.Faces(WheelMark)) return {};
	const FVector Direction=S47Three::ToUE(WheelMark.Aim)-S.M->Player->EyeUE();
	if(FVector::DotProduct(Direction.GetSafeNormal(),S.M->Player->ForwardUE())<.964) return {};
	return S.WheelClock>0. ? TEXT("Prize wheel turning") : FString::Printf(TEXT("Spin prize wheel / 5 tokens   Wallet %d"),S.Tokens);
}
void FS47MidnightStation::UseServiceClub()
{
	auto& S=*State;
	const int32 Coin=S.AimedToken();
	if(Coin!=INDEX_NONE)
	{
		S.TokensInShop[Coin]->DestroyComponent(); S.TokensInShop[Coin].Reset();
		++S.Tokens; S.UpdatePrizePlate();
		S.Say(FString::Printf(TEXT("Service token found. Wallet: %d."),S.Tokens));
		if (S.M->Audio) S.M->Audio->Beep(1120,.09,.12);
	}
	else if (S.Faces(WheelMark)) S.Spin();
}
bool FS47MidnightStation::NoticeBoardInReach() const
{
	const auto& S=*State;
	return S.On && S.BoardParts.Num()>0 && S.Faces(BoardMark);
}
bool FS47MidnightStation::DinerEditionInReach() const
{
	const auto& S = *State;
	if (!S.On || !S.DinerEdition.IsValid() || !S.Faces(DinerPaper)) return false;
	const FVector Delta = S47Three::ToUE(DinerPaper.Aim) - S.M->Player->EyeUE();
	return FVector::DotProduct(Delta.GetSafeNormal(),S.M->Player->ForwardUE()) > .979;
}

FString FS47MidnightStation::RosterHeading(int32 Night)
{
	// G-13: from the extension night the card counts to 15.
	const int32 Length=ContractLength(Night,ContractEndingOn());
	return Night<=Length ? FString::Printf(TEXT("NIGHT %d OF %d"),Night,Length)
		: FString::Printf(TEXT("OVERTIME SHIFT %d"),Night-RosterLength);
}
FString FS47MidnightStation::RosterResult(int32 Night, bool bPassed)
{
	if(!bPassed) return RosterHeading(Night)+TEXT("   /   No signature. Repeat this shift.");
	// G-13: night 13 is no longer the end. The mirrored driver is the warning; the final sheet has its own headline.
	if(ContractEndingOn() && Night==RosterLength)
		return MirrorDriverNight(Night,CalicheNight13Mirror())
			? TEXT("13 OF 15 SIGNED   /   The day driver signs for the roster under your own punch, in your coveralls. Two shifts remain. The county audits the desk after shift 15.")
			: TEXT("13 OF 15 SIGNED   /   The relief driver takes the roster to the county office. Two shifts remain. The county audits the desk after shift 15.");
	if(ContractEndingOn() && Night>RosterLength && Night<FinalNight)
		return FString::Printf(TEXT("ROSTER   /   %d of %d shifts signed. Next shift: %d, the handover audit."),Night,FinalNight,Night+1);
	if(ContractEndingOn() && Night==FinalNight) return TEXT("15 OF 15 SIGNED   /   Handover audit complete.");
	if(ContractEndingOn() && Night>=ExtensionNight && Night<RosterLength)
		return FString::Printf(TEXT("ROSTER   /   %d of %d shifts signed. Next shift: %d."),Night,FinalNight,Night+1);
	if(Night==RosterLength && MirrorDriverNight(Night,CalicheNight13Mirror()))
		return TEXT("13 OF 13 SIGNED   /   The day driver signs for the roster under your own punch. He takes it to the county office in your coveralls. Your contract is complete. Further shifts are overtime.");
	if(Night==RosterLength) return TEXT("13 OF 13 SIGNED   /   The relief driver takes the finished roster to the county office. Your contract is complete. Further shifts are overtime.");
	if(Night>RosterLength) return RosterHeading(Night)+TEXT("   /   Signed by relief.");
	return FString::Printf(TEXT("ROSTER   /   %d of %d shifts signed. Next shift: %d."),Night,RosterLength,Night+1);
}
bool FS47MidnightStation::BreakerDue(int32 Night)
{
	// G-13: night 14 loses the shop circuit too (15 already does, 15%4==3).
	return Night%4==3 || Night==RosterLength || ReturnNight(Night,ContractEndingOn());
}
bool FS47MidnightStation::BinKnockNight(int32 Night,bool bEcho) { return Night==3 || (bEcho && Night==7); }
bool FS47MidnightStation::TallClerkNight(int32 Seed,int32 Night,bool bEcho)
{
	return bEcho ? (Night==3 || Night==11) : Night==((uint32(Seed)&1u)?3:11);
}
bool FS47MidnightStation::MirrorDriverNight(int32 Night,bool bMirror) { return bMirror && Night==RosterLength; }
FString FS47MidnightStation::BinAnswer(int32 Night,int32 Punch,bool bEcho)
{
	// The echo repeats the clerk's own night-one orders and punch back from the hopper.
	if(bEcho && Night!=3) return FString::Printf(TEXT("From the bin: “DESK %03d, night desk. Card first, then the county file. Why are you still on?”"),Punch);
	return TEXT("From the bin: “I worked the day shift. Why are the pumps still on?”");
}
void FS47MidnightStation::EchoSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Off=true, On=true;
	for(int32 Night=1;Night<=16;++Night)
	{
		Off&=BinKnockNight(Night,false)==(Night==3) && !MirrorDriverNight(Night,false);
		for(int32 Seed:{46,47}) Off&=TallClerkNight(Seed,Night,false)==(Night==((Seed&1)?3:11));
		On&=BinKnockNight(Night,true)==(Night==3 || Night==7) && MirrorDriverNight(Night,true)==(Night==RosterLength);
		for(int32 Seed:{46,47}) On&=TallClerkNight(Seed,Night,true)==(Night==3 || Night==11);
	}
	const FString Night3=BinAnswer(3,512,true), Night7=BinAnswer(7,512,true), Night7Off=BinAnswer(7,512,false);
	On&=Night3.Contains(TEXT("day shift")) && Night7.Contains(TEXT("DESK 512")) && Night7.Contains(TEXT("night desk"));
	Off&=Night7Off==Night3;
	Check(Off,TEXT("Caliche echo nights off: knock night 3, tall clerk night 3 or 11 by seed, plain night-13 driver"));
	Check(On,TEXT("Caliche echo nights on: knock 3 and 7 with the clerk's punch, tall clerk 3 and 11, night-13 driver mirrors the punch"));
}
FString FS47MidnightStation::NoticeText() const
{
	const auto& S=*State;
	TArray<FString> Notes;
	if(S.RosterNight==3) Notes.Add(TEXT("Yard round: the day driver heard knocking in the blue refuse hopper against the pump-side wall. Check its lid during a quiet minute."));
	else if(BinKnockNight(S.RosterNight,CalicheEchoNights()) || ReturnNight(S.RosterNight,ContractEndingOn())) Notes.Add(TEXT("Yard round: knocking in the blue refuse hopper again. Same wall, same lid as night three. Nobody has emptied it since."));
	if(S.RosterNight==6) Notes.Add(TEXT("Front door sensor is live. If it chirps, check the departing shopper for a receipt."));
	if(S.RosterNight==1)
		Notes.Add(TEXT("First night. Start with a driver's card and the county file. Ask about the run before you bag their groceries."));
	if(S.DeliveryDue)
	{
		if(S.CrateShelved) Notes.Add(TEXT("Receiving: crate on the shelf. Handling fee posted."));
		else if(S.RosterNight>=5) Notes.Add(TEXT("Receiving pays $1.50. Sign the slip beside the west receiving ramp. Take the crate to the backroom bins or the reserve grocery display."));
		else Notes.Add(TEXT("The supply pickup is due at the west receiving door. Sign the prepaid slip on the crate."));
	}
	if(S.ExpectedBadge)
		Notes.Add(S.RosterNight>=4 ? TEXT("Relief check pays $1. Dispatch will call with a badge number. Check the visitor at the service door before you sign or turn them away.")
			: TEXT("Expect relief at the service door. Dispatch will phone the badge number. Write it down before you answer the knock."));
	if(BreakerDue(S.RosterNight))
		Notes.Add(S.BreakerReset ? TEXT("Electrical: shop circuit restored.") : S.RosterNight>=7
			? TEXT("Electrical standby pays $1.25. If the shop goes dark, reset the gray breaker beside the service shutter.")
			: TEXT("The shop relay is overheating. If the lights and terminal go out, use the gray breaker beside the service shutter."));
	if(S.RosterNight>=9) Notes.Add(TEXT("The county UV card reader is in service. Use it to inspect the security print."));
	if(S.RosterNight>=2) Notes.Add(TEXT("County maps come in separate packets. Check for a pump receipt before holding a packet."));
	Notes.Add(TEXT("Service club: look for lost brass tokens beside the shelves, cartons, bin, workshop and pumps. Five buy a spin at the wheel beside this board."));
	Notes.Add(TEXT("Fleet car due before midnight. Note the plate, return the nozzle, and match the carbon when dispatch calls."));
	return FString::Join(Notes,TEXT("\n\n"));
}
int32 FS47MidnightStation::ExtraDutyCents() const
{
	const auto& S=*State;
	const bool RightBadge=S.ExpectedBadge==S.ShownBadge;
	const int32 BadgePay=(S.RosterNight>=4 && S.ExpectedBadge && S.ReliefDecided && S.ReliefAdmitted==RightBadge) ? 100 : 0;
	const int32 BreakerPay=(S.RosterNight>=7 && S.BreakerReset) ? 125 : 0;
	return (S.CrateShelved ? 150 : 0)+BadgePay+BreakerPay+S.Restless.CreditCents() // S5 Restless: last night's thief paid
		+S.Odd.CreditCents(); // S3 Odd: the small one's water (cash) and the singer's tip
}
void FS47MidnightStation::CallCountyVisitor(ES47CountyReply Reply)
{
	if(!State->On || State->RosterNight!=13 || Reply==ES47CountyReply::Unanswered || State->ReliefCalled) return;
	State->CountyVisitor=Reply;
	CallRelief();
}
bool FS47MidnightStation::CountyContactMade() const
{
	return State->CountyVisitor!=ES47CountyReply::Unanswered && State->ReliefDecided;
}
void FS47MidnightStation::CallRelief()
{
	auto& S=*State;
	if((!S.ExpectedBadge && S.CountyVisitor==ES47CountyReply::Unanswered) || S.ReliefCalled) return;
	S.ReliefCalled=true;
	const bool Pickup=S.CountyVisitor==ES47CountyReply::Pickup;
	const bool Watch=S.CountyVisitor==ES47CountyReply::Watch;
	MakeFigure(S.M->Web,S.ReliefWorker,Pickup ? 1 : Watch ? 3 : 0,false);
	S.ReliefWorker.At=XZ(ReliefMark.Aim);
	S.ReliefWorker.Yaw=-90.;
	S.ReliefWorker.Draw(S.M->Player,false);
	const FVector Chest=S.Aim(ReliefMark)+FVector(.11,-.08,-.18);
	S.UniformBadge=S.Prop(TEXT("/Engine/BasicShapes/Cube"),Chest,Watch ? FVector(22,.55,13) : FVector(10,.55,6),TEXT("/Game/Free/Town/gas_station/Materials/M_Paper"));
	S.BadgeNumber=Component<UTextRenderComponent>(S.M->Web);
	S.BadgeNumber->SetText(FText::FromString(Watch ? FString(TEXT("MORA / 86-19")) : FString::Printf(TEXT("C-%d"),Pickup ? 613 : S.ShownBadge)));
	S.BadgeNumber->SetWorldSize(2.5f);
	S.BadgeNumber->SetHorizontalAlignment(EHTA_Center);
	S.BadgeNumber->SetVerticalAlignment(EVRTA_TextCenter);
	S.BadgeNumber->SetTextRenderColor(FColor(34,28,19));
	S.BadgeNumber->SetWorldLocationAndRotation(S47Three::ToUE(Chest+FVector(0,.03,-.005)),FRotator(0,-90,0));
	S.BadgeNumber->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S.Say(Pickup ? TEXT("Dispatch sent the county deputy. Meet the deputy outside the service shutter.")
		: Watch ? TEXT("A woman taps twice on the service shutter, then lowers her voice.") : TEXT("Someone in station uniform is waiting outside the service bay."));
}
bool FS47MidnightStation::ReliefInReach() const
{
	const auto& S=*State;
	return S.On && S.ReliefCalled && !S.ReliefDecided && (S.ReliefWorker.Root.IsValid() || S.ReliefWorker.Static.IsValid()) && S.Faces(ReliefMark);
}
FString FS47MidnightStation::ReliefBadge() const
{
	return FString::Printf(TEXT("Badge on the visitor's uniform: C-%d."),State->ShownBadge);
}
void FS47MidnightStation::DecideRelief(bool bAdmit, bool bHuntAhead)
{
	auto& S=*State;
	if(!ReliefInReach()) return;
	S.ReliefDecided=true;
	S.ReliefAdmitted=bAdmit;
	if(S.UniformBadge.IsValid()) S.UniformBadge->DestroyComponent();
	if(S.BadgeNumber.IsValid()) S.BadgeNumber->DestroyComponent();
	if(S.CountyVisitor!=ES47CountyReply::Unanswered)
	{
		S.ReliefExit=S.Path(S.ReliefWorker.At,Pavement);
		S.Say(S.CountyVisitor==ES47CountyReply::Pickup ? TEXT("The deputy takes the directions and leaves for Elena's pickup.")
			: TEXT("You take Elena's carbon. File it under seal on the shop terminal."));
		return;
	}
	S.ReliefExit=S.Path(S.ReliefWorker.At,bAdmit?BayInside:Pavement);
	S.bReliefCopyStays=bAdmit && bHuntAhead && S.ExpectedBadge && S.ShownBadge!=S.ExpectedBadge && ReliefCopyHunts();
	S.Say(bAdmit?TEXT("You sign the visitor into the service bay. Dispatch will verify the entry."):TEXT("You turn the visitor away and note their badge in the shift book."));
}
FString FS47MidnightStation::PayrollRoster(bool ReadBoard)
{
	auto& S=*State;
	if(ReadBoard) S.bClockChecked=true;
	const FString Other=ReadBoard ? TEXT("   /   No second punch on the drawer sheet.") : FString();
	return FString::Printf(TEXT("Your punch: DESK %03d   /   Cash drawer custodian%s"),S.Punch,*Other);
}

FS47MidnightStation::FYardBinView FS47MidnightStation::YardBinView() const
{
	const auto& S=*State;
	return {int32(S.BinVisit),S.YardLid.IsValid(),S.FoundBinToken,S.HasBinFigure(),S.SpokeAtBin,S.LidAngle,S.BinVisitor.Yaw,S.BinVisitor.Lift,S.BinVisitor.At,S.BinVisitor.DistantEyes[0].IsValid() && S.BinVisitor.DistantEyes[1].IsValid(),
		S.BinVisit==FState::EBin::Watching && S.bWatcherCameraOnly,S.BinPile.Count(),S.BinPile.KindsText()}; // BINPILE: the heap for the co-op guest
}
void FS47MidnightStation::MirrorYardBin(const FYardBinView& View)
{
	auto& S=*State;
	if(!View.Present) { if(S.YardLid.IsValid()) S.ClearYardBin(); S.BinPile.End(); return; } // BINPILE
	const bool Known=S.YardLid.IsValid();
	const auto Last=S.BinVisit;
	const bool WasTaken=S.FoundBinToken;
	const bool HeardAnswer=S.SpokeAtBin;
	S.SpokeAtBin=View.Answered;
	S.InstallYardBin();
	S.BinVisit=static_cast<FState::EBin>(FMath::Clamp(View.Phase,0,4)); S.PoseYardLid(View.Lid); S.FoundBinToken=View.Taken;
	S.BinPile.Mirror(S.BinPileContext(),View.Pile,View.PileKinds); // BINPILE (review 8 Dec): the host's heap under the host's lid
	if(Known && S.M->Audio)
	{
		if(Last==FState::EBin::Rattling && S.BinVisit==FState::EBin::Open) S.M->Audio->Play(TEXT("door_metal"),.42f,S47Three::ToUE(S.AtBin(0,.96,0)),.76f);
		if(Last==FState::EBin::Open && !HeardAnswer && View.Answered) S.PlayBinAnswer();
		if(!WasTaken && View.Taken) S.M->Audio->Beep(1120,.09,.12);
	}
	const bool ShowCoin=!View.Taken && (S.BinVisit==FState::EBin::Open || (S.BinVisit==FState::EBin::Left && View.Lid>10.));
	if(ShowCoin) S.PresentBinToken();
	else if(S.YardCoin.IsValid()) { S.YardCoin->DestroyComponent(); S.YardCoin.Reset(); }
	if(!View.Figure) { if(S.HasBinFigure()) S.BinVisitor.Remove(); return; }
	const bool Moving=S.HasBinFigure() && !S.BinVisitor.At.Equals(View.At,.015);
	// G-05: from night 7 the host's eyes exist only on the station watch, so the partner's main view does not show them either.
	S.bWatcherCameraOnly=View.CameraOnly && S.BinVisit==FState::EBin::Watching;
	if(!S.HasBinFigure()) S.PlaceBinVisitor(View.At,S.BinVisit==FState::EBin::Open);
	for(auto& Eye:S.BinVisitor.DistantEyes) if(Eye.IsValid()) Eye->SetVisibleInSceneCaptureOnly(S.bWatcherCameraOnly);
	S.BinVisitor.At=View.At; S.BinVisitor.Yaw=View.Heading; S.BinVisitor.Lift=View.Lift;
	S.BinVisitor.Draw(S.M->Player,Moving);
}
int32 FS47MidnightStation::YardActionAt(const FVector& Eye,const FVector& Forward) const { return State->BinAction(Eye,Forward); }
FString FS47MidnightStation::YardActionName(int32 Action) { return FState::BinLabel(Action); }
FString FS47MidnightStation::UsePartnerYardBin(int32 Action,const FVector& Eye,const FVector& Forward)
{
	if(!Action || State->BinAction(Eye,Forward)!=Action) return {};
	const FString Feedback=State->ActAtBin(Action);
	State->Say(Feedback);
	return Feedback;
}
#if !UE_BUILD_SHIPPING
bool FS47MidnightStation::YardMarkForTest(int32 Action,FVector& Stand,FVector& Aim) const
{
	const auto& S=*State;
	if(!S.YardLid.IsValid() || Action<1 || Action>3) return false;
	Stand=S.AtBin(1.87,0,.04);
	Aim=Action==1 ? S.AtBin(.20,.95,0) : Action==2 ? S.AtBin(-.34,1.44,-.42) : S.AtBin(.34,.94,.37);
	return true;
}
#endif
void FS47MidnightStation::AdvanceYardBin(int32 ClosedTickets) { State->SetBinOccurrence(State->RosterNight,ClosedTickets); }
void FS47MidnightStation::AdvancePayrollVisit(int32 ClosedTickets)
{
	auto& S=*State;
	if(!S.bExtraScheduled || !S.On || S.bExtraLeft) return;
	if(ClosedTickets>=S.ExtraAtTicket+2)
	{
		S.ExtraPause=0.; S.bExtraLeft=true; S.ExtraRoute.Reset(); return;
	}
	if(S.bExtraPresent || ClosedTickets!=S.ExtraAtTicket) return;
	MakeFigure(S.M->Web,S.ExtraClerk,0,false); // Same station coveralls as the host clerk on the county floor.
	if(!S.ExtraClerk.Root.IsValid() && !S.ExtraClerk.Static.IsValid()) return;
	S.ExtraClerk.At=DoorInside; S.ExtraClerk.Yaw=180.;
	S.ExtraClerk.Draw(S.M->Player,false); S.bExtraPresent=true;
	S.ShowClaimSlip(); S.DrawClaimSlip();
	if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.30f,.At=FVector(DoorInside.X,ShopFloor+1.,DoorInside.Y)});
	S.Say(TEXT("Someone in station coveralls walks past the groceries with a pay slip."));
}

bool FS47MidnightStation::PayrollInReach(UPrimitiveComponent** Target) const
{
	const auto& S=*State;
	if(!S.bExtraPresent || S.bExtraLeft || FVector2D::Distance(S.ExtraClerk.At,XZ(S.M->Player->Pos))>2.45 || !S.AimHitsFigure(S.ExtraClerk)) return false;
	if(Target) *Target=S.ExtraClerk.Rig ? static_cast<UPrimitiveComponent*>(S.ExtraClerk.Rig->Mesh.Get()) : S.ExtraClerk.Static.Get();
	return true;
}

FString FS47MidnightStation::ReadPayrollClaim()
{
	auto& S=*State;
	if(!S.bExtraPresent || S.bExtraLeft) return {};
	S.bExtraMet=true; S.ExtraPause=5.;
	const FVector2D Look=XZ(S.M->Player->Pos)-S.ExtraClerk.At;
	S.ExtraClerk.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Look.Y,Look.X));
	S.ExtraClerk.Draw(S.M->Player,false); S.DrawClaimSlip();
	return FString::Printf(TEXT("“I punched in as DESK %03d. There's a dollar due me for opening the drawer. Sign here.”"),S.Punch);
}

bool FS47MidnightStation::CanHoldPayroll() const { return State->bExtraMet && State->bClockChecked; }

bool FS47MidnightStation::SettlePayroll(bool Pay)
{
	auto& S=*State;
	if(!S.bExtraPresent || !S.bExtraMet || S.bExtraLeft || (!Pay && !CanHoldPayroll())) return false;
	S.PaySlip=Pay ? FState::EPaySlip::Paid : FState::EPaySlip::Held;
	S.bExtraLeft=true; S.ExtraPause=.25; S.ExtraRoute.Reset();
	if(!Pay) { S.ClearCarriedSlip(); S.FileSlipAtBoard(); }
	if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.42f});
	S.Say(Pay ? TEXT("A dollar leaves your drawer. The other clerk folds the signed slip and heads for the door.")
		: TEXT("The duplicate slip is filed on the board. The other clerk leaves empty-handed."));
	return true;
}

int32 FS47MidnightStation::PayrollCost() const { return State->PaySlip==FState::EPaySlip::Paid ? 100 : 0; }
FString FS47MidnightStation::PayrollReport() const
{
	const auto& S=*State;
	if(!S.bExtraMet) return {};
	const TCHAR* Result=S.PaySlip==FState::EPaySlip::Held ? TEXT("duplicate punch held against the original; $0.00 paid")
		: S.PaySlip==FState::EPaySlip::Paid ? TEXT("second opening claim signed; $1.00 removed from drawer")
		: TEXT("second opening claim unsigned; $0.00 paid");
	return FString::Printf(TEXT("Payroll DESK %03d: %s."),S.Punch,Result);
}
bool FS47MidnightStation::ExtraClerkView(FVector2D& At,double& Yaw,bool& Slip) const
{
	const auto& S=*State;
	if(!S.bExtraPresent) return false;
	At=S.ExtraClerk.At; Yaw=S.ExtraClerk.Yaw; Slip=S.PayEnvelope.IsValid();
	return true;
}
bool FS47MidnightStation::TallClerkView(FVector2D& At,double& Heading,bool& Moving) const
{
	const auto& S=*State;
	if(!S.HasDouble()) return false;
	At=S.TallClerk.At; Heading=S.TallClerk.Yaw;
	Moving=S.Double==FState::EDouble::Rushing || S.Double==FState::EDouble::Leaving;
	return true;
}
void FS47MidnightStation::MirrorTallClerk(bool Visible,const FVector2D& At,double Heading,bool Moving)
{
	auto& S=*State;
	if(!S.On) return;
	if(!Visible) { if(S.HasDouble()) S.TallClerk.Remove(); return; }
	if(!S.HasDouble()) { S.PlaceDouble(At); S.DoubleAtDoor(); }
	S.TallClerk.At=At; S.TallClerk.Yaw=Heading; S.TallClerk.Draw(S.M->Player,Moving);
}
int32 FS47MidnightStation::PayrollPunch() const { return State->Punch; }
bool FS47MidnightStation::HeldSlipOnBoard() const { return State->FiledSlipText.IsValid(); }

void FS47MidnightStation::MirrorExtraClerk(bool Visible,const FVector2D& At,double Yaw,bool Slip,int32 Badge,bool Held)
{
	auto& S=*State;
	if((!Held || Badge!=S.Punch) && S.FiledSlipText.IsValid()) S.ClearFiledSlip();
	S.Punch=Badge;
	if(Held && !S.FiledSlipText.IsValid()) S.FileSlipAtBoard();
	if(!Visible) { if(S.bExtraPresent) S.ClearExtraClerk(); return; }
	if(!S.bExtraPresent) { MakeFigure(S.M->Web,S.ExtraClerk,0,false); S.bExtraPresent=true; }
	const bool Moving=!S.ExtraClerk.At.Equals(At,.02);
	S.ExtraClerk.At=At; S.ExtraClerk.Yaw=Yaw; S.ExtraClerk.Draw(S.M->Player,Moving);
	if(Slip) { S.ShowClaimSlip(); S.DrawClaimSlip(); }
	else S.ClearCarriedSlip();
}

int32 FS47MidnightStation::AisleLossCents() const
{
	return (State->AisleLost ? S47Products::Get(ES47Product::Cola).Cents : 0)+State->Restless.LossCents(); // S5 Restless: shrink and a short till
}
void FS47MidnightStation::GoreNextVisitor(bool bCopy) { State->Gore.NextVisitor(bCopy); State->BinPile.NextVisitor(bCopy); } // S2 GORE, BINPILE
int32 FS47MidnightStation::BinPileCents() const { return State->BinPile.FeeCents(); } // BINPILE
S47MidnightBinPile::FCard FS47MidnightStation::BinPileSigned() const { return State->BinPile.SignedCard(); } // BINPILE
int32 FS47MidnightStation::GoreCleanupCents() const { return State->Gore.CleanupCents(); } // S2 GORE
void FS47MidnightStation::Paused() { if(State && State->On) { State->TakeFx.Settle(); State->TakeFreeze(false); /* TAKE-FX: no light or white over a paper */ State->Gore.Quiet(); State->Turn.Settle(); State->Glimpse.Settle(); if(State->DeskRadioReceiver) State->DeskRadioReceiver->Muffle=.78; if(State->DeathAnim.Falling()) State->DeathAnim.StepFalls(1./60.); } } // DEATHANIM: a fall finishes under a paper // S1 TrueForm + S2 GORE (D319), S6 Glimpses
FString FS47MidnightStation::EventsReport() const
{
	const auto& S=*State;
	TArray<FString> Entries;
	if(S.SawBinVisitor) Entries.Add(S.RosterNight<3 ? TEXT("Yard round: pale figure seen on the forecourt.") :
		FString::Printf(TEXT("Yard round: opened the refuse lid. %s %s"),S.SpokeAtBin ? (S.RosterNight!=3 && CalicheEchoNights() ? TEXT("Occupant answered in my words, with my punch.") : TEXT("Occupant answered in the day clerk’s voice.")) : TEXT("No conversation."),
		S.FoundBinToken ? TEXT("One service token recovered; no till payment.") : TEXT("No token recovered.")));
	// G-05: the eyes after night three have their own line; nights 1 and 2 keep the d312 line above.
	if(S.SawWatcher && S.RosterNight>3 && WatcherNights())
		Entries.Add(FString::Printf(TEXT("Yard round: two red points %s. %s"),*WatcherPlace(S.WatcherStep,S.bWatcherCameraOnly),
			S.bWatcherCameraOnly ? TEXT("Only the station watch showed them.") : TEXT("They were looking back.")));
	if(S.Waste==FState::EWaste::Disposed) Entries.Add(TEXT("Closing cleanup: tied bag emptied into the pump-side refuse container."));
	else if(S.Binned) Entries.Add(TEXT("Closing cleanup: aisle clear. Outdoor trash run pending."));
	if (S.AisleReturned) Entries.Add(TEXT("Door check: one cola returned to stock. No sale or shortage."));
	else if (S.AisleLost) Entries.Add(FString::Printf(TEXT("Door check: one cola left unpaid. Stock shortage $%d.%02d."),S47Products::Get(ES47Product::Cola).Cents/100,S47Products::Get(ES47Product::Cola).Cents%100)); // S5 Restless: the cola alone, not the restless losses AisleLossCents now adds
	if(const FString Skin=S.Turn.ReportLine(); !Skin.IsEmpty()) Entries.Add(Skin); // S1 TrueForm
	Entries.Append(S.Restless.ReportLines()); // S5 Restless
	if(const FString Seen=S.Glimpse.ReportLine(); !Seen.IsEmpty()) Entries.Add(Seen); // S6 Glimpses
	Entries.Append(S.Odd.ReportLines()); // S3 Odd
	if(S.SawDouble) Entries.Add(S.DoubleContact ? TEXT("After the outage: the second uniform rushed me and made contact.")
		: S.RousedDouble ? TEXT("After the outage: the second uniform rushed when I fired.")
		: TEXT("After the outage: a tall clerk stood inside the entrance. No transaction."));
	if(S.DeliveryDue)
	{
		if(S.SlipSigned) Entries.Add(TEXT("Supply manifest: clerk signed for one crate of shop stock, prepaid. Nothing charged to the till."));
		else Entries.Add(S.Unloaded ? TEXT("Supply manifest: one prepaid crate delivered; slip still on its lid.") : TEXT("Supply manifest: pickup has not delivered yet."));
		if(S.RosterNight>=5) Entries.Add(S.CrateShelved ? TEXT("Handling: crate shelved, $1.50 earned.") : TEXT("Handling: crate not shelved, $0.00."));
	}
	if(S.ExpectedBadge)
	{
		if(!S.ReliefDecided) Entries.Add(S.ReliefCalled ? TEXT("Relief register: visitor unverified at the service door.") : TEXT("Relief register: dispatch has not called."));
		else if(S.ExpectedBadge==S.ShownBadge) Entries.Add(S.ReliefAdmitted ? TEXT("Relief register: authorized clerk signed in.") : TEXT("Relief register: authorized clerk turned away."));
		else Entries.Add(S.ReliefAdmitted ? TEXT("Relief register: an alien in station uniform gained access.") : TEXT("Relief register: alien copy identified and turned away."));
	}
	if(BreakerDue(S.RosterNight) && S.RosterNight>=7)
		Entries.Add(S.BreakerReset ? TEXT("Electrical: service restored, $1.25 earned.") : TEXT("Electrical: no repair posted."));
	if(S.RosterNight>=4)
	{
		const int32 Duty=ExtraDutyCents();
		Entries.Add(FString::Printf(TEXT("Total extra duty posted to till: $%d.%02d."),Duty/100,Duty%100));
	}
	if (S.GroceryCost)
	{
		int GroceryRevenue=0,Returned=0;
		for(int Row=0;Row<3;++Row)
		{
			GroceryRevenue+=S.Retail.PaidRows()[Row]*StockProduct(Row).Cents;
			Returned+=S.Retail.ReturnedRows()[Row];
		}
		Entries.Add(FString::Printf(TEXT("This shift's grocery receipts: $%d.%02d. Returned to stock after declined sales: %d units."),GroceryRevenue/100,GroceryRevenue%100,Returned));
	}
	Entries.Add(FString::Printf(TEXT("Grocery display: %d units picked, %d picked from the reserve, %d cartons shelved."),S.DisplaySales,S.ReserveSales,S.Retail.CompletedCartons()));
	if (const FString Sections=SectionReport(); !Sections.IsEmpty()) Entries.Add(Sections);
	for (const FString& Note:S.StockoutNotes) Entries.Add(Note);
	if (S.Incidents>0)
		Entries.Add(FString::Printf(TEXT("Incident cleanup: %d/%d cleared to waste; checkout tiles %s."),
			S.DisposedIncidents,S.Incidents,S.WipedThrough==S.Incidents ? TEXT("dry") : TEXT("still stained")));
	if(S.BrokenDoor!=INDEX_NONE) Entries.Add(FString::Printf(TEXT("%s breached. Temporary braces fitted %d, splintered %d."),
		S.BrokenDoor==0 ? TEXT("Front door") : TEXT("Service shutter"),S.FittedBraces,S.SplinteredBraces));
	if(S.Crew.Closed) Entries.Add(S.Crew.Outcome);
	if(const FString Blood=S.Gore.Report(); !Blood.IsEmpty()) Entries.Add(Blood); // S2 GORE
	if(const FString Heap=S.BinPile.ReportLine(); !Heap.IsEmpty()) Entries.Add(Heap); // BINPILE
	return FString::Join(Entries,TEXT("\n"));
}
bool FS47MidnightStation::SidearmInReach() const
{
	const auto& S=*State;
	if(!S.On || !S.Sidearm.IsValid() || !S.Faces(SidearmMark)) return false;
	const FVector Aim=S47Three::ToUE(SidearmMark.Aim)-S.M->Player->EyeUE();
	return FVector::DotProduct(Aim.GetSafeNormal(),S.M->Player->ForwardUE())>.98;
}
void FS47MidnightStation::TakeSidearm()
{
	auto& S=*State;
	if(S.HoldingSidearm || !SidearmInReach()) return;
	if(S.Hand!=EHand::Empty)
	{
		S.Say(TEXT("Put the load down to take the station pistol.")); return;
	}
	auto* Camera=S.M->Player->FindComponentByClass<UCameraComponent>();
	if(!Camera) return;
	auto* Model=S.Sidearm.Get();
	const FBox Bounds=Model->GetStaticMesh()->GetBoundingBox();
	const FVector Size=Bounds.GetSize();
	const double K=23./FMath::Max(1.,Size.GetMax());
	const FRotator Held(0,Size.Y>Size.X?-90.:0.,0);
	S.TrayTransform = Model->GetComponentTransform();
	Model->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
	Model->SetRelativeTransform(FTransform(Held,FVector(38,20,-16)-Held.RotateVector(Bounds.GetCenter()*K),FVector(K)));
	Model->SetCastShadow(false);
	S.HoldingSidearm=true; S.Holstered=false; Model->SetVisibility(true);
	if(S.M->Audio)
	{
		TArray<uint8> Bytes;
		const FString Sample=FPaths::ProjectContentDir()/TEXT("DevWaves/Audio/shot_body.wav");
		if(FFileHelper::LoadFileToArray(Bytes,*Sample,FILEREAD_Silent))
			if(auto Buffer=S47Wa::DecodeWav(Bytes)) S.M->Audio->Buf.Add(TEXT("midnight:pistol"),Buffer);
	}
	S.Say(S47Gamepad::Hint(TEXT("Station pistol. Left mouse to fire, R to reload."),TEXT("Station pistol. RT to fire, LB to reload.")) + FString::Printf(TEXT(" %s to serve or put it back."), *S47Keys::Said(TEXT("use"))));
}
void FS47MidnightStation::ReturnSidearm()
{
	auto& S = *State;
	if (!HasSidearm() || !SidearmInReach()) return;
	S.Sidearm->AttachToComponent(S.M->Web->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	S.Sidearm->SetWorldTransform(S.TrayTransform);
	// MODEL-LIFT A: the pose saved when it was taken may be the other setting's (the switch or the counter flipped while it was in hand)
	S47CalicheLift::Repose(S.Sidearm.Get());
	S.Sidearm->SetCastShadow(true);
	S.HoldingSidearm = false; S.Holstered=false; S.Sidearm->SetVisibility(true);
	S.ReloadTime = 0.;
	S.Say(TEXT("Station pistol returned to the tray."));
}

bool FS47MidnightStation::StartReload()
{
	auto& S = *State;
	if (!Armed()) return false;
	const int32 Cap=MaxRounds();
	if (S.Cartridges < Cap && S.ReloadTime <= 0.)
	{
		S.ReloadTime = 2.3;
		S.Say(TEXT("Reloading the station pistol..."));
	}
	return true;
}

bool FS47MidnightStation::HasSidearm() const { return State->On && State->HoldingSidearm; }
FString FS47MidnightStation::PaperPrompt(bool Available,UPrimitiveComponent** Target) const
{
	if(State->WashroomRolls.Holding()) return TEXT("Set down paper roll   /   Fire to toss");
	if(!Available || !HandsFreeForCarrier()) return {};
	const int32 Index=State->WashroomRolls.AimedAt(State->M);
	if(Index==INDEX_NONE) return {};
	if(Target) *Target=State->WashroomRolls.Mesh(Index);
	return TEXT("Pick up paper roll");
}
bool FS47MidnightStation::UsePaper(bool Available)
{
	if(State->WashroomRolls.Holding()) { State->WashroomRolls.Release(State->M,false); State->Hand=EHand::Empty; return true; }
	if(!Available || !HandsFreeForCarrier()) return false;
	const int32 Index=State->WashroomRolls.AimedAt(State->M);
	if(Index==INDEX_NONE) return false;
	State->Carry(EHand::PaperRoll);
	State->WashroomRolls.PickUp(State->M,Index);
	return true;
}
bool FS47MidnightStation::TossPaper()
{
	if(!State->WashroomRolls.Holding()) return false;
	State->WashroomRolls.Release(State->M,true);
	State->Hand=EHand::Empty;
	return true;
}
#if !UE_BUILD_SHIPPING
UPrimitiveComponent* FS47MidnightStation::PaperForTest(int32 Index) const { return State->WashroomRolls.Mesh(Index); }
#endif

FString FS47MidnightStation::HeldItemLabel() const
{
	switch (State->Hand)
	{
		case EHand::StockPack:
		{
			const int32 Row=State->Retail.CarriedRow();
			return Row>=0 && Row<UE_ARRAY_COUNT(StockDisplay) ? FString(StockProduct(Row).Name).ToUpper() : TEXT("PACK");
		}
		case EHand::PaperRoll: return TEXT("ROLL");
		case EHand::Mop: return TEXT("MOP");
		case EHand::Carton: return TEXT("CARTON");
		case EHand::Trash: return TEXT("TRASH");
		case EHand::TrashBag: return TEXT("TRASH BAG");
		case EHand::FleetCase: return TEXT("CASE");
		case EHand::Sensor: return TEXT("ALARM");
		case EHand::SupplyCrate: return TEXT("CRATE");
		case EHand::GroceryCrate: return StockProduct(State->HeldGrocery).Name;
		case EHand::IncidentSack: return TEXT("SACK");
		case EHand::BraceSlat: return TEXT("SLAT");
		case EHand::SectionCarton: return FString(FState::SectionLabel(State->HeldSection))+TEXT(" CARTON");
		case EHand::Empty: return TEXT("HANDS");
	}
	return TEXT("HANDS");
}
int32 FS47MidnightStation::TrafficTowedCars() const { return State->On && State->Traffic ? State->Traffic->CarsTowed() : 0; } // PLAY-1208
bool FS47MidnightStation::CarryingBody() const { return State->Gore.CarryingBody(); } // PLAY-1208
bool FS47MidnightStation::HandsFreeForCarrier() const { return State->Hand==EHand::Empty && !Armed() && !State->Turn.Carrying() && !State->Gore.CarryingBody(); } // S1 TrueForm: not with the skin; PLAY-1208: nor a body
void FS47MidnightStation::OpenAnimalTransferDoor() { State->Front(true); }
bool FS47MidnightStation::Armed() const { return HasSidearm() && !State->Holstered; }
bool FS47MidnightStation::SelectBelt(bool bDraw)
{
	auto& S=*State;
	if(!HasSidearm()) return false;
	if(bDraw && S.Hand!=EHand::Empty)
	{
		S.Say(TEXT("Finish carrying the load before using the belt.")); return true;
	}
	if(bDraw && S.Gore.CarryingBody()) { S.Say(TEXT("Put the body down before using the belt.")); return true; } // PLAY-1208
	if(Armed()==bDraw) return true;
	S.Holstered=!bDraw;
	if(S.Sidearm.IsValid()) S.Sidearm->SetVisibility(bDraw);
	if(!bDraw) S.ReloadTime=0.;
	S.Say(bDraw ? TEXT("Sidearm ready.") : TEXT("Belt secured. Hands free.")); return true;
}
int32 FS47MidnightStation::Rounds() const { return State->Cartridges; }
bool FS47MidnightStation::FireSidearm()
{
	auto& S=*State;
	if(!Armed() || S.Caught) return false; // TAKE-FX: no shot from a clerk who is being taken
	if (S.ReloadTime > 0.) return false;
	if(!S.Cartridges)
	{
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"));
		S.Say(S47Gamepad::Hint(TEXT("Empty. Press R to reload."),TEXT("Empty. Press LB to reload.")));
		return false;
	}
	--S.Cartridges;
	if(S.M->Audio) S.M->Audio->Sfx(S.M->Audio->Buf.Contains(TEXT("midnight:pistol"))?TEXT("midnight:pistol"):TEXT("metalTap"));
	if(S.M->Player->bHeadMotion) S.M->Player->Shake=FMath::Max(.18,S.M->Player->Shake);
	if(S.HitDouble()) return false;
	if(S.Odd.Shot()) return false; // S3 Odd: the hairy one bellows and goes
	if((S.BinVisit==FState::EBin::Watching || S.BinVisit==FState::EBin::Open) && S.HasBinFigure()
		&& !(S.BinVisit==FState::EBin::Watching && S.bWatcherCameraOnly) && S.SideTargetFirst(S.BinVisitor))
	{
		if(S.BinVisit==FState::EBin::Watching) S.NoteWatcherSeen(false); else S.SawBinVisitor=true;
		S.RunFromBin(); return false;
	}
	if(AtCounter() && S.AimHitsFigure(S.Patron)) return true;
	const FVector2D From=XZ(S.M->Player->Pos);
	{ // S1 TrueForm + S2 GORE (D319): a shot form bleeds black-green and recoils as the hunter does, then goes without its strike
		FVector2D FormAt; double FormHeight=0.;
		if(S.Turn.Target(FormAt,FormHeight))
		{
			FFigure Probe; Probe.At=FormAt; Probe.Stature=FMath::Max(.5,FormHeight/1.85);
			if(S.AimHitsFigure(Probe))
			{
				S.Gore.FigureHit(FormAt,S.M->Player->GroundAt(FormAt.X,FormAt.Y,ShopFloor),FormHeight*.72,FVector(From.X,S.M->Player->FloorY+S.M->Player->Eye,From.Y));
				S.Turn.Shot();
				if(S.Threats) { S.HasLast=true; S.LastSeen=From; S.Lost=0.; }
				return false;
			}
		}
	}
	const bool HighNear=S.Threats && !S.Turn.HoldsHunter() && FVector2D::Distance(S.Alien.At,From)<20.; // S1 TrueForm: not while held inside the customer
	const bool LowNear=S.Threats && S.Duo && FVector2D::Distance(S.Leaper.At,From)<20.;
	if(HighNear || LowNear)
	{
		if(HighNear)
		{
			S.ListenForBell=0.; S.InspectVent=false; S.VentCheck=0.;
			S.HasLast=true; S.LastSeen=From; S.Lost=0.; S.Repath=0.;
		}
		if(LowNear) { S.LastShot=From; S.SearchShot=5.; S.CrawlRepath=0.; }
		double HighDepth=0., LowDepth=0.;
		const bool High=HighNear && S.AimHitsFigure(S.Alien,&HighDepth);
		const bool Low=LowNear && S.AimHitsFigure(S.Leaper,&LowDepth);
		if(Low && (!High || LowDepth<HighDepth))
		{
			S.Gore.FigureHit(S.Leaper.At,S.M->Player->GroundAt(S.Leaper.At.X,S.Leaper.At.Y,ShopFloor),.45,FVector(From.X,S.M->Player->FloorY+S.M->Player->Eye,From.Y)); // S2 GORE
			S.Leap=ELeap::Recover; S.LeapTime=2.; S.Leaper.Lift=0.; S.Leaper.Draw(S.M->Player,false);
			S.Say(FString::Printf(TEXT("The low one tumbles away. %d rounds left."),S.Cartridges)); return false;
		}
		if(High && !S.GazeHeld)
		{
			S.Gore.FigureHit(S.Alien.At,S.M->Player->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor),1.45,FVector(From.X,S.M->Player->FloorY+S.M->Player->Eye,From.Y)); // S2 GORE
			S.ShotStun=1.5;
			if(CVarCalicheHuntTension.GetValueOnGameThread()!=0) S.AgitatedTime=8.;
			S.Say(FString::Printf(TEXT("It recoils, then turns toward the report. %d rounds left."),S.Cartridges));
			return false;
		}
		if(CVarCalicheHuntTension.GetValueOnGameThread()!=0)
		{
			S.AgitatedTime=8.;
			if(S.M->Audio) S.M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.52f,.Rate=.55f,.At=FVector(S.Alien.At.X,ShopFloor+1.4,S.Alien.At.Y)});
		}
		S.Say(FString::Printf(TEXT("The report drew its attention. %d rounds left."),S.Cartridges));
	}
	else S.Say(FString::Printf(TEXT("Shot missed. %d rounds left."),S.Cartridges));
	return false;
}
FS47MidnightStation::FShopperView FS47MidnightStation::ShopperView() const
{
	const auto& S=*State;
	FShopperView View{S.ShopperSerial,S.ShopperRole,int32(S.Visitor),S.Patron.At,S.Patron.Yaw,S.CarryPivot.IsValid(),S.LastPackedStock};
	View.Look=S.ShopperLook; // LOCALS40
	return View;
}
void FS47MidnightStation::MirrorShopper(const FShopperView& View)
{
	auto& S=*State;
	const EVisitor Phase=EVisitor(FMath::Clamp(View.Phase,int32(EVisitor::Away),int32(EVisitor::Leaving)));
	if(!S.On) return;
	if(Phase==EVisitor::Away || S.ShopperSerial!=View.Serial)
	{
		S.DriverSpeech.Stop(); S.ClearCarry(); S.Patron.Remove(); S.ShopperSerial=View.Serial;
	}
	if(Phase!=EVisitor::Away)
	{
		if(!S.Patron.Root.IsValid() && !S.Patron.Static.IsValid())
		{
			MakeFigure(S.M->Web,S.Patron,FMath::Clamp(View.Role,0,7),false);
			if(View.Look>=0) S47MidnightLocals40::Dress(S.M->Web,S.Patron.Root.Get(),S.Patron.Rig?S.Patron.Rig->Mesh.Get():nullptr,S.Patron.Static.Get(),View.Look,S.Patron.Stature); // LOCALS40: the host's parts on the guest's figure
		}
		if(View.Carrying && !S.CarryPivot.IsValid() && !View.Bag.IsEmpty())
		{
			const bool LateJoin=S.DisplayedCount==INDEX_NONE;
			if(LateJoin)
			{
				TArray<FS47CheckoutLine> Lines;
				for (ES47Product Product:View.Bag) Lines.Add({Product,true});
				DrawBasket(Lines,FString());
			}
			S.DisplayedCount=View.Bag.Num();
			S.Visitor=EVisitor::Waiting;
			HandOverGroceries();
			if(LateJoin) { S.Patron.At=View.Position; S.CarryBag(.33); S.ClearBasket(); }
		}
		const bool Moving=!S.Patron.At.Equals(View.Position,.02);
		S.Patron.At=View.Position; S.Patron.Yaw=View.Heading; S.Patron.Draw(S.M->Player,Moving);
	}
	S.Visitor=Phase;
}
void FS47MidnightStation::MirrorSidearm(bool OnTray)
{
	if(State->Sidearm.IsValid()) State->Sidearm->SetVisibility(OnTray);
}
int32 FS47MidnightStation::WashFixtureAt(const FVector& Eye,const FVector& Forward) const {return State->Backrooms.FixtureAtView(Eye,Forward);}
FString FS47MidnightStation::WashFixturePrompt(int32 I) const {return State->Backrooms.FixturePrompt(I);}
bool FS47MidnightStation::UseWashFixture(int32 I,const FVector& Eye,const FVector& Forward)
{
	return WashFixtureAt(Eye,Forward)==I && State->Backrooms.RunFixture(I);
}
int32 FS47MidnightStation::RunningWashFixtures() const {return State->Backrooms.RunningFixtures();}
void FS47MidnightStation::MirrorWashFixtures(int32 Mask){State->Backrooms.MirrorFixtures(Mask);}
int32 FS47MidnightStation::WashroomDoors() const { return State->Backrooms.DoorBits(); }
void FS47MidnightStation::MirrorWashroomDoors(int32 Bits) { State->Backrooms.MirrorDoors(Bits); }
int32 FS47MidnightStation::WashroomDoorAtView(const FVector& Eye,const FVector& Forward) const
{
	return State->On ? State->Backrooms.FacingDoor(Eye,Forward) : INDEX_NONE;
}
bool FS47MidnightStation::SetPartnerWashroomDoor(int32 Index,bool Open,const FVector& Eye,const FVector& Forward)
{
	auto& S=*State;
	if(Index<0 || Index>=FS47MidnightBackrooms::DoorCount || WashroomDoorAtView(Eye,Forward)!=Index) return false;
	const FVector Host=S.M->Player->Pos, Guest=S47Three::ToThree(Eye);
	if(!S.Backrooms.SetDoor(Index,Open,FVector2D(Guest.X,Guest.Z),TOptional<FVector2D>(FVector2D(Host.X,Host.Z)),true)) return false; // EASY-USE: by the guest's hand
	S.Repath=0.; S.HuntPath.Reset(); S.CrawlRepath=0.; S.CrawlPath.Reset();
	return true;
}
void FS47MidnightStation::MirrorPower(bool Powered) { if(State->On) State->SetCircuit(Powered); }
void FS47MidnightStation::ReliefInput(double Height,double Yaw,double Pitch,bool Use)
{
	auto& S=*State;
	S.RemoteEye=Height; S.RemoteYaw=Yaw; S.RemotePitch=Pitch; S.RemoteUse=Use; S.RemoteUpdate=FPlatformTime::Seconds();
}
bool FS47MidnightStation::TeamHunt() const { return State->Crew.Active; }
bool FS47MidnightStation::CrewUnable(int32 Who) const { return State->Crew.Active && State->Crew.Clerk[Who].Condition!=ES47ClerkCondition::Working; }
bool FS47MidnightStation::GuestDown() const { return CrewUnable(1); }
FString FS47MidnightStation::CrewPrompt(int32 Who) const
{
	const auto& S=*State;
	if(!S.Crew.Active) return {};
	if(S.Crew.Clerk[Who].Condition!=ES47ClerkCondition::Working) return S.Crew.Readout(Who);
	if(S.MirroredGuest && Who==1 && S.Crew.Clerk[0].Condition==ES47ClerkCondition::Down)
	{
		const auto At=S.Partner.At;
		const FVector Target=S47Three::ToUE(At.X,S.M->Player->GroundAt(At.X,At.Y,ShopFloor)+.63,At.Y);
		const auto Delta=Target-S.M->Player->EyeUE();
		FHitResult Hit;
		if(Delta.Size()<235. && FVector::DotProduct(Delta.GetSafeNormal(),S.M->Player->ForwardUE())>.62
			&& (!S.VisibleHit(S.M->Player->EyeUE(),Target,Hit,true) || Hit.Distance+15.>=Delta.Size()))
			return TEXT("Hold use to help your colleague to their feet");
	}
	else if(S.InHelpingReach(Who)) return TEXT("Hold use to help your colleague to their feet");
	return {};
}
FS47MidnightCrewView FS47MidnightStation::CrewView() const
{
	const auto& S=*State;
	return {S.Crew,S.Alien.At,S.Alien.Yaw,S.ChasingGuest,S.Alien.Root.IsValid() || S.Alien.Static.IsValid()};
}
void FS47MidnightStation::MirrorCrew(const FS47MidnightCrewView& View)
{
	auto& S=*State;
	const bool WasActive=S.Crew.Active;
	S.MirroredGuest=true; S.Crew=View.Status; S.ChasingGuest=View.TargetGuest;
	if(S.Crew.Active && View.TrackerVisible)
	{
		if(!S.Alien.Root.IsValid() && !S.Alien.Static.IsValid()) MakeFigure(S.M->Web,S.Alien,0,true);
		const bool Moving=!S.Alien.At.Equals(View.Tracker,.025);
		S.Alien.At=View.Tracker; S.Alien.Yaw=View.Heading; S.Alien.Draw(S.M->Player,Moving);
	}
	else if(WasActive) S.Alien.Remove();
	S.ApplyClerkCondition(1);
}
#if !UE_BUILD_SHIPPING
void FS47MidnightStation::PlaceTrackerForCrewTest(int32 Target)
{
	auto& S=*State;
	if(!S.Crew.Active || (!S.Alien.Root.IsValid() && !S.Alien.Static.IsValid())) return;
	if (Target == INDEX_NONE)
	{
		// Between the two arranged injuries, resume the live patrol from the rear yard.
		FVector Stand, Aim;
		if (!ensure(Anchor(TEXT("BackYard"), Stand, Aim))) return;
		S.Alien.At = XZ(Stand);
	}
	else
	{
		const auto At=S.CrewPosition(Target);
		S.Alien.At=At+(At-S.CrewPosition(1-Target)).GetSafeNormal()*.44;
	}
	S.HasLast=false; S.HuntPath.Reset(); S.Repath=0.; S.Alien.Draw(S.M->Player,false);
}
bool FS47MidnightStation::VisibleTrackerForCrewTest() const
{
	const auto& F=State->Alien;
	return (F.Rig && F.Rig->Mesh.IsValid() && F.Rig->Mesh->IsVisible()) || (F.Static.IsValid() && F.Static->IsVisible());
}
void FS47MidnightStation::FacePartnerForCrewTest() const
{
	auto& S=*State;
	const auto At=S.Partner.At;
	const FVector Target=S47Three::ToUE(At.X,S.M->Player->GroundAt(At.X,At.Y,ShopFloor)+.63,At.Y);
	const auto D=Target-S.M->Player->EyeUE();
	S.M->Player->Yaw=FMath::Atan2(-D.X,-D.Y); S.M->Player->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
}
#endif
void FS47MidnightStation::ClearPartner()
{
	auto& S=*State;
	if(S.RemotePresent && S.Crew.Active && !S.MirroredGuest) { S.Crew.Disconnect(); S.RemoteUse=false; }
	S.RemotePresent=false;

	S.Partner.Remove();
	if(S.M->Web) S.M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:partner");});
}
FVector2D FS47MidnightStation::GuestCounterSpot() { return XZ(GoodsMark.Stand); }
void FS47MidnightStation::ShowPartner(const FVector2D& At,double Yaw,double Pitch,bool bGuest)
{
	auto& S=*State;
	if(!S.On) return;
	if(!S.Partner.Root.IsValid() && !S.Partner.Static.IsValid()) MakeFigure(S.M->Web,S.Partner,bGuest ? 1 : 0,false);
	const bool Walking=!S.Partner.At.Equals(At,.025);
	if(bGuest)
	{
		const double Now=FPlatformTime::Seconds();
		S.RemotePace=S.RemotePresent ? FVector2D::Distance(S.Partner.At,At)/FMath::Max(.03,Now-S.RemoteUpdate) : 0.;
		S.RemotePresent=true;
	}

	S.Partner.At=At;
	S.Partner.HeadPitch=Pitch;
	S.Partner.Yaw=-90.-FMath::RadiansToDegrees(Yaw);
	S.Partner.Draw(S.M->Player,Walking);
	auto& Rects=S.M->Web->CollidersMutable(TEXT("road"));
	const FString Id(TEXT("midnight:partner"));
	FS47Rect* R=Rects.FindByPredicate([&](const FS47Rect& Rect){return Rect.Id==Id;});
	if(!R) { R=&Rects.AddDefaulted_GetRef(); R->Id=Id; }
	R->MinX=At.X-.19; R->MaxX=At.X+.19; R->MinZ=At.Y-.19; R->MaxZ=At.Y+.19;
}
bool FS47MidnightStation::CanWalkPartner(const FVector2D& From,const FVector2D& To) const
{
	const auto& S=*State;
	auto InClerkArea=[&](const FVector2D& Point) {
		const bool RescueYard=S.Crew.Active && Point.X>=7970. && Point.X<=7996. && Point.Y>=2052. && Point.Y<=2089.;
		return RescueYard || FS47MidnightBackrooms::InWorkArea(Point);
	};
	if(!S.On || !FMath::IsFinite(To.X) || !FMath::IsFinite(To.Y) || !InClerkArea(To)) return false;
	// Short samples keep a diagonal network update inside the actual contiguous assignment.
	const int32 Steps=FMath::CeilToInt(FVector2D::Distance(From,To)/.12);
	for(int32 I=1;I<=Steps;++I)
	{
		const FVector2D At=FMath::Lerp(From,To,double(I)/Steps);
		if(!InClerkArea(At) || !S.M->Player->Walkable(At.X,At.Y)) return false;
	}
	const double Floor=S.M->Player->GroundAt(From.X,From.Y,ShopFloor);
	const double ClerkRadius=S.M->Player->Radius;
	TArray<FS47Rect> Blockers;
	for(const FS47Rect& R:S.M->Web->Colliders())
		if(R.bEnabled && R.MaxX>=FMath::Min(From.X,To.X)-ClerkRadius && R.MinX<=FMath::Max(From.X,To.X)+ClerkRadius
			&& R.MaxZ>=FMath::Min(From.Y,To.Y)-ClerkRadius && R.MinZ<=FMath::Max(From.Y,To.Y)+ClerkRadius)
			Blockers.Add(R);
	Blockers.RemoveAll([Floor](const FS47Rect& R){return R.Id==TEXT("midnight:partner") || Floor<R.MinY || Floor>R.MaxY;});
	// MOVE coordinates are rounded to 0.001 m. A walker sliding on a wall may arrive
	// half a millimetre inside its expanded rectangle after serialization.
	if(!FS47ThreatNavigation::SegmentClearOnGrid(From,To,Blockers,ClerkRadius,.001)) return false;
	const FVector2D Host=XZ(S.M->Player->Pos);
	const auto Nearest=FMath::ClosestPointOnSegment2D(Host,From,To);
	const double StartDistance=FVector2D::Distance(Host,From);
	const bool LeavingOverlap=StartDistance<=.46 && Nearest.Equals(From,.002) && FVector2D::Distance(Host,To)>StartDistance;
	return FVector2D::Distance(Host,Nearest)>.46 || LeavingOverlap;
}
void FS47MidnightStation::MirrorBasket(const FString& Id,TConstArrayView<FS47CheckoutLine> Lines,const FString& Total)
{
	auto& S=*State;
	if (!S.On) return;
	const bool Rebuilding=S.MirroredTicket!=Id;
	if (Rebuilding) S.ClearBasket();
	S.MirroredTicket=Id;
	if (Id.IsEmpty()) return;
	DrawBasket(Lines,Total);
	if (Rebuilding) S.BagGroceries(.33);
}
void FS47MidnightStation::StepCountyFloor(double Dt)
{
	State->Backrooms.StepFixtures(Dt);
	auto& S=*State;
	if(!S.On) return;
	if(Dt>0) S.TakeFx.Step(Dt); // TAKE-FX: the host's takes, mirrored here (MirrorTakeFx)
	S.DriverSpeech.Step(Dt);
	if(S.BinVisit==FState::EBin::Rattling && (S.BinKnock-=Dt)<=0.)
	{
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.53f,.Rate=.82f,.At=S.AtBin(0,.95,0)});
		S.BinKnock=8.;
	}
	S.BagGroceries(Dt);
	if(S.Visitor==EVisitor::Leaving) S.CarryBag(Dt);
	if(S.Visitor==EVisitor::Waiting) S.Patron.Draw(S.M->Player,false);
}

#if !UE_BUILD_SHIPPING
bool FS47MidnightStation::AimForCountyPair(int32 Slot) const
{
	const auto& S=*State;
	if(!AtCounter()) return false;
	FVector Target=S47Three::ToUE(RegisterKeys.Aim);
	if(Slot!=INDEX_NONE)
	{
		if(Slot<0 || Slot>=UE_ARRAY_COUNT(S.Groceries) || !S.Groceries[Slot].Mesh.IsValid() || !S.Groceries[Slot].Position.IsType<FState::FOnBelt>()) return false;
		Target=S.Groceries[Slot].Mesh->Bounds.Origin;
	}
	const auto D=Target-S.M->Player->EyeUE();
	S.M->Player->Yaw=FMath::Atan2(-D.X,-D.Y);
	S.M->Player->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
	return true;
}
bool FS47MidnightStation::PackedItemForTest(int32 Slot) const
{
	if(Slot<0 || Slot>=UE_ARRAY_COUNT(State->Groceries)) return false;
	const auto& Item=State->Groceries[Slot];
	const FVector Center=S47Three::ToUE(BagBottom+FVector((Slot-1)*.052,.10+Slot*.025,0));
	return !Item.Position.IsType<FState::FOnBelt>() && Item.Mesh.IsValid() && Item.Mesh->IsVisible() && FVector::Distance(Item.Mesh->Bounds.Origin,Center)<25.;
}
bool FS47MidnightStation::PartnerVisibleForTest() const
{
	const auto& F=State->Partner;
	return (F.Rig && F.Rig->Mesh.IsValid() && F.Rig->Mesh->IsRegistered() && F.Rig->Mesh->IsVisible())
		|| (F.Static.IsValid() && F.Static->IsRegistered() && F.Static->IsVisible());
}
#endif
// ---- S5 Restless (s47.caliche.Restless) ----
void FS47MidnightStation::RestlessVisit(bool bCopy)
{
	auto& S=*State;
	if(S.On) S.Restless.Visit(S.RestlessFloor,bCopy,S.ShopperSerial);
}
// Not gated on the switch: a customer already walking out when it is turned off must still close the ticket (review 8 Dec).
bool FS47MidnightStation::RestlessWalkoutDue() const { return State->On && State->Restless.WalkoutDue(); }
FS47RestlessCard FS47MidnightStation::RestlessSigned() const { return State->Restless.SignedCard(); }
#if !UE_BUILD_SHIPPING
int32 FS47MidnightStation::ProbeRestlessForTest(double Dt,FString& Line)
{
	auto& S=*State;
	static int32 SeenSerial=0, Copies=0;
	static double Clock=0.;
	if(!S.On || !FS47MidnightRestless::On()) { Line=TEXT("restless route needs s47.caliche.Restless and a running shop"); return -1; }
	const auto P=S.Restless.ProbeForTest();
	// The clerk stands at the receiving apron, out of sight of the till, every frame a customer is in the shop.
	FVector Stand, Aim;
	if(S.Visitor!=EVisitor::Away && FS47MidnightBackrooms::Anchor(TEXT("BackReceivingApron"),Stand,Aim) && FVector2D::Distance(XZ(S.M->Player->Pos),XZ(Stand))>.5)
		S.M->Player->Place(Stand.X,Stand.Z,S.M->Player->Yaw);
	if(S.Visitor!=EVisitor::Waiting && !S.Restless.CustomerAway() && P.Walkouts==0) return 0;
	if(SeenSerial!=S.ShopperSerial) { SeenSerial=S.ShopperSerial; Clock=0.; }
	Clock+=Dt;
	if(Clock>FS47MidnightRestless::LeaveAfter+40.) { Line=FString::Printf(TEXT("customer %d still at the till after %.0f s alone (copy %d, waited %.0f)"),S.ShopperSerial,Clock,P.bCopy,P.Waited); return -1; }
	if(P.bCopy)
	{
		if(!P.bRoamDone) return 0;
		++Copies;
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight restless route: copy %d roamed (till short %d, shrink %d)"),S.ShopperSerial,P.TillShort,P.Shrink);
		return 2;
	}
	if(P.Walkouts==0) return 0;
	// The take is a hole on the section (the light-fingered local may have taken from the same one meanwhile), and nobody restocked it.
	const bool Hole=P.Takes==1 && P.GapsAfter>=P.GapsBefore+1 && S.Shelves.Gaps(P.Section)>=P.GapsAfter;
	if(P.Bells<2 || !Hole || (P.Takes>0 && P.Shrink<=0) || AisleLossCents()<FS47MidnightRestless::CappedLoss(P.Shrink+P.TillShort))
	{
		Line=FString::Printf(TEXT("restless walkout: bells %d, takes %d, gaps %d->%d (now %d), shrink %d, loss %d"),P.Bells,P.Takes,P.GapsBefore,P.GapsAfter,S.Shelves.Gaps(P.Section),P.Shrink,AisleLossCents());
		return -1;
	}
	Line=FString::Printf(TEXT("S47 Midnight restless PASS: %d copies roamed first; local rang %d times, took a unit off %s (gaps %d->%d), walked out, shrink %d cents, loss on the sheet %d cents"),
		Copies,P.Bells,FState::SectionLabel(P.Section),P.GapsBefore,P.GapsAfter,P.Shrink,AisleLossCents());
	return 1;
}
#endif
bool FS47MidnightStation::AtCounter() const { return State->On && State->Visitor==EVisitor::Waiting && !State->Restless.CustomerAway(); } // S5 Restless: not while away from the till
void FS47MidnightStation::SettleBasket(ES47BasketOutcome Outcome)
{
	State->Retail.SettleBasket(Outcome);
	State->UpdateStockDisplay();
	// s47.caliche.WholeShop: the section units this basket held follow the same outcome (nothing is held with the switch off).
	State->Shelves.Settle(Outcome);
	State->UpdateSectionDisplay();
}
const std::array<int,3>& FS47MidnightStation::PaidGroceries() const { return State->Retail.PaidRows(); }
void FS47MidnightStation::ShowBasket(FS47MidnightCounter& Counter)
{
	auto& S = *State;
	// s47.caliche.LocalPatience: an extra the local put back during questioning goes back to its shelf, not into the sale.
	// Taken every call so a put-back never waits for the next customer's basket.
	if (const int32 PutBack=Counter.TakePutBackRows()) { S.Retail.ReturnFromTill(PutBack); S.UpdateStockDisplay(); }
	if (!Counter.HasCustomer() || !AtCounter())
	{
		if (S.DisplayedCount != INDEX_NONE) S.ClearBasket();
		return;
	}
	if (S.UnavailableRows)
	{
		const FString Missing=Counter.RemoveUnavailable(S.UnavailableRows);
		S.UnavailableRows=0;
		if (!Missing.IsEmpty())
		{
			const FString Note=Counter.CustomerName()+TEXT(" left without ")+Missing+TEXT(". No charge.");
			S.StockoutNotes.Add(Note); S.Say(Note);
		}
	}
	// s47.caliche.WholeShop: the shopper came past the other sections. Each product of theirs takes one unit from its facing, once per visit.
	if (FS47MidnightShelves::Enabled() && S.SectionPickSerial!=S.ShopperSerial && !Counter.BaggedCount())
	{
		S.SectionPickSerial=S.ShopperSerial;
		int32 Wanted=0;
		for (const FS47CheckoutLine& Line:Counter.Basket())
			if (FS47MidnightShelves::FacingOf(Line.Product)>=0) Wanted|=FS47MidnightShelves::ProductBit(Line.Product);
		if (Wanted)
		{
			const int32 Empty=S.Shelves.Pick(Wanted);
			S.UpdateSectionDisplay();
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop pick visit %d products 0x%x empty 0x%x"),S.ShopperSerial,Wanted,Empty);
#ifdef S47_COUNTER_REMOVE_PRODUCTS
			// An empty facing is a lost sale, as on the grocery rows. Night one teaches the sections and never costs a sale.
			if (Empty && S.RosterNight<=1) UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop night one, empty facing 0x%x not charged"),Empty);
			const FString Missing=Empty && S.RosterNight>1 ? Counter.RemoveProducts(Empty) : FString();
			if (!Missing.IsEmpty())
			{
				const FString Note=Counter.CustomerName()+TEXT(" found the shelf empty and left without ")+Missing+TEXT(". No charge.");
				S.StockoutNotes.Add(Note); S.Say(Note);
			}
#endif
		}
	}
	S.LastPackedStock.Reset();
	for (const FS47CheckoutLine& Line:Counter.Basket()) S.LastPackedStock.Add(Line.Product);
	DrawBasket(Counter.Basket(),Counter.RegisterDisplay());
}
void FS47MidnightStation::DrawBasket(TConstArrayView<FS47CheckoutLine> Lines,const FString& Total)
{
	auto& S=*State;
	if (S.DisplayedCount==INDEX_NONE) S.OpenBag();
	int32 Bagged=0;
	for (int32 I=0; I<UE_ARRAY_COUNT(S.Groceries); ++I)
	{
		auto& Slot=S.Groceries[I];
		const FS47CheckoutLine Line=Lines.IsValidIndex(I) ? Lines[I] : FS47CheckoutLine{ES47Product::None};
		if (Line.Product!=Slot.Product)
		{
			if (Slot.Mesh.IsValid()) Slot.Mesh->DestroyComponent();
			Slot={};
			Slot.Product=Line.Product;
			if (Line.Product!=ES47Product::None)
			{
				const FVector Bottom(GoodsSpots[I].Aim.X,ShopFloor+.973,GoodsSpots[I].Aim.Z);
				Slot.Mesh=S.Package(Line.Product,Bottom);
				if (Slot.Mesh.IsValid() && S47Products::Get(Line.Product).bLayFlat)
				{
					Slot.Mesh->SetWorldRotation(FRotator(0,0,90));
					const FBoxSphereBounds& Bounds=Slot.Mesh->Bounds;
					Slot.Mesh->AddWorldOffset(S47Three::ToUE(Bottom)-Bounds.Origin+FVector(0,0,Bounds.BoxExtent.Z));
				}
			}
		}
		if (!Line.bBagged) continue;
		++Bagged;
		if (Slot.Mesh.IsValid() && Slot.Position.IsType<FState::FOnBelt>())
			Slot.Position.Emplace<FState::FBagArc>(FState::FBagArc{Slot.Mesh->GetComponentLocation()});
	}
	if (S.DisplayedCount>=0 && Bagged>S.DisplayedCount) S.StoreLook.BagSound(S.M);
	if (S.TillAmountText.IsValid() && (Bagged!=S.DisplayedCount || S.TotalOnDisplay!=Total))
		S.TillAmountText->SetText(FText::FromString(Total));
	S.TotalOnDisplay=Total;
	S.DisplayedCount=Bagged;
}
bool FS47MidnightStation::CardReaderInReach() const
{
	const auto& S = *State;
	if (!AtCounter() || !S.ReaderBase.IsValid() || !S.Faces(ReaderMark)) return false;
	const FVector Target = S47Three::ToUE(ReaderMark.Aim) - S.M->Player->EyeUE();
	return FVector::DotProduct(Target.GetSafeNormal(), S.M->Player->ForwardUE()) >= .993;
}
int32 FS47MidnightStation::ProductSlotInReach() const
{
		return SlotAtView(State->M->Player->EyeUE(),State->M->Player->ForwardUE());
}
int32 FS47MidnightStation::SlotAtView(const FVector& Eye,const FVector& Forward) const
{
	const auto& S=*State;
	if(!AtCounter()) return INDEX_NONE;
	double Best=0.996;
	int32 Pick=INDEX_NONE;
	for (int32 I=0; I<UE_ARRAY_COUNT(GoodsSpots); ++I)
	{
		const auto& Slot=S.Groceries[I];
		if (!Slot.Position.IsType<FState::FOnBelt>() || !Slot.Mesh.IsValid()) continue;
		const FVector Target=Slot.Mesh->Bounds.Origin-Eye;
		FHitResult Hit;
		if(Target.SizeSquared()>FMath::Square(245.) || (S.VisibleHit(Eye,Slot.Mesh->Bounds.Origin,Hit) && Hit.Distance+38.<Target.Size())) continue;
		const double Dot=FVector::DotProduct(Target.GetSafeNormal(),Forward);
		if (Dot>Best) { Pick=I; Best=Dot; }
	}
	return Pick;
}

bool FS47MidnightStation::RegisterInReach() const
{
	const auto& S=*State;
	return RegisterAtView(S.M->Player->EyeUE(),S.M->Player->ForwardUE());
}
bool FS47MidnightStation::RegisterAtView(const FVector& Eye,const FVector& Forward) const
{
	const FVector A=S47Three::ToUE(RegisterKeys.Aim);
	const FVector Target=A-Eye;
	if (!AtCounter() || Target.SizeSquared()>FMath::Square(245.) || Eye.Y<=A.Y) return false;
	const auto Dressing=State->M->StationDressing;
	const auto* Body=Dressing ? Dressing->PlacedModel(TEXT("register")) : nullptr;
	FHitResult Hit;
	if (!Body || !Body->GetStaticMesh())
		return FVector::DotProduct(Target.GetSafeNormal(),Forward)>.997 && (!State->VisibleHit(Eye,A,Hit) || Hit.Distance+38.>=Target.Size());

	// The keypad is on the drawer side of this model (+X in mesh space), below the pole display.
	const FBox MeshBounds=Body->GetStaticMesh()->GetBoundingBox();
	const FVector Size=MeshBounds.GetSize();
	const FBox Keypad(MeshBounds.Min+Size*FVector(.51,.06,.27),MeshBounds.Min+Size*FVector(1.02,.94,.69));
	const FVector RayEnd=Eye+Forward*(Target.Size()+24.);
	const FTransform& Frame=Body->GetComponentTransform();
	const FVector LocalEye=Frame.InverseTransformPosition(Eye);
	const FVector LocalEnd=Frame.InverseTransformPosition(RayEnd);
	return FMath::LineBoxIntersection(Keypad,LocalEye,LocalEnd,LocalEnd-LocalEye) &&
		(!State->VisibleHit(Eye,RayEnd,Hit) || Hit.GetComponent()==Body || Hit.Distance+12.>=Target.Size());
}

void FS47MidnightStation::SaleSound() const { State->StoreLook.SaleSound(State->M); }
bool FS47MidnightStation::ShopPowerOut() const { return State->CircuitOut; }
void FS47MidnightStation::TripShopCircuit()
{
	auto& S=*State;
	if(!S.On || S.CircuitOut || !S.BreakerBox.IsValid()) return;
	S.SetCircuit(false);
	if(S.M->Audio) S.M->Audio->Sfx(TEXT("switch"), FS47Sound{.Gain=.72f,.Rate=.58f,.At=Breaker.Aim});
	S.Say(TEXT("The power is out. Follow the red emergency lights past the shelves into the service bay."));
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: shop circuit tripped; fluorescent fittings remain visible"));
}
void FS47MidnightStation::StepPrepareTension(double Remaining)
{
	if(!State || !State->On || CVarCalicheHuntTension.GetValueOnGameThread()==0) return;
	if(Remaining<=20. && State->PrepareCue<1)
	{
		State->PrepareCue=1;
		if(State->M->Audio) State->M->Audio->Sfx(TEXT("switch"),FS47Sound{.Gain=.32f,.Rate=.55f,.At=Breaker.Aim});
	}
	if(Remaining<=6. && State->PrepareCue<2)
	{
		State->PrepareCue=2;
		FS47CalicheFx::TriggerPowerArc(State->M,S47Three::ToUE(7981.11,8.20,2070.31));
	}
}
UStaticMeshComponent* FS47MidnightStation::CountyMonitor() const { return State->Terminal.Get(); }

bool FS47MidnightStation::DispatchPhoneInReach() const
{
	const auto& S=*State;
	if(!S.On || !DispatchPhoneMesh() || !S.M->Player) return false;
	const FVector ToPhone=S47Three::ToUE(DispatchPhoneMark.Aim)-S.M->Player->EyeUE();
	return FVector::DotProduct(ToPhone.GetSafeNormal(),S.M->Player->ForwardUE())>.979 && S.Faces(DispatchPhoneMark);
}
UPrimitiveComponent* FS47MidnightStation::DispatchPhoneMesh() const
{
	const auto Dressing=State->M->StationDressing;
	return Dressing ? Dressing->PlacedModel(TEXT("dispatchPhone")) : nullptr;
}
void FS47MidnightStation::RingDispatchPhone(float Gain) const
{
	if(State->M->Audio) State->M->Audio->Sfx(TEXT("phoneRing"),FS47Sound{.Gain=Gain,.At=DispatchPhoneMark.Aim});
}
bool FS47MidnightStation::TerminalInReach() const
{
	return State->On && State->M->Player && TerminalAtView(State->M->Player->EyeUE(),State->M->Player->ForwardUE());
}
bool FS47MidnightStation::TerminalAtView(const FVector& Eye,const FVector& Forward) const
{
	const auto& S=*State;
	if (!S.On || !S.Terminal.IsValid()) return false;
	const FVector Screen=S47Three::ToUE(S.Aim(TerminalMark)), Delta=Screen-Eye;
	if (Delta.SizeSquared()>FMath::Square(245.) || FVector::DotProduct(Delta.GetSafeNormal(),Forward)<.965) return false;
	FHitResult Hit;
	return !S.VisibleHit(Eye,Screen,Hit) || Hit.Distance+38.>=Delta.Size();
}
bool FS47MidnightStation::CounterInReach() const
{
	return State->On && State->Faces(Marks[0]);
}
UPrimitiveComponent* FS47MidnightStation::DriverMesh() const
{
	const auto& Guest=State->Patron;
	if (Guest.Rig && Guest.Rig->Mesh.IsValid()) return Guest.Rig->Mesh.Get();
	return Guest.Static.Get();
}
UPrimitiveComponent* FS47MidnightStation::ProductMesh(int32 Slot) const
{
	if (Slot<0 || Slot>=UE_ARRAY_COUNT(State->Groceries)) return nullptr;
	const auto& Item=State->Groceries[Slot];
	return Item.Position.IsType<FState::FOnBelt>() ? Item.Mesh.Get() : nullptr;
}
UPrimitiveComponent* FS47MidnightStation::ReaderMesh() const { return State->ReaderLift.IsValid() && !State->ReaderLift->bHiddenInGame ? State->ReaderLift.Get() : State->ReaderBase.Get(); }
void FS47MidnightStation::FocusOn(UPrimitiveComponent* Target) { State->Focus.Set(Target); }
#if !UE_BUILD_SHIPPING
bool FS47MidnightStation::CarriedPrintForTest(UStaticMeshComponent* Pack,FVector& Bag,FVector& Customer,bool& Unblocked) const
{
	const auto& S=*State;
	if (S.Visitor!=EVisitor::Leaving || !Pack || !Pack->IsVisible() || !S.CarryPivot.IsValid()
		|| Pack->GetAttachParent()!=S.CarryPivot.Get() || Pack->GetComponentTransform().GetDeterminant()<=0.) return false;
	Bag=S.CarryPivot->GetComponentLocation()+FVector(0,0,14);
	Customer=S47Three::ToUE(S.Patron.At.X,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor)+1.30,S.Patron.At.Y);
	const FVector Eye=S.M->Player->EyeUE();
	auto Clear=[&](const FVector& Point) {
		FHitResult Hit;
		return !S.VisibleHit(Eye,Point,Hit,true) || (!Hit.bStartPenetrating && Hit.Distance+25.>=FVector::Distance(Eye,Point));
	};
	Unblocked=Clear(Bag) && Clear(Customer);
	return true;
}
bool FS47MidnightStation::StockPrintsForTest() const
{
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
	{
		if (!State->ShelfUnits[Row][0].IsValid() || !State->ShelfUnits[Row][0]->IsVisible() ||
			!S47MidnightPackaging::HasPrint(State->ShelfUnits[Row][0].Get(),S47Products::Backstock[Row]) ||
			!S47MidnightPackaging::HasPrint(State->ReserveUnits[Row][0].Get(),S47Products::Backstock[Row])) return false;
	}
	return true;
}
bool FS47MidnightStation::FocusIsOnForTest(const UPrimitiveComponent* Target) const { return State->Focus.IsActiveFor(Target); }
#endif

bool FS47MidnightStation::DriverWithinGreetingRange() const
{
	if (!AtCounter()) return false;
	const auto& S=*State;
	if (FVector2D::DistSquared(XZ(S.M->Player->Pos),S.Patron.At)>FMath::Square(3.15)) return false;
	const FVector Eye=S.M->Player->EyeUE();
	const FVector Face=S47Three::ToUE(S.Patron.At.X,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor)+1.56,S.Patron.At.Y);
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CalicheGreeting),true,S.M->Player.Get());
	return !S.M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,Face,ECC_Visibility,Q) || Hit.Distance+17.>=FVector::Distance(Eye,Face);
}
void FS47MidnightStation::SpeakDriver(const FString& Words)
{
	if (AtCounter() && State->Patron.Rig) State->DriverSpeech.Begin(State->Patron.Rig->Mesh.Get(),Words);
}
double FS47MidnightStation::DriverReplyLeft() const { return State->DriverSpeech.SecondsLeft(); }
void FS47MidnightStation::StepDriverSpeech(double Dt)
{
	State->DriverSpeech.Step(Dt);
}
#if !UE_BUILD_SHIPPING
float FS47MidnightStation::DriverMouthForTest() const { return State->DriverSpeech.MouthOpen(); }
bool FS47MidnightStation::DriverFinishedSpeakingForTest() const { return !State->DriverSpeech.Speaking(); }
#endif
bool FS47MidnightStation::DriverInReach() const
{
	const auto& S=*State;
	return AtCounter() && FVector2D::Distance(XZ(S.M->Player->Pos),S.Patron.At)<3.0
		&& S.AimHitsFigure(S.Patron);
}
bool FS47MidnightStation::HuntActive() const { return State->On && State->Threats>0; }
int32 FS47MidnightStation::Health() const { return State->ClerkHealth; }
FString FS47MidnightStation::HuntCondition() const
{
	if(State->Crew.Active || State->Crew.Closed) return State->Crew.Readout(0);
	if(State->DressingTime>0.) return FString::Printf(TEXT("Health %d/100   /   wrapping dressing"),State->ClerkHealth);
	const FString Shoulder=State->HealthCap<100 ? FString::Printf(TEXT(" / stiff shoulder, limit %d"),State->HealthCap) : FString();
	return FString::Printf(TEXT("Health %d/100%s%s"),State->ClerkHealth,*Shoulder,State->DressingUsed ? TEXT(" / first-aid tin empty") : TEXT(""));
}
bool FS47MidnightStation::WasCaught() const { return State->Caught; }
// TAKE-FX (S47MidnightTakeFx.h): the closing sheet waits for a taking's white; the host's last take for the co-op snapshot and the guest's copy
bool FS47MidnightStation::TakeFxHolds() const { return State->On && State->TakeFx.HoldsReport(); }
bool FS47MidnightStation::TakeFxView(int32& Serial,int32& Kind,FVector2D& At,double& Floor,int32& Who,int32& Door) const
{
	Serial=State->TakeFx.Serial();
	if(!State->On || Serial<=0 || !S47MidnightTakeFx::On()) return false;
	State->TakeFx.Last(Kind,At,Floor,Who,Door);
	return true;
}
void FS47MidnightStation::MirrorTakeFx(int32 Serial,int32 Kind,const FVector2D& At,double Floor,int32 Who,int32 Door)
{
	if(State->On) State->TakeFx.Mirror(Serial,Kind,At,Floor,Who,Door,1); // (the guest is the relief, 1)
}
int32 FS47MidnightStation::WorkDone() const { return int32(State->Retail.StockWorkDone())+int32(State->Clean)+int32(State->Binned); }
FS47MidnightReview FS47MidnightStation::ReviewShop(const FString& CustomerSign) const
{
	FS47MidnightReview Result;
	for (int32 Row=0; Row<FS47MidnightRetail::RowCount; ++Row)
	{
		Result.Shelf[Row]=State->Retail.Stock(Row);
		Result.Reserve[Row]=State->Retail.ReserveStock(Row);
	}
	Result.bApronClean=State->Clean;
	Result.bAisleClear=State->Binned;
	Result.bCounterClear=State->WipedThrough==State->Incidents && State->DisposedIncidents==State->Incidents;
	// S2 GORE: blood left in the shop (or a body on the tile) is the counter needing cleanup, in the customer's own words
	if(State->Gore.ClustersLeft()>0 || State->Gore.BodiesLeft()>0) { Result.bCounterClear=false; Result.bBlood=FS47MidnightGore::On(); }
	// BINPILE (review 8 Dec): this visitor, a local, slowed at what hangs over the yard bin's rim on the way in: their comment and the Bin label
	Result.bBinSeen=State->BinPile.VisitorSlowed();
	Result.Sign=CustomerSign;
	return Result;
}
FString FS47MidnightStation::Condition() const
{
	const auto& S = *State;
	FString Survey=FString::Printf(TEXT("Grocery shelf: %d/9 on display, %d cartons signed   /   Forecourt: %s   /   Store aisle: %s"),
		9-S.Retail.Missing(),S.Retail.CompletedCartons(), S.Clean ? TEXT("clean") : TEXT("oily"), S.Binned ? TEXT("clear") : S.Hand == EHand::Trash ? TEXT("cups bagged for disposal") : TEXT("discarded cups"));
	if (S.Incidents>0)
		Survey+=FString::Printf(TEXT("   /   Checkout: %s, tile %s"), S.DisposedIncidents==S.Incidents ? TEXT("waste cleared") :
			S.CarriedIncidents>0 && S.CarriedIncidents+S.DisposedIncidents==S.Incidents ? TEXT("sack awaiting disposal") : TEXT("broken stock on floor"),
			S.WipedThrough==S.Incidents ? TEXT("dry") : TEXT("stained"));
	return Survey;
}

bool FS47MidnightStation::FitForecourtAlarm()
{
	auto& S = *State;
	if (!S.On) return false;
	if (!S.Alarm.IsValid())
		S.Alarm = S.Prop(TEXT("/Game/Free/MailJeep/SM_MailJeep_Beacon"), {7982.43,7.39,2067.97}, {16,16,18});
	return S.Alarm.IsValid();
}

bool FS47MidnightStation::OrderFleetCase()
{
	auto& S = *State;
	if (!S.On || S.bFleetOrder || S.Pump != EPump::Off) return false;
	const FVector Location(WholesaleShelf.Aim.X, ShopFloor, WholesaleShelf.Aim.Z);
	S.FleetBox = S.Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"), Location, {44,33,44});
	if (!S.FleetBox.IsValid()) return false;
	S.FleetCaseHome=S.FleetBox->GetComponentTransform();
	S.bFleetOrder = true;
	return true;
}
bool FS47MidnightStation::FleetCaseDelivered() const { return State->bCaseDelivered; }

int32 FS47MidnightStation::StockBinInReach() const
{
	if (State->Hand!=EHand::Empty) return INDEX_NONE;
	// s47.caliche.WholeShop: a section carton looked at more directly than a grocery bin takes the use (never with the switch off).
	const int32 Row=State->BinInReach();
	return State->SectionCartonBeatsBin(Row) ? INDEX_NONE : Row;
}
FString FS47MidnightStation::StockBinName(int32 Row) const
{
	return Row>=0 && Row<UE_ARRAY_COUNT(StockDisplay) ? FString(StockProduct(Row).Name) : FString();
}
FString FS47MidnightStation::StockCountStatus(int32 Row) const
{
	const auto& R=State->Retail;
	if (R.NeedsRecount(Row)) return TEXT("Count disagrees with receiving. Recount the packs. Pick on hold.");
	return R.LastCount(Row)<0 ? FString(TEXT("No count signed this shift.")) :
		FString::Printf(TEXT("Last signed count: %d packs."),R.LastCount(Row));
}
bool FS47MidnightStation::SignStockCount(int32 Row,int32 Count)
{
	return Row==StockBinInReach() && State->Retail.SignCount(Row,Count);
}
bool FS47MidnightStation::CanLiftStock(int32 Row) const
{
	return State->Hand==EHand::Empty && !State->bUnpacking && State->Retail.CanPick(Row);
}
bool FS47MidnightStation::LiftStock(int32 Row)
{
	auto& S=*State;
	if (Row!=StockBinInReach() || !CanLiftStock(Row)) return false;
	auto* Camera=S.M->Player->FindComponentByClass<UCameraComponent>();
	if (!Camera) return false;
	auto* Pack=S.StockPackage(Row,S.StockBins[Row].Aim);
	if (!Pack) return false;
	if (!S.Retail.PickPack(Row)) { Pack->DestroyComponent(); return false; }
	S.Carry(EHand::StockPack); S.CarriedStockPack=Pack;
	Pack->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
	Pack->SetRelativeLocationAndRotation(FVector(38.,20.,-18.),FRotator(0,14,0));
	S.UpdateStockDisplay();
	return true;
}
FString FS47MidnightStation::StockCountReport() const
{
	const auto& R=State->Retail;
	TArray<FString> Lines;
	for (int32 Row=0;Row<UE_ARRAY_COUNT(State->StockBins);++Row)
	{
		if (R.NeedsRecount(Row)) Lines.Add(StockBinName(Row)+TEXT(" — recount outstanding"));
		else if (R.LastCount(Row)>=0) Lines.Add(FString::Printf(TEXT("%s — signed count %d"),StockProduct(Row).Name,R.LastCount(Row)));
	}
	if (Lines.IsEmpty()) return {};
	return FString::Printf(TEXT("Stock sheet: %s. Corrected discrepancies: %d. Packs shelved by hand: %d. Taken by shoppers: %d."),
		*FString::Join(Lines,TEXT("; ")),R.CorrectedVariances(),R.ManualPacks(),R.HandPacksTaken());
}
FString FS47MidnightStation::WorkHint() const
{
	const auto& S=*State;
	if(S.Hand==EHand::GroceryCrate) return FString::Printf(TEXT("Carry the %s case to its labelled bin. Excess units stay on the lower rack."),StockProduct(S.HeldGrocery).Name);
	if(S.Hand==EHand::StockPack) return FString::Printf(TEXT("Carry the %s pack to its grocery shelf, or return it to the labelled bin."),StockProduct(S.Retail.CarriedRow()).Name);
	if(S.Hand==EHand::IncidentSack) return TEXT("Take the incident sack to the waste bin by the back wall.");
	if(S.Hand==EHand::Empty && S.DisposedIncidents<S.Incidents) return TEXT("Bag the broken stock on the customer side of the counter and carry it to the waste bin.");
	if(S.Hand==EHand::Mop && S.WipedThrough>=S.Incidents) if(const FString Blood=S.Gore.WorkHint(); !Blood.IsEmpty()) return Blood; // S2 GORE
	if(S.Hand==EHand::Mop) return S.WipedThrough<S.Incidents ? TEXT("Mop the spill by the checkout.") : TEXT("Hang the mop back in the janitor room.");
	if(S.Hand==EHand::Empty && S.WipedThrough<S.Incidents) return TEXT("Get the mop from the janitor room off the stockroom and clean the checkout tiles.");
	if(S.Hand==EHand::SupplyCrate) return TEXT("Receiving: carry the signed crate to the backroom bins or the grocery display. Handling fee $1.50.");
	if (S.Hand == EHand::FleetCase) return TEXT("Take the wholesale case to the driver at the regular pump before returning the nozzle.");
	if(S.Hand==EHand::Carton) return TEXT("Take the carton to the last grocery shelf in the shop.");
	if(S.Hand==EHand::SectionCarton) return FString::Printf(TEXT("Take the %s carton to the %s shelf. Each use there stocks the next product."),FState::SectionLabel(S.HeldSection),FState::SectionLabel(S.HeldSection));
	if(S.Hand==EHand::Trash) return TEXT("Take the cups to the bin by the back wall.");
	if(S.Hand==EHand::TrashBag) return TEXT("Carry the tied bag to the outdoor refuse container on the pump side.");
	if(S.Waste==FState::EWaste::Full) return TEXT("The shop waste bin is full. Tie the bag and take it outside.");
	if(S.Waste==FState::EWaste::Parked) return TEXT("Pick up the tied bag where you set it down.");
	if(S.bUnpacking) return FString::Printf(TEXT("The open grocery carton holds %s next. Find its label on the display."),StockProduct(S.Retail.NextRow()).Name);
	for(int32 Row=0; Row<FS47MidnightRetail::RowCount; ++Row)
		if(S.Retail.NeedsRecount(Row)) return FString::Printf(TEXT("Backroom: recount the %s bin."),StockProduct(Row).Name);
	if(S.Retail.CanPackCarton() && !S.Retail.StockWorkDone()) return TEXT("Restock from the carton behind the till or a backroom bin.");
	if(S.bSectionsBuilt && FS47MidnightShelves::Enabled())
		for(int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
			if(S.Shelves.LowFacings(Section) && S.Shelves.CanPack(Section))
				return FString::Printf(TEXT("The %s shelf is running low. Its carton is on the stockroom rack."),FState::SectionLabel(Section));
	if(!S.Clean) return TEXT("Forecourt: soak up the oil on the shop side of the pump island.");
	if(!S.Binned) return TEXT("Cleaning: collect the paper cups by the first shelf and empty them into the bin.");
	return TEXT("Shelves filled. Forecourt clean. Waste collected.");
}
FString FS47MidnightStation::Prompt() const
{
	const auto& S=*State;
	if(!S.On || S.Caught) return {};
	const FUseTrace UseTrace; // EASY-USE
	if(const FString Skin=S.Turn.ShellPrompt(); !Skin.IsEmpty()) return Skin; // S1 TrueForm: the skin on the floor or in hand
	if(const FString Body=S.Gore.BodyPrompt(S.AtBin(.42,.95,0),S.BodyHandsFree()); !Body.IsEmpty()) return Body; // PLAY-1208: a shot body carried out
	if(!S.Threats && S.Hand==EHand::Empty) if(const FString OddAsk=S.Odd.Prompt(); !OddAsk.IsEmpty()) return OddAsk; // S3 Odd: the water, the tip, the torn bags
	if(const int32 Action=S.LocalBinAction(HandsFreeForCarrier())) return S.BinLabel(Action);
	if(const auto Waste=S.WasteUse(HandsFreeForCarrier()); Waste!=FState::EWasteUse::None) return S.WastePrompt(Waste);
	if (S.CanQuestionAisleVisitor())
		return S.AislePhase==FState::EAisle::Question ? TEXT("Ask for the cola back") : TEXT("Ask this shopper for a receipt");
	if(FString Ask=S.Restless.ConfrontPrompt(S.RestlessFloor); !Ask.IsEmpty()) return Ask; // S5 Restless
	const int32 Bin=S.BinInReach();
	if(S.Hand==EHand::GroceryCrate && Bin!=INDEX_NONE) return FString::Printf(TEXT("Receive purchased %s at %s bin (%d of %d units fit)"),StockProduct(S.HeldGrocery).Name,StockProduct(Bin).Name,Bin==S.HeldGrocery ? S.ReceivingNow(Bin) : 0,S.CaseLeft[S.HeldGrocery]);
	const int32 Parcel=S.GroceryInReach();
	if(Parcel!=INDEX_NONE)
	{
		if (S.ParkedCases & (1<<Parcel)) return FString::Printf(TEXT("Unpack %d of %d %s into bin"),S.ReceivingNow(Parcel),S.CaseLeft[Parcel],StockProduct(Parcel).Name);
		return FString::Printf(TEXT("Lift paid %s case (%d units)"),StockProduct(Parcel).Name,S.CaseLeft[Parcel]);
	}
	if(S.Hand==EHand::StockPack)
	{
		const int32 Facing=S.ShelfInReach();
		if(Facing!=INDEX_NONE) return FString::Printf(TEXT("Stock %s shelf with carried %s"),StockProduct(Facing).Name,StockProduct(S.Retail.CarriedRow()).Name);
		if(Bin!=INDEX_NONE) return FString::Printf(TEXT("Return pack to %s bin"),StockProduct(Bin).Name);
	}
	if(Bin!=INDEX_NONE && S.Hand==EHand::Empty && !S.SectionCartonBeatsBin(Bin)) return FString::Printf(TEXT("Count %s bin / backroom stock sheet"),StockProduct(Bin).Name);
	// s47.caliche.WholeShop: section cartons on the stockroom rack and the shelves they belong to. Empty with the switch off.
	const FString SectionWork=S.SectionPrompt();
	if(!SectionWork.IsEmpty()) return SectionWork;
	const FString Brace=S.BracePrompt();
	if(!Brace.IsEmpty()) return Brace;
	if(const FString Staff=S.StaffRoom.Prompt(S.Threats>0,S.HideActive() && S.Hand==EHand::Empty); !Staff.IsEmpty()) return Staff; // STAFF ROOM: the end locker (the notes and the window read through the fixture below, every mode)
	const FString Light=S.Backrooms.LightPrompt();
	if(!Light.IsEmpty()) return Light;
	const FString Washroom=S.Backrooms.DoorPrompt();
	if(!Washroom.IsEmpty()) return Washroom;
	const int32 Fixture=WashFixtureAt(S.M->Player->EyeUE(),S.M->Player->ForwardUE());
	// PLAY-1208: the janitor's or a washroom sink (fixtures 2 and 3; the staff room's notes read through the same hook from SpotBase up)
	if(S.Hand==EHand::Mop && S.Gore.MopWaterDirty() && !S.Faces(IncidentMop) && ((Fixture>=2 && Fixture<4) || S.Faces(JanitorSink))) return TEXT("Change the mop water");
	if(Fixture!=INDEX_NONE && Fixture<S47CalicheLift::IceFixtureBase) return WashFixturePrompt(Fixture); // (MODELS5 review: the ice box's doors after the pump, plate, first-aid and door actions, below)
	if(S.AtFirstAid())
	{
		if(S.DressingUsed) return TEXT("First-aid tin / empty");
		if(S.ClerkHealth==100) return TEXT("Check first-aid tin");
		return S.DressingTime>0. ? TEXT("Wrapping dressing / stay by the tin") : TEXT("Use first-aid dressing");
	}
	if(S.Hand==EHand::IncidentSack && S.Faces(Marks[5])) return TEXT("Dispose of incident sack");
	if(S.Hand==EHand::Empty && S.Incidents>S.DisposedIncidents && S.Faces(IncidentParcel)) return TEXT("Bag the broken stock");
	if(S.Hand==EHand::Mop && S.WipedThrough<S.Incidents && S.Faces(IncidentSpill))
		return S.WipeSeconds>0. ? TEXT("Mopping checkout tiles") : TEXT("Mop checkout spill");
	if(S.Mop.IsValid() && S.Faces(IncidentMop))
	{
		if(S.Hand==EHand::Empty) return TEXT("Take the mop");
		if(S.Hand==EHand::Mop) return TEXT("Hang up the mop");
	}
	if(S.Hand==EHand::Mop) if(const FString Blood=S.Gore.MopPrompt(XZ(S.M->Player->Pos)); !Blood.IsEmpty()) return Blood; // S2 GORE
	if(!S.SlipSigned && S.SupplyPaper.IsValid() && S.Faces(DeliverySlip)) return TEXT("Sign the prepaid delivery slip");
	if(S.RosterNight>=5 && S.SlipSigned && !S.CrateShelved && S.SupplyCrate.IsValid())
	{
		if(S.Hand==EHand::Empty && S.CanReachBox(S.SupplyCrate.Get(),DeliverySlip)) return TEXT("Lift signed supply crate");
		if(S.Hand==EHand::SupplyCrate && S.BinInReach()!=INDEX_NONE) return TEXT("Receive signed crate into backstock / $1.50");
		if(S.Hand==EHand::SupplyCrate && S.Faces(Marks[2])) return TEXT("Shelve signed crate / $1.50");
	}
	if(S.InVent) return TEXT("Slip through the side hatch and leave the intake");
	if(S.Threats>0 && S.Faces(Vent)) return TEXT("Lift the grille and hide in the service intake");
	if(const FMark* Site=S.SensorInteraction())
	{
		if(S.Hand!=EHand::Sensor) return Site==&SensorRack ? TEXT("Take the portable door alarm") : TEXT("Lift the alarm and move it");
		return Site==&SensorFront ? TEXT("Arm alarm on front pad") : TEXT("Arm alarm on bay pad");
	}
	if(S.CircuitOut && S.Faces(Breaker)) return TEXT("Reset shop power at the breaker");
	if(S.PlatePanel.IsValid() && (S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PlateMark()))
		return TEXT("Note the license plate");
	if(S.Threats>0 && S.Faces(BellSwitch))
		return S.CallCooldown>0. ? TEXT("Shop bell relay is resetting") : TEXT("Ring the shop bell from the service bay");
	if(S.Threats>0 && HuntLureOn() && S.Hand==EHand::Empty && S.Faces(Marks[0]))
		return S.CallCooldown>0. ? TEXT("Desk bell is resetting") : TEXT("Ring the counter bell to lure the hunter");
	if (S.Hand == EHand::FleetCase && S.Faces(WholesaleShelf)) return TEXT("Put down the wholesale case");
	if (S.Hand == EHand::Empty && S.CanReachBox(S.FleetBox.Get(),WholesaleShelf)) return TEXT("Pick up the wholesale case");
	if (S.Hand == EHand::FleetCase && (S.Pump == EPump::Parked || S.Pump == EPump::Filling || S.Pump == EPump::Paid) && S.Faces(S.PumpMark()))
		return TEXT("Deliver the case to the fleet driver");
	if((S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PumpMark()))
	{
		if(S.Pump==EPump::Paid) return TEXT("Return nozzle and print the fuel ticket");
		if(S.Pump==EPump::Filling) return FString::Printf(TEXT("Pump %d   %.1f of %d gal"),S.Number,S.Fuel,S.Gallons);
		return FString::Printf(TEXT("Connect pump %d / %d gallons of regular"),S.Number,S.Gallons);
	}
	if(S.Hand==EHand::Carton && S.Faces(Marks[2])) return TEXT("Open carton at grocery shelf");
	if(S.bUnpacking && S.Hand==EHand::Empty)
	{
		const int32 Row=S.ShelfInReach();
		if(Row!=INDEX_NONE) return FString::Printf(TEXT("Place %s   /   shelf: %s   /   %d left"),StockProduct(S.Retail.NextRow()).Name,StockProduct(Row).Name,S.Retail.Remaining());
	}
	if(S.Hand==EHand::Trash && S.Faces(Marks[5])) return TEXT("Put cups in the waste bin");
	if(S.Hand==EHand::Empty)
	{
		if(S.CartonInReach()) return TEXT("Pick up the delivery carton");
		if(!S.Binned && S.Faces(Marks[4])) return TEXT("Gather discarded cups");
		if(!S.Clean && S.Faces(Marks[3])) return S.SpillTime>0?TEXT("Blotting oil with absorbent pads"):TEXT("Blot the oil by the pumps");
	}
	if(S.Faces(Marks[6]))
	{
		if(S.BrokenDoor==0 || (S.Visitor!=EVisitor::Away && !HuntActive()))
			return S.DropLabel();
		return AS47Props::IsDoorOpen(TEXT("gasDoor"))?TEXT("Drop the bar on the shop door"):TEXT("Lift the bar and open the shop door");
	}
	if(S.BrokenDoor!=1 && S.Faces(Marks[7])) return S47GasBayDoor::IsOpen()?TEXT("Lower the service shutter"):TEXT("Raise the service shutter");
	if(Fixture>=S47CalicheLift::IceFixtureBase) return WashFixturePrompt(Fixture); // MODELS5 review: the ice box on the front wall, never before the forecourt's own actions
	if(HandsFreeForCarrier()) if(const FString Door=S.Backrooms.DoorPrompt(true); !Door.IsEmpty()) return Door; // EASY-USE: a back door seen more loosely, last of all, empty hands only
	if(S.Hand==EHand::Empty && DeskRadioOn() && S.Faces(DeskRadioMark))
		return (S.DeskRadioReceiver && S.DeskRadioReceiver->bOn) ? TEXT("Tune counter AM radio") : TEXT("Turn on counter AM radio");
	if(S.Hand==EHand::Empty && S.UvClueInView()!=INDEX_NONE) return TEXT("Inspect UV phosphor marking");
	return S.DropLabel();
}
bool FS47MidnightStation::Use()
{
	auto& S=*State;
	const FUseTrace UseTrace; // EASY-USE
	if(S.On)
	{
		if(!S.Caught && S.Turn.UseShell()) return true; // S1 TrueForm
		if(!S.Caught) // PLAY-1208 (s47.caliche.CarryBodies): rolled up with the pistol drawn, it goes on the belt
		{
			const bool bWasCarrying=S.Gore.CarryingBody();
			if(S.Gore.UseBody(S.AtBin(.42,.95,0),S.BodyHandsFree())) { if(!bWasCarrying && S.Gore.CarryingBody()) S.HolsterForLoad(); return true; }
		}
		if(!S.Caught && !S.Threats && S.Hand==EHand::Empty && S.Odd.Use()) return true; // S3 Odd
		if(const int32 Action=S.LocalBinAction(HandsFreeForCarrier())) { S.Say(S.ActAtBin(Action)); return true; }
		if(S.UseWaste(S.WasteUse(HandsFreeForCarrier()))) return true;
	}
	if(S.On && !S.Caught && !S.Threats && S.UseGroceries()) return true;
	const FString Action=Prompt();
	if(Action.IsEmpty()) return false;
	if(Action==S.DropLabel()) return S.SetBoxDown();
	if(Action==S.SectionPrompt()) return S.UseSection();
	if(Action==S.StaffRoom.Prompt(S.Threats>0,S.HideActive() && S.Hand==EHand::Empty) && S.StaffRoom.Use(S.Threats>0,S.HideActive() && S.Hand==EHand::Empty)) return true; // STAFF ROOM
	if(S.Backrooms.UseLightSwitch() || S.UseBrace()) return true;
	const bool WithPartner=S.Partner.Root.IsValid() || S.Partner.Static.IsValid();
	if(S.Backrooms.UseDoor(WithPartner ? TOptional<FVector2D>(S.Partner.At) : TOptional<FVector2D>()))
	{
		S.Repath=0.; S.HuntPath.Reset(); S.CrawlRepath=0.; S.CrawlPath.Reset();
		return true;
	}
	const int32 Fixture=WashFixtureAt(S.M->Player->EyeUE(),S.M->Player->ForwardUE());
	if(S.Hand==EHand::Mop && S.Gore.MopWaterDirty() && !S.Faces(IncidentMop) && ((Fixture>=2 && Fixture<4) || S.Faces(JanitorSink))) // PLAY-1208 (s47.caliche.MopWater)
	{
		if(Fixture>=2 && Fixture<4) S.Backrooms.RunFixture(Fixture);
		else if(S.M->Audio) S.M->Audio->PourThree(JanitorSink.Aim);
		S.Gore.FreshWater(); S.TintMop(false);
		S.Say(TEXT("Fresh water. The mop is clean."));
		return true;
	}
	if(Fixture!=INDEX_NONE && Fixture<S47CalicheLift::IceFixtureBase) { S.Backrooms.RunFixture(Fixture); return true; } // (MODELS5 review: the ice box below)
	if (S.CanQuestionAisleVisitor()) { S.SpeakToAisleVisitor(); return true; }
	if (S.Restless.Confront(S.RestlessFloor)) return true; // S5 Restless
	if(S.AtFirstAid())
	{
		if(S.DressingUsed) S.Say(TEXT("The tin is empty."));
		else if(S.ClerkHealth==100) S.Say(TEXT("One sealed dressing. Keep it here in case someone is hurt."));
		else if(S.DressingTime<=0.) { S.DressingTime=2.; S.Say(TEXT("Wrapping the dressing. Stay by the tin.")); }
		return true;
	}
	if(S.Hand==EHand::IncidentSack && S.Faces(Marks[5]))
	{
		S.DisposedIncidents+=S.CarriedIncidents;
		S.CarriedIncidents=0;
		S.Hand=EHand::Empty;
		if(S.HeldWasteSack.IsValid()) S.HeldWasteSack->DestroyComponent();
		S.HeldWasteSack.Reset();
		S.Say(TEXT("The tied sack drops into the bin."));
		return true;
	}
	if(S.Hand==EHand::Empty && S.Incidents>S.DisposedIncidents && S.Faces(IncidentParcel))
	{
		S.CarryWasteSack(); S.Say(WorkHint()); return true;
	}
	if(S.UseMopRack()) return true;
	if(S.Hand==EHand::Mop && S.WipedThrough<S.Incidents && S.Faces(IncidentSpill))
	{
		if (S.WipeSeconds<=0.) { S.WipeSeconds=1.8; S.Say(TEXT("Mopping the checkout tiles. Stay by the spill.")); }
		return true;
	}
	if(S.Hand==EHand::Mop && S.Gore.StartMop(XZ(S.M->Player->Pos))) return true; // S2 GORE: any patch within reach, three seconds each
	if(const FMark* Site=S.SensorInteraction()) { S.UseSensor(*Site); return true; }
	if(S.InVent || (S.Threats>0 && S.Faces(Vent))) { S.SetVent(!S.InVent); return true; }
	if(!S.SlipSigned && S.SupplyPaper.IsValid() && S.Faces(DeliverySlip))
	{
		S.SlipSigned=true;
		S.SupplyPaper->DestroyComponent();
		S.Say(TEXT("Caliche Supply: one crate of shop stock, paid by the owner. You file the signed delivery slip."));
		return true;
	}
	if(S.RosterNight>=5 && S.SlipSigned && !S.CrateShelved && S.SupplyCrate.IsValid())
	{
		auto* Crate=S.SupplyCrate.Get();
		const FVector Offset=Crate->GetStaticMesh()->GetBoundingBox().GetCenter()*Crate->GetComponentScale();
		if(S.Hand==EHand::Empty && S.CanReachBox(Crate,DeliverySlip))
		{
			if (!S.Retail.CanReceiveDelivery(false) && !S.LooseBoxes.Contains(S.SupplyCrate))
			{
				S.Say(TEXT("Receiving space is full. Stock the shop floor before lifting this case."));
				return true;
			}
			if (!S.LiftBox(Crate,EHand::SupplyCrate,{56,-29,-38},FRotator::ZeroRotator)) return false;
			S.Say(WorkHint());
			return true;
		}
		const bool ToBackroom=S.Hand==EHand::SupplyCrate && S.BinInReach()!=INDEX_NONE;
		if(S.Hand==EHand::SupplyCrate && (ToBackroom || S.Faces(Marks[2])))
		{
			if (!S.Retail.ReceiveDelivery(ToBackroom))
			{
				S.Say(TEXT("Receiving needs room for one of each line. Try the grocery display or free space in the bins."));
				return true;
			}
			Crate->AttachToComponent(S.M->Web->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
			const FVector Shelf=OpenCartonFloor+FVector(0,.26,.45);
			const FVector Landed=ToBackroom ? S.StockBins[2].Aim+FVector(.35,FS47MidnightBackrooms::LowerShelfOffset(),.0) : Shelf;
			Crate->SetWorldLocationAndRotation(S47Three::ToUE(Landed)-Offset,FRotator::ZeroRotator);
			S.CrateShelved=true; S.Hand=EHand::Empty;
			S.UpdateStockDisplay();
			S.Say(ToBackroom ? TEXT("Received one of each pack into the backroom bins. Handling fee $1.50.")
				: TEXT("Signed supply crate shelved. Surplus goes to backstock. Handling fee $1.50."));
			return true;
		}
	}
	if(S.CircuitOut && S.Faces(Breaker))
	{
		S.SetCircuit(true);
		S.BreakerReset=true;
		if(S.Double==FState::EDouble::Armed) { S.Double=FState::EDouble::Waiting; S.DoubleClock=1.; }
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("switch"),FS47Sound{.Gain=.8f,.At=Breaker.Aim});
		FString Line=TEXT("The relay catches. The shop tubes light up and the county terminal is back.");
		if(CVarCalicheHuntTension.GetValueOnGameThread()!=0 && BreakerDue(S.RosterNight))
		{
			if(S.M->Audio) S.M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.55f,.Rate=.52f,.At=FVector(BayOutside.X,ShopFloor+.35,BayOutside.Y),.When=.85f});
			if(S.RosterNight>=7) Line+=TEXT(" Something shifts past the bay apron as the tubes catch.");
		}
		S.Say(Line);
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: shop circuit reset in the service bay"));
		return true;
	}
	if(S.PlatePanel.IsValid() && (S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PlateMark()))
	{
		S.CopiedPlate=S.VehiclePlate;
		S.Say(TEXT("Noted on pump carbon: NM ") + S.CopiedPlate + TEXT(". Look up the number on the shop terminal."));
		return true;
	}
	if(S.Threats>0 && S.Faces(BellSwitch)) { S.CallShop(); return true; }
	if(S.Threats>0 && HuntLureOn() && S.Hand==EHand::Empty && S.Faces(Marks[0]))
	{
		if(S.CallCooldown>0.) { S.Say(TEXT("Give the desk bell a few seconds.")); return true; }
		S.CallCooldown=12.; S.ListenForBell=6.5; S.InspectVent=false; S.VentCheck=0.; S.Repath=0.;
		if(!S.CounterBell()) S.Bell();
		S.Say(TEXT("Sharp brass ring across the empty shop. Heavy steps turn toward the counter."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: counter desk bell lure rung"));
		return true;
	}
	if(S.Hand==EHand::Empty && DeskRadioOn() && S.Faces(DeskRadioMark) && S.CycleRadio()) return true;
	if(S.Hand==EHand::Empty)
		if(const int32 UvIdx=S.UvClueInView(); UvIdx!=INDEX_NONE)
		{
			S.UvCluesFoundMask|=(1<<UvIdx);
			if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.55f,.At=S.UvClues[UvIdx].Aim});
			S.Say(FState::UvClueText(UvIdx));
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: UV phosphor clue %d inspected (mask=%d)"),UvIdx,S.UvCluesFoundMask);
			return true;
		}
	if (S.Hand==EHand::FleetCase && S.Faces(WholesaleShelf))
	{
		auto* Box=S.FleetBox.Get();
		Box->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Box->SetWorldTransform(S.FleetCaseHome);
		S.Hand=EHand::Empty;
		S.Say(TEXT("Wholesale case returned to the dispatch shelf."));
		return true;
	}
	if (S.Hand==EHand::Empty && S.CanReachBox(S.FleetBox.Get(),WholesaleShelf))
	{
		if (!S.LiftBox(S.FleetBox.Get(),EHand::FleetCase,{62,-27,-34},{0,6,0})) return false;
		S.Say(WorkHint());
		return true;
	}
	if (S.Hand == EHand::FleetCase && (S.Pump == EPump::Parked || S.Pump == EPump::Filling || S.Pump == EPump::Paid) && S.Faces(S.PumpMark()))
	{
		S.Hand = EHand::Empty;
		S.bCaseDelivered = true;
		S.FleetBox->DestroyComponent();
		S.FleetBox.Reset();
		S.Say(TEXT("Driver signed for the case. $3.00 posted to wholesale."));
		return true;
	}
	if((S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PumpMark()))
	{
		if(S.Pump==EPump::Parked) { S.Pump=EPump::Filling; S.HoseVisible(true); S.Say(TEXT("Nozzle latched. The meter starts turning.")); }
		else if(S.Pump==EPump::Paid)
		{
			S.Pump=EPump::Leaving; S.HoseVisible(false); S.CarBlock(false); S.CarSoundLeave();
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: fuel ticket pump %d, %d gallons, %d cents"),S.Number,S.Gallons,S.Gallons*90);
			S.Say(FString::Printf(TEXT("Ticket: pump %d, %d gallons at 90 cents. Paid $%d.%02d."),S.Number,S.Gallons,S.Gallons*90/100,S.Gallons*90%100));
		}
		return true;
	}
	if(S.Hand==EHand::Carton && S.Faces(Marks[2]))
	{
		S.OpenStockCarton();
		S.Say(FString::Printf(TEXT("Carton open. Find the %s label and place the first pack."),StockProduct(S.Retail.NextRow()).Name));
		return true;
	}
	if(S.bUnpacking && S.Hand==EHand::Empty)
	{
		const int32 Row=S.ShelfInReach();
		if(Row!=INDEX_NONE) { S.ShelvePack(Row); return true; }
	}
	if(S.Hand==EHand::Trash && S.Faces(Marks[5]))
	{
		S.Binned=true; S.Hand=EHand::Empty;
		S.Waste=FState::EWaste::Full;
		S.DrawShopLiner(true);
		S.Say(TEXT("The aisle is clear and the waste bin is full. Tie the liner to take it out."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: indoor bin full"));
		return true;
	}
	if(S.Hand==EHand::StockPack)
	{
		const int32 Bin=S.BinInReach();
		if (Bin!=INDEX_NONE)
		{
			if (S.Retail.ReturnPack(Bin)) { S.ReleaseStockPack(); S.Say(TEXT("Pack returned to its bin.")); }
			else S.Say(TEXT("Use the bin marked for the pack in your hand."));
			return true;
		}
		const int32 Facing=S.ShelfInReach();
		if(Facing!=INDEX_NONE)
		{
			if (S.Retail.ShelfPack(Facing)) { S.ReleaseStockPack(); S.Say(TEXT("Pack facing the aisle. It is available to the next shopper.")); }
			else S.Say(Facing==S.Retail.CarriedRow() ? TEXT("This row is full. Return the pack to the backroom.") : TEXT("That price rail belongs to a different product."));
			return true;
		}
	}
	if(S.Hand==EHand::Empty && S.CartonInReach())
	{
		S.LiftCarton(); return true;
	}
	if(S.Hand==EHand::Empty && !S.Binned && S.Faces(Marks[4]))
	{
		S.Carry(EHand::Trash); if(auto* C=S.Rubbish.Get()) C->SetVisibility(false);
		S.Say(WorkHint()); return true;
	}
	if(S.Hand==EHand::Empty && !S.Clean && S.Faces(Marks[3]))
	{
		if(S.SpillTime<=0) { S.SpillTime=1.8; S.Say(TEXT("Pressing absorbent pads into the oil. Stay by the pump.")); }
		return true;
	}
	if(S.Faces(Marks[6]))
	{
		const bool Open=AS47Props::IsDoorOpen(TEXT("gasDoor"));
		S.Front(!Open);
		if(Open)
		{
			if(!S.Bar.IsValid()) S.Bar=S.Prop(TEXT("/Engine/BasicShapes/Cube"),{7983.00,6.45,2067.2},{5,116,7},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
			if(S.Bar.IsValid()) S.Bar->SetVisibility(true);
		}
		else if(S.Bar.IsValid()) S.Bar->SetVisibility(false);
		S.HuntPath.Reset(); S.Repath=0;
		S.Say(Open?TEXT("The steel bar seats in its brackets."):TEXT("Front door unbarred.")); return true;
	}
	if(S.Faces(Marks[7]))
	{
		S47GasBayDoor::SetOpen(!S47GasBayDoor::IsOpen(),false);
		S.HuntPath.Reset(); S.Repath=0;
		S.Say(S47GasBayDoor::IsOpen()?TEXT("The bay shutter rolls up."):TEXT("The bay shutter rattles down.")); return true;
	}
	if(Fixture>=S47CalicheLift::IceFixtureBase) { S.Backrooms.RunFixture(Fixture); return true; } // MODELS5 review: the ice box's door, as the prompt
	// EASY-USE: the back door the prompt named last of all (DoorPrompt(true))
	if(HandsFreeForCarrier() && S.Backrooms.UseDoor(WithPartner ? TOptional<FVector2D>(S.Partner.At) : TOptional<FVector2D>(),true))
	{
		S.Repath=0.; S.HuntPath.Reset(); S.CrawlRepath=0.; S.CrawlPath.Reset();
		return true;
	}
	return false;
}

const FString& FS47MidnightStation::NotedPlate() const { return State->CopiedPlate; }
// ---- S4 TRAFFIC (s47.caliche.Traffic) ----
void FS47MidnightStation::TrafficVisit(int32 Account,bool bCopy,int32 Seed,int32 Night,int32 Slot,int32 FleetPump)
{
	if(State->On && State->Traffic) State->Traffic->Expect(Account,bCopy,Seed,Night,Slot,FleetPump);
}
#if !UE_BUILD_SHIPPING
void FS47MidnightStation::NightAllForTest(int32& Parked,int32& Bells,int32& Takes,int32& Turns,int32& Patches,int32& Glimpses) const
{
	const auto& S=*State;
	Parked=S.Traffic ? S.Traffic->Tally().Parked : 0;
	const auto R=S.Restless.ProbeForTest(); Bells=R.Bells; Takes=R.Takes;
	Turns=S.Turn.TurnsForTest();
	Patches=S.Gore.ClustersLeft();
	Glimpses=S.Glimpse.ShownTonight();
}
#endif
FString FS47MidnightStation::TrafficAuditNote() const { return State->On && State->Traffic ? State->Traffic->AuditNote() : FString(); }
int32 FS47MidnightStation::TrafficTowCents() const { return State->On && State->Traffic ? State->Traffic->TowCents() : 0; } // PLAY-1208
#if !UE_BUILD_SHIPPING
void FS47MidnightStation::TrafficForTest(int32& Parked,int32& DroveOff,int32& LeftStanding,int32& Sweeps,int32& Dark,int32& Passed,int32& LotFull,bool& bQuiet) const
{
	const auto& S=*State;
	const FS47MidnightTraffic::FTally T=S.Traffic ? S.Traffic->Tally() : FS47MidnightTraffic::FTally();
	Parked=T.Parked; DroveOff=T.DroveOff; LeftStanding=T.LeftStanding; Sweeps=T.Sweeps; Dark=T.DarkArrivals; Passed=T.Passed; LotFull=T.LotFull;
	bQuiet=!S.Traffic || (S.Traffic->Quiet() && !S.TrafficDoor.IsSet());
}
#endif
void FS47MidnightStation::StartPumpVisit(int32 PumpNumber,int32 Gallons,const FString& Plate)
{
	auto& S=*State;
	if(!S.On || S.Pump!=EPump::Off) return;
	S.VehiclePlate=Plate; S.Number=FMath::Clamp(PumpNumber,1,2); S.Gallons=FMath::Clamp(Gallons,1,30);
	S.Pump=EPump::Arriving;
	S.Car=S.Prop(TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78"),{S.CarX(),S.M->Player->GroundAt(S.CarX(),S.CarZ,4.7),S.CarZ},{512.6,190.9,138.2});
	if(S.Car.IsValid()) S.Car->SetWorldRotation(FRotator(0,90,0));
	S.CarSoundStart(); // CALICHE-SOUNDS-20261208
	S.Say(S.Number==2?TEXT("A sedan rolls up on the shop side of the regular pump."):TEXT("A sedan rolls up on the road side of the regular pump."));
}
bool FS47MidnightStation::PumpVisitDone() const
{
	return State->Pump==EPump::Leaving || State->Pump==EPump::Gone;
}

void FS47MidnightStation::SetOutWarningSensor()
{
	State->StockDoorSlats();
	auto& S=*State;
	if(!S.On || S.SensorPlace!=ESensorPlace::Off) return;
	S.PortableSensor=S.Prop(TEXT("/Game/FieldInstruments/SM_FieldKit_FieldPhone"),SensorRack.Aim,{26.,17.,12.});
	if(!S.PortableSensor.IsValid())
	{
		UE_LOG(LogS47MidnightStation,Warning,TEXT("Caliche floor alarm: field alarm case mesh unavailable"));
		return;
	}
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche floor alarm: case placed on the vacant scanner counter"));
	S.SensorReady=true; S.SensorPlace=ESensorPlace::Rack; S.SetSensorAt(SensorRack);
	for(const FMark* Mark:{&SensorFront,&SensorBay})
	{
		const double Ground=S.M->Player->GroundAt(Mark->Aim.X,Mark->Aim.Z,5.3);
		if(auto* Pad=S.Prop(TEXT("/Engine/BasicShapes/Cube"),{Mark->Aim.X,Ground+.01,Mark->Aim.Z},{38,31,1.5},TEXT("/Game/Free/Town/gas_station/Materials/M_Brass")))
			S.SensorPads.Add(Pad);
	}
}
FString FS47MidnightStation::SensorReport() const
{
	const auto& S=*State;
	if(S.SensorPlace==ESensorPlace::Off) return {};
	if(S.SensorPlace==ESensorPlace::Front || S.SensorPlace==ESensorPlace::Bay)
		return FString::Printf(TEXT("Portable alarm: %s pad. %s"),S.SensorPlace==ESensorPlace::Front?TEXT("front"):TEXT("service bay"),
			S.SensorFired?TEXT("One contact logged."):TEXT("No contact logged."));
	return TEXT("Portable alarm: no pad armed.");
}
bool FS47MidnightStation::SensorStoppedContact() const { return State->SensorFired && State->ObservedSensorHold>=2.9; }
void FS47MidnightStation::StartHunt(int32 Escaped, int32 Night, int32 HuntsSurvived, int32 Returned, bool bReliefInside)
{
	auto& S=*State;
	// Hunt chain (G-03, G-07): extra threats come only from their switches; with both off this is the d312 hunt.
	bReliefInside=bReliefInside && S.bReliefCopyStays && (S.ReliefWorker.Root.IsValid() || S.ReliefWorker.Static.IsValid());
	// G-13: the handover audit adds its own hunters on the final night (one, two when the desk has too many marks).
	const bool bFinale=S.FinaleMarks>=0;
	const int32 Finale=bFinale ? FinaleThreats(S.FinaleMarks) : 0;
	const int32 Extra=FMath::Max(0,Returned)+(bReliefInside ? 1 : 0)+Finale;
	if(!S.On || Escaped+Extra<=0 || S.Threats || S.Caught) return;
	S.Threats=Escaped+Extra;
	S.HuntExtra=Extra;
	// The finale remembers the hunts the clerk survived: one brings the second hunter, two make it watch your gaze on any night.
	S.GazeSensitive=GazeHunt(Night,HuntsSurvived) || (bFinale && HuntsSurvived>=2);
	// A hunt raised only by the chain is one body and short; the second hunter stays with admitted copies.
	S.Duo=HuntsSurvived>=1 && (Escaped>0 || bFinale);
	if(S.RemotePresent && !S.Duo && !S.GazeSensitive) S.Crew.Begin(S.ClerkHealth);
	if(S.Duo)
	{
		MakeFigure(S.M->Web,S.Leaper,0,true,true);
		S.Leaper.At=BayOutside; S.Leaper.Draw(S.M->Player,false);
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: second body at the bay, earlier hunts survived %d"),HuntsSurvived);
	}
	S.GazeHintGiven=false; S.GazeHeld=false; S.GazeSoundIn=0.;
	S.CallCooldown=0.; S.ListenForBell=0.;
	if(S.Traffic) S.Traffic->DriverGone(); // S4 TRAFFIC (review 8 Dec): a local still walking back to their car is gone; the car stays
	if(S.Traffic) { S.Traffic->HuntBegins(); S.TrafficDoor.Reset(); } // D320: nobody still on the road gets out (S1's door entry walks in on foot)
	S.Restless.Departed(S.RestlessFloor); // D320 (S5 Restless): the customer is gone with the patron below; a lifted unit goes back, nothing is left roaming
	S.Odd.HuntBegins(); // S3 Odd: no guest stays into a hunt
	S.ClearCarry(); S.Patron.Remove(); S.RemoveTag(); S.Visitor=EVisitor::Away;
	// S1 TrueForm: from night 5 the hunt walks in through the open front door as a customer and turns under the tubes; the hunter
	// wears its form. Not with a relief in the bay, a watcher start or a shared shift (their own starts stand).
	// S6 Glimpses: a creature seen tonight starts the hunt where it was seen (after G-07's bay and G-05's watcher), and then the hunt does
	// not walk in at the door (S1): the glimpse already named its body. Asked once per hunt: nothing more is glimpsed tonight.
	// Review 8 Dec: not over G-07's bay, G-05's watcher, G-03's returned driver (its cause names the lot), the finale, a shared shift
	// or a turn still on the floor (S1 adopts that form where it stands).
	FVector2D GlimpseAt=FVector2D::ZeroVector; bool bGlimpseInside=false; FString GlimpseCause;
	const bool bGlimpseStart=S.Glimpse.HuntStart(!bReliefInside && !(WatcherNights() && S.WatcherStep>0) && !S.RemotePresent && !bFinale && !(Escaped<=0 && Returned>0) && !S.Turn.Busy(),
		XZ(S.M->Player->Pos),GlimpseAt,bGlimpseInside,GlimpseCause);
	S.BindTurn();
	const bool bTurnEntry=!bReliefInside && !(WatcherNights() && S.WatcherStep>0) && !S.RemotePresent && !bGlimpseStart && S.Turn.PlanDoorEntry(S.ShopperRole,Night,S.Punch);
	const bool bTurnAdopt=!bTurnEntry && !bReliefInside && !S.RemotePresent && S.Turn.AdoptHunt(); // S1 TrueForm (D319): the form in the shop is the hunter
	MakeFigure(S.M->Web,S.Alien,0,true);
	S.Alien.At=Pavement;
	// G-05 (s47.caliche.WatcherNights): a watcher that has come nearer starts the hunt where it stood. Step 0 keeps d312's pavement.
	const bool bWatcherStart=WatcherNights() && S.WatcherStep>0;
	if(bWatcherStart) S.Alien.At=S.ClearOfBlocks(WatcherHuntStart(S.WatcherStep,WatcherCameraOnly(Night)));
	if(bGlimpseStart) S.Alien.At=S.ClearOfCars(GlimpseAt); // S6 Glimpses (D321: never inside a parked car's walk block)
	// G-07: the uniform signed into the bay is the hunter. It starts where the clerk left it.
	if(bReliefInside) { S.Alien.At=S.ReliefWorker.At; S.ReliefWorker.Remove(); S.bReliefCopyInBay=S.bReliefCopyStays=false; }
	if(bWatcherStart && !bReliefInside)
	{
		// The eyes are the hunter now: they leave their spot, so no second figure glows where the hunt starts or takes the first shot.
		if(S.BinVisit==FState::EBin::Watching) S.RunFromBin();
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: watcher step %d, hunt starts at %.2f,%.2f (%s)"),
			S.WatcherStep,S.Alien.At.X,S.Alien.At.Y,*WatcherPlace(S.WatcherStep,WatcherCameraOnly(Night)));
	}
	S.Alien.Draw(S.M->Player,false);
	const bool bWalkedIn=bTurnEntry && S.Turn.BeginDoorEntry();
	if(bWalkedIn || bTurnAdopt) S47MidnightTurn::Show(S.Alien,false); // S1 TrueForm: held inside the customer until the light comes back
	// G-01: the copies standing by the hopper are gone when the hunt begins.
	const bool bWatchersLeft=!S.CopyWatchers.IsEmpty();
	S.ClearCopyWatchers();
	S.HuntTime=Escaped>0 ? 26+FMath::Min(S.Threats-1,4)*6 : 18;
	if(bFinale) S.HuntTime=30+FMath::Min(S.Threats-1,3)*6;
	S.HasLast=false; S.Repath=0; S.Lost=0; S.PreviousPlayer=XZ(S.M->Player->Pos);
	S.AgitatedTime=0.; S.PrepareCue=0;
	if(CVarCalicheHuntTension.GetValueOnGameThread()!=0)
		FS47CalicheFx::TriggerPowerArc(S.M,S47Three::ToUE(Breaker.Aim));
	S.Footsteps={}; S.HeardRest=0.;
	S.ClearHide(true); if(S.HideActive()) S.LogHideReach(); // s47.caliche.HideRooms: a fresh round of the rooms each hunt
	S.Search=DoorOutside; S.HuntGoal=DoorOutside;
	// G-07: a hunter that starts inside the bay searches inside first (the till, then the patrol after it), so shut
	// outer doors never leave it without a path (review of 58dc07172, item 6a).
	if(bReliefInside) { S.Search=AtTill; S.HuntGoal=AtTill; S.AtDoor=2; }
	if(bGlimpseStart && bGlimpseInside)
	{
		// S6 Glimpses: seen inside, it searches from the till as G-07 does, and it holds where it stands (as a shot stuns it) until the
		// clerk has at least G-07's lead: the relief's spot in the bay to the till, at the hunter's chase pace (review 8 Dec).
		S.Search=AtTill; S.HuntGoal=AtTill; S.AtDoor=2;
		const double Lead=FVector2D::Distance(XZ(ReliefMark.Aim),AtTill)-FVector2D::Distance(GlimpseAt,XZ(S.M->Player->Pos));
		if(Lead>0.) S.ShotStun=FMath::Max(S.ShotStun,Lead/2.65);
	}
	FString Opening=S.Duo && !S.GazeSensitive ? TEXT("Two sets of feet: slow steps by the pumps, a low shape on all fours by the service bay.") : S.GazeSensitive
		? TEXT("A clicking figure at the pumps. Keep it in view. The bell switch on the back of the parts cabinets rings the shop till.")
		: TEXT("Footsteps at the pumps. Hide behind the blue parts cabinets or use their bell switch to draw it to the till.");
	// Hunt chain and watcher openings say where this hunter came from. A gaze hunt keeps its own instruction (keep it in view),
	// so there the cause is put in front of the gaze line instead of replacing it (review of 58dc07172, item 4).
	FString Cause, Hide;
	if(bReliefInside)
	{ Cause=TEXT("The uniform you signed into the service bay turns around."); Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch to draw it to the till."); }
	else if(Escaped<=0 && Returned>0)
	{ Cause=TEXT("Footsteps at the pumps. A driver you turned away has walked back out of the dark lot."); Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch."); }
	else if(bWatcherStart)
	{
		Cause=FString::Printf(TEXT("Footsteps %s, where the red points stood."),*WatcherPlace(S.WatcherStep,WatcherCameraOnly(Night)));
		Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch to draw it to the till.");
	}
	else if(bGlimpseStart) { Cause=GlimpseCause; Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch to draw it to the till."); } // S6 Glimpses
	if(bFinale)
	{
		// G-13: the opening line reads the contract back to the clerk: where the eyes stood, the faces taken, the uniform let in.
		Cause=FString::Printf(TEXT("Handover audit. Footsteps %s."),*WatcherPlace(S.WatcherStep,WatcherCameraOnly(Night)));
		if(!S.FinaleFaces.IsEmpty()) Cause+=FString::Printf(TEXT(" It answers to %s."),*S.FinaleFaces);
		if(S.bFinaleUniform) Cause+=TEXT(" A station uniform walks beside it.");
		Hide=TEXT(" Hold out until the day driver comes. The blue parts cabinets and their bell switch are where they were.");
	}
	// G-13: the finale's cause goes in front of the duo's description, which still says what the second body is.
	if(bFinale && S.Duo && !S.GazeSensitive) Hide=TEXT(" ")+Opening+Hide;
	if(!Cause.IsEmpty())
		Opening=Cause+(S.GazeSensitive ? FString(TEXT(" It clicks. Keep it in view. The bell switch on the back of the parts cabinets rings the shop till.")) : Hide);
	if(bWatchersLeft) Opening=TEXT("The red points by the refuse hopper go out. ")+Opening;
	// s47.caliche.HideRooms: name the new places once, in the same line (none in a shared shift: the latch is not shared).
	if(S.HideActive()) Opening+=TEXT(" The washrooms latch from inside. The janitor closet shuts.");
	// S1 TrueForm (D319): the hunt does not start at the pumps when it walks in at the door or is already standing in the shop
	if(bWalkedIn) Opening.ReplaceInline(TEXT("Footsteps at the pumps."),TEXT("The door chime. A customer walks in out of the dark."));
	else if(bTurnAdopt) Opening.ReplaceInline(TEXT("Footsteps at the pumps."),TEXT("What stood out of the skin has not left."));
	S.Say(Opening);
	if(Extra>0)
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hunt chain start, admitted %d, returned %d, relief in bay %d, threats %d, hunter at %.2f,%.2f, %.0f s"),
			Escaped,Returned,bReliefInside,S.Threats,S.Alien.At.X,S.Alien.At.Y,S.HuntTime);
	if(bFinale)
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: finale hunt night=%d marks=%d taken=%d threats=%d duo=%d gaze=%d step=%d at=%.2f,%.2f time=%.0f"),
			Night,S.FinaleMarks,S.bFinaleTaken,S.Threats,S.Duo,S.GazeSensitive,S.WatcherStep,S.Alien.At.X,S.Alien.At.Y,S.HuntTime);
	S.Bell();
}
int32 FS47MidnightStation::HuntExtraThreats() const { return State->HuntExtra; }

// ---- G-13 contract ending (s47.caliche.ContractEnding) ----
bool FS47MidnightStation::ContractEndingOn() { return CVarCalicheContractEnding.GetValueOnGameThread()!=0; }
bool FS47MidnightStation::SoundsOn() { return CVarCalicheSounds.GetValueOnGameThread()!=0; }
void FS47MidnightStation::SoundsSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	// CALICHE-SOUNDS-20261208: the door chime's threshold, the hose bell's axles and the driver's horn (pure)
	const FVector2D Out(DoorOutside.X,DoorOutside.Y), In(DoorInside.X,DoorInside.Y);
	Check(DoorCrossing(Out,In)==1 && DoorCrossing(In,Out)==-1 && DoorCrossing(In,In)==0 && DoorCrossing(Out,Out)==0
		&& DoorCrossing(FVector2D(Out.X,Out.Y+3.),FVector2D(In.X,In.Y+3.))==0 && DoorCrossing(Pavement,DoorOutside)==0,
		TEXT("Caliche door chime: in through the front door rings, out rings once, standing or passing along the wall does not"));
	int32 Rung=0; double Z=2039.;
	const double Park=2052.75;
	while(Z<Park) { const int32 Was=AxlesOverHose(Z,Park); Z=FMath::Min(Park,Z+3.35/60.); Rung+=AxlesOverHose(Z,Park)-Was; }
	Check(Rung==2 && AxlesOverHose(2039.,Park)==0 && AxlesOverHose(Park,Park)==2,
		FString::Printf(TEXT("Caliche driveway bell: the fleet car's two axles cross the hose before it stops (%d rings)"),Rung));
	bool Horn=HornDue(0.,0)==0 && HornDue(HornTapAfter-.1,0)==0 && HornDue(HornTapAfter,0)==1 && HornDue(HornTapAfter+1.,1)==0
		&& HornDue(HornLongAfter,1)==2 && HornDue(HornLongAfter+1.,2)==0 && HornDue(HornLongAfter+HornRepeatEvery,2)==2;
	Check(Horn && HornTapAfter<HornLongAfter,TEXT("Caliche pump horn: a tap after 20 s kept waiting, a long blast at 45 s, again every minute"));
}
int32 FS47MidnightStation::ContractLength(int32 Night,bool bEnding) { return bEnding && Night>=ExtensionNight ? FinalNight : RosterLength; }
bool FS47MidnightStation::ReturnNight(int32 Night,bool bEnding) { return bEnding && Night==FinalNight-1; }
int32 FS47MidnightStation::DeskMarks(int32 ClosedAccounts,int32 WatcherStep,int32 WrongReliefs,int32 AuditedShots,int32 StaffStruck)
{
	return FMath::Max(0,FMath::Max(0,ClosedAccounts)+FMath::Clamp(WatcherStep,0,MaxWatcherStep)+FMath::Max(0,WrongReliefs)+FMath::Max(0,StaffStruck)
		-PistolCredit(AuditedShots));
}
bool FS47MidnightStation::StaffStruckTonight() const
{
	const auto& S=*State;
	return S.On && ReturnNight(S.RosterNight,ContractEndingOn()) && S.RousedDouble;
}
FString FS47MidnightStation::EndingHeadline(bool bClean,int32 Punch)
{
	return bClean
		? TEXT("HANDED OVER CLEAN   /   The day driver counts the drawer, checks your punch against the county card and signs. The station is his at six. Your contract is closed. Go home.")
		: FString::Printf(TEXT("DAY SHIFT TAKEN   /   The day driver signs the drawer under DESK %03d, your punch, in your coveralls. The county has him on file for the day desk. Your card is not needed. Nobody asks which of you clocks out."),Punch);
}
void FS47MidnightStation::SetContractFinale(int32 AuditMarks,bool bTaken,const FString& TakenFaces,bool bUniform)
{
	auto& S=*State;
	S.FinaleMarks=FMath::Max(0,AuditMarks); S.bFinaleTaken=bTaken; S.FinaleFaces=TakenFaces; S.bFinaleUniform=bUniform;
}
bool FS47MidnightStation::WrongReliefAdmitted() const
{
	const auto& S=*State;
	return S.ExpectedBadge && S.ReliefDecided && S.ReliefAdmitted && S.ShownBadge!=S.ExpectedBadge && S.CountyVisitor==ES47CountyReply::Unanswered;
}
void FS47MidnightStation::EndingSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Off=true, On=true;
	for(int32 Night=1;Night<=20;++Night)
	{
		Off&=ContractLength(Night,false)==RosterLength && !ReturnNight(Night,false);
		On&=ContractLength(Night,true)==(Night>=ExtensionNight ? FinalNight : RosterLength) && ReturnNight(Night,true)==(Night==14);
	}
	// Marks: accounts + eyes + wrong badges + staff struck - pistol credit (at most two), never below zero; three or fewer hand over clean.
	On&=DeskMarks(0,0,0,0)==0 && DeskMarks(2,1,0,0)==3 && HandedOverClean(3) && !HandedOverClean(4) && DeskMarks(1,3,1,0)==5
		&& DeskMarks(1,3,1,2)==3 && DeskMarks(0,0,0,5)==0 && DeskMarks(0,9,0,0)==MaxWatcherStep && FinaleThreats(3)==1 && FinaleThreats(4)==2
		&& DeskMarks(3,3,0,5)==4 && DeskMarks(2,3,0,9)==3 && DeskMarks(0,0,0,0,1)==1 && DeskMarks(2,1,0,0,1)==4 && DeskMarks(1,0,0,1,1)==1
		&& PistolCredit(-1)==0 && PistolCredit(1)==1 && PistolCredit(7)==MaxPistolCredit && PistolCreditFromNight==ExtensionNight;
	const FString Clean=EndingHeadline(true,512), Taken=EndingHeadline(false,512);
	On&=Clean.StartsWith(TEXT("HANDED OVER CLEAN")) && Taken.StartsWith(TEXT("DAY SHIFT TAKEN")) && Taken.Contains(TEXT("DESK 512"));
	for(const TCHAR* Word:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("silhouette"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("cable"),TEXT("thermos"),TEXT("47")})
		On&=!Clean.Contains(Word) && !Taken.Contains(Word);
	Check(Off,TEXT("Caliche contract ending off: 13 nights, no return night"));
	Check(On,TEXT("Caliche contract ending on: 13 nights become 15 from night 10, night 14 returns, audit marks and two outcomes"));
}

// ---- Timecard chain (loop audit 7 Dec): G-05 watcher steps and G-06 carried injury ----
int32 FS47MidnightStation::DeskPunch(int32 Seed,int32 Night)
{
	// The punch is printed to the player (DESK %03d). It has its own stream, so drawing again when the digits read "47"
	// changes nothing else, and every punch without them stays as it was (review of 58dc07172, item 5).
	FRandomStream Punches(HashCombineFast(GetTypeHash(uint32(Seed)^0x636c6572u),GetTypeHash(Night)));
	int32 Punch=Punches.RandRange(100,999);
	while(FString::Printf(TEXT("%03d"),Punch).Contains(TEXT("47"))) Punch=Punches.RandRange(100,999);
	return Punch;
}
bool FS47MidnightStation::WatcherNights() { return CVarCalicheWatcherNights.GetValueOnGameThread()!=0; }
bool FS47MidnightStation::WatcherCameraOnly(int32 Night) { return Night>=7; }
int32 FS47MidnightStation::NextWatcherStep(int32 Step,bool bSeen)
{
	Step=FMath::Clamp(Step,0,MaxWatcherStep);
	return bSeen ? FMath::Min(Step+1,MaxWatcherStep) : Step;
}
FVector2D FS47MidnightStation::WatcherSpot(int32 Step,bool bCameraOnly)
{
	Step=FMath::Clamp(Step,0,MaxWatcherStep);
	if(bCameraOnly)
	{
		// Nights 7 on: along the pump camera's line of sight, from the far pump to the apron under the lens.
		const auto& Pumps=S47MidnightWatch::Cameras[2];
		const FVector2D Mount(Pumps.Mount.X,Pumps.Mount.Z), Axis=FVector2D(Pumps.Aim.X-Pumps.Mount.X,Pumps.Aim.Z-Pumps.Mount.Z).GetSafeNormal();
		const double Range[MaxWatcherStep+1]={18.,10.,6.5,3.9};
		return Mount+Axis*Range[Step];
	}
	// Road (the middle of d312's roadside spots), shop side of the pump island, outside the till window, outside the front door.
	const FVector2D Spots[MaxWatcherStep+1]={{8013.2,2076.9},{7988.45,2058.2},{7985.4,2070.4},{DoorOutside.X+.4,DoorOutside.Y}};
	return Spots[Step];
}
FVector2D FS47MidnightStation::WatcherHuntStart(int32 Step,bool bCameraOnly)
{
	return FMath::Clamp(Step,0,MaxWatcherStep)==0 ? Pavement : WatcherSpot(Step,bCameraOnly);
}
FString FS47MidnightStation::WatcherPlace(int32 Step,bool bCameraOnly)
{
	const TCHAR* Places[MaxWatcherStep+1]={TEXT("by the road"),TEXT("at the pump island"),TEXT("outside the till window"),TEXT("outside the front door")};
	const TCHAR* Apron[MaxWatcherStep+1]={TEXT("past the far pump"),TEXT("at the pump island"),TEXT("on the apron"),TEXT("on the apron under the camera")};
	const int32 At=FMath::Clamp(Step,0,MaxWatcherStep);
	return bCameraOnly ? Apron[At] : Places[At];
}
FString FS47MidnightStation::WatcherNotice(int32 Step,bool bCameraOnly)
{
	const TCHAR* Notes[MaxWatcherStep+1]={TEXT(""),
		TEXT("Day driver's note: somebody stood at the pump island all night. Never bought fuel."),
		TEXT("Day driver's note: smudges on the till window, outside, at head height."),
		TEXT("Day driver's note: the front mat was turned around this morning. Nobody signed for a delivery.")};
	const int32 At=FMath::Clamp(Step,0,MaxWatcherStep);
	if(!At) return {};
	return FString(Notes[At])+(bCameraOnly ? TEXT(" Watch the pump camera.") : TEXT(""));
}
void FS47MidnightStation::SetWatcherStep(int32 Step) { State->WatcherStep=FMath::Clamp(Step,0,MaxWatcherStep); }
bool FS47MidnightStation::WatcherSeenTonight() const { return State->SawWatcher || State->BinPile.DrawsWatcher(); } // BINPILE: an overflowing heap left for the morning draws the eyes a step nearer, as a look does
void FS47MidnightStation::WatchCameraFrame(const FVector& Mount,const FVector& Aim,double FovDegrees)
{
	auto& S=*State;
	if(S.On && !S.RemotePresent) S.Glimpse.CameraFrame(Mount,Aim,FovDegrees); // S6 Glimpses: the aisle customer and the one behind the clerk live on CAM 01
	if(S.On) S.Odd.CameraFrame(Mount,Aim,FovDegrees); // S3 Odd: the hairy one on the rear-door camera
	// S1 TrueForm: from night 5 a served copy standing by the hopper (G-01) turns when the station watch shows it.
	if(S.On && S.Turn.CanBegin() && !S.RemotePresent && S.RosterNight>=S47MidnightTurn::FirstNight && !S.Threats && !S.Odd.Busy()) // S3 Odd: not with a guest here
		for(int32 I=0;I<S.CopyWatchers.Num();++I)
		{
			const FVector Lens=S47Three::ToUE(Mount), Head=S47Three::ToUE(FVector(S.CopyWatchers[I].At.X,S.YardGround+1.5,S.CopyWatchers[I].At.Y));
			FHitResult Block;
			if(!S47MidnightTurn::InPicture(Lens,S47Three::ToUE(Aim)-Lens,Head,FovDegrees) || S.VisibleHit(Lens+(Head-Lens).GetSafeNormal()*50.,Head,Block,true)) continue;
			S.BindTurn();
			S.Turn.Begin(S47MidnightTurn::TakeFigure(S.CopyWatchers[I]),INDEX_NONE,S.RosterNight,S.Punch,S47MidnightTurn::ESite::Bin,0);
			S.CopyWatchers.RemoveAt(I);
			break;
		}
	if(S.On) S.Restless.CameraFrame(S.RestlessFloor,Mount,Aim,FovDegrees); // S5 Restless
	if(!WatcherNights() || !S.On || S.SawWatcher || S.BinVisit!=FState::EBin::Watching || !S.BinVisitor.DistantEyes[0].IsValid()) return;
	const FVector From=S47Three::ToUE(Mount), Eyes=S.BinVisitor.DistantEyes[0]->GetComponentLocation();
	const FVector Axis=(S47Three::ToUE(Aim)-From).GetSafeNormal(), To=Eyes-From;
	// Inside the picture with a margin, and nothing solid between the lens and the eyes (the first half metre is the housing).
	if(To.Size()<60. || FVector::DotProduct(To.GetSafeNormal(),Axis)<FMath::Cos(FMath::DegreesToRadians(FovDegrees*.45))) return;
	FHitResult Block;
	if(S.VisibleHit(From+To.GetSafeNormal()*50.,Eyes,Block,true)) return;
	S.NoteWatcherSeen(true);
}
bool FS47MidnightStation::CarryInjuryOn() { return CVarCalicheCarryInjury.GetValueOnGameThread()!=0; }
int32 FS47MidnightStation::NextHealthCap(int32 Lowest)
{
	// Half of tonight's worst damage stays as a stiff shoulder; never below MinCarriedHealth, and an unhurt night heals half of it.
	const int32 Stiff=(100-FMath::Clamp(Lowest,0,100))/2;
	return FMath::Clamp(100-Stiff,MinCarriedHealth,100);
}
void FS47MidnightStation::CarryInjury(int32 Cap)
{
	auto& S=*State;
	S.HealthCap=FMath::Clamp(Cap,MinCarriedHealth,100);
	S.ClerkHealth=S.LowestHealth=S.HealthCap;
	if(S.HealthCap<100) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: carried injury, health limit %d of 100 at clock-in"),S.HealthCap);
}
int32 FS47MidnightStation::HealthCap() const { return State->HealthCap; }
int32 FS47MidnightStation::LowestHealthTonight() const { return State->LowestHealth; }
FString FS47MidnightStation::InjuryNotice(int32 Cap)
{
	if(Cap>=100) return {};
	return FString::Printf(TEXT("Stiff shoulder from the last shift. Health holds at %d/100 until you use the first-aid tin on the blue parts cabinets."),FMath::Clamp(Cap,MinCarriedHealth,100));
}
void FS47MidnightStation::TimecardChainSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Watch=NextWatcherStep(0,false)==0 && NextWatcherStep(0,true)==1 && NextWatcherStep(2,true)==3 && NextWatcherStep(MaxWatcherStep,true)==MaxWatcherStep
		&& NextWatcherStep(-4,false)==0 && NextWatcherStep(99,false)==MaxWatcherStep && WatcherHuntStart(0,false).Equals(Pavement) && WatcherHuntStart(0,true).Equals(Pavement)
		&& !WatcherCameraOnly(6) && WatcherCameraOnly(7) && WatcherNotice(0,false).IsEmpty();
	// Each step stands nearer the front door, both in plain view and on the camera line.
	for(const bool bCamera:{false,true})
		for(int32 Step=1;Step<=MaxWatcherStep;++Step)
		{
			Watch&=FVector2D::Distance(WatcherSpot(Step,bCamera),DoorOutside)<FVector2D::Distance(WatcherSpot(Step-1,bCamera),DoorOutside);
			Watch&=WatcherHuntStart(Step,bCamera).Equals(WatcherSpot(Step,bCamera)) && !WatcherNotice(Step,bCamera).IsEmpty();
		}
	Check(Watch,TEXT("Caliche watcher: a look moves it one step nearer (road, pump island, window, door) and no further; unseen it stays; the hunt starts where it stands"));
	// G-05 despawn sightline protection and pump-island clearance (headless-safe).
	const FVector2D DoorWatcher=WatcherSpot(3,false), WindowWatcher=WatcherSpot(2,false);
	const bool bSightSafe=!WatcherDespawnsForClerk(DoorInside,DoorWatcher,[]{ return false; })
		&& !WatcherDespawnsForClerk({7982.3,2070.4},WindowWatcher,[]{ return false; })
		&& WatcherDespawnsForClerk({DoorWatcher.X+2.5,DoorWatcher.Y},DoorWatcher,[]{ return true; })
		&& !WatcherDespawnsForClerk({DoorWatcher.X+4.2,DoorWatcher.Y},DoorWatcher,[]{ return true; });
	Check(bSightSafe,TEXT("Caliche watcher despawn: an indoor clerk behind a wall or shut door within 3.5 m does not clear the eyes; clear sight within 3.5 m does"));
	TArray<FS47Rect> FullIslandBlocks, IslandPartBlocks;
	{
		FS47Rect TownIsland; TownIsland.Id=TEXT("prop:gasStation:0");
		TownIsland.MinX=S47MidnightIsland::IslandMinX; TownIsland.MaxX=S47MidnightIsland::IslandMaxX;
		TownIsland.MinZ=S47MidnightIsland::IslandMinZ; TownIsland.MaxZ=S47MidnightIsland::IslandMaxZ;
		FullIslandBlocks.Add(TownIsland);
		FS47Rect ExportIsland;
		ExportIsland.MinX=S47MidnightIsland::ExportMinX; ExportIsland.MaxX=S47MidnightIsland::ExportMaxX;
		ExportIsland.MinZ=S47MidnightIsland::ExportMinZ; ExportIsland.MaxZ=S47MidnightIsland::ExportMaxZ;
		FullIslandBlocks.Add(ExportIsland);
		const S47MidnightIsland::FBlock* Parts=nullptr;
		const int32 PartCount=S47MidnightIsland::Blocks(Parts);
		for(int32 I=0;I<PartCount;++I)
		{
			FS47Rect Part; Part.Id=FString(TEXT("midnight:island:"))+Parts[I].Name;
			Part.MinX=Parts[I].MinX; Part.MaxX=Parts[I].MaxX; Part.MinZ=Parts[I].MinZ; Part.MaxZ=Parts[I].MaxZ;
			IslandPartBlocks.Add(Part);
		}
	}
	auto CanReachDoor=[](const FVector2D& From,const TArray<FS47Rect>& Obstacles)
	{
		return FS47ThreatNavigation::SegmentClear(From,From,Obstacles,.14)
			&& !FS47ThreatNavigation::FindPath(From,DoorOutside,{DoorOutside,Pavement},Obstacles,.14,[](const FVector2D&,const FVector2D&){ return true; }).IsEmpty();
	};
	bool bIslandClear=true;
	for(const bool bCamera:{false,true})
		for(int32 Step=0;Step<=MaxWatcherStep;++Step)
		{
			const FVector2D Spot=WatcherHuntStart(Step,bCamera);
			bIslandClear&=CanReachDoor(Spot,FullIslandBlocks) && CanReachDoor(Spot,IslandPartBlocks)
				&& ClearPointOfBlocks(Spot,FullIslandBlocks).Equals(Spot,1e-4)
				&& ClearPointOfBlocks(Spot,IslandPartBlocks).Equals(Spot,1e-4);
		}
	const FVector2D RescuedFull=ClearPointOfBlocks({7989.75,2058.2},FullIslandBlocks);
	const FVector2D RescuedPart=ClearPointOfBlocks({7989.75,2058.2},IslandPartBlocks);
	bIslandClear&=CanReachDoor(RescuedFull,FullIslandBlocks) && CanReachDoor(RescuedPart,IslandPartBlocks);
	Check(bIslandClear,TEXT("Caliche watcher hunt spawn: every watcher step clears the pump island and its fixtures with a valid path to the shop door"));
	bool Injury=NextHealthCap(100)==100 && NextHealthCap(50)==75 && NextHealthCap(0)==MinCarriedHealth && NextHealthCap(-20)==MinCarriedHealth
		&& NextHealthCap(MinCarriedHealth)>MinCarriedHealth && InjuryNotice(100).IsEmpty() && !InjuryNotice(70).IsEmpty();
	// Unhurt nights heal a stiff shoulder back to full within a contract.
	int32 Cap=MinCarriedHealth, Nights=0;
	while(Cap<100 && Nights<13) { const int32 Next=NextHealthCap(Cap); Injury&=Next>Cap; Cap=Next; ++Nights; }
	bool Punches=true;
	for(int32 Seed=0;Seed<400;++Seed)
		for(int32 Night=1;Night<=16;++Night)
		{
			const int32 Punch=DeskPunch(Seed,Night);
			Punches&=Punch>=100 && Punch<=999 && !FString::Printf(TEXT("%03d"),Punch).Contains(TEXT("47")) && Punch==DeskPunch(Seed,Night);
		}
	Check(Punches,TEXT("Caliche desk punch: three digits, the same for a seed and night, never reads 47"));
	Check(Injury && Cap==100,FString::Printf(TEXT("Caliche carried injury: half the worst damage stays, never below %d; unhurt nights heal it to 100 in %d nights"),MinCarriedHealth,Nights));
	// G-13 rides on this registered test so the HUD self-test list needs no new entry.
	EndingSelfTest(Check);
	S47MidnightTurn::SelfTest(Check); // S1 TrueForm likewise
	SoundsSelfTest(Check); // CALICHE-SOUNDS-20261208 likewise
	S47MidnightTraffic::SelfTest(Check); // S4 TRAFFIC likewise
	FS47MidnightBackrooms::EasyUseSelfTest(Check); // EASY-USE likewise
	FS47MidnightGore::MopWaterSelfTest(Check); // PLAY-1208
	S47MidnightBinPile::SelfTest(Check); // BINPILE
	S47MidnightIsland::SelfTest(Check); // PLAY-1208
	bool bNextOn=false;
	const FString S1=NextRadioStation(TEXT("caliche"),false,bNextOn); const bool bOn1=bNextOn;
	const FString S2=NextRadioStation(S1,bOn1,bNextOn); const bool bOn2=bNextOn;
	const FString S3=NextRadioStation(S2,bOn2,bNextOn); const bool bOn3=bNextOn;
	const FString S4=NextRadioStation(S3,bOn3,bNextOn); const bool bOn4=bNextOn;
	const bool bRadioOk=(S1==TEXT("caliche") && bOn1 && S2==TEXT("roswell") && bOn2 && S3==TEXT("far") && bOn3 && !bOn4 && S4==TEXT("caliche"))
		&& RadioDuckedForState(true,false) && RadioDuckedForState(false,true) && !RadioDuckedForState(false,false);
	Check(bRadioOk,TEXT("Caliche D330 desk radio: dial cycles 1420 -> 1230 -> 1090 -> off -> 1420 and ducks on interview/outage"));
	const bool bUpgOk=(UpgradeCostCents(0)==400 && UpgradeCostCents(1)==500 && UpgradeCostCents(2)==600 && UpgradeCostCents(3)==500
		&& BraceBlowLimit(false)==2 && BraceBlowLimit(true)==3);
	Check(bUpgOk,TEXT("Caliche D330 shop upgrades: prices, extra shell capacity and reinforced door wedge (3 blows)"));
	const bool bUvOk=(ComputeUvNoteReveal(false,120.,1.,false)==0. && ComputeUvNoteReveal(true,200.,0.98,false)>0.8
		&& ComputeUvNoteReveal(true,500.,0.95,false)==0. && ComputeUvNoteReveal(true,500.,0.95,true)>0.3);
	Check(bUvOk,TEXT("Caliche D330 UV notes: hidden in white light, scaled by beam alignment and extended by 365 nm bulb upgrade"));
	const FVector CartonEyeUE=S47Three::ToUE(Marks[1].Stand+FVector(0.,ClerkEyeHeightM,0.));
	const FVector BinEyeUE=S47Three::ToUE(Marks[5].Stand+FVector(0.,ClerkEyeHeightM,0.));
	const FVector CartonAimUE=S47Three::ToUE(Marks[1].Aim);
	const FVector BinAimUE=S47Three::ToUE(Marks[5].Aim);
	const FVector AimCartonFwd=(CartonAimUE-CartonEyeUE).GetSafeNormal();
	const FVector AimBinFromCartonFwd=(BinAimUE-CartonEyeUE).GetSafeNormal();
	const FVector AimBinFromBinFwd=(BinAimUE-BinEyeUE).GetSafeNormal();
	const bool bCartonBeatsWaste=WithinAimConeUE(CartonEyeUE,AimCartonFwd,CartonAimUE)
		&& WithinAimConeUE(CartonEyeUE,AimCartonFwd,BinAimUE)
		&& ResolveShopWasteUse(CartonEyeUE,AimCartonFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(CartonEyeUE,AimCartonFwd,BinAimUE,true,CartonAimUE))==EWasteUse::None
		&& ResolveShopWasteUse(CartonEyeUE,AimCartonFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(CartonEyeUE,AimCartonFwd,BinAimUE,false,CartonAimUE))==EWasteUse::Tie;
	Check(bCartonBeatsWaste,TEXT("Caliche Carton vs WasteUse: aiming at Carton.Aim from Carton.Stand lets usable Carton beat peripheral Tie and lift the full trash bag"));
	const bool bWasteWinsDirect=WithinAimConeUE(CartonEyeUE,AimBinFromCartonFwd,BinAimUE)
		&& ResolveShopWasteUse(CartonEyeUE,AimBinFromCartonFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(CartonEyeUE,AimBinFromCartonFwd,BinAimUE,true,CartonAimUE))==EWasteUse::Tie
		&& WithinAimConeUE(BinEyeUE,AimBinFromBinFwd,BinAimUE)
		&& ResolveShopWasteUse(BinEyeUE,AimBinFromBinFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(BinEyeUE,AimBinFromBinFwd,BinAimUE,true,CartonAimUE))==EWasteUse::Tie
		&& FState::WastePrompt(EWasteUse::Tie)==TEXT("Tie and lift the full trash bag");
	Check(bWasteWinsDirect,TEXT("Caliche Carton vs WasteUse: aiming at Marks[5].Aim from Carton.Stand or Bin.Stand keeps Tie and lift the full trash bag"));
}
bool FS47MidnightStation::ReliefCopyHunts() { return CVarCalicheReliefCopyHunts.GetValueOnGameThread()!=0; }
bool FS47MidnightStation::ReliefCopyInside() const
{
	const auto& S=*State;
	// Counted from the moment it is signed in; it may still be walking to the bay when the last customer leaves.
	return S.On && S.bReliefCopyStays && ReliefCopyHunts() && (S.ReliefWorker.Root.IsValid() || S.ReliefWorker.Static.IsValid());
}
int32 FS47MidnightStation::ExtraHuntThreats(int32 Night,int32 TurnedAway,bool bReliefCopy,bool bReturnOn,bool bReliefOn)
{
	// G-03: from night 5, two or more copies turned away and not shot send one back after closing.
	const int32 Returning=(bReturnOn && Night>=5 && TurnedAway>=2) ? 1 : 0;
	// G-07: a relief copy signed into the bay joins in.
	return Returning+((bReliefOn && bReliefCopy) ? 1 : 0);
}
void FS47MidnightStation::HuntChainSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	using A=ES47MidnightAction;
	bool Gate=true;
	for(int32 Night=1;Night<=14;++Night)
		for(int32 Away=0;Away<=4;++Away)
		{
			Gate&=ExtraHuntThreats(Night,Away,true,false,false)==0 && ExtraHuntThreats(Night,Away,false,true,true)==((Night>=5 && Away>=2) ? 1 : 0);
			Gate&=ExtraHuntThreats(Night,Away,true,true,true)==((Night>=5 && Away>=2) ? 2 : 1) && ExtraHuntThreats(Night,Away,true,false,true)==1;
		}
	Check(Gate,TEXT("Caliche hunt chain gate: switches off add nothing; two turned-away copies from night 5 add one; an admitted relief copy adds one"));
	// Turned away and not shot is what returns: refuse every visit, then shoot every visit, on the same roster.
	bool Count=true;
	for(int32 Seed:{46,47,54})
	{
		FS47MidnightCounter Refused, Shot;
		Refused.Start(Seed,6,{}); Shot.Start(Seed,6,{});
		while(Refused.BeginCustomer()) Count&=Refused.Choose(A::Refuse);
		while(Shot.BeginCustomer()) Count&=Shot.Choose(A::Shoot);
		Count&=Refused.Completed()==FS47MidnightCounter::CustomersPerShift && Refused.ReturningCopies()==FS47MidnightCounter::CustomersPerShift-Refused.WrongRefusals()
			&& Refused.ReturningCopies()>=2 && Shot.ReturningCopies()==0 && Shot.AliensStopped()==Refused.ReturningCopies() && !Refused.EscapedAliens();
	}
	Check(Count,TEXT("Caliche returning copies: every refused copy counts, a shot copy never returns, locals never count"));
#if !UE_BUILD_SHIPPING
	bool MemosOk=true;
	FString PrevMemo;
	for(int32 NightNum=1;NightNum<=15;++NightNum)
	{
		const FString MText=FS47MidnightShift::CountyMemoForNight(NightNum);
		MemosOk&=!MText.IsEmpty() && MText!=PrevMemo;
		PrevMemo=MText;
	}
	Check(MemosOk,TEXT("Caliche County shift memos: all 15 nights produce distinct non-empty bureaucratic notices"));
#endif
	// 8 Dec: the closer look (s47.caliche.CloserLook) and the hiding rooms (s47.caliche.HideRooms) run their pure checks with the hunt chain's.
	S47MidnightCloserLook::SelfTest(Check);
	FS47MidnightHide::SelfTest(Check);
	FS47MidnightGore::SelfTest(Check); // S2 GORE
	FS47MidnightRestless::SelfTest(Check); // S5 Restless
	S47MidnightGlimpse::SelfTest(Check); // S6 Glimpses
	S47MidnightOdd::SelfTest(Check); // S3 Odd
	S47MidnightDeathAnim::SelfTest(Check); // DEATHANIM
	S47MidnightStaffRoom::SelfTest(Check); // STAFF ROOM
	S47MidnightTakeFx::SelfTest(Check); // TAKE-FX
}
bool FS47MidnightStation::UvTellsOn() { return CVarCalicheUvTells.GetValueOnGameThread()!=0; }
bool FS47MidnightStation::HuntLureOn() { return CVarCalicheHuntLure.GetValueOnGameThread()!=0; }
int32 FS47MidnightStation::UvCluesFoundCount() const
{
	return State ? static_cast<int32>(FMath::CountBits(static_cast<uint32>(State->UvCluesFoundMask & 0x7))) : 0;
}
int32 FS47MidnightStation::UvBonusCents() const
{
	return (UvTellsOn() && State && State->On) ? UvCluesFoundCount()*50 : 0;
}
FString FS47MidnightStation::UvReport() const
{
	const int32 Found=UvCluesFoundCount();
	if(!State || !State->On || !UvTellsOn() || Found<=0) return FString();
	return FString::Printf(TEXT("UV phosphor field log: %d/3 Reyes markings logged under 365 nm beam (+%d cents hazard credit)."),Found,UvBonusCents());
}
bool FS47MidnightStation::VisitorFaceInFocus() const
{
	if(!State || !State->On || !IsValid(State->M) || !IsValid(State->M->Player) || !AtCounter()) return false;
	return FVector2D::Distance(XZ(State->M->Player->Pos),State->Patron.At)<=3.15
		&& State->AimHitsFigure(State->Patron,nullptr,350.);
}
bool FS47MidnightStation::DeskRadioOn() { return CVarCalicheDeskRadio.GetValueOnGameThread()!=0; }
bool FS47MidnightStation::UpgradesOn() { return CVarCalicheShopUpgrades.GetValueOnGameThread()!=0; }
void FS47MidnightStation::SetPatronIsCopy(bool bCopy) { if(State) State->PatronUvCopy=bCopy; }
void FS47MidnightStation::SetShopUpgrades(int32 Mask)
{
	if(!State) return;
	State->ShopUpgradesMask=Mask & 0xF;
	if(State->On && State->Cartridges==6 && MaxRounds()==8) State->Cartridges=8;
}
int32 FS47MidnightStation::ShopUpgrades() const { return State ? (State->ShopUpgradesMask & 0xF) : 0; }
int32 FS47MidnightStation::MaxRounds() const { return (State && UpgradesOn() && (State->ShopUpgradesMask & 1)!=0) ? 8 : 6; }
int32 FS47MidnightStation::UpgradeCostCents(int32 Bit)
{
	static constexpr int32 Costs[]={400,500,600,500};
	return (Bit>=0 && Bit<4) ? Costs[Bit] : 0;
}
const TCHAR* FS47MidnightStation::UpgradeLabel(int32 Bit)
{
	switch(Bit)
	{
	case 0: return TEXT("Extended box (+2 shells: 8 rounds)");
	case 1: return TEXT("Reinforced brace wedge (3 blows to break)");
	case 2: return TEXT("Forecourt apron motion ping on arrival");
	case 3: return TEXT("365 nm high-output UV bulb (+range)");
	default: return TEXT("");
	}
}
int32 FS47MidnightStation::BraceBlowLimit(bool bReinforced) { return bReinforced ? 3 : 2; }
FString FS47MidnightStation::NextRadioStation(const FString& Current, bool bCurrentlyOn, bool& bNextOn)
{
	if(!bCurrentlyOn) { bNextOn=true; return TEXT("caliche"); }
	if(Current==TEXT("caliche")) { bNextOn=true; return TEXT("roswell"); }
	if(Current==TEXT("roswell")) { bNextOn=true; return TEXT("far"); }
	bNextOn=false;
	return TEXT("caliche");
}
bool FS47MidnightStation::RadioDuckedForState(bool bTalking, bool bCircuitOut) { return bTalking || bCircuitOut; }
double FS47MidnightStation::ComputeUvNoteReveal(bool bUvLit, double DistCm, double Dot, bool bHighBulb)
{
	if(!bUvLit || DistCm<=1.) return 0.;
	const double MaxDist=bHighBulb ? 560. : 420.;
	const double MinDot=bHighBulb ? 0.80 : 0.86;
	if(DistCm>MaxDist || Dot<=MinDot) return 0.;
	const double DistW=FMath::Clamp((MaxDist-DistCm)/(MaxDist*0.35),0.,1.);
	const double DotW=FMath::Clamp((Dot-MinDot)/(1.-MinDot),0.,1.);
	return FMath::Clamp(0.35+0.65*FMath::Min(DistW,DotW),0.,1.);
}
#if !UE_BUILD_SHIPPING
FString FS47MidnightStation::RadioStationForTest() const
{
	return (State && State->DeskRadioReceiver) ? State->DeskRadioReceiver->Station : FString();
}
bool FS47MidnightStation::RadioLitForTest() const
{
	return State && State->DeskRadioReceiver && State->DeskRadioReceiver->bOn;
}
bool FS47MidnightStation::CycleRadioForTest() { return State ? State->CycleRadio() : false; }
bool FS47MidnightStation::InspectUvClueForTest(int32 Index)
{
	if(!State || !State->On || Index<0 || Index>=State->UvClues.Num()) return false;
	State->UvCluesFoundMask|=(1<<Index);
	return true;
}
bool FS47MidnightStation::PatronUvSheenActiveForTest() const { return State && State->PatronUvSheenActive; }
#endif
void FS47MidnightStation::Step(double Dt, bool bDriverInterview)
{
	if(State->On) { State->WashroomRolls.Step(State->M,Dt); State->Backrooms.StepFixtures(Dt); }
	if(State->On && State->Visitor==EVisitor::Leaving) State->CarryBag(Dt);
	auto& S=*State;
	if(S.On && S.Caught && Dt>0) S.Turn.Step(Dt); // S1 TrueForm (D319): the moment finishes (light, view) with the clerk down
	if(S.On && Dt>0) S.TakeFx.Step(Dt); // TAKE-FX: before the caught return, so a taking runs to its white with the clerk down
	if(S.On) S.TakeFreeze(S.Caught && !S.Crew.Active && S.TakeFx.HoldsReport()); // TAKE-FX: held still on the floor while it takes the clerk
	if(!S.On || Dt<=0 || !IsValid(S.M) || !S.M->Player || S.Caught) return;
	S.StepUvClues();
	S.StepDeskRadio(Dt,bDriverInterview);
	S.StepPatronUvAndTells(Dt);
	S.AgitatedTime=FMath::Max(0.,S.AgitatedTime-Dt);
	S.Backrooms.SetLatchAllowed(S.HideActive()); // s47.caliche.HideRooms: the washroom latch (cleared with the switch off or a partner on)
	S.StaffRoom.Step(S.HideActive(),Dt); // STAFF ROOM: out of the end locker when the hide rooms go off or the clerk walks out
	S.StepExtraClerk(Dt);
	S.StepDouble(Dt); S.StepBin(Dt);
	S.BinPile.Step(Dt); // BINPILE: the flies over the heap
	S.StepCopyWatchers(Dt);
	S.Turn.Step(Dt); // S1 TrueForm
	if(bDriverInterview) S.Glimpse.Settle(); else S.Glimpse.Step(Dt); // S6 Glimpses (review 8 Dec: the driver interview is a paper)
	if(!bDriverInterview) S.Odd.Step(Dt); // S3 Odd
	S.MoveWheel(Dt);
	S47GasBayDoor::Update(S.M);
	S.DrivePump(Dt);
	S.StepTraffic(Dt); // S4 TRAFFIC
	{ FVector2D Door; if(S.Traffic && !S.Threats && S.Traffic->TakeDriver(Door)) { S.TrafficDoor=Door; Arrive(S.TrafficAppearance,S.TrafficTag,S.TrafficPacket,S.TrafficRows); } }
	S.BagGroceries(Dt);
	S.WipeCheckout(Dt);
	S.Gore.Step(Dt,S.M->Player->Pos,S.M->Player->FloorY,S.ClerkHealth,S.Hand==EHand::Mop ? S.Mop.Get() : nullptr); // S2 GORE
	S.TintMop(S.Gore.MopWaterDirty()); // PLAY-1208 (s47.caliche.MopWater)
	S.DeathAnim.Step(Dt); // DEATHANIM: after the figures are drawn (a hit plays over the tall clerk's own clips)
	if (S.MorningDriver.Root.IsValid() || S.MorningDriver.Static.IsValid())
		S.MorningDriver.Draw(S.M->Player, false);
	S.AdvanceShiftEvents(Dt);
	S.AdvanceAisleVisitor(Dt);
	S.StepRecovery(Dt);
	if (S.ReloadTime > 0.)
	{
		S.ReloadTime = FMath::Max(0., S.ReloadTime - Dt);
		if (S.ReloadTime == 0.) { const int32 Cap = MaxRounds(); S.Cartridges = Cap; S.Say(FString::Printf(TEXT("Station pistol ready. %d rounds."), Cap)); }
	}
	if(S.SpillTime>0)
	{
		if(FVector2D::Distance(XZ(S.M->Player->Pos), XZ(Marks[3].Aim))>2.15) S.SpillTime=0;
		else if((S.SpillTime-=Dt)<=0)
		{
			S.Clean=true;
			if(S.Stain.IsValid()) S.Stain->SetVisibility(false);
			S.Say(TEXT("The concrete is dry. Forecourt checked."));
		}
	}
	if(S.Visitor!=EVisitor::Away)
	{
		const FVector2D Before=S.Patron.At;
		// S2 GORE: a local stops in the doorway at blood in the shop; a copy walks through it and leaves prints
		const bool GoreHold=S.Gore.HoldAtDoor(Dt,S.Patron.At,S.Visitor==EVisitor::Browsing,DoorOutside,DoorInside,S.Patron.Yaw);
		const bool PileHold=!GoreHold && S.BinPile.HoldPast(Dt,S.Patron.At,S.Visitor==EVisitor::Browsing,S.Patron.Yaw); // BINPILE: limbs over the rim
		const bool Moved=!GoreHold && !PileHold && S.Move(S.Patron,S.CustomerPath,1.55,Dt);
		if(GoreHold || PileHold) S.Patron.Draw(S.M->Player,false);
		S.Gore.VisitorStep(Before,S.Patron.At,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor));
		S.ChimeIfCrossed(Before,S.Patron.At); // CALICHE-SOUNDS-20261208
		if(S.CustomerPath.IsEmpty())
		{
			if(S.Visitor==EVisitor::Browsing)
			{
				if((S.BrowseTime-=Dt)<=0)
				{
					bool Detour=false;
					if (S.RequestedRows)
					{
						S.ReserveRequest=S.RequestedRows;
						if (FVector2D::Distance(S.Patron.At,XZ(Marks[2].Stand))<.7)
							S.ReserveRequest=S.Retail.PickForCounter(S.RequestedRows,false);
						S.DisplaySales+=FMath::CountBits(uint32(S.RequestedRows^S.ReserveRequest));
						S.RequestedRows=0;
						S.UpdateStockDisplay();
					}
					if (S.CheckedSecondShelf && S.ReserveRequest && FVector2D::Distance(S.Patron.At,ReserveVisit)<.7)
					{
						S.UnavailableRows=S.Retail.PickForCounter(S.ReserveRequest,true);
						S.ReserveSales+=FMath::CountBits(uint32(S.ReserveRequest^S.UnavailableRows));
						S.ReserveRequest=0;
						S.UpdateStockDisplay();
					}
					const bool CupsInAisle=!S.Binned && S.Hand!=EHand::Trash;
					if(!S.CheckedSecondShelf && (CupsInAisle || S.ReserveRequest))
					{
						S.CheckedSecondShelf=true;
						auto Route=S.Path(S.Patron.At,ReserveVisit);
						if(!Route.IsEmpty() && !S.Path(ReserveVisit,AtTill).IsEmpty())
						{
							S.CustomerPath=MoveTemp(Route);
							S.BrowseTime=1.6;
							S.Say(CupsInAisle ? TEXT("The customer steps around the discarded cups and tries the next shelf.")
								: TEXT("The customer finds the shelf picked over and checks the next aisle."));
							Detour=true;
						}
					}
					if(!Detour)
					{
						// An inaccessible reserve cannot supply the till.
						S.UnavailableRows |= S.ReserveRequest;
						S.ReserveRequest=0;
						S.Visitor=EVisitor::ToTill;
						S.CustomerPath=S.Path(S.Patron.At,AtTill);
							UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: shopper heading to till, front stock %d/%d/%d, reserve %d/%d/%d, cups in aisle %d, browsed extra aisle %d"),
								S.Retail.Stock(0),S.Retail.Stock(1),S.Retail.Stock(2),S.Retail.ReserveStock(0),S.Retail.ReserveStock(1),S.Retail.ReserveStock(2),CupsInAisle,S.CheckedSecondShelf);
					}
				}
			}
			else if(S.Visitor==EVisitor::ToTill)
			{
				if(FVector2D::Distance(S.Patron.At,AtTill)<.15)
				{
					S.Visitor=EVisitor::Waiting; S.Patron.Yaw=90.; S.DriverLookTime=0.;
					S.ShowTag(); S.PutPacketOnCounter(); if(!S.CounterBell()) S.Bell(); // CALICHE-SOUNDS-20261208: the desk bell
					// s47.caliche.CloserLook: the first tag of the session says how to read it closer (once; nothing with the switch off).
					const FString LensHint=S47MidnightCloserLook::On() && S47MidnightCloserLook::TakeHint()
						? S47Gamepad::Hint(FString::Printf(TEXT(" Hold %s for a closer look."),*S47Keys::Said(TEXT("zoom"))),
							FString::Printf(TEXT(" Hold %s for a closer look."),*S47Gamepad::Label(TEXT("zoom")))) : FString();
					S.Say(FString(S.Packet==ES47MapPacket::None ? TEXT("The customer lays a brass key tag beside the till.")
						: TEXT("The customer puts a key tag down and a separate packet of county maps beside the groceries."))+LensHint);
					if(S.Patron.Rig && S.Patron.Rig->Mesh.IsValid())
					{
						const auto* Skin=S.Patron.Rig->Mesh.Get();
						UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche customer world: feet %.2f/%.2f floor %.2f; bounds %s half %s shown %d"),
							S.Patron.At.X,S.Patron.At.Y,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor),*Skin->Bounds.Origin.ToString(),*Skin->Bounds.BoxExtent.ToString(),Skin->IsVisible());
					}
					UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: till reached; physical tag %s, stamp %s, %d parts"),*FS47MidnightCounter::TagShape(S.ObservedTag),*FS47MidnightCounter::TagStamp(S.ObservedTag),S.TagParts.Num());
				}
				else if((S.BrowseTime-=Dt)<=0)
				{
					S.Front(true); S.CustomerPath=S.Path(S.Patron.At,AtTill); S.BrowseTime=1.;
				}
			}
			else if(S.Visitor==EVisitor::Leaving)
			{
				S.Visitor=EVisitor::Away; S.ClearCarry();
				if(S.bCopyLeaving) S.StandCopyWatcher(); // G-01: the copy stays by the hopper with red eyes
				else { ++S.RoadExits; S.Patron.Remove(); if(S.Traffic) S.Traffic->DriverLeft(); } // S4 TRAFFIC: a local drives off, a copy's car stays
				if(S.PendingAppearance!=INDEX_NONE) { const int32 A=S.PendingAppearance; S.PendingAppearance=INDEX_NONE; Arrive(A,S.PendingTag,S.PendingPacket,S.PendingShopperRows); }
			}
			else if (!Moved && S.Visitor == EVisitor::Waiting)
			{
				S.DriverLookTime = FMath::Max(0., S.DriverLookTime - Dt);
				double TargetYaw = S.DriverLookTime > 0. ? S.DriverLookYaw : 90.;
				if ((bDriverInterview || S.DriverSpeech.Speaking()) && S.DriverLookTime <= 0.)
				{
					const FVector2D ToClerk = XZ(S.M->Player->Pos) - S.Patron.At;
					TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(ToClerk.Y, ToClerk.X));
				}
				S.Patron.Yaw = FMath::FixedTurn(S.Patron.Yaw, TargetYaw, 180. * Dt);
				S.Patron.Draw(S.M->Player, false);
			}
		}
	}
	S.StepRestless(Dt); // S5 Restless: after the patron's own move, so a customer at the shelves faces the shelf
	if(!S.Threats) return;
	// S1 TrueForm: the hunter stands where the turned customer stood once the light is back; until then the hunt waits.
	{
		FVector2D TurnAt; double TurnYaw=0.;
		if(S.Turn.TakeHunterRelease(TurnAt,TurnYaw))
		{
			S.Alien.At=S.ClearOfCars(TurnAt); S.Alien.Yaw=TurnYaw; S47MidnightTurn::Show(S.Alien,true); S.Alien.Draw(S.M->Player,false); // D320: never inside a parked car
			// D319: let go inside the shop, it searches from the till as G-07's relief hunter does (shut outer doors never strand it)
			if(S.Turn.ReleasedFrom()!=S47MidnightTurn::ESite::Bin) { S.Search=AtTill; S.HuntGoal=AtTill; S.AtDoor=2; S.HuntPath.Reset(); S.Repath=0.; }
		}
		if(S.Turn.HoldsHunter()) return;
	}
	S.HuntTime-=Dt;
	if(S.Crew.Active)
	{
		S.StepSharedRescue(Dt);
		if(S.Caught) return;
	}
	if(S.HuntTime<=0)
	{
		if(S.Crew.Active)
		{
			if(S.Crew.Downed()!=INDEX_NONE) { S.Alien.Remove(); return; }
			S.Crew.Close(S.Crew.Clerk[0].Condition==ES47ClerkCondition::Lost ? TEXT("station clerk missing") : TEXT("shift survived"));
			S.Caught=S.Crew.Clerk[0].Condition==ES47ClerkCondition::Lost; S.ApplyClerkCondition(0);
			if(S.Caught) S.TakeFxPlay(S47MidnightTakeFx::EKind::Taken,XZ(S.M->Player->Pos),0); // TAKE-FX: the one left down is gone
		}
		if(S.InVent) S.SetVent(false);
		S.SensorReady=false;
		if(S.Hand==EHand::Sensor) { S.Hand=EHand::Empty; S.SensorPlace=ESensorPlace::Rack; S.SetSensorAt(SensorRack); }
		S.Threats=0; if(S.Brace==FState::EBrace::Fastened) S.BraceDoorOpen(true); S.ClearBrace(); S.Alien.Remove(); S.Leaper.Remove(); S.Say(TEXT("The footfalls recede beyond the pump island.")); 
		S.ClearHide(false); // s47.caliche.HideRooms: the round ends with the hunt; a latched clerk lifts the latch to leave
		S.StaffRoom.HuntEnds(); // STAFF ROOM
		return;
	}
	FVector2D Player=XZ(S.M->Player->Pos);
	double Range=FVector2D::Distance(S.Alien.At,Player);
	double Pace=FVector2D::Distance(S.PreviousPlayer,Player)/Dt;
	S.PreviousPlayer=Player;
	if(S.InVent && FVector2D::Distance(Player,VentPocket)>.9) { S.InVent=false; S.M->Player->bHideLock=false; }
	S.StepTripAlarm(Dt);
	S.StepLeaper(Dt);
	if(S.Caught) return;
	S.VentRest=FMath::Max(0.,S.VentRest-Dt);
	S.TrackerRecovery=FMath::Max(0.,S.TrackerRecovery-Dt);
	S.CallCooldown=FMath::Max(0.,S.CallCooldown-Dt);
	S.ListenForBell=FMath::Max(0.,S.ListenForBell-Dt);
	const double Y=S.M->Player->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	if(S.HoldUnderGaze(Dt,Y)) { S.Footsteps.Fade(Dt); return; }
	if(S.ShotStun>0.) { S.ShotStun=FMath::Max(0.,S.ShotStun-Dt); S.Footsteps.Fade(Dt); return; }
	S.StepBrace(Dt);
	if(S.CheckDoors(Dt) || S.InspectGrille(Dt)) { S.Footsteps.Fade(Dt); return; }
	// s47.caliche.HideRooms: at a back door it opens, listens or knocks; while it does, it does not walk.
	const bool bHide=S.HideActive();
	if(bHide) { S.ClerkPace=Pace; if(S.StepHideRooms(Dt)) { S.Footsteps.Fade(Dt); return; } }
	// STAFF ROOM: the end locker by the hide rooms' rules (no latch): at its front it tries the door or listens and moves on.
	if(bHide)
	{
		double LockerYaw=S.Alien.Yaw;
		switch(S.StaffRoom.StepHunter(Dt,S.Alien.At,S.HideNow-S.LastSightAt,S.LastSightPos,LockerYaw))
		{
		case FS47MidnightStaffRoom::EHunter::Busy:
		{
			// TAKE-FX: it stands at the clerk's locker and listens, then moves on (near); a locker torn open strikes below (grab)
			const bool bListen=S.StaffRoom.HunterListening();
			if(bListen && !S.TakeLockerNear) S.TakeFxPlay(S47MidnightTakeFx::EKind::Near,XZ(S.M->Player->Pos),0);
			S.TakeLockerNear=bListen;
			S.Alien.Yaw=LockerYaw; S.Alien.Draw(S.M->Player,false); S.Footsteps.Fade(Dt); return;
		}
		case FS47MidnightStaffRoom::EHunter::Found:
			S.HasLast=true; S.LastSeen=XZ(S.M->Player->Pos); S.Lost=0.; ++S.HideFound;
			S.Strike(25,TEXT("The locker door is torn open. Cold fingers drag you out by the collar."));
			S.TrackerRecovery=FMath::Max(S.TrackerRecovery,FS47MidnightHide::BreakStun);
			if(S.Caught) return;
			break;
		case FS47MidnightStaffRoom::EHunter::None: S.TakeLockerNear=false; break;
		}
	}
	const FVector Origin=S47Three::ToUE(S.Alien.At.X,Y+1.55,S.Alien.At.Y);
	const bool LocalSeen=S.SeesClerk(0,Origin);
	const bool ReliefSeen=S.Crew.Active && S.SeesClerk(1,Origin);
	S.ChasingGuest=ReliefSeen && (!LocalSeen || FVector2D::Distance(S.Alien.At,S.Partner.At)<Range);
	if(S.ChasingGuest) { Player=S.Partner.At; Range=FVector2D::Distance(S.Alien.At,Player); Pace=S.RemotePace; }
	const bool Low=S.ChasingGuest ? S.RemoteEye<1.31 : S.M->Player->CrouchK>.5;
	const bool Seen=LocalSeen || ReliefSeen;
	if(bHide && Seen) { S.LastSightAt=S.HideNow; S.LastSightPos=Player; }
	S.HeardRest=FMath::Max(0.,S.HeardRest-Dt);
	const bool Shared=S.Crew.Active;
	const bool Stepping=Shared && (S.ChasingGuest || S.Crew.Clerk[0].Condition==ES47ClerkCondition::Working) &&
		S.Threats>=2 && !Low && Pace>2.45 && Pace<5.5 && Range<11.;
	const double Before=S.Footsteps.Listening;
	const bool Located=!Shared && S.Threats>=2 && S.Footsteps.Step(Dt,Pace,Range,
		Seen || S.InVent || S.M->Player->bCrouch || S.ListenForBell>0.,Player);
	if (!Shared && Before<.65 && S.Footsteps.Listening>=.65 && S.HeardRest<=0.)
	{
		S.Say(TEXT("Your heel catches the concrete. The other footsteps pause. Crouch to move quietly."));
		S.HeardRest=8.;
	}
	if((Stepping || Located) && !Seen && !S.HasLast && (Located || S.HeardRest<=0.))
	{
		S.Say(TEXT("Your boots scuff the concrete. Outside the footsteps stop, then turn toward the sound."));
		S.HeardRest=8.;
	}
	// A real sighting supersedes the remote bell. The clerk's position is never the bell target.
	if(Seen)
	{
		S.ListenForBell=0.;
		if(!S.InVent && FVector2D::Distance(Player,XZ(Vent.Stand))>2.5) { S.InspectVent=false; S.VentCheck=0.; }
	}
	else if(!S.InspectVent && S.VentRest<=0. && S.BrokenDoor!=INDEX_NONE && FVector2D::Distance(S.Alien.At,XZ(Vent.Stand))<3.)
	{
		S.InspectVent=true;
	}
	if(Seen || ((Stepping || Located) && S.ListenForBell<=0.))
	{
		S.HasLast=true; S.LastSeen=Located ? S.Footsteps.LastSound : Player; S.Lost=0.;
	}
	else if(S.HasLast && (S.Lost+=Dt)>4.5) S.HasLast=false;
	if(!Seen && !S.HasLast && !S.ChasingGuest && S.Gore.Scent(S.Alien.At,S.LastSeen)) { S.HasLast=true; S.Lost=0.; } // S2 GORE: it follows the blood trail
	if(Seen && Range<.95)
	{
		if(S.TrackerRecovery<=0.)
		{
			if(S.ChasingGuest) { S.Crew.Hit(1,25); S.TakeFxPlay(S47MidnightTakeFx::EKind::Grab,S.Partner.At,1); } // TAKE-FX: the relief, seen from here
			else S.Strike(25,TEXT("Cold fingers rake your sleeve."));
			S.TrackerRecovery=1.3;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: tracker struck at %.2f m, clerk health %d"),Range,S.ClerkHealth);
		}
		return;
	}
	if(S.TrackerRecovery>.65) return;
	if (!Shared && !Seen && !S.HasLast && S.ListenForBell<=0. && !S.InspectVent && S.Footsteps.Listening>=.65)
	{
		S.Alien.Draw(S.M->Player,false); return;
	}
	if((S.Repath-=Dt)<=0)
	{
		S.Repath=.75;
		if(S.ListenForBell>0.) S.HuntGoal=AtTill;
		else if(S.InspectVent) S.HuntGoal=XZ(Vent.Stand);
		// s47.caliche.HideRooms: out of sight, a door in the way of the trail (OpenTheWay) comes first; a room check waits for the trail to go cold.
		else if(S.HasLast && !(bHide && !Seen && !S.HideQueue.IsEmpty() && S.HideQueue[0]==S.HideWayDoor)) S.HuntGoal=S.LastSeen;
		else if(bHide && !S.HideQueue.IsEmpty()) S.HuntGoal=S.HideGoal();
		else
		{
			const FVector2D Patrol[]={DoorOutside, AtTill, S47OneStation::AroundRack(FVector2D(7978.48,2076.78)), BayInside, // (ONE-STATION: off the rack)
				{7971.42,2084.48},{7967.82,2079.08},{7971.40,2075.81},BayOutside,Pavement};
			const bool Reached=FVector2D::Distance(S.Alien.At,S.Search)<.45;
			bool Rooms=false;
			if(Reached || S.HuntPath.IsEmpty())
			{
				// s47.caliche.HideRooms: after the till it looks into the washrooms, after the stockroom the janitor closet.
				Rooms=bHide && Reached && S.QueueRoomsAfter(S.Search);
				if(!Rooms)
				{
					S.Search=Patrol[S.AtDoor%UE_ARRAY_COUNT(Patrol)];
					++S.AtDoor;
				}
			}
			S.HuntGoal=Rooms ? S.HideGoal() : S.Search;
		}
		S.HuntPath=S.Path(S.Alien.At,S.HuntGoal);
		// s47.caliche.HideRooms: a shut back door in the way is opened, not walked round by the front; a room it cannot reach is dropped.
		if(bHide && S.HuntPath.IsEmpty() && S.OpenTheWay(S.HuntGoal)==0 && !S.HideQueue.IsEmpty() && S.HuntGoal.Equals(S.HideGoal(),.01))
		{
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide gave up on %s, no way there"),*FS47MidnightBackrooms::DoorName(S.HideQueue[0]));
			S.EndHide();
		}
		if(S.HuntPath.IsEmpty() && S.DoorRest<=0)
		{
			const int32 Near=FVector2D::DistSquared(S.Alien.At,DoorOutside)<FVector2D::DistSquared(S.Alien.At,BayOutside)?0:1;
			for(int32 K=0; K<2; ++K)
			{
				const int32 D=(Near+K)%2;
				if(!S.Shut(D)) continue;
				S.HuntPath=S.Path(S.Alien.At,D==0?DoorOutside:BayOutside);
				if(!S.HuntPath.IsEmpty()) break;
			}
		}
	}
	const FVector2D HunterWas=S.Alien.At;
	const double ChaseSpeed=(S.HasLast||S.ListenForBell>0.) ? (S.AgitatedTime>0. && CVarCalicheHuntTension.GetValueOnGameThread()!=0 ? 3.05 : 2.65) : 1.45;
	S.Move(S.Alien,S.HuntPath,ChaseSpeed,Dt);
	S.HunterFootfall(FVector2D::Distance(HunterWas,S.Alien.At)); // CALICHE-SOUNDS-20261208
	S.Gore.HunterStep(HunterWas,S.Alien.At,Y); // S2 GORE: prints where it trod in blood
}

#if !UE_BUILD_SHIPPING
bool FS47MidnightStation::ProbeFootstepsForTest()
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	enum class EPhase { Brief, Quiet, Listen, SlipAway, Leave, Hidden };
	static EPhase Phase=EPhase::Brief;
	// The front lane stays behind the shop facade. From its western end, circle the till,
	// pass the parts cabinets, then use the service passage and north stockroom exit.
	static const FVector2D LaneWest(7978.18,2067.55), LaneEast(7980.38,2067.40);
	static const FVector2D Aisle[]={{7977.96,2067.55},{7978.53,2072.0},{7978.10,2073.70},{7977.40,2075.90},
		{7975.60,2077.50},{7975.45,2078.80},{7974.18,2082.95},{7974.18,2085.51},
		{7974.18,2086.40},{7976.15,2086.40},{7981.60,2084.15},{7984.51,2084.15},
		{7984.51,2087.55},{7984.95,2089.45},{7980.40,2090.05},{7980.40,2094.10},
		// Walk the same posted yard-to-pumps route as the two-WC floor shift.
		{7980.40,2096.98},{7987.00,2096.98},{7987.00,2083.00},{7987.00,2067.20},{7984.80,2067.20}};
	static int32 Leg=0, BayMark=0;
	static FVector2D HeardAt, SlipTarget, Last=XZ(P->Pos), PlannedFor;
	static double FromSound=0., Travel=0., NextLog=0.;
	static bool OnFrontLane=true, Westbound=true, FollowedFix=false, ReachedCabinets=false, SawCoverAfterCabinets=false;
	static TArray<FVector2D> Route;
	const FVector2D Here=XZ(P->Pos);
	const double Delta=FVector2D::Distance(Last,Here);
	Last=Here; Travel+=Delta;
	const double Now=FPlatformTime::Seconds();
	const double Floor=P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	const auto Origin=S47Three::ToUE(S.Alien.At.X,Floor+1.55,S.Alien.At.Y);
	FHitResult Block;
	const bool Screened=S.VisibleHit(Origin,P->EyeUE(),Block,true) && Block.GetComponent() &&
		Block.Distance+15.<FVector::Distance(Origin,P->EyeUE());
	const bool Seen=S.SeesClerk(0,Origin);
	auto Capture=[](const TCHAR* Filename) {
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
			FScreenshotRequest::RequestScreenshot(Folder/Filename,true,false);
	};
	auto Rest=[&] { P->TestMove.Reset(); P->bTestRun=false; };
	auto Fail=[&](const TCHAR* Why) {
		Rest();
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: hearing %s; phase %d leg %d clerk %s tracker %s goal %s sight %d cover %s sound %.2f"),
			Why,int32(Phase),Leg,*Here.ToString(),*S.Alien.At.ToString(),*S.HuntGoal.ToString(),Seen,*GetNameSafe(Block.GetComponent()),S.Footsteps.Listening);
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(S.Crew.Active || S.Duo || S.Threats<2 || Delta>1.6) { Fail(TEXT("unexpected encounter or movement")); return false; }
	if(Now>=NextLog)
	{
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing route: phase %d leg %d clerk %s tracker %s goal %s sight %d screen %s listening %.2f last %d"),
			int32(Phase),Leg,*Here.ToString(),*S.Alien.At.ToString(),*S.HuntGoal.ToString(),Seen,*GetNameSafe(Block.GetComponent()),S.Footsteps.Listening,S.HasLast);
		NextLog=Now+1.;
	}
	auto Walk=[&](const FVector2D& Goal,bool Run,double PaceLimit=10.) {
		if(FVector2D::Distance(Here,Goal)<.14) { Rest(); Route.Reset(); return true; }
		if(Route.IsEmpty() || !PlannedFor.Equals(Goal,.01))
		{
			// The walker can start in exact contact with a counter edge.
			Route=S.Path(Here,Goal,P->Radius-.00051); PlannedFor=Goal;
		}
		while(Route.Num()>1 && FVector2D::Distance(Here,Route[0])<.07) Route.RemoveAt(0,1,EAllowShrinking::No);
		if(Route.IsEmpty()) { Fail(TEXT("no walkable route to the next mark")); return false; }
		const FVector2D D=Route[0]-Here;
		P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=-.05;
		// Ease off near a waypoint so the walker can round it without overshooting.
		const double Pace=P->Speed*(Run?1.6:P->bCrouch?0.5:1.);
		P->bTestRun=Run; P->TestMove=FVector2D(0.,-FMath::Clamp(D.Size()/(Pace*.15),.10,FMath::Min(1.,PaceLimit/Pace)));
		return false;
	};
	// Pick an actual gap behind the obstruction. Look ahead along the tracker's walkable
	// route to the sound, since shelter from its present eye can disappear on the first turn.
	// The prediction drives input only. All assertions below use live positions and traces.
	auto PickCover=[&](const FVector2D& Sound,FVector2D& Target) {
		const auto HunterPath=S.Path(S.Alien.At,Sound);
		if(HunterPath.IsEmpty()) return false;
		const auto Blocks=S.Blocks();
		const FVector2D Forward=FVector2D(-FMath::Sin(P->Yaw),-FMath::Cos(P->Yaw));
		const double Stages[]={.30,.60,.90};
		FVector Predicted[UE_ARRAY_COUNT(Stages)];
		for(int32 I=0; I<UE_ARRAY_COUNT(Stages); ++I)
		{
			FVector2D Hunter=S.Alien.At;
			double Remaining=2.65*Stages[I];
			for(const auto& Node:HunterPath)
			{
				const auto Step=Node-Hunter;
				if(Step.Size()>Remaining) { Hunter+=Step.GetSafeNormal()*Remaining; break; }
				Remaining-=Step.Size(); Hunter=Node;
			}
			Predicted[I]=S47Three::ToUE(Hunter.X,P->GroundAt(Hunter.X,Hunter.Y,Floor)+1.55,Hunter.Y);
		}
		int32 Best=-1;
		double Alignment=-2.;
		for(int32 K=0; K<16; ++K)
		{
			const FVector2D Dir=Forward.GetRotated(K*22.5);
			const auto Goal=Here+Dir*1.25;
			if(!FS47ThreatNavigation::SegmentClearOnGrid(Here,Goal,Blocks,P->Radius,.001)) continue;
			int32 ProtectedSteps=0;
			for(int32 I=0; I<UE_ARRAY_COUNT(Stages); ++I)
			{
				const auto Foot=Here+Dir*(P->Speed*.5*Stages[I]);
				if(!P->Walkable(Foot.X,Foot.Y)) break;
				const FVector Eye=S47Three::ToUE(Foot.X,P->GroundAt(Foot.X,Foot.Y,P->FloorY)+1.00,Foot.Y);
				FHitResult Hit;
				if(!S.VisibleHit(Predicted[I],Eye,Hit,true) || !Hit.GetComponent() ||
					Hit.Distance+15.>=FVector::Dist(Predicted[I],Eye)) break;
				++ProtectedSteps;
			}
			const double Facing=FVector2D::DotProduct(Forward,Dir);
			if(ProtectedSteps>Best || (ProtectedSteps==Best && Facing>Alignment))
			{ Best=ProtectedSteps; Alignment=Facing; Target=Goal; }
		}
		// At full crouch .90 seconds is about 85 cm. The real clerk must separate by 55 cm.
		return Best>=0;
	};
	auto FollowAisle=[&](bool Run) {
		if(!OnFrontLane && Leg==6 && BayMark<3)
		{
			// Turn away from the shop opening along the far side of the workshop wall.
			// The pursuer must still come through that opening to see around it.
			const FVector2D BayWall[]={{7978.10,2080.60},{7980.00,2080.45},{7981.55,2080.32}};
			// Once hidden, walk audibly east instead of doubling back across the pursuer's view.
			if(Walk(BayWall[BayMark],Run && (BayMark==0 || Phase!=EPhase::Listen),Phase==EPhase::Listen && BayMark>0?1.05:10.)) ++BayMark;
			return;
		}
		const bool CrossPassage=Leg==12 || Leg==13;
		if(Leg<UE_ARRAY_COUNT(Aisle) && Walk(Aisle[Leg],Run && !(CrossPassage && Phase==EPhase::Listen),
			CrossPassage && Phase==EPhase::Listen && Screened?1.05:10.))
		{
			if(Leg==7) ReachedCabinets=true;
			++Leg;
		}
	};
	if(Phase==EPhase::Brief)
	{
		Walk(XZ(Marks[6].Stand),true);
		if(S.Footsteps.Listening>=.65 && S.HeardRest>0.)
		{
			if(S.Footsteps.bLocated) { Fail(TEXT("brief scuff already gave a fix")); return false; }
			Rest(); P->SetCrouch(true); Phase=EPhase::Quiet;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing: the warning sounded at %.2f evidence"),S.Footsteps.Listening);
		}
	}
	else if(Phase==EPhase::Quiet)
	{
		if(S.Footsteps.bLocated) { Fail(TEXT("crouching gave a new fix")); return false; }
		Walk(LaneWest,false);
		if(S.Footsteps.Listening<=0.) { P->SetCrouch(false); Phase=EPhase::Listen; }
	}
	else if(Phase==EPhase::Listen)
	{
		if(S.Footsteps.bLocated && S.HasLast && !Seen && Screened && S.LastSeen.Equals(S.Footsteps.LastSound,.05)
			&& FVector2D::Distance(S.LastSeen,Here)<.45)
		{
			HeardAt=S.Footsteps.LastSound; FromSound=FVector2D::Distance(S.Alien.At,HeardAt); FollowedFix=false;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing: unseen walking clerk located at %s, screened by %s, tracker %.2f m away"),
				*HeardAt.ToString(),*GetNameSafe(Block.GetComponent()),FromSound);
			// A prediction can choose the first step, but cannot reject an actual sound fix.
			// If no direct step is available, follow the walkable aisle around the corner.
			const bool HaveSlipTarget=PickCover(HeardAt,SlipTarget);
			if (!HaveSlipTarget) SlipTarget=Here;
			P->SetCrouch(true); Phase=EPhase::SlipAway;
			// Begin moving on the same callback as the actual sound fix, without a dead input frame.
			if (HaveSlipTarget) Walk(SlipTarget,false); else FollowAisle(false);
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing cover: from %s through %s toward %s, tracker %s"),
				*Here.ToString(),*GetNameSafe(Block.GetComponent()),*SlipTarget.ToString(),*S.Alien.At.ToString());
		}
		else
		{
			if(Seen) OnFrontLane=false;
			if(OnFrontLane)
			{
				// A moving clerk need not sprint to be heard. Stay on the screened side
				// of the door for the audible interval before turning into the visible aisle.
				if(Walk(Westbound?LaneWest:LaneEast,false,1.05)) Westbound=!Westbound;
			}
			else FollowAisle(true);
		}
	}
	else if(Phase==EPhase::SlipAway)
	{
		if(!P->bCrouch || !S.Footsteps.LastSound.Equals(HeardAt,.01)) { Fail(TEXT("quiet clerk moved the remembered noise")); return false; }
		if(!Seen && S.HuntGoal.Equals(HeardAt,.35) && FromSound-FVector2D::Distance(S.Alien.At,HeardAt)>.25) FollowedFix=true;
		if(FollowedFix && !Seen && Screened && S.HasLast && S.LastSeen.Equals(HeardAt,.05) && FVector2D::Distance(Here,HeardAt)>.55)
		{
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing: tracker approached stale fix at %s while crouched clerk was %s behind %s"),
				*HeardAt.ToString(),*Here.ToString(),*GetNameSafe(Block.GetComponent()));
			Capture(TEXT("hearing-stale-footsteps.png"));
			P->SetCrouch(false); Phase=EPhase::Leave;
		}
		else if(Seen)
		{
			// If the tracker sees the turn, that is a fresh sighting. Break sight again on the physical route.
			P->SetCrouch(false); OnFrontLane=false; Phase=EPhase::Listen;
		}
		else if(Walk(SlipTarget,false)) FollowAisle(false);
	}
	else if(Phase==EPhase::Leave)
	{
		// Keep moving past the cabinets instead of waiting on the same side as the pursuer.
		// On the yard side, round the exterior wall quietly and let the shift finish normally.
		if(ReachedCabinets && !Seen && Screened) SawCoverAfterCabinets=true;
		const bool QuietAtCorner=Leg==16 && !Seen && FVector2D::Distance(Here,S.Alien.At)>4.;
		P->SetCrouch(QuietAtCorner);
		FollowAisle(!QuietAtCorner);
		if(Leg>=17 && ReachedCabinets && SawCoverAfterCabinets && Travel>20. && !S.Caught)
		{
			Phase=EPhase::Hidden;
			Capture(TEXT("hearing-north-exit.png"));
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight verified: clerk passed the parts cabinets, evaded a tracker following abandoned footfalls and reached the north yard; escaped by the north stockroom exit, %.2f m, %d health"),Travel,S.ClerkHealth);
			return true;
		}
	}
	else if(Phase==EPhase::Hidden)
	{
		// Crossing the exit does not end the pursuit. Keep running until the actual shift closes.
		P->SetCrouch(false);
		FollowAisle(true);
	}
	if(S.HuntTime<.30 && Phase!=EPhase::Hidden) Fail(TEXT("hunt ended before completing the listening route"));
	return Phase==EPhase::Hidden;
}

void FS47MidnightStation::ProbeBraceForTest()
{
	auto& S=*State;
	static const int32 Door=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBraceBay")) ? 1 : 0;
	const auto& Frame=Marks[Door==0 ? 6 : 7];
	const FVector2D Outside=Door==0 ? DoorOutside : BayOutside;
	const FVector2D FarSide=Door==0 ? BayOutside : DoorOutside;
	const auto* World=S.M->Web->GetWorld();
	auto* PC=World->GetFirstPlayerController();
	auto* Clerk=S.M->Player.Get();
	enum class EProbe { Breach, Loose, PickUp, Start, Release, Resume, Finish, ReleaseOutside, Knock, Done };
	static EProbe Phase=EProbe::Breach;
	static double Since=FPlatformTime::Seconds();
	static bool Released=false, SawLoose=false, SawRepair=false, UsedRelease=false;
	static double ClosedAt=0.;
	const double Now=FPlatformTime::Seconds();
	const auto Keys=S47Keys::KeysOf(TEXT("use"));
	if(!PC || !Clerk || !Clerk->OnUse || Keys.IsEmpty() || Phase==EProbe::Done) return;
	auto Press=[&](bool Held){PC->InputKey(FInputKeyEventArgs::CreateSimulated(Keys[0],Held ? IE_Pressed : IE_Released,Held ? 1. : 0.));};
	auto End=[&](bool Ok,const TCHAR* Why){
		Clerk->TestMove.Reset(); Press(false);
		if(Ok) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: %s"),Why); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: brace phase %d door %d status %d hits %d fit %.2f / %s"),int32(Phase),S.BrokenDoor,int32(S.Brace),S.BraceBlows,S.FitTime,Why); }
		Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	auto Photo=[](const TCHAR* Name){
		FString Dir;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir) && !Dir.IsEmpty())
			FScreenshotRequest::RequestScreenshot(Dir / Name,true,false);
	};
	auto Next=[&](EProbe P){Phase=P;Since=Now;};
	auto Aim=[&](const FMark& Mark){
		const auto D=Mark.Aim-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Z); Clerk->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	if(!S.Threats || Now-Since>16.)
	{
		const FString Detail=FString::Printf(TEXT("Timeout: use down %d, socket %d, occupied %d, prompt %s"),
			S47Keys::Down(PC,TEXT("use")),S.AtBraceSocket(),S.DoorwayOccupied(),*Prompt());
		End(false,*Detail); return;
	}
	switch(Phase)
	{
	case EProbe::Breach:
		if(!S.Shut(Door)) { Aim(Frame); if(Prompt().Contains(Door==0 ? TEXT("Drop the bar") : TEXT("Lower the service shutter"))) Clerk->OnUse(TEXT("midnight:station")); return; }
		S.Alien.At=Outside; S.HuntPath.Reset(); Next(EProbe::Loose); break;
	case EProbe::Loose:
		if(S.BrokenDoor!=Door) break;
		if(S.Shut(Door) || S.Brace!=FState::EBrace::Loose || !S.SpareSlat.IsValid()) { End(false,TEXT("Broken entry lacked a real fallen slat or remained sealed.")); return; }
		// Move only the starting positions for the interaction. The strikes and doorway state come from the live tracker.
		S.Alien.At=FarSide; S.HuntPath.Reset();
		Clerk->Place(Frame.Stand.X,Frame.Stand.Z,0.); Next(EProbe::PickUp); break;
	case EProbe::PickUp:
		Aim(S.SlatMark());
		if(Prompt().Contains(TEXT("Pick up fallen")))
		{
			if(!SawLoose) { SawLoose=true; Photo(TEXT("fallen-packing-slat.png")); break; }
			Clerk->OnUse(TEXT("midnight:station")); if(S.Hand==EHand::BraceSlat) Next(EProbe::Start);
		}
		break;
	case EProbe::Start: case EProbe::Resume:
		Aim(Frame);
		if(Prompt().Contains(TEXT("Hold use")))
		{
			// The walker starts fitting when the controller consumes the simulated press.
			Press(true);
			Next(Phase==EProbe::Start ? EProbe::Release : EProbe::Finish);
		}
		break;
	case EProbe::Release:
		if(S.FitTime>.34 && !Released) { Press(false); Released=true; }
		if(Released && S.Brace==FState::EBrace::Carried)
		{
			if(S.Shut(Door) || S.FittedBraces!=0 || S.Hand!=EHand::BraceSlat) { End(false,TEXT("Released input consumed the plank or sealed the door.")); return; }
			Next(EProbe::Resume);
		}
		break;
	case EProbe::Finish:
		if(S.Brace==FState::EBrace::Fastened)
		{
			Press(false);
			if(!SawRepair)
			{
				if(Door==1)
				{
					if(ClosedAt==0.) ClosedAt=Now;
					if(Now-ClosedAt<S47GasBayDoor::Travel+.15) break;
					const bool Blocked=S.M->Web->Colliders().ContainsByPredicate([](const FS47Rect& R){return R.bEnabled && R.Id==TEXT("door:gasBay");});
					if(!Blocked) { End(false,TEXT("The braced shutter did not block the opening.")); return; }
				}
				SawRepair=true; Photo(TEXT("repaired-entry.png")); break;
			}
			if(!S.Shut(Door) || S.Hand!=EHand::Empty || !S.SpareSlat.IsValid() || !S.SpareSlat->IsVisible() || S.FittedBraces!=1)
			{ End(false,TEXT("A completed brace did not hold the actual front door.")); return; }
			if(FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBraceEscape")))
			{
				Clerk->Place(Outside.X,Outside.Y,0.);
				Next(EProbe::ReleaseOutside); return;
			}
			S.Alien.At=Outside; S.HuntPath.Reset(); Next(EProbe::Knock);
		}
		break;
	case EProbe::ReleaseOutside:
		Aim(Frame);
		if(UsedRelease)
		{
			if(S.Shut(Door) || S.Brace!=FState::EBrace::Loose) break;
			Press(false);
			const FVector2D ToBay=BayInside-XZ(Clerk->Pos);
			if(ToBay.Size()>.25)
			{
				Clerk->Yaw=FMath::Atan2(-ToBay.X,-ToBay.Y);
				Clerk->Pitch=-.06;
				Clerk->TestMove=FVector2D(0.,-.8);
				break;
			}
			End(true,TEXT("breach, fallen slat, interrupted and completed repair; outside clerk lifted temporary brace and reopened exit, then walked through the shutter"));
			return;
		}
		if(Prompt().Contains(TEXT("Lift temporary brace")))
		{
			Clerk->TestMove.Reset();
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche brace: outside release in reach at %s, %.2f m from the yard approach"),
				*Clerk->Pos.ToString(),FVector2D::Distance(XZ(Clerk->Pos),Outside));
			UsedRelease=true; Press(true);
		}
		else
		{
			// The tracker waits out in the yard. A clerk standing there must approach
			// the release normally, without stepping into the closed shutter.
			const double Gap=FVector2D::Distance(XZ(Clerk->Pos),XZ(Frame.Aim));
			if(Gap>.95) Clerk->TestMove=FVector2D(0.,-.75);
			else Clerk->TestMove.Reset();
		}
		break;
	case EProbe::Knock:
		if(S.BraceBlows==1 && !S.Shut(Door)) { End(false,TEXT("The first blow bypassed the brace.")); return; }
		if(S.Brace==FState::EBrace::Spent)
			End(S.BraceBlows==2 && !S.Shut(Door) && S.FittedBraces==1,TEXT("breach, interrupted fitting preserved material, one repair, two tracker impacts, reopened entry"));
		break;
	default: break;
	}
}

void FS47MidnightStation::ProbeBackroomHuntForTest(double Dt)
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	static int32 Phase=0, Waypoint=0;
	static double Started=0., Travel=0.;
	static bool SawRearPassage=false, BrokeSight=false;
	static FVector2D Last;
	const FVector2D Here=XZ(P->Pos);
	const double Now=FPlatformTime::Seconds();
	// Six real tickets start the usual hunt. Only the initial encounter is positioned for repeatability (D328: updated for D301 west-wing backrooms).
	if(Phase==0)
	{
		const FVector2D StartClerk(7968.80,2075.85), ClearOfLeaf(1e6,1e6);
		if(!S.Backrooms.IsOpen(2)) S.Backrooms.SetDoor(2,true,ClearOfLeaf,TOptional<FVector2D>(),false);
		if(!S.Backrooms.IsOpen(4)) S.Backrooms.SetDoor(4,true,ClearOfLeaf,TOptional<FVector2D>(),false);
		S.Alien.At={7974.40,2075.85}; S.Alien.Yaw=180.;
		S.Alien.Draw(P,false);
		S.HuntPath.Reset(); S.HasLast=false; S.Repath=0.;
		P->Place(StartClerk.X,StartClerk.Y,180.);
		P->SetCrouch(false); S.PreviousPlayer=XZ(P->Pos); Last=S.PreviousPlayer;
		Started=Now; Phase=1; return;
	}
	auto End=[&](bool Pass,const TCHAR* Detail)
	{
		P->TestMove.Reset(); P->bTestRun=false; P->SetCrouch(false);
		if(Pass) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: backroom tracker saw clerk, entered stockroom and lost sight during north exit; %.2f metres, %d health"),Travel,S.ClerkHealth); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: backroom hunt %s phase %d leg %d pos %.2f,%.2f hunter %.2f,%.2f last %d lost %d"),Detail,Phase,Waypoint,Here.X,Here.Y,S.Alien.At.X,S.Alien.At.Y,S.HasLast,BrokeSight); }
		Phase=3; FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
	};
	if(Phase==3) return;
	const double Delta=FVector2D::Distance(Here,Last); Last=Here; Travel+=Delta;
	if(Delta>1.6 || Now-Started>27. || !HuntActive() || S.ClerkHealth<=0) { End(false,TEXT("clerk failed to exit on foot")); return; }
	if(Phase==1)
	{
		if(!S.HasLast)
		{
			static double NextTrace=0.;
			if(Now>=NextTrace)
			{
				const double Floor=P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
				FHitResult Hit;
				const FVector Eye=S47Three::ToUE(S.Alien.At.X,Floor+1.55,S.Alien.At.Y);
				const bool Blocked=S.VisibleHit(Eye,P->EyeUE(),Hit,true);
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche backroom sight: target %.2f/%.2f camera %s hunter %s yaw %.0f floor %.2f blocked %d by %s at %.0f cm, last %d goal %s"),Here.X,Here.Y,*P->EyeUE().ToCompactString(),*S.Alien.At.ToString(),S.Alien.Yaw,Floor,Blocked,*GetNameSafe(Hit.GetComponent()),Hit.Distance,S.HasLast,*S.HuntGoal.ToString());
				NextTrace=Now+1.;
			}
			return;
		}
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
			FScreenshotRequest::RequestScreenshot(Folder/TEXT("tracker-service-passage.png"),true,false);
		Phase=2;
	}
	// Leave through the stockroom receiving doorway and turn immediately south along its outside west masonry wall.
	const FVector2D Route[]={{7968.80,2075.85},{7964.80,2075.95},{7964.60,2073.00},{7963.60,2071.00}};
	SawRearPassage |= S.Alien.At.X>7965.80 && S.Alien.At.X<7972.80 && S.Alien.At.Y>=2074.0 && S.Alien.At.Y<=2077.6;
	const double Floor=P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	const FVector Eye=S47Three::ToUE(S.Alien.At.X,Floor+1.55,S.Alien.At.Y);
	FHitResult Cover;
	if(!BrokeSight && SawRearPassage && S.Lost>0. && S.VisibleHit(Eye,P->EyeUE(),Cover,true)
		&& Cover.GetComponent() && Cover.Distance+15.<FVector::Dist(Eye,P->EyeUE()))
	{
		BrokeSight=true;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche rear pursuit: clerk %s hunter %s sight blocked by %s at %.0f cm, lost %.2f s"),
			*Here.ToString(),*S.Alien.At.ToString(),*GetNameSafe(Cover.GetComponent()),Cover.Distance,S.Lost);
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
			FScreenshotRequest::RequestScreenshot(Folder/TEXT("tracker-yard-cover.png"),true,false);
	}
	if(Waypoint<UE_ARRAY_COUNT(Route) && FVector2D::Distance(Here,Route[Waypoint])<.10)
	{
		// D320 diagnosis: what the hunter's eye line meets at each waypoint (D318 to D320 never lost sight here; d294 lost it to a yard mesh)
		FHitResult Line;
		const bool LineBlocked=S.VisibleHit(Eye,P->EyeUE(),Line,true);
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche rear pursuit: waypoint %d clerk %s tracker %s rear %d sight break %d lost %.2f; sees %d, eye line %s by %s at %.0f of %.0f cm, shut back door %d, hunter yaw %.0f"),
			Waypoint,*Here.ToString(),*S.Alien.At.ToString(),SawRearPassage,BrokeSight,S.Lost,S.SeesClerk(0,Eye),LineBlocked ? TEXT("blocked") : TEXT("clear"),
			*GetNameSafe(Line.GetComponent()),Line.Distance,FVector::Dist(Eye,P->EyeUE()),S.Backrooms.ShutDoorBetween(S.Alien.At,Here),S.Alien.Yaw);
		++Waypoint;
	}
	if(Waypoint==UE_ARRAY_COUNT(Route)) {End(SawRearPassage && BrokeSight && Travel>8.,TEXT("missing pursuit or sight break"));return;}
	const FVector2D D=Route[Waypoint]-Here;
	P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=-.03;
	P->bTestRun=Waypoint<4;
	const double Speed=P->Speed*(P->bTestRun?1.6:1.);
	P->TestMove=FVector2D(0,-FMath::Clamp(D.Size()/(FMath::Max(.012,Dt)*Speed),.10,1.));
}

// s47.caliche.HideRooms routes (8 Dec), night 1 hunt. The clerk crouches still in washroom 1 with its door shut; the hunter
// is put in the shop by the restroom hall and sent to check that washroom. The rolls are fixed so the route is repeatable:
// it always tries the door, and (latched) the latch never gives, so it knocks five times and moves on.
// Latched: the hall door is left shut (the hunter opens it on its way), the clerk latches from inside with the real door
// prompt, survives the hunt unhurt after at least one knock, then lifts the latch and opens the door with one press.
// Unlatched: the hall door is open, the washroom door only shut; the hunter opens it and finds the clerk.
void FS47MidnightStation::ProbeHideForTest(double Dt,bool bLatch)
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	static int32 Phase=0;
	static double Started=0.;
	static int32 HealthBefore=100;
	// TAKE-FX (-S47MidnightTakeFxTest, route take-fx): the unlatched route goes on past the find: the find's grab plays, then the clerk is
	// struck down and the taking plays to its white; the stages, their times, the white and the held closing sheet are checked, with
	// pictures at the grab's pillar and the taking's peak.
	static const bool TakeFxProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTakeFxTest"));
	static int32 TakeShots=0;
	static FString GrabStages;
	static bool bGrabLift=false;
	static int32 HeldFrames=0;
	const double Now=FPlatformTime::Seconds();
	const FVector2D Hiding(7969.30,2067.30);
	auto End=[&](bool Pass,const FString& Detail)
	{
		P->TestMove.Reset(); P->SetCrouch(false);
		S.HideTryRollForTest.Reset(); S.HideBreakRollForTest.Reset();
		if(Pass && TakeFxProof) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight take fx PASS: %s"),*Detail); }
		else if(Pass) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight hide PASS: %s"),*Detail); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: hide %s (phase %d, hunter %.2f,%.2f, queue %d, knocks %d, held %d, broken %d, found %d, health %d, opened %d, last sight %.1f s ago, checks wc1 %d)"),
			*Detail,Phase,S.Alien.At.X,S.Alien.At.Y,S.HideQueue.Num(),S.HideKnocksHeard,S.HideHeld,S.HideBroken,S.HideFound,S.ClerkHealth,S.HideOpened,S.HideNow-S.LastSightAt,S.HideChecks[0]); }
		Phase=9; FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
	};
	if(Phase==9) return;
	if(Phase>=6)
	{
		using namespace S47MidnightTakeFx;
		const auto Shot=[&](const TCHAR* Name)
		{
			FString Dir;
			if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir) && Dir.StartsWith(TEXT("/tmp/"))) FScreenshotRequest::RequestScreenshot(Dir/Name,true,false);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight take fx: picture %s at %.2f s (%s)"),Name,S.TakeFx.Age(),KindId(S.TakeFx.Kind()));
		};
		if(Phase==6)
		{
			// the find's grab: its pillar (a picture), then on to the taking; a hunter's strike in between may raise it itself
			S.HuntTime=FMath::Max(S.HuntTime,12.);
			if(S.TakeFx.Busy() && S.TakeFx.Kind()==EKind::Grab && TakeShots==0 && S.TakeFx.Age()>=PillarAt(EKind::Grab)+.25)
			{
				Shot(TEXT("take-fx-grab.png")); ++TakeShots; bGrabLift=S.TakeFx.LiftShownForTest() || S47Fx::Off();
				GrabStages=S.TakeFx.StagesForTest();
			}
			const bool bTaking=S.Caught || (S.TakeFx.Busy() && S.TakeFx.Kind()==EKind::Taken);
			if(!bTaking && (Now-Started<4.5 || TakeShots==0) && Now-Started<9.) return;
			if(TakeShots==0) { End(false,TEXT("take fx: the find's grab never reached its pillar")); return; }
			if(!S.Caught) S.Strike(FMath::Max(1,S.ClerkHealth),TEXT("Test contact."));
			if(!S.Caught) { End(false,TEXT("take fx: the test strike did not take the clerk")); return; }
			if(!S.TakeFx.Busy() || S.TakeFx.Kind()!=EKind::Taken) { End(false,TEXT("take fx: the clerk went down in the back and no taking played")); return; }
			Started=Now; Phase=7; return;
		}
		if(Phase==7)
		{
			// the taking: the sheet held while it runs (this probe runs only in the hunt: a closing sheet first fails the route in
			// S47MidnightTest), a picture at its peak and in its white, then its cut
			if(S.Caught && S.TakeFx.Busy()) ++HeldFrames;
			if(TakeShots==1 && S.TakeFx.Busy() && S.TakeFx.Age()>=PillarAt(EKind::Taken)+.8) { Shot(TEXT("take-fx-peak.png")); ++TakeShots; }
			if(TakeShots==2 && S.TakeFx.Busy() && S.TakeFx.Age()>=4.5) { Shot(TEXT("take-fx-white.png")); ++TakeShots; }
			if(!S.TakeFx.CutForTest()) { if(Now-Started>9.) End(false,TEXT("take fx: the taking never reached its cut")); return; }
			const FString Stages=S.TakeFx.StagesForTest();
			const auto At=[&Stages](const TCHAR* Stage)->double
			{
				const int32 I=Stages.Find(FString(Stage)+TEXT("@"));
				return I==INDEX_NONE ? -1. : FCString::Atod(*Stages.Mid(I+FCString::Strlen(Stage)+1,5));
			};
			// (raised from the grab into the taking's pillar: its own strobe may be behind it; the pillar, the white and the cut are not)
			const double Pillar=At(TEXT("pillar")), White=At(TEXT("white")), Cut=At(TEXT("cut"));
			const bool bTimes=Pillar>=0 && White>Pillar && Cut>White && FMath::Abs(White-EndAt(EKind::Taken))<.15 && FMath::Abs(Cut-4.4)<.15;
			const bool bGrab=GrabStages.Contains(TEXT("strobe@")) && GrabStages.Contains(TEXT("pillar@"));
			const bool bHeldSheet=HeldFrames>=30; // (4.8 s at 45 frames a second is some 200)
			if(!bTimes || !bGrab || S.TakeFx.PeakBleachForTest()<.99 || !bHeldSheet || !bGrabLift)
			{
				End(false,FString::Printf(TEXT("take fx: grab [%s], taking [%s], white %.2f, sheet held %d frames, craft rig shown %d"),*GrabStages,*Stages,S.TakeFx.PeakBleachForTest(),HeldFrames,bGrabLift));
				return;
			}
			End(true,FString::Printf(TEXT("found in washroom 1: grab [%s]; struck down: taking [%s], white %.2f, closing sheet held %d frames to the cut, %d pictures"),
				*GrabStages,*Stages,S.TakeFx.PeakBleachForTest(),HeldFrames,TakeShots));
		}
		return;
	}
	// Look at the middle of washroom 1's door from wherever the eye is now (the walker turns the camera on its next frame).
	const auto AimAtDoor=[&]()
	{
		const FVector Eye=S47Three::ToThree(P->EyeUE());
		const FVector2D D=FS47MidnightBackrooms::DoorCentre(0)-FVector2D(Eye.X,Eye.Z);
		P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(ShopFloor+1.07-Eye.Y,D.Size());
	};
	if(Phase==0)
	{
		if(!S.HideActive()) { End(false,TEXT("switch off or shared shift")); return; }
		S.HideTryRollForTest=0.; S.HideBreakRollForTest=.999;
		if(S.Backrooms.IsOpen(3)!=!bLatch) S.Backrooms.SetDoor(3,!bLatch,XZ(P->Pos),TOptional<FVector2D>());
		// Into washroom 1, clear of the door's swing, facing the door; then shut it from inside.
		P->Place(Hiding.X,Hiding.Y,-UE_HALF_PI); P->Pitch=0.;
		S.PreviousPlayer=Hiding;
		if(!S.Backrooms.IsOpen(0)) S.Backrooms.SetDoor(0,true,Hiding,TOptional<FVector2D>());
		if(!S.Backrooms.SetDoor(0,false,Hiding,TOptional<FVector2D>()) || S.Backrooms.IsOpen(0)) { End(false,TEXT("could not shut washroom 1 from inside")); return; }
		if(FS47MidnightBackrooms::HideRoomAt(XZ(P->Pos))!=0) { End(false,TEXT("clerk not inside washroom 1")); return; }
		Phase=1; return;
	}
	if(Phase==1) { AimAtDoor(); Phase=2; return; }
	if(Phase==2)
	{
		// The real prompt and Use at the door.
		const FString Prompt=S.Backrooms.DoorPrompt();
		if(bLatch)
		{
			if(Prompt!=TEXT("Latch washroom door")) { End(false,FString::Printf(TEXT("inside prompt was '%s'"),*Prompt)); return; }
			S.Backrooms.UseDoor(TOptional<FVector2D>());
			if(!S.Backrooms.Latched(0,XZ(P->Pos))) { End(false,TEXT("Use did not latch washroom 1")); return; }
		}
		P->SetCrouch(true); P->TestMove=FVector2D::ZeroVector;
		S.Alien.At={7977.96,2067.55}; S.Alien.Draw(P,false); // an aisle seed of the hunter's paths, in the shop by the restroom hall
		S.HuntPath.Reset(); S.HasLast=false; S.Lost=0.; S.Repath=0.; S.ListenForBell=0.; S.InspectVent=false;
		S.ClearHide(true); S.HideQueue={0}; S.HideFromOut=true;
		S.HuntTime=FMath::Min(S.HuntTime,16.);
		Started=Now; HealthBefore=S.ClerkHealth; Phase=3;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hide route: clerk in washroom 1 (%s), hall door %s, hunter at %.2f,%.2f, %.0f s left, a shut door between them %d, sees the clerk %d"),
			bLatch?TEXT("latched"):TEXT("shut"),S.Backrooms.IsOpen(3)?TEXT("open"):TEXT("shut"),S.Alien.At.X,S.Alien.At.Y,S.HuntTime,
			S.Backrooms.ShutDoorBetween(S.Alien.At,XZ(P->Pos)),
			S.SeesClerk(0,S47Three::ToUE(S.Alien.At.X,P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor)+1.55,S.Alien.At.Y)));
		return;
	}
	if(FVector2D::Distance(XZ(P->Pos),Hiding)>.25) { End(false,TEXT("the clerk moved")); return; }
	if(Now-Started>30.) { End(false,TEXT("timed out")); return; }
	if(Phase==3 && !bLatch)
	{
		if(S.HideFound>0 && S.HasLast && S.Backrooms.IsOpen(0) && S.HideOpened>0 && TakeFxProof)
		{
			// TAKE-FX: the find started the grab (the light through the door behind the hunter)
			if(!S47MidnightTakeFx::On() || !S.TakeFx.Busy() || S.TakeFx.Kind()==S47MidnightTakeFx::EKind::Near) { End(false,TEXT("take fx: the find did not start the grab")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche take fx route: found after %.1f s, grab running %.2f s, loose %d"),Now-Started,S.TakeFx.Age(),S.TakeFx.LooseForTest());
			Started=Now; TakeShots=0; GrabStages.Reset(); bGrabLift=false; HeldFrames=0; Phase=6; return;
		}
		if(S.HideFound>0 && S.HasLast && S.Backrooms.IsOpen(0) && S.HideOpened>0)
		{
			End(true,FString::Printf(TEXT("unlatched washroom opened and clerk found after %.1f s, %d knocks"),Now-Started,S.HideKnocksHeard));
			return;
		}
		if(!HuntActive()) End(false,TEXT("hunt ended without finding the clerk behind a shut door"));
		return;
	}
	if(Phase==3)
	{
		if(S.HideBroken>0 || S.Backrooms.IsOpen(0) || S.ClerkHealth<HealthBefore) { End(false,TEXT("the latch did not hold")); return; }
		if(HuntActive()) return;
		if(S.HideKnocksHeard<1 || S.Caught) { End(false,TEXT("hunt ended without a knock")); return; }
		P->SetCrouch(false); Started=Now; Phase=4; return;
	}
	if(Phase==4) { if(Now-Started>.7) { AimAtDoor(); Phase=5; } return; }
	if(Phase==5)
	{
		// The clerk can always leave: one press lifts the latch and opens the door.
		const FString Prompt=S.Backrooms.DoorPrompt();
		if(Prompt!=TEXT("Unlatch and open washroom door")) { End(false,FString::Printf(TEXT("latched prompt was '%s'"),*Prompt)); return; }
		S.Backrooms.UseDoor(TOptional<FVector2D>());
		if(!S.Backrooms.IsOpen(0)) { End(false,TEXT("one press did not open the latched door")); return; }
		End(true,FString::Printf(TEXT("latched washroom held through %d knocks (%d held, 0 broken), clerk unhurt at %d, one press opened it"),
			S.HideKnocksHeard,S.HideHeld,S.ClerkHealth));
	}
}

void FS47MidnightStation::ProbeTallClerkForTest(bool Provoke)
{
	auto& S=*State;
	auto* Clerk=S.M->Player.Get();
	enum class EProbe { Reset, WaitForDoor, TakeItem, Witness, React, ObserveResult, Done };
	static EProbe Stage=EProbe::Reset;
	static int32 Health=0, Ammo=0;
	static const double Start=FPlatformTime::Seconds();
	static double RestoreAt=0.;
	const double Now=FPlatformTime::Seconds();
	auto End=[&](bool Ok,const TCHAR* Detail)
	{
		Stage=EProbe::Done;
		if(Ok) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight tall-clerk PASS: %s"),Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight tall-clerk FAIL: %s"),Detail); }
		FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	if(Stage==EProbe::Done) return;
	if(Now-Start>45.) { End(false,TEXT("Timed out after the first real receipt")); return; }
	auto Aim=[&](FVector2D At,FVector Target)
	{
		if(FVector2D::Distance(XZ(Clerk->Pos),At)>.045) Clerk->Place(At.X,At.Y,0.);
		const FVector D=S47Three::ToUE(Target)-Clerk->EyeUE();
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Y); Clerk->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
		return D.GetSafeNormal().Dot(Clerk->ForwardUE())>.995;
	};
	const FVector2D Stand(7980.42,2068.48);
	switch(Stage)
	{
	case EProbe::Reset:
		if(!S.CircuitOut || S.Double!=FState::EDouble::Armed || S.HasDouble() || S.bExtraScheduled)
			{ End(false,TEXT("Unrestored circuit, scheduled payroll or early double disagreed with fixture")); return; }
		if (S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce())) return;
		Health=S.ClerkHealth; Ammo=Rounds();
		if(Aim(XZ(Breaker.Stand),Breaker.Aim) && Prompt().Contains(TEXT("Reset")) && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(S.CircuitOut || S.Double!=FState::EDouble::Waiting || S.HasDouble()) { End(false,TEXT("Reset did not arm the delayed door")); return; }
			RestoreAt=Clerk->GetWorld()->GetTimeSeconds(); Stage=EProbe::WaitForDoor;
		}
		break;
	case EProbe::WaitForDoor:
		if(!S.HasDouble()) break;
		if(S.Double!=FState::EDouble::Watching || Clerk->GetWorld()->GetTimeSeconds()-RestoreAt<.89 || S.DoubleRoute.Num() || S.TallClerk.Stature<1.20)
			{ End(false,TEXT("The entrance or visible tall employee fired before the one-second delay")); return; }
		Stage=Provoke?EProbe::TakeItem:EProbe::Witness; break;
	case EProbe::TakeItem:
		if(Aim(XZ(SidearmMark.Stand),SidearmMark.Aim) && SidearmInReach() && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!Armed()) { End(false,TEXT("Could not pick up the station sidearm")); return; }
			Stage=EProbe::Witness;
		}
		break;
	case EProbe::Witness:
		if(Aim(Stand,{S.TallClerk.At.X,ShopFloor+1.87,S.TallClerk.At.Y}) && S.SawDouble)
		{
			if(!S.TallClerk.At.Equals(S.DoubleHome,.005) || S.ClerkHealth!=Health || S.RousedDouble)
				{ End(false,TEXT("Standing witness moved or struck without provocation")); return; }
			FString ShotDir;
			if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),ShotDir))
				FScreenshotRequest::RequestScreenshot(ShotDir / TEXT("generator-tall-uniform.png"),true,false);
			Stage=EProbe::React;
		}
		break;
	case EProbe::React:
		if(Provoke)
		{
			if(!S.AimHitsFigure(S.TallClerk)) break;
			S.M->Midnight->Fire();
			if(S.Double!=FState::EDouble::Rushing || !S.RousedDouble || Rounds()!=Ammo-1) { End(false,TEXT("Shot did not provoke the visible double")); return; }
		}
		else { Clerk->Yaw+=UE_PI; Clerk->Pitch=0.; }
		Stage=EProbe::ObserveResult; break;
	case EProbe::ObserveResult:
		if(S.Double!=FState::EDouble::Gone) break;
		if(S.HasDouble() || S.bExtraMet || PayrollCost()!=0 || !EventsReport().Contains(Provoke?TEXT("made contact"):TEXT("No transaction"))
			|| S.DoubleContact!=Provoke || (Provoke ? S.ClerkHealth>=Health : S.ClerkHealth!=Health))
			{ End(false,TEXT("Resolution changed a receipt, left a clerk behind or disagreed with the observed contact")); return; }
		if(ReturnNight(S.RosterNight,ContractEndingOn()))
		{
			// G-13 night 14: the tall figure waits behind the counter, there is no relief, and only a provoked one is a mark.
			if(StaffStruckTonight()!=Provoke || !S.DoubleHome.Equals(FState::DoubleCounterSpot(),.005) || S.ExpectedBadge)
				{ End(false,TEXT("Night 14: staff mark, counter spot or relief disagreed with the choice")); return; }
			End(true,Provoke?TEXT("night 14 counter clerk provoked, verified pursuit and injury, staff mark 1"):TEXT("night 14 counter clerk left alone, gone without contact, staff mark 0"));
			return;
		}
		End(true,Provoke?TEXT("restored circuit, waited for door, hit stationary clerk, verified pursuit and injury, one receipt"):TEXT("restored circuit, saw stationary clerk, left without contact, one receipt"));
		break;
	case EProbe::Done: break;
	}
}

void FS47MidnightStation::ProbeTurnForTest()
{
	// S1 TrueForm (-S47MidnightTransformTest, night 5): the first driver at the till is given the attendant's body and refused with two
	// tells proven. Watched from the till (pictures at 0.5 and 1.4 s), the form must stand over the skin and leave without contact;
	// then the skin is rolled up and thrown into the refuse container, and the closing report says so.
	auto& S=*State;
	auto* Clerk=S.M->Player.Get();
	enum class EProbe { Start, Turning, Leaving, Skin, Bin, Done };
	static EProbe Stage=EProbe::Start;
	static bool bEarlyShot=false;
	static int32 Health=0;
	static const double Began=FPlatformTime::Seconds();
	const double Now=FPlatformTime::Seconds();
	auto End=[&](bool Ok,const FString& Detail)
	{
		Stage=EProbe::Done;
		if(Ok) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight transform PASS: %s"),*Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight transform FAIL: %s"),*Detail); }
		FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	auto Shot=[](const TCHAR* Name)
	{
		FString Dir;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir)) FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
	};
	auto Aim=[&](FVector2D At,FVector Target)
	{
		if(FVector2D::Distance(XZ(Clerk->Pos),At)>.045) Clerk->Place(At.X,At.Y,0.);
		const FVector D=S47Three::ToUE(Target)-Clerk->EyeUE();
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Y); Clerk->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
		return D.GetSafeNormal().Dot(Clerk->ForwardUE())>.99;
	};
	if(Stage==EProbe::Done) return;
	if(Now-Began>90.) { End(false,TEXT("timed out")); return; }
	const FVector Head(AtTill.X,ShopFloor+1.55,AtTill.Y);
	switch(Stage)
	{
	case EProbe::Start:
		if(S.Visitor!=EVisitor::Waiting) return;
		if(S.RosterNight<S47MidnightTurn::FirstNight || !S47MidnightTurn::On()) { End(false,TEXT("needs night 5 or later and s47.caliche.TrueForm 1")); return; }
		MakeFigure(S.M->Web,S.Patron,0,false); S.ShopperRole=0; S.ShopperLook=INDEX_NONE; // LOCALS40
		S.Patron.At=AtTill; S.Patron.Yaw=90.; S.Patron.Draw(Clerk,false);
		Aim(XZ(Marks[0].Stand),Head);
		Health=S.ClerkHealth;
		S.DriverSpeech.Stop(); RemoveMapPacket(); S.RemoveTag(); S.Visitor=EVisitor::Leaving;
		if(TurnAtTill(S.RosterNight,1) || !TurnAtTill(S.RosterNight,2)) { End(false,TEXT("one proven tell turned, or two did not")); return; }
		Stage=EProbe::Turning; break;
	case EProbe::Turning:
		Aim(XZ(Marks[0].Stand),Head);
		if(!S.Turn.RevealedForTest())
		{
			if(!bEarlyShot && S.Turn.AgeForTest()>=.5) { bEarlyShot=true; Shot(TEXT("transform-0.5")); if(!S.Patron.Root.IsValid() && !S.Patron.Static.IsValid()) break; End(false,TEXT("the driver is still the station's patron")); }
			break;
		}
		if(S.Turn.AgeForTest()<.15) break;
		Shot(TEXT("transform-1.4"));
		if(S.Turn.FormForTest()!=S47MidnightTurn::EForm::Pascagoula || !S.Turn.ShellForTest() || !S.Turn.FormShownForTest() || ShopPowerOut())
			{ End(false,TEXT("after the dark: no Pascagoula form, no skin on the floor, or the shop left without power")); return; }
		// D319 (transform-gore, -S47MidnightGoreOn): the skin moment sprays through S2, and the clerk is not charged for it
		if(FS47MidnightGore::On() && (S.Gore.ClustersLeft()<1 || S.Gore.CleanupCents()!=0))
			{ End(false,FString::Printf(TEXT("the skin moment left %d patches of blood, charge %d cents"),S.Gore.ClustersLeft(),S.Gore.CleanupCents())); return; }
		if(FS47MidnightGore::On()) UE_LOG(LogTemp,Display,TEXT("S47 Midnight: transform gore, %d patches from the skin moment, no charge"),S.Gore.ClustersLeft());
		Stage=EProbe::Leaving; break;
	case EProbe::Leaving:
		if(S.Turn.Busy()) break;
		if(S.ClerkHealth!=Health || TurnHoldsQueue()) { End(false,TEXT("the form struck a clerk behind the counter, or kept the queue")); return; }
		Stage=EProbe::Skin; break;
	case EProbe::Skin:
	{
		const FVector2D Near=FState::DoubleSpot();
		if(Aim(Near,{AtTill.X,ShopFloor+.2,AtTill.Y-.45}) && Prompt()==TEXT("Roll up the empty skin") && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!S.Turn.Carrying() || HandsFreeForCarrier()) { End(false,TEXT("the skin was not taken up")); return; }
			Stage=EProbe::Bin;
		}
		break;
	}
	case EProbe::Bin:
	{
		const FVector Stand=S.AtBin(1.87,0,.04);
		// D320: the route jumps to the bin in a few frames; one press, one use (s47.input.UseDebounce) swallowed the throw 68 ms after the roll-up
		if (S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce())) { Aim(XZ(Stand),S.AtBin(.42,.95,0)); break; }
		if(Aim(XZ(Stand),S.AtBin(.42,.95,0)) && Prompt().StartsWith(TEXT("Throw the skin")) && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(S.Turn.Carrying() || S.Turn.ShellLeft() || !EventsReport().Contains(TEXT("empty skin"))) { End(false,TEXT("the skin did not reach the refuse container or the report")); return; }
			End(true,TEXT("night 5 attendant refused with two tells turned into pascagoula at the till, skin carried out, no contact"));
		}
		break;
	}
	case EProbe::Done: break;
	}
}
void FS47MidnightStation::StrikeForTest(int32 Damage) { State->Strike(Damage,TEXT("Test contact.")); }
// S2 GORE route (-S47MidnightGoreTest, night 1 hunt): shoot a copy and a local at the till, take two strikes from the tracker, walk
// the bleeding clerk so the trail is laid, mop half the patches and read the closing line. Ends on a PASS line.
void FS47MidnightStation::ProbeGoreForTest()
{
	auto& S=*State;
	enum class EProbe { Shots, Struck, Walk, Water, Mop, Carry, Pile, Done }; // (Pile: BINPILE)
	static EProbe Phase=EProbe::Shots;
	static double Since=FPlatformTime::Seconds();
	static int32 WalkStep=0, CarryStep=0, BodiesBefore=0, WaterStep=0, WaterPatch=0;
	static bool bWaterAtPatch=false;
	static double WaterUsedAt=-1e9;
	static FString WaterSaid;
	static FString MopPass;
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const FString& Reason)
	{
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: gore phase %d health %d clusters %d marks %d trail %d: %s"),
			int32(Phase),S.ClerkHealth,S.Gore.ClustersLeft(),S.Gore.MarksForTest(),S.Gore.TrailDropsForTest(),*Reason);
		Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Phase==EProbe::Done) return;
	if(!FS47MidnightGore::On()) { Fail(TEXT("s47.caliche.Gore is off")); return; }
	if(Now-Since>40.) { Fail(TEXT("Timed out")); return; }
	switch(Phase)
	{
		case EProbe::Shots:
		{
			const FVector Eye(S.M->Player->Pos.X,S.M->Player->FloorY+S.M->Player->Eye,S.M->Player->Pos.Z);
			S.Gore.CustomerShot(true,AtTill,ShopFloor,90.,2,Eye);
			S.Gore.CustomerShot(false,AtTill+FVector2D(.4,.3),ShopFloor,90.,3,Eye);
			if(S.Gore.ClustersLeft()<1 || S.Gore.MarksForTest()<4) { Fail(TEXT("Shots at the till left no blood")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore route shots, clusters %d marks %d bodies %d"),S.Gore.ClustersLeft(),S.Gore.MarksForTest(),S.Gore.BodiesLeft());
			Phase=EProbe::Struck; Since=Now;
			break;
		}
		case EProbe::Struck:
			// the tracker's own strikes when it reaches the clerk; after 12 s without them, one forced strike down to 45
			if(S.ClerkHealth>=FS47MidnightGore::BleedBelow && Now-Since>12.) S.Strike(FMath::Max(1,S.ClerkHealth-45),TEXT("Test contact."));
			if(S.ClerkHealth>=FS47MidnightGore::BleedBelow) return;
			if(S.ClerkHealth<=0) { Fail(TEXT("The clerk went down before the trail")); return; }
			Phase=EProbe::Walk; Since=Now; WalkStep=0;
			S.TrackerRecovery=30.; // the tracker stands back while the route reads the blood
			break;
		case EProbe::Walk:
		{
			const FVector2D Route[]={XZ(Marks[6].Stand),DoorInside,AtTill,ShelfVisit,ReserveVisit,XZ(Marks[2].Stand)};
			if(WalkStep<UE_ARRAY_COUNT(Route)) { S.M->Player->Place(Route[WalkStep].X,Route[WalkStep].Y,0.); ++WalkStep; return; }
			if(S.Gore.TrailDropsForTest()<2) { Fail(TEXT("A bleeding clerk left no trail")); return; }
			FVector2D Smell;
			if(!S.Gore.Scent(DoorOutside,Smell) && !S.Gore.Scent(AtTill,Smell)) { Fail(TEXT("The trail cannot be followed")); return; }
			// PLAY-1208 (s47.caliche.MopWater, gore-carry): three patches mopped for real first
			Phase=FS47MidnightGore::MopWaterOn() ? EProbe::Water : EProbe::Mop; Since=Now; WaterStep=0; WaterPatch=0; bWaterAtPatch=false; WaterUsedAt=-1e9;
			break;
		}
		case EProbe::Water:
		{
			// PLAY-1208: the mop off its hook, three patches by real mopping at the section stands (2.1 m apart, out of the till's
			// reach), the dirty line and prompt, the water changed at the janitor's sink, the clean line, the mop back on its hook
			auto* P=S.M->Player.Get();
			const auto AimAt=[&](const FVector& Target)
			{
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				const FVector2D D(Target.X-Eye.X,Target.Z-Eye.Z);
				P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
			};
			S.TrackerRecovery=FMath::Max(S.TrackerRecovery,20.); // the tracker stands back while the mop works
			// a player's next press: not inside the use gate's window after the last one (s47.input.UseDebounce)
			const bool bPressReady=Now-WaterUsedAt>=S47Keys::UseDebounce()+.06;
			const auto Said=[&]() { return FString::Printf(TEXT("prompt '%s', gore '%s', hand %d, threats %d, caught %d, at %.2f %.2f yaw %.2f pitch %.2f"),
				*Prompt(),*S.Gore.MopPrompt(XZ(P->Pos)),int32(S.Hand),S.Threats,int32(S.Caught),P->Pos.X,P->Pos.Z,P->Yaw,P->Pitch); };
			if(WaterStep==0)
			{
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				for(int32 I=0;I<3;++I) S.Gore.CustomerShot(false,XZ(SectionMarks[I].Stand),ShopFloor,90.,2,Eye);
				P->Place(IncidentMop.Stand.X,IncidentMop.Stand.Z,0.); AimAt(IncidentMop.Aim); WaterStep=1; Since=Now; return;
			}
			if(WaterStep==1)
			{
				if(Prompt()!=TEXT("Take the mop")) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No mop on the hook: '%s'"),*Prompt())); return; }
				if(!Use() || S.Hand!=EHand::Mop) { Fail(TEXT("The mop did not come off the hook")); return; }
				WaterStep=2; bWaterAtPatch=false; WaterUsedAt=Now; Since=Now; return;
			}
			if(WaterStep==2)
			{
				if(S.Gore.MoppingForTest()) return; // stays on it, three seconds a patch (six with dirty water)
				if(WaterPatch>=3)
				{
					if(!S.Gore.MopWaterDirty() || S.Gore.PatchesOnWaterForTest()<FS47MidnightGore::PatchesPerBucket) { Fail(FString::Printf(TEXT("After three patches the water is not dirty (%d on it)"),S.Gore.PatchesOnWaterForTest())); return; }
					WaterSaid=S.Gore.MopPrompt(AtTill); // the patches by the till are still there
					P->Place(JanitorSink.Stand.X,JanitorSink.Stand.Z,0.); AimAt(JanitorSink.Aim); WaterStep=3; Since=Now; return;
				}
				// d320 run 1 failed here: put down at the stand facing yaw 0 (Place's), a frame after the mop came off the hook, the route
				// read the gore's own prompt and pressed. Now as a player: stood at the stand looking down at the blood half a metre toward
				// the shelf, the press only once the prompt shown is the mop's and the use gate would take it.
				const FMark& Spot=SectionMarks[WaterPatch];
				if(!bWaterAtPatch)
				{
					P->Place(Spot.Stand.X,Spot.Stand.Z,0.);
					const FVector2D Toward=(XZ(Spot.Aim)-XZ(Spot.Stand)).GetSafeNormal();
					AimAt(FVector(Spot.Stand.X+Toward.X*.5,ShopFloor,Spot.Stand.Z+Toward.Y*.5));
					bWaterAtPatch=true; Since=Now; return;
				}
				if(!Prompt().StartsWith(TEXT("Mop the blood")) || !bPressReady)
				{
					if(Now-Since>3.) Fail(FString::Printf(TEXT("No mop prompt at %s: %s"),FState::SectionLabel(WaterPatch),*Said()));
					return;
				}
				const FString Before=Said();
				if(!Use() || !S.Gore.MoppingForTest()) { Fail(FString::Printf(TEXT("Mopping did not start at %s with the mop prompt shown: before %s; after %s"),FState::SectionLabel(WaterPatch),*Before,*Said())); return; }
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore route mop water: mopping at %s (%s)"),FState::SectionLabel(WaterPatch),*Before);
				++WaterPatch; bWaterAtPatch=false; WaterUsedAt=Now; Since=Now; return;
			}
			if(WaterStep==3)
			{
				if(Prompt()!=TEXT("Change the mop water") || !bPressReady) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No water change at the janitor's sink: %s"),*Said())); return; }
				if(!Use() || S.Gore.MopWaterDirty() || S.Gore.PatchesOnWaterForTest()!=0) { Fail(TEXT("The water stayed dirty at the janitor's sink")); return; }
				P->Place(IncidentMop.Stand.X,IncidentMop.Stand.Z,0.); AimAt(IncidentMop.Aim); WaterStep=4; WaterUsedAt=Now; Since=Now; return;
			}
			if(Prompt()!=TEXT("Hang up the mop") || !bPressReady) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No hook for the mop: %s"),*Said())); return; }
			if(!Use() || S.Hand!=EHand::Empty) { Fail(TEXT("The mop did not go back on its hook")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore route mop water: 3 patches mopped, prompt '%s', changed at the janitor's sink, clean"),*WaterSaid);
			if(!WaterSaid.Contains(TEXT("dirty water"))) { Fail(FString::Printf(TEXT("The dirty water did not show in the prompt: '%s'"),*WaterSaid)); return; }
			Phase=EProbe::Mop; Since=Now;
			break;
		}
		case EProbe::Mop:
		{
			const int32 Before=S.Gore.ClustersLeft(), Mop=Before/2;
			for(int32 I=0;I<Mop;++I) S.Gore.CleanOneForTest();
			const int32 Left=S.Gore.ClustersLeft();
			const FString Line=S.Gore.Report();
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore clusters left %d"),Left);
			// D319: only the patches from the shots at the till are charged, never more than MaxCleanupCents
			if(Left!=Before-Mop || Left<1 || GoreCleanupCents()!=FS47MidnightGore::CleanupCents(S.Gore.ChargedLeft()) || GoreCleanupCents()>FS47MidnightGore::MaxCleanupCents
				|| !Line.Contains(TEXT("left on the tile"))
				|| !ReviewShop(FString()).bBlood)
			{ Fail(FString::Printf(TEXT("Cleanup did not add up: before %d mopped %d left %d charge %d line '%s'"),Before,Mop,Left,GoreCleanupCents(),*Line)); return; }
			MopPass=FString::Printf(TEXT("S47 Midnight PASS: gore shots, strikes, trail %d drops, %d of %d patches mopped, charge %d cents"),
				S.Gore.TrailDropsForTest(),Mop,Before,GoreCleanupCents());
			// PLAY-1208 (s47.caliche.CarryBodies, -S47MidnightGoreCarry): one body rolled up, carried and thrown in the refuse container
			if(FS47MidnightGore::CarryBodiesOn()) { Phase=EProbe::Carry; CarryStep=0; Since=Now; break; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("%s"),*MopPass);
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		}
		case EProbe::Carry:
		{
			auto* P=S.M->Player.Get();
			const auto AimAt=[&](const FVector& Target)
			{
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				const FVector2D D(Target.X-Eye.X,Target.Z-Eye.Z);
				P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
			};
			const FVector BinAim=S.AtBin(.42,.95,0);
			if(CarryStep==0)
			{
				BodiesBefore=S.Gore.BodiesLeft();
				if(BodiesBefore<1) { Fail(TEXT("No body on the tile to carry out")); return; }
				const FVector2D Stand=AtTill+(DoorInside-AtTill).GetSafeNormal()*1.0;
				P->Place(Stand.X,Stand.Y,0.); AimAt(FVector(AtTill.X,ShopFloor+.2,AtTill.Y)); ++CarryStep; return;
			}
			if(CarryStep==1)
			{
				if(Prompt()!=TEXT("Roll up the body")) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No roll-up prompt at the till: '%s'"),*Prompt())); return; }
				if(!Use() || !S.Gore.CarryingBody() || HandsFreeForCarrier()) { Fail(TEXT("The body did not come up")); return; }
				const FVector2D Stand=S.CopyApproach();
				P->Place(Stand.X,Stand.Y,0.); AimAt(BinAim); ++CarryStep; return;
			}
			if(Prompt()!=TEXT("Throw the body into the refuse container")) { if(Now-Since>6.) Fail(FString::Printf(TEXT("No throw prompt at the refuse container: '%s'"),*Prompt())); return; }
			if(!Use() || S.Gore.CarryingBody() || S.Gore.BodiesLeft()!=BodiesBefore-1 || S.Gore.BodiesCarriedOut()!=1 || !S.Gore.Report().Contains(TEXT("carried out")))
			{ Fail(FString::Printf(TEXT("The throw did not take the body: left %d of %d, out %d, line '%s'"),S.Gore.BodiesLeft(),BodiesBefore,S.Gore.BodiesCarriedOut(),*S.Gore.Report())); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("%s; 1 body carried out to the refuse container, %d left on the tile%s"),*MopPass,S.Gore.BodiesLeft(),
				FS47MidnightGore::MopWaterOn() ? TEXT("; mop water dirty after 3 patches and changed at the janitor's sink") : TEXT(""));
			if(S.BinPile.Live()) { Phase=EProbe::Pile; Since=Now; break; } // BINPILE (-S47MidnightBinPileTest): four more, then the card and the truck
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		}
		case EProbe::Pile:
		{
			// BINPILE: the bodies thrown one by one as the carry above, the lid read as StepBin poses it
			auto* P=S.M->Player.Get();
			S.TrackerRecovery=FMath::Max(S.TrackerRecovery,20.); // the tracker stands back while the bodies go out
			FS47MidnightBinPile::FProbe Hands;
			Hands.Prompt=[this] { return Prompt(); };
			Hands.Use=[this] { return Use(); };
			Hands.StandAndAim=[P](const FVector2D& Stand,const FVector& Target)
			{
				P->Place(Stand.X,Stand.Y,0.);
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				const FVector2D D(Target.X-Eye.X,Target.Z-Eye.Z);
				P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
			};
			Hands.LayBody=[&S,P](bool bCopy) { S.Gore.CustomerShot(bCopy,AtTill,ShopFloor,90.,1+int32(bCopy)*4,FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z)); };
			Hands.LidAngle=[&S] { return S.LidAngle; };
			Hands.TillStand=AtTill+(DoorInside-AtTill).GetSafeNormal()*1.0; Hands.TillAim=FVector(AtTill.X,ShopFloor+.2,AtTill.Y);
			Hands.BinStand=S.CopyApproach(); Hands.BinAim=S.AtBin(.42,.95,0);
			FString Line;
			const int32 Result=S.BinPile.ProbeForTest(Hands,Line);
			if(Result<0) { Fail(TEXT("bin pile: ")+Line); return; }
			if(Result==0) return; // (the phase's 40 s above)
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight bin pile PASS: %s"),*Line);
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		}
		case EProbe::Done: break;
	}
}
// DEATHANIM route (-S47MidnightDeathAnimTest -S47MidnightPlay1208=CarryBodies, night 1, Gore and DeathAnims at 1): the clerk takes up the
// station pistol and shoots the first driver at the till through Fire (the shift's ResolveVisit, Depart); if the shift is not serving
// yet, through Depart. Two more bodies fall the same way as Depart lays them, shot from the side and from behind. Each must land on the
// floor as the world has it (bones over the floor traced under them, hips and head low, S2's body hidden within 5 cm of the hips, a pool
// under each). Then every body is rolled up, carried and thrown into the refuse container (no figure left lying), and the tall clerk
// takes a shot through Fire and flinches. A PASS line.
void FS47MidnightStation::ProbeDeathAnimForTest()
{
	auto& S=*State;
	enum class EProbe { Arm, Shoot, Falling, Extra, ExtraFalling, Carry, Bin, Gone, Hit, Done };
	static EProbe Stage=EProbe::Arm;
	static double Since=0., Began=FPlatformTime::Seconds();
	static int32 Extra=0, Carried=0;
	static FString Fell, How;
	static FFigure Victim;
	const double Now=FPlatformTime::Seconds();
	auto End=[&](bool Ok,const FString& Detail)
	{
		Stage=EProbe::Done;
		if(Ok) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight death anims PASS: %s"),*Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight death anims FAIL: %s (stage %d)"),*Detail,int32(Stage)); }
		FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	auto Shot=[](const FString& Name)
	{
		FString Dir;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir)) FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),true,false);
	};
	if(Stage==EProbe::Done) return;
	if(Now-Began>180.) { End(false,TEXT("timed out")); return; }
	auto* Clerk=S.M->Player.Get();
	auto Aim=[&](FVector2D At,const FVector& Target)
	{
		if(FVector2D::Distance(XZ(Clerk->Pos),At)>.045) Clerk->Place(At.X,At.Y,0.);
		const FVector D=S47Three::ToUE(Target)-Clerk->EyeUE();
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Y); Clerk->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
		return D.GetSafeNormal().Dot(Clerk->ForwardUE())>.99;
	};
	const FVector2D Till=XZ(Marks[0].Stand);
	auto Landed=[&](int32 Before,const TCHAR* Name)->bool
	{
		if(S.DeathAnim.Falling()) { if(Now-Since>6.) End(false,FString(Name)+TEXT(": still falling after 6 s")); return false; }
		FString Why;
		if(!S.DeathAnim.LyingForTest(-1,Why)) { End(false,FString(Name)+TEXT(" did not land lying on the floor: ")+Why); return false; }
		if(S.Gore.FellPoolsForTest()<=Before) { End(false,FString(Name)+TEXT(": no pool laid under the fallen body")); return false; }
		Fell+=FString(Name)+TEXT(": ")+Why+TEXT("; ");
		Shot(FString(TEXT("death-"))+Name+TEXT("-lying"));
		return true;
	};
	static int32 Pools=0;
	switch(Stage)
	{
	case EProbe::Arm:
		if(S.Visitor!=EVisitor::Waiting) return;
		if(!S47MidnightDeathAnim::On() || !FS47MidnightGore::On() || FS47MidnightGore::Level()<2 || !FS47MidnightGore::CarryBodiesOn())
			{ End(false,TEXT("needs s47.caliche.DeathAnims, Gore (level 2 or more) and CarryBodies at 1")); return; }
		if(Armed()) { Stage=EProbe::Shoot; break; }
		if(Aim(XZ(SidearmMark.Stand),SidearmMark.Aim) && SidearmInReach() && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!Armed()) { End(false,FString::Printf(TEXT("could not take up the station pistol at stage Arm (prompt '%s', hand %d, carrying a body %d)"),S.M->Midnight ? *S.M->Midnight->Prompt() : TEXT(""),int32(S.Hand),int32(S.Gore.CarryingBody()))); return; }
			Stage=EProbe::Shoot;
		}
		break;
	case EProbe::Shoot:
	{
		if(!S.Patron.Rig) { End(false,TEXT("the driver at the till wears no skinned body (Content/Licensed/TripoNPC missing?)")); return; }
		S.Patron.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Till.Y-S.Patron.At.Y,Till.X-S.Patron.At.X)); // facing the clerk
		S.Patron.Draw(Clerk,false);
		if(!Aim(Till,{S.Patron.At.X,ShopFloor+1.3,S.Patron.At.Y}) || !S.AimHitsFigure(S.Patron)) break;
		Shot(TEXT("death-front-standing"));
		Pools=S.Gore.FellPoolsForTest();
		S.M->Midnight->Fire();
		How=TEXT("through Fire");
		if(!S.DeathAnim.Falling() && S.Visitor!=EVisitor::Away) { Depart(ES47CheckoutDeparture::ShotLocal); How=TEXT("through Depart (the shift was not serving)"); }
		if(!S.DeathAnim.Falling()) { End(false,TEXT("the shot customer did not fall by a death clip (Content/Licensed/Free100/Retargeted missing?)")); return; }
		if(!S.Gore.LastShotBody() || S.Gore.LastShotBody()->IsVisible()) { End(false,TEXT("S2 left no body for the shot, or it is shown under the falling one")); return; }
		if(!S.Gore.BodyPrompt(S.AtBin(.42,.95,0),true).IsEmpty() && FVector2D::Distance(XZ(Clerk->Pos),S.Patron.At)<1.7) { End(false,TEXT("the body could be rolled up mid-fall")); return; }
		Since=Now; Stage=EProbe::Falling;
		break;
	}
	case EProbe::Falling:
		Aim(Till,{AtTill.X,ShopFloor+.3,AtTill.Y});
		if(!Landed(Pools,TEXT("front"))) return;
		Stage=EProbe::Extra; break;
	case EProbe::Extra:
	{
		// shot from its side, then from behind: a body stands at the till turned away, falls the way Depart lays it
		const double Toward=FMath::RadiansToDegrees(FMath::Atan2(Till.Y-AtTill.Y,Till.X-AtTill.X));
		MakeFigure(S.M->Web,Victim,Extra==0 ? 3 : 6,false);
		if(!Victim.Rig) { End(false,TEXT("no skinned body for the side or back shot")); return; }
		S.DeathAnim.Preload(Victim.Rig.Get());
		Victim.At=AtTill+FVector2D(Extra==0 ? .35 : -.35,.2); Victim.Yaw=Toward+(Extra==0 ? 90. : 180.); Victim.Draw(Clerk,false);
		Aim(Till,{Victim.At.X,ShopFloor+1.3,Victim.At.Y});
		const FVector Eye=Clerk->EyeUE();
		Pools=S.Gore.FellPoolsForTest();
		S.Gore.CustomerShot(false,Victim.At,ShopFloor,Victim.Yaw,Extra==0 ? 3 : 6,FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z));
		if(!S.DeathAnim.Die(Victim.Rig,Victim.Root,false,Eye,uint32(4711+Extra))) { End(false,TEXT("the side or back shot did not fall")); return; }
		S.DeathAnim.Follow(&S.Gore,S.Gore.LastShotBody());
		Victim.Remove();
		const S47MidnightDeathAnim::EDeath Picked=S.DeathAnim.PickedForTest(-1);
		const bool bRight=Extra==0 ? (Picked==S47MidnightDeathAnim::EDeath::Left || Picked==S47MidnightDeathAnim::EDeath::Right) : Picked==S47MidnightDeathAnim::EDeath::Back;
		if(!bRight) { End(false,FString::Printf(TEXT("%s shot picked %s"),Extra==0 ? TEXT("side") : TEXT("back"),S47MidnightDeathAnim::ClipName(Picked))); return; }
		Since=Now; Stage=EProbe::ExtraFalling;
		break;
	}
	case EProbe::ExtraFalling:
		if(!Landed(Pools,Extra==0 ? TEXT("side") : TEXT("back"))) return;
		if(++Extra<2) { Stage=EProbe::Extra; break; }
		if(S.DeathAnim.Lying()!=3 || S.Gore.BodiesLeft()!=3) { End(false,FString::Printf(TEXT("three shots: %d lying, %d gore bodies"),S.DeathAnim.Lying(),S.Gore.BodiesLeft())); return; }
		Since=Now; Stage=EProbe::Carry;
		break;
	case EProbe::Carry:
	{
		// stand a step from a body (on the till side of it) and roll it up through Use, as the clerk would
		if(S.Gore.CarryingBody()) { Stage=EProbe::Bin; break; }
		if(S.Gore.BodiesLeft()==0) { Since=Now; Stage=EProbe::Gone; break; }
		if(Now-Since>20.) { End(false,FString::Printf(TEXT("no roll-up prompt at a fallen body (%d carried, prompt '%s')"),Carried,*Prompt())); return; }
		const FVector Hips=S.DeathAnim.HipsForTest(0); // the oldest still lying (a body carried out goes from the list)
		const FVector2D At(Hips.X/100.,Hips.Y/100.);
		FVector2D Away=AtTill-At; if(Away.SizeSquared()<.01) Away=DoorInside-At;
		const FVector2D Stand=At+Away.GetSafeNormal()*1.1;
		if(Aim(Stand,{At.X,ShopFloor+.2,At.Y}) && Prompt()==TEXT("Roll up the body") && Clerk->OnUse
			&& !S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce()))
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!S.Gore.CarryingBody()) { End(false,TEXT("the fallen body was not rolled up")); return; }
			Stage=EProbe::Bin;
		}
		break;
	}
	case EProbe::Bin:
	{
		const FVector Stand=S.AtBin(1.87,0,.04);
		if (S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce())) { Aim(XZ(Stand),S.AtBin(.42,.95,0)); break; }
		if(Aim(XZ(Stand),S.AtBin(.42,.95,0)) && Prompt().StartsWith(TEXT("Throw the body")) && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(S.Gore.CarryingBody()) { End(false,TEXT("the body did not go into the refuse container")); return; }
			++Carried; Since=Now; Stage=EProbe::Carry;
		}
		break;
	}
	case EProbe::Gone:
		if(S.DeathAnim.Lying()>0) { if(Now-Since>1.) End(false,FString::Printf(TEXT("%d figures still lying after their bodies were carried out"),S.DeathAnim.Lying())); return; }
		S.PlaceDouble(FState::DoubleSpot(),180.);
		if(!S.TallClerk.Rig) { End(false,TEXT("the tall clerk wears no skinned body")); return; }
		Since=Now; Stage=EProbe::Hit;
		break;
	case EProbe::Hit:
	{
		static bool bFired=false, bMid=false;
		if(!bFired)
		{
			if(HasSidearm() && !Armed()) SelectBelt(true); // the roll-up put the pistol on the belt: drawn again as the clerk would (2)
			if(!Aim(Till,{S.TallClerk.At.X,ShopFloor+1.6,S.TallClerk.At.Y}) || !S.AimHitsFigure(S.TallClerk)) { if(Now-Since>5.) End(false,TEXT("cannot aim at the tall clerk")); break; }
			bFired=true; Since=Now;
			S.M->Midnight->Fire();
			if(!S.DeathAnim.Hitting()) { S.DeathAnim.Hit(S.TallClerk.Rig.Get(),Clerk->EyeUE(),.9); How+=TEXT(", the hit directly (Fire did not reach the clerk)"); }
			else How+=TEXT(", the hit through Fire");
			if(!S.DeathAnim.Hitting()) { End(false,TEXT("no hit clip for the tall clerk")); return; }
			break;
		}
		if(!bMid && Now-Since>.25) { bMid=true; Shot(TEXT("death-hit")); }
		if(S.DeathAnim.Hitting()) { if(Now-Since>4.) End(false,TEXT("the hit reaction did not end")); return; }
		FString Hit;
		if(!S.DeathAnim.HitSeenForTest(Hit)) { End(false,TEXT("the hit reaction did not move the body: ")+Hit); return; }
		End(true,FString::Printf(TEXT("%s; %d carried out, none left lying; tall clerk %s; %s"),*Fell,Carried,*Hit,*How));
		break;
	}
	case EProbe::Done: break;
	}
}
void FS47MidnightStation::ProbeInjuryForTest()
{
	auto& S=*State;
	enum class EProbe { Contact, ReachTin, Interrupt, CatchBreath, Reopen, Recover, Done };
	static EProbe Phase=EProbe::Contact;
	static double Since=FPlatformTime::Seconds();
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const TCHAR* Reason)
	{
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: injury phase %d health %d dressing %.2f prompt %s: %s"),
			int32(Phase),S.ClerkHealth,S.DressingTime,*Prompt(),Reason);
		Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Phase==EProbe::Done) return;
	if(!HuntActive() || Now-Since>12.) { Fail(TEXT("Expected an active tracker and a working first-aid cabinet")); return; }
	auto AimAtTin=[&] {
		auto* Clerk=S.M->Player.Get();
		Clerk->Place(FirstAid.Stand.X,FirstAid.Stand.Z,0.);
		const FVector D=FirstAid.Aim-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Z);
		Clerk->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	switch(Phase)
	{
		case EProbe::Contact:
			if(S.ClerkHealth>50) return;
			if(S.ClerkHealth!=50) { Fail(TEXT("Expected two distinct 25-point strikes")); return; }
			AimAtTin(); Phase=EProbe::ReachTin; Since=Now;
			break;
		case EProbe::ReachTin:
		case EProbe::Reopen:
			if(Prompt()!=TEXT("Use first-aid dressing") || !S.M->Player->OnUse || Now-Since<.45) return;
			S.M->Player->OnUse(TEXT("midnight:station"));
			if(S.DressingTime<=0.) return;
			if(Phase==EProbe::ReachTin)
			{
				S.M->Player->Yaw+=UE_PI;
				Phase=EProbe::Interrupt;
			}
			else Phase=EProbe::Recover;
			Since=Now;
			break;
		case EProbe::Interrupt:
			if(S.DressingTime>0.) return;
			if(S.ClerkHealth!=50 || S.DressingUsed) { Fail(TEXT("Interrupted dressing changed health or consumed supplies")); return; }
			Phase=EProbe::CatchBreath; Since=Now;
			break;
		case EProbe::CatchBreath:
			if(S.ClerkHealth<50) { Fail(TEXT("Tracker hit through cover")); return; }
			if(S.ClerkHealth==50) return;
			AimAtTin(); Phase=EProbe::Reopen; Since=Now;
			break;
		case EProbe::Recover:
			if(!S.DressingUsed) return;
			if(S.ClerkHealth!=100 || Prompt()!=TEXT("First-aid tin / empty") || !S.M->Player->OnUse) { Fail(TEXT("Recovered health or empty cabinet not visible")); return; }
			S.M->Player->OnUse(TEXT("midnight:station"));
			if(S.DressingTime>0. || S.ClerkHealth!=100) { Fail(TEXT("An empty tin supplied another dressing")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: tracker strikes, interrupted dressing, real first aid and single use"));
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		case EProbe::Done: break;
	}
}

void FS47MidnightStation::ProbeDuoForTest()
{
	auto& S=*State;
	enum class EProbe { WaitLeap, Evade, Enter, WaitTracker, Leave, Done };
	static EProbe Stage=EProbe::WaitLeap;
	static double Since=FPlatformTime::Seconds();
	static FVector2D SpringAt;
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const TCHAR* Why)
	{
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: two-creature probe %d: %s; tracker %s hopper %s hunt goal %s clerk %s vent %d checking %d checktime %.1f prompt %s"),
			int32(Stage),Why,*S.Alien.At.ToString(),*S.Leaper.At.ToString(),*S.HuntGoal.ToString(),*S.M->Player->Pos.ToString(),S.InVent,S.InspectVent,S.VentCheck,*Prompt());
		Stage=EProbe::Done;
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Stage==EProbe::Done) return;
	if(!S.Duo || S.GazeSensitive || !S.Threats || Now-Since>12.) { Fail(TEXT("Missing distinct hunter, leap or vent response")); return; }
	auto MoveClerk=[&](const FMark& Mark) {
		auto* Clerk=S.M->Player.Get();
		Clerk->Place(Mark.Stand.X,Mark.Stand.Z,0.);
		const FVector D=S.Aim(Mark)-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Z);
		Clerk->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	switch(Stage)
	{
		case EProbe::WaitLeap:
			if(S.Leap==ELeap::Warn)
			{
				const auto BodyVisible=[](const FFigure& F) {
					return (F.Rig && F.Rig->Mesh.IsValid() && F.Rig->Mesh->IsVisible()) || (F.Static.IsValid() && F.Static->IsVisible());
				};
				if(!BodyVisible(S.Alien) || !BodyVisible(S.Leaper) || !S.Leaper.Crawling || FVector2D::Distance(S.Alien.At,S.Leaper.At)<2.)
					{ Fail(TEXT("Two distinct visible bodies required")); return; }
				SpringAt=S.Leaper.At;
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche duo probe: warning at %s directed to %s; clerk taking cover"),*SpringAt.ToString(),*S.Landing.ToString());
				MoveClerk(Marks[8]); S.M->Player->SetCrouch(true); Since=Now; Stage=EProbe::Evade;
			}
			break;
		case EProbe::Evade:
			if(!S.Lunges) break;
			if(S.Grazes || FVector2D::Distance(SpringAt,S.Leaper.At)<1.2 || !S.Leaper.At.Equals(S.Landing,.15))
				{ Fail(TEXT("Lunge failed to reach its committed, now empty position")); return; }
			{
				FHitResult Hit;
				const FVector Head=S47Three::ToUE(S.Leaper.At.X,S.M->Player->GroundAt(S.Leaper.At.X,S.Leaper.At.Y,ShopFloor)+.7,S.Leaper.At.Y);
				if(!S.VisibleHit(Head,S.M->Player->EyeUE(),Hit,true)) { Fail(TEXT("Service bay cover did not block the hunter's view")); return; }
			}
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche duo probe: leap landed %.2f m from launch, cabinet blocked sight, no contact; approaching intake"),FVector2D::Distance(SpringAt,S.Leaper.At));
			MoveClerk(Vent); Since=Now; Stage=EProbe::Enter; break;
		case EProbe::Enter:
			if(Prompt().Contains(TEXT("Lift the grille")) && S.M->Player->OnUse)
			{
				S.M->Player->OnUse(TEXT("midnight:station"));
				if(S.InVent)
				{
					UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche duo probe: clerk inside intake, tracker %.2f m from grille"),FVector2D::Distance(S.Alien.At,XZ(Vent.Stand)));
					Since=Now; Stage=EProbe::WaitTracker;
				}
			}
			break;
		case EProbe::WaitTracker:
			if(S.VentCheck>.25 && Prompt().Contains(TEXT("leave the intake")))
			{
				S.M->Player->OnUse(TEXT("midnight:station"));
				if(!S.InVent) { Since=Now; Stage=EProbe::Leave; }
			}
			break;
		case EProbe::Leave:
			if(S.VentChecks>0 && !S.Caught && !S.InVent)
			{
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: two visible aliens, warned leap evaded behind cover and occupied vent exited before tracker inspection"));
				Stage=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			}
			break;
		case EProbe::Done: break;
	}
}
bool FS47MidnightStation::CircuitMatchesForTest(bool bPowered) const
{
	const auto& S=*State;
	auto* Crt=S.Terminal.Get();
	auto* Tubes=AS47Props::PlacedMesh(TEXT("gasInsideTubes"));
	if(!Crt || !Tubes || Tubes->bHiddenInGame || (AS47Props::LitLevel(TEXT("gasInsideTubes"))>0.f)!=bPowered || S.CircuitOut==bPowered) return false;
	const int32 Slot=Crt->GetMaterialIndex(TEXT("display"));
	auto* Screen=Slot==INDEX_NONE ? nullptr : Crt->GetMaterial(Slot);
	return S.StoreLook.PowerMatches(bPowered) && S.ScannerBeam.IsValid() && S.ScannerBeam->GetVisibleFlag()==bPowered
		&& (!S.ScannerBeamLift.IsValid() || S.ScannerBeamLift->GetVisibleFlag()==bPowered)
		&& Screen && Screen->GetFName()==FName(bPowered?TEXT("display"):TEXT("M_Black"));
}
// The driver plays a seeded second shift from the title. Read live movement and the actual camera;
// the only interventions here are clerk placement, turning and using the physical call switch.
bool FS47MidnightStation::MorningRideRenderedForTest() const
{
	const auto& S = *State;
	const UPrimitiveComponent* Driver = S.MorningDriver.Static.Get();
	if (S.MorningDriver.Rig) Driver = S.MorningDriver.Rig->Mesh.Get();
	const auto OnScreen = [](const UPrimitiveComponent* Part) {
		if (!IsValid(Part) || !Part->IsRegistered() || !Part->IsVisible()) return false;
		const UWorld* World = Part->GetWorld();
		if (!IsValid(World)) return false;
		const float LastDraw = Part->GetLastRenderTimeOnScreen();
		return LastDraw > 0.f && World->GetTimeSeconds() - LastDraw < 1.;
	};
	return OnScreen(Driver) && OnScreen(S.MorningCar.Get());
}
void FS47MidnightStation::CopyDepartForTest(int32& RoadExits,int32& BinExits,int32& Watchers,int32& Eyes,double& FarthestFromBin) const
{
	const auto& S=*State;
	RoadExits=S.RoadExits; BinExits=S.BinExits; Watchers=S.CopyWatchers.Num(); Eyes=0; FarthestFromBin=0.;
	for(const auto& Watcher:S.CopyWatchers)
	{
		for(const auto& Eye:Watcher.DistantEyes) Eyes+=Eye.IsValid() && Eye->IsVisible();
		FarthestFromBin=FMath::Max(FarthestFromBin,FVector2D::Distance(Watcher.At,FState::YardCentre()));
	}
}
int32 FS47MidnightStation::HuntThreatsForTest() const { return State->Threats; }
FVector2D FS47MidnightStation::HunterAtForTest() const { return State->Alien.At; }
bool FS47MidnightStation::ReliefWaitingForTest() const { return State->On && State->ReliefCalled && !State->ReliefDecided && State->CountyVisitor==ES47CountyReply::Unanswered; }
FString FS47MidnightStation::MorningBadgeForTest() const { return State->MorningBadgeText.IsValid() ? State->MorningBadgeText->Text.ToString() : FString(); }
FVector2D FS47MidnightStation::ServiceBayInsideForTest() { return BayInside; }

FName FS47MidnightStation::RetailShelfForTest() const
{
	const auto& S=*State;
	return S.bUnpacking ? FName(StockDisplay[S.Retail.NextRow()].Name) : NAME_None;
}
int32 FS47MidnightStation::RetailRemainingForTest() const { return State->Retail.Remaining(); }
int32 FS47MidnightStation::RetailSalesForTest() const { return State->DisplaySales; }
void FS47MidnightStation::ProbeAisleVisitor(bool LetPass,double Dt,int32 NetTill)
{
	auto& S=*State;
	auto* W=S.M->Player.Get();
	const double Now=FPlatformTime::Seconds();
	static int32 Stage=0, StartTill=0, BeforeStock=0;
	static TArray<FVector2D> Nodes;
	static double LastInput=0.;
	static bool SawAlarm=false;
	if(Stage==5) return;
	auto Fail=[&](const TCHAR* Why) { W->TestMove.Reset(); UE_LOG(LogTemp,Error,TEXT("S47 Midnight FAIL: exit shopper %s (case %d, walk %d)"),Why,int32(S.AislePhase),Stage); FPlatformMisc::RequestExitWithStatus(false,1); };
	auto Snapshot=[&](const TCHAR* Name) {
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && (Folder.StartsWith(TEXT("/tmp/")) || Folder.StartsWith(FPlatformProcess::UserDir())))
			FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
	};
	if(!Stage)
	{
		if (!AtCounter()) return;
		StartTill=NetTill; BeforeStock=S.Retail.Stock(0)+S.Retail.ReserveStock(0);
		if(BeforeStock<1 || S.Visitor!=EVisitor::Waiting || !S.bExtraPresent || !S.PayEnvelope.IsValid()) { Fail(TEXT("fourth ticket needs a real cashier claim and stocked cola")); return; }
		Stage=1;
	}
	if(Stage==1)
	{
		const FVector2D Goal=DoorInside, Here=XZ(W->Pos);
		if (FVector2D::Distance(Here,Goal)<.08) { W->TestMove.Reset(); W->bTestRun=false; Stage=2; }
		else
		{
			if(Nodes.IsEmpty())
			{
				const TArray<FVector2D> Seeds={DoorInside,{7981.15,2071.55},{7980.,2076.95},{7978.53,2072.0},{7977.96,2067.55},{7981.5,2067.2}};
				Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,S.Blocks(),W->Radius+.002,[&](const FVector2D& A,const FVector2D& B){
					const int32 N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for(int32 I=0;I<=N;++I) {const auto P=FMath::Lerp(A,B,double(I)/N); if(!W->Walkable(P.X,P.Y)) return false;} return true;
				});
				if(Nodes.IsEmpty()) { Fail(TEXT("no walkable path from counter to entrance")); return; }
			}
			while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.07) Nodes.RemoveAt(0,1,EAllowShrinking::No);
			const FVector2D Delta=Nodes[0]-Here;
			W->Yaw=FMath::Atan2(-Delta.X,-Delta.Y); W->Pitch=-.08; W->bTestRun=false;
			W->TestMove=FVector2D(0.,-FMath::Clamp(Delta.Size()/(FMath::Max(.012,Dt)*W->Speed),.1,1.));
			return;
		}
	}
	if ((S.AisleLost || S.AisleReturned) && Stage<4) { Fail(TEXT("visitor finished before the exit interaction was observed")); return; }
	if (Stage==2 || Stage==3)
	{
		if (S.AislePhase!=FState::EAisle::Outbound && S.AislePhase!=FState::EAisle::Question) return;
		const auto D=S.AisleChest()-FVector(W->Pos.X,W->FloorY+W->Eye,W->Pos.Z);
		W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
		if(S.AisleAlarm && !SawAlarm) { SawAlarm=true; Snapshot(TEXT("door-shopper-with-can")); }
		if(!SawAlarm || !S.CanQuestionAisleVisitor() || Now-LastInput<.65) return;
		if(!S.AisleCan.IsValid() || !S.AisleCan->IsVisible() || !S47MidnightPackaging::HasPrint(S.AisleCan.Get(),S47Products::Backstock[0]) ||
			!S.bExtraPresent || !S.PayEnvelope.IsValid() || S.AisleCan.Get()==S.PayEnvelope.Get() || !AtCounter() ||
			S.Retail.Stock(0)+S.Retail.ReserveStock(0)!=BeforeStock-1 || NetTill!=StartTill)
		{ Fail(TEXT("hand-held stock or till changed before the physical exit")); return; }
		if(LetPass) { Stage=4; return; }
		const TCHAR* Expected=Stage==2 ? TEXT("Ask this shopper for a receipt") : TEXT("Ask for the cola back");
		if(S.M->Midnight->Prompt()!=Expected || !W->OnUse) return;
		LastInput=Now; W->OnUse(TEXT("midnight:station"));
		if(Stage==2 && S.AislePhase!=FState::EAisle::Question) { Fail(TEXT("receipt request did not stop shopper")); return; }
		if(Stage==3 && S.AislePhase!=FState::EAisle::Returning) { Fail(TEXT("shopper did not walk back after challenge")); return; }
		++Stage;
	}
	if(S.AisleLost || S.AisleReturned)
	{
		if(!SawAlarm || Stage!=4 || S.AisleCan.IsValid() || !RetailVisibleForTest() || S.Retail.Stock(0)+S.Retail.ReserveStock(0)!=BeforeStock-int32(LetPass) ||
			StartTill-NetTill!=(LetPass?S47Products::Get(ES47Product::Cola).Cents:0))
		{ Fail(TEXT("pack count, route state and real till difference did not reconcile")); return; }
		Stage=5;
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight door check verified at scene: alarm, carried model, shared fourth ticket and two distinct visitors, printed cola %d to %d, till difference %d"),BeforeStock,S.Retail.Stock(0)+S.Retail.ReserveStock(0),StartTill-NetTill);
	}
}

UStaticMeshComponent* FS47MidnightStation::SupplyCrateForTest() const { return State->SupplyCrate.Get(); }
int32 FS47MidnightStation::GroceryBoxesForTest() const
{
	int32 Visible=0;
	for(auto Part:State->GroceryBoxes) if(Part.IsValid() && Part->IsRegistered() && Part->IsVisible()) ++Visible;
	return Visible;
}
double FS47MidnightStation::PrepaidCaseClearanceForTest() const
{
	const auto& S=*State;
	if (!S.CrateShelved || !(S.ParkedCases&4) || !S.SupplyCrate.IsValid() ||
		!S.GroceryBoxes[2].IsValid() || !S.GroceryContents[2].IsValid() || !S.GroceryLabels[2].IsValid()) return -1.;
	FBox BatteryCase=S.GroceryBoxes[2]->Bounds.GetBox();
	BatteryCase+=S.GroceryContents[2]->Bounds.GetBox();
	BatteryCase+=S.GroceryLabels[2]->Bounds.GetBox();
	return S.SupplyCrate->Bounds.GetBox().Min.X-BatteryCase.Max.X;
}
bool FS47MidnightStation::GroceryContentsForTest(int32 OutstandingMask,int32 HeldRow) const
{
	const auto& S=*State;
	if (S.HeldGrocery!=HeldRow) return false;
	for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
	{
		auto* Tray=S.GroceryBoxes[Row].Get();
		auto* Pack=S.GroceryContents[Row].Get();
		auto* Label=S.GroceryLabels[Row].Get();
		if (!(OutstandingMask & (1<<Row)))
		{
			if (Tray || Pack || Label) return false;
			continue;
		}
		auto* Shelf=S.ShelfUnits[Row][0].Get();
		if (!Tray || !Pack || !Label || !Shelf || !Pack->IsRegistered() || !Pack->IsVisible() ||
			!Tray->IsVisible() || !Label->IsVisible() || Label->Text.ToString()!=S.CaseLabel(Row,S.CaseLeft[Row],S.CaseSize) ||
			Pack->GetAttachParent()!=Tray || Label->GetAttachParent()!=Tray || Tray->GetAttachChildren().Num()!=2 ||
			Pack->GetStaticMesh()!=Shelf->GetStaticMesh() || !S47MidnightPackaging::HasPrint(Pack,S47Products::Backstock[Row])) return false;
		const bool InHand=Tray->GetAttachParent()==S.M->Player->FindComponentByClass<UCameraComponent>();
		if (InHand!=(HeldRow==Row)) return false;
		const FVector LocalCenter=Tray->GetComponentQuat().UnrotateVector(Pack->Bounds.Origin-Tray->Bounds.Origin);
		const double Top=Tray->GetStaticMesh()->GetBoundingBox().GetSize().Z*Tray->GetComponentScale().Z*.5;
		if (FMath::Abs(LocalCenter.X)>2 || FMath::Abs(LocalCenter.Y)>2 || FMath::Abs(LocalCenter.Z-(Top+StockProduct(Row).SizeCm.Y*.5-.4))>2) return false;
	}
	return true;
}
int32 FS47MidnightStation::ShelfVisibleForTest(int32 Row) const
{
	if(Row<0 || Row>=FS47MidnightRetail::RowCount) return INDEX_NONE;
	int32 Visible=0;
	for(auto Part:State->ShelfUnits[Row]) if(Part.IsValid() && Part->IsRegistered() && Part->GetVisibleFlag()) ++Visible; // D320: the count's flag (the goods lift hides them in game)
	return Visible;
}
int32 FS47MidnightStation::BinVisibleForTest(int32 Row) const
{
	if (Row<0 || Row>=FS47MidnightRetail::RowCount) return INDEX_NONE;
	int32 Visible=0;
	for (const auto& Pack:State->BinUnits[Row])
	{
		if (!Pack.IsValid() || !Pack->IsRegistered() || !S47MidnightPackaging::HasPrint(Pack.Get(),S47Products::Backstock[Row])) return INDEX_NONE;
		if (Pack->IsVisible()) ++Visible;
	}
	return Visible;
}
bool FS47MidnightStation::CarryingStockForTest(int32 Row) const
{
	const auto& S=*State;
	return S.Hand==EHand::StockPack && S.Retail.CarriedRow()==Row && S.CarriedStockPack.IsValid()
		&& S47MidnightPackaging::HasPrint(S.CarriedStockPack.Get(),S47Products::Backstock[Row])
		&& S.CarriedStockPack->IsVisible() && S.CarriedStockPack->GetAttachParent()==S.M->Player->FindComponentByClass<UCameraComponent>();
}
// D320: each package's own visible flag, which the count sets (UpdateStockDisplay). With the whole shop the goods lift (.Goods) hides the
// packages in game and draws the same count as modelled units (Goods.SetCount), and IsVisible() is false for anything hidden in game.
bool FS47MidnightStation::RetailVisibleForTest() const
{
	const auto& S=*State;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
			if (!S.ShelfUnits[Row][Unit].IsValid() || S.ShelfUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.Stock(Row))) return false;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<UE_ARRAY_COUNT(S.ReserveUnits[Row]); ++Unit)
			if (!S.ReserveUnits[Row][Unit].IsValid() || S.ReserveUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.ReserveStock(Row))) return false;
	return !S.bUnpacking || (S.CartonSample.IsValid() && S.CartonSample->IsVisible());
}
FString FS47MidnightStation::RetailVisibleWhyForTest() const
{
	const auto& S=*State;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
			if (!S.ShelfUnits[Row][Unit].IsValid() || S.ShelfUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.Stock(Row)))
				return FString::Printf(TEXT("shelf row %d unit %d %s, stock %d"),Row,Unit,!S.ShelfUnits[Row][Unit].IsValid() ? TEXT("missing") : S.ShelfUnits[Row][Unit]->GetVisibleFlag() ? TEXT("shown") : TEXT("hidden"),S.Retail.Stock(Row));
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<UE_ARRAY_COUNT(S.ReserveUnits[Row]); ++Unit)
			if (!S.ReserveUnits[Row][Unit].IsValid() || S.ReserveUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.ReserveStock(Row)))
				return FString::Printf(TEXT("reserve row %d unit %d %s, reserve %d"),Row,Unit,!S.ReserveUnits[Row][Unit].IsValid() ? TEXT("missing") : S.ReserveUnits[Row][Unit]->GetVisibleFlag() ? TEXT("shown") : TEXT("hidden"),S.Retail.ReserveStock(Row));
	if (S.bUnpacking && !(S.CartonSample.IsValid() && S.CartonSample->IsVisible())) return TEXT("open carton sample missing or hidden");
	return {};
}
bool FS47MidnightStation::DriverFacingForTest(bool bAwayFromDoor) const
{
	const auto& S = *State;
	if (!AtCounter()) return false;
	const USceneComponent* Body = S.Patron.Root.Get();
	if (!Body) Body = S.Patron.Static.Get();
	if (!Body) return false;
	const FVector2D ToDoor = DoorInside - S.Patron.At;
	const double Expected = FMath::RadiansToDegrees(FMath::Atan2(ToDoor.Y, ToDoor.X)) + (bAwayFromDoor ? 180. : 0.);
	return FMath::Abs(FMath::FindDeltaAngleDegrees(Body->GetComponentRotation().Yaw + 90., Expected)) < 8.;
}

void FS47MidnightStation::ProbeMindForTest()
{
	auto& S=*State;
	enum class EProbe { Acquire, Hold, Release, Press, Listen, Done };
	static EProbe Stage=EProbe::Acquire;
	static double Since=FPlatformTime::Seconds();
	static FVector2D HeldAt, CallFrom;
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const TCHAR* Why) {
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: hunt perception phase %d: %s; position %s goal %s, held %d, listen %.1f, prompt %s"),
			int32(Stage),Why,*S.Alien.At.ToString(),*S.HuntGoal.ToString(),S.GazeHeld,S.ListenForBell,*Prompt());
		Stage=EProbe::Done;
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Stage==EProbe::Done) return;
	if(!S.GazeSensitive || !S.Threats || Now-Since>8.) { Fail(TEXT("No expected response in active second-night hunt")); return; }
	switch(Stage)
	{
		case EProbe::Acquire:
			if(S.GazeHeld) { HeldAt=S.Alien.At; Since=Now; Stage=EProbe::Hold; }
			break;
		case EProbe::Hold:
			if(!S.GazeHeld || !S.Alien.At.Equals(HeldAt,.015)) { Fail(TEXT("Moved in clear view")); return; }
			if(Now-Since>.7)
			{
				S.M->Player->Yaw+=UE_PI;
				Since=Now; Stage=EProbe::Release;
			}
			break;
		case EProbe::Release:
			if(!S.GazeHeld && FVector2D::Distance(HeldAt,S.Alien.At)>.45)
			{
				auto* Clerk=S.M->Player.Get();
				Clerk->Place(BellSwitch.Stand.X,BellSwitch.Stand.Z,0.);
				const FVector To=BellSwitch.Aim-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
				Clerk->Yaw=FMath::Atan2(-To.X,-To.Z);
				Clerk->Pitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size());
				Since=Now; Stage=EProbe::Press;
			}
			break;
		case EProbe::Press:
			if(Prompt().Contains(TEXT("Ring the shop bell")) && S.M->Player->OnUse)
			{
				CallFrom=S.Alien.At;
				S.M->Player->OnUse(TEXT("midnight:station"));
				if(S.ListenForBell>0.) { Since=Now; Stage=EProbe::Listen; }
			}
			break;
		case EProbe::Listen:
			if(S.ListenForBell>0. && S.HuntGoal.Equals(AtTill,.01)
				&& FVector2D::Distance(CallFrom,AtTill)-FVector2D::Distance(S.Alien.At,AtTill)>.45)
			{
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: night two alien held by gaze, moved when unseen and investigated the shop bell"));
				Stage=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			}
			break;
		case EProbe::Done: break;
	}
}
#endif

#if !UE_BUILD_SHIPPING
// S6 Glimpses (-S47MidnightGlimpseTest): the route lives in S47MidnightGlimpse::ProbeForTest; the station lends its stands, the sedan and the hunt.
void FS47MidnightStation::ProbeGlimpseForTest()
{
	auto& S=*State;
	FS47MidnightGlimpse::FProbe P;
	P.Till=XZ(Marks[0].Stand); P.Terminal=XZ(TerminalMark.Stand); P.Forecourt=Pavement;
	P.PumpStand[0]=XZ(Marks[9].Stand); P.PumpStand[1]=XZ(Marks[10].Stand);
	P.CarVisit=[this] { StartPumpVisit(1,5,TEXT("GLM 0609")); };
	P.StartHunt=[this,&S] { StartHunt(1,S.RosterNight,0); };
	P.HunterAt=[&S] { return S.Alien.At; };
	S.Glimpse.ProbeForTest(P);
}
#endif

// ---- S3 Odd (s47.caliche.OddVisitors, S47MidnightOdd.h) ----
bool FS47MidnightStation::OddHoldsHunt() const { return State->On && State->Odd.HoldsHunt(); }
bool FS47MidnightStation::OddHoldsQueue() const { return State->On && State->Odd.HoldsQueue(); }
// Not gated on the switch: a spook already due must still close the next local's ticket.
bool FS47MidnightStation::OddWalkoutDue() const { return State->On && State->Odd.SpookPending() && AtCounter(); }
void FS47MidnightStation::OddWalkout(bool bLeft) { State->Odd.TakeSpook(bLeft); }
int32 FS47MidnightStation::OddCleanupCents() const { return State->Odd.CleanupCents(); }
S47MidnightOdd::FCard FS47MidnightStation::OddSigned() const { return State->Odd.SignedCard(); }
#if !UE_BUILD_SHIPPING
// -S47MidnightOddTest: the route lives in FS47MidnightOdd::ProbeForTest; the station lends its stands and its calm.
void FS47MidnightStation::ProbeOddForTest()
{
	auto& S=*State;
	FS47MidnightOdd::FProbe P;
	P.Till=XZ(Marks[0].Stand); P.Forecourt=Pavement; P.Pump[0]=XZ(Marks[9].Stand); P.Pump[1]=XZ(Marks[10].Stand);
	P.HuntHeld=[this] { return OddHoldsHunt(); };
	P.OthersCalm=[&S] { return S.RestlessCalm(); };
	S.Odd.ProbeForTest(P);
}
#endif

// EASY-USE route (-S47MidnightEasyUseTest, night 1, seed 47, s47.caliche.EasyUse and s47.caliche.WholeShop at 1). Tom after d319:
// "problems opening and closing doors, problems picking up and putting down boxes". Through the station's own Prompt and Use:
// 1) every back door from its outside stand and its inside stand (HunterStands, a metre or less from the door on the swing side, where
//    d319 refused): open, shut, from both sides; then the stockroom door from 1.95 m out, past d319's 1.70 m (the loose prompt);
// 2) the snacks carton filled from the stockroom rack, then at each section's stand set down looking at the floor and picked up again,
//    then the snacks shelf stocked until the empty carton goes back on the rack.
void FS47MidnightStation::ProbeEasyUseForTest(double Dt)
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	static int32 Phase=0, Door=0, Side=0, Step=0, Section=1, Uses=0, Downs=0, Feet=0, Toggles=0;
	static double Since=0.;
	const double Now=FPlatformTime::Seconds();
	if(Since==0.) Since=Now;
	auto End=[&](bool Pass,const FString& Detail)
	{
		if(Pass) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight easy use PASS: %s"),*Detail); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: easy use %s (phase %d, door %d side %d step %d, section %d, prompt '%s')"),*Detail,Phase,Door,Side,Step,Section,*Prompt()); }
		Phase=99; FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
	};
	if(Phase==99 || !P) return;
	if(Now-Since>12.) { End(false,TEXT("timed out on one step")); return; }
	const auto Next=[&]() { Since=Now; };
	const auto Aim=[&](const FVector& Target)
	{
		// from where the clerk now stands (Place moves the camera on the walker's next frame)
		const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
		const FVector2D D=FVector2D(Target.X-Eye.X,Target.Z-Eye.Z);
		P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
	};
	if(Phase==0)
	{
		if(!FS47MidnightBackrooms::EasyUse() || !S.bSectionsBuilt || !FS47MidnightShelves::Enabled()) { End(false,TEXT("needs s47.caliche.EasyUse and s47.caliche.WholeShop at 1")); return; }
		if(S.Hand!=EHand::Empty) { End(false,TEXT("the clerk's hands are not empty")); return; }
		for(int32 I=0;I<FS47MidnightBackrooms::DoorCount;++I) if(S.Backrooms.IsOpen(I)) S.Backrooms.SetDoor(I,false,FVector2D(1e6,1e6),TOptional<FVector2D>());
		Phase=1; Next(); return;
	}
	// ---- 1) the doors: Step 0 place and aim, 1 open, 2 aim again, 3 shut; Side 0 outside, 1 inside ----
	if(Phase==1)
	{
		if(Door>=FS47MidnightBackrooms::DoorCount) { Phase=2; Step=0; Next(); return; }
		FVector2D Out,In; FS47MidnightBackrooms::HunterStands(Door,Out,In);
		const FVector2D Stand=Side==0 ? Out : In;
		const FVector2D Centre=FS47MidnightBackrooms::DoorCentre(Door);
		const double Floor=P->GroundAt(Centre.X,Centre.Y,ShopFloor+1.);
		if(Step==0 || Step==2)
		{
			P->Place(Stand.X,Stand.Y,P->Yaw); S.PreviousPlayer=Stand;
			Aim(FVector(Centre.X,Floor+1.07,Centre.Y)); ++Step; Next(); return;
		}
		const bool bOpen=Step==1;
		const FString Want=FS47MidnightBackrooms::DoorAction(Door,!bOpen);
		const FString Shown=Prompt();
		if(Shown!=Want) { if(Now-Since>1.5) End(false,FString::Printf(TEXT("%s side of %s: wanted '%s'"),Side==0?TEXT("outside"):TEXT("inside"),*FS47MidnightBackrooms::DoorName(Door),*Want)); else Aim(FVector(Centre.X,Floor+1.07,Centre.Y)); return; }
		if(!Use() || S.Backrooms.IsOpen(Door)!=bOpen) { End(false,FString::Printf(TEXT("one press did not %s %s from the %s"),bOpen?TEXT("open"):TEXT("shut"),*FS47MidnightBackrooms::DoorName(Door),Side==0?TEXT("outside"):TEXT("inside"))); return; }
		++Toggles;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche easy use: %s %s from the %s at %.2f m"),*FS47MidnightBackrooms::DoorName(Door),bOpen?TEXT("opened"):TEXT("shut"),Side==0?TEXT("outside"):TEXT("inside"),FVector2D::Distance(XZ(P->Pos),Centre));
		if(Step==1) { Step=2; Next(); return; }
		Step=0; if(++Side>1) { Side=0; ++Door; }
		Next(); return;
	}
	// ---- the loose prompt: the stockroom door from 1.95 m in the shop, where d319 offered nothing ----
	if(Phase==2)
	{
		const FVector2D Centre=FS47MidnightBackrooms::DoorCentre(2);
		const double Floor=P->GroundAt(Centre.X,Centre.Y,ShopFloor+1.);
		if(Step==0) { P->Place(Centre.X+1.95,Centre.Y,P->Yaw); Aim(FVector(Centre.X,Floor+1.07,Centre.Y)); Step=1; Next(); return; }
		if(S.Backrooms.DoorPrompt(false)!=FString() || Prompt()!=FS47MidnightBackrooms::DoorAction(2,false))
		{ if(Now-Since>1.5) End(false,FString::Printf(TEXT("from 1.95 m the stockroom door prompt was strict '%s'"),*S.Backrooms.DoorPrompt(false))); return; }
		if(!Use() || !S.Backrooms.IsOpen(2)) { End(false,TEXT("the loose prompt did not open the stockroom door")); return; }
		S.Backrooms.SetDoor(2,false,FVector2D(1e6,1e6),TOptional<FVector2D>());
		++Toggles; Phase=3; Step=0; Next(); return;
	}
	// ---- 2) the snacks carton off the rack ----
	if(Phase==3)
	{
		FVector Stand,AimAt;
		if(!SectionCartonMark(1,Stand,AimAt) || !S.SectionCartons[1].IsValid()) { End(false,TEXT("no snacks carton on the rack")); return; }
		if(Step==0) { P->Place(Stand.X,Stand.Z,P->Yaw); Aim(S47Three::ToThree(S.SectionCartons[1]->Bounds.Origin)); Step=1; Next(); return; }
		if(!Prompt().Contains(TEXT("SNACKS"))) { if(Now-Since>1.5) End(false,TEXT("no prompt for the snacks carton on the rack")); return; }
		if(!Use() || S.Hand!=EHand::SectionCarton || S.HeldSection!=1) { End(false,TEXT("the snacks carton did not come off the rack")); return; }
		Phase=4; Step=0; Section=0; Next(); return;
	}
	// ---- at each section, back to the shelf and looking at the floor, then by the shut stockroom door: set down and picked up again ----
	if(Phase==4)
	{
		const bool bDoor=Section>=FS47MidnightShelves::SectionCount;
		if(Section>FS47MidnightShelves::SectionCount) { Phase=5; Step=0; Next(); return; }
		const FVector2D DoorAt=FS47MidnightBackrooms::DoorCentre(2);
		if(Step==0)
		{
			if(bDoor)
			{
				// Close in front of the shut stockroom door on the stockroom side: no floor ahead is clear (the leaf, the shop beyond it)
				if(S.Backrooms.IsOpen(2)) S.Backrooms.SetDoor(2,false,FVector2D(1e6,1e6),TOptional<FVector2D>());
				P->Place(DoorAt.X-.45,DoorAt.Y,P->Yaw); Aim(FVector(DoorAt.X,ShopFloor+.2,DoorAt.Y));
			}
			else
			{
				const FMark& Mark=SectionMarks[Section];
				P->Place(Mark.Stand.X,Mark.Stand.Z,P->Yaw); Aim(Mark.Stand*2.-Mark.Aim); // back to the shelf
			}
			P->Pitch=-1.40; Step=1; Next(); return;
		}
		const TCHAR* Where=bDoor ? TEXT("the shut stockroom door") : FState::SectionLabel(Section);
		if(Step==1)
		{
			if(Prompt()!=S.DropLabel()) { if(Now-Since>1.5) End(false,FString::Printf(TEXT("looking at the floor by %s the prompt is not '%s'"),Where,*S.DropLabel())); return; }
			if(!Use() || S.Hand!=EHand::Empty || !S.LooseBoxes.Contains(S.SectionCartons[1])) { End(false,FString::Printf(TEXT("the carton would not go down by %s"),Where)); return; }
			++Downs;
			const FVector Box=S.SectionCartons[1]->Bounds.Origin;
			const bool bAtFeet=FVector2D::Distance(FVector2D(Box.X,Box.Y)*.01,XZ(P->Pos))<.5;
			Feet+=bAtFeet ? 1 : 0;
			if(bDoor && !bAtFeet) { End(false,TEXT("by the shut door the carton went down beyond the door, not at the clerk's feet")); return; }
			// review: not in the leaf, not through it: the whole carton on the stockroom side (west) of the shut door's line
			if(bDoor && S.SectionCartons[1]->Bounds.GetBox().Max.X*.01>DoorAt.X-.02)
			{ End(false,FString::Printf(TEXT("by the shut door the carton reaches %.2f, into the door at %.2f"),S.SectionCartons[1]->Bounds.GetBox().Max.X*.01,DoorAt.X)); return; }
			Step=2; Next(); return;
		}
		if(Step==2) { Aim(S47Three::ToThree(S.SectionCartons[1]->Bounds.Origin)); Step=3; Next(); return; }
		if(!Prompt().Contains(TEXT("Pick up the SNACKS carton"))) { if(Now-Since>1.5) End(false,FString::Printf(TEXT("the carton set down by %s offers no pick-up (visible %d, flag %d)"),Where,S.SectionCartons[1]->IsVisible(),S.SectionCartons[1]->GetVisibleFlag())); return; }
		if(!Use() || S.Hand!=EHand::SectionCarton) { End(false,FString::Printf(TEXT("the carton by %s did not come up again"),Where)); return; }
		++Section; Step=0; Next(); return;
	}
	// ---- the snacks shelf stocked to the end of the carton ----
	if(Phase==5)
	{
		const FMark& Mark=SectionMarks[1];
		if(Step==0) { P->Place(Mark.Stand.X,Mark.Stand.Z,P->Yaw); Aim(Mark.Aim); Step=1; Next(); return; }
		if(S.Hand==EHand::Empty)
		{
			if(!S.SectionCartonAtHome(1)) { End(false,TEXT("the empty carton did not go back on the rack")); return; }
			End(true,FString::Printf(TEXT("%d door toggles by hand from both sides of all %d back doors and one from 1.95 m; the snacks carton set down %d times (%d at the clerk's feet) and picked up again at every section and once by a shut door, then %d uses stocked the shelf"),
				Toggles,FS47MidnightBackrooms::DoorCount,Downs,Feet,Uses));
			return;
		}
		if(!Prompt().StartsWith(TEXT("Stock SNACKS shelf"))) { if(Now-Since>1.5) End(false,TEXT("no stocking prompt at the snacks shelf")); return; }
		if(!Use() || ++Uses>40) { End(false,TEXT("stocking the snacks shelf did not end")); return; }
		Next(); return;
	}
}
