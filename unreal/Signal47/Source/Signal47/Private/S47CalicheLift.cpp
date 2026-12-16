#include "S47CalicheLift.h"
#include "S47CountyMap.h"
#include "S47OneStation.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "StaticMeshResources.h"
#include "S47FxPass.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47MidnightShift.h"
#include "S47MidnightStaffRoom.h" // SIGNS: the neon clock keeps the staff room clock's time
#include "S47MidnightStation.h" // MODELS5 review: VisibleSurface for the ice box's handle
#include "S47Props.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47CalicheLift, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47CalicheLiftLocal
{
	using S47CalicheLift::EObject;
	constexpr int32 NumObjects = int32(EObject::Count);
	const TCHAR* MasterName = TEXT("s47.look.GasModels");
	const TCHAR* StationId = TEXT("gasStation");
	const TCHAR* TubesId = TEXT("gasInsideTubes");
	const TCHAR* CanopyTubesId = TEXT("gasCanopyTubes");
	const TCHAR* FrontDoorId = TEXT("gasDoor");
	const TCHAR* OldSignId = TEXT("gasSignFaces"); // SIGNS: the old pole sign's lit faces (SM_CalicheRoadNeon) and its two red lights
	const TCHAR* LiftRoot = TEXT("/Game/CalicheService/Lift");
	const TCHAR* StationRoot = TEXT("/Game/CalicheService");

	struct FRow { const TCHAR* Name; const TCHAR* Config; const TCHAR* Folder; bool bBaked; bool bWave2 = false; bool bNew = false; bool bOptionalOld = false; };
	// (in EObject's order; the self-test checks each config's own "cvar" against these names)
	const FRow Rows[NumObjects] = {
		{ TEXT("Checkout"), TEXT("checkout_kit"), TEXT("CheckoutKit"), false },
		{ TEXT("Counter"), TEXT("counter"), TEXT("Counter"), true },
		{ TEXT("Gondola"), TEXT("gondola"), TEXT("Gondola"), true },
		{ TEXT("Cooler"), TEXT("cooler_wall"), TEXT("CoolerWall"), true },
		{ TEXT("Tubes"), TEXT("tube_fixture"), TEXT("TubeFixture"), true },
		{ TEXT("YardBin"), TEXT("yard_bin"), TEXT("YardBin"), false },
		{ TEXT("Canopy"), TEXT("canopy"), TEXT("Canopy"), true, true },
		{ TEXT("Doors"), TEXT("doors"), TEXT("Doors"), true, true },
		{ TEXT("Goods"), TEXT("goods"), TEXT("Goods"), true, true },
		{ TEXT("Pumps"), TEXT("pump_island"), TEXT("PumpIsland"), true, true },
		// MODELS5 (wave 5): baked as wave 2's (stripped only where the own old part is imported); the ice box is new (no old part)
		{ TEXT("CarLift"), TEXT("car_lift"), TEXT("CarLift"), true, true },
		{ TEXT("SodaMachine"), TEXT("soda_machine"), TEXT("SodaMachine"), true, true },
		{ TEXT("ShopKit"), TEXT("janitor_kit"), TEXT("JanitorKit"), true, true },
		{ TEXT("IceBox"), TEXT("ice_box"), TEXT("IceBox"), false, false, true },
		{ TEXT("BayKit"), TEXT("bay_kit"), TEXT("BayKit"), true, true },
		// SIGNS-20261208 (wave 6): the neon signs new (no old part); the shop front and the station's signs baked as wave 2's
		{ TEXT("NeonSigns"), TEXT("neon_signs"), TEXT("NeonSigns"), false, false, true },
		// (SIGNS review: their old parts optional, so a station stripped before wave 6 still opens with the 12 older sets; Step traces it)
		{ TEXT("StoreFront"), TEXT("storefront"), TEXT("StoreFront"), true, true, false, true },
		{ TEXT("StationSigns"), TEXT("station_signs"), TEXT("StationSigns"), true, true, false, true },
	};
	const FRow& RowOf(EObject O) { return Rows[FMath::Clamp(int32(O), 0, NumObjects - 1)]; }

	TAutoConsoleVariable<float> CvCheckout(TEXT("s47.look.GasModels.Checkout"), 1.f,
		TEXT("MODEL-LIFT A (times s47.look.GasModels): the Night Shift counter-top kit (pad and scanner window, scanner beam, card reader, cashier display, pistol tray) as modelled meshes (/Game/CalicheService/Lift/CheckoutKit) instead of cubes; live; 0: the cubes exactly as d312. Needs the import."));
	TAutoConsoleVariable<float> CvCounter(TEXT("s47.look.GasModels.Counter"), 1.f,
		TEXT("MODEL-LIFT B (times s47.look.GasModels): the shop counter and its three candy racks as a modelled mesh; live; 0: the station's own counter (SM_CalicheOld_Counter on the stripped station). Needs the strip pass and the import."));
	TAutoConsoleVariable<float> CvGondola(TEXT("s47.look.GasModels.Gondola"), 1.f,
		TEXT("MODEL-LIFT C (times s47.look.GasModels): the three steel gondola runs as modelled meshes; the baked goods stay; live; 0: the station's own shelves. Needs the strip pass and the import."));
	TAutoConsoleVariable<float> CvCooler(TEXT("s47.look.GasModels.Cooler"), 1.f,
		TEXT("MODEL-LIFT D (times s47.look.GasModels): the four-door cooler wall (case, doors, wire shelves) as modelled meshes; the bottles stay; live; 0: the station's own cooler. Needs the strip pass and the import."));
	TAutoConsoleVariable<float> CvTubes(TEXT("s47.look.GasModels.Tubes"), 1.f,
		TEXT("MODEL-LIFT E (times s47.look.GasModels): the 13 ceiling fixtures as modelled two-tube strips, their tubes on gasInsideTubes' own glow materials; live; 0: the station's own white channels. Needs the strip pass and the import."));
	TAutoConsoleVariable<float> CvYardBin(TEXT("s47.look.GasModels.YardBin"), 1.f,
		TEXT("MODEL-LIFT F (times s47.look.GasModels): the Night Shift yard hopper and its hinged lid as modelled meshes instead of 13 cubes; live; 0: the cubes exactly as d312. Needs the import."));
	TAutoConsoleVariable<float> CvCanopy(TEXT("s47.look.GasModels.Canopy"), 1.f,
		TEXT("MODEL-LIFT J, wave 2 (times s47.look.GasModels): the forecourt canopy (deck, fascia with its two sign boxes, columns, eight fixtures, their lenses on gasCanopyTubes' own glow) as modelled meshes; live; 0: the station's own canopy (SM_CalicheOld_Canopy) and gasCanopyTubes as before. Needs the wave-2 strip pass and the import."));
	TAutoConsoleVariable<float> CvDoors(TEXT("s47.look.GasModels.Doors"), 1.f,
		TEXT("MODEL-LIFT H, wave 2 (times s47.look.GasModels): the shop's front door and frame and the seven back-room doors as modelled leaves and frames; the blocks, hinges, prompts and the brace as before; live; 0: the old door, the station's own frame and the cube doors. Needs the wave-2 strip pass and the import."));
	TAutoConsoleVariable<float> CvGoods(TEXT("s47.look.GasModels.Goods"), 1.f,
		TEXT("MODEL-LIFT G, wave 2 (times s47.look.GasModels): the stocked sections' real counts as modelled units on the modelled gondola caps and cooler shelf (only while .Gondola and .Cooler show), the section cartons modelled; live; 0: the station's baked goods (SM_CalicheOld_Goods) and today's packages. Needs the wave-2 strip pass and the import."));
	TAutoConsoleVariable<float> CvPumps(TEXT("s47.look.GasModels.Pumps"), 1.f,
		TEXT("MODEL-LIFT I, wave 2 (times s47.look.GasModels): the pump island, its dispensers (the second DIESEL), hoses, nozzles and kit as modelled meshes; the REGULAR pump only where the station has it (not beside Freeform's own pump); live; 0: the station's own island and pumps. Needs the wave-2 strip pass and the import."));
	TAutoConsoleVariable<float> CvCarLift(TEXT("s47.look.GasModels.CarLift"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the service bay's two-post lift as modelled columns, carriages, rams, arms, overhead and power unit (VANTREL TP-7); on some Night Shift nights and some days in the other modes a car from the game's own set stands raised on it (its lift points measured from the car's mesh); live; 0: the station's own blue lift (SM_CalicheOld_CarLift), no car. Needs the wave-5 strip pass and the import."));
	TAutoConsoleVariable<float> CvSodaMachine(TEXT("s47.look.GasModels.SodaMachine"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the forecourt's soda machine (FIZZ COLA) modelled, its lit panel following the shop's power; live; 0: the station's own red box (SM_CalicheOld_SodaMachine). Needs the wave-5 strip pass and the import."));
	TAutoConsoleVariable<float> CvShopKit(TEXT("s47.look.GasModels.ShopKit"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the shop's extinguisher on its bracket, the FIRE EXTINGUISHER sign and the mop bucket with wringer by the stair modelled, the bucket's water tinted by Night Shift's mop water; live; 0: the station's own (SM_CalicheOld_ShopKit). Needs the wave-5 strip pass and the import."));
	TAutoConsoleVariable<float> CvIceBox(TEXT("s47.look.GasModels.IceBox"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: an outdoor ice box (BLUE NORTHER) on the shop's front wall between the stair and the night window, its doors opened by a use; live; 0: no ice box, as before. Needs the import."));
	TAutoConsoleVariable<float> CvBayKit(TEXT("s47.look.GasModels.BayKit"), 1.f,
		TEXT("MODELS5 (times s47.look.GasModels), every mode: the service bay's loose kit modelled (two oil drums with pump and rag, drain pan, oil caddy, rags bin, tyre rack with tyres, wheel balancer, jack stands, creeper, the pegboards' tools and belts) and the EastWing bench, three pegboards, wall tools, tool chest, tyre stack, floor jack, compressor and hose reel in place of the station's own bench, boards, chest, tyres, drum and compressor; live; 0: the station's own (SM_CalicheOld_BayKit). Needs the wave-5 strip pass and the import."));
	TAutoConsoleVariable<float> CvNeonSigns(TEXT("s47.look.GasModels.NeonSigns"), 1.f,
		TEXT("SIGNS-20261208 (times s47.look.GasModels), every mode: seven 1980s neon signs (ARROYO LAGER, YUCCA LIGHT, PALOMINO, OPEN in the front window; COLD BEER, the cactus, ICE over the cooler wall), the neon clock on the game's own time, the lit beer sign, the cigarette price list, the door's stickers, the I.D. notice and the height strip; each tube colour on the shop's power (dark at a power cut), one or two tubes stuttering now and then, a faint coloured light per sign and colour; the window signs only with .StoreFront; live; 0: none, as before. Needs the import."));
	TAutoConsoleVariable<float> CvStoreFront(TEXT("s47.look.GasModels.StoreFront"), 1.f,
		TEXT("SIGNS-20261208 (times s47.look.GasModels), every mode: the shop's front window as a 1980s aluminium shop front (five bays, sign-painted transoms, the night window's pay sash that a knock raises a hand's width, the folded scissor gate, the door's transom and guard), its glass mirrored at night with the station's own (L-12); live; 0: the station's own white frame (SM_CalicheOld_StoreFront). Needs the wave-6 strip pass and the import."));
	TAutoConsoleVariable<float> CvStationSigns(TEXT("s47.look.GasModels.StationSigns"), 1.f,
		TEXT("SIGNS-20261208 (times s47.look.GasModels), every mode: the station's signs: the roadside MESA pole sign with the day's prices and letter board and its flashing arrow, the CALICHE MOTOR SERVICE board on the awning with four gooseneck lamps, the bay's wall sign and the forecourt's small signs; the old GAS / DIESEL faces and their red lights off; live; 0: the old pole sign (SM_CalicheOld_StationSigns and gasSignFaces) as before. Needs the wave-6 strip pass and the import."));
	TAutoConsoleVariable<float>& SwitchOf(EObject O)
	{
		switch (O)
		{
		case EObject::Checkout: return CvCheckout;
		case EObject::Counter: return CvCounter;
		case EObject::Gondola: return CvGondola;
		case EObject::Cooler: return CvCooler;
		case EObject::Tubes: return CvTubes;
		case EObject::YardBin: return CvYardBin;
		case EObject::Canopy: return CvCanopy;
		case EObject::Doors: return CvDoors;
		case EObject::Goods: return CvGoods;
		case EObject::Pumps: return CvPumps;
		case EObject::CarLift: return CvCarLift;
		case EObject::SodaMachine: return CvSodaMachine;
		case EObject::ShopKit: return CvShopKit;
		case EObject::IceBox: return CvIceBox;
		case EObject::BayKit: return CvBayKit;
		case EObject::NeonSigns: return CvNeonSigns;
		case EObject::StoreFront: return CvStoreFront;
		case EObject::StationSigns: return CvStationSigns;
		case EObject::Count: break;
		}
		return CvCheckout;
	}

	// The master, registered with the module (no other module makes it), so a value given on the command line or in an ini before the
	// first frame is not lost
	TAutoConsoleVariable<float> CvMaster(TEXT("s47.look.GasModels"), 1.f,
		TEXT("MODEL-LIFT (MODEL-PLAN.md, night 7-8 Dec): the Caliche shop's and yard's modelled objects, master 0..1, each object its own s47.look.GasModels.<Name> (Checkout, Counter, Gondola, Cooler, Tubes, YardBin; wave 2: Canopy, Doors, Goods, Pumps); live; 0: every object exactly as d312 (the baked four as the station's own faces; the stripped station only when the master was on as the night opened). Without the import nothing changes."));
	IConsoleVariable* Master() { return CvMaster.AsVariable(); }
	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }

	// ---- the files ----
	FString ConfigPath(EObject O) { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("caliche_lift") / (FString(RowOf(O).Config) + TEXT(".json")); }
	TSharedPtr<FJsonObject> ReadJson(EObject O, FString& Error)
	{
		FString Text;
		TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(Text, *ConfigPath(O))) { Error = FString::Printf(TEXT("no Config/Props/caliche_lift/%s.json"), RowOf(O).Config); return nullptr; }
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) { Error = FString::Printf(TEXT("%s.json does not read"), RowOf(O).Config); return nullptr; }
		return J;
	}
	// Each config read once (they do not change while the game runs); a missing one stays missing
	struct FConfigRead { bool bRead = false; TSharedPtr<FJsonObject> J; FString Error; };
	const TSharedPtr<FJsonObject>& Config(EObject O, FString* Error = nullptr)
	{
		static FConfigRead Read[NumObjects];
		FConfigRead& R = Read[FMath::Clamp(int32(O), 0, NumObjects - 1)];
		if (!R.bRead) { R.bRead = true; R.J = ReadJson(O, R.Error); }
		if (Error) *Error = R.Error;
		return R.J;
	}
	bool Nums(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, int32 N, double* Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!J.IsValid() || !J->TryGetArrayField(Key, A) || !A || A->Num() != N) return false;
		for (int32 I = 0; I < N; ++I)
		{
			double D = 0;
			if (!(*A)[I].IsValid() || !(*A)[I]->TryGetNumber(D) || !FMath::IsFinite(D)) return false;
			Out[I] = D;
		}
		return true;
	}
	bool Vec(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, FVector& Out) { double D[3]; if (!Nums(J, Key, 3, D)) return false; Out = FVector(D[0], D[1], D[2]); return true; }
	double Num(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, double Default) { double D = 0; return J.IsValid() && J->TryGetNumberField(Key, D) && FMath::IsFinite(D) ? D : Default; }
	FString Str(const TSharedPtr<FJsonObject>& J, const TCHAR* Key) { FString S; if (J.IsValid()) J->TryGetStringField(Key, S); return S; }
	TSharedPtr<FJsonObject> Obj(const TSharedPtr<FJsonObject>& J, const TCHAR* Key) { const TSharedPtr<FJsonObject>* O = nullptr; return J.IsValid() && J->TryGetObjectField(Key, O) && O ? *O : nullptr; }
	TArray<TSharedPtr<FJsonObject>> Objs(const TSharedPtr<FJsonObject>& J, const TCHAR* Key)
	{
		TArray<TSharedPtr<FJsonObject>> Out;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (J.IsValid() && J->TryGetArrayField(Key, A) && A)
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TSharedPtr<FJsonObject>* E = nullptr;
				if (V.IsValid() && V->TryGetObject(E) && E && E->IsValid()) Out.Add(*E);
			}
		return Out;
	}

	// A placed lift mesh of a baked object, its world transform in Unreal cm
	struct FPlace
	{
		FString Mesh, Id, Glass; // Glass: the lamp's glow slot (M_InTube, M_InTubeDead, M_InTubeFlicker), empty for any other part
		FTransform World = FTransform::Identity;
		FVector Three = FVector::ZeroVector; // the pivot in three metres (for the log and the self-test)
		bool bCollide = false, bTint = false;
		FLinearColor Tint = FLinearColor::White;
		// wave 2: what the part is beyond a placed mesh
		// MODELS5: the car lift's moving parts (carriage and ram follow the raise, arm and its extension swing to the car's points: Index
		// the arm 0..3 AE, AW, BW, BE), the soda machine's lit panel, the bucket's water, the ice box's doors (Index 0 left, 1 right)
		enum class ERole : uint8 { Mesh, NeedOnly, FrontLeaf, CanopyLamp, Hose, AwningStrip, LiftCarriage, LiftRam, LiftArm, LiftArmExt, SodaPanel, MopWater, IceDoor,
			// BayKit: an EastWing model placed by its bounds against a wall (Index: 0 free floor, 1 west wall, 2 north, 3 east, 4 on a pegboard's
			// front), and a modelled piece that hangs on a pegboard's face (moved onto the face as measured)
			EastWing, PegHung,
			// MODELS5 review, ShopKit: the extinguisher, its bracket and the FIRE sign, moved off the north wall to the east wall (FitFireKit)
			FireKit,
			// SIGNS-20261208: a neon or lit sign (its tube colours and lit plastic driven per slot; Index the sign), the neon clock's hands
			// (Index 0 hour, 1 minute), a piece that rides the front door's leaf (the stickers, the guard), the pay sash, the pole sign, a
			// gooseneck lamp, a price tile and a letter tile on the pole sign (Index the place in station_signs.json's digits or letters)
			NeonSign, NeonHand, DoorRider, PaySash, PoleSign, GooseLamp, DigitTile, LetterTile };
		ERole Role = ERole::Mesh;
		bool bRegular = false;  // Pumps: the REGULAR pump's (not placed on a _NoRegularPump station)
		int32 HoseSide = 0;     // Pumps: the REGULAR pump's stowed hose or nozzle on this side (+1 east, -1 west)
		int32 Index = 0;        // MODELS5: the car lift's arm (0 AE, 1 AW, 2 BW, 3 BE), the ice box's door (0 L, 1 R), BayKit's wall
		bool bBlock = false;    // MODELS5 BayKit: a walk block (Block, three X and Z) while the lift shows
		FBox2D Block = FBox2D(ForceInit);
		// MODELS5 review, BayKit's EastWing models: the spots tried in order at the fit (pivot three metres, yaw, wall as Index); the first
		// whose fitted footprint keeps every route mark clear wins. bFollow: takes the spot number the model before it took (the hose reel
		// over its compressor)
		struct FSpot { FVector Three; double Yaw = 0; int32 Wall = 0; };
		TArray<FSpot> Spots;
		bool bFollow = false;
		TArray<TPair<FName, FString>> Materials; // slot -> material asset path (the DIESEL dispenser)
		bool bWindow = false;   // SIGNS: a neon sign in the front window (hangs only while StoreFront shows)
		bool bSeat = false;     // SIGNS: set on the ground found under it at the build (the tyre A-frame)
	};
	FTransform Placed(const FVector& Three, double YawUE, const FVector& Scale = FVector::OneVector)
	{
		return FTransform(FRotator(0, YawUE, 0), S47Three::ToUE(Three), Scale);
	}

	// MODELS5 review: the fire kit's spot on the east wall (three X the surveyed inner face for the wall's inner face, traced at the build)
	constexpr double FireWallX = 7982.75, FireZ = 2076.30;
	bool ReadPlaces(EObject O, TArray<FPlace>& Out, FString& Error)
	{
		Out.Reset();
		const TSharedPtr<FJsonObject> J = Config(O, &Error);
		if (!J.IsValid()) return false;
		auto Add = [&Out](const FString& Mesh, const FString& Id, const FVector& Three, const FTransform& World, bool bCollide) -> FPlace&
		{
			FPlace& P = Out.AddDefaulted_GetRef();
			P.Mesh = Mesh; P.Id = Id; P.Three = Three; P.World = World; P.bCollide = bCollide;
			return P;
		};
		switch (O)
		{
		case EObject::Counter:
		{
			const TSharedPtr<FJsonObject> Place = Obj(J, TEXT("placement"));
			const TSharedPtr<FJsonObject> Body = Obj(Place, TEXT("counter"));
			FVector At, Scale(1);
			if (!Body.IsValid() || !Vec(Body, TEXT("three_world_m"), At)) { Error = TEXT("counter.json has no placement.counter.three_world_m"); return false; }
			Vec(Body, TEXT("scale"), Scale);
			Add(Str(Body, TEXT("mesh")), TEXT("counter"), At, Placed(At, Num(Body, TEXT("yaw_unreal_deg"), 0), Scale), true);
			for (const TSharedPtr<FJsonObject>& R : Objs(Place, TEXT("candy_racks")))
			{
				FVector RackAt, RackScale(1);
				if (!Vec(R, TEXT("three_world_m"), RackAt)) continue;
				Vec(R, TEXT("scale"), RackScale);
				Add(Str(R, TEXT("mesh")), Str(R, TEXT("id")), RackAt, Placed(RackAt, Num(R, TEXT("yaw_unreal_deg"), 0), RackScale), false);
			}
			break;
		}
		case EObject::Gondola:
		{
			const TSharedPtr<FJsonObject> Runs = Obj(J, TEXT("runs"));
			if (!Runs.IsValid()) { Error = TEXT("gondola.json has no runs"); return false; }
			TArray<FString> Keys;
			for (const auto& Pair : Runs->Values) Keys.Add(FString(Pair.Key));
			Keys.Sort();
			for (const FString& K : Keys)
			{
				const TSharedPtr<FJsonObject> R = Obj(Runs, *K);
				FVector At, Tint(1);
				if (!Vec(R, TEXT("at_three_world"), At)) continue;
				FPlace& P = Add(Str(R, TEXT("mesh")), FString(TEXT("run ")) + K, At, Placed(At, Num(R, TEXT("yaw_unreal_deg"), 0)), true);
				if (Vec(R, TEXT("texture_tint_linear"), Tint)) { P.bTint = true; P.Tint = FLinearColor(float(Tint.X), float(Tint.Y), float(Tint.Z), 1.f); }
			}
			break;
		}
		case EObject::Cooler:
		{
			const TSharedPtr<FJsonObject> Place = Obj(J, TEXT("placement"));
			FVector At;
			if (!Vec(Place, TEXT("three_world_m"), At)) { Error = TEXT("cooler_wall.json has no placement.three_world_m"); return false; }
			const FTransform Case = Placed(At, Num(Place, TEXT("yaw_unreal_deg"), 0));
			FString CaseMesh;
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts"))) if (Num(Part, TEXT("instances"), 0) == 1) CaseMesh = Str(Part, TEXT("mesh"));
			if (CaseMesh.IsEmpty()) { Error = TEXT("cooler_wall.json has no part with one instance (the case)"); return false; }
			Add(CaseMesh, TEXT("case"), At, Case, true);
			const TSharedPtr<FJsonObject> Doors = Obj(J, TEXT("doors"));
			for (const TSharedPtr<FJsonObject>& D : Objs(Doors, TEXT("instances")))
			{
				FVector Cm;
				if (!Vec(D, TEXT("hinge_mesh_cm"), Cm)) continue;
				const FTransform W = FTransform(Cm) * Case;
				Add(Str(Doors, TEXT("mesh")), FString::Printf(TEXT("door %d"), int32(Num(D, TEXT("door"), -1))), S47Three::ToThree(W.GetLocation()), W, true);
			}
			const TSharedPtr<FJsonObject> Shelves = Obj(J, TEXT("shelves"));
			for (const TSharedPtr<FJsonObject>& S : Objs(Shelves, TEXT("instances")))
			{
				FVector Cm;
				if (!Vec(S, TEXT("at_mesh_cm"), Cm)) continue;
				const FTransform W = FTransform(Cm) * Case;
				Add(Str(Shelves, TEXT("mesh")), FString::Printf(TEXT("shelf %d/%d"), int32(Num(S, TEXT("door"), -1)), int32(Num(S, TEXT("level"), -1))), S47Three::ToThree(W.GetLocation()), W, false);
			}
			break;
		}
		case EObject::Tubes:
		{
			for (const TSharedPtr<FJsonObject>& F : Objs(J, TEXT("instances")))
			{
				FVector At;
				if (!Vec(F, TEXT("at_three_world"), At)) continue;
				const double Yaw = S47CalicheLift::TubeYaw(Str(F, TEXT("along")), Str(F, TEXT("stub_end_towards")));
				if (!FMath::IsFinite(Yaw)) continue;
				const FString Id = Str(F, TEXT("id"));
				Add(Str(F, TEXT("mesh")), Id, At, Placed(At, Yaw), false);
				for (const TSharedPtr<FJsonObject>& L : Objs(F, TEXT("lamps")))
				{
					FVector C;
					if (!Vec(L, TEXT("centre_three_world"), C)) continue;
					Add(Str(L, TEXT("mesh")), Id + TEXT(" lamp"), C, Placed(C, Yaw), false).Glass = Str(L, TEXT("glass_slot"));
				}
			}
			break;
		}
		case EObject::Canopy:
		{
			// canopy.json placement: the deck, two columns (each with its UCX), eight fixtures each with its lens mesh at the same transform
			const TSharedPtr<FJsonObject> Place = Obj(J, TEXT("placement"));
			const TSharedPtr<FJsonObject> Deck = Obj(Place, TEXT("deck"));
			FVector At;
			if (!Vec(Deck, TEXT("three_world_m"), At)) { Error = TEXT("canopy.json has no placement.deck.three_world_m"); return false; }
			Add(Str(Deck, TEXT("mesh")), TEXT("deck"), At, Placed(At, Num(Deck, TEXT("yaw_unreal_deg"), 0)), true);
			for (const TSharedPtr<FJsonObject>& C : Objs(Place, TEXT("columns")))
			{
				FVector ColumnAt;
				bool bCollide = true;
				if (!Vec(C, TEXT("three_world_m"), ColumnAt)) continue;
				C->TryGetBoolField(TEXT("collide"), bCollide);
				Add(Str(C, TEXT("mesh")), FString(TEXT("column ")) + Str(C, TEXT("id")), ColumnAt, Placed(ColumnAt, Num(C, TEXT("yaw_unreal_deg"), 0)), bCollide);
			}
			for (const TSharedPtr<FJsonObject>& F : Objs(Place, TEXT("fixtures")))
			{
				FVector FixtureAt;
				if (!Vec(F, TEXT("three_world_m"), FixtureAt)) continue;
				const FTransform W = Placed(FixtureAt, Num(F, TEXT("yaw_unreal_deg"), 0));
				const FString Id = FString(TEXT("fixture ")) + Str(F, TEXT("id"));
				Add(Str(F, TEXT("mesh")), Id, FixtureAt, W, false);
				const TSharedPtr<FJsonObject> Lamp = Obj(F, TEXT("lamp"));
				if (Lamp.IsValid()) Add(Str(Lamp, TEXT("mesh")), Id + TEXT(" lamp"), FixtureAt, W, false).Role = FPlace::ERole::CanopyLamp;
			}
			break;
		}
		case EObject::Doors:
		{
			// doors.json: the front door's frame (static) and leaf (on gasDoor's own hinge motion); the back rooms' doors are code-made
			// (S47MidnightBackrooms, DoorMeshes)
			for (const TSharedPtr<FJsonObject>& D : Objs(J, TEXT("instances")))
			{
				if (Str(D, TEXT("id")) != FrontDoorId) continue;
				FVector Hinge;
				if (!Vec(D, TEXT("hinge_three_world_m"), Hinge)) continue;
				const FTransform W = Placed(Hinge, Num(D, TEXT("closed_yaw_ue"), 0));
				Add(Str(D, TEXT("frame")), TEXT("front door frame"), Hinge, W, false);
				Add(Str(D, TEXT("leaf")), TEXT("front door leaf"), Hinge, W, false).Role = FPlace::ERole::FrontLeaf;
			}
			if (Out.IsEmpty()) { Error = TEXT("doors.json has no gasDoor instance with hinge_three_world_m"); return false; }
			break;
		}
		case EObject::Goods:
		{
			// nothing placed here (S47MidnightStation draws the counts through FGoodsDrawer); every unit must be imported before the baked
			// goods go (all or nothing, as for the others)
			for (const TSharedPtr<FJsonObject>& U : Objs(J, TEXT("units")))
				Add(Str(U, TEXT("mesh")), FString(TEXT("unit ")) + Str(U, TEXT("name")), FVector::ZeroVector, FTransform::Identity, false).Role = FPlace::ERole::NeedOnly;
			break;
		}
		case EObject::Pumps:
		{
			// pump_island.json: the island (its UCX), the two dispensers at today's 2.10 m (the second the DIESEL variant), each side's
			// stowed hose and nozzle, and the island's kit (Blender's yaw counter-clockwise from above is Unreal's negative yaw)
			const TSharedPtr<FJsonObject> Island = Obj(J, TEXT("island"));
			FVector IslandAt;
			if (!Vec(Island, TEXT("pivot_three_world"), IslandAt)) { Error = TEXT("pump_island.json has no island.pivot_three_world"); return false; }
			Add(Str(Island, TEXT("mesh")), TEXT("island"), IslandAt, Placed(IslandAt, 0), true);
			const FString Dispenser = Str(Obj(J, TEXT("dispenser")), TEXT("mesh")), Nozzle = Str(Obj(J, TEXT("nozzle")), TEXT("mesh")), Hose = Str(Obj(J, TEXT("hose")), TEXT("mesh"));
			const FString MatRoot = FString::Printf(TEXT("%s/PumpIsland/Materials/"), LiftRoot);
			for (const TSharedPtr<FJsonObject>& Pump : Objs(J, TEXT("pumps")))
			{
				FVector PumpAt;
				if (!Vec(Pump, TEXT("three_world"), PumpAt)) continue;
				const FString PumpId = Str(Pump, TEXT("id"));
				const bool bRegular = PumpId == TEXT("regular");
				FPlace& D = Add(Dispenser, PumpId + TEXT(" dispenser"), PumpAt, Placed(PumpAt, 0), true);
				D.bRegular = bRegular;
				// the grade is in the base colour: slot 0 and the lit crown (slot 1) take the variant's pair (M_CalicheLift_DispenserDiesel
				// and M_CalicheLift_PumpLitDiesel); REGULAR keeps the imported pair
				const FString Variant = Str(Pump, TEXT("material"));
				if (!Variant.IsEmpty() && Variant != TEXT("M_CalicheLift_Dispenser"))
				{
					const FString Grade = Variant.RightChop(FString(TEXT("M_CalicheLift_Dispenser")).Len());
					D.Materials.Add({ FName(TEXT("M_CalicheLift_Dispenser")), MatRoot + Variant });
					D.Materials.Add({ FName(TEXT("M_CalicheLift_PumpLit")), MatRoot + TEXT("M_CalicheLift_PumpLit") + Grade });
				}
				for (const TSharedPtr<FJsonObject>& Side : Objs(Pump, TEXT("sides")))
				{
					FVector NozzleAt, HoseAt;
					const double Yaw = Num(Side, TEXT("yaw_deg"), 0);
					const int32 SideSign = Str(Side, TEXT("side")) == TEXT("west") ? -1 : 1;
					const FString SideId = PumpId + TEXT(" ") + Str(Side, TEXT("side"));
					if (Vec(Side, TEXT("nozzle_pivot_three_world"), NozzleAt))
					{
						FPlace& N = Add(Nozzle, SideId + TEXT(" nozzle"), NozzleAt, Placed(NozzleAt, Yaw), false);
						N.Role = FPlace::ERole::Hose; N.bRegular = bRegular; N.HoseSide = SideSign;
					}
					if (Vec(Side, TEXT("hose_pivot_three_world"), HoseAt))
					{
						FPlace& H = Add(Hose, SideId + TEXT(" hose"), HoseAt, Placed(HoseAt, Yaw), false);
						H.Role = FPlace::ERole::Hose; H.bRegular = bRegular; H.HoseSide = SideSign;
					}
				}
			}
			for (const TSharedPtr<FJsonObject>& Kit : Objs(J, TEXT("placements")))
			{
				FVector KitAt;
				if (!Vec(Kit, TEXT("three_world"), KitAt)) continue;
				Add(Str(Kit, TEXT("mesh")), Str(Kit, TEXT("what")).Left(40), KitAt, Placed(KitAt, -Num(Kit, TEXT("yaw_deg_about_up_ccw_from_above_in_blender"), 0)), false);
			}
			break;
		}
		case EObject::CarLift:
		{
			// car_lift.json parts[].instances: two columns (B turned 180), their carriages and rams, four arms and four extensions on the
			// pins (their yaw is the code's: SyncBaked from the plan), the overhead and power unit on the lift's origin, the lever. The old
			// lift keeps the station's collision (its old part), so none here.
			const TCHAR* ArmIds[] = { TEXT("AE"), TEXT("AW"), TEXT("BW"), TEXT("BE") };
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts")))
			{
				const FString Mesh = Str(Part, TEXT("mesh"));
				FPlace::ERole Role = FPlace::ERole::Mesh;
				if (Mesh.EndsWith(TEXT("Carriage"))) Role = FPlace::ERole::LiftCarriage;
				else if (Mesh.EndsWith(TEXT("Ram"))) Role = FPlace::ERole::LiftRam;
				else if (Mesh.EndsWith(TEXT("ArmExt"))) Role = FPlace::ERole::LiftArmExt;
				else if (Mesh.EndsWith(TEXT("Arm"))) Role = FPlace::ERole::LiftArm;
				for (const TSharedPtr<FJsonObject>& I : Objs(Part, TEXT("instances")))
				{
					FVector At;
					const bool bPin = Role == FPlace::ERole::LiftArm || Role == FPlace::ERole::LiftArmExt;
					if (!Vec(I, bPin ? TEXT("pin_three_world") : TEXT("three_world"), At)) continue;
					FPlace& P = Add(Mesh, Str(I, TEXT("id")), At, Placed(At, Num(I, TEXT("yaw_ue_deg"), 0)), false);
					P.Role = Role;
					for (int32 K = 0; bPin && K < 4; ++K) if (Str(I, TEXT("id")) == ArmIds[K]) P.Index = K;
				}
			}
			if (Out.Num() != 17) { Error = FString::Printf(TEXT("car_lift.json places %d parts, not 17 (2 columns, carriages and rams, 4 arms and extensions, overhead, power unit, lever)"), Out.Num()); return false; }
			break;
		}
		case EObject::SodaMachine:
		{
			// soda_machine.json parts: the cabinet (its panel slot M_SodaPanel follows the shop's power) and the coin-chute flap, by pivot
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts")))
			{
				FVector At;
				if (!Vec(Part, TEXT("pivot_three_m"), At)) continue;
				FPlace& P = Add(Str(Part, TEXT("mesh")), Str(Part, TEXT("mesh")).RightChop(15), At, Placed(At, 0), false);
				if (P.Mesh.EndsWith(TEXT("SodaMachine"))) P.Role = FPlace::ERole::SodaPanel;
			}
			break;
		}
		case EObject::ShopKit:
		{
			// janitor_kit.json placements that stand where the strip pass took the station's own (needs_strip): the extinguisher and its
			// bracket, the FIRE sign, the bucket, wringer, lever and water by the stair. The closet's are S47MidnightDressing's (.Janitor).
			for (const TSharedPtr<FJsonObject>& Pl : Objs(J, TEXT("placements")))
			{
				bool bStrip = false;
				FVector At;
				if (!Pl->TryGetBoolField(TEXT("needs_strip"), bStrip) || !bStrip || !Vec(Pl, TEXT("pivot_three_world"), At)) continue;
				const FString Mesh = Str(Pl, TEXT("mesh"));
				// MODELS5 review: the SARO supply rack now stands on the north wall over x 7975.95..7978.63 (ONE-STATION .Shelf 1.44), over the
				// modeller's spot for the fire kit (7976.3, z 2077.776). The three move to the shop's east wall (inner face x 7982.75, the
				// other branch's wall survey), on its free stretch z 2075.25..2077.30 on the customers' side by the way out: centre z
				// 2076.30, its front into the shop (yaw 90), the bracket at the modeller's hand height, the sign above. Clear of the north
				// wall's block from x 7980.02, the Bin stand (1.8 m), Carton and TokenCarton (2 m) and every other Night Shift mark by
				// more than 0.45 m. The wall's inner face is traced at the build (FitFireKit)
				const bool bFire = Mesh.EndsWith(TEXT("Extinguisher")) || Mesh.EndsWith(TEXT("ExtBracket")) || Mesh.EndsWith(TEXT("FireSign"));
				if (bFire) At = FVector(FireWallX, At.Y, FireZ);
				FPlace& P = Add(Mesh, Mesh.RightChop(18), At, Placed(At, bFire ? 90.0 : Num(Pl, TEXT("yaw_ue"), 0)), false);
				if (P.Mesh.EndsWith(TEXT("MopWater"))) P.Role = FPlace::ERole::MopWater;
				if (bFire) P.Role = FPlace::ERole::FireKit;
			}
			break;
		}
		case EObject::IceBox:
		{
			// ice_box.json parts: the cabinet (its three UCX boxes: it collides while shown; there is no old part), the two doors on their
			// hinge axes, the bag pile inside; the loose bag is a prop for later and not placed
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts")))
			{
				FVector At;
				const FString Mesh = Str(Part, TEXT("mesh"));
				if (Mesh.EndsWith(TEXT("IceBag")) || !Vec(Part, TEXT("pivot_three_m"), At)) continue;
				FPlace& P = Add(Mesh, Mesh.RightChop(15), At, Placed(At, 0), Mesh.EndsWith(TEXT("IceBox")));
				if (Mesh.EndsWith(TEXT("DoorL"))) { P.Role = FPlace::ERole::IceDoor; P.Index = 0; }
				if (Mesh.EndsWith(TEXT("DoorR"))) { P.Role = FPlace::ERole::IceDoor; P.Index = 1; }
			}
			break;
		}
		case EObject::BayKit:
		{
			// bay_kit.json placement[]: each piece by its pivot (three_m x and z, three_y) and yaw, its children by their Unreal-local offsets
			// (the rag on drum B turned 20 degrees), its walk block from collision (a box w x d turned by the yaw, or a cylinder); the two
			// pegboard pieces and their tools hang on a board's face (PegHung). Then the EastWing models the modeller did not make again
			// (skipped_existing_models), placed by their own bounds against the walls at runtime (FitBayKit).
			const double Bay = Num(J, TEXT("bay_floor_y"), 6.158);
			TFunction<void(const TSharedPtr<FJsonObject>&, const FTransform&, FPlace::ERole)> Children;
			Children = [&](const TSharedPtr<FJsonObject>& Parent, const FTransform& ParentWorld, FPlace::ERole Role)
			{
				for (const TSharedPtr<FJsonObject>& C : Objs(Parent, TEXT("children")))
				{
					FVector Off;
					if (!Vec(C, TEXT("offset_ue_local_cm"), Off)) continue;
					const FString Mesh = Str(C, TEXT("mesh"));
					const FTransform W = FTransform(FRotator(0, Mesh.EndsWith(TEXT("ShopRag")) ? 20.0 : 0.0, 0), Off) * ParentWorld;
					Add(Mesh, Mesh.RightChop(15), S47Three::ToThree(W.GetLocation()), W, false).Role = Role;
					Children(C, W, Role);
				}
			};
			for (const TSharedPtr<FJsonObject>& Pl : Objs(J, TEXT("placement")))
			{
				const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
				double X = 0, Z = 0;
				if (!Pl->TryGetArrayField(TEXT("three_m"), A) || !A || A->Num() != 3 || !(*A)[0]->TryGetNumber(X) || !(*A)[2]->TryGetNumber(Z)) continue;
				const FString Mesh = Str(Pl, TEXT("mesh"));
				const double Yaw = Num(Pl, TEXT("yaw_ue"), 0);
				const FVector At(X, Num(Pl, TEXT("three_y"), Bay), Z);
				const FPlace::ERole Role = Mesh.Contains(TEXT("BayPeg")) ? FPlace::ERole::PegHung : FPlace::ERole::Mesh;
				FPlace& P = Add(Mesh, Mesh.RightChop(15), At, Placed(At, Yaw), false);
				P.Role = Role;
				const TSharedPtr<FJsonObject> Col = Obj(Pl, TEXT("collision"));
				double Box[3], R = Num(Col, TEXT("cylinder_r_m"), 0);
				if (Nums(Col, TEXT("box_m"), 3, Box)) R = 0, P.bBlock = true;
				if (R > 0) P.bBlock = true;
				// MODELS5 review: a piece with a walk block collides too (its UCX, the station's profile): sight, shots and prompts stop where
				// it is seen, and the hidden old part's collision goes while the lift shows (ShowBaked)
				P.bCollide = P.bBlock;
				if (P.bBlock)
				{
					// (the box turned by the yaw: Unreal yaw turns local X toward three +Z)
					const double C = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Yaw))), S = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Yaw)));
					const double HX = R > 0 ? R : (Box[0] * C + Box[1] * S) * .5, HZ = R > 0 ? R : (Box[0] * S + Box[1] * C) * .5;
					P.Block = FBox2D(FVector2D(X - HX, Z - HZ), FVector2D(X + HX, Z + HZ));
				}
				const FTransform W = P.World;
				Children(Pl, W, Role);
			}
			// the EastWing models (full paths; each optional: a copy without one simply has no such piece), each with the spots tried in order
			// (MODELS5 review): the modeller's first (skipped_existing_models), then nearby ones; FitBayKit takes the first whose fitted
			// footprint keeps the route marks clear (BayKitKeeps) and overlaps no other block, else leaves the model out. The floor jack
			// before the tyre stack (both want the north-west corner: the jack the modeller's spot); the compressor on the north wall
			// between the balancer and the oil caddy (the east wall north of the gate would narrow the north-east corner under 1.2 m), the
			// hose reel over it
			struct FEw { const TCHAR* Path; int32 Wall; bool bBlock; bool bFollow; TArray<FPlace::FSpot> Spots; };
			auto Spot = [Bay](double X, double Up, double Z, double Yaw, int32 Wall) { return FPlace::FSpot{ FVector(X, Bay + Up, Z), Yaw, Wall }; };
			const FEw Ew[] = {
				{ TEXT("/Game/EastWing/Props/Extras/SM_EW_MechanicBench"), 1, true, false, { Spot(7973.6, 0.0, 2079.90, -90.0, 1) } },
				{ TEXT("/Game/EastWing/Props/Workshop/SM_EW_Pegboard"), 1, false, false, { Spot(7973.2, 1.05, 2079.48, -90.0, 1) } },
				{ TEXT("/Game/EastWing/Props/Workshop/SM_EW_Pegboard"), 1, false, false, { Spot(7973.2, 1.05, 2080.70, -90.0, 1) } },
				{ TEXT("/Game/EastWing/Props/Workshop/SM_EW_Pegboard"), 1, false, false, { Spot(7973.2, 1.05, 2081.92, -90.0, 1) } },
				{ TEXT("/Game/EastWing/Props/Workshop/SM_EW_WallTools"), 4, false, false, { Spot(7973.2, 1.25, 2081.92, -90.0, 4) } },
				// (the chest as today's, then nudged south out of door 6's opening if it is wider than today's 0.90 m)
				{ TEXT("/Game/EastWing/Props/Workshop/SM_EW_RedToolChest"), 1, true, false,
					{ Spot(7973.47, 0.0, 2083.40, -90.0, 1), Spot(7973.47, 0.0, 2083.30, -90.0, 1), Spot(7973.47, 0.0, 2083.20, -90.0, 1) } },
				{ TEXT("/Game/EastWing/Props/Extras/SM_EW_FloorJack"), 0, true, false,
					{ Spot(7973.60, 0.0, 2086.95, 180.0, 0), Spot(7973.60, 0.0, 2086.95, 90.0, 0), Spot(7973.60, 0.0, 2087.20, 90.0, 0) } },
				{ TEXT("/Game/EastWing/Props/Workshop/SM_EW_TyreStack"), 1, true, false,
					{ Spot(7973.65, 0.0, 2086.55, -90.0, 1), Spot(7973.65, 0.0, 2086.35, -90.0, 1) } },
				{ TEXT("/Game/EastWing/Props/Extras/SM_EW_AirCompressor"), 2, true, false,
					{ Spot(7979.98, 0.0, 2087.45, 180.0, 2), Spot(7979.75, 0.0, 2087.45, 180.0, 2), Spot(7979.55, 0.0, 2087.45, 180.0, 2) } },
				{ TEXT("/Game/EastWing/Props/Extras/SM_EW_HoseReel"), 2, false, true,
					{ Spot(7979.98, 1.50, 2087.78, 180.0, 2), Spot(7979.75, 1.50, 2087.78, 180.0, 2), Spot(7979.55, 1.50, 2087.78, 180.0, 2) } },
			};
			for (const FEw& E : Ew)
			{
				const FPlace::FSpot& First = E.Spots[0];
				// (a floor model that collides: sight, shots and prompts stop on it as on the station's own; MODELS5 review)
				FPlace& P = Add(E.Path, FPaths::GetBaseFilename(E.Path), First.Three, Placed(First.Three, First.Yaw), E.bBlock);
				P.Role = FPlace::ERole::EastWing; P.Index = First.Wall; P.bBlock = E.bBlock; P.Spots = E.Spots; P.bFollow = E.bFollow;
			}
			break;
		}
		case EObject::NeonSigns:
		{
			// neon_signs.json parts: each sign on its pivot (the hanging point) turned by its Unreal yaw; the window signs are the ones the
			// sight rule measures (window_sign_bottoms_three_y); the clock's hands on the dial's centre; the stickers ride the door's leaf
			TSet<FString> Window;
			if (const TSharedPtr<FJsonObject> Bottoms = Obj(Obj(J, TEXT("sight_rule")), TEXT("window_sign_bottoms_three_y")))
				for (const auto& Pair : Bottoms->Values) Window.Add(FString(Pair.Key));
			int32 NSign = 0;
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts")))
			{
				FVector At, Rot;
				const FString Mesh = Str(Part, TEXT("mesh"));
				if (Mesh.IsEmpty() || !Vec(Part, TEXT("pivot_three_m"), At)) continue;
				if (!Vec(Part, TEXT("rotation_ue"), Rot)) Rot = FVector::ZeroVector;
				FPlace& P = Add(Mesh, Mesh.RightChop(15), At, Placed(At, Rot.Y), false);
				const TArray<TSharedPtr<FJsonValue>>* Lit = nullptr;
				const bool bLit = Part->TryGetArrayField(TEXT("emission_slots"), Lit) && Lit && Lit->Num() > 0;
				if (Mesh.EndsWith(TEXT("ClockHandH"))) { P.Role = FPlace::ERole::NeonHand; P.Index = 0; }
				else if (Mesh.EndsWith(TEXT("ClockHandM"))) { P.Role = FPlace::ERole::NeonHand; P.Index = 1; }
				else if (Mesh.EndsWith(TEXT("DoorDecals"))) P.Role = FPlace::ERole::DoorRider;
				else if (bLit) { P.Role = FPlace::ERole::NeonSign; P.Index = NSign++; }
				P.bWindow = Window.Contains(Mesh);
			}
			break;
		}
		case EObject::StoreFront:
		{
			// storefront.json parts: each on its pivot with no turn (FRotator 0); the frame and the sash collide (their UCX), the guard rides
			// the door's leaf, the sash rises from its pivot
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts")))
			{
				FVector At;
				const FString Mesh = Str(Part, TEXT("mesh"));
				if (Mesh.IsEmpty() || !Vec(Part, TEXT("pivot_three_m"), At)) continue;
				FPlace& P = Add(Mesh, Mesh.RightChop(15), At, Placed(At, 0.0), Num(Part, TEXT("ucx_boxes"), 0) > 0);
				if (Mesh.EndsWith(TEXT("StorePaySash"))) P.Role = FPlace::ERole::PaySash;
				else if (!Str(Part, TEXT("follows")).IsEmpty()) P.Role = FPlace::ERole::DoorRider;
			}
			break;
		}
		case EObject::StationSigns:
		{
			// station_signs.json placements (each mesh at its three-world pivot, its Unreal yaw; a part with UCX collides), then a tile on
			// every price and letter place (the blank tile until the day's prices and board are set), and every tile mesh the board can
			// take as needed (all or nothing, as the goods' units)
			TSet<FString> Ucx;
			for (const TSharedPtr<FJsonObject>& Part : Objs(J, TEXT("parts"))) if (Num(Part, TEXT("ucx_boxes"), 0) > 0) Ucx.Add(Str(Part, TEXT("mesh")));
			for (const TSharedPtr<FJsonObject>& Pl : Objs(J, TEXT("placements")))
			{
				FVector At;
				const FString Mesh = Str(Pl, TEXT("mesh"));
				if (Mesh.IsEmpty() || !Vec(Pl, TEXT("three_world_m"), At)) continue;
				FPlace& P = Add(Mesh, Str(Pl, TEXT("id")), At, Placed(At, Num(Pl, TEXT("yaw_unreal_deg"), 0)), Ucx.Contains(Mesh));
				if (Mesh.EndsWith(TEXT("SignPole"))) P.Role = FPlace::ERole::PoleSign;
				else if (Mesh.EndsWith(TEXT("SignGooseLamp"))) P.Role = FPlace::ERole::GooseLamp;
				bool bSeat = false;
				P.bSeat = Pl->TryGetBoolField(TEXT("seat_on_ground"), bSeat) && bSeat;
			}
			for (const bool bDigits : { true, false })
			{
				const TSharedPtr<FJsonObject> Set = Obj(J, bDigits ? TEXT("digits") : TEXT("letters"));
				const FString Stem = bDigits ? TEXT("Tiles/SM_CalicheLift_SignDigit_") : TEXT("Tiles/SM_CalicheLift_SignLetter_");
				for (const TSharedPtr<FJsonObject>& Pl : Objs(Set, TEXT("places")))
				{
					// (Index: the place's row times 100 and its column; both faces read the same characters)
					FVector At;
					const int32 Row = int32(Num(Pl, TEXT("row"), -1)), Col = int32(Num(Pl, TEXT("col"), -1));
					if (!Vec(Pl, TEXT("three_world_m"), At) || Row < 0 || Row > 2 || Col < 0 || Col > 14) continue;
					FPlace& P = Add(Stem + TEXT("Blank"), FString::Printf(TEXT("%s %s%d.%d"), bDigits ? TEXT("digit") : TEXT("letter"), *Str(Pl, TEXT("face")), Row, Col),
						At, Placed(At, Num(Pl, TEXT("yaw_unreal_deg"), 0)), false);
					P.Role = bDigits ? FPlace::ERole::DigitTile : FPlace::ERole::LetterTile;
					P.Index = Row * 100 + Col;
				}
				if (const TSharedPtr<FJsonObject> Cells = Obj(Set, TEXT("cells")))
					for (const auto& Pair : Cells->Values)
					{
						const TSharedPtr<FJsonObject>* Cell = nullptr;
						if (Pair.Value.IsValid() && Pair.Value->TryGetObject(Cell) && Cell && Cell->IsValid())
							Add(Stem + Str(*Cell, TEXT("mesh_suffix")), TEXT("tile ") + Str(*Cell, TEXT("mesh_suffix")), FVector::ZeroVector, FTransform::Identity, false).Role = FPlace::ERole::NeedOnly;
					}
			}
			break;
		}
		case EObject::Checkout:
		case EObject::YardBin:
		case EObject::Count:
			Error = TEXT("not a baked object");
			return false;
		}
		Out.RemoveAll([](const FPlace& P) { return P.Mesh.IsEmpty(); });
		if (Out.IsEmpty()) { Error = FString::Printf(TEXT("%s.json places nothing"), RowOf(O).Config); return false; }
		return true;
	}

	// ---- the assets (looked up once each: a missing one is not asked for, nor logged about, every frame) ----
	struct FAssets
	{
		TMap<FString, TWeakObjectPtr<UStaticMesh>> Found;
		TSet<FString> Missing;
	};
	FAssets& Assets() { static FAssets A; return A; }
	UStaticMesh* LoadMesh(const FString& Path)
	{
		FAssets& A = Assets();
		if (const TWeakObjectPtr<UStaticMesh>* F = A.Found.Find(Path)) if (F->IsValid()) return F->Get();
		if (A.Missing.Contains(Path)) return nullptr;
		FString Folder, Leaf;
		Path.Split(TEXT("/"), &Folder, &Leaf, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		// (not imported: not even a load attempt, so the game before the import neither loads nor logs anything for it)
		UStaticMesh* M = FPackageName::DoesPackageExist(Path) ? LoadObject<UStaticMesh>(nullptr, *(Path + TEXT(".") + Leaf), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (M) A.Found.Add(Path, M);
		else A.Missing.Add(Path);
		return M;
	}
	FString MeshPath(EObject O, const FString& MeshName) { return MeshName.StartsWith(TEXT("/Game/")) ? MeshName : FString::Printf(TEXT("%s/%s/%s"), LiftRoot, RowOf(O).Folder, *MeshName); }
	FString OldPartName(EObject O) { return FString(TEXT("SM_CalicheOld_")) + RowOf(O).Name; }
	FString OldPartPath(EObject O) { return FString::Printf(TEXT("%s/Old/%s"), LiftRoot, *OldPartName(O)); }

	// ---- the code-made objects (Checkout, YardBin): registered by S47MidnightStation ----
	// (RestY: a Checkout lift part's or pose's height on the old counter top, three metres; 0 for anything else)
	struct FSwap { TWeakObjectPtr<USceneComponent> C; bool bLift = false; double RestY = 0.0; FTransform Put; };
	struct FPose { TWeakObjectPtr<USceneComponent> C; FTransform Old, New, LastPut; double RestY = 0.0; };
	struct FCode
	{
		TArray<FSwap> Swaps;
		TArray<FPose> Poses;
		int8 Applied = -1; // -1: never applied, else whether the lift was shown
		int8 AppliedCounter = 0; // Checkout: whether its parts were lowered onto the modelled counter
	};

	// ---- the baked objects: placed here ----
	struct FPart
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		FString Glass;
		bool bCollide = false;
		FPlace::ERole Role = FPlace::ERole::Mesh;
		bool bRegular = false;
		int32 HoseSide = 0;
		// Canopy: the deck's sign boxes (M_CalicheLift_CanopySignLit) as an instance whose EmissiveFactor follows gasCanopyTubes' level
		TWeakObjectPtr<UMaterialInstanceDynamic> Sign;
		FLinearColor SignBase = FLinearColor::Black;
		float SignApplied = -1.f;
		// MODELS5: the place as read (the car lift's moving parts and the ice box's doors are posed from it), the arm or door index
		FTransform World = FTransform::Identity;
		FVector Three = FVector::ZeroVector;
		int32 Index = 0;
		bool bBlock = false; // BayKit: a walk block while shown (Block, three X and Z; an EastWing model's from its fitted bounds)
		FBox2D Block = FBox2D(ForceInit);
		TArray<FPlace::FSpot> Spots; // BayKit's EastWing: the spots tried (FPlace::Spots)
		bool bFollow = false;
		int32 Spot = INDEX_NONE;     // the spot it took (INDEX_NONE: none clear, the model not drawn)
		FVector Handle = FVector::ZeroVector; // IceDoor: the handle in the door's own frame (ice_box.json marks), read once at the build
		bool bWindow = false; // SIGNS: a neon sign in the front window (hidden while StoreFront does not show)
		bool bBlank = false;  // SIGNS: a letter place with no tile now (hidden while the board shows)
		bool bSeat = false;   // SIGNS: set on the ground found under it at the build
	};
	// an old part (SM_CalicheOld_<Name>; Pumps has a second, SM_CalicheOld_PumpRegular, on a station that has the REGULAR pump)
	struct FOld
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		TArray<int32> ToStation; // the old part's slot -> the station's slot of the same name (INDEX_NONE: kept as imported)
		FString Name;
	};
	struct FBaked
	{
		bool bRead = false, bReadOk = false, bBuilt = false;
		FString ReadError, Said;
		TArray<FPlace> Places;
		TArray<FPart> Parts;
		TArray<FOld> Olds;
		int8 Shown = -1; // -1: nothing applied yet, 0: the old part, 1: the lift
		int8 Vis = -1;   // the station's own visibility (the web's areas) last given to the parts and old parts
		bool bLiftOk = false;
		bool bOldMissing = false;
		int8 GlowShared = -1; // Canopy: whether the lenses took gasCanopyTubes' glow last frame (-1: not yet; said when it changes)
		// MODELS5: the walk blocks the lift adds while it shows (IceBox, BayKit), in the web's road area
		TArray<FS47Rect> Rects;
		bool bRectsOn = false;
		// SIGNS-20261208: the lit slots as instances the code drives (Group: a neon sign's colour, the pole sign's faces, its bulbs, the
		// goosenecks), the lights beside them (no shadows), the tiles' day (the key their meshes were set for), the clock's hours shown
		struct FGlow { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; FLinearColor Base = FLinearColor::Black; int32 Group = 0; float Applied = -1.f; };
		struct FLamp { TWeakObjectPtr<ULocalLightComponent> Light; float Lumens = 0.f; int32 Group = 0; float Applied = -1.f; };
		TArray<FGlow> Glows;
		TArray<FLamp> Lamps;
		TArray<bool> SignWindow; // NeonSigns: each sign (by its Index) a window sign
		int64 TilesKey = -1;
		double ClockShown = -1.0, SashApplied = -1.0;
		// SIGNS review (OptionalOld): the stripped mesh traced where this object's old faces stood (1 hit, 0 clear, -1 not yet)
		int8 StripTrace = -1;
	};

	struct FState
	{
		FCode Code[NumObjects];
		FBaked Baked[NumObjects];
		TWeakObjectPtr<UStaticMeshComponent> For;
		TWeakObjectPtr<UStaticMesh> ForMesh;
		float CoolerGlow = 1.f, CoolerGlowApplied = -1.f;
		TMap<TWeakObjectPtr<UMaterialInstanceDynamic>, FLinearColor> CoolerBase; // each lift/old M_CoolerLit instance's imported EmissiveFactor
		FString CodeSaid[NumObjects];
		int32 PumpFilling = 0;   // SetPumpFilling: the REGULAR pump's side whose stowed hose and nozzle hide
		bool bNoRegular = false; // the station is a _NoRegularPump one (Freeform's own REGULAR pump stands there)
		bool bGoodsCovered = false; // SetGoodsCovered: the night's drawer stands for every stripped shelf
		// MODELS5
		S47CalicheLift::FCarLiftPlan CarPlan, CarApplied{ -1.0, -2 };
		TWeakObjectPtr<UStaticMeshComponent> Car;
		S47CalicheLift::FCarFit CarFit;
		float MopDirt = 0.f, MopDirtApplied = -1.f;
		float IceOpen[2] = { 0.f, 0.f }, IceWant[2] = { 0.f, 0.f }, IceApplied[2] = { -1.f, -1.f };
		float PanelApplied = -1.f;
		TWeakObjectPtr<AS47Web> IceWeb; // (the web the lift's walk blocks go into: the ice box's, the bay kit's)
		// MODELS5 review
		TWeakObjectPtr<US47Main> Main;  // (VisibleSurface for the ice box's handle)
		int32 HostNight = 0;            // a co-op guest's: the host's night from the floor snapshot (0: none)
		int32 ModeKey = -1;             // the mode the doors were last stepped in (a change shuts the ice box)
		bool bCarMissingSaid = false;   // the plan's car not imported: said once, not posed again each frame
		// SIGNS-20261208: the day or night the pole sign's prices and board are for (Step), the pay sash (a knock's time and its raise),
		// the tired neon tubes (chosen per day) and their stutter (changed only at its own times)
		int32 SignDay = 1;
		bool bSignShift = false;
		double SashUntil = -1.0, SashRaise = 0.0;
		int32 FlickerDay = INT32_MIN;
		TArray<int32> FlickerGroups;
		double FlickerNext = -1.0, FlickerEnd = -1.0, FlickerToggle = -1.0;
		bool bFlickerDim = false;
		FRandomStream FlickerRand;
	};
	FState& State() { static FState S; return S; }

	void Say(EObject O, FString& Said, const FString& Reason)
	{
		if (Said == Reason) return;
		Said = Reason;
		if (!Reason.IsEmpty()) UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s not active: %s"), RowOf(O).Name, *Reason);
	}

	bool HasLift(const FCode& C)
	{
		for (const FSwap& S : C.Swaps) if (S.bLift && S.C.IsValid()) return true;
		return false;
	}
	// A Checkout part's or pose's transform lowered by its sink onto the modelled counter (Drop in metres)
	FTransform Lowered(const FTransform& T, double Drop)
	{
		FTransform Out = T;
		if (Drop > 0) Out.AddToTranslation(FVector(0, 0, -Drop * 100.0));
		return Out;
	}
	double SinkOf(double RestY, bool bOnLiftCounter)
	{
		return bOnLiftCounter && RestY > 0 ? S47CalicheLift::CounterDrop(RestY, S47CalicheLift::CounterTopY()) : 0.0;
	}
	FTransform PoseNow(const FPose& P, bool bOn, bool bOnLiftCounter) { return bOn ? Lowered(P.New, SinkOf(P.RestY, bOnLiftCounter)) : P.Old; }

	// The registered parts of one object as its lift's state says (code-made objects: the switch; baked: the stripped station's lift),
	// and for Checkout whether the modelled counter stands under them. Cheap when nothing changed.
	void ApplyCode(EObject O, bool bForce)
	{
		FCode& C = State().Code[int32(O)];
		if (!bForce && C.Swaps.IsEmpty() && C.Poses.IsEmpty() && C.Applied != -1) return;
		C.Swaps.RemoveAll([](const FSwap& S) { return !S.C.IsValid(); });
		C.Poses.RemoveAll([](const FPose& P) { return !P.C.IsValid(); });
		const bool bOn = S47CalicheLift::Shows(O);
		const bool bCounter = O == EObject::Checkout && bOn && S47CalicheLift::Shows(EObject::Counter);
		if (!bForce && C.Applied == int8(bOn) && C.AppliedCounter == int8(bCounter)) return;
		const bool bChanged = C.Applied != -1 && (C.Applied != int8(bOn) || C.AppliedCounter != int8(bCounter));
		for (const FSwap& S : C.Swaps)
		{
			S.C->SetHiddenInGame(S.bLift != bOn);
			// D320: an old part hidden by the lift still stands for what is seen there (its collision stays; the lift part has none)
			if (!S.bLift) { if (bOn) S.C->ComponentTags.AddUnique(S47CalicheLift::HiddenOldTag()); else S.C->ComponentTags.Remove(S47CalicheLift::HiddenOldTag()); }
			if (S.bLift && S.RestY > 0) S.C->SetWorldTransform(Lowered(S.Put, SinkOf(S.RestY, bCounter)));
		}
		int32 Moved = 0;
		for (FPose& P : C.Poses)
		{
			const FTransform To = PoseNow(P, bOn, bCounter);
			// moved only while it stands where it was last put (the pistol may be in the clerk's hand; ReturnSidearm calls Repose)
			if (P.C->GetComponentTransform().Equals(P.LastPut, .05)) { if (!To.Equals(P.LastPut, 1e-4)) ++Moved; P.C->SetWorldTransform(To); P.LastPut = To; }
		}
		C.Applied = int8(bOn);
		C.AppliedCounter = int8(bCounter);
		if (bChanged && (!C.Swaps.IsEmpty() || !C.Poses.IsEmpty()))
		{
			int32 NLift = 0, NOld = 0;
			for (const FSwap& S : C.Swaps) (S.bLift ? NLift : NOld) += 1;
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s %s (s47.look.GasModels x .%s): %d lift parts %s, %d old parts %s, %d of %d marks moved%s"),
				RowOf(O).Name, bOn ? TEXT("on") : TEXT("off, exactly as d312"), RowOf(O).Name, NLift, bOn ? TEXT("shown") : TEXT("hidden"), NOld, bOn ? TEXT("hidden") : TEXT("shown"),
				Moved, C.Poses.Num(), bCounter ? TEXT(", on the modelled counter's top") : TEXT(""));
		}
	}

	// ---- the baked four ----
	ECollisionEnabled::Type StationCollision(const UStaticMeshComponent* Station) { return Station ? Station->GetCollisionEnabled() : ECollisionEnabled::NoCollision; }

	UStaticMeshComponent* NewComponent(AActor* Owner, const TCHAR* Label, UStaticMesh* Mesh, const FTransform& World)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner, MakeUniqueObjectName(Owner, UStaticMeshComponent::StaticClass(), Label));
		Owner->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		if (USceneComponent* Root = Owner->GetRootComponent()) C->SetupAttachment(Root);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetStaticMesh(Mesh);
		C->RegisterComponent();
		C->SetWorldTransform(World);
		return C;
	}

	// What a wave-2 object hid of the game's own props while its lift showed (the front door's leaf, gasCanopyTubes' mesh), back as it was
	void RestoreProps(EObject O)
	{
		if (O == EObject::Doors) if (UStaticMeshComponent* Door = AS47Props::PlacedMesh(FrontDoorId)) { Door->SetHiddenInGame(false); Door->ComponentTags.Remove(S47CalicheLift::HiddenOldTag()); }
		if (O == EObject::Canopy) if (UStaticMeshComponent* Ct = AS47Props::PlacedMesh(CanopyTubesId)) Ct->SetHiddenInGame(false);
		// SIGNS: the old pole sign's faces and their two red lights back (its proxy never moved: the component stayed)
		if (O == EObject::StationSigns) if (UStaticMeshComponent* Faces = AS47Props::PlacedMesh(OldSignId)) { Faces->SetHiddenInGame(false); AS47Props::SetLitPower(OldSignId, true); }
	}

	void ClearCar();
	// SIGNS-20261208 (below)
	void BuildSigns(EObject O, FBaked& B, AActor* Owner, UStaticMeshComponent* Station);
	void SyncSigns(EObject O, FBaked& B, UStaticMeshComponent* Station);
	void LampsOff(FBaked& B);
	void WalkRects(FBaked& B, bool bOn);
	FS47Rect LiftRect(const FBox2D& Box, const FString& Id);
	void FitBayKit(FBaked& B);
	void FitFireKit(FBaked& B, UStaticMeshComponent* Station);
	FVector IceHandleLocal(const FPart& P);
	void ClearBaked(EObject O, FBaked& B)
	{
		if (O == EObject::CarLift) ClearCar();
		WalkRects(B, false); B.Rects.Reset();
		if (B.Shown == 1) RestoreProps(O);
		for (const FPart& P : B.Parts) if (UStaticMeshComponent* C = P.C.Get()) C->DestroyComponent();
		for (const FOld& Old : B.Olds) if (UStaticMeshComponent* C = Old.C.Get()) C->DestroyComponent();
		for (const FBaked::FLamp& L : B.Lamps) if (ULocalLightComponent* C = L.Light.Get()) C->DestroyComponent();
		B.Parts.Reset(); B.Olds.Reset(); B.Glows.Reset(); B.Lamps.Reset(); B.SignWindow.Reset();
		B.TilesKey = -1; B.ClockShown = B.SashApplied = -1.0;
		B.StripTrace = -1;
		B.bBuilt = B.bLiftOk = B.bOldMissing = false;
		B.Shown = -1;
		B.Vis = -1;
		B.GlowShared = -1;
	}

	// An M_CoolerLit slot made a dynamic instance that follows StepExposure's cooler glow (the lift cooler's own; the old part's when the
	// stripped station has no such slot for StepExposure to find)
	void TrackCoolerLit(UStaticMeshComponent* C)
	{
		if (!C) return;
		const TArray<FName> Names = C->GetMaterialSlotNames();
		for (int32 I = 0; I < Names.Num(); ++I)
		{
			if (!Names[I].ToString().Contains(TEXT("CoolerLit"))) continue;
			const UMaterialInterface* Mi = C->GetMaterial(I);
			FLinearColor F;
			if (!Mi || !Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F)) continue;
			if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(I)) State().CoolerBase.Add(D, F);
		}
		State().CoolerGlowApplied = -1.f;
	}

	// The old parts' names on this station: SM_CalicheOld_<Name>, and for Pumps on a station with the REGULAR pump its own part too
	TArray<FString> OldNames(EObject O)
	{
		TArray<FString> Out = { OldPartName(O) };
		if (O == EObject::Pumps && !State().bNoRegular) Out.Add(TEXT("SM_CalicheOld_PumpRegular"));
		return Out;
	}

	// the old parts, in the station's own frame (exported from the same object), the station's materials by slot name, its shadow and
	// collision profile (the same whether or not the lift's plan reads)
	void MakeOld(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		AActor* Owner = Station->GetOwner();
		if (!Owner) return;
		for (const FString& OldName : OldNames(O))
		{
			UStaticMesh* OldMesh = LoadMesh(FString::Printf(TEXT("%s/Old/%s"), LiftRoot, *OldName));
			if (!OldMesh) { B.bOldMissing = true; continue; }
			UStaticMeshComponent* C = NewComponent(Owner, *(FString(TEXT("S47LiftOld")) + RowOf(O).Name), OldMesh, Station->GetComponentTransform());
			C->SetCastShadow(Station->CastShadow != 0);
			C->SetCollisionProfileName(Station->GetCollisionProfileName());
			FOld& Old = B.Olds.AddDefaulted_GetRef();
			Old.C = C; Old.Name = OldName;
			const TArray<FName> Names = C->GetMaterialSlotNames();
			Old.ToStation.Init(INDEX_NONE, Names.Num());
			for (int32 I = 0; I < Names.Num(); ++I) Old.ToStation[I] = Station->GetMaterialIndex(Names[I]);
			if (O == EObject::Cooler && Station->GetMaterialIndex(TEXT("M_CoolerLit")) == INDEX_NONE) TrackCoolerLit(C);
		}
	}

	void BuildBaked(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		B.bBuilt = true;
		AActor* Owner = Station->GetOwner();
		if (!Owner) return;
		if (!RowOf(O).bNew) MakeOld(O, B, Station); // (MODELS5: the ice box has no old part)
		const bool bNoRegular = State().bNoRegular;
		auto ShouldPlace = [bNoRegular](const FPlace& P) { return P.Role != FPlace::ERole::NeedOnly && !(P.bRegular && bNoRegular); };
		// the lift, all or nothing
		TArray<FString> Missing;
		for (const FPlace& P : B.Places) if (P.Role != FPlace::ERole::EastWing && !LoadMesh(MeshPath(O, P.Mesh))) Missing.AddUnique(P.Mesh); // (MODELS5: an EastWing model is optional)
		UStaticMeshComponent* Door = O == EObject::Doors ? AS47Props::PlacedMesh(FrontDoorId) : nullptr;
		if (O == EObject::Doors && !Door) Missing.Add(TEXT("the gasDoor prop (not placed)"));
		if (!Missing.IsEmpty())
		{
			Say(O, B.Said, FString::Printf(TEXT("%s not imported (%s/%s); %s"), *FString::Join(Missing, TEXT(", ")), LiftRoot, RowOf(O).Folder,
				B.Olds.IsEmpty() ? TEXT("and the old part is missing too") : TEXT("the old part is shown")));
			return;
		}
		int32 NMats = 0, NMatsMissing = 0;
		for (const FPlace& P : B.Places)
		{
			if (!ShouldPlace(P) || !LoadMesh(MeshPath(O, P.Mesh))) continue;
			UStaticMeshComponent* C = NewComponent(Owner, *(FString(TEXT("S47Lift")) + RowOf(O).Name), LoadMesh(MeshPath(O, P.Mesh)), P.World);
			C->SetCastShadow(true);
			if (P.bCollide) C->SetCollisionProfileName(Station->GetCollisionProfileName());
			if (P.bTint)
				if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(0)) D->SetVectorParameterValue(TEXT("TextureTint"), P.Tint);
			if (O == EObject::Cooler) TrackCoolerLit(C);
			FPart& Part = B.Parts.AddDefaulted_GetRef();
			Part.C = C; Part.Glass = P.Glass; Part.bCollide = P.bCollide; Part.Role = P.Role; Part.bRegular = P.bRegular; Part.HoseSide = P.HoseSide;
			Part.World = P.World; Part.Three = P.Three; Part.Index = P.Index; Part.bBlock = P.bBlock; Part.Block = P.Block;
			Part.Spots = P.Spots; Part.bFollow = P.bFollow; Part.bWindow = P.bWindow; Part.bSeat = P.bSeat;
			if (P.Role == FPlace::ERole::IceDoor) Part.Handle = IceHandleLocal(Part); // (MODELS5 review: read once, not each frame's look)
			// MODELS5: the soda machine's panel and the bucket's water as instances the code drives (SyncBaked)
			if (P.Role == FPlace::ERole::SodaPanel || P.Role == FPlace::ERole::MopWater)
			{
				const int32 Slot = C->GetMaterialIndex(P.Role == FPlace::ERole::SodaPanel ? TEXT("M_SodaPanel") : TEXT("M_MopWater"));
				const UMaterialInterface* Mi = Slot != INDEX_NONE ? C->GetMaterial(Slot) : nullptr;
				FLinearColor F = FLinearColor::White;
				if (Mi && (P.Role == FPlace::ERole::MopWater || Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F)))
					if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(Slot)) { Part.Sign = D; Part.SignBase = F; }
			}
			// the DIESEL dispenser: its pair of grade materials by slot name (absent: the imported REGULAR pair stays, and it is said)
			for (const TPair<FName, FString>& M : P.Materials)
			{
				const int32 Slot = C->GetMaterialIndex(M.Key);
				FString Folder, Leaf;
				M.Value.Split(TEXT("/"), &Folder, &Leaf, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
				UMaterialInterface* Mi = Slot != INDEX_NONE && FPackageName::DoesPackageExist(M.Value) ? LoadObject<UMaterialInterface>(nullptr, *(M.Value + TEXT(".") + Leaf), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
				if (Mi) { C->SetMaterial(Slot, Mi); ++NMats; }
				else ++NMatsMissing;
			}
			// the canopy's sign boxes: an instance on their slot whose glow follows the canopy tubes' flood level (SyncBaked)
			if (O == EObject::Canopy)
			{
				const int32 Slot = C->GetMaterialIndex(TEXT("M_CalicheLift_CanopySignLit"));
				const UMaterialInterface* Mi = Slot != INDEX_NONE ? C->GetMaterial(Slot) : nullptr;
				FLinearColor F;
				if (Mi && Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F))
					if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(Slot)) { Part.Sign = D; Part.SignBase = F; }
			}
			// the front door's leaf turns with gasDoor's own hinge motion (AS47Props::UseDoor): a child of the door at the hinge as the
			// closed door stands, which is the station's transform (both are placed at the same "at" under the same parent)
			if (P.Role == FPlace::ERole::FrontLeaf && Door)
			{
				const FTransform Rel = P.World.GetRelativeTransform(Station->GetComponentTransform());
				C->AttachToComponent(Door, FAttachmentTransformRules::KeepRelativeTransform);
				C->SetRelativeTransform(Rel);
				const double Off = AS47Props::IsDoorOpen(FrontDoorId) ? -1.0 : FVector::Distance(C->GetComponentLocation(), P.World.GetLocation());
				UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: Doors: the front leaf rides gasDoor's hinge (%s)"),
					Off < 0 ? TEXT("the door is open now: not measured") : *FString::Printf(TEXT("%.2f cm from the hinge point with the door shut"), Off));
			}
		}
		// Canopy: gasCanopyTubes' mesh (hidden while the lift's lenses show) also has the two strips under the shop front's awning, over
		// the door and the night window (gas_station.py 256-260: a body 20 x 2.5 cm and a lens 8 x .3 cm under it, 1.2 and 1.16 m long,
		// town x -16.72 to -16.52, the lens -16.66 to -16.58, at z 2068.9 and 2073.6). The canopy's lift has no fixture there, so the
		// strips are drawn again as boxes on the prop's own M_TubeBody and M_TubeLens instances (SyncBaked), or the awning's light would
		// hang there without a tube
		if (O == EObject::Canopy && AS47Props::PlacedMesh(CanopyTubesId))
			if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn | LOAD_Quiet))
				for (const double Az : { 2068.9, 2073.6 })
					for (const bool bLens : { false, true })
					{
						const FVector Lo = bLens ? FVector(7983.34, 8.727, Az - .58) : FVector(7983.28, 8.73, Az - .6);
						const FVector Hi = bLens ? FVector(7983.42, 8.73, Az + .58) : FVector(7983.48, 8.755, Az + .6);
						const FVector Size = Hi - Lo; // (three metres; the engine cube is a metre, centred)
						UStaticMeshComponent* C = NewComponent(Owner, TEXT("S47LiftCanopyAwning"), Cube, FTransform(FRotator::ZeroRotator, S47Three::ToUE((Lo + Hi) * .5), FVector(Size.X, Size.Z, Size.Y)));
						C->SetCastShadow(false);
						FPart& Part = B.Parts.AddDefaulted_GetRef();
						Part.C = C; Part.Role = FPlace::ERole::AwningStrip; Part.Glass = bLens ? TEXT("M_TubeLens") : TEXT("M_TubeBody");
					}
		// SIGNS-20261208: the lit slots, their lights, the door's riders, the tyre A-frame on the ground and its walk block
		if (O == EObject::NeonSigns || O == EObject::StoreFront || O == EObject::StationSigns) BuildSigns(O, B, Owner, Station);
		// D324+D326+D327 Shell & Hero Shop Extras in Station frame + counter-top jars & soda crate floor display
		if (O == EObject::StoreFront)
		{
			for (const TCHAR* ShellName : { TEXT("SM_CalicheLift_CeilingTBars"), TEXT("SM_CalicheLift_ShopPlinth"), TEXT("SM_CalicheLift_CeilingVents"), TEXT("SM_CalicheLift_WallJunctionBox"), TEXT("SM_CalicheLift_WallCalendar86") })
				if (UStaticMesh* ShellMesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/CalicheService/Lift/CounterExtras/%s.%s"), ShellName, ShellName), nullptr, LOAD_NoWarn | LOAD_Quiet))
				{
					UStaticMeshComponent* C = NewComponent(Owner, ShellName, ShellMesh, Station->GetComponentTransform());
					C->SetCastShadow(false);
					B.Parts.AddDefaulted_GetRef().C = C;
				}
			const FQuat StationRot = Station->GetComponentQuat();
			struct FHeroPlace { const TCHAR* Name; FVector ThreeAt; };
			const FHeroPlace HeroPlacements[] = {
				{ TEXT("SM_CalicheLift_JarPickledEggs"), FVector(7979.58, 6.396, 2071.85) },
				{ TEXT("SM_CalicheLift_JarMeatSticks"),  FVector(7979.58, 6.396, 2072.12) },
				{ TEXT("SM_CalicheLift_JarGumballs"),    FVector(7979.58, 6.396, 2072.40) },
				{ TEXT("SM_CalicheLift_SodaCrateStack"), FVector(7973.98, 5.446, 2074.90) },
			};
			bool bPlacedSodaCrates = false;
			for (const FHeroPlace& HP : HeroPlacements)
				if (UStaticMesh* HeroMesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/CalicheService/Lift/CounterExtras/%s.%s"), HP.Name, HP.Name), nullptr, LOAD_NoWarn | LOAD_Quiet))
				{
					UStaticMeshComponent* C = NewComponent(Owner, HP.Name, HeroMesh, FTransform(StationRot, S47Three::ToUE(HP.ThreeAt)));
					C->SetCastShadow(true);
					B.Parts.AddDefaulted_GetRef().C = C;
					if (FCString::Strcmp(HP.Name, TEXT("SM_CalicheLift_SodaCrateStack")) == 0) bPlacedSodaCrates = true;
				}
			if (bPlacedSodaCrates)
				B.Rects.Add(LiftRect(FBox2D(FVector2D(7973.72, 2074.64), FVector2D(7974.24, 2075.16)), TEXT("lift:soda_crates")));
		}
		// MODELS5: the ice box's walk block; the bay kit's fit against its walls, its boards' measured face and its blocks
		if (O == EObject::IceBox) B.Rects.Add(LiftRect(FBox2D(FVector2D(7983.00, 2068.315), FVector2D(7983.82, 2069.685)), TEXT("lift:icebox")));
		if (O == EObject::BayKit) FitBayKit(B);
		if (O == EObject::ShopKit) FitFireKit(B, Station);
		if (NMats + NMatsMissing > 0)
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s: %d grade materials set by slot name, %d not imported (the REGULAR pair stays there)"), RowOf(O).Name, NMats, NMatsMissing);
		B.bLiftOk = true;
		TArray<FString> OldList;
		for (const FOld& Old : B.Olds) OldList.Add(Old.Name);
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s built on %s: %d lift parts from %s.json, old part %s%s"),
			RowOf(O).Name, *GetNameSafe(Station->GetStaticMesh()), B.Parts.Num(), RowOf(O).Config, OldList.IsEmpty() ? (RowOf(O).bNew ? TEXT("none (a new object)") : TEXT("MISSING")) : *FString::Join(OldList, TEXT(" and ")),
			O == EObject::Pumps && bNoRegular ? TEXT(" (no REGULAR pump: Freeform's own stands there)") : TEXT(""));
	}

	void ShowBaked(EObject O, FBaked& B, const UStaticMeshComponent* Station, bool bLift)
	{
		const ECollisionEnabled::Type Col = StationCollision(Station);
		for (const FPart& P : B.Parts)
			if (UStaticMeshComponent* C = P.C.Get())
			{
				C->SetHiddenInGame(!bLift);
				C->SetCollisionEnabled(bLift && P.bCollide ? Col : ECollisionEnabled::NoCollision);
			}
		for (const FOld& Old : B.Olds)
			if (UStaticMeshComponent* C = Old.C.Get())
			{
				C->SetHiddenInGame(bLift);
				// D320: the old part keeps the station's collision under the lift (the lift parts have none but the canopy's two columns),
				// tagged so sight and shots stop on it exactly as with the lift off; before, the counter, gondolas, cooler, pumps and door
				// frame let the hunter's eye and the pistol through.
				// MODELS5 review: the bay kit's pieces do not stand where the old bench, tyres, drums and compressor stood (the rack from
				// Z 2087.11, the EastWing models by their own bounds): its hidden old part would stop sight and shots in air. Its collision
				// goes while the lift shows; the bay kit's floor pieces collide themselves (bCollide), so what stops a trace is what is seen
				// SIGNS-20261208: the shop front and the pole sign collide by their own UCX where they are seen (the old white frame stood
				// 105 mm out of the wall, the new one stands in the opening): the hidden old part's collision goes too
				const bool bOldSolid = !(bLift && (O == EObject::BayKit || O == EObject::StoreFront || O == EObject::StationSigns));
				C->SetCollisionEnabled(bOldSolid ? Col : ECollisionEnabled::NoCollision);
				if (bLift && bOldSolid) C->ComponentTags.AddUnique(S47CalicheLift::HiddenOldTag()); else C->ComponentTags.Remove(S47CalicheLift::HiddenOldTag());
			}
		// the game's own props a lift stands in for: hidden in game only (their collision, the door's block and hinge stay); back at 0
		if (O == EObject::Doors) if (UStaticMeshComponent* Door = AS47Props::PlacedMesh(FrontDoorId))
		{
			Door->SetHiddenInGame(bLift);
			// D320: the shop door's own leaf keeps its block and collision: a shut front door stops sight under the modelled leaf too
			if (bLift) Door->ComponentTags.AddUnique(S47CalicheLift::HiddenOldTag()); else Door->ComponentTags.Remove(S47CalicheLift::HiddenOldTag());
		}
		if (O == EObject::Canopy && !bLift) RestoreProps(O);
		// SIGNS-20261208: the old pole sign's faces hidden in game (the component stays: S47CalicheStreet puts the gasSign proxy on its
		// bounds) and its two red lights off with its circuit, while the new pole sign shows; back at 0. The lights wait for the sync.
		if (O == EObject::StationSigns)
		{
			if (bLift) { if (UStaticMeshComponent* Faces = AS47Props::PlacedMesh(OldSignId)) { Faces->SetHiddenInGame(true); AS47Props::SetLitPower(OldSignId, false); } }
			else RestoreProps(O);
		}
		LampsOff(B);
		// MODELS5: the car stands on the modelled lift only; the ice box's walk block only while it stands
		if (O == EObject::CarLift && !bLift) ClearCar();
		WalkRects(B, bLift);
		if (B.Shown != -1 || bLift)
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s %s (s47.look.GasModels x .%s): %d lift parts %s, %s %s"), RowOf(O).Name,
				bLift ? TEXT("on") : TEXT("off, the station's own faces"), RowOf(O).Name, B.Parts.Num(), bLift ? TEXT("shown") : TEXT("hidden"),
				*OldPartName(O), !B.Olds.IsEmpty() ? (bLift ? TEXT("hidden") : TEXT("shown")) : RowOf(O).bNew ? TEXT("none (a new object)") : TEXT("MISSING"));
		B.Shown = int8(bLift);
	}

	// A lamp's glow slots on a prop's own material objects by slot name (gasInsideTubes' kinds, gasCanopyTubes' names): whether all took
	bool ShareGlow(UStaticMeshComponent* Lamp, const UStaticMeshComponent* Source)
	{
		if (!Lamp || !Source) return false;
		const TArray<FName> Slots = Lamp->GetMaterialSlotNames();
		bool bAll = Slots.Num() > 0;
		for (int32 I = 0; I < Slots.Num(); ++I)
		{
			const int32 From = Source->GetMaterialIndex(Slots[I]);
			UMaterialInterface* Mi = From != INDEX_NONE ? Source->GetMaterial(From) : nullptr;
			if (!Mi) { bAll = false; continue; }
			if (Lamp->GetMaterial(I) != Mi) Lamp->SetMaterial(I, Mi);
		}
		return bAll;
	}

	// ---- MODELS5 ----
	// The car lift (car_lift.json): the arms' pins in the lift's frame (x = three X - 7977.4, y = 2083.0 - three Z), the home pose
	const FVector2D ArmPin[4] = { { .19, 1.725 }, { -.19, 1.725 }, { -.19, -1.725 }, { .19, -1.725 } };
	const double ArmHomeYaw[4] = { 20.0, 160.0, -160.0, -20.0 };
	constexpr double LiftOriginX = 7977.4, LiftOriginZ = 2083.0, BayFloor = 6.158, PadTop = .140, PadReach0 = .95, PadReach1 = 1.50, ArmExtMax = .55, RaiseMax = 1.80;
	struct FArmPose { double YawUE = 0.0, Ext = 0.0; bool bReach = true; };
	// An arm's yaw (Unreal degrees: the lift's +x is three +X, its +y three -Z) and extension to put its pad's centre on Target (lift metres)
	FArmPose ArmTo(int32 Arm, const FVector2D& Target)
	{
		const FVector2D D = Target - ArmPin[FMath::Clamp(Arm, 0, 3)];
		const double Reach = D.Size();
		FArmPose P;
		P.YawUE = FMath::RadiansToDegrees(FMath::Atan2(-D.Y, D.X));
		P.Ext = FMath::Clamp(Reach - PadReach0, 0.0, ArmExtMax);
		P.bReach = Reach >= PadReach0 - 1e-6 && Reach <= PadReach1 + 1e-6;
		return P;
	}
	// The lift point an arm takes on a car centred on the lift, its length along three X: AE (+a, +b), AW (-a, +b), BW (-a, -b), BE (+a, -b)
	FVector2D CarPoint(int32 Arm, double Along, double Across)
	{
		return FVector2D(Arm == 0 || Arm == 3 ? Along : -Along, Arm < 2 ? Across : -Across);
	}
	UStaticMesh* CarMesh(int32 Car)
	{
		const TConstArrayView<const TCHAR*> Cars = S47CalicheLift::CarLiftCars();
		return Cars.IsValidIndex(Car) ? LoadMesh(Cars[Car]) : nullptr;
	}
	// The car's lift points measured on its mesh: the bounds (length X, width Y, the wheels' bottom its lowest point), its wheel sockets
	// if it has them (the axles: the points 0.30 m inboard of each), else 21.5 % of the length either side of the middle and 35.6 % of the
	// width out (the modeller's 1.10 and 0.68 m on the 5.13 x 1.91 m El Alamo); then a trace up its own collision at each point gives
	// the sill's height over the wheels' bottom (none hit: the modeller's 0.17 m, and it is said)
	S47CalicheLift::FCarFit MeasureCar(UStaticMesh* Mesh, UStaticMeshComponent* Probe)
	{
		S47CalicheLift::FCarFit F;
		if (!Mesh) return F;
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Size = Box.GetSize() / 100.0;
		// (MODELS5 review: the length on the mesh's longer horizontal axis; a car modelled along Y is turned 90 degrees on the pads)
		F.bAlongY = Size.Y > Size.X;
		const FVector Along = F.bAlongY ? FVector(0, 1, 0) : FVector(1, 0, 0), Across = F.bAlongY ? FVector(1, 0, 0) : FVector(0, 1, 0);
		F.Length = F.bAlongY ? Size.Y : Size.X; F.Width = F.bAlongY ? Size.X : Size.Y; F.Height = Size.Z; F.WheelBottom = Box.Min.Z / 100.0;
		const FVector Mid = Box.GetCenter();
		TArray<FVector> Wheels;
		for (const UStaticMeshSocket* So : Mesh->Sockets)
			if (So && So->SocketName.ToString().Contains(TEXT("wheel"), ESearchCase::IgnoreCase)) Wheels.Add(So->RelativeLocation);
		if (Wheels.Num() >= 4)
		{
			double Front = -1e9, Rear = 1e9;
			for (const FVector& W : Wheels) { const double A = FVector::DotProduct(W, Along); Front = FMath::Max(Front, A); Rear = FMath::Min(Rear, A); }
			F.PointAlong = FMath::Max(.3, ((Front - Rear) * .5) / 100.0 - .30);
			F.bSockets = true;
		}
		else F.PointAlong = .215 * F.Length;
		F.PointAcross = .356 * F.Width;
		// the sill: traces up its own collision at ten points along both sides between the lift points (a tyre's tread under a lift point
		// would read near 0, a wheel arch high), only heights 0.08..0.45 m over the wheels' bottom kept, the median of those
		TArray<double> Sills;
		if (Probe)
		{
			const FTransform T = Probe->GetComponentTransform();
			for (const double Sb : { 1.0, -1.0 })
				for (const double K : { -1.0, -.5, 0.0, .5, 1.0 })
				{
					const FVector Local = Mid + Along * (K * F.PointAlong * 100.0) + Across * (Sb * F.PointAcross * 100.0) + FVector(0, 0, Box.Min.Z - Mid.Z - 20.0);
					FHitResult Hit;
					FCollisionQueryParams Q(TEXT("S47CarLiftSill"), true);
					++F.Points;
					if (Probe->LineTraceComponent(Hit, T.TransformPosition(Local), T.TransformPosition(Local + FVector(0, 0, F.Height * 60.0 + 20.0)), Q))
					{
						const double Over = T.InverseTransformPosition(Hit.ImpactPoint).Z / 100.0 - F.WheelBottom;
						if (Over >= .08 && Over <= .45) Sills.Add(Over);
					}
				}
		}
		Sills.Sort();
		F.Hits = Sills.Num();
		F.bTraced = F.Hits > 0;
		F.SillOverWheels = F.bTraced ? (F.Hits % 2 ? Sills[F.Hits / 2] : (Sills[F.Hits / 2 - 1] + Sills[F.Hits / 2]) * .5) : .17;
		F.How = FString::Printf(TEXT("%s %.2f x %.2f x %.2f m (length along %s), points %.2f along and %.2f across (%s), sill %.3f m over the wheels' bottom (%s)"),
			*Mesh->GetName(), F.Length, F.Width, F.Height, F.bAlongY ? TEXT("Y") : TEXT("X"), F.PointAlong, F.PointAcross, F.bSockets ? TEXT("from its wheel sockets") : TEXT("from its bounds: no wheel sockets"),
			F.SillOverWheels, F.bTraced ? *FString::Printf(TEXT("median of %d of %d traces in 0.08..0.45 m"), F.Hits, F.Points) : TEXT("not traced: the modeller's 0.17"));
		return F;
	}
	void ClearCar()
	{
		FState& S = State();
		if (UStaticMeshComponent* C = S.Car.Get()) C->DestroyComponent();
		S.Car.Reset();
		S.CarApplied = { -1.0, -2 };
	}
	// The lift's walk blocks (the ice box's, the bay kit's) while it shows: the web's own rectangles in the road area
	void WalkRects(FBaked& B, bool bOn)
	{
		AS47Web* Web = State().IceWeb.Get();
		if (!Web || B.Rects.IsEmpty() || B.bRectsOn == bOn) return;
		TArray<FS47Rect>& Rects = Web->CollidersMutable(TEXT("road"));
		for (const FS47Rect& Mine : B.Rects) Rects.RemoveAll([&Mine](const FS47Rect& R) { return R.Id == Mine.Id; });
		if (bOn) Rects.Append(B.Rects);
		B.bRectsOn = bOn;
	}
	FS47Rect LiftRect(const FBox2D& Box, const FString& Id)
	{
		FS47Rect R;
		R.MinX = Box.Min.X; R.MaxX = Box.Max.X; R.MinZ = Box.Min.Y; R.MaxZ = Box.Max.Y; R.Id = Id;
		return R;
	}
	// MODELS5 review: the fire kit onto the east wall's inner face, traced on the station from inside the shop at the kit's height (no
	// hit between x 7982.6 and 7983.2: the first guess stays, said)
	void FitFireKit(FBaked& B, UStaticMeshComponent* Station)
	{
		double WallX = FireWallX;
		bool bHit = false;
		if (Station)
		{
			FHitResult Hit;
			const FVector From = S47Three::ToUE(7982.2, 6.60, FireZ), To = S47Three::ToUE(7983.6, 6.60, FireZ);
			if (Station->LineTraceComponent(Hit, From, To, FCollisionQueryParams(TEXT("S47FireKitWall"), true)))
			{
				const double X = Hit.ImpactPoint.X / 100.0;
				if (X > 7982.6 && X < 7983.2) { WallX = X; bHit = true; }
			}
		}
		int32 N = 0;
		for (FPart& P : B.Parts)
			if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::FireKit)
			{
				FVector L = C->GetComponentLocation();
				L.X = WallX * 100.0;
				C->SetWorldLocation(L);
				P.World.SetLocation(L);
				P.Three.X = WallX;
				++N;
			}
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: ShopKit: the extinguisher, bracket and FIRE sign (%d) on the east wall inside the shop at x %.3f, z %.2f (%s)"),
			N, WallX, FireZ, bHit ? TEXT("the wall's face traced") : TEXT("not traced: the first guess"));
	}

	// SIGNS review (OptionalOld): whether the stripped station still has the object's own faces, traced as FitFireKit traces the wall.
	// StoreFront: across the old frame and pane (the strip box x 7983.02..7983.14) at y 6.5, z 2073; StationSigns: across the old pole
	// at x 7993.15, z 2042 (y 5, below the faces), along x and along z. A station stripped before wave 6 still has them: a hit
	int8 TraceOldFaces(EObject O, UStaticMeshComponent* Station)
	{
		if (!Station) return -1;
		struct FSeg { FVector A, B; };
		TArray<FSeg> Segs;
		if (O == EObject::StoreFront) Segs.Add({ FVector(7982.90, 6.5, 2073.0), FVector(7983.26, 6.5, 2073.0) });
		else if (O == EObject::StationSigns)
		{
			Segs.Add({ FVector(7992.75, 5.0, 2042.0), FVector(7993.55, 5.0, 2042.0) });
			Segs.Add({ FVector(7993.15, 5.0, 2041.60), FVector(7993.15, 5.0, 2042.40) });
		}
		else return -1;
		for (const FSeg& G : Segs)
		{
			FHitResult Hit;
			if (Station->LineTraceComponent(Hit, S47Three::ToUE(G.A.X, G.A.Y, G.A.Z), S47Three::ToUE(G.B.X, G.B.Y, G.B.Z), FCollisionQueryParams(TEXT("S47OldFacesLeft"), true)))
				return 1;
		}
		return 0;
	}
	// MODELS5 review, BayKit: what the bay's routes keep clear (three X and Z): no block may lie in one, nor outside the bay's walls
	struct FKeep { const TCHAR* What; FBox2D Box; };
	TConstArrayView<FKeep> BayKitKeeps()
	{
		static const FKeep Keeps[] = {
			{ TEXT("door 6's opening (Z 2083.855..2085.105, 1.05 m in)"), FBox2D(FVector2D(7973.2, 2083.855), FVector2D(7974.25, 2085.105)) },
			{ TEXT("the Cover stand (7974.18, 2085.51)"), FBox2D(FVector2D(7973.88, 2085.21), FVector2D(7974.48, 2085.81)) },
			{ TEXT("the BellSwitch stand (7976.70, 2085.89)"), FBox2D(FVector2D(7976.40, 2085.59), FVector2D(7977.00, 2086.19)) },
			{ TEXT("the FirstAid stand (7977.55, 2085.89)"), FBox2D(FVector2D(7977.25, 2085.59), FVector2D(7977.85, 2086.19)) },
			{ TEXT("the north lane (Z 2085.27..2087.0 east of the west corner: 1.73 m of the modeller's 1.84 kept)"), FBox2D(FVector2D(7974.0, 2085.27), FVector2D(7980.4, 2087.0)) },
			{ TEXT("the north-east corner (1.2 m north of the gate's jamb, Z 2084.8)"), FBox2D(FVector2D(7980.4, 2084.8), FVector2D(7982.4, 2086.0)) },
			{ TEXT("the gate and its jambs (Z 2081.2..2084.8)"), FBox2D(FVector2D(7981.2, 2081.0), FVector2D(7982.4, 2085.0)) },
			{ TEXT("the breaker stand (7981.55, 2080.32)"), FBox2D(FVector2D(7981.25, 2080.02), FVector2D(7981.85, 2080.62)) },
			// INT-D321: the workshop locker bank (FS47MidnightStation::SetPartsCabinets, x 7978.10 +- 1.63 against the north wall, the cube's
			// 0.81 m deep; the modelled bank 0.45 m), which stands in every mode now (ONE-STATION .Fixtures): no EastWing spot into it
			{ TEXT("the workshop locker bank (x 7976.47..7979.73, Z 2086.97..)"), FBox2D(FVector2D(7976.47, 2086.97), FVector2D(7979.73, 2087.78)) },
		};
		return MakeArrayView(Keeps);
	}
	// The first keep or other block a footprint lies in (by more than a centimetre), or the bay's walls it crosses; empty when clear
	FString BayKitClash(const FBox2D& Box, const TArray<TPair<FString, FBox2D>>& Others)
	{
		auto Into = [&Box](const FBox2D& O) { return Box.Min.X < O.Max.X - .01 && Box.Max.X > O.Min.X + .01 && Box.Min.Y < O.Max.Y - .01 && Box.Max.Y > O.Min.Y + .01; };
		if (Box.Min.X < 7973.2 - .01 || Box.Max.X > 7982.4 + .01 || Box.Min.Y < 2078.22 - .01 || Box.Max.Y > 2087.78 + .01) return TEXT("the bay's walls");
		for (const FKeep& K : BayKitKeeps()) if (Into(K.Box)) return K.What;
		for (const TPair<FString, FBox2D>& O : Others) if (Into(O.Value)) return O.Key;
		return FString();
	}
	FBox2D FootOf(const UStaticMeshComponent* C) { const FBox Bx = C->Bounds.GetBox(); return FBox2D(FVector2D(Bx.Min.X, Bx.Min.Y) / 100.0, FVector2D(Bx.Max.X, Bx.Max.Y) / 100.0); }
	FString PartName(const FPart& P) { const UStaticMeshComponent* C = P.C.Get(); return C && C->GetStaticMesh() ? C->GetStaticMesh()->GetName() : FString(TEXT("?")); }

	// MODELS5 BayKit: the EastWing models put against their walls by their own bounds (bottom on the bay floor or at its height, the
	// footprint centred on the plan's point, the back on the wall plane: west X 7973.2, north Z 2087.78, east X 7982.4), each at the first
	// of its spots whose footprint keeps the routes clear (else left out, said), the pegboards' front measured from the placed boards and
	// the dress, its tools and the wall tools hung on it; the walk blocks from the placements' collision and the floor models' bounds
	void FitBayKit(FBaked& B)
	{
		constexpr double WestX = 7973.2, NorthZ = 2087.78, EastX = 7982.4;
		double Face = -1e9;
		int32 NBoards = 0, NLeft = 0;
		auto Fit = [](UStaticMeshComponent* C, const FPart& P, double WallFace)
		{
			const FBox Bx = C->Bounds.GetBox(); // (Unreal cm; X three X, Y three Z, Z up)
			const FVector Want = S47Three::ToUE(P.Three);
			FVector Move(Want.X - Bx.GetCenter().X, Want.Y - Bx.GetCenter().Y, Want.Z - Bx.Min.Z);
			if (P.Index == 1) Move.X = WestX * 100.0 - Bx.Min.X;
			else if (P.Index == 2) Move.Y = NorthZ * 100.0 - Bx.Max.Y;
			else if (P.Index == 3) Move.X = EastX * 100.0 - Bx.Max.X;
			else if (P.Index == 4) Move.X = WallFace * 100.0 - Bx.Min.X;
			C->SetWorldLocation(C->GetComponentLocation() + Move);
			C->UpdateBounds();
		};
		// the placements' own blocks first (the modeller's, checked offline in the self-test), then each EastWing model's as it is fitted
		TArray<TPair<FString, FBox2D>> Taken;
		for (const FPart& P : B.Parts) if (P.C.IsValid() && P.bBlock && P.Role != FPlace::ERole::EastWing) Taken.Add({ PartName(P), P.Block });
		int32 LastSpot = INDEX_NONE;
		for (FPart& P : B.Parts)
		{
			UStaticMeshComponent* C = P.C.Get();
			if (!C || P.Role != FPlace::ERole::EastWing || P.Index == 4) continue;
			const FString Name = PartName(P);
			FString Why;
			P.Spot = INDEX_NONE;
			for (int32 K = 0; K < P.Spots.Num(); ++K)
			{
				if (P.bFollow && K != LastSpot) continue;
				const FPlace::FSpot& Sp = P.Spots[K];
				P.Three = Sp.Three; P.Index = Sp.Wall;
				C->SetWorldLocationAndRotation(S47Three::ToUE(Sp.Three), FRotator(0, Sp.Yaw, 0));
				C->UpdateBounds();
				Fit(C, P, 0.0);
				const FBox2D Foot = FootOf(C);
				const FString Clash = P.bBlock ? BayKitClash(Foot, Taken) : FString();
				if (!Clash.IsEmpty()) { Why += FString::Printf(TEXT(" spot %d: in %s;"), K + 1, *Clash); continue; }
				P.Spot = K;
				P.World = C->GetComponentTransform();
				if (P.bBlock)
				{
					P.Block = Foot;
					Taken.Add({ Name, Foot });
					UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: BayKit: %s at spot %d of %d%s: block x %.3f..%.3f z %.3f..%.3f, clear of the route marks and the other blocks%s"),
						*Name, K + 1, P.Spots.Num(), K == 0 ? TEXT(" (the plan's)") : TEXT(""), Foot.Min.X, Foot.Max.X, Foot.Min.Y, Foot.Max.Y, *Why);
				}
				break;
			}
			LastSpot = P.Spot;
			if (P.Spot == INDEX_NONE)
			{
				// (no spot clear: left out rather than standing in a route; the bay has the same things without it)
				UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: BayKit: %s left out: no spot keeps the routes clear (%s)"), *Name, P.bFollow ? TEXT(" the model it hangs over is left out") : *Why);
				C->DestroyComponent();
				P.C.Reset();
				P.bBlock = false;
				++NLeft;
				continue;
			}
			if (C->GetStaticMesh() && C->GetStaticMesh()->GetName() == TEXT("SM_EW_Pegboard")) { Face = FMath::Max(Face, C->Bounds.GetBox().Max.X / 100.0); ++NBoards; }
		}
		if (NBoards == 0) Face = WestX + .012; // (no board: the modeller's assumed face, 7973.212)
		int32 NHung = 0;
		for (FPart& P : B.Parts)
		{
			UStaticMeshComponent* C = P.C.Get();
			if (!C) continue;
			if (P.Role == FPlace::ERole::EastWing && P.Index == 4) { Fit(C, P, Face); P.Spot = 0; }
			if (P.Role == FPlace::ERole::PegHung)
			{
				// y = 0 of the dress is the board's face: the pivot's X onto the measured face (yaw -90: the local -Y is the wall side)
				FVector L = C->GetComponentLocation();
				const double Shift = Face * 100.0 - P.World.GetLocation().X;
				L.X += Shift;
				C->SetWorldLocation(L);
				P.World.SetLocation(L);
				++NHung;
			}
		}
		for (FPart& P : B.Parts)
		{
			UStaticMeshComponent* C = P.C.Get();
			if (!C || !P.bBlock) continue;
			B.Rects.Add(LiftRect(P.Block, FString::Printf(TEXT("lift:baykit:%d"), B.Rects.Num())));
		}
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: BayKit: %d EastWing pegboards, their front measured at x %.4f (%.1f cm off the wall; the modeller assumed 1.2 cm), %d pieces hung on it, %d walk blocks, %d EastWing models left out"),
			NBoards, Face, (Face - WestX) * 100.0, NHung, B.Rects.Num(), NLeft);
	}
	const FVector IceAxis = FVector(-0.3796, 0.0, 0.9252).GetSafeNormal();
	constexpr float IceFull = 105.f, IceSpeed = 170.f;
	// a component of the ice box (its cabinet, doors and bags): the handle's sight line may end on it
	bool IsIcePart(const UPrimitiveComponent* C)
	{
		if (!C) return false;
		for (const FPart& P : State().Baked[int32(EObject::IceBox)].Parts) if (P.C.Get() == C) return true;
		return false;
	}
	// a door's handle in the door's own frame (closed), from ice_box.json marks
	FVector IceHandleLocal(const FPart& P)
	{
		FVector H;
		if (!Vec(Obj(Obj(Config(EObject::IceBox), TEXT("marks")), P.Index == 0 ? TEXT("handle_left") : TEXT("handle_right")), TEXT("centre_three_m"), H)) return FVector::ZeroVector;
		return P.World.InverseTransformPosition(S47Three::ToUE(H));
	}

	// Each frame, cheap: the old parts keep the station's material objects (the look modules' instances, made later or remade), the parts
	// follow the station's own visibility (the web's areas), the lamps take the tube props' own glow instances and their visibility (a power
	// cut, the back rooms' mask), the canopy's signs its flood level, the REGULAR pump's stowed hose the filling
	void SyncBaked(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		for (const FOld& Old : B.Olds)
			if (UStaticMeshComponent* C = Old.C.Get(); C && !C->bHiddenInGame)
				for (int32 I = 0; I < Old.ToStation.Num(); ++I)
					if (Old.ToStation[I] != INDEX_NONE)
						if (UMaterialInterface* Mi = Station->GetMaterial(Old.ToStation[I]); Mi && C->GetMaterial(I) != Mi) C->SetMaterial(I, Mi);
		const bool bVis = Station->IsVisible();
		if (B.Vis != int8(bVis))
		{
			B.Vis = int8(bVis);
			for (const FPart& P : B.Parts) if (UStaticMeshComponent* C = P.C.Get(); C && P.Role != FPlace::ERole::FrontLeaf && P.Role != FPlace::ERole::DoorRider) C->SetVisibility(bVis);
			for (const FOld& Old : B.Olds) if (UStaticMeshComponent* C = Old.C.Get()) C->SetVisibility(bVis);
			if (O == EObject::CarLift) if (UStaticMeshComponent* Car = State().Car.Get()) Car->SetVisibility(bVis);
		}
		if (B.Shown != 1) return;
		switch (O)
		{
		case EObject::Tubes:
		{
			const UStaticMeshComponent* Tubes = AS47Props::PlacedMesh(TubesId);
			const bool bLit = Tubes && Tubes->IsVisible() && !Tubes->bHiddenInGame;
			auto Kind = [](const FString& Slot) { return Slot.Contains(TEXT("Flicker")) ? 2 : Slot.Contains(TEXT("Dead")) ? 1 : 0; };
			// gasInsideTubes' glow material per kind (lit, dead, flicker), looked up once a frame for all 26 lamps
			UMaterialInterface* Glows[3] = { nullptr, nullptr, nullptr };
			if (Tubes)
			{
				const TArray<FName> TubeSlots = Tubes->GetMaterialSlotNames();
				for (int32 I = 0; I < TubeSlots.Num(); ++I)
				{
					const FString Slot = TubeSlots[I].ToString();
					if (Slot.Contains(TEXT("InTube")) && !Glows[Kind(Slot)]) Glows[Kind(Slot)] = Tubes->GetMaterial(I);
				}
			}
			for (const FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C || P.Glass.IsEmpty()) continue;
				UMaterialInterface* Glow = Glows[Kind(P.Glass)];
				const int32 GlassSlot = C->GetMaterialIndex(FName(*P.Glass));
				if (Glow && GlassSlot != INDEX_NONE && C->GetMaterial(GlassSlot) != Glow) C->SetMaterial(GlassSlot, Glow);
				// no glow material to share: the lamp is not drawn (an unlit WorldGrid tube would be worse than the lens under it)
				C->SetHiddenInGame(!(bLit && Glow && GlassSlot != INDEX_NONE));
			}
			break;
		}
		case EObject::Canopy:
		{
			// gasCanopyTubes stays (its lights hang on it, AS47Props' lit instances live there); only its own lens mesh is hidden in game,
			// and only while every lift lens and awning strip has its glow: else (a slot the prop lacks) its own mesh shows as before and
			// the lift's lenses and strips hide, so the canopy never stands without a lit tube
			UStaticMeshComponent* Ct = AS47Props::PlacedMesh(CanopyTubesId);
			bool bShare = Ct != nullptr;
			int32 NLamps = 0;
			for (FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C || !Ct) continue;
				if (P.Role == FPlace::ERole::CanopyLamp) { ++NLamps; bShare &= ShareGlow(C, Ct); }
				else if (P.Role == FPlace::ERole::AwningStrip)
				{
					const int32 From = Ct->GetMaterialIndex(FName(*P.Glass));
					UMaterialInterface* Mi = From != INDEX_NONE ? Ct->GetMaterial(From) : nullptr;
					if (Mi && C->GetMaterial(0) != Mi) C->SetMaterial(0, Mi);
					bShare &= Mi != nullptr;
				}
			}
			bShare &= NLamps > 0;
			if (B.GlowShared != int8(bShare))
			{
				if (B.GlowShared != -1 || !bShare)
					UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: Canopy: %s"), bShare ? TEXT("the lift's lenses on gasCanopyTubes' glow, its own mesh hidden")
						: TEXT("a lens or strip slot is not on gasCanopyTubes (or it is not placed): its own mesh shows, the lift's lenses hide"));
				B.GlowShared = int8(bShare);
			}
			if (Ct && Ct->bHiddenInGame != bShare) Ct->SetHiddenInGame(bShare);
			// GetVisibleFlag, not IsVisible: this code hides Ct's own mesh in game just above, and IsVisible is false for a component hidden
			// in game, so the lenses went out with it (first pictures 8 Dec: empty frames over a lit forecourt)
			const bool bLit = bShare && Ct->GetVisibleFlag();
			const float Level = AS47Props::LitLevel(CanopyTubesId);
			const float K = Level < 0.f ? 1.f : Level;
			for (FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C) continue;
				if ((P.Role == FPlace::ERole::CanopyLamp || P.Role == FPlace::ERole::AwningStrip) && C->bHiddenInGame != !bLit) C->SetHiddenInGame(!bLit);
				if (UMaterialInstanceDynamic* D = P.Sign.Get(); D && FMath::Abs(P.SignApplied - K) > 1e-3f)
				{
					P.SignApplied = K;
					D->SetVectorParameterValue(TEXT("EmissiveFactor"), P.SignBase * K);
				}
			}
			break;
		}
		case EObject::Doors:
		{
			// the leaf rides the door: the web's area visibility is the door's own
			const UStaticMeshComponent* Door = AS47Props::PlacedMesh(FrontDoorId);
			for (const FPart& P : B.Parts)
				if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::FrontLeaf && Door && C->GetVisibleFlag() != Door->GetVisibleFlag())
					C->SetVisibility(Door->GetVisibleFlag());
			break;
		}
		case EObject::Pumps:
		{
			const int32 Filling = State().PumpFilling;
			for (const FPart& P : B.Parts)
				if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::Hose)
				{
					const bool bHide = P.bRegular && Filling != 0 && P.HoseSide == Filling;
					if (C->bHiddenInGame != bHide) C->SetHiddenInGame(bHide);
				}
			break;
		}
		case EObject::CarLift:
		{
			// the plan's raise and car (posed only when it changed): carriages and rams up, the arms to the car's measured points or home
			FState& S = State();
			const S47CalicheLift::FCarLiftPlan Plan = S.CarPlan;
			// (MODELS5 review: applied once per plan even when its car does not load, said once: nothing re-poses every frame)
			if (Plan.Raise == S.CarApplied.Raise && Plan.Car == S.CarApplied.Car && Plan.bTurned == S.CarApplied.bTurned) break;
			ClearCar();
			S.CarApplied = Plan;
			const double Raise = FMath::Clamp(Plan.Raise, 0.0, RaiseMax);
			UStaticMesh* CarM = Plan.Car != INDEX_NONE ? CarMesh(Plan.Car) : nullptr;
			if (Plan.Car != INDEX_NONE && !CarM && !S.bCarMissingSaid)
			{
				S.bCarMissingSaid = true;
				UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: CarLift: the plan's car (%s) is not imported: the lift goes up empty"), *FString(S47CalicheLift::CarLiftCars()[Plan.Car]));
			}
			FVector2D Points[4];
			for (int32 K = 0; K < 4; ++K) Points[K] = ArmPin[K] + PadReach0 * FVector2D(FMath::Cos(FMath::DegreesToRadians(ArmHomeYaw[K])), -FMath::Sin(FMath::DegreesToRadians(ArmHomeYaw[K])));
			if (CarM)
			{
				AActor* Owner = Station->GetOwner();
				UStaticMeshComponent* C = Owner ? NewComponent(Owner, TEXT("S47LiftCar"), CarM, FTransform(FRotator(0, Plan.bTurned ? 180.0 : 0.0, 0), S47Three::ToUE(LiftOriginX, BayFloor + 3.0, LiftOriginZ))) : nullptr;
				if (C)
				{
					// measured once per car, on the car itself before it is put on the pads (its collision on for the trace only)
					C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					C->SetCollisionResponseToAllChannels(ECR_Ignore);
					C->RecreatePhysicsState();
					S.CarFit = MeasureCar(CarM, C);
					const S47CalicheLift::FCarFit& F = S.CarFit;
					if (F.Length > 5.6 || F.Width > 2.05)
					{
						UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: CarLift: %s is too big for the pads (5.6 x 2.05 m at most): the lift goes up empty"), *F.How);
						C->DestroyComponent();
						CarM = nullptr;
					}
				}
				if (CarM && C)
				{
					const S47CalicheLift::FCarFit& F = S.CarFit;
					// (a car modelled along Y turned a quarter more, so its length lies along the lift's X as the arms expect)
					if (F.bAlongY) C->SetWorldRotation(C->GetComponentRotation() + FRotator(0, 90.0, 0));
					// MODELS5 review: sight and shots stop on the raised car (Visibility only: the clerk's walk is the web's, not physics; the
					// figures' paths take its footprint, CarLiftFigureBlock)
					C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					C->SetCollisionResponseToAllChannels(ECR_Ignore);
					C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
					C->RecreatePhysicsState();
					const FBox Box = CarM->GetBoundingBox();
					const FRotator Yaw = C->GetComponentRotation();
					const FVector Mid = Box.GetCenter();
					const double WheelsAt = BayFloor + Raise + PadTop - F.SillOverWheels;
					FVector At = S47Three::ToUE(LiftOriginX, 0.0, LiftOriginZ) - Yaw.RotateVector(FVector(Mid.X, Mid.Y, 0.0));
					At.Z = WheelsAt * 100.0 - Box.Min.Z;
					C->SetWorldLocation(At);
					C->SetCastShadow(true);
					C->SetVisibility(Station->IsVisible());
					S.Car = C;
					for (int32 K = 0; K < 4; ++K) Points[K] = CarPoint(K, F.PointAlong, F.PointAcross);
					UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: CarLift: %s stands on the pads at a raise of %.2f m (its wheels' bottom %.3f m over the bay floor, its underside clear of a walker under it: %s)"),
						*F.How, Raise, WheelsAt - BayFloor, WheelsAt - BayFloor + F.SillOverWheels > 1.90 ? TEXT("yes") : TEXT("NO"));
				}
			}
			int32 NReach = 0;
			for (const FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C) continue;
				const FVector Up(0, 0, Raise * 100.0);
				// (if/else, not a switch over ERole: -Wswitch-enum)
				if (P.Role == FPlace::ERole::LiftCarriage) C->SetWorldLocation(P.World.GetLocation() + Up);
				else if (P.Role == FPlace::ERole::LiftRam) C->SetWorldLocation(P.World.GetLocation() + Up * .5);
				else if (P.Role == FPlace::ERole::LiftArm || P.Role == FPlace::ERole::LiftArmExt)
				{
					const FArmPose A = ArmTo(P.Index, Points[P.Index]);
					NReach += P.Role == FPlace::ERole::LiftArm && A.bReach ? 1 : 0;
					const FRotator R(0, A.YawUE, 0);
					const double Out = P.Role == FPlace::ERole::LiftArmExt ? A.Ext * 100.0 : 0.0;
					C->SetWorldLocationAndRotation(P.World.GetLocation() + Up + R.RotateVector(FVector(Out, 0, 0)), R);
				}
			}
			if (CarM && NReach < 4) UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: CarLift: %d of 4 arms reach the car's points (0.95 to 1.50 m from the pins); the others stop at their limit"), NReach);
			break;
		}
		case EObject::SodaMachine:
		{
			// the lit panel follows the shop's power: the inside tubes' own visibility and level (a cut, the web's areas)
			const UStaticMeshComponent* Tubes = AS47Props::PlacedMesh(TubesId);
			const float Level = AS47Props::LitLevel(TubesId);
			const float K = !Tubes || (Tubes->GetVisibleFlag() && !Tubes->bHiddenInGame) ? (Level < 0.f ? 1.f : Level) : 0.f;
			for (FPart& P : B.Parts)
				if (UMaterialInstanceDynamic* D = P.Sign.Get(); D && P.Role == FPlace::ERole::SodaPanel && FMath::Abs(P.SignApplied - K) > 1e-3f)
				{
					P.SignApplied = K;
					D->SetVectorParameterValue(TEXT("EmissiveFactor"), P.SignBase * K);
				}
			break;
		}
		case EObject::ShopKit:
		{
			// the bucket's water from clean (0.030, 0.045, 0.040) toward dirty (0.11, 0.085, 0.045): Night Shift's mop water
			FState& S = State();
			for (FPart& P : B.Parts)
				if (UMaterialInstanceDynamic* D = P.Sign.Get(); D && P.Role == FPlace::ERole::MopWater && FMath::Abs(P.SignApplied - S.MopDirt) > 1e-3f)
				{
					P.SignApplied = S.MopDirt;
					D->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.030f, .045f, .040f), FLinearColor(.11f, .085f, .045f), S.MopDirt));
				}
			break;
		}
		case EObject::IceBox:
		{
			FState& S = State();
			for (const FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C || P.Role != FPlace::ERole::IceDoor) continue;
				const int32 D = FMath::Clamp(P.Index, 0, 1);
				if (S.IceApplied[D] == S.IceOpen[D]) continue;
				S.IceApplied[D] = S.IceOpen[D];
				// the door turns about its own hinge axis (along the sloped front): left +, right - (out and away from each other)
				const double Sign = D == 0 ? 1.0 : -1.0;
				C->SetWorldLocationAndRotation(P.World.GetLocation(), FQuat(P.World.GetRotation().RotateVector(IceAxis), FMath::DegreesToRadians(Sign * S.IceOpen[D])) * P.World.GetRotation());
			}
			break;
		}
		case EObject::NeonSigns:
		case EObject::StoreFront:
		case EObject::StationSigns:
			SyncSigns(O, B, Station);
			break;
		case EObject::Checkout:
		case EObject::Counter:
		case EObject::Gondola:
		case EObject::Cooler:
		case EObject::YardBin:
		case EObject::Goods:
		case EObject::BayKit: // (nothing moves: placed once by FitBayKit)
		case EObject::Count:
			break;
		}
	}

	void StepCoolerGlow()
	{
		FState& S = State();
		for (auto It = S.CoolerBase.CreateIterator(); It; ++It) if (!It->Key.IsValid()) It.RemoveCurrent();
		if (S.CoolerGlowApplied == S.CoolerGlow) return;
		S.CoolerGlowApplied = S.CoolerGlow;
		for (const auto& Pair : S.CoolerBase)
			if (UMaterialInstanceDynamic* D = Pair.Key.Get()) D->SetVectorParameterValue(TEXT("EmissiveFactor"), Pair.Value * S.CoolerGlow);
	}
}
// ---- SIGNS-20261208 (wave 6): the neon signs, the shop front, the station's signs ----
namespace S47CalicheLiftLocal
{
	// The lit groups: a neon sign's colour is its sign's index times 8 plus the colour; the pole sign's own above 1000
	enum : int32 { GroupFace = 1000, GroupPrice, GroupReader, GroupBulbA, GroupBulbB, GroupGoose };
	constexpr int32 NeonColours = 7; // red, blue, green, amber, white, pink, and the lit plastic (M_SignLit: the clock's dial, the beer sign)
	const TCHAR* const NeonSlotNames[NeonColours] = { TEXT("M_NeonRed"), TEXT("M_NeonBlue"), TEXT("M_NeonGreen"), TEXT("M_NeonAmber"), TEXT("M_NeonWhite"), TEXT("M_NeonPink"), TEXT("M_SignLit") };
	// (each light's colour: the tube's emission in materials.json, the lit plastic a warm white)
	const FLinearColor NeonLightColours[NeonColours] = { FLinearColor(1.f, .08f, .04f), FLinearColor(.15f, .30f, 1.f), FLinearColor(.15f, 1.f, .25f), FLinearColor(1.f, .50f, .08f),
		FLinearColor(.80f, .90f, 1.f), FLinearColor(1.f, .15f, .50f), FLinearColor(1.f, .85f, .65f) };
	constexpr int32 LitPlastic = 6;
	// faint: the README's 3 W per colour in Blender, a glow on the sill and the wall, not a lamp (tuned in the game)
	constexpr float NeonLumens = 30.f, PlasticLumens = 22.f, NeonReachCm = 150.f;
	// the goosenecks: warm white, about 2700 K, a 125 degree cone, 3 m reach (station_signs.json lights_for_the_game)
	constexpr float GooseLumens = 500.f, GooseReachCm = 350.f, GooseOuterDeg = 62.5f, GooseInnerDeg = 30.f;
	// the pay sash: a knock raises it a hand's width (the attendant's "slides it open a hand's width"), 0.44 m at most (the README)
	constexpr double SashHandWidth = .12, SashTravel = .44, SashSpeed = .25;
	// the arrow's chase: A bright and B dim, then the other way, twice a second; a stuttering tube dims to this between its flashes
	constexpr float BulbDim = .06f, TubeDim = .12f;
	constexpr double ChaseHz = 2.0;
	// every light of the three sets: drawn to 30 m, faded over the last 5 m, none on the Low tier (S47FxPass::Tier, as the FX)
	constexpr float LampDrawCm = 3000.f, LampFadeCm = 500.f;
	bool LampsAllowed()
	{
		const US47Main* M = State().Main.Get();
		return S47FxPass::Tier(M) != S47FxPass::ETier::Low;
	}
	bool IsCalicheAAA()
	{
		static IConsoleVariable* V = nullptr;
		if (!V) V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.CalicheAAA"));
		return !V || V->GetInt() != 0;
	}

