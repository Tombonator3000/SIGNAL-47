#include "S47MidnightBackrooms.h"
#include "S47CountyMap.h"
#include "S47MidnightWatch.h"
#include "S47Flora.h"
#include "S47WorldLife.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "S47Props.h"
#include "S47CalicheLift.h"
#include "S47ThreatNavigation.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
#include "S47UI.h"

namespace
{
	constexpr double ShopFloor=5.446, Bay=6.158;
	constexpr double Join=7972.975, Rear=7965.60, South=2065.975, North=2088.025, Divide=2077.975, StockSouth=2072.20;
	// Shared by the physical rack, stock anchors and the front label.
	constexpr double RackZ=2072.71, StockDeck=1.015, LowerDeck=.15, DeckHalfThickness=.027;
	constexpr double RackRowX(int32 Row) { return 7967.67+1.32*Row; }
	constexpr double AutoRackEnd=2074.90;
	constexpr double ShopRoof=9.073, ShopCoping=9.393, BayRoof=10.503, BayCoping=10.823;
	const TCHAR* Tag=TEXT("midnight:backrooms");
	const TCHAR* Road=TEXT("road");
	struct FDoor
	{
		double X,Z,Width,Floor;
		int32 Hinge, Swing;
		const TCHAR* Name;
		bool AlongX=false;
	};
	const FDoor Doors[]={
		{7970.61,2067.72,.96,ShopFloor,1,-1,TEXT("washroom door")},
		{7970.61,2070.57,.96,ShopFloor,1,-1,TEXT("washroom door")},
		{7973.01,2075.81,1.35,ShopFloor,-1,-1,TEXT("stockroom door")},
		{7973.01,2067.48,1.00,ShopFloor,-1,-1,TEXT("restroom hall door")},
		{Rear+.07,2076.00,1.50,ShopFloor,1,-1,TEXT("receiving door")},
		{7973.01,2084.48,1.25,Bay,-1,-1,TEXT("parts room door")},
		{7966.63,StockSouth,.86,ShopFloor,-1,1,TEXT("janitor door"),true}};
	static_assert(UE_ARRAY_COUNT(Doors)==FS47MidnightBackrooms::DoorCount);
	FVector Room(int32 I,double X,double Y,double Z)
	{
		return {Doors[I].X-(X-2.27),ShopFloor+Y,Doors[I].Z-(Z-5.70)};
	}
	FVector DoorAt(int32 I,double Side,double Up)
	{
		const auto& D=Doors[I]; return {D.X+(D.AlongX?Side:0.),D.Floor+Up,D.Z+(D.AlongX?0.:Side)};
	}
	UMaterialInterface* Finish(const TCHAR* Name)
	{
		const FString Path=FString::Printf(TEXT("/Game/Free/Town/gas_station/Materials/M_%s.M_%s"),Name,Name);
		return LoadObject<UMaterialInterface>(nullptr,*Path);
	}
	void Traceable(UStaticMeshComponent* C)
	{
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
		C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	struct FLightSwitch
	{
		const TCHAR* Name;
		FVector At, Inward;
		double Floor;
	};
	const FLightSwitch LightSwitches[]={
		{TEXT("LightShop"),{7981.70,ShopFloor+1.24,2066.235},{0,0,1},ShopFloor},
		{TEXT("LightWorkshop"),{7982.375,Bay+1.19,2079.28},{-1,0,0},Bay},
		{TEXT("LightHall"),{7972.86,ShopFloor+1.19,2068.15},{-1,0,0},ShopFloor},
		{TEXT("LightStock"),{7972.86,ShopFloor+1.19,2076.65},{-1,0,0},ShopFloor},
		{TEXT("LightParts"),{7972.86,Bay+1.19,2085.28},{-1,0,0},Bay},
		{TEXT("LightJanitor"),{7967.24,ShopFloor+1.19,2072.12},{0,0,-1},ShopFloor},
		{TEXT("LightWC1"),Room(0,2.329,1.20,6.32),{-1,0,0},ShopFloor},
		{TEXT("LightWC2"),Room(1,2.329,1.20,6.32),{-1,0,0},ShopFloor}
	};
	FString LeafId(int32 I) {return FString::Printf(TEXT("%s:door%d"),Tag,I+1);}
	// EASY-USE (8 Dec, Tom after d319: "problems opening and closing doors", "problems picking up and putting down boxes")
	TAutoConsoleVariable<int32> CVarCalicheEasyUse(TEXT("s47.caliche.EasyUse"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 doors and boxes are forgiving: a back door answers from further off and at a wider angle (the leaf and ")
		TEXT("handle where they are, both jambs), refuses by hand only for a body where its leaf ends up and says so, prompts pass the hidden ")
		TEXT("old parts the model lift stands in for (not the door cubes), a set-down carton lifted by the goods lift can be picked up again, and a ")
		TEXT("box always goes down at the clerk's feet when no floor ahead is clear. 0: d319 exactly."));
}
bool FS47MidnightBackrooms::EasyUse() { return CVarCalicheEasyUse.GetValueOnGameThread()!=0; }
FName FS47MidnightBackrooms::DoorPartTag() { static const FName Name(TEXT("S47BackDoorPart")); return Name; }

template<class T> T* FS47MidnightBackrooms::Part()
{
	auto* Web=M->Web.Get();
	auto* C=NewObject<T>(Web);
	Web->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(BackRoot.IsValid()?BackRoot.Get():Web->GetRootComponent());
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}
UStaticMeshComponent* FS47MidnightBackrooms::Box(FVector At,FVector Size,const TCHAR* Material,bool Solid)
{
	auto* C=Part<UStaticMeshComponent>();
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
	C->SetMaterial(0,Finish(Material));
	C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));
	C->SetWorldLocation(S47Three::ToUE(At));
	if(Solid) Traceable(C); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DressSurface(C,At,Size,Material); // BACKROOMS-3A: tiled at the station's span while .Backroom shows
	return C;
}
void FS47MidnightBackrooms::Block(double X0,double X1,double Z0,double Z1,const FString& Id)
{
	M->Web->CollidersMutable(WalkArea).Add(ToWorldRect(X0,X1,Z0,Z1,Id));
}
void FS47MidnightBackrooms::Wall(double X0,double X1,double Z0,double Z1,double Bottom,double Top)
{
	Box({(X0+X1)*.5,(Bottom+Top)*.5,(Z0+Z1)*.5},{X1-X0,Top-Bottom,Z1-Z0},TEXT("InBlock"),true);
	Block(X0,X1,Z0,Z1,Tag);
}
void FS47MidnightBackrooms::Floor(double X0,double X1,double Z0,double Z1,double Y0,double Y1,bool AlongX)
{
	const double Run=AlongX?X1-X0:Z1-Z0;
	const double Angle=FMath::Atan2(Y1-Y0,Run), Thick=.80;
	const double CentreShift=.5*Thick*FMath::Sin(Angle);
	const double Length=FMath::Sqrt(Run*Run+FMath::Square(Y1-Y0));
	auto* C=Box({(X0+X1)*.5+(AlongX?CentreShift:0.),(Y0+Y1)*.5-Thick*.5*FMath::Cos(Angle),(Z0+Z1)*.5+(AlongX?0.:CentreShift)},
		{AlongX?Length:X1-X0,Thick,AlongX?Z1-Z0:Length},TEXT("ConcreteClean"),true);
	C->SetWorldRotation(FQuat(AlongX?-FVector::RightVector:FVector::ForwardVector,Angle));
	// Walkable erodes each individual zone by the capsule radius. Overlap adjacent
	// floor zones so the physical seams remain traversable in both directions.
	constexpr double Seam=.30;
	M->Web->ZonesMutable(WalkArea).Add(ToWorldRect(X0-Seam,X1+Seam,Z0-Seam,Z1+Seam,Tag));
	const FS47Rect WR=ToWorldRect(X0,X1,Z0,Z1,Tag);
	const double FrameY=Frame.GetLocation().Z/100.;
	AS47Props::AddFloor(WR.MinX,WR.MaxX,WR.MinZ,WR.MaxZ,Y0+FrameY,Y1+FrameY,AlongX?TEXT("x"):TEXT("z"),true,Tag);
}
UTextRenderComponent* FS47MidnightBackrooms::Sign(const TCHAR* Words,FVector At,double Yaw,float Cm)
{
	auto* T=Part<UTextRenderComponent>();
	T->SetText(FText::FromString(Words)); T->SetWorldSize(Cm);
	T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetTextRenderColor(FColor(205,194,156));
	T->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(0,Yaw,0));
	return T;
}
UPointLightComponent* FS47MidnightBackrooms::Light(double X,double Z,double H,double Radius,float Lumens)
{
	auto* L=Part<UPointLightComponent>();
	L->SetWorldLocation(S47Three::ToUE(X,H-.24,Z)); L->SetAttenuationRadius(Radius*100.);
	L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(Lumens);
	L->SetLightColor(FLinearColor(.95,1.,.86)); L->SetCastShadows(true);
	return L;
}
void FS47MidnightBackrooms::AddSwitch(ERoom Room,FVector At,FVector Facing)
{
	const bool AlongX=Facing.X!=0.;
	auto& C=Circuits[Room];
	C.Switch=Box(At,AlongX ? FVector(.026,.135,.085) : FVector(.085,.135,.026),TEXT("PaintCream"),true);
	C.Toggle=Box(At+Facing*.019,{.026,.049,.026},TEXT("Black"));
	C.Toggle->SetWorldRotation(S47Three::DirToUE(Facing).Rotation());
}
int32 FS47MidnightBackrooms::FacingSwitch(const FVector& Eye,const FVector& Forward) const
{
	if(!M.IsValid() || !M->Player) return INDEX_NONE;
	for(int32 I=0;I<RoomCount;++I)
	{
		auto* Plate=Circuits[I].Switch.Get();
		if(!Plate) continue;
		const FVector Delta=Plate->GetComponentLocation()-Eye;
		if(Delta.SizeSquared()>FMath::Square(175.) || Delta.GetSafeNormal().Dot(Forward)<.99) continue;
		FHitResult Hit;
		if(FS47MidnightStation::VisibleSurface(M.Get(),Eye,Eye+Forward*175.,Hit,true) && Hit.GetComponent()==Plate) return I;
	}
	return INDEX_NONE;
}
FString FS47MidnightBackrooms::LightPrompt() const
{
	return M.IsValid() && M->Player ? LightPrompt(M->Player->EyeUE(),M->Player->ForwardUE()) : FString();
}
FString FS47MidnightBackrooms::LightPrompt(const FVector& Eye,const FVector& Forward) const
{
	const int32 I=FacingSwitch(Eye,Forward);
	if(I==INDEX_NONE) return {};
	return Circuits[I].On ? TEXT("Switch room lights off") : TEXT("Switch room lights on");
}
bool FS47MidnightBackrooms::UseLightSwitch()
{
	return M.IsValid() && M->Player && UseLightSwitch(M->Player->EyeUE(),M->Player->ForwardUE());
}
bool FS47MidnightBackrooms::UseLightSwitch(const FVector& Eye,const FVector& Forward)
{
	const int32 I=FacingSwitch(Eye,Forward);
	if(I==INDEX_NONE) return false;
	auto& C=Circuits[I];
	C.On=!C.On;
	ApplyLights();
	if(M->Audio) M->Audio->Play(TEXT("switch"),.38f,C.Switch->GetComponentLocation());
	return true;
}
void FS47MidnightBackrooms::AddTube(ERoom Room,FVector At,double Reach,float Lumens)
{
	auto* Housing=Box(At,{.22,.09,1.22},TEXT("Galv"));
	auto* Lens=Box(At-FVector(0,.052,0),{.16,.034,1.16},TEXT("InTube"));
	Circuits[Room].Lenses.Add(Lens);
	auto* Lamp=Light(At.X,At.Z,At.Y,Reach,Lumens);
	Circuits[Room].Lamps.Add(Lamp);
	DressTube(Room,At,Reach,Housing,Lens,Lamp);
}
void FS47MidnightBackrooms::OriginalTubes()
{
	// Stock tube glass shares one emissive mesh across the shop and the bay.
	// Keep the original housings, and illuminate these matched lenses only when the circuits differ.
	auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	auto Strip=[&](double X,double Z,bool AlongX,bool OneDead=false)
	{
		for(double Side:{-.035,.035})
		{
			if(OneDead && Side>0.) continue;
			auto* Lens=Box({X+(AlongX?0.:Side),8.475,Z+(AlongX?Side:0.)},{.033,1.14,.033},TEXT("InTube"));
			Lens->SetStaticMesh(Cylinder);
			Lens->SetWorldRotation(FRotator(90,AlongX?0:90,0));
			Lens->SetCastShadow(false);
			Circuits[Shop].Lenses.Add(Lens);
		}
	};
	for(double Z:{2067.62,2069.80,2071.90,2074.00})
		for(double X:{7975.85,7977.11}) Strip(X,Z,true,X==7975.85 && Z==2067.62);
	Strip(7974.70,2069.70,false); Strip(7976.40,2076.10,true);
	Strip(7980.55,2072.10,false); Strip(7980.55,2074.60,false); Strip(7981.00,2068.20,true);
	for(const FVector At:{FVector(7977.40,9.484,2079.90),FVector(7979.60,9.484,2085.60)})
	{
		auto* Lens=Box(At,{.161,.034,1.202},TEXT("InTube"));
		Lens->SetCastShadow(false);
		Circuits[Workshop].Lenses.Add(Lens);
	}
	// Workshop bounce is provided by Dress3A's Dress.NewLight fills/bounces (no duplicate unshadowed OriginalTubes point lights).
}
// MODELS5: a janitor_kit mesh by its pivot (three metres) and Unreal yaw (janitor_kit.json: yaw 0 front to +z, -90 to +x), never by its
// bounds; no collision; a part of the room (destroyed with it). Null when the mesh is not imported.
UStaticMeshComponent* FS47MidnightBackrooms::JanitorModel(const TCHAR* Mesh,const FVector& Three,double Yaw)
{
	UStaticMesh* Found=S47MidnightDressing::Mesh(*FString::Printf(TEXT("/Game/CalicheService/Lift/JanitorKit/SM_CalicheLift_JK_%s"),Mesh));
	if(!Found) return nullptr;
	auto* C=Part<UStaticMeshComponent>();
	C->SetStaticMesh(Found);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetWorldLocationAndRotation(S47Three::ToUE(Three),FRotator(0,Yaw,0));
	return C;
}
void FS47MidnightBackrooms::DressJanitor()
{
	constexpr double X=7966.10, Z=2069.43;
	// MODELS5 (s47.look.GasModels.Janitor): three groups, the sink, the shelf and the tool rack, each with its cubes as the old side
	JanitorSwap.Begin(M->Web.Get(),*WalkArea);
	JanShelf319.Reset(); JanShelf3A.Reset(); JanShelf3ACollision.Reset(); JanShelfRect.Reset(); bJanShelfNew=false; JanApplied=-1;
	const int32 SinkFrom=Parts.Num();
	auto At=[&](double Side,double Up,double Along,FVector Size,const TCHAR* Material)
	{
		return Box({X+Side,ShopFloor+Up,Z+Along},Size,Material);
	};
	// Deep utility sink with an open basin, wall-fed tap and exposed waste pipe.
	At(0,.63,0,{.57,.075,.78},TEXT("Galv"));
	for(double Side:{-.26,.26}) At(Side,.78,0,{.06,.24,.78},TEXT("PaintCream"));
	for(double End:{-.36,.36}) At(0,.78,End,{.52,.24,.06},TEXT("PaintCream"));
	At(-.28,1.00,0,{.04,.24,.78},TEXT("PaintCream"));
	At(-.20,1.012,0,{.04,.26,.043},TEXT("Chrome"));
	At(-.12,1.13,0,{.20,.042,.045},TEXT("Chrome"));
	At(-.03,1.105,0,{.045,.069,.045},TEXT("Chrome"));
	At(0,.33,0,{.07,.53,.07},TEXT("SteelDark"));
	for(double Side:{-.23,.23})
		for(double End:{-.315,.315}) At(Side,.31,End,{.038,.62,.038},TEXT("Galv"));
	Block(X-.29,X+.29,Z-.39,Z+.39,Tag); // (the floor sink's footprint, janitor_kit.json 7965.76..7966.38 x 2069.05..2069.81, is the same block)
	{
		// the floor sink against the west wall (its UCX is not used: the closet's block above stands for it, as for the cubes)
		const int32 G=JanitorSwap.Group();
		if(auto* Sink=JanitorModel(TEXT("MopSink"),{7965.76,ShopFloor,2069.43},-90.))
		{
			JanitorSwap.New(G,Sink);
			for(int32 I=SinkFrom;I<Parts.Num();++I) if(Parts[I].IsValid() && Parts[I].Get()!=Sink) JanitorSwap.Old(G,Parts[I].Get());
		}
	}
	const int32 ShelvesFrom=Parts.Num(); // BACKROOMS-3A: the two planks, the bottles and the bags give way to real shelving
	for(double H:{1.44,1.81}) At(-.13,H,.69,{.39,.038,.98},TEXT("Galv"));
	for(int32 I=0;I<4;++I)
	{
		auto* Material=(I%2==0)?TEXT("PackGreen"):TEXT("PaintCream");
		At(-.10,1.57,.34+I*.23,{.135,.22,.14},Material);
		At(-.10,1.699,.34+I*.23,{.079,.040,.074},TEXT("Plastic"));
	}
	At(-.03,1.91,.47,{.24,.16,.28},TEXT("BagBrown"));
	At(-.03,1.91,.89,{.24,.16,.32},TEXT("BagBrown"));
	{
		const int32 G=Dress.Group();
		const int32 ShelvesTo=Parts.Num();
		int32 Made=0;
		const bool b3A=PlaceItems(TEXT("jan-"),G,Made)!=nullptr;
		if(b3A) for(int32 I=ShelvesFrom;I<ShelvesTo;++I) if(auto* Old=Parts[I].Get()) Dress.Old(G,Old,false);
		// MODELS5: the modelled supply shelf over the sink with its twelve bottles and boxes (janitor_kit.json placements), in place of
		// both the planks above and 3A's shelving: StepJanitor hides those while it shows
		for(int32 I=ShelvesFrom;I<ShelvesTo;++I) if(auto* C=Cast<UStaticMeshComponent>(Parts[I].Get())) JanShelf319.Add(C);
		if(b3A) for(int32 I=ShelvesTo;I<Parts.Num();++I) if(auto* C=Cast<UStaticMeshComponent>(Parts[I].Get()))
		{
			JanShelf3A.Add(C);
			JanShelf3ACollision.Add(uint8(C->GetCollisionEnabled()));
		}
		if(b3A) JanShelfRect=FString::Printf(TEXT("%s:3a:jan-shelving"),Tag);
		const int32 J=JanitorSwap.Group();
		if(auto* Shelf=JanitorModel(TEXT("SupplyShelf"),{7965.76,ShopFloor+1.459,2070.12},-90.))
		{
			JanitorSwap.New(J,Shelf);
			bJanShelfNew=true;
			// (pivot on the shelf's top, yaw -90 minus each item's own turn; hylle 1 at +1.459, hylle 2 at +1.829)
			struct FOnShelf { const TCHAR* Mesh; double X, Up, Z, Yaw; };
			const FOnShelf OnShelf[]={
				{TEXT("BleachJug"),7965.89,1.459,2070.505,-98},{TEXT("AmmoniaJug"),7965.88,1.459,2070.335,-84},{TEXT("PineCleaner"),7965.865,1.459,2070.205,-94},
				{TEXT("SprayBottle"),7965.895,1.459,2070.10,-114},{TEXT("CleanserCan"),7965.91,1.459,2069.995,-60},{TEXT("CleanserCan"),7965.845,1.459,2069.93,-155},
				{TEXT("WaxCan"),7965.89,1.459,2069.765,-86},{TEXT("TowelCarton"),7965.91,1.829,2070.41,-93},{TEXT("PowderBox"),7965.845,1.829,2070.15,-85},
				{TEXT("PowderBox"),7965.93,1.829,2070.115,-102},{TEXT("PadBox"),7965.87,1.829,2069.94,-96},{TEXT("PadBox"),7965.88,1.829,2069.79,-76}};
			for(const FOnShelf& It:OnShelf) if(auto* C=JanitorModel(It.Mesh,{It.X,ShopFloor+It.Up,It.Z},It.Yaw)) JanitorSwap.New(J,C);
		}
	}
	const int32 RackFrom=Parts.Num();
	Box({7967.28,ShopFloor+1.18,2066.236},{.56,.14,.08},TEXT("WoodTop"));
	Box({7967.28,ShopFloor+1.18,2066.301},{.057,.034,.083},TEXT("Galv"));
	{
		// the tool rack on the south wall with its three clips (the mop's home is the middle one: FS47MidnightStation's IncidentMop,
		// Night Shift's mop itself), the push broom stored beside it (0.2 m further east than the json's right clip, so its head, up
		// against the wall, clears the mop's handle) and the wet-floor sign by the south wall, clear of the closet's walk (x 7966.63)
		const int32 G=JanitorSwap.Group();
		if(auto* Rack=JanitorModel(TEXT("ToolRack"),{7967.28,ShopFloor+1.18,2066.145},0.))
		{
			JanitorSwap.New(G,Rack);
			for(int32 I=RackFrom;I<Parts.Num();++I) if(Parts[I].IsValid() && Parts[I].Get()!=Rack) JanitorSwap.Old(G,Parts[I].Get());
			if(auto* Broom=JanitorModel(TEXT("PushBroomStored"),{7967.66,ShopFloor,2066.145},0.)) JanitorSwap.New(G,Broom);
			if(auto* Wet=JanitorModel(TEXT("WetFloorSign"),{7967.95,ShopFloor,2066.75},25.)) JanitorSwap.New(G,Wet);
		}
		// MODELS5 review: the string mop on the rack's middle clip in every mode (the closet is a look part everywhere), outside the
		// swap: StepJanitor shows it while the rack's modelled side shows and no carryable mop (Night Shift's, SetRackMopTaken) hangs there
		RackMop=S47MidnightDressing::MakeRackMop(M->Web.Get(),ShopFloor);
		if(RackMop.IsValid()) Parts.Add(RackMop.Get());
	}
	JanitorSwap.Step();
	Sign(TEXT("JANITOR"),{7966.63,ShopFloor+2.27,StockSouth+.097},90,8.f);
}
void FS47MidnightBackrooms::DressParts()
{
	const int32 PartsFrom=Parts.Num(); // BACKROOMS-3A: all of this (the wall shelf and the CORE RETURNS island) gives way to the east half's shelving
	const FString ShelfId=FString(Tag)+TEXT(":old:parts-wallshelf"), IslandId=FString(Tag)+TEXT(":old:parts-island");
	constexpr double MinX=7966.36, MaxX=7970.90, Z=2087.42, HalfDepth=.35;
	const double Centre=(MinX+MaxX)*.5;
	for(double X:{MinX,(MinX+MaxX)*.5,MaxX})
		for(double Side:{-HalfDepth,HalfDepth})
			Box({X,Bay+1.035,Z+Side},{.045,2.07,.045},TEXT("SteelDark"),true);
	for(double H:{.17,.75,1.30,1.88})
		Box({Centre,Bay+H,Z},{MaxX-MinX,.045,2.*HalfDepth},TEXT("Galv"),true);
	Block(MinX-.03,MaxX+.03,Z-HalfDepth-.025,North,ShelfId);
	const TCHAR* Labels[]={TEXT("OIL FILTERS"),TEXT("V-BELTS"),TEXT("SPARK PLUGS"),TEXT("FUSES")};
	for(int32 I=0;I<4;++I)
	{
		const double X=MinX+.62+I*1.10, Front=Z-.29;
		Sign(Labels[I],{X,Bay+1.25,Front-.067},-90,5.4f);
		for(int32 J=0;J<3;++J)
		{
			const double Shift=(J-1)*.27;
			const TCHAR* Paint=I==0 ? TEXT("PackRed") : I==1 ? TEXT("BagBrown") : I==2 ? TEXT("PackGreen") : TEXT("PaintCream");
			Box({X+Shift,Bay+1.44,Z},{.22,.23,.45},Paint);
			Box({X+Shift,Bay+1.43,Z-.228},{.13,.067,.012},TEXT("Paper"));
		}
		Box({X,Bay+.895,Z},{.70,.25,.51},TEXT("BagBrown"));
		Box({X,Bay+.895,Z-.261},{.14,.084,.013},TEXT("Paper"));
	}
	constexpr double IslandX=7969.50, IslandZ=2082.94;
	Box({IslandX,Bay+1.04,IslandZ},{.64,2.08,1.84},TEXT("SteelDark"),true);
	Block(IslandX-.32,IslandX+.32,IslandZ-.92,IslandZ+.92,IslandId);
	for(double H:{.27,.87,1.47})
	{
		Box({IslandX-.34,Bay+H,IslandZ},{.055,.42,1.70},TEXT("PaintBlueLift"));
		Box({IslandX-.38,Bay+H+.07,IslandZ},{.018,.025,.15},TEXT("Chrome"));
	}
	Sign(TEXT("CORE RETURNS"),{IslandX-.336,Bay+1.89,IslandZ},180,7.f);
	{
		const int32 Old=Parts.Num(), G=Dress.Group();
		int32 Made=0;
		// the shared items carry the swap (their first, the north shelving, is the key); the d319 layout's own items follow
		int32 Own=0;
		if(DressPartsShared(G,Made))
		{
			PlaceItems(TEXT("parts-"),G,Own);
			Made+=Own;
			for(int32 I=PartsFrom;I<Old;++I) if(auto* C=Parts[I].Get()) Dress.Old(G,C,false); // (gone from sight's and shots' way too: the shelving stands elsewhere)
			Dress.OldRect(G,ShelfId); Dress.OldRect(G,IslandId);
			// the returns keep their label, now on the stocked shelf's end by door 6
			Sign(TEXT("CORE RETURNS"),{7972.44,Bay+2.40,2081.52},180,7.f); // (on the fitted stocked shelf's face, x 7972.47)
			if(auto* Label=Parts.Last().Get()) Dress.New(G,Label);
		}
	}
}
UStaticMeshComponent* FS47MidnightBackrooms::DressPartsShared(int32 Group,int32& Made)
{
	// BACKROOMS-3A: the parts room's dressing both layouts keep (S47MidnightDressing pshared-: the shelving on the staff room's two rack
	// footprints, its goods, the south wall's extinguisher, the joists and the conduit), as new parts of Group in Dress; returns the north
	// shelving (null: nothing placed, the meshes are not here). The staff room (s47.look.StaffRoom) calls it for its own group.
	return PlaceItems(TEXT("pshared-"),Group,Made);
}
void FS47MidnightBackrooms::Cubicle(int32 I)
{
	auto RoomBox=[this](FVector At,FVector Size,const TCHAR* Material,bool Solid=false){
		return Box(At,Size,Material,Solid);
	};
	for(const TCHAR* Name:{TEXT("Shell"),TEXT("WC"),TEXT("Basin"),TEXT("Mirror"),TEXT("Towels")})
	{
		const FString Path=FString::Printf(TEXT("/Game/SaroToiletV2/Meshes/SM_SaroToiletV2_%s.SM_SaroToiletV2_%s"),Name,Name);
		auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
		if(!ensureMsgf(Mesh,TEXT("Missing Caliche washroom mesh %s"),*Path)) continue;
		auto* C=Part<UStaticMeshComponent>(); C->SetStaticMesh(Mesh);
		C->SetWorldLocationAndRotation(S47Three::ToUE(Room(I,0,0,0)),FRotator(0,180,0));
		if(FCString::Strcmp(Name,TEXT("WC"))==0) Fixtures[I]=C;
		if(FCString::Strcmp(Name,TEXT("Basin"))==0) Fixtures[I+2]=C;
		Traceable(C);
	}
	// The fixture atlas has inward-facing tiles. Give its shell actual opaque backing and walk collision.
	auto Panel=[&](double X0,double X1,double Z0,double Z1)
	{
		const FVector A=Room(I,X0,0,Z0), B=Room(I,X1,0,Z1);
		Wall(FMath::Min(A.X,B.X),FMath::Max(A.X,B.X),FMath::Min(A.Z,B.Z),FMath::Max(A.Z,B.Z),ShopFloor,ShopFloor+2.55);
	};
	Panel(2.21,2.31,4.72,5.22); Panel(2.21,2.31,6.18,6.96);
	Panel(4.31,4.41,4.72,6.96); Panel(2.31,4.31,4.72,4.82); Panel(2.31,4.31,6.86,6.96);
	RoomBox(Room(I,2.26,2.325,5.70),{.10,.45,.96},TEXT("InBlock"),true);
	auto Fixture=[&](double X0,double X1,double Z0,double Z1)
	{
		const FVector A=Room(I,X0,0,Z0),B=Room(I,X1,0,Z1);
		Block(FMath::Min(A.X,B.X),FMath::Max(A.X,B.X),FMath::Min(A.Z,B.Z),FMath::Max(A.Z,B.Z),Tag);
	};
	Fixture(3.71,4.30,5.02,5.68); Fixture(2.68,3.29,4.83,5.19);
	// The hardware stays bolted to the tile when the clerk takes the loose roll.
	RoomBox(Room(I,3.92,.72,4.828),{.18,.075,.016},TEXT("Chrome"));
	for(double Arm:{-.072,.072})
		RoomBox(Room(I,3.92+Arm,.72,4.872),{.014,.02,.086},TEXT("Chrome"));
	RoomBox(Room(I,3.92,.72,4.91),{.15,.014,.014},TEXT("Chrome"));
	RoomBox(Room(I,2.19,2.30,5.70),{.028,.25,1.24},TEXT("SteelDark"));
	Sign(I==0?TEXT("WASHROOM  1"):TEXT("WASHROOM  2"),Room(I,2.169,2.30,5.70),0,9.f);
	const ERoom Circuit=I==0 ? Wash1 : Wash2;
	AddTube(Circuit,Room(I,3.30,2.465,5.84),2.6,175.);
	// The baked fixture's bowl surface is at 27.4 cm; the tap outlet is at 94.5 cm.
	for(int32 Id:{I,I+2})
	{
		const bool Tap=Id>=2;
		auto* C=Box(Tap?Room(I,2.98,.831,4.975):Room(I,3.90,.28,5.35),Tap?FVector(.012,.218,.012):FVector(.216,.006,.176),TEXT("Glass"));
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		C->SetVisibility(false); Water[Id]=C;
	}
}
int32 FS47MidnightBackrooms::FixtureAtView(const FVector& Eye,const FVector& Forward) const
{
	if(!M.IsValid() || !M->Web) return INDEX_NONE;
	// MODELS5 (s47.look.GasModels.IceBox): the ice box's two doors out front, a simple use in every mode that builds the back rooms
	if(const int32 D=S47CalicheLift::IceDoorAtView(Eye,Forward); D!=INDEX_NONE) return S47CalicheLift::IceFixtureBase+D;
	if(const int32 Spot=S47MidnightStaffRoom::SpotAtView(Eye,Forward); Spot!=INDEX_NONE) return Spot; // STAFF ROOM: the readable places (SpotBase and up)
	const auto P=FromWorldUE(Eye);
	if(P.X<7967.7 || P.X>7970.24 || P.Z<2068.30 || P.Z>2073.08) return INDEX_NONE;
	FHitResult Hit;
	if(!FS47MidnightStation::VisibleSurface(M.Get(),Eye,Eye+Forward*195.,Hit,true)) return INDEX_NONE;
	for(int32 I=0;I<4;++I) if(Fixtures[I].IsValid() && Hit.GetComponent()==Fixtures[I].Get()) return I;
	return INDEX_NONE;
}
FString FS47MidnightBackrooms::FixturePrompt(int32 I) const
{
	if(I>=S47CalicheLift::IceFixtureBase) return S47CalicheLift::IceDoorPrompt(I-S47CalicheLift::IceFixtureBase); // MODELS5: the ice box
	if(I>=S47MidnightStaffRoom::SpotBase) return S47MidnightStaffRoom::SpotPrompt(I); // STAFF ROOM
	if(I<0 || I>=4) return {};
	if(FlowTime[I]>0.) return I<2?TEXT("Cistern refilling"):TEXT("Water running");
	return I<2?TEXT("Flush toilet"):TEXT("Wash hands");
}
bool FS47MidnightBackrooms::RunFixture(int32 I)
{
	if(I>=S47CalicheLift::IceFixtureBase) return S47CalicheLift::UseIceDoor(I-S47CalicheLift::IceFixtureBase); // MODELS5: the ice box
	if(I>=S47MidnightStaffRoom::SpotBase) return M.IsValid() && S47MidnightStaffRoom::OpenSpot(M.Get(),I); // STAFF ROOM: read it
	if(I<0 || I>=4 || !Fixtures[I].IsValid() || !Water[I].IsValid() || FlowTime[I]>0.) return false;
	FlowTime[I]=I<2?2.8:1.65;
	Water[I]->SetVisibility(true);
	if(M.IsValid() && M->Audio) M->Audio->PourThree(S47Three::ToThree(Water[I]->GetComponentLocation()));
	UE_LOG(LogTemp,Display,TEXT("Caliche washroom %d: %s"),I%2+1,I<2?TEXT("cistern flushed"):TEXT("tap running"));
	return true;
}
int32 FS47MidnightBackrooms::RunningFixtures() const
{
	int32 Mask=0;
	for(int32 I=0;I<4;++I) if(FlowTime[I]>0.) Mask|=1<<I;
	return Mask;
}
void FS47MidnightBackrooms::MirrorFixtures(int32 Mask)
{
	for(int32 I=0;I<4;++I) if((Mask&~MirroredWater)&(1<<I)) RunFixture(I);
	MirroredWater=Mask;
}
void FS47MidnightBackrooms::StepFixtures(double Dt)
{
	const bool bWasDress=Dress.Shows();
	S47MidnightDressing::StepAll(); // BACKROOMS-3A: the two switches, live
	if(Dress.Shows()!=bWasDress) ApplyLights();
	StepJanitor(); // MODELS5: the closet's shelf after both swaps
	for(int32 I=0;I<4;++I)
	{
		if(FlowTime[I]<=0. || !Water[I].IsValid()) continue;
		FlowTime[I]=FMath::Max(0.,FlowTime[I]-Dt);
		if(I<2)
		{
			const double T=2.8-FlowTime[I];
			const double Fill=FMath::Clamp(FMath::Abs(T-.75)/(T<.75?.75:2.05),0.,1.);
			Water[I]->SetWorldScale3D({.118+.098*Fill,.095+.081*Fill,.006});
			Water[I]->SetWorldLocation(ToWorldUE(Room(I,3.90,.278+.022*Fill,5.35)));
		}
		Water[I]->SetVisibility(FlowTime[I]>0.);
	}
}
void FS47MidnightBackrooms::StepJanitor()
{
	// (.Janitor's shelf over the sink stands where d319's planks and 3A's shelving stood: while it shows both hide, 3A's without its
	// collision and walk block; otherwise each as the Dress swap has it: the planks hidden while 3A's shelving shows, and the reverse)
	if(auto* Hung=RackMop.Get()) Hung->SetHiddenInGame(bRackMopTaken || !JanitorSwap.Shows()); // (SetHiddenInGame returns at once when unchanged)
	const bool bJan=bJanShelfNew && JanitorSwap.Shows(), bDress=Dress.Shows() && !JanShelf3A.IsEmpty();
	const int8 Key=int8((bJan?2:0)|(bDress?1:0));
	if(Key==JanApplied || (JanShelf319.IsEmpty() && JanShelf3A.IsEmpty())) return;
	JanApplied=Key;
	for(const auto& C:JanShelf319) if(C.IsValid()) C->SetHiddenInGame(bJan || bDress);
	for(int32 I=0;I<JanShelf3A.Num();++I) if(auto* C=JanShelf3A[I].Get())
	{
		C->SetHiddenInGame(bJan || !bDress);
		C->SetCollisionEnabled(!bJan && bDress && JanShelf3ACollision.IsValidIndex(I) ? ECollisionEnabled::Type(JanShelf3ACollision[I]) : ECollisionEnabled::NoCollision);
	}
	if(!JanShelfRect.IsEmpty() && M.IsValid() && M->Web)
		for(FS47Rect& R:M->Web->CollidersMutable(WalkArea)) if(R.Id==JanShelfRect) R.bEnabled=!bJan && bDress;
}
void FS47MidnightBackrooms::DoorState(int32 I,bool Open)
{
	const auto& D=Doors[I];
	if(!Leaves[I].IsValid() || !Grips[I].IsValid()) return;
	const FVector Hinge=DoorAt(I,D.Hinge*D.Width*.5,0.);
	const FVector Along=D.AlongX?FVector(1,0,0):FVector(0,0,1);
	const FVector Across=D.AlongX?FVector(0,0,1):FVector(1,0,0);
	const auto Point=[&](double Span,double Up)
	{
		return Hinge+(Open?Across*D.Swing:Along*(-D.Hinge))*Span+FVector(0,Up,0);
	};
	const FRotator Rotation=(Frame.GetRotation()*FRotator(0,(Open!=D.AlongX)?90.:0.,0).Quaternion()).Rotator();
	Leaves[I]->SetWorldLocationAndRotation(ToWorldUE(Point(D.Width*.5,1.045)),Rotation);
	Grips[I]->SetWorldLocationAndRotation(ToWorldUE(Point(D.Width-.1,1.07)),Rotation);
	// MODEL-LIFT wave 2: the modelled leaf turns on the same hinge point (its pivot), shut or open as the cube; the block below is the cube's
	if(LiftLeaves[I].IsValid()) LiftLeaves[I]->SetWorldLocationAndRotation(ToWorldUE(Hinge),(Frame.GetRotation()*FRotator(0,S47CalicheLift::DoorYaw(D.AlongX,D.Hinge,D.Swing,Open),0).Quaternion()).Rotator());
	const FString Id=LeafId(I);
	M->Web->CollidersMutable(WalkArea).RemoveAll([&](const FS47Rect& R){return R.Id==Id;});
	const FVector End=Point(D.Width,0.);
	Block(FMath::Min(Hinge.X,End.X)-.031,FMath::Max(Hinge.X,End.X)+.031,
		FMath::Min(Hinge.Z,End.Z)-.031,FMath::Max(Hinge.Z,End.Z)+.031,Id);
	if(Open) OpenDoors|=1<<I;
	else OpenDoors&=~(1<<I);
}
int32 FS47MidnightBackrooms::FacingDoor(bool bWide) const
{
	return M.IsValid() && M->Player ? FacingDoor(M->Player->EyeUE(),M->Player->ForwardUE(),bWide) : INDEX_NONE;
}
int32 FS47MidnightBackrooms::FacingDoor(const FVector& Eye,const FVector& Forward,bool bWide) const
{
	const FVector P=FromWorldUE(Eye);
	if(!M.IsValid()) return INDEX_NONE;
	if(bWide && !EasyUse()) return INDEX_NONE;
	int32 Best=INDEX_NONE;
	double BestDot=bWide ? EasyUseDot : .945;
	for(int32 I=0;I<DoorCount;++I)
	{
		const auto& D=Doors[I];
		if(!Leaves[I].IsValid() || P.Y<D.Floor+.25 || P.Y>D.Floor+2.05) continue;
		const FVector At=DoorAt(I,0.,1.07);
		const double DX=FMath::Abs(P.X-D.X), DZ=FMath::Abs(P.Z-D.Z);
		if(!bWide)
		{
			if((D.AlongX?DZ:DX)>1.70 || (D.AlongX?DX:DZ)>D.Width*.5+.34) continue;
			const FVector Jamb=DoorAt(I,D.Width*.5+.065,1.07);
			for(const FVector& Target:{At,Jamb})
			{
				const FVector WorldTarget=ToWorldUE(Target);
				const FVector To=WorldTarget-Eye;
				if(To.GetSafeNormal().Dot(Forward)>.945)
				{
					FHitResult Hit;
					if(!FS47MidnightStation::VisibleSurface(M.Get(),Eye,WorldTarget,Hit,true) || Hit.Distance+14.>=To.Size()) return I;
				}
			}
			continue;
		}
		// EASY-USE: further off, at a wider angle, and the door as it is now: the opening, both jambs, the leaf and its handle
		if((D.AlongX?DZ:DX)>EasyUseReach || (D.AlongX?DX:DZ)>D.Width*.5+EasyUseAlong) continue;
		const FVector WorldAt=ToWorldUE(At);
		FVector Targets[5]={WorldAt,ToWorldUE(DoorAt(I,D.Width*.5+.065,1.07)),ToWorldUE(DoorAt(I,-(D.Width*.5+.065),1.07)),
			Leaves[I]->GetComponentLocation(),Grips[I].IsValid() ? Grips[I]->GetComponentLocation() : Leaves[I]->GetComponentLocation()};
		Targets[3].Z=WorldAt.Z;
		for(const FVector& Target:Targets)
		{
			const FVector To=Target-Eye;
			const double Dot=To.GetSafeNormal().Dot(Forward);
			if(Dot<=BestDot) continue;
			FHitResult Hit;
			if(!FS47MidnightStation::VisibleSurface(M.Get(),Eye,Target,Hit,true) || Hit.Distance+EasyUseSlackCm>=To.Size()) { Best=I; BestDot=Dot; }
		}
	}
	return Best;
}
FString FS47MidnightBackrooms::DoorPrompt(bool bWide) const
{
	const int32 I=FacingDoor(bWide); if(I==INDEX_NONE) return {};
	// s47.caliche.HideRooms: inside a shut washroom the door latches; latched, one press lifts the latch and opens it.
	if(bLatchAllowed && Latchable(I) && !IsOpen(I) && ClerkInside(I))
		return (LatchedDoors&(1<<I)) ? TEXT("Unlatch and open washroom door") : TEXT("Latch washroom door");
	return DoorAction(I,(OpenDoors&(1<<I))!=0);
}
FString FS47MidnightBackrooms::DoorAction(int32 I,bool Open)
{
	return I>=0 && I<DoorCount ? FString(Open?TEXT("Close "):TEXT("Open "))+Doors[I].Name : FString();
}
bool FS47MidnightBackrooms::UseDoor(const TOptional<FVector2D>& Partner,bool bWide)
{
	const int32 I=FacingDoor(bWide); if(I==INDEX_NONE) return false;
	const FVector2D LocalP=FromWorldXZ(M->Player->Pos.X,M->Player->Pos.Z);
	TOptional<FVector2D> LocalPartner;
	if(Partner.IsSet()) LocalPartner=FromWorldXZ(Partner->X,Partner->Y);
	if(bLatchAllowed && Latchable(I) && !IsOpen(I) && ClerkInside(I))
	{
		const FVector At=S47Three::ToThree(ToWorldUE(DoorAt(I,0.,1.07)));
		if(LatchedDoors&(1<<I))
		{
			LatchedDoors&=~(1<<I);
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: washroom %d unlatched from inside"),I+1);
			if(M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f,.Rate=.8f,.At=At});
			SetDoor(I,true,LocalP,LocalPartner,true);
		}
		else
		{
			LatchedDoors|=1<<I;
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: washroom %d latched from inside"),I+1);
			if(M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.6f,.Rate=1.15f,.At=At});
		}
		return true;
	}
	LatchedDoors&=~(1<<I);
	SetDoor(I,(OpenDoors&(1<<I))==0,LocalP,LocalPartner,true);
	return true;
}
FS47Rect FS47MidnightBackrooms::LeafRect(int32 I,bool Open)
{
	FS47Rect R;
	if(I<0 || I>=DoorCount) return R;
	// As DoorState: from the hinge, across the opening when shut or out on the swing side when open, 0.031 m either side
	const FDoor& D=Doors[I];
	const FVector Hinge=DoorAt(I,D.Hinge*D.Width*.5,0.);
	const FVector Along=D.AlongX?FVector(1,0,0):FVector(0,0,1);
	const FVector Across=D.AlongX?FVector(0,0,1):FVector(1,0,0);
	const FVector End=Hinge+(Open?Across*D.Swing:Along*(-D.Hinge))*D.Width;
	R.MinX=FMath::Min(Hinge.X,End.X)-.031; R.MaxX=FMath::Max(Hinge.X,End.X)+.031;
	R.MinZ=FMath::Min(Hinge.Z,End.Z)-.031; R.MaxZ=FMath::Max(Hinge.Z,End.Z)+.031;
	return R;
}
bool FS47MidnightBackrooms::BodyInLeaf(int32 I,bool Open,const FVector2D& At,double Radius)
{
	if(I<0 || I>=DoorCount) return false;
	const FS47Rect R=LeafRect(I,Open);
	const FVector2D Near(FMath::Clamp(At.X,R.MinX,R.MaxX),FMath::Clamp(At.Y,R.MinZ,R.MaxZ));
	return FVector2D::DistSquared(Near,At)<FMath::Square(Radius);
}
void FS47MidnightBackrooms::EasyUseSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	// The stockroom door (2, 1.35 m, opens west into the stockroom): d319 refused it from anywhere within 1.55 m on the stockroom side.
	const FDoor& D=Doors[2];
	const FVector2D Back(D.X-1.0,D.Z), Front(D.X+1.0,D.Z), Doorway(D.X,D.Z), HingeSide(D.X-.6,D.Z+D.Hinge*D.Width*.5);
	Check(!BodyInLeaf(2,true,Back,DoorBodyClearance) && !BodyInLeaf(2,false,Back,DoorBodyClearance) && !BodyInLeaf(2,true,Front,DoorBodyClearance),
		TEXT("easy use: the clerk a metre back from the stockroom door on either side can open and shut it by hand"));
	Check(BodyInLeaf(2,false,Doorway,DoorBodyClearance) && BodyInLeaf(2,true,HingeSide,DoorBodyClearance),
		TEXT("easy use: a door does not shut on the clerk in the doorway, nor open onto the clerk by its hinge"));
	bool bAll=true;
	for(int32 I=0;I<DoorCount;++I)
	{
		const FS47Rect Shut=LeafRect(I,false), Open=LeafRect(I,true);
		const double Long=FMath::Max(Shut.MaxX-Shut.MinX,Shut.MaxZ-Shut.MinZ), LongOpen=FMath::Max(Open.MaxX-Open.MinX,Open.MaxZ-Open.MinZ);
		bAll&=FMath::IsNearlyEqual(Long,Doors[I].Width+.062,1e-6) && FMath::IsNearlyEqual(LongOpen,Doors[I].Width+.062,1e-6);
	}
	Check(bAll,TEXT("easy use: every back door's leaf block is its width (and the 0.031 m either side) shut and open"));
}
bool FS47MidnightBackrooms::ClerkInside(int32 I) const
{
	if(!M.IsValid() || !M->Player) return false;
	return HideRoomAt(FromWorldXZ(M->Player->Pos.X,M->Player->Pos.Z))==I;
}
int32 FS47MidnightBackrooms::HideRoomAt(const FVector2D& P)
{
	// Inside the tiled enclosures (Cubicle: front panel 2.21 to 2.31, back panel 4.31, side panels 4.72 and 6.96 in room units).
	for(int32 I=0;I<2;++I)
		if(P.X>Doors[I].X-2.14 && P.X<Doors[I].X-.02 && P.Y>Doors[I].Z-1.16 && P.Y<Doors[I].Z+.88) return I;
	// The janitor closet: behind the washrooms, south of the stockroom wall.
	if(P.X>Rear+.16 && P.X<7968.36 && P.Y>South+.17 && P.Y<StockSouth-.065) return 6;
	return INDEX_NONE;
}
void FS47MidnightBackrooms::HunterStands(int32 I,FVector2D& Out,FVector2D& In)
{
	// Measured clear of each open leaf, the frames and the fixtures by more than the hunter's 0.14 m body clearance.
	static const FVector2D Stands[DoorCount][2]={
		{{7971.30,2067.72},{7969.80,2067.22}},	// washroom 1: hall, inside past the basin
		{{7971.30,2070.57},{7969.80,2070.07}},	// washroom 2
		{{7974.20,2075.81},{7972.25,2075.81}},	// stockroom door: shop, stockroom
		{{7974.47,2067.48},{7972.25,2067.48}},	// restroom hall door: shop, hall
		{{7964.90,2076.00},{7966.55,2076.00}},	// receiving door: yard, stockroom
		{{7974.44,2084.48},{7972.27,2084.48}},	// parts room door: service bay, parts room
		{{7966.75,2072.95},{7966.70,2071.10}}};	// janitor door: stockroom, closet
	Out=FVector2D::ZeroVector; In=FVector2D::ZeroVector;
	if(I<0 || I>=DoorCount) return;
	Out=Stands[I][0]; In=Stands[I][1];
}
FVector2D FS47MidnightBackrooms::DoorCentre(int32 I)
{
	return I>=0 && I<DoorCount ? FVector2D(Doors[I].X,Doors[I].Z) : FVector2D::ZeroVector;
}
FString FS47MidnightBackrooms::DoorName(int32 I)
{
	if(I==0) return TEXT("washroom 1");
	if(I==1) return TEXT("washroom 2");
	return I>=0 && I<DoorCount ? FString(Doors[I].Name) : FString();
}
bool FS47MidnightBackrooms::Latched(int32 I,const FVector2D& Clerk) const
{
	return I>=0 && I<DoorCount && bLatchAllowed && (LatchedDoors&(1<<I))!=0 && !IsOpen(I) && HideRoomAt(Clerk)==I;
}
bool FS47MidnightBackrooms::ShutDoorBetween(const FVector2D& A,const FVector2D& B) const
{
	TArray<FS47Rect> Shut;
	for(int32 I=0;I<DoorCount;++I)
	{
		if(IsOpen(I)) continue;
		// The shut leaf as DoorState blocks it: from the hinge along the opening, the leaf's width, 0.031 m each side.
		const FDoor& D=Doors[I];
		const double Half=D.Width*.5;
		const FVector2D Lo=D.AlongX ? FVector2D(D.X-Half,D.Z) : FVector2D(D.X,D.Z-Half);
		const FVector2D Hi=D.AlongX ? FVector2D(D.X+Half,D.Z) : FVector2D(D.X,D.Z+Half);
		FS47Rect R; R.MinX=Lo.X-.031; R.MaxX=Hi.X+.031; R.MinZ=Lo.Y-.031; R.MaxZ=Hi.Y+.031;
		Shut.Add(R);
	}
	return !Shut.IsEmpty() && !FS47ThreatNavigation::SegmentClear(A,B,Shut,0.);
}
void FS47MidnightBackrooms::SetLatchAllowed(bool bAllowed)
{
	bLatchAllowed=bAllowed;
	if(!bAllowed) LatchedDoors=0;
}
bool FS47MidnightBackrooms::BreakLatch(int32 I,const FVector2D& Clerk)
{
	if(I<0 || I>=DoorCount || !M.IsValid()) return false;
	LatchedDoors&=~(1<<I);
	return SetDoor(I,true,Clerk,TOptional<FVector2D>());
}
bool FS47MidnightBackrooms::SetDoor(int32 I,bool Open,const FVector2D& Clerk,const TOptional<FVector2D>& Partner,bool bByHand)
{
	if(I<0 || I>=DoorCount || !Leaves[I].IsValid() || !M.IsValid() || ((OpenDoors&(1<<I))!=0)==Open) return false;
	// s47.caliche.HideRooms: a latched washroom door stays shut until the clerk inside lifts the latch or it is forced.
	if(Open && Latched(I,Clerk)) return false;
	const FVector At=DoorAt(I,0.,1.07);
	const FDoor& D=Doors[I];
	if(bByHand && bEasyHands && EasyUse()) // Night Shift only: the base game's Caliche rear rooms keep d319's doors
	{
		// EASY-USE: by hand a door only stops for a body where its leaf ends up (d319 refused anyone in a box the width of the opening
		// out to the leaf's length plus 0.2 m on the swing side: from the stockroom, the washrooms and the hall most doors did nothing)
		const bool bClerk=BodyInLeaf(I,Open,Clerk,DoorBodyClearance), bPartner=Partner.IsSet() && BodyInLeaf(I,Open,Partner.GetValue(),DoorBodyClearance);
		if(bClerk || bPartner)
		{
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: easy use: %s held, %s in its swing"),*DoorName(I),bClerk ? TEXT("the clerk") : TEXT("the other clerk"));
			if(M->UI) M->UI->Toast(bClerk ? TEXT("Step back. You are in the door's way.") : TEXT("The other clerk is in the door's way."),2.5);
			return false;
		}
		DoorState(I,Open);
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: easy use: %s %s by hand"),*DoorName(I),Open ? TEXT("opened") : TEXT("shut"));
		if(M->Audio) M->Audio->Play(TEXT("door_metal"),.42f,ToWorldUE(At),1.12f);
		return true;
	}
	auto InOpening=[&D](const FVector2D& P){
		const double X=FMath::Abs(P.X-D.X), Z=FMath::Abs(P.Y-D.Z);
		const double Across=(D.AlongX?P.Y-D.Z:P.X-D.X)*D.Swing;
		return (D.AlongX?X:Z)<D.Width*.5+.23
			&& (Across>=-.20 && Across<D.Width+.20);
	};
	if(InOpening(Clerk) || (Partner.IsSet() && InOpening(Partner.GetValue()))) return false;
	DoorState(I,Open);
	if(M->Audio) M->Audio->Play(TEXT("door_metal"),.42f,ToWorldUE(At),1.12f);
	return true;
}
FVector FS47MidnightBackrooms::ToWorldUE(const FVector& LocalThree) const
{
	return Frame.TransformPosition(S47Three::ToUE(LocalThree));
}
FVector FS47MidnightBackrooms::FromWorldUE(const FVector& WorldUE) const
{
	return S47Three::ToThree(Frame.InverseTransformPosition(WorldUE));
}
FVector2D FS47MidnightBackrooms::ToWorldXZ(double X,double Z) const
{
	const FVector W=Frame.TransformPosition(S47Three::ToUE(X,ShopFloor,Z));
	return FVector2D(W.X/100.,W.Y/100.);
}
FVector2D FS47MidnightBackrooms::FromWorldXZ(double WorldX,double WorldZ) const
{
	const FVector L=S47Three::ToThree(Frame.InverseTransformPosition(S47Three::ToUE(WorldX,ShopFloor+Frame.GetLocation().Z/100.,WorldZ)));
	return FVector2D(L.X,L.Z);
}
FS47Rect FS47MidnightBackrooms::ToWorldRect(double X0,double X1,double Z0,double Z1,const FString& Id,bool bEnabled) const
{
	const FVector2D A=ToWorldXZ(X0,Z0), B=ToWorldXZ(X1,Z0), C=ToWorldXZ(X0,Z1), D=ToWorldXZ(X1,Z1);
	return {
		FMath::Min(FMath::Min(A.X,B.X),FMath::Min(C.X,D.X)),
		FMath::Max(FMath::Max(A.X,B.X),FMath::Max(C.X,D.X)),
		FMath::Min(FMath::Min(A.Y,B.Y),FMath::Min(C.Y,D.Y)),
		FMath::Max(FMath::Max(A.Y,B.Y),FMath::Max(C.Y,D.Y)),
		Id,
		bEnabled
	};
}
bool FS47MidnightBackrooms::InWorkAreaWorld(const FVector2D& WorldThreeXZ) const
{
	return InWorkArea(FromWorldXZ(WorldThreeXZ.X,WorldThreeXZ.Y));
}
bool FS47MidnightBackrooms::InWorkArea(const FVector2D& P)
{
	auto Box=[&P](double X0,double X1,double Z0,double Z1)
	{
		return P.X>=X0 && P.X<=X1 && P.Y>=Z0 && P.Y<=Z1;
	};
	return Box(Rear-.15,7983.34,South-.2,North+.2)
		|| Box(7982.30,7988.45,2066.45,2085.20)
		|| Box(7973.0,7988.45,2062.60,2066.45)
		|| Box(7961.40,Rear+.2,2073.8,2091.80)
		|| Box(7961.40,7987.40,2087.80,2091.85);
}
void FS47MidnightBackrooms::MirrorDoors(int32 Bits)
{
	if(!M.IsValid()) return;
	for(int32 I=0;I<DoorCount;++I) if((Bits^OpenDoors)&(1<<I)) DoorState(I,(Bits&(1<<I))!=0);
}
void FS47MidnightBackrooms::ClearGroundCover()
{
	const FBox2D LocalSlabs[]={
		{{Rear,South},{Join,North}},
		{{Rear-3.45,2074.9},{Rear+.06,2077.12}},
		{{7961.9,2077.35},{Rear,2090.25}}};
	FBox2D Slabs[3];
	for(int32 I=0;I<3;++I)
	{
		const FS47Rect W=ToWorldRect(LocalSlabs[I].Min.X,LocalSlabs[I].Max.X,LocalSlabs[I].Min.Y,LocalSlabs[I].Max.Y,{});
		Slabs[I]=FBox2D({W.MinX,W.MinZ},{W.MaxX,W.MaxZ});
	}
	if(M->Life) for(const auto& Flora:M->Life->Flora)
	{
		if(!Flora || Flora->Spec.Name!=TEXT("road")) continue;
		RoadFlora=Flora; Flora->SetIndoorFootprint(Slabs); break;
	}
	AS47Web* Web=M->Web.Get();
	FBox CoverBox(ForceInit);
	for(const FBox2D& R:Slabs) CoverBox+=FBox(S47Three::ToUE(R.Min.X,0.,R.Min.Y),S47Three::ToUE(R.Max.X,12.,R.Max.Y));
	TSet<const UHierarchicalInstancedStaticMeshComponent*> SeenBatches;
	auto CoverBatch=[&](UHierarchicalInstancedStaticMeshComponent* Batch)
	{
		if(!IsValid(Batch) || SeenBatches.Contains(Batch) || !Batch->Bounds.GetBox().Intersect(CoverBox)) return;
		SeenBatches.Add(Batch);
		TSet<int32> Selected;
		for(const FBox2D& R:Slabs)
		{
			const FBox Query(S47Three::ToUE(R.Min.X,0.,R.Min.Y),S47Three::ToUE(R.Max.X,12.,R.Max.Y));
			for(int32 Index:Batch->GetInstancesOverlappingBox(Query,true))
			{
				FTransform World;
				if(!Batch->GetInstanceTransform(Index,World,true)) continue;
				const FVector Root=S47Three::ToThree(World.GetLocation());
				if(R.IsInsideOrOn(FVector2D(Root.X,Root.Z))) Selected.Add(Index);
			}
		}
		if(Selected.IsEmpty()) return;
		const bool bAutoTree=Batch->bAutoRebuildTreeOnInstanceChanges;
		Batch->bAutoRebuildTreeOnInstanceChanges=false;
		bool bCovered=false;
		for(int32 Index:Selected)
		{
			FTransform Original;
			if(!Batch->GetInstanceTransform(Index,Original,false) || Original.GetScale3D().GetAbsMin()<.001) continue;
			FTransform Folded=Original;
			Folded.SetScale3D(Original.GetScale3D()*.0001);
			if(Batch->UpdateInstanceTransform(Index,Folded,false,false,true))
			{
				IndoorPlants.Add({Batch,Index,Original});
				bCovered=true;
			}
		}
		if(bCovered) { Batch->MarkRenderStateDirty(); Batch->BuildTreeIfOutdated(false,true); }
		Batch->bAutoRebuildTreeOnInstanceChanges=bAutoTree;
	};
	for(int32 I=0;I<Web->PartCount();++I)
	{
		const auto* Node=Web->Node(I);
		if(!Node || !(Node->Name.StartsWith(TEXT("nature:Grass_")) || Node->Name.StartsWith(TEXT("nature:Sage_")) ||
			Node->Name.StartsWith(TEXT("nature:Yucca_")) || Node->Name.StartsWith(TEXT("nature:Juniper_")))) continue;
		CoverBatch(Cast<UHierarchicalInstancedStaticMeshComponent>(Node->Comp.Get()));
	}
	if(UWorld* Scene=Web->GetWorld(); S47CountyMap::IsCountyE(Scene))
	{
		for(ULevel* Level:Scene->GetLevels())
		{
			if(!IsValid(Level) || !Level->bIsVisible) continue;
			for(AActor* Actor:Level->Actors)
			{
				if(!IsValid(Actor) || Actor==Web || Actor->IsHidden()) continue;
				const bool bSkipActor=Actor->Tags.ContainsByPredicate([](FName TagName)
				{
					const FString Name=TagName.ToString();
					return Name.StartsWith(TEXT("Caliche6B.Road_")) || Name==TEXT("Caliche6B.SARO_GarageApproach")
						|| Name.StartsWith(TEXT("Caliche6B.Array.")) || Name.StartsWith(TEXT("S47TownPart."))
						|| Name.StartsWith(TEXT("S47County.Service."));
				});
				if(bSkipActor) continue;
				TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Batches(Actor);
				for(UHierarchicalInstancedStaticMeshComponent* Batch:Batches)
				{
					if(!IsValid(Batch) || !Batch->IsRegistered() || !Batch->IsVisible() || Batch->bHiddenInGame || !Batch->GetStaticMesh()) continue;
					if(Batch->GetFName()==TEXT("PilotPavement") || Batch->GetFName()==TEXT("CountyBandShoulder") || Batch->GetFName()==TEXT("GarageGravel")) continue;
					CoverBatch(Batch);
				}
			}
		}
	}
	UE_LOG(LogTemp,Display,TEXT("Caliche backroom: covered %d rooted plants from authored nature batches"),IndoorPlants.Num());
}
void FS47MidnightBackrooms::RestoreGroundCover()
{
	if(const auto Flora=RoadFlora.Pin()) Flora->SetIndoorFootprint({});
	RoadFlora.Reset();
	if(IndoorPlants.IsEmpty()) return;
	TSet<UHierarchicalInstancedStaticMeshComponent*> Touched;
	int32 Restored=0;
	for(const FIndoorPlant& P:IndoorPlants) if(auto* Batch=P.Batch.Get())
	{
		FTransform Current, Folded=P.Original;
		Folded.SetScale3D(P.Original.GetScale3D()*.0001);
		// Never restore an index that has since been replaced by another world or another plant.
		if(!Batch->GetInstanceTransform(P.Index,Current,false) || !Current.Equals(Folded,.00001)) continue;
		if(Batch->UpdateInstanceTransform(P.Index,P.Original,false,false,true)) { Touched.Add(Batch); ++Restored; }
	}
	for(auto* Batch:Touched)
	{
		const bool bAutoTree=Batch->bAutoRebuildTreeOnInstanceChanges;
		Batch->bAutoRebuildTreeOnInstanceChanges=false;
		Batch->MarkRenderStateDirty();
		Batch->BuildTreeIfOutdated(false,true);
		Batch->bAutoRebuildTreeOnInstanceChanges=bAutoTree;
	}
	UE_LOG(LogTemp,Display,TEXT("Caliche backroom: restored %d/%d authored plant transforms"),Restored,IndoorPlants.Num());
	IndoorPlants.Reset();
}

