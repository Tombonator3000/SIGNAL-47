#include "S47OneStation.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StrongObjectPtr.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47BroadcastErrand.h"
#include "S47CalicheLift.h"
#include "S47CountyMap.h"
#include "S47DevWaves.h"
#include "S47Drive.h"
#include "S47FabFactory.h"
#include "S47Main.h"
#include "S47MidnightDressing.h"
#include "S47MidnightLink.h"
#include "S47MidnightStaffRoom.h"
#include "S47MidnightStation.h"
#include "S47Obj.h"
#include "S47Props.h"
#include "S47StationInsects.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"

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
	TAutoConsoleVariable<int32> CvTown(TEXT("s47.look.OneStation.Town"), 1,
		TEXT("ONE-STATION: 1 the town's FAB pieces (the bay's tyres and drums, the rear yard's, the sheriff's and the radio station's backs) and their walk blocks in every mode; 0 Freeform only, as before. Live."));
	TAutoConsoleVariable<int32> CvRegular(TEXT("s47.look.GasModels.RegularPump"), 1,
		TEXT("ONE-STATION (Tom's choice 8 Dec: 1): 1 the modelled REGULAR pump (pump_island.json) in every mode; 0 Tom's Tripo pump in every mode. Read only with s47.look.OneStation 1 (0: Freeform the Tripo pump, the other modes the modelled one, as before); Freeform reads it when its parts are built, the other modes when the back rooms open."));

	IConsoleVariable* Switch(S47OneStation::EPart P)
	{
		switch (P)
		{
		case S47OneStation::EPart::Gate: return CvGate.AsVariable();
		case S47OneStation::EPart::Fixtures: return CvFixtures.AsVariable();
		case S47OneStation::EPart::Rear: return CvRear.AsVariable();
		case S47OneStation::EPart::Shelf: return CvShelf.AsVariable();
		case S47OneStation::EPart::Insects: return CvInsects.AsVariable();
		case S47OneStation::EPart::Town: return CvTown.AsVariable();
		case S47OneStation::EPart::Count: return nullptr;
		}
		return nullptr;
	}
}

namespace S47OneStationLocal
{
	const TCHAR* StationId = TEXT("gasStation");
	const TCHAR* CanopyId = TEXT("gasCanopyTubes");
	const TCHAR* InsideId = TEXT("gasInsideTubes");

	// the truck's obstacles: the yard bin, the air intake, and (INT-D321) MODELS5's ice box (its block while it shows) and the soda
	// machine on the forecourt by the front wall (soda_machine.json's old box: the station's own red box or the modelled one, both there)
	constexpr int32 NumObst = 4;
	// .Fixtures: one FS47MidnightStation dressed (never started) and every component it made, with its visibility as built
	struct FFixtures
	{
		TUniquePtr<FS47MidnightStation> Station;
		TWeakObjectPtr<AS47Web> Web;
		TArray<TPair<TWeakObjectPtr<USceneComponent>, bool>> Parts;
		int8 Vis = -1;
		bool bGoods = false;
		double TriedAt = -1e9;
		// the truck's obstacles for the yard bin and the air intake (as their walk blocks), added once to the road's leg (others keep
		// places by index, as S47FabFactory's), sent far away while the fixtures are down
		FS47Obstacle Obst[NumObst];
		int32 ObstIndex[NumObst] = { INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE };
		const IS47DriveArea* DriveFor = nullptr;
	};
	const TCHAR* const ObstIds[NumObst] = { TEXT("midnight:yard-bin"), TEXT("midnight:shop-air-intake"), TEXT("lift:icebox"), nullptr };
	constexpr int32 IceObst = 2, SodaObst = 3;
	// -S47OneStationCheck: one check per mode, once the station has stood still a while
	struct FCheck
	{
		TSet<FString> Done;
		FString Mode, Mesh;
		double Since = 0;
	};
	// .Shelf: the SARO rack as static dressing outside Freeform (Freeform builds its own, with its use)
	struct FRack
	{
		TArray<TWeakObjectPtr<USceneComponent>> Parts;
		TWeakObjectPtr<AS47Web> Web;
		int8 Vis = -1;
	};
	// .RegularPump 0 outside Freeform: Tom's Tripo pump on the trimmed station, as Freeform stands it (S47FreeformWorld::InstallPumpModel)
	struct FPump
	{
		TWeakObjectPtr<UStaticMeshComponent> Station, Model;
		// held strongly, as FS47FreeformWorld's PreviousStation: the station's own mesh and materials come back whole
		TStrongObjectPtr<UStaticMesh> Was, Trim;
		TArray<TStrongObjectPtr<UMaterialInterface>> WasMats;
		bool bGiveBack = false; // the Tripo pump is gone, the station still wears another room's mesh: give its own back when it shows the trim
	};
	// .Rear: S47Fab1123B's rusty wheel (fab1123b_town.json, x 7970.8 z 2073.8) inside the stock room since the back rooms: out in the yard
	struct FWheel
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		FVector Was = FVector::ZeroVector;
		bool bMoved = false;
	};
	struct FState
	{
		FFixtures Fix;
		FCheck Chk;
		FRack Rack;
		FPump Pump;
		FWheel Wheel;
	};
}
// F4 (review): owned by US47Main (M->OneStation), so it goes with the game, before the statics its Night Shift station's parts unhook from
struct FS47OneStationState { S47OneStationLocal::FState S; };
namespace S47OneStationLocal
{
	FState& State(US47Main* M)
	{
		if (!M->OneStation) M->OneStation = MakeShared<FS47OneStationState>();
		return M->OneStation->S;
	}