	int32 SignGroup(int32 Sign, int32 Colour) { return Sign * 8 + Colour; }
	FString SlotBase(const FName& Slot) { FString S = Slot.ToString(); int32 Dot = INDEX_NONE; if (S.FindChar(TEXT('.'), Dot)) S.LeftInline(Dot); return S; }
	int32 NeonColourOf(const FString& Slot) { for (int32 I = 0; I < NeonColours; ++I) if (Slot == NeonSlotNames[I]) return I; return INDEX_NONE; }
	int32 PoleGroupOf(const FString& Slot)
	{
		if (Slot == TEXT("M_SignFaceLit")) return GroupFace;
		if (Slot == TEXT("M_SignPriceLit")) return GroupPrice;
		if (Slot == TEXT("M_SignReaderLit")) return GroupReader;
		if (Slot == TEXT("M_SignBulbA")) return GroupBulbA;
		if (Slot == TEXT("M_SignBulbB")) return GroupBulbB;
		if (Slot == TEXT("M_GooseLens")) return GroupGoose;
		return INDEX_NONE;
	}
	// A tile's mesh suffix for a character (station_signs.json cells), empty for one the atlas does not have
	FString TileSuffix(TCHAR Ch, bool bDigit)
	{
		if ((Ch >= TEXT('0') && Ch <= TEXT('9')) || (!bDigit && Ch >= TEXT('A') && Ch <= TEXT('Z'))) return FString::Chr(Ch);
		if (Ch == TEXT(' ')) return TEXT("Blank");
		if (Ch == TEXT('-')) return TEXT("Dash");
		if (bDigit) return FString();
		switch (Ch)
		{
		case TEXT('.'): return TEXT("Period");
		case TEXT(','): return TEXT("Comma");
		case TEXT('!'): return TEXT("Bang");
		case TEXT('?'): return TEXT("Query");
		case TEXT('&'): return TEXT("And");
		case TEXT('\''): return TEXT("Apos");
		case TEXT('/'): return TEXT("Slash");
		case TEXT('$'): return TEXT("Dollar");
		case TCHAR(0x00A2): return TEXT("Cent");
		case TEXT(':'): return TEXT("Colon");
		default: return FString();
		}
	}
	FString TileMesh(bool bDigit, const FString& Suffix) { return (bDigit ? TEXT("Tiles/SM_CalicheLift_SignDigit_") : TEXT("Tiles/SM_CalicheLift_SignLetter_")) + Suffix; }

