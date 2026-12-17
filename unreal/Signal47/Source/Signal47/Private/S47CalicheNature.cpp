// Unreal-only authored desert dressing. Original road/walker/story surfaces remain authoritative.
#include "S47Web.h"
#include "S47CountyMap.h"
#include "S47RoadTerrain.h"
#include "S47SaroSurfaces.h"
#include "S47Three.h"
#include "S47GrassWind.h"
#include "CollisionQueryParams.h"
#include "Components/DecalComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/HitResult.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CalicheNature, Log, All);

namespace
{
double OldRoadDistance(double X, double Z)
{
	double Best = TNumericLimits<double>::Max();
	const TArray<S47RoadTerrain::FStubPt>& Points = S47RoadTerrain::OldStub();
	for (int32 I = 0; I + 1 < Points.Num(); ++I)
	{
		const double Dx = Points[I+1].X - Points[I].X, Dz = Points[I+1].Z - Points[I].Z;
		const double T = FMath::Clamp(((X-Points[I].X)*Dx+(Z-Points[I].Z)*Dz)/(Dx*Dx+Dz*Dz), 0.0, 1.0);
		Best = FMath::Min(Best, FMath::Sqrt(FMath::Square(X-Points[I].X-T*Dx)+FMath::Square(Z-Points[I].Z-T*Dz)));
	}
	return Best;
}
}

void AS47Web::BuildCalicheNature()
{
	const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47CalicheNatureOff")) ||
		FParse::Param(FCommandLine::Get(), TEXT("S47LegacyCalicheStreet")) ||
		FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"));
	// Terrain overlays never become photo occluders, ground traces or walker colliders.
	for (int32 I = 0; I < Nodes.Num(); ++I)
		if (Nodes[I].Name.StartsWith(TEXT("prop:streetGroundNature")))
		{
			if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(Nodes[I].Comp.Get()))
			{
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				// The original terrain supplies land shadows. These 16mm surface
				// finishes receive light/shadows without casting duplicate seams.
				C->SetCastShadow(false);
			}
			if (bOff) SetVisible(I, false);
		}
	if (bOff) return;
	FString Text;
	TSharedPtr<FJsonObject> Document;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("CalicheStreet/Nature/nature-placement.json"))) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Document) || !Document.IsValid())
		return; // A missing optional kit preserves the installed street and original ground.
	const int32 Parent = Handle(TEXT("world.town.group"));
	const TArray<TSharedPtr<FJsonValue>>* Families = nullptr;
	if (!Nodes.IsValidIndex(Parent) || !Document->TryGetArrayField(TEXT("families"), Families) || Families->Num() != 12)
	{
		UE_LOG(LogS47CalicheNature, Error, TEXT("S47: nature rejected: missing parent or twelve prototype families"));
		return;
	}
	struct FFamily
	{
		FString Id;
		UStaticMesh* Mesh = nullptr;
		TArray<FTransform> Instances;
		int32 Cull = 0;
		bool bShadow = true;
	};
	TArray<FFamily> Ready;
	TSet<FString> Ids;
	int32 Total = 0;
	bool bValid = true;
	const TArray<TSharedPtr<FJsonValue>>* Exclusions = nullptr;
	bValid &= Document->TryGetArrayField(TEXT("exclusions"), Exclusions);
	const TArray<TSharedPtr<FJsonValue>>* HeightProbes = nullptr;
	bValid &= Document->TryGetArrayField(TEXT("height_probes"), HeightProbes);
	if (HeightProbes) for (const TSharedPtr<FJsonValue>& Probe : *HeightProbes)
	{
		const TArray<TSharedPtr<FJsonValue>>& V = Probe->AsArray();
		if (V.Num() != 3) { bValid = false; break; }
		bValid &= FMath::Abs(S47RoadTerrain::SurfaceY(V[0]->AsNumber(), V[1]->AsNumber()) - V[2]->AsNumber()) < .0002;
	}
	for (const TSharedPtr<FJsonValue>& Value : *Families)
	{
		const TSharedPtr<FJsonObject> Row = Value->AsObject();
		FFamily Family;
		FString Path;
		const TArray<TSharedPtr<FJsonValue>>* Placements = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Lods = nullptr;
		if (!Row.IsValid() || !Row->TryGetStringField(TEXT("id"), Family.Id) || Ids.Contains(Family.Id) ||
			!Row->TryGetStringField(TEXT("mesh"), Path) || !Path.StartsWith(TEXT("/Game/CalicheStreet/NatureVegetation/")) ||
			!Row->TryGetArrayField(TEXT("instances"), Placements) || !Row->TryGetArrayField(TEXT("lod_triangles"), Lods))
		{ bValid = false; break; }
		Ids.Add(Family.Id);
		Family.Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
		double Cull = 0;
		if (!Family.Mesh || !Family.Mesh->GetRenderData() || Lods->Num() != 3 ||
			Family.Mesh->GetRenderData()->LODResources.Num() != 3 ||
			!Row->TryGetNumberField(TEXT("cull_metres"), Cull) || Cull < 40 || Cull > 2000 || Placements->Num() > 20000)
		{ bValid = false; break; }
		// A static-mesh preview can pass while the cooked HISM draw falls back
		// to gray. Require the real instancing permutation before any scatter.
		for (const FStaticMaterial& Slot : Family.Mesh->GetStaticMaterials())
		{
			UMaterialInterface* Mat = Slot.MaterialInterface;
			const bool bHISM = Mat && Mat->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes) &&
				Mat->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes);
			if (!bHISM)
				UE_LOG(LogS47CalicheNature, Error, TEXT("S47: nature rejected: HISM material usage %s"), *Family.Id);
			bValid &= bHISM;
		}
		Family.Cull = FMath::RoundToInt(Cull * 100);
		Row->TryGetBoolField(TEXT("shadow"), Family.bShadow);
		const double ExpectedScreens[3] = {1.0, .12, .025};
		for (int32 L = 0; L < 3; ++L)
		{
			bValid &= Family.Mesh->GetRenderData()->LODResources[L].GetNumTriangles() == int32((*Lods)[L]->AsNumber());
			// Check cooked render behavior directly. UE5.8 protects the editor's
			// deprecated auto-compute flag from Python; a private flag is not
			// needed to prove these actual runtime switching thresholds.
			bValid &= FMath::Abs(Family.Mesh->GetRenderData()->ScreenSize[L].GetValue() - ExpectedScreens[L]) < 1e-6;
		}
		for (const TSharedPtr<FJsonValue>& Placement : *Placements)
		{
			const TArray<TSharedPtr<FJsonValue>>& V = Placement->AsArray();
			if (V.Num() != 7) { bValid = false; break; }
			double P[7];
			for (int32 K = 0; K < 7; ++K) { P[K] = V[K]->AsNumber(); bValid &= FMath::IsFinite(P[K]); }
			const double X = P[0] - 8000, Z = P[2];
			if (!bValid || X < -600 || X > 600 || Z < 1650 || Z > 2450 ||
				P[4] < .2 || P[4] > 2.5 || P[5] < .2 || P[5] > 2.5 || P[6] < .2 || P[6] > 2.5 ||
				FMath::Abs(P[1] - S47RoadTerrain::SurfaceY(X, Z)) > .30)
			{ bValid = false; break; }
			const FBox Bounds = Family.Mesh->GetBoundingBox();
			const double Radius = FMath::Sqrt(FMath::Square(FMath::Max(FMath::Abs(Bounds.Min.X), FMath::Abs(Bounds.Max.X)) * P[4]) +
				FMath::Square(FMath::Max(FMath::Abs(Bounds.Min.Y), FMath::Abs(Bounds.Max.Y)) * P[5])) / 100.0;
			bValid &= FMath::Abs(X) >= 7 + Radius && OldRoadDistance(X, Z) >= 17 + Radius;
			if (Exclusions) for (const TSharedPtr<FJsonValue>& Exclusion : *Exclusions)
			{
				const TArray<TSharedPtr<FJsonValue>>& B = Exclusion->AsArray();
				if (B.Num() != 4) { bValid = false; break; }
				bValid &= !(X >= B[0]->AsNumber()-Radius && X <= B[1]->AsNumber()+Radius &&
					Z >= B[2]->AsNumber()-Radius && Z <= B[3]->AsNumber()+Radius);
			}
			if (!bValid) break;
			// Authored FBX axes map Blender(x,y,z) to UE(x,-y,z); around Z is native yaw.
			Family.Instances.Emplace(FRotator(0, P[3], 0), S47Three::ToUE(P[0], P[1], P[2]), FVector(P[4], P[5], P[6]));
		}
		Total += Family.Instances.Num();
		Ready.Add(MoveTemp(Family));
		if (!bValid) break;
	}
	if (!bValid || Ready.Num() != 12 || Total < 1000 || Total > 80000)
	{
		UE_LOG(LogS47CalicheNature, Error, TEXT("S47: nature rejected: prototype LOD, placement or protected route mismatch"));
		return;
	}
	// Unreal-only: sub-12cm contact gravel does not need a separate direct shadow.
	// Split only those small instances, preserving every larger stone and plant caster,
	// the existing model/LOD distances and RT visibility. No per-frame repartitioning.
	const bool bLegacyShadows = FParse::Param(FCommandLine::Get(), TEXT("S47LegacySmallShadows"));
	constexpr double TinyHeightCm = 12.0;
	int32 Components = 0, TinyShadowless = 0;
	for (const FFamily& Family : Ready)
	{
		TArray<FTransform> Normal, Tiny;
		const bool bSplit = !bLegacyShadows && Family.bShadow &&
			(Family.Id == TEXT("Caliche_B") || Family.Id == TEXT("Sandstone_A"));
		const double HeightCm = Family.Mesh->GetBoundingBox().GetSize().Z;
		for (const FTransform& Transform : Family.Instances)
			if (bSplit && HeightCm * FMath::Abs(Transform.GetScale3D().Z) < TinyHeightCm) Tiny.Add(Transform);
			else Normal.Add(Transform);
		auto BuildBatch = [&](const TArray<FTransform>& Instances, bool bTiny, bool bShadow)
		{
			if (Instances.IsEmpty()) return 0;
			const FString Id = Family.Id + (bTiny ? TEXT(":tiny") : TEXT(""));
			UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(this,
				*FString::Printf(TEXT("Nature_%s%s"), *Family.Id, bTiny ? TEXT("_Tiny") : TEXT("")));
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Family.Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(bShadow);
			S47GrassWind::Apply(C, Family.Id);
			C->SetCullDistances(FMath::RoundToInt(Family.Cull * .82), Family.Cull);
			C->bAutoRebuildTreeOnInstanceChanges = false;
			C->RegisterComponent();
			C->AttachToComponent(Nodes[Parent].Comp.IsValid() ? Nodes[Parent].Comp.Get() : GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
			// Keep the GPU instance offsets near Caliche, not 8km absolute translations.
			C->SetWorldTransform(FTransform(S47Three::ToUE(8000, 0, 2060)));
			AdoptNode(C, Parent, TEXT("nature:") + Id);
			for (const FTransform& Transform : Instances) C->AddInstance(Transform, true);
			C->BuildTreeIfOutdated(false, true);
			++Components;
			int32 StartCull = 0, EndCull = 0;
			C->GetCullDistances(StartCull, EndCull);
			bool bActual = C->GetInstanceCount() == Instances.Num() && EndCull == Family.Cull &&
				StartCull == FMath::RoundToInt(Family.Cull * .82) && C->GetCollisionEnabled() == ECollisionEnabled::NoCollision &&
				bool(C->CastShadow) == bShadow;
			// Check each batch after parent adoption and tree construction, including its final transform.
			for (int32 Index : {0, Instances.Num()-1})
			{
				FTransform Actual;
				bActual &= C->GetInstanceTransform(Index, Actual, true) && Actual.Equals(Instances[Index], .01);
			}
			UE_LOG(LogS47CalicheNature, Display, TEXT("S47: nature component %s: instances=%d cull_cm=%d,%d world_transform_checks=%s shadow=%d"),
				*Id, C->GetInstanceCount(), StartCull, EndCull, bActual ? TEXT("PASS") : TEXT("FAIL"), bShadow);
			if (!bActual) UE_LOG(LogS47CalicheNature, Error, TEXT("S47: nature runtime component mismatch: %s"), *Id);
			return C->GetInstanceCount();
		};
		const int32 NormalCount = BuildBatch(Normal, false, Family.bShadow);
		const int32 TinyCount = BuildBatch(Tiny, true, false);
		TinyShadowless += TinyCount;
		UE_LOG(LogS47CalicheNature, Display, TEXT("S47: nature family %s: authored=%d normal=%d tiny=%d summed_count_checks=%s"),
			*Family.Id, Family.Instances.Num(), NormalCount, TinyCount,
			NormalCount + TinyCount == Family.Instances.Num() ? TEXT("PASS") : TEXT("FAIL"));
		if (NormalCount + TinyCount != Family.Instances.Num())
			UE_LOG(LogS47CalicheNature, Error, TEXT("S47: nature family lost instances: %s"), *Family.Id);
		UE_LOG(LogS47CalicheNature, Display, TEXT("S47: nature cooked LOD screens %s: %.5f,%.5f,%.5f"), *Family.Id,
			Family.Mesh->GetRenderData()->ScreenSize[0].GetValue(), Family.Mesh->GetRenderData()->ScreenSize[1].GetValue(), Family.Mesh->GetRenderData()->ScreenSize[2].GetValue());
	}
	UE_LOG(LogS47CalicheNature, Display, TEXT("S47: small-object shadow policy: mode=%s threshold_cm=%.1f tiny_shadowless=%d"),
		bLegacyShadows ? TEXT("legacy") : TEXT("contact-gravel"), TinyHeightCm, TinyShadowless);
	UE_LOG(LogS47CalicheNature, Display, TEXT("S47: Caliche nature ready: %d authored instances in %d prototypes, %d HISM components, 3 LODs, no collision; road/story/photo exclusions preserved"), Total, Ready.Num(), Components);
}