	bool InTown(const AS47Web* W) { return W && (W->Area() == TEXT("diner") || W->Area() == TEXT("road")); }
	FTransform FuelTransform(const US47Main*)
	{
		return FTransform::Identity;
	}
	bool CountyFuelOwnsPumps(const US47Main* M)
	{
		const UWorld* World = M && M->Web ? M->Web->GetWorld() : (M ? M->GetWorld() : nullptr);
		if (!S47CountyMap::IsCountyE(World)) return false;
		const ULevel* Fuel = S47CountyMap::FindLayer(World, S47CountyMap::Fuel);
		if (!Fuel) return false;
		for (const AActor* A : Fuel->Actors)
		{
			if (!IsValid(A) || A->IsHidden()) continue;
			if (!A->ActorHasTag(TEXT("S47County.Service.Pumps.002")) && !A->ActorHasTag(TEXT("S47County.Service.Pumps.007"))) continue;
			const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(A->GetRootComponent());
			if (Mesh && Mesh->IsRegistered() && Mesh->IsVisible() && !Mesh->bHiddenInGame) return true;
		}
		return false;
	}
	const FVector2D ShopMiddle(7978.0, 2072.0);
	constexpr double SeenFrom = 60.0;

	void SetObstacles(US47Main* M, FFixtures& F, bool bOn)
	{
		IS47DriveArea* Area = M && M->World ? M->World->LegArea(TEXT("road")) : nullptr;
		if (!Area) return;
		FS47Obstacle Far; Far.X = Far.Z = 1e9; Far.MinX = Far.MaxX = Far.MinZ = Far.MaxZ = 1e9;
		if (Area != F.DriveFor) { for (int32& I : F.ObstIndex) I = Area->Obstacles.Add(Far); F.DriveFor = Area; }
		for (int32 I = 0; I < NumObst; ++I)
			if (Area->Obstacles.IsValidIndex(F.ObstIndex[I])) Area->Obstacles[F.ObstIndex[I]] = bOn && F.Obst[I].MaxX > F.Obst[I].MinX ? F.Obst[I] : Far;
	}

	void Release(US47Main* M, FFixtures& F, const TCHAR* Why)
	{
		if (!F.Station) return;
		SetObstacles(M, F, false);
		const int32 N = F.Parts.Num();
		if (F.Web.IsValid()) F.Station->Undress();
		else S47CalicheLift::SetGoodsCovered(false); // (a world gone took its parts with it)
		F.Station.Reset();
		F.Parts.Reset();
		F.Vis = -1;
		UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the static fixtures (%d parts) taken down: %s"), N, Why);
	}

	void StepFixtures(US47Main* M, UStaticMeshComponent* Station)
	{
		FFixtures& F = State(M).Fix;
		AS47Web* W = M->Web.Get();
		if (F.Station && F.Web.Get() != W) { F.Web.Reset(); F.DriveFor = nullptr; Release(M, F, TEXT("a new world")); }
		if (!W || !S47CountyMap::IsFuelOrigin(W->GetWorld())) { Release(M, F, TEXT("not Fuel origin")); return; }
		if (!S47OneStation::Wants(S47OneStation::EPart::Fixtures)) { Release(M, F, TEXT("s47.look.OneStation.Fixtures 0")); return; }
		if (M->Midnight.IsValid()) { Release(M, F, TEXT("the Night Shift builds its own")); return; }
		// the goods as units only on the stripped station (the plain one has them baked): built again when the back rooms change it
		const bool bGoods = Station && Station->GetStaticMesh() && Station->GetStaticMesh()->GetName().EndsWith(TEXT("_Lift"));
		if (F.Station && F.bGoods != bGoods) { Release(M, F, bGoods ? TEXT("the stripped station: again with the goods as units") : TEXT("the plain station: again without the goods as units")); F.TriedAt = -1e9; }
		if (!F.Station)
		{
			// built where the town is drawn and the shop can be seen (the ground under the yard bin and the air intake is found then), at
			// most every 5 s
			const double Now = FPlatformTime::Seconds();
			if (!Station || !W || !M->Player || !InTown(W) || !S47OneStation::ShopSeen(M) || Now - F.TriedAt < 5.0) return;
			F.TriedAt = Now;
			// (F8: what Dress made is the tail of the web's instance components: every part goes through FState's Component<>, which adds it)
			const int32 Had = W->GetInstanceComponents().Num();
			F.Station = MakeUnique<FS47MidnightStation>(M);
			F.Station->Dress(bGoods);
			if (!F.Station->Dressed()) { F.Station.Reset(); return; }
			F.Web = W;
			F.bGoods = bGoods;
			const TArray<UActorComponent*>& Now2 = W->GetInstanceComponents();
			for (int32 I = Had; I < Now2.Num(); ++I) if (USceneComponent* C = Cast<USceneComponent>(Now2[I])) F.Parts.Emplace(C, C->GetVisibleFlag());
			// the truck: the yard bin and the air intake as their walk blocks; the ice box's (followed below) and the soda machine's box
			for (int32 I = 0; I <= IceObst; ++I)
			{
				F.Obst[I] = FS47Obstacle::Box(0, 0, 0, 0);
				for (const FS47Rect& R : W->CollidersMutable(TEXT("road"))) if (R.Id == ObstIds[I] && R.bEnabled) F.Obst[I] = FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ);
			}
			F.Obst[SodaObst] = FS47Obstacle::Box(7983.00, 7983.86, 2075.99, 2077.01);
			SetObstacles(M, F, true);
			UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the Night Shift's fixtures as static dressing in %s: %d parts, goods as units %s (s47.look.OneStation.Fixtures)"),
				*S47OneStation::ModeName(M), F.Parts.Num(), bGoods ? TEXT("yes") : TEXT("no (the plain station's own)"));
		}
		// INT-D321: the ice box's block comes and goes with its switch (S47CalicheLift's lift:icebox): the truck's obstacle follows it
		{
			FS47Obstacle Ice = FS47Obstacle::Box(0, 0, 0, 0);
			for (const FS47Rect& R : W->CollidersMutable(TEXT("road"))) if (R.Id == ObstIds[IceObst] && R.bEnabled) { Ice = FS47Obstacle::Box(R.MinX, R.MaxX, R.MinZ, R.MaxZ); break; }
			const FS47Obstacle& Was = F.Obst[IceObst];
			if (Ice.MinX != Was.MinX || Ice.MaxX != Was.MaxX || Ice.MinZ != Was.MinZ || Ice.MaxZ != Was.MaxZ) { F.Obst[IceObst] = Ice; SetObstacles(M, F, true); }
		}
		// INT-D321: its swaps (the workshop lockers) live in every mode, the cube mop against the back rooms' modelled one
		F.Station->StepDressed();
		// the parts follow the station's own visibility (the web's areas), each as it was built (a unit past the count stays hidden)
		const bool bVis = Station && Station->IsVisible();
		if (F.Vis != int8(bVis))
		{
			F.Vis = int8(bVis);
			for (const TPair<TWeakObjectPtr<USceneComponent>, bool>& P : F.Parts) if (USceneComponent* C = P.Key.Get()) C->SetVisibility(bVis && P.Value);
		}
	}
}

