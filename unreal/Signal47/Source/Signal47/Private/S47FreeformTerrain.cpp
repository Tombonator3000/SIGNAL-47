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

#if WITH_EDITOR && WITH_EDITORONLY_DATA && PLATFORM_LINUX


#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Materials/MaterialInterface.h"
#include "Hash/Blake3.h"

// Same-engine Linux editor comparison of the single, resident road fallback.
// The caller checks HiRes source, Nanite settings and the independent collision asset.

#if WITH_EDITOR
#include "StaticMeshResources.h"

// Editor diagnostic only. ED499 must validate CPU buffers/sizes before this call.
// Never touch the source buffer. The caller still checks every packed corner.
namespace S47RoadRepair
{
inline bool Plan(const FStaticMeshLODResources& L, TMap<uint32,FVector3f>& Out, FString& Error)
{
    Out.Reset();
    Error.Reset();
    const auto& A=L.VertexBuffers.StaticMeshVertexBuffer;
    const auto& P=L.VertexBuffers.PositionVertexBuffer;
    const auto Idx=L.IndexBuffer.GetArrayView();
    const uint32 Count=P.GetNumVertices();
    auto Reject=[&](const TCHAR* Reason) { if (Error.IsEmpty()) Error=Reason; };
    if (Idx.Num()%3 || !A.GetNumTexCoords() || A.GetNumVertices()!=Count)
    { Reject(TEXT("ED530 invalid buffers")); return false; }
    struct FAxis
    {
        uint32 Vertex=0;
        int32 Hits=0;
        FVector3d First=FVector3d::ZeroVector;
        FVector3d Sum=FVector3d::ZeroVector;
    };
    FAxis Axes[3];
    int32 Found=0, Incident=0;
    const double NormalSlack=.867/(A.GetUseHighPrecisionTangentBasis()?32767.:127.);
    for (int32 K=0; K<Idx.Num(); K+=3)
    {
        uint32 V[3];
        bool Safe=true, Needed=false, Zero[3]={};
        for (int32 J=0; J<3; ++J)
        {
            V[J]=Idx[K+J];
            if (V[J]>=Count) { Reject(TEXT("ED530 bad index")); Safe=false; continue; }
            const FVector3f X(A.VertexTangentX(V[J]));
            Zero[J]=X.IsZero();
            Needed |= Zero[J];
        }
        if (!Safe || !Needed) continue;
        if (++Incident>64) { Error=TEXT("ED530 more than 64 incident triangles"); return false; }
        FVector3d Pos[3], N[3];
        FVector2d UV[3];
        float W[3];
        bool Valid=true;
        for (int32 J=0; J<3; ++J)
        {
            const auto Z=A.VertexTangentZ(V[J]);
            N[J]=FVector3d(Z.X,Z.Y,Z.Z);
            W[J]=Z.W;
            Pos[J]=FVector3d(P.VertexPosition(V[J]));
            UV[J]=FVector2d(A.GetVertexUV(V[J],0));
            UE_LOG(LogTemp,Display,TEXT("ED530 triangle=%d corner=%d vertex=%u zeroX=%d P=%.9g,%.9g,%.9g UV0=%.9g,%.9g N=%.9g,%.9g,%.9g W=%.9g"),
                K/3,J,V[J],int32(Zero[J]),Pos[J].X,Pos[J].Y,Pos[J].Z,UV[J].X,UV[J].Y,N[J].X,N[J].Y,N[J].Z,double(W[J]));
            Valid &= !Pos[J].ContainsNaN() && !UV[J].ContainsNaN() && !N[J].ContainsNaN()
                && FMath::Abs(N[J].Size()-1.)<=NormalSlack && FMath::Abs(W[J])==1.f;
        }
        // Keep reporting every incident face, even after the first rejection.
        if (!Valid) { Reject(TEXT("ED530 nonfinite or invalid incident attributes")); continue; }
        const FVector3d B=Pos[1]-Pos[0], C=Pos[2]-Pos[0];
        const FVector2d S=UV[1]-UV[0], T=UV[2]-UV[0];
        const double Det=S.X*T.Y-S.Y*T.X;
        if (!(FMath::Abs(Det)>1.e-6*S.Size()*T.Size()) ||
            !(FVector3d::CrossProduct(B,C).Size()>1.e-6*B.Size()*C.Size()))
        { Reject(TEXT("ED530 singular incident triangle or UV0")); continue; }
        const FVector3d DU=(B*T.Y-C*S.Y)/Det, DV=(C*S.X-B*T.X)/Det;
        for (int32 J=0; J<3; ++J)
        {
            if (!Zero[J]) continue;
            int32 I=0;
            while (I<Found && Axes[I].Vertex!=V[J]) ++I;
            if (I==3) { Reject(TEXT("ED530 more than three used zero X")); continue; }
            if (I==Found) Axes[Found++].Vertex=V[J];
            FAxis& Axis=Axes[I];
            const FVector3d Normal=N[J]/N[J].Size();
            const FVector3d U=DU-Normal*FVector3d::DotProduct(Normal,DU);
            if (!(U.Size()>1.e-6*DU.Size())) { Reject(TEXT("ED530 undefined projected U")); continue; }
            const FVector3d Unit=U/U.Size();
            // UE faces use C x B. MikkSetTSpaceBasic negates the UV sign,
            // so packed W must agree with both -sign(Det) and (N x U).DV.
            const double Sign=FVector3d::DotProduct(FVector3d::CrossProduct(Normal,Unit),DV);
            if (W[J]!=(Det<0.?1.f:-1.f) || !(Sign*W[J]>1.e-6*DV.Size())) { Reject(TEXT("ED530 contradictory or undefined handedness")); continue; }
            if (!Axis.Hits) Axis.First=Unit;
            if (!(FVector3d::DotProduct(Axis.First,Unit)>=0.9990482215818578)) // cos(2.5 deg)
            { Reject(TEXT("ED530 inconsistent incident +U")); continue; }
            Axis.Sum+=Unit;
            ++Axis.Hits;
        }
    }
    if (Found!=3) Reject(TEXT("ED530 expected three indexed zero X vertices"));
    if (!Error.IsEmpty()) return false;
    for (const FAxis& Axis:Axes)
    {
        const FVector3f Unit(Axis.Sum.GetSafeNormal());
        if (!Axis.Hits || Unit.ContainsNaN() || !FMath::IsNearlyEqual(Unit.Size(),1.f,1.e-6f))
        { Out.Reset(); Reject(TEXT("ED530 no valid direction")); return false; }
        Out.Add(Axis.Vertex,Unit);
    }
    return true;
}
}
#endif

