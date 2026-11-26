#include "S47RoadEdge.h"
#include "S47PhotoTex2.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47FreeformTerrain.h"
#include "S47GrassWind.h"
#include "S47GroundCover.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "StaticMeshResources.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47RoadEdge, Log, All);

namespace
{
	const TCHAR* const EdgeMaterialPackage = TEXT("/Game/RoadEdge/M_S47_RoadEdge");
	const TCHAR* const EdgeMaterialPath = TEXT("/Game/RoadEdge/M_S47_RoadEdge.M_S47_RoadEdge");
	// The highway's own strips: SARO's 8 m plate (geometry 14), the corridor's and the road's. Flat sheets with nothing under their edges.
	const int32 EdgeStrips[] = { 19, 954, 1243 };
	constexpr int32 EdgeCorridorNode = 952;      // saroCorridor (S47FreeformTerrain ReliefCorridorNode), road-local z SARO_FROM..600
	constexpr double EdgeLiftRoad = .02, EdgeLiftLand = .03;   // over what it lies on, in metres: the depth test keeps it there and nowhere else
	constexpr double EdgeSiteX = -24, EdgeSiteY = -.58, EdgeSiteHalf = 4, EdgeSiteZ0 = -480, EdgeSiteZ1 = 36, EdgeSiteToRoadZ = -300;
	// The columns of roadTerrain.ts' strips: the asphalt's to 4.8, the shoulder's to 6, the verge's to 16.5. Nothing on the crown of the road.
	const double EdgeCols[] = { 2.4, 4.8, 6, 11.25, 16.5 };

	// ROAD-EDGE-20261107-02, the second edge (EdgeBuild2 below says what it does). 0: the first edge, as it was.
	TAutoConsoleVariable<int32> CvEdge2(TEXT("s47.look.RoadEdge2"), 1,
		TEXT("ROAD-EDGE-20261107-02: 1 the highway's second edge: stronger sand tongues where the wind has the road (the west edge, the open stretches), the pale stripe along the shoulder gone under the ground's own soil and gravel, gravel spilled and the edge darkened by tyres where cars pull off; 0 the first edge, as before. At once, either way."),
		ECVF_Default);

	struct FEdgeState
	{
		TWeakObjectPtr<AS47Web> World;
		TWeakObjectPtr<UMaterialInstanceDynamic> Land, Corridor, Land2, Corridor2, Sand, SandCorridor;
		TArray<int32> Nodes;          // shown while the edge is: the site's, the stones and grass
		TArray<int32> Old, New;       // the first edge's parts the second one takes the place of, and the second edge's own
		TArray<TWeakObjectPtr<UDecalComponent>> Decals;   // the second edge's FAB decals (a decal is no primitive: shown by hand)
		bool bTried = false, bShown = false, bSecond = false;
		int32 Vertices = 0, Triangles = 0, Instances = 0;
		int32 Vertices2 = 0, Stands = 0, Mouths = 0, Pebbles = 0;
	};
	FEdgeState EdgeRun;

	struct FEdgeVertex { FVector Pos; FVector2f UV; FLinearColor Color; FVector2f UV1 = FVector2f(0.f, 0.f); };
	struct FEdgeMesh { TArray<FEdgeVertex> V; TArray<uint32> Indices; };

