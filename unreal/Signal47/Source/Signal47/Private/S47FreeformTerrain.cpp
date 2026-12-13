#include "S47FreeformTerrain.h"
#include "S47TownPlantMask.h"
#include "S47HighwayPower.h"
#include "S47Mesas.h"
#include "S47Nature.h"
#include "S47SlopePlants.h"
#include "S47Fab1116.h"
#include "S47GroundEdits.h"
#include "S47Geo.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Relief.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47TerrainOwned.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FreeformTerrain, Log, All);

// Held by the world (AS47Web::FreeformTerrain), so it and the meshes it keeps alive go when the world goes.
struct FS47FreeformTerrainState
{
	struct FGroundSwap { int32 Node = -1; TWeakObjectPtr<UStaticMeshComponent> C; TStrongObjectPtr<UStaticMesh> Flat, Relief; TArray<TStrongObjectPtr<UMaterialInterface>> FlatMaterials; };
	struct FInstanceRow { TWeakObjectPtr<UInstancedStaticMeshComponent> C; TArray<int32> Index; TArray<FTransform> Flat, Lifted; };
	struct FPropLift { TWeakObjectPtr<UStaticMeshComponent> C; FTransform Flat; double Dy = 0; };
	struct FWireSwap { int32 Node = -1; TWeakObjectPtr<UStaticMeshComponent> C; TStrongObjectPtr<UStaticMesh> Flat, Lifted; };
	// The mesas' own component takes the range: S47Sky, S47HighwayLandscape and its transform stay as they are. FAB-WORLD-20261119
	// (Tom 19 Nov: «ikke behold gamle story fjell»): for good; the old mesas never come back on it.
	struct FRangeSwap { TWeakObjectPtr<UStaticMeshComponent> C; TStrongObjectPtr<UStaticMesh> Range; };
	TArray<FGroundSwap> Grounds;
	TArray<FInstanceRow> Rows;
	TArray<FPropLift> Props;
	TArray<FWireSwap> Wires;
	TArray<FWireSwap> CurvedRoads;
	FRangeSwap Range;
	TStrongObjectPtr<UMaterialInstanceDynamic> Mid, RangeMid, CorridorMid;
	TWeakObjectPtr<UStaticMeshComponent> Corridor;
	TArray<TStrongObjectPtr<UMaterialInterface>> CorridorFlat;
	TArray<FString> Notes;
	// T16-02 / T16-03 with owned assets (S47TerrainOwned): the rocks at the range's foot, its palette and skin, the farm's ground patches
	TSharedPtr<FS47TerrainOwnedState> Owned;
	struct FBakedRoadEdge { TWeakObjectPtr<UStaticMeshComponent> C; TStrongObjectPtr<UMaterialInstanceDynamic> Mid; bool bSand = false; bool bYard = false; };
	TArray<TWeakObjectPtr<UStaticMeshComponent>> BakedGrounds, BakedRanges, BakedCorridors, BakedMesas;
	TArray<FBakedRoadEdge> BakedRoadEdges;
	struct FTownPlants
	{
		TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Component;
		TWeakObjectPtr<UStaticMesh> Mesh;
		TArray<TPair<int32, FTransform>> Before;
	};
	TArray<FTownPlants> TownPlants;
	TSet<TWeakObjectPtr<ULevel>> BoundBakedLevels;
	// The road and its projected copies share the same writers. Only EndPlay knows
	// which level was borrowed. Track a slot on its first actual change, not on scan.
	using FSlotKey = TPair<TWeakObjectPtr<UStaticMeshComponent>, int32>;
	struct FSlot
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UStaticMesh> Mesh;
		TStrongObjectPtr<UMaterialInterface> Before;
		TWeakObjectPtr<UMaterialInterface> Applied;
		bool StillApplied(UStaticMeshComponent* C, int32 Index) const
		{
			return C && Actor.IsValid() && C->GetOwner() == Actor.Get() && Mesh.IsValid() && C->GetStaticMesh() == Mesh.Get()
				&& Applied.IsValid() && C->OverrideMaterials.IsValidIndex(Index) && C->OverrideMaterials[Index].Get() == Applied.Get();
		}
	};
	TMap<FSlotKey, FSlot> BakedSlots;
	void SetBakedSlot(UStaticMeshComponent* C, int32 Index, UMaterialInterface* Want)
	{
		if (!Want || C->GetMaterial(Index) == Want) return;
		const FSlotKey Key{TWeakObjectPtr<UStaticMeshComponent>(C), Index};
		FSlot* Slot = BakedSlots.Find(Key);
		if (!Slot)
		{
			Slot = &BakedSlots.Add(Key);
			Slot->Actor = C->GetOwner();
			Slot->Mesh = C->GetStaticMesh();
			// A null override means the mesh supplies this material.
			Slot->Before.Reset(C->OverrideMaterials.IsValidIndex(Index) ? C->OverrideMaterials[Index].Get() : nullptr);
		}
		else if (!Slot->StillApplied(C, Index)) return; // another writer took over
		C->SetMaterial(Index, Want);
		Slot->Applied = Want;
	}
	int32 Instances = 0, Segments = 0;
	bool bPrepared = false, bFailed = false, bOn = false;
};

namespace
{
	const TCHAR* const ReliefRoadPath = TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road.SM_FF_Ground_Road");
	const TCHAR* const ReliefSaroPath = TEXT("/Game/FreeformTerrain/SM_FF_Ground_Saro.SM_FF_Ground_Saro");
	const TCHAR* const ReliefMaterialPath = TEXT("/Game/FreeformTerrain/M_S47_FreeformGround.M_S47_FreeformGround");
	const TCHAR* const RangeMeshPath = TEXT("/Game/FreeformTerrain/SM_FF_Range.SM_FF_Range");
	const TCHAR* const RangeMaterialPath = TEXT("/Game/FreeformTerrain/M_S47_FreeformRange.M_S47_FreeformRange");
	const int32 ReliefRoadNode = 1242, ReliefRoadGeo = 873, ReliefSaroNode = 7, ReliefSaroGeo = 4, ReliefCorridorNode = 952, ReliefCorridorGroundNode = 953;
	const int32 CurvedRoadNodes[] = { 1243, 954 };
	constexpr double ReliefMinMove = .002;   // less than this is not worth the update: 0 in the mask, and nothing to see