namespace S47Equal499
{
inline bool Readable(UStaticMesh* Mesh,FString& Error)
{
    Error.Reset();
    auto Fail = [&Error](const TCHAR* Detail) { Error = Detail; return false; };
    if (!IsInGameThread() || !IsValid(Mesh) || Mesh->IsCompiling() || Mesh->HasPendingInitOrStreaming())
        return Fail(TEXT("ED499 expected a fully loaded static mesh on the game thread"));
    const FStaticMeshRenderData* Data = Mesh->GetRenderData();
    if (!Data || Data->LODResources.Num() != 1)
        return Fail(TEXT("ED499 expected a single fallback LOD"));
    const auto& Lod = Data->LODResources[0];
    const auto& Idx = Lod.IndexBuffer;
    const auto& Pos = Lod.VertexBuffers.PositionVertexBuffer;
    const auto& Attr = Lod.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Color = Lod.VertexBuffers.ColorVertexBuffer;
    const uint32 N = Pos.GetNumVertices();
    const uint32 UVs = Attr.GetNumTexCoords();
    const int32 Count = Idx.GetNumIndices();
    if (N < 3 || N > 1000000 || Count < 3 || Count > 3000000 || Count % 3 ||
        Lod.Sections.Num() < 1 || !UVs || UVs > MAX_STATIC_TEXCOORDS ||
        Attr.GetNumVertices() != N || Color.GetNumVertices() != N ||
        !Idx.GetAllowCPUAccess() || !Pos.GetAllowCPUAccess() || !Attr.GetAllowCPUAccess() || !Color.GetAllowCPUAccess() ||
        !Pos.GetVertexData() || !Attr.GetTangentData() || !Attr.GetTexCoordData() || !Color.GetVertexData() ||
        Idx.GetIndexDataSize() != Count * (Idx.Is32Bit() ? 4 : 2) || Pos.GetStride() != 12 ||
        Color.GetStride() != 4 || Color.GetAllocatedSize() < 4 * N)
        return Fail(TEXT("ED499 invalid or unavailable CPU fallback buffers, including vertex colors"));
    const auto View = Idx.GetArrayView();
    const uint32 TangentBytes = Attr.GetUseHighPrecisionTangentBasis() ? 16u : 8u;
    const uint32 UVBytes = UVs * (Attr.GetUseFullPrecisionUVs() ? 8u : 4u);
    if (View.Num() != Count || Attr.GetTangentSize() != int32(N * TangentBytes) || Attr.GetTexCoordSize() != int32(N * UVBytes))
        return Fail(TEXT("ED499 buffer length mismatch"));
    return true;
}

inline bool Digest(UStaticMesh* Mesh, FString& Hash, FString& Error, TMap<uint32,FVector3f>* Projected=nullptr)
{
    Hash.Reset();
    if (!Readable(Mesh,Error)) return false;
    auto Fail = [&Error](const TCHAR* Detail) { Error = Detail; return false; };
    const FStaticMeshRenderData* Data = Mesh->GetRenderData();
    const auto& Lod = Data->LODResources[0];
    const auto& Idx = Lod.IndexBuffer;
    const auto& Pos = Lod.VertexBuffers.PositionVertexBuffer;
    const auto& Attr = Lod.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Color = Lod.VertexBuffers.ColorVertexBuffer;
    const uint32 N = Pos.GetNumVertices();
    const uint32 UVs = Attr.GetNumTexCoords();
    const int32 Count = Idx.GetNumIndices();
    const auto View = Idx.GetArrayView();
    const uint32 TangentBytes = Attr.GetUseHighPrecisionTangentBasis() ? 16u : 8u;
    const uint32 UVBytes = UVs * (Attr.GetUseFullPrecisionUVs() ? 8u : 4u);

    // The original probe and every actual candidate must still pass the strict digest.
    // Only the separately labelled projected reference may replace the three absent +U axes.
    if (Projected && (Count!=95645*3 || N!=48167 || UVs!=2 ||
        !S47RoadRepair::Plan(Lod,*Projected,Error) || Projected->Num()!=3))
    {
        if (Error.IsEmpty()) Error=TEXT("ED526 unexpected reference");
        return false;
    }
    FBlake3 Stream;
    auto Put = [&Stream](const auto& Value) { Stream.Update(&Value, sizeof(Value)); };
    auto Name = [&](const FString& Text)
    {
        FTCHARToUTF8 Bytes(*Text);
        Put(int32(Bytes.Length()));
        Stream.Update(Bytes.Get(), Bytes.Length());
    };
    auto Vector = [&](const FVector& V) { Put(V.X); Put(V.Y); Put(V.Z); };
    auto Bounds = [&](const FBoxSphereBounds& B)
    {
        if (B.Origin.ContainsNaN() || B.BoxExtent.ContainsNaN() || B.BoxExtent.GetMin() < 0 ||
            !FMath::IsFinite(B.SphereRadius) || B.SphereRadius <= 0)
            return false;
        Vector(B.Origin);
        Vector(B.BoxExtent);
        Put(B.SphereRadius);
        return true;
    };
    Name(TEXT("ED499.road.lod0.v1"));
    if (!Bounds(Data->Bounds) || !Bounds(Mesh->GetBounds()))
        return Fail(TEXT("ED499 invalid render or extended bounds"));
    Put(Count); Put(UVs); Put(TangentBytes); Put(UVBytes); Put(Lod.Sections.Num());
    const auto& Slots = Mesh->GetStaticMaterials();
    Put(Slots.Num());
    for (const auto& Slot : Slots)
    {
        if (!IsValid(Slot.MaterialInterface.Get()) || (Slot.OverlayMaterialInterface && !IsValid(Slot.OverlayMaterialInterface.Get())))
            return Fail(TEXT("ED499 invalid material"));
        Name(Slot.MaterialSlotName.ToString());
        Name(Slot.ImportedMaterialSlotName.ToString());
        Name(Slot.MaterialInterface->GetPathName());
        Name(Slot.OverlayMaterialInterface ? Slot.OverlayMaterialInterface->GetPathName() : FString());
    }

    FBox Used(ForceInit);
    uint32 Next = 0;
    for (const auto& Section : Lod.Sections)
    {
        if (!Slots.IsValidIndex(Section.MaterialIndex) || Section.FirstIndex != Next || !Section.NumTriangles ||
            Section.NumTriangles > (uint32(Count) - Next) / 3 || Section.MinVertexIndex > Section.MaxVertexIndex ||
            Section.MaxVertexIndex >= N)
            return Fail(TEXT("ED499 invalid indices or section layout"));
        Put(Section.MaterialIndex); Put(Section.NumTriangles);
        Put(uint8(Section.bEnableCollision)); Put(uint8(Section.bCastShadow));
        Put(uint8(Section.bVisibleInRayTracing)); Put(uint8(Section.bAffectDistanceFieldLighting));
        Put(uint8(Section.bForceOpaque));
        TArray<FBlake3Hash> Triangles;
        Triangles.Reserve(int32(Section.NumTriangles));
        for (uint32 T = 0; T < Section.NumTriangles; ++T)
        {
            // Hash packed bytes, not unpacked tangent vectors (would drop X.W and may alias SNORM values).
            uint8 Corner[3][12 + 16 + MAX_STATIC_TEXCOORDS * 8 + 4];
            FVector P[3];
            const uint32 Size = 12 + TangentBytes + UVBytes + 4;
            int32 First = 0;
            for (int32 J = 0; J < 3; ++J)
            {
                const uint32 I = View[int32(Next++)];
                if (I < Section.MinVertexIndex || I > Section.MaxVertexIndex)
                    return Fail(TEXT("ED499 vertex outside section"));
                const auto& V = Pos.VertexPosition(I);
                const auto X = Attr.VertexTangentX(I);
                const FVector3f* Replacement=Projected ? Projected->Find(I) : nullptr;
                if (Replacement && !FVector3f(X).IsZero()) return Fail(TEXT("ED526 unexpected nonzero axis"));
                const auto Z = Attr.VertexTangentZ(I);
                if (V.ContainsNaN() || X.ContainsNaN() || Z.ContainsNaN() || FMath::Abs(Z.W) != 1.f ||
                    FVector3f::CrossProduct(Replacement ? *Replacement : FVector3f(X), FVector3f(Z)).IsNearlyZero())
                {
                    Error=FString::Printf(TEXT("ED499 invalid vertex or tangent frame at triangle %u corner %d vertex %u"),T,J,I);
                    return false;
                }
                for (uint32 U = 0; U < UVs; ++U)
                    if (Attr.GetVertexUV(I,U).ContainsNaN())
                        return Fail(TEXT("ED499 nonfinite UV"));
                P[J] = FVector(V);
                Used += P[J];
                uint8* Dest = Corner[J];
                FMemory::Memcpy(Dest, &V, 12);
                FMemory::Memcpy(Dest + 12, static_cast<const uint8*>(Attr.GetTangentData()) + I * TangentBytes, TangentBytes);
                if (Replacement)
                {
                    // Only X.xyz. Preserve the raw X.w byte(s), normal, handedness and all other fields.
                    if (TangentBytes==8)
                    {
                        const FPackedNormal Packed(*Replacement);
                        FMemory::Memcpy(Dest+12,&Packed,3);
                    }
                    else
                    {
                        const FPackedRGBA16N Packed(*Replacement);
                        FMemory::Memcpy(Dest+12,&Packed,6);
                    }
                }
                FMemory::Memcpy(Dest + 12 + TangentBytes, static_cast<const uint8*>(Attr.GetTexCoordData()) + I * UVBytes, UVBytes);
                FMemory::Memcpy(Dest + Size - 4, &Color.VertexColor(I), 4);
                if (J && FMemory::Memcmp(Dest, Corner[First], Size) < 0)
                    First = J;
            }
            if (FVector::CrossProduct(P[1]-P[0], P[2]-P[0]).SizeSquared() == 0.)
                return Fail(TEXT("ED499 degenerate triangle"));
            FBlake3 Face;
            for (int32 J = 0; J < 3; ++J)
                Face.Update(Corner[(First + J) % 3], Size);
            Triangles.Add(Face.Finalize());
        }
        Triangles.Sort();
        for (const FBlake3Hash& Face : Triangles)
            Stream.Update(Face.GetBytes(), sizeof(Face.GetBytes()));
    }
    if (Next != uint32(Count) || !Used.IsValid)
        return Fail(TEXT("ED499 incomplete section coverage"));
    Vector(Used.Min);
    Vector(Used.Max);
    Hash = LexToString(Stream.Finalize());
    return true;
}
}
#endif
// Include at file scope in one editor TU. Call on the game thread after import.
// A true result is a transient candidate only. Compare the two ED499 digests
// before any further use. Keep Copy strongly referenced while inspecting it.

