#include "S47CalicheLift.h"
#include "S47OneStation.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47Three.h"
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
	const TCHAR* LiftRoot = TEXT("/Game/CalicheService/Lift");
	const TCHAR* StationRoot = TEXT("/Game/CalicheService");

	struct FRow { const TCHAR* Name; const TCHAR* Config; const TCHAR* Folder; bool bBaked; bool bWave2 = false; };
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
		enum class ERole : uint8 { Mesh, NeedOnly, FrontLeaf, CanopyLamp, Hose, AwningStrip };
		ERole Role = ERole::Mesh;
		bool bRegular = false;  // Pumps: the REGULAR pump's (not placed on a _NoRegularPump station)
		int32 HoseSide = 0;     // Pumps: the REGULAR pump's stowed hose or nozzle on this side (+1 east, -1 west)
		TArray<TPair<FName, FString>> Materials; // slot -> material asset path (the DIESEL dispenser)
	};
	FTransform Placed(const FVector& Three, double YawUE, const FVector& Scale = FVector::OneVector)
	{
		return FTransform(FRotator(0, YawUE, 0), S47Three::ToUE(Three), Scale);
	}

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
	FString MeshPath(EObject O, const FString& MeshName) { return FString::Printf(TEXT("%s/%s/%s"), LiftRoot, RowOf(O).Folder, *MeshName); }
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
	}

	void ClearBaked(EObject O, FBaked& B)
	{
		if (B.Shown == 1) RestoreProps(O);
		for (const FPart& P : B.Parts) if (UStaticMeshComponent* C = P.C.Get()) C->DestroyComponent();
		for (const FOld& Old : B.Olds) if (UStaticMeshComponent* C = Old.C.Get()) C->DestroyComponent();
		B.Parts.Reset(); B.Olds.Reset();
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
		MakeOld(O, B, Station);
		const bool bNoRegular = State().bNoRegular;
		auto ShouldPlace = [bNoRegular](const FPlace& P) { return P.Role != FPlace::ERole::NeedOnly && !(P.bRegular && bNoRegular); };
		// the lift, all or nothing
		TArray<FString> Missing;
		for (const FPlace& P : B.Places) if (!LoadMesh(MeshPath(O, P.Mesh))) Missing.AddUnique(P.Mesh);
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
			if (!ShouldPlace(P)) continue;
			UStaticMeshComponent* C = NewComponent(Owner, *(FString(TEXT("S47Lift")) + RowOf(O).Name), LoadMesh(MeshPath(O, P.Mesh)), P.World);
			C->SetCastShadow(true);
			if (P.bCollide) C->SetCollisionProfileName(Station->GetCollisionProfileName());
			if (P.bTint)
				if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(0)) D->SetVectorParameterValue(TEXT("TextureTint"), P.Tint);
			if (O == EObject::Cooler) TrackCoolerLit(C);
			FPart& Part = B.Parts.AddDefaulted_GetRef();
			Part.C = C; Part.Glass = P.Glass; Part.bCollide = P.bCollide; Part.Role = P.Role; Part.bRegular = P.bRegular; Part.HoseSide = P.HoseSide;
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
		if (NMats + NMatsMissing > 0)
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s: %d grade materials set by slot name, %d not imported (the REGULAR pair stays there)"), RowOf(O).Name, NMats, NMatsMissing);
		B.bLiftOk = true;
		TArray<FString> OldList;
		for (const FOld& Old : B.Olds) OldList.Add(Old.Name);
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s built on %s: %d lift parts from %s.json, old part %s%s"),
			RowOf(O).Name, *GetNameSafe(Station->GetStaticMesh()), B.Parts.Num(), RowOf(O).Config, OldList.IsEmpty() ? TEXT("MISSING") : *FString::Join(OldList, TEXT(" and ")),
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
				// frame let the hunter's eye and the pistol through
				C->SetCollisionEnabled(Col);
				if (bLift) C->ComponentTags.AddUnique(S47CalicheLift::HiddenOldTag()); else C->ComponentTags.Remove(S47CalicheLift::HiddenOldTag());
			}
		// the game's own props a lift stands in for: hidden in game only (their collision, the door's block and hinge stay); back at 0
		if (O == EObject::Doors) if (UStaticMeshComponent* Door = AS47Props::PlacedMesh(FrontDoorId))
		{
			Door->SetHiddenInGame(bLift);
			// D320: the shop door's own leaf keeps its block and collision: a shut front door stops sight under the modelled leaf too
			if (bLift) Door->ComponentTags.AddUnique(S47CalicheLift::HiddenOldTag()); else Door->ComponentTags.Remove(S47CalicheLift::HiddenOldTag());
		}
		if (O == EObject::Canopy && !bLift) RestoreProps(O);
		if (B.Shown != -1 || bLift)
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s %s (s47.look.GasModels x .%s): %d lift parts %s, %s %s"), RowOf(O).Name,
				bLift ? TEXT("on") : TEXT("off, the station's own faces"), RowOf(O).Name, B.Parts.Num(), bLift ? TEXT("shown") : TEXT("hidden"),
				*OldPartName(O), !B.Olds.IsEmpty() ? (bLift ? TEXT("hidden") : TEXT("shown")) : TEXT("MISSING"));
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
			for (const FPart& P : B.Parts) if (UStaticMeshComponent* C = P.C.Get(); C && P.Role != FPlace::ERole::FrontLeaf) C->SetVisibility(bVis);
			for (const FOld& Old : B.Olds) if (UStaticMeshComponent* C = Old.C.Get()) C->SetVisibility(bVis);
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
		case EObject::Checkout:
		case EObject::Counter:
		case EObject::Gondola:
		case EObject::Cooler:
		case EObject::YardBin:
		case EObject::Goods:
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
namespace SCL = S47CalicheLiftLocal;