bool FS47MidnightBackrooms::OpenOriginalWall()
{
	Station=AS47Props::PlacedMesh(TEXT("gasStation"));
	if(!Station.IsValid())
	{
		for(int32 I=0; I<M->Web->PartCount(); ++I)
		{
			const auto* Node=M->Web->Node(I);
			if(Node && Node->Name==TEXT("prop:gasStation"))
			{
				Station=Cast<UStaticMeshComponent>(Node->Comp.Get());
				break;
			}
		}
	}
	auto* Comp=Station.Get();
	UStaticMesh* Old=Comp?Comp->GetStaticMesh().Get():nullptr;
	if(!Old) return false;
	OriginalStation.Reset(Old);
	OriginalMaterials.Reset();
	for(int32 I=0;I<Comp->GetNumMaterials();++I) OriginalMaterials.Emplace(Comp->GetMaterial(I));
	if(!Old->GetName().StartsWith(TEXT("SM_CalicheBackyard")))
	{
		const bool bSeparatePump=Old->GetName().Contains(TEXT("_NoRegularPump"));
		// MODEL-LIFT (S47CalicheLift): the stripped variant (<name>_Lift, without the old counter, gondolas, cooler and ceiling channels) when
		// s47.look.GasModels and a baked object's switch are on and it is imported; otherwise the same name as before
		const FString Plain=bSeparatePump?TEXT("SM_CalicheBackyard_NoRegularPump"):TEXT("SM_CalicheBackyard");
		const FString Name=S47CalicheLift::StationMeshFor(Plain,M.Get());
		// (each material slot of the rear-build mesh by name on the station's; a stripped variant whose slots do not all match falls back
		// to the plain mesh instead of leaving the night without its back rooms)
		TArray<int32> Slots;
		auto Compatible=[Old,&Slots](const UStaticMesh* Candidate)
		{
			Slots.Reset();
			if(!Candidate) return false;
			for(const auto& Slot:Candidate->GetStaticMaterials())
			{
				const int32 Index=Old->GetMaterialIndex(Slot.MaterialSlotName);
				if(Index==INDEX_NONE) return false;
				Slots.Add(Index);
			}
			return true;
		};
		auto* New=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/CalicheService/%s.%s"),*Name,*Name));
		bool bCompatible=Compatible(New);
		if(!bCompatible && Name!=Plain)
		{
			UE_LOG(LogTemp,Warning,TEXT("Caliche rear: %s has a material slot the station lacks; the night opens on %s (S47CalicheLift)"),*Name,*Plain);
			New=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/CalicheService/%s.%s"),*Plain,*Plain));
			bCompatible=Compatible(New);
		}
		if(!bCompatible) return false;
		Comp->SetStaticMesh(New);
		Comp->EmptyOverrideMaterials();
		for(int32 I=0;I<Slots.Num();++I) Comp->SetMaterial(I,OriginalMaterials[Slots[I]].Get());
	}

	// The walking solver uses authored rectangles as well as the native mesh.
	// Cut just the wall sections that correspond to the three physical openings.
	ReplacedWalls.Reset();
	auto& Colliders=M->Web->CollidersMutable(WalkArea);
	TArray<FS47Rect> Remainder;
	Colliders.RemoveAll([&](const FS47Rect& R)
	{
		if(!R.Id.StartsWith(TEXT("prop:gasStation:"))) return false;
		const FVector2D L0=FromWorldXZ(R.MinX,R.MinZ), L1=FromWorldXZ(R.MaxX,R.MaxZ);
		const double LMinX=FMath::Min(L0.X,L1.X), LMaxX=FMath::Max(L0.X,L1.X);
		const double LMinZ=FMath::Min(L0.Y,L1.Y), LMaxZ=FMath::Max(L0.Y,L1.Y);
		if(LMinX>7973.23 || LMaxX<Join) return false;
		if(FMath::IsNearlyEqual(LMinZ,2071.67,.03) && FMath::IsNearlyEqual(LMaxZ,2076.63,.03))
		{
			ReplacedWalls.Add(R);
			Remainder.Add(ToWorldRect(LMinX,LMaxX,LMinZ,AutoRackEnd,Tag));
			return true;
		}
		double From=LMinZ;
		bool Cut=false;
		for(int32 Index:{3,2,5})
		{
			const auto& D=Doors[Index];
			const double Low=D.Z-D.Width*.5, High=D.Z+D.Width*.5;
			if(LMinZ>=High || LMaxZ<=Low) continue;
			if(From<Low) Remainder.Add(ToWorldRect(LMinX,LMaxX,From,Low,Tag));
			From=High;
			Cut=true;
		}
		if(!Cut) return false;
		ReplacedWalls.Add(R);
		if(From<LMaxZ) Remainder.Add(ToWorldRect(LMinX,LMaxX,From,LMaxZ,Tag));
		return true;
	});
	Colliders.Append(Remainder);
	UE_LOG(LogTemp,Display,TEXT("Caliche rear: three original wall portals, %d walk rectangles split"),ReplacedWalls.Num());
	return true;
}
void FS47MidnightBackrooms::RestoreOriginalWall()
{
	if(auto* Comp=Station.Get(); Comp && OriginalStation && Comp->GetStaticMesh()!=OriginalStation.Get())
	{
		Comp->SetStaticMesh(OriginalStation.Get());
		Comp->EmptyOverrideMaterials();
		for(int32 I=0;I<OriginalMaterials.Num();++I)
			if(OriginalMaterials[I].IsValid() && OriginalMaterials[I].Get()!=OriginalStation->GetMaterial(I))
				Comp->SetMaterial(I,OriginalMaterials[I].Get());
		Comp->MarkRenderStateDirty();
	}
	if(M.IsValid() && M->Web) M->Web->CollidersMutable(WalkArea).Append(ReplacedWalls);
	Station.Reset(); OriginalMaterials.Reset(); OriginalStation.Reset(); ReplacedWalls.Reset();
}