#if WITH_EDITOR && WITH_EDITORONLY_DATA
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

namespace S47Lod498
{
inline FMeshSectionInfo Section498(const FStaticMeshSection& S)
{
    FMeshSectionInfo I(S.MaterialIndex);
    I.bEnableCollision = S.bEnableCollision;
    I.bCastShadow = S.bCastShadow;
    I.bVisibleInRayTracing = S.bVisibleInRayTracing;
    I.bAffectDistanceFieldLighting = S.bAffectDistanceFieldLighting;
    I.bForceOpaque = S.bForceOpaque;
    return I;
}

// The standard LOD builder normalizes T and N even at unit scale. A decoded
// SNORM vector normalized naively can jump by one code. Pick a unit direction
// inside the *same* three quantization cells. Preserve actual zero vectors.
// The independent final comparison is still required (UE may repair bad NTBs).
inline FVector3f Unit498(FVector3f V, float Scale)
{
    if (V.IsZero()) return V;
    const auto Matches = [V,Scale](FVector3f W)
    {
        for (int J=0; J<3; ++J)
            if (FMath::RoundToInt(W[J]*Scale)!=FMath::RoundToInt(V[J]*Scale)) return false;
        return true;
    };
    const FVector3f Unit = V.GetSafeNormal();
    if (Matches(Unit)) return Unit;
    float Lo=-0.5f, Hi=0.5f;
    for (int I=0; I<20; ++I)
    {
        const float Offset=(Lo+Hi)*0.5f;
        FVector3f W=V;
        for (int J=0; J<3; ++J)
            W[J]=FMath::Sign(V[J])*(FMath::RoundToInt(FMath::Abs(V[J])*Scale)+Offset)/Scale;
        if (W.SizeSquared()<1.f) Lo=Offset; else Hi=Offset;
        if (Matches(W.GetSafeNormal())) return W.GetSafeNormal();
    }
    return V; // no substitute if this basis is not representable
}

inline bool Make(UStaticMesh* Source, UStaticMesh*& Copy, FString& Error, const TMap<uint32,FVector3f>& Projected)
{
    Copy=nullptr;
    Error.Reset();
    auto Fail=[&Error](const TCHAR* Message) { Error=Message; return false; };
    if (!IsInGameThread() || !IsValid(Source) || Source->IsTemplate())
        return Fail(TEXT("ED498 requires a live editor mesh on the game thread"));
    const TStrongObjectPtr<UStaticMesh> Input(Source);
    TArray<UStaticMesh*> Pending{Source};
    FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
    UStaticMesh* const Collision=Source->ComplexCollisionMesh.Get();
    UBodySetup* const Body=Source->GetBodySetup();
    if (Source->IsCompiling() || !IsValid(Collision) || Collision==Source || !IsValid(Body) ||
        Body->GetOuter()!=Source || Body->CollisionTraceFlag!=CTF_UseComplexAsSimple ||
        Source->GetNumSourceModels()!=1 || !Source->IsMeshDescriptionValid(0) ||
        Source->IsHiResMeshDescriptionValid() || !Source->GetLODGroup().IsNone() ||
        !Source->GetNaniteSettings().bEnabled || !Source->HasValidNaniteData() ||
        Source->IsReductionActive(0) || Source->GetStaticMaterials().Num()!=1)
        return Fail(TEXT("ED498 requires one unreduced source, Nanite, one material and separate complex collision"));
    const FMeshBuildSettings Settings=Source->GetSourceModel(0).BuildSettings;
    // UE 5.8 MeshBuilder reads LOD0 settings even when building from HiRes.
    // The old 4% implicit-tangent Nanite input does not consume recomputed T.
    if (Settings.BuildScale3D!=FVector::OneVector || Settings.bRecomputeNormals ||
        Settings.bGenerateLightmapUVs || Settings.bRemoveDegenerates || !Settings.bUseFullPrecisionUVs ||
        Source->GetNaniteSettings().bExplicitTangents || Source->GetNaniteSettings().FallbackPercentTriangles>=1.f)
        return Fail(TEXT("ED498 unsupported build flags, scale or explicit Nanite tangents"));
    const auto* Data=Source->GetRenderData();
    if (!Data || Data->LODResources.Num()!=1) return Fail(TEXT("ED498 absent LOD0"));
    const auto& L=Data->LODResources[0];
    const auto& P=L.VertexBuffers.PositionVertexBuffer;
    const auto& V=L.VertexBuffers.StaticMeshVertexBuffer;
    const auto& C=L.VertexBuffers.ColorVertexBuffer;
    const uint32 Count=P.GetNumVertices();
    if (L.Sections.Num()!=1 || L.Sections[0].MaterialIndex!=0 || !Source->GetMaterial(0) ||
        !Count || Count>MAX_int32 || C.GetNumVertices()!=Count || V.GetNumVertices()!=Count ||
        V.GetNumTexCoords()!=2 || !V.GetUseFullPrecisionUVs() ||
        V.GetUseHighPrecisionTangentBasis()!=bool(Settings.bUseHighPrecisionTangentBasis) ||
        !P.GetAllowCPUAccess() || !V.GetAllowCPUAccess() || !C.GetAllowCPUAccess() || !L.IndexBuffer.GetAllowCPUAccess())
        return Fail(TEXT("ED498 requires one section, CPU-readable RGBA, positions, basis, two full UVs and indices"));
    const FStaticMeshSection& S=L.Sections[0];
    if (S.FirstIndex!=0 || !S.NumTriangles || S.NumTriangles>MAX_int32/12 ||
        L.IndexBuffer.GetIndexDataSize()!=int32(3*S.NumTriangles*(L.IndexBuffer.Is32Bit()?4:2)))
        return Fail(TEXT("ED498 incomplete LOD0 indices"));
    const FIndexArrayView Indices=L.IndexBuffer.GetArrayView();
    if (Indices.Num()!=int32(3*S.NumTriangles)) return Fail(TEXT("ED498 index count"));
    const FMeshSectionInfo Section=Section498(S);
    const FName Slot=Source->GetStaticMaterials()[0].ImportedMaterialSlotName;

    FMeshDescription Low;
    FStaticMeshAttributes A(Low);
    A.Register();
    Low.SetNumUVChannels(2);
    Low.VertexInstanceAttributes().SetAttributeChannelCount(MeshAttribute::VertexInstance::TextureCoordinate,2);
    Low.ReserveNewVertices(Count);
    Low.ReserveNewVertexInstances(Count);
    Low.ReserveNewTriangles(S.NumTriangles);
    auto Positions=A.GetVertexPositions();
    auto Normals=A.GetVertexInstanceNormals();
    auto Tangents=A.GetVertexInstanceTangents();
    auto Signs=A.GetVertexInstanceBinormalSigns();
    auto Colors=A.GetVertexInstanceColors();
    auto UVs=A.GetVertexInstanceUVs();
    const float Scale=V.GetUseHighPrecisionTangentBasis()?32767.f:127.f;
    int32 ZeroT=0;
    for (uint32 I=0; I<Count; ++I)
    {
        const FVertexID Vertex{int32(I)};
        const FVertexInstanceID Instance{int32(I)};
        const FVector4f X=V.VertexTangentX(I), Z=V.VertexTangentZ(I);
        if (P.VertexPosition(I).ContainsNaN() || X.ContainsNaN() || Z.ContainsNaN() ||
            V.GetVertexUV(I,0).ContainsNaN() || V.GetVertexUV(I,1).ContainsNaN() || FMath::Abs(Z.W)!=1.f)
            return Fail(TEXT("ED498 malformed vertex"));
        Low.CreateVertexWithID(Vertex);
        Low.CreateVertexInstanceWithID(Instance,Vertex);
        Positions.Set(Vertex,P.VertexPosition(I));
        Normals.Set(Instance,Unit498(FVector3f(Z),Scale));
        const FVector3f* NewAxis=Projected.Find(I);
        Tangents.Set(Instance,NewAxis ? *NewAxis : Unit498(FVector3f(X),Scale));
        Signs.Set(Instance,Z.W);
        Colors.Set(Instance,FVector4f(FLinearColor(C.VertexColor(I))));
        for (int Channel=0; Channel<2; ++Channel) UVs.Set(Instance,Channel,V.GetVertexUV(I,Channel));
        if (FVector3f(X).IsZero()) ++ZeroT;
    }
    const FPolygonGroupID Group=Low.CreatePolygonGroup();
    A.GetPolygonGroupMaterialSlotNames().Set(Group,Slot);
    for (int32 I=0; I<Indices.Num(); I+=3)
    {
        const uint32 A0=Indices[I], A1=Indices[I+1], A2=Indices[I+2];
        if (A0>=Count || A1>=Count || A2>=Count || A0==A1 || A1==A2 || A2==A0)
            return Fail(TEXT("ED498 invalid triangle index"));
        const FVertexInstanceID Tri[]={FVertexInstanceID(A0),FVertexInstanceID(A1),FVertexInstanceID(A2)};
        Low.CreateTriangle(Group,MakeConstArrayView(Tri,3));
    }
    UE_LOG(LogTemp,Display,TEXT("ED498 captured vertices=%u triangles=%u zeroT=%d sourceRecomputeT=%d"),
           Count,S.NumTriangles,ZeroT,int32(Settings.bRecomputeTangents));

    FMeshDescription High;
    if (!Source->CloneMeshDescription(0,High) || High.PolygonGroups().Num()!=1 ||
        High.Triangles().Num()<=int32(S.NumTriangles) ||
        !High.IsPolygonGroupValid(FPolygonGroupID(0)) ||
        FStaticMeshAttributes(High).GetPolygonGroupMaterialSlotNames()[FPolygonGroupID(0)]!=Slot)
        return Fail(TEXT("ED498 incompatible original description or imported material slot"));
    const int32 FullTriangles=High.Triangles().Num(), FullVertices=High.Vertices().Num();
    TStrongObjectPtr<UStaticMesh> Result(NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient));
    UStaticMesh* M=Result.Get();
    M->SetStaticMaterials(Source->GetStaticMaterials());
    M->SetNaniteSettings(Source->GetNaniteSettings());
    M->SetRayTracingProxySettings(Source->GetRayTracingProxySettings());
    M->bSupportRayTracing=Source->bSupportRayTracing;
    M->SetLightMapCoordinateIndex(Source->GetLightMapCoordinateIndex());
    M->SetPositiveBoundsExtension(Source->GetPositiveBoundsExtension());
    M->SetNegativeBoundsExtension(Source->GetNegativeBoundsExtension());
    M->SetLegacyTangentScaling(Source->GetLegacyTangentScaling());
    M->ComplexCollisionMesh=Collision;
    M->CreateBodySetup();
    M->GetBodySetup()->CopyBodyPropertiesFrom(Body);
    M->SetNumSourceModels(1);
    M->GetHiResSourceModel().BuildSettings=Settings;
    M->GetSourceModel(0).BuildSettings=Settings;
    M->GetSourceModel(0).BuildSettings.bRecomputeTangents=false;
    M->GetSectionInfoMap().Set(0,0,Section);
    M->GetOriginalSectionInfoMap().Set(0,0,Section);
    UStaticMesh::FCommitMeshDescriptionParams Params;
    Params.bMarkPackageDirty=false;
    if (!M->CreateHiResMeshDescription(MoveTemp(High)) || !M->CreateMeshDescription(0,MoveTemp(Low)))
        return Fail(TEXT("ED498 candidate descriptions unavailable"));
    M->CommitHiResMeshDescription(Params);
    M->CommitMeshDescription(0,Params);
    if (!M->IsHiResMeshDescriptionValid() || M->IsReductionActive(0))
        return Fail(TEXT("ED498 invalid HiRes or active secondary reduction"));
    TArray<FText> Problems;
    M->Build(true,&Problems);
    if (!Problems.IsEmpty()) { Error=Problems[0].ToString(); return false; }
    if (M->IsCompiling() || !M->HasValidNaniteData() || !M->GetRenderData() ||
        M->GetRenderData()->LODResources.Num()!=1 || M->IsReductionActive(0))
        return Fail(TEXT("ED498 incomplete candidate"));
    const FMeshDescription* Detail=M->GetHiResMeshDescription();
    const FMeshDescription* Base=M->GetMeshDescription(0);
    const auto& Out=M->GetRenderData()->LODResources[0];
    if (!Detail || Detail->Vertices().Num()!=FullVertices || Detail->Triangles().Num()!=FullTriangles ||
        !Base || Base->Triangles().Num()!=int32(S.NumTriangles) || Out.Sections.Num()!=1 ||
        Out.Sections[0].NumTriangles!=S.NumTriangles || Out.Sections[0].MaterialIndex!=Section.MaterialIndex ||
        Out.Sections[0].bCastShadow!=Section.bCastShadow || Out.Sections[0].bEnableCollision!=Section.bEnableCollision ||
        Out.Sections[0].bVisibleInRayTracing!=Section.bVisibleInRayTracing || Out.Sections[0].bForceOpaque!=Section.bForceOpaque ||
        Out.Sections[0].bAffectDistanceFieldLighting!=Section.bAffectDistanceFieldLighting ||
        M->GetStaticMaterials().Num()!=1 || M->GetMaterial(0)!=Source->GetMaterial(0) ||
        M->GetStaticMaterials()[0].ImportedMaterialSlotName!=Slot ||
        M->GetStaticMaterials()[0].MaterialSlotName!=Source->GetStaticMaterials()[0].MaterialSlotName)
        return Fail(TEXT("ED498 count, section or material changed"));
    if (M->ComplexCollisionMesh.Get()!=Collision || !M->GetBodySetup() || M->GetBodySetup()==Body ||
        M->GetBodySetup()->GetOuter()!=M || M->GetBodySetup()->CollisionTraceFlag!=Body->CollisionTraceFlag)
        return Fail(TEXT("ED498 collision ownership changed"));
    const auto Before=Source->GetBounds(), After=M->GetBounds();
    auto Report=[](const TCHAR* Which, const FBoxSphereBounds& B)
    {
        UE_LOG(LogTemp,Display,TEXT("ED526 %s center=%.17g,%.17g,%.17g extent=%.17g,%.17g,%.17g radius=%.17g"),
            Which,B.Origin.X,B.Origin.Y,B.Origin.Z,B.BoxExtent.X,B.BoxExtent.Y,B.BoxExtent.Z,double(B.SphereRadius));
    };
    Report(TEXT("source"),Before);
    Report(TEXT("source render"),Source->GetRenderData()->Bounds);
    Report(TEXT("copy"),After);
    Report(TEXT("copy render"),M->GetRenderData()->Bounds);
    if (Before.Origin!=After.Origin || Before.BoxExtent!=After.BoxExtent || Before.SphereRadius!=After.SphereRadius)
        return Fail(TEXT("ED498 bounds changed"));
    Copy=M;
    return true;
}
}
#endif
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Async/Fundamental/Scheduler.h"
#include "Async/TaskGraphInterfaces.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Fork.h"

