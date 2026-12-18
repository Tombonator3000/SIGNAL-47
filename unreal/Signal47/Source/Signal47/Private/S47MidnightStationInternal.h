#pragma once

#include "S47MidnightStation.h"
#include "S47MidnightFootsteps.h"
#include "S47MidnightSpeech.h"
#include "S47MidnightReview.h"
#include "S47MidnightPaper.h"
#include "UnrealClient.h"
#include "S47MidnightShift.h"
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
#include "S47MidnightCounter.h"
#include "S47MidnightRetail.h"
#include "S47StationDressing.h"
#include "S47MidnightPackaging.h"
#include "S47MidnightStoreLook.h"
#include "S47MidnightIsland.h"
#include "S47MidnightFocus.h"
#include "S47Props.h"
#include "S47CalicheFx.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47CalicheLift.h"
#include "S47MidnightDressing.h"
#include "S47Obj.h"
#include "S47ThreatNavigation.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "S47Web.h"
#include "S47TripoCreature.h"
#include "S47MidnightWatch.h"
#include "S47MidnightCloserLook.h"
#include "S47MidnightHide.h"
#include "S47MidnightTurn.h"
#include "S47MidnightGore.h"
#include "S47MidnightBinPile.h"
#include "S47MidnightTraffic.h"
#include "S47MidnightRestless.h"
#include "S47MidnightGlimpse.h"
#include "S47MidnightOdd.h"
#include "S47MidnightDeathAnim.h"
#include "S47MidnightLocals40.h"
#include "S47MidnightStaffRoom.h"
#include "S47MidnightTakeFx.h"
#include "S47Fx.h"
#include "HAL/IConsoleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogS47MidnightStation, Log, All);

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
	inline const FMark Marks[] = {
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
	inline const FMark StockDisplay[] = {
		{TEXT("ShelfCola"), {7978.38,ShopFloor,2072.95}, {7977.62,ShopFloor+.76+.065,2072.95}},
		{TEXT("ShelfCrackers"), {7978.38,ShopFloor,2072.95}, {7977.62,ShopFloor+.44+.065,2072.95}},
		{TEXT("ShelfBatteries"), {7978.38,ShopFloor,2072.95}, {7977.62,ShopFloor+.12+.065,2072.95}}
	};
	static_assert(UE_ARRAY_COUNT(StockDisplay)==UE_ARRAY_COUNT(S47Products::Backstock) &&
		UE_ARRAY_COUNT(StockDisplay)==FS47MidnightRetail::RowCount);
	inline const FS47SaleProduct& StockProduct(int32 Row) { return S47Products::Get(S47Products::Backstock[Row]); }
	// s47.caliche.WholeShop: where each stocked section is worked from, in FS47MidnightShelves::Sections order; section 0 is the
	// grocery endcap above. Every mark is read from the station's collision blocks in Config/Props/town.json (gasStation, at
	// 7983.3441, 2064.9075): the three gondolas are blocks 28 to 30 (x 7975.22 to 7977.77, centres z 2068.75, 2070.85, 2072.95),
	// the west-wall cooler block 26 (front x 7974.03, z 2067.97 to 2071.43) and the south-wall rack block 33 (front z 2066.65,
	// x 7976.92 to 7978.28). Endcap aims sit .15 inside the end face like the grocery endcap; the cooler and rack aims sit
	// .13 inside their fronts so the shelf-edge tags (.133 out) land on the front. Each stand is in open floor, about .6 m or more from any block.
	inline const FMark SectionMarks[]={
		{TEXT("SectionGrocery"),{7978.38,ShopFloor,2072.95},{7977.62,ShopFloor+.505,2072.95}},
		{TEXT("SectionSnacks"),{7978.38,ShopFloor,2070.85},{7977.62,ShopFloor+.505,2070.85}},
		{TEXT("SectionMotor"),{7978.38,ShopFloor,2068.75},{7977.62,ShopFloor+.505,2068.75}},
		{TEXT("SectionCooler"),{7974.62,ShopFloor,2069.70},{7973.90,ShopFloor+1.05,2069.70}},
		{TEXT("SectionTravel"),{7977.60,ShopFloor,2067.62},{7977.60,ShopFloor+1.05,2066.52}}};
	static_assert(UE_ARRAY_COUNT(SectionMarks)==FS47MidnightShelves::SectionCount);
	inline const TCHAR* const SectionCartonNames[]={TEXT("SectionCartonGrocery"),TEXT("SectionCartonSnacks"),TEXT("SectionCartonMotor"),
		TEXT("SectionCartonCooler"),TEXT("SectionCartonTravel")};
	static_assert(UE_ARRAY_COUNT(SectionCartonNames)==FS47MidnightShelves::SectionCount);
	// The travel rack faces north into the aisle; the endcaps and the cooler face east.
	inline bool SectionFacesNorth(int32 Section) { return Section==4; }
	inline FVector SectionOut(int32 Section,double D) { return SectionFacesNorth(Section) ? FVector(0,0,D) : FVector(D,0,0); }
	inline FVector SectionAcross(int32 Section,double A) { return SectionFacesNorth(Section) ? FVector(A,0,0) : FVector(0,0,A); }
	// Each facing's goods: height of the shelf edge mark above the floor (deck + .065, as StockDisplay) and offset across the section.
	struct FFacingSpot { double Up, Across; };
	inline const FFacingSpot FacingSpots[]={
		{.825,0.},{.505,0.},{.185,0.},
		{.185,0.},{.825,-.21},{.825,.21},{.505,-.21},{.505,.21},
		{1.05,0.},
		{1.30,0.},{1.05,0.},{.80,0.}};
	static_assert(UE_ARRAY_COUNT(FacingSpots)==FS47MidnightShelves::FacingCount);
	inline FVector FacingBase(int32 Facing)
	{
		const int32 Section=FS47MidnightShelves::Facings[Facing].Section;
		const FVector& Aim=SectionMarks[Section].Aim;
		return FVector(Aim.X,ShopFloor+FacingSpots[Facing].Up-.065,Aim.Z)+SectionAcross(Section,FacingSpots[Facing].Across);
	}
	// Section cartons stand on the stockroom rack's middle deck (.64 m against the bins' 1.015 m, S47MidnightBackrooms.cpp), between its posts.
	inline const double SectionCartonX[]={0.,7967.58,7968.32,7969.80,7970.54};
	static_assert(UE_ARRAY_COUNT(SectionCartonX)==FS47MidnightShelves::SectionCount);
	constexpr double MiddleDeckBelowBins=1.015-.64, SectionCartonHeight=.24;
	inline bool SectionCartonMark(int32 Section,FVector& Stand,FVector& Aim)
	{
		FVector BinStand,BinAim;
		if (Section<=0 || Section>=FS47MidnightShelves::SectionCount || !FS47MidnightBackrooms::Anchor(TEXT("BackStockCola"),BinStand,BinAim)) return false;
		Stand={SectionCartonX[Section],BinStand.Y,BinStand.Z};
		Aim={SectionCartonX[Section],BinAim.Y-MiddleDeckBelowBins+SectionCartonHeight*.5,BinAim.Z};
		return true;
	}
	// EASY-USE: the old goods parts the use traces may pass (registered as Goods for the model lift)
	FName OldGoodsTag();
	bool WholeShopUnitsOn();
	bool CalicheEyesOnHeadOn();
	bool CalicheHuntTensionOn();
	bool CalicheEchoNights();
	bool CalicheNight13Mirror();
	bool WatcherDespawnsForClerk(const FVector2D& ClerkAt,const FVector2D& WatcherAt,TFunctionRef<bool()> LineOfSightClear);
	FVector2D ClearPointOfBlocks(FVector2D P,const TArray<FS47Rect>& InBlocks,double Clearance=.16,double Margin=.35);
	constexpr double GroceryGrip = .065;
	inline const FVector OpenCartonFloor(7977.98,ShopFloor,2073.52);
	inline const FMark GroceryDrops[] = {
		{TEXT("OrderCola"),{7963.34,5.3,2076.35},{7963.34,5.3,2077.23}},
		{TEXT("OrderCrackers"),{7963.82,5.3,2076.35},{7963.82,5.3,2077.23}},
		{TEXT("OrderBatteries"),{7964.30,5.3,2076.35},{7964.30,5.3,2077.23}}
	};
	inline const FMark MorningRide{TEXT("MorningRide"),{7990.9,4.5,2054.5},{7992.3,5.8,2054.5}};
	inline const FMark ReaderMark{TEXT("CardReader"), {7981.56,ShopFloor,2071.48}, {7981.48,6.46,2070.32}};
	inline const FMark GoodsMark{TEXT("Merchandise"), {7980.38,ShopFloor,2071.25}, {7980.58,6.50,2070.16}};
	inline const FMark GoodsSpots[] = {
		GoodsMark,
		{TEXT("Merchandise2"),GoodsMark.Stand,{7980.27,6.50,2070.27}},
		{TEXT("Merchandise3"),GoodsMark.Stand,{7980.79,6.50,2070.30}}
	};
	static_assert(UE_ARRAY_COUNT(GoodsSpots) == FS47MidnightCounter::MaxBasketSize);
	inline const FVector BagBottom(7980.70,ShopFloor+.959,2069.88);
	// Supply collection uses the same counter end as the SARO parcel.
	inline const FMark CountySupply{TEXT("CountySupply"), Marks[0].Stand, {7982.4,6.50,2070.10}};
	inline const FMark IncidentParcel{TEXT("IncidentParcel"),{7979.76,ShopFloor,2068.64},{7980.53,ShopFloor+.10,2068.61}};
	inline const FMark IncidentSpill{TEXT("IncidentSpill"),{7982.42,ShopFloor,2068.37},{7981.76,ShopFloor+.025,2068.79}};
	inline const FMark IncidentMop{TEXT("IncidentMop"),{7967.28,ShopFloor,2068.04},{7967.28,ShopFloor+.95,2066.36}};
	// PLAY-1208 (s47.caliche.MopWater): the janitor closet's utility sink (FS47MidnightBackrooms::DressJanitor, x 7966.10 z 2069.43),
	// where the mop water is changed (the washroom sinks do too); aimed at the basin, stood at from the closet floor
	inline const FMark JanitorSink{TEXT("JanitorSink"),{7966.95,ShopFloor,2069.43},{7966.10,ShopFloor+.80,2069.43}};
	inline const FMark RegisterKeys{TEXT("CashRegister"), Marks[0].Stand, {7981.10,6.59,2070.245}};
	// Staff side of the shop, above the back cabinet and clear of the coffee machine.
	inline const FMark WheelMark{TEXT("PrizeWheel"), {7979.20,ShopFloor,2076.0}, {7979.20,7.13,2077.59}};
	inline const FMark TokenMarks[] = {
		{TEXT("TokenShelf"), {7977.2,ShopFloor,2070.2}, {7976.9,ShopFloor,2069.55}},
		{TEXT("TokenCarton"), {7980.4,ShopFloor,2074.9}, {7980.5,ShopFloor,2075.6}},
		{TEXT("TokenShop"), {7979.1,ShopFloor,2067.7}, {7979.0,ShopFloor,2068.35}},
		{TEXT("TokenBin"), {7977.4,ShopFloor,2075.9}, {7977.4,ShopFloor,2076.7}},
		{TEXT("TokenBay"), {7980.4,6.158,2082.7}, {7980.5,6.158,2083.5}},
		{TEXT("TokenPump"), {7991.7,4.5,2055.85}, {7991.7,4.5,2055.05}},
		{TEXT("TokenApron"), {7987.9,4.7,2063.2}, {7987.95,4.7,2062.45}}
	};
	// Pin shift papers to the original corkboard on the shop's front wall.
	inline const FMark BoardMark{TEXT("NoticeBoard"), {7980.66,ShopFloor,2067.54}, {7980.66,7.10,2066.27}};
	inline const FMark DinerPaper{TEXT("DinerEdition"), {7981.46,ShopFloor,2067.54}, {7981.46,7.02,2066.25}};
	inline const FRotator BoardPrintRotation(0,90,0);
	constexpr int32 RosterLength=13;
	inline const FMark PlateMarks[] = {
		{TEXT("Plate1"), {7993.45,4.7,2048.70}, {7993.45,5.38,2050.15}},
		{TEXT("Plate2"), {7986.05,4.7,2048.70}, {7986.05,5.38,2050.15}}
	};
	inline const FMark DispatchPhoneMark{TEXT("DispatchPhone"),{7981.66,ShopFloor,2071.28},{7981.69,6.48,2070.04}};
	inline const FMark TerminalMark{TEXT("Terminal"), {7981.91,ShopFloor,2071.48}, {7982.20,6.68,2070.16}};
	// A service call station bolted to the aisle side of the parts cabinets rings the shop till.
	inline const FMark BellSwitch{TEXT("BellSwitch"), {7976.70,6.158,2085.89}, {7976.70,7.33,2087.03}};
	inline const FMark FirstAid{TEXT("FirstAid"), {7977.55,6.158,2085.89}, {7977.55,7.49,2087.03}};
	inline const FMark Vent{TEXT("ShopVent"), {7985.23,4.74,2079.21}, {7984.01,5.49,2079.21}};
	inline const FMark JumpWatch{TEXT("JumpWatch"), {7988.55,5.3,2083.0}, {7985.6,6.4,2083.0}};
	inline const FVector2D VentPocket(7983.54,2079.21);
	inline const FMark Breaker{TEXT("ShopBreaker"), {7981.55,6.158,2080.32}, {7982.26,7.40,2080.20}};
	inline const FMark WatchPumps{TEXT("WatchPumps"), {7991.7,4.7,2063.65}, {7987.4,6.1,2063.65}};
	// stood at x 7980.28: at 7979.80 the clerk stood inside a walk box behind the counter and every Place put it out to 7980.27 (d320 runs, S47Walker 'out of a collider')
	inline const FMark SidearmMark{TEXT("Sidearm"), {7980.28,ShopFloor,2071.39}, {7979.81,6.46,2070.28}};
	inline const FMark DeskRadioMark{TEXT("DeskRadio"), {7981.15,ShopFloor,2071.55}, {7979.58,ShopFloor+1.02,2071.15}};
	inline const FMark CustomerMark{TEXT("CustomerTarget"), Marks[0].Stand, {7981.10,ShopFloor+1.40,2068.88}};
	inline const FVector2D Pavement(7987.4,2063.65), AtTill(7981.1,2068.88);
	inline const FVector2D DoorOutside(7984.8,2067.20), DoorInside(7982.35,2067.20);
	inline const FVector2D BayOutside(7985.2,2083), BayInside(7981.6,2083);
	inline const FVector2D ShelfVisit(7977.9,2069.75), ReserveVisit(7978.53,2072.0);
	enum class EVisitor { Away, Browsing, ToTill, Waiting, Leaving };
	enum class ELeap { Patrol, Warn, Air, Recover };
	enum class EPump { Off, Arriving, Parked, Filling, Paid, Leaving, Gone };
	inline const FMark WholesaleShelf{TEXT("FleetCase"), {7980.45,ShopFloor,2074.15}, {7979.85,ShopFloor+.24,2074.7}};
	inline const FMark DeliverySlip{TEXT("DeliverySlip"),{7963.52,5.3,2075.28},{7963.52,5.73,2074.33}};
	inline const FMark ReliefMark{TEXT("Relief"),{7985.15,5.3,2078.80},{7985.15,6.70,2079.87}};
	// After the last ticket closes the merchandise lane is empty and has a clear sightline from the clerk.
	inline const FMark SensorRack{TEXT("AlarmKit"),GoodsMark.Stand,GoodsMark.Aim};
	inline const FMark SensorFront{TEXT("FrontAlarmPad"),{7985.18,4.9,2065.75},{7984.83,5.03,2067.14}};
	inline const FMark SensorBay{TEXT("BayAlarmPad"),{7986.05,5.65,2081.76},{7985.20,5.77,2082.98}};
	enum class ESensorPlace { Off, Rack, Carried, Front, Bay };
	enum class EHand { Empty, StockPack, Carton, Trash, FleetCase, Sensor, SupplyCrate, GroceryCrate, IncidentSack, BraceSlat, PaperRoll, Mop, TrashBag, SectionCarton };
	inline FVector2D XZ(const FVector& V) { return { V.X,V.Z }; }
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
		void Remove();
		void Draw(AS47Walker* Walker,bool Moving);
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
	void MakeFigure(AS47Web* W, FFigure& Fig, int32 Role, bool Hunter, bool Crawler=false);
}

// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): where the sounds are and when they come (pure, held by SoundsSelfTest)
namespace S47MidnightYard
{
	// The front door's threshold: halfway between the marks either side of it, a door's width either way along it.
	inline const double DoorLineX=(DoorInside.X+DoorOutside.X)*.5, DoorHalfWidth=1.2;
	// +1 a step from outside the front door to inside it, -1 the other way, 0 anything else (along the wall, through another door).
	inline int32 DoorCrossing(const FVector2D& Before,const FVector2D& After)
	{
		if(FMath::Abs(Before.Y-DoorInside.Y)>DoorHalfWidth || FMath::Abs(After.Y-DoorInside.Y)>DoorHalfWidth) return 0;
		if(Before.X>DoorLineX && After.X<=DoorLineX) return 1;
		if(Before.X<=DoorLineX && After.X>DoorLineX) return -1;
		return 0;
	}
	// The driveway's air hose lies across the lane 2.2 m short of the parked car's middle; the fleet sedan's axles are 1.45 m either
	// side of its middle, so at the fleet car's 3.35 m/s the bell rings twice, 0.87 s apart, and both before it stops.
	constexpr double HoseBeforePark=2.2, AxleHalf=1.45;
	inline int32 AxlesOverHose(double CarMiddleZ,double ParkZ)
	{
		const double HoseZ=ParkZ-HoseBeforePark;
		return (CarMiddleZ+AxleHalf>=HoseZ ? 1 : 0)+(CarMiddleZ-AxleHalf>=HoseZ ? 1 : 0);
	}
	// The driver's patience at the pump (no new penalty: the shift's pump stage simply holds the next visit until the ticket): a tap
	// after HornTapAfter seconds with the clerk away from the car, a long blast at HornLongAfter, and again every HornRepeatEvery.
	// Returns 0 (nothing), 1 (the tap) or 2 (the long blast) for how long the driver has waited and how many times they have honked.
	constexpr double HornTapAfter=20., HornLongAfter=45., HornRepeatEvery=60., HornNear=4.5;
	inline int32 HornDue(double Waited,int32 Sounded)
	{
		if(Sounded<=0) return Waited>=HornTapAfter ? 1 : 0;
		return Waited>=HornLongAfter+HornRepeatEvery*(Sounded-1) ? 2 : 0;
	}
	// The hunter's stride between footfalls (metres), heavier and slower than a person's.
	constexpr double HunterStride=.82;
	inline constexpr const TCHAR* CarLoopKey=TEXT("midnight:fleet-car");
	inline constexpr const TCHAR* CarDriveKey=TEXT("midnight:fleet-car-drive"); // PLAY-1208: the recorded drive away, on the panner that follows the car, faded out when it is gone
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
	void StepDouble(double Dt);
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