	// A lit slot as an instance the code drives (its EmissiveFactor as imported is the base); false when the slot has none
	bool AddGlow(FBaked& B, UStaticMeshComponent* C, int32 Slot, int32 Group)
	{
		const UMaterialInterface* Mi = C ? C->GetMaterial(Slot) : nullptr;
		FLinearColor F;
		if (!Mi || !Mi->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")), F)) return false;
		UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(Slot);
		if (!D) return false;
		FBaked::FGlow& G = B.Glows.AddDefaulted_GetRef();
		G.Mid = D; G.Base = F; G.Group = Group;
		return true;
	}
	// A light beside a sign: movable, no shadows, no volumetric scattering, dark until the sync gives it its level
	template <class TLight>
	TLight* NewLamp(AActor* Owner, const TCHAR* Label, const FVector& AtUE, const FLinearColor& Colour, float ReachCm)
	{
		TLight* L = NewObject<TLight>(Owner, MakeUniqueObjectName(Owner, TLight::StaticClass(), Label));
		Owner->AddInstanceComponent(L);
		L->SetMobility(EComponentMobility::Movable);
		if (USceneComponent* Root = Owner->GetRootComponent()) L->SetupAttachment(Root);
		L->SetIntensityUnits(ELightUnits::Lumens);
		L->SetIntensity(0.f);
		L->SetLightColor(Colour);
		L->SetAttenuationRadius(ReachCm);
		L->SetCastShadows(false);
		L->SetVolumetricScatteringIntensity(0.f);
		// (SIGNS review: drawn to 30 m, faded over the last 5 m: a sign's glow, not a street lamp)
		L->MaxDistanceFadeRange = LampFadeCm;
		L->SetMaxDrawDistance(LampDrawCm);
		L->SetVisibility(false);
		L->RegisterComponent();
		L->SetWorldLocation(AtUE);
		return L;
	}
	void AddLamp(FBaked& B, ULocalLightComponent* L, float Lumens, int32 Group)
	{
		if (!L) return;
		FBaked::FLamp& Lp = B.Lamps.AddDefaulted_GetRef();
		Lp.Light = L; Lp.Lumens = Lumens; Lp.Group = Group;
	}
	void LampsOff(FBaked& B)
	{
		for (FBaked::FLamp& L : B.Lamps) { if (ULocalLightComponent* C = L.Light.Get()) C->SetVisibility(false); L.Applied = -1.f; }
		for (FBaked::FGlow& G : B.Glows) G.Applied = -1.f;
		B.TilesKey = -1; B.ClockShown = B.SashApplied = -1.0;
	}

	void BuildSigns(EObject O, FBaked& B, AActor* Owner, UStaticMeshComponent* Station)
	{
		// the riders on the front door's leaf (the stickers, the guard): children of gasDoor at the hinge as the closed door stands, the
		// station's transform, as the Doors leaf (AS47Props::UseDoor swings them with it, the modelled leaf or the old one)
		UStaticMeshComponent* Door = AS47Props::PlacedMesh(FrontDoorId);
		int32 NRiders = 0, NLamps = 0, NGlows = 0;
		for (FPart& P : B.Parts)
		{
			UStaticMeshComponent* C = P.C.Get();
			if (!C || P.Role != FPlace::ERole::DoorRider) continue;
			if (!Door) continue;
			const FTransform Rel = P.World.GetRelativeTransform(Station->GetComponentTransform());
			C->AttachToComponent(Door, FAttachmentTransformRules::KeepRelativeTransform);
			C->SetRelativeTransform(Rel);
			++NRiders;
		}
		if (O == EObject::NeonSigns)
		{
			// each sign's colours and lit plastic as instances, and a faint light of each colour 7 cm in front of its face (the clock's 30 cm
			// in front of the dial's centre, 20 cm under its pivot: nearer, the dial would burn out)
			for (FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C || P.Role != FPlace::ERole::NeonSign) continue;
				if (B.SignWindow.Num() <= P.Index) B.SignWindow.SetNumZeroed(P.Index + 1);
				B.SignWindow[P.Index] = P.bWindow;
				const UStaticMesh* SignMesh = C->GetStaticMesh();
				const FBox Bx = SignMesh ? SignMesh->GetBoundingBox() : FBox(FVector(-1.0), FVector(1.0));
				const bool bClock = SignMesh && SignMesh->GetName().EndsWith(TEXT("NeonClock"));
				const FVector Local = bClock ? FVector(Bx.Max.X + 30.0, 0.0, -20.0) : FVector(Bx.Max.X + 7.0, Bx.GetCenter().Y, Bx.GetCenter().Z);
				const FVector AtUE = C->GetComponentTransform().TransformPosition(Local);
				// (SIGNS review: one light per sign, not per colour, tinted to its dominant colour: the slot with the most triangles, its
				// group's level, so the light stutters with that tube)
				const TArray<FName> Names = C->GetMaterialSlotNames();
				const FStaticMeshRenderData* Rd = SignMesh ? SignMesh->GetRenderData() : nullptr;
				int32 Dominant = INDEX_NONE, DominantTris = -1;
				for (int32 I = 0; I < Names.Num(); ++I)
				{
					const int32 Colour = NeonColourOf(SlotBase(Names[I]));
					if (Colour == INDEX_NONE || !AddGlow(B, C, I, SignGroup(P.Index, Colour))) continue;
					++NGlows;
					int32 Tris = 0;
					if (Rd && Rd->LODResources.Num() > 0)
						for (const FStaticMeshSection& Sec : Rd->LODResources[0].Sections) if (Sec.MaterialIndex == I) Tris += int32(Sec.NumTriangles);
					// (the lit plastic only when the sign has no tube: the clock's dial, the beer sign)
					const int32 Rank = Colour == LitPlastic ? Tris : Tris + (1 << 24);
					if (Rank > DominantTris) { DominantTris = Rank; Dominant = Colour; }
				}
				if (Dominant != INDEX_NONE)
				{
					AddLamp(B, NewLamp<UPointLightComponent>(Owner, TEXT("S47LiftNeonLight"), AtUE, NeonLightColours[Dominant], NeonReachCm), Dominant == LitPlastic ? PlasticLumens : NeonLumens, SignGroup(P.Index, Dominant));
					++NLamps;
				}
			}
		}
		if (O == EObject::StationSigns)
		{
			// the pole sign's faces and bulbs and the goosenecks' bulbs as instances; one instance for all the price tiles and one for all the
			// letter tiles (held by the tiles' own slot: a tile's mesh changes with the day, its slot's material stays)
			UMaterialInstanceDynamic* TileMid[2] = { nullptr, nullptr };
			for (FPart& P : B.Parts)
			{
				UStaticMeshComponent* C = P.C.Get();
				if (!C) continue;
				if (P.Role == FPlace::ERole::PoleSign || P.Role == FPlace::ERole::GooseLamp)
				{
					const TArray<FName> Names = C->GetMaterialSlotNames();
					for (int32 I = 0; I < Names.Num(); ++I)
					{
						const int32 G = PoleGroupOf(SlotBase(Names[I]));
						if (G != INDEX_NONE && AddGlow(B, C, I, G)) ++NGlows;
					}
				}
				else if (P.Role == FPlace::ERole::DigitTile || P.Role == FPlace::ERole::LetterTile)
				{
					const int32 K = P.Role == FPlace::ERole::DigitTile ? 0 : 1;
					C->SetCastShadow(false);
					if (TileMid[K]) { C->SetMaterial(0, TileMid[K]); continue; }
					const int32 Before = B.Glows.Num();
					if (AddGlow(B, C, 0, K == 0 ? GroupPrice : GroupReader)) { TileMid[K] = B.Glows[Before].Mid.Get(); ++NGlows; }
				}
				else if (P.bSeat)
				{
					// on the ground found under it (the forecourt's own collision, WorldStatic), within half a metre of the plan's height
					FHitResult Hit;
					FCollisionQueryParams Q(TEXT("S47SignSeat"), true);
					for (const FPart& Other : B.Parts) if (const UStaticMeshComponent* OC = Other.C.Get()) Q.AddIgnoredComponent(OC);
					const FVector At = C->GetComponentLocation();
					UWorld* World = C->GetWorld();
					// (SIGNS review: an object query on WorldStatic only, so a car, a customer or the player under it is not taken for ground)
					const FCollisionObjectQueryParams Ground(ECC_WorldStatic);
					const bool bHit = World && World->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 100.0), At - FVector(0, 0, 100.0), Ground, Q) && FMath::Abs(Hit.ImpactPoint.Z - At.Z) < 50.0;
					if (bHit) { C->SetWorldLocation(FVector(At.X, At.Y, Hit.ImpactPoint.Z)); P.World.SetLocation(C->GetComponentLocation()); }
					UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: StationSigns: %s %s"), *GetNameSafe(C->GetStaticMesh()),
						bHit ? *FString::Printf(TEXT("set on the ground %.1f cm from the plan's height"), (Hit.ImpactPoint.Z - At.Z)) : TEXT("on the plan's height (no ground found within 0.5 m)"));
				}
			}
			for (const TSharedPtr<FJsonObject>& Spot : Objs(Obj(Obj(Config(EObject::StationSigns), TEXT("emission")), TEXT("lights_for_the_game")), TEXT("gooseneck_spots")))
			{
				FVector At, Dir;
				if (!Vec(Spot, TEXT("at_three_world_m"), At) || !Vec(Spot, TEXT("direction_three_world"), Dir) || Dir.IsNearlyZero()) continue;
				USpotLightComponent* L = NewLamp<USpotLightComponent>(Owner, TEXT("S47LiftGooseLight"), S47Three::ToUE(At), FLinearColor(1.f, .74f, .48f), GooseReachCm);
				L->SetInnerConeAngle(GooseInnerDeg);
				L->SetOuterConeAngle(GooseOuterDeg);
				L->SetWorldRotation(S47Three::DirToUE(Dir.GetSafeNormal()).Rotation());
				AddLamp(B, L, GooseLumens, GroupGoose);
				++NLamps;
			}
			// the new walk blocks (the tyre A-frame's; the pole's foot is today's block, the air post stands in the island's)
			for (const TSharedPtr<FJsonObject>& Wb : Objs(Obj(Config(EObject::StationSigns), TEXT("collision")), TEXT("walk_blocks")))
			{
				double X[2], Z[2];
				const TSharedPtr<FJsonObject> Tw = Obj(Wb, TEXT("three_world"));
				if (!Str(Wb, TEXT("status")).StartsWith(TEXT("new")) || !Nums(Tw, TEXT("x"), 2, X) || !Nums(Tw, TEXT("z"), 2, Z)) continue;
				B.Rects.Add(LiftRect(FBox2D(FVector2D(FMath::Min(X[0], X[1]), FMath::Min(Z[0], Z[1])), FVector2D(FMath::Max(X[0], X[1]), FMath::Max(Z[0], Z[1]))),
					FString::Printf(TEXT("lift:stationsigns:%d"), B.Rects.Num())));
			}
		}
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s: %d lit slots driven, %d lights (no shadows), %d parts riding the front door%s, %d walk blocks"),
			RowOf(O).Name, NGlows, NLamps, NRiders, Door ? TEXT("") : TEXT(" (gasDoor not placed: they stand at the shut door's place)"), B.Rects.Num());
	}

	// Each lit group's level written only when it changed (instances and lights), the lights dark while the station is not drawn
	void ApplyLit(FBaked& B, bool bVis, TFunctionRef<float(int32)> Level)
	{
		const bool bLamps = LampsAllowed(); // (the glows stay on the Low tier: only the lights go)
		const bool bAAA = IsCalicheAAA();
		for (FBaked::FGlow& G : B.Glows)
		{
			UMaterialInstanceDynamic* D = G.Mid.Get();
			if (!D) continue;
			const float F = Level(G.Group);
			if (FMath::Abs(G.Applied - F) < 1e-3f) continue;
			G.Applied = F;
			D->SetVectorParameterValue(TEXT("EmissiveFactor"), G.Base * F);
		}
		for (FBaked::FLamp& L : B.Lamps)
		{
			ULocalLightComponent* C = L.Light.Get();
			if (!C) continue;
			const float GooseTrim = (L.Group == GroupGoose && bAAA) ? 0.18f : 1.0f;
			const float F = bVis && bLamps ? Level(L.Group) * GooseTrim : 0.f;
			if (L.Group == GroupGoose)
			{
				const float WantSpec = bAAA ? 0.25f : 1.0f;
				if (!FMath::IsNearlyEqual(C->SpecularScale, WantSpec, 1e-3f)) C->SetSpecularScale(WantSpec);
			}
			if (FMath::Abs(L.Applied - F) < 1e-3f) continue;
			L.Applied = F;
			const bool bOn = F > .01f;
			if (C->GetVisibleFlag() != bOn) C->SetVisibility(bOn);
			C->SetIntensity(L.Lumens * F);
		}
	}

	// The tired tubes: one or two neon colours on their signs, chosen per day or night (seeded), each stutters now and then: every
	// 25 to 70 s a burst of 0.6 to 1.8 s, dimming and back at its own random times; nothing is written between those times
	void StepFlicker(FState& S, const FBaked& B, double Time)
	{
		const int32 Key = S.SignDay * 2 + (S.bSignShift ? 1 : 0);
		TArray<int32> Tubes;
		if (S.FlickerDay != Key || S.FlickerGroups.IsEmpty())
		{
			for (const FBaked::FGlow& G : B.Glows) if (G.Group < GroupFace && G.Group % 8 != LitPlastic) Tubes.AddUnique(G.Group);
			if (S.FlickerDay == Key && Tubes.IsEmpty()) return;
			Tubes.Sort();
			S.FlickerDay = Key;
			S.FlickerRand.Initialize(int32(HashCombine(GetTypeHash(S.SignDay), S.bSignShift ? 0x6e656f6eu : 0x74756265u) & 0x7fffffffu));
			S.FlickerGroups.Reset();
			const int32 N = Tubes.IsEmpty() ? 0 : (S.FlickerRand.FRand() < .5f ? 1 : 2);
			for (int32 K = 0; K < N && !Tubes.IsEmpty(); ++K)
			{
				const int32 Pick = S.FlickerRand.RandHelper(Tubes.Num());
				S.FlickerGroups.Add(Tubes[Pick]);
				Tubes.RemoveAt(Pick);
			}
			S.FlickerNext = Time + S.FlickerRand.FRandRange(8.f, 30.f);
			S.FlickerEnd = -1.0;
			S.bFlickerDim = false;
		}
		// (a new world starts its clock again: the next burst not two minutes off)
		if (S.FlickerEnd < 0.0 && S.FlickerNext - Time > 120.0) S.FlickerNext = Time + 10.0;
		if (S.FlickerEnd < 0.0)
		{
			if (Time < S.FlickerNext) return;
			S.FlickerEnd = Time + S.FlickerRand.FRandRange(.6f, 1.8f);
			S.FlickerToggle = Time;
		}
		if (Time >= S.FlickerEnd || S.FlickerEnd - Time > 10.0)
		{
			S.FlickerEnd = -1.0;
			S.bFlickerDim = false;
			S.FlickerNext = Time + S.FlickerRand.FRandRange(25.f, 70.f);
			return;
		}
		if (Time >= S.FlickerToggle)
		{
			S.bFlickerDim = !S.bFlickerDim;
			S.FlickerToggle = Time + S.FlickerRand.FRandRange(.05f, .22f);
		}
	}

	// The tiles for the day's prices and board (only when the day changes or the lift shows again): each place's character's tile mesh, a
	// letter place with no character hidden; a price grid that breaks the 47 rule shows the defaults instead (said)
	void SetTiles(FBaked& B, EObject O)
	{
		const FState& S = State();
		int32 Cents[3];
		FString PriceRows[3], Board[3];
		S47CalicheLift::PoleSignPrices(S.SignDay, S.bSignShift, Cents);
		S47CalicheLift::PriceTiles(Cents, PriceRows);
		S47CalicheLift::ReaderBoard(S.SignDay, S.bSignShift, Board);
		FString Centred[3];
		for (int32 R = 0; R < 3; ++R) Centred[R] = S47CalicheLift::Centred(Board[R]);
		if (!S47CalicheLift::DigitsOk({ PriceRows[0], PriceRows[1], PriceRows[2] }))
		{
			UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: StationSigns: the prices %s/%s/%s break the 47 rule: the defaults shown"), *PriceRows[0], *PriceRows[1], *PriceRows[2]);
			const int32 Def[3] = { 89, 94, 92 };
			S47CalicheLift::PriceTiles(Def, PriceRows);
		}
		if (!S47CalicheLift::DigitsOk({ Centred[0], Centred[1], Centred[2] }))
		{
			UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: StationSigns: the board breaks the 47 rule: the first board shown"));
			S47CalicheLift::ReaderBoard(1, false, Board);
			for (int32 R = 0; R < 3; ++R) Centred[R] = S47CalicheLift::Centred(Board[R]);
		}
		int32 NSet = 0;
		for (FPart& P : B.Parts)
		{
			UStaticMeshComponent* C = P.C.Get();
			const bool bDigit = P.Role == FPlace::ERole::DigitTile;
			if (!C || !(bDigit || P.Role == FPlace::ERole::LetterTile)) continue;
			const int32 Row = FMath::Clamp(P.Index / 100, 0, 2), Col = P.Index % 100;
			const FString& Line = bDigit ? PriceRows[Row] : Centred[Row];
			FString Suffix = TileSuffix(Line.IsValidIndex(Col) ? Line[Col] : TEXT(' '), bDigit);
			if (Suffix.IsEmpty()) Suffix = TEXT("Blank");
			UStaticMesh* Want = LoadMesh(MeshPath(O, TileMesh(bDigit, Suffix)));
			if (!Want) { Suffix = TEXT("Blank"); Want = LoadMesh(MeshPath(O, TileMesh(bDigit, Suffix))); }
			if (Want && C->GetStaticMesh() != Want) { C->SetStaticMesh(Want); ++NSet; }
			P.bBlank = !bDigit && Suffix == TEXT("Blank");
		}
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: StationSigns: %s %d: prices %s / %s / %s (each and 9/10), board \"%s\" / \"%s\" / \"%s\" (%d tiles changed)"),
			S.bSignShift ? TEXT("night") : TEXT("day"), S.SignDay, *PriceRows[0], *PriceRows[1], *PriceRows[2], *Board[0], *Board[1], *Board[2], NSet);
	}

	// Each frame while the set shows (cheap: comparisons; the lights and instances written only on a change)
	void SyncSigns(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		FState& S = State();
		const UWorld* World = Station->GetWorld();
		const double Time = World ? World->GetTimeSeconds() : FPlatformTime::Seconds();
		const bool bVis = Station->IsVisible();
		// the riders follow the door's own visibility (the web's areas), as the Doors leaf, and show only on the modelled leaf they were
		// placed for (SIGNS review: with .Doors 0 the old leaf stands there, and the guard and stickers would float on it)
		{
			const UStaticMeshComponent* Door = AS47Props::PlacedMesh(FrontDoorId);
			const bool bRide = Door && Door->GetVisibleFlag() && S47CalicheLift::Shows(EObject::Doors);
			for (const FPart& P : B.Parts)
				if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::DoorRider && C->GetVisibleFlag() != bRide) C->SetVisibility(bRide);
		}
		if (O == EObject::NeonSigns)
		{
			// the shop's power as the soda machine's panel: the inside tubes' own visibility and level (a cut, the web's areas)
			const UStaticMeshComponent* Tubes = AS47Props::PlacedMesh(TubesId);
			const float Level = AS47Props::LitLevel(TubesId);
			const float K = !Tubes || (Tubes->GetVisibleFlag() && !Tubes->bHiddenInGame) ? (Level < 0.f ? 1.f : Level) : 0.f;
			const bool bStore = S47CalicheLift::Shows(EObject::StoreFront);
			for (const FPart& P : B.Parts)
				if (UStaticMeshComponent* C = P.C.Get(); C && P.bWindow && C->bHiddenInGame == bStore) C->SetHiddenInGame(!bStore);
			StepFlicker(S, B, Time);
			const TArray<int32>& Tired = S.FlickerGroups;
			const bool bDim = S.bFlickerDim;
			ApplyLit(B, bVis, [&B, K, bStore, &Tired, bDim](int32 Group)
			{
				const int32 Sign = Group / 8;
				if (B.SignWindow.IsValidIndex(Sign) && B.SignWindow[Sign] && !bStore) return 0.f;
				return K * (bDim && Tired.Contains(Group) ? TubeDim : 1.f);
			});
			// the clock's hands on the game's own time (the staff room clock's: the shift's clock, Freeform's world clock, else ten at night)
			if (US47Main* Main = S.Main.Get())
			{
				const double Hours = S47MidnightStaffRoom::GameClockHours(Main);
				if (FMath::Abs(Hours - B.ClockShown) > 1.0 / 120.0)
				{
					double HourDeg = 0.0, MinuteDeg = 0.0;
					S47MidnightStaffRoom::ClockHandAngles(Hours, HourDeg, MinuteDeg);
					for (const FPart& P : B.Parts)
						if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::NeonHand)
							C->SetWorldRotation((FTransform(S47CalicheLift::NeonHandQuat(P.Index == 0 ? HourDeg : MinuteDeg)) * P.World).GetRotation());
					B.ClockShown = Hours;
				}
			}
			return;
		}
		if (O == EObject::StoreFront)
		{
			const double Raise = FMath::Clamp(S.SashRaise, 0.0, SashTravel);
			if (FMath::Abs(Raise - B.SashApplied) > 1e-4)
			{
				for (const FPart& P : B.Parts)
					if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::PaySash) C->SetWorldLocation(P.World.GetLocation() + FVector(0, 0, Raise * 100.0));
				B.SashApplied = Raise;
			}
			return;
		}
		// StationSigns: the canopy's flood level (as the canopy's sign boxes: dark by day, never cut by a mode); the arrow's chase
		const float Level = AS47Props::LitLevel(CanopyTubesId);
		const float K = Level < 0.f ? 1.f : Level;
		const bool bA = (int64(FMath::FloorToDouble(Time * ChaseHz)) & 1) == 0;
		const int64 Key = int64(S.SignDay) * 2 + (S.bSignShift ? 1 : 0);
		if (B.TilesKey != Key) { SetTiles(B, O); B.TilesKey = Key; }
		for (const FPart& P : B.Parts)
			if (UStaticMeshComponent* C = P.C.Get(); C && P.Role == FPlace::ERole::LetterTile && C->bHiddenInGame != P.bBlank) C->SetHiddenInGame(P.bBlank);
		ApplyLit(B, bVis, [K, bA](int32 Group)
		{
			if (Group == GroupBulbA) return K * (bA ? 1.f : BulbDim);
			if (Group == GroupBulbB) return K * (bA ? BulbDim : 1.f);
			return K;
		});
	}
}
namespace SCL = S47CalicheLiftLocal;