namespace S47OneStationLocal
{
	// .Rear: the back rooms span x 7965.60 (their rear wall) to 7972.975 and z 2065.975 to 2088.025 (S47MidnightBackrooms); the receiving
	// door's landing is z 2074.90 to 2077.12 west of the rear wall. The five FAB pieces that stood behind the old west wall (x 7971.65 to
	// 7971.9) stand in the rear yard south of the landing, their walk boxes (0.34 m) clear of the wall.
	struct FRearSpot { const TCHAR* Id; double X, Z; };
	const FRearSpot RearSpots[] = {
		{ TEXT("gas:bin"), 7964.80, 2069.60 },
		{ TEXT("gas:cartons"), 7964.70, 2071.05 },
		{ TEXT("gas:cone"), 7964.95, 2072.30 },
		{ TEXT("gas:drum3"), 7964.80, 2067.40 },
		{ TEXT("gas:drum4"), 7964.85, 2068.15 },
	};
	constexpr double RearWall = 7965.60, RoomsSouth = 2065.975, RoomsNorth = 2088.025, LandingSouth = 2074.90, PieceHalf = .34;
	// .Shelf: the rack (2.68 m wide, centred x 7975.85 against the north wall z 2077.49) and the workshop doorway (x 7975.45 +- .5: the
	// hunt's way through at 7975.45, the emergency lamp over it at 7975.47), the Night Shift's prize wheel on the wall at x 7979.2
	constexpr double RackX = 7975.85, RackHalf = 1.34, DoorX = 7975.45, DoorHalf = .50, WheelX = 7979.20, WheelHalf = .55;
	// the rack's front: the decks (z 2077.24, .46 deep) and the deepest supply (.28) at 2076.99; figures keep 0.45 m off it
	constexpr double RackFront = 2076.99, RackWall = 2077.50, Keep = .45;

	UStaticMeshComponent* RackBox(AS47Web* W, const FTransform& Frame, const FVector& At, const FVector& Size, uint32 Colour)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		if (!Mesh || !Base) return nullptr;
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, W);
		Mat->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Colour)); Mat->SetScalarParameterValue(TEXT("Roughness"), .75f); Mat->SetScalarParameterValue(TEXT("NativeLighting"), 1.f);
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent()); C->SetStaticMesh(Mesh); C->SetMaterial(0, Mat);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->RegisterComponent();
		C->SetWorldLocation(Frame.TransformPosition(S47Three::ToUE(At))); C->SetWorldRotation(Frame.GetRotation()); C->SetWorldScale3D(S47Three::DirToUE(Size));
		return C;
	}
	UTextRenderComponent* RackLabel(AS47Web* W, const FTransform& Frame, const FString& Text, const FVector& At, float Size)
	{
		UTextRenderComponent* C = NewObject<UTextRenderComponent>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
		C->SetText(FText::FromString(Text)); C->SetWorldSize(Size); C->SetHorizontalAlignment(EHTA_Center); C->SetVerticalAlignment(EVRTA_TextCenter);
		C->SetTextRenderColor(FColor(221, 210, 171)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		C->SetWorldLocation(Frame.TransformPosition(S47Three::ToUE(At))); C->SetWorldRotation((Frame.GetRotation() * FQuat(FRotator(0, -90, 0))).Rotator());
		return C;
	}
	void ReleaseRack(FRack& R)
	{
		for (const TWeakObjectPtr<USceneComponent>& P : R.Parts) if (USceneComponent* C = P.Get()) C->DestroyComponent();
		R.Parts.Reset(); R.Vis = -1; R.Web.Reset();
	}
	// the same rack as Freeform's (S47FreeformWorld Build), moved as there, without its use
	void StepRack(US47Main* M, UStaticMeshComponent* Station)
	{
		FRack& R = State(M).Rack;
		AS47Web* W = M->Web.Get();
		if (R.Web.Get() != W) { R.Parts.Reset(); R.Vis = -1; R.Web.Reset(); }
		if (M->IsFreeform() || !S47OneStation::Wants(S47OneStation::EPart::Shelf) || !W || !S47CountyMap::IsFuelOrigin(W->GetWorld())) { if (!R.Parts.IsEmpty()) ReleaseRack(R); return; }
		if (R.Parts.IsEmpty())
		{
			if (!Station || !W || !InTown(W) || !S47OneStation::ShopSeen(M)) return;
			const double DX = S47OneStation::ShelfShiftX();
			const FTransform Frame = FuelTransform(M);
			R.Web = W;
			auto Add = [&R](USceneComponent* C) { if (C) R.Parts.Add(C); };
			Add(RackBox(W, Frame, FVector(RackX + DX, 6.30, 2077.487), FVector(2.68, 1.42, .045), 0x534f42));
			for (double Deck : { 5.645, 6.245, 6.777 }) Add(RackBox(W, Frame, FVector(RackX + DX, Deck, 2077.24), FVector(2.68, .038, .46), 0x493f34));
			S47OneStation::ForEachSupplySlot([&](const TCHAR* Label, const FVector& Centre, const FVector& Size, uint32 Colour)
			{
				const FVector At = Centre + FVector(DX, 0, 0);
				Add(RackBox(W, Frame, At, Size, Colour));
				const FVector Tag(At.X, At.Y - Size.Y * .5 + .017, 2077.001);
				Add(RackBox(W, Frame, Tag, FVector(FMath::Max(.30, Size.X), .039, .019), 0x3a3730));
				Add(RackLabel(W, Frame, Label, Tag + FVector(0, 0, -.012), 2.2f));
			});
			Add(RackLabel(W, Frame, TEXT("SARO FIELD SUPPLIES"), FVector(RackX + DX, 7.035, 2077.47), 5.1f));
			UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the SARO rack as static dressing in %s, %d parts, %.2f m east of where Freeform first had it (s47.look.OneStation.Shelf)"),
				*S47OneStation::ModeName(M), R.Parts.Num(), DX);
		}
		const bool bVis = Station && Station->IsVisible();
		if (R.Vis != int8(bVis)) { R.Vis = int8(bVis); for (const TWeakObjectPtr<USceneComponent>& P : R.Parts) if (USceneComponent* C = P.Get()) C->SetVisibility(bVis); }
	}
}