	void InstallYardBin();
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
	void AddRedEyes(FFigure& Fig,float Power);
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
	void StandCopyWatcher();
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
	void SetBinOccurrence(int32 Night,int32 Ticket);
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
	FString ActAtBin(int32 Action);
	static constexpr double RattleLidMost=10.; // BINPILE (review 8 Dec): the knocking lid shows nothing inside before it is lifted
	void StepBin(double Dt);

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
	void FileSlipAtBoard();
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
	void StepExtraClerk(double Dt);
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
	void CarryBag(double Dt);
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
	void OpenBag();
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
	void BindGlimpse();
	// S3 Odd (S47MidnightOdd, s47.caliche.OddVisitors): the odd visitors; bound at clock-in.
	FS47MidnightOdd Odd;
	FS47MidnightStaffRoom StaffRoom; // STAFF ROOM (S47MidnightStaffRoom.h, s47.caliche.StaffRoom): the staff room in the parts room
	void BindOdd();
	// BINPILE (review 8 Dec): a copy watcher standing where the leaned stack's walk block now is steps to a free lurk spot (FreeLurkSpot
	// sees the block, so it is never chosen again), as ClearOfCars moves a figure out of a parked car's block.
	void ClearLurkersFromPile();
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
	void StepTraffic(double Dt);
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
	void InstallUvClues();
	void StepUvClues();
	void InstallDeskRadio();
	bool CycleRadio();
	void StepDeskRadio(double Dt, bool bTalking);
	void StepPatronUvAndTells(double Dt);
	int32 UvClueInView() const;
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
	void PlaceMop();
	S47MidnightDressing::FSwap MopSwap{S47MidnightDressing::EPart::Janitor};
	TWeakObjectPtr<UStaticMeshComponent> MopModel;
	TWeakObjectPtr<UMaterialInstanceDynamic> MopModelTint;
	// PLAY-1208 (s47.caliche.MopWater): the strands (MopParts from the third on) go dark with dirty water
	TWeakObjectPtr<UMaterialInstanceDynamic> MopDirt;
	bool bMopTinted=false;
	void TintMop(bool bDirty);
	bool UseMopRack();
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
	void DropBrokenStock(bool bAlien);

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
	bool CanReachBox(UStaticMeshComponent* Box,const FMark& Home) const;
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
	bool SetBoxDown();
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
	bool BetterAimedInteractionBeatsWaste(const FVector& WasteTargetUE) const;
	using EWasteUse = S47MidnightYard::EWasteUse;
	EWasteUse WasteUse(bool bHandsFree) const;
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
	bool UseWaste(EWasteUse Action);
	void StepBagToss(double Dt);
	FString DropLabel() const
	{
		if(Hand==EHand::TrashBag) return TEXT("Set the trash bag down");
		return HeldBox() ? TEXT("Set the box down") : TEXT("");
	}
	void CarryWasteSack();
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
	FVector Aim(const FMark& P) const;
	void Say(const FString& S) const
	{
		if(M->UI) M->UI->Toast(S,3.5);
	}
	bool Faces(const FMark& P) const;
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
	int32 DrawGoods(const TCHAR* Product,bool bCooler,const S47CalicheLift::FShelfFit& Fit,bool bHalf,int32 Capacity,uint32 Seed,const TArray<USceneComponent*>& Old);
	UStaticMeshComponent* StockPackage(int32 Row,const FVector& Bottom)
	{
		return Package(S47Products::Backstock[Row],Bottom);
	}
	void UpdateStockDisplay();
	void InstallStockDisplay();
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
	int32 ShelfInReach() const;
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
	void ShelvePack(int32 Row);
	// ---- s47.caliche.WholeShop: stocked sections (S47MidnightRetail.h, FS47MidnightShelves) ----
	static const TCHAR* SectionLabel(int32 Section) { return FS47MidnightShelves::Sections[FMath::Clamp(Section,0,FS47MidnightShelves::SectionCount-1)].Label; }
	static FString FacingName(int32 Facing) { return S47Products::Get(FS47MidnightShelves::Facings[Facing].Product).Name; }
	bool SectionCartonAtHome(int32 Section) const
	{
		const auto& Box=SectionCartons[Section];
		return Box.IsValid() && !(Hand==EHand::SectionCarton && HeldSection==Section) && !LooseBoxes.Contains(Box);
	}
	void InstallSections();
	FString SectionTagText(int32 F) const
	{
		const auto& Facing=FS47MidnightShelves::Facings[F];
		const int32 Units=Shelves.Shelf(F), Cents=S47Products::Get(Facing.Product).Cents;
		const TCHAR* Mark=Units==0 ? TEXT("OUT  ") : Shelves.Low(F) ? TEXT("LOW  ") : TEXT("");
		return FString::Printf(TEXT("%s\n$%d.%02d   %s%d / %d"),*FacingName(F).ToUpper(),Cents/100,Cents%100,Mark,Units,Facing.Capacity);
	}
	void UpdateSectionDisplay();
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
	int32 SectionCartonInReach(double* Aimed=nullptr) const;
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
	FString SectionPrompt() const;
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
	bool UseSection();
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
	void FitTillLane();
	void InstallCardReader();
	void PlaceSidearm();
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
	void PutUpWheel(int32 Seed,int32 Night,int32 Wallet,int32 SavedPins);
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
	void MoveWheel(double Dt);
	void PostNotice();
	bool AimHitsFigure(const FFigure& Figure, double* Depth=nullptr, double Reach=3000.) const;
	void SetPartsCabinets(bool Install);
	// MODELS5 (s47.look.GasModels.Lockers, live): nine modelled lockers in blue (Locker3A, 3B, 3A, lockers.json workshop_bank) with their
	// backs on the north wall (2087.78), 0.45 m deep where the cube bank is 0.76; padlocks on four; the first-aid box and the bell panel
	// drawn again 0.31 m further in on their new front (their prompts keep their marks). The cube bank is the swap's old side; without
	// the meshes nothing is made.
	void SetPartsLockers(double X,double Z,double Floor);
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
	FVector2D ClearOfCars(FVector2D P,double Margin=.35) const;
	FVector2D ClearOfBlocks(FVector2D P) const
	{
		return (M && M->Web) ? ClearPointOfBlocks(P,Blocks()) : P;
	}
	static const TArray<FVector2D>& HuntSeeds();
	TArray<FVector2D> Path(const FVector2D& From,const FVector2D& To,double Clearance=.14) const
	{
		return FS47ThreatNavigation::FindPath(From,To,HuntSeeds(),Blocks(),Clearance,
			[](const FVector2D&,const FVector2D&){return true;});
	}
	bool Move(FFigure& Fig,TArray<FVector2D>& Route,double Speed,double Dt) const;
	void Front(bool bOpen)
	{
		if(AS47Props::IsDoorOpen(TEXT("gasDoor"))!=bOpen) AS47Props::UseDoor(TEXT("gasDoor"));
		if(bOpen && Bar.IsValid()) Bar->SetVisibility(false);
	}
	void InstallVent();
	void SetVent(bool Enter);
	bool AtFirstAid() const
	{
		if(!AidCabinet.IsValid() || !Faces(FirstAid)) return false;
		const FVector ToTin=S47Three::ToUE(FirstAid.Aim)-M->Player->EyeUE();
		return FVector::DotProduct(ToTin.GetSafeNormal(),M->Player->ForwardUE())>.97;
	}
	void Strike(int32 Damage, const TCHAR* Contact);
	void StepRecovery(double Dt);
	bool InspectGrille(double Dt);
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
	void UseSensor(const FMark& Site);
	void StepTripAlarm(double Dt);
	void StepLeaper(double Dt);
	void SetCircuit(bool bPowered,bool bLive=true);
	void CallShop();