	double EdgeSign(double X) { return X < 0 ? -1. : 1.; }
	// roadTerrain.ts tint: the desert's vertex colour, which the ground's material multiplies by.
	FLinearColor EdgeTint(double X, double Z)
	{
		const double N = .8 + .12 * FMath::Sin(X * .013) * FMath::Cos(Z * .011) + .16 * (S47RoadShape::Hash(FMath::RoundToDouble(X), FMath::RoundToDouble(Z)) - .5);
		const double Sand = .22 * S47RoadShape::WashAt(X, Z);
		return FLinearColor(float(N + Sand), float(N * .98 + Sand * .9), float(N * .95 + Sand * .75), 1.f);
	}
	double EdgeY(double X, double Z)
	{
		const double Ax = FMath::Abs(X);
		return S47RoadShape::HLow(X, Z) + (Ax <= S47RoadTerrain::HWY.Shoulder ? S47RoadShape::HwyLift(Ax) + EdgeLiftRoad : EdgeLiftLand);
	}
	// Where a lot, a sidewalk, the survey track, the old road or the ranch's road meets the highway the edge stands back: no dust over someone's apron.
	bool EdgeKeepRoad(double X, double Z)
	{
		const double Side = EdgeSign(X);
		return S47GroundCover::RoadSeam(Side * 5.9, Z) > 0 && S47GroundCover::RoadCover(Side * FMath::Max(FMath::Abs(X), 7.), Z) > 0;
	}
	bool EdgeKeepSite(double Dx, double Z)
	{
		const double Side = EdgeSign(Dx);
		return S47GroundCover::SiteCover(EdgeSiteX + Side * FMath::Max(FMath::Abs(Dx), 6.5), Z) > 0;
	}
	// roadTerrain.ts highwayPath's rows, and a row between each two 8 m apart so that a mouth fades over 4 m. A row between lies on the chord: the strip's own surface.
	TArray<double> EdgeHighwayRows(double Z0, double Z1)
	{
		TArray<double> Rows;
		for (double Z = Z0; Z <= Z1; Z += FMath::Abs(Z + 4 - S47RoadShape::DINER().Z) < 16 ? 1 : 8) Rows.Add(Z);
		return Rows;
	}
	void EdgeAddGrid(FEdgeMesh& M, int32 RowCount, int32 ColCount, TFunctionRef<FEdgeVertex(int32, int32)> At)
	{
		const uint32 Base = M.V.Num();
		for (int32 R = 0; R < RowCount; ++R) for (int32 C = 0; C < ColCount; ++C) M.V.Add(At(R, C));
		// Rows along +Z, columns along +X: up-facing in three's terms, and its swap to UE keeps them so (see S47FarmWorld GroundMesh).
		for (int32 R = 0; R + 1 < RowCount; ++R) for (int32 C = 0; C + 1 < ColCount; ++C)
		{
			const uint32 A = Base + R * ColCount + C, Next = A + 1, Over = A + ColCount, Far = Over + 1;
			M.Indices.Append({ A, Over, Next, Next, Over, Far });
		}
	}
	// The exported rows, with one between each two 8 m apart. Y is how far to the next exported row (0 on an exported row).
	TArray<FVector2D> EdgeSpaced(const TArray<double>& Rows)
	{
		TArray<FVector2D> Spaced;
		for (int32 I = 0; I < Rows.Num(); ++I)
		{
			Spaced.Add(FVector2D(Rows[I], 0));
			if (I + 1 < Rows.Num() && Rows[I + 1] - Rows[I] >= 8) Spaced.Add(FVector2D((Rows[I] + Rows[I + 1]) / 2, Rows[I + 1] - Rows[I]));
		}
		return Spaced;
	}
	// Tom's black line. The strip's edge and the verge meet at the same height (read from g873 and g874: 0 mm, but for the old road's mouth), but the ground stands
	// displaced some 3.5 cm up and down, so from the land's side one looks in under a sheet with no sides. A lip of the same soil lies over the join: on the strip at
	// its inner edge, and under the land at its outer, so the land's own bumps are where it ends. Where a lot or a road meets the highway it goes down out of sight.
	constexpr double EdgeLipSink = .5;
	double EdgeLipY(double X, double Z)
	{
		const double Ax = FMath::Abs(X);
		return S47RoadShape::HLow(X, Z) + (Ax < 5.9 ? S47RoadShape::HwyLift(Ax) + .008 : Ax < 6.1 ? .012 : -.06);
	}
	void EdgeAddLip(FEdgeMesh& M, const TArray<double>& Rows)
	{
		const TArray<FVector2D> Spaced = EdgeSpaced(Rows);
		const double Cols[] = { 5.7, 6, 6.6 };
		for (const double Side : { -1., 1. })
		{
			EdgeAddGrid(M, Spaced.Num(), UE_ARRAY_COUNT(Cols), [&](int32 R, int32 C) -> FEdgeVertex
			{
				const double X = Side * Cols[Side < 0 ? UE_ARRAY_COUNT(Cols) - 1 - C : C], Z = Spaced[R].X, Half = Spaced[R].Y / 2;
				const double Y = (Half > 0 ? (EdgeLipY(X, Z - Half) + EdgeLipY(X, Z + Half)) / 2 : EdgeLipY(X, Z)) - (EdgeKeepRoad(X, Z) ? 0 : EdgeLipSink);
				const FLinearColor Tint = Half > 0 ? (EdgeTint(X, Z - Half) + EdgeTint(X, Z + Half)) * .5f : EdgeTint(X, Z);
				return { FVector(X, Y, Z), FVector2f(float(X), float(Z)), Tint };
			});
		}
	}
	void EdgeAddSiteLip(FEdgeMesh& M)
	{
		const double Cols[] = { 3.7, 4, 4.6 }, Heights[] = { .008, .012, -.12 };
		const int32 RowCount = int32((EdgeSiteZ1 - EdgeSiteZ0) / 4) + 1;
		for (const double Side : { -1., 1. })
		{
			EdgeAddGrid(M, RowCount, UE_ARRAY_COUNT(Cols), [&](int32 R, int32 C) -> FEdgeVertex
			{
				const int32 K = Side < 0 ? UE_ARRAY_COUNT(Cols) - 1 - C : C;
				const double Dx = Side * Cols[K], Z = EdgeSiteZ0 + R * 4.;
				return { FVector(EdgeSiteX + Dx, EdgeSiteY + Heights[K] - (EdgeKeepSite(Dx, Z) ? 0 : EdgeLipSink), Z), FVector2f(float(Dx), float(Z)), FLinearColor(.81f, .81f, .81f, 1.f) };
			});
		}
	}
	// Both sides of a stretch of the highway, in road-local metres. Columns run outwards; on the west side they are mirrored so x still rises across each grid.
	void EdgeAddHighway(FEdgeMesh& M, const TArray<double>& Rows)
	{
		const int32 Cols = UE_ARRAY_COUNT(EdgeCols);
		const TArray<FVector2D> Spaced = EdgeSpaced(Rows);
		for (const double Side : { -1., 1. })
		{
			EdgeAddGrid(M, Spaced.Num(), Cols, [&](int32 R, int32 C) -> FEdgeVertex
			{
				const double X = Side * EdgeCols[Side < 0 ? Cols - 1 - C : C], Z = Spaced[R].X, Half = Spaced[R].Y / 2;
				const double Y = Half > 0 ? (EdgeY(X, Z - Half) + EdgeY(X, Z + Half)) / 2 : EdgeY(X, Z);
				FLinearColor Tint = Half > 0 ? (EdgeTint(X, Z - Half) + EdgeTint(X, Z + Half)) * .5f : EdgeTint(X, Z);
				Tint.A = EdgeKeepRoad(X, Z) ? 1.f : 0.f;
				return { FVector(X, Y, Z), FVector2f(float(X), float(Z)), Tint };
			});
		}
	}
	// The site's own stretch is an 8 m plate with no shoulder, its ground (node 7) lower by some 5-10 cm. Its edge counts as the 4.8 m of the map, so the UVs read .8 m wider than it is.
	void EdgeAddSite(FEdgeMesh& M)
	{
		const int32 Cols = UE_ARRAY_COUNT(EdgeCols);
		const int32 RowCount = int32((EdgeSiteZ1 - EdgeSiteZ0) / 4) + 1;
		const double Widen = 4.8 - EdgeSiteHalf;
		for (const double Side : { -1., 1. })
		{
			EdgeAddGrid(M, RowCount, Cols, [&](int32 R, int32 C) -> FEdgeVertex
			{
				const double U = Side * EdgeCols[Side < 0 ? Cols - 1 - C : C], Z = EdgeSiteZ0 + R * 4.;
				const double Dx = Side * (FMath::Abs(U) - Widen);
				return { FVector(EdgeSiteX + Dx, EdgeSiteY + EdgeLiftLand, Z), FVector2f(float(U), float(Z + EdgeSiteToRoadZ)), FLinearColor(.81f, .81f, .81f, EdgeKeepSite(Dx, Z) ? 1.f : 0.f) };
			});
		}
	}
	UStaticMesh* MakeEdgeMesh(AS47Web* W, const FName Name, const FEdgeMesh& M, UMaterialInterface* Material)
	{
		const uint32 Count = M.V.Num();
		if (!Count || M.Indices.IsEmpty()) return nullptr;
		auto Data = MakeUnique<FStaticMeshRenderData>();
		Data->AllocateLODResources(1); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1;
		FStaticMeshLODResources& L = Data->LODResources[0];
		L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
		auto& T = L.VertexBuffers.StaticMeshVertexBuffer;
		T.SetUseFullPrecisionUVs(true);   // metres along a road five kilometres long
		T.Init(Count, 2, true);
		const FVector Up = S47Three::DirToUE(FVector(0, 1, 0)), Along = FVector::CrossProduct(FVector::RightVector, Up).GetSafeNormal(), Across = FVector::CrossProduct(Up, Along);
		TArray<FColor> Colors;
		Colors.Reserve(Count);
		FBox Bounds(ForceInit);
		for (uint32 I = 0; I < Count; ++I)
		{
			const FVector At = S47Three::ToUE(M.V[I].Pos);
			Bounds += At;
			L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(At);
			T.SetVertexTangents(I, FVector3f(Along), FVector3f(Across), FVector3f(Up));
			T.SetVertexUV(I, 0, M.V[I].UV);
			// The ground's sediment and stone (M_S47_FreeformGround UV1: sand over .55, gravel .12-.46). The first edge has none: the same as the
			// ground's flat strips. The second gives the shoulder its gravel, the tongues their sand, and the asphalt grit where cars pull off.
			T.SetVertexUV(I, 1, M.V[I].UV1);
			Colors.Add(M.V[I].Color.ToFColor(false));
		}
		L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);
		FStaticMeshSection S;
		S.MaterialIndex = 0; S.FirstIndex = 0; S.NumTriangles = M.Indices.Num() / 3; S.MinVertexIndex = 0; S.MaxVertexIndex = Count - 1; S.bEnableCollision = false; S.bCastShadow = false;
		L.Sections.Add(S);
		L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0; L.SourceMeshBounds = FBoxSphereBounds(Bounds);
		L.IndexBuffer.SetIndices(M.Indices, EIndexBufferStride::Force32Bit);
		auto* Mesh = NewObject<UStaticMesh>(W, Name, RF_Transient);
		Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
		FStaticMaterial Slot(Material);
		Slot.UVChannelData = FMeshUVChannelInfo(1.f);
		Mesh->GetStaticMaterials().Add(Slot);
		Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		Mesh->SetRenderData(MoveTemp(Data));
		Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));
		Mesh->InitResources();
		EdgeRun.Vertices += Count; EdgeRun.Triangles += M.Indices.Num() / 3;
		return Mesh;
	}
	// The node it was taken in as (added to Into, the shown-with-the-edge list unless told), -1 when nothing was built.
	int32 EdgeAddRibbon(AS47Web* W, int32 Parent, const TCHAR* Name, const FEdgeMesh& M, UMaterialInterface* Material, TArray<int32>* Into = nullptr, int32 Sort = 0)
	{
		const FS47WebNode* Group = W->Node(Parent);
		USceneComponent* Under = Group ? Group->Comp.Get() : nullptr;
		UStaticMesh* Mesh = Under && Material ? MakeEdgeMesh(W, FName(Name), M, Material) : nullptr;
		if (!Mesh) { UE_LOG(LogS47RoadEdge, Warning, TEXT("S47: road edge %s: no node %d or no mesh"), Name, Parent); return -1; }
		auto* C = NewObject<UStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetMaterial(0, Material);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->TranslucencySortPriority = Sort;   // (one sheet of the edge over another: the higher draws last)
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->bUseAsOccluder = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false; C->bVisibleInRayTracing = false;
		C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false;
		C->SetupAttachment(Under);
		C->RegisterComponent();
		const int32 Node = W->AdoptNode(C, Parent, FString(TEXT("roadedge:")) + Name);
		(Into ? *Into : EdgeRun.Nodes).Add(Node);
		return Node;
	}
	// Small stones and dry grass right up to the edge, thicker in some stretches than in others. Culled at 70-130 m, so a few dozen of them draw at a time.
	struct FEdgeKit { const TCHAR* Id; int32 Cull; double Density, MinX, MaxX, Scale; };
	const FEdgeKit EdgeKits[] = {
		// These stones are made to be half a metre across: at a sixth of that they read as gravel, not as boulders put down along the road.
		{ TEXT("Caliche_A"), 6000, .55, 5.1, 7.8, .15 },
		{ TEXT("Grass_A"), 13000, .13, 5.9, 8.6, .68 }, { TEXT("Grass_B"), 13000, .09, 6., 9.5, .72 } };
	void EdgeAddStones(AS47Web* W, int32 Parent, const TCHAR* Name, double Z0, double Z1)
	{
		const FS47WebNode* Group = W->Node(Parent);
		USceneComponent* Under = Group ? Group->Comp.Get() : nullptr;
		if (!Under) return;
		for (int32 Ki = 0; Ki < UE_ARRAY_COUNT(EdgeKits); ++Ki)
		{
			const FEdgeKit& K = EdgeKits[Ki];
			const FString MeshName = FString(TEXT("SM_CN_")) + K.Id;
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(TEXT("/Game/CalicheStreet/NatureVegetation/") + MeshName + TEXT(".") + MeshName));
			if (!Mesh) continue;
			auto* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(W);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetCullDistances(int32(K.Cull * .82), K.Cull);
			C->bAutoRebuildTreeOnInstanceChanges = false;
			S47GrassWind::Apply(C, K.Id);
			C->SetupAttachment(Under);
			C->RegisterComponent();
			FRandomStream Random(47260 + Ki * 131 + int32(Z0));
			int32 Count = 0;
			for (double Z = Z0; Z < Z1; Z += 1.4) for (const double Side : { -1., 1. })
			{
				const double Patches = FMath::Clamp(.75 + 1.1 * FMath::PerlinNoise1D(float(Z * .037 + Side * 31 + Ki * 7)), .05, 1.5);
				if (Random.FRand() > K.Density * Patches) continue;
				const double T = Random.FRand(), X = Side * FMath::Lerp(K.MinX, K.MaxX, T * T);
				const double Pz = Z + Random.FRandRange(-.7f, .7f);
				if (!EdgeKeepRoad(X, Pz)) continue;
				const double Ax = FMath::Abs(X);
				const double Y = S47RoadShape::HLow(X, Pz) + (Ax <= S47RoadTerrain::HWY.Shoulder ? S47RoadShape::HwyLift(Ax) : 0);
				const double Scale = K.Scale * Random.FRandRange(.65f, 1.25f);
				C->AddInstance(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), S47Three::ToUE(X, Y, Pz), FVector(Scale)), false);
				++Count;
			}
			C->BuildTreeIfOutdated(false, true);
			EdgeRun.Instances += Count;
			EdgeRun.Nodes.Add(W->AdoptNode(C, Parent, FString::Printf(TEXT("roadedge:%s:%s"), Name, K.Id)));
		}
	}

	// ---------- ROAD-EDGE-20261107-02: the second edge (s47.look.RoadEdge2) ----------
	// The critic on the first: weak sand tongues, and a pale stripe along the shoulder. The stripe is the strip's own painted gravel
	// shoulder (roadTextures.ts highwayTex, 4.8 to 6 m out): EDGE_HLSL covers it by 68 to 100 % only and lightens what it lays there by
	// Dust, so a pale band showed through along the whole road. The second edge lays the ground's own soil over the shoulder as a solid
	// sheet (the lip, taken in to the asphalt with a wavering edge), the shoulder's gravel in patches, and takes the dust's lift off it.
	// The tongues: the same rule (EDGE_HLSL as imported: nothing to import again) read through other coordinates, row by row. Where the
	// wind has the road (EdgeWind) the rule's map is stretched in across the asphalt (they reach up to twice as far), pressed along the
	// road (shorter, and more of them) and slanted the way the wind blows; a second sheet of the same rule over the asphalt alone lays a
	// paler sand on the first, as thick as the wind there. A lane's outer wheel track stays cleaner.
	// Where cars pull off (the event places beside the highway, the deputy's car) the shoulder is dark and packed where a car stands,
	// and grit and dirt are carried onto the asphalt where it pulls out, and where a dirt road comes in: in the sheet's colour and its
	// gravel, as pebbles, and as FAB's road debris and oil when the Megascans are imported.
	constexpr double EdgeReach2 = 1.1, EdgeFreq2 = .6, EdgeSlant2 = 1.2;     // at full wind: reach x2.1, x1.6 as many, 1.2 m along for each in
	constexpr double EdgeSandSed = .8, EdgeGravelSed = .32;                   // M_S47_FreeformGround's UV1.x: sand, gravel
	constexpr double EdgeStandHalf = 11, EdgeMouthKeep = .75;
	const FLinearColor EdgeSandGain(1.1f, 1.07f, 1.02f, 1.f);                // blown sand is sorted and paler than the soil it came off

	// How much the wind has the road here, 0-1. The afternoons' wind comes from the south-west (S47Weather FDay::WindFrom 225, S47Wind):
	// the west edge takes the sand off the land, the east edge what blows across. It comes and goes along the road in stretches of one to
	// three hundred metres, and buildings break it: Caliche's street, the diner, the motel's court on the west side.
	double EdgeWind(double Side, double Z)
	{
		using namespace S47RoadShape;
		const double Gust = FMath::Clamp(.55 + .75 * FMath::PerlinNoise1D(float(Z * .0071 + (Side < 0 ? 3.1 : 47.3))), 0., 1.);
		double Shelter = 1 - .7 * Smooth(TOWN().Z0 - 60, TOWN().Z0, Z) * (1 - Smooth(TOWN().Z1, TOWN().Z1 + 60, Z));
		Shelter = FMath::Min(Shelter, .45 + .55 * Smooth(30, 90, FMath::Abs(Z - DINER().Z)));
		if (Side < 0) Shelter = FMath::Min(Shelter, .4 + .6 * Smooth(40, 110, FMath::Abs(Z - MOTEL().Z)));
		return FMath::Clamp((Side < 0 ? .9 : .5) * (.25 + .9 * Gust) * Shelter, 0., 1.);
	}
	// The rule's along-road coordinate: z, pressed where the wind is (1 + EdgeFreq2 * EdgeWind per metre). Counted from one fixed start,
	// so the road's area and SARO's corridor (two areas drawing the same road from z -264 to 600) read it alike: nothing jumps between them.
	double EdgeAlong(double Side, double Z)
	{
		constexpr double From = -2100;
		static TArray<double> Tables[2];
		TArray<double>& T = Tables[Side < 0 ? 0 : 1];
		if (T.IsEmpty())
		{
			T.SetNum(5701);   // a metre apart, to z 3600
			T[0] = From;
			for (int32 I = 1; I < T.Num(); ++I) T[I] = T[I - 1] + 1 + EdgeFreq2 * .5 * (EdgeWind(Side, From + I - 1) + EdgeWind(Side, From + I));
		}
		const double D = Z - From, F = FMath::Clamp(D, 0., double(T.Num() - 1));
		const int32 I = FMath::Min(int32(F), T.Num() - 2);
		return FMath::Lerp(T[I], T[I + 1], F - I) + (D - F);   // (past either end, a metre for a metre)
	}
	// Where a car stands off the highway: the event places beside it (S47EventPlaces: road:pullout_north, road:turnoff, road:cattle_guard,
	// road:pullout_south, as planned there, x 18 out on their side) and the deputy's car (S47RoadTerrain DEPUTY_CAR, event 12).
	struct FEdgeStand { const TCHAR* Id; double Z, Side; };
	const FEdgeStand EdgeStands[] = {
		{ TEXT("road:pullout_north"), -900, 1 }, { TEXT("road:turnoff"), 520, 1 }, { TEXT("road:cattle_guard"), 1450, -1 },
		{ TEXT("road:pullout_south"), 2650, 1 }, { TEXT("deputy car"), S47RoadTerrain::DEPUTY_CAR.Z, 1 } };
	// A dirt road here (the survey track, the old road, the ranch's road: S47GroundCover RoadWays' own tests), not a paved lot or apron.
	bool EdgeDirtRoad(double X, double Z)
	{
		using namespace S47RoadTerrain;
		const FNear T = TrackNearest(X, Z);
		return T.D < TrackHalf(T.S) || OldNearest(X, Z).D < OLD.Half || OnRanchRoad(X, Z);
	}
	struct FEdgeSpan { double Z0, Z1, Side; };
	TArray<FEdgeSpan> EdgeMouths(double Z0, double Z1)
	{
		TArray<FEdgeSpan> Out;
		for (const double Side : { -1., 1. })
		{
			bool bIn = false;
			double From = Z0;
			for (double Z = Z0; Z <= Z1 + 1; Z += 1)
			{
				const bool bDirt = Z <= Z1 && (EdgeDirtRoad(Side * 7.5, Z) || EdgeDirtRoad(Side * 10, Z));
				if (bDirt && !bIn) { From = Z; bIn = true; }
				else if (!bDirt && bIn) { Out.Add({ From, Z - 1, Side }); bIn = false; }
			}
		}
		return Out;
	}
	// A row of the second edge: the exported rows, and steps of 4 m between them (2 m by a stand or a mouth), each on the chord between its two.
	struct FEdgeRow { double Z, Za, Zb, F; };
	// What the row has on one side: the wind, the rule's along-road coordinate, a standing car, its pulling out or a mouth's carried dirt,
	// the shoulder's gravel patch and shade, the lip's wavering edge, and whether the first edge's keep holds within 7 m.
	struct FEdgeAt { double E = 0, U = 0, Stand = 0, Exit = 0, Mouth = 0, Patch = 0, Shade = 0, Rag = 0; bool bKeep = true; };
	struct FEdgePlan { TArray<FEdgeRow> Rows; TArray<FEdgeAt> At[2]; TArray<FEdgeSpan> Stands, Mouths; };   // At: west, east
	FEdgePlan EdgePlan2(double Z0, double Z1)
	{
		using S47RoadShape::Smooth;
		FEdgePlan P;
		for (const FEdgeStand& S : EdgeStands) if (S.Z > Z0 + 20 && S.Z < Z1 - 20) P.Stands.Add({ S.Z - EdgeStandHalf, S.Z + EdgeStandHalf, S.Side });
		P.Mouths = EdgeMouths(Z0, Z1);
		const auto Fine = [&P](double Z)
		{
			for (const FEdgeSpan& S : P.Stands) if (Z > S.Z0 - 14 && Z < S.Z1 + 14) return true;
			for (const FEdgeSpan& S : P.Mouths) if (Z > S.Z0 - 14 && Z < S.Z1 + 14) return true;
			return false;
		};
		const TArray<double> Exported = EdgeHighwayRows(Z0, Z1);
		for (int32 I = 0; I < Exported.Num(); ++I)
		{
			P.Rows.Add({ Exported[I], Exported[I], Exported[I], 0. });
			if (I + 1 == Exported.Num()) break;
			const double A = Exported[I], B = Exported[I + 1];
			const int32 N = FMath::Max(1, FMath::RoundToInt((B - A) / (Fine((A + B) / 2) ? 2. : 4.)));
			for (int32 K = 1; K < N; ++K) P.Rows.Add({ A + (B - A) * K / N, A, B, double(K) / N });
		}
		for (int32 Si = 0; Si < 2; ++Si)
		{
			const double Side = Si ? 1. : -1.;
			TArray<FEdgeAt>& At = P.At[Si];
			At.SetNum(P.Rows.Num());
			for (int32 R = 0; R < P.Rows.Num(); ++R)
			{
				const double Z = P.Rows[R].Z;
				FEdgeAt& A = At[R];
				A.E = EdgeWind(Side, Z);
				A.U = EdgeAlong(Side, Z);
				for (const FEdgeSpan& S : P.Stands)
				{
					if (S.Side != Side) continue;
					// Traffic keeps right: a car on the east shoulder pulls out northward (-z), one on the west southward.
					const double Mid = (S.Z0 + S.Z1) / 2, Out = Mid - Side * EdgeStandHalf, In = Mid + Side * EdgeStandHalf;
					A.Stand = FMath::Max(A.Stand, 1 - Smooth(EdgeStandHalf - 4, EdgeStandHalf + 4, FMath::Abs(Z - Mid)));
					A.Exit = FMath::Max3(A.Exit, 1 - Smooth(2, 9, FMath::Abs(Z - Out)), .5 * (1 - Smooth(1, 6, FMath::Abs(Z - In))));
				}
				for (const FEdgeSpan& S : P.Mouths) if (S.Side == Side) A.Mouth = FMath::Max(A.Mouth, 1 - Smooth(2, 9, FMath::Max3(S.Z0 - Z, Z - S.Z1, 0.)));
				A.Patch = Smooth(-.05, .45, FMath::PerlinNoise1D(float(Z * .083 + Side * 11.3)));   // (about a third of the shoulder)
				A.Shade = FMath::PerlinNoise1D(float(Z * .047 + Side * 29.1));
				A.Rag = .5 + .5 * FMath::PerlinNoise1D(float(Z * .21 + Side * 13.7));
				A.bKeep = EdgeKeepRoad(Side * 5, Z);   // (the same for any x within 7 m)
			}
		}
		return P;
	}
	// The rule's own coordinates (EDGE_HLSL's Uv: metres across with the side's sign, along): on the asphalt stretched in from its edge
	// and slanted down the wind (a tongue's tip to the north of its root on the west edge, to the south on the east edge), along the road
	// pressed where the wind is. 1:1 from the asphalt's edge out, so the shoulder and the verge read the rule as the first edge did.
	FVector2f EdgeRuleUV(double X, const FEdgeAt& A)
	{
		const double Ax = FMath::Abs(X), Side = EdgeSign(X);
		if (Ax >= 4.8) return FVector2f(float(X), float(A.U));
		const double In = 4.8 - Ax;
		return FVector2f(float(Side * (4.8 - In / (1 + EdgeReach2 * A.E))), float(A.U - Side * EdgeSlant2 * A.E * In));
	}
	struct FEdgeKnot { double X, V; };
	template <int32 N> double EdgeRamp(double Ax, const FEdgeKnot (&K)[N])
	{
		if (Ax <= K[0].X) return K[0].V;
		for (int32 I = 1; I < N; ++I) if (Ax <= K[I].X) return FMath::Lerp(K[I - 1].V, K[I].V, (Ax - K[I - 1].X) / (K[I].X - K[I - 1].X));
		return K[N - 1].V;
	}
	FLinearColor EdgeTintOn(double X, const FEdgeRow& Row) { return EdgeTint(X, Row.Za) * float(1 - Row.F) + EdgeTint(X, Row.Zb) * float(Row.F); }
	void EdgeShade(FLinearColor& C, double K) { C.R *= float(K); C.G *= float(K); C.B *= float(K); }

	const double EdgeCols2[] = { 1.2, 2.2, 2.7, 3.2, 3.8, 4.8, 5.4, 6, 8, 11.25, 16.5 };
	// In from the asphalt's edge: to nothing 1.2 m from the crown, a lane's outer wheel track (some 2.7 m out) swept cleaner.
	const FEdgeKnot EdgeInner[] = { { 1.2, 0 }, { 2.2, .45 }, { 2.7, .3 }, { 3.2, .85 }, { 3.8, 1 } };
	// The dust's lift (Dust, 1.13) taken back off the shoulder, less of it out on the verge; the shade's patches on the shoulder alone.
	const FEdgeKnot EdgeShoulderTone[] = { { 4, 1 }, { 4.8, .96 }, { 5.4, .9 }, { 6, .93 }, { 8, .98 }, { 11.25, 1 } };
	const FEdgeKnot EdgeShoulderOnly[] = { { 4.4, 0 }, { 4.8, 1 }, { 6, 1 }, { 7, 0 } };
	// Where a car stands: the shoulder and the near verge dark and packed, the asphalt's edge a little; its oil and the lip show through.
	const FEdgeKnot EdgeStandAcross[] = { { 3.8, 0 }, { 4.4, .5 }, { 4.8, 1 }, { 8, 1 }, { 11.25, .3 }, { 16.5, 0 } };
	const FEdgeKnot EdgeStandThin[] = { { 5.4, 0 }, { 6, 1 }, { 8, 1 }, { 11.25, 0 } };
	// Carried grit and dirt: on the asphalt from its edge in, none past the shoulder.
	const FEdgeKnot EdgeCarriedAcross[] = { { 1.2, 0 }, { 2.7, .3 }, { 3.2, .6 }, { 3.8, 1 }, { 4.8, 1 }, { 5.4, .3 }, { 6, 0 } };
	// The shoulder's own gravel, in patches along it, a little out onto the verge.
	const FEdgeKnot EdgeGravelAcross[] = { { 4.8, 1 }, { 5.4, 1 }, { 6, .5 }, { 8, 0 } };
	// The sheet: the first edge's place, with the columns the tongues, the wheel track and the shoulder need.
	void EdgeAddHighway2(FEdgeMesh& M, const FEdgePlan& P)
	{
		const int32 Cols = UE_ARRAY_COUNT(EdgeCols2);
		for (int32 Si = 0; Si < 2; ++Si)
		{
			const double Side = Si ? 1. : -1.;
			EdgeAddGrid(M, P.Rows.Num(), Cols, [&](int32 R, int32 C) -> FEdgeVertex
			{
				const FEdgeRow& Row = P.Rows[R];
				const FEdgeAt& A = P.At[Si][R];
				const double X = Side * EdgeCols2[Side < 0 ? Cols - 1 - C : C], Ax = FMath::Abs(X);
				const double Carried = FMath::Min(1., FMath::Max(A.Mouth, A.Exit) * EdgeRamp(Ax, EdgeCarriedAcross)), Stand = A.Stand * EdgeRamp(Ax, EdgeStandAcross);
				FLinearColor Tint = EdgeTintOn(X, Row);
				EdgeShade(Tint, EdgeRamp(Ax, EdgeShoulderTone) * (1 + .06 * A.Shade * EdgeRamp(Ax, EdgeShoulderOnly)) * (1 - .34 * Stand) * (1 - .38 * Carried));
				// At a dirt road's mouth the first edge stood back; here the asphalt keeps the dirt carried onto it (its shoulder is the mouth's).
				const bool bKeep = Ax <= 7 ? A.bKeep : EdgeKeepRoad(X, Row.Z);
				const double Keep = bKeep ? 1. : Ax <= 4.8 ? EdgeMouthKeep * A.Mouth : 0.;
				Tint.A = float(Keep * EdgeRamp(Ax, EdgeInner) * (1 - .4 * A.Stand * EdgeRamp(Ax, EdgeStandThin)));
				const double Sed = Ax < 4.8 ? FMath::Lerp(EdgeSandSed, EdgeGravelSed, Carried) : FMath::Max(.3 * A.Patch * EdgeRamp(Ax, EdgeGravelAcross), .34 * Stand);
				FEdgeVertex V{ FVector(X, FMath::Lerp(EdgeY(X, Row.Za), EdgeY(X, Row.Zb), Row.F), Row.Z), EdgeRuleUV(X, A), Tint };
				V.UV1 = FVector2f(float(Sed), 0.f);
				return V;
			});
		}
	}
	// The sand: a second sheet of the same rule over the asphalt only, its tongues on the first's, as thick as the wind; not over carried dirt.
	const double EdgeSandCols[] = { 1.2, 2.2, 2.7, 3.2, 3.8, 4.4, 4.85, 5.2 };
	const FEdgeKnot EdgeSandAcross[] = { { 1.2, 0 }, { 2.2, .4 }, { 2.7, .25 }, { 3.2, .8 }, { 3.8, 1 }, { 4.4, 1 }, { 4.85, .45 }, { 5.2, 0 } };
	void EdgeAddSand(FEdgeMesh& M, const FEdgePlan& P)
	{
		const int32 Cols = UE_ARRAY_COUNT(EdgeSandCols);
		for (int32 Si = 0; Si < 2; ++Si)
		{
			const double Side = Si ? 1. : -1.;
			EdgeAddGrid(M, P.Rows.Num(), Cols, [&](int32 R, int32 C) -> FEdgeVertex
			{
				const FEdgeRow& Row = P.Rows[R];
				const FEdgeAt& A = P.At[Si][R];
				const double X = Side * EdgeSandCols[Side < 0 ? Cols - 1 - C : C], Ax = FMath::Abs(X);
				FLinearColor Tint = EdgeTintOn(X, Row);
				Tint.A = float((A.bKeep ? 1. : 0.) * EdgeRamp(Ax, EdgeSandAcross) * FMath::Pow(A.E, .8) * (1 - FMath::Max(A.Mouth, A.Exit)));
				FEdgeVertex V{ FVector(X, FMath::Lerp(EdgeY(X, Row.Za), EdgeY(X, Row.Zb), Row.F), Row.Z), EdgeRuleUV(X, A), Tint };
				V.UV1 = FVector2f(float(EdgeSandSed), 0.f);
				return V;
			});
		}
	}
	// The solid lip: the ground's own soil from just inside the asphalt's edge (never short of it: the painted shoulder begins there) out
	// under the land as the first lip, its gravel in patches, darker and packed where a car stands. Down out of sight where the first one goes.
	const FEdgeKnot EdgeLipTone[] = { { 4.7, .97 }, { 5.25, .95 }, { 5.7, .95 }, { 6, .98 }, { 6.6, 1 } };
	const FEdgeKnot EdgeLipStand[] = { { 4.7, .7 }, { 5.25, 1 }, { 6, 1 }, { 6.6, 0 } };
	const FEdgeKnot EdgeLipGravel[] = { { 4.7, .8 }, { 5.25, 1 }, { 5.7, 1 }, { 6, .6 }, { 6.6, 0 } };
	void EdgeAddLip2(FEdgeMesh& M, const FEdgePlan& P)
	{
		const double Cols[] = { 4.75, 5.25, 5.7, 6, 6.6 };
		const int32 N = UE_ARRAY_COUNT(Cols);
		for (int32 Si = 0; Si < 2; ++Si)
		{
			const double Side = Si ? 1. : -1.;
			EdgeAddGrid(M, P.Rows.Num(), N, [&](int32 R, int32 C) -> FEdgeVertex
			{
				const FEdgeRow& Row = P.Rows[R];
				const FEdgeAt& A = P.At[Si][R];
				const int32 K = Side < 0 ? N - 1 - C : C;
				const double Ax = K == 0 ? 4.77 - .07 * A.Rag : Cols[K], X = Side * Ax;   // 3 to 10 cm in over the asphalt
				const double Y = FMath::Lerp(EdgeLipY(X, Row.Za), EdgeLipY(X, Row.Zb), Row.F) - (A.bKeep ? 0 : EdgeLipSink);
				FLinearColor Tint = EdgeTintOn(X, Row);
				EdgeShade(Tint, EdgeRamp(Ax, EdgeLipTone) * (1 + .05 * A.Shade * (K < N - 1 ? 1 : 0)) * (1 - .38 * A.Stand * EdgeRamp(Ax, EdgeLipStand)));
				FEdgeVertex V{ FVector(X, Y, Row.Z), FVector2f(float(X), float(Row.Z)), Tint };
				V.UV1 = FVector2f(float(FMath::Max(.3 * A.Patch * EdgeRamp(Ax, EdgeLipGravel), .34 * A.Stand * EdgeRamp(Ax, EdgeLipStand))), 0.f);
				return V;
			});
		}
	}
	// Pebbles where it is carried onto the asphalt: most against its edge, a few thrown further in; gravel size, as the edge's own stones.
	struct FEdgeScatter { double Z, Half, Side, AxIn, AxOut; int32 Count; };
	int32 EdgeSeed(double Z, double Side) { return 47911 + FMath::RoundToInt(Z * 10) * 7 + (Side < 0 ? 0 : 3301); }
	void EdgeAddSpill(AS47Web* W, int32 Parent, const TCHAR* Name, const FEdgePlan& P)
	{
		const FS47WebNode* Group = W->Node(Parent);
		USceneComponent* Under = Group ? Group->Comp.Get() : nullptr;
		UStaticMesh* Mesh = Under ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_Caliche_A.SM_CN_Caliche_A")) : nullptr;
		if (!Mesh) return;
		TArray<FEdgeScatter> Spots;
		for (const FEdgeSpan& S : P.Mouths) Spots.Add({ (S.Z0 + S.Z1) / 2, (S.Z1 - S.Z0) / 2 + 5, S.Side, 3.3, 5.05, 50 + 4 * int32(S.Z1 - S.Z0) });
		for (const FEdgeSpan& S : P.Stands)
		{
			const double Mid = (S.Z0 + S.Z1) / 2;
			Spots.Add({ Mid - S.Side * EdgeStandHalf, 5, S.Side, 3.9, 5.05, 45 });   // where it pulls out into the traffic
			Spots.Add({ Mid + S.Side * EdgeStandHalf, 3, S.Side, 4.3, 5.05, 15 });   // where it came off
			Spots.Add({ Mid, EdgeStandHalf - 2, S.Side, 5.1, 6.6, 30 });            // kicked about the shoulder where it stood
		}
		if (Spots.IsEmpty()) return;
		auto* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetCullDistances(4600, 5600);
		C->bAutoRebuildTreeOnInstanceChanges = false;
		C->SetupAttachment(Under);
		C->RegisterComponent();
		int32 Count = 0;
		for (const FEdgeScatter& S : Spots)
		{
			// (each spot its own seed, from where it is: the road's area and SARO's corridor lay the same stones at the same place)
			FRandomStream Random(EdgeSeed(S.Z, S.Side));
			for (int32 I = 0; I < S.Count; ++I)
			{
				const double Ax = S.AxOut - (S.AxOut - S.AxIn) * FMath::Pow(double(Random.FRand()), 1.8);
				const double Along = Random.FRand() - .5;
				const double Z = S.Z + (Along + Random.FRand() - .5) * S.Half, X = S.Side * Ax;
				const double Y = S47RoadShape::HLow(X, Z) + S47RoadShape::HwyLift(Ax) - .005;
				const double Scale = Random.FRand() < .1 ? double(Random.FRandRange(.16f, .22f)) : .07 + .08 * FMath::Square(double(Random.FRand()));
				C->AddInstance(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), S47Three::ToUE(X, Y, Z), FVector(Scale)), false);
				++Count;
			}
		}
		C->BuildTreeIfOutdated(false, true);
		EdgeRun.Pebbles += Count;
		EdgeRun.New.Add(W->AdoptNode(C, Parent, FString::Printf(TEXT("roadedge:%s2:spill"), Name)));
	}
	// FAB's road debris where it is carried on, and a standing car's oil (under where its engine stood, an older stain beside it).
	TArray<S47Fab1116::FRoadDecal> EdgeDecalPlan2(const FEdgePlan& P)
	{
		TArray<S47Fab1116::FRoadDecal> Out;
		const auto Add = [&Out](int32 Kind, double X, double Z, double Size, double Yaw)
		{
			S47Fab1116::FRoadDecal D;
			D.Kind = Kind; D.X = X; D.Z = Z; D.Length = D.Width = Size; D.Yaw = Yaw;
			Out.Add(D);
		};
		for (const FEdgeSpan& S : P.Mouths)
		{
			FRandomStream Random(EdgeSeed(S.Z0, S.Side) ^ 0x4712);
			for (double Z = S.Z0 - 3; Z <= S.Z1 + 3; Z += 3.5) Add(3, S.Side * Random.FRandRange(4.f, 4.6f), Z + Random.FRandRange(-1.f, 1.f), Random.FRandRange(1.f, 1.5f), Random.FRandRange(0.f, 360.f));
		}
		for (const FEdgeSpan& S : P.Stands)
		{
			FRandomStream Random(EdgeSeed(S.Z0, S.Side) ^ 0x4712);
			const double Mid = (S.Z0 + S.Z1) / 2, Out2 = Mid - S.Side * EdgeStandHalf;
			Add(3, S.Side * 4.4, Out2, 1.3, Random.FRandRange(0.f, 360.f));
			Add(3, S.Side * 4.6, Out2 + S.Side * 2.5, 1., Random.FRandRange(0.f, 360.f));
			// (oil runs the way the car stood: along the road, a yaw of 90)
			Add(0, S.Side * 6.5, Mid - S.Side * 1.5, 1.1, 90 + Random.FRandRange(-15.f, 15.f));
			Add(1, S.Side * 7.6, Mid + S.Side * 3, .9, 90 + Random.FRandRange(-20.f, 20.f));
		}
		return Out;
	}
	void EdgeMoveOld(int32 Node) { if (Node >= 0 && EdgeRun.Nodes.Remove(Node) > 0) EdgeRun.Old.Add(Node); }
	// One stretch of the second edge, under Parent: its sheet and sand in the first sheet's place (OldSheet), its solid lip in the first
	// lip's (OldLip), the spill and the decals. A first part with no second one built in its place stays shown either way.
	void EdgeBuild2(AS47Web* W, int32 Parent, const TCHAR* Name, double Z0, double Z1, UMaterialInterface* Sheet, UMaterialInterface* Sand, UMaterialInterface* Ground, int32 OldSheet, int32 OldLip)
	{
		const FEdgePlan P = EdgePlan2(Z0, Z1);
		const int32 Was = EdgeRun.Vertices;
		if (Sheet && OldSheet >= 0)
		{
			FEdgeMesh M;
			EdgeAddHighway2(M, P);
			if (EdgeAddRibbon(W, Parent, *FString::Printf(TEXT("S47RoadEdge%s2"), Name), M, Sheet, &EdgeRun.New) >= 0)
			{
				EdgeMoveOld(OldSheet);
				FEdgeMesh S;
				EdgeAddSand(S, P);
				if (Sand) EdgeAddRibbon(W, Parent, *FString::Printf(TEXT("S47RoadEdge%sSand"), Name), S, Sand, &EdgeRun.New, 1);
			}
		}
		if (Ground && OldLip >= 0)
		{
			FEdgeMesh M;
			EdgeAddLip2(M, P);
			if (EdgeAddRibbon(W, Parent, *FString::Printf(TEXT("S47RoadEdge%sLip2"), Name), M, Ground, &EdgeRun.New) >= 0) EdgeMoveOld(OldLip);
		}
		EdgeAddSpill(W, Parent, Name, P);
		S47Fab1116::LayRoadDecals(W, Parent, EdgeDecalPlan2(P), EdgeRun.Decals);
		EdgeRun.Vertices2 += EdgeRun.Vertices - Was;
		EdgeRun.Stands += P.Stands.Num();
		EdgeRun.Mouths += P.Mouths.Num();
	}

	void EdgeBuild(AS47Web* W)
	{
		EdgeRun.bTried = true;
		if (FParse::Param(FCommandLine::Get(), TEXT("S47RoadEdgeOff"))) { UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge off by -S47RoadEdgeOff")); return; }
		const int32 RoadRoot = W->Handle(TEXT("world.legs.road.area.group")), Site = W->Handle(TEXT("ext.group"));
		// FAB-1116: the asphalt scan on the strips and oil, patches and debris on the highway, when Tom's Megascans are imported.
		S47Fab1116::DressHighway(W, EdgeStrips, UE_ARRAY_COUNT(EdgeStrips));
		if (RoadRoot >= 0) S47Fab1116::AddRoadDecals(W, RoadRoot, -2000, 3400);
		// (and the edge from the Megascans ground's copy, when the ground is that copy: S47Fab1116::GroundMaterial gives both or neither)
		UMaterialInterface* Material = S47Fab1116::GroundMaterial() ? S47Fab1116::RoadEdgeMaterial() : nullptr;
		if (!Material && !FPackageName::DoesPackageExist(EdgeMaterialPackage)) { UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge is not imported: the road stays as it was")); return; }
		if (!Material) Material = LoadObject<UMaterialInterface>(nullptr, EdgeMaterialPath);
		if (!Material || RoadRoot < 0) { UE_LOG(LogS47RoadEdge, Warning, TEXT("S47: road edge: no material or no road node")); return; }
		const auto NewMid = [&]() -> UMaterialInstanceDynamic*
		{
			auto* Mid = UMaterialInstanceDynamic::Create(Material, W);
			// The same reason as the ground's (S47FreeformTerrain): the low mips of these sets read far paler than the full texture.
			Mid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
			if (UMaterialInstanceDynamic* Ground = S47FreeformTerrain::GroundMid(W)) Mid->CopyParameterOverrides(Ground);
			return Mid;
		};
		EdgeRun.Land = NewMid(); EdgeRun.Corridor = NewMid();
		// ROAD-EDGE-20261107-02: the second edge's own (its sheet and its sand, which is paler), so either edge can be shown at once.
		EdgeRun.Land2 = NewMid(); EdgeRun.Corridor2 = NewMid(); EdgeRun.Sand = NewMid(); EdgeRun.SandCorridor = NewMid();
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Weak : { EdgeRun.Sand, EdgeRun.SandCorridor }) if (UMaterialInstanceDynamic* Mid = Weak.Get()) Mid->SetVectorParameterValue(TEXT("Gain"), EdgeSandGain);
		const double Started = FPlatformTime::Seconds();
		int32 RoadSheet = -1, RoadLip = -1;
		{
			FEdgeMesh M;
			EdgeAddHighway(M, EdgeHighwayRows(-2000, 3400));
			RoadSheet = EdgeAddRibbon(W, RoadRoot, TEXT("S47RoadEdgeRoad"), M, EdgeRun.Land.Get());
		}
		UMaterialInstanceDynamic* Ground = S47FreeformTerrain::GroundMid(W);
		if (Ground)
		{
			FEdgeMesh M;
			EdgeAddLip(M, EdgeHighwayRows(-2000, 3400));
			RoadLip = EdgeAddRibbon(W, RoadRoot, TEXT("S47RoadEdgeRoadLip"), M, Ground);
		}
		EdgeAddStones(W, RoadRoot, TEXT("road"), -2000, 3396);
		const double Started2 = FPlatformTime::Seconds();
		EdgeBuild2(W, RoadRoot, TEXT("Road"), -2000, 3400, EdgeRun.Land2.Get(), EdgeRun.Sand.Get(), Ground, RoadSheet, RoadLip);
		double Second = FPlatformTime::Seconds() - Started2;
		if (W->Node(EdgeCorridorNode))
		{
			int32 CorridorSheet = -1, CorridorLip = -1;
			FEdgeMesh M;
			EdgeAddHighway(M, EdgeHighwayRows(S47RoadTerrain::SARO_FROM, 600));
			CorridorSheet = EdgeAddRibbon(W, EdgeCorridorNode, TEXT("S47RoadEdgeCorridor"), M, EdgeRun.Corridor.Get());
			if (Ground)
			{
				FEdgeMesh Lip;
				EdgeAddLip(Lip, EdgeHighwayRows(S47RoadTerrain::SARO_FROM, 600));
				CorridorLip = EdgeAddRibbon(W, EdgeCorridorNode, TEXT("S47RoadEdgeCorridorLip"), Lip, Ground);
			}
			EdgeAddStones(W, EdgeCorridorNode, TEXT("corridor"), S47RoadTerrain::SARO_FROM, 600);
			const double CorridorStarted = FPlatformTime::Seconds();
			EdgeBuild2(W, EdgeCorridorNode, TEXT("Corridor"), S47RoadTerrain::SARO_FROM, 600, EdgeRun.Corridor2.Get(), EdgeRun.SandCorridor.Get(), Ground, CorridorSheet, CorridorLip);
			Second += FPlatformTime::Seconds() - CorridorStarted;
		}
		if (Site >= 0)
		{
			FEdgeMesh M;
			EdgeAddSite(M);
			EdgeAddRibbon(W, Site, TEXT("S47RoadEdgeSite"), M, EdgeRun.Land.Get());
			if (Ground)
			{
				FEdgeMesh Lip;
				EdgeAddSiteLip(Lip);
				EdgeAddRibbon(W, Site, TEXT("S47RoadEdgeSiteLip"), Lip, Ground);
			}
		}
		UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge built in %.1f ms: %d vertices, %d triangles, %d instances, %d parts"), (FPlatformTime::Seconds() - Started) * 1000, EdgeRun.Vertices, EdgeRun.Triangles, EdgeRun.Instances, EdgeRun.Nodes.Num() + EdgeRun.Old.Num() + EdgeRun.New.Num());
		UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge 2 (s47.look.RoadEdge2) built in %.1f ms: %d parts in place of %d, %d vertices, %d places a car stands, %d dirt road mouths, %d pebbles, %d FAB decals"),
			Second * 1000, EdgeRun.New.Num(), EdgeRun.Old.Num(), EdgeRun.Vertices2, EdgeRun.Stands, EdgeRun.Mouths, EdgeRun.Pebbles, EdgeRun.Decals.Num());
	}
	// The ground's day and night (S47MesaRock::ApplyFreeformGround) go on this as they go on the ground, so the soil stays the same soil.
	void EdgeTone(AS47Web* W)
	{
		const UMaterialInstanceDynamic* Ground = S47FreeformTerrain::GroundMid(W);
		if (!Ground) return;
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Weak : { EdgeRun.Land, EdgeRun.Corridor, EdgeRun.Land2, EdgeRun.Corridor2, EdgeRun.Sand, EdgeRun.SandCorridor })
		{
			UMaterialInstanceDynamic* Mid = Weak.Get();
			if (!Mid) continue;
			for (const TCHAR* Name : { TEXT("GroundTint"), TEXT("CrustTint"), TEXT("GravelTint") })
			{
				FLinearColor Want, Have;
				if (Ground->GetVectorParameterValue(Name, Want) && (!Mid->GetVectorParameterValue(Name, Have) || !Have.Equals(Want, .001f))) Mid->SetVectorParameterValue(Name, Want);
			}
			for (const TCHAR* Name : { TEXT("GravelAmount"), TEXT("CrustAmount"), TEXT("WetK") }) // (WetK: the shower's wet, S47WeatherLive)
			{
				float Want = 0, Have = 0;
				if (Ground->GetScalarParameterValue(Name, Want) && (!Mid->GetScalarParameterValue(Name, Have) || !FMath::IsNearlyEqual(Have, Want, .001f))) Mid->SetScalarParameterValue(Name, Want);
			}
		}
	}
}