namespace S47OneStationLocal
{
	const TCHAR* TrimPath = TEXT("/Game/Licensed/TripoPump/Station/SM_CalicheStation_NoRegularPump.SM_CalicheStation_NoRegularPump");
	const TCHAR* TripoPath = TEXT("/Game/Licensed/TripoPump/caliche_regular_pump/SM_Tripo_CalicheRegularPump.SM_Tripo_CalicheRegularPump");
	const TCHAR* PlainStation = TEXT("gas_station_Station");

	// the Tripo pump goes at once; the station gets its own mesh back now if it shows our trim, else (the back rooms hold it on their own
	// _NoRegularPump mesh) as soon as they give the trim back (StepPump): never left trimmed without the Tripo pump
	void TakeTripo(FPump& P, const TCHAR* Why)
	{
		if (UStaticMeshComponent* C = P.Model.Get()) C->DestroyComponent();
		P.Model.Reset();
		UStaticMeshComponent* St = P.Station.Get();
		if (St && P.Trim.IsValid() && St->GetStaticMesh() != P.Trim.Get())
		{
			if (!P.bGiveBack) UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the Tripo REGULAR pump taken away (%s); the station's own mesh back when the back rooms give the trim back"), Why);
			P.bGiveBack = true;
			return;
		}
		if (St && P.Was.IsValid())
		{
			St->SetStaticMesh(P.Was.Get());
			for (int32 I = 0; I < P.WasMats.Num(); ++I) St->SetMaterial(I, P.WasMats[I].Get());
		}
		const bool bHad = P.Station.IsValid();
		P = FPump();
		if (bHad) UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the Tripo REGULAR pump taken away, the station's own back: %s"), Why);
	}
	// the plain station only (a station the back rooms hold is theirs until they close)
	void StandTripo(US47Main* M)
	{
		if (!M) return;
		FPump& P = State(M).Pump;
		AS47Web* W = M->Web.Get();
		UStaticMeshComponent* St = AS47Props::PlacedMesh(StationId);
		if (!W || !St || P.Model.IsValid() || P.bGiveBack || !St->GetStaticMesh() || St->GetStaticMesh()->GetName() != PlainStation) return;
		UStaticMesh* Trim = LoadObject<UStaticMesh>(nullptr, TrimPath);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TripoPath);
		if (!Trim || !Mesh) return;
		UStaticMesh* Was = St->GetStaticMesh();
		TArray<int32> Mapping;
		for (const FStaticMaterial& Slot : Trim->GetStaticMaterials())
		{
			const int32 Source = Was->GetMaterialIndex(Slot.MaterialSlotName);
			if (Source == INDEX_NONE) return;
			Mapping.Add(Source);
		}
		P = FPump();
		P.Station = St; P.Was.Reset(Was); P.Trim.Reset(Trim);
		for (int32 I = 0; I < St->GetNumMaterials(); ++I) P.WasMats.Emplace(St->GetMaterial(I));
		TArray<UMaterialInterface*> Mats;
		for (const int32 Source : Mapping) Mats.Add(St->GetMaterial(Source));
		St->SetStaticMesh(Trim);
		for (int32 I = 0; I < Mats.Num(); ++I) St->SetMaterial(I, Mats[I]);
		// as Freeform places it: on the island's REGULAR anchor (the pumps' proxy), 0.8 of its width, its front turned to +x
		const FS47Obj Proxy = W->Obj(TEXT("world.town.proxies.pumps"));
		const FVector Point = Proxy ? Proxy.WorldPosition() + FVector(0, .75, -2.6) : FVector(7989.75, 6.136, 2052.4);
		const FVector Base = Point - FVector(0, 1.59, 0);
		const FBoxSphereBounds B = Mesh->GetBounds();
		constexpr double K = .8;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent()); C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->RegisterComponent();
		const FRotator Rot(0, 90, 0);
		C->SetWorldScale3D(FVector(K)); C->SetWorldRotation(Rot);
		C->SetWorldLocation(S47Three::ToUE(Base) - Rot.RotateVector(FVector(B.Origin.X, B.Origin.Y, B.Origin.Z - B.BoxExtent.Z) * K));
		P.Model = C;
		UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: Tom's Tripo REGULAR pump in %s on SM_CalicheStation_NoRegularPump (s47.look.GasModels.RegularPump 0)"), *S47OneStation::ModeName(M));
	}
	void StepPump(US47Main* M)
	{
		FPump& P = State(M).Pump;
		if (P.Station.IsValid() && P.Station->GetWorld() != (M->Web ? M->Web->GetWorld() : nullptr)) P = FPump();
		if (P.bGiveBack) { TakeTripo(P, TEXT("the back rooms gave the trim back")); if (P.bGiveBack) return; }
		const bool bWant = !M->IsFreeform() && !CountyFuelOwnsPumps(M) && S47OneStation::TripoFor(S47OneStation::RegularPump(), false);
		if (!bWant) { if (P.Model.IsValid()) TakeTripo(P, M->IsFreeform() ? TEXT("Freeform stands its own") : TEXT("s47.look.GasModels.RegularPump 1")); return; }
		if (InTown(M->Web.Get())) StandTripo(M);
		// the model follows the station's visibility (the web's areas)
		if (UStaticMeshComponent* C = P.Model.Get()) if (const UStaticMeshComponent* St = P.Station.Get(); St && C->GetVisibleFlag() != St->IsVisible()) C->SetVisibility(St->IsVisible());
	}

	// F10: the rusty wheel (no walk block of its own) beside the cone in the rear yard, set on the ground found there
	const FVector2D WheelYard(7963.95, 2072.30);
	void StepWheel(US47Main* M)
	{
		FWheel& Wh = State(M).Wheel;
		UStaticMeshComponent* C = Wh.C.Get();
		if (!C) { Wh = FWheel(); C = AS47Props::PlacedMesh(TEXT("fab1123bGasBackWheel")); if (!C) return; Wh.C = C; Wh.Was = C->GetComponentLocation(); }
		const bool bWant = S47OneStation::Wants(S47OneStation::EPart::Rear);
		if (bWant == Wh.bMoved) return;
		Wh.bMoved = bWant;
		if (!bWant) { C->SetWorldLocation(Wh.Was); return; }
		FVector To = FuelTransform(M).TransformPosition(S47Three::ToUE(WheelYard.X, 0., WheelYard.Y));
		To.Z = Wh.Was.Z;
		FHitResult Hit;
		FCollisionQueryParams Q(TEXT("OneStationWheel"), false);
		Q.AddIgnoredComponent(C);
		const FVector Top(To.X, To.Y, Wh.Was.Z + 300.), Bottom(To.X, To.Y, Wh.Was.Z - 300.);
		if (UWorld* World = C->GetWorld(); World && World->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_Visibility, Q))
			To.Z = Hit.ImpactPoint.Z + (Wh.Was.Z - C->Bounds.GetBox().Min.Z); // (the wheel's own lift over its lowest point)
		else To.Z = Wh.Was.Z;
		C->SetWorldLocation(To);
		UE_LOG(LogS47OneStation, Display, TEXT("S47: one station: the rusty wheel out of the stock room to the rear yard at (%.2f, %.2f) (s47.look.OneStation.Rear)"), WheelYard.X, WheelYard.Y);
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
	Check(InsectsFor(true, false, false) && InsectsFor(false, true, true) && !InsectsFor(false, true, false) && !InsectsFor(false, false, true),
		TEXT("the canopy's moths: every mode at 1, Freeform's play only at 0 as before"));
	// the REGULAR pump: master 0 each mode as before (Freeform the Tripo pump, the rest the modelled one); 1 the modelled pump, 0 the Tripo
	Check(TripoFor(-1, true) && !TripoFor(-1, false) && !TripoFor(1, true) && !TripoFor(1, false) && TripoFor(0, true) && TripoFor(0, false),
		TEXT("the REGULAR pump: one model in every mode (s47.look.GasModels.RegularPump 1 the modelled, 0 the Tripo); the master 0 as before"));
	// the rear yard: every moved piece's walk box outside the back rooms (west of their rear wall) and south of the receiving landing,
	// none on another; the table's old spots were inside the rooms (why they move)
	bool bRear = true;
	for (int32 I = 0; I < UE_ARRAY_COUNT(SOS::RearSpots); ++I)
	{
		const SOS::FRearSpot& R = SOS::RearSpots[I];
		bRear &= R.X + SOS::PieceHalf < SOS::RearWall && R.Z - SOS::PieceHalf >= SOS::RoomsSouth && R.Z + SOS::PieceHalf <= SOS::LandingSouth - .2;
		for (int32 J = I + 1; J < UE_ARRAY_COUNT(SOS::RearSpots); ++J)
		{
			const SOS::FRearSpot& O = SOS::RearSpots[J];
			// (the cartons lie flat: no walk box of their own, only clear of the pieces' middles)
			const bool bFlat = FCString::Strcmp(R.Id, TEXT("gas:cartons")) == 0 || FCString::Strcmp(O.Id, TEXT("gas:cartons")) == 0;
			bRear &= FMath::Abs(R.Z - O.Z) >= (bFlat ? .5 : 2 * SOS::PieceHalf);
		}
	}
	const double OldX[] = { 7971.75, 7971.9, 7971.65, 7971.75, 7971.7 }, OldZ[] = { 2069.6, 2071.05, 2072.3, 2085.55, 2086.32 };
	bool bWereIn = true;
	for (int32 I = 0; I < 5; ++I) bWereIn &= OldX[I] > SOS::RearWall && OldX[I] < 7972.975 && OldZ[I] > SOS::RoomsSouth && OldZ[I] < SOS::RoomsNorth;
	Check(bRear && bWereIn, TEXT("the FAB drum, cartons, cone and two drums: their old spots inside the back hall and the parts room, the new ones in the rear yard clear of the wall, the landing and each other"));
	// the rack: off the doorway, short of the prize wheel's frame (1.10 m wide), its middle 0.45 m or more from the wheel's and the
	// doorway's; at 0 exactly where it stood (over the doorway)
	const double Lo = SOS::RackX + ShelfMoveX - SOS::RackHalf, Hi = SOS::RackX + ShelfMoveX + SOS::RackHalf;
	Check(Lo >= SOS::DoorX + SOS::DoorHalf - 1e-6 && Hi <= SOS::WheelX - SOS::WheelHalf && SOS::WheelX - Hi >= SOS::Keep && Lo - SOS::DoorX >= SOS::Keep
		&& SOS::RackX - SOS::RackHalf < SOS::DoorX + SOS::DoorHalf,
		FString::Printf(TEXT("the SARO rack moved %.2f m: x %.2f to %.2f, clear of the workshop doorway (to %.2f) and the prize wheel's frame (from %.2f); before it covered the doorway"),
			ShelfMoveX, Lo, Hi, SOS::DoorX + SOS::DoorHalf, SOS::WheelX - SOS::WheelHalf));
	// every Night Shift point (as the code uses it with .Shelf on) 0.45 m or more off the rack; before the nudge three were not
	auto RackGap = [&](const FVector2D& P) { const double DX = FMath::Max3(Lo - P.X, P.X - Hi, 0.), DZ = FMath::Max(SOS::RackFront - P.Y, 0.); return P.Y > SOS::RackWall ? 1e9 : FMath::Sqrt(DX * DX + DZ * DZ); };
	TArray<FString> Near;
	if (Wants(EPart::Shelf))
		FS47MidnightStation::ForEachPoint([&](const TCHAR* Name, const FVector2D& P) { if (RackGap(P) < SOS::Keep - 1e-6) Near.Add(FString::Printf(TEXT("%s (%.2f, %.2f) %.2f m"), Name, P.X, P.Y, RackGap(P))); });
	const bool bWere = RackGap({ 7978.48, 2076.78 }) < SOS::Keep && RackGap({ 7978.60, 2076.98 }) < SOS::Keep && RackGap({ 7977.4, 2076.7 }) < SOS::Keep;
	Check(Near.IsEmpty() && bWere, Wants(EPart::Shelf) ? (Near.IsEmpty() ? FString(TEXT("every Night Shift point 0.45 m or more off the SARO rack (the patrol, a seed and the token by the bin set back)"))
		: TEXT("Night Shift points on the SARO rack: ") + FString::Join(Near, TEXT(", "))) : FString(TEXT("the SARO rack's clearance (s47.look.OneStation.Shelf 0: not drawn outside Freeform)")));
	// .Town: every walk box of the town's FAB pieces 0.14 m (the hunter's clearance) clear of every Night Shift point
	TArray<FString> In;
	int32 Blocks = 0;
	S47FabFactory::ForEachTownBlock([&](const TCHAR* Id, double MinX, double MaxX, double MinZ, double MaxZ)
	{
		++Blocks;
		FS47MidnightStation::ForEachPoint([&](const TCHAR* Name, const FVector2D& P)
		{
			if (P.X > MinX - .14 && P.X < MaxX + .14 && P.Y > MinZ - .14 && P.Y < MaxZ + .14) In.Add(FString::Printf(TEXT("%s at (%.2f, %.2f) in %s"), Name, P.X, P.Y, Id));
		});
	});
	Check(Blocks > 0 && In.IsEmpty(), In.IsEmpty() ? FString::Printf(TEXT("the town's FAB walk blocks (%d, the bay's tyres and drums among them) clear of every Night Shift mark, seed, patrol and customer point"), Blocks)
		: TEXT("Night Shift points in the town's FAB walk blocks: ") + FString::Join(In, TEXT(", ")));
	return bOk;
}