	UStaticMesh* CurveRoadStripCopy(AS47Web* W, UStaticMesh* Source, int32 NodeId)
	{
		if (!Source || !Source->bAllowCPUAccess || !Source->GetRenderData() || Source->GetRenderData()->LODResources.Num() < 1)
		{
			UE_LOG(LogS47FreeformTerrain, Warning, TEXT("S47: curved road node %d skipped: missing CPU access or LOD0"), NodeId);
			return nullptr;
		}
		const FStaticMeshLODResources& From = Source->GetRenderData()->LODResources[0];
		const FStaticMeshVertexBuffers& B = From.VertexBuffers;
		const uint32 Count = B.PositionVertexBuffer.GetNumVertices();
		if (!Count || !B.PositionVertexBuffer.GetVertexData() || !B.StaticMeshVertexBuffer.GetTangentData() || !B.StaticMeshVertexBuffer.GetTexCoordData() || From.IndexBuffer.GetIndexDataSize() == 0)
			return nullptr;

		const bool bWasRelief = S47Relief::Active();
		const bool bWasLiving = S47RoadTerrain::LivingRoadsEnabled();

		TArray<double> FlatHs;
		FlatHs.SetNumUninitialized(Count);
		S47RoadTerrain::SetLivingRoads(false);
		S47Relief::SetActive(false);
		for (uint32 I = 0; I < Count; ++I)
		{
			const FVector Three = S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(I)));
			FlatHs[I] = S47RoadShape::HLow(Three.X, Three.Z);
		}

		S47Relief::SetActive(true);
		S47RoadTerrain::SetLivingRoads(true);

		TArray<FVector3f> Warped;
		Warped.SetNumUninitialized(Count);
		TArray<S47RoadTerrain::FHighwaySample> Samples;
		Samples.SetNumUninitialized(Count);
		FBox Bounds(ForceInit);
		int32 Moved = 0;
		for (uint32 I = 0; I < Count; ++I)
		{
			const FVector At(B.PositionVertexBuffer.VertexPosition(I));
			const FVector Three = S47Three::ToThree(At);
			const S47RoadTerrain::FHighwaySample H = S47RoadTerrain::HighwayAt(Three.Z);
			Samples[I] = H;
			const double NewX = H.CenterX + Three.X * H.NormalX;
			const double NewZ = Three.Z + Three.X * H.NormalZ;
			const double Dy = S47RoadShape::HLow(NewX, NewZ) - FlatHs[I];
			if (FMath::Abs(NewX - Three.X) > 1e-4 || FMath::Abs(NewZ - Three.Z) > 1e-4 || FMath::Abs(Dy) > 1e-4) ++Moved;
			const FVector Next = S47Three::ToUE(NewX, Three.Y + Dy, NewZ);
			Warped[I] = FVector3f(Next);
			Bounds += Next;
		}

		S47RoadTerrain::SetLivingRoads(bWasLiving);
		S47Relief::SetActive(bWasRelief);

		if (Moved == 0) return nullptr;

		TArray<uint32> Indices;
		From.IndexBuffer.GetCopy(Indices);
		UStaticMesh* Copy = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
		Copy->bAllowCPUAccess = true;
		Copy->NeverStream = true;
		Copy->bSupportRayTracing = false;
		Copy->GetStaticMaterials() = Source->GetStaticMaterials();

		auto Data = MakeUnique<FStaticMeshRenderData>();
		Data->AllocateLODResources(1);
		Data->Bounds = FBoxSphereBounds(Bounds);
		Data->ScreenSize[0].Default = 1;
		Data->NumInlinedLODs = 1;
		Data->CurrentFirstLODIdx = 0;
		Data->bReadyForStreaming = false;
		FStaticMeshLODResources& To = Data->LODResources[0];
		for (const FStaticMeshSection& Section : From.Sections)
		{
			if (Section.NumTriangles == 0) continue;
			FStaticMeshSection S = Section;
			S.bEnableCollision = true;
			To.Sections.Add(S);
		}
		To.VertexBuffers.PositionVertexBuffer.Init(Warped, true);
		auto& Tangents = To.VertexBuffers.StaticMeshVertexBuffer;
		Tangents.SetUseHighPrecisionTangentBasis(B.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
		Tangents.SetUseFullPrecisionUVs(true);
		Tangents.Init(B.StaticMeshVertexBuffer.GetNumVertices(), B.StaticMeshVertexBuffer.GetNumTexCoords(), true);
		const auto RotateHoriz = [](const FVector3f& V, const S47RoadTerrain::FHighwaySample& H) -> FVector3f
		{
			return FVector3f(
				float(V.X * H.NormalX + V.Y * H.TangentX),
				float(V.X * H.NormalZ + V.Y * H.TangentZ),
				V.Z);
		};
		for (uint32 I = 0; I < B.StaticMeshVertexBuffer.GetNumVertices(); ++I)
		{
			const S47RoadTerrain::FHighwaySample& H = Samples[I];
			Tangents.SetVertexTangents(I,
				RotateHoriz(FVector3f(B.StaticMeshVertexBuffer.VertexTangentX(I)), H),
				RotateHoriz(FVector3f(B.StaticMeshVertexBuffer.VertexTangentY(I)), H),
				RotateHoriz(FVector3f(B.StaticMeshVertexBuffer.VertexTangentZ(I)), H));
			for (uint32 U = 0; U < B.StaticMeshVertexBuffer.GetNumTexCoords(); ++U)
				Tangents.SetVertexUV(I, U, B.StaticMeshVertexBuffer.GetVertexUV(I, U));
		}
		const uint32 Colors = B.ColorVertexBuffer.GetNumVertices();
		if (Colors > 0 && B.ColorVertexBuffer.GetVertexData())
		{
			To.VertexBuffers.ColorVertexBuffer.Init(Colors, true);
			for (uint32 I = 0; I < Colors; ++I) To.VertexBuffers.ColorVertexBuffer.VertexColor(I) = B.ColorVertexBuffer.VertexColor(I);
		}
		To.bHasColorVertexData = Colors > 0;
		To.bBuffersInlined = true;
		To.bIsOptionalLOD = false;
		To.MaxDeviation = 0;
		To.SourceMeshBounds = Data->Bounds;
		To.IndexBuffer.TrySetAllowCPUAccess(true);
		To.IndexBuffer.SetIndices(Indices, EIndexBufferStride::Force32Bit);
		Copy->SetRenderData(MoveTemp(Data));
		Copy->SetExtendedBounds(FBoxSphereBounds(Bounds));
		Copy->InitResources();

		auto* Body = NewObject<UBodySetup>(Copy, NAME_None, RF_Transient);
		Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
		Body->bMeshCollideAll = true;
		Body->bHasCookedCollisionData = true;
		Body->bNeverNeedsCookedCollisionData = false;
		Copy->SetBodySetup(Body);
		Body->InvalidatePhysicsData();
		Body->CreatePhysicsMeshes();
		UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: curved road node %d: warped %d/%u vertices (tri-collision %s)"),
			NodeId, Moved, Count, (!Body->bFailedToCreatePhysicsMeshes && Body->TriMeshGeometries.Num() > 0) ? TEXT("OK") : TEXT("FAIL"));
		return Copy;
	}

	void ScanCurvedRoads(AS47Web* W, FS47FreeformTerrainState& S)
	{
		for (int32 NodeId : CurvedRoadNodes)
		{
			if (W->IsDetachedBakedTerrainNode(NodeId)) continue;
			const FS47WebNode* N = W->Node(NodeId);
			UStaticMeshComponent* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
			UStaticMesh* Source = C ? C->GetStaticMesh() : nullptr;
			if (!C || !Source) continue;
			if (UStaticMesh* Curved = CurveRoadStripCopy(W, Source, NodeId))
			{
				FS47FreeformTerrainState::FWireSwap Entry;
				Entry.Node = NodeId;
				Entry.C = C;
				Entry.Flat = TStrongObjectPtr<UStaticMesh>(Source);
				Entry.Lifted = TStrongObjectPtr<UStaticMesh>(Curved);
				S.CurvedRoads.Add(MoveTemp(Entry));
			}
		}
	}

	// Which set of coordinates a node stands in. The shared landscape follows the area; the others stay where they are.
	enum class EReliefFrame : uint8 { None, Shared, Saro, Road };
	EReliefFrame ReliefFrameOf(const AS47Web* W, int32 Node)
	{
		if (W->IsHighwayShared(Node)) return EReliefFrame::Shared;
		const int32 Ext = W->Handle(TEXT("ext.group")), RoadRoot = W->Handle(TEXT("world.legs.road.area.group"));
		for (int32 I = Node; I >= 0;)
		{
			const FS47WebNode* N = W->Node(I);
			if (!N) break;
			if (I == RoadRoot) return EReliefFrame::Road;
			if (I == Ext || I == ReliefCorridorNode) return EReliefFrame::Saro;
			I = N->Parent;
		}
		return EReliefFrame::None;   // indoors, the station's own ground, the old road: nothing of the table's
	}
	bool ReliefRoadXZ(const AS47Web* W, EReliefFrame Frame, const FVector& WorldUE, double& OutX, double& OutZ)
	{
		FVector P = S47Three::ToThree(WorldUE);
		if (Frame == EReliefFrame::Shared) { P = W->HighwayMapEye(P); P.X -= 8000; }
		else if (Frame == EReliefFrame::Road) P.X -= 8000;
		else if (Frame == EReliefFrame::Saro) { P.X += S47Geo::SARO_IN_ROAD.X; P.Z += S47Geo::SARO_IN_ROAD.Z; }
		else return false;
		OutX = P.X; OutZ = P.Z;
		return true;
	}
	// A wire is a chain of cylinders whose ends meet: each end goes by the table under it, and the piece turns to reach them,
	// so the chain stays whole. (BasicShapes' cylinder: 100 units tall on Z, its pivot in the middle; see S47HighwayPower Span.)
	bool LiftSegment(const AS47Web* W, EReliefFrame Frame, const FTransform& CompT, const FVector& UpLocal, const FTransform& Local, FTransform& Lifted)
	{
		const FVector A = Local.TransformPosition(FVector(0, 0, -50)), B = Local.TransformPosition(FVector(0, 0, 50));
		double Ax = 0, Az = 0, Bx = 0, Bz = 0;
		if (!ReliefRoadXZ(W, Frame, CompT.TransformPosition(A), Ax, Az) || !ReliefRoadXZ(W, Frame, CompT.TransformPosition(B), Bx, Bz)) return false;
		const double DyA = S47Relief::Sample(Ax, Az), DyB = S47Relief::Sample(Bx, Bz);
		if (FMath::Abs(DyA) < ReliefMinMove && FMath::Abs(DyB) < ReliefMinMove) return false;
		const FVector NewA = A + UpLocal * DyA, NewB = B + UpLocal * DyB, Along = NewB - NewA;
		const double Length = Along.Size();
		if (Length < 1) return false;
		const FVector Scale = Local.GetScale3D();
		Lifted = FTransform(FRotationMatrix::MakeFromZ(Along / Length).ToQuat(), (NewA + NewB) * .5, FVector(Scale.X, Scale.Y, Length / 100));
		return true;
	}
	void ScanInstances(AS47Web* W, FS47FreeformTerrainState& S)
	{
		for (int32 I = 0; I < W->PartCount(); ++I)
		{
			if (W->IsDetachedBakedTerrainNode(I)) continue;
			const FS47WebNode* N = W->Node(I);
			auto* C = N ? Cast<UInstancedStaticMeshComponent>(N->Comp.Get()) : nullptr;
			if (!C || !C->GetStaticMesh()) continue;
			// Flora makes its cells again on the live ground; the herd and the tumbleweeds read it as they go.
			if (N->Name.StartsWith(TEXT("flora")) || N->Name.StartsWith(TEXT("herd:")) || N->Name.StartsWith(TEXT("life:"))) continue;
			// POLE-FIX-20261124: the roadside line seats itself on the land as it is (S47HighwayPower::Reseat), poles and wires together.
			if (N->Name.StartsWith(TEXT("highway:power:")) && S47HighwayPower::Reseats(W)) continue;
			const EReliefFrame Frame = ReliefFrameOf(W, I);
			if (Frame == EReliefFrame::None) continue;
			const FTransform CompT = C->GetComponentTransform();
			const FVector UpLocal = CompT.InverseTransformVector(FVector(0, 0, 100));   // a metre up, in the component's own terms
			const bool bSegments = C->GetStaticMesh()->GetPathName() == TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
			FS47FreeformTerrainState::FInstanceRow Row;
			Row.C = C;
			for (int32 K = 0; K < C->GetInstanceCount(); ++K)
			{
				FTransform Local;
				if (!C->GetInstanceTransform(K, Local, false)) continue;
				FTransform Lifted = Local;
				if (bSegments)
				{
					if (!LiftSegment(W, Frame, CompT, UpLocal, Local, Lifted)) continue;
					++S.Segments;
				}
				else
				{
					double X = 0, Z = 0;
					if (!ReliefRoadXZ(W, Frame, CompT.TransformPosition(Local.GetLocation()), X, Z)) continue;
					const double Dy = S47Relief::Sample(X, Z);
					if (FMath::Abs(Dy) < ReliefMinMove) continue;
					Lifted.AddToTranslation(UpLocal * Dy);
				}
				Row.Index.Add(K); Row.Flat.Add(Local); Row.Lifted.Add(Lifted);
			}
			if (Row.Index.Num()) { S.Instances += Row.Index.Num(); S.Rows.Add(MoveTemp(Row)); }
		}
	}
	// One whole mesh placed with "at" (Config/Props). It goes up by what the table says under it, if the table says about the
	// same all over it: a big group that straddles a mask stays put, and is named in the log rather than moved by a guess.
	void ScanProps(AS47Web* W, FS47FreeformTerrainState& S)
	{
		int32 Straddling = 0;
		for (int32 I = 0; I < W->PartCount(); ++I)
		{
			if (W->IsDetachedBakedTerrainNode(I)) continue;
			const FS47WebNode* N = W->Node(I);
			if (!N || !N->Name.StartsWith(TEXT("prop:")) || W->IsHighwayShared(I)) continue;
			auto* C = Cast<UStaticMeshComponent>(N->Comp.Get());
			if (!C || !C->GetStaticMesh() || Cast<UInstancedStaticMeshComponent>(C)) continue;
			const EReliefFrame Frame = ReliefFrameOf(W, I);
			if (Frame == EReliefFrame::None) continue;
			const FBox Box = C->Bounds.GetBox();
			double Least = 1e30, Most = -1e30, Middle = 0;
			for (int32 K = 0; K < 5; ++K)
			{
				const FVector At = K == 0 ? Box.GetCenter() : FVector(K & 1 ? Box.Min.X : Box.Max.X, K & 2 ? Box.Min.Y : Box.Max.Y, Box.Min.Z);
				double X = 0, Z = 0;
				if (!ReliefRoadXZ(W, Frame, At, X, Z)) continue;
				const double Dy = S47Relief::Sample(X, Z);
				if (K == 0) Middle = Dy;
				Least = FMath::Min(Least, Dy); Most = FMath::Max(Most, Dy);
			}
			if (FMath::Max(FMath::Abs(Least), FMath::Abs(Most)) < ReliefMinMove) continue;
			if (Box.GetExtent().Size2D() > 8000 || FMath::Sign(Least) != FMath::Sign(Most) || FMath::Abs(Least) < ReliefMinMove || FMath::Abs(Most) < ReliefMinMove)
			{
				++Straddling;
				UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: relief leaves %s where it is: %.2f to %.2f m under it"), *N->Name, Least, Most);
				continue;
			}
			FS47FreeformTerrainState::FPropLift Lift;
			Lift.C = C; Lift.Flat = C->GetRelativeTransform(); Lift.Dy = Middle;
			S.Props.Add(Lift);
		}
		if (Straddling) S.Notes.Add(FString::Printf(TEXT("%d whole props straddle a mask and stay where they are"), Straddling));
	}
	// g684 and g918, the fence wires as single meshes, have every vertex in road-local metres whatever their parents are
	// (S47HighwayPower). The same copy S47HighwayPower makes of them, with each vertex lifted by the table under it.
	UStaticMesh* LiftedCopy(AS47Web* W, UStaticMesh* Source, int32& Moved)
	{
		Moved = 0;
		if (!Source || !Source->bAllowCPUAccess || !Source->GetRenderData() || Source->GetRenderData()->LODResources.Num() != 1) return nullptr;
		const FStaticMeshLODResources& From = Source->GetRenderData()->LODResources[0];
		const FStaticMeshVertexBuffers& B = From.VertexBuffers;
		const uint32 Count = B.PositionVertexBuffer.GetNumVertices();
		if (!Count || !B.PositionVertexBuffer.GetVertexData() || !B.StaticMeshVertexBuffer.GetTangentData() || !B.StaticMeshVertexBuffer.GetTexCoordData() || From.IndexBuffer.GetIndexDataSize() == 0) return nullptr;
		TArray<FVector3f> Lifted;
		Lifted.Reserve(Count);
		FBox Bounds(ForceInit);
		for (uint32 I = 0; I < Count; ++I)
		{
			const FVector At(B.PositionVertexBuffer.VertexPosition(I));
			const FVector Three = S47Three::ToThree(At);
			const double Dy = S47Relief::Sample(Three.X, Three.Z);
			if (FMath::Abs(Dy) >= ReliefMinMove) ++Moved;
			const FVector Raised = At + FVector(0, 0, Dy * 100);
			Lifted.Add(FVector3f(Raised));
			Bounds += Raised;
		}
		TArray<uint32> Source3;
		From.IndexBuffer.GetCopy(Source3);
		// Freeform's open land (S47OpenLand): of the highway's and the pasture's fences only a short stretch here and there keeps its wire.
		TArray<uint32> Indices;
		Indices.Reserve(Source3.Num());
		TArray<FStaticMeshSection> Sections;
		int32 Cut = 0;
		const auto ThreeOf = [&](uint32 V) { return S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(V))); };
		for (const FStaticMeshSection& Section : From.Sections)
		{
			FStaticMeshSection Part = Section;
			Part.FirstIndex = Indices.Num(); Part.NumTriangles = 0;
			for (uint32 I = Section.FirstIndex; I + 2 < uint32(Source3.Num()) && I < Section.FirstIndex + Section.NumTriangles * 3; I += 3)
			{
				const FVector P0 = ThreeOf(Source3[I]), P1 = ThreeOf(Source3[I + 1]), P2 = ThreeOf(Source3[I + 2]);
				const bool bOnFence = S47OpenLand::OnRoadFence(P0.X, P0.Z) && S47OpenLand::OnRoadFence(P1.X, P1.Z) && S47OpenLand::OnRoadFence(P2.X, P2.Z);
				if (!S47OpenLand::Off() && bOnFence && !(S47OpenLand::FenceWireStays(P0.X, P0.Z) && S47OpenLand::FenceWireStays(P1.X, P1.Z) && S47OpenLand::FenceWireStays(P2.X, P2.Z))) { ++Cut; continue; }
				Indices.Append({ Source3[I], Source3[I + 1], Source3[I + 2] });
				++Part.NumTriangles;
			}
			if (Part.NumTriangles) Sections.Add(Part);
		}
		if (!Moved && !Cut) return nullptr;
		if (Indices.IsEmpty()) return nullptr;
		UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: wires: %d triangles of the old fences cut, %d left"), Cut, Indices.Num() / 3);
		UStaticMesh* Copy = NewObject<UStaticMesh>(W, NAME_None, RF_Transient);
		Copy->bAllowCPUAccess = true; Copy->NeverStream = true; Copy->bSupportRayTracing = false;
		Copy->GetStaticMaterials() = Source->GetStaticMaterials();
		auto Data = MakeUnique<FStaticMeshRenderData>();
		Data->AllocateLODResources(1);
		Data->Bounds = FBoxSphereBounds(Bounds); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1; Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		FStaticMeshLODResources& To = Data->LODResources[0];
		To.Sections.Append(Sections);
		To.VertexBuffers.PositionVertexBuffer.Init(Lifted, true);
		auto& Tangents = To.VertexBuffers.StaticMeshVertexBuffer;
		Tangents.SetUseHighPrecisionTangentBasis(B.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
		Tangents.SetUseFullPrecisionUVs(B.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
		Tangents.Init(B.StaticMeshVertexBuffer.GetNumVertices(), B.StaticMeshVertexBuffer.GetNumTexCoords(), true);
		for (uint32 I = 0; I < B.StaticMeshVertexBuffer.GetNumVertices(); ++I)
		{
			Tangents.SetVertexTangents(I, FVector3f(B.StaticMeshVertexBuffer.VertexTangentX(I)), B.StaticMeshVertexBuffer.VertexTangentY(I), FVector3f(B.StaticMeshVertexBuffer.VertexTangentZ(I)));
			for (uint32 U = 0; U < B.StaticMeshVertexBuffer.GetNumTexCoords(); ++U) Tangents.SetVertexUV(I, U, B.StaticMeshVertexBuffer.GetVertexUV(I, U));
		}
		const uint32 Colors = B.ColorVertexBuffer.GetNumVertices();
		if (Colors)
		{
			if (!B.ColorVertexBuffer.GetVertexData()) return nullptr;
			To.VertexBuffers.ColorVertexBuffer.Init(Colors, true);
			for (uint32 I = 0; I < Colors; ++I) To.VertexBuffers.ColorVertexBuffer.VertexColor(I) = B.ColorVertexBuffer.VertexColor(I);
		}
		To.bHasColorVertexData = Colors > 0; To.bBuffersInlined = true; To.bIsOptionalLOD = false;
		To.SourceMeshBounds = Data->Bounds; To.MaxDeviation = 0;
		To.IndexBuffer.TrySetAllowCPUAccess(true);   // (readable again, for whatever looks at this copy next: ROAD-FENCE-20261115)
		To.IndexBuffer.SetIndices(Indices, EIndexBufferStride::Force32Bit);
		Copy->SetRenderData(MoveTemp(Data));
		Copy->SetExtendedBounds(FBoxSphereBounds(Bounds));
		Copy->InitResources();
		return Copy;
	}
	void ScanWires(AS47Web* W, FS47FreeformTerrainState& S)
	{
		for (int32 I = 0; I < W->PartCount(); ++I)
		{
			if (W->IsDetachedBakedTerrainNode(I)) continue;
			const FS47WebNode* N = W->Node(I);
			if (!N) continue;
			auto* C = Cast<UStaticMeshComponent>(N->Comp.Get());
			if (!C || Cast<UInstancedStaticMeshComponent>(C)) continue;
			if (N->Geo == 684 || N->Geo == 918)
			{
				UStaticMesh* Source = C->GetStaticMesh();
				int32 Moved = 0;
				UStaticMesh* Lifted = LiftedCopy(W, Source, Moved);
				if (Lifted)
				{
					FS47FreeformTerrainState::FWireSwap Entry;
					Entry.Node = I;
					Entry.C = C; Entry.Flat.Reset(Source); Entry.Lifted.Reset(Lifted);
					S.Wires.Add(MoveTemp(Entry));
					S.Notes.Add(FString::Printf(TEXT("g%d wires follow the table at %d vertices"), N->Geo, Moved));
				}
				// ROAD-FENCE-20261115: a mesh whose indices are gone (a copy made without CPU access) is said out loud, not passed over:
				// passed over, the highway's fence wires stood in Freeform with no word in the log.
				else if (Moved == 0 && Source && Source->bAllowCPUAccess && Source->GetRenderData() && Source->GetRenderData()->LODResources.Num() == 1
					&& Source->GetRenderData()->LODResources[0].IndexBuffer.GetIndexDataSize() > 0) continue;
				else S.Notes.Add(FString::Printf(TEXT("g%d wires could not be copied (no CPU access) and stay where they were"), N->Geo));
			}
			else if (N->Geo >= 910 && N->Geo <= 914)
			{
				// The ranch's own meshes belong to S47HighwayRanch, which swaps and fingerprints them. They are measured, not lifted.
				const UStaticMesh* Mesh = C->GetStaticMesh();
				const FStaticMeshRenderData* Data = Mesh && Mesh->bAllowCPUAccess ? Mesh->GetRenderData() : nullptr;
				if (!Data || Data->LODResources.Num() < 1 || !Data->LODResources[0].VertexBuffers.PositionVertexBuffer.GetVertexData()) continue;
				const FPositionVertexBuffer& Positions = Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
				double Largest = 0;
				for (uint32 V = 0; V < Positions.GetNumVertices(); ++V)
				{
					const FVector Three = S47Three::ToThree(FVector(Positions.VertexPosition(V)));
					Largest = FMath::Max(Largest, FMath::Abs(S47Relief::Sample(Three.X, Three.Z)));
				}
				if (Largest > .05) S.Notes.Add(FString::Printf(TEXT("g%d, a ranch mesh, stays fixed over up to %.2f m of table: the table should be 0 under it"), N->Geo, Largest));
			}
		}
	}
	// The real hills in place of the mesas. FAB-WORLD-20261119 (Tom 19 Nov: «ikke behold gamle story fjell»; there is no Story):
	// without the range (not installed, or -S47RangeOff) the old Caliche mesas are hidden all the same, with one line in the log.
	void PrepareRange(AS47Web* W, FS47FreeformTerrainState& S)
	{
		UStaticMeshComponent* Mesas = nullptr;
		for (int32 I = 0; I < W->PartCount() && !Mesas; ++I)
			if (const FS47WebNode* N = W->Node(I); N && N->Name == TEXT("prop:streetGroundMesas"))
				if (auto* C = Cast<UStaticMeshComponent>(N->Comp.Get()); C && C->GetStaticMesh()) Mesas = C;
		if (!Mesas) { S.Notes.Add(TEXT("no prop:streetGroundMesas in this world: no range")); return; }
		const auto NoRange = [&](const TCHAR* Why)
		{
			Mesas->SetHiddenInGame(true);
			S.Notes.Add(FString::Printf(TEXT("%s: the old mesas are hidden, no range in their place"), Why));
		};
		if (FParse::Param(FCommandLine::Get(), TEXT("S47RangeOff"))) return NoRange(TEXT("-S47RangeOff"));
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, RangeMeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, RangeMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh || !Material) return NoRange(TEXT("the range is not installed"));
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, GetTransientPackage());
		if (!Mid) return NoRange(TEXT("the range's material would not instance"));
		Mid->SetForceMipLevelsToBeResident(true, true, -1.f);
		S.RangeMid.Reset(Mid);
		S.Range.C = Mesas; S.Range.Range.Reset(Mesh);
	}
	// Once on, the range stays when the land goes flat again: the old mesas do not come back.
	void ApplyRange(FS47FreeformTerrainState& S, bool bOn)
	{
		FS47FreeformTerrainState::FRangeSwap& R = S.Range;
		UStaticMeshComponent* C = R.C.Get();
		if (!C || !bOn || C->GetStaticMesh() == R.Range.Get()) return;
		C->SetStaticMesh(R.Range.Get());
		C->SetMaterial(0, S.RangeMid.Get());
		for (int32 Slot = 1; Slot < C->GetNumMaterials(); ++Slot) C->SetMaterial(Slot, S.RangeMid.Get());
		// A 24 km range would throw its shadow across the whole plain; hills keep their shading, and the land its sun.
		C->SetCastShadow(false);
	}
	bool PrepareRelief(AS47Web* W, FS47FreeformTerrainState& S)
	{
		const auto Fail = [&](const FString& Why)
		{
			S.bFailed = true;
			UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: Freeform's land stays flat: %s"), *Why);
			return false;
		};
		if (FParse::Param(FCommandLine::Get(), TEXT("S47ReliefOff"))) return Fail(TEXT("-S47ReliefOff"));
		if (!S47Relief::Ready()) return Fail(TEXT("no usable relief table"));
		// FAB-1116: the same graph with Tom's Megascans ground scans in its layers, when that copy and its road edge are imported.
		UMaterialInterface* Material = S47Fab1116::GroundMaterial();
		if (!Material) Material = LoadObject<UMaterialInterface>(nullptr, ReliefMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Material) return Fail(TEXT("the relief material is not installed"));
		const struct { int32 Node, Geo; const TCHAR* Path; } Wanted[] = { { ReliefRoadNode, ReliefRoadGeo, ReliefRoadPath }, { ReliefSaroNode, ReliefSaroGeo, ReliefSaroPath } };
		TArray<FS47FreeformTerrainState::FGroundSwap> Swaps;
		for (const auto& Want : Wanted)
		{
			const FS47WebNode* N = W->Node(Want.Node);
			auto* C = N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
			if (!C || N->Geo != Want.Geo || !C->GetStaticMesh()) return Fail(FString::Printf(TEXT("node %d is not the ground it should be"), Want.Node));
			UStaticMesh* Relief = LoadObject<UStaticMesh>(nullptr, Want.Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Relief) return Fail(FString::Printf(TEXT("%s is not installed"), Want.Path));
			if (!Relief->GetBodySetup()) UE_LOG(LogS47FreeformTerrain, Warning, TEXT("S47: %s has no collision: the walker's void guard will refuse it"), Want.Path);
			FS47FreeformTerrainState::FGroundSwap Entry;
			Entry.Node = Want.Node;
			Entry.C = C; Entry.Flat.Reset(C->GetStaticMesh()); Entry.Relief.Reset(Relief);
			Swaps.Add(MoveTemp(Entry));
		}
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Material, GetTransientPackage());
		if (!Mid) return Fail(TEXT("the relief material would not instance"));
		// The low mips of these sets read far paler than the full texture (see S47MesaRock): a game opened to a white yard.
		Mid->SetForceMipLevelsToBeResident(true, true, -1.f);
		S.Mid.Reset(Mid);
		S.Grounds = MoveTemp(Swaps);
		// Tom, 7 November: "overlapp mellom to forskjellige teksturer". The SARO corridor's flat ground (node 953) is no relief mesh, so it stayed on M_S47_DesertGround, another
		// set of layers and tints, with a straight edge along the farm at road x 107.66 and along the whole strip. It takes the relief's material now. It has no sediment in its UV1
		// and no vertex colours: PlainMesh stands for both, with the shade the ring and the yard carry (MakeYardGround).
		if (const FS47WebNode* CorridorNode = W->Node(ReliefCorridorGroundNode))
			if (auto* CorridorComp = Cast<UStaticMeshComponent>(CorridorNode->Comp.Get()); CorridorComp && CorridorNode->Name == TEXT("saroCorridorGround"))
				if (UMaterialInstanceDynamic* CorridorMid = UMaterialInstanceDynamic::Create(Material, GetTransientPackage()))
				{
					CorridorMid->SetScalarParameterValue(TEXT("PlainMesh"), 1.f);
					CorridorMid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
					S.CorridorMid.Reset(CorridorMid);
					S.Corridor = CorridorComp;
				}
		const double Started = FPlatformTime::Seconds();
		ScanInstances(W, S);
		ScanProps(W, S);
		ScanWires(W, S);
		ScanCurvedRoads(W, S);
		PrepareRange(W, S);
		TArray<FString> Zones;
		if (!S47Relief::CheckZones(Zones)) for (const FString& Line : Zones) if (Line.StartsWith(TEXT("FAIL"))) UE_LOG(LogS47FreeformTerrain, Warning, TEXT("S47: %s"), *Line);
		UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: Freeform's land ready: %d instances (%d wire pieces) and %d props to lift, measured in %.1f ms"), S.Instances, S.Segments, S.Props.Num(), (FPlatformTime::Seconds() - Started) * 1000);
		for (const FString& Note : S.Notes) UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: relief: %s"), *Note);
		S.bPrepared = true;
		return true;
	}
	void SwapMeshKeepingMaterials(UStaticMeshComponent* C, UStaticMesh* Mesh)
	{
		const TArray<UMaterialInterface*> Materials = C->GetMaterials();
		C->SetStaticMesh(Mesh);
		for (int32 Slot = 0; Slot < Materials.Num(); ++Slot) C->SetMaterial(Slot, Materials[Slot]);
	}
	// Caliche's tiles of mineral soil lie 16 mm over the old ground: where the land has moved they float or sink under it, so
	// those keep out of the way. In town, where it has not moved, they stay.
	void HideOldSoil(AS47Web* W, bool bOn)
	{
		for (int32 Tile = 0; const FS47WebNode* TileNode = W->Node(Tile); ++Tile)
		{
			if (!TileNode->Name.StartsWith(TEXT("prop:streetGroundNature"))) continue;
			UPrimitiveComponent* TileMesh = Cast<UPrimitiveComponent>(TileNode->Comp.Get());
			if (!TileMesh) continue;
			double Rx = 0, Rz = 0;
			const bool bKnown = ReliefRoadXZ(W, ReliefFrameOf(W, Tile), TileMesh->Bounds.Origin, Rx, Rz);
			bool bSite = false;   // CALICHE-GROUND: nor may a tile lie over a site's pad, bank or cut (S47GroundEdits): it would stand in the areaway
			if (bOn && bKnown)
			{
				const FVector E = TileMesh->Bounds.BoxExtent / 100.0;
				const FBox2D SoilBox(FVector2D(Rx - E.X, Rz - E.Y), FVector2D(Rx + E.X, Rz + E.Y));
				for (const FBox2D& B : S47GroundEdits::ClearBoxes()) bSite |= SoilBox.Intersect(B);
			}
			const double MoveSample = FMath::Abs(S47Relief::Sample(Rx, Rz)) + FMath::Abs(S47RoadTerrain::RoadProfileDeltaY(Rx, Rz));
			TileMesh->SetHiddenInGame(bOn && (!bKnown || bSite || MoveSample > .03));
		}
		// The finale's ground stands hidden here, its collision on: a ray in Freeform must not find land nobody sees.
		for (int32 Finale : {1820, 1821})
			if (const FS47WebNode* FinaleNode = W->Node(Finale))
				if (UPrimitiveComponent* FinaleMesh = Cast<UPrimitiveComponent>(FinaleNode->Comp.Get()))
					FinaleMesh->SetCollisionEnabled(bOn ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	}
	void HideReplacedVisuals(AS47Web* W, FS47FreeformTerrainState& S)
	{
		if (!W || !W->HasBakedTerrainRoads()) return;
		auto SuppressComp = [](UPrimitiveComponent* P)
		{
			if (!P) return;
			P->SetVisibility(false, false);
			P->SetHiddenInGame(true);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		};
		for (const auto& G : S.Grounds) if (W->IsDetachedBakedTerrainNode(G.Node)) SuppressComp(G.C.Get());
		if (W->IsDetachedBakedTerrainNode(ReliefCorridorGroundNode)) SuppressComp(S.Corridor.Get());
		SuppressComp(S.Range.C.Get());
		for (const auto& Wire : S.Wires) if (W->IsDetachedBakedTerrainNode(Wire.Node)) SuppressComp(Wire.C.Get());
		for (const auto& Road : S.CurvedRoads) if (W->IsDetachedBakedTerrainNode(Road.Node)) SuppressComp(Road.C.Get());
		W->DetachBakedTerrainRoadsDuplicates();
	}
	bool MatPathMatches(UMaterialInterface* Mat, TFunctionRef<bool(const FString&)> Pred)
	{
		for (UMaterialInterface* Cur = Mat; Cur;)
		{
			if (Pred(Cur->GetPathName())) return true;
			const UMaterialInstance* Inst = Cast<UMaterialInstance>(Cur);
			Cur = Inst ? Inst->Parent.Get() : nullptr;
		}
		return false;
	}
	void ScanBakedLevels(AS47Web* W, FS47FreeformTerrainState& S)
	{
		if (!W || !W->HasBakedTerrainRoads()) return;
		TArray<ULevel*> LoadedLevels;
		W->CollectLoadedTerrainRoadsLevels(LoadedLevels, false);
		for (ULevel* BakedLevel : LoadedLevels)
		{
			if (!BakedLevel || S.BoundBakedLevels.Contains(BakedLevel)) continue;
			S.BoundBakedLevels.Add(BakedLevel);
			for (AActor* BakedActor : BakedLevel->Actors)
			{
				if (!BakedActor) continue;
				const FString ActorName = BakedActor->GetName();
				TInlineComponentArray<UStaticMeshComponent*> ActorComps;
				BakedActor->GetComponents(ActorComps);
				for (UStaticMeshComponent* BakedComp : ActorComps)
				{
					if (!BakedComp || !BakedComp->GetStaticMesh() || BakedComp->IsA<UInstancedStaticMeshComponent>()) continue;
					const FString MeshName = BakedComp->GetStaticMesh()->GetName();
					UMaterialInterface* Slot0 = BakedComp->GetNumMaterials() > 0 ? BakedComp->GetMaterial(0) : nullptr;
					const bool bEdgeMat = MatPathMatches(Slot0, [](const FString& P) { return P.Contains(TEXT("M_S47_RoadEdge")) || P.Contains(TEXT("M_Fab1116_RoadEdge")); });
					if (bEdgeMat)
					{
						// A pre-existing runtime edge may already have overrides. Give this
						// Web its own sibling rather than using a dynamic parent.
						auto* Existing = Cast<UMaterialInstanceDynamic>(Slot0);
						auto* Parent = Existing ? Existing->Parent.Get() : Slot0;
						if (!Parent || Parent->IsA<UMaterialInstanceDynamic>()) continue;
						UMaterialInstanceDynamic* EdgeMid = UMaterialInstanceDynamic::Create(Parent, GetTransientPackage());
						if (EdgeMid)
						{
							EdgeMid->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
							if (Existing)
							{
								EdgeMid->CopyParameterOverrides(Existing);
								if (S.Mid) EdgeMid->CopyInterpParameters(S.Mid.Get());
							}
							else if (S.Mid) EdgeMid->CopyParameterOverrides(S.Mid.Get());
							const bool bSandEdge = ActorName.Contains(TEXT("Sand")) || MeshName.Contains(TEXT("Sand"));
							const bool bYardEdge = ActorName.Contains(TEXT("SaroYard")) || MeshName.Contains(TEXT("SaroYard"));
							if (bSandEdge) EdgeMid->SetVectorParameterValue(TEXT("Gain"), FLinearColor(1.06f, 1.00f, .92f, 1.f));
							for (int32 SlotIdx = 0; SlotIdx < BakedComp->GetNumMaterials(); ++SlotIdx) S.SetBakedSlot(BakedComp, SlotIdx, EdgeMid);
							FS47FreeformTerrainState::FBakedRoadEdge EdgeRec;
							EdgeRec.C = BakedComp;
							EdgeRec.Mid.Reset(EdgeMid);
							EdgeRec.bSand = bSandEdge;
							EdgeRec.bYard = bYardEdge;
							S.BakedRoadEdges.Add(MoveTemp(EdgeRec));
						}
						continue;
					}
					const bool bRangeMat = MatPathMatches(Slot0, [](const FString& P) { return P.Contains(TEXT("M_S47_FreeformRange")) || P.Contains(TEXT("M_S47_NatureRange")); });
					if (bRangeMat || MeshName.Contains(TEXT("SM_FF_Range")) || MeshName.Contains(TEXT("SM_S47_NatureRange")) || ActorName.Contains(TEXT("streetGroundMesas")))
					{
						S.BakedRanges.AddUnique(BakedComp);
						continue;
					}
					const bool bMesaMat = MatPathMatches(Slot0, [](const FString& P) { return P.Contains(TEXT("M_S47_Mesas")) || P.Contains(TEXT("M_S47_NatureMesa")); });
					if (bMesaMat || MeshName.Contains(TEXT("SM_S47_Mesas")) || ActorName.Contains(TEXT("S47Mesas")))
					{
						S.BakedMesas.AddUnique(BakedComp);
						continue;
					}
					const bool bCorridorOldMat = MatPathMatches(Slot0, [](const FString& P) { return P.Contains(TEXT("MI_W416")); });
					if (ActorName.Contains(TEXT("saroCorridorGround")) || MeshName.Contains(TEXT("saroCorridorGround")) || bCorridorOldMat)
					{
						S.BakedCorridors.AddUnique(BakedComp);
						continue;
					}
					const bool bGroundMat = MatPathMatches(Slot0, [](const FString& P) { return P.Contains(TEXT("M_S47_FreeformGround")) || P.Contains(TEXT("M_Fab1116_FreeformGround")); });
					if (MeshName.Contains(TEXT("SM_FF_Ground_Road")) || MeshName.Contains(TEXT("SM_FF_Ground_Saro"))
						|| (bGroundMat && (MeshName.Contains(TEXT("SM_Baked_Caliche_TerrainRoads_")) || ActorName.Contains(TEXT("RoadGround")) || ActorName.Contains(TEXT("SaroGround"))
							|| ActorName.Contains(TEXT("RoadEdgeRoadLip")) || ActorName.Contains(TEXT("Skirt")) || ActorName.Contains(TEXT("CorridorLip")))))
					{
						S.BakedGrounds.AddUnique(BakedComp);
					}
				}
			}
		}
	}
	void SyncBakedMaterials(AS47Web* W, FS47FreeformTerrainState& S)
	{
		if (!W || !W->HasBakedTerrainRoads()) return;
		ScanBakedLevels(W, S);
		auto ApplyMatList = [&S](const TArray<TWeakObjectPtr<UStaticMeshComponent>>& Comps, UMaterialInterface* Want)
		{
			if (!Want) return;
			for (const TWeakObjectPtr<UStaticMeshComponent>& Weak : Comps)
			{
				UStaticMeshComponent* Comp = Weak.Get();
				if (!Comp) continue;
				for (int32 SlotIdx = 0; SlotIdx < Comp->GetNumMaterials(); ++SlotIdx)
				{
					S.SetBakedSlot(Comp, SlotIdx, Want);
				}
			}
		};
		ApplyMatList(S.BakedGrounds, S.Mid.Get());
		ApplyMatList(S.BakedCorridors, S.CorridorMid.Get());
		UMaterialInterface* RangeWant = S47TerrainOwned::RangeSkin(S.Owned.Get());
		if (!RangeWant) RangeWant = S.RangeMid.Get();
		if (UMaterialInterface* NatureRange = S47Nature::RangeMaterial(W)) RangeWant = NatureRange;
		ApplyMatList(S.BakedRanges, RangeWant);
		UMaterialInterface* MesaWant = S47Nature::MesaMaterial(W);
		if (!MesaWant) MesaWant = S47Mesas::OwnMid();
		ApplyMatList(S.BakedMesas, MesaWant);
		const UMaterialInstanceDynamic* PlainGround = S.Mid.Get();
		const UMaterialInstanceDynamic* YardGround = S.CorridorMid.Get();
		for (const auto& EdgeRec : S.BakedRoadEdges)
		{
			UMaterialInstanceDynamic* EdgeMid = EdgeRec.Mid.Get();
			const UMaterialInstanceDynamic* Src = EdgeRec.bYard && YardGround ? YardGround : PlainGround;
			if (!EdgeMid || !Src) continue;
			for (const TCHAR* Param : { TEXT("GroundTint"), TEXT("CrustTint"), TEXT("GravelTint") })
			{
				FLinearColor WantVal, HaveVal;
				if (Src->GetVectorParameterValue(Param, WantVal) && (!EdgeMid->GetVectorParameterValue(Param, HaveVal) || !HaveVal.Equals(WantVal, .001f)))
					EdgeMid->SetVectorParameterValue(Param, WantVal);
			}
			for (const TCHAR* Param : { TEXT("GravelAmount"), TEXT("CrustAmount"), TEXT("WetK") })
			{
				float WantVal = 0.f, HaveVal = 0.f;
				if (Src->GetScalarParameterValue(Param, WantVal) && (!EdgeMid->GetScalarParameterValue(Param, HaveVal) || !FMath::IsNearlyEqual(HaveVal, WantVal, .001f)))
					EdgeMid->SetScalarParameterValue(Param, WantVal);
			}
			if (UStaticMeshComponent* Comp = EdgeRec.C.Get())
			{
				for (int32 SlotIdx = 0; SlotIdx < Comp->GetNumMaterials(); ++SlotIdx)
				{
					S.SetBakedSlot(Comp, SlotIdx, EdgeMid);
				}
			}
		}
	}
	UStaticMeshComponent* VisibleBakedRange(const FS47FreeformTerrainState& S)
	{
		for (const TWeakObjectPtr<UStaticMeshComponent>& Weak : S.BakedRanges)
		{
			UStaticMeshComponent* Comp = Weak.Get();
			if (Comp && Comp->IsRegistered() && Comp->IsVisible()) return Comp;
		}
		for (const TWeakObjectPtr<UStaticMeshComponent>& Weak : S.BakedRanges)
		{
			if (UStaticMeshComponent* Comp = Weak.Get()) return Comp;
		}
		return nullptr;
	}
	void ApplyRelief(AS47Web* W, FS47FreeformTerrainState& S, bool bOn)
	{
		const double Started = FPlatformTime::Seconds();
		const bool bBaked = W && W->HasBakedTerrainRoads();
		S47Relief::SetActive(bOn);
		S47RoadTerrain::SetLivingRoads(bOn);
		for (auto& G : S.Grounds)
		{
			UStaticMeshComponent* C = G.C.Get();
			if (!C) continue;
			const bool bDetached = W && W->IsDetachedBakedTerrainNode(G.Node);
			if (bOn)
			{
				// What S47MesaRock has given it so far comes back when the land goes flat again. Collision settings stay with the component.
				G.FlatMaterials.Reset();
				for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) G.FlatMaterials.Emplace(C->GetMaterial(Slot));
				if (!bDetached) C->SetStaticMesh(G.Relief.Get());
				for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) C->SetMaterial(Slot, S.Mid.Get());
			}
			else
			{
				if (!bDetached) C->SetStaticMesh(G.Flat.Get());
				for (int32 Slot = 0; Slot < G.FlatMaterials.Num(); ++Slot) C->SetMaterial(Slot, G.FlatMaterials[Slot].Get());
			}
		}
		if (UStaticMeshComponent* C = S.Corridor.Get())
		{
			if (bOn)
			{
				S.CorridorFlat.Reset();
				for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot) S.CorridorFlat.Emplace(C->GetMaterial(Slot));
				C->SetMaterial(0, S.CorridorMid.Get());
			}
			else for (int32 Slot = 0; Slot < S.CorridorFlat.Num(); ++Slot) C->SetMaterial(Slot, S.CorridorFlat[Slot].Get());
		}
		for (const auto& Row : S.Rows)
		{
			UInstancedStaticMeshComponent* C = Row.C.Get();
			if (!C) continue;
			// (tens of thousands in Caliche's nature: one tree build at the end, not one for each)
			auto* H = Cast<UHierarchicalInstancedStaticMeshComponent>(C);
			const bool bAutoTree = H && H->bAutoRebuildTreeOnInstanceChanges;
			if (H) H->bAutoRebuildTreeOnInstanceChanges = false;
			for (int32 K = 0; K < Row.Index.Num(); ++K) C->UpdateInstanceTransform(Row.Index[K], bOn ? Row.Lifted[K] : Row.Flat[K], false, false, true);
			C->MarkRenderStateDirty();
			if (H) { H->BuildTreeIfOutdated(false, true); H->bAutoRebuildTreeOnInstanceChanges = bAutoTree; }
		}
		for (const auto& Lift : S.Props)
		{
			UStaticMeshComponent* C = Lift.C.Get();
			if (!C) continue;
			if (bOn) C->SetWorldLocation(C->GetComponentLocation() + FVector(0, 0, Lift.Dy * 100));
			else C->SetRelativeTransform(Lift.Flat);
		}
		for (const auto& Wire : S.Wires)
		{
			if (W && W->IsDetachedBakedTerrainNode(Wire.Node)) continue;
			if (UStaticMeshComponent* C = Wire.C.Get()) SwapMeshKeepingMaterials(C, bOn ? Wire.Lifted.Get() : Wire.Flat.Get());
		}
		for (const auto& Road : S.CurvedRoads)
		{
			if (W && W->IsDetachedBakedTerrainNode(Road.Node)) continue;
			if (UStaticMeshComponent* C = Road.C.Get()) SwapMeshKeepingMaterials(C, bOn ? Road.Lifted.Get() : Road.Flat.Get());
		}
		if (!bBaked) ApplyRange(S, bOn);
		HideReplacedVisuals(W, S);
		SyncBakedMaterials(W, S);
		S.bOn = bOn;
		UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47: Freeform's land %s in %.1f ms"), bOn ? TEXT("on") : TEXT("off"), (FPlatformTime::Seconds() - Started) * 1000);
	}
}