const TCHAR* S47CalicheLift::Name(EObject O) { return SCL::RowOf(O).Name; }
const TCHAR* S47CalicheLift::ConfigName(EObject O) { return SCL::RowOf(O).Config; }
const TCHAR* S47CalicheLift::Folder(EObject O) { return SCL::RowOf(O).Folder; }
bool S47CalicheLift::IsBaked(EObject O) { return O != EObject::Count && SCL::RowOf(O).bBaked; }
bool S47CalicheLift::IsWave2(EObject O) { return O != EObject::Count && SCL::RowOf(O).bWave2; }
bool S47CalicheLift::OptionalOld(EObject O) { return O != EObject::Count && SCL::RowOf(O).bOptionalOld; }
bool S47CalicheLift::IsNew(EObject O) { return O != EObject::Count && SCL::RowOf(O).bNew; }

// ---- MODELS5 ----
TConstArrayView<const TCHAR*> S47CalicheLift::CarLiftCars()
{
	// MODELS5 review: a car no local owns or drives in (S47MidnightTraffic's models: the eight's, the plain Fairheaven, the convertible,
	// the motorhome, the heavy truck; a copy's "wrong car" from the same set): the county motor pool's sedan, in for service. Night
	// Shift's customers can never be the car on the lift. (Measured at runtime; a car over 5.6 x 2.05 m or with its length across is
	// turned or left off, said)
	static const TCHAR* const Cars[] = {
		TEXT("/Game/Free/ServiceFleet/SM_SaroPark_Sedan"),
	};
	return MakeArrayView(Cars);
}
S47CalicheLift::FCarLiftPlan S47CalicheLift::CarLiftPlan(int32 NightOrDay, bool bNightShift)
{
	// about one night or day in three a car stands raised (never Night Shift's first night: the owner wants night 1 clean); the same key
	// the same plan (NightOrDay: Night Shift's night number, which the co-op guest takes from the host; the other modes' Freeform day)
	FCarLiftPlan P;
	const uint32 H = HashCombine(GetTypeHash(NightOrDay), bNightShift ? 0x5ca1ab1eu : 0x0ddba11u);
	if (NightOrDay <= 0 || (bNightShift && NightOrDay <= 1) || H % 3u != 0u) return P;
	P.Raise = SCL::RaiseMax;
	P.Car = int32((H / 3u) % uint32(CarLiftCars().Num()));
	P.bTurned = ((H / 7u) & 1u) != 0u;
	return P;
}
void S47CalicheLift::SetHostNight(int32 Night) { SCL::State().HostNight = FMath::Max(0, Night); }
bool S47CalicheLift::CarLiftFigureBlock(FBox2D& Out)
{
	// the raised car's footprint (three X and Z) for the figures' paths only (Night Shift's Blocks): a tall figure does not walk under
	// the car's belly; the clerk walks under it (no web rectangle)
	const SCL::FState& S = SCL::State();
	const UStaticMeshComponent* Car = S.Car.Get();
	if (!Car || Car->bHiddenInGame || !Car->IsVisible() || S.CarApplied.Raise <= 0.0) return false;
	Out = SCL::FootOf(Car);
	return true;
}
void S47CalicheLift::SetCarLift(const FCarLiftPlan& Plan) { SCL::State().CarPlan = Plan; }
double S47CalicheLift::CarLiftReach(double Along, double Across) { return FMath::Sqrt(FMath::Square(Along - .19) + FMath::Square(1.725 - Across)); }
void S47CalicheLift::SetMopWater(float Dirt) { SCL::State().MopDirt = FMath::IsFinite(Dirt) ? FMath::Clamp(Dirt, 0.f, 1.f) : 0.f; }
int32 S47CalicheLift::IceDoorAtView(const FVector& EyeUE, const FVector& ForwardUE)
{
	if (!Shows(EObject::IceBox)) return INDEX_NONE;
	int32 Best = INDEX_NONE;
	double BestDot = .90;
	for (const SCL::FPart& P : SCL::State().Baked[int32(EObject::IceBox)].Parts)
	{
		const UStaticMeshComponent* C = P.C.Get();
		if (!C || P.Role != SCL::FPlace::ERole::IceDoor || !C->IsVisible()) continue;
		// the handle where the door stands now (open or shut), within 2 m and looked at (its place read once at the build)
		const FVector Handle = C->GetComponentTransform().TransformPosition(P.Handle);
		const FVector To = Handle - EyeUE;
		const double Dist = To.Size();
		const double Dot = Dist > 1.0 ? FVector::DotProduct(To / Dist, ForwardUE.GetSafeNormal()) : 1.0;
		if (Dist > 200.0 || Dot <= BestDot) continue;
		// MODELS5 review: and seen: nothing drawn between the eye and the handle (a wall, the pump island, a car: no prompt through it)
		if (US47Main* M = SCL::State().Main.Get())
		{
			FHitResult Hit;
			if (FS47MidnightStation::VisibleSurface(M, EyeUE, Handle, Hit) && Hit.Distance < Dist - 6.0 && !SCL::IsIcePart(Hit.GetComponent())) continue;
		}
		BestDot = Dot; Best = FMath::Clamp(P.Index, 0, 1);
	}
	return Best;
}
FString S47CalicheLift::IceDoorPrompt(int32 Door)
{
	if (Door < 0 || Door > 1) return {};
	return SCL::State().IceWant[Door] > 1.f ? TEXT("Close the ice box") : TEXT("Open the ice box");
}
bool S47CalicheLift::UseIceDoor(int32 Door)
{
	if (Door < 0 || Door > 1 || !Shows(EObject::IceBox)) return false;
	float& Want = SCL::State().IceWant[Door];
	Want = Want > 1.f ? 0.f : SCL::IceFull;
	UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: IceBox: the %s door %s"), Door == 0 ? TEXT("left") : TEXT("right"), Want > 1.f ? TEXT("opened") : TEXT("shut"));
	return true;
}