namespace S47RoadFallbackProbe
{
static void Describe(UStaticMesh* Mesh, const TCHAR* Stage)
{
    const auto* R=Mesh->GetRenderData();
    if(!R || R->LODResources.Num()!=1) return;
    const auto& L=R->LODResources[0];
    const auto& V=L.VertexBuffers.StaticMeshVertexBuffer;
    const uint32 N=V.GetNumVertices();
    if(!V.GetAllowCPUAccess() || !V.GetTangentData() || !N || N>1000000 ||
       V.GetTangentSize()!=int32(N*(V.GetUseHighPrecisionTangentBasis()?16:8))) return;
    if(!L.IndexBuffer.GetAllowCPUAccess() || L.IndexBuffer.GetNumIndices()<3 ||
        L.IndexBuffer.GetNumIndices()>3000000 || L.IndexBuffer.GetIndexDataSize()!=
        L.IndexBuffer.GetNumIndices()*(L.IndexBuffer.Is32Bit()?4:2)) return;
    TBitArray<> Used(false,int32(N));
    const FIndexArrayView Indices=L.IndexBuffer.GetArrayView();
    for(int32 J=0; J<Indices.Num(); ++J)
    {
        if(Indices[J]>=N) return;
        Used[int32(Indices[J])]=true;
    }
    int32 Zero=0, Parallel=0, UsedZero=0, UsedParallel=0;
    for(uint32 I=0; I<N; ++I)
    {
        const FVector3f X(V.VertexTangentX(I)), Z(V.VertexTangentZ(I));
        if(X.IsNearlyZero()) { ++Zero; if(Used[int32(I)]) ++UsedZero; }
        if(FVector3f::CrossProduct(X,Z).IsNearlyZero()) { ++Parallel; if(Used[int32(I)]) ++UsedParallel; }
    }
    UE_LOG(LogTemp,Display,TEXT("S47 RoadFallback %s nanite=%d vertices=%u uv=%u tri=%d zeroT=%d invalidBasis=%d usedZeroT=%d usedInvalidBasis=%d"),
        Stage,Mesh->GetNumNaniteTriangles(),N,V.GetNumTexCoords(),L.IndexBuffer.GetNumIndices()/3,Zero,Parallel,UsedZero,UsedParallel);
}

// Observation only. The raw hash intentionally preserves ordering, invalid
// tangents and unreferenced vertices. It is never an ED499 acceptance digest.
static bool RawWitness(UStaticMesh* Road,FString& Error)
{
    if (!S47Equal499::Readable(Road,Error)) return false;
    const auto& L = Road->GetRenderData()->LODResources[0];
    const auto& Attr = L.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Pos = L.VertexBuffers.PositionVertexBuffer;
    const uint32 N = Pos.GetNumVertices();
    const auto Idx = L.IndexBuffer.GetArrayView();
    FBlake3 Stream;
    auto Put = [&Stream](const auto& X) { Stream.Update(&X,sizeof(X)); };
    Put(N);
    Put(Idx.Num());
    Put(uint8(L.IndexBuffer.Is32Bit()));
    Put(Attr.GetNumTexCoords());
    Put(Attr.GetTangentSize());
    Put(Attr.GetTexCoordSize());
    Put(L.Sections.Num());
    for (const auto& Section : L.Sections)
    {
        Put(Section.MaterialIndex);
        Put(Section.FirstIndex);
        Put(Section.NumTriangles);
        Put(Section.MinVertexIndex);
        Put(Section.MaxVertexIndex);
    }
    TBitArray<> Seen(false,int32(N));
    int32 UsedZero = 0;
    for (int32 J = 0; J < Idx.Num(); ++J)
    {
        const uint32 I = Idx[J];
        if (I >= N) { Error=TEXT("road index out of bounds"); return false; }
        Put(I);
        if (!Seen[int32(I)] && FVector3f(Attr.VertexTangentX(I)).IsNearlyZero()) ++UsedZero;
        Seen[int32(I)]=true;
    }
    Stream.Update(Pos.GetVertexData(),N*12u);
    Stream.Update(Attr.GetTangentData(),Attr.GetTangentSize());
    Stream.Update(Attr.GetTexCoordData(),Attr.GetTexCoordSize());
    Stream.Update(L.VertexBuffers.ColorVertexBuffer.GetVertexData(),N*4u);
    const FString Raw = LexToString(Stream.Finalize());
    UE_LOG(LogTemp,Display,TEXT("ED557 packed=%s tri=%d vertices=%u"), *Raw, Idx.Num()/3, N);
    // Serial editor probe only. Preserve ED499 rejection and every packed buffer.
    if (UsedZero==4 && Attr.GetNumTexCoords()==2 && Idx.Num()%3==0)
    {
        int32 Faces=0, RefCount=0;
        for (int32 K=0; K<Idx.Num(); K+=3)
        {
            int32 Zeros=0;
            for (int32 J=0; J<3; ++J)
                if (FVector3f(Attr.VertexTangentX(Idx[K+J])).IsNearlyZero()) ++Zeros;
            if (!Zeros) continue;
            RefCount+=Zeros;
            if (++Faces>256) continue; // Count overflow, never claim a complete trace.
            for (int32 J=0; J<3; ++J)
            {
                const uint32 I=Idx[K+J];
                const FVector3d Point(Pos.VertexPosition(I));
                const FVector2d U(Attr.GetVertexUV(I,0)), V(Attr.GetVertexUV(I,1));
                const FVector3f Axis(Attr.VertexTangentX(I));
                const auto Z=Attr.VertexTangentZ(I);
                UE_LOG(LogTemp,Display,TEXT("ED902 face=%d corner=%d id=%u zero=%d P=%.17g,%.17g,%.17g UV0=%.17g,%.17g UV1=%.17g,%.17g X=%.17g,%.17g,%.17g N=%.17g,%.17g,%.17g W=%.17g"),
                    K/3,J,I,int32(Axis.IsNearlyZero()),Point.X,Point.Y,Point.Z,U.X,U.Y,V.X,V.Y,
                    double(Axis.X),double(Axis.Y),double(Axis.Z),double(Z.X),double(Z.Y),double(Z.Z),double(Z.W));
            }
        }
        UE_LOG(LogTemp,Display,TEXT("ED902 faces=%d refs=%d complete=%d"),Faces,RefCount,int32(Faces<=256));
    }
    if (UsedZero==3)
    {
        TMap<uint32,FVector3f> Directions;
        FString Why;
        const bool Defined = S47RoadRepair::Plan(L,Directions,Why);
        UE_LOG(LogTemp,Display,TEXT("ED557 direction=%d count=%d reason=%s"),
            int32(Defined),Directions.Num(),Defined ? TEXT("consistent") : *Why);
    }
    return true;
}


// Include inside S47RoadFallbackProbe after Describe and RawWitness, editor only.
// External headers: Async/Fundamental/Scheduler.h, Async/TaskGraphInterfaces.h,
// HAL/PlatformProcess.h, Misc/Fork.h. No builds, loads or projected reference.
#if PLATFORM_LINUX && WITH_EDITOR
static bool SerialEnvironment(bool bRoad, FString& Error)
{
    const TCHAR* Line = FCommandLine::Get();
    FString Mode;
    Error = TEXT("expected serial Linux editor Python commandlet");
    if (!IsInGameThread() || !GIsEditor || !IsRunningCommandlet() ||
        !FParse::Value(Line, TEXT("run="), Mode) || Mode != TEXT("pythonscript") ||
        !FParse::Param(Line, TEXT("S47SerialRoadProbe")) || !FParse::Param(Line, TEXT("nothreading")) ||
        !FParse::Param(Line, TEXT("NullRHI")) || !FParse::Param(Line, TEXT("unattended")) ||
        FParse::Param(Line, TEXT("useperfthreads")) || FParse::Param(Line, TEXT("game")) ||
        !FTaskGraphInterface::IsRunning())
        return false;

    const bool bThreads = FPlatformProcess::SupportsMultithreading();
    const bool bFork = FForkProcessHelper::IsForkedMultithreadInstance();
    const uint32 Workers = LowLevelTasks::FScheduler::Get().GetNumWorkers();
    const int32 GraphWorkers = FTaskGraphInterface::Get().GetNumWorkerThreads();
    // IsMultithread() isn't exported by Linux Core. UE 5.8 TaskGraph.cpp
    // returns bThreads || (bFork && GAllowTaskGraphForkMultithreading).
    // Reject every multithreaded fork, irrespective of that private switch.
    if (bThreads || bFork || Workers != 0 || GraphWorkers != 0)
    {
        Error = FString::Printf(TEXT("threading=%d workers=%u graph=%d fork=%d"),
            int32(bThreads), Workers, GraphWorkers, int32(bFork));
        return false;
    }
    const bool bVisual = FindPackage(nullptr, TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road")) != nullptr;
    const bool bCollision = FindPackage(nullptr, TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col")) != nullptr;
    if (bVisual != bRoad || bCollision != bRoad)
    {
        Error = FString::Printf(TEXT("unexpected package residency road=%d collision=%d expected=%d"),
            int32(bVisual), int32(bCollision), int32(bRoad));
        return false;
    }
    UE_LOG(LogTemp, Display, TEXT("ED555 %s threading=%d workers=%u graph=%d fork=%d loaded=%d"),
        bRoad ? TEXT("road") : TEXT("preflight"), int32(bThreads), Workers, GraphWorkers, int32(bFork), int32(bRoad));
    Error.Reset();
    return true;
}

static bool InspectSerial(FString& Error)
{
    UStaticMesh* Road = FindObject<UStaticMesh>(nullptr,
        TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road.SM_FF_Ground_Road"));
    UStaticMesh* Col = FindObject<UStaticMesh>(nullptr,
        TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col.SM_FF_Ground_Road_Col"));
    auto Ready = [Road, Col]()
    {
        return IsValid(Road) && IsValid(Col) && Road != Col &&
            !Road->IsCompiling() && !Col->IsCompiling() &&
            !Road->HasPendingInitOrStreaming() && !Col->HasPendingInitOrStreaming() &&
            !Road->GetPackage()->IsDirty() && !Col->GetPackage()->IsDirty() &&
            Road->ComplexCollisionMesh.Get() == Col &&
            Road->GetNumNaniteTriangles() > 0 && Road->GetNumNaniteVertices() > 0;
    };
    Error = TEXT("missing, pending, dirty or misbound road pair");
    if (!Ready()) return false;
    Describe(Road, TEXT("serial"));
    Error.Reset();
    if (!RawWitness(Road, Error)) return false;
    FString Hash, Reason;
    const bool bValid = S47Equal499::Digest(Road, Hash, Reason);
    if (!Ready() || (bValid ? Hash.Len() != 64 || !Reason.IsEmpty() : Reason.IsEmpty()))
    {
        Error = TEXT("pair changed or incomplete strict witness");
        return false;
    }
    // The wrapper must treat valid=0 as a rejected mesh, never as equivalence.
    UE_LOG(LogTemp, Display, TEXT("ED555 ED499 valid=%d digest=%s reason=%s"),
        int32(bValid), bValid ? *Hash : TEXT("-"), bValid ? TEXT("-") : *Reason);
    return true; // measurement complete only
}

static void RunSerialProbe(bool bRoad)
{
    if (!IsInGameThread())
    {
        UE_LOG(LogTemp, Error, TEXT("ED555 rejected: game thread required"));
        return;
    }
    enum class ESerialStage : uint8 { Fresh, Ready, Closed };
    static ESerialStage Stage = ESerialStage::Fresh;
    const bool bExpected = Stage == (bRoad ? ESerialStage::Ready : ESerialStage::Fresh);
    Stage = ESerialStage::Closed;
    FString Error = TEXT("duplicate or out-of-order request");
    if (!bExpected || !SerialEnvironment(bRoad, Error) || (bRoad && !InspectSerial(Error)))
    {
        UE_LOG(LogTemp, Error, TEXT("ED555 rejected: %s"), *Error);
        return;
    }
    if (!bRoad) Stage = ESerialStage::Ready;
}
static FAutoConsoleCommand SerialPreflight(TEXT("s47.qa.SerialPreflight"),
    TEXT("Inspect the serial scheduler before loading the road."),
    FConsoleCommandDelegate::CreateLambda([] { RunSerialProbe(false); }));
static FAutoConsoleCommand SerialRoad(TEXT("s47.qa.SerialRoad"),
    TEXT("Read the already loaded road under the serial scheduler."),
    FConsoleCommandDelegate::CreateLambda([] { RunSerialProbe(true); }));
#endif

static bool Check(FString& Error, bool bProject=false)
{
    Error=TEXT("expected isolated Python commandlet");
    const TCHAR* Line=FCommandLine::Get();
    FString Run;
    if(!IsInGameThread() || !IsRunningCommandlet() || !FParse::Value(Line,TEXT("run="),Run)
        || Run!=TEXT("pythonscript") || !FParse::Param(Line,TEXT("S47RoadFallbackProbe"))
        || !FParse::Param(Line,TEXT("NullRHI")) || !FParse::Param(Line,TEXT("unattended")))
        return false;

    // No path parameter, load or save. The isolated Python runner has already
    // loaded and checked the two packages and will also verify them after us.
    Error=TEXT("road and collision pair not loaded");
    TStrongObjectPtr<UStaticMesh> Road(FindObject<UStaticMesh>(nullptr,
        TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road.SM_FF_Ground_Road")));
    TStrongObjectPtr<UStaticMesh> Col(FindObject<UStaticMesh>(nullptr,
        TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col.SM_FF_Ground_Road_Col")));
    if(!IsValid(Road.Get()) || !IsValid(Col.Get()) || Road==Col) return false;
    TArray<UStaticMesh*> Pair{Road.Get(),Col.Get()};
    FStaticMeshCompilingManager::Get().FinishCompilation(Pair);
    auto Clean=[&]()
    {
        return !Road->GetPackage()->IsDirty() && !Col->GetPackage()->IsDirty()
            && Road->ComplexCollisionMesh.Get()==Col.Get() && !Road->IsCompiling() && !Col->IsCompiling();
    };
    Error=TEXT("dirty or misbound input pair");
    if(!Clean()) return false;
    Describe(Road.Get(),TEXT("before"));
    const int32 Tris=Road->GetNumNaniteTriangles(), Verts=Road->GetNumNaniteVertices();
    Error=TEXT("no full Nanite input");
    if(Tris<=0 || Verts<=0) return false;
    FString Before, After, Confirm;
    TMap<uint32,FVector3f> Projected, Confirmed;
    if (bProject)
    {
        Error=TEXT("ED526 incorrect reduction");
        const auto& Settings=Road->GetNaniteSettings();
        if (Settings.FallbackTarget!=ENaniteFallbackTarget::PercentTriangles ||
            Settings.FallbackPercentTriangles!=.04f || Settings.FallbackRelativeError!=0.f) return false;
        FString Raw, Rejection;
        if (S47Equal499::Digest(Road.Get(),Raw,Rejection) ||
            !Rejection.StartsWith(TEXT("ED499 invalid vertex or tangent frame")))
        { Error=TEXT("ED526 original did not reproduce ED514"); return false; }
        UE_LOG(LogTemp,Display,TEXT("ED526 original rejected: %s"),*Rejection);
    }
    if(!S47Equal499::Digest(Road.Get(),Before,Error,bProject ? &Projected : nullptr)) return false;
    UStaticMesh* Result=nullptr;
    if(!S47Lod498::Make(Road.Get(),Result,Error,Projected)) return false;
    TStrongObjectPtr<UStaticMesh> Test(Result);
    Error=TEXT("invalid transient mesh or source mutation");
    if(!IsValid(Result) || Result==Road.Get() || Result==Col.Get() || !Result->HasAnyFlags(RF_Transient)
        || Result->GetOuter()!=GetTransientPackage() || !Clean()) return false;
    Describe(Result,TEXT("copy"));
    if(Result->GetNumNaniteTriangles()!=Tris || Result->GetNumNaniteVertices()!=Verts)
    {
        Error=FString::Printf(TEXT("Nanite inputs changed from %d/%d to %d/%d"),Tris,Verts,
            Result->GetNumNaniteTriangles(),Result->GetNumNaniteVertices());
        return false;
    }
    if(!S47Equal499::Digest(Result,After,Error) || !S47Equal499::Digest(Road.Get(),Confirm,Error,bProject ? &Confirmed : nullptr)) return false;
    if(!Clean() || After!=Before || Confirm!=Before || Before.Len()!=64)
    {
        Error=FString::Printf(TEXT("clean=%d before=%s copy=%s after=%s"),int32(Clean()),*Before,*After,*Confirm);
        return false;
    }
    if (bProject)
    {
        if (Projected.Num()!=3 || Confirmed.Num()!=3) { Error=TEXT("ED526 invalid plan"); return false; }
        UE_LOG(LogTemp,Display,TEXT("S47 RoadRepair projected=3 digest=%s"),*Before);
    }
    else UE_LOG(LogTemp,Display,TEXT("S47 RoadFallback memory equivalent digest=%s"),*Before);
    return true;
}
static FAutoConsoleCommand ProbeRepair(TEXT("s47.qa.ProbeRoadRepair"),
    TEXT("Isolated memory-only test against a projected reference for three absent tangent axes."),
    FConsoleCommandDelegate::CreateLambda([]{
        FString Error;
        if(!Check(Error,true)) UE_LOG(LogTemp,Error,TEXT("S47 RoadRepair rejected: %s"),*Error);
    }));
static FAutoConsoleCommand Probe(TEXT("s47.qa.ProbeRoadFallback"),
    TEXT("Editor-only, in-memory comparison of a loaded road and its explicit fallback."),
    FConsoleCommandDelegate::CreateLambda([]{
        FString Error;
        if(!Check(Error)) UE_LOG(LogTemp,Error,TEXT("S47 RoadFallback probe rejected: %s"),*Error);
    }));
}
#endif