void FS47MidnightBackrooms::FinishExterior()
{
	// Thin bands are applied only to the building. The forecourt canopy,
	// pump UVs, islands, footings and authored lighting stay on the source mesh.
	auto Band=[this](double X0,double X1,double Z0,double Z1,double Low,double High,const TCHAR* Material)
	{
		Box({(X0+X1)*.5,(Low+High)*.5,(Z0+Z1)*.5},{X1-X0,High-Low,Z1-Z0},Material);
	};
	auto Colours=[&](double X0,double X1,double Z0,double Z1,double Top,double GradeOffset=0.)
	{
		Band(X0,X1,Z0,Z1,Top-.105,Top+.015,TEXT("PaintRed"));
		Band(X0,X1,Z0,Z1,4.05,5.73+GradeOffset,TEXT("PaintRed"));
		Band(X0,X1,Z0,Z1,5.73+GradeOffset,5.79+GradeOffset,TEXT("PaintCream"));
		Band(X0,X1,Z0,Z1,5.79+GradeOffset,6.03+GradeOffset,TEXT("PaintBlue"));
	};
	// Build the base colours as separated wall-face runs around the door and shutter.
	for(const FVector2D Span:{FVector2D(South,2066.65),FVector2D(2067.75,Divide)})
		Colours(7983.025,7983.048,Span.X,Span.Y,ShopCoping);
	for(const FVector2D Span:{FVector2D(Divide,2081.20),FVector2D(2084.80,North)})
		Colours(7982.625,7982.648,Span.X,Span.Y,BayCoping,.71);
	Band(7983.025,7983.065,South,Divide,ShopCoping-.105,ShopCoping+.015,TEXT("PaintRed"));
	Band(7982.625,7982.665,Divide,North,BayCoping-.105,BayCoping+.015,TEXT("PaintRed"));
	Colours(Rear-.018,Join,South-.018,South+.015,ShopCoping);
	Colours(Join,7983.065,South-.018,South+.015,ShopCoping);
	Colours(Rear-.018,Join,North-.015,North+.018,BayCoping,.20);
	Colours(Join,7982.665,North-.015,North+.018,BayCoping,.71);
	const double Door=Doors[4].Z, Half=Doors[4].Width*.5;
	Colours(Rear-.018,Rear+.012,South,Door-Half,ShopCoping);
	Colours(Rear-.018,Rear+.012,Door+Half,Divide,ShopCoping);
	Band(Rear-.018,Rear+.012,Door-Half,Door+Half,ShopCoping-.105,ShopCoping+.015,TEXT("PaintRed"));
	Colours(Rear-.018,Rear+.012,Divide,North,BayCoping,.20);
	Band(Rear-.018,Join,Divide-.015,Divide+.015,BayCoping-.105,BayCoping+.015,TEXT("PaintRed"));
	// A low vent curb and weathered cap tie the new roof to the serviced old bay.
	Box({7967.42,BayRoof+.14,2085.94},{.72,.28,.61},TEXT("Galv"));
	Box({7967.42,BayRoof+.305,2085.94},{.82,.05,.72},TEXT("SteelDark"));
}
void FS47MidnightBackrooms::BuildRear()
{
	const bool bStaffRoom=S47MidnightStaffRoom::LookOn(); // STAFF ROOM (s47.look.StaffRoom, every mode): read once, so the wall and the room agree
	bStaffRoomLook=bStaffRoom; // D320: before the first tube, so the parts room's budget is shared by all its tubes
	auto Path=[this](double X0,double X1,double Z0,double Z1)
	{
		M->Web->ZonesMutable(WalkArea).Add(ToWorldRect(X0-.30,X1+.30,Z0-.30,Z1+.30,Tag));
	};
	Floor(Rear,Join+.13,South,Divide,ShopFloor,ShopFloor);
	Floor(Rear,7967.18,Divide,North,Bay,Bay);
	Floor(7968.45,Join+.13,Divide,North,Bay,Bay);
	Floor(7967.18,7968.45,Divide+.91,North,Bay,Bay);
	const double Landing=Rear-1.35, Apron=Rear-3.45;
	const FVector2D ApronWorld=ToWorldXZ(Apron,Doors[4].Z);
	const double FrameY=Frame.GetLocation().Z/100.;
	const double Grade=M->Player->GroundAt(ApronWorld.X,ApronWorld.Y,ShopFloor+FrameY)-FrameY;
	Floor(Landing,Rear,2074.90,2077.12,ShopFloor,ShopFloor,true);
	Floor(Apron,Landing,2074.90,2077.12,Grade,ShopFloor,true);
	Path(7961.1,Rear,2074.9,2092.20); Path(7961.1,7987.45,2087.75,2092.25);
	Path(7982.3,7987.45,2080.75,2091.74);
	auto Shell=[this](double X0,double X1,double Z0,double Z1,double Top,const TCHAR* Material)
	{
		constexpr double Footing=4.05;
		Box({(X0+X1)*.5,(Top+Footing)*.5,(Z0+Z1)*.5},{X1-X0,Top-Footing,Z1-Z0},Material,true);
		Block(X0,X1,Z0,Z1,Tag);
	};
	Shell(Rear,Join,South,South+.17,ShopCoping,TEXT("Stucco"));
	Shell(Rear,Join,North-.17,North,BayCoping,TEXT("Block"));
	Shell(Rear,Rear+.16,South+.17,2075.25,ShopCoping,TEXT("Stucco"));
	Shell(Rear,Rear+.16,2076.75,Divide,ShopCoping,TEXT("Stucco"));
	// STAFF ROOM (S47MidnightStaffRoom.h): the staff-room window cuts the parts room's west wall; with the look off the one piece as before.
	if(bStaffRoom)
	{
		for(const auto& Piece:S47MidnightStaffRoom::WestWallPieces(4.05,BayCoping))
			Box({Rear+.08,(Piece.Bottom+Piece.Top)*.5,(Piece.Z0+Piece.Z1)*.5},{.16,Piece.Top-Piece.Bottom,Piece.Z1-Piece.Z0},TEXT("Block"),true);
		Block(Rear,Rear+.16,Divide,North-.17,Tag);
	}
	else Shell(Rear,Rear+.16,Divide,North-.17,BayCoping,TEXT("Block"));
	Box({(Rear+Join)*.5,ShopRoof-.077,(South+Divide)*.5},{Join-Rear,.154,Divide-South},TEXT("Roof"),true);
	Box({(Rear+Join)*.5,BayRoof-.077,(Divide+North)*.5},{Join-Rear,.154,North-Divide},TEXT("Roof"),true);
	Box({(Rear+Join)*.5,(ShopRoof+BayCoping)*.5,Divide+.05},{Join-Rear,BayCoping-ShopRoof,.16},TEXT("Block"),true);
	Box({(Rear+Join)*.5,8.475,(South+Divide)*.5},{Join-Rear,.15,Divide-South},TEXT("Ceiling"),true);
	Box({(Rear+Join)*.5,10.15,(Divide+North)*.5},{Join-Rear,.15,North-Divide},TEXT("Roof"),true);
	// Cap the interior threshold pieces left by the cut in the original wall.
	for(int32 Index:{2,3,5})
	{
		const auto& D=Doors[Index];
		// Bridge the walk-zone seam through the wall without extending it into neighboring furniture.
		Path(D.X-.85,D.X+.85,D.Z-D.Width*.5,D.Z+D.Width*.5);
		for(int Side:{-1,1})
			DoorCubes[Index].Add(Box(DoorAt(Index,Side*(D.Width*.5+.012),1.052),{.24,2.104,.024},TEXT("PaintBrown")));
	}
	// Close the clean end of the shortened, cream-painted sales rack.
	Box({7973.425,ShopFloor+.93,AutoRackEnd-.023},{.454,1.86,.046},TEXT("ShelfCream"),true);
	// The two floors meet only at the stair. Keep its level landing clear on both sides.
	Wall(Rear+.16,7967.18,Divide-.065,Divide+.065,ShopFloor,ShopRoof);
	Wall(7968.45,Join,Divide-.065,Divide+.065,ShopFloor,ShopRoof);
	Box({7967.815,8.385,Divide},{1.27,.35,.13},TEXT("InBlock"),true);
	// Stop the high slab at the upper landing; a sloping walk profile follows the four visible treads.
	const double Run=1.16, Step=Run/4., Rise=(Bay-ShopFloor)/4.;
	for(int32 I=0;I<4;++I)
	{
		const double Z=Divide-.25+Step*I;
		const double H=(I+1)*Rise;
		Box({7967.815,ShopFloor+(H-.20)*.5,Z+Step*.5},{1.23,H+.20,Step},TEXT("ConcreteClean"),true);
	}
	const FS47Rect StairRect=ToWorldRect(7967.18,7968.45,Divide-.25,Divide+.91,Tag);
	AS47Props::AddFloor(StairRect.MinX,StairRect.MaxX,StairRect.MinZ,StairRect.MaxZ,ShopFloor+FrameY,Bay+FrameY,TEXT("z"),true,Tag);

	// The sinks and toilets reuse the original fixture interaction and water.
	Cubicle(0); Cubicle(1);
	Wall(7972.725,7972.97,StockSouth-.065,StockSouth+.065,ShopFloor,8.55);
	Wall(7967.06,7972.725,StockSouth-.065,StockSouth+.065,ShopFloor,8.55);
	Wall(Rear+.16,7966.20,StockSouth-.065,StockSouth+.065,ShopFloor,8.55);
	Wall(7968.36,7968.49,South+.17,StockSouth-.065,ShopFloor,8.55);
	DressJanitor();
	auto Panel=[this](double Z0,double Z1)
	{
		Wall(7970.55,7970.67,Z0,Z1,ShopFloor,8.55);
	};
	// Front-facing panels join the two tiled enclosures without a crawlable gap.
	Panel(South+.17,2067.24); Panel(2068.20,2070.09); Panel(2071.05,StockSouth-.065);
	for(int32 I=0;I<DoorCount;++I)
	{
		const auto& D=Doors[I];
		const bool Steel=I==4 || I==5;
		const double Width=D.Width-.026;
		for(int Side:{-1,1})
		{
			DoorCubes[I].Add(Box(DoorAt(I,Side*(D.Width*.5+.024),1.07),D.AlongX?FVector(.048,2.14,.20):FVector(.20,2.14,.048),TEXT("Galv"),true));
		}
		const double Top=I==4?ShopCoping:I==5?Bay+2.18:I==6?8.55:D.Floor+2.19;
		if(Top>D.Floor+2.12) Box({D.X,(D.Floor+2.12+Top)*.5,D.Z},D.AlongX?FVector(D.Width,Top-(D.Floor+2.12),.17):FVector(.17,Top-(D.Floor+2.12),D.Width),Steel?TEXT("Stucco"):TEXT("InBlock"),true);
		Leaves[I]=Box(DoorAt(I,0.,1.045),{.061,2.09,Width},Steel?TEXT("SteelDark"):TEXT("PaintBrown"),true);
		Grips[I]=Box(DoorAt(I,0.,1.07),{.136,.145,.075},TEXT("Chrome"));
		// EASY-USE: the door's own cubes stand for the modelled leaf and frame in a prompt trace (FS47MidnightStation::FUseTrace)
		for(UStaticMeshComponent* Own:{Leaves[I].Get(),Grips[I].Get()}) if(Own) Own->ComponentTags.AddUnique(DoorPartTag());
		for(const auto& Cube:DoorCubes[I]) if(Cube.IsValid()) Cube->ComponentTags.AddUnique(DoorPartTag());
		// MODEL-LIFT wave 2 (s47.look.GasModels.Doors): the modelled leaf and frame (doors.json, one hand per width) at the hinge point,
		// shown in place of the leaf, grip, jambs and liners only while the lift shows (hidden in game: every cube keeps its collision, and
		// the block rectangles, the hinge motion, the prompts and the brace stay the cubes')
		FString LeafMesh, FrameMesh;
		if(S47CalicheLift::DoorMeshes(I,LeafMesh,FrameMesh))
		{
			const FTransform LiftShut(FRotator(0,S47CalicheLift::DoorYaw(D.AlongX,D.Hinge,D.Swing,false),0),S47Three::ToUE(DoorAt(I,D.Hinge*D.Width*.5,0.)));
			auto* LiftLeaf=S47CalicheLift::MakePart(M->Web.Get(),S47CalicheLift::EObject::Doors,*LeafMesh,LiftShut);
			auto* LiftFrame=S47CalicheLift::MakePart(M->Web.Get(),S47CalicheLift::EObject::Doors,*FrameMesh,LiftShut);
			if(LiftLeaf && LiftFrame)
			{
				Parts.Add(LiftLeaf); Parts.Add(LiftFrame);
				LiftLeaves[I]=LiftLeaf;
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Doors,LiftLeaf);
				S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Doors,LiftFrame);
				S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Doors,Leaves[I].Get());
				S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Doors,Grips[I].Get());
				for(const auto& Cube:DoorCubes[I]) if(Cube.IsValid()) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Doors,Cube.Get());
			}
			else for(UStaticMeshComponent* Made:{LiftLeaf,LiftFrame}) if(Made) Made->DestroyComponent();
		}
		DoorState(I,false);
	}
	Sign(TEXT("RESTROOMS"),{7973.23,ShopFloor+2.21,Doors[3].Z},0,12.f);
	Sign(TEXT("STOCK  /  STAFF"),{7973.23,ShopFloor+2.21,Doors[2].Z},0,11.f);
	Sign(TEXT("PARTS  /  STAFF"),{7973.23,Bay+2.21,Doors[5].Z},0,11.f);
	Sign(TEXT("RECEIVING"),{Rear-.037,ShopFloor+2.35,Doors[4].Z},180,11.f);
	auto* DoorBox=Box({Rear-.16,ShopFloor+2.56,Doors[4].Z},{.31,.10,.32},TEXT("PaintCream"));
	auto* DoorLamp=Light(Rear-.38,Doors[4].Z,ShopFloor+2.66,4.2,245.);
	DoorLamp->SetLightColor(FLinearColor(1.,.83,.60));
	DoorLamp->SetSpecularScale(0.1f);
	ReceivingLamp=DoorLamp;
	AddTube(Hall,{7971.70,8.385,2068.21},3.8,335.);
	AddTube(Stock,{7968.52,8.385,2074.70},5.4,475.);
	AddTube(PartsRoom,{7970.62,10.045,2081.52},5.3,465.);
	AddTube(PartsRoom,{7970.54,10.045,2085.85},5.3,465.);
	AddTube(Janitor,{7967.25,8.385,2069.10},3.3,310.);
	static_assert(UE_ARRAY_COUNT(LightSwitches)==RoomCount);
	for(int32 I=0;I<RoomCount;++I)
		AddSwitch(static_cast<ERoom>(I),LightSwitches[I].At,LightSwitches[I].Inward);
	OriginalTubes();
	// Keep the center of the stockroom open so the clerk can turn with a case.
	for(double X:{7967.21,7967.95,7968.69,7969.43,7970.17,7970.91})
		for(double Z:{2072.43,2072.99})
			Box({X,ShopFloor+.78,Z},{.045,1.56,.045},TEXT("SteelDark"),true);
	for(double H:{LowerDeck,.64,StockDeck,1.46})
		Box({7969.06,ShopFloor+H,RackZ},{3.74,2.*DeckHalfThickness,.55},TEXT("Galv"),true);
	Block(7967.19,7970.94,2072.41,2073.01,Tag);
	for(int32 I=0;I<3;++I)
	{
		const double X=RackRowX(I);
		Sign(I==0?TEXT("COLA"):I==1?TEXT("CHILE CRACKERS"):TEXT("AA BATTERIES"),{X,ShopFloor+.90,RackZ+.294},90,4.6f);
	}
	// The cartons formerly perched at the sales-side opening belong on the top rack.
	for(int32 I=0; I<2; ++I)
	{
		const TCHAR* Asset=I==0
			? TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Box_02.SM_Box_02")
			: TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Box_01.SM_Box_01");
		if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,Asset))
		{
			auto* C=Part<UStaticMeshComponent>();
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FBox Bounds=Mesh->GetBoundingBox();
			const FVector At(RackRowX(I),ShopFloor+1.46+DeckHalfThickness,RackZ);
			const double Scale=.35/FMath::Max(.01,Bounds.GetSize().GetMax()*.01);
			C->SetWorldScale3D(FVector(Scale));
			C->SetWorldLocation(S47Three::ToUE(At)-FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z)*Scale);
		}
	}
	// STAFF ROOM: with the look on the staff room builds the parts room (lockers, staff side, parts store) with these rooms' parts, tag and
	// parts-room light circuit, in every mode; off, today's parts room exactly.
	if(bStaffRoom)
	{
		S47MidnightStaffRoom::FBuilder Room;
		Room.Box=[this](const FVector& At,const FVector& Size,const TCHAR* Material,bool Solid){return Box(At,Size,Material,Solid);};
		Room.Label=[this](const TCHAR* Words,const FVector& At,double Yaw,float Cm)->USceneComponent*{return Sign(Words,At,Yaw,Cm);};
		Room.Block=[this](double X0,double X1,double Z0,double Z1,const FString& Id){Block(X0,X1,Z0,Z1,FString(Tag)+TEXT(":staff-")+Id);};
		Room.Mesh=[this]{return Part<UStaticMeshComponent>();};
		Room.Tube=[this](const FVector& At,double Reach,float Lumens){AddTube(PartsRoom,At,Reach,Lumens);}; // (D320: 3A's DressTube fixture, the parts room's budget over three tubes)
		S47MidnightStaffRoom::BuildRoom(Room);
		// D320 (BACKROOMS-3A x STAFF ROOM): 3A's real shelving owns the parts store (S47MidnightStaffRoom::OwnPartsStore false): the north
		// and east racks, their goods, the south-wall extinguisher, the joists and the conduit; the staff room keeps its CORE RETURNS cage.
		// Without the shelving's meshes in this copy (A3: nothing of the prefix is made) the staff room's own racks stand there instead.
		const int32 G=Dress.Group();
		int32 Made=0;
		if(!DressPartsShared(G,Made)) S47MidnightStaffRoom::BuildPartsRacks(Room);
	}
	else DressParts();
	Dress3A(DoorBox);
	BuildEmergency(); // BACKROOMS-3A E2: in every mode, on mains until Power says otherwise
}

