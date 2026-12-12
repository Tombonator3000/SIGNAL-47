#include "S47StationSeam.h"
#include "S47Geo.h"
#include "S47Legs.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/Level.h"
#include "Misc/ScopeExit.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshResources.h"

#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47StationSeam, Log, All);

// (the names here are the file's own: the module builds in unity blobs, where anonymous namespaces of other files meet)
namespace
{
	TAutoConsoleVariable<int32> CvStationSeam(TEXT("s47.StationSeam"), 1,
		TEXT("WORLD-01: 1 STATION 01's ground is whole round the last of the track (an apron over the 0.7 m trench the station's land was sunk into round the road's piece of ground; walked and driven as drawn); 0 the open trench as before."));

	// How far the apron runs on under the meshes it meets, and how far under them it keeps there (metres).
	constexpr double SeamTuck = .5, SeamEdgeDrop = .005, SeamTuckDrop = .04, SeamTrackDrop = .03;
	// Its lines along the edges (2 m, every 0.5 m where the track's gravel and verges cross the gate's edge) and across the trench.
	constexpr double SeamStep = 2, SeamFineStep = .5, SeamFineX0 = -34, SeamFineX1 = -3, SeamAcross = 1.5;
	constexpr int32 SeamMinAcross = 6;

	struct FS47StationSeamState
	{
		TWeakObjectPtr<AS47Web> World;
		TWeakObjectPtr<UStaticMeshComponent> Apron, Ground;
		FVector Origin = FVector::ZeroVector;    // the station's group (world, three)
		TArray<double> Xs, Zs;                   // the apron's node lines, station-local metres (x east, z south)
		TArray<float> H;                         // node heights, world metres, Xs.Num() * Zs.Num(); NaN off the apron
		double In[4] = { 0, 0, 0, 0 };           // the road's piece of ground: x0, x1, z0, z1 (station-local)
		double Out[4] = { 0, 0, 0, 0 };          // the first lines of the station's grid that were not sunk
		bool bTried = false, bBuilt = false, bShown = true;
		int32 Triangles = 0, Missed = 0;
	};
	FS47StationSeamState& SeamState() { static FS47StationSeamState St; return St; }
	bool& SeamSuspended() { static bool bOff = false; return bOff; }

	int32 SeamFind(const TArray<double>& L, double V)
	{
		int32 Lo = 0, Hi = L.Num() - 2;
		while (Lo < Hi) { const int32 Mid = (Lo + Hi + 1) >> 1; if (L[Mid] <= V) Lo = Mid; else Hi = Mid - 1; }
		return Lo;
	}

	// Lines from the outer tuck to the inner one on each side, and along the piece between: o0 < i0 < i1 < o1.
	TArray<double> SeamLines(double O0, double I0, double I1, double O1, double Fine0, double Fine1)
	{
		TArray<double> L;
		L.Add(O0 - SeamTuck); L.Add(O0);
		{ const int32 N = FMath::Max(SeamMinAcross, FMath::CeilToInt((I0 - O0) / SeamAcross)); for (int32 K = 1; K < N; ++K) L.Add(O0 + (I0 - O0) * K / N); }
		L.Add(I0); L.Add(I0 + SeamTuck);
		for (double V = I0 + SeamTuck;;)
		{
			const double Next = V + (V >= Fine0 && V < Fine1 ? SeamFineStep : SeamStep);
			if (Next >= I1 - SeamTuck - .25) break;
			L.Add(Next); V = Next;
		}
		L.Add(I1 - SeamTuck); L.Add(I1);
		{ const int32 N = FMath::Max(SeamMinAcross, FMath::CeilToInt((O1 - I1) / SeamAcross)); for (int32 K = 1; K < N; ++K) L.Add(I1 + (O1 - I1) * K / N); }
		L.Add(O1); L.Add(O1 + SeamTuck);
		return L;
	}