	bool HoldUnderGaze(double Dt, double Floor);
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
	void CarSoundStart();
	void CarSoundLeave()
	{
		if(!M->Audio || !CarPan.IsValid()) return;
		M->Audio->Stop(CarLoopKey,.35f);
		if(RealCarSounds()) { M->Audio->LoopSfx(CarDriveKey,TEXT("engineDrive"),FS47Sound{.Gain=.5f,.DestNode=CarPan}); return; } // PLAY-1208: the recorded drive away
		const FString Out=M->Audio->Recorded(TEXT("v8out"));
		if(!Out.IsEmpty()) M->Audio->Sfx(Out,FS47Sound{.Gain=.85f,.DestNode=CarPan});
	}
	static bool RealCarSounds();
	void CarSoundStop()
	{
		if(M && M->Audio) { M->Audio->Stop(CarLoopKey,.2f); M->Audio->Stop(CarDriveKey,.2f); }
		CarPan.Reset();
	}
	// the driver waiting at the pump with the clerk away from the car: a tap, then a long blast, again while it lasts
	void StepHorn(double Dt);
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
	void HunterFootfall(double Moved);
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
	void HideKnockSound(int32 Door,int32 Knock) const;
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
	void PutPacketOnCounter();
	void ShowTag();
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
	void HoseVisible(bool Show);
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
	void DrawAisleCan();
	bool AisleReached(const FVector2D& Goal,double Dt);
	void AdvanceAisleVisitor(double Dt);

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
	bool RestlessExcused() const;
	void StepRestless(double Dt)
	{
		// With the switch at 0 nothing starts (Step treats it as a hunt: a customer already away walks back to the till).
		if(!FS47MidnightRestless::On()) { Restless.Step(RestlessFloor,Dt,Visitor==EVisitor::Waiting,false); return; }
		Restless.Step(RestlessFloor,Dt,Visitor==EVisitor::Waiting,RestlessCalm(),RestlessExcused());
	}