namespace S47TownPlantMask
{
	static void Refresh(UHierarchicalInstancedStaticMeshComponent* C)
	{
		C->BuildTreeIfOutdated(false, true);
		C->MarkRenderStateDirty();
	}

	void Restore(AS47Web* Web)
	{
		if (!Web || !Web->FreeformTerrain) return;
		auto& Rows = Web->FreeformTerrain->TownPlants;
		int32 Applied = 0, Restored = 0;
		for (const auto& Row : Rows)
		{
			Applied += Row.Before.Num();
			auto* C = Row.Component.Get();
			if (!C || C->GetStaticMesh() != Row.Mesh.Get()) continue;
			bool bChanged = false;
			for (const auto& Pair : Row.Before)
			{
				FTransform Current, Expected = Pair.Value;
				Expected.SetScale3D(FVector(.0001));
				// A later edit owns its transform. Never put world coordinates back after a stream move.
				if (Pair.Key >= C->GetInstanceCount() || !C->GetInstanceTransform(Pair.Key, Current, false)
					|| !Current.Equals(Expected, 1.e-5)) continue;
				if (!C->UpdateInstanceTransform(Pair.Key, Pair.Value, false, false, true)) continue;
				bChanged = true;
				if (C->GetInstanceTransform(Pair.Key, Current, false) && Current.Equals(Pair.Value, 1.e-5)) ++Restored;
			}
			if (bChanged) Refresh(C);
		}
		if (Applied) UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47 TerrainRoads: returned %d/%d town plants"), Restored, Applied);
		Rows.Reset();
	}