double S47CalicheLift::StrengthOf(float MasterValue, float SwitchValue) { return SCL::Unit(MasterValue) * SCL::Unit(SwitchValue); }
bool S47CalicheLift::OnAt(double Strength) { return FMath::IsFinite(Strength) && Strength >= .5; }
bool S47CalicheLift::Wanted(EObject O)
{
	if (O == EObject::Count) return false;
	const IConsoleVariable* V = SCL::Master();
	return OnAt(StrengthOf(V ? V->GetFloat() : 1.f, SCL::SwitchOf(O).GetValueOnGameThread()));
}

FString S47CalicheLift::LiftNameOf(const FString& StationMesh) { return StationMesh + TEXT("_Lift"); }
bool S47CalicheLift::IsStationNamed(const FString& MeshName, const FString& Base) { return MeshName == Base || MeshName == LiftNameOf(Base); }

// INT-D321 (the one-station merge): the gate Step draws by (S47OneStation::LookDrawn: every mode with s47.look.OneStation.Gate, else
// Freeform or the Night Shift as before), so the stripped station opens exactly where its modelled parts are drawn
bool S47CalicheLift::LookDrawn(US47Main* M) { return S47OneStation::LookDrawn(M); }

FString S47CalicheLift::StationMeshFor(const FString& StationMesh, US47Main* M)
{
	// MODELS5 review: a mode where Step draws nothing opens on the full station (the stripped one there would be holes only)
	if (!LookDrawn(M)) return StationMesh;
	bool bAny = false;
	for (int32 I = 0; I < SCL::NumObjects; ++I) if (IsBaked(EObject(I)) && Wanted(EObject(I))) bAny = true;
	if (!bAny) return StationMesh;
	const FString Lift = LiftNameOf(StationMesh);
	// MODELS5 review: the stripped station (re-stripped with wave 5) lacks the faces of every baked object, wave 1, 2 and 5 alike, so it
	// opens only with every old part imported: then any switch can go to 0 (or an object without its plan fall back) without a hole
	// (SIGNS review: but the OptionalOld ones, StoreFront and StationSigns, which Step checks by tracing the stripped mesh)
	TArray<FString> Missing;
	StripMissing(StationMesh, Missing);
	if (!Missing.IsEmpty())
	{
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: the baked objects not active: %s not imported (the strip pass, prepare_backyard.py --lift); the night opens on %s"), *FString::Join(Missing, TEXT(", ")), *StationMesh);
		return StationMesh;
	}
	UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: the night opens on the stripped station %s"), *Lift);
	return Lift;
}

void S47CalicheLift::StripMissing(const FString& StationMesh, TFunctionRef<bool(const FString&)> Has, TArray<FString>& Missing)
{
	const FString LiftPath = FString::Printf(TEXT("%s/%s"), SCL::StationRoot, *LiftNameOf(StationMesh));
	if (!Has(LiftPath)) Missing.Add(LiftPath);
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		if (IsBaked(EObject(I)) && !OptionalOld(EObject(I)) && !Has(SCL::OldPartPath(EObject(I)))) Missing.Add(SCL::OldPartPath(EObject(I)));
	if (!StationMesh.Contains(TEXT("_NoRegularPump")))
	{
		const FString Regular = FString::Printf(TEXT("%s/Old/SM_CalicheOld_PumpRegular"), SCL::LiftRoot);
		if (!Has(Regular)) Missing.Add(Regular);
	}
}

void S47CalicheLift::StripMissing(const FString& StationMesh, TArray<FString>& Missing)
{
	StripMissing(StationMesh, [](const FString& Path) { return SCL::LoadMesh(Path) != nullptr; }, Missing);
}

bool S47CalicheLift::WaitsForOld(EObject O, bool bOldPart, int32 Trace)
{
	if (!IsWave2(O)) return false;
	// an OptionalOld object: built only where the trace found the stripped mesh clear (not traced: waits, the station's faces stay)
	if (OptionalOld(O)) return Trace != 0;
	return !bOldPart;
}

bool S47CalicheLift::Unstripped(EObject O) { return OptionalOld(O) && SCL::State().Baked[int32(O)].StripTrace == 1; }

UStaticMesh* S47CalicheLift::Mesh(EObject O, const TCHAR* MeshName)
{
	if (O == EObject::Count || !MeshName) return nullptr;
	UStaticMesh* Found = SCL::LoadMesh(SCL::MeshPath(O, MeshName));
	if (!Found && Wanted(O) && SCL::State().CodeSaid[int32(O)].IsEmpty())
		SCL::Say(O, SCL::State().CodeSaid[int32(O)], FString::Printf(TEXT("%s not imported (%s); the cubes stay"), MeshName, *SCL::MeshPath(O, MeshName)));
	return Found;
}

UStaticMeshComponent* S47CalicheLift::MakePart(AActor* Owner, EObject O, const TCHAR* MeshName, const FTransform& World)
{
	UStaticMesh* Found = Owner ? Mesh(O, MeshName) : nullptr;
	return Found ? SCL::NewComponent(Owner, TEXT("S47LiftPart"), Found, World) : nullptr;
}

FName S47CalicheLift::HiddenOldTag() { static const FName Tag(TEXT("S47LiftHiddenOld")); return Tag; }
void S47CalicheLift::RegisterOld(EObject O, USceneComponent* C)
{
	if (!C || O == EObject::Count) return;
	SCL::State().Code[int32(O)].Swaps.Add({ C, false, 0.0, C->GetComponentTransform() });
	SCL::ApplyCode(O, true);
}
void S47CalicheLift::RegisterNew(EObject O, USceneComponent* C, double CounterRestY)
{
	if (!C || O == EObject::Count) return;
	SCL::State().Code[int32(O)].Swaps.Add({ C, true, O == EObject::Checkout ? CounterRestY : 0.0, C->GetComponentTransform() });
	SCL::ApplyCode(O, true);
}
void S47CalicheLift::RegisterPose(EObject O, USceneComponent* C, const FTransform& OldPose, const FTransform& NewPose, double CounterRestY)
{
	if (!C || O == EObject::Count) return;
	SCL::FCode& Code = SCL::State().Code[int32(O)];
	SCL::FPose& P = Code.Poses.AddDefaulted_GetRef();
	P.C = C; P.Old = OldPose; P.New = NewPose; P.RestY = O == EObject::Checkout ? CounterRestY : 0.0;
	// placed now as the lift's state says (the game has just put it at its old pose)
	const bool bOn = Shows(O);
	P.LastPut = SCL::PoseNow(P, bOn, O == EObject::Checkout && bOn && Shows(EObject::Counter));
	C->SetWorldTransform(P.LastPut);
}
void S47CalicheLift::Repose(USceneComponent* C)
{
	if (!C) return;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		for (SCL::FPose& P : SCL::State().Code[I].Poses)
			if (P.C.Get() == C)
			{
				const EObject O = EObject(I);
				const bool bOn = Shows(O);
				P.LastPut = SCL::PoseNow(P, bOn, O == EObject::Checkout && bOn && Shows(EObject::Counter));
				C->SetWorldTransform(P.LastPut);
				return;
			}
}
bool S47CalicheLift::Shows(EObject O)
{
	if (O == EObject::Count) return false;
	if (IsBaked(O) || IsNew(O))
	{
		const SCL::FBaked& B = SCL::State().Baked[int32(O)];
		return B.Shown == 1;
	}
	return Wanted(O) && SCL::HasLift(SCL::State().Code[int32(O)]);
}
bool S47CalicheLift::Imported(EObject O)
{
	if (!IsBaked(O) && !IsNew(O)) return false;
	SCL::FBaked& B = SCL::State().Baked[int32(O)];
	if (!B.bRead)
	{
		B.bRead = true;
		B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError);
	}
	if (!B.bReadOk) return false;
	for (const SCL::FPlace& P : B.Places) if (!SCL::LoadMesh(SCL::MeshPath(O, P.Mesh))) return false;
	return !IsWave2(O) || OptionalOld(O) || SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr;
}

// ---- SIGNS-20261208 (wave 6) ----
void S47CalicheLift::PoleSignPrices(int32 DayOrNight, bool bNightShift, int32 (&Cents)[3])
{
	// REGULAR, UNLEADED, DIESEL in cents (and 9/10 painted after), spring 1986: the oil slump brought the pump price down all spring (the
	// pumps' own line: "It has come down all spring"), a step a week in the other modes, every five nights in Night Shift's month. The
	// first is the pump island's 89.9 / 94.9 / 92.9. No row reads 4 then 7, no column 4 over 7 (the self-test holds every step to it).
	static const int32 PriceSteps[][3] = { { 89, 94, 92 }, { 88, 93, 91 }, { 86, 91, 89 }, { 85, 90, 88 }, { 83, 89, 87 }, { 82, 88, 86 } };
	const int32 NumSteps = UE_ARRAY_COUNT(PriceSteps);
	const int32 I = FMath::Clamp((FMath::Max(DayOrNight, 1) - 1) / (bNightShift ? 5 : 7), 0, NumSteps - 1);
	for (int32 K = 0; K < 3; ++K) Cents[K] = PriceSteps[I][K];
}

void S47CalicheLift::PriceTiles(const int32 (&Cents)[3], FString (&Tiles)[3])
{
	// three tiles a grade: blank first under a dollar (no dollar digit in 1986), the cents after
	for (int32 K = 0; K < 3; ++K)
	{
		const int32 C = FMath::Clamp(Cents[K], 0, 999);
		Tiles[K] = C < 100 ? FString::Printf(TEXT(" %02d"), C) : FString::Printf(TEXT("%03d"), C);
	}
}

bool S47CalicheLift::DigitsOk(const TArray<FString>& Grid)
{
	for (int32 R = 0; R < Grid.Num(); ++R)
	{
		if (Grid[R].Contains(TEXT("47"))) return false;
		if (R + 1 >= Grid.Num()) continue;
		const int32 N = FMath::Min(Grid[R].Len(), Grid[R + 1].Len());
		for (int32 C = 0; C < N; ++C) if (Grid[R][C] == TEXT('4') && Grid[R + 1][C] == TEXT('7')) return false;
	}
	return true;
}

namespace S47CalicheLiftLocal
{
	// The letter board's lines, one board a day (a night in Night Shift), deadpan: 15 places a line, the atlas's characters only (A to Z,
	// 0 to 9, space . , ! ? & - ' / $ cent :). The first is the modeller's default.
	const TCHAR* const BoardLines[][3] = {
		{ TEXT("HOT COFFEE 35\u00A2"), TEXT("ICE  COLD  POP"), TEXT("CLEAN RESTROOMS") },
		{ TEXT("LAST GAS"), TEXT("FOR 61 MILES"), TEXT("THINK IT OVER") },
		{ TEXT("PRAY FOR RAIN"), TEXT("CHECK YOUR OIL"), TEXT("IN THAT ORDER") },
		{ TEXT("DRIVE SAFE"), TEXT("MIND THE DEER"), TEXT("AND THE REST") },
		{ TEXT("CHILI DOGS 89\u00A2"), TEXT("TODAY ONLY"), TEXT("AND TOMORROW") },
		{ TEXT("WE FIX FLATS"), TEXT("THAT IS ALL"), TEXT("WE FIX") },
		{ TEXT("COLD BEER"), TEXT("WARM WELCOME"), TEXT("LUKEWARM COFFEE") },
		{ TEXT("ICE $1 A BAG"), TEXT("BLOCK ICE $1.25"), TEXT("NO DRY ICE") },
		{ TEXT("OPEN TIL 10"), TEXT("LIGHTS STAY ON"), TEXT("ALL NIGHT") },
		{ TEXT("HELP WANTED"), TEXT("NIGHTS"), TEXT("ASK FOR THE MGR") },
		{ TEXT("FISHING LICENSE"), TEXT("SOLD HERE"), TEXT("NO FISH HERE") },
		{ TEXT("STAY ON ROADS"), TEXT("AFTER DARK"), TEXT("SHERIFF SAYS") },
	};
	constexpr int32 NumBoards = UE_ARRAY_COUNT(BoardLines);
	// the board as words in a sentence: each line's runs of blanks as one, the lines joined with a slash
	FString BoardWords(const FString (&Board)[3])
	{
		TArray<FString> Words;
		for (const FString& Line : Board)
		{
			TArray<FString> Parts;
			Line.ParseIntoArray(Parts, TEXT(" "), true);
			if (!Parts.IsEmpty()) Words.Add(FString::Join(Parts, TEXT(" ")));
		}
		return FString::Join(Words, TEXT(" / "));
	}
}