// ---------- BACKROOMS-3A (S47MidnightDressing): every mode, swapped live with d319's parts by s47.look.GasModels.Backroom ----------
UStaticMeshComponent* FS47MidnightBackrooms::PlaceItems(const TCHAR* Prefix,int32 Group,int32& Made)
{
	namespace SD=S47MidnightDressing;
	const TConstArrayView<SD::FItem> Items=SD::BackroomItems();
	TArray<UStaticMeshComponent*> ByIndex;
	ByIndex.SetNumZeroed(Items.Num());
	UStaticMeshComponent* Key=nullptr;
	bool bFirst=true;
	Made=0;
	const int32 PrefixLength=FCString::Strlen(Prefix);
	auto Model=[](const SD::FItem& It) { UStaticMesh* Found=SD::Mesh(It.Package); return Found || !It.Fallback ? Found : SD::Mesh(It.Fallback); };
	// A3: the prefix's first item is its key (the shelving the old parts give way to); without its mesh nothing of the prefix is made,
	// so a room is never half dressed (the old parts stay)
	const SD::FItem* First=Items.FindByPredicate([&](const SD::FItem& It) { return FCString::Strncmp(It.Id,Prefix,PrefixLength)==0; });
	if(!First || !Model(*First))
	{
		UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %s* left as d319: its key item %s has no mesh here"),Prefix,First ? First->Id : TEXT("(none)"));
		return nullptr;
	}
	for(int32 I=0;I<Items.Num();++I)
	{
		const SD::FItem& It=Items[I];
		if(FCString::Strncmp(It.Id,Prefix,PrefixLength)!=0) continue;
		UStaticMesh* Mesh=Model(It);
		SD::FBox3 Where=It.Box;
		if(It.On>=0)
		{
			// stacked: on the top of what stands under it as it was fitted (nothing under it, nothing on it)
			const UStaticMeshComponent* Under=ByIndex.IsValidIndex(It.On) ? ByIndex[It.On] : nullptr;
			if(!Under) Mesh=nullptr;
			else { const double Top=S47Three::ToThree(Under->Bounds.GetBox().Max).Y; Where.Y0=Top; Where.Y1=Top+(It.Box.Y1-It.Box.Y0); }
		}
		UStaticMeshComponent* C=Mesh ? SD::Place(M->Web.Get(),Mesh,Where,It.Dx,It.Dz,It.Fit,It.Turn) : nullptr;
		if(bFirst) { Key=C; bFirst=false; if(!C) return nullptr; } // (A3: the key does not fit: nothing of the prefix)
		if(!C) continue;
		C->ComponentTags.Add(TEXT("S47Dress3A"));
		Parts.Add(C);
		// A2: a standing item (shelving, a rack, a fridge) stops the hunter's sight, shots and the prompts as the old solid shelves did,
		// with the station's own responses, and only while it shows; the small things on it stay without collision
		if(It.bBlock) { Traceable(C); Dress.NewSolid(Group,C); } else Dress.New(Group,C);
		ByIndex[I]=C;
		++Made;
		if(It.bBlock)
		{
			// its walk block, enabled only while it shows (the old parts' blocks the other way)
			const FString Id=FString::Printf(TEXT("%s:3a:%s"),Tag,It.Id);
			M->Web->CollidersMutable(WalkArea).Add(ToWorldRect(Where.X0,Where.X1,Where.Z0,Where.Z1,Id,false));
			Dress.NewRect(Group,Id);
		}
	}
	return Key;
}
void FS47MidnightBackrooms::DressTube(ERoom Room,const FVector& At,double Reach,UStaticMeshComponent* OldBox,UStaticMeshComponent* OldLens,UPointLightComponent* OldLight)
{
	// The room's floor (three metres) and tubes: its light at the shop's own density (S47MidnightDressing::RoomLumens)
	double FloorM2=0.;
	int32 Tubes=1;
	switch(Room)
	{
	case Hall: FloorM2=(Join-7970.67)*((StockSouth-.065)-(South+.17)); break;
	case Stock: FloorM2=(Join-(Rear+.16))*((Divide-.065)-(StockSouth+.065)); break;
	case Janitor: FloorM2=(7968.36-(Rear+.16))*((StockSouth-.065)-(South+.17)); break;
	case Wash1:
	case Wash2: FloorM2=(4.31-2.31)*(6.86-4.82); break; // (the tiled enclosure inside its panels, Cubicle)
	case PartsRoom: FloorM2=(Join-(Rear+.16))*((North-.17)-(Divide+.065)); Tubes=bStaffRoomLook ? 3 : 2; break; // (D320: the staff room's table lamp is a third)
	case Shop:
	case Workshop:
	case RoomCount: break;
	}
	// D331: tone down backroom downward blowout & add subtle non-shadow-casting ceiling bounce for dark rafters/ceilings.
	const float Lumens=S47MidnightDressing::RoomLumens(FloorM2,Tubes) * 0.56f;
	const double Ceiling=At.Y>9. ? 10.075 : (At.Y>8.2 && At.Y<8.45) ? 8.40 : At.Y+.045;
	const int32 GL=Dress.Group();
	Dress.Old(GL,OldLight);
	auto* Rect=Part<URectLightComponent>();
	Rect->SetWorldLocationAndRotation(S47Three::ToUE(At.X,Ceiling-.10,At.Z),FRotator(-90.,90.,0.)); // facing down, its height along the tube (z)
	Rect->SetIntensityUnits(ELightUnits::Lumens);
	Rect->SetIntensity(Lumens);
	Rect->SetLightColor(FLinearColor(.95f,.97f,.87f)); // (gas_look.json cool.tube_colour: 1986 cool fluorescent)
	Rect->SetAttenuationRadius(float(Reach*100.));
	Rect->SetSourceWidth(14.f);
	Rect->SetSourceHeight(118.f);
	Rect->SetBarnDoorAngle(72.f);
	Rect->SetBarnDoorLength(14.f);
	Rect->SetSpecularScale(0.18f);
	Rect->SetCastShadows(true);
	Circuits[Room].Lamps.Add(Rect);
	Dress.NewLight(GL,Rect,Lumens);
	if(Room==PartsRoom || Room==Stock)
	{
		const float BounceLumens=Lumens*(Room==PartsRoom ? 0.24f : 0.14f);
		auto* Bounce=Part<UPointLightComponent>();
		Bounce->SetWorldLocation(S47Three::ToUE(At.X,Ceiling-0.42,At.Z));
		Bounce->SetAttenuationRadius(float(Reach*100.));
		Bounce->SetIntensityUnits(ELightUnits::Lumens);
		Bounce->SetIntensity(BounceLumens);
		Bounce->SetLightColor(FLinearColor(.92f,.94f,.86f));
		Bounce->SetSpecularScale(0.05f);
		Bounce->SetCastShadows(false);
		Circuits[Room].Lamps.Add(Bounce);
		Dress.NewLight(GL,Bounce,BounceLumens);
	}
	// the fixture: MODEL-LIFT wave 1's two-tube strip (as the shop's 13), its two lamps on this circuit's glow (ApplyLights)
	UStaticMesh* Strip=S47CalicheLift::Mesh(S47CalicheLift::EObject::Tubes,TEXT("SM_CalicheLift_TubeStrip"));
	UStaticMesh* Lamp=S47CalicheLift::Mesh(S47CalicheLift::EObject::Tubes,TEXT("SM_CalicheLift_TubeLamp"));
	if(!Strip || !Lamp) return;
	const int32 GF=Dress.Group();
	Dress.Old(GF,OldBox);
	Dress.Old(GF,OldLens);
	const FRotator Along(0.,S47CalicheLift::TubeYaw(TEXT("z"),TEXT("-z")),0.);
	const FVector Pivot=S47Three::ToUE(At.X,Ceiling,At.Z);
	auto Make=[&](UStaticMesh* Model,const FVector& Offset,bool bShadow)
	{
		auto* C=Part<UStaticMeshComponent>();
		C->SetStaticMesh(Model);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(bShadow);
		C->SetWorldTransform(FTransform(Along,Pivot+Along.RotateVector(Offset)));
		Dress.New(GF,C);
		return C;
	};
	Make(Strip,FVector::ZeroVector,false); // (A5: no shadow from the strip; the rect light under it is the room's only shadow caster here)
	// (tube_fixture.json lamp_in_fixture_m: 3.5 cm either side of the channel's middle, 7.5 cm under the ceiling)
	for(double Side:{-3.5,3.5}) Circuits[Room].Lenses.Add(Make(Lamp,FVector(0.,Side,-7.5),false));
}
void FS47MidnightBackrooms::DressSurface(UStaticMeshComponent* C,const FVector& At,const FVector& Size,const TCHAR* Material)
{
	const double Span=S47MidnightDressing::TileSpan(Material);
	if(!C || Span<=0. || FMath::Max3(Size.X,Size.Y,Size.Z)<1.) return;
	UMaterialInterface* Was=C->GetMaterial(0);
	if(!Was) return;
	static const TCHAR* const Params[]={TEXT("BaseColorTexture_OffsetScale"),TEXT("NormalTexture_OffsetScale"),TEXT("MetallicRoughnessTexture_OffsetScale")};
	const FName Key(Material);
	if(!TiledMaterials.Contains(Key))
	{
		// the station's materials are Interchange glTF instances (MI_Default_Opaque_DS): their texture transform is a vector each
		FLinearColor Probe;
		bool bAll=true;
		for(const TCHAR* P:Params) bAll&=Was->GetVectorParameterValue(FMaterialParameterInfo(P),Probe);
		TiledMaterials.Add(Key,bAll);
		UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: M_%s %s"),Material,bAll ? *FString::Printf(TEXT("tiled at %.2f m (its glTF texture transform)"),Span)
			: TEXT("has no glTF texture transform: its faces stay stretched (the surface wave's world-aligned master)"));
	}
	if(!TiledMaterials[Key]) return;
	const FVector4 T=S47MidnightDressing::CubeTiling(FVector(Size.X,Size.Z,Size.Y),FVector(At.X-Size.X*.5,At.Z-Size.Z*.5,At.Y-Size.Y*.5),Span);
	auto* Tiled=UMaterialInstanceDynamic::Create(Was,C);
	for(const TCHAR* P:Params) Tiled->SetVectorParameterValue(P,FLinearColor(float(T.X),float(T.Y),float(T.Z),float(T.W)));
	SurfaceMaterials.Emplace(Was); SurfaceMaterials.Emplace(Tiled);
	if(SurfaceGroup==INDEX_NONE) SurfaceGroup=Dress.Group();
	Dress.Surface(SurfaceGroup,C,0,Was,Tiled);
}
void FS47MidnightBackrooms::Dress3A(UStaticMeshComponent* DoorBox)
{
	namespace SD=S47MidnightDressing;
	int32 Made=0, Dressed=0;
	// the stockroom's cartons, hand truck, crates, calendar, notices and conduit; the hall's and the bay's extinguishers and the hall's bin
	for(const TCHAR* Prefix:{TEXT("stock-"),TEXT("hall-"),TEXT("bay-")}) { PlaceItems(Prefix,Dress.Group(),Made); Dressed+=Made; }
	// the wall pack over the receiving door, its lamp in its glass (L-11: the cream box's lamp stood 22 cm in front of it)
	{
		const int32 G=Dress.Group();
		if(UStaticMeshComponent* Pack=PlaceItems(TEXT("yard-"),G,Made))
		{
			Pack->SetCastShadow(false);
			Dress.Old(G,DoorBox);
			Dress.Old(G,ReceivingLamp.Get());
			auto* Lamp=Part<UPointLightComponent>();
			Lamp->SetWorldLocation(S47Three::ToUE(Rear-.018-.21,ShopFloor+2.50,Doors[4].Z)); // (S47ExteriorFixtures: its emitter 18.5 cm out, 3.7 cm under its middle)
			Lamp->SetAttenuationRadius(420.f);
			Lamp->SetIntensityUnits(ELightUnits::Lumens);
			Lamp->SetIntensity(245.f);
			Lamp->SetLightColor(FLinearColor(1.,.83,.60));
			Lamp->SetSpecularScale(.1f);
			Lamp->SetCastShadows(true);
			ReceivingLampNew=Lamp;
			Dress.New(G,Lamp);
			Dressed+=Made;
		}
	}
	// the service bay: calibrated downward tubes (replacing town.json's specular-heavy 170+200 lm bay lamps while Dress shows)
	// plus soft unshadowed bounces to lift the north-west USED TIRES corner and rafters without double-lighting the SW slab.
	{
		const int32 G=Dress.Group();
		struct FFill { FVector At; float Lumens; double Reach; double Barn; float Spec; };
		for(const FFill& F:{
			FFill{{7977.40,9.40,2079.90},86.f,7.5,80.,0.08f},
			FFill{{7979.60,9.40,2085.60},115.f,8.0,84.,0.10f}})
		{
			auto* Rect=Part<URectLightComponent>();
			Rect->SetWorldLocationAndRotation(S47Three::ToUE(F.At),FRotator(-90.,90.,0.));
			Rect->SetIntensityUnits(ELightUnits::Lumens);
			Rect->SetIntensity(F.Lumens);
			Rect->SetLightColor(FLinearColor(.95f,.94f,.86f));
			Rect->SetAttenuationRadius(float(F.Reach*100.));
			Rect->SetSourceWidth(16.f);
			Rect->SetSourceHeight(120.f);
			Rect->SetBarnDoorAngle(float(F.Barn));
			Rect->SetBarnDoorLength(16.f);
			Rect->SetIndirectLightingIntensity(1.2f);
			Rect->SetSpecularScale(F.Spec);
			Rect->SetCastShadows(true);
			Circuits[Workshop].Lamps.Add(Rect);
			Dress.NewLight(G,Rect,F.Lumens);
		}
		for(const FFill& BounceDef:{
			FFill{{7975.20,8.75,2086.40},42.f,6.0,0.,0.03f},
			FFill{{7979.80,9.65,2083.20},24.f,7.5,0.,0.02f}})
		{
			auto* Bounce=Part<UPointLightComponent>();
			Bounce->SetWorldLocation(S47Three::ToUE(BounceDef.At));
			Bounce->SetAttenuationRadius(float(BounceDef.Reach*100.));
			Bounce->SetIntensityUnits(ELightUnits::Lumens);
			Bounce->SetIntensity(BounceDef.Lumens);
			Bounce->SetLightColor(FLinearColor(.93f,.91f,.83f));
			Bounce->SetSpecularScale(BounceDef.Spec);
			Bounce->SetCastShadows(false);
			Circuits[Workshop].Lamps.Add(Bounce);
			Dress.NewLight(G,Bounce,BounceDef.Lumens);
		}
	}
	// (the shop's cleaner fridge: FS47StationDressing::CleanFridge, BACKROOMS-3A E3)
	UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %d dressing pieces, %d swap groups ready; back-room tubes as downward sources at %.2f lm/m2 x 0.8 (hall %.0f, stockroom %.0f, janitor %.0f, washroom %.0f, parts room 2 x %.0f lm; d319: 335, 475, 310, 175, 2 x 465 lm point lights)"),
		Dressed,Dress.ReadyGroups(),SD::ShopLumensPerM2(),SD::RoomLumens((Join-7970.67)*((StockSouth-.065)-(South+.17)),1),SD::RoomLumens((Join-(Rear+.16))*((Divide-.065)-(StockSouth+.065)),1),
		SD::RoomLumens((7968.36-(Rear+.16))*((StockSouth-.065)-(South+.17)),1),SD::RoomLumens(2.*2.04,1),SD::RoomLumens((Join-(Rear+.16))*((North-.17)-(Divide+.065)),2));
}