bool S47OneStation::InsectsFor(bool bOne, bool bFreeform, bool bPlay) { return bOne || (bFreeform && bPlay); }

bool S47OneStation::InsectsWanted(const US47Main* M)
{
	return M && InsectsFor(Wants(EPart::Insects) && ShopSeen(M), M->IsFreeform(), M->Mode == US47Main::EMode::Play);
}

FString S47OneStation::ModeName(const US47Main* M)
{
	if (!M) return TEXT("none");
	if (M->Midnight.IsValid()) return M->CountyLink.IsValid() && M->CountyLink->SharesShopFloor() ? TEXT("County Desk") : TEXT("Night Shift");
	if (M->IsFreeform()) return FS47DevWaves::On(M) ? TEXT("INVASION") : TEXT("Freeform");
	if (S47BroadcastErrand::Active()) return TEXT("Dead Air");
	return TEXT("title");
}

void S47OneStation::BeforeRooms(US47Main* M, bool bNightShift)
{
	if (!M) return;
	if (bNightShift) SOS::Release(M, SOS::State(M).Fix, TEXT("the Night Shift opens"));
	// the REGULAR pump's choice on the plain station before the rooms open it (they pick their own _NoRegularPump mesh from it)
	if (!M->IsFreeform() && !SOS::CountyFuelOwnsPumps(M) && TripoFor(RegularPump(), false)) SOS::StandTripo(M);
}