void S47CalicheLift::ReaderBoard(int32 DayOrNight, bool bNightShift, FString (&Lines)[3])
{
	const int32 D = FMath::Max(DayOrNight, 1);
	const int32 I = (bNightShift ? D + 5 : D - 1) % SCL::NumBoards;
	for (int32 K = 0; K < 3; ++K) Lines[K] = SCL::BoardLines[I][K];
}

FString S47CalicheLift::Centred(const FString& Line)
{
	const FString Cut = Line.Left(15);
	FString Out = FString::ChrN((15 - Cut.Len() + 1) / 2, TEXT(' ')) + Cut;
	while (Out.Len() < 15) Out.AppendChar(TEXT(' '));
	return Out;
}

FString S47CalicheLift::PoleSignUse()
{
	if (!Shows(EObject::StationSigns)) return TEXT("GAS. DIESEL. No brand, just the words.");
	const SCL::FState& S = SCL::State();
	int32 Cents[3];
	FString Board[3];
	PoleSignPrices(S.SignDay, S.bSignShift, Cents);
	ReaderBoard(S.SignDay, S.bSignShift, Board);
	return FString::Printf(TEXT("MESA, in a red ring. REGULAR %d.9, UNLEADED %d.9, DIESEL %d.9. Under the prices, in loose black letters: %s."), Cents[0], Cents[1], Cents[2], *SCL::BoardWords(Board));
}

FString S47CalicheLift::PoleSignLook()
{
	if (!Shows(EObject::StationSigns)) return TEXT("GAS. DIESEL. Two rows of glass tubes above the price board.");
	const SCL::FState& S = SCL::State();
	FString Board[3];
	ReaderBoard(S.SignDay, S.bSignShift, Board);
	return FString::Printf(TEXT("MESA in a red ring, the prices under it, and a board of loose letters: %s."), *SCL::BoardWords(Board));
}

FString S47CalicheLift::PumpsUse()
{
	int32 Cents[3] = { 89, 94, 92 };
	if (Shows(EObject::StationSigns)) PoleSignPrices(SCL::State().SignDay, SCL::State().bSignShift, Cents);
	return FString::Printf(TEXT("Regular, %d.9. It has come down all spring. The nozzles are padlocked for the night."), Cents[0]);
}

// (SIGNS review: on the world's game time, which stands still while a talk or the menu pauses the game, so the knock's time is not
// eaten by the conversation it opens)
void S47CalicheLift::OpenPaySash(double Seconds)
{
	const UStaticMeshComponent* Station = AS47Props::PlacedMesh(SCL::StationId);
	const UWorld* World = Station ? Station->GetWorld() : nullptr;
	if (!World) return;
	SCL::State().SashUntil = World->GetTimeSeconds() + (FMath::IsFinite(Seconds) ? FMath::Max(0.0, Seconds) : 0.0);
}
double S47CalicheLift::PaySashRaise() { return SCL::State().SashRaise; }

void S47CalicheLift::StoreGlassParts(TArray<UStaticMeshComponent*>& Out)
{
	const SCL::FBaked& B = SCL::State().Baked[int32(EObject::StoreFront)];
	for (const SCL::FPart& P : B.Parts)
		if (UStaticMeshComponent* C = P.C.Get(); C && C->GetMaterialIndex(TEXT("M_StoreGlass")) != INDEX_NONE) Out.Add(C);
	// SIGNS review (L-12 at .StoreFront 0): the strip moved the shop window's own pane (M_GlassNight, both sides, the station's only
	// such quad) into SM_CalicheOld_StoreFront. Where the stripped station still has that slot, the old part takes the station's
	// material every frame (SyncBaked), L-12's instance with it, and is left alone here (two owners would fight); where the slot went
	// with the pane, the old part keeps the imported M_GlassNight and L-12 mirrors it as its own pane
	for (const SCL::FOld& Old : B.Olds)
	{
		UStaticMeshComponent* C = Old.C.Get();
		if (!C) continue;
		const TArray<FName> Names = C->GetMaterialSlotNames();
		bool bOwn = false;
		for (int32 I = 0; I < Names.Num(); ++I)
			if (Names[I].ToString().Contains(TEXT("GlassNight")) && (!Old.ToStation.IsValidIndex(I) || Old.ToStation[I] == INDEX_NONE)) bOwn = true;
		if (bOwn) Out.Add(C);
	}
}

bool S47CalicheLift::NeonSignShows(bool bNeon, bool bWindow, bool bStoreFront) { return bNeon && (!bWindow || bStoreFront); }
bool S47CalicheLift::OldPoleShows(bool bStationSigns) { return !bStationSigns; }
// (the tip from +Z toward -Y: about +X by +v (0,0,1) goes to (0, -sin v, cos v); the sign's local Y is the viewer's left)
FQuat S47CalicheLift::NeonHandQuat(double ClockwiseDeg) { return FQuat(FVector::XAxisVector, FMath::DegreesToRadians(ClockwiseDeg)); }

void S47CalicheLift::CheckSigns(TArray<FString>& Parts, TArray<FString>& Missing)
{
	const SCL::FState& S = SCL::State();
	if (Shows(EObject::NeonSigns))
	{
		const SCL::FBaked& B = S.Baked[int32(EObject::NeonSigns)];
		int32 NShown = 0, NWindow = 0, NWindowShown = 0, NLit = 0;
		for (const SCL::FPart& P : B.Parts)
		{
			const UStaticMeshComponent* C = P.C.Get();
			if (!C || P.Role != SCL::FPlace::ERole::NeonSign) continue;
			NWindow += P.bWindow ? 1 : 0;
			if (C->bHiddenInGame) continue;
			++NShown;
			NWindowShown += P.bWindow ? 1 : 0;
		}
		for (const SCL::FBaked::FLamp& L : B.Lamps) NLit += L.Light.IsValid() && L.Light->GetVisibleFlag() ? 1 : 0;
		const bool bStore = Shows(EObject::StoreFront);
		Parts.Add(FString::Printf(TEXT("NeonSigns (%d lit signs, %d of %d window signs, %d lights on, %d tired tubes)"), NShown, NWindowShown, NWindow, NLit, S.FlickerGroups.Num()));
		// (the window signs hang in the shop front's reveal: all of them with it, none without it)
		if (NWindowShown != (NeonSignShows(true, true, bStore) ? NWindow : 0))
			Missing.Add(bStore ? TEXT("NeonSigns' window signs") : TEXT("NeonSigns' window signs hang without the shop front"));
	}
	if (Shows(EObject::StoreFront))
	{
		bool bSash = false;
		for (const SCL::FPart& P : S.Baked[int32(EObject::StoreFront)].Parts) bSash |= P.C.IsValid() && P.Role == SCL::FPlace::ERole::PaySash;
		Parts.Add(FString::Printf(TEXT("StoreFront (pay sash %s, raised %.2f m)"), bSash ? TEXT("made") : TEXT("MISSING"), S.SashRaise));
		if (!bSash) Missing.Add(TEXT("StoreFront's pay sash"));
	}
	if (Shows(EObject::StationSigns))
	{
		int32 Cents[3];
		FString PriceRows[3], Board[3];
		PoleSignPrices(S.SignDay, S.bSignShift, Cents);
		PriceTiles(Cents, PriceRows);
		ReaderBoard(S.SignDay, S.bSignShift, Board);
		Parts.Add(FString::Printf(TEXT("StationSigns (prices %d.9/%d.9/%d.9, board %s)"), Cents[0], Cents[1], Cents[2], *SCL::BoardWords(Board)));
		if (!DigitsOk({ PriceRows[0], PriceRows[1], PriceRows[2] })) Missing.Add(TEXT("StationSigns' prices keep the 47 rule"));
		if (const UStaticMeshComponent* Faces = AS47Props::PlacedMesh(SCL::OldSignId); Faces && !Faces->bHiddenInGame) Missing.Add(TEXT("the old pole sign's faces hidden"));
		if (AS47Props::LitLevel(SCL::OldSignId) > 0.f) Missing.Add(TEXT("the old pole sign's red lights off"));
	}
	else if (const UStaticMeshComponent* Faces = AS47Props::PlacedMesh(SCL::OldSignId); Faces && Faces->bHiddenInGame) Missing.Add(TEXT("the old pole sign's faces (the new one does not show)"));
}

void S47CalicheLift::SetCoolerGlow(float Factor) { SCL::State().CoolerGlow = FMath::IsFinite(Factor) ? FMath::Max(0.f, Factor) : 1.f; }

double S47CalicheLift::TubeYaw(const FString& Along, const FString& Stub)
{
	// the mesh's +X is three's +x at yaw 0; three's +z is Unreal +Y (S47Three::ToUE), so +90
	if (Along.Equals(TEXT("x"), ESearchCase::IgnoreCase)) return Stub == TEXT("+x") ? 0.0 : Stub == TEXT("-x") ? 180.0 : std::numeric_limits<double>::quiet_NaN();
	if (Along.Equals(TEXT("z"), ESearchCase::IgnoreCase)) return Stub == TEXT("+z") ? 90.0 : Stub == TEXT("-z") ? -90.0 : std::numeric_limits<double>::quiet_NaN();
	return std::numeric_limits<double>::quiet_NaN();
}

double S47CalicheLift::CounterTopY()
{
	return SCL::Num(SCL::Config(EObject::Counter), TEXT("top_y"), std::numeric_limits<double>::quiet_NaN());
}
double S47CalicheLift::CounterDrop(double RestY, double TopY)
{
	const double D = RestY - TopY;
	return FMath::IsFinite(D) && D > 0.0 && D < .03 ? D : 0.0;
}

bool S47CalicheLift::FitGondolaCap(double AimZ, double Across, double OldDeckUp, double HalfWidth, FShelfFit& Out)
{
	const TSharedPtr<FJsonObject>& G = SCL::Config(EObject::Gondola);
	const TSharedPtr<FJsonObject> Runs = SCL::Obj(G, TEXT("runs"));
	const TSharedPtr<FJsonObject> Strip = SCL::Obj(SCL::Obj(G, TEXT("facing_grid")), TEXT("price_strip"));
	const TSharedPtr<FJsonObject> Sd = SCL::Obj(G, TEXT("stock_display"));
	if (!Runs.IsValid() || !FMath::IsFinite(AimZ) || !FMath::IsFinite(Across) || !FMath::IsFinite(OldDeckUp)) return false;
	// the strip's front: on a shelf the grid's own offset from the facing line; on the base the cap's nose, measured on the stock
	// display's base deck (its town x against that deck's facing line in town metres)
	const double ShelfOut = SCL::Num(Strip, TEXT("in_front_of_facing_line_shelf"), std::numeric_limits<double>::quiet_NaN());
	double BaseOut = std::numeric_limits<double>::quiet_NaN();
	{
		const TArray<TSharedPtr<FJsonValue>>* Ids = nullptr;
		FString BaseId;
		if (Sd.IsValid() && Sd->TryGetArrayField(TEXT("decks"), Ids) && Ids && Ids->Num() > 0 && (*Ids)[0].IsValid()) (*Ids)[0]->TryGetString(BaseId);
		for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Obj(Runs, *SCL::Str(Sd, TEXT("run"))), TEXT("decks")))
		{
			double Town[3];
			if (SCL::Str(D, TEXT("id")) == BaseId && SCL::Str(D, TEXT("kind")) == TEXT("base") && SCL::Nums(D, TEXT("first_facing_front_left_town"), 3, Town))
				BaseOut = SCL::Num(Sd, TEXT("cap_base_front_x_town"), std::numeric_limits<double>::quiet_NaN()) - Town[0];
		}
	}
	TArray<FString> Keys;
	for (const auto& Pair : Runs->Values) Keys.Add(FString(Pair.Key));
	Keys.Sort();
	for (const FString& K : Keys)
	{
		// the run's decks that face the aisle (+x) with their facings along +z over AimZ: the east cap
		TSharedPtr<FJsonObject> Best;
		double BestOff = .15;
		for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Obj(Runs, *K), TEXT("decks")))
		{
			double First[3], OutV[3], Along[3];
			const double W = SCL::Num(D, TEXT("facing_width"), 0), N = SCL::Num(D, TEXT("facings"), 0);
			if (!SCL::Nums(D, TEXT("first_facing_front_left_three_world"), 3, First) || !SCL::Nums(D, TEXT("out"), 3, OutV) || !SCL::Nums(D, TEXT("along"), 3, Along)
				|| OutV[0] < .99 || Along[2] < .99 || W <= 0 || N < 1 || AimZ < First[2] || AimZ > First[2] + W * N) continue;
			const double Off = FMath::Abs(SCL::Num(D, TEXT("height_over_floor"), 1e9) - OldDeckUp);
			if (Off < BestOff) { BestOff = Off; Best = D; }
		}
		if (!Best.IsValid()) continue;
		double First[3];
		SCL::Nums(Best, TEXT("first_facing_front_left_three_world"), 3, First);
		const double W = SCL::Num(Best, TEXT("facing_width"), 0), N = SCL::Num(Best, TEXT("facings"), 0);
		const double StripOut = SCL::Str(Best, TEXT("kind")) == TEXT("base") ? BaseOut : ShelfOut;
		if (!FMath::IsFinite(StripOut)) return false;
		double Z = AimZ + Across;
		// a half-width tag (two to a deck) on its nearest facing's centre, not on the edge between two facings
		if (Across != 0.0) Z = First[2] + W * (FMath::Clamp(FMath::RoundToDouble((Z - First[2]) / W - .5), 0.0, N - 1.0) + .5);
		// and the whole tag on the deck
		if (2.0 * HalfWidth <= W * N) Z = FMath::Clamp(Z, First[2] + HalfWidth, First[2] + W * N - HalfWidth);
		Out.DeckUp = SCL::Num(Best, TEXT("height_over_floor"), 0);
		Out.Across = Z - AimZ;
		Out.FrontX = First[0];
		Out.HolderX = First[0] + StripOut + .0065;
		Out.AlongFacings = (Z - First[2]) / W;
		Out.DeckFacings = N;
		Out.Deck = SCL::Str(Best, TEXT("id"));
		// the deck's grid (wave 2, the goods): its top at the first facing's front-left corner, out and along as gondola.json says
		double OutV[3], AlongV[3];
		SCL::Nums(Best, TEXT("out"), 3, OutV);
		SCL::Nums(Best, TEXT("along"), 3, AlongV);
		Out.Origin3 = FVector(First[0], First[1], First[2]);
		Out.Out3 = FVector(OutV[0], OutV[1], OutV[2]).GetSafeNormal();
		Out.Along3 = FVector(AlongV[0], AlongV[1], AlongV[2]).GetSafeNormal();
		Out.Pitch = W;
		Out.Depth = SCL::Num(Best, TEXT("facing_depth"), 0);
		Out.Columns = int32(N);
		Out.Level = -1;
		Out.bBase = SCL::Str(Best, TEXT("kind")) == TEXT("base");
		return true;
	}
	return false;
}

bool S47CalicheLift::FitCooler(double AimZ, double Across, double OldDeckUp, FShelfFit& Out)
{
	const TSharedPtr<FJsonObject>& J = SCL::Config(EObject::Cooler);
	const TSharedPtr<FJsonObject> Place = SCL::Obj(J, TEXT("placement"));
	const TSharedPtr<FJsonObject> Shelves = SCL::Obj(J, TEXT("shelves"));
	const TSharedPtr<FJsonObject> Grid = SCL::Obj(J, TEXT("facing_grid"));
	FVector At;
	double FirstSlot[3];
	if (!SCL::Vec(Place, TEXT("three_world_m"), At) || !SCL::Nums(Grid, TEXT("first_slot_shelf_local_m"), 3, FirstSlot)
		|| !FMath::IsFinite(AimZ) || !FMath::IsFinite(Across) || !FMath::IsFinite(OldDeckUp)) return false;
	const double Depth = SCL::Num(SCL::Obj(Shelves, TEXT("size_m")), TEXT("depth"), 0), FacingDepth = SCL::Num(Grid, TEXT("facing_depth"), 0);
	if (Depth <= 0 || FacingDepth <= 0) return false;
	const FTransform Case = SCL::Placed(At, SCL::Num(Place, TEXT("yaw_unreal_deg"), 0));
	// the wire-shelf level nearest the old deck
	int32 Level = INDEX_NONE;
	double Up = 0, BestOff = .2;
	const TArray<TSharedPtr<FJsonValue>>* Levels = nullptr;
	if (Shelves.IsValid() && Shelves->TryGetArrayField(TEXT("levels_above_floor_m"), Levels) && Levels)
		for (int32 I = 0; I < Levels->Num(); ++I)
		{
			double H = 0;
			if ((*Levels)[I].IsValid() && (*Levels)[I]->TryGetNumber(H) && FMath::Abs(H - OldDeckUp) < BestOff) { BestOff = FMath::Abs(H - OldDeckUp); Level = I; Up = H; }
		}
	if (Level == INDEX_NONE) return false;
	// that level's shelf behind the door nearest the mark (the lower z at a tie: the mark's aim is on the post between two doors)
	TSharedPtr<FJsonObject> Shelf;
	FVector Centre = FVector::ZeroVector;
	double BestZ = 1e9;
	for (const TSharedPtr<FJsonObject>& E : SCL::Objs(Shelves, TEXT("instances")))
	{
		FVector Cm;
		if (int32(SCL::Num(E, TEXT("level"), -1)) != Level || !SCL::Vec(E, TEXT("at_mesh_cm"), Cm)) continue;
		const FVector C3 = S47Three::ToThree((FTransform(Cm) * Case).GetLocation());
		const double Off = FMath::Abs(C3.Z - (AimZ + Across));
		if (Off < BestZ - 1e-6 || (Off < BestZ + 1e-6 && C3.Z < Centre.Z)) { BestZ = Off; Shelf = E; Centre = C3; }
	}
	if (!Shelf.IsValid()) return false;
	// the shelf's own metres have the glass at -y (the mesh's +Y in cm): row 0's front and the shelf's front edge
	FVector Cm;
	SCL::Vec(Shelf, TEXT("at_mesh_cm"), Cm);
	auto World = [&Case, &Cm](double YbM) { return S47Three::ToThree((FTransform(Cm + FVector(0, -YbM * 100.0, 0)) * Case).GetLocation()); };
	Out.DeckUp = Up;
	Out.Across = Centre.Z - AimZ;
	Out.FrontX = World(FirstSlot[1] - FacingDepth * .5).X;
	Out.HolderX = World(-Depth * .5).X + .0065;
	Out.Deck = FString::Printf(TEXT("door %d shelf %d"), int32(SCL::Num(Shelf, TEXT("door"), -1)), Level);
	// the shelf's grid (wave 2, the goods): column c, row r has its centre at the shelf's own (first_x + c w, first_y + r w); row 0 at the
	// glass (the shelf's -y), the units' bottoms on the shelf (z 0)
	const double Cell = SCL::Num(Grid, TEXT("facing_width"), 0);
	auto ShelfAt = [&Case, &Cm](double Xm, double Ym) { return S47Three::ToThree((FTransform(Cm + FVector(Xm * 100.0, -Ym * 100.0, 0)) * Case).GetLocation()); };
	Out.Origin3 = ShelfAt(FirstSlot[0] - Cell * .5, FirstSlot[1] - FacingDepth * .5);
	Out.Along3 = (ShelfAt(1, 0) - ShelfAt(0, 0)).GetSafeNormal();
	Out.Out3 = (ShelfAt(0, -1) - ShelfAt(0, 0)).GetSafeNormal();
	Out.Pitch = Cell;
	Out.Depth = FacingDepth * SCL::Num(Grid, TEXT("rows_deep"), 0);
	Out.Columns = int32(SCL::Num(Grid, TEXT("facings_per_shelf"), 0));
	Out.Level = Level;
	Out.bBase = false;
	return true;
}

bool S47CalicheLift::OnGondola(const FVector& A, const FVector& B)
{
	const FVector Mid = (A + B) * .5;
	const TSharedPtr<FJsonObject> Runs = SCL::Obj(SCL::Config(EObject::Gondola), TEXT("runs"));
	if (!Runs.IsValid()) return false;
	for (const auto& Pair : Runs->Values)
	{
		const TSharedPtr<FJsonObject>* R = nullptr;
		double Rect[4];
		if (Pair.Value.IsValid() && Pair.Value->TryGetObject(R) && R && SCL::Nums(*R, TEXT("walk_rect_station_local"), 4, Rect)
			&& Mid.X > Rect[0] - .05 && Mid.X < Rect[1] + .05 && Mid.Z > Rect[2] - .05 && Mid.Z < Rect[3] + .05) return true;
	}
	return false;
}

void S47CalicheLift::Step(US47Main* M)
{
	if (!M) return;
	SCL::FState& S = SCL::State();
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SCL::StationId);
	const UWorld* World = M->Web.Get() ? M->Web->GetWorld() : (Station ? Station->GetWorld() : M->GetWorld());
	if (!S47CountyMap::IsFuelOrigin(World))
	{
		for (int32 I = 0; I < SCL::NumObjects; ++I)
		{
			SCL::ClearBaked(EObject(I), S.Baked[I]);
			S.Baked[I].Said.Reset();
		}
		if (AS47Web* Web = M->Web.Get())
			Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R) { return R.Id.StartsWith(TEXT("lift:")); });
		S.CoolerBase.Reset();
		S.CoolerGlowApplied = -1.f;
		S.SashUntil = -1.0;
		S.SashRaise = 0.0;
		S.IceApplied[0] = S.IceApplied[1] = -1.f;
		S.bCarMissingSaid = false;
		S.FlickerDay = INT32_MIN;
		S.FlickerGroups.Reset();
		S.For.Reset();
		S.ForMesh.Reset();
		S.IceWeb.Reset();
		S.Main.Reset();
		return;
	}
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	UStaticMesh* StationMesh = Station ? Station->GetStaticMesh().Get() : nullptr;
	if (S.For.Get() != Station || S.ForMesh.Get() != StationMesh)
	{
		for (int32 I = 0; I < SCL::NumObjects; ++I) { SCL::ClearBaked(EObject(I), S.Baked[I]); S.Baked[I].Said.Reset(); }
		S.SashUntil = -1.0; // (a new world's game time starts again at 0)
		S.For = Station;
		S.ForMesh = StationMesh;
	}
	const FString MeshName = Station && StationMesh && bFree ? StationMesh->GetName() : FString();
	const bool bStripped = MeshName.EndsWith(TEXT("_Lift"));
	S.bNoRegular = MeshName.Contains(TEXT("_NoRegularPump"));
	// MODELS5: tonight's (Night Shift) or today's (the other modes) car on the lift; the ice box's web for its walk block and its doors
	{
		// (MODELS5 review: Night Shift by its night number, a co-op guest's from the host's snapshot, so both see the same car)
		const bool bShift = M->Midnight.IsValid();
		if (!bShift) S.HostNight = 0;
		const int32 Key = bShift ? (M->Midnight->IsCountyFloor() && S.HostNight > 0 ? S.HostNight : M->Midnight->NightNumber()) : (M->Freeform ? M->Freeform->Day() : 0);
		S.CarPlan = CarLiftPlan(Key, bShift);
		S.IceWeb = M->Web.Get();
		S.Main = M;
		// MODELS5 review: a new mode shuts the ice box (a door left open in one mode is not open in the next)
		const int32 ModeKey = int32(M->SessionMode) * 2 + (bShift ? 1 : 0);
		if (ModeKey != S.ModeKey)
		{
			S.ModeKey = ModeKey;
			for (int32 D = 0; D < 2; ++D) S.IceWant[D] = S.IceOpen[D] = 0.f;
		}
		const float Dt = FMath::Clamp(float(FApp::GetDeltaTime()), 0.f, .1f);
		for (int32 D = 0; D < 2; ++D) S.IceOpen[D] = FMath::FInterpConstantTo(S.IceOpen[D], S.IceWant[D], Dt, SCL::IceSpeed);
		// SIGNS-20261208: the pole sign's prices and board for the same day or night as the car on the lift; the pay sash up a hand's
		// width while a knock's time runs (only where the shop front shows), else down, at a quarter metre a second
		S.SignDay = FMath::Max(1, Key);
		S.bSignShift = bShift;
		const UWorld* SashWorld = Station ? Station->GetWorld() : nullptr;
		const double SashWant = SashWorld && SashWorld->GetTimeSeconds() < S.SashUntil && Shows(EObject::StoreFront) ? SCL::SashHandWidth : 0.0;
		const double SashStep = SCL::SashSpeed * double(Dt);
		S.SashRaise = SashWant > S.SashRaise ? FMath::Min(SashWant, S.SashRaise + SashStep) : FMath::Max(SashWant, S.SashRaise - SashStep);
	}
	for (int32 I = 0; !MeshName.IsEmpty() && I < SCL::NumObjects; ++I)
	{
		// MODELS5: an object with no old part (the ice box) on any station, stripped or not
		const EObject O = EObject(I);
		if (!IsNew(O)) continue;
		SCL::FBaked& B = S.Baked[I];
		if (!B.bRead) { B.bRead = true; B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError); }
		if (!B.bBuilt)
		{
			if (B.bReadOk) SCL::BuildBaked(O, B, Station);
			else { B.bBuilt = true; if (Wanted(O)) SCL::Say(O, B.Said, B.ReadError + (O == EObject::IceBox ? TEXT("; no ice box, as before") : TEXT("; none, as before"))); }
		}
		const bool bLift = B.bLiftOk && Wanted(O);
		if (B.Shown != int8(bLift)) SCL::ShowBaked(O, B, Station, bLift);
		SCL::SyncBaked(O, B, Station);
	}
	for (int32 I = 0; !MeshName.IsEmpty() && I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		if (!IsBaked(O)) continue;
		SCL::FBaked& B = S.Baked[I];
		if (!bStripped)
		{
			// (said once per station mesh: the reason is not formatted every frame)
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("the station is %s, the full mesh with its own %s (the strip pass and import not in, or s47.look.GasModels was 0 when the night opened)"),
				*MeshName, Name(O)));
			continue;
		}
		// (a guard only: StationMeshFor opens the stripped station only with every baked object's old part imported, so this holds
		// for a station stripped before wave 2, which still has this object's faces. A station stripped later without the old part
		// would show a hole here: the warning says so)
		// SIGNS review: an OptionalOld object waits by the trace, not by its old part (see WaitsForOld)
		if (OptionalOld(O) && B.StripTrace < 0 && !B.bBuilt)
		{
			B.StripTrace = SCL::TraceOldFaces(O, Station);
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s: the stripped station %s traced where its old faces stood: %s"), Name(O), *MeshName,
				B.StripTrace == 1 ? TEXT("still there (stripped before wave 6): left as the station draws it") : B.StripTrace == 0 ? TEXT("clear") : TEXT("not traced"));
		}
		if (OptionalOld(O) && !B.bBuilt && WaitsForOld(O, SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr, B.StripTrace))
		{
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("the stripped station %s still has its own %s (stripped before wave 6): the new one waits for a re-strip"),
				*MeshName, Name(O)));
			continue;
		}
		if (OptionalOld(O) && !B.bBuilt && !SCL::LoadMesh(SCL::OldPartPath(O)) && B.Said.IsEmpty())
			UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: %s: the stripped station %s lacks its old faces and %s is not imported: at switch 0 that part is a hole (run import_backyard.py)"),
				Name(O), *MeshName, *SCL::OldPartPath(O));
		if (!OptionalOld(O) && WaitsForOld(O, B.bBuilt || SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr, -1))
		{
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("%s not imported: %s has its own %s only if stripped before that wave, else that part of the shop is missing"),
				*SCL::OldPartPath(O), *MeshName, Name(O)));
			continue;
		}
		if (!B.bRead)
		{
			B.bRead = true;
			B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError);
		}
		if (!B.bBuilt)
		{
			if (B.bReadOk) SCL::BuildBaked(O, B, Station);
			else
			{
				// the stripped station without a plan for the lift: the old part keeps the shop whole
				B.bBuilt = true;
				SCL::Say(O, B.Said, B.ReadError + TEXT("; the old part is shown"));
				SCL::MakeOld(O, B, Station);
			}
			if (B.Olds.IsEmpty() || B.bOldMissing)
				UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: %s: an old part (%s) is missing on the stripped station %s: that part of the shop is not drawn at switch 0"),
					Name(O), *FString::Join(SCL::OldNames(O), TEXT(", ")), *MeshName);
		}
		// (the goods stand on the modelled caps and cooler shelf: drawn only while those show and the night's drawer stands for every
		// stripped shelf, else the baked goods stay: with s47.caliche.WholeShop 0 nothing draws the snack, motor and cooler shelves)
		const bool bLift = B.bLiftOk && Wanted(O) && (O != EObject::Goods || (Shows(EObject::Gondola) && Shows(EObject::Cooler) && S.bGoodsCovered));
		if (B.Shown != int8(bLift)) SCL::ShowBaked(O, B, Station, bLift);
		SCL::SyncBaked(O, B, Station);
	}
	// the registered parts and marks after the baked objects (Checkout follows Counter's top; the stock marks follow Gondola and Cooler)
	for (int32 I = 0; I < SCL::NumObjects; ++I) SCL::ApplyCode(EObject(I), false);
	SCL::StepCoolerGlow();
}

// ---- wave 2: the goods (stock slice 2) ----
namespace S47CalicheLiftLocal
{
	// a unit of goods.json: its footprint and height, and what its fit says for one kind of shelf
	struct FUnit
	{
		FString Name, Mesh;
		double W = 0, D = 0, H = 0;
		bool bRound = false; // turned freely on the shelf (cans, tins, the bottle, the tape roll): the footprint is a circle
		TSharedPtr<FJsonObject> Fit;
	};
	bool UnitOf(const FString& Unit, FUnit& Out)
	{
		for (const TSharedPtr<FJsonObject>& U : Objs(Config(EObject::Goods), TEXT("units")))
		{
			if (Str(U, TEXT("name")) != Unit) continue;
			double Foot[2];
			if (!Nums(U, TEXT("footprint_m"), 2, Foot)) return false;
			Out.Name = Unit;
			Out.Mesh = Str(U, TEXT("mesh"));
			Out.W = Foot[0]; Out.D = Foot[1];
			Out.H = Num(U, TEXT("height_m"), 0);
			Out.bRound = Unit.Contains(TEXT("Can")) || Unit.Contains(TEXT("Tin")) || Unit.Contains(TEXT("Bottle")) || Unit.Contains(TEXT("HoseTape"));
			Out.Fit = Obj(U, TEXT("fit"));
			return Out.W > 0 && Out.D > 0 && Out.H > 0 && Out.Fit.IsValid();
		}
		return false;
	}
	// a unit's half extents along the facings and into the shelf, turned by Yaw degrees off square
	void HalfExtents(const FUnit& U, double Yaw, double& Along, double& Deep)
	{
		if (U.bRound) { Along = U.W * .5; Deep = U.D * .5; return; }
		const double C = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Yaw))), S = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Yaw)));
		Along = C * U.W * .5 + S * U.D * .5;
		Deep = S * U.W * .5 + C * U.D * .5;
	}
	// the clear height over a deck or wire shelf (goods.json grids); a top deck with no deck over it: 40 cm
	double ClearOver(const S47CalicheLift::FShelfFit& Fit, bool bCooler)
	{
		const TSharedPtr<FJsonObject> Grids = Obj(Config(EObject::Goods), TEXT("grids"));
		if (bCooler)
		{
			const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
			double H = 0;
			const TSharedPtr<FJsonObject> Cooler = Obj(Grids, TEXT("cooler"));
			return Cooler.IsValid() && Cooler->TryGetArrayField(TEXT("clear_height_m"), A) && A && A->IsValidIndex(Fit.Level) && (*A)[Fit.Level].IsValid()
				&& (*A)[Fit.Level]->TryGetNumber(H) ? H : 0.0;
		}
		const TSharedPtr<FJsonObject> Clear = Obj(Obj(Grids, TEXT("gondola")), TEXT("deck_clear_height_m"));
		double H = 0;
		if (Clear.IsValid() && Clear->HasField(Fit.Deck)) return Clear->TryGetNumberField(Fit.Deck, H) ? H : .40;
		return 0.0;
	}
}

FString S47CalicheLift::GoodsUnitFor(const FString& GameName, bool bCooler)
{
	FString First;
	for (const TSharedPtr<FJsonObject>& U : SCL::Objs(SCL::Config(EObject::Goods), TEXT("units")))
	{
		if (SCL::Str(U, TEXT("game_name")) != GameName) continue;
		const FString Unit = SCL::Str(U, TEXT("name"));
		// a product with two shapes (orange soda): the bottle in the cooler, the can elsewhere
		if (bCooler == Unit.Contains(TEXT("Bottle"))) return Unit;
		if (First.IsEmpty()) First = Unit;
	}
	return First;
}

FString S47CalicheLift::GoodsCartonFor(const FString& SectionLabel)
{
	return SectionLabel.IsEmpty() ? FString() : FString(TEXT("SM_CalicheLift_Goods_Carton_")) + SectionLabel.Left(1).ToUpper() + SectionLabel.Mid(1).ToLower();
}