void AS47Web::BuildCalichePilotNature()
{
	const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47CalicheNatureOff")) ||
		FParse::Param(FCommandLine::Get(), TEXT("S47LegacyCalicheStreet")) ||
		FParse::Param(FCommandLine::Get(), TEXT("S47PropsOff"));
	UWorld* World = GetWorld();
	if (bOff || !IsValid(World) || !S47CountyMap::IsCountyE(World)) return;

	FTransform FuelFrame;
	if (!S47CountyMap::FindLayerTransform(World, S47CountyMap::Fuel, FuelFrame)) return;

	if (AActor* Existing = CalichePilotNatureActor.Get(); IsValid(Existing))
	{
		Existing->Destroy();
		CalichePilotNatureActor.Reset();
	}
	if (ULevel* Persist = World->PersistentLevel)
	{
		TArray<AActor*> OldSaroHosts;
		for (AActor* Actor : Persist->Actors)
		{
			if (IsValid(Actor) && Actor->ActorHasTag(TEXT("S47SaroPilotNature"))) OldSaroHosts.Add(Actor);
		}
		for (AActor* OldHost : OldSaroHosts) OldHost->Destroy();
	}

	// Collect highway asphalt, gravel shoulders, and County building/plot footprints so desert
	// flora never protrudes into roads, curbs, canopies, or neighboring town plots.
	TArray<const UHierarchicalInstancedStaticMeshComponent*> RoadBands;
	TArray<const UHierarchicalInstancedStaticMeshComponent*> HighwayPavementBands;
	TArray<FBox> SiteBoxes;
	auto CollectSiteBox = [&SiteBoxes](const AActor* A, double PadCm)
	{
		if (!IsValid(A)) return;
		const FBox Box = A->GetComponentsBoundingBox(true);
		if (Box.IsValid) SiteBoxes.Add(Box.ExpandBy(FVector(PadCm, PadCm, 400.0)));
	};
	if (ULevel* Persist = World->PersistentLevel)
	{
		for (AActor* Actor : Persist->Actors)
		{
			if (!IsValid(Actor)) continue;
			const bool bGarage = Actor->ActorHasTag(TEXT("Caliche6B.SARO_GarageApproach"));
			const bool bTownCross = Actor->ActorHasTag(TEXT("Caliche6B.Road_TownCross"));
			const bool bRoad = bGarage ||
				Actor->Tags.ContainsByPredicate([](FName Tag) { return Tag.ToString().StartsWith(TEXT("Caliche6B.Road_")); });
			if (bRoad)
			{
				TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Parts(Actor);
				for (const auto* Part : Parts)
				{
					if (!IsValid(Part)) continue;
					if (Part->GetFName() == TEXT("PilotPavement") || Part->GetFName() == TEXT("CountyBandShoulder") || (bGarage && Part->GetFName() == TEXT("GarageGravel")))
					{
						RoadBands.Add(Part);
						if (!bGarage && !bTownCross && Part->GetFName() == TEXT("PilotPavement"))
						{
							HighwayPavementBands.Add(Part);
						}
					}
				}
			}
			const bool bSite = Actor->Tags.ContainsByPredicate([](FName Tag)
			{
				const FString TagStr = Tag.ToString();
				return TagStr.StartsWith(TEXT("S47County.")) || TagStr.StartsWith(TEXT("Caliche6B.Plot_"));
			});
			if (bSite) CollectSiteBox(Actor, 340.0);
		}
	}
	if (ULevel* FuelLevel = S47CountyMap::FindLayer(World, S47CountyMap::Fuel))
	{
		UMaterialInterface* MaskedBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Masked.M_Web_Lit_Masked"));
		int32 MaskedFuelOilSlots = 0;
		for (AActor* Actor : FuelLevel->Actors)
		{
			if (!IsValid(Actor)) continue;
			if (Actor->Tags.ContainsByPredicate([](FName Tag) { return Tag.ToString().StartsWith(TEXT("S47TownPart.")); }))
			{
				CollectSiteBox(Actor, 280.0);
			}
			if (IsValid(MaskedBase))
			{
				TInlineComponentArray<UStaticMeshComponent*> Meshes(Actor);
				for (UStaticMeshComponent* MeshComp : Meshes)
				{
					if (!IsValid(MeshComp)) continue;
					const TArray<FName> SlotNames = MeshComp->GetMaterialSlotNames();
					for (int32 SlotIdx = 0; SlotIdx < MeshComp->GetNumMaterials(); ++SlotIdx)
					{
						const FString SlotStr = SlotNames.IsValidIndex(SlotIdx) ? SlotNames[SlotIdx].ToString() : FString();
						UMaterialInterface* CurMat = MeshComp->GetMaterial(SlotIdx);
						UMaterialInstanceDynamic* CurMid = Cast<UMaterialInstanceDynamic>(CurMat);
						const bool bIsMasked = (CurMid && CurMid->Parent == MaskedBase);
						if (!bIsMasked && (SlotStr.Contains(TEXT("OilStain")) || (CurMat && CurMat->GetName().Contains(TEXT("OilStain")))))
						{
							UMaterialInstanceDynamic* Gone = UMaterialInstanceDynamic::Create(MaskedBase, MeshComp);
							Gone->SetScalarParameterValue(TEXT("Opacity"), 0.f);
							MeshComp->SetMaterial(SlotIdx, Gone);
							++MaskedFuelOilSlots;
						}
					}
				}
			}
		}
		if (MaskedFuelOilSlots > 0)
		{
			UE_LOG(LogS47CalicheNature, Display, TEXT("S47: masked %d baked Fuel M_OilStain static mesh slots"), MaskedFuelOilSlots);
		}
	}

	struct FPilotFamilySpec
	{
		const TCHAR* Id;
		int32 Weight;
		int32 CullMetres;
		bool bShadow;
		double MinScale;
		double MaxScale;
		double EmbedCm;
		bool bFarOnly;
		double RoadMarginCm;
	};
	static const FPilotFamilySpec Specs[] = {
		{ TEXT("Grass_A"),     44,  140, false, 0.82, 1.52, 3.0, false, 185.0 },
		{ TEXT("Grass_B"),     44,  140, false, 0.82, 1.52, 3.0, false, 185.0 },
		{ TEXT("Sage_A"),      18,  240, true,  0.72, 1.38, 4.5, false, 310.0 },
		{ TEXT("Sage_B"),      18,  240, true,  0.72, 1.38, 4.5, false, 310.0 },
		{ TEXT("Sage_C"),      16,  240, true,  0.72, 1.38, 4.5, false, 310.0 },
		{ TEXT("Caliche_A"),   18,  110, false, 0.55, 1.25, 2.5, false, 185.0 },
		{ TEXT("Caliche_B"),   18,  110, false, 0.55, 1.25, 2.5, false, 185.0 },
		{ TEXT("Sandstone_A"), 12,  140, true,  0.42, 1.20, 6.0, false, 185.0 },
		{ TEXT("Yucca_A"),      8,  260, true,  0.70, 1.28, 5.0, false, 330.0 },
		{ TEXT("Yucca_B"),      8,  260, true,  0.70, 1.28, 5.0, false, 330.0 },
		{ TEXT("Juniper_A"),    5, 1200, true,  0.68, 1.22, 6.0, true,  1150.0 },
		{ TEXT("Juniper_B"),    5, 1200, true,  0.68, 1.22, 6.0, true,  1150.0 },
	};
	struct FPilotBatch
	{
		const FPilotFamilySpec* Spec = nullptr;
		UStaticMesh* Mesh = nullptr;
		TArray<FTransform> Normal;
		TArray<FTransform> Tiny;
	};
	TArray<FPilotBatch> Batches;
	TArray<int32> WeightedPool;
	for (const FPilotFamilySpec& Spec : Specs)
	{
		const FString AssetPath = FString::Printf(TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_%s.SM_CN_%s"), Spec.Id, Spec.Id);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *AssetPath);
		if (!IsValid(Mesh) || !Mesh->GetRenderData() || Mesh->GetRenderData()->LODResources.Num() < 1) continue;
		bool bHISM = true;
		for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
		{
			UMaterialInterface* Mat = Slot.MaterialInterface;
			bHISM &= Mat && Mat->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes) &&
				Mat->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes);
		}
		if (!bHISM)
		{
			UE_LOG(LogS47CalicheNature, Warning, TEXT("S47: pilot nature skipped %s (missing HISM material usage)"), Spec.Id);
			continue;
		}
		const int32 BatchIdx = Batches.Num();
		Batches.Add(FPilotBatch{ &Spec, Mesh, {}, {} });
		for (int32 K = 0; K < Spec.Weight; ++K) WeightedPool.Add(BatchIdx);
	}
	if (Batches.IsEmpty() || WeightedPool.IsEmpty()) return;

	const double BaseWorldZ = FuelFrame.GetLocation().Z;
	auto TraceLandOnly = [World, BaseWorldZ](const FVector2D& WorldXY, FVector& OutPoint, FVector& OutNormal) -> bool
	{
		TArray<FHitResult> Hits;
		const FVector Start(WorldXY.X, WorldXY.Y, BaseWorldZ + 8000.0);
		const FVector End(WorldXY.X, WorldXY.Y, BaseWorldZ - 8000.0);
		World->LineTraceMultiByObjectType(Hits, Start, End,
			FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(S47CalichePilotNature), true));
		const FHitResult* Land = nullptr;
		double HighestNonLandZ = -TNumericLimits<double>::Max();
		for (const FHitResult& Hit : Hits)
		{
			const AActor* Owner = Hit.GetActor();
			if (!Owner || Hit.bStartPenetrating) continue;
			const FName Cls = Owner->GetClass()->GetFName();
			if (Cls == TEXT("Landscape") || Cls == TEXT("LandscapeStreamingProxy"))
			{
				if (!Land || Hit.ImpactPoint.Z > Land->ImpactPoint.Z) Land = &Hit;
			}
			else
			{
				HighestNonLandZ = FMath::Max(HighestNonLandZ, Hit.ImpactPoint.Z);
			}
		}
		if (!Land || Land->ImpactNormal.Z < 0.88) return false;
		if (HighestNonLandZ > Land->ImpactPoint.Z - 120.0 && HighestNonLandZ < Land->ImpactPoint.Z + 900.0) return false;
		OutPoint = Land->ImpactPoint;
		OutNormal = Land->ImpactNormal.GetSafeNormal();
		return true;
	};
	auto NearRoadBand = [&RoadBands](const FVector& At, double MarginCm) -> bool
	{
		const FBox Query(At - FVector(MarginCm, MarginCm, 180.0), At + FVector(MarginCm, MarginCm, 180.0));
		for (const UHierarchicalInstancedStaticMeshComponent* Band : RoadBands)
		{
			if (!Band || !Band->IsRegistered() || !Band->IsVisible() || !Band->GetStaticMesh()) continue;
			if (!Band->Bounds.GetBox().Intersect(Query)) continue;
			const FBox MeshBox = Band->GetStaticMesh()->GetBoundingBox();
			for (const int32 Index : Band->GetInstancesOverlappingBox(Query, true))
			{
				FTransform InstT;
				if (!Band->GetInstanceTransform(Index, InstT, true) || !InstT.IsValid() || InstT.GetScale3D().GetMin() <= 0.0) continue;
				const FVector Local = InstT.InverseTransformPosition(At);
				const FVector S = InstT.GetScale3D();
				const double PadX = MarginCm / FMath::Max(0.1, FMath::Abs(S.X));
				const double PadY = MarginCm / FMath::Max(0.1, FMath::Abs(S.Y));
				if (Local.X >= MeshBox.Min.X - PadX && Local.X <= MeshBox.Max.X + PadX &&
					Local.Y >= MeshBox.Min.Y - PadY && Local.Y <= MeshBox.Max.Y + PadY &&
					Local.Z >= MeshBox.Min.Z - 220.0 && Local.Z <= MeshBox.Max.Z + 220.0)
				{
					return true;
				}
			}
		}
		return false;
	};
	auto CanPlaceAt = [&](double FuelX, double FuelZ, FVector& OutPoint, FVector& OutNormal) -> bool
	{
		// Keep Caliche Motor Service forecourt, canopy, shop, backrooms, and pump approaches clear.
		if (FuelX >= 7950.0 && FuelX <= 7995.5 && FuelZ >= 2044.0 && FuelZ <= 2089.5) return false;
		const FVector ProbeWorld = FuelFrame.TransformPosition(S47Three::ToUE(FuelX, 0.0, FuelZ));
		for (const FBox& B : SiteBoxes)
		{
			if (ProbeWorld.X >= B.Min.X && ProbeWorld.X <= B.Max.X &&
				ProbeWorld.Y >= B.Min.Y && ProbeWorld.Y <= B.Max.Y) return false;
		}
		FVector LandPt, LandNorm;
		if (!TraceLandOnly(FVector2D(ProbeWorld.X, ProbeWorld.Y), LandPt, LandNorm)) return false;
		if (NearRoadBand(LandPt, 185.0)) return false;
		// Verify continuous surrounding Landscape (no sharp road-cut cliffs or mesh aprons).
		static const FVector2D Offsets[4] = { {200.0, 0.0}, {-200.0, 0.0}, {0.0, 200.0}, {0.0, -200.0} };
		for (const FVector2D& Off : Offsets)
		{
			FVector SubPt, SubNorm;
			if (!TraceLandOnly(FVector2D(LandPt.X + Off.X, LandPt.Y + Off.Y), SubPt, SubNorm) ||
				FMath::Abs(SubPt.Z - LandPt.Z) > 65.0) return false;
		}
		OutPoint = LandPt;
		OutNormal = LandNorm;
		return true;
	};

	auto TraceWorldSurface = [this, World, BaseWorldZ](const FVector2D& WorldXY, FVector& OutPoint, FVector& OutNormal) -> bool
	{
		TArray<FHitResult> WorldHits;
		// Start trace below canopy/eave (~850 cm above BaseWorldZ) so oil stains, asphalt patches,
		// and bay props strictly land on pavement, concrete apron, or ground around +435..+560 cm.
		const FVector TraceStart(WorldXY.X, WorldXY.Y, BaseWorldZ + 620.0);
		const FVector TraceEnd(WorldXY.X, WorldXY.Y, BaseWorldZ + 200.0);
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(S47CalichePilotSurface), true);
		if (AActor* NatureHost = CalichePilotNatureActor.Get(); IsValid(NatureHost))
		{
			QueryParams.AddIgnoredActor(NatureHost);
		}
		World->LineTraceMultiByObjectType(WorldHits, TraceStart, TraceEnd, FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams);
		const FHitResult* BestHit = nullptr;
		for (const FHitResult& Candidate : WorldHits)
		{
			const AActor* HitOwner = Candidate.GetActor();
			const UPrimitiveComponent* HitPrim = Candidate.GetComponent();
			if (!HitOwner || !HitPrim || Candidate.bStartPenetrating) continue;
			if (HitOwner == CalichePilotNatureActor.Get()) continue;
			if (HitOwner->ActorHasTag(TEXT("S47County.Service")) || HitOwner->GetName().StartsWith(TEXT("S47County.Service."))) continue;
			if (Candidate.ImpactNormal.Z < 0.85) continue;
			if (Candidate.ImpactPoint.Z > BaseWorldZ + 620.0) continue;
			if (!BestHit || Candidate.ImpactPoint.Z > BestHit->ImpactPoint.Z) BestHit = &Candidate;
		}
		if (!BestHit) return false;
		OutPoint = BestHit->ImpactPoint;
		OutNormal = BestHit->ImpactNormal.GetSafeNormal();
		return true;
	};

	FRandomStream Rng(471986);
	struct FClusterHub { double X; double Z; double R; double Density; };
	TArray<FClusterHub> Hubs;
	Hubs.Reserve(320);
	for (int32 K = 0; K < 180; ++K)
	{
		const double X = 7985.0 + Rng.FRandRange(-210.0, 240.0);
		const double Z = 2050.0 + Rng.FRandRange(-240.0, 230.0);
		const double Dist = FMath::Sqrt(FMath::Square(X - 7985.0) + FMath::Square(Z - 2050.0));
		if (Dist > 290.0) continue;
		Hubs.Add({ X, Z, Rng.FRandRange(3.5, 14.0), Rng.FRandRange(0.55, 1.0) });
	}
	// Guarantee sculpted scrub/grass framing along the extended ~300 m roadside & C1/C2/C3/C5 plains without overcrowding.
	for (double Z = 1820.0; Z <= 2260.0; Z += 8.0)
	{
		Hubs.Add({ 8014.0 + Rng.FRandRange(-3.5, 9.0), Z + Rng.FRandRange(-2.5, 2.5), Rng.FRandRange(3.0, 6.8), 0.90 });
		Hubs.Add({ 8038.0 + Rng.FRandRange(-6.0, 18.0), Z + Rng.FRandRange(-3.5, 3.5), Rng.FRandRange(4.0, 9.5), 0.85 });
		if (Z < 2028.0 || Z > 2102.0)
			Hubs.Add({ 7962.0 + Rng.FRandRange(-12.0, 12.0), Z + Rng.FRandRange(-2.5, 2.5), Rng.FRandRange(3.5, 7.5), 0.86 });
	}
	// Enrich foreground/midground scrub hubs visible across C1-C5.
	for (int32 K = 0; K < 65; ++K)
	{
		const double X = Rng.FRandRange(7885.0, 8120.0);
		const double Z = Rng.FRandRange(1860.0, 2240.0);
		Hubs.Add({ X, Z, Rng.FRandRange(3.0, 8.5), Rng.FRandRange(0.65, 1.0) });
	}
	// Macro scrub carpet on the plain directly behind the station/canopy/MESA sign & along C3 east shoulder.
	for (int32 K = 0; K < 45; ++K)
	{
		Hubs.Add({ Rng.FRandRange(7960.0, 8055.0), Rng.FRandRange(1945.0, 2044.0), Rng.FRandRange(3.5, 9.0), 0.95 });
	}
	for (int32 K = 0; K < 24; ++K)
	{
		Hubs.Add({ Rng.FRandRange(8000.0, 8042.0), Rng.FRandRange(2044.0, 2104.0), Rng.FRandRange(2.8, 6.5), 0.92 });
	}

	int32 Total = 0;
	constexpr int32 TargetMax = 15000;
	auto TryAddSample = [&](double FuelX, double FuelZ, bool bLowOnly)
	{
		if (Total >= TargetMax) return;
		FVector LandPt, LandNorm;
		if (!CanPlaceAt(FuelX, FuelZ, LandPt, LandNorm)) return;
		const double DistStation = FMath::Sqrt(FMath::Square(FuelX - 7985.0) + FMath::Square(FuelZ - 2060.0));
		int32 PoolIdx = WeightedPool[Rng.RandRange(0, WeightedPool.Num() - 1)];
		FPilotBatch& Batch = Batches[PoolIdx];
		if (Batch.Spec->bFarOnly && (bLowOnly || DistStation < 28.0)) return;
		if (Batch.Spec->RoadMarginCm > 185.0 && NearRoadBand(LandPt, Batch.Spec->RoadMarginCm)) return;
		if (bLowOnly && (FString(Batch.Spec->Id).StartsWith(TEXT("Yucca")) && DistStation < 22.0)) return;
		const double ScaleXY = Rng.FRandRange(Batch.Spec->MinScale, Batch.Spec->MaxScale);
		const double ScaleZ = ScaleXY * Rng.FRandRange(0.90, 1.12);
		const FVector UpTarget = FMath::Lerp(FVector::UpVector, LandNorm, 0.35).GetSafeNormal();
		const FQuat SlopeQ = FQuat::FindBetweenNormals(FVector::UpVector, UpTarget);
		const FQuat YawQ(FVector::UpVector, FMath::DegreesToRadians(Rng.FRandRange(0.0, 360.0)));
		const FVector PlaceLoc = LandPt - FVector(0.0, 0.0, Batch.Spec->EmbedCm);
		const FTransform InstanceT(SlopeQ * YawQ, PlaceLoc, FVector(ScaleXY, ScaleXY, ScaleZ));
		const double HeightCm = Batch.Mesh->GetBoundingBox().GetSize().Z * ScaleZ;
		if (!Batch.Spec->bShadow || HeightCm < 12.0) Batch.Tiny.Add(InstanceT);
		else Batch.Normal.Add(InstanceT);
		++Total;
	};

	for (const FClusterHub& H : Hubs)
	{
		const int32 Count = FMath::RoundToInt((8.0 + H.R * 2.1) * H.Density);
		const bool bCloseRoadside = FMath::Abs(H.X - 8012.0) < 12.0;
		for (int32 K = 0; K < Count && Total < TargetMax; ++K)
		{
			const double Angle = Rng.FRandRange(0.0, UE_DOUBLE_TWO_PI);
			const double Rad = H.R * FMath::Sqrt(Rng.FRand());
			TryAddSample(H.X + FMath::Cos(Angle) * Rad, H.Z + FMath::Sin(Angle) * Rad, bCloseRoadside);
		}
	}
	// Sparse background texture (grass tufts + caliche pebbles) across extended corridor.
	for (int32 K = 0; K < 2200 && Total < TargetMax; ++K)
	{
		const double FuelX = 7985.0 + Rng.FRandRange(-210.0, 230.0);
		const double FuelZ = 2050.0 + Rng.FRandRange(-230.0, 220.0);
		TryAddSample(FuelX, FuelZ, true);
	}

	// Collect 1986 New Mexico Fab cacti & desert rock outcrops with explicit HISM safety verification.
	struct FNmFeatureSpec
	{
		const TCHAR* Name;
		const TCHAR* AssetPath;
		int32 TargetCount;
		int32 CullMetres;
		double RoadMarginCm;
		double MinScale;
		double MaxScale;
		double EmbedCm;
	};
	static const FNmFeatureSpec NmSpecs[] = {
		{ TEXT("Cactus11"),    TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_Cactus11.SM_Fab1123_Cactus11"),       38, 220, 340.0, 0.85, 1.30,  7.0 },
		{ TEXT("ClusterRock"), TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"), 26, 260, 260.0, 0.65, 1.15, 14.0 },
		{ TEXT("PileRock"),    TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_PileRock.SM_Fab1116_PileRock"),       24, 220, 240.0, 0.65, 1.15,  9.0 },
		{ TEXT("Mound"),       TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_Mound.SM_Fab1116_Mound"),             20, 220, 260.0, 0.70, 1.20,  6.0 },
	};
	struct FNmBatch
	{
		const FNmFeatureSpec* Spec = nullptr;
		UStaticMesh* Mesh = nullptr;
		bool bUseHism = false;
		bool bForceDisableNanite = false;
		TArray<FTransform> Transforms;
	};
	auto VerifyNmMeshMaterials = [](UStaticMesh* MeshPtr, bool& OutSupportsHism, bool& OutDisableNanite) -> bool
	{
		if (!IsValid(MeshPtr) || !MeshPtr->GetRenderData() || MeshPtr->GetRenderData()->LODResources.Num() < 1) return false;
		const TArray<FStaticMaterial>& Mats = MeshPtr->GetStaticMaterials();
		if (Mats.IsEmpty()) return false;
		OutSupportsHism = true;
		OutDisableNanite = false;
		const bool bHasNanite = MeshPtr->GetRenderData()->HasValidNaniteData();
		for (const FStaticMaterial& Slot : Mats)
		{
			UMaterialInterface* Mat = Slot.MaterialInterface;
			if (!IsValid(Mat)) return false;
			OutSupportsHism &= Mat->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes) &&
				Mat->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes);
			if (bHasNanite && (!Mat->GetUsageByFlag(MATUSAGE_Nanite) || !Mat->CheckMaterialUsage_Concurrent(MATUSAGE_Nanite)))
			{
				OutDisableNanite = true;
			}
		}
		return true;
	};
	TArray<FNmBatch> NmBatches;
	FRandomStream NmRng(19860428);
	int32 FallbackStaticBudget = 72;
	for (const FNmFeatureSpec& NmSpec : NmSpecs)
	{
		UStaticMesh* NmMesh = LoadObject<UStaticMesh>(nullptr, NmSpec.AssetPath);
		bool bSupportsHism = false;
		bool bDisableNanite = false;
		if (!VerifyNmMeshMaterials(NmMesh, bSupportsHism, bDisableNanite)) continue;
		FNmBatch NmBatch;
		NmBatch.Spec = &NmSpec;
		NmBatch.Mesh = NmMesh;
		NmBatch.bUseHism = bSupportsHism;
		NmBatch.bForceDisableNanite = bDisableNanite;

		const int32 MaxTries = NmSpec.TargetCount * 14;
		for (int32 TryIdx = 0; TryIdx < MaxTries && NmBatch.Transforms.Num() < NmSpec.TargetCount; ++TryIdx)
		{
			// Bias rocks/cacti near the visible C1-C5 desert zones (east roadside, south/north verges, desert edge).
			const double ZonePick = NmRng.FRand();
			double SampleX = 8014.0;
			double SampleZ = 2050.0;
			if (ZonePick < 0.48)
			{
				SampleX = NmRng.FRandRange(8002.0, 8078.0);
				SampleZ = NmRng.FRandRange(1875.0, 2195.0);
			}
			else if (ZonePick < 0.80)
			{
				SampleX = NmRng.FRandRange(7935.0, 8018.0);
				SampleZ = NmRng.FRandRange(1940.0, 2030.0);
			}
			else
			{
				SampleX = NmRng.FRandRange(7940.0, 8018.0);
				SampleZ = NmRng.FRandRange(2104.0, 2210.0);
			}

			FVector GroundPt, GroundNorm;
			if (!CanPlaceAt(SampleX, SampleZ, GroundPt, GroundNorm)) continue;
			if (NearRoadBand(GroundPt, NmSpec.RoadMarginCm)) continue;

			const double XYScale = NmRng.FRandRange(NmSpec.MinScale, NmSpec.MaxScale);
			const double ZScale = XYScale * NmRng.FRandRange(0.88, 1.12);
			const FVector TiltedUp = FMath::Lerp(FVector::UpVector, GroundNorm, 0.40).GetSafeNormal();
			const FQuat SlopeQuat = FQuat::FindBetweenNormals(FVector::UpVector, TiltedUp);
			const FQuat YawQuat(FVector::UpVector, FMath::DegreesToRadians(NmRng.FRandRange(0.0, 360.0)));
			const FVector PlacedLoc = GroundPt - FVector(0.0, 0.0, NmSpec.EmbedCm);
			NmBatch.Transforms.Add(FTransform(SlopeQuat * YawQuat, PlacedLoc, FVector(XYScale, XYScale, ZScale)));
		}
		if (!NmBatch.Transforms.IsEmpty()) NmBatches.Add(MoveTemp(NmBatch));
	}

	if (Total == 0 && NmBatches.IsEmpty())
	{
		UE_LOG(LogS47CalicheNature, Warning, TEXT("S47: pilot nature placed 0 grounded instances (no Landscape hits around FuelFrame)"));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	AActor* Host = World->SpawnActor<AActor>(AActor::StaticClass(), SpawnParams);
	if (!IsValid(Host)) return;
	Host->Tags.Add(TEXT("S47CalichePilotNature"));
	USceneComponent* HostRoot = NewObject<USceneComponent>(Host, TEXT("PilotNatureRoot"));
	HostRoot->SetMobility(EComponentMobility::Movable);
	Host->SetRootComponent(HostRoot);
	HostRoot->RegisterComponent();
	const FTransform HostT(FuelFrame.TransformPosition(S47Three::ToUE(7985.0, 0.0, 2060.0)));
	Host->SetActorTransform(HostT);
	CalichePilotNatureActor = Host;

	int32 Components = 0;
	for (const FPilotBatch& Batch : Batches)
	{
		auto EmitHism = [&](const TArray<FTransform>& Instances, bool bTiny, bool bCastShadow)
		{
			if (Instances.IsEmpty()) return;
			UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(Host,
				*FString::Printf(TEXT("PilotNature_%s%s"), Batch.Spec->Id, bTiny ? TEXT("_Tiny") : TEXT("")));
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Batch.Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(bCastShadow);
			S47GrassWind::Apply(C, Batch.Spec->Id);
			const int32 CullCm = Batch.Spec->CullMetres * 100;
			C->SetCullDistances(FMath::RoundToInt(CullCm * 0.82), CullCm);
			C->bAutoRebuildTreeOnInstanceChanges = false;
			C->SetupAttachment(HostRoot);
			C->RegisterComponent();
			for (const FTransform& InstXform : Instances) C->AddInstance(InstXform, true);
			C->BuildTreeIfOutdated(false, true);
			++Components;
		};
		EmitHism(Batch.Normal, false, Batch.Spec->bShadow);
		EmitHism(Batch.Tiny, true, false);
	}

	int32 NmHismCount = 0;
	int32 NmStaticFallbackCount = 0;
	for (const FNmBatch& NmBatch : NmBatches)
	{
		if (NmBatch.bUseHism)
		{
			UHierarchicalInstancedStaticMeshComponent* HismComp = NewObject<UHierarchicalInstancedStaticMeshComponent>(Host,
				*FString::Printf(TEXT("PilotNM_%s"), NmBatch.Spec->Name));
			HismComp->SetMobility(EComponentMobility::Movable);
			HismComp->SetStaticMesh(NmBatch.Mesh);
			HismComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			HismComp->SetCastShadow(true);
			if (NmBatch.bForceDisableNanite) HismComp->SetForceDisableNanite(true);
			const int32 CullCm = NmBatch.Spec->CullMetres * 100;
			HismComp->SetCullDistances(FMath::RoundToInt(CullCm * 0.82), CullCm);
			HismComp->bAutoRebuildTreeOnInstanceChanges = false;
			HismComp->SetupAttachment(HostRoot);
			HismComp->RegisterComponent();
			for (const FTransform& InstXform : NmBatch.Transforms) HismComp->AddInstance(InstXform, true);
			HismComp->BuildTreeIfOutdated(false, true);
			++Components;
			NmHismCount += NmBatch.Transforms.Num();
		}
		else
		{
			for (int32 InstIdx = 0; InstIdx < NmBatch.Transforms.Num() && FallbackStaticBudget > 0; ++InstIdx)
			{
				UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(Host,
					*FString::Printf(TEXT("PilotNMStatic_%s_%d"), NmBatch.Spec->Name, InstIdx));
				MeshComp->SetMobility(EComponentMobility::Movable);
				MeshComp->SetStaticMesh(NmBatch.Mesh);
				MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				MeshComp->SetCastShadow(true);
				if (NmBatch.bForceDisableNanite) MeshComp->SetForceDisableNanite(true);
				MeshComp->SetCachedMaxDrawDistance(26000.f);
				MeshComp->SetupAttachment(HostRoot);
				MeshComp->RegisterComponent();
				MeshComp->SetWorldTransform(NmBatch.Transforms[InstIdx]);
				--FallbackStaticBudget;
				++NmStaticFallbackCount;
			}
		}
	}

	// Grounded 1986 service-bay perimeter storytelling props (kept tight against bay wall, clear of ShopVent, doors, and walk lane X=7984.51).
	struct FPerimeterPropSpec
	{
		const TCHAR* Name;
		const TCHAR* AssetPath;
		double FuelX;
		double FuelZ;
		double YawDeg;
		double Scale;
		double EmbedCm;
	};
	static const FPerimeterPropSpec PropSpecs[] = {
		{ TEXT("BayRustyWheel"), TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_RustyWheel.SM_Fab1123_RustyWheel"), 7983.72, 2085.65,  34.0, 0.95, 0.0 },
		{ TEXT("BayCementBags"), TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CementBags.SM_Fab1123_CementBags"), 7983.72, 2080.15, -84.0, 0.85, 0.4 },
		{ TEXT("BayWireSpool"),  TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_WireSpool.SM_Fab1123_WireSpool"),   7983.72, 2078.20,  18.0, 1.15, 0.0 },
		{ TEXT("BayTrashCan"),   TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_TrashCan.SM_Fab1123_TrashCan"),     7983.75, 2077.40, -14.0, 1.00, 0.5 },
	};
	int32 StoryPropCount = 0;
	for (const FPerimeterPropSpec& PropSpec : PropSpecs)
	{
		UStaticMesh* PropMesh = LoadObject<UStaticMesh>(nullptr, PropSpec.AssetPath);
		bool bPropHism = false;
		bool bPropDisableNanite = false;
		if (!VerifyNmMeshMaterials(PropMesh, bPropHism, bPropDisableNanite)) continue;
		const FVector ProbePt = FuelFrame.TransformPosition(S47Three::ToUE(PropSpec.FuelX, 0.0, PropSpec.FuelZ));
		FVector SurfPt, SurfNorm;
		if (!TraceWorldSurface(FVector2D(ProbePt.X, ProbePt.Y), SurfPt, SurfNorm)) continue;
		UStaticMeshComponent* PropComp = NewObject<UStaticMeshComponent>(Host, PropSpec.Name);
		PropComp->SetMobility(EComponentMobility::Movable);
		PropComp->SetStaticMesh(PropMesh);
		PropComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PropComp->SetCastShadow(true);
		if (bPropDisableNanite) PropComp->SetForceDisableNanite(true);
		PropComp->SetCachedMaxDrawDistance(18000.f);
		PropComp->SetupAttachment(HostRoot);
		PropComp->RegisterComponent();
		const FQuat YawQuat(FVector::UpVector, FMath::DegreesToRadians(PropSpec.YawDeg));
		const FVector Loc = SurfPt - FVector(0.0, 0.0, PropSpec.EmbedCm);
		PropComp->SetWorldTransform(FTransform(YawQuat, Loc, FVector(PropSpec.Scale)));
		++StoryPropCount;
	}

	// Subtle 1986 forecourt/shoulder road-debris transitions (pump oil drips handled by S47StationGrime.cpp).
	UMaterialInterface* MatRoadDebris = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_RoadDebris.M_Fab1116_Decal_RoadDebris"));

	int32 DecalCount = 0;
	auto SpawnGroundDecal = [&](const TCHAR* Name, UMaterialInterface* Mat, double FuelX, double FuelZ, double HalfUcm, double HalfVcm, double YawDeg)
	{
		if (!IsValid(Mat)) return;
		const FVector ProbePt = FuelFrame.TransformPosition(S47Three::ToUE(FuelX, 0.0, FuelZ));
		FVector SurfPt, SurfNorm;
		if (!TraceWorldSurface(FVector2D(ProbePt.X, ProbePt.Y), SurfPt, SurfNorm)) return;
		UDecalComponent* DecalComp = NewObject<UDecalComponent>(Host, Name);
		DecalComp->SetMobility(EComponentMobility::Movable);
		DecalComp->SetDecalMaterial(Mat);
		DecalComp->DecalSize = FVector(28.f, float(HalfUcm), float(HalfVcm));
		DecalComp->FadeScreenSize = 0.002f;
		DecalComp->SortOrder = 2;
		DecalComp->SetupAttachment(HostRoot);
		DecalComp->RegisterComponent();
		DecalComp->SetWorldLocationAndRotation(SurfPt + FVector(0.0, 0.0, 4.0), FRotator(-90.f, float(YawDeg), 0.f));
		++DecalCount;
	};

	// Damped gravel/sand road-debris transitions in west pump lane (soft pump drips already handled by S47StationGrime.cpp).
	struct FPumpDebrisSpec { double FuelX; double FuelZ; double Scale; double Yaw; };
	static const FPumpDebrisSpec PumpDebrisSpecs[] = {
		{ 7988.25, 2052.40, 0.65,  90.0 },
		{ 7988.15, 2057.40, 0.65, 102.0 },
	};
	for (int32 K = 0; K < UE_ARRAY_COUNT(PumpDebrisSpecs); ++K)
	{
		const FPumpDebrisSpec& D = PumpDebrisSpecs[K];
		SpawnGroundDecal(*FString::Printf(TEXT("PilotDecalPumpDebris_%d"), K), MatRoadDebris, D.FuelX, D.FuelZ, 50.0 * D.Scale, 50.0 * D.Scale, D.Yaw);
	}

	// Natural gravel/sand road-debris scatter along highway outer shoulders (avoids ring-shaped AsphaltPatch on smooth pavement).
	static const double HwyDebrisZ[] = { 1978.0, 1998.0, 2018.0, 2074.0, 2096.0, 2118.0 };
	for (int32 K = 0; K < UE_ARRAY_COUNT(HwyDebrisZ); ++K)
	{
		const double HZ = HwyDebrisZ[K] + Rng.FRandRange(-2.0, 2.0);
		const double ScaleW = Rng.FRandRange(1.05, 1.40);
		SpawnGroundDecal(*FString::Printf(TEXT("PilotDecalHwyDebrisW_%d"), K), MatRoadDebris,
			8024.30 + Rng.FRandRange(-0.20, 0.20), HZ, 50.0 * ScaleW, 50.0 * ScaleW, Rng.FRandRange(0.0, 360.0));
		const double ScaleE = Rng.FRandRange(1.05, 1.40);
		SpawnGroundDecal(*FString::Printf(TEXT("PilotDecalHwyDebrisE_%d"), K), MatRoadDebris,
			8032.35 + Rng.FRandRange(-0.20, 0.20), HZ + 4.0, 50.0 * ScaleE, 50.0 * ScaleE, Rng.FRandRange(0.0, 360.0));
	}

	// Shared 0.25 m pavement-band scanner for both highway centerlines and station driveway edges.
	auto ScanPavementBounds = [&](double FuelZ, double MinTestX, double MaxTestX, double& OutMinX, double& OutMaxX) -> bool
	{
		OutMinX = 1e9;
		OutMaxX = -1e9;
		for (double TestX = MinTestX; TestX <= MaxTestX; TestX += 0.25)
		{
			const FVector ProbePt = FuelFrame.TransformPosition(S47Three::ToUE(TestX, 0.0, FuelZ));
			const FBox QueryBox(FVector(ProbePt.X - 60.0, ProbePt.Y - 60.0, BaseWorldZ - 4000.0),
				FVector(ProbePt.X + 60.0, ProbePt.Y + 60.0, BaseWorldZ + 4000.0));
			bool bHit = false;
			for (const UHierarchicalInstancedStaticMeshComponent* Band : HighwayPavementBands)
			{
				if (!Band || !Band->IsRegistered() || !Band->IsVisible() || !Band->GetStaticMesh()) continue;
				if (!Band->Bounds.GetBox().Intersect(QueryBox)) continue;
				const FBox MeshBox = Band->GetStaticMesh()->GetBoundingBox();
				for (const int32 Index : Band->GetInstancesOverlappingBox(QueryBox, true))
				{
					FTransform InstT;
					if (!Band->GetInstanceTransform(Index, InstT, true) || !InstT.IsValid() || InstT.GetScale3D().GetMin() <= 0.0) continue;
					const FVector Inv = InstT.InverseTransformPosition(FVector(ProbePt.X, ProbePt.Y, InstT.GetLocation().Z));
					if (Inv.X >= MeshBox.Min.X - 25.0 && Inv.X <= MeshBox.Max.X + 25.0 &&
						Inv.Y >= MeshBox.Min.Y - 25.0 && Inv.Y <= MeshBox.Max.Y + 25.0)
					{
						bHit = true;
						break;
					}
				}
				if (bHit) break;
			}
			if (bHit)
			{
				OutMinX = FMath::Min(OutMinX, TestX);
				OutMaxX = FMath::Max(OutMaxX, TestX);
			}
		}
		return OutMaxX >= OutMinX;
	};

	// Bolke 7A + Bolke 12A: 2K Megascans weathered concrete apron, sun-bleached/cracked asphalt, wide rocky gravel shoulder,
	// expansion joints, joint weeds, wall/canopy grime, and layered background sandstone mesas in Caliche_E.
	// CRITICAL: SortOrder on ground decals stays strictly < -5 so S47StationGrime (-5) oil/tyre/threshold decals always draw cleanly on top.
	UMaterialInterface* MatFabSurfaceDecal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/M_Fab1123_SurfaceDecal.M_Fab1123_SurfaceDecal"));
	UMaterialInterface* MatEwWallBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/EastWing/Decals/M_EW_GrimeWallBase.M_EW_GrimeWallBase"));
	UTexture* TexGravelBC = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_GravelRoad_BaseColor.T_Fab1123_GravelRoad_BaseColor"));
	UTexture* TexGravelN = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_GravelRoad_Normal.T_Fab1123_GravelRoad_Normal"));
	UTexture* TexGravelORH = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_GravelRoad_ORH.T_Fab1123_GravelRoad_ORH"));
	UTexture* TexConcreteBC = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261126/Surfaces/T_Fab1126_ConcreteSlab_BaseColor.T_Fab1126_ConcreteSlab_BaseColor"));
	UTexture* TexConcreteN = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261126/Surfaces/T_Fab1126_ConcreteSlab_Normal.T_Fab1126_ConcreteSlab_Normal"));
	UTexture* TexConcreteORH = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261126/Surfaces/T_Fab1126_ConcreteSlab_ORH.T_Fab1126_ConcreteSlab_ORH"));
	UTexture* TexCrackedBC = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_CrackedMud_BaseColor.T_Fab1123_CrackedMud_BaseColor"));
	UTexture* TexCrackedN = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_CrackedMud_Normal.T_Fab1123_CrackedMud_Normal"));
	UTexture* TexCrackedORH = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_CrackedMud_ORH.T_Fab1123_CrackedMud_ORH"));
	UTexture* TexStuccoBC = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261126/Surfaces/T_Fab1126_OldStucco_BaseColor.T_Fab1126_OldStucco_BaseColor"));
	UTexture* TexStuccoN = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261126/Surfaces/T_Fab1126_OldStucco_Normal.T_Fab1126_OldStucco_Normal"));
	UTexture* TexStuccoORH = LoadObject<UTexture>(nullptr, TEXT("/Game/Licensed/Fab20261126/Surfaces/T_Fab1126_OldStucco_ORH.T_Fab1126_OldStucco_ORH"));
	UStaticMesh* MeshPebA = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_PileRock.SM_Fab1116_PileRock"));
	UStaticMesh* MeshPebB = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"));

	bool bPebAHism = false, bPebADisableNanite = false;
	if (!VerifyNmMeshMaterials(MeshPebA, bPebAHism, bPebADisableNanite) || !bPebAHism) MeshPebA = nullptr;
	bool bPebBHism = false, bPebBDisableNanite = false;
	if (!VerifyNmMeshMaterials(MeshPebB, bPebBHism, bPebBDisableNanite) || !bPebBHism) MeshPebB = nullptr;

	struct FDrivewayBandSample
	{
		double FZ = 0.0;
		double MinX = 0.0;
		double MaxX = 0.0;
	};
	TArray<FDrivewayBandSample> DrivewaySamples;
	for (double FZ = 2044.0; FZ <= 2108.5; FZ += 3.2)
	{
		double MinHitX = 0.0, MaxHitX = 0.0;
		if (!ScanPavementBounds(FZ, 7986.0, 8018.0, MinHitX, MaxHitX)) continue;
		const double WidthM = MaxHitX - MinHitX;
		if (WidthM < 2.5 || WidthM > 24.0) continue;
		DrivewaySamples.Add({ FZ, MinHitX, MaxHitX });
	}

	struct FSurfaceDecalStyle
	{
		UTexture* BC = nullptr;
		UTexture* N = nullptr;
		UTexture* ORH = nullptr;
		float SpanM = 2.4f;
		double FadeFrac = 0.48;
		double TearFrac = 0.42;
		float TearSpan = 0.85f;
		FLinearColor Tint = FLinearColor(1.f, 1.f, 1.f, 1.f);
		float Opacity = 0.8f;
		float NormalStrength = 1.0f;
		float AOStrength = 0.85f;
		float RoughScale = 1.0f;
		float RoughAdd = 0.06f;
		int32 SortOrder = -6;
		bool bProjectUp = false;
		float DepthCm = 40.f;
	};
	const FSurfaceDecalStyle GravelStyle{
		TexGravelBC, TexGravelN, TexGravelORH, 2.0f, 0.44, 0.36, 0.85f,
		FLinearColor(1.12f, 0.93f, 0.74f, 1.f), 0.86f, 1.35f, 1.0f, 1.0f, 0.08f, -6, false, 40.f
	};
	const FSurfaceDecalStyle ConcreteApronStyle{
		TexConcreteBC, TexConcreteN, TexConcreteORH, 3.0f, 0.16, 0.08, 0.75f,
		FLinearColor(1.16f, 1.09f, 0.98f, 1.f), 0.90f, 1.25f, 1.0f, 1.0f, 0.08f, -8, false, 40.f
	};
	const FSurfaceDecalStyle WornAsphaltStyle{
		TexConcreteBC, TexConcreteN, TexConcreteORH, 3.0f, 0.24, 0.18, 0.80f,
		FLinearColor(1.04f, 1.00f, 0.94f, 1.f), 0.68f, 1.20f, 0.95f, 1.0f, 0.14f, -7, false, 40.f
	};
	const FSurfaceDecalStyle AsphaltCrackStyle{
		TexCrackedBC, TexCrackedN, TexCrackedORH, 1.8f, 0.35, 0.22, 0.70f,
		FLinearColor(0.38f, 0.35f, 0.32f, 1.f), 0.38f, 1.15f, 0.95f, 1.0f, 0.10f, -6, false, 40.f
	};

	int32 DrivewayDecalCount = 0;
	int32 ForecourtApronCount = 0;
	int32 MacroOverlayCount = 0;
	auto PlaceSurfaceDecal = [&](const FString& CompName, const FVector& SurfPt, double RadiusAlongM, double RadiusAcrossM,
		double TangentDX, double TangentDZ, const FSurfaceDecalStyle& Style, float OpacityOverride = -1.f) -> bool
	{
		if (!IsValid(MatFabSurfaceDecal) || !IsValid(Style.BC) || !IsValid(Style.N) || !IsValid(Style.ORH)) return false;
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(MatFabSurfaceDecal, Host);
		if (!IsValid(Mid)) return false;

		const double MinR = FMath::Min(RadiusAlongM, RadiusAcrossM);
		const double FadeM = Style.FadeFrac * MinR;
		const double TearM = Style.TearFrac * MinR;
		const double WorldXm = SurfPt.X * 0.01;
		const double WorldYm = SurfPt.Y * 0.01;
		const double Ox = FMath::FloorToDouble(WorldXm / Style.SpanM) * Style.SpanM;
		const double Oy = FMath::FloorToDouble(WorldYm / Style.SpanM) * Style.SpanM;
		const FVector DirUE = FuelFrame.TransformVector(S47Three::DirToUE(FVector(TangentDX, 0.0, TangentDZ)));
		const double TurnRad = FMath::Atan2(DirUE.Y, DirUE.X);

		Mid->SetTextureParameterValue(TEXT("BaseColor"), Style.BC);
		Mid->SetTextureParameterValue(TEXT("Normal"), Style.N);
		Mid->SetTextureParameterValue(TEXT("ORH"), Style.ORH);
		Mid->SetVectorParameterValue(TEXT("Origin"), FLinearColor(float(Ox), float(Oy), 0.f, 0.f));
		Mid->SetScalarParameterValue(TEXT("SpanM"), Style.SpanM);
		Mid->SetVectorParameterValue(TEXT("Region"), FLinearColor(float(WorldXm - Ox), float(WorldYm - Oy), float(RadiusAlongM), float(RadiusAcrossM)));
		Mid->SetScalarParameterValue(TEXT("Turn"), float(TurnRad));
		Mid->SetScalarParameterValue(TEXT("Fade"), float(FadeM));
		Mid->SetScalarParameterValue(TEXT("Tear"), float(TearM));
		Mid->SetScalarParameterValue(TEXT("TearSpan"), Style.TearSpan);
		Mid->SetVectorParameterValue(TEXT("Tint"), Style.Tint);
		Mid->SetScalarParameterValue(TEXT("Opacity"), OpacityOverride >= 0.f ? OpacityOverride : Style.Opacity);
		Mid->SetScalarParameterValue(TEXT("NormalStrength"), Style.NormalStrength);
		Mid->SetScalarParameterValue(TEXT("AOStrength"), Style.AOStrength);
		Mid->SetScalarParameterValue(TEXT("RoughnessScale"), Style.RoughScale);
		Mid->SetScalarParameterValue(TEXT("RoughnessAdd"), Style.RoughAdd);

		const float HalfCm = float((FMath::Max(RadiusAlongM, RadiusAcrossM) + TearM + 0.12) * 100.0);
		UDecalComponent* DecalComp = NewObject<UDecalComponent>(Host, *CompName);
		DecalComp->SetMobility(EComponentMobility::Movable);
		DecalComp->SetDecalMaterial(Mid);
		DecalComp->DecalSize = FVector(Style.DepthCm, HalfCm, HalfCm);
		DecalComp->FadeScreenSize = 0.001f;
		DecalComp->SortOrder = Style.SortOrder;
		DecalComp->SetupAttachment(HostRoot);
		DecalComp->RegisterComponent();
		const FVector Offset = Style.bProjectUp ? FVector(0.0, 0.0, -4.0) : FVector(0.0, 0.0, 4.0);
		const FRotator Rot = Style.bProjectUp ? FRotator(90.f, 0.f, 0.f) : FRotator(-90.f, 0.f, 0.f);
		DecalComp->SetWorldLocationAndRotation(SurfPt + Offset, Rot);
		return true;
	};

	// Macro 1A: Weathered concrete forecourt apron (relies on T_Fab1126_ConcreteSlab's crisp expansion joints).
	struct FApronSpec { const TCHAR* Name; double FuelX; double FuelZ; double RadAlong; double RadAcross; float Opacity; double TangDX; double TangDZ; };
	static const FApronSpec ApronSpecs[] = {
		{ TEXT("PilotConcreteShopFront"),   7985.3, 2071.4, 5.2, 2.2, 0.90f, 0.0, 1.0 },
		{ TEXT("PilotConcreteShopOuter"),   7987.2, 2069.5, 4.5, 1.9, 0.86f, 0.0, 1.0 },
		{ TEXT("PilotConcreteServiceBay"),  7985.6, 2081.8, 5.2, 2.3, 0.90f, 0.0, 1.0 },
		{ TEXT("PilotConcretePumpIsland"),  7989.7, 2056.8, 7.6, 3.9, 0.82f, 0.0, 1.0 },
	};
	for (const FApronSpec& ASpec : ApronSpecs)
	{
		const FVector AProbe = FuelFrame.TransformPosition(S47Three::ToUE(ASpec.FuelX, 0.0, ASpec.FuelZ));
		FVector ASurf, ANorm;
		if (TraceWorldSurface(FVector2D(AProbe.X, AProbe.Y), ASurf, ANorm) &&
			PlaceSurfaceDecal(ASpec.Name, ASurf, ASpec.RadAlong, ASpec.RadAcross, ASpec.TangDX, ASpec.TangDZ, ConcreteApronStyle, ASpec.Opacity))
		{
			++ForecourtApronCount;
		}
	}

	// Macro 1B: Continuous sun-bleached worn & cracked asphalt wash along station driveway strips.
	for (int32 K = 0; K < DrivewaySamples.Num(); ++K)
	{
		const FDrivewayBandSample& S = DrivewaySamples[K];
		const int32 Prev = FMath::Max(0, K - 1);
		const int32 Next = FMath::Min(DrivewaySamples.Num() - 1, K + 1);
		const double TangDZ = FMath::Max(0.1, DrivewaySamples[Next].FZ - DrivewaySamples[Prev].FZ);
		const double MidX = 0.5 * (S.MinX + S.MaxX);
		const double TangDX = 0.5 * ((DrivewaySamples[Next].MinX + DrivewaySamples[Next].MaxX) - (DrivewaySamples[Prev].MinX + DrivewaySamples[Prev].MaxX));
		const double HalfW = 0.5 * (S.MaxX - S.MinX) + 0.15;
		const FVector WProbe = FuelFrame.TransformPosition(S47Three::ToUE(MidX, 0.0, S.FZ));
		FVector WSurf, WNorm;
		if (TraceWorldSurface(FVector2D(WProbe.X, WProbe.Y), WSurf, WNorm) &&
			PlaceSurfaceDecal(FString::Printf(TEXT("PilotWornAsphalt_%d"), K), WSurf, Rng.FRandRange(2.6, 3.2), HalfW, TangDX, TangDZ, WornAsphaltStyle))
		{
			++MacroOverlayCount;
		}
		if ((K % 3) == 0)
		{
			const FVector CProbe = FuelFrame.TransformPosition(S47Three::ToUE(MidX + Rng.FRandRange(-0.8, 0.8), 0.0, S.FZ + Rng.FRandRange(-1.0, 1.0)));
			FVector CSurf, CNorm;
			if (TraceWorldSurface(FVector2D(CProbe.X, CProbe.Y), CSurf, CNorm) &&
				PlaceSurfaceDecal(FString::Printf(TEXT("PilotAsphaltCrack_%d"), K), CSurf, Rng.FRandRange(1.4, 2.2), Rng.FRandRange(1.1, 1.7),
					Rng.FRandRange(-1.0, 1.0), Rng.FRandRange(-1.0, 1.0), AsphaltCrackStyle))
			{
				++MacroOverlayCount;
			}
		}
	}

	TArray<FTransform> DrivewayPebblesA, DrivewayPebblesB;
	auto PlaceDrivewayEdge = [&](int32 Idx, bool bEast, double EdgeFuelX, double FZ, double TangentDX, double TangentDZ)
	{
		const FVector ProbePt = FuelFrame.TransformPosition(S47Three::ToUE(EdgeFuelX, 0.0, FZ));
		FVector SurfPt, SurfNorm;
		if (!TraceWorldSurface(FVector2D(ProbePt.X, ProbePt.Y), SurfPt, SurfNorm)) return;

		const double AcrossRadius = bEast ? Rng.FRandRange(2.40, 3.20) : Rng.FRandRange(1.30, 1.85);
		if (PlaceSurfaceDecal(
			FString::Printf(TEXT("PilotDecalDrivewayGravel%s_%d"), bEast ? TEXT("E") : TEXT("W"), Idx),
			SurfPt, Rng.FRandRange(2.60, 3.30), AcrossRadius, TangentDX, TangentDZ, GravelStyle, bEast ? 0.86f : 0.78f))
		{
			++DrivewayDecalCount;
		}

		// Wide outer coarse-gravel transition across the east C3 foreground shoulder & between driveway and SERVICE bay.
		if (bEast && (Idx & 1) == 0)
		{
			for (const double OuterOff : { 2.8, 6.2 })
			{
				const FVector OuterProbe = FuelFrame.TransformPosition(S47Three::ToUE(EdgeFuelX + OuterOff, 0.0, FZ));
				FVector OuterSurf, OuterNorm;
				if (!TraceWorldSurface(FVector2D(OuterProbe.X, OuterProbe.Y), OuterSurf, OuterNorm)) continue;
				if (NearRoadBand(OuterSurf, 120.0)) continue;
				if (PlaceSurfaceDecal(
						FString::Printf(TEXT("PilotDecalOuterGravel_%d_%d"), Idx, int32(OuterOff * 10)),
						OuterSurf, Rng.FRandRange(3.8, 4.8), Rng.FRandRange(2.8, 3.8), TangentDX, TangentDZ, GravelStyle, Rng.FRandRange(0.80f, 0.90f)))
				{
					++DrivewayDecalCount;
				}
			}
		}

		// Dense natural NM sandstone pebble clusters (~75% of edge samples) framing asphalt/gravel transition.
		// Note: SM_Fab1116_PileRock Z = -1.29..30.50 cm, SM_Fab1116_ClusterRock Z = -1.52..68.96 cm.
		if (Rng.FRand() < 0.75)
		{
			const FVector2D Tang2D(TangentDX, TangentDZ);
			const FVector2D TangDir = Tang2D.IsNearlyZero(0.001) ? FVector2D(0.0, 1.0) : Tang2D.GetSafeNormal();
			const FVector2D PerpDir(-TangDir.Y, TangDir.X);
			const double OutSignX = bEast ? 1.0 : -1.0;
			const double ClusterAlong = Rng.FRandRange(-1.15, 1.15);
			const double ClusterAcross = Rng.FRandRange(0.25, bEast ? 1.25 : 0.75) * OutSignX;
			const int32 PebN = Rng.RandRange(2, 4);
			for (int32 P = 0; P < PebN; ++P)
			{
				const double AlongOff = ClusterAlong + Rng.FRandRange(-0.65, 0.65);
				const double AcrossOff = ClusterAcross + Rng.FRandRange(-0.25, 0.45) * OutSignX;
				const double PX = EdgeFuelX + TangDir.X * AlongOff + AcrossOff;
				const double PZ = FZ + TangDir.Y * AlongOff + PerpDir.Y * Rng.FRandRange(-0.25, 0.25);
				const FVector PebProbe = FuelFrame.TransformPosition(S47Three::ToUE(PX, 0.0, PZ));
				FVector PebSurf, PebNorm;
				if (!TraceWorldSurface(FVector2D(PebProbe.X, PebProbe.Y), PebSurf, PebNorm)) continue;
				if (NearRoadBand(PebSurf, 55.0)) continue;
				const bool bUseA = IsValid(MeshPebA) && (!IsValid(MeshPebB) || ((Idx + P) & 1) == 0);
				if (!bUseA && !IsValid(MeshPebB)) continue;
				const double StoneScale = bUseA ? Rng.FRandRange(0.24, 0.40) : Rng.FRandRange(0.15, 0.26);
				const double EmbedCm = bUseA ? 2.0 : 3.2;
				const FVector TiltedUp = FMath::Lerp(FVector::UpVector, PebNorm, 0.75).GetSafeNormal();
				const FQuat SlopeQuat = FQuat::FindBetweenNormals(FVector::UpVector, TiltedUp);
				const FQuat PebYaw(FVector::UpVector, FMath::DegreesToRadians(Rng.FRandRange(0.0, 360.0)));
				const FTransform PebT(SlopeQuat * PebYaw, PebSurf - FVector(0.0, 0.0, EmbedCm), FVector(StoneScale));
				if (bUseA) DrivewayPebblesA.Add(PebT);
				else DrivewayPebblesB.Add(PebT);
			}
		}
	};

	for (int32 K = 0; K < DrivewaySamples.Num(); ++K)
	{
		const int32 Prev = FMath::Max(0, K - 1);
		const int32 Next = FMath::Min(DrivewaySamples.Num() - 1, K + 1);
		const double TangentDZ = FMath::Max(0.1, DrivewaySamples[Next].FZ - DrivewaySamples[Prev].FZ);
		const FDrivewayBandSample& S = DrivewaySamples[K];

		if (S.MaxX < 8017.75)
		{
			const double TangentDX = DrivewaySamples[Next].MaxX - DrivewaySamples[Prev].MaxX;
			PlaceDrivewayEdge(K, true, S.MaxX - 0.15, S.FZ, TangentDX, TangentDZ);
		}
		if (!(S.MinX < 7992.0 && S.FZ >= 2048.0 && S.FZ <= 2070.0))
		{
			const double TangentDX = DrivewaySamples[Next].MinX - DrivewaySamples[Prev].MinX;
			PlaceDrivewayEdge(K, false, S.MinX + 0.15, S.FZ, TangentDX, TangentDZ);
		}
	}

	// Dense coarse foreground pebbles across the east gravel shoulder in C3 (strictly outside pavement).
	if (!DrivewaySamples.IsEmpty() && (IsValid(MeshPebA) || IsValid(MeshPebB)))
	{
		for (int32 K = 0; K < 220; ++K)
		{
			const double FZ = Rng.FRandRange(2042.0, 2104.0);
			double BestEdgeX = 8001.5;
			double BestDz = 1e9;
			for (const FDrivewayBandSample& DS : DrivewaySamples)
			{
				const double Dz = FMath::Abs(DS.FZ - FZ);
				if (Dz < BestDz) { BestDz = Dz; BestEdgeX = DS.MaxX; }
			}
			const double PX = BestEdgeX + Rng.FRandRange(0.5, 11.5);
			const FVector PebProbe = FuelFrame.TransformPosition(S47Three::ToUE(PX, 0.0, FZ));
			bool bInSite = false;
			for (const FBox& B : SiteBoxes)
			{
				if (PebProbe.X >= B.Min.X && PebProbe.X <= B.Max.X && PebProbe.Y >= B.Min.Y && PebProbe.Y <= B.Max.Y) { bInSite = true; break; }
			}
			if (bInSite) continue;
			FVector PebSurf, PebNorm;
			if (!TraceWorldSurface(FVector2D(PebProbe.X, PebProbe.Y), PebSurf, PebNorm)) continue;
			if (NearRoadBand(PebSurf, 55.0)) continue;
			const bool bUseA = IsValid(MeshPebA) && (!IsValid(MeshPebB) || (K & 1) == 0);
			if (!bUseA && !IsValid(MeshPebB)) continue;
			const double StoneScale = bUseA ? Rng.FRandRange(0.11, 0.24) : Rng.FRandRange(0.08, 0.17);
			const double EmbedCm = bUseA ? 2.6 : 4.0;
			const FVector TiltedUp = FMath::Lerp(FVector::UpVector, PebNorm, 0.75).GetSafeNormal();
			const FQuat SlopeQuat = FQuat::FindBetweenNormals(FVector::UpVector, TiltedUp);
			const FQuat PebYaw(FVector::UpVector, FMath::DegreesToRadians(Rng.FRandRange(0.0, 360.0)));
			const FTransform PebT(SlopeQuat * PebYaw, PebSurf - FVector(0.0, 0.0, EmbedCm), FVector(StoneScale));
			if (bUseA) DrivewayPebblesA.Add(PebT);
			else DrivewayPebblesB.Add(PebT);
		}
	}

	// Extra gravel blends at exact MESA sign base, south pump-island, shop forecourt/north wall, C5 edge & bay shoulder.
	struct FExtraGravelSpec { const TCHAR* Name; double FuelX; double FuelZ; double RadAlong; double RadAcross; float Opacity; double TangDX; double TangDZ; };
	static const FExtraGravelSpec ExtraGravelSpecs[] = {
		{ TEXT("PilotDecalMesaSignGravel"),      7993.15, 2042.00, 2.40, 1.95, 0.90f, 0.0, 1.0 },
		{ TEXT("PilotDecalSouthIslandGravel"),   7990.80, 2064.20, 2.25, 1.45, 0.88f, 0.0, 1.0 },
		{ TEXT("PilotDecalShopApproachGravel"),  7986.20, 2069.20, 2.60, 1.80, 0.64f, 0.0, 1.0 },
		{ TEXT("PilotDecalShopFrontGravel"),     7984.80, 2074.50, 2.40, 1.60, 0.60f, 0.0, 1.0 },
		{ TEXT("PilotDecalServiceShoulder"),     7987.00, 2087.00, 5.50, 2.20, 0.82f, 0.0, 1.0 },
		{ TEXT("PilotDecalC5PlainsEdge"),        7996.40, 2045.80, 2.80, 1.60, 0.85f, 0.0, 1.0 },
		{ TEXT("PilotDecalShopNorthWallGravel"), 7979.80, 2065.35, 3.10, 1.15, 0.74f, 1.0, 0.0 },
	};
	for (const FExtraGravelSpec& ESpec : ExtraGravelSpecs)
	{
		const FVector EProbe = FuelFrame.TransformPosition(S47Three::ToUE(ESpec.FuelX, 0.0, ESpec.FuelZ));
		FVector ESurf, ENorm;
		if (TraceWorldSurface(FVector2D(EProbe.X, EProbe.Y), ESurf, ENorm) &&
			PlaceSurfaceDecal(ESpec.Name, ESurf, ESpec.RadAlong, ESpec.RadAcross, ESpec.TangDX, ESpec.TangDZ, GravelStyle, ESpec.Opacity))
		{
			++DrivewayDecalCount;
		}
	}
	// Anchor MESA roadside sign pole base + discreet shop/north-wall/C5 shoulder stones (clear of walk lane X=7984.51, newspaper box, In1 & InWindows).
	if (IsValid(MeshPebA) || IsValid(MeshPebB))
	{
		auto AddAnchoredStone = [&](const FVector2D& Coords, bool bUseClusterMesh, double MinScale, double MaxScale, double EmbedCm)
		{
			const bool bCluster = bUseClusterMesh && IsValid(MeshPebB);
			if (!bCluster && !IsValid(MeshPebA)) return;
			const FVector SProbe = FuelFrame.TransformPosition(S47Three::ToUE(Coords.X, 0.0, Coords.Y));
			FVector SSurf, SNorm;
			if (!TraceWorldSurface(FVector2D(SProbe.X, SProbe.Y), SSurf, SNorm)) return;
			const FVector TiltedUp = FMath::Lerp(FVector::UpVector, SNorm, 0.75).GetSafeNormal();
			const FQuat SlopeQuat = FQuat::FindBetweenNormals(FVector::UpVector, TiltedUp);
			const FQuat YawQuat(FVector::UpVector, FMath::DegreesToRadians(Rng.FRandRange(0.0, 360.0)));
			const FTransform StoneT(SlopeQuat * YawQuat, SSurf - FVector(0.0, 0.0, EmbedCm), FVector(Rng.FRandRange(MinScale, MaxScale)));
			if (bCluster) DrivewayPebblesB.Add(StoneT);
			else DrivewayPebblesA.Add(StoneT);
		};
		static const FVector2D SignStoneCoords[] = { { 7992.45, 2042.35 }, { 7993.05, 2041.25 } };
		for (const FVector2D& SC : SignStoneCoords) AddAnchoredStone(SC, false, 0.28, 0.36, 1.4);
		// Tuck north-wall stones inside PilotDecalShopNorthWallGravel clear of YardBin (7979.64..7981.27, 2064.38..2065.36), newspaper box & north wall (Z=2065.95).
		static const FVector2D ShopAndC5StoneCoords[] = { { 7982.35, 2065.48 }, { 7978.40, 2065.25 }, { 7976.90, 2065.35 }, { 8000.40, 2046.60 } };
		static const bool ShopAndC5Cluster[] = { true, true, false, true };
		for (int32 SI = 0; SI < UE_ARRAY_COUNT(ShopAndC5StoneCoords); ++SI)
		{
			const bool bCluster = ShopAndC5Cluster[SI];
			AddAnchoredStone(ShopAndC5StoneCoords[SI], bCluster, bCluster ? 0.16 : 0.24, bCluster ? 0.22 : 0.30, bCluster ? 1.4 : 1.0);
		}
	}

	auto EmitPebbleHism = [&](UStaticMesh* PebMesh, bool bDisableNanite, const TCHAR* CompName, const TArray<FTransform>& Transforms)
	{
		if (!IsValid(PebMesh) || Transforms.IsEmpty()) return;
		UHierarchicalInstancedStaticMeshComponent* HismComp = NewObject<UHierarchicalInstancedStaticMeshComponent>(Host, CompName);
		HismComp->SetMobility(EComponentMobility::Movable);
		HismComp->SetStaticMesh(PebMesh);
		HismComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HismComp->SetCastShadow(true);
		if (bDisableNanite) HismComp->SetForceDisableNanite(true);
		HismComp->SetCullDistances(5300, 6500);
		HismComp->bAutoRebuildTreeOnInstanceChanges = false;
		HismComp->SetupAttachment(HostRoot);
		HismComp->RegisterComponent();
		for (const FTransform& InstXform : Transforms) HismComp->AddInstance(InstXform, true);
		HismComp->BuildTreeIfOutdated(false, true);
		++Components;
	};
	EmitPebbleHism(MeshPebA, bPebADisableNanite, TEXT("PilotDrivewayPebblesA"), DrivewayPebblesA);
	EmitPebbleHism(MeshPebB, bPebBDisableNanite, TEXT("PilotDrivewayPebblesB"), DrivewayPebblesB);
	UE_LOG(LogS47CalicheNature, Display, TEXT("S47: Caliche driveway gravel decals=%d rock_clusters_stones=%d"),
		DrivewayDecalCount, DrivewayPebblesA.Num() + DrivewayPebblesB.Num());

	// Bolke 5B (7B): 1986 New Mexico ranch barbed-wire fencing outside road corridor + weathered shoulder delineator posts.
	auto FindHighwayCenterX = [&](double FuelZ) -> double
	{
		double MinHitX = 0.0, MaxHitX = 0.0;
		return ScanPavementBounds(FuelZ, 8005.0, 8055.0, MinHitX, MaxHitX) ? 0.5 * (MinHitX + MaxHitX) : 8028.3;
	};

	auto EmitRoadsideBatch = [&](UStaticMesh* MeshPtr, bool bUseHism, bool bDisableNanite, const TCHAR* CompName,
		const TCHAR* FallbackPrefix, int32 CullMetres, const TArray<FTransform>& Transforms) -> int32
	{
		if (!IsValid(MeshPtr) || Transforms.IsEmpty()) return 0;
		if (bUseHism)
		{
			UHierarchicalInstancedStaticMeshComponent* HismComp = NewObject<UHierarchicalInstancedStaticMeshComponent>(Host, CompName);
			HismComp->SetMobility(EComponentMobility::Movable);
			HismComp->SetStaticMesh(MeshPtr);
			HismComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			HismComp->SetCastShadow(true);
			if (bDisableNanite) HismComp->SetForceDisableNanite(true);
			const int32 CullCm = CullMetres * 100;
			HismComp->SetCullDistances(FMath::RoundToInt(CullCm * 0.82), CullCm);
			HismComp->bAutoRebuildTreeOnInstanceChanges = false;
			HismComp->SetupAttachment(HostRoot);
			HismComp->RegisterComponent();
			for (const FTransform& InstXform : Transforms) HismComp->AddInstance(InstXform, true);
			HismComp->BuildTreeIfOutdated(false, true);
			++Components;
			return Transforms.Num();
		}
		int32 Placed = 0;
		for (int32 Idx = 0; Idx < Transforms.Num() && FallbackStaticBudget > 0; ++Idx)
		{
			UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(Host, *FString::Printf(TEXT("%s_%d"), FallbackPrefix, Idx));
			MeshComp->SetMobility(EComponentMobility::Movable);
			MeshComp->SetStaticMesh(MeshPtr);
			MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MeshComp->SetCastShadow(true);
			if (bDisableNanite) MeshComp->SetForceDisableNanite(true);
			MeshComp->SetCachedMaxDrawDistance(float(CullMetres * 100));
			MeshComp->SetupAttachment(HostRoot);
			MeshComp->RegisterComponent();
			MeshComp->SetWorldTransform(Transforms[Idx]);
			--FallbackStaticBudget;
			++Placed;
		}
		return Placed;
	};

	int32 FenceSpanCount = 0;
	int32 RoadsidePostCount = 0;
	UStaticMesh* SpanMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Lived/Farmyard/SM_Yard_BarbedSpan.SM_Yard_BarbedSpan"));
	UStaticMesh* PostMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Lived/Farmyard/SM_Yard_FencePost.SM_Yard_FencePost"));
	bool bSpanHism = false, bSpanNoNanite = false;
	bool bPostHism = false, bPostNoNanite = false;
	const bool bSpanOk = VerifyNmMeshMaterials(SpanMesh, bSpanHism, bSpanNoNanite);
	const bool bPostOk = VerifyNmMeshMaterials(PostMesh, bPostHism, bPostNoNanite);
	FRandomStream FenceRng(19860702);

	TArray<FTransform> SpanTransforms;
	TArray<FTransform> PostTransforms;
	const FBox PostBBox = bPostOk ? PostMesh->GetBoundingBox() : FBox(ForceInit);
	const double PostMinZ = bPostOk ? PostBBox.Min.Z : 0.0;
	const double PostGroundZ = (PostMinZ < -15.0) ? 0.0 : PostMinZ;
	const double PostVisibleHeightCm = bPostOk ? FMath::Max(40.0, PostBBox.Max.Z - PostGroundZ) : 120.0;
	const FVector2D PostCenterXY = bPostOk ? FVector2D(PostBBox.GetCenter().X, PostBBox.GetCenter().Y) : FVector2D::ZeroVector;
	const double FencePostScale = FMath::Clamp(115.0 / PostVisibleHeightCm, 0.55, 1.45);
	const double DelineatorScale = FMath::Clamp(105.0 / PostVisibleHeightCm, 0.50, 1.35);

	auto MakePostTransform = [&](const FVector& GroundPt, const FRotator& Rot, double ScaleXY, double ScaleZ, double EmbedCm) -> FTransform
	{
		const FVector LocalPivot(PostCenterXY.X * ScaleXY, PostCenterXY.Y * ScaleXY, PostGroundZ * ScaleZ);
		const FVector WorldLoc = GroundPt - Rot.RotateVector(LocalPivot) - FVector(0.0, 0.0, EmbedCm);
		return FTransform(Rot, WorldLoc, FVector(ScaleXY, ScaleXY, ScaleZ));
	};

	if (bSpanOk)
	{
		const FBox SpanBBox = SpanMesh->GetBoundingBox();
		const FVector SpanSz = SpanBBox.GetSize();
		const bool bXLong = SpanSz.X >= SpanSz.Y;
		const double SpanMinLong = bXLong ? SpanBBox.Min.X : SpanBBox.Min.Y;
		const double SpanMaxLong = bXLong ? SpanBBox.Max.X : SpanBBox.Max.Y;
		const double SpanLenCm = (SpanMinLong > -15.0 && SpanMaxLong > 180.0) ? SpanMaxLong : FMath::Max(180.0, bXLong ? SpanSz.X : SpanSz.Y);
		const double SpanMinZ = SpanBBox.Min.Z;
		const double SpanGroundZ = (SpanMinZ < -15.0) ? 0.0 : SpanMinZ;
		const double SpanVisibleHeightCm = FMath::Max(40.0, SpanBBox.Max.Z - SpanGroundZ);
		const double SpanVertScale = FMath::Clamp(115.0 / SpanVisibleHeightCm, 0.65, 1.35);
		const double SpanStepM = SpanLenCm / 100.0;
		const FVector SpanCenter = SpanBBox.GetCenter();
		const double SpanCenterX = bXLong ? ((SpanMinLong > -15.0) ? 0.5 * SpanLenCm : SpanCenter.X) : SpanCenter.X;
		const double SpanCenterY = !bXLong ? ((SpanMinLong > -15.0) ? 0.5 * SpanLenCm : SpanCenter.Y) : SpanCenter.Y;

		for (const int32 SideSign : { 1, -1 })
		{
			const double OffsetM = SideSign > 0 ? 13.2 : -13.8;
			bool bHadPrevSpan = false;
			FVector PrevEndPt = FVector::ZeroVector;
			for (double FZ = 1860.0; FZ + SpanStepM <= 2220.0; FZ += SpanStepM)
			{
				const double Z1 = FZ + SpanStepM;
				if (SideSign < 0 && Z1 >= 2012.0 && FZ <= 2116.0)
				{
					if (bHadPrevSpan && bPostOk)
					{
						PostTransforms.Add(MakePostTransform(PrevEndPt,
							FRotator(0.f, float(FenceRng.FRandRange(0.0, 360.0)), float(FenceRng.FRandRange(-2.0, 2.0))),
							FencePostScale, FencePostScale, 8.0));
					}
					bHadPrevSpan = false;
					continue;
				}
				const double X0 = FindHighwayCenterX(FZ) + OffsetM;
				const double X1 = FindHighwayCenterX(Z1) + OffsetM;
				FVector PtA, PtB, PtMid, NormA, NormB, NormMid;
				const bool bValidPoints = CanPlaceAt(X0, FZ, PtA, NormA) && CanPlaceAt(X1, Z1, PtB, NormB) &&
					CanPlaceAt(0.5 * (X0 + X1), 0.5 * (FZ + Z1), PtMid, NormMid) &&
					!NearRoadBand(PtA, 620.0) && !NearRoadBand(PtB, 620.0) && !NearRoadBand(PtMid, 620.0) &&
					FMath::Abs(PtB.Z - PtA.Z) <= 55.0;
				const bool bWeatheredGap = FenceRng.FRand() < 0.08;
				if (!bValidPoints || bWeatheredGap)
				{
					if (bHadPrevSpan && bPostOk)
					{
						PostTransforms.Add(MakePostTransform(PrevEndPt,
							FRotator(0.f, float(FenceRng.FRandRange(0.0, 360.0)), float(FenceRng.FRandRange(-2.0, 2.0))),
							FencePostScale, FencePostScale, 8.0));
					}
					bHadPrevSpan = false;
					continue;
				}

				const FVector Delta = PtB - PtA;
				const double DistCm = Delta.Size();
				const double HorizCm = FVector2D(Delta.X, Delta.Y).Size();
				if (HorizCm < 50.0 || DistCm < 50.0) { bHadPrevSpan = false; continue; }
				const FVector DirUnit = Delta / DistCm;
				const FQuat BaseQuat = bXLong
					? FRotationMatrix::MakeFromXZ(DirUnit, FVector::UpVector).ToQuat()
					: FRotationMatrix::MakeFromYZ(DirUnit, FVector::UpVector).ToQuat();
				const double RollRad = FMath::DegreesToRadians(FenceRng.FRandRange(-2.0, 2.0));
				const FQuat SpanQuat = BaseQuat * FQuat(bXLong ? FVector::ForwardVector : FVector::RightVector, RollRad);
				const double LongScale = DistCm / SpanLenCm;
				const FVector SpanScale = bXLong ? FVector(LongScale, SpanVertScale, SpanVertScale) : FVector(SpanVertScale, LongScale, SpanVertScale);
				const FVector SpanPivot(SpanCenterX * SpanScale.X, SpanCenterY * SpanScale.Y, SpanGroundZ * SpanScale.Z);
				const FVector SpanLoc = 0.5 * (PtA + PtB) - SpanQuat.RotateVector(SpanPivot) - FVector(0.0, 0.0, 3.0);
				SpanTransforms.Add(FTransform(SpanQuat, SpanLoc, SpanScale));
				bHadPrevSpan = true;
				PrevEndPt = PtB;
			}
			if (bHadPrevSpan && bPostOk)
			{
				PostTransforms.Add(MakePostTransform(PrevEndPt,
					FRotator(0.f, float(FenceRng.FRandRange(0.0, 360.0)), float(FenceRng.FRandRange(-2.0, 2.0))),
					FencePostScale, FencePostScale, 8.0));
			}
		}
	}

	if (bPostOk)
	{
		for (double FZ = 1865.0; FZ <= 2215.0; FZ += 22.0)
		{
			const double CenterX = FindHighwayCenterX(FZ);
			for (const int32 SideSign : { 1, -1 })
			{
				if (SideSign < 0 && FZ >= 2025.0 && FZ <= 2106.0) continue;
				for (double DistM = 6.2; DistM <= 9.5; DistM += 0.5)
				{
					FVector PostPt, PostNorm;
					if (!CanPlaceAt(CenterX + SideSign * DistM, FZ, PostPt, PostNorm)) continue;
					if (NearRoadBand(PostPt, 210.0) || !NearRoadBand(PostPt, 460.0)) continue;
					const double LeanPitch = FenceRng.FRandRange(-2.2, 2.2);
					const double LeanRoll = FenceRng.FRandRange(-2.2, 2.2);
					const double PostYaw = FenceRng.FRandRange(0.0, 360.0);
					PostTransforms.Add(MakePostTransform(PostPt,
						FRotator(float(LeanPitch), float(PostYaw), float(LeanRoll)),
						DelineatorScale * 0.85, DelineatorScale, 12.0));
					break;
				}
			}
		}
	}

	FenceSpanCount = EmitRoadsideBatch(SpanMesh, bSpanHism, bSpanNoNanite, TEXT("PilotRanchFenceSpans"), TEXT("PilotRanchFenceSpan"), 260, SpanTransforms);
	RoadsidePostCount = EmitRoadsideBatch(PostMesh, bPostHism, bPostNoNanite, TEXT("PilotRoadsidePosts"), TEXT("PilotRoadsidePost"), 260, PostTransforms);

	// Macro 3B: Dry desert weeds along concrete apron joints, bay foundation, and outer concrete edges (clear of walk lane X=7984.51 & shop door Z=2066.5..2068.8).
	int32 JointWeedCount = 0;
	{
		UStaticMesh* WeedMeshA = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_Grass_A.SM_CN_Grass_A"));
		UStaticMesh* WeedMeshB = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/CalicheStreet/NatureVegetation/SM_CN_Grass_B.SM_CN_Grass_B"));
		bool bWAHism = false, bWANoNan = false, bWBHism = false, bWBNoNan = false;
		const bool bWAOk = VerifyNmMeshMaterials(WeedMeshA, bWAHism, bWANoNan);
		const bool bWBOk = VerifyNmMeshMaterials(WeedMeshB, bWBHism, bWBNoNan);
		static const FVector2D WeedCoords[] = {
			{ 7983.85, 2076.95 }, { 7983.92, 2078.40 }, { 7983.88, 2081.20 }, { 7983.90, 2084.60 },
			{ 7983.95, 2086.25 }, { 7983.95, 2065.70 }, { 7984.15, 2069.65 }, { 7984.10, 2073.40 },
			{ 7987.75, 2072.10 }, { 7987.95, 2075.80 }, { 7987.85, 2079.40 }, { 7988.10, 2083.10 },
			{ 7988.88, 2051.80 }, { 7990.62, 2051.85 },
		};
		TArray<FTransform> WeedsA, WeedsB;
		for (int32 WI = 0; WI < UE_ARRAY_COUNT(WeedCoords); ++WI)
		{
			const FVector WProbe = FuelFrame.TransformPosition(S47Three::ToUE(WeedCoords[WI].X, 0.0, WeedCoords[WI].Y));
			FVector WSurf, WNorm;
			if (!TraceWorldSurface(FVector2D(WProbe.X, WProbe.Y), WSurf, WNorm)) continue;
			const bool bPickA = bWAOk && (!bWBOk || (WI & 1) == 0);
			if (!bPickA && !bWBOk) continue;
			const double WScale = Rng.FRandRange(0.38, 0.62);
			const FQuat WQuat(FVector::UpVector, FMath::DegreesToRadians(Rng.FRandRange(0.0, 360.0)));
			const FTransform WT(WQuat, WSurf - FVector(0.0, 0.0, 2.0), FVector(WScale, WScale, WScale * Rng.FRandRange(0.85, 1.15)));
			if (bPickA) WeedsA.Add(WT);
			else WeedsB.Add(WT);
		}
		JointWeedCount += EmitRoadsideBatch(WeedMeshA, bWAHism, bWANoNan, TEXT("PilotJointWeedsA"), TEXT("PilotJointWeedA"), 120, WeedsA);
		JointWeedCount += EmitRoadsideBatch(WeedMeshB, bWBHism, bWBNoNan, TEXT("PilotJointWeedsB"), TEXT("PilotJointWeedB"), 120, WeedsB);

		// Low dry desert grass tufts across the east C3 gravel shoulder to blend stones naturally.
		if (!DrivewaySamples.IsEmpty())
		{
			TArray<FTransform> ShoulderGrassA, ShoulderGrassB;
			for (int32 GI = 0; GI < 65; ++GI)
			{
				const double GFZ = Rng.FRandRange(2046.0, 2098.0);
				double LocalEdgeX = 8001.5;
				double BestDz = 1e9;
				for (const FDrivewayBandSample& DS : DrivewaySamples)
				{
					const double Dz = FMath::Abs(DS.FZ - GFZ);
					if (Dz < BestDz) { BestDz = Dz; LocalEdgeX = DS.MaxX; }
				}
				const double GX = LocalEdgeX + Rng.FRandRange(1.8, 12.0);
				const FVector GProbe = FuelFrame.TransformPosition(S47Three::ToUE(GX, 0.0, GFZ));
				bool bInSite = false;
				for (const FBox& B : SiteBoxes)
				{
					if (GProbe.X >= B.Min.X && GProbe.X <= B.Max.X && GProbe.Y >= B.Min.Y && GProbe.Y <= B.Max.Y) { bInSite = true; break; }
				}
				if (bInSite) continue;
				FVector GSurf, GNorm;
				if (!TraceWorldSurface(FVector2D(GProbe.X, GProbe.Y), GSurf, GNorm)) continue;
				if (NearRoadBand(GSurf, 110.0)) continue;
				const bool bPickA = bWAOk && (!bWBOk || (GI & 1) == 0);
				if (!bPickA && !bWBOk) continue;
				const double GScale = Rng.FRandRange(0.65, 1.15);
				const FQuat GQuat(FVector::UpVector, FMath::DegreesToRadians(Rng.FRandRange(0.0, 360.0)));
				const FTransform GT(GQuat, GSurf - FVector(0.0, 0.0, 2.5), FVector(GScale, GScale, GScale * Rng.FRandRange(0.85, 1.15)));
				if (bPickA) ShoulderGrassA.Add(GT);
				else ShoulderGrassB.Add(GT);
			}
			JointWeedCount += EmitRoadsideBatch(WeedMeshA, bWAHism, bWANoNan, TEXT("PilotShoulderGrassA"), TEXT("PilotShoulderGrassA"), 140, ShoulderGrassA);
			JointWeedCount += EmitRoadsideBatch(WeedMeshB, bWBHism, bWBNoNan, TEXT("PilotShoulderGrassB"), TEXT("PilotShoulderGrassB"), 140, ShoulderGrassB);
		}
	}

	// Macro 4: Sharp stratified New Mexico sandstone mesa cliffs on elevated ridges north/northwest behind Caliche.
	int32 MesaCliffCount = 0;
	{
		struct FCliffSpec { const TCHAR* Name; const TCHAR* Path; double MinScale; double MaxScale; double OpenNx; double OpenNy; };
		static const FCliffSpec CliffSpecs[] = {
			{ TEXT("PilotMesaCliff02"), TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL02.SM_Fab1123_CliffXL02"), 1.8, 2.6,  0.0011, -0.5597 },
			{ TEXT("PilotMesaCliff14"), TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL14.SM_Fab1123_CliffXL14"), 1.4, 2.2,  0.0,     0.0    },
			{ TEXT("PilotMesaCliff06"), TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_CliffXL06.SM_Fab1123_CliffXL06"), 1.2, 2.0, -0.0007, -0.9997 },
		};
		auto TraceLandscapeWide = [World, BaseWorldZ](const FVector2D& WorldXY, FVector& OutPt, FVector& OutNorm) -> bool
		{
			TArray<FHitResult> Hits;
			const FVector Start(WorldXY.X, WorldXY.Y, BaseWorldZ + 25000.0);
			const FVector End(WorldXY.X, WorldXY.Y, BaseWorldZ - 8000.0);
			World->LineTraceMultiByObjectType(Hits, Start, End,
				FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(S47MesaRidgeTrace), true));
			const FHitResult* Land = nullptr;
			for (const FHitResult& H : Hits)
			{
				const AActor* Own = H.GetActor();
				if (!Own || H.bStartPenetrating) continue;
				const FName Cls = Own->GetClass()->GetFName();
				if (Cls == TEXT("Landscape") || Cls == TEXT("LandscapeStreamingProxy"))
				{
					if (!Land || H.ImpactPoint.Z > Land->ImpactPoint.Z) Land = &H;
				}
			}
			if (!Land) return false;
			OutPt = Land->ImpactPoint;
			OutNorm = Land->ImpactNormal.GetSafeNormal();
			return true;
		};

		TArray<FVector> PlacedCliffsUE;
		FRandomStream CliffRng(19860914);
		struct FLoadedCliff { const FCliffSpec* Spec = nullptr; UStaticMesh* Mesh = nullptr; bool bHism = false; bool bNoNan = false; TArray<FTransform> Xforms; };
		TArray<FLoadedCliff> LoadedCliffs;
		for (const FCliffSpec& CS : CliffSpecs)
		{
			UStaticMesh* CMesh = LoadObject<UStaticMesh>(nullptr, CS.Path);
			bool bH = false, bNN = false;
			if (VerifyNmMeshMaterials(CMesh, bH, bNN)) LoadedCliffs.Add({ &CS, CMesh, bH, bNN, {} });
		}
		if (!LoadedCliffs.IsEmpty())
		{
			for (int32 Try = 0; Try < 420 && PlacedCliffsUE.Num() < 16; ++Try)
			{
				const double FX = CliffRng.FRandRange(7480.0, 8160.0);
				const double FZ = CliffRng.FRandRange(1280.0, 1860.0);
				if (FMath::Abs(FX - 8028.0) < 130.0) continue;
				const FVector Probe = FuelFrame.TransformPosition(S47Three::ToUE(FX, 0.0, FZ));
				bool bSiteHit = false;
				for (const FBox& B : SiteBoxes)
				{
					if (Probe.X >= B.Min.X && Probe.X <= B.Max.X && Probe.Y >= B.Min.Y && Probe.Y <= B.Max.Y) { bSiteHit = true; break; }
				}
				if (bSiteHit) continue;
				FVector LandPt, LandNorm;
				if (!TraceLandscapeWide(FVector2D(Probe.X, Probe.Y), LandPt, LandNorm)) continue;
				if (LandPt.Z <= BaseWorldZ + 950.0) continue;
				bool bTooClose = false;
				for (const FVector& PrevPt : PlacedCliffsUE)
				{
					if (FVector2D::DistSquared(FVector2D(PrevPt.X, PrevPt.Y), FVector2D(LandPt.X, LandPt.Y)) < 11000.0 * 11000.0)
					{
						bTooClose = true;
						break;
					}
				}
				if (bTooClose) continue;

				FLoadedCliff& LC = LoadedCliffs[PlacedCliffsUE.Num() % LoadedCliffs.Num()];
				double YawDeg = CliffRng.FRandRange(0.0, 360.0);
				FVector PosX, NegX, PosY, NegY, DummyN;
				if ((FMath::Square(LC.Spec->OpenNx) + FMath::Square(LC.Spec->OpenNy) >= 0.09) &&
					TraceLandscapeWide(FVector2D(LandPt.X + 800.0, LandPt.Y), PosX, DummyN) &&
					TraceLandscapeWide(FVector2D(LandPt.X - 800.0, LandPt.Y), NegX, DummyN) &&
					TraceLandscapeWide(FVector2D(LandPt.X, LandPt.Y + 800.0), PosY, DummyN) &&
					TraceLandscapeWide(FVector2D(LandPt.X, LandPt.Y - 800.0), NegY, DummyN))
				{
					const double Gx = PosX.Z - NegX.Z;
					const double Gy = PosY.Z - NegY.Z;
					if (Gx * Gx + Gy * Gy >= 100.0)
					{
						YawDeg = FMath::RadiansToDegrees(FMath::Atan2(Gy, Gx) - FMath::Atan2(LC.Spec->OpenNy, LC.Spec->OpenNx)) + CliffRng.FRandRange(-14.0, 14.0);
					}
				}
				const double Scale = CliffRng.FRandRange(LC.Spec->MinScale, LC.Spec->MaxScale);
				const FBox RotBox = LC.Mesh->GetBoundingBox().TransformBy(FTransform(FRotator(0.f, float(YawDeg), 0.f), FVector::ZeroVector, FVector(Scale)));
				const double FootXs[3] = { RotBox.Min.X, 0.5 * (RotBox.Min.X + RotBox.Max.X), RotBox.Max.X };
				const double FootYs[3] = { RotBox.Min.Y, 0.5 * (RotBox.Min.Y + RotBox.Max.Y), RotBox.Max.Y };
				double LowestZ = 1e30;
				bool bFootValid = true;
				for (const double DX : FootXs)
				{
					for (const double DY : FootYs)
					{
						FVector SubPt, SubN;
						if (!TraceLandscapeWide(FVector2D(LandPt.X + DX, LandPt.Y + DY), SubPt, SubN))
						{
							bFootValid = false;
							break;
						}
						LowestZ = FMath::Min(LowestZ, SubPt.Z);
					}
					if (!bFootValid) break;
				}
				if (!bFootValid) continue;
				const double PlacedZ = LowestZ - RotBox.Min.Z - 0.18 * RotBox.GetSize().Z;
				LC.Xforms.Add(FTransform(FRotator(0.f, float(YawDeg), 0.f), FVector(LandPt.X, LandPt.Y, PlacedZ), FVector(Scale)));
				PlacedCliffsUE.Add(LandPt);
			}
			for (const FLoadedCliff& LC : LoadedCliffs)
			{
				MesaCliffCount += EmitRoadsideBatch(LC.Mesh, LC.bHism, LC.bNoNan, LC.Spec->Name, LC.Spec->Name, 2400, LC.Xforms);
			}
		}
	}

	// Macro 5: Exterior stucco foundation wear along +X shop/bay walls (shallow depth to prevent interior bleed) + canopy soffit grime.
	int32 ExteriorWearCount = 0;
	if (IsValid(MatEwWallBase))
	{
		static const double WallSpotsZ[] = { 2070.3, 2071.8, 2074.4, 2077.5, 2085.2 };
		for (int32 WI = 0; WI < UE_ARRAY_COUNT(WallSpotsZ); ++WI)
		{
			const double WZ = WallSpotsZ[WI];
			const FVector TraceFrom = FuelFrame.TransformPosition(S47Three::ToUE(7985.2, 5.65, WZ));
			const FVector TraceTo = FuelFrame.TransformPosition(S47Three::ToUE(7982.0, 5.65, WZ));
			TArray<FHitResult> WallHits;
			FCollisionQueryParams WallParams(SCENE_QUERY_STAT(S47CalicheWallWear), true);
			WallParams.AddIgnoredActor(Host);
			World->LineTraceMultiByObjectType(WallHits, TraceFrom, TraceTo, FCollisionObjectQueryParams(ECC_WorldStatic), WallParams);
			const FHitResult* WallHit = nullptr;
			for (const FHitResult& H : WallHits)
			{
				if (H.bStartPenetrating || !Cast<UStaticMeshComponent>(H.GetComponent())) continue;
				if (H.ImpactNormal.X > 0.70) { WallHit = &H; break; }
			}
			if (!WallHit) continue;
			FVector FootPt, FootNorm;
			if (!TraceWorldSurface(FVector2D(WallHit->ImpactPoint.X + WallHit->ImpactNormal.X * 22.0, WallHit->ImpactPoint.Y + WallHit->ImpactNormal.Y * 22.0), FootPt, FootNorm))
			{
				FootPt.Z = BaseWorldZ + 545.0;
			}
			UMaterialInstanceDynamic* WallMid = UMaterialInstanceDynamic::Create(MatEwWallBase, Host);
			if (!IsValid(WallMid)) continue;
			WallMid->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.66f, 0.52f, 0.40f, 1.f));
			WallMid->SetScalarParameterValue(TEXT("Opacity"), 0.42f);
			UDecalComponent* WallDecal = NewObject<UDecalComponent>(Host, *FString::Printf(TEXT("PilotExteriorWallWear_%d"), WI));
			WallDecal->SetMobility(EComponentMobility::Movable);
			WallDecal->SetDecalMaterial(WallMid);
			WallDecal->DecalSize = FVector(14.f, 26.f, 125.f);
			WallDecal->FadeScreenSize = 0.001f;
			WallDecal->SortOrder = -6;
			WallDecal->SetupAttachment(HostRoot);
			WallDecal->RegisterComponent();
			const float YawIntoWall = float((-WallHit->ImpactNormal).Rotation().Yaw);
			WallDecal->SetWorldLocationAndRotation(FVector(WallHit->ImpactPoint.X, WallHit->ImpactPoint.Y, FootPt.Z + 22.0), FRotator(0.f, YawIntoWall, 90.f));
			++ExteriorWearCount;
		}
	}
	{
		const FSurfaceDecalStyle CanopySoffitStyle{
			TexStuccoBC, TexStuccoN, TexStuccoORH, 2.4f, 0.55, 0.35, 0.80f,
			FLinearColor(0.48f, 0.45f, 0.41f, 1.f), 0.30f, 1.0f, 0.90f, 1.0f, 0.12f, -6, true, 12.f
		};
		static const FVector2D CanopyPts[] = { { 7989.7, 2052.5 }, { 7989.7, 2059.5 } };
		for (int32 CI = 0; CI < UE_ARRAY_COUNT(CanopyPts); ++CI)
		{
			const FVector UpStart = FuelFrame.TransformPosition(S47Three::ToUE(CanopyPts[CI].X, 5.20, CanopyPts[CI].Y));
			const FVector UpEnd = FuelFrame.TransformPosition(S47Three::ToUE(CanopyPts[CI].X, 10.50, CanopyPts[CI].Y));
			TArray<FHitResult> UpHits;
			FCollisionQueryParams UpParams(SCENE_QUERY_STAT(S47CalicheCanopyWear), true);
			UpParams.AddIgnoredActor(Host);
			World->LineTraceMultiByObjectType(UpHits, UpStart, UpEnd, FCollisionObjectQueryParams(ECC_WorldStatic), UpParams);
			const FHitResult* RoofHit = nullptr;
			for (const FHitResult& H : UpHits)
			{
				if (H.bStartPenetrating || !H.GetComponent()) continue;
				if (H.ImpactNormal.Z < -0.70) { RoofHit = &H; break; }
			}
			if (RoofHit && PlaceSurfaceDecal(FString::Printf(TEXT("PilotCanopySoffitWear_%d"), CI),
				RoofHit->ImpactPoint, 4.6, 3.2, 0.0, 1.0, CanopySoffitStyle))
			{
				++ExteriorWearCount;
			}
		}
	}

	UE_LOG(LogS47CalicheNature, Display, TEXT("S47: pilot nature ready in Caliche_E: %d scrub HISM + %d NM rock/cactus HISM + %d NM fallback static + %d bay props + %d decals + %d apron/joint + %d macro asphalt/crack + %d fence spans + %d posts + %d joint weeds + %d mesa cliffs + %d wall/canopy wear (%d HISM comps) around FuelFrame=(%.0f,%.0f,%.0f)"),
		Total, NmHismCount, NmStaticFallbackCount, StoryPropCount, DecalCount, ForecourtApronCount, MacroOverlayCount, FenceSpanCount, RoadsidePostCount, JointWeedCount, MesaCliffCount, ExteriorWearCount, Components, FuelFrame.GetLocation().X, FuelFrame.GetLocation().Y, FuelFrame.GetLocation().Z);

	// Bolke 5A: SARO yard & north-window desert view (a01, a02, d08, l15, l16) in Caliche_E.
	// Spawns a separate SARO-local host actor so RebaseOrigin shifts it accurately with Landscape.
	FTransform SaroFrame;
	if (!S47CountyMap::FindLayerTransform(World, S47CountyMap::Saro, SaroFrame)) return;

	// Collect SARO field gravel zones (fSpine, fRow*, fSpur:*) and driveway spurs so no desert plants block array tracks.
	TArray<FS47Rect> SaroFieldZones;
	if (const TPair<TArray<FS47Rect>, TArray<FS47Rect>>* SaroWalkPair = Walks.Find(TEXT("saro")))
	{
		for (const FS47Rect& Zone : SaroWalkPair->Key)
		{
			if (Zone.Id == TEXT("fSpine") || Zone.Id.StartsWith(TEXT("fRow")) || Zone.Id.StartsWith(TEXT("fSpur:")) || Zone.Id.StartsWith(TEXT("fApron:")))
			{
				SaroFieldZones.Add(Zone);
			}
		}
	}

	const double SaroBaseZ = SaroFrame.GetLocation().Z;
	auto TraceSaroLandOnly = [World, SaroBaseZ](const FVector2D& WorldXY, FVector& OutPoint, FVector& OutNormal) -> bool
	{
		TArray<FHitResult> Hits;
		const FVector Start(WorldXY.X, WorldXY.Y, SaroBaseZ + 8000.0);
		const FVector End(WorldXY.X, WorldXY.Y, SaroBaseZ - 8000.0);
		World->LineTraceMultiByObjectType(Hits, Start, End,
			FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(S47SaroPilotNature), true));
		const FHitResult* Land = nullptr;
		double HighestNonLandZ = -TNumericLimits<double>::Max();
		for (const FHitResult& Hit : Hits)
		{
			const AActor* Owner = Hit.GetActor();
			if (!Owner || Hit.bStartPenetrating) continue;
			const FName Cls = Owner->GetClass()->GetFName();
			if (Cls == TEXT("Landscape") || Cls == TEXT("LandscapeStreamingProxy"))
			{
				if (!Land || Hit.ImpactPoint.Z > Land->ImpactPoint.Z) Land = &Hit;
			}
			else
			{
				HighestNonLandZ = FMath::Max(HighestNonLandZ, Hit.ImpactPoint.Z);
			}
		}
		if (!Land || Land->ImpactNormal.Z < 0.88) return false;
		if (HighestNonLandZ > Land->ImpactPoint.Z - 120.0 && HighestNonLandZ < Land->ImpactPoint.Z + 900.0) return false;
		OutPoint = Land->ImpactPoint;
		OutNormal = Land->ImpactNormal.GetSafeNormal();
		return true;
	};

	auto CanPlaceAtSaro = [&](double SaroX, double SaroZ, double RoadMarginCm, double DishPadCm, bool bClearFence, FVector& OutPoint, FVector& OutNormal) -> bool
	{
		// Keep SARO operations building, north concrete apron/walks (Z>=-11.2), south courtyard/walks, asphalt lot, and driveway approaches clear.
		if (SaroX >= -22.5 && SaroX <= 44.5 && SaroZ >= -7.4 && SaroZ <= 28.5) return false;
		if (SaroX >= -18.0 && SaroX <= 16.0 && SaroZ >= -11.2 && SaroZ <= -7.4) return false;
		if (S47SaroSurfaces::OnAsphalt(SaroX, SaroZ)) return false;
		// Keep north array gate paved path (X=-3.2..1.2) and north service walkway/steps (X=5.0..13.8) completely clear.
		if (SaroZ >= -21.5 && SaroZ <= -7.4 && ((SaroX >= -3.2 && SaroX <= 1.2) || (SaroX >= 5.0 && SaroX <= 13.8))) return false;
		// Keep north (Z=-20), east (X=46.5), and south (Z=34.5) fences clear with generous post clearance.
		const double FencePadM = bClearFence ? 1.85 : 0.90;
		if (FMath::Abs(SaroZ - (-20.0)) < FencePadM) return false;
		if (SaroZ >= -20.5 && SaroZ <= 35.0 && FMath::Abs(SaroX - 46.5) < FencePadM) return false;
		if (SaroX >= -19.0 && SaroX <= 47.0 && FMath::Abs(SaroZ - 34.5) < FencePadM) return false;
		// Keep array gravel tracks (fSpine, fRow*, fSpur:*) clear with margin.
		const double TrackPadM = bClearFence ? 0.90 : 0.35;
		for (const FS47Rect& Zone : SaroFieldZones)
		{
			if (SaroX >= Zone.MinX - TrackPadM && SaroX <= Zone.MaxX + TrackPadM &&
				SaroZ >= Zone.MinZ - TrackPadM && SaroZ <= Zone.MaxZ + TrackPadM) return false;
		}
		if (SaroZ < -20.0 && FMath::Abs(SaroX + 1.0) < 1.8 + TrackPadM) return false;

		for (int32 DI = 0; DI < Dishes.Num(); ++DI)
		{
			const double DistM = FMath::Sqrt(FMath::Square(SaroX - Dishes[DI].X) + FMath::Square(SaroZ - Dishes[DI].Z));
			const double ClearM = FMath::Max(9.0, Dishes[DI].Scale * 9.0) + DishPadCm / 100.0;
			if (DistM < ClearM) return false;
		}

		const FVector ProbeWorld = SaroFrame.TransformPosition(S47Three::ToUE(SaroX, 0.0, SaroZ));
		FVector LandPt, LandNorm;
		if (!TraceSaroLandOnly(FVector2D(ProbeWorld.X, ProbeWorld.Y), LandPt, LandNorm)) return false;
		if (NearRoadBand(LandPt, RoadMarginCm)) return false;

		static const FVector2D Offsets[4] = { {150.0, 0.0}, {-150.0, 0.0}, {0.0, 150.0}, {0.0, -150.0} };
		for (const FVector2D& Off : Offsets)
		{
			FVector SubPt, SubNorm;
			if (!TraceSaroLandOnly(FVector2D(LandPt.X + Off.X, LandPt.Y + Off.Y), SubPt, SubNorm) ||
				FMath::Abs(SubPt.Z - LandPt.Z) > 55.0) return false;
		}
		OutPoint = LandPt;
		OutNormal = LandNorm;
		return true;
	};

	TArray<FPilotBatch> SaroBatches;
	for (const FPilotBatch& SrcBatch : Batches)
	{
		SaroBatches.Add(FPilotBatch{ SrcBatch.Spec, SrcBatch.Mesh, {}, {} });
	}
	int32 SaroTotal = 0;
	constexpr int32 SaroTargetMax = 1450;
	FRandomStream SaroRng(19860429);

	auto TryAddSaroScrub = [&](double SaroX, double SaroZ, bool bLowOnly)
	{
		if (SaroTotal >= SaroTargetMax) return;
		const int32 BatchIdx = WeightedPool[SaroRng.RandRange(0, WeightedPool.Num() - 1)];
		FPilotBatch& Batch = SaroBatches[BatchIdx];
		if (Batch.Spec->bFarOnly) return;
		const FString IdStr(Batch.Spec->Id);
		if (bLowOnly && !IdStr.StartsWith(TEXT("Grass_")) && !IdStr.StartsWith(TEXT("Caliche_")) && !IdStr.StartsWith(TEXT("Sandstone_"))) return;

		FVector GroundPt, GroundNorm;
		if (!CanPlaceAtSaro(SaroX, SaroZ, FMath::Max(200.0, Batch.Spec->RoadMarginCm), 0.0, !bLowOnly, GroundPt, GroundNorm)) return;

		const double Scale = SaroRng.FRandRange(Batch.Spec->MinScale, Batch.Spec->MaxScale) * (bLowOnly ? 0.85 : 0.95);
		const double ZScale = Scale * SaroRng.FRandRange(0.88, 1.12);
		const FVector TiltedUp = FMath::Lerp(FVector::UpVector, GroundNorm, 0.45).GetSafeNormal();
		const FQuat SlopeQuat = FQuat::FindBetweenNormals(FVector::UpVector, TiltedUp);
		const FQuat YawQuat(FVector::UpVector, FMath::DegreesToRadians(SaroRng.FRandRange(0.0, 360.0)));
		const FVector PlacedLoc = GroundPt - FVector(0.0, 0.0, Batch.Spec->EmbedCm);
		const FTransform Xform(SlopeQuat * YawQuat, PlacedLoc, FVector(Scale, Scale, ZScale));
		if (IdStr == TEXT("Caliche_B") || IdStr == TEXT("Sandstone_A")) Batch.Tiny.Add(Xform);
		else Batch.Normal.Add(Xform);
		++SaroTotal;
	};

	// 1) North window foreground strip (between north concrete apron Z=-11.2 and array fence Z=-20).
	for (int32 K = 0; K < 520 && SaroTotal < SaroTargetMax; ++K)
	{
		const double SX = SaroRng.FRandRange(-18.5, 36.0);
		const double SZ = SaroRng.FRandRange(-18.0, -11.4);
		TryAddSaroScrub(SX, SZ, K % 4 != 0);
	}
	// 2) Array field desert scrub beyond fence (Z=-140..-21.5, preserving 9 m+ dish clearance).
	for (int32 K = 0; K < 1800 && SaroTotal < SaroTargetMax; ++K)
	{
		const double SX = SaroRng.FRandRange(-78.0, 78.0);
		const double SZ = SaroRng.FRandRange(-145.0, -21.5);
		TryAddSaroScrub(SX, SZ, false);
	}
	// 3) East/west yard perimeter flanks.
	for (int32 K = 0; K < 380 && SaroTotal < SaroTargetMax; ++K)
	{
		const bool bEast = (K % 2) == 0;
		const double SX = bEast ? SaroRng.FRandRange(43.5, 68.0) : SaroRng.FRandRange(-52.0, -31.0);
		const double SZ = SaroRng.FRandRange(-18.0, 36.0);
		TryAddSaroScrub(SX, SZ, false);
	}

	// Low-profile NM rocks & Cactus11 (never BranchCactus/saguaro) around SARO yard & array field.
	static const FNmFeatureSpec SaroNmSpecs[] = {
		{ TEXT("SaroCactus11"),    TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_Cactus11.SM_Fab1123_Cactus11"),       14, 220, 320.0, 0.72, 1.05,  7.0 },
		{ TEXT("SaroClusterRock"), TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_ClusterRock.SM_Fab1116_ClusterRock"), 16, 240, 260.0, 0.48, 0.85, 13.0 },
		{ TEXT("SaroPileRock"),    TEXT("/Game/Licensed/Fab20261116/Meshes/SM_Fab1116_PileRock.SM_Fab1116_PileRock"),       18, 220, 240.0, 0.42, 0.80, 10.0 },
	};
	TArray<FNmBatch> SaroNmBatches;
	for (const FNmFeatureSpec& NmSpec : SaroNmSpecs)
	{
		UStaticMesh* NmMesh = LoadObject<UStaticMesh>(nullptr, NmSpec.AssetPath);
		bool bSupportsHism = false;
		bool bDisableNanite = false;
		if (!VerifyNmMeshMaterials(NmMesh, bSupportsHism, bDisableNanite)) continue;
		FNmBatch NmBatch;
		NmBatch.Spec = &NmSpec;
		NmBatch.Mesh = NmMesh;
		NmBatch.bUseHism = bSupportsHism;
		NmBatch.bForceDisableNanite = bDisableNanite;
		const int32 MaxTries = NmSpec.TargetCount * 18;
		const bool bIsSaroCactus = FCString::Strcmp(NmSpec.Name, TEXT("SaroCactus11")) == 0;
		const bool bIsSaroPile = FCString::Strcmp(NmSpec.Name, TEXT("SaroPileRock")) == 0;
		for (int32 TryIdx = 0; TryIdx < MaxTries && NmBatch.Transforms.Num() < NmSpec.TargetCount; ++TryIdx)
		{
			const bool bForeSand = (bIsSaroCactus && NmBatch.Transforms.Num() < 4) || (bIsSaroPile && (TryIdx % 3 == 0));
			const bool bNearFenceNorth = bIsSaroCactus && !bForeSand && NmBatch.Transforms.Num() < 8;
			const double SX = bForeSand ? SaroRng.FRandRange(-13.5, -4.2)
				: bNearFenceNorth ? SaroRng.FRandRange(-16.0, 18.0)
				: SaroRng.FRandRange(-68.0, 68.0);
			const double SZ = bForeSand ? SaroRng.FRandRange(-17.6, -12.0)
				: bNearFenceNorth ? SaroRng.FRandRange(-32.0, -22.5)
				: SaroRng.FRandRange(-115.0, -22.2);
			FVector GroundPt, GroundNorm;
			if (!CanPlaceAtSaro(SX, SZ, NmSpec.RoadMarginCm, 120.0, true, GroundPt, GroundNorm)) continue;
			const double XYScale = SaroRng.FRandRange(NmSpec.MinScale, NmSpec.MaxScale);
			const double ZScale = XYScale * SaroRng.FRandRange(0.85, 1.05);
			const FVector TiltedUp = FMath::Lerp(FVector::UpVector, GroundNorm, 0.40).GetSafeNormal();
			const FQuat SlopeQuat = FQuat::FindBetweenNormals(FVector::UpVector, TiltedUp);
			const FQuat YawQuat(FVector::UpVector, FMath::DegreesToRadians(SaroRng.FRandRange(0.0, 360.0)));
			NmBatch.Transforms.Add(FTransform(SlopeQuat * YawQuat, GroundPt - FVector(0.0, 0.0, NmSpec.EmbedCm), FVector(XYScale, XYScale, ZScale)));
		}
		if (!NmBatch.Transforms.IsEmpty()) SaroNmBatches.Add(MoveTemp(NmBatch));
	}

	if (SaroTotal > 0 || !SaroNmBatches.IsEmpty())
	{
		FActorSpawnParameters SaroSpawn;
		SaroSpawn.Owner = this;
		SaroSpawn.OverrideLevel = World->PersistentLevel;
		AActor* SaroHost = World->SpawnActor<AActor>(AActor::StaticClass(), SaroSpawn);
		if (IsValid(SaroHost))
		{
			SaroHost->Tags.Add(TEXT("S47SaroPilotNature"));
			USceneComponent* SaroRoot = NewObject<USceneComponent>(SaroHost, TEXT("SaroPilotNatureRoot"));
			SaroRoot->SetMobility(EComponentMobility::Movable);
			SaroHost->SetRootComponent(SaroRoot);
			SaroRoot->RegisterComponent();
			SaroHost->SetActorTransform(FTransform(SaroFrame.TransformPosition(S47Three::ToUE(0.0, 0.0, -35.0))));

			int32 SaroComps = 0;
			for (const FPilotBatch& Batch : SaroBatches)
			{
				auto EmitSaroHism = [&](const TArray<FTransform>& Instances, bool bTiny, bool bCastShadow)
				{
					if (Instances.IsEmpty()) return;
					UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(SaroHost,
						*FString::Printf(TEXT("SaroNature_%s%s"), Batch.Spec->Id, bTiny ? TEXT("_Tiny") : TEXT("")));
					C->SetMobility(EComponentMobility::Movable);
					C->SetStaticMesh(Batch.Mesh);
					C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					C->SetCastShadow(bCastShadow);
					S47GrassWind::Apply(C, Batch.Spec->Id);
					const int32 CullCm = Batch.Spec->CullMetres * 100;
					C->SetCullDistances(FMath::RoundToInt(CullCm * 0.82), CullCm);
					C->bAutoRebuildTreeOnInstanceChanges = false;
					C->SetupAttachment(SaroRoot);
					C->RegisterComponent();
					for (const FTransform& InstXform : Instances) C->AddInstance(InstXform, true);
					C->BuildTreeIfOutdated(false, true);
					++SaroComps;
				};
				EmitSaroHism(Batch.Normal, false, Batch.Spec->bShadow);
				EmitSaroHism(Batch.Tiny, true, false);
			}

			int32 SaroNmCount = 0;
			for (const FNmBatch& NmBatch : SaroNmBatches)
			{
				if (NmBatch.bUseHism)
				{
					UHierarchicalInstancedStaticMeshComponent* HismComp = NewObject<UHierarchicalInstancedStaticMeshComponent>(SaroHost,
						*FString::Printf(TEXT("SaroNM_%s"), NmBatch.Spec->Name));
					HismComp->SetMobility(EComponentMobility::Movable);
					HismComp->SetStaticMesh(NmBatch.Mesh);
					HismComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					HismComp->SetCastShadow(true);
					if (NmBatch.bForceDisableNanite) HismComp->SetForceDisableNanite(true);
					const int32 CullCm = NmBatch.Spec->CullMetres * 100;
					HismComp->SetCullDistances(FMath::RoundToInt(CullCm * 0.82), CullCm);
					HismComp->bAutoRebuildTreeOnInstanceChanges = false;
					HismComp->SetupAttachment(SaroRoot);
					HismComp->RegisterComponent();
					for (const FTransform& InstXform : NmBatch.Transforms) HismComp->AddInstance(InstXform, true);
					HismComp->BuildTreeIfOutdated(false, true);
					++SaroComps;
					SaroNmCount += NmBatch.Transforms.Num();
				}
			}

			// Subtle RoadDebris scatter on bare sand strips visible from operator room windows (d08, d10, l15, l16).
			int32 SaroDecals = 0;
			if (IsValid(MatRoadDebris))
			{
				static const FVector2D SaroDebrisPts[] = {
					{ -12.2, -14.8 }, { -8.8, -16.6 }, { -6.0, -13.4 },
					{ -15.0, -17.0 }, {  3.2, -15.5 }, { 16.2, -15.0 }
				};
				for (int32 K = 0; K < UE_ARRAY_COUNT(SaroDebrisPts); ++K)
				{
					const double DX = SaroDebrisPts[K].X + SaroRng.FRandRange(-0.5, 0.5);
					const double DZ = SaroDebrisPts[K].Y + SaroRng.FRandRange(-0.5, 0.5);
					const FVector ProbePt = SaroFrame.TransformPosition(S47Three::ToUE(DX, 0.0, DZ));
					FVector SurfPt, SurfNorm;
					if (!TraceSaroLandOnly(FVector2D(ProbePt.X, ProbePt.Y), SurfPt, SurfNorm)) continue;
					UDecalComponent* DecalComp = NewObject<UDecalComponent>(SaroHost, *FString::Printf(TEXT("SaroDebris_%d"), K));
					DecalComp->SetMobility(EComponentMobility::Movable);
					DecalComp->SetDecalMaterial(MatRoadDebris);
					const double DScale = SaroRng.FRandRange(1.25, 1.55);
					DecalComp->DecalSize = FVector(24.f, float(50.0 * DScale), float(50.0 * DScale));
					DecalComp->FadeScreenSize = 0.002f;
					DecalComp->SortOrder = 2;
					DecalComp->SetupAttachment(SaroRoot);
					DecalComp->RegisterComponent();
					DecalComp->SetWorldLocationAndRotation(SurfPt + FVector(0.0, 0.0, 4.0), FRotator(-90.f, float(SaroRng.FRandRange(0.0, 360.0)), 0.f));
					++SaroDecals;
				}
			}

			UE_LOG(LogS47CalicheNature, Display, TEXT("S47: SARO pilot yard nature ready in Caliche_E: %d scrub HISM + %d NM rock/cactus HISM + %d decals (%d HISM comps)"),
				SaroTotal, SaroNmCount, SaroDecals, SaroComps);
		}
	}
}