namespace S47RoadEdge
{
	void Reconcile(AS47Web* W, bool bOn)
	{
		if (!W) return;
		if (EdgeRun.World.Get() != W) { EdgeRun = FEdgeState(); EdgeRun.World = W; }
		bOn = bOn && S47FreeformTerrain::IsOn(W) && W->HighwayLandscapeReady();
		if (bOn && !EdgeRun.bTried) EdgeBuild(W);
		S47Fab1116::ShowRoadDecals(bOn); // (FAB-1116: none without the Megascans decals)
		S47Fab1116::DressSurfaces(W); // FAB-WORLD-20261119: the old asphalt on meshes takes the scan, everywhere
		S47PhotoTex2::Dress(W); // TEXTURES-PHOTO-20261112, second round (s47.look.PhotoTex2): barn boards, substation pad and gravel, motel pool deck, school VCT and chalkboards, farm house planks (and V1 linoleum, plaster)
		S47Fab1123::Reconcile(W); // FAB-1123 (s47.look.Fab1123): the stock tank's mud, Caliche's gravel lots, the two signs and the cacti follow the look
		if (EdgeRun.Nodes.IsEmpty() && EdgeRun.Old.IsEmpty() && EdgeRun.New.IsEmpty()) return;
		// ROAD-EDGE-20261107-02: the first edge or the second (s47.look.RoadEdge2), switched at once.
		const bool bSecond = CvEdge2.GetValueOnGameThread() != 0;
		if (bOn != EdgeRun.bShown || bSecond != EdgeRun.bSecond)
		{
			const bool bWas = EdgeRun.bShown;
			EdgeRun.bShown = bOn; EdgeRun.bSecond = bSecond;
			for (const int32 Node : EdgeRun.Nodes) W->SetVisible(Node, bOn);
			for (const int32 Node : EdgeRun.Old) W->SetVisible(Node, bOn && !bSecond);
			for (const int32 Node : EdgeRun.New) W->SetVisible(Node, bOn && bSecond);
			// A flat sheet needs no shadow, and over the land's bumps its edge draws one. Back in Story.
			if (bWas != bOn) for (const int32 Strip : EdgeStrips) if (const FS47WebNode* N = W->Node(Strip)) if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCastShadow(!bOn);
		}
		// The second edge's decals follow the road's own node, as FAB's do (a decal is no primitive: the node's visibility does not reach it).
		for (const TWeakObjectPtr<UDecalComponent>& Weak : EdgeRun.Decals)
			if (UDecalComponent* D = Weak.Get())
			{
				const USceneComponent* Under = D->GetAttachParent();
				const bool bWant = bOn && bSecond && (!Under || Under->IsVisible());
				if (D->IsVisible() != bWant) D->SetVisibility(bWant);
			}
		if (bOn) EdgeTone(W);
	}
	void Report(const AS47Web* W, TArray<FString>& Lines)
	{
		if (EdgeRun.World.Get() != W) { Lines.Add(TEXT("road edge: not built")); return; }
		Lines.Add(FString::Printf(TEXT("road edge: shown %d, %d parts, %d vertices, %d triangles, %d instances"), EdgeRun.bShown, EdgeRun.Nodes.Num() + EdgeRun.Old.Num() + EdgeRun.New.Num(), EdgeRun.Vertices, EdgeRun.Triangles, EdgeRun.Instances));
		Lines.Add(FString::Printf(TEXT("road edge 2: s47.look.RoadEdge2 %d, %d parts in place of %d, %d vertices, %d places a car stands, %d dirt road mouths, %d pebbles, %d FAB decals"),
			CvEdge2.GetValueOnGameThread(), EdgeRun.New.Num(), EdgeRun.Old.Num(), EdgeRun.Vertices2, EdgeRun.Stands, EdgeRun.Mouths, EdgeRun.Pebbles, EdgeRun.Decals.Num()));
	}
}