bool S47CalicheLift::GoodsSlots(const FString& Unit, bool bCooler, const FShelfFit& Fit, bool bHalf, int32 Capacity, uint32 Seed, TArray<FGoodsSlot>& Out, FString& Why)
{
	Out.Reset();
	SCL::FUnit U;
	if (!SCL::UnitOf(Unit, U)) { Why = FString::Printf(TEXT("goods.json has no unit %s"), *Unit); return false; }
	if (Fit.Columns < 1 || Fit.Pitch <= 0 || Fit.Depth <= 0 || Fit.Out3.IsNearlyZero() || Fit.Along3.IsNearlyZero() || Capacity < 1)
		{ Why = FString::Printf(TEXT("the shelf %s has no grid"), *Fit.Deck); return false; }
	// the span the game facing has: the whole deck or shelf, or the half its mark is on
	const int32 SpanCols = bHalf && !bCooler ? Fit.Columns / 2 : Fit.Columns;
	const int32 SpanStart = bHalf && !bCooler && Fit.AlongFacings >= Fit.Columns * .5 ? Fit.Columns - SpanCols : 0;
	// columns, rows and their pitches from the unit's fit for this kind of shelf
	int32 Cols = 0, Rows = 0;
	double ColW = 0, PitchD = 0;
	if (bCooler)
	{
		const TSharedPtr<FJsonObject> F = SCL::Obj(U.Fit, TEXT("cooler_shelf"));
		const int32 Wide = FMath::Max(1, int32(SCL::Num(F, TEXT("cells_wide"), 1))), Deep = FMath::Max(1, int32(SCL::Num(F, TEXT("cells_deep"), 1)));
		Cols = SpanCols / Wide;
		ColW = Wide * Fit.Pitch;
		Rows = int32(SCL::Num(F, TEXT("rows_deep"), 0));
		PitchD = Deep * Fit.Pitch;
	}
	else
	{
		const TSharedPtr<FJsonObject> F = SCL::Obj(U.Fit, Fit.bBase ? TEXT("gondola_cap_base") : TEXT("gondola_cap_shelf"));
		const int32 Wide = FMath::Max(1, int32(SCL::Num(U.Fit, TEXT("facings_wide"), 1))), Across = FMath::Max(1, int32(SCL::Num(U.Fit, TEXT("across_per_span"), 1)));
		Cols = (SpanCols / Wide) * Across;
		ColW = Wide * Fit.Pitch / Across;
		Rows = int32(SCL::Num(F, TEXT("rows_deep"), 0));
		PitchD = SCL::Num(F, TEXT("pitch_depth"), 0);
	}
	if (PitchD > 0 && Rows * PitchD > Fit.Depth + .002) Rows = int32((Fit.Depth + .002) / PitchD);
	const double Clear = SCL::ClearOver(Fit, bCooler);
	const int32 Stack = U.H > 0 ? FMath::Min(FMath::Max(1, int32(SCL::Num(U.Fit, TEXT("stack"), 1))), int32(Clear / U.H)) : 0;
	if (Cols < 1 || Rows < 1 || PitchD <= 0 || ColW < U.W - 1e-6 || PitchD < U.D - 1e-6) { Why = FString::Printf(TEXT("%s does not fit the grid of %s"), *Unit, *Fit.Deck); return false; }
	if (Stack < 1) { Why = FString::Printf(TEXT("%s (%.0f cm) is taller than %s's clear %.0f cm"), *Unit, U.H * 100, *Fit.Deck, Clear * 100); return false; }
	// the places: layer by layer from the front (row, then stack), each layer's used columns contiguous and centred in the span
	struct FPlaceAt { int32 Row, Level, Col; };
	TArray<FPlaceAt> Places;
	int32 Left = Capacity;
	for (int32 R = 0; R < Rows && Left > 0; ++R)
		for (int32 L = 0; L < Stack && Left > 0; ++L)
		{
			const int32 K = FMath::Min(Left, Cols);
			for (int32 C = (Cols - K) / 2; C < (Cols - K) / 2 + K; ++C) Places.Add({ R, L, C });
			Left -= K;
		}
	if (Left > 0) Why = FString::Printf(TEXT("%s: %d of %d units fit %s"), *Unit, Capacity - Left, Capacity, *Fit.Deck);
	// the order the count draws them in: a seeded shuffle, so a sale leaves its hole somewhere on the row, not always at the end
	FRandomStream Rng(int32(Seed & 0x7fffffff));
	auto Unit01 = [&Rng]() { return double(Rng.GetFraction()); };
	for (int32 I = Places.Num() - 1; I > 0; --I) Places.Swap(I, Rng.RandRange(0, I));
	// a stacked unit never stands on air: within each column of each row the levels go up in drawing order, so the first N drawn are
	// always a stack's bottom ones (and the one a sale takes away is the top of its stack)
	{
		TMap<int32, int32> NextLevel;
		for (FPlaceAt& P : Places) P.Level = NextLevel.FindOrAdd(P.Row * 4096 + P.Col)++;
	}
	const FVector OutUE = S47Three::DirToUE(Fit.Out3);
	const double Facing = FMath::RadiansToDegrees(FMath::Atan2(OutUE.Y, OutUE.X)) - 90.0; // the unit's front (Unreal +Y) toward the aisle
	for (const FPlaceAt& P : Places)
	{
		// not machine-neat: a turn (round units freely within 35 degrees, boxes 2.5) and a few millimetres, inside the unit's own column
		// and row (a box turned too far for its column stands square)
		double Yaw = (Unit01() * 2.0 - 1.0) * (U.bRound ? 35.0 : 2.5), HalfAlong = 0, HalfDeep = 0;
		SCL::HalfExtents(U, Yaw, HalfAlong, HalfDeep);
		if (HalfAlong > ColW * .5 || 2.0 * HalfDeep > PitchD) { Yaw = 0; SCL::HalfExtents(U, 0, HalfAlong, HalfDeep); }
		const double SlackAlong = FMath::Max(0.0, ColW * .5 - HalfAlong), SlackDeep = FMath::Max(0.0, PitchD - 2.0 * HalfDeep);
		const double Along = (SpanStart * Fit.Pitch) + (P.Col + .5) * ColW + (Unit01() * 2.0 - 1.0) * FMath::Min(.003, SlackAlong);
		const double Deep = P.Row * PitchD + HalfDeep + Unit01() * FMath::Min(.003, SlackDeep);
		FGoodsSlot& G = Out.AddDefaulted_GetRef();
		G.Three = Fit.Origin3 + Fit.Along3 * Along - Fit.Out3 * Deep + FVector(0, P.Level * U.H, 0);
		G.YawUE = Facing + Yaw;
	}
	return !Out.IsEmpty();
}

int32 S47CalicheLift::FGoodsDrawer::Add(AActor* Owner, const FString& Unit, const TArray<FGoodsSlot>& Slots, TArray<USceneComponent*>& Made)
{
	SCL::FUnit U;
	if (!Owner || Slots.IsEmpty() || !SCL::UnitOf(Unit, U)) return INDEX_NONE;
	UStaticMesh* Found = Mesh(EObject::Goods, *U.Mesh);
	if (!Found) return INDEX_NONE;
	int32 SetIndex = Sets.IndexOfByPredicate([&Unit, Owner](const FSet& S) { return S.Unit == Unit && S.C.IsValid() && S.C->GetOwner() == Owner; });
	if (SetIndex == INDEX_NONE)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Owner, MakeUniqueObjectName(Owner, UInstancedStaticMeshComponent::StaticClass(), TEXT("S47LiftGoods")));
		Owner->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		if (USceneComponent* Root = Owner->GetRootComponent()) C->SetupAttachment(Root);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetStaticMesh(Found);
		C->SetCastShadow(true);
		C->RegisterComponent();
		RegisterNew(EObject::Goods, C);
		Made.Add(C);
		SetIndex = Sets.Add({ Unit, C });
	}
	FFacing& F = Facings.AddDefaulted_GetRef();
	F.Set = SetIndex;
	for (const FGoodsSlot& G : Slots) F.Slots.Add(FTransform(FRotator(0, G.YawUE, 0), S47Three::ToUE(G.Three)));
	F.Count = 0;
	return Facings.Num() - 1;
}

void S47CalicheLift::FGoodsDrawer::SetCount(int32 Handle, int32 Count)
{
	if (!Facings.IsValidIndex(Handle)) return;
	FFacing& F = Facings[Handle];
	const int32 Clamped = FMath::Clamp(Count, 0, F.Slots.Num());
	if (Clamped == F.Count) return;
	F.Count = Clamped;
	Redraw(F.Set);
}

int32 S47CalicheLift::FGoodsDrawer::Drawn(int32 Handle) const { return Facings.IsValidIndex(Handle) ? Facings[Handle].Count : 0; }

void S47CalicheLift::FGoodsDrawer::Redraw(int32 SetIndex)
{
	if (!Sets.IsValidIndex(SetIndex)) return;
	UInstancedStaticMeshComponent* C = Sets[SetIndex].C.Get();
	if (!C) return;
	C->ClearInstances();
	for (const FFacing& F : Facings)
		if (F.Set == SetIndex)
			for (int32 I = 0; I < F.Count; ++I) C->AddInstance(F.Slots[I], true);
}

// ---- wave 2: the doors and the pumps ----
bool S47CalicheLift::DoorMeshes(int32 Index, FString& Leaf, FString& Frame)
{
	for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Config(EObject::Doors), TEXT("instances")))
	{
		double I = -1;
		if (!D.IsValid() || !D->TryGetNumberField(TEXT("index"), I) || int32(I) != Index) continue;
		Leaf = SCL::Str(D, TEXT("leaf"));
		Frame = SCL::Str(D, TEXT("frame"));
		return !Leaf.IsEmpty() && !Frame.IsEmpty();
	}
	return false;
}

double S47CalicheLift::DoorYaw(bool bAlongX, int32 Hinge, int32 Swing, bool bOpen)
{
	const double Closed = bAlongX ? (Hinge < 0 ? 0.0 : 180.0) : (Hinge > 0 ? -90.0 : 90.0);
	const double Sign = bAlongX ? -Hinge * Swing : Hinge * Swing;
	return bOpen ? Closed + 90.0 * Sign : Closed;
}

void S47CalicheLift::SetPumpFilling(int32 Side) { SCL::State().PumpFilling = FMath::Clamp(Side, -1, 1); }
void S47CalicheLift::SetGoodsCovered(bool bCovered) { SCL::State().bGoodsCovered = bCovered; }

