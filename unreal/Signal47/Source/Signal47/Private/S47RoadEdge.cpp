#include "S47RoadEdge.h"
#include "S47PhotoTex2.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47FreeformTerrain.h"
#include "S47GrassWind.h"
#include "S47GroundCover.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47SaroSurfaces.h"
#include "S47Night.h"
#include "S47SaroHero.h"
#include "S47Nature.h"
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
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"
#include "Algo/Reverse.h"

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
	// SARO-ROADS-20261201 (TOM-1127-05, Tom: «veiene inn til SARO må gli inn i omgivelsene, for rette kanter»). EdgeBuildSaro below says what it does.
	TAutoConsoleVariable<int32> CvSaroRoads(TEXT("s47.look.SaroRoads"), 1,
		TEXT("SARO-ROADS-20261201: 1 the roads into SARO sit in the desert: the highway's stretch past the site and the lot's lane and lots with ragged soil lips over their edges, sand and grit tongues on the asphalt, gravel carried out where the lane meets the highway, a flared mouth, pebbles and tufts; 0 the site's first edge, as before. At once, either way."),
		ECVF_Default);

	struct FEdgeState
	{
		TWeakObjectPtr<AS47Web> World;
		TWeakObjectPtr<UMaterialInstanceDynamic> Land, Corridor, Land2, Corridor2, Sand, SandCorridor;
		TArray<int32> Nodes;          // shown while the edge is: the site's, the stones and grass
		TArray<int32> Old, New, Skirts;       // the first edge's parts the second one takes the place of, and the second edge's own
		TArray<TWeakObjectPtr<UDecalComponent>> Decals;   // the second edge's FAB decals (a decal is no primitive: shown by hand)
		bool bTried = false, bShown = false, bSecond = false;
		int32 Vertices = 0, Triangles = 0, Instances = 0;
		int32 Vertices2 = 0, Stands = 0, Mouths = 0, Pebbles = 0;
		// SARO-ROADS-20261201 (s47.look.SaroRoads): the site's first edge (sheet and lip), shown with 0; the roads' own parts, shown with 1
		TWeakObjectPtr<UMaterialInstanceDynamic> SaroSheet, SaroYardSheet;   // the plate's (the plain's soil) and the yard's (the corridor's, its ochre)
		TArray<int32> SiteOld, Saro;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> SaroFillets;   // the asphalt's flared mouth, in the lot's own material
		TWeakObjectPtr<UStaticMeshComponent> SaroParking;           // that material's holder (S47SaroArrival's continuous asphalt)
		double SaroParkingLookedAt = -1e9;
		bool bSaroShown = false;
		int32 SaroChains = 0, SaroVertices = 0, SaroPebbles = 0, SaroTufts = 0, SaroFilletCount = 0;
		double SaroMs = 0;
	};
	FEdgeState EdgeRun;

	struct FEdgeVertex { FVector Pos; FVector2f UV; FLinearColor Color; FVector2f UV1 = FVector2f(0.f, 0.f); };
	struct FEdgeMesh { TArray<FEdgeVertex> V; TArray<uint32> Indices; };

	double EdgeSign(double X) { return X < 0 ? -1. : 1.; }
	void EdgeRoadXZ(double LocalX, double Z, double& OutX, double& OutZ)
	{
		const S47RoadTerrain::FHighwaySample H = S47RoadTerrain::HighwayAt(Z);
		OutX = H.CenterX + LocalX * H.NormalX;
		OutZ = Z + LocalX * H.NormalZ;
	}
	// roadTerrain.ts tint: the desert's vertex colour, which the ground's material multiplies by.
	FLinearColor EdgeTint(double X, double Z)
	{
		const double N = .8 + .12 * FMath::Sin(X * .013) * FMath::Cos(Z * .011) + .16 * (S47RoadShape::Hash(FMath::RoundToDouble(X), FMath::RoundToDouble(Z)) - .5);
		const double Sand = .22 * S47RoadShape::WashAt(X, Z);
		return FLinearColor(float(N + Sand), float(N * .98 + Sand * .9), float(N * .95 + Sand * .75), 1.f);
	}
	double EdgeY(double X, double Z)
	{
		const double Ax = FMath::Abs(S47RoadTerrain::HighwaySignedOffset(X, Z));
		return S47RoadShape::HLow(X, Z) + (Ax <= S47RoadTerrain::HWY.Shoulder ? S47RoadShape::HwyLift(Ax) + EdgeLiftRoad : EdgeLiftLand);
	}
	// Where a lot, a sidewalk, the survey track, the old road or the ranch's road meets the highway the edge stands back: no dust over someone's apron.
	bool EdgeKeepRoad(double X, double Z)
	{
		const double Off = S47RoadTerrain::HighwaySignedOffset(X, Z);
		const double Side = EdgeSign(Off);
		double Sx = X, Sz = Z, Cx = X, Cz = Z;
		EdgeRoadXZ(Side * 5.9, Z, Sx, Sz);
		EdgeRoadXZ(Side * FMath::Max(FMath::Abs(Off), 7.), Z, Cx, Cz);
		return S47GroundCover::RoadSeam(Sx, Sz) > 0 && S47GroundCover::RoadCover(Cx, Cz) > 0;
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
		const double Ax = FMath::Abs(S47RoadTerrain::HighwaySignedOffset(X, Z));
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
				const double LocalX = Side * Cols[Side < 0 ? UE_ARRAY_COUNT(Cols) - 1 - C : C], Z = Spaced[R].X, Half = Spaced[R].Y / 2;
				double Wx = LocalX, Wz = Z, Wxa = LocalX, Wza = Z - Half, Wxb = LocalX, Wzb = Z + Half;
				EdgeRoadXZ(LocalX, Z, Wx, Wz);
				if (Half > 0) { EdgeRoadXZ(LocalX, Z - Half, Wxa, Wza); EdgeRoadXZ(LocalX, Z + Half, Wxb, Wzb); }
				const double Y = (Half > 0 ? (EdgeLipY(Wxa, Wza) + EdgeLipY(Wxb, Wzb)) / 2 : EdgeLipY(Wx, Wz)) - (EdgeKeepRoad(Wx, Wz) ? 0 : EdgeLipSink);
				const FLinearColor Tint = Half > 0 ? (EdgeTint(Wxa, Wza) + EdgeTint(Wxb, Wzb)) * .5f : EdgeTint(Wx, Wz);
				return { FVector(Wx, Y, Wz), FVector2f(float(LocalX), float(Z)), Tint };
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
				const double LocalX = Side * EdgeCols[Side < 0 ? Cols - 1 - C : C], Z = Spaced[R].X, Half = Spaced[R].Y / 2;
				double Wx = LocalX, Wz = Z, Wxa = LocalX, Wza = Z - Half, Wxb = LocalX, Wzb = Z + Half;
				EdgeRoadXZ(LocalX, Z, Wx, Wz);
				if (Half > 0) { EdgeRoadXZ(LocalX, Z - Half, Wxa, Wza); EdgeRoadXZ(LocalX, Z + Half, Wxb, Wzb); }
				const double Y = Half > 0 ? (EdgeY(Wxa, Wza) + EdgeY(Wxb, Wzb)) / 2 : EdgeY(Wx, Wz);
				FLinearColor Tint = Half > 0 ? (EdgeTint(Wxa, Wza) + EdgeTint(Wxb, Wzb)) * .5f : EdgeTint(Wx, Wz);
				Tint.A = EdgeKeepRoad(Wx, Wz) ? 1.f : 0.f;
				return { FVector(Wx, Y, Wz), FVector2f(float(LocalX), float(Z)), Tint };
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
	UStaticMesh* MakeEdgeMesh(AS47Web* W, const FName Name, const FEdgeMesh& M, UMaterialInterface* Material, bool bWithCollision = false)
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
		S.MaterialIndex = 0; S.FirstIndex = 0; S.NumTriangles = M.Indices.Num() / 3; S.MinVertexIndex = 0; S.MaxVertexIndex = Count - 1; S.bEnableCollision = bWithCollision; S.bCastShadow = false;
		L.Sections.Add(S);
		L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0; L.SourceMeshBounds = FBoxSphereBounds(Bounds);
		L.IndexBuffer.TrySetAllowCPUAccess(bWithCollision);
		L.IndexBuffer.SetIndices(M.Indices, EIndexBufferStride::Force32Bit);
		auto* Mesh = NewObject<UStaticMesh>(W, Name, RF_Transient);
		Mesh->bAllowCPUAccess = bWithCollision;
		Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
		FStaticMaterial Slot(Material);
		Slot.UVChannelData = FMeshUVChannelInfo(1.f);
		Mesh->GetStaticMaterials().Add(Slot);
		Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		Mesh->SetRenderData(MoveTemp(Data));
		Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));
		Mesh->InitResources();
		if (bWithCollision)
		{
			auto* Body = NewObject<UBodySetup>(Mesh, NAME_None, RF_Transient);
			Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
			Body->bMeshCollideAll = true;
			Body->bHasCookedCollisionData = true;
			Body->bNeverNeedsCookedCollisionData = false;
			Mesh->SetBodySetup(Body);
			Body->InvalidatePhysicsData();
			Body->CreatePhysicsMeshes();
		}
		EdgeRun.Vertices += Count; EdgeRun.Triangles += M.Indices.Num() / 3;
		return Mesh;
	}
	// The node it was taken in as (added to Into, the shown-with-the-edge list unless told), -1 when nothing was built.
	int32 EdgeAddRibbon(AS47Web* W, int32 Parent, const TCHAR* Name, const FEdgeMesh& M, UMaterialInterface* Material, TArray<int32>* Into = nullptr, int32 Sort = 0, bool bWithCollision = false)
	{
		const FS47WebNode* Group = W->Node(Parent);
		USceneComponent* Under = Group ? Group->Comp.Get() : nullptr;
		UStaticMesh* Mesh = Under && Material ? MakeEdgeMesh(W, FName(Name), M, Material, bWithCollision) : nullptr;
		if (!Mesh) { UE_LOG(LogS47RoadEdge, Warning, TEXT("S47: road edge %s: no node %d or no mesh"), Name, Parent); return -1; }
		auto* C = NewObject<UStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetMaterial(0, Material);
		if (bWithCollision) C->SetCollisionProfileName(TEXT("BlockAll"));
		C->SetCollisionEnabled(bWithCollision ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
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
				const double T = Random.FRand(), LocalX = Side * FMath::Lerp(K.MinX, K.MaxX, T * T);
				const double Pz = Z + Random.FRandRange(-.7f, .7f);
				double Wx = LocalX, Wz = Pz;
				EdgeRoadXZ(LocalX, Pz, Wx, Wz);
				if (!EdgeKeepRoad(Wx, Wz)) continue;
				const double Ax = FMath::Abs(LocalX);
				const double Y = S47RoadShape::HLow(Wx, Wz) + (Ax <= S47RoadTerrain::HWY.Shoulder ? S47RoadShape::HwyLift(Ax) : 0);
				const double Scale = K.Scale * Random.FRandRange(.65f, 1.25f);
				C->AddInstance(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), S47Three::ToUE(Wx, Y, Wz), FVector(Scale)), false);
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
				double Kx = Side * 5, Kz = Z;
				EdgeRoadXZ(Side * 5, Z, Kx, Kz);
				A.bKeep = EdgeKeepRoad(Kx, Kz);   // (the same for any x within 7 m)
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
				const double LocalX = Side * EdgeCols2[Side < 0 ? Cols - 1 - C : C], Ax = FMath::Abs(LocalX);
				double Wx = LocalX, Wz = Row.Z, Wxa = LocalX, Wza = Row.Za, Wxb = LocalX, Wzb = Row.Zb;
				EdgeRoadXZ(LocalX, Row.Z, Wx, Wz);
				if (Row.Za != Row.Z || Row.Zb != Row.Z) { EdgeRoadXZ(LocalX, Row.Za, Wxa, Wza); EdgeRoadXZ(LocalX, Row.Zb, Wxb, Wzb); } else { Wxa = Wxb = Wx; Wza = Wzb = Wz; }
				const double Carried = FMath::Min(1., FMath::Max(A.Mouth, A.Exit) * EdgeRamp(Ax, EdgeCarriedAcross)), Stand = A.Stand * EdgeRamp(Ax, EdgeStandAcross);
				FLinearColor Tint = EdgeTint(Wx, Wz);
				EdgeShade(Tint, EdgeRamp(Ax, EdgeShoulderTone) * (1 + .06 * A.Shade * EdgeRamp(Ax, EdgeShoulderOnly)) * (1 - .34 * Stand) * (1 - .38 * Carried));
				const bool bKeep = Ax <= 7 ? A.bKeep : EdgeKeepRoad(Wx, Wz);
				const double Keep = bKeep ? 1. : Ax <= 4.8 ? EdgeMouthKeep * A.Mouth : 0.;
				Tint.A = float(Keep * EdgeRamp(Ax, EdgeInner) * (1 - .4 * A.Stand * EdgeRamp(Ax, EdgeStandThin)));
				const double Sed = Ax < 4.8 ? FMath::Lerp(EdgeSandSed, EdgeGravelSed, Carried) : FMath::Max(.3 * A.Patch * EdgeRamp(Ax, EdgeGravelAcross), .34 * Stand);
				FEdgeVertex V{ FVector(Wx, FMath::Lerp(EdgeY(Wxa, Wza), EdgeY(Wxb, Wzb), Row.F), Wz), EdgeRuleUV(LocalX, A), Tint };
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
				const double LocalX = Side * EdgeSandCols[Side < 0 ? Cols - 1 - C : C], Ax = FMath::Abs(LocalX);
				double Wx = LocalX, Wz = Row.Z, Wxa = LocalX, Wza = Row.Za, Wxb = LocalX, Wzb = Row.Zb;
				EdgeRoadXZ(LocalX, Row.Z, Wx, Wz);
				if (Row.Za != Row.Z || Row.Zb != Row.Z) { EdgeRoadXZ(LocalX, Row.Za, Wxa, Wza); EdgeRoadXZ(LocalX, Row.Zb, Wxb, Wzb); } else { Wxa = Wxb = Wx; Wza = Wzb = Wz; }
				FLinearColor Tint = EdgeTint(Wx, Wz);
				Tint.A = float((A.bKeep ? 1. : 0.) * EdgeRamp(Ax, EdgeSandAcross) * FMath::Pow(A.E, .8) * (1 - FMath::Max(A.Mouth, A.Exit)));
				FEdgeVertex V{ FVector(Wx, FMath::Lerp(EdgeY(Wxa, Wza), EdgeY(Wxb, Wzb), Row.F), Wz), EdgeRuleUV(LocalX, A), Tint };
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
				const double Ax = K == 0 ? 4.77 - .07 * A.Rag : Cols[K], LocalX = Side * Ax;   // 3 to 10 cm in over the asphalt
				double Wx = LocalX, Wz = Row.Z, Wxa = LocalX, Wza = Row.Za, Wxb = LocalX, Wzb = Row.Zb;
				EdgeRoadXZ(LocalX, Row.Z, Wx, Wz);
				if (Row.Za != Row.Z || Row.Zb != Row.Z) { EdgeRoadXZ(LocalX, Row.Za, Wxa, Wza); EdgeRoadXZ(LocalX, Row.Zb, Wxb, Wzb); } else { Wxa = Wxb = Wx; Wza = Wzb = Wz; }
				const double Y = FMath::Lerp(EdgeLipY(Wxa, Wza), EdgeLipY(Wxb, Wzb), Row.F) - (A.bKeep ? 0 : EdgeLipSink);
				FLinearColor Tint = EdgeTint(Wx, Wz);
				EdgeShade(Tint, EdgeRamp(Ax, EdgeLipTone) * (1 + .05 * A.Shade * (K < N - 1 ? 1 : 0)) * (1 - .38 * A.Stand * EdgeRamp(Ax, EdgeLipStand)));
				FEdgeVertex V{ FVector(Wx, Y, Wz), FVector2f(float(LocalX), float(Row.Z)), Tint };
				V.UV1 = FVector2f(float(FMath::Max(.3 * A.Patch * EdgeRamp(Ax, EdgeLipGravel), .34 * A.Stand * EdgeRamp(Ax, EdgeLipStand))), 0.f);
				return V;
			});
		}
	}
	void EdgeAddHighwaySkirt(AS47Web* W, int32 Parent, UMaterialInterface* Ground, double Z0, double Z1, const TCHAR* Suffix)
	{
		if (!Ground || !S47RoadTerrain::LivingRoadsEnabled()) return;
		const double Cols[] = { 5.8, 6.6, 9.0, 14.0, 22.0, 36.0, 58.0, 86.0, 114.0 };
		const double Drops[] = { -.04, -.02, 0., 0., 0., 0., 0., 0., -.25 };
		const int32 N = UE_ARRAY_COUNT(Cols);
		const TArray<double> Rows = EdgeHighwayRows(Z0, Z1);
		FEdgeMesh M;
		for (const double Side : { -1., 1. })
		{
			EdgeAddGrid(M, Rows.Num(), N, [&](int32 R, int32 C) -> FEdgeVertex
			{
				const int32 K = Side < 0 ? N - 1 - C : C;
				const double LocalX = Side * Cols[K], Z = Rows[R];
				double Wx = LocalX, Wz = Z;
				EdgeRoadXZ(LocalX, Z, Wx, Wz);
				const bool bMouthKeep = K >= 2 || EdgeKeepRoad(Wx, Wz);
				const double Y = S47RoadShape::HLow(Wx, Wz) + Drops[K] - (bMouthKeep ? 0. : EdgeLipSink);
				FLinearColor Tint = EdgeTint(Wx, Wz);
				Tint.A = 1.f;
				return { FVector(Wx, Y, Wz), FVector2f(float(Wx), float(Wz)), Tint };
			});
		}
		EdgeAddRibbon(W, Parent, *FString::Printf(TEXT("S47RoadEdgeSkirt%s"), Suffix), M, Ground, &EdgeRun.Skirts, 0, true);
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
				const double Z = S.Z + (Along + Random.FRand() - .5) * S.Half, LocalX = S.Side * Ax;
				double Wx = LocalX, Wz = Z;
				EdgeRoadXZ(LocalX, Z, Wx, Wz);
				const double Y = S47RoadShape::HLow(Wx, Wz) + S47RoadShape::HwyLift(Ax) - .005;
				const double Scale = Random.FRand() < .1 ? double(Random.FRandRange(.16f, .22f)) : .07 + .08 * FMath::Square(double(Random.FRand()));
				C->AddInstance(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), S47Three::ToUE(Wx, Y, Wz), FVector(Scale)), false);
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

	// ---------- SARO-ROADS-20261201: the roads into SARO (s47.look.SaroRoads) ----------
	// TOM-1127-05 (Tom, 27 Nov: «veiene inn til SARO må gli inn i omgivelsene, for rette kanter»). Two roads come in: the highway's own 8 m
	// plate past the site (EdgeAddSite's first edge only: a ruled sheet and a ruled lip) and the lot's lane from it, with the lots it feeds
	// (S47SaroSurfaces, one flat sheet of asphalt cut on straight lines; SaroHero's decals break that line from close by, not from the road).
	// The same parts as the highway's second edge, laid along every edge where asphalt meets bare ground:
	//  - the sheet (M_S47_RoadEdge, the ground's own soil): its rule read across the edge, so sand and grit tongues reach in over the
	//    asphalt, longer where the wind has the road, and the soil lies on the land side as the land's own;
	//  - a solid lip of the ground's material over the join, its inner edge ragged (5 to 55 cm in, bitten in places as a crumbling edge is),
	//    falling under the land a few decimetres out, so no straight seam and no step is left to see;
	//  - where the lane meets the highway: a flared mouth (two fillets of the lot's own asphalt in place of the square corners), gravel
	//    carried out onto the highway's asphalt and pebbles thrown about it;
	//  - pebbles along every edge, dry grass along the highway's.
	// The lot's edges are found from the paving's own triangles (marching squares on S47SaroSurfaces::OnAsphalt, each crossing bisected to
	// the line), so a change to the paving is followed. On the yard side the sheet stops 60 cm out: SaroHero's shade decals lie on the land
	// there and draw on the opaque lip, never on a translucent sheet. All under ext.group (at the origin): site metres are its own.
	namespace SaroRoadsLocal
	{
		// (round 5) the land beside the plate is not always the site's flat -.62: by the lane's mouth and south of it the floor eases up to
		// the road's land (US47Night::SaroFloorAt), and the plate's sheet and lip lay under it there, leaving the ruled edge. Over the land
		// the plate's parts follow that floor where it stands higher.
		double PlateLand(const FVector2D& Q, double Lift, double AtLeast);
		// the web whose floor PlateLand reads; set while the parts are built
		TWeakObjectPtr<AS47Web> SeamWeb;
		constexpr double PlateTop = -.58, LotTop = S47SaroSurfaces::Height, YardSheetY = -.585, PlateSheetY = -.575;
		constexpr double WinX0 = -19.9, WinX1 = 42., WinZ0 = 4., WinZ1 = 32., Cell = .25;
		constexpr double MouthZ0 = 22., MouthZ1 = 27.;   // the lane's mouth on the highway's east edge (x -20)
		// The fillets of the flared mouth: the corner, the radius, and which way along z the fillet runs from the corner.
		struct FFillet { double Cx, Cz, R, Dir; };
		const FFillet Fillets[] = { { -20., MouthZ0, 1.6, -1. }, { -20., MouthZ1, 3.0, 1. } };
		struct FBox2 { double X0, X1, Z0, Z1; };
		// What the asphalt meets that is not bare ground: the floors (S47GroundCover RAISED), the truck ramp and pad (node 385), the walks
		// (S47SaroSurfaces' concrete, as S47SaroHeroDress lists them).
		const FBox2 NotLand[] = { { -6.7, 6.7, -5.9, 5.9 }, { -6.6, 2.6, 5.8, 11.1 }, { -7.6, -6.3, 4.75, 6.65 }, { 6.3, 11., -.6, 3.4 }, { 8., 11., -19.6, -.6 },
			{ 11., 12.6, -13.4, -8.6 }, { 11., 12.6, -1.9, -.6 }, { 6.6, 13., 3.4, 12.4 }, { 12.6, 19.2, -6., 1. }, { 20.2, 39., -5.9, 5.9 },
			{ 6.2, 13.2, -20., 16.8 }, { -20., -9.4, 5.1, 6.3 }, { -12.2, -11., 6.3, 10.5 }, { -8.725, -7.8, 10.5, 20.5 }, { -8.3, 5.95, 11.65, 12.75 },
			{ 4.85, 5.95, 12.75, 17.7 }, { 5.95, 7.3, 16.6, 17.7 }, { 20.1, 39.8, 5.9, 6.5 } };

		bool InFillet(double X, double Z)
		{
			for (const FFillet& F : Fillets)
			{
				const double U = X - F.Cx, V = (Z - F.Cz) * F.Dir;
				if (U >= 0 && V >= 0 && U <= F.R && V <= F.R && FMath::Square(U - F.R) + FMath::Square(V - F.R) >= F.R * F.R) return true;
			}
			return false;
		}
		bool OnLot(double X, double Z) { return X > -20.5 && X < 39.9 && Z > 6.4 && Z < 27.1 && S47SaroSurfaces::OnAsphalt(X, Z); }
		bool OnPlate(double X, double Z) { return FMath::Abs(X - EdgeSiteX) <= EdgeSiteHalf && Z >= EdgeSiteZ0 && Z <= EdgeSiteZ1 + 4; }
		bool Paved(double X, double Z) { return OnLot(X, Z) || OnPlate(X, Z) || InFillet(X, Z); }
		bool Paved(const FVector2D& P) { return Paved(P.X, P.Y); }
		double TopAt(const FVector2D& P) { return OnPlate(P.X, P.Y) ? PlateTop : LotTop; }
		bool Land(const FVector2D& P)
		{
			if (Paved(P)) return false;
			for (const FBox2& B : NotLand) if (P.X > B.X0 - .1 && P.X < B.X1 + .1 && P.Y > B.Z0 - .1 && P.Y < B.Z1 + .1) return false;
			return true;
		}

		// One edge: its points (site x, z), outward normals (to the land), metres along, how much it is an edge against land (0..1), and how
		// far an offset may go in or out before it folds over itself (the corners: a convex corner of the asphalt folds the inward offsets).
		struct FChain
		{
			TArray<FVector2D> P, N;
			TArray<double> S, Keep, CapIn, CapOut, Mouth;
			bool bPlate = false;
			double Side = 1, Seed = 0;
		};
		double Noise(double T) { return FMath::PerlinNoise1D(float(T)); }

		// The lot's edges in the window: marching squares on Paved, each crossing bisected to the line, the segments chained.
		TArray<FChain> YardChains()
		{
			const int32 NX = FMath::CeilToInt32((WinX1 - WinX0) / Cell) + 1, NZ = FMath::CeilToInt32((WinZ1 - WinZ0) / Cell) + 1;
			TArray<uint8> In;
			In.SetNumZeroed(NX * NZ);
			const auto Corner = [&](int32 I, int32 J) { return FVector2D(WinX0 + I * Cell, WinZ0 + J * Cell); };
			for (int32 J = 0; J < NZ; ++J) for (int32 I = 0; I < NX; ++I) In[J * NX + I] = Paved(Corner(I, J)) ? 1 : 0;
			TMap<int32, FVector2D> Cross;
			TMap<int32, TArray<int32, TInlineAllocator<2>>> Links;
			const auto Crossing = [&](int32 Id, const FVector2D& A, const FVector2D& B)
			{
				if (Cross.Contains(Id)) return;
				const bool bA = Paved(A);
				FVector2D Lo = A, Hi = B;
				for (int32 K = 0; K < 12; ++K) { const FVector2D Mid = (Lo + Hi) * .5; if (Paved(Mid) == bA) Lo = Mid; else Hi = Mid; }
				Cross.Add(Id, (Lo + Hi) * .5);
			};
			const auto Link = [&](int32 A, int32 B) { Links.FindOrAdd(A).Add(B); Links.FindOrAdd(B).Add(A); };
			for (int32 J = 0; J + 1 < NZ; ++J) for (int32 I = 0; I + 1 < NX; ++I)
			{
				const bool C0 = In[J * NX + I] != 0, C1 = In[J * NX + I + 1] != 0, C2 = In[(J + 1) * NX + I + 1] != 0, C3 = In[(J + 1) * NX + I] != 0;
				if (C0 == C1 && C1 == C2 && C2 == C3) continue;
				const int32 E0 = (J * NX + I) << 1, E1 = ((J * NX + I + 1) << 1) | 1, E2 = ((J + 1) * NX + I) << 1, E3 = ((J * NX + I) << 1) | 1;
				TArray<int32, TInlineAllocator<4>> Hit;
				if (C0 != C1) { Crossing(E0, Corner(I, J), Corner(I + 1, J)); Hit.Add(E0); }
				if (C1 != C2) { Crossing(E1, Corner(I + 1, J), Corner(I + 1, J + 1)); Hit.Add(E1); }
				if (C3 != C2) { Crossing(E2, Corner(I, J + 1), Corner(I + 1, J + 1)); Hit.Add(E2); }
				if (C0 != C3) { Crossing(E3, Corner(I, J), Corner(I, J + 1)); Hit.Add(E3); }
				if (Hit.Num() == 2) Link(Hit[0], Hit[1]);
				else if (Hit.Num() == 4) { if (C0) { Link(E0, E3); Link(E1, E2); } else { Link(E0, E1); Link(E2, E3); } }
			}
			TArray<FChain> Out;
			TSet<int32> Seen;
			const auto Walk = [&](int32 From)
			{
				FChain C;
				int32 At = From, Prev = -1;
				while (true)
				{
					Seen.Add(At);
					const FVector2D Pt = Cross[At];
					if (C.P.IsEmpty() || FVector2D::Distance(C.P.Last(), Pt) > .06) C.P.Add(Pt);
					int32 Next = -1;
					for (const int32 L : Links[At]) if (L != Prev && !Seen.Contains(L)) { Next = L; break; }
					if (Next < 0)
					{
						// (a loop: closed on its first point)
						bool bLoop = false;
						for (const int32 L : Links[At]) bLoop |= L == From && L != Prev && C.P.Num() > 3;
						if (bLoop) C.P.Add(C.P[0]);
						break;
					}
					Prev = At; At = Next;
				}
				if (C.P.Num() >= 4) Out.Add(MoveTemp(C));
			};
			for (const TPair<int32, TArray<int32, TInlineAllocator<2>>>& L : Links) if (L.Value.Num() == 1 && !Seen.Contains(L.Key)) Walk(L.Key);
			for (const TPair<int32, TArray<int32, TInlineAllocator<2>>>& L : Links) if (!Seen.Contains(L.Key)) Walk(L.Key);
			return Out;
		}
		// Normals, metres along, the keep, the caps. Turns the chain so that its rows and outward columns face up in EdgeAddGrid's terms
		// (rows along t, columns along n = (t.z, -t.x)).
		void Finish(FChain& C)
		{
			const int32 Num = C.P.Num();
			const auto Tangent = [&C, Num](int32 I) { return (C.P[FMath::Min(I + 2, Num - 1)] - C.P[FMath::Max(I - 2, 0)]).GetSafeNormal(); };
			int32 Vote = 0;
			for (int32 I = 0; I < Num; ++I)
			{
				const FVector2D T = Tangent(I), Right(T.Y, -T.X);
				const bool bOut = !Paved(C.P[I] + Right * .12) && Paved(C.P[I] - Right * .12), bIn = Paved(C.P[I] + Right * .12) && !Paved(C.P[I] - Right * .12);
				Vote += bOut ? 1 : bIn ? -1 : 0;
			}
			if (Vote < 0) Algo::Reverse(C.P);
			C.N.SetNum(Num); C.S.SetNum(Num); C.Keep.SetNum(Num); C.CapIn.SetNum(Num); C.CapOut.SetNum(Num); C.Mouth.SetNumZeroed(Num);
			for (int32 I = 0; I < Num; ++I)
			{
				const FVector2D T = Tangent(I);
				C.N[I] = FVector2D(T.Y, -T.X);
				C.S[I] = I ? C.S[I - 1] + FVector2D::Distance(C.P[I - 1], C.P[I]) : 0.;
			}
			// (the keep: land 60 cm out, eased along over some 75 cm)
			TArray<double> Raw;
			Raw.SetNum(Num);
			for (int32 I = 0; I < Num; ++I) Raw[I] = Land(C.P[I] + C.N[I] * .6) && Land(C.P[I] + C.N[I] * .2) ? 1. : 0.;
			for (int32 I = 0; I < Num; ++I)
			{
				double Sum = 0; int32 Count = 0;
				for (int32 K = FMath::Max(0, I - 3); K <= FMath::Min(Num - 1, I + 3); ++K) { Sum += Raw[K]; ++Count; }
				C.Keep[I] = Sum / Count;
			}
			// (the caps: the radius of the edge's turn, from the normals' change; a convex corner of the asphalt caps the inward offsets)
			TArray<double> In, OutCap;
			In.SetNum(Num); OutCap.SetNum(Num);
			for (int32 I = 0; I < Num; ++I)
			{
				In[I] = OutCap[I] = 100.;
				if (I == 0 || I + 1 == Num) continue;
				const FVector2D DP = C.P[I + 1] - C.P[I - 1], DN = C.N[I + 1] - C.N[I - 1];
				const double Turn = DN.Size();
				if (Turn < 1e-3) continue;
				const double Radius = .9 * DP.Size() / Turn;
				if (FVector2D::DotProduct(DP, DN) > 0) In[I] = Radius; else OutCap[I] = Radius;
			}
			for (int32 I = 0; I < Num; ++I)
			{
				double MinIn = 100., MinOut = 100.;
				for (int32 K = FMath::Max(0, I - 5); K <= FMath::Min(Num - 1, I + 5); ++K) { MinIn = FMath::Min(MinIn, In[K]); MinOut = FMath::Min(MinOut, OutCap[K]); }
				C.CapIn[I] = FMath::Max(MinIn, .05); C.CapOut[I] = FMath::Max(MinOut, .05);
			}
		}
		// The highway's plate, each side a straight chain the length of the site (rows 1 m apart). East: outward +x, rows along +z; west:
		// outward -x, rows along -z (EdgeAddGrid's facing). At the lane's mouth the east edge is no edge against land: there the inward part
		// carries the lane's gravel out instead (Mouth).
		FChain PlateChain(double Side, double Step)
		{
			FChain C;
			C.bPlate = true; C.Side = Side; C.Seed = Side > 0 ? 71. : 143.;
			const double X = EdgeSiteX + Side * EdgeSiteHalf;
			const int32 Rows = FMath::CeilToInt32((EdgeSiteZ1 - EdgeSiteZ0) / Step) + 1;
			for (int32 R = 0; R < Rows; ++R)
			{
				const double Z = Side > 0 ? FMath::Min(EdgeSiteZ0 + R * Step, EdgeSiteZ1) : FMath::Max(EdgeSiteZ1 - R * Step, EdgeSiteZ0);
				C.P.Add(FVector2D(X, Z)); C.N.Add(FVector2D(Side, 0));
				C.S.Add(R * Step);
				// (round 2: not the first edge's EdgeKeepSite, which also stood back at the ranch fence's end and the array's gravel, leaving
				// ruled stretches of bare edge by the lane's mouth; only paving and the walks stop it, as on the lot)
				C.Keep.Add(Land(FVector2D(X + Side * .6, Z)) && Land(FVector2D(X + Side * .2, Z)) ? 1. : 0.);
				C.CapIn.Add(100.); C.CapOut.Add(100.);
				C.Mouth.Add(Side > 0 ? 1 - S47RoadShape::Smooth(2, 9, FMath::Max3(MouthZ0 - Z, Z - MouthZ1, 0.)) : 0.);
			}
			return C;
		}

		double PlateLand(const FVector2D& Q, double Lift, double AtLeast)
		{
			return SeamWeb.IsValid() ? FMath::Max(AtLeast, US47Night::SaroFloorAt(SeamWeb.Get(), Q.X, Q.Y) + Lift) : AtLeast;
		}

		// Columns across, in metres out from the edge (the rule's 4.8 at 0): the highway's second edge's columns, and a short land side for the yard.
		const double PlateCols[] = { -3.6, -2.6, -2.1, -1.6, -1., -.5, 0., .3, .6, 1.2, 3.2, 6.45, 11.7 };
		const double YardCols[] = { -3.6, -2.6, -2.1, -1.6, -1., -.5, 0., .3, .6 };
		const FEdgeKnot YardLandAcross[] = { { 4.8, 1. }, { 5.1, .75 }, { 5.4, 0. } };
		const FEdgeKnot MouthApron[] = { { 4.8, .9 }, { 6., .7 }, { 8., 0. } };
		double Capped(const FChain& C, int32 I, double D) { return D < 0 ? -FMath::Min(-D, C.CapIn[I]) : FMath::Min(D, C.CapOut[I]); }

		void AddSheet(FEdgeMesh& M, const FChain& C)
		{
			const double* Cols = C.bPlate ? PlateCols : YardCols;
			const int32 NCol = C.bPlate ? UE_ARRAY_COUNT(PlateCols) : UE_ARRAY_COUNT(YardCols);
			EdgeAddGrid(M, C.P.Num(), NCol, [&](int32 R, int32 K) -> FEdgeVertex
			{
				const double D = Capped(C, R, Cols[K]);
				const FVector2D Q = C.P[R] + C.N[R] * D;
				const double Zr = C.P[R].Y + EdgeSiteToRoadZ, Ax = 4.8 + D;
				// The wind (as the highway's: the west edge takes more; the lot's lane a steady breath) and the rule's coordinates.
				FEdgeAt A;
				// (round 2: the plate's tongues barely read from the road; the open site gives the wind at least .6 of the road's full reach)
				A.E = C.bPlate ? FMath::Max(EdgeWind(C.Side, Zr), .6) : .35;
				A.U = C.bPlate ? EdgeAlong(C.Side, Zr) : C.S[R] + C.Seed;
				const bool bOver = Paved(Q);
				double Alpha = D < 0 ? EdgeRamp(Ax, EdgeInner) : C.bPlate ? 1. : EdgeRamp(Ax, YardLandAcross);
				// (in: only over asphalt; out: never over another asphalt, but at the lane's mouth (round 3): the dirt the tyres carry lies across
				// the join of the highway's asphalt and the lane's, an apron fading out a few metres up the lane)
				if (D < -.1 && !bOver) Alpha = 0;
				if (D > .15 && bOver) Alpha = C.Mouth[R] > 0 ? C.Mouth[R] * EdgeRamp(Ax, MouthApron) : 0.;
				const double Keep = D <= 0 ? FMath::Max(C.Keep[R], EdgeMouthKeep * C.Mouth[R]) : FMath::Max(C.Keep[R], C.Mouth[R]);
				FLinearColor Tint(.81f, .81f, .81f, 1.f);
				EdgeShade(Tint, (1 + .05 * Noise(C.S[R] * .047 + C.Seed)) * (1 - .3 * C.Mouth[R] * (D <= 0 ? 1 : 0)));
				Tint.A = float(FMath::Clamp(Alpha * Keep, 0., 1.));
				const double Y = bOver ? TopAt(Q) + .02 : C.bPlate ? PlateLand(Q, .035, PlateSheetY) : YardSheetY;
				FEdgeVertex V{ FVector(Q.X, Y, Q.Y), EdgeRuleUV(C.Side * Ax, A), Tint };
				// (sand on the asphalt, the lane's caliche a little coarser, gravel where it is carried out; on the land the shoulder's gravel in patches)
				const double Patch = S47RoadShape::Smooth(-.05, .45, Noise(C.S[R] * .083 + C.Seed * 1.3));
				V.UV1 = FVector2f(float(D < 0 ? FMath::Lerp(C.bPlate ? EdgeSandSed : .62, EdgeGravelSed, C.Mouth[R]) : .3 * Patch * EdgeRamp(Ax, EdgeGravelAcross)), 0.f);
				return V;
			});
		}
		// The lip, in runs where the edge is against land: 5 to 55 cm in over the asphalt (ragged, with bites), out and down under the land.
		void AddLip(FEdgeMesh& M, const FChain& C)
		{
			constexpr int32 NCol = 5;
			int32 From = -1;
			// (round 2, seen from the road: the plate's soil met its painted edge line on a ruler-straight boundary; its lip now eats in
			// further, over the line in places as sand does a worn line, and its edge is broken finer)
			const auto Run = [&](int32 R0, int32 R1)
			{
				if (R1 - R0 < 2) return;
				EdgeAddGrid(M, R1 - R0 + 1, NCol, [&](int32 Rr, int32 K) -> FEdgeVertex
				{
					const int32 R = R0 + Rr;
					const double S = C.S[R] + C.Seed;
					const double Bite = S47RoadShape::Smooth(.25, .6, Noise(S * .37 + 17.3));
					const double Rag = .5 + .5 * Noise(S * 1.3 + 3.1);
					const double Fine = .5 + .5 * Noise(S * 4.7 + 41.9);
					const double Depth = FMath::Min(C.bPlate ? FMath::Clamp(.08 + .22 * Rag + .62 * Bite + .1 * Fine, .06, .95) : FMath::Clamp(.8 * (.05 + .16 * Rag + .32 * Bite) + .06 * Fine, .04, .55), C.CapIn[R]);
					const double Cols[NCol] = { -Depth, -.45 * Depth, 0., .35, .7 };
					const double D = K < 3 ? Cols[K] : FMath::Min(Cols[K], C.CapOut[R]);
					const FVector2D Q = C.P[R] + C.N[R] * D;
					const double Top = TopAt(C.P[R] - C.N[R] * .05);
					double Ys[NCol] = { Top + .004, Top + .006, Top + .004, -.62, -.72 };
					if (C.bPlate && K >= 3) Ys[K] = PlateLand(Q, K == 3 ? -.005 : -.1, Ys[K]);
					FLinearColor Tint(.8f, .8f, .8f, 1.f);
					// (the tar's side packed and darker, as tyres leave an edge)
					EdgeShade(Tint, (K < 2 ? .92 : K == 2 ? .96 : 1.) * (1 + .04 * Noise(S * .05 + 5.)));
					FEdgeVertex V{ FVector(Q.X, Ys[K], Q.Y), FVector2f(float(Q.X), float(Q.Y)), Tint };
					const double Patch = S47RoadShape::Smooth(-.05, .45, Noise(S * .083 + 9.7));
					const double Gravel[NCol] = { .42, .38, .3, .18 * Patch, 0. };
					V.UV1 = FVector2f(float(Gravel[K]), 0.f);
					return V;
				});
			};
			for (int32 R = 0; R <= C.P.Num(); ++R)
			{
				const bool bEdge = R < C.P.Num() && C.Keep[R] > .5;
				if (bEdge && From < 0) From = R;
				else if (!bEdge && From >= 0) { Run(From, R - 1); From = -1; }
			}
		}
		// The asphalt's flared mouth: the two corners where the lane meets the highway rounded with the lot's own asphalt (a fan, wound as
		// the paving is: (b - a) x (c - a) > 0 in x, z).
		TArray<FVector2D> FilletTriangles()
		{
			TArray<FVector2D> Out;
			for (const FFillet& F : Fillets)
			{
				const FVector2D Corner(F.Cx, F.Cz), Centre(F.Cx + F.R, F.Cz + F.Dir * F.R);
				constexpr int32 Steps = 10;
				for (int32 K = 0; K < Steps; ++K)
				{
					const auto At = [&](int32 I) { const double A = UE_DOUBLE_PI * .5 * I / Steps; return Centre + FVector2D(-F.R * FMath::Cos(A), -F.Dir * F.R * FMath::Sin(A)); };
					FVector2D A = At(K), B = At(K + 1);
					if ((A.X - Corner.X) * (B.Y - Corner.Y) - (A.Y - Corner.Y) * (B.X - Corner.X) < 0) Swap(A, B);
					Out.Append({ Corner, A, B });
				}
			}
			return Out;
		}
	}

	// Pebbles (the edge's caliche stones at gravel size) along every edge, thicker at the lane's mouth; dry grass along the highway's.
	void EdgeAddSaroScatter(AS47Web* W, int32 Parent, const TArray<SaroRoadsLocal::FChain>& Chains)
	{
		using namespace SaroRoadsLocal;
		const FS47WebNode* Group = W->Node(Parent);
		USceneComponent* Under = Group ? Group->Comp.Get() : nullptr;
		if (!Under) return;
		const auto Hism = [&](const TCHAR* Id, int32 Cull, bool bGrass) -> UHierarchicalInstancedStaticMeshComponent*
		{
			const FString MeshName = FString(TEXT("SM_CN_")) + Id;
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(TEXT("/Game/CalicheStreet/NatureVegetation/") + MeshName + TEXT(".") + MeshName));
			if (!Mesh) return nullptr;
			auto* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(W);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetCullDistances(int32(Cull * .82), Cull);
			C->SetCanEverAffectNavigation(false);
			C->bAutoRebuildTreeOnInstanceChanges = false;
			if (bGrass) S47GrassWind::Apply(C, Id);
			C->SetupAttachment(Under);
			C->RegisterComponent();
			return C;
		};
		UHierarchicalInstancedStaticMeshComponent* Stones = Hism(TEXT("Caliche_A"), 5600, false);
		UHierarchicalInstancedStaticMeshComponent* Tufts = Hism(TEXT("Grass_A"), 13000, true);
		FRandomStream Random(1127051);
		// (the visible surface: the asphalt, or the higher of the lip's fall and the land; the plate's land lies some 5 cm under the lot's)
		const auto Stone = [&](const FVector2D& Q, double D, bool bPlate, double Scale)
		{
			if (!Stones) return;
			const double Lip = D <= .35 ? FMath::Lerp(LotTop + .004, -.62, FMath::Clamp(D / .35, 0., 1.)) : FMath::Lerp(-.62, -.72, FMath::Clamp((D - .35) / .35, 0., 1.));
			const double Y = Paved(Q) ? TopAt(Q) - .005 : FMath::Max(Lip, bPlate ? -.65 : -.62) - .01;
			Stones->AddInstance(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), S47Three::ToUE(Q.X, Y, Q.Y), FVector(Scale)), false);
			++EdgeRun.SaroPebbles;
		};
		const auto StoneScale = [&]() { return Random.FRand() < .1f ? double(Random.FRandRange(.16f, .22f)) : .06 + .08 * FMath::Square(double(Random.FRand())); };
		for (const FChain& C : Chains)
		{
			const double Step = C.bPlate ? 1. : .5;
			double Next = 0;
			for (int32 R = 0; R < C.P.Num(); ++R)
			{
				if (C.S[R] < Next) continue;
				Next = C.S[R] + Step;
				const double Patch = .35 + .65 * S47RoadShape::Smooth(-.2, .5, SaroRoadsLocal::Noise(C.S[R] * .11 + C.Seed + 7));
				const double Keep = FMath::Max(C.Keep[R], C.Mouth[R]);
				if (Keep < .5) continue;
				// (most against the edge, a few thrown in over the asphalt, some kicked out onto the land)
				const int32 Count = Random.FRand() < (C.bPlate ? .55 : .45) * Patch ? 1 + (Random.FRand() < .3f ? 1 : 0) : 0;
				for (int32 K = 0; K < Count; ++K)
				{
					const double D = -1.1 + 2.4 * FMath::Pow(double(Random.FRand()), 1.6) * (Random.FRand() < .5f ? .5 : 1.);
					const FVector2D Q = C.P[R] + C.N[R] * Capped(C, R, D) + FVector2D(C.N[R].Y, -C.N[R].X) * Random.FRandRange(-.4f, .4f);
					if (!Paved(Q) && !Land(Q)) continue;
					Stone(Q, Capped(C, R, D), C.bPlate, StoneScale());
				}
				if (C.bPlate && Tufts && C.Keep[R] > .5 && Random.FRand() < .12 * Patch)
				{
					const FVector2D Q = C.P[R] + C.N[R] * (.7 + 3.3 * FMath::Square(double(Random.FRand())));
					if (Land(Q))
					{
						Tufts->AddInstance(FTransform(FRotator(0, Random.FRandRange(0.f, 360.f), 0), S47Three::ToUE(Q.X, -.64, Q.Y), FVector(.68 * Random.FRandRange(.65f, 1.2f))), false);
						++EdgeRun.SaroTufts;
					}
				}
			}
		}
		// the lane's mouth: gravel carried out onto the highway's east lane, thinning across it
		for (int32 K = 0; K < 70; ++K)
		{
			const double In = 3.6 * FMath::Pow(double(Random.FRand()), 1.7);
			const FVector2D Q(EdgeSiteX + EdgeSiteHalf - In, Random.FRandRange(float(MouthZ0 - 3.), float(MouthZ1 + 4.)));
			Stone(Q, -In, true, StoneScale());
		}
		for (UHierarchicalInstancedStaticMeshComponent* C : { Stones, Tufts })
		{
			if (!C) continue;
			C->BuildTreeIfOutdated(false, true);
			EdgeRun.Saro.Add(W->AdoptNode(C, Parent, FString::Printf(TEXT("roadedge:saro:%s"), C == Stones ? TEXT("pebbles") : TEXT("tufts"))));
		}
	}
	// SARO-ROADS-20261201: the parts (SaroRoadsLocal above), under the site's node. Sheet: the site's sheet material (Sheet); lip: the ground's.
	void EdgeBuildSaro(AS47Web* W, int32 Site, UMaterialInterface* Sheet, UMaterialInterface* Ground, UMaterialInterface* YardSheet, UMaterialInterface* YardGround)
	{
		using namespace SaroRoadsLocal;
		const double Started = FPlatformTime::Seconds();
		const int32 Was = EdgeRun.Vertices;
		SeamWeb = W;
		TArray<FChain> Chains = YardChains();
		for (int32 I = 0; I < Chains.Num(); ++I) { Finish(Chains[I]); Chains[I].Seed = 311. * (I + 1); }
		const int32 Yard = Chains.Num();
		Chains.Add(PlateChain(1, 1.)); Chains.Add(PlateChain(-1, 1.));
		// The yard's land is the corridor's ground (S47FreeformTerrain::CorridorMid, node 953) under SaroHero's ochre decals, the plate's the
		// plain's: each its own sheet and lip. The yard's lip is that ground's own material, so the decals lie on it as on the land beside it.
		FEdgeMesh SheetMesh, LipMesh, YardSheetMesh, YardLipMesh;
		for (int32 I = 0; I < Chains.Num(); ++I) AddSheet(I < Yard ? YardSheetMesh : SheetMesh, Chains[I]);
		// (the plate's lip in rows of 25 cm, so its ragged edge is as fine as the lot's)
		for (int32 I = 0; I < Chains.Num(); ++I) AddLip(I < Yard ? YardLipMesh : LipMesh, I < Yard ? Chains[I] : PlateChain(Chains[I].Side, .25));
		if (Sheet) EdgeAddRibbon(W, Site, TEXT("S47SaroRoadsSheet"), SheetMesh, Sheet, &EdgeRun.Saro);
		if (Ground) EdgeAddRibbon(W, Site, TEXT("S47SaroRoadsLip"), LipMesh, Ground, &EdgeRun.Saro);
		if (YardSheet) EdgeAddRibbon(W, Site, TEXT("S47SaroRoadsYardSheet"), YardSheetMesh, YardSheet, &EdgeRun.Saro);
		if (YardGround) EdgeAddRibbon(W, Site, TEXT("S47SaroRoadsYardLip"), YardLipMesh, YardGround, &EdgeRun.Saro);
		EdgeAddSaroScatter(W, Site, Chains);
		SeamWeb.Reset();
		// the flared mouth, in the lot's own asphalt (S47SaroArrival's choice; Reconcile keeps it to what the lot has at the time, wet or dry)
		const FS47WebNode* Group = W->Node(Site);
		UMaterialInterface* Asphalt = S47Fab1116::LotAsphalt();
		if (!Asphalt) Asphalt = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Backdrop/M_S47_ParkingAsphalt.M_S47_ParkingAsphalt"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		const TArray<FVector2D> Tris = FilletTriangles();
		if (UStaticMesh* Mesh = Group && Group->Comp.IsValid() && Asphalt ? S47SaroSurfaces::Flat(W, Asphalt, Tris, LotTop) : nullptr)
		{
			auto* C = NewObject<UStaticMeshComponent>(W);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Mesh);
			C->SetMaterial(0, Asphalt);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetCanEverAffectNavigation(false);
			C->SetupAttachment(Group->Comp.Get());
			C->RegisterComponent();
			C->SetWorldTransform(FTransform::Identity);
			EdgeRun.Saro.Add(W->AdoptNode(C, Site, TEXT("roadedge:saro:mouth")));
			EdgeRun.SaroFillets.Add(C);
			EdgeRun.SaroFilletCount = Tris.Num() / 3;
		}
		EdgeRun.SaroChains = Chains.Num();
		EdgeRun.SaroVertices = EdgeRun.Vertices - Was;
		EdgeRun.SaroMs = (FPlatformTime::Seconds() - Started) * 1000;
		UE_LOG(LogS47RoadEdge, Display, TEXT("S47: SARO roads (s47.look.SaroRoads) built in %.1f ms: %d edges (%d of the lot's), %d vertices, %d pebbles, %d tufts, the mouth %d triangles"),
			EdgeRun.SaroMs, EdgeRun.SaroChains, Yard, EdgeRun.SaroVertices, EdgeRun.SaroPebbles, EdgeRun.SaroTufts, EdgeRun.SaroFilletCount);
	}
	// The mouth's asphalt as the lot's is now (SaroHero's wet copy comes and goes): the lot's holder found once (looked for every 3 s till then).
	void EdgeSaroMouthMaterial(AS47Web* W)
	{
		if (EdgeRun.SaroFillets.IsEmpty()) return;
		UStaticMeshComponent* Parking = EdgeRun.SaroParking.Get();
		if (!Parking)
		{
			const double Now = FPlatformTime::Seconds();
			if (Now - EdgeRun.SaroParkingLookedAt < 3) return;
			EdgeRun.SaroParkingLookedAt = Now;
			for (int32 I = 0; const FS47WebNode* N = W->Node(I); ++I)
				if (N->Name == TEXT("arrival:continuousAsphalt")) { Parking = Cast<UStaticMeshComponent>(N->Comp.Get()); break; }
			if (!Parking) return;
			EdgeRun.SaroParking = Parking;
		}
		// (and hidden with the lot when S47SaroArrival hides it; HiddenInGame, so the node's own visibility stays the switch's)
		for (const TWeakObjectPtr<UStaticMeshComponent>& Weak : EdgeRun.SaroFillets) if (UStaticMeshComponent* C = Weak.Get()) if (C->bHiddenInGame == Parking->IsVisible()) C->SetHiddenInGame(!Parking->IsVisible());
		UMaterialInterface* Want = Parking->GetMaterial(0);
		if (!Want) return;
		for (const TWeakObjectPtr<UStaticMeshComponent>& Weak : EdgeRun.SaroFillets) if (UStaticMeshComponent* C = Weak.Get()) if (C->GetMaterial(0) != Want) C->SetMaterial(0, Want);
	}

	void EdgeBuild(AS47Web* W)
	{
		EdgeRun.bTried = true;
		if (FParse::Param(FCommandLine::Get(), TEXT("S47RoadEdgeOff"))) { UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge off by -S47RoadEdgeOff")); return; }
		const bool bSkipRoad = W->HasBakedTerrainRoads();
		const int32 RoadRoot = W->Handle(TEXT("world.legs.road.area.group")), Site = W->Handle(TEXT("ext.group"));
		// FAB-1116: the asphalt scan on the strips and oil, patches and debris on the highway, when Tom's Megascans are imported.
		TArray<int32> LiveStrips;
		for (const int32 Strip : EdgeStrips) if (!W->IsDetachedBakedTerrainNode(Strip)) LiveStrips.Add(Strip);
		if (LiveStrips.Num() > 0) S47Fab1116::DressHighway(W, LiveStrips.GetData(), LiveStrips.Num());
		if (!bSkipRoad && RoadRoot >= 0) S47Fab1116::AddRoadDecals(W, RoadRoot, -2000, 3400);
		// (and the edge from the Megascans ground's copy, when the ground is that copy: S47Fab1116::GroundMaterial gives both or neither)
		UMaterialInterface* Material = S47Fab1116::GroundMaterial() ? S47Fab1116::RoadEdgeMaterial() : nullptr;
		if (!Material && !FPackageName::DoesPackageExist(EdgeMaterialPackage)) { UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge is not imported: the road stays as it was")); return; }
		if (!Material) Material = LoadObject<UMaterialInterface>(nullptr, EdgeMaterialPath);
		if (!Material || (!bSkipRoad && RoadRoot < 0)) { UE_LOG(LogS47RoadEdge, Warning, TEXT("S47: road edge: no material or no road node")); return; }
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
		double Second = 0;
		UMaterialInstanceDynamic* Ground = S47FreeformTerrain::GroundMid(W);
		if (!bSkipRoad && RoadRoot >= 0)
		{
			int32 RoadSheet = -1, RoadLip = -1;
			{
				FEdgeMesh M;
				EdgeAddHighway(M, EdgeHighwayRows(-2000, 3400));
				RoadSheet = EdgeAddRibbon(W, RoadRoot, TEXT("S47RoadEdgeRoad"), M, EdgeRun.Land.Get());
			}
			if (Ground)
			{
				FEdgeMesh M;
				EdgeAddLip(M, EdgeHighwayRows(-2000, 3400));
				RoadLip = EdgeAddRibbon(W, RoadRoot, TEXT("S47RoadEdgeRoadLip"), M, Ground);
			}
			EdgeAddStones(W, RoadRoot, TEXT("road"), -2000, 3396);
			EdgeAddHighwaySkirt(W, RoadRoot, Ground, 40, 360, TEXT("North"));
			EdgeAddHighwaySkirt(W, RoadRoot, Ground, 620, 1940, TEXT("South"));
			const double Started2 = FPlatformTime::Seconds();
			EdgeBuild2(W, RoadRoot, TEXT("Road"), -2000, 3400, EdgeRun.Land2.Get(), EdgeRun.Sand.Get(), Ground, RoadSheet, RoadLip);
			Second = FPlatformTime::Seconds() - Started2;
		}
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
			// (SARO-ROADS-20261201: the site's first edge is shown with s47.look.SaroRoads 0 only, the roads' own parts with 1)
			FEdgeMesh M;
			EdgeAddSite(M);
			EdgeAddRibbon(W, Site, TEXT("S47RoadEdgeSite"), M, EdgeRun.Land.Get(), &EdgeRun.SiteOld);
			if (Ground)
			{
				FEdgeMesh Lip;
				EdgeAddSiteLip(Lip);
				EdgeAddRibbon(W, Site, TEXT("S47RoadEdgeSiteLip"), Lip, Ground, &EdgeRun.SiteOld);
			}
			EdgeRun.SaroSheet = NewMid();
			UMaterialInstanceDynamic* Yard = S47FreeformTerrain::CorridorMid(W);
			EdgeRun.SaroYardSheet = NewMid();
			if (Yard && EdgeRun.SaroYardSheet.IsValid()) EdgeRun.SaroYardSheet->CopyParameterOverrides(Yard);
			EdgeBuildSaro(W, Site, EdgeRun.SaroSheet.Get(), Ground, EdgeRun.SaroYardSheet.Get(), Yard ? Yard : Ground);
		}
		UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge built in %.1f ms: %d vertices, %d triangles, %d instances, %d parts"), (FPlatformTime::Seconds() - Started) * 1000, EdgeRun.Vertices, EdgeRun.Triangles, EdgeRun.Instances, EdgeRun.Nodes.Num() + EdgeRun.Old.Num() + EdgeRun.New.Num());
		UE_LOG(LogS47RoadEdge, Display, TEXT("S47: road edge 2 (s47.look.RoadEdge2) built in %.1f ms: %d parts in place of %d, %d vertices, %d places a car stands, %d dirt road mouths, %d pebbles, %d FAB decals"),
			Second * 1000, EdgeRun.New.Num(), EdgeRun.Old.Num(), EdgeRun.Vertices2, EdgeRun.Stands, EdgeRun.Mouths, EdgeRun.Pebbles, EdgeRun.Decals.Num());
	}
	// The ground's day and night (S47MesaRock::ApplyFreeformGround) go on this as they go on the ground, so the soil stays the same soil.
	void EdgeTone(AS47Web* W)
	{
		const UMaterialInstanceDynamic* Plain = S47FreeformTerrain::GroundMid(W);
		if (!Plain) return;
		const UMaterialInstanceDynamic* Yard = S47FreeformTerrain::CorridorMid(W);
		for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Weak : { EdgeRun.Land, EdgeRun.Corridor, EdgeRun.Land2, EdgeRun.Corridor2, EdgeRun.Sand, EdgeRun.SandCorridor, EdgeRun.SaroSheet, EdgeRun.SaroYardSheet })
		{
			UMaterialInstanceDynamic* Mid = Weak.Get();
			if (!Mid) continue;
			// (SARO-ROADS-20261201: the yard's sheet takes the corridor's ground, the yard's own)
			const UMaterialInstanceDynamic* Ground = Weak == EdgeRun.SaroYardSheet && Yard ? Yard : Plain;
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
		// SARO-ROADS-20261201: SaroHero lays its ochre over the yard's land as decals, which draw on the lip but never on a translucent sheet:
		// the yard's sheet takes the same ochre through its gain (measured at 11:00: the bare sheet 191,137,89 against the ochred land 156,98,55
		// sRGB, a linear ratio of about .63 .48 .40 at OchreTone 2.6), in proportion to the decals' own colour (OchreTone x S47Nature::SaroOchre).
		// (Wet and Night are not followed here: SaroHero dims its ochre for them, this gain does not; known, left as it is)
		if (UMaterialInstanceDynamic* Mid = EdgeRun.SaroYardSheet.Get(); Mid && EdgeRun.bSaroShown && CvSaroRoads.GetValueOnGameThread() != 0)
		{
			const FS47SaroHero::FTable T = FS47SaroHero::Table();
			const float O = FMath::Clamp(T.Ochre, 0.f, 1.f) * FMath::Clamp(T.OchreShade, 0.f, 1.f) * FMath::Clamp(FS47SaroHero::Amount(), 0.f, 1.f);
			const float Tone = FMath::Clamp(T.OchreTone * S47Nature::SaroOchre(), .1f, 6.f) / 2.6f;
			const FLinearColor Want = FMath::Lerp(FLinearColor::White, FLinearColor(.66f * Tone, .5f * Tone, .42f * Tone, 1.f), FMath::Clamp(O / .9f, 0.f, 1.f));
			FLinearColor Have;
			if (!Mid->GetVectorParameterValue(TEXT("Gain"), Have) || !Have.Equals(Want, .002f)) Mid->SetVectorParameterValue(TEXT("Gain"), Want);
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
		if (EdgeRun.Nodes.IsEmpty() && EdgeRun.Old.IsEmpty() && EdgeRun.New.IsEmpty() && EdgeRun.Skirts.IsEmpty() && EdgeRun.SiteOld.IsEmpty() && EdgeRun.Saro.IsEmpty()) return;
		// SARO-ROADS-20261201: the roads into SARO or the site's first edge (s47.look.SaroRoads), switched at once.
		const bool bSaro = CvSaroRoads.GetValueOnGameThread() != 0;
		if (bOn != EdgeRun.bShown || bSaro != EdgeRun.bSaroShown)
		{
			EdgeRun.bSaroShown = bSaro;
			for (const int32 Node : EdgeRun.SiteOld) W->SetVisible(Node, bOn && !bSaro);
			for (const int32 Node : EdgeRun.Saro) W->SetVisible(Node, bOn && bSaro);
		}
		if (bOn && bSaro) EdgeSaroMouthMaterial(W);
		// ROAD-EDGE-20261107-02: the first edge or the second (s47.look.RoadEdge2), switched at once.
		const bool bSecond = CvEdge2.GetValueOnGameThread() != 0;
		if (bOn != EdgeRun.bShown || bSecond != EdgeRun.bSecond)
		{
			const bool bWas = EdgeRun.bShown;
			EdgeRun.bShown = bOn; EdgeRun.bSecond = bSecond;
			for (const int32 Node : EdgeRun.Nodes) W->SetVisible(Node, bOn);
			for (const int32 Node : EdgeRun.Old) W->SetVisible(Node, bOn && !bSecond);
			for (const int32 Node : EdgeRun.New) W->SetVisible(Node, bOn && bSecond);
			for (const int32 Node : EdgeRun.Skirts)
			{
				W->SetVisible(Node, bOn);
				if (bWas != bOn)
					if (const FS47WebNode* SN = W->Node(Node))
						if (auto* SC = Cast<UPrimitiveComponent>(SN->Comp.Get()))
							SC->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
			}
			// A flat sheet needs no shadow, and over the land's bumps its edge draws one. Back in Story.
			if (bWas != bOn) for (const int32 Strip : EdgeStrips) if (!W->IsDetachedBakedTerrainNode(Strip)) if (const FS47WebNode* N = W->Node(Strip)) if (auto* C = Cast<UPrimitiveComponent>(N->Comp.Get())) C->SetCastShadow(!bOn);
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
		Lines.Add(FString::Printf(TEXT("SARO roads: s47.look.SaroRoads %d, %d parts in place of %d, %d edges, %d vertices, %d pebbles, %d tufts, mouth %d triangles, built in %.1f ms"),
			CvSaroRoads.GetValueOnGameThread(), EdgeRun.Saro.Num(), EdgeRun.SiteOld.Num(), EdgeRun.SaroChains, EdgeRun.SaroVertices, EdgeRun.SaroPebbles, EdgeRun.SaroTufts, EdgeRun.SaroFilletCount, EdgeRun.SaroMs));
		Lines.Add(FString::Printf(TEXT("road edge 2: s47.look.RoadEdge2 %d, %d parts in place of %d, %d vertices, %d places a car stands, %d dirt road mouths, %d pebbles, %d FAB decals"),
			CvEdge2.GetValueOnGameThread(), EdgeRun.New.Num(), EdgeRun.Old.Num(), EdgeRun.Vertices2, EdgeRun.Stands, EdgeRun.Mouths, EdgeRun.Pebbles, EdgeRun.Decals.Num()));
	}
}