bool S47OneStation::Check(US47Main* M, const FString& Mode, TArray<FString>& Parts, TArray<FString>& Missing)
{
	using S47CalicheLift::EObject;
	if (!M || !M->Web) { Missing.Add(TEXT("the world")); return false; }
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SOS::StationId);
	const UStaticMesh* Mesh = Station ? Station->GetStaticMesh().Get() : nullptr;
	if (!Mesh) { Missing.Add(TEXT("the station")); return false; }
	const FString MeshName = Mesh->GetName();
	const bool bStripped = MeshName.EndsWith(TEXT("_Lift"));
	Parts.Add(FString::Printf(TEXT("station %s"), *MeshName));
	if (LookDrawn(M)) Parts.Add(TEXT("look layer")); else if (On()) Missing.Add(TEXT("look layer"));
	// the modelled parts: on a stripped station every wanted and imported one must show (else that part of the shop is a hole: D1)
	for (int32 I = 0; I < int32(EObject::Count); ++I)
	{
		const EObject O = EObject(I);
		if (S47CalicheLift::Shows(O)) { Parts.Add(S47CalicheLift::Name(O)); continue; }
		// (SIGNS review: a station stripped before wave 6 keeps its own shop front and signs, traced: drawn by the station, not a hole)
		if (bStripped && S47CalicheLift::Unstripped(O)) Parts.Add(FString::Printf(TEXT("%s (the station's own, stripped before wave 6)"), S47CalicheLift::Name(O)));
		else if (bStripped && S47CalicheLift::IsBaked(O) && S47CalicheLift::Wanted(O) && S47CalicheLift::Imported(O)) Missing.Add(S47CalicheLift::Name(O));
		// SIGNS-20261208: a new object (the ice box, the neon signs) stands on any station the look layer draws
		else if (LookDrawn(M) && S47CalicheLift::IsNew(O) && S47CalicheLift::Wanted(O) && S47CalicheLift::Imported(O)) Missing.Add(S47CalicheLift::Name(O));
	}
	// SIGNS review: the night opened on the full station while the look layer draws and a baked set is wanted and imported (the fallback
	// in StationMeshFor, which turns every baked set off at once): a FAIL with what the stripped station waits for
	if (!bStripped && LookDrawn(M))
	{
		TArray<FString> Wanting;
		for (int32 I = 0; I < int32(EObject::Count); ++I)
		{
			const EObject O = EObject(I);
			if (S47CalicheLift::IsBaked(O) && S47CalicheLift::Wanted(O) && S47CalicheLift::Imported(O)) Wanting.Add(S47CalicheLift::Name(O));
		}
		if (!Wanting.IsEmpty())
		{
			TArray<FString> Waits;
			S47CalicheLift::StripMissing(MeshName, Waits);
			Missing.Add(FString::Printf(TEXT("the stripped station (the night fell back to the full %s with %s wanted; waits for %s)"), *MeshName,
				*FString::Join(Wanting, TEXT(", ")), Waits.IsEmpty() ? TEXT("nothing now: it opened before the import or with the switches at 0") : *FString::Join(Waits, TEXT(", "))));
		}
	}
	// SIGNS-20261208: the wave-6 sets in detail (the neon's window signs with the shop front only, the pay sash, the pole sign's prices
	// and board under the 47 rule, the old pole sign's faces and red lights off exactly while the new one shows)
	S47CalicheLift::CheckSigns(Parts, Missing);
	// the fixed things: the Night Shift's own, else the static ones
	if (!M->Midnight.IsValid())
	{
		const SOS::FFixtures& F = SOS::State(M).Fix;
		if (F.Station && F.Station->Dressed()) Parts.Add(FString::Printf(TEXT("fixtures (%d parts)"), F.Parts.Num()));
		else if (Wants(EPart::Fixtures)) Missing.Add(TEXT("fixtures"));
	}
	else Parts.Add(TEXT("fixtures (the Night Shift's)"));
	// INT-D321: MODELS5's swaps of code cubes (S47MidnightDressing: the lockers, the time clock, the janitor closet; the back rooms and
	// their emergency lamps): each made one (its meshes here) shows where its switch wants it
	for (int32 I = 0; I < int32(S47MidnightDressing::EPart::Count); ++I)
	{
		const S47MidnightDressing::EPart P = S47MidnightDressing::EPart(I);
		int32 Showing = 0;
		const int32 Made = S47MidnightDressing::LiveSwaps(P, Showing);
		if (Showing > 0) Parts.Add(FString::Printf(TEXT("%s (%d of %d)"), S47MidnightDressing::Name(P), Showing, Made));
		else if (Made > 0 && S47MidnightDressing::Wanted(P)) Missing.Add(S47MidnightDressing::Name(P));
	}
	// the lamps at night: the canopy always (no mode cuts it), the shop's tubes unless the Night Shift's power is out
	const int32 Town = M->Web->FloodSet(TEXT("town"));
	const bool bNight = Town >= 0 && M->Web->ExteriorDaylightMask(Town, 8) > .5f;
	const float Canopy = AS47Props::LitLevel(SOS::CanopyId), Inside = AS47Props::LitLevel(SOS::InsideId);
	Parts.Add(FString::Printf(TEXT("canopy lit %.2f"), Canopy));
	Parts.Add(FString::Printf(TEXT("shop tubes lit %.2f"), Inside));
	if (bNight && Canopy <= 0.f) Missing.Add(TEXT("canopy light at night"));
	if (bNight && Inside <= 0.f && !M->Midnight.IsValid()) Missing.Add(TEXT("shop light at night"));
	if (M->StationInsects.IsValid() && M->StationInsects->IsOn()) Parts.Add(TEXT("moths"));
	(void)Mode;
	return Missing.IsEmpty();
}