bool S47CalicheLift::ToggleObject(EObject O)
{
	if (O == EObject::Count) return false;
	IConsoleVariable* V = SCL::SwitchOf(O).AsVariable();
	if (!V) return false;
	const bool bOn = V->GetFloat() < .5f;
	V->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

bool S47CalicheLift::Toggle()
{
	IConsoleVariable* V = SCL::Master();
	if (!V) return false;
	const bool bOn = V->GetFloat() < .5f;
	V->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

bool S47CalicheLift::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s caliche lift: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	// the switches
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	Check(StrengthOf(1, 1) == 1 && StrengthOf(0, 1) == 0 && StrengthOf(1, 0) == 0 && StrengthOf(.5f, .5f) == .25 && StrengthOf(NaN, 1) == 0 && StrengthOf(2, -1) == 0
		&& OnAt(1) && OnAt(.5) && !OnAt(.25) && !OnAt(0) && !OnAt(std::numeric_limits<double>::quiet_NaN()),
		TEXT("switches: s47.look.GasModels times .<Name>, clamped, NaN 0; a model swaps at half strength"));
	bool bNames = true;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		bNames &= IConsoleManager::Get().FindConsoleVariable(*(FString(SCL::MasterName) + TEXT(".") + Name(EObject(I)))) != nullptr;
	{
		TArray<FString> Listed;
		for (int32 I = 0; I < SCL::NumObjects; ++I) Listed.Add(Name(EObject(I)));
		Check(bNames && SCL::Master() != nullptr, FString::Printf(TEXT("the master and %d switches are registered (%s)"), SCL::NumObjects, *FString::Join(Listed, TEXT(", "))));
	}
	// MODELS5: wave 5's code-cube swaps live in S47MidnightDressing (the staff room, the closet, the emergency units): the same master
	{
		bool bDressing = true;
		for (const TCHAR* N : { TEXT("Lockers"), TEXT("TimeClock"), TEXT("Janitor"), TEXT("Emergency") })
			bDressing &= IConsoleManager::Get().FindConsoleVariable(*(FString(SCL::MasterName) + TEXT(".") + N)) != nullptr;
		Check(bDressing, TEXT("wave 5's other switches are registered under the master: .Lockers, .TimeClock, .Janitor, .Emergency (S47MidnightDressing)"));
	}

	// the station's names: the test and the pump check take the stripped variant as the same station
	Check(LiftNameOf(TEXT("SM_CalicheBackyard_NoRegularPump")) == TEXT("SM_CalicheBackyard_NoRegularPump_Lift")
		&& IsStationNamed(TEXT("SM_CalicheBackyard_NoRegularPump"), TEXT("SM_CalicheBackyard_NoRegularPump"))
		&& IsStationNamed(TEXT("SM_CalicheBackyard_NoRegularPump_Lift"), TEXT("SM_CalicheBackyard_NoRegularPump"))
		&& !IsStationNamed(TEXT("SM_CalicheBackyard_Lift"), TEXT("SM_CalicheBackyard_NoRegularPump"))
		&& !IsStationNamed(TEXT("SM_CalicheStation_NoRegularPump"), TEXT("SM_CalicheBackyard_NoRegularPump")),
		TEXT("station names: <name> and <name>_Lift are the same station, no other"));

	// the tubes' yaw: the mesh's +X (the stub) along three's axis
	bool bYaw = true;
	const struct { const TCHAR* Along; const TCHAR* Stub; FVector Three; } Yaws[] = {
		{ TEXT("x"), TEXT("+x"), FVector(1, 0, 0) }, { TEXT("x"), TEXT("-x"), FVector(-1, 0, 0) }, { TEXT("z"), TEXT("+z"), FVector(0, 0, 1) }, { TEXT("z"), TEXT("-z"), FVector(0, 0, -1) } };
	for (const auto& Y : Yaws)
		bYaw &= FRotator(0, TubeYaw(Y.Along, Y.Stub), 0).RotateVector(FVector::XAxisVector).Equals(S47Three::DirToUE(Y.Three), 1e-4);
	Check(bYaw && !FMath::IsFinite(TubeYaw(TEXT("y"), TEXT("+y"))) && !FMath::IsFinite(TubeYaw(TEXT("x"), TEXT("+z"))),
		TEXT("tube yaw: the fixture's +X (its wire stub) toward +x, -x, +z, -z; anything else is no placement"));

	// the yard lid on its hinge: the lift lid at the hinge with the old rotation draws the old cube's centre for every angle (PoseYardLid)
	{
		const FVector2D Centre(7980.45, 2064.87);
		const double Ground = 5.3;
		auto AtBin = [&Centre, Ground](double X, double Y, double Z) { return FVector(Centre.X + Z, Ground + Y, Centre.Y - X); };
		bool bLid = true;
		for (double A = 0; A <= 100.0; A += 12.5)
		{
			const double Rad = FMath::DegreesToRadians(A);
			const FVector Old = S47Three::ToUE(AtBin(-.49 + .49 * FMath::Cos(Rad), .954 + .49 * FMath::Sin(Rad), 0));
			const FVector New = S47Three::ToUE(AtBin(-.49, .954, 0)) + FRotator(A, -90, 0).RotateVector(FVector(49, 0, 0));
			bLid &= New.Equals(Old, 1e-6);
		}
		Check(bLid, TEXT("yard lid: the lift lid's pivot on the hinge (AtBin -.49, .954) with FRotator(Angle,-90,0) puts its centre where the old cube's was, 0 to 100 degrees"));
	}

	// the counter's sink (pure): the kit's bottoms come down onto a lower counter top, never up and never more than 3 cm
	Check(FMath::IsNearlyEqual(CounterDrop(6.406, 6.3955), .0105, 1e-9) && FMath::IsNearlyEqual(CounterDrop(6.405, 6.3955), .0095, 1e-9) && CounterDrop(6.39, 6.3955) == 0.0
		&& CounterDrop(6.5, 6.3955) == 0.0 && CounterDrop(6.406, std::numeric_limits<double>::quiet_NaN()) == 0.0,
		TEXT("counter sink: the kit from 6.406 onto a 6.3955 top drops 1.05 cm; nothing rises, nothing drops 3 cm or more, no top no drop"));

	// the files: every config reads, names its own switch, and the baked four place what their briefs say. A config that is not there
	// (not staged in this build) is said, not failed: then nothing reads it and the game is exactly as before the import.
	bool bConfigs[SCL::NumObjects];
	for (int32 I = 0; I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		bConfigs[I] = FPaths::FileExists(SCL::ConfigPath(O));
		if (!bConfigs[I])
		{
			Lines.Add(FString::Printf(TEXT("PASS caliche lift: Config/Props/caliche_lift/%s.json not in this build: %s stays as d312"), ConfigName(O), Name(O)));
			continue;
		}
		FString Error;
		const TSharedPtr<FJsonObject> J = SCL::ReadJson(O, Error);
		const FString Cvar = SCL::Str(J, TEXT("cvar"));
		Check(J.IsValid() && Cvar == FString(SCL::MasterName) + TEXT(".") + Name(O),
			J.IsValid() ? FString::Printf(TEXT("%s.json names its switch %s"), ConfigName(O), *Cvar) : Error);
	}
	auto Has = [&bConfigs](EObject O) { return bConfigs[int32(O)]; };
	// (wave 2: Canopy the deck, two columns, eight fixtures and lenses; Doors the front frame and leaf; Goods its 19 units, none placed;
	// Pumps the island, two dispensers, four hoses, four nozzles and eight pieces of kit)
	const struct { EObject O; int32 Parts; int32 Collide; } Expect[] = {
		{ EObject::Counter, 4, 1 }, { EObject::Gondola, 3, 3 }, { EObject::Cooler, 25, 5 }, { EObject::Tubes, 39, 0 },
		{ EObject::Canopy, 19, 3 }, { EObject::Doors, 2, 0 }, { EObject::Goods, 19, 0 }, { EObject::Pumps, 19, 3 },
		// (wave 5: the lift's 17 parts, none colliding: the old lift's part keeps the station's; the soda machine and its flap; the shop
		// kit's seven; the ice box's cabinet (colliding: no old part), two doors and its bags)
		{ EObject::CarLift, 17, 0 }, { EObject::SodaMachine, 2, 0 }, { EObject::ShopKit, 7, 0 }, { EObject::IceBox, 4, 1 },
		// (the bay kit's 12 placements and their 9 children, and 10 EastWing models; MODELS5 review: the 8 placements with a walk block
		// and the 5 floor EastWing models collide, the old part's collision off while they show)
		{ EObject::BayKit, 31, 13 },
		// (SIGNS-20261208, wave 6: the neon set's 15 pieces, none colliding; the shop front's frame, sash, transom and guard, the frame and
		// the sash colliding by their UCX; the station's signs' 16 placements (the pole, the air post and the tyre A-frame colliding), 18
		// price and 90 letter places and the 60 tile meshes they take)
		{ EObject::NeonSigns, 15, 0 }, { EObject::StoreFront, 4, 2 }, { EObject::StationSigns, 184, 3 } };
	for (const auto& E : Expect)
	{
		if (!Has(E.O)) continue;
		TArray<SCL::FPlace> Places;
		FString Error;
		const bool bRead = SCL::ReadPlaces(E.O, Places, Error);
		int32 NCollide = 0, NGlass = 0;
		bool bInShop = true;
		for (const SCL::FPlace& P : Places)
		{
			NCollide += P.bCollide ? 1 : 0;
			NGlass += P.Glass.IsEmpty() ? 0 : 1;
			// (SIGNS: the station's signs' tiles are in their folder's Tiles/)
			const bool bLiftName = P.Mesh.StartsWith(TEXT("SM_CalicheLift_")) || (E.O == EObject::StationSigns && P.Mesh.StartsWith(TEXT("Tiles/SM_CalicheLift_")));
			if (P.Role == SCL::FPlace::ERole::NeedOnly) { bInShop &= bLiftName; continue; }
			// the shop's box in three metres (x 7973..7983.5, floor 5.4 to ceiling 8.6, z 2066..2078); wave 2's on the station's site
			// (x 7960..7995, 4 to 10 m up, z 2040..2090: the forecourt, the canopy, the island)
			// (SIGNS: the pole sign's price tiles stand 10.4 m up, the goosenecks 10.2: the station's signs up to 13 m)
			bInShop &= IsWave2(E.O) || IsNew(E.O) ? P.Three.X > 7960.0 && P.Three.X < 7995.0 && P.Three.Y > 4.0 && P.Three.Y < (E.O == EObject::StationSigns ? 13.0 : 10.0) && P.Three.Z > 2040.0 && P.Three.Z < 2090.0
				: P.Three.X > 7973.0 && P.Three.X < 7983.5 && P.Three.Y > 5.4 && P.Three.Y < 8.6 && P.Three.Z > 2066.0 && P.Three.Z < 2078.0;
			bInShop &= bLiftName || (E.O == EObject::BayKit && P.Mesh.StartsWith(TEXT("/Game/EastWing/")));
		}
		Check(bRead && Places.Num() == E.Parts && NCollide == E.Collide && bInShop && (E.O != EObject::Tubes || NGlass == 26),
			bRead ? FString::Printf(TEXT("%s.json: %d lift parts (expected %d), %d with collision (%d), %d lamps, all SM_CalicheLift_* inside the shop"), ConfigName(E.O), Places.Num(), E.Parts, NCollide, E.Collide, NGlass) : Error);
	}
	// the cooler's doors and shelves composed on the case land where the modeller's own town metres say (an independent check of the axes)
	if (Has(EObject::Cooler))
	{
		FString Error;
		const TSharedPtr<FJsonObject> J = SCL::ReadJson(EObject::Cooler, Error);
		TArray<SCL::FPlace> Places;
		SCL::ReadPlaces(EObject::Cooler, Places, Error);
		TArray<FVector> Want;
		for (const TCHAR* Key : { TEXT("doors"), TEXT("shelves") })
			for (const TSharedPtr<FJsonObject>& E : SCL::Objs(SCL::Obj(J, Key), TEXT("instances")))
			{
				FVector Town;
				if (SCL::Vec(E, FCString::Strcmp(Key, TEXT("doors")) == 0 ? TEXT("hinge_town_m") : TEXT("at_town_m"), Town)) Want.Add(Town + FVector(8000, 0, 0));
			}
		double Worst = Want.Num() == 24 && Places.Num() == 25 ? 0.0 : 1e9;
		for (int32 K = 0; K < Want.Num() && K + 1 < Places.Num(); ++K) Worst = FMath::Max(Worst, FVector::Distance(Places[K + 1].Three, Want[K]));
		Check(Worst < .002, FString::Printf(TEXT("cooler: 4 doors and 20 shelves on the case (yaw %s) within %.1f mm of their town metres"), Places.Num() ? *FString::SanitizeFloat(Places[0].World.Rotator().Yaw) : TEXT("?"), Worst * 1000.0));
	}
	// the stock display: the plan's decks on gondola C's east cap (StockDisplay, S47MidnightStation.cpp: .12, .44, .76 over the floor, aim x 7977.62)
	if (Has(EObject::Gondola))
	{
		FString Error;
		const TSharedPtr<FJsonObject> Sd = SCL::Obj(SCL::ReadJson(EObject::Gondola, Error), TEXT("stock_display"));
		double H[3] = { 0, 0, 0 };
		const bool bH = SCL::Nums(Sd, TEXT("heights_over_floor"), 3, H);
		Check(bH && FMath::IsNearlyEqual(H[0], .12, .005) && FMath::IsNearlyEqual(H[1], .44, .005) && FMath::IsNearlyEqual(H[2], .76, .005)
			&& FMath::IsNearlyEqual(SCL::Num(Sd, TEXT("aim_x_three_world"), 0), 7977.62, .005),
			FString::Printf(TEXT("gondola C's east cap keeps the stock display's decks (%.3f, %.3f, %.3f; the plan .12, .44, .76) and its aim at x %.3f"), H[0], H[1], H[2], SCL::Num(Sd, TEXT("aim_x_three_world"), 0)));

		// the marks on the caps (pure, from gondola.json): every Night Shift mark on the three east caps finds a deck within 15 cm on
		// the cap over its aim; its holder's back is on that deck's price strip (the strip's front recomputed here from the grid and the
		// cap's nose); a half-width tag sits on a facing's centre and every tag on its deck; the grocery decks do not move
		const TSharedPtr<FJsonObject> Grid = SCL::Obj(SCL::ReadJson(EObject::Gondola, Error), TEXT("facing_grid"));
		const double ShelfOut = SCL::Num(SCL::Obj(Grid, TEXT("price_strip")), TEXT("in_front_of_facing_line_shelf"), -1);
		const double W = SCL::Num(Grid, TEXT("facing_width"), -1);
		const struct { double Z, Across, Old, Half; } Marks[] = {
			{ 2072.95, 0, .76, .14 }, { 2072.95, 0, .44, .14 }, { 2072.95, 0, .12, .14 },                   // grocery (StockDisplay)
			{ 2070.85, 0, .76, .14 }, { 2070.85, 0, .44, .14 }, { 2070.85, 0, .12, .14 },                   // snacks
			{ 2068.75, 0, .12, .14 }, { 2068.75, -.21, .76, .09 }, { 2068.75, .21, .76, .09 }, { 2068.75, -.21, .44, .09 }, { 2068.75, .21, .44, .09 } }; // motor
		int32 NFit = 0;
		bool bStrip = true, bCentre = true, bOnDeck = true, bGrocery = true, bNear = true;
		FString Said;
		for (int32 K = 0; K < UE_ARRAY_COUNT(Marks); ++K)
		{
			const auto& Mk = Marks[K];
			FShelfFit F;
			if (!FitGondolaCap(Mk.Z, Mk.Across, Mk.Old, Mk.Half, F)) continue;
			++NFit;
			bNear &= FMath::Abs(F.DeckUp - Mk.Old) < .15;
			const bool bBase = F.Deck.EndsWith(TEXT("-L0"));
			bStrip &= bBase ? FMath::IsNearlyEqual(F.HolderX - .0065, SCL::Num(SCL::Obj(SCL::ReadJson(EObject::Gondola, Error), TEXT("stock_display")), TEXT("cap_base_front_x_town"), 0) + 8000.0, 1e-6)
				: FMath::IsNearlyEqual(F.HolderX - .0065 - F.FrontX, ShelfOut, 1e-9);
			bCentre &= Mk.Across == 0.0 || FMath::IsNearlyEqual(F.AlongFacings - FMath::FloorToDouble(F.AlongFacings), .5, 1e-6);
			bOnDeck &= F.AlongFacings * W >= Mk.Half - 1e-6 && (F.DeckFacings - F.AlongFacings) * W >= Mk.Half - 1e-6 && FMath::Abs(F.Across - Mk.Across) < .2;
			bGrocery &= K > 2 || (F.DeckUp == Mk.Old && F.Across == 0.0);
			Said += FString::Printf(TEXT("%s%.2f->%s %.2f%+.3f"), Said.IsEmpty() ? TEXT("") : TEXT(", "), Mk.Old, *F.Deck, F.DeckUp, F.Across - Mk.Across);
		}
		Check(NFit == UE_ARRAY_COUNT(Marks) && bNear && bStrip && bCentre && bOnDeck && bGrocery && W > 0 && ShelfOut > 0,
			FString::Printf(TEXT("stock marks on the modelled caps: %d of %d fit (%s); holders on the strips, tags on facings and decks, the grocery unmoved"), NFit, int32(UE_ARRAY_COUNT(Marks)), *Said));
	}
	if (Has(EObject::Cooler))
	{
		// the cooler's mark (pure, from cooler_wall.json): on a wire shelf within 20 cm of the old deck, centred on one door's shelf,
		// its holder and tag (to +1 cm) inside the door's glass, the goods' fronts behind the holder
		FString Error;
		const TSharedPtr<FJsonObject> J = SCL::ReadJson(EObject::Cooler, Error);
		FShelfFit F;
		const bool bFit = FitCooler(2069.70, 0, .985, F);
		double Glass = 1e9;
		for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Obj(J, TEXT("doors")), TEXT("instances")))
		{
			FVector Town;
			if (SCL::Vec(D, TEXT("hinge_town_m"), Town)) Glass = FMath::Min(Glass, Town.X + 8000.0 - SCL::Num(SCL::Obj(SCL::Obj(J, TEXT("doors")), TEXT("blade_m")), TEXT("thickness"), 1.0));
		}
		bool bOneShelf = false;
		for (const TSharedPtr<FJsonObject>& E : SCL::Objs(SCL::Obj(J, TEXT("shelves")), TEXT("instances")))
		{
			FVector Town;
			if (SCL::Vec(E, TEXT("at_town_m"), Town)) bOneShelf |= FMath::IsNearlyEqual(Town.Z, 2069.70 + F.Across, 1e-6) && FMath::IsNearlyEqual(Town.Y - 5.4455, F.DeckUp, 1e-6);
		}
		Check(bFit && FMath::Abs(F.DeckUp - .985) < .2 && bOneShelf && F.HolderX + .010 < Glass && F.FrontX < F.HolderX - .0065,
			bFit ? FString::Printf(TEXT("cooler mark: %s at %.2f (old .985), across %+.4f, holder x %.4f and tag %.4f inside the glass (%.4f), goods' fronts at %.4f"),
				*F.Deck, F.DeckUp, F.Across, F.HolderX, F.HolderX + .010, Glass, F.FrontX) : FString(TEXT("cooler mark: no wire shelf fits")));
	}
	if (Has(EObject::Gondola))
	{
		// the L-11 channels: the gondolas' walk rects take the cap and side channels, not the cooler's or the south rack's
		Check(OnGondola(FVector(-5.6296, 1.9875, 3.4225), FVector(-5.6296, 1.9875, 4.2625)) && OnGondola(FVector(-7.7341, 1.6105, 3.358), FVector(-5.9641, 1.6105, 3.358))
			&& !OnGondola(FVector(-9.7196, 1.9475, 6.8225), FVector(-9.7196, 1.9475, 9.9)) && !OnGondola(FVector(-6.3641, 1.9275, 1.697), FVector(-5.1241, 1.9275, 1.697)),
			TEXT("L-11 channels: a cap's and a side's on the gondolas, the west wall's and the south rack's not"));
	}
	// ---- wave 2 ----
	if (Has(EObject::Pumps))
	{
		// the pumps: the REGULAR pump's five parts (dispenser, two hoses, two nozzles) are the ones a _NoRegularPump station leaves out;
		// the second pump takes the DIESEL pair by slot name; the hoses and nozzles say their side
		TArray<SCL::FPlace> Places;
		FString Error;
		SCL::ReadPlaces(EObject::Pumps, Places, Error);
		int32 NRegular = 0, NDiesel = 0, NSides = 0;
		for (const SCL::FPlace& P : Places)
		{
			NRegular += P.bRegular ? 1 : 0;
			for (const TPair<FName, FString>& M : P.Materials) NDiesel += M.Value.EndsWith(TEXT("Diesel")) ? 1 : 0;
			NSides += P.Role == SCL::FPlace::ERole::Hose && (P.HoseSide == 1 || P.HoseSide == -1) ? 1 : 0;
		}
		Check(NRegular == 5 && NDiesel == 2 && NSides == 8, FString::Printf(TEXT("pumps: %d REGULAR parts (5), %d DIESEL materials (2), %d hoses and nozzles with a side (8)"), NRegular, NDiesel, NSides));
	}
	if (Has(EObject::Doors))
	{
		// the back-room doors: each of the code's seven has its leaf and frame, and its yaws from the code's own numbers (DoorYaw) are
		// the modeller's (doors.json closed_yaw_ue and open_yaw_ue): the table is S47MidnightBackrooms' Doors[] (hinge, swing, along x)
		const struct { int32 Hinge, Swing; bool bAlongX; } Code[] = { { 1, -1, false }, { 1, -1, false }, { -1, -1, false }, { -1, -1, false }, { 1, -1, false }, { -1, -1, false }, { -1, 1, true } };
		int32 NOk = 0;
		FString Said;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Code); ++I)
		{
			FString Leaf, Frame;
			const bool bMeshes = DoorMeshes(I, Leaf, Frame);
			double Closed = 1e9, Open = 1e9;
			for (const TSharedPtr<FJsonObject>& D : SCL::Objs(SCL::Config(EObject::Doors), TEXT("instances")))
			{
				double Index = -1;
				if (D.IsValid() && D->TryGetNumberField(TEXT("index"), Index) && int32(Index) == I) { Closed = SCL::Num(D, TEXT("closed_yaw_ue"), 1e9); Open = SCL::Num(D, TEXT("open_yaw_ue"), 1e9); }
			}
			const bool bDoorYaw = FMath::IsNearlyEqual(DoorYaw(Code[I].bAlongX, Code[I].Hinge, Code[I].Swing, false), Closed, 1e-6)
				&& FMath::IsNearlyEqual(DoorYaw(Code[I].bAlongX, Code[I].Hinge, Code[I].Swing, true), Open, 1e-6);
			NOk += bMeshes && bDoorYaw ? 1 : 0;
			if (!(bMeshes && bDoorYaw)) Said += FString::Printf(TEXT(" door %d (%s, closed %.0f open %.0f)"), I, *Leaf, Closed, Open);
		}
		Check(NOk == UE_ARRAY_COUNT(Code), FString::Printf(TEXT("doors: %d of 7 back-room doors have a leaf and frame and the modeller's yaws%s"), NOk, *Said));
	}
	if (Has(EObject::Goods) && Has(EObject::Gondola) && Has(EObject::Cooler))
	{
		// the goods' layout (pure, from goods.json, gondola.json and cooler_wall.json): every section facing's capacity on its modelled
		// deck or shelf, each unit inside its facing's span (whole deck, or the half its mark is on), its depth and the clear height; the
		// same seed the same slots; turned and shifted a little (not machine-neat); another seed another order
		struct FCase { double Z, Across, Old; const TCHAR* Product; int32 Capacity; bool bCooler; };
		const FCase Cases[] = {
			{ 2070.85, 0, .76, TEXT("Peanuts"), 4, false }, { 2070.85, 0, .44, TEXT("Sunflower seeds"), 4, false }, { 2070.85, 0, .12, TEXT("Mint gum"), 6, false },
			{ 2068.75, 0, .12, TEXT("Motor oil"), 3, false }, { 2068.75, -.21, .76, TEXT("Spark plug"), 4, false }, { 2068.75, .21, .76, TEXT("Lamp fuse"), 4, false },
			{ 2068.75, -.21, .44, TEXT("Cooling hose tape"), 3, false }, { 2068.75, .21, .44, TEXT("Flashlight bulb"), 4, false },
			{ 2072.95, 0, .76, TEXT("Cola"), 3, false }, { 2072.95, 0, .44, TEXT("Chile crackers"), 3, false }, { 2072.95, 0, .12, TEXT("AA batteries"), 3, false },
			{ 2069.70, 0, .985, TEXT("Orange soda"), 6, true } };
		int32 NOk = 0, NTurned = 0, NUnits = 0;
		bool bSame = true, bOther = false;
		FString Said;
		for (int32 K = 0; K < UE_ARRAY_COUNT(Cases); ++K)
		{
			const FCase& Cs = Cases[K];
			const bool bHalf = Cs.Across != 0.0;
			FShelfFit Fit;
			const bool bFit = Cs.bCooler ? FitCooler(Cs.Z, Cs.Across, Cs.Old, Fit) : FitGondolaCap(Cs.Z, Cs.Across, Cs.Old, bHalf ? .09 : .14, Fit);
			const FString Unit = GoodsUnitFor(Cs.Product, Cs.bCooler);
			TArray<FGoodsSlot> Slots, Again, Other;
			FString Why;
			SCL::FUnit U;
			const uint32 Seed = 1986u + uint32(K) * 7919u;
			const bool bSlots = bFit && SCL::UnitOf(Unit, U) && GoodsSlots(Unit, Cs.bCooler, Fit, bHalf, Cs.Capacity, Seed, Slots, Why);
			GoodsSlots(Unit, Cs.bCooler, Fit, bHalf, Cs.Capacity, Seed, Again, Why);
			GoodsSlots(Unit, Cs.bCooler, Fit, bHalf, Cs.Capacity, Seed + 1u, Other, Why);
			const int32 SpanCols = bHalf && !Cs.bCooler ? Fit.Columns / 2 : Fit.Columns;
			const int32 SpanStart = bHalf && !Cs.bCooler && Fit.AlongFacings >= Fit.Columns * .5 ? Fit.Columns - SpanCols : 0;
			const double Clear = SCL::ClearOver(Fit, Cs.bCooler);
			const FVector OutUE = S47Three::DirToUE(Fit.Out3);
			const double Facing = FMath::RadiansToDegrees(FMath::Atan2(OutUE.Y, OutUE.X)) - 90.0;
			bool bInside = bSlots && Slots.Num() == Cs.Capacity;
			for (int32 I = 0; bSlots && I < Slots.Num(); ++I)
			{
				const FGoodsSlot& G = Slots[I];
				double HalfAlong = 0, HalfDeep = 0;
				SCL::HalfExtents(U, G.YawUE - Facing, HalfAlong, HalfDeep);
				const FVector Rel = G.Three - Fit.Origin3;
				const double Along = FVector::DotProduct(Rel, Fit.Along3), Deep = -FVector::DotProduct(Rel, Fit.Out3);
				bInside &= Along - HalfAlong >= SpanStart * Fit.Pitch - 1e-6 && Along + HalfAlong <= (SpanStart + SpanCols) * Fit.Pitch + 1e-6
					&& Deep - HalfDeep >= -1e-6 && Deep + HalfDeep <= Fit.Depth + .002 && Rel.Y + U.H <= Clear + 1e-6;
				NTurned += FMath::Abs(G.YawUE - Facing) > .05 ? 1 : 0;
				bSame &= Again.IsValidIndex(I) && Again[I].Three.Equals(G.Three, 1e-9) && Again[I].YawUE == G.YawUE;
				bOther |= !Other.IsValidIndex(I) || !Other[I].Three.Equals(G.Three, 1e-6);
				++NUnits;
			}
			NOk += bInside ? 1 : 0;
			if (!bInside) Said += FString::Printf(TEXT(" %s (%s on %s: %d of %d%s%s)"), Cs.Product, *Unit, *Fit.Deck, Slots.Num(), Cs.Capacity, Why.IsEmpty() ? TEXT("") : TEXT(", "), *Why);
		}
		Check(NOk == UE_ARRAY_COUNT(Cases) && bSame && bOther && NTurned * 2 > NUnits,
			FString::Printf(TEXT("goods layout: %d of %d section facings drawn to capacity inside their facings, depth and clear height (%d units, %d turned off square); the same seed the same slots %s, another seed another order %s%s"),
				NOk, int32(UE_ARRAY_COUNT(Cases)), NUnits, NTurned, bSame ? TEXT("yes") : TEXT("NO"), bOther ? TEXT("yes") : TEXT("NO"), *Said));
		// the units the game sells have a unit; a section's carton its mesh in goods.json
		bool bCartons = true;
		for (const TCHAR* Label : { TEXT("GROCERY"), TEXT("SNACKS"), TEXT("MOTOR"), TEXT("COOLER"), TEXT("TRAVEL") })
		{
			bool bFound = false;
			for (const TSharedPtr<FJsonObject>& C : SCL::Objs(SCL::Config(EObject::Goods), TEXT("cartons"))) bFound |= SCL::Str(C, TEXT("mesh")) == GoodsCartonFor(Label);
			bCartons &= bFound;
		}
		Check(bCartons && GoodsCartonFor(TEXT("SNACKS")) == TEXT("SM_CalicheLift_Goods_Carton_Snacks") && GoodsUnitFor(TEXT("Orange soda"), true) == TEXT("OrangeSodaBottle")
			&& GoodsUnitFor(TEXT("Orange soda"), false) == TEXT("OrangeSodaCan") && GoodsUnitFor(TEXT("Coffee"), false).IsEmpty(),
			TEXT("goods: each section's carton is in goods.json; orange soda the bottle in the cooler and the can elsewhere; coffee has no unit"));
	}
	// ---- wave 5 (MODELS5) ----
	if (Has(EObject::CarLift))
	{
		// the arms' math (pure) against the modeller's own two poses in car_lift.json: home (20, 160, -160, -20, no extension) and the El
		// Alamo's assumed points (1.10 along, 0.68 across): each arm's yaw within 0.05 degrees and extension within 1 mm (an independent
		// check of the lift frame's axes and the yaw's sign)
		const TSharedPtr<FJsonObject> Poses = SCL::Obj(SCL::Config(EObject::CarLift), TEXT("poses"));
		const TCHAR* Ids[] = { TEXT("AE"), TEXT("AW"), TEXT("BW"), TEXT("BE") };
		int32 NPose = 0;
		FString PoseSaid;
		for (const TCHAR* Pose : { TEXT("home"), TEXT("car_el_alamo_78") })
			for (int32 K = 0; K < 4; ++K)
			{
				const TSharedPtr<FJsonObject> Arm = SCL::Obj(SCL::Obj(SCL::Obj(Poses, Pose), TEXT("arms")), Ids[K]);
				double Pad[2] = { 0, 0 };
				if (!SCL::Nums(Arm, TEXT("pad_centre_lift_xy"), 2, Pad)) continue;
				const FVector2D Target = FString(Pose) == TEXT("home") ? SCL::ArmPin[K] + SCL::PadReach0 * FVector2D(FMath::Cos(FMath::DegreesToRadians(SCL::ArmHomeYaw[K])), -FMath::Sin(FMath::DegreesToRadians(SCL::ArmHomeYaw[K]))) : FVector2D(Pad[0], Pad[1]);
				const SCL::FArmPose A = SCL::ArmTo(K, Target);
				const bool bPoseOk = FMath::Abs(FMath::UnwindDegrees(A.YawUE - SCL::Num(Arm, TEXT("yaw_ue_deg"), 1e9))) < .05 && FMath::Abs(A.Ext - SCL::Num(Arm, TEXT("ext_m"), 1e9)) < .001
					&& FVector2D::Distance(Target, FVector2D(Pad[0], Pad[1])) < .002 && A.bReach;
				NPose += bPoseOk ? 1 : 0;
				if (!bPoseOk) PoseSaid += FString::Printf(TEXT(" %s %s (yaw %.2f ext %.3f)"), Pose, Ids[K], A.YawUE, A.Ext);
			}
		Check(NPose == 8, FString::Printf(TEXT("car lift: %d of 8 arm poses (home and the El Alamo's points) as car_lift.json's yaws, extensions and pad centres%s"), NPose, *PoseSaid));
		// the car's points (pure): CarPoint's signs put AE east and north, the reach rule's numbers, and a raised car's underside over a walker
		const FVector2D AE = SCL::CarPoint(0, 1.1, .68), BW = SCL::CarPoint(2, 1.1, .68);
		Check(AE.Equals(FVector2D(1.1, .68)) && BW.Equals(FVector2D(-1.1, -.68)) && FMath::IsNearlyEqual(CarLiftReach(1.1, .68), FMath::Sqrt(.91 * .91 + 1.045 * 1.045), 1e-9)
			&& SCL::BayFloor + SCL::RaiseMax + SCL::PadTop > SCL::BayFloor + 1.90,
			TEXT("car lift: the arms take the car's points AE (+a,+b), AW, BW (-a,-b), BE; the reach rule hypot(a - .19, 1.725 - b); at a raise of 1.80 the pads are 1.94 m up (a walker goes under)"));
		// the plan (pure): never Night Shift's first night, the same key the same plan, about a third of the nights and days with a car,
		// every car a car of the set
		int32 NCar = 0;
		bool bSame = true, bInSet = true;
		for (int32 N = 1; N <= 60; ++N)
		{
			const FCarLiftPlan P = CarLiftPlan(N, N % 2 == 0), Q = CarLiftPlan(N, N % 2 == 0);
			bSame &= P.Car == Q.Car && P.Raise == Q.Raise;
			bInSet &= P.Car == INDEX_NONE ? P.Raise == 0.0 : CarLiftCars().IsValidIndex(P.Car) && P.Raise == SCL::RaiseMax;
			NCar += P.Car != INDEX_NONE ? 1 : 0;
		}
		Check(CarLiftPlan(1, true).Car == INDEX_NONE && CarLiftPlan(0, false).Car == INDEX_NONE && bSame && bInSet && NCar >= 10 && NCar <= 30,
			FString::Printf(TEXT("car lift plan: night 1 clean, the same night the same car, %d of 60 nights and days with a car raised 1.80 m, every car one of the game's %d"), NCar, CarLiftCars().Num()));
	}
	if (Has(EObject::IceBox))
	{
		// the ice box's place against the walk routes (ice_box.json clear_of): its block and its doors' swing (0.65 m out) clear of the
		// customers' DoorOutside, the pest lane and the watcher's spot by at least 0.5 m; the left door's handle goes out (+X) and north as it
		// opens (the sign of its hinge turn), the right's out and south
		const FBox2D Swing(FVector2D(7983.00, 2068.315), FVector2D(7984.45, 2069.685));
		double Clear = 1e9;
		for (const FVector2D& Spot : { FVector2D(7984.8, 2067.2), FVector2D(7985.12, 2068.65), FVector2D(7985.4, 2070.4) })
			Clear = FMath::Min(Clear, FMath::Sqrt(Swing.ComputeSquaredDistanceToPoint(Spot)));
		TArray<SCL::FPlace> Places;
		FString Error;
		SCL::ReadPlaces(EObject::IceBox, Places, Error);
		bool bOut = true;
		int32 NDoors = 0;
		for (const SCL::FPlace& P : Places)
		{
			if (P.Role != SCL::FPlace::ERole::IceDoor) continue;
			++NDoors;
			SCL::FPart Part; Part.World = P.World; Part.Index = P.Index;
			const FVector Local = SCL::IceHandleLocal(Part);
			const double Sign = P.Index == 0 ? 1.0 : -1.0;
			const FTransform Open(FQuat(P.World.GetRotation().RotateVector(SCL::IceAxis), FMath::DegreesToRadians(Sign * 90.0)) * P.World.GetRotation(), P.World.GetLocation());
			const FVector Shut3 = S47Three::ToThree(P.World.TransformPosition(Local)), Open3 = S47Three::ToThree(Open.TransformPosition(Local));
			bOut &= !Local.IsNearlyZero() && Open3.X > Shut3.X + .2 && (P.Index == 0 ? Open3.Z > Shut3.Z : Open3.Z < Shut3.Z);
		}
		Check(Clear >= .5 && NDoors == 2 && bOut && IceFixtureBase > 200,
			FString::Printf(TEXT("ice box: its block and doors' swing %.2f m clear of DoorOutside, the pest lane and the watcher's spot; both doors open out and away from each other; its fixtures (%d, %d) above the staff room's spots"), Clear, IceFixtureBase, IceFixtureBase + 1));
	}
	if (Has(EObject::BayKit))
	{
		// the bay kit (pure, bay_kit.json): its walk blocks inside the bay (X 7973.2..7982.4, Z 2078.22..2087.78) and clear of the marks the
		// routes keep (Cover 7974.18/2085.51, the bell and first aid stand Z 2085.89 at x 7978.1, the breaker's 7981.55/2080.32, the gate's
		// Bay mark, door 6's opening Z 2083.855..2085.105 by 0.3 m), and no two of the modelled pieces' blocks overlapping
		TArray<SCL::FPlace> Places;
		FString Error;
		const bool bRead = SCL::ReadPlaces(EObject::BayKit, Places, Error);
		int32 NBlocks = 0, NEw = 0, NHung = 0;
		bool bInBay = true, bClear = true, bApart = true;
		TArray<FBox2D> Boxes;
		for (const SCL::FPlace& P : Places)
		{
			NEw += P.Role == SCL::FPlace::ERole::EastWing ? 1 : 0;
			NHung += P.Role == SCL::FPlace::ERole::PegHung ? 1 : 0;
			if (!P.bBlock || P.Role == SCL::FPlace::ERole::EastWing) continue;
			++NBlocks;
			bInBay &= P.Block.Min.X >= 7973.2 - .01 && P.Block.Max.X <= 7982.4 + .01 && P.Block.Min.Y >= 2078.22 && P.Block.Max.Y <= 2087.78 + .01;
			for (const FVector2D& Mark : { FVector2D(7974.18, 2085.51), FVector2D(7978.1, 2085.89), FVector2D(7981.55, 2080.32) })
				bClear &= FMath::Sqrt(P.Block.ComputeSquaredDistanceToPoint(Mark)) >= .25;
			bClear &= !(P.Block.Min.X < 7973.2 + .3 && P.Block.Max.Y > 2083.855 && P.Block.Min.Y < 2085.105);
			bClear &= SCL::BayKitClash(P.Block, {}).IsEmpty(); // (MODELS5 review: the same keeps the fit uses for the EastWing models)
			for (const FBox2D& O : Boxes) bApart &= !O.Intersect(P.Block) || (O.Overlap(P.Block).GetArea() < 1e-4);
			Boxes.Add(P.Block);
		}
		Check(bRead && NBlocks == 8 && NEw == 10 && NHung == 3 && bInBay && bClear && bApart,
			FString::Printf(TEXT("bay kit: %d walk blocks (8) inside the bay, clear of Cover, the bell and first-aid stand, the breaker, door 6, the north lane, the north-east corner, the gate and the workshop locker bank, none overlapping; %d EastWing models (10), %d pieces hung on the boards (3)"), NBlocks, NEw, NHung));
		// MODELS5 review: the EastWing models as fitted in this run (their bounds, at runtime): every block clear of the keeps and of each other
		const SCL::FBaked& Built = SCL::State().Baked[int32(EObject::BayKit)];
		if (Built.bBuilt && Built.bLiftOk)
		{
			TArray<TPair<FString, FBox2D>> All;
			for (const SCL::FPart& P : Built.Parts) if (P.C.IsValid() && P.bBlock) All.Add({ SCL::PartName(P), P.Block });
			int32 NEwBlocks = 0, NEwPlaced = 0;
			FString Clashes;
			for (int32 I = 0; I < All.Num(); ++I)
			{
				TArray<TPair<FString, FBox2D>> Others = All;
				Others.RemoveAt(I);
				const FString Clash = SCL::BayKitClash(All[I].Value, Others);
				if (!Clash.IsEmpty()) Clashes += FString::Printf(TEXT(" %s in %s;"), *All[I].Key, *Clash);
			}
			for (const SCL::FPart& P : Built.Parts) if (P.Role == SCL::FPlace::ERole::EastWing && P.C.IsValid()) { ++NEwPlaced; NEwBlocks += P.bBlock ? 1 : 0; }
			Check(Clashes.IsEmpty(), FString::Printf(TEXT("bay kit as fitted: %d blocks (%d of them EastWing models, %d EastWing models placed) clear of the route marks and each other%s"), All.Num(), NEwBlocks, NEwPlaced, *Clashes));
		}
		else Lines.Add(TEXT("PASS caliche lift: bay kit as fitted: not built in this run (each EastWing block is checked and logged at its fit)"));
	}
	if (Has(EObject::ShopKit))
	{
		// the shop kit takes only what the strip pass took: every placement that needs the strip lies in one of its three boxes (to 5 cm)
		TArray<SCL::FPlace> Places;
		FString Error;
		const bool bRead = SCL::ReadPlaces(EObject::ShopKit, Places, Error);
		int32 NIn = 0, NFire = 0;
		for (const SCL::FPlace& P : Places)
		{
			// (MODELS5 review: the fire kit stands on the east wall, away from its old place: the old part shows the station's own there)
			if (P.Role == SCL::FPlace::ERole::FireKit)
			{
				++NFire;
				NIn += P.Three.Z > 2075.25 && P.Three.Z < 2077.30 && P.Three.X > 7982.6 && P.Three.X < 7983.2 ? 1 : 0;
				continue;
			}
			for (const TSharedPtr<FJsonObject>& Row : SCL::Objs(SCL::Config(EObject::ShopKit), TEXT("strip")))
			{
				const TSharedPtr<FJsonObject> Bx = SCL::Obj(Row, TEXT("box_three_world_m"));
				double X[2], Y[2], Z[2];
				if (SCL::Nums(Bx, TEXT("x"), 2, X) && SCL::Nums(Bx, TEXT("y"), 2, Y) && SCL::Nums(Bx, TEXT("z"), 2, Z)
					&& P.Three.X > X[0] - .05 && P.Three.X < X[1] + .05 && P.Three.Y > Y[0] - .05 && P.Three.Y < Y[1] + .05 && P.Three.Z > Z[0] - .05 && P.Three.Z < Z[1] + .05) { ++NIn; break; }
			}
		}
		Check(bRead && NIn == Places.Num() && NFire == 3, FString::Printf(TEXT("shop kit: %d of %d placements where they belong: the bucket inside the strip's box, the extinguisher, bracket and FIRE sign (%d of 3) on the east wall's free stretch (z 2075.25..2077.30), clear of the supply rack on the north wall"), NIn, Places.Num(), NFire));
	}
	// SIGNS review, pure: a station stripped before wave 6 (no SM_CalicheOld_StoreFront or _StationSigns imported) still opens on the
	// stripped mesh and shows the 12 older baked sets; any of their own old parts missing still keeps the full station
	{
		const FString Base = TEXT("SM_CalicheBackyard");
		const FString OptA = SCL::OldPartPath(EObject::StoreFront), OptB = SCL::OldPartPath(EObject::StationSigns);
		TArray<FString> Missing;
		StripMissing(Base, [&](const FString& P) { return P != OptA && P != OptB; }, Missing);
		int32 Older = 0, Builds = 0;
		bool bOthers = true;
		for (int32 I = 0; I < SCL::NumObjects; ++I)
		{
			const EObject O = EObject(I);
			if (!IsBaked(O) || OptionalOld(O)) continue;
			++Older;
			Builds += WaitsForOld(O, true, -1) ? 0 : 1;
			TArray<FString> One;
			const FString Own = SCL::OldPartPath(O);
			StripMissing(Base, [&](const FString& P) { return P != Own; }, One);
			bOthers &= One.Num() == 1 && One[0] == Own;
		}
		const bool bOpt = OptionalOld(EObject::StoreFront) && OptionalOld(EObject::StationSigns) && IsBaked(EObject::StoreFront) && IsBaked(EObject::StationSigns);
		bool bGuard = true;
		for (const EObject O : { EObject::StoreFront, EObject::StationSigns })
			bGuard &= !WaitsForOld(O, false, 0) && !WaitsForOld(O, true, 0) && WaitsForOld(O, false, 1) && WaitsForOld(O, true, 1) && WaitsForOld(O, false, -1);
		Check(Missing.IsEmpty() && Older == 12 && Builds == 12 && bOthers && bOpt && bGuard,
			FString::Printf(TEXT("signs: with SM_CalicheOld_StoreFront and _StationSigns not imported the stripped station still opens (%s) and the %d older baked sets build (%d); "
				"each of their own old parts still holds it back; the two build only where the trace finds the stripped mesh clear of their old faces"),
				Missing.IsEmpty() ? TEXT("nothing waited for") : *FString::Join(Missing, TEXT(", ")), Older, Builds));
	}
	// SIGNS-20261208 (wave 6), pure: the switches' truth table, the 47 rule, the board's lines, the words the game says
	{
		bool bTruth = true;
		for (int32 I = 0; I < 8; ++I)
		{
			const bool bNeon = (I & 1) != 0, bWin = (I & 2) != 0, bStore = (I & 4) != 0;
			bTruth &= NeonSignShows(bNeon, bWin, bStore) == (bNeon && (!bWin || bStore));
		}
		bTruth &= OldPoleShows(false) && !OldPoleShows(true);
		Check(bTruth, TEXT("signs: a neon sign shows with .NeonSigns, a window sign only with .StoreFront too (none at 0); the old pole sign's faces and red lights exactly while the new one does not show"));
		// the 47 rule: every price step and board, in both modes, over two months of days and nights; and the rule itself catches 47
		bool bDigits = true, bFit = true, bWords = true, bSame = true;
		TArray<FString> Bad;
		const TCHAR* Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"),
			TEXT("abduct"), TEXT("cable"), TEXT("thermos"),
			// (real brands: no real gas, beer, smoke, soda, tyre or card names on a sign)
			TEXT("texaco"), TEXT("exxon"), TEXT("mobil"), TEXT("chevron"), TEXT("shell"), TEXT("gulf"), TEXT("conoco"), TEXT("phillips"), TEXT("amoco"), TEXT("sunoco"),
			TEXT("citgo"), TEXT("sinclair"), TEXT("coke"), TEXT("coca"), TEXT("pepsi"), TEXT("budweiser"), TEXT("coors"), TEXT("miller"), TEXT("schlitz"), TEXT("marlboro"),
			TEXT("camel"), TEXT("winston"), TEXT("goodyear"), TEXT("firestone"), TEXT("michelin"), TEXT("visa"), TEXT("mastercard"), TEXT("kodak"), TEXT("zippo") };
		auto Clean = [&Banned, &Bad](const FString& Text)
		{
			const FString Low = Text.ToLower(), Tight = Low.Replace(TEXT(" "), TEXT(""));
			bool b = !Low.Contains(TEXT("47")) && !Tight.Contains(TEXT("47"));
			for (const TCHAR* W : Banned) b &= !Low.Contains(W) && !Tight.Contains(W);
			if (!b) Bad.AddUnique(Text);
			return b;
		};
		for (const bool bShift : { false, true })
			for (int32 D = 0; D <= 60; ++D)
			{
				int32 Cents[3];
				FString PriceRows[3], Board[3];
				PoleSignPrices(D, bShift, Cents);
				PriceTiles(Cents, PriceRows);
				ReaderBoard(D, bShift, Board);
				bDigits &= DigitsOk({ PriceRows[0], PriceRows[1], PriceRows[2] }) && DigitsOk({ Centred(Board[0]), Centred(Board[1]), Centred(Board[2]) });
				for (int32 K = 0; K < 3; ++K)
				{
					bDigits &= Cents[K] > 50 && Cents[K] < 100 && PriceRows[K].Len() == 3 && PriceRows[K][0] == TEXT(' ');
					bFit &= Board[K].Len() <= 15 && Centred(Board[K]).Len() == 15 && Centred(Board[K]).TrimStartAndEnd() == Board[K].TrimStartAndEnd();
					for (const TCHAR Ch : Board[K]) bFit &= !SCL::TileSuffix(Ch, false).IsEmpty() && Ch != TEXT('\0');
					for (const TCHAR Ch : PriceRows[K]) bFit &= !SCL::TileSuffix(Ch, true).IsEmpty();
					bWords &= Clean(Board[K]);
				}
			}
		// the first day is the modeller's default (89 / 94 / 92, HOT COFFEE 35 cents), the same as the pumps' 89.9
		{
			int32 Cents[3];
			FString Board[3];
			PoleSignPrices(1, false, Cents);
			ReaderBoard(1, false, Board);
			bSame = Cents[0] == 89 && Cents[1] == 94 && Cents[2] == 92 && Centred(Board[0]) == FString(TEXT(" HOT COFFEE 35\u00A2")) && Centred(Board[1]) == TEXT(" ICE  COLD  POP") && Centred(Board[2]) == TEXT("CLEAN RESTROOMS");
		}
		const bool bRuleBites = !DigitsOk({ TEXT(" 47") }) && !DigitsOk({ TEXT(" 94"), TEXT(" 97") }) && !DigitsOk({ TEXT("4"), TEXT("7") }) && DigitsOk({ TEXT(" 74"), TEXT(" 89") });
		Check(bDigits && bRuleBites, TEXT("signs: no price step and no board, in either mode over 60 days and nights, reads 4 then 7 in a row or 4 over 7 in a column (the rule itself catches 47, 94 over 97, 4 over 7)"));
		Check(bFit && bSame, FString::Printf(TEXT("signs: every board line fits its 15 places centred, only the letter atlas's characters, the prices three tiles (blank first under a dollar); the first day the modeller's default (%d boards)"), SCL::NumBoards));
		// the words the game says about the sign and the pumps, whichever shows (the new sign's for every board)
		bWords &= Clean(TEXT("GAS. DIESEL. No brand, just the words.")) && Clean(TEXT("MESA, in a red ring. REGULAR 89.9, UNLEADED 94.9, DIESEL 92.9."));
		for (int32 I = 0; I < SCL::NumBoards; ++I)
		{
			FString Board[3];
			for (int32 K = 0; K < 3; ++K) Board[K] = SCL::BoardLines[I][K];
			bWords &= Clean(SCL::BoardWords(Board));
		}
		Check(bWords, Bad.IsEmpty() ? FString(TEXT("signs: no board and no line the game says has 47 or a banned word (dale, grey, jeep, ford, colour, silhouette, alien, ufo, saucer, abduct, cable, thermos) or a real brand, spaces or not"))
			: TEXT("signs: banned in ") + FString::Join(Bad, TEXT(" | ")));
		// the letter atlas in station_signs.json has every character the code can put up (and the tiles' names as the code makes them)
		if (Has(EObject::StationSigns))
		{
			const TSharedPtr<FJsonObject>& J = SCL::Config(EObject::StationSigns);
			int32 NCells = 0, NMatch = 0;
			for (const bool bDigit : { true, false })
				if (const TSharedPtr<FJsonObject> Cells = SCL::Obj(SCL::Obj(J, bDigit ? TEXT("digits") : TEXT("letters")), TEXT("cells")))
					for (const auto& Pair : Cells->Values)
					{
						const TSharedPtr<FJsonObject>* Cell = nullptr;
						if (!Pair.Value.IsValid() || !Pair.Value->TryGetObject(Cell) || !Cell || FString(Pair.Key).Len() != 1) continue;
						++NCells;
						NMatch += SCL::TileSuffix(FString(Pair.Key)[0], bDigit) == SCL::Str(*Cell, TEXT("mesh_suffix")) ? 1 : 0;
					}
			Check(NCells == 60 && NMatch == NCells, FString::Printf(TEXT("signs: station_signs.json's %d tile cells (60) each named as the code names them (%d)"), NCells, NMatch));
			// the tyre A-frame's new walk block clear of every Night Shift mark, seed, patrol and customer point by the hunter's 0.14 m
			TArray<FString> Near;
			int32 NBlocks = 0;
			for (const TSharedPtr<FJsonObject>& Wb : SCL::Objs(SCL::Obj(J, TEXT("collision")), TEXT("walk_blocks")))
			{
				double X[2], Z[2];
				if (!SCL::Str(Wb, TEXT("status")).StartsWith(TEXT("new")) || !SCL::Nums(SCL::Obj(Wb, TEXT("three_world")), TEXT("x"), 2, X) || !SCL::Nums(SCL::Obj(Wb, TEXT("three_world")), TEXT("z"), 2, Z)) continue;
				++NBlocks;
				FS47MidnightStation::ForEachPoint([&](const TCHAR* PointName, const FVector2D& Pt)
				{
					if (Pt.X > X[0] - .14 && Pt.X < X[1] + .14 && Pt.Y > Z[0] - .14 && Pt.Y < Z[1] + .14) Near.Add(FString::Printf(TEXT("%s (%.2f, %.2f)"), PointName, Pt.X, Pt.Y));
				});
			}
			Check(NBlocks == 1 && Near.IsEmpty(), Near.IsEmpty() ? FString::Printf(TEXT("signs: the tyre A-frame's walk block (%d new) clear of every Night Shift point by 0.14 m"), NBlocks)
				: TEXT("signs: Night Shift points in the tyre A-frame's block: ") + FString::Join(Near, TEXT(", ")));
			int32 NSpots = SCL::Objs(SCL::Obj(SCL::Obj(J, TEXT("emission")), TEXT("lights_for_the_game")), TEXT("gooseneck_spots")).Num();
			Check(NSpots == 4, FString::Printf(TEXT("signs: four gooseneck spots over the fascia (%d)"), NSpots));
		}
		if (Has(EObject::NeonSigns))
		{
			// the window signs (the sight rule's four) and the clock's hands; every sign's bottom over the sight line's 7.036 but the chain
			TArray<SCL::FPlace> Places;
			FString Error;
			SCL::ReadPlaces(EObject::NeonSigns, Places, Error);
			int32 NWin = 0, NHands = 0, NSigns = 0, NRiders = 0;
			for (const SCL::FPlace& P : Places)
			{
				NWin += P.bWindow ? 1 : 0;
				NHands += P.Role == SCL::FPlace::ERole::NeonHand ? 1 : 0;
				NSigns += P.Role == SCL::FPlace::ERole::NeonSign ? 1 : 0;
				NRiders += P.Role == SCL::FPlace::ERole::DoorRider ? 1 : 0;
			}
			Check(NWin == 4 && NHands == 2 && NSigns == 9 && NRiders == 1, FString::Printf(TEXT("signs: neon_signs.json: %d window signs (4: OPEN, LAGER, LIGHT, PALOMINO), %d lit signs (9), %d clock hands (2), %d piece on the door's leaf (1: the stickers)"), NWin, NSigns, NHands, NRiders));
		}
		if (Has(EObject::StoreFront))
		{
			TArray<SCL::FPlace> Places;
			FString Error;
			SCL::ReadPlaces(EObject::StoreFront, Places, Error);
			int32 NSash = 0, NRiders = 0;
			for (const SCL::FPlace& P : Places) { NSash += P.Role == SCL::FPlace::ERole::PaySash ? 1 : 0; NRiders += P.Role == SCL::FPlace::ERole::DoorRider ? 1 : 0; }
			double Travel = SCL::Num(SCL::Obj(SCL::Config(EObject::StoreFront), TEXT("pay_window")), TEXT("travel_m"), SCL::SashTravel);
			for (const TSharedPtr<FJsonObject>& Part : SCL::Objs(SCL::Config(EObject::StoreFront), TEXT("parts"))) if (SCL::Num(Part, TEXT("travel_m"), 0) > 0) Travel = SCL::Num(Part, TEXT("travel_m"), 0);
			Check(NSash == 1 && NRiders == 1 && SCL::SashHandWidth > 0 && SCL::SashHandWidth <= Travel && FMath::IsNearlyEqual(Travel, SCL::SashTravel, 1e-6),
				FString::Printf(TEXT("signs: storefront.json: the pay sash (%d) rises a hand's width (%.2f m) of its %.2f m travel, the guard (%d) rides the door's leaf"), NSash, SCL::SashHandWidth, Travel, NRiders));
		}
		// the neon clock's hands: twelve straight up, three to the viewer's right (local -Y), six straight down
		{
			const FVector Up(0, 0, 1);
			Check(NeonHandQuat(0).RotateVector(Up).Equals(Up, 1e-6) && NeonHandQuat(90).RotateVector(Up).Equals(FVector(0, -1, 0), 1e-6) && NeonHandQuat(180).RotateVector(Up).Equals(-Up, 1e-6),
				TEXT("signs: the neon clock's hands turn clockwise as the viewer sees them (about local X: twelve up, three to the viewer's right, six down)"));
		}
	}
	// what is in the game now (informational: before the import every line says absent)
	TArray<FString> Have;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		Have.Add(FString::Printf(TEXT("%s %s%s"), Name(O), Wanted(O) ? TEXT("on") : TEXT("off"),
			IsBaked(O) ? (SCL::LoadMesh(SCL::OldPartPath(O)) ? TEXT(" (old part imported)") : TEXT(" (old part not imported)"))
			: IsNew(O) ? (Imported(O) ? TEXT(" (imported)") : TEXT(" (not imported)")) : TEXT("")));
	}
	const bool bStrip = SCL::LoadMesh(FString::Printf(TEXT("%s/SM_CalicheBackyard_NoRegularPump_Lift"), SCL::StationRoot)) != nullptr;
	Lines.Add(FString::Printf(TEXT("PASS caliche lift: now %s; stripped station %s"), *FString::Join(Have, TEXT(", ")), bStrip ? TEXT("imported") : TEXT("not imported")));
	return bOk;
}
