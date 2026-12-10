// T16-02 and T16-03 with what we already own (S47TerrainOwned.h has what and why).
#include "S47TerrainOwned.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47FarmWorld.h"
#include "S47GroundEdits.h"
#include "S47Megaplants.h"
#include "S47Relief.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TerrainOwned, Log, All);

// Held by S47FreeformTerrain's state, so it goes with the world.
struct FS47TerrainOwnedState
{
	// the range's foot
	bool bRocksTried = false, bRocksShown = false;
	TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Rocks;
	struct FBig { FVector Road = FVector::ZeroVector; double Height = 0; };
	TArray<FBig> Big;
	TArray<FString> RockLines;
	int32 RockInstances = 0, Spots = 0;
	// the range's palette (the values its MID had before, to give back) and its owned skin
	TWeakObjectPtr<UMaterialInstanceDynamic> PaletteOf;
	FLinearColor HazeWas = FLinearColor::Black, RockWas = FLinearColor::White;
	float HazeMostWas = 0, HazeStartWas = 0;
	bool bPaletteKnown = false;
	int32 PaletteOn = -1;
	TStrongObjectPtr<UMaterialInstanceDynamic> Skin;   // held here: off the range it would go with the next collection
	bool bSkinTried = false, bSkinOn = false;
	FString SkinNote;
	// the flats round the farm
	bool bPatchTried = false, bPatchShown = false, bPatchArea = false;
	TWeakObjectPtr<AS47Web> World;
	TArray<TWeakObjectPtr<UDecalComponent>> Patches;
	TArray<FVector> PatchRoad;   // each tile's middle on SurfaceY, road-local metres
	TArray<double> PatchReach;   // how far SurfaceY rises and falls over it
	int32 PatchFitted = 0;
	TStrongObjectPtr<UMaterialInstanceDynamic> PatchMid;
	FString Area, PatchNote;
	// FAB-1123 (s47.look.Fab1123): Tom's layered cliffs of 23 November at the range's foot, and the playa's cracked mud in tiles as the farm's
	TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Fab23Rocks;
	bool bFab23Shown = false;
	int32 Fab23Instances = 0;
	bool bPlayaTried = false, bPlayaShown = false;
	TArray<TWeakObjectPtr<UDecalComponent>> Playa;
	TArray<FVector> PlayaRoad;
	TArray<double> PlayaReach;
	int32 PlayaFitted = 0;
	TStrongObjectPtr<UMaterialInstanceDynamic> PlayaMid;
	FString PlayaNote;
};

namespace S47TerrainOwnedLocal
{
	TAutoConsoleVariable<int32> CvRange(TEXT("s47.look.RangeOwned"), 1,
		TEXT("T16-02: 1 owned scanned rocks (the 8K sandstone cliff, Tom's FAB layered formation, outcrops, boulders, FAB cluster rocks) on the lower flanks of the near range, and a 1986 palette on its haze and bare rock; 2 the rocks alone; 3 as 1, and the range's owned sandstone skin once Tools/freeformterrain/terrain_owned.py has built it; 0 the range as in d179. At once, either way."),
		ECVF_Default);
	TAutoConsoleVariable<int32> CvFarm(TEXT("s47.look.FarmGround"), 1,
		TEXT("T16-03: 1 the flats round the Alderete farm in large patches where FAB's crust and gravel come up through the sand (M_S47_FarmGroundPatch, built by Tools/freeformterrain/terrain_owned.py); 0 the ground as in d179. At once, either way."),
		ECVF_Default);
	bool bDevBefore = false;

	const TCHAR* const SkinPackage = TEXT("/Game/Licensed/TerrainOwned/M_S47_FreeformRangeOwned");
	const TCHAR* const SkinPath = TEXT("/Game/Licensed/TerrainOwned/M_S47_FreeformRangeOwned.M_S47_FreeformRangeOwned");
	const TCHAR* const PatchPackage = TEXT("/Game/Licensed/TerrainOwned/M_S47_FarmGroundPatch");
	const TCHAR* const PatchPath = TEXT("/Game/Licensed/TerrainOwned/M_S47_FarmGroundPatch.M_S47_FarmGroundPatch");

	uint32 Mix(uint32 H) { H ^= H >> 15; H *= 0x2c1b3c6du; H ^= H >> 12; H *= 0x297a2d39u; H ^= H >> 15; return H; }
	double Unit(uint32 Seed, uint32 Salt) { return double(Mix(Seed * 0x9e3779b1u ^ Salt * 0x85ebca6bu) >> 8) / double(1u << 24); }