void S47OneStation::Step(US47Main* M)
{
	if (!M || !M->Web) return;
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(SOS::StationId);
	SOS::StepFixtures(M, Station);
	// INT-D321: the staff room's modelled clock (built by the back rooms in every mode) keeps the mode's time outside the Night Shift,
	// whose staff room steps it (Freeform's world clock; ten at night elsewhere: S47MidnightStaffRoom's ClockHours)
	if (!M->Midnight.IsValid()) S47MidnightStaffRoom::StepClock(M);
	SOS::StepRack(M, Station);
	SOS::StepPump(M);
	SOS::StepWheel(M);
	// .Town: the town's FAB pieces (the bay's tyres and drums, the rear yard's bin and drums: D12) in every mode, not only Freeform's (which
	// steps them itself); at 0 Freeform's alone, as before (no other mode ever built them, so nothing to take down)
	if (!M->IsFreeform() && Wants(EPart::Town)) S47FabFactory::ReconcileTown(M, true);
#if !UE_BUILD_SHIPPING
	// -S47OneStationCheck: once per mode, 20 s after the station's mesh last changed in the town (the back rooms open, a pump trim)
	static const bool bCheck = FParse::Param(FCommandLine::Get(), TEXT("S47OneStationCheck"));
	if (!bCheck || !Station || !Station->GetStaticMesh() || !SOS::InTown(M->Web.Get())) return;
	SOS::FCheck& C = SOS::State(M).Chk;
	const FString Mode = ModeName(M), Mesh = Station->GetStaticMesh()->GetName();
	const double Now = FPlatformTime::Seconds();
	if (Mode != C.Mode || Mesh != C.Mesh) { C.Mode = Mode; C.Mesh = Mesh; C.Since = Now; return; }
	if (Mode == TEXT("title") || C.Done.Contains(Mode) || Now - C.Since < 20.0) return;
	C.Done.Add(Mode);
	TArray<FString> Parts, Missing;
	const bool bOk = Check(M, Mode, Parts, Missing);
	if (bOk) { UE_LOG(LogS47OneStation, Display, TEXT("S47: PASS one station (%s): %s"), *Mode, *FString::Join(Parts, TEXT(", "))); }
	else { UE_LOG(LogS47OneStation, Display, TEXT("S47: FAIL one station (%s): missing %s; present %s"), *Mode, *FString::Join(Missing, TEXT(", ")), *FString::Join(Parts, TEXT(", "))); }
#endif
}