	// A ray straight down onto one component only: what it draws at this station-local point (world metres).
	bool SeamRay(UPrimitiveComponent* C, const FVector& Origin, double X, double Z, double& Y)
	{
		if (!C) return false;
		FHitResult Hit;
		const FCollisionQueryParams Q(SCENE_QUERY_STAT(S47StationSeam), true);
		const double Wx = X + Origin.X, Wz = Z + Origin.Z;
		if (!C->LineTraceComponent(Hit, S47Three::ToUE(Wx, Origin.Y + 60, Wz), S47Three::ToUE(Wx, Origin.Y - 60, Wz), Q)) return false;
		Y = Hit.ImpactPoint.Z / 100.0;
		return true;
	}

	const FS47WebNode* SeamChild(const AS47Web* W, const FS47WebNode* Parent, const TCHAR* Name)
	{
		if (!Parent) return nullptr;
		for (int32 C : Parent->Children) if (const FS47WebNode* N = W->Node(C); N && N->Name == Name) return N;
		return nullptr;
	}
}

namespace S47StationSeam
{
void Ensure(AS47Web* W)
{
	FS47StationSeamState& St = SeamState();
	if (!W || (St.bTried && St.World.Get() == W)) return;
	St = FS47StationSeamState();
	St.World = W; St.bTried = true;
	// ---- what is drawn there: the station's land, the road's piece and the track's gravel on it (corridors.ts stationCorridor) ----
	const int32 RootI = W->Handle(TEXT("world.site.group"));
	const FS47WebNode* Root = W->Node(RootI);
	const FS47WebNode* GroundN = SeamChild(W, Root, TEXT("stationGround"));
	const FS47WebNode* CorridorN = SeamChild(W, SeamChild(W, Root, TEXT("stationCorridor")), TEXT("stationCorridorGround"));
	UStaticMeshComponent* Ground = GroundN ? Cast<UStaticMeshComponent>(GroundN->Comp.Get()) : nullptr;
	UStaticMeshComponent* Corridor = CorridorN ? Cast<UStaticMeshComponent>(CorridorN->Comp.Get()) : nullptr;
	// (the track: the unnamed mesh that follows the piece of ground in its group; plants and rocks there are instanced)
	UStaticMeshComponent* Track = nullptr;
	if (const FS47WebNode* Group = CorridorN ? W->Node(CorridorN->Parent) : nullptr)
		for (int32 C : Group->Children)
			if (const FS47WebNode* N = W->Node(C); N && N != CorridorN && N->Name.IsEmpty() && !N->bInstanced && N->Geo >= 0)
				if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(N->Comp.Get()); M && !M->IsA<UInstancedStaticMeshComponent>()) { Track = M; break; }
	if (!Root || !Ground || !Corridor || !Ground->GetMaterial(0))
	{
		UE_LOG(LogS47StationSeam, Warning, TEXT("S47: STATION 01 seam: the station's ground or the road's piece is not in this export (root %d ground %d piece %d): the trench stays as it was"),
			RootI, Ground != nullptr, Corridor != nullptr);
		return;
	}
	// The station is out of scope at startup. Its level actors have collision
	// disabled until arrival. Query only the three source surfaces synchronously
	// for the walker's height grid and restore the detached state on every exit.
	TArray<UStaticMeshComponent*> QuerySurfaces;
	UStaticMeshComponent* BakedApron = nullptr;
	UStaticMeshComponent* BakedGround = nullptr;
	if (ULevel* Level = W->BakedOutpostsMainLevel())
	{
		for (AActor* Actor : Level->Actors)
		{
			if (!IsValid(Actor) || !Actor->ActorHasTag(TEXT("S47Scope.Station01"))) continue;
			auto* Part = Actor->FindComponentByClass<UStaticMeshComponent>();
			if (!Part || !Part->GetStaticMesh()) continue;
			if (Part->GetStaticMesh() == Ground->GetStaticMesh()) BakedGround = Part;
			// The original v2 map predates the role tag.
			if (Actor->ActorHasTag(TEXT("S47Site.StationSeam")) ||
				Part->GetStaticMesh()->GetFName() == TEXT("SM_Baked_Caliche_Outposts_e088f29f")) BakedApron = Part;
		}
		for (auto* Surface : { Ground, Corridor, Track })
		{
			if (Surface && W->IsDetachedBakedOutpostsNode(W->NodeOf(Surface)) &&
				Surface->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
			{
				QuerySurfaces.Add(Surface);
				Surface->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			}
		}
	}
	ON_SCOPE_EXIT
	{
		for (auto* Surface : QuerySurfaces) Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	};
	St.Origin = S47Legs::ORIGINS(TEXT("station01"));
	St.Ground = Ground;

	// ---- the rectangles, station-local: the road's piece ends on the road's grid lines inside STATION_PATCH (groundGeometry(R));
	// the station's land is sunk at its grid points inside the patch grown 2 m (Station01.ts: inRect(STATION_PATCH, x, z, -2)) ----
	const S47Geo::FRect& P = S47Geo::STATION_PATCH;
	double Rx0 = TNumericLimits<double>::Max(), Rx1 = TNumericLimits<double>::Lowest(), Rz0 = Rx0, Rz1 = Rx1;
	for (const double V : S47RoadTerrain::GX()) if (V >= P.MinX && V <= P.MaxX) { Rx0 = FMath::Min(Rx0, V); Rx1 = FMath::Max(Rx1, V); }
	for (const double V : S47RoadTerrain::GZ()) if (V >= P.MinZ && V <= P.MaxZ) { Rz0 = FMath::Min(Rz0, V); Rz1 = FMath::Max(Rz1, V); }
	auto Station = [](double Rx0L, double Rx1L, double Rz0L, double Rz1L, double* Out)
	{
		const S47Geo::FXZ A = S47Geo::RoadToStation(Rx0L, Rz0L), B = S47Geo::RoadToStation(Rx1L, Rz1L);
		Out[0] = FMath::Min(A.X, B.X); Out[1] = FMath::Max(A.X, B.X); Out[2] = FMath::Min(A.Z, B.Z); Out[3] = FMath::Max(A.Z, B.Z);
	};
	Station(Rx0, Rx1, Rz0, Rz1, St.In);
	double Sunk[4];
	Station(P.MinX - 2, P.MaxX + 2, P.MinZ - 2, P.MaxZ + 2, Sunk);
	const TArray<double>& Axis = S47Legs::StationGridAxis();
	double OutL[4] = { TNumericLimits<double>::Lowest(), TNumericLimits<double>::Max(), TNumericLimits<double>::Lowest(), TNumericLimits<double>::Max() };
	for (const double A : Axis)
	{
		if (A < Sunk[0]) OutL[0] = FMath::Max(OutL[0], A);
		if (A > Sunk[1]) OutL[1] = FMath::Min(OutL[1], A);
		if (A < Sunk[2]) OutL[2] = FMath::Max(OutL[2], A);
		if (A > Sunk[3]) OutL[3] = FMath::Min(OutL[3], A);
	}
	for (int32 K = 0; K < 4; ++K) St.Out[K] = OutL[K];
	if (!(St.Out[0] < St.In[0] && St.In[0] < St.In[1] && St.In[1] < St.Out[1] && St.Out[2] < St.In[2] && St.In[2] < St.In[3] && St.In[3] < St.Out[3]))
	{
		UE_LOG(LogS47StationSeam, Warning, TEXT("S47: STATION 01 seam: the piece (%.2f..%.2f, %.2f..%.2f) does not lie inside the station's sunk lines (%.2f..%.2f, %.2f..%.2f): nothing made"),
			St.In[0], St.In[1], St.In[2], St.In[3], St.Out[0], St.Out[1], St.Out[2], St.Out[3]);
		return;
	}
	St.Xs = SeamLines(St.Out[0], St.In[0], St.In[1], St.Out[1], SeamFineX0, SeamFineX1);
	St.Zs = SeamLines(St.Out[2], St.In[2], St.In[3], St.Out[3], 1e9, 1e9);
	const int32 Nx = St.Xs.Num(), Nz = St.Zs.Num();
	St.H.Init(std::numeric_limits<float>::quiet_NaN(), Nx * Nz);

	// ---- which cells: all but those well inside the road's piece ----
	const auto Cell = [&St](int32 I, int32 K)
	{
		const double Cx = (St.Xs[I] + St.Xs[I + 1]) * .5, Cz = (St.Zs[K] + St.Zs[K + 1]) * .5;
		return !(Cx > St.In[0] + SeamTuck && Cx < St.In[1] - SeamTuck && Cz > St.In[2] + SeamTuck && Cz < St.In[3] - SeamTuck);
	};
	TBitArray<> Used(false, Nx * Nz);
	for (int32 I = 0; I + 1 < Nx; ++I) for (int32 K = 0; K + 1 < Nz; ++K)
		if (Cell(I, K)) { Used[K * Nx + I] = true; Used[K * Nx + I + 1] = true; Used[(K + 1) * Nx + I] = true; Used[(K + 1) * Nx + I + 1] = true; }

	// ---- the heights: on the two meshes at the edges, straight across the trench between them, never above the track or the piece ----
	const auto InPiece = [&St](double X, double Z) { return X >= St.In[0] && X <= St.In[1] && Z >= St.In[2] && Z <= St.In[3]; };
	const auto InOuter = [&St](double X, double Z) { return X >= St.Out[0] && X <= St.Out[1] && Z >= St.Out[2] && Z <= St.Out[3]; };
	const FVector O = St.Origin;
	const auto Under = [&](double X, double Z, double V)
	{
		double Y = 0;
		if (SeamRay(Track, O, X, Z, Y)) V = FMath::Min(V, Y - SeamTrackDrop);
		if (SeamRay(Corridor, O, X, Z, Y)) V = FMath::Min(V, Y - SeamTuckDrop);
		return V;
	};
	// pass 1: the nodes on either mesh (on the piece and its edge; on the station's unsunk line and past it)
	for (int32 K = 0; K < Nz; ++K) for (int32 I = 0; I < Nx; ++I)
	{
		if (!Used[K * Nx + I]) continue;
		const double X = St.Xs[I], Z = St.Zs[K];
		double V = 0, Y = 0;
		if (InPiece(X, Z))
		{
			const bool bEdge = X == St.In[0] || X == St.In[1] || Z == St.In[2] || Z == St.In[3];
			// (a hair inside the piece's own edge, so the ray finds it)
			const double Nxp = X == St.In[0] ? X + .01 : X == St.In[1] ? X - .01 : X, Nzp = Z == St.In[2] ? Z + .01 : Z == St.In[3] ? Z - .01 : Z;
			if (SeamRay(Corridor, O, Nxp, Nzp, Y)) V = Y - (bEdge ? SeamEdgeDrop : SeamTuckDrop);
			else if (SeamRay(Ground, O, X, Z, Y)) { V = Y - SeamTuckDrop; ++St.Missed; }
			else { ++St.Missed; continue; }
			if (SeamRay(Track, O, X, Z, Y)) V = FMath::Min(V, Y - SeamTrackDrop);
			if (!bEdge) V = Under(X, Z, V);
		}
		else if (!InOuter(X, Z) || X == St.Out[0] || X == St.Out[1] || Z == St.Out[2] || Z == St.Out[3])
		{
			const bool bLine = InOuter(X, Z);
			if (!SeamRay(Ground, O, X, Z, Y)) { ++St.Missed; continue; }
			V = Under(X, Z, Y - (bLine ? SeamEdgeDrop : SeamTuckDrop));
		}
		else continue;
		St.H[K * Nx + I] = float(V);
	}
	const auto At = [&St, Nx](double X, double Z) -> double
	{
		const int32 I = St.Xs.IndexOfByKey(X), K = St.Zs.IndexOfByKey(Z);
		return I == INDEX_NONE || K == INDEX_NONE ? std::numeric_limits<double>::quiet_NaN() : double(St.H[K * Nx + I]);
	};
	// pass 2: across the trench, from the piece's edge to the station's line on each side; the corners between both
	for (int32 K = 0; K < Nz; ++K) for (int32 I = 0; I < Nx; ++I)
	{
		if (!Used[K * Nx + I] || !FMath::IsNaN(St.H[K * Nx + I])) continue;
		const double X = St.Xs[I], Z = St.Zs[K];
		const bool bInX = X >= St.In[0] && X <= St.In[1], bInZ = Z >= St.In[2] && Z <= St.In[3];
		const double Xe = X < St.In[0] ? St.In[0] : St.In[1], Xo = X < St.In[0] ? St.Out[0] : St.Out[1];
		const double Ze = Z < St.In[2] ? St.In[2] : St.In[3], Zo = Z < St.In[2] ? St.Out[2] : St.Out[3];
		double V = 0;
		if (bInX) { const double T = (Z - Ze) / (Zo - Ze); V = FMath::Lerp(At(X, Ze), At(X, Zo), T); }
		else if (bInZ) { const double T = (X - Xe) / (Xo - Xe); V = FMath::Lerp(At(Xe, Z), At(Xo, Z), T); }
		else
		{
			const double U = (X - Xe) / (Xo - Xe), T = (Z - Ze) / (Zo - Ze);
			V = (1 - U) * (1 - T) * At(Xe, Ze) + U * (1 - T) * At(Xo, Ze) + (1 - U) * T * At(Xe, Zo) + U * T * At(Xo, Zo);
		}
		if (FMath::IsNaN(V)) { ++St.Missed; continue; }
		St.H[K * Nx + I] = float(Under(X, Z, V));
	}

	// ---- the mesh: one vertex a node, two triangles a cell, as S47RouteNature's seam (x along i, z along k: faces up) ----
	TArray<FVector3f> Positions, Normals; TArray<FVector2f> UVs; TArray<uint32> Indices;
	TArray<int32> Vertex; Vertex.Init(INDEX_NONE, Nx * Nz);
	const auto Vert = [&](int32 I, int32 K) -> int32
	{
		int32& Have = Vertex[K * Nx + I];
		if (Have == INDEX_NONE)
		{
			Have = Positions.Num();
			// (relative to the station's group, where the component stands: the numbers stay small)
			Positions.Add(FVector3f(S47Three::ToUE(St.Xs[I], double(St.H[K * Nx + I]) - O.Y, St.Zs[K])));
			UVs.Add(FVector2f(float(St.Xs[I]), float(St.Zs[K]))); // stationGround's own mapping: a unit a metre, station-local
		}
		return Have;
	};
	for (int32 I = 0; I + 1 < Nx; ++I) for (int32 K = 0; K + 1 < Nz; ++K)
	{
		if (!Cell(I, K)) continue;
		const float Ha = St.H[K * Nx + I], Hb = St.H[K * Nx + I + 1], Hc = St.H[(K + 1) * Nx + I], Hd = St.H[(K + 1) * Nx + I + 1];
		if (FMath::IsNaN(Ha) || FMath::IsNaN(Hb) || FMath::IsNaN(Hc) || FMath::IsNaN(Hd)) continue;
		const uint32 A = Vert(I, K), B = Vert(I + 1, K), C = Vert(I, K + 1), D = Vert(I + 1, K + 1);
		Indices.Append({ A, B, C, B, D, C });
	}
	if (Indices.IsEmpty())
	{
		UE_LOG(LogS47StationSeam, Warning, TEXT("S47: STATION 01 seam: no ground found under the apron (%d rays missed): nothing made"), St.Missed);
		return;
	}
	if (BakedApron)
	{
		St.Apron = BakedApron;
		if (BakedGround) St.Ground = BakedGround;
		St.Triangles = Indices.Num() / 3;
		St.bBuilt = true;
		St.bShown = CvStationSeam.GetValueOnGameThread() != 0;
		BakedApron->SetHiddenInGame(!St.bShown);
		UE_LOG(LogS47StationSeam, Display, TEXT("S47 baked: %s"), *Describe());
		return;
	}
	Normals.SetNumZeroed(Positions.Num());
	for (int32 I = 0; I < Indices.Num(); I += 3)
	{
		const uint32 A = Indices[I], B = Indices[I + 1], C = Indices[I + 2];
		const FVector3f N = FVector3f::CrossProduct(Positions[B] - Positions[A], Positions[C] - Positions[A]);
		Normals[A] += N; Normals[B] += N; Normals[C] += N;
		// The normal is up in station-local XY. Unreal draws the opposite winding
		// for a front face. Keep the normal, reverse the draw order before export.
		Swap(Indices[I + 1], Indices[I + 2]);
	}
	FBox Bounds(ForceInit); for (const FVector3f& Q : Positions) Bounds += FVector(Q);
	UStaticMesh* Mesh = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
	Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
	FStaticMaterial StaticMaterial(Ground->GetMaterial(0));
	StaticMaterial.UVChannelData = FMeshUVChannelInfo(100.f); // UV0 repeats every metre (100 Unreal units)
	Mesh->GetStaticMaterials().Add(StaticMaterial);
	TUniquePtr<FStaticMeshRenderData> Data = MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
	Data->Bounds = FBoxSphereBounds(Bounds); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1;
	Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
	FStaticMeshLODResources& L = Data->LODResources[0];
	FStaticMeshSection Section; Section.MaterialIndex = 0; Section.FirstIndex = 0;
	Section.NumTriangles = Indices.Num() / 3; Section.MinVertexIndex = 0; Section.MaxVertexIndex = Positions.Num() - 1;
	Section.bEnableCollision = false; Section.bCastShadow = false; L.Sections.Add(Section);
	L.VertexBuffers.PositionVertexBuffer.Init(Positions, true);
	FStaticMeshVertexBuffer& Tangents = L.VertexBuffers.StaticMeshVertexBuffer; Tangents.SetUseFullPrecisionUVs(true); Tangents.Init(Positions.Num(), 1, true);
	L.VertexBuffers.ColorVertexBuffer.Init(Positions.Num(), true);
	for (int32 I = 0; I < Positions.Num(); ++I)
	{
		const FVector3f N = Normals[I].GetSafeNormal();
		const FVector3f T = (FVector3f(1, 0, 0) - N * N.X).GetSafeNormal();
		Tangents.SetVertexTangents(I, T, FVector3f::CrossProduct(N, T), N); Tangents.SetVertexUV(I, 0, UVs[I]);
		// the station land's own vertex tint near the gate (geo_006 g773: mean .79 .77 .74)
		L.VertexBuffers.ColorVertexBuffer.VertexColor(I) = FColor(201, 196, 188, 255);
	}
	L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.SourceMeshBounds = Data->Bounds;
	L.MaxDeviation = 0; L.IndexBuffer.SetIndices(Indices, EIndexBufferStride::Force32Bit);
	Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, TEXT("Station01_SeamApron"));
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(W->GetRootComponent()); C->SetStaticMesh(Mesh); C->SetMaterial(0, Ground->GetMaterial(0));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false); C->SetVisibleInRayTracing(false); C->bAffectDistanceFieldLighting = false;
	C->RegisterComponent(); C->SetWorldLocation(S47Three::ToUE(O));
	// (under STATION 01's group: shown and hidden with its area)
	W->AdoptNode(C, RootI, TEXT("station:seamApron"));
	St.Apron = C; St.Triangles = Indices.Num() / 3; St.bBuilt = true;
	St.bShown = CvStationSeam.GetValueOnGameThread() != 0;
	if (!St.bShown) C->SetHiddenInGame(true);
	UE_LOG(LogS47StationSeam, Display, TEXT("S47: %s"), *Describe());
}

