#include "S47CalicheLift.h"
#include "S47CalicheLiftInternal.h"

DEFINE_LOG_CATEGORY(LogS47CalicheLift);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47CalicheLiftLocal
{
	using S47CalicheLift::EObject;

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
	const TSharedPtr<FJsonObject>& Config(EObject O, FString* Error)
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
	FTransform Placed(const FVector& Three, double YawUE, const FVector& Scale)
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
	extern const FVector IceAxis = FVector(-0.3796, 0.0, 0.9252).GetSafeNormal();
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
			const float GooseTrim = (L.Group == GroupGoose) ? 0.18f : 1.0f;
			const float F = bVis && bLamps ? Level(L.Group) * GooseTrim : 0.f;
			if (L.Group == GroupGoose)
			{
				constexpr float WantSpec = 0.25f;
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
