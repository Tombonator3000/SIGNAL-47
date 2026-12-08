#include "S47CalicheLift.h"

#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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
	const TCHAR* LiftRoot = TEXT("/Game/CalicheService/Lift");
	const TCHAR* StationRoot = TEXT("/Game/CalicheService");

	struct FRow { const TCHAR* Name; const TCHAR* Config; const TCHAR* Folder; bool bBaked; };
	// (in EObject's order; the self-test checks each config's own "cvar" against these names)
	const FRow Rows[NumObjects] = {
		{ TEXT("Checkout"), TEXT("checkout_kit"), TEXT("CheckoutKit"), false },
		{ TEXT("Counter"), TEXT("counter"), TEXT("Counter"), true },
		{ TEXT("Gondola"), TEXT("gondola"), TEXT("Gondola"), true },
		{ TEXT("Cooler"), TEXT("cooler_wall"), TEXT("CoolerWall"), true },
		{ TEXT("Tubes"), TEXT("tube_fixture"), TEXT("TubeFixture"), true },
		{ TEXT("YardBin"), TEXT("yard_bin"), TEXT("YardBin"), false },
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
		case EObject::Count: break;
		}
		return CvCheckout;
	}

	// The master, registered with the module (no other module makes it), so a value given on the command line or in an ini before the
	// first frame is not lost
	TAutoConsoleVariable<float> CvMaster(TEXT("s47.look.GasModels"), 1.f,
		TEXT("MODEL-LIFT (MODEL-PLAN.md, night 7-8 Dec): the Caliche shop's and yard's modelled objects, master 0..1, each object its own s47.look.GasModels.<Name> (Checkout, Counter, Gondola, Cooler, Tubes, YardBin); live; 0: every object exactly as d312 (the baked four as the station's own faces; the stripped station only when the master was on as the night opened). Without the import nothing changes."));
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
	struct FPart { TWeakObjectPtr<UStaticMeshComponent> C; FString Glass; bool bCollide = false; };
	struct FBaked
	{
		bool bRead = false, bReadOk = false, bBuilt = false;
		FString ReadError, Said;
		TArray<FPlace> Places;
		TArray<FPart> Parts;
		TWeakObjectPtr<UStaticMeshComponent> Old;
		TArray<int32> OldToStation; // the old part's slot -> the station's slot of the same name (INDEX_NONE: kept as imported)
		int8 Shown = -1; // -1: nothing applied yet, 0: the old part, 1: the lift
		bool bLiftOk = false;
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

	void ClearBaked(FBaked& B)
	{
		for (const FPart& P : B.Parts) if (UStaticMeshComponent* C = P.C.Get()) C->DestroyComponent();
		if (UStaticMeshComponent* C = B.Old.Get()) C->DestroyComponent();
		B.Parts.Reset(); B.Old.Reset(); B.OldToStation.Reset();
		B.bBuilt = B.bLiftOk = false;
		B.Shown = -1;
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

	// the old part, in the station's own frame (exported from the same object), the station's materials by slot name, its shadow and
	// collision profile (the same whether or not the lift's plan reads)
	void MakeOld(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		AActor* Owner = Station->GetOwner();
		UStaticMesh* OldMesh = Owner ? LoadMesh(OldPartPath(O)) : nullptr;
		if (!OldMesh) return;
		UStaticMeshComponent* C = NewComponent(Owner, *(FString(TEXT("S47LiftOld")) + RowOf(O).Name), OldMesh, Station->GetComponentTransform());
		C->SetCastShadow(Station->CastShadow != 0);
		C->SetCollisionProfileName(Station->GetCollisionProfileName());
		const TArray<FName> Names = C->GetMaterialSlotNames();
		B.OldToStation.Init(INDEX_NONE, Names.Num());
		for (int32 I = 0; I < Names.Num(); ++I) B.OldToStation[I] = Station->GetMaterialIndex(Names[I]);
		if (O == EObject::Cooler && Station->GetMaterialIndex(TEXT("M_CoolerLit")) == INDEX_NONE) TrackCoolerLit(C);
		B.Old = C;
	}

	void BuildBaked(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		B.bBuilt = true;
		AActor* Owner = Station->GetOwner();
		if (!Owner) return;
		MakeOld(O, B, Station);
		// the lift, all or nothing
		TArray<FString> Missing;
		for (const FPlace& P : B.Places) if (!LoadMesh(MeshPath(O, P.Mesh))) Missing.AddUnique(P.Mesh);
		if (!Missing.IsEmpty())
		{
			Say(O, B.Said, FString::Printf(TEXT("%s not imported (%s/%s); %s"), *FString::Join(Missing, TEXT(", ")), LiftRoot, RowOf(O).Folder,
				B.Old.IsValid() ? TEXT("the old part is shown") : TEXT("and the old part is missing too")));
			return;
		}
		for (const FPlace& P : B.Places)
		{
			UStaticMeshComponent* C = NewComponent(Owner, *(FString(TEXT("S47Lift")) + RowOf(O).Name), LoadMesh(MeshPath(O, P.Mesh)), P.World);
			C->SetCastShadow(true);
			if (P.bCollide) C->SetCollisionProfileName(Station->GetCollisionProfileName());
			if (P.bTint)
				if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(0)) D->SetVectorParameterValue(TEXT("TextureTint"), P.Tint);
			if (O == EObject::Cooler) TrackCoolerLit(C);
			FPart& Part = B.Parts.AddDefaulted_GetRef();
			Part.C = C; Part.Glass = P.Glass; Part.bCollide = P.bCollide;
		}
		B.bLiftOk = true;
		UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s built on %s: %d lift parts from %s.json, old part %s"),
			RowOf(O).Name, *GetNameSafe(Station->GetStaticMesh()), B.Parts.Num(), RowOf(O).Config, B.Old.IsValid() ? *OldPartName(O) : TEXT("MISSING"));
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
		if (UStaticMeshComponent* C = B.Old.Get())
		{
			C->SetHiddenInGame(bLift);
			C->SetCollisionEnabled(bLift ? ECollisionEnabled::NoCollision : Col);
		}
		if (B.Shown != -1 || bLift)
			UE_LOG(LogS47CalicheLift, Display, TEXT("S47: caliche lift: %s %s (s47.look.GasModels x .%s): %d lift parts %s, %s %s"), RowOf(O).Name,
				bLift ? TEXT("on") : TEXT("off, the station's own faces"), RowOf(O).Name, B.Parts.Num(), bLift ? TEXT("shown") : TEXT("hidden"),
				*OldPartName(O), B.Old.IsValid() ? (bLift ? TEXT("hidden") : TEXT("shown")) : TEXT("MISSING"));
		B.Shown = int8(bLift);
	}

	// Each frame, cheap: the old part keeps the station's material objects (the look modules' instances, made later or remade), and the
	// lamps take gasInsideTubes' own glow instances and its visibility (a power cut, the back rooms' mask)
	void SyncBaked(EObject O, FBaked& B, UStaticMeshComponent* Station)
	{
		if (UStaticMeshComponent* C = B.Old.Get(); C && !C->bHiddenInGame)
			for (int32 I = 0; I < B.OldToStation.Num(); ++I)
				if (B.OldToStation[I] != INDEX_NONE)
					if (UMaterialInterface* Mi = Station->GetMaterial(B.OldToStation[I]); Mi && C->GetMaterial(I) != Mi) C->SetMaterial(I, Mi);
		if (O != EObject::Tubes || B.Shown != 1) return;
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
	for (int32 I = 0; I < SCL::NumObjects; ++I)
		if (IsBaked(EObject(I)) && !SCL::LoadMesh(SCL::OldPartPath(EObject(I)))) Missing.Add(SCL::OldPartPath(EObject(I)));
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
	return true;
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
	const bool bFree = M->IsFreeform() || M->Midnight.IsValid();
	UStaticMesh* StationMesh = Station ? Station->GetStaticMesh().Get() : nullptr;
	if (S.For.Get() != Station || S.ForMesh.Get() != StationMesh)
	{
		for (SCL::FBaked& B : S.Baked) { SCL::ClearBaked(B); B.Said.Reset(); }
		S.For = Station;
		S.ForMesh = StationMesh;
	}
	const FString MeshName = Station && StationMesh && bFree ? StationMesh->GetName() : FString();
	const bool bStripped = MeshName.EndsWith(TEXT("_Lift"));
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
			if (!B.Old.IsValid())
				UE_LOG(LogS47CalicheLift, Warning, TEXT("S47: caliche lift: %s: %s is missing on the stripped station %s: that part of the shop is not drawn at switch 0"), Name(O), *SCL::OldPartPath(O), *MeshName);
		}
		const bool bLift = B.bLiftOk && Wanted(O);
		if (B.Shown != int8(bLift)) SCL::ShowBaked(O, B, Station, bLift);
		SCL::SyncBaked(O, B, Station);
	}
	// the registered parts and marks after the baked four (Checkout follows Counter's top; the stock marks follow Gondola and Cooler)
	for (int32 I = 0; I < SCL::NumObjects; ++I) SCL::ApplyCode(EObject(I), false);
	SCL::StepCoolerGlow();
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
	Check(bNames && SCL::Master() != nullptr, TEXT("the master and six switches are registered (Checkout, Counter, Gondola, Cooler, Tubes, YardBin)"));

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
	const struct { EObject O; int32 Parts; int32 Collide; } Expect[] = {
		{ EObject::Counter, 4, 1 }, { EObject::Gondola, 3, 3 }, { EObject::Cooler, 25, 5 }, { EObject::Tubes, 39, 0 } };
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
			// the shop's box in three metres (x 7973..7983.5, floor 5.4 to ceiling 8.6, z 2066..2078)
			bInShop &= P.Three.X > 7973.0 && P.Three.X < 7983.5 && P.Three.Y > 5.4 && P.Three.Y < 8.6 && P.Three.Z > 2066.0 && P.Three.Z < 2078.0 && P.Mesh.StartsWith(TEXT("SM_CalicheLift_"));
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