	// ---- the range's foot ----
	// Cut: the scan's open side in its own axes (RouteNature's Cuts, cut_faces.json), turned into the hill where nobody stands. Sink: a share
	// of the rock's height into the land. MinM and MaxM: its longest side. CullM: drawn to this far (Nanite at a distance costs a few pixels,
	// and past this nothing at all).
	// Fab23: one of S47Fab1123's meshes instead (FAB-1123; drawn only with s47.look.Fab1123 1).
	struct FKind { const TCHAR* Name; const TCHAR* Path; int32 Fab; double MinM, MaxM; int32 Want; double Nx, Ny, Sink; bool bBig; int32 CullM; int32 Fab23 = -1; };
	const FKind Kinds[] = {
		{ TEXT("Cliff_A"), TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Cliff_A.SM_RN_Cliff_A"), -1, 20, 36, 10, .003, -.996, .06, true, 9000 },
		{ TEXT("Formation"), nullptr, int32(S47Fab1116::EMesh::Formation), 30, 50, 6, 0, 0, .10, true, 11000 },
		{ TEXT("Outcrop_A"), TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Outcrop_A.SM_RN_Outcrop_A"), -1, 8, 14, 10, -.002, -.517, .10, false, 6000 },
		{ TEXT("Boulder_B"), TEXT("/Game/Licensed/RouteNature/Meshes/SM_RN_Boulder_B.SM_RN_Boulder_B"), -1, 3.5, 6, 10, 0, 0, .12, false, 3500 },
		{ TEXT("ClusterRock"), nullptr, int32(S47Fab1116::EMesh::ClusterRock), 2.5, 4.5, 12, 0, 0, .12, false, 3000 },
		// FAB-1123 (Tom 23 Nov: «bruk dem»): his three layered cliffs, placed after all of the above so that nothing above moves. Their open
		// sides measured from the FBX (Tools/fab20261123/prepare.py, in Unreal's axes): XL 02 is open behind and under it (.001 -.560 -.829:
		// turned into the hill and sunk a little more), XL 06 (a long low ledge, 24 m) along its back (-.001 -1.0 -.02), XL 14 is closed.
		// F10 of d188 (Tom's «teatralsk»): the two big ones at least their scanned size (XL 02 54 m long, XL 14 26 m; they stood at 40-58 and
		// 20-30, 12 to 17 m high beside the old cliffs' 16 to 29), so they read as cliffs and not as the old ones' talus.
		{ TEXT("Fab1123_CliffXL02"), nullptr, -1, 48, 66, 4, .0011, -.5597, .12, true, 11000, int32(S47Fab1123::EMesh::CliffXL02) },
		{ TEXT("Fab1123_CliffXL14"), nullptr, -1, 26, 36, 6, 0, 0, .08, true, 9000, int32(S47Fab1123::EMesh::CliffXL14) },
		{ TEXT("Fab1123_CliffXL06"), nullptr, -1, 16, 26, 8, -.0007, -.9997, .10, false, 6000, int32(S47Fab1123::EMesh::CliffXL06) },
	};
	constexpr int32 KindCount = UE_ARRAY_COUNT(Kinds);
	constexpr int32 OldKinds = 5;   // the rows before FAB-1123's: their placing is as it was
	constexpr int32 KXL02 = OldKinds, KXL14 = OldKinds + 1, KXL06 = OldKinds + 2;
	static_assert(KindCount == OldKinds + 3, "the old rows, then FAB-1123's three");
	constexpr double BigSpacingM = 260;
	// FAB-1123's big cliffs: this far from each other, and from the old big rocks (F10 of d188: at BigSpacingM from those as well they
	// were pushed out to 401-2167 m off the highway, the XL 02s to 781-1261 m)
	constexpr double Fab23SpacingM = 200, Fab23FromOldM = 160;

	UStaticMesh* LoadKind(const FKind& K)
	{
		if (K.Fab23 >= 0) return S47Fab1123::Mesh(S47Fab1123::EMesh(K.Fab23));   // (whole, usable on instances and Nanite, or null)
		if (K.Fab >= 0) return S47Fab1116::Mesh(S47Fab1116::EMesh(K.Fab));   // (whole and usable on instances, or null)
		if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(K.Path)))) return nullptr;
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, K.Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh || !Mesh->GetRenderData() || Mesh->GetNumLODs() < 1 || Mesh->GetStaticMaterials().IsEmpty()) return nullptr;
		for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
			if (!Slot.MaterialInterface || !Slot.MaterialInterface->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)) return nullptr;
		return Mesh;
	}

	struct FSpot { double X, Z, Score; uint32 Seed; };
	// The lower flanks of the near range: on the hills' table (range_foot.bin), 7 to 24 m over the land, so out of the walker's and the
	// truck's reach and read exactly; not by the highway, SARO, the farm, Caliche or a site's ground. Every 30 m, jittered so no row lines up,
	// nearest the road first (what a driver sees), a little chance shuffling the order along it.
	TArray<FSpot> FootSpots()
	{
		TArray<FSpot> Out;
		for (int32 J = 0; J <= 400; ++J) for (int32 I = 0; I <= 300; ++I)
		{
			const uint32 Seed = uint32(J * 7919 + I * 104729) ^ 0x7162u;
			const double X = -4500 + I * 30 + (Unit(Seed, 1) - .5) * 24, Z = -5000 + J * 30 + (Unit(Seed, 2) - .5) * 24;
			const double H = S47Relief::HillAbove(X, Z);
			if (H < 7 || H > 24 || FMath::Abs(X) < 60) continue;
			if (FMath::Square(X - 24) + FMath::Square(Z + 300) < 300 * 300) continue;   // SARO (road-local 24, -300)
			if (FMath::Square(X - 150) + FMath::Square(Z - 210) < 250 * 250) continue;  // the farm
			if (FMath::Abs(X) < 260 && Z > 1450 && Z < 2550) continue;                     // Caliche
			if (S47GroundEdits::Clears(X, Z, 30)) continue;
			Out.Add({ X, Z, FMath::Abs(X) + Unit(Seed, 5) * 700, Seed });
		}
		Out.Sort([](const FSpot& A, const FSpot& B) { return A.Score < B.Score; });
		return Out;
	}

	struct FPlaced { int32 Kind = 0; FTransform T; FVector Road = FVector::ZeroVector; double Height = 0, Radius = 0; };
	// The open side into the hill: the hills' rise (road-local x is Unreal's X and z its Y; Unreal's yaw turns +X toward +Y), within
	// +-12 degrees so no two line up. No cut, or no rise to read: any turn.
	double IntoHill(const FKind& K, double X, double Z, double Chance)
	{
		const double Gx = S47Relief::HillAbove(X + 8, Z) - S47Relief::HillAbove(X - 8, Z), Gz = S47Relief::HillAbove(X, Z + 8) - S47Relief::HillAbove(X, Z - 8);
		if (FMath::Square(K.Nx) + FMath::Square(K.Ny) < .09 || Gx * Gx + Gz * Gz < 1e-4) return Chance * 360;
		return FMath::RadiansToDegrees(FMath::Atan2(Gz, Gx) - FMath::Atan2(K.Ny, K.Nx)) + (Chance - .5) * 24;
	}
	// A rock stands here when all of its footprint (corners, the middles of its sides, its middle) is on what nobody climbs (HillWalkTopM and
	// half a metre more) and is read exactly by the table (under its 29.9 m top), and it keeps clear of the rocks already standing. Its
	// lowest corner sits on the land (S47RoadTerrain::SurfaceY, which carries the hills' lift), the rest goes into the slope.
	bool TryPlace(int32 KindIndex, UStaticMesh* Mesh, double X, double Z, uint32 Seed, TArray<FPlaced>& Out)
	{
		const FKind& K = Kinds[KindIndex];
		const FVector Native = Mesh->GetBoundingBox().GetSize();
		const double Longest = FMath::Max3(Native.X, Native.Y, Native.Z);
		if (!(Longest > 1)) return false;
		const double Scale = FMath::Lerp(K.MinM, K.MaxM, Unit(Seed, 3)) * 100 / Longest;
		const double Yaw = IntoHill(K, X, Z, Unit(Seed, 4));
		const FBox B = Mesh->GetBoundingBox().TransformBy(FTransform(FRotator(0, Yaw, 0), FVector::ZeroVector, FVector(Scale)));
		const double Xs[] = { B.Min.X / 100, (B.Min.X + B.Max.X) / 200, B.Max.X / 100 }, Zs[] = { B.Min.Y / 100, (B.Min.Y + B.Max.Y) / 200, B.Max.Y / 100 };
		double Lowest = 1e30;
		for (const double Dx : Xs) for (const double Dz : Zs)
		{
			const double H = S47Relief::HillAbove(X + Dx, Z + Dz);
			if (H <= S47Relief::HillWalkTopM + .5 || H > 27) return false;
			Lowest = FMath::Min(Lowest, S47RoadTerrain::SurfaceY(X + Dx, Z + Dz));
		}
		const double Radius = FMath::Max(FMath::Max(-B.Min.X, B.Max.X), FMath::Max(-B.Min.Y, B.Max.Y)) / 100;
		for (const FPlaced& P : Out) if (FMath::Square(P.Road.X - X) + FMath::Square(P.Road.Z - Z) < FMath::Square(P.Radius + Radius + 2)) return false;
		FPlaced P;
		P.Kind = KindIndex; P.Radius = Radius; P.Height = B.GetSize().Z / 100; P.Road = FVector(X, Lowest, Z);
		P.T = FTransform(FRotator(0, Yaw, 0), S47Three::ToUE(X, Lowest - B.Min.Z / 100 - K.Sink * P.Height, Z), FVector(Scale));
		Out.Add(P);
		return true;
	}

	void BuildRocks(AS47Web* W, FS47TerrainOwnedState& S, UStaticMeshComponent* Range)
	{
		S.bRocksTried = true;
		// The range stands in the shared highway landscape (S47HighwayLandscape), which moves between areas: so do these, in its road frame.
		USceneComponent* Shared = Range->GetAttachParent();
		if (!Shared || Shared->GetFName() != FName(TEXT("HighwayLandscape"))) { S.RockLines.Add(TEXT("the range is not in the shared highway landscape: no rocks")); return; }
		UStaticMesh* Meshes[KindCount] = {};
		int32 Have = 0;
		for (int32 K = 0; K < KindCount; ++K) { Meshes[K] = LoadKind(Kinds[K]); Have += Meshes[K] ? 1 : 0; }
		// (FAB-1123: its big cliffs stand without the old ones too)
		if (!Meshes[0] && !Meshes[1] && !Meshes[KXL02] && !Meshes[KXL14]) { S.RockLines.Add(TEXT("neither the sandstone cliff, the FAB formation nor a FAB 23 Nov cliff is imported: no rocks")); return; }
		const double Started = FPlatformTime::Seconds();
		const TArray<FSpot> Spots = FootSpots();
		S.Spots = Spots.Num();
		TArray<FPlaced> Placed;
		Placed.Reserve(64);
		int32 Count[KindCount] = {};
		// the big ones, a sandstone cliff or a layered formation, 260 m apart along the foot
		for (const FSpot& Spot : Spots)
		{
			if (Count[0] + Count[1] >= Kinds[0].Want + Kinds[1].Want) break;
			bool bNear = false;
			for (const FPlaced& P : Placed) if (FMath::Square(P.Road.X - Spot.X) + FMath::Square(P.Road.Z - Spot.Z) < BigSpacingM * BigSpacingM) { bNear = true; break; }
			if (bNear) continue;
			int32 K = Unit(Spot.Seed, 6) < .62 ? 0 : 1;
			if (!Meshes[K] || Count[K] >= Kinds[K].Want) K = 1 - K;
			if (!Meshes[K] || Count[K] >= Kinds[K].Want) continue;
			if (TryPlace(K, Meshes[K], Spot.X, Spot.Z, Spot.Seed, Placed)) ++Count[K];
		}
		const int32 Bigs = Placed.Num();
		for (const FPlaced& P : Placed) S.Big.Add({ P.Road, P.Height });
		// the talus round each: an outcrop, a boulder, cluster rocks, a little way out from its foot
		for (int32 Round = 0; Round < 4; ++Round) for (int32 B = 0; B < Bigs; ++B) for (int32 K = 2; K < OldKinds; ++K)
		{
			if (!Meshes[K] || Count[K] >= Kinds[K].Want) continue;
			const double Bx = Placed[B].Road.X, Bz = Placed[B].Road.Z, Br = Placed[B].Radius;   // (copied: Placed grows)
			const uint32 Seed = Mix(uint32(B * 131 + K * 17 + Round * 7919) ^ 0x1622u);
			const double A = Unit(Seed, 7) * 2 * UE_DOUBLE_PI, D = Br * (1.1 + Unit(Seed, 8) * .9) + 4;
			if (TryPlace(K, Meshes[K], Bx + FMath::Cos(A) * D, Bz + FMath::Sin(A) * D, Seed, Placed)) ++Count[K];
		}
		// FAB-1123: Tom's cliffs of 23 November, after everything above (so nothing above moves), then the long low ledge round them as
		// the talus is round the old ones. F10 of d188 (Tom's «teatralsk»): taken in the old order (a chance of up to 700 m added to the
		// distance) and 260 m from every big rock, the nearest stood 401 m off the highway and the XL 02s 781 to 1261 m, where no driver
		// sees them. Now the spots nearest the highway itself first (HighwayM: the foot never comes nearer than about 370 m), the largest
		// first, Fab23SpacingM from each other and Fab23FromOldM from the old big rocks: the XL 02s 503 to 810 m off it, the nearest XL 14
		// 401 m (range_foot.bin, placed as this places them).
		const int32 Before23 = Placed.Num();
		TArray<int32> Near23;
		Near23.Reserve(Spots.Num());
		for (int32 I = 0; I < Spots.Num(); ++I) Near23.Add(I);
		Near23.StableSort([&Spots](int32 Ia, int32 Ib) { return S47Fab1123::HighwayM(Spots[Ia].X, Spots[Ia].Z) < S47Fab1123::HighwayM(Spots[Ib].X, Spots[Ib].Z); });
		for (const int32 K : { KXL02, KXL14 })
		{
			if (!Meshes[K]) continue;
			for (const int32 I : Near23)
			{
				if (Count[K] >= Kinds[K].Want) break;
				const FSpot& Spot = Spots[I];
				bool bNear = false;
				for (const FPlaced& P : Placed)
				{
					if (!Kinds[P.Kind].bBig) continue;
					const double Gap = Kinds[P.Kind].Fab23 >= 0 ? Fab23SpacingM : Fab23FromOldM;
					if (FMath::Square(P.Road.X - Spot.X) + FMath::Square(P.Road.Z - Spot.Z) < Gap * Gap) { bNear = true; break; }
				}
				if (!bNear && TryPlace(K, Meshes[K], Spot.X, Spot.Z, Spot.Seed ^ 0x1123u, Placed)) ++Count[K];
			}
		}
		const int32 Bigs23 = Placed.Num();
		for (int32 Round = 0; Round < 4; ++Round) for (int32 B = Before23; B < Bigs23; ++B)
		{
			if (!Meshes[KXL06] || Count[KXL06] >= Kinds[KXL06].Want) break;
			const double Bx = Placed[B].Road.X, Bz = Placed[B].Road.Z, Br = Placed[B].Radius;   // (copied: Placed grows)
			const uint32 Seed = Mix(uint32(B * 131 + Round * 7919) ^ 0x1123u);
			const double A = Unit(Seed, 7) * 2 * UE_DOUBLE_PI, D = Br * (1.1 + Unit(Seed, 8) * .9) + 6;
			if (TryPlace(KXL06, Meshes[KXL06], Bx + FMath::Cos(A) * D, Bz + FMath::Sin(A) * D, Seed, Placed)) ++Count[KXL06];
		}
		TArray<S47Fab1123::FCliff> Cliffs;
		double Nearest23 = 1e30, Nearest02 = 1e30;
		for (const FPlaced& P : Placed)
			if (Kinds[P.Kind].Fab23 >= 0)
			{
				S47Fab1123::FCliff C; C.Road = P.Road; C.Height = P.Height; C.Radius = P.Radius; C.Mesh = Kinds[P.Kind].Fab23; Cliffs.Add(C);
				if (!Kinds[P.Kind].bBig) continue;
				const double Off = S47Fab1123::HighwayM(P.Road.X, P.Road.Z);
				Nearest23 = FMath::Min(Nearest23, Off);
				if (P.Kind == KXL02) Nearest02 = FMath::Min(Nearest02, Off);
			}
		S47Fab1123::NoteCliffs(Cliffs);
		// MEGAPLANTS-20261123 (s47.look.Megaplants): Tom's Utah junipers go beside these rocks, on the same unclimbed ground (S47Megaplants.h)
		{
			TArray<S47Megaplants::FFoot> Feet;
			Feet.Reserve(Placed.Num());
			for (const FPlaced& P : Placed) Feet.Add({ P.Road.X, P.Road.Z, P.Radius, Kinds[P.Kind].bBig });
			S47Megaplants::NoteFoot(W, Feet);
		}
		if (Nearest23 < 1e29) S.RockLines.Add(FString::Printf(TEXT("FAB 23 Nov's big cliffs: the nearest %.0f m off the highway, the nearest XL 02 %.0f m"), Nearest23, Nearest02 < 1e29 ? Nearest02 : -1.));
		for (int32 K = 0; K < KindCount; ++K)
		{
			if (!Meshes[K] || !Count[K]) continue;
			auto* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(W, *FString::Printf(TEXT("TerrainOwned_%s"), Kinds[K].Name));
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Meshes[K]);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetGenerateOverlapEvents(false);
			C->SetCanEverAffectNavigation(false);
			C->SetCastShadow(true);   // (a 30 m cliff's shadow on the range at dusk is the point; the range itself casts none)
			C->SetVisibleInRayTracing(false);
			C->bAffectDistanceFieldLighting = false;
			C->SetCullDistances(Kinds[K].CullM * 82, Kinds[K].CullM * 100);
			C->SetCullDistance(float(Kinds[K].CullM * 100));
			C->bAutoRebuildTreeOnInstanceChanges = false;
			C->SetupAttachment(Shared);
			C->RegisterComponent();
			C->SetRelativeTransform(FTransform(S47Three::ToUE(8000, 0, 0)));   // the road area's frame, as RouteNature's
			for (const FPlaced& P : Placed) if (P.Kind == K) C->AddInstance(P.T, false);
			C->BuildTreeIfOutdated(false, true);
			C->SetVisibility(false);
			C->SetHiddenInGame(true);
			if (Kinds[K].Fab23 >= 0) { S.Fab23Rocks.Add(C); S.Fab23Instances += Count[K]; }   // (FAB-1123: shown with s47.look.Fab1123 only)
			else S.Rocks.Add(C);
			S.RockInstances += Count[K];
			S.RockLines.Add(FString::Printf(TEXT("%s: %d at the range's foot, %.0f-%.0f m, drawn to %d m"), Kinds[K].Name, Count[K], Kinds[K].MinM, Kinds[K].MaxM, Kinds[K].CullM));
		}
		UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: T16-02: %d owned rocks (%d big) on the range's foot from %d spots, %d of %d kinds imported, in %.1f ms"),
			S.RockInstances, Bigs, S.Spots, Have, KindCount, (FPlatformTime::Seconds() - Started) * 1000);
		for (const FString& Line : S.RockLines) UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: T16-02: %s"), *Line);
	}

	// ---- the range's palette ----
	// The 1986 photograph's distance: a dustier haze, less blue (the old .12 .19 .34 over red-brown rock read purple against the orange plain,
	// TERRAIN-20261107-01), starting past the near hills and never as thick, and the bare rock a little warmer, toward the sandstone at their
	// foot. The aerial photograph's colours under it stay. The only numbers to retune from a picture.
	const FLinearColor HazeNow(.17f, .20f, .26f, 1.f), RockNow(1.06f, .98f, .90f, 1.f);
	constexpr float HazeMostNow = .76f, HazeStartNow = 1500.f;
	// (no FName at namespace scope: these are asked only when the palette changes)
	const TCHAR* const HazeColorName = TEXT("HazeColor");
	const TCHAR* const RockTintName = TEXT("RockTint");
	const TCHAR* const HazeMostName = TEXT("HazeMost");
	const TCHAR* const HazeStartName = TEXT("HazeStartM");
	void SetPalette(UMaterialInstanceDynamic* M, bool bOn, const FS47TerrainOwnedState& S)
	{
		if (!M || !S.bPaletteKnown) return;
		M->SetVectorParameterValue(HazeColorName, bOn ? HazeNow : S.HazeWas);
		M->SetVectorParameterValue(RockTintName, bOn ? RockNow : S.RockWas);
		M->SetScalarParameterValue(HazeMostName, bOn ? HazeMostNow : S.HazeMostWas);
		M->SetScalarParameterValue(HazeStartName, bOn ? HazeStartNow : S.HazeStartWas);
	}
	void Palette(FS47TerrainOwnedState& S, UMaterialInstanceDynamic* RangeMid, bool bOn)
	{
		if (S.PaletteOf.Get() != RangeMid)
		{
			// what the range's material says, before anything here: what 0 gives back
			S.PaletteOf = RangeMid; S.PaletteOn = -1;
			S.bPaletteKnown = RangeMid->GetVectorParameterValue(HazeColorName, S.HazeWas) && RangeMid->GetVectorParameterValue(RockTintName, S.RockWas)
				&& RangeMid->GetScalarParameterValue(HazeMostName, S.HazeMostWas) && RangeMid->GetScalarParameterValue(HazeStartName, S.HazeStartWas);
			if (!S.bPaletteKnown) UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: T16-02: the range's material has no haze or rock tint to set: its palette stays"));
		}
		if (S.PaletteOn == int32(bOn)) return;
		S.PaletteOn = int32(bOn);
		SetPalette(RangeMid, bOn, S);
		SetPalette(S.Skin.Get(), bOn, S);
	}
	void MakeSkin(FS47TerrainOwnedState& S, UMaterialInstanceDynamic* RangeMid)
	{
		S.bSkinTried = true;
		if (!FPackageName::DoesPackageExist(SkinPackage)) { S.SkinNote = TEXT("not built (run Tools/freeformterrain/terrain_owned.py)"); return; }
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, SkinPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		const UMaterial* Graph = Base ? Base->GetMaterial() : nullptr;
		if (!Graph || Graph->MaterialDomain != MD_Surface) { S.SkinNote = TEXT("there but not a surface material"); return; }
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, GetTransientPackage());
		if (!Mid) { S.SkinNote = TEXT("would not instance"); return; }
		// the day's soil and amounts S47MesaRock gave the range so far, then whatever the palette says
		Mid->CopyParameterOverrides(RangeMid);
		Mid->SetForceMipLevelsToBeResident(true, true, -1.f);
		S.Skin.Reset(Mid);
		if (S.PaletteOn >= 0) SetPalette(Mid, S.PaletteOn == 1, S);
		S.SkinNote = TEXT("built");
		UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: T16-02: the range's owned sandstone skin is ready (s47.look.RangeOwned 3)"));
	}

	// ---- the flats round the farm ----
	// Road-local metres: the flats round the yard, faded over their outer 40 m, and the yard itself (its ground grid, S47FarmWorld) left
	// to the farm's own decals, faded over 16 m; from z 80, clear of RouteNature's outcrop at road (43, 58). Tiles of 30 m.
	constexpr double PatchX0 = 30, PatchX1 = 330, PatchZ0 = 80, PatchZ1 = 400, PatchTile = 30, PatchFade = 40;
	constexpr double YardX0 = 104, YardX1 = 204, YardZ0 = 128, YardZ1 = 292, YardFade = 16;
	// Each tile's box as deep as the ground found under it (a ray down at 25 points, in the area's own terms: SARO's ring lies up to
	// .8 m under SurfaceY by the farm), 30 cm more each way, so a shrub, a post or a rock above that takes none. Where too few rays find
	// ground: SurfaceY's own rise and fall, and a metre more. An eighth more on each end, where a decal fades out by itself.
	constexpr double PatchSkin = .3, PatchBlind = 1.0, PatchEnds = 1.15;
	// The crust and the gravel the ground's own fields put down, much more of each (the ground has .75 and .85), in a field of 170 m
	// turned off the axes; a little more than half the flats. The only numbers to retune from a picture.
	constexpr float PatchCrust = 2.2f, PatchGravel = 2.4f, PatchSpanM = 170.f, PatchSeed = 1.f, PatchThreshold = .5f, PatchSoft = .06f, PatchOpacity = .85f;
	const TCHAR* const PatchOriginName = TEXT("PatchOrigin");
	const TCHAR* const ShadeRingName = TEXT("ShadeRing");

	// One tile's box in the area's terms, fitted to the ground found under it (above); Middle is the tile's middle on SurfaceY and Reach
	// how far SurfaceY rises and falls over it, road-local metres. True when enough rays found the ground.
	bool FitTile(UWorld* World, const FString& Area, UDecalComponent* D, const FVector& Middle, double Reach)
	{
		const FCollisionQueryParams Query(TEXT("S47TerrainOwnedPatch"), false);
		double Lo = 1e30, Hi = -1e30;
		int32 Hits = 0;
		for (int32 A = 0; World && A <= 4; ++A) for (int32 B = 0; B <= 4; ++B)
		{
			const double X = Middle.X + (A - 2) * PatchTile / 4.5, Z = Middle.Z + (B - 2) * PatchTile / 4.5, Y = S47RoadTerrain::SurfaceY(X, Z);
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, S47Three::ToUE(S47FarmWorld::RoadToArea(Area, FVector(X, Y + 2.5, Z))),
				S47Three::ToUE(S47FarmWorld::RoadToArea(Area, FVector(X, Y - 2.5, Z))), ECC_Visibility, Query)) continue;
			const double Ground = Hit.ImpactPoint.Z / 100;
			if (Ground > Y + .4) continue;   // a roof, a fence, a rock, a truck: not the ground
			Lo = FMath::Min(Lo, Ground); Hi = FMath::Max(Hi, Ground); ++Hits;
		}
		const bool bFit = Hits >= 9;
		const double Centre = bFit ? (Lo + Hi) / 2 : Middle.Y, Half = (bFit ? (Hi - Lo) / 2 + PatchSkin : Reach + PatchBlind) * PatchEnds;
		D->DecalSize = FVector(Half * 100, PatchTile * 50, PatchTile * 50);
		D->SetWorldLocationAndRotation(S47Three::ToUE(S47FarmWorld::RoadToArea(Area, FVector(Middle.X, Centre, Middle.Z))), FRotator(-90, 0, 0));
		D->MarkRenderStateDirty();
		return bFit;
	}
	// On a change of area (and once built): the tiles in the area's terms, each box fitted to the ground found there.
	void PlacePatches(FS47TerrainOwnedState& S)
	{
		UMaterialInstanceDynamic* Mid = S.PatchMid.Get();
		AS47Web* W = S.World.Get();
		if (!Mid || !W || !S.bPatchArea) return;
		// the material reads road-local metres from the world's (PatchOrigin), and the vertex shade of the ground under it: SARO's ring and
		// the corridor's (ShadeRing 1), or the road's own land (0)
		const FVector Origin = S47FarmWorld::RoadToArea(S.Area, FVector::ZeroVector);
		Mid->SetVectorParameterValue(PatchOriginName, FLinearColor(float(Origin.X), float(Origin.Z), 0.f, 0.f));
		Mid->SetScalarParameterValue(ShadeRingName, S.Area == TEXT("saro") ? 1.f : 0.f);
		UWorld* World = W->GetWorld();
		S.PatchFitted = 0;
		for (int32 I = 0; I < S.Patches.Num() && I < S.PatchRoad.Num() && I < S.PatchReach.Num(); ++I)
			if (UDecalComponent* D = S.Patches[I].Get()) S.PatchFitted += FitTile(World, S.Area, D, S.PatchRoad[I], S.PatchReach[I]) ? 1 : 0;
		UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: T16-03: the farm's ground patches in %s's terms, %d of %d tiles fitted to the ground found under them"), *S.Area, S.PatchFitted, S.Patches.Num());
	}
	void BuildPatches(AS47Web* W, FS47TerrainOwnedState& S, UMaterialInstanceDynamic* GroundMid)
	{
		S.bPatchTried = true;
		S.World = W;
		// The patch is FAB's ground graph: only over that ground (S47Fab1116 gives its copy and its edge, or neither).
		if (!S47Fab1116::GroundMaterial()) { S.PatchNote = TEXT("the ground is not FAB's copy: no patches"); return; }
		if (!FPackageName::DoesPackageExist(PatchPackage)) { S.PatchNote = TEXT("M_S47_FarmGroundPatch not built (run Tools/freeformterrain/terrain_owned.py)"); return; }
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, PatchPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		const UMaterial* Graph = Base ? Base->GetMaterial() : nullptr;
		if (!Graph || Graph->MaterialDomain != MD_DeferredDecal) { S.PatchNote = TEXT("M_S47_FarmGroundPatch is not a decal material"); return; }
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
		if (!Mid) { S.PatchNote = TEXT("the patch material would not instance"); return; }
		Mid->CopyParameterOverrides(GroundMid);
		Mid->SetScalarParameterValue(TEXT("PlainMesh"), 1.f);   // (a decal has no vertex colour or sediment of its own: the shade comes from ShadeRing)
		Mid->SetScalarParameterValue(TEXT("CrustAmount"), PatchCrust);
		Mid->SetScalarParameterValue(TEXT("GravelAmount"), PatchGravel);
		Mid->SetVectorParameterValue(TEXT("PatchRegion"), FLinearColor(PatchX0, PatchZ0, PatchX1, PatchZ1));
		Mid->SetVectorParameterValue(TEXT("PatchYard"), FLinearColor(YardX0, YardZ0, YardX1, YardZ1));
		Mid->SetScalarParameterValue(TEXT("PatchFade"), PatchFade);
		Mid->SetScalarParameterValue(TEXT("PatchYardFade"), YardFade);
		Mid->SetScalarParameterValue(TEXT("PatchSpanM"), PatchSpanM);
		Mid->SetScalarParameterValue(TEXT("PatchSeed"), PatchSeed);
		Mid->SetScalarParameterValue(TEXT("PatchThreshold"), PatchThreshold);
		Mid->SetScalarParameterValue(TEXT("PatchSoft"), PatchSoft);
		Mid->SetScalarParameterValue(TEXT("PatchOpacity"), PatchOpacity);
		// (the ground's own reason, S47FreeformTerrain: the low mips of these sets read far paler than the full texture)
		Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
		S.PatchMid.Reset(Mid);
		const int32 Cols = FMath::RoundToInt((PatchX1 - PatchX0) / PatchTile), Rows = FMath::RoundToInt((PatchZ1 - PatchZ0) / PatchTile);
		for (int32 R = 0; R < Rows; ++R) for (int32 C = 0; C < Cols; ++C)
		{
			const double X0 = PatchX0 + C * PatchTile, Z0 = PatchZ0 + R * PatchTile, Cx = X0 + PatchTile / 2, Cz = Z0 + PatchTile / 2;
			if (X0 >= YardX0 && X0 + PatchTile <= YardX1 && Z0 >= YardZ0 && Z0 + PatchTile <= YardZ1) continue;   // all in the yard
			const double Cy = S47RoadTerrain::SurfaceY(Cx, Cz);
			double Reach = 0;
			for (int32 I = 0; I <= 4; ++I) for (int32 J = 0; J <= 4; ++J) Reach = FMath::Max(Reach, FMath::Abs(S47RoadTerrain::SurfaceY(X0 + I * PatchTile / 4, Z0 + J * PatchTile / 4) - Cy));
			auto* D = NewObject<UDecalComponent>(W, *FString::Printf(TEXT("FarmGroundPatch_%03d"), S.Patches.Num()));
			D->SetDecalMaterial(Mid);
			D->DecalSize = FVector((Reach + PatchBlind) * PatchEnds * 100, PatchTile * 50, PatchTile * 50);
			D->SetFadeScreenSize(0.f);
			D->SortOrder = -20;   // under the farm's own road, ruts and trampled yard (S47FarmWorld, SortOrder 0 and up)
			D->SetupAttachment(W->GetRootComponent());
			D->RegisterComponent();
			D->SetVisibility(false);
			D->SetHiddenInGame(true);
			S.Patches.Add(D);
			S.PatchRoad.Add(FVector(Cx, Cy, Cz));
			S.PatchReach.Add(Reach);
		}
		S.PatchNote = FString::Printf(TEXT("%d tiles of %.0f m over road x %.0f-%.0f, z %.0f-%.0f, the yard left to its own decals"), S.Patches.Num(), PatchTile, PatchX0, PatchX1, PatchZ0, PatchZ1);
		UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: T16-03: FAB crust and gravel patches round the farm: %s"), *S.PatchNote);
		PlacePatches(S);
	}
	// ---- FAB-1123: the playa's cracked mud ----
	// The same 30 m tiles as the farm's, over the playa east of the Baca lease (S47Fab1123::Playa: a soft region turned off the axes, its
	// edge torn), each box fitted to the ground in the area's terms; a tile whose middle stands up the range's slope is left out (the
	// material also lays none on a face that stands). The scan's own colour: a dry lake bed is paler than the land round it.
	constexpr double PlayaHillM = 3;
	void PlacePlaya(FS47TerrainOwnedState& S)
	{
		UMaterialInstanceDynamic* Mid = S.PlayaMid.Get();
		AS47Web* W = S.World.Get();
		if (!Mid || !W || !S.bPatchArea) return;
		const FVector Origin = S47FarmWorld::RoadToArea(S.Area, FVector::ZeroVector);
		Mid->SetVectorParameterValue(TEXT("Origin"), FLinearColor(float(Origin.X), float(Origin.Z), 0.f, 0.f));
		UWorld* World = W->GetWorld();
		S.PlayaFitted = 0;
		for (int32 I = 0; I < S.Playa.Num() && I < S.PlayaRoad.Num() && I < S.PlayaReach.Num(); ++I)
			if (UDecalComponent* D = S.Playa[I].Get()) S.PlayaFitted += FitTile(World, S.Area, D, S.PlayaRoad[I], S.PlayaReach[I]) ? 1 : 0;
		UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: FAB 23 Nov: the playa's cracked mud in %s's terms, %d of %d tiles fitted to the ground found under them"), *S.Area, S.PlayaFitted, S.Playa.Num());
	}
	void BuildPlaya(AS47Web* W, FS47TerrainOwnedState& S)
	{
		S.bPlayaTried = true;
		S.World = W;
		UMaterialInterface* Base = S47Fab1123::Material(S47Fab1123::EMat::Playa);
		if (!Base) { S.PlayaNote = TEXT("the cracked mud is not in this build (Tools/fab20261123), or -S47Fab1123Off"); return; }
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
		if (!Mid) { S.PlayaNote = TEXT("the cracked mud would not instance"); return; }
		const S47Fab1123::FPlaya P = S47Fab1123::Playa();
		Mid->SetVectorParameterValue(TEXT("Region"), FLinearColor(float(P.X), float(P.Z), float(P.RadiusX), float(P.RadiusZ)));
		Mid->SetScalarParameterValue(TEXT("Turn"), float(FMath::DegreesToRadians(P.TurnDeg)));
		Mid->SetScalarParameterValue(TEXT("Fade"), float(P.FadeM));
		Mid->SetScalarParameterValue(TEXT("Tear"), float(P.TearM));
		Mid->SetScalarParameterValue(TEXT("TearSpan"), float(P.TearSpanM));
		// (F10 of d188: the look that reads from the player's height, S47Fab1123.h's FPlaya)
		Mid->SetScalarParameterValue(TEXT("SpanM"), float(P.SpanM));
		Mid->SetScalarParameterValue(TEXT("NormalStrength"), float(P.NormalStrength));
		Mid->SetScalarParameterValue(TEXT("AOStrength"), float(P.AOStrength));
		Mid->SetVectorParameterValue(TEXT("Tint"), P.Tint);
		Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
		S.PlayaMid.Reset(Mid);
		int32 Hilly = 0;
		for (const FVector2D& T : S47Fab1123::PlayaTiles(PatchTile))
		{
			if (S47Relief::HillAbove(T.X, T.Y) > PlayaHillM) { ++Hilly; continue; }
			const double Cy = S47RoadTerrain::SurfaceY(T.X, T.Y), X0 = T.X - PatchTile / 2, Z0 = T.Y - PatchTile / 2;
			double Reach = 0;
			for (int32 I = 0; I <= 4; ++I) for (int32 J = 0; J <= 4; ++J) Reach = FMath::Max(Reach, FMath::Abs(S47RoadTerrain::SurfaceY(X0 + I * PatchTile / 4, Z0 + J * PatchTile / 4) - Cy));
			auto* D = NewObject<UDecalComponent>(W, *FString::Printf(TEXT("PlayaPatch_%03d"), S.Playa.Num()));
			D->SetDecalMaterial(Mid);
			D->DecalSize = FVector((Reach + PatchBlind) * PatchEnds * 100, PatchTile * 50, PatchTile * 50);
			D->SetFadeScreenSize(0.f);
			D->SortOrder = -20;
			D->SetupAttachment(W->GetRootComponent());
			D->RegisterComponent();
			D->SetVisibility(false);
			D->SetHiddenInGame(true);
			S.Playa.Add(D);
			S.PlayaRoad.Add(FVector(T.X, Cy, T.Y));
			S.PlayaReach.Add(Reach);
		}
		S.PlayaNote = FString::Printf(TEXT("%d tiles of %.0f m round road (%.0f, %.0f), %.0f by %.0f m, %d left out up the range's slope"), S.Playa.Num(), PatchTile, P.X, P.Z, P.RadiusX * 2, P.RadiusZ * 2, Hilly);
		UE_LOG(LogS47TerrainOwned, Display, TEXT("S47: FAB 23 Nov: the playa's cracked mud: %s"), *S.PlayaNote);
		PlacePlaya(S);
	}
	// The ground's day, night and wet (S47MesaRock, S47WeatherLive) go on the patch as they go on the ground, so it stays the one soil.
	void TonePatch(FS47TerrainOwnedState& S, const UMaterialInstanceDynamic* Ground)
	{
		UMaterialInstanceDynamic* Mid = S.PatchMid.Get();
		if (!Mid || !Ground) return;
		static const FName Vectors[] = { FName(TEXT("GroundTint")), FName(TEXT("CrustTint")), FName(TEXT("GravelTint")) };
		static const FName WetName(TEXT("WetK"));
		for (const FName& Name : Vectors)
		{
			FLinearColor Want, Have;
			if (Ground->GetVectorParameterValue(Name, Want) && (!Mid->GetVectorParameterValue(Name, Have) || !Have.Equals(Want, .001f))) Mid->SetVectorParameterValue(Name, Want);
		}
		float Want = 0, Have = 0;
		if (Ground->GetScalarParameterValue(WetName, Want) && (!Mid->GetScalarParameterValue(WetName, Have) || !FMath::IsNearlyEqual(Have, Want, .001f))) Mid->SetScalarParameterValue(WetName, Want);
	}
}