void Sync(AS47Web* W)
{
	FS47StationSeamState& St = SeamState();
	if (!St.bBuilt || !W || St.World.Get() != W) return;
	UStaticMeshComponent* A = St.Apron.Get();
	if (!A) return;
	const bool bOn = CvStationSeam.GetValueOnGameThread() != 0;
	if (bOn != St.bShown) { St.bShown = bOn; A->SetHiddenInGame(!bOn); }
	if (const UStaticMeshComponent* G = St.Ground.Get())
		if (UMaterialInterface* Mat = G->GetMaterial(0); Mat && A->GetMaterial(0) != Mat) A->SetMaterial(0, Mat);
}

bool FloorAt(double X, double Z, double& OutY)
{
	const FS47StationSeamState& St = SeamState();
	if (!St.bBuilt || SeamSuspended() || !St.World.IsValid() || CvStationSeam.GetValueOnGameThread() == 0) return false;
	const double Lx = X - St.Origin.X, Lz = Z - St.Origin.Z;
	// on the apron proper: inside the station's unsunk lines, off the road's piece (its tucks are under what they meet)
	if (Lx < St.Out[0] || Lx > St.Out[1] || Lz < St.Out[2] || Lz > St.Out[3]) return false;
	if (Lx >= St.In[0] && Lx <= St.In[1] && Lz >= St.In[2] && Lz <= St.In[3]) return false;
	const int32 Nx = St.Xs.Num(), I = SeamFind(St.Xs, Lx), K = SeamFind(St.Zs, Lz);
	const double A = St.H[K * Nx + I], B = St.H[K * Nx + I + 1], C = St.H[(K + 1) * Nx + I], D = St.H[(K + 1) * Nx + I + 1];
	if (FMath::IsNaN(A) || FMath::IsNaN(B) || FMath::IsNaN(C) || FMath::IsNaN(D)) return false;
	const double U = FMath::Clamp((Lx - St.Xs[I]) / (St.Xs[I + 1] - St.Xs[I]), 0.0, 1.0), V = FMath::Clamp((Lz - St.Zs[K]) / (St.Zs[K + 1] - St.Zs[K]), 0.0, 1.0);
	// (the mesh's own split: A B C and B D C)
	const double Apron = U + V <= 1 ? A + (B - A) * U + (C - A) * V : D + (C - D) * (1 - U) + (B - D) * (1 - V);
	// what is drawn on top: the apron, or the station's land where it stands higher than the road's piece (a bank, not a trench)
	OutY = FMath::Max(Apron, S47Legs::StationGroundAt(X, Z));
	return true;
}

FSuspend::FSuspend() : bWas(SeamSuspended()) { SeamSuspended() = true; }
FSuspend::~FSuspend() { SeamSuspended() = bWas; }

FString Describe()
{
	const FS47StationSeamState& St = SeamState();
	if (!St.bBuilt) return St.bTried ? TEXT("STATION 01 seam: not made (see the log)") : TEXT("STATION 01 seam: not tried yet");
	return FString::Printf(TEXT("STATION 01 seam apron: %d triangles over the trench, %d x %d lines, piece x %.2f..%.2f z %.2f..%.2f, station's lines x %.2f..%.2f z %.2f..%.2f, %d rays missed, s47.StationSeam %d"),
		St.Triangles, St.Xs.Num(), St.Zs.Num(), St.In[0], St.In[1], St.In[2], St.In[3], St.Out[0], St.Out[1], St.Out[2], St.Out[3], St.Missed, CvStationSeam.GetValueOnGameThread());
}
}