	void Apply(AS47Web* Web, TFunctionRef<bool(const FVector&)> UnderSite)
	{
		if (!Web || !Web->FreeformTerrain || !Web->HasBakedTerrainRoads()
			|| (Web->AreaName() != TEXT("road") && Web->AreaName() != TEXT("diner"))) return;
		auto& Rows = Web->FreeformTerrain->TownPlants;
		if (!Rows.IsEmpty()) return;
		const auto* Ground = Web->BakedTerrainGroundForArea(TEXT("road"));
		const AActor* Owner = Ground ? Ground->GetOwner() : nullptr;
		const ULevel* Road = Owner && Owner->ActorHasTag(TEXT("S47Scope.RoadOnly")) ? Owner->GetLevel() : nullptr;
		if (!Road || !Road->bIsVisible || Owner->IsHidden()) return;
		int32 Seen = 0, Applied = 0;
		for (AActor* A : Road->Actors)
		{
			if (!IsValid(A) || A->IsHidden() || !A->ActorHasTag(TEXT("S47Scope.SharedLandscape"))) continue;
			TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Components(A);
			for (auto* C : Components)
			{
				if (!C->IsRegistered() || !C->IsVisible() || C->bHiddenInGame || !C->GetStaticMesh()
					|| !C->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_"))) continue;
				FS47FreeformTerrainState::FTownPlants Row;
				Row.Component = C;
				Row.Mesh = C->GetStaticMesh();
				const int32 InstanceCount = C->GetInstanceCount();
				Seen += InstanceCount;
				for (int32 I = 0; I < InstanceCount; ++I)
				{
					FTransform Before;
					if (!C->GetInstanceTransform(I, Before, false) || Before.GetScale3D().GetAbsMin() < .001
						|| !UnderSite(C->GetComponentTransform().TransformPosition(Before.GetLocation()))) continue;
					FTransform Hidden = Before;
					Hidden.SetScale3D(FVector(.0001));
					if (C->UpdateInstanceTransform(I, Hidden, false, false, true)) Row.Before.Emplace(I, Before);
				}
				if (Row.Before.IsEmpty()) continue;
				Applied += Row.Before.Num();
				Rows.Add(MoveTemp(Row));
				Refresh(C);
			}
		}
		UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47 TerrainRoads: masked %d/%d town plants in %d groups"), Applied, Seen, Rows.Num());
	}
}

namespace S47FreeformTerrain
{
	void ReturnBakedMaterials(AS47Web* Web, const FS47WorldLayer* RoadLayer)
	{
		if (!Web || !Web->FreeformTerrain.IsValid()) return;
		S47TownPlantMask::Restore(Web);
		int32 Borrowed = 0, Restored = 0;
		if (RoadLayer)
		{
			for (const auto& Pair : Web->FreeformTerrain->BakedSlots)
			{
				const auto& Slot = Pair.Value;
				if (!RoadLayer->Borrows(Slot.Actor.Get())) continue;
				++Borrowed;
				auto* C = Pair.Key.Key.Get();
				const int32 Index = Pair.Key.Value;
				if (!Slot.StillApplied(C, Index)) continue;
				C->SetMaterial(Index, Slot.Before.Get());
				if ((C->OverrideMaterials.IsValidIndex(Index) ? C->OverrideMaterials[Index].Get() : nullptr) == Slot.Before.Get()) ++Restored;
			}
		}
		if (Borrowed) UE_LOG(LogS47FreeformTerrain, Display, TEXT("S47 TerrainRoads: returned %d/%d borrowed material slots"), Restored, Borrowed);
		// Release strong material and mesh references, including the private projections.
		Web->FreeformTerrain.Reset();
	}