const TCHAR* S47CalicheLift::Name(EObject O) { return SCL::RowOf(O).Name; }
const TCHAR* S47CalicheLift::ConfigName(EObject O) { return SCL::RowOf(O).Config; }
const TCHAR* S47CalicheLift::Folder(EObject O) { return SCL::RowOf(O).Folder; }
bool S47CalicheLift::IsBaked(EObject O) { return O != EObject::Count && SCL::RowOf(O).bBaked; }
bool S47CalicheLift::IsWave2(EObject O) { return O != EObject::Count && SCL::RowOf(O).bWave2; }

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

FString S47CalicheLift::StationMeshFor(const FString& StationMesh)
{
	bool bAny = false;
	for (int32 I = 0; I < SCL::NumObjects; ++I) if (IsBaked(EObject(I)) && Wanted(EObject(I))) bAny = true;
	if (!bAny) return StationMesh;
	const FString Lift = LiftNameOf(StationMesh);
	// the stripped station has none of the four; only with all four old parts imported can any switch go to 0 without a hole in the shop
	TArray<FString> Missing;
	if (!SCL::LoadMesh(FString::Printf(TEXT("%s/%s"), SCL::StationRoot, *Lift))) Missing.Add(FString::Printf(TEXT("%s/%s"), SCL::StationRoot, *Lift));
	// (wave 1's four; a wave-2 object without its old part keeps its faces on the stripped station and waits, see Step)
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		if (IsBaked(EObject(I)) && !IsWave2(EObject(I)) && !SCL::LoadMesh(SCL::OldPartPath(EObject(I)))) Missing.Add(SCL::OldPartPath(EObject(I)));
	if (!Missing.IsEmpty())
	{
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: counter, gondola, cooler and tubes not active: %s not imported (the strip pass, prepare_backyard.py --lift); the night opens on %s"), *FString::Join(Missing, TEXT(", ")), *StationMesh);
		return StationMesh;
	}
	UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: the night opens on the stripped station %s"), *Lift);
	return Lift;
}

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
	if (IsBaked(O))
	{
		const SCL::FBaked& B = SCL::State().Baked[int32(O)];
		return B.Shown == 1;
	}
	return Wanted(O) && SCL::HasLift(SCL::State().Code[int32(O)]);
}
bool S47CalicheLift::Imported(EObject O)
{
	if (!IsBaked(O)) return false;
	SCL::FBaked& B = SCL::State().Baked[int32(O)];
	if (!B.bRead)
	{
		B.bRead = true;
		B.bReadOk = SCL::ReadPlaces(O, B.Places, B.ReadError);
	}
	if (!B.bReadOk) return false;
	for (const SCL::FPlace& P : B.Places) if (!SCL::LoadMesh(SCL::MeshPath(O, P.Mesh))) return false;
	return !IsWave2(O) || SCL::LoadMesh(SCL::OldPartPath(O)) != nullptr;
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
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	UStaticMesh* StationMesh = Station ? Station->GetStaticMesh().Get() : nullptr;
	if (S.For.Get() != Station || S.ForMesh.Get() != StationMesh)
	{
		for (int32 I = 0; I < SCL::NumObjects; ++I) { SCL::ClearBaked(EObject(I), S.Baked[I]); S.Baked[I].Said.Reset(); }
		S.For = Station;
		S.ForMesh = StationMesh;
	}
	const FString MeshName = Station && StationMesh && bFree ? StationMesh->GetName() : FString();
	const bool bStripped = MeshName.EndsWith(TEXT("_Lift"));
	S.bNoRegular = MeshName.Contains(TEXT("_NoRegularPump"));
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
		// wave 2: a station stripped before wave 2 still has this object's faces; only its own old part says they left with the strip
		if (IsWave2(O) && !B.bBuilt && !SCL::LoadMesh(SCL::OldPartPath(O)))
		{
			if (B.Said.IsEmpty() && Wanted(O)) SCL::Say(O, B.Said, FString::Printf(TEXT("%s not imported: %s still has its own %s (the strip pass before wave 2)"),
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
	Check(bNames && SCL::Master() != nullptr, TEXT("the master and ten switches are registered (Checkout, Counter, Gondola, Cooler, Tubes, YardBin; wave 2: Canopy, Doors, Goods, Pumps)"));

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
		{ EObject::Canopy, 19, 3 }, { EObject::Doors, 2, 0 }, { EObject::Goods, 19, 0 }, { EObject::Pumps, 19, 3 } };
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
			if (P.Role == SCL::FPlace::ERole::NeedOnly) { bInShop &= P.Mesh.StartsWith(TEXT("SM_CalicheLift_")); continue; }
			// the shop's box in three metres (x 7973..7983.5, floor 5.4 to ceiling 8.6, z 2066..2078); wave 2's on the station's site
			// (x 7960..7995, 4 to 10 m up, z 2040..2090: the forecourt, the canopy, the island)
			bInShop &= IsWave2(E.O) ? P.Three.X > 7960.0 && P.Three.X < 7995.0 && P.Three.Y > 4.0 && P.Three.Y < 10.0 && P.Three.Z > 2040.0 && P.Three.Z < 2090.0
				: P.Three.X > 7973.0 && P.Three.X < 7983.5 && P.Three.Y > 5.4 && P.Three.Y < 8.6 && P.Three.Z > 2066.0 && P.Three.Z < 2078.0;
			bInShop &= P.Mesh.StartsWith(TEXT("SM_CalicheLift_"));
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
	// what is in the game now (informational: before the import every line says absent)
	TArray<FString> Have;
	for (int32 I = 0; I < SCL::NumObjects; ++I)
	{
		const EObject O = EObject(I);
		Have.Add(FString::Printf(TEXT("%s %s%s"), Name(O), Wanted(O) ? TEXT("on") : TEXT("off"),
			IsBaked(O) ? (SCL::LoadMesh(SCL::OldPartPath(O)) ? TEXT(" (old part imported)") : TEXT(" (old part not imported)")) : TEXT("")));
	}
	const bool bStrip = SCL::LoadMesh(FString::Printf(TEXT("%s/SM_CalicheBackyard_NoRegularPump_Lift"), SCL::StationRoot)) != nullptr;
	Lines.Add(FString::Printf(TEXT("PASS caliche lift: now %s; stripped station %s"), *FString::Join(Have, TEXT(", ")), bStrip ? TEXT("imported") : TEXT("not imported")));
	return bOk;
}