void FS47MidnightBackrooms::Start(US47Main* Owner)
{
	Stop();
	if(!Owner || !Owner->Web || !Owner->Player) return;
	M=Owner;
	Frame=FTransform::Identity;
	WalkArea=Road;
	if(S47CountyMap::IsCountyE(Owner->Web->GetWorld()) && !S47CountyMap::IsFuelOrigin(Owner->Web->GetWorld()))
	{
		FTransform FuelT;
		if(S47CountyMap::FindLayerTransform(Owner->Web->GetWorld(),S47CountyMap::Fuel,FuelT)) Frame=FuelT;
		WalkArea=TEXT("saro");
	}
	if(auto* Root=NewObject<USceneComponent>(Owner->Web.Get()))
	{
		Owner->Web->AddInstanceComponent(Root);
		Root->SetMobility(EComponentMobility::Movable);
		Root->SetupAttachment(Owner->Web->GetRootComponent());
		Root->RegisterComponent();
		BackRoot=Root;
	}
	Dress.Begin(Owner->Web.Get(),*WalkArea); // BACKROOMS-3A: in every mode (Tom 8 Dec: the station looks the same everywhere)
	if(!OpenOriginalWall())
	{
		UE_LOG(LogTemp,Error,TEXT("Caliche rear: station portal mesh missing or incompatible"));
		return;
	}
	for(int32 CamI=0;CamI<S47MidnightWatch::CameraCount;++CamI)
	{
		const auto& Camera=S47MidnightWatch::Camera(CamI); // s47.caliche.RearCamOutside: the housing where CAM 02 is
		const FVector Direction=(Camera.Aim-Camera.Mount).GetSafeNormal();
		const FRotator Rotation=S47Three::DirToUE(Direction).Rotation();
		Box(Camera.Mount-Direction*.24+FVector(0,.14,0),{.05,.27,.05},TEXT("Galv"));
		Box(Camera.Mount-Direction*.20,{.29,.14,.13},TEXT("SteelDark"))->SetWorldRotation(Rotation);
		Box(Camera.Mount-Direction*.06,{.08,.085,.08},TEXT("Chrome"))->SetWorldRotation(Rotation);
		Box(Camera.Mount-Direction*.015,{.015,.065,.065},TEXT("SteelDark"))->SetWorldRotation(Rotation);
	}
	BuildRear();
	Dress.Step();
	ApplyLights();
	FinishExterior();
	if(BackRoot.IsValid() && !Frame.Equals(FTransform::Identity))
	{
		auto AttachToRoot=[&](USceneComponent* C)
		{
			if(IsValid(C) && C->GetAttachParent()!=BackRoot.Get())
				C->AttachToComponent(BackRoot.Get(),FAttachmentTransformRules::KeepWorldTransform);
		};
		for(const auto& P:Parts) AttachToRoot(P.Get());
		for(const auto& P:EmergencyParts) AttachToRoot(P.Get());
		for(const auto& P:EmergencyFixtures) AttachToRoot(P.Get());
		BackRoot->SetWorldTransform(Frame);
		for(int32 I=0;I<DoorCount;++I) DoorState(I,IsOpen(I));
	}
	ClearGroundCover();
}