	bool UsesSharedLandscape(const US47Main* Main)
	{
		return Main && (Main->IsFreeform() || Main->SessionMode == ES47SessionMode::Midnight);
	}

	bool Reconcile(US47Main* Main)
	{
		AS47Web* W = Main ? Main->Web.Get() : nullptr;
		if (!W || !W->IsLoaded()) return false;
		const bool bShared = UsesSharedLandscape(Main);
		if (!W->FreeformTerrain.IsValid())
		{
			// A new world always starts flat (AS47Web::BeginPlay turned the table off for its build).
			if (!bShared) return false;
			W->FreeformTerrain = MakeShared<FS47FreeformTerrainState>();
		}
		FS47FreeformTerrainState& S = *W->FreeformTerrain;
		const bool bWant = bShared && W->HighwayLandscapeReady();
		const bool bBaked = W->HasBakedTerrainRoads();
		if (bWant && !S.bPrepared && !S.bFailed) PrepareRelief(W, S);
		const bool bNext = bWant && S.bPrepared;
		if (bNext != S.bOn) { ApplyRelief(W, S, bNext); HideOldSoil(W, bNext); S47HighwayPower::Reseat(W); }
		else if (S.bOn)
		{
			// Whoever sets a material on the ground later must not take it back to the flat land's.
			for (const auto& G : S.Grounds) if (UStaticMeshComponent* C = G.C.Get()) if (C->GetMaterial(0) != S.Mid.Get()) C->SetMaterial(0, S.Mid.Get());
			// (the range's own MID, or the owned skin while s47.look.RangeOwned 3 has it on)
			UMaterialInterface* RangeWant = S47TerrainOwned::RangeSkin(S.Owned.Get());
			if (!RangeWant) RangeWant = S.RangeMid.Get();
			// NATURE-20261201 (s47.look.Nature): its copy of the range's graph, toned from the MID above (S47Nature.h)
			if (UMaterialInterface* Nature = S47Nature::RangeMaterial(W)) RangeWant = Nature;
			if (!bBaked)
			{
				if (UStaticMeshComponent* C = S.Range.C.Get()) if (C->GetMaterial(0) != RangeWant) C->SetMaterial(0, RangeWant);
			}
			else
			{
				HideReplacedVisuals(W, S);
			}
			if (UStaticMeshComponent* C = S.Corridor.Get()) if (C->GetMaterial(0) != S.CorridorMid.Get()) C->SetMaterial(0, S.CorridorMid.Get());
		}
		// T16-02 / T16-03 (s47.look.RangeOwned, s47.look.FarmGround): built once the land is on, then shown, hidden and toned; no allocation.
		UStaticMeshComponent* RangeOn = bBaked ? VisibleBakedRange(S) : S.Range.C.Get();
		if (!bBaked && RangeOn && RangeOn->GetStaticMesh() != S.Range.Range.Get() && !S47Nature::IsNatureMesh(RangeOn->GetStaticMesh())) RangeOn = nullptr;
		S47TerrainOwned::Reconcile(W, S.Owned, S.bOn, RangeOn, S.RangeMid.Get(), S.Mid.Get());
		// MESAS-20261201 (s47.look.Mesas): with the range, in its frame, toned as it is (S47Mesas.h)
		S47Mesas::Reconcile(W, S.bOn && !bBaked ? RangeOn : nullptr, RangeMid(W));
		// NATURE-20261201 (s47.look.Nature): after the mesas, which it draws as well
		S47Nature::Reconcile(W, S.bOn ? RangeOn : nullptr, RangeMid(W));
		if (bBaked && S.bOn) SyncBakedMaterials(W, S);
		S47SlopePlants::Reconcile(W, S.bOn && !bBaked ? RangeOn : nullptr, RangeMid(W));   // SLOPEPLANTS-20261201 (s47.look.SlopePlants): plants on the hills and mesas
		return S.bOn;
	}
	void SitesChanged(AS47Web* Web) { if (Web && IsOn(Web)) HideOldSoil(Web, true); }
	void FollowArea(AS47Web* Web)
	{
		if (Web && Web->FreeformTerrain.IsValid()) S47TerrainOwned::FollowArea(Web->FreeformTerrain->Owned, Web->Area());
	}
	bool OwnedFootRock(const AS47Web* Web, double RoadX, double RoadZ, FVector& OutRoad, double& OutHeightM)
	{
		return IsOn(Web) && S47TerrainOwned::NearestFootRock(Web->FreeformTerrain->Owned.Get(), RoadX, RoadZ, OutRoad, OutHeightM);
	}
	bool IsOn(const AS47Web* Web) { return Web && Web->FreeformTerrain.IsValid() && Web->FreeformTerrain->bOn; }
	bool IsRelief(const AS47Web* Web, const UStaticMesh* Mesh)
	{
		if (!IsOn(Web) || !Mesh) return false;
		for (const auto& G : Web->FreeformTerrain->Grounds) if (G.Relief.Get() == Mesh) return true;
		for (const auto& R : Web->FreeformTerrain->CurvedRoads) if (R.Lifted.Get() == Mesh) return true;
		return false;
	}
	const TCHAR* RoadMeshPath() { return ReliefRoadPath; }
	bool HoldsMaterial(const AS47Web* Web, const UStaticMeshComponent* Component)
	{
		if (!IsOn(Web) || !Component) return false;
		const FS47FreeformTerrainState& S = *Web->FreeformTerrain;
		for (const auto& G : S.Grounds) if (G.C.Get() == Component) return true;
		for (const auto& Weak : S.BakedGrounds) if (Weak.Get() == Component) return true;
		for (const auto& Weak : S.BakedRanges) if (Weak.Get() == Component) return true;
		for (const auto& Weak : S.BakedCorridors) if (Weak.Get() == Component) return true;
		for (const auto& Weak : S.BakedMesas) if (Weak.Get() == Component) return true;
		for (const auto& Edge : S.BakedRoadEdges) if (Edge.C.Get() == Component) return true;
		return S.Range.C.Get() == Component || S.Corridor.Get() == Component;
	}
	UMaterialInstanceDynamic* GroundMid(const AS47Web* Web) { return IsOn(Web) ? Web->FreeformTerrain->Mid.Get() : nullptr; }
	UMaterialInstanceDynamic* RangeMid(const AS47Web* Web)
	{
		if (!IsOn(Web)) return nullptr;
		if (UMaterialInstanceDynamic* Skin = S47TerrainOwned::RangeSkin(Web->FreeformTerrain->Owned.Get())) return Skin;
		return Web->FreeformTerrain->RangeMid.Get();
	}
	UMaterialInstanceDynamic* CorridorMid(const AS47Web* Web) { return IsOn(Web) ? Web->FreeformTerrain->CorridorMid.Get() : nullptr; }
	void Report(const AS47Web* Web, TArray<FString>& Lines)
	{
		if (!Web || !Web->FreeformTerrain.IsValid()) { Lines.Add(TEXT("relief: not prepared")); return; }
		const FS47FreeformTerrainState& S = *Web->FreeformTerrain;
		Lines.Add(FString::Printf(TEXT("relief: on %d, %d grounds, %d instances (%d wire pieces), %d props, %d wire meshes"), S.bOn, S.Grounds.Num(), S.Instances, S.Segments, S.Props.Num(), S.Wires.Num()));
		const UStaticMeshComponent* RangeC = S.Range.C.Get();
		Lines.Add(FString::Printf(TEXT("range: %s, on the mesas' node: %s"), RangeC ? TEXT("installed") : TEXT("not in use"), RangeC && RangeC->GetStaticMesh() ? *RangeC->GetStaticMesh()->GetName() : TEXT("-")));
		Lines.Append(S.Notes);
		S47TerrainOwned::Report(S.Owned.Get(), Lines);
		S47Mesas::Report(Web, Lines);
		S47Nature::Report(Web, Lines);
		S47SlopePlants::Report(Web, Lines);
	}
}