int32 S47TerrainOwned::RangeMode() { return FMath::Clamp(S47TerrainOwnedLocal::CvRange.GetValueOnGameThread(), 0, 3); }
bool S47TerrainOwned::FarmGroundOn() { return S47TerrainOwnedLocal::CvFarm.GetValueOnGameThread() != 0; }
void S47TerrainOwned::DevBefore(bool bBefore) { S47TerrainOwnedLocal::bDevBefore = bBefore; }

void S47TerrainOwned::Reconcile(AS47Web* W, TSharedPtr<FS47TerrainOwnedState>& State, bool bReliefOn, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid, UMaterialInstanceDynamic* GroundMid)
{
	// (each name of this file's own spelled out: a unity build puts other files' anonymous namespaces beside it)
	namespace L = S47TerrainOwnedLocal;
	if (!W) return;
	if (!State.IsValid()) State = MakeShared<FS47TerrainOwnedState>();
	FS47TerrainOwnedState& S = *State;
	const bool bBaked = W->HasBakedTerrainRoads();
	const int32 Mode = L::bDevBefore ? 0 : RangeMode();
	// T16-02, the rocks: built once the land is on, then shown while the range shows (the shared landscape hides it indoors)
	const bool bWantRocks = !bBaked && bReliefOn && Range && Mode >= 1;
	if (bWantRocks && !S.bRocksTried) L::BuildRocks(W, S, Range);
	const bool bShowRocks = bWantRocks && Range->IsVisible() && !Range->bHiddenInGame;
	if (bShowRocks != S.bRocksShown)
	{
		S.bRocksShown = bShowRocks;
		for (const TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& Weak : S.Rocks)
			if (UHierarchicalInstancedStaticMeshComponent* C = Weak.Get()) { C->SetVisibility(bShowRocks); C->SetHiddenInGame(!bShowRocks); C->SetCollisionEnabled(bShowRocks ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
	}
	// FAB-1123: Tom's cliffs of 23 November with the rest, and only with s47.look.Fab1123 1
	const bool bShowFab23 = bShowRocks && S47Fab1123::On();
	if (bShowFab23 != S.bFab23Shown)
	{
		S.bFab23Shown = bShowFab23;
		for (const TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& Weak : S.Fab23Rocks)
			if (UHierarchicalInstancedStaticMeshComponent* C = Weak.Get()) { C->SetVisibility(bShowFab23); C->SetHiddenInGame(!bShowFab23); C->SetCollisionEnabled(bShowFab23 ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
	}
	// MEGAPLANTS-20261123 (s47.look.Megaplants, 0 by default): the reeds by the stock tank and the trough, the junipers on the range's foot
	// and by the windmill: built the first time they are wanted, shown while the land is (the range in sight: outside). No allocation.
	S47Megaplants::Reconcile(W, !bBaked && bReliefOn && Range && Range->IsVisible() && !Range->bHiddenInGame);
	// the palette, on the range's MID and the skin's
	if (Range && RangeMid) L::Palette(S, RangeMid, Mode == 1 || Mode == 3);
	// the skin: S47FreeformTerrain keeps whichever RangeSkin says on the range from the next frame
	const bool bWantSkin = !bBaked && bReliefOn && Range && RangeMid && Mode == 3;
	if (bWantSkin && !S.bSkinTried) L::MakeSkin(S, RangeMid);
	const bool bSkin = bWantSkin && S.Skin.IsValid();
	if (bSkin != S.bSkinOn && Range)
	{
		S.bSkinOn = bSkin;
		UMaterialInterface* Want = bSkin ? static_cast<UMaterialInterface*>(S.Skin.Get()) : static_cast<UMaterialInterface*>(RangeMid);
		for (int32 Slot = 0; Want && Slot < Range->GetNumMaterials(); ++Slot) Range->SetMaterial(Slot, Want);
	}
	// T16-03, the flats round the farm
	const bool bWantPatch = !bBaked && bReliefOn && GroundMid && !L::bDevBefore && FarmGroundOn();
	if (bWantPatch && !S.bPatchTried) L::BuildPatches(W, S, GroundMid);
	const bool bShowPatch = bWantPatch && S.bPatchArea && S.PatchMid.IsValid();
	if (bShowPatch != S.bPatchShown)
	{
		S.bPatchShown = bShowPatch;
		for (const TWeakObjectPtr<UDecalComponent>& Weak : S.Patches) if (UDecalComponent* D = Weak.Get()) { D->SetVisibility(bShowPatch); D->SetHiddenInGame(!bShowPatch); }
	}
	if (bShowPatch) L::TonePatch(S, GroundMid);
	// FAB-1123, the playa's cracked mud: built once the land is on (hidden), shown in the areas the farm's patches are, with the look
	const bool bWantPlaya = !bBaked && bReliefOn && !L::bDevBefore;
	if (bWantPlaya && !S.bPlayaTried) L::BuildPlaya(W, S);
	const bool bShowPlaya = bWantPlaya && S.bPatchArea && S.PlayaMid.IsValid() && S47Fab1123::On();
	if (bShowPlaya != S.bPlayaShown)
	{
		S.bPlayaShown = bShowPlaya;
		for (const TWeakObjectPtr<UDecalComponent>& Weak : S.Playa) if (UDecalComponent* D = Weak.Get()) { D->SetVisibility(bShowPlaya); D->SetHiddenInGame(!bShowPlaya); }
	}
}

void S47TerrainOwned::FollowArea(TSharedPtr<FS47TerrainOwnedState>& State, const FString& Area)
{
	if (!State.IsValid()) State = MakeShared<FS47TerrainOwnedState>();
	FS47TerrainOwnedState& S = *State;
	if (S.Area == Area) return;
	S.Area = Area;
	// The road's land in the road's and the diner's areas, and SARO's terms, where the farm is walked; not the station's quarter-turn.
	S.bPatchArea = Area == TEXT("saro") || Area == TEXT("road") || Area == TEXT("diner");
	S47TerrainOwnedLocal::PlacePatches(S);
	S47TerrainOwnedLocal::PlacePlaya(S);   // (FAB-1123: the playa's tiles go with the land as the farm's do)
}

UMaterialInstanceDynamic* S47TerrainOwned::RangeSkin(const FS47TerrainOwnedState* State)
{
	return State && State->bSkinOn ? State->Skin.Get() : nullptr;
}

bool S47TerrainOwned::NearestFootRock(const FS47TerrainOwnedState* State, double RoadX, double RoadZ, FVector& OutRoad, double& OutHeightM)
{
	if (!State || State->Big.IsEmpty()) return false;
	double Best = 1e30;
	for (const FS47TerrainOwnedState::FBig& B : State->Big)
	{
		const double D = FMath::Square(B.Road.X - RoadX) + FMath::Square(B.Road.Z - RoadZ);
		if (D < Best) { Best = D; OutRoad = B.Road; OutHeightM = B.Height; }
	}
	return true;
}

void S47TerrainOwned::Report(const FS47TerrainOwnedState* State, TArray<FString>& Lines)
{
	Lines.Add(FString::Printf(TEXT("owned range (s47.look.RangeOwned %d), farm ground (s47.look.FarmGround %d)%s"), RangeMode(), int32(FarmGroundOn()), S47TerrainOwnedLocal::bDevBefore ? TEXT(", F10 before: as d179") : TEXT("")));
	if (!State) { Lines.Add(TEXT("owned terrain: not asked yet")); return; }
	Lines.Add(FString::Printf(TEXT("range foot: %s, %d rocks (%d big) from %d spots, shown %d; palette %s; skin %s, on %d"),
		State->bRocksTried ? TEXT("built") : TEXT("not built"), State->RockInstances, State->Big.Num(), State->Spots, int32(State->bRocksShown),
		State->PaletteOn == 1 ? TEXT("1986") : State->PaletteOn == 0 ? TEXT("as before") : TEXT("not set"), State->SkinNote.IsEmpty() ? TEXT("not asked") : *State->SkinNote, int32(State->bSkinOn)));
	for (const FString& Line : State->RockLines) Lines.Add(TEXT("  ") + Line);
	Lines.Add(FString::Printf(TEXT("farm ground: %s; area %s, %d tiles fitted to the ground found, shown %d"), State->PatchNote.IsEmpty() ? (State->bPatchTried ? TEXT("tried") : TEXT("not built")) : *State->PatchNote,
		State->Area.IsEmpty() ? TEXT("-") : *State->Area, State->PatchFitted, int32(State->bPatchShown)));
	Lines.Add(FString::Printf(TEXT("FAB 23 Nov cliffs (s47.look.Fab1123): %d at the range's foot, shown %d"), State->Fab23Instances, int32(State->bFab23Shown)));
	Lines.Add(FString::Printf(TEXT("FAB 23 Nov playa: %s; %d tiles fitted to the ground found, shown %d"), State->PlayaNote.IsEmpty() ? (State->bPlayaTried ? TEXT("tried") : TEXT("not built")) : *State->PlayaNote,
		State->PlayaFitted, int32(State->bPlayaShown)));
}