bool S47OneStation::RearSpot(const TCHAR* Id, double& X, double& Z)
{
	if (!Id || !Wants(EPart::Rear)) return false;
	for (const SOS::FRearSpot& R : SOS::RearSpots)
		if (FCString::Strcmp(R.Id, Id) == 0) { X = R.X; Z = R.Z; return true; }
	return false;
}

double S47OneStation::ShelfShiftX() { return Wants(EPart::Shelf) ? ShelfMoveX : 0.0; }

int32 S47OneStation::RegularPump() { return On() ? (SOS::CvRegular.GetValueOnGameThread() != 0 ? 1 : 0) : -1; }

bool S47OneStation::TripoFor(int32 Choice, bool bFreeform) { return Choice < 0 ? bFreeform : Choice == 0; }

bool S47OneStation::FreeformTripo() { return TripoFor(RegularPump(), true); }

void S47OneStation::BeforeFreeformPump(US47Main* M)
{
	if (M) SOS::TakeTripo(SOS::State(M).Pump, TEXT("Freeform trims the station itself"));
}

FVector2D S47OneStation::OffRack(const FVector2D& P)
{
	const double Lo = SOS::RackX + ShelfMoveX - SOS::RackHalf, Hi = SOS::RackX + ShelfMoveX + SOS::RackHalf;
	if (P.X < Lo - SOS::Keep || P.X > Hi + SOS::Keep || P.Y <= SOS::RackFront - SOS::Keep || P.Y > SOS::RackWall) return P;
	return FVector2D(P.X, SOS::RackFront - SOS::Keep);
}

FVector2D S47OneStation::AroundRack(const FVector2D& P) { return Wants(EPart::Shelf) ? OffRack(P) : P; }

FVector S47OneStation::AroundRack(const FVector& P)
{
	const FVector2D Q = AroundRack(FVector2D(P.X, P.Z));
	return FVector(Q.X, P.Y, Q.Y);
}

bool S47OneStation::ShopSeen(const US47Main* M)
{
	if (!M) return false;
	const AS47Web* W = M->Web.Get();
	const UWorld* World = W ? W->GetWorld() : nullptr;
	if (!S47CountyMap::IsFuelOrigin(World)) return false;
	if (M->Mode != US47Main::EMode::Title) return true;
	if (!SOS::InTown(W)) return false;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->PlayerCameraManager) return false;
	const FVector ShopUE = SOS::FuelTransform(M).TransformPosition(S47Three::ToUE(SOS::ShopMiddle.X, 0., SOS::ShopMiddle.Y));
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	return FVector2D::Distance(FVector2D(Eye.X, Eye.Y) / 100., FVector2D(ShopUE.X, ShopUE.Y) / 100.) <= SOS::SeenFrom;
}