	void StartSupplyTruck();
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
	bool PrepareGroceryBoxes(const std::array<int,3>& Left,int Size,int Parked=0,bool AtShutter=false);
	int32 GroceryInReach() const;
	int ReceivingNow(int Row) const
	{
		return FMath::Min(CaseLeft[Row],FS47MidnightRetail::BinCapacity-Retail.Backstock(Row));
	}
	void ReceiveGroceryCase(int Row);
	bool UseGroceries();

	void AdvanceShiftEvents(double Dt);
	void RemovePlate()
	{
		if (PlateType.IsValid()) PlateType->DestroyComponent();
		if (PlatePanel.IsValid()) PlatePanel->DestroyComponent();
	}
	void MountPlate();
	void DrivePump(double Dt);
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
	FString BracePrompt() const;
	bool UseBrace();
	void StepBrace(double Dt);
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

	void ApplyClerkCondition(int32 Local);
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
	void StepSharedRescue(double Dt);
	bool SeesClerk(int32 Which,const FVector& From) const;
	bool Shut(int32 Which) const
	{
		return Which==0?!AS47Props::IsDoorOpen(TEXT("gasDoor")):!S47GasBayDoor::IsOpen();
	}
	bool CheckDoors(double Dt);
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
	int32 OpenTheWay(const FVector2D& Goal);
	// Once a session: can the hunter reach each door's stands with every back door open (the walk blocks of town.json and the shell)?
	void LogHideReach();
	bool StepHideRooms(double Dt);
	// ONE-STATION-20261208 (FS47MidnightStation::Dress): exactly what Dress built, taken down; the rest of TearDown is the night's
	void UndressOnly();
	void TearDown();
};