void FS47MidnightBackrooms::Power(bool On)
{
	HasPower=On;
	ApplyLights();
	SetEmergency(On);
}
void FS47MidnightBackrooms::ApplyLights()
{
	// gasInsideTubes in town.json supplies the factory lighting and the original storefront.
	constexpr uint32 ShopLamps=0b001001111111u, WorkshopLamps=0b000110000000u;
	const bool ShopOn=Circuits[Shop].On, WorkshopOn=Circuits[Workshop].On;
	// BACKROOMS-3A: when Dress3A's bay fixtures show, mask town.json's specular-heavy bay lamps (7 & 8) so the SW floor is not double-lit,
	// while keeping gasInsideTubes LitLevel and tube glass glow for outages and CircuitMatchesForTest.
	const bool bDressWorkshop=Dress.Shows();
	AS47Props::SetLitLampMask(TEXT("gasInsideTubes"),(ShopOn?0u:ShopLamps)|((WorkshopOn && !bDressWorkshop)?0u:WorkshopLamps),ShopOn && WorkshopOn);
	if(ReceivingLamp.IsValid()) ReceivingLamp->SetVisibility(HasPower);
	if(ReceivingLampNew.IsValid()) ReceivingLampNew->SetVisibility(HasPower);
	for(int32 I=0;I<RoomCount;++I)
	{
		auto& C=Circuits[I];
		const bool Lit=HasPower && C.On;
		if(auto* Toggle=C.Toggle.Get())
		{
			FRotator Pose=Frame.InverseTransformRotation(Toggle->GetComponentRotation().Quaternion()).Rotator();
			Pose.Pitch=C.On ? 21. : -21.;
			Toggle->SetWorldRotation((Frame.GetRotation()*Pose.Quaternion()).Rotator());
		}
		for(auto L:C.Lamps) if(L.IsValid()) L->SetVisibility(Lit);
		if(I==Shop || I==Workshop)
		{
			for(auto T:C.Lenses) if(T.IsValid()) T->SetVisibility(Lit && ShopOn!=WorkshopOn);
		}
		else
		{
			auto* Material=Finish(Lit?TEXT("InTube"):TEXT("InTubeDead"));
			for(auto T:C.Lenses) if(T.IsValid()) T->SetMaterial(0,Material);
		}
	}
}
// TAKE-FX (S47MidnightTakeFx.h): the taking's hold on the back rooms' light, given back exactly; inert until asked.
void FS47MidnightBackrooms::TakeLights(double K,bool bBattery)
{
	K=FMath::IsFinite(K) ? FMath::Clamp(K,0.,1.) : 1.;
	const bool bRelease=K>=.999 && !bBattery;
	if(bRelease && !bTakeHeld) return;
	const ERoom Back[]={Hall,Stock,PartsRoom,Janitor,Wash1,Wash2};
	if(!bTakeHeld)
	{
		TakeLamps.Reset();
		const auto Hold=[this](ULocalLightComponent* L){ if(L) TakeLamps.Add({L,L->Intensity,L->Intensity}); };
		for(ERoom R:Back) for(const auto& L:Circuits[R].Lamps) Hold(L.Get());
		Hold(ReceivingLamp.Get()); Hold(ReceivingLampNew.Get());
		bTakeHeld=true; bTakeBattery=false; bTakeDead=false;
	}
	for(FTakeLamp& Held:TakeLamps)
	{
		ULocalLightComponent* L=Held.Lamp.Get();
		if(!L) continue;
		// (changed by something else since the last frame, a dressing swap: that is its own intensity now)
		if(!FMath::IsNearlyEqual(L->Intensity,Held.Set,.01f)) Held.Was=L->Intensity;
		const float Want=bRelease ? Held.Was : float(Held.Was*K);
		if(!FMath::IsNearlyEqual(L->Intensity,Want,.005f)) L->SetIntensity(Want);
		Held.Set=Want;
	}
	const bool bDead=!bRelease && K<.2;
	if(bDead!=bTakeDead)
	{
		bTakeDead=bDead;
		// only the back rooms' own glass, as ApplyLights would set it (never the shop-wide tube mask, per blip)
		for(ERoom R:Back)
		{
			auto* Glass=Finish(!bDead && HasPower && Circuits[R].On ? TEXT("InTube") : TEXT("InTubeDead"));
			for(auto T:Circuits[R].Lenses) if(T.IsValid()) T->SetMaterial(0,Glass);
		}
	}
	const bool bBatt=!bRelease && bBattery;
	if(bBatt!=bTakeBattery) { bTakeBattery=bBatt; SetEmergency(bBatt ? false : HasPower); }
	if(bRelease) { TakeLamps.Reset(); bTakeHeld=false; }
}
bool FS47MidnightBackrooms::TakeTubeNear(const FVector& AtUE,FVector& OutUE) const
{
	double Best=TNumericLimits<double>::Max();
	const auto Try=[&](const ULocalLightComponent* L)
	{
		if(!L) return;
		const FVector P=L->GetComponentLocation();
		const double D=FVector::DistSquared(P,AtUE);
		if(D<Best) { Best=D; OutUE=P; }
	};
	for(ERoom R:{Hall,Stock,PartsRoom,Janitor,Wash1,Wash2}) for(const auto& L:Circuits[R].Lamps) Try(L.Get());
	Try(ReceivingLamp.Get()); Try(ReceivingLampNew.Get());
	return Best<TNumericLimits<double>::Max();
}
void FS47MidnightBackrooms::TakeLoose(const FVector& AtUE,double RadiusCm,double MaxRadiusCm,int32 Max,TArray<TWeakObjectPtr<UStaticMeshComponent>>& Out) const
{
	Out.Reset();
	if(Max<=0) return;
	TSet<const USceneComponent*> Fixed;
	const auto Keep=[&Fixed](const USceneComponent* C){ if(C) Fixed.Add(C); };
	for(int32 I=0;I<DoorCount;++I)
	{
		Keep(Leaves[I].Get()); Keep(Grips[I].Get()); Keep(LiftLeaves[I].Get());
		for(const auto& C:DoorCubes[I]) Keep(C.Get());
	}
	for(const auto& C:Fixtures) Keep(C.Get());
	for(const auto& C:Water) Keep(C.Get());
	Keep(RackMop.Get());
	for(const FCircuit& C:Circuits) { Keep(C.Switch.Get()); Keep(C.Toggle.Get()); for(const auto& L:C.Lenses) Keep(L.Get()); }
	for(const auto& C:EmergencyFixtures) Keep(C.Get());
	for(const auto& C:EmergencyParts) Keep(C.Get());
	for(const auto& C:EmergencyLights) Keep(C.Get());
	for(const auto& C:JanShelf319) Keep(C.Get());
	for(const auto& C:JanShelf3A) Keep(C.Get());
	struct FNear { UStaticMeshComponent* C; double D; };
	TArray<FNear> Near;
	for(const auto& Part:Parts)
	{
		UStaticMeshComponent* C=Cast<UStaticMeshComponent>(Part.Get());
		if(!C || C->IsA<UInstancedStaticMeshComponent>() || !C->GetStaticMesh() || !C->IsVisible() || C->bHiddenInGame || C->Mobility!=EComponentMobility::Movable) continue;
		if(Fixed.Contains(C) || C->ComponentHasTag(DoorPartTag())) continue;
		const FBoxSphereBounds B=C->Bounds;
		if(B.SphereRadius<3. || B.SphereRadius>MaxRadiusCm) continue;
		if(B.Origin.Z<AtUE.Z-20. || B.Origin.Z>AtUE.Z+200.) continue;
		const double D=FVector::Dist2D(B.Origin,AtUE);
		if(D>RadiusCm) continue;
		Near.Add({C,D});
	}
	Near.Sort([](const FNear& A,const FNear& B){ return A.D<B.D; });
	for(int32 I=0;I<Near.Num() && Out.Num()<Max;++I) Out.Add(Near[I].C);
}
void FS47MidnightBackrooms::Stop()
{
	if(bTakeHeld) TakeLights(1.,false); // TAKE-FX: the lamps, the glass and the heads back before anything goes
	StopEmergency();
	JanitorSwap.End(); // (MODELS5: before Dress, so the 3A shelving is the Dress swap's again)
	if(JanApplied>=2) { JanApplied=-1; bJanShelfNew=false; StepJanitor(); }
	JanShelf319.Reset(); JanShelf3A.Reset(); JanShelf3ACollision.Reset(); JanShelfRect.Reset(); bJanShelfNew=false; JanApplied=-1;
	Dress.End(); // (BACKROOMS-3A: every old part as it was)
	SurfaceGroup=INDEX_NONE; TiledMaterials.Reset(); SurfaceMaterials.Reset();
	RestoreGroundCover();
	if(M.IsValid() && M->Web)
	{
		auto Ours=[](const FS47Rect& R){return R.Id.StartsWith(Tag);};
		M->Web->ZonesMutable(WalkArea).RemoveAll(Ours); M->Web->CollidersMutable(WalkArea).RemoveAll(Ours);
		AS47Props::RemoveFloors(Tag);
	}
	RestoreOriginalWall();
	S47MidnightStaffRoom::Forget(); // STAFF ROOM
	for(int32 I=Parts.Num()-1;I>=0;--I) if(Parts[I].IsValid()) Parts[I]->DestroyComponent();
	Parts.Reset(); OpenDoors=0; MirroredWater=0; LatchedDoors=0;
	if(BackRoot.IsValid()) { BackRoot->DestroyComponent(); BackRoot.Reset(); }
	Frame=FTransform::Identity; WalkArea=Road;
	for(auto& Cubes:DoorCubes) Cubes.Reset(); // (MODEL-LIFT wave 2: the next night's BuildRear lists its own)
	if(M.IsValid()) AS47Props::SetLitLampMask(TEXT("gasInsideTubes"),0u,true);
	for(auto& C:Circuits) C=FCircuit{};
	ReceivingLamp.Reset(); ReceivingLampNew.Reset(); HasPower=true;
	for(double& Time:FlowTime) Time=0.;
	M.Reset();
}
double FS47MidnightBackrooms::LowerShelfOffset() { return LowerDeck-StockDeck; }
bool FS47MidnightBackrooms::DressCheck(const TCHAR* Mode,TArray<FString>& Lines) const
{
	// BACKROOMS-3A tests: the rooms of this mode are dressed (both switches as they stand), the emergency lamps are there, and no walk
	// point of the rooms (every Anchor, the light switches' stands, the hunter's stands at each door) stands in an enabled new walk block
	namespace SD=S47MidnightDressing;
	bool bOk=true;
	auto Check=[&](bool bPass,const FString& What) { Lines.Add(FString::Printf(TEXT("%s backrooms 3a (%s): %s"),bPass?TEXT("PASS"):TEXT("FAIL"),Mode,*What)); bOk&=bPass; };
	const bool bBackroom=SD::Wanted(SD::EPart::Backroom), bEmergency=SD::Wanted(SD::EPart::Emergency);
	Check(!bBackroom || (Dress.Shows() && Dress.NewParts()>0),FString::Printf(TEXT("the dressing shows with .Backroom on (%d new parts in %d of its groups)"),Dress.NewParts(),Dress.ReadyGroups()));
	Check(EmergencyFixtures.Num()==10 && (!bEmergency || (EmergencySwap.Shows() && EmergencyUnitCount()==5)),
		FString::Printf(TEXT("five emergency lamps (%d d319 parts, %d wall units)"),EmergencyFixtures.Num(),EmergencyUnitCount()));
	Check(EmergencyMatches(HasPower),FString::Printf(TEXT("the emergency lamps follow the power (%s)"),HasPower?TEXT("mains: cones off, charge lamp lit"):TEXT("cut: cones on")));
	if(!M.IsValid() || !M->Web) { Check(false,TEXT("the web is there")); return bOk; }
	TArray<TPair<FString,FVector2D>> Points;
	TArray<FName> Keys;
	for(const auto& Switch:LightSwitches) Keys.Add(Switch.Name);
	for(const TCHAR* K:{TEXT("BackShopApproach"),TEXT("BackHall"),TEXT("BackReceivingApron"),TEXT("BackBay"),TEXT("BackBend"),TEXT("BackRampLow"),
		TEXT("BackRampHigh"),TEXT("BackEntry"),TEXT("BackYard"),TEXT("BackAisle"),TEXT("BackStockCola"),TEXT("BackStockCrackers"),TEXT("BackStockBatteries"),
		TEXT("BackExit"),TEXT("BackStaffDoor"),TEXT("BackCustomerEntry"),TEXT("BackPartsDoor"),TEXT("BackDoor1"),TEXT("BackDoor2"),TEXT("BackToilet1"),TEXT("BackToilet2")})
		Keys.Add(K);
	// D320 (STAFF ROOM): with the room built, its stands too (not the places inside the locker, on the seats, the lamp or out in the yard)
	if(bStaffRoomLook)
		for(const FName& K:S47MidnightStaffRoom::AnchorNames())
		{
			const FString Name=K.ToString();
			if(Name==TEXT("StaffLockerInside") || Name==TEXT("StaffReliefChair") || Name==TEXT("StaffWindowChair") || Name==TEXT("StaffLamp") || Name==TEXT("StaffWindowOutside")) continue;
			Keys.AddUnique(K);
		}
	for(const FName& K:Keys) { FVector Stand,Aim; if(Anchor(K,Stand,Aim)) Points.Emplace(K.ToString(),FVector2D(Stand.X,Stand.Z)); }
	for(int32 I=0;I<DoorCount;++I) { FVector2D Out,In; HunterStands(I,Out,In); Points.Emplace(FString::Printf(TEXT("hunter out %d"),I),Out); Points.Emplace(FString::Printf(TEXT("hunter in %d"),I),In); }
	// the new walk blocks: 3A's by a body's 0.25 m, the staff room's (and its fallback racks') by the 0.2 m its own self-test keeps
	constexpr double Body=.25, StaffBody=.2;
	TArray<FString> Blocked;
	for(const FS47Rect& R:M->Web->CollidersMutable(WalkArea))
	{
		const bool b3A=R.Id.Contains(TEXT(":3a:")), bStaff=R.Id.Contains(TEXT(":staff-"));
		if(!R.bEnabled || (!b3A && !bStaff)) continue;
		const double Gap=b3A ? Body : StaffBody;
		for(const auto& P:Points)
		{
			const FVector2D W=ToWorldXZ(P.Value.X,P.Value.Y);
			if(W.X>R.MinX-Gap && W.X<R.MaxX+Gap && W.Y>R.MinZ-Gap && W.Y<R.MaxZ+Gap) Blocked.Add(P.Key+TEXT(" in ")+R.Id);
		}
	}
	Check(Blocked.IsEmpty(),FString::Printf(TEXT("%d walk points clear of the new walk blocks by %.2f m (the staff room's by %.2f m)%s%s"),Points.Num(),Body,StaffBody,Blocked.IsEmpty()?TEXT(""):TEXT(": "),*FString::Join(Blocked,TEXT(", "))));
	return bOk;
}
bool FS47MidnightBackrooms::Anchor(FName Key,FVector& Stand,FVector& Aim)
{
	if(S47MidnightStaffRoom::Anchor(Key,Stand,Aim)) return true; // STAFF ROOM: StaffTimeClock, StaffBoard ... (the routes' StandAt)
	for(const auto& Switch:LightSwitches)
	{
		if(Key!=FName(Switch.Name)) continue;
		Aim=Switch.At;
		Stand=Aim+Switch.Inward*.72;
		Stand.Y=Switch.Floor;
		return true;
	}
	struct FWalkMark {const TCHAR* Id; FVector At;};
	static const FWalkMark Route[]={
		{TEXT("BackShopApproach"),{7974.28,ShopFloor,2067.48}},{TEXT("BackHall"),{7971.62,ShopFloor,2069.08}},
		{TEXT("BackReceivingApron"),{7963.42,ShopFloor,2076.00}},
		{TEXT("BackBay"),{7978.60,Bay,2083.90}},{TEXT("BackBend"),{7974.44,Bay,2084.48}},
		{TEXT("BackRampLow"),{7967.82,ShopFloor,2077.26}},{TEXT("BackRampHigh"),{7967.82,Bay,2079.08}},
		{TEXT("BackEntry"),{7970.88,Bay,2084.48}},{TEXT("BackYard"),{7963.42,ShopFloor,2076.00}},
		{TEXT("BackAisle"),{7970.90,Bay,2084.48}}};
	for(const FWalkMark& Mark:Route) if(Key==FName(Mark.Id)) {Stand=Mark.At; Aim=Stand+FVector(0,1.1,0); return true;}
	const FName Stock[]={TEXT("BackStockCola"),TEXT("BackStockCrackers"),TEXT("BackStockBatteries")};
	for(int32 I=0;I<3;++I) if(Key==Stock[I])
	{
		const double X=RackRowX(I);
		Stand={X,ShopFloor,2074.20}; Aim={X,ShopFloor+StockDeck+DeckHalfThickness,RackZ}; return true;
	}
	auto DoorMark=[&](int32 I,double Delta)
	{
		const auto& D=Doors[I];
		Stand={D.X+Delta,D.Floor,D.Z}; Aim=DoorAt(I,0.,1.07);
		return true;
	};
	if(Key==TEXT("BackExit") || Key==TEXT("BackGoodsDoor") || Key==TEXT("ServiceYardExit")) return DoorMark(4,1.00);
	if(Key==TEXT("BackStaffDoor")) return DoorMark(2,1.17);
	if(Key==TEXT("BackCustomerEntry")) return DoorMark(3,1.10);
	if(Key==TEXT("BackPartsDoor")) return DoorMark(5,1.12);
	for(int32 I=0;I<2;++I)
	{
		auto Is=[&](const TCHAR* Stem){return Key==FName(*FString::Printf(TEXT("%s%d"),Stem,I+1));};
		if(Is(TEXT("BackDoor"))) {Stand=Room(I,1.48,0,5.70); Aim=Room(I,2.27,1.07,5.70); return true;}
		Stand=Room(I,3.16,0,5.73);
		if(Is(TEXT("BackToilet"))) {Aim=Room(I,3.98,.43,5.35); return true;}
		if(Is(TEXT("BackBasin"))) {Aim=Room(I,2.98,.84,4.83); return true;}
		if(Is(TEXT("BackPaper"))) {Aim=Room(I,3.92,.72,4.91); return true;}
	}
	return false;
}
