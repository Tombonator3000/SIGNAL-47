#include "S47WorldSnapshot.h"
#include "S47WorldLayer.h"

#include "S47CalicheAccess.h"
#include "S47CalicheLift.h"
#include "S47EventPlaces.h"
#include "S47FarmAnchors.h"
#include "S47FarmLights.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47FreeformTerrain.h"
#include "S47Gaze.h"
#include "S47Geo.h"
#include "S47GroundCover.h"
#include "S47HighwayLandscape.h"
#include "S47HighwayPower.h"
#include "S47Main.h"
#include "S47OneStation.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Relief.h"
#include "S47RoadAnchors.h"
#include "S47RoadTerrain.h"
#include "S47SaroAnchors.h"
#include "S47SaroRooms.h"
#include "S47SaroToilet.h"
#include "S47SaroV2.h"
#include "S47Station01Fix.h"
#include "S47StationDressing.h"
#include "S47StationExterior.h"
#include "S47StationGrime.h"
#include "S47StationLook.h"
#include "S47StationShelves.h"
#include "S47StationSurfaces.h"
#include "S47StationWindow.h"
#include "S47Three.h"
#include "S47TownAnchors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"

#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/SavePackage.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogS47WorldSnapshot, Log, All);

struct FS47WorldSnapshotAccess
{
	static void CollectWebExclusions(const AS47Web* Web, TSet<int32>& OutExcludedNodes, TSet<const UActorComponent*>& OutExcludedComps)
	{
		if (!Web) return;

		auto MarkNodeTree = [&](int32 RootIdx)
		{
			if (!Web->Nodes.IsValidIndex(RootIdx)) return;
			TArray<int32> Stack;
			Stack.Add(RootIdx);
			while (Stack.Num() > 0)
			{
				const int32 Idx = Stack.Pop(EAllowShrinking::No);
				if (OutExcludedNodes.Contains(Idx) || !Web->Nodes.IsValidIndex(Idx)) continue;
				OutExcludedNodes.Add(Idx);
				if (const USceneComponent* C = Web->Nodes[Idx].Comp.Get()) OutExcludedComps.Add(C);
				for (int32 ChildIdx : Web->Nodes[Idx].Children) Stack.Add(ChildIdx);
			}
		};

		// Rotating door leaves, proxies, and doorways
		for (const AS47Web::FDoor& D : Web->Doors)
		{
			for (int32 Moved : D.MovedNodes) MarkNodeTree(Moved);
			if (D.Proxy >= 0) MarkNodeTree(D.Proxy);
			if (D.Doorway.IsValid()) OutExcludedComps.Add(D.Doorway.Get());
		}

		// 27 spinning antenna dish assemblies (keep ArrayGroundFootings)
		for (const AS47Web::FDishPart& DP : Web->DishParts) MarkNodeTree(DP.Node);
		for (const AS47Web::FArrayLight& AL : Web->ArrayLights)
		{
			if (AL.Light.IsValid()) OutExcludedComps.Add(AL.Light.Get());
		}

		// Dynamic CRTs/screens using RenderTargets
		for (int32 I = 0; I < Web->Nodes.Num(); ++I)
		{
			const FS47WebNode& N = Web->Nodes[I];
			for (int32 s = 0; s < 4; ++s)
			{
				if (Web->CrtMat[s] >= 0 && N.Mats.Contains(Web->CrtMat[s]))
				{
					OutExcludedNodes.Add(I);
					if (const USceneComponent* C = N.Comp.Get()) OutExcludedComps.Add(C);
				}
			}
		}

		// Control room animated/interactive small props
		for (int32 DynNode : { Web->LeverNode, Web->LedNode, Web->PaperNode, Web->HandsetNode, Web->MugNode, Web->CoffeeNode, Web->HandH, Web->HandM, Web->HandS })
		{
			if (DynNode >= 0) MarkNodeTree(DynNode);
		}

		// Outposts dynamic/interactive props (TV, doors, lamps, field handset)
		for (const TCHAR* DynHandle : {
			TEXT("world.motel.tv.group"),
			TEXT("world.motel.objs.room6DoorLeaf"),
			TEXT("world.site.objs.hutDoorLeaf"),
			TEXT("world.site.objs.lampHead"),
			TEXT("world.site.objs.lampHood"),
			TEXT("world.site.objs.fieldPhoneHandset")
		})
		{
			const int32 H = Web->Handle(DynHandle);
			if (H >= 0) MarkNodeTree(H);
		}

		// Vehicles (SARO-07 / player trucks / town cars)
		for (const TCHAR* VehHandle : {
			TEXT("world.saroTruck"),
			TEXT("world.legs.road.drive.truck"),
			TEXT("world.legs.station01.drive.truck"),
			TEXT("world.oldTruck"),
			TEXT("world.diner.objs.truck"),
			TEXT("world.diner.objs.truckCab"),
			TEXT("world.town.objs.gasPickup"),
			TEXT("world.town.objs.earlPickup"),
			TEXT("world.town.objs.streetWagon"),
			TEXT("world.town.objs.laundryPickup"),
			TEXT("world.town.objs.dinerCar1"),
			TEXT("world.town.objs.dinerCar2")
		})
		{
			const int32 H = Web->Handle(VehHandle);
			if (H >= 0) MarkNodeTree(H);
		}

		// Skybox / clouds / atmospheric lights
		if (Web->SkySphere) OutExcludedComps.Add(Web->SkySphere);
		if (Web->Clouds) OutExcludedComps.Add(Web->Clouds);
		if (Web->CloudLight) OutExcludedComps.Add(Web->CloudLight);
		if (Web->DawnSun) OutExcludedComps.Add(Web->DawnSun);
		if (Web->NightSky) OutExcludedComps.Add(Web->NightSky);
		if (Web->DuskBlue.IsValid()) OutExcludedComps.Add(Web->DuskBlue.Get());
		if (Web->LightingFog) OutExcludedComps.Add(Web->LightingFog);
		for (const auto& ZP : Web->ZonePostVolumes) if (ZP) OutExcludedComps.Add(ZP);

		// Usable/proxy/zone/sky/creature web subtrees
		for (int32 I = 0; I < Web->Nodes.Num(); ++I)
		{
			const FS47WebNode& N = Web->Nodes[I];
			if (N.Name == TEXT("ext.sky") || N.Name.StartsWith(TEXT("sky")) || N.Name.StartsWith(TEXT("herd:")) || N.Name.StartsWith(TEXT("life:")))
			{
				MarkNodeTree(I);
			}
			else if (N.Name.Contains(TEXT(".proxies.")) || N.Name.Contains(TEXT(".zone.")) || N.Name.StartsWith(TEXT("proxies:")))
			{
				MarkNodeTree(I);
			}
		}
		for (const auto& KV : Web->Handles)
		{
			if (KV.Key.Contains(TEXT(".proxies.")) || KV.Key.Contains(TEXT(".zone.")) || KV.Key.Contains(TEXT(".zones"))
				|| KV.Key == TEXT("ext.sky") || KV.Key == TEXT("world.sky") || KV.Key == TEXT("world.backdrop"))
			{
				MarkNodeTree(KV.Value);
			}
		}
	}

	static ULevel* ArtLevel(const AS47Web* Web)
	{
		return Web && Web->ArtLayer ? Web->ArtLayer->Get() : nullptr;
	}

	static bool IsUnderWebHandle(const AS47Web* Web, int32 NodeIdx, const TCHAR* HandlePath)
	{
		if (!Web || NodeIdx < 0) return false;
		const int32 Target = Web->Handle(HandlePath);
		if (Target < 0) return false;
		for (int32 Cur = NodeIdx, Guard = 0; Cur >= 0 && Guard < 128; ++Guard)
		{
			if (Cur == Target) return true;
			const FS47WebNode* N = Web->Node(Cur);
			if (!N) break;
			Cur = N->Parent;
		}
		return false;
	}

	static bool IsHighwayAttached(
		const AS47Web* Web,
		const UActorComponent* Comp,
		const TMap<const USceneComponent*, FString>& SceneNodeNames)
	{
		if (!Web || !Comp) return false;
		const USceneComponent* Cur = Cast<USceneComponent>(Comp);
		for (int32 Guard = 0; Cur && Guard < 32; ++Guard)
		{
			if (Cur == Web->HighwayLandscapeRoot.Get()) return true;
			if (const FString* NodePtr = SceneNodeNames.Find(Cur))
			{
				if (NodePtr->StartsWith(TEXT("highway:")) && !NodePtr->StartsWith(TEXT("highway:ranch:"))) return true;
			}
			if (const UPrimitiveComponent* CurPrim = Cast<UPrimitiveComponent>(Cur))
			{
				const int32 N = Web->NodeOf(CurPrim);
				if (N >= 0 && Web->IsHighwayShared(N)) return true;
			}
			Cur = Cur->GetAttachParent();
		}
		return false;
	}

	static void BuildSceneNodeMap(const AS47Web* Web, TMap<const USceneComponent*, FString>& OutMap)
	{
		OutMap.Reset();
		if (!Web) return;
		for (const FS47WebNode& WN : Web->Nodes)
		{
			if (const USceneComponent* SC = WN.Comp.Get())
			{
				if (!WN.Name.IsEmpty())
				{
					OutMap.Add(SC, WN.Name);
				}
			}
		}
	}

	static FString NodeNameOf(const AS47Web* Web, const UPrimitiveComponent* Comp)
	{
		if (!Web || !Comp) return FString();
		const int32 N = Web->NodeOf(Comp);
		if (const FS47WebNode* WN = Web->Node(N)) return WN->Name;
		return FString();
	}

	static FString FallbackGeoPath(const AS47Web* Web, int32 NodeIdx)
	{
		if (!Web) return FString();
		const FS47WebNode* N = Web->Node(NodeIdx);
		if (!N || !Web->GeoPaths.IsValidIndex(N->Geo)) return FString();
		return Web->GeoPaths[N->Geo];
	}

	static FString FindLightRoleTag(
		const AS47Web* Web,
		const ULightComponent* L,
		const FString& AreaKey,
		const FString& CompName,
		const TMap<const USceneComponent*, FString>& SceneNodeNames)
	{
		if (!L) return FString();

		for (const FName& T : L->ComponentTags)
		{
			const FString TS = T.ToString();
			if (TS.StartsWith(TEXT("S47Light."))) return TS;
		}
		for (const USceneComponent* Cur = L->GetAttachParent(); Cur; Cur = Cur->GetAttachParent())
		{
			for (const FName& T : Cur->ComponentTags)
			{
				const FString TS = T.ToString();
				if (TS.StartsWith(TEXT("S47Light."))) return TS;
			}
		}

		const FString OwnerName = L->GetOwner() ? L->GetOwner()->GetName() : FString();

		auto MatchesText = [&](const TCHAR* Substr, bool bPrefix = false) -> bool
		{
			if (bPrefix ? CompName.StartsWith(Substr) : CompName.Contains(Substr)) return true;
			if (bPrefix ? OwnerName.StartsWith(Substr) : OwnerName.Contains(Substr)) return true;
			for (const FName& T : L->ComponentTags)
			{
				const FString TS = T.ToString();
				if (bPrefix ? TS.StartsWith(Substr) : TS.Contains(Substr)) return true;
			}
			for (const USceneComponent* Cur = L; Cur; Cur = Cur->GetAttachParent())
			{
				const FString CurName = Cur->GetName();
				if (bPrefix ? CurName.StartsWith(Substr) : CurName.Contains(Substr)) return true;
				if (const FString* NodePtr = SceneNodeNames.Find(Cur))
				{
					if (bPrefix ? NodePtr->StartsWith(Substr) : NodePtr->Contains(Substr)) return true;
				}
				else if (const UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Cur))
				{
					const FString NodeN = NodeNameOf(Web, Prim);
					if (!NodeN.IsEmpty() && (bPrefix ? NodeN.StartsWith(Substr) : NodeN.Contains(Substr))) return true;
				}
				for (const FName& T : Cur->ComponentTags)
				{
					const FString TS = T.ToString();
					if (bPrefix ? TS.StartsWith(Substr) : TS.Contains(Substr)) return true;
				}
			}
			return false;
		};

		// Precise role matches (checked before generic Web light array fallbacks)
		if (MatchesText(TEXT("BarnDay"))) return TEXT("S47Light.farm.barn");
		if (MatchesText(TEXT("S47FarmLight"), true)) return TEXT("S47Light.farm.exterior");
		if (MatchesText(TEXT("S47LandShack_LampLight"))) return TEXT("S47Light.land.shack");
		if (MatchesText(TEXT("S47MotelNeon"))) return TEXT("S47Light.motel.neon");
		if (MatchesText(TEXT("S47WindowLight_court"))) return TEXT("S47Light.motel.window");
		if (MatchesText(TEXT("S47Exterior_Station"), true)) return TEXT("S47Light.station01.exterior");
		if (MatchesText(TEXT("S47Fixture_Hut"), true)) return TEXT("S47Light.station01.hut");
		if (MatchesText(TEXT("S47Exterior_CourtPorch"), true)) return TEXT("S47Light.motel.porch");
		if (MatchesText(TEXT("S47TownLight_"), true)) return TEXT("S47Light.town.remodel");
		if (MatchesText(TEXT("S47LiftNeonLight")) || MatchesText(TEXT("S47LiftGooseLight"))) return TEXT("S47Light.nightshift.neon");
		if (MatchesText(TEXT("EmergencyLights")) || MatchesText(TEXT("Emergency"))) return TEXT("S47Light.nightshift.emergency");
		if (MatchesText(TEXT("Backrooms")) || MatchesText(TEXT("Backroom"))) return TEXT("S47Light.nightshift.backroom");

		if (Web)
		{
			for (const auto& F : Web->FixtureLights)
			{
				if (F.Light.Get() == L) return TEXT("S47Light.saro.control");
			}
			for (const auto& LL : Web->LabLights)
			{
				if (LL.Light.Get() == L) return TEXT("S47Light.saro.lab");
			}
			for (const auto& SL : Web->ScreenLights)
			{
				if (SL.Light.Get() == L) return TEXT("S47Light.saro.crt");
			}
			for (const auto& EL : Web->ExteriorLights)
			{
				if (EL.Light.Get() == L)
				{
					if (EL.bSodium || EL.bStreetHead) return TEXT("S47Light.town.street");
					return AreaKey == TEXT("Town") ? TEXT("S47Light.town.exterior") : TEXT("S47Light.saro.yard");
				}
			}
			for (const auto& PL : Web->PoolLights)
			{
				if (PL.Light.Get() == L) return AreaKey == TEXT("Town") ? TEXT("S47Light.town.pool") : TEXT("S47Light.saro.pool");
			}
		}
		if (CompName.StartsWith(TEXT("PropLit")) || CompName.Contains(TEXT("Canopy")) || CompName.Contains(TEXT("GasSign")) || CompName.Contains(TEXT("Neon")))
		{
			return TEXT("S47Light.nightshift.canopy");
		}
		if (CompName.Contains(TEXT("StreetLamp")) || CompName.Contains(TEXT("Cobra"))) return TEXT("S47Light.town.street");
		if (CompName.StartsWith(TEXT("EastWingLight"))) return TEXT("S47Light.saro.eastwing");
		if (CompName.StartsWith(TEXT("SaroControl")) || CompName.StartsWith(TEXT("RecordsDesk"))) return TEXT("S47Light.saro.control");
		if (CompName.StartsWith(TEXT("S47MotelNeon"))) return TEXT("S47Light.motel.neon");
		if (CompName.StartsWith(TEXT("LivedHouse")) || CompName.StartsWith(TEXT("S47TempLamp"))) return TEXT("S47Light.town.interior");
		return FString();
	}
};

namespace
{
	enum class ESublevelId : uint8
	{
		TerrainRoads,
		Outposts,
		Town,
		SARO,
		Num
	};

	const TCHAR* SublevelFileStem(ESublevelId Id)
	{
		switch (Id)
		{
		case ESublevelId::TerrainRoads: return TEXT("Caliche_TerrainRoads");
		case ESublevelId::Outposts:     return TEXT("Caliche_Outposts");
		case ESublevelId::Town:         return TEXT("Caliche_Town");
		case ESublevelId::SARO:         return TEXT("SARO_Observatory");
		case ESublevelId::Num:          return TEXT("Unknown");
		}
		return TEXT("Unknown");
	}

	const TCHAR* SublevelAreaName(ESublevelId Id)
	{
		switch (Id)
		{
		case ESublevelId::TerrainRoads: return TEXT("TerrainRoads");
		case ESublevelId::Outposts:     return TEXT("Outposts");
		case ESublevelId::Town:         return TEXT("Town");
		case ESublevelId::SARO:         return TEXT("SARO");
		case ESublevelId::Num:          return TEXT("Unknown");
		}
		return TEXT("Unknown");
	}

	double CleanZero(double V)
	{
		return FMath::Abs(V) < 1e-7 ? 0.0 : V;
	}

	TSharedPtr<FJsonObject> MakeVecObj(const FVector& V)
	{
		TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetNumberField(TEXT("x"), CleanZero(V.X));
		O->SetNumberField(TEXT("y"), CleanZero(V.Y));
		O->SetNumberField(TEXT("z"), CleanZero(V.Z));
		return O;
	}

	TSharedPtr<FJsonObject> MakeRotObj(const FRotator& R)
	{
		TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetNumberField(TEXT("pitch"), CleanZero(R.Pitch));
		O->SetNumberField(TEXT("yaw"), CleanZero(R.Yaw));
		O->SetNumberField(TEXT("roll"), CleanZero(R.Roll));
		return O;
	}

	TSharedPtr<FJsonObject> MakeColorObj(const FLinearColor& C)
	{
		TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetNumberField(TEXT("r"), CleanZero(C.R));
		O->SetNumberField(TEXT("g"), CleanZero(C.G));
		O->SetNumberField(TEXT("b"), CleanZero(C.B));
		O->SetNumberField(TEXT("a"), CleanZero(C.A));
		return O;
	}

	const TCHAR* CollisionEnabledStr(ECollisionEnabled::Type Type)
	{
		switch (Type)
		{
		case ECollisionEnabled::NoCollision:     return TEXT("NoCollision");
		case ECollisionEnabled::QueryOnly:       return TEXT("QueryOnly");
		case ECollisionEnabled::PhysicsOnly:     return TEXT("PhysicsOnly");
		case ECollisionEnabled::QueryAndPhysics: return TEXT("QueryAndPhysics");
		case ECollisionEnabled::ProbeOnly:       return TEXT("ProbeOnly");
		case ECollisionEnabled::QueryAndProbe:   return TEXT("QueryAndProbe");
		}
		return TEXT("NoCollision");
	}

	const TCHAR* CollisionResponseStr(ECollisionResponse Resp)
	{
		switch (Resp)
		{
		case ECR_Ignore:  return TEXT("Ignore");
		case ECR_Overlap: return TEXT("Overlap");
		case ECR_Block:   return TEXT("Block");
		case ECR_MAX:     return TEXT("Ignore");
		}
		return TEXT("Ignore");
	}

	const TCHAR* LightUnitsStr(ELightUnits Units)
	{
		switch (Units)
		{
		case ELightUnits::Unitless: return TEXT("Unitless");
		case ELightUnits::Candelas: return TEXT("Candelas");
		case ELightUnits::Lumens:   return TEXT("Lumens");
		case ELightUnits::EV:       return TEXT("EV");
		case ELightUnits::Nits:     return TEXT("Nits");
		}
		return TEXT("Unitless");
	}

	FString ResolvePersistentMaterialPath(UMaterialInterface* Mat)
	{
		UMaterialInterface* Cur = Mat;
		for (int32 Guard = 0; Cur && Guard < 16; ++Guard)
		{
			if (const UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Cur))
			{
				Cur = Mid->Parent.Get();
				continue;
			}
			const UPackage* Outermost = Cur->GetOutermost();
			const FString OutermostName = Outermost ? Outermost->GetName() : FString();
			const FString Path = Cur->GetPathName();
			if (Outermost
				&& !Cur->HasAnyFlags(RF_Transient)
				&& Outermost != GetTransientPackage()
				&& !Outermost->ContainsMap()
				&& !OutermostName.StartsWith(TEXT("/Engine/Transient"))
				&& !OutermostName.StartsWith(TEXT("/Engine/Maps/"))
				&& (OutermostName.StartsWith(TEXT("/Game/")) || OutermostName.StartsWith(TEXT("/Engine/")))
				&& !Path.StartsWith(TEXT("/Engine/Transient")))
			{
				return Path;
			}
			if (const UMaterialInstance* Mi = Cast<UMaterialInstance>(Cur))
			{
				Cur = Mi->Parent.Get();
				continue;
			}
			break;
		}
		return FString();
	}

	bool UsesDynamicRenderTarget(UMaterialInterface* Mat)
	{
		for (UMaterialInterface* Cur = Mat; Cur;)
		{
			if (const UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Cur))
			{
				for (const FTextureParameterValue& TV : Mid->TextureParameterValues)
				{
					if (Cast<UTextureRenderTarget2D>(TV.ParameterValue)) return true;
				}
				Cur = Mid->Parent.Get();
				continue;
			}
			if (const UMaterialInstance* Mi = Cast<UMaterialInstance>(Cur))
			{
				for (const FTextureParameterValue& TV : Mi->TextureParameterValues)
				{
					if (Cast<UTextureRenderTarget2D>(TV.ParameterValue)) return true;
				}
				Cur = Mi->Parent.Get();
				continue;
			}
			break;
		}
		return false;
	}

	struct FMatSlotRec
	{
		int32 SlotIndex = 0;
		FString MaterialPath;
	};

	struct FInstRec
	{
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		FVector Scale3D = FVector::OneVector;
		TArray<float> CustomData;
	};

	struct FMeshRec
	{
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		FVector Scale3D = FVector::OneVector;
		FString StaticMesh;
		bool bTransientMesh = false;
		bool bBakedFromTransient = false;
		FString FallbackStaticMesh;
		TArray<FMatSlotRec> MaterialOverrides;
		bool bReceivesDecals = true;
		bool bCastShadow = false;
		bool bVisible = true;
		FString CollisionEnabled;
		FString CollisionProfile;
		FString VisibilityResponse;
		bool bIsHISM = false;
		int32 CullStart = 0;
		int32 CullEnd = 0;
		int32 NumCustomDataFloats = 0;
		TArray<FInstRec> Instances;
		FString Area;
		FString Category;
		FString SourceOwner;
		FString ActorLabel;
		FString ComponentName;
		FString DynamicRoleTag;
	};

	struct FLightRec
	{
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		FVector Scale3D = FVector::OneVector;
		FString LightType;
		double Intensity = 0.0;
		FString IntensityUnits;
		FLinearColor LightColor = FLinearColor::White;
		double AttenuationRadius = 0.0;
		double SourceRadius = 0.0;
		double SourceWidth = 0.0;
		double SourceHeight = 0.0;
		double InnerConeAngle = 0.0;
		double OuterConeAngle = 0.0;
		bool bCastShadows = false;
		bool bVisible = true;
		FString Area;
		FString Category;
		FString SourceOwner;
		FString ActorLabel;
		FString ComponentName;
		FString DynamicRoleTag;
	};

	struct FDecalRec
	{
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		FVector Scale3D = FVector::OneVector;
		FString DecalMaterial;
		FVector DecalSize = FVector::ZeroVector;
		bool bVisible = true;
		FString Area;
		FString Category;
		FString SourceOwner;
		FString ActorLabel;
		FString ComponentName;
		FString DynamicRoleTag;
	};

	struct FAnchorRec
	{
		FString Id;
		FString Area;
		FString Kind; // seat | stage | lure
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		double RadiusM = 0.0;
		FString LookAtId;
		FString Group;
		TArray<FString> Tags;
		int32 FromNight = 0;
		double NotBeforeHour = 0.0;
		int32 RestNights = 0;
		double WaitS = 0.0;
		bool bIndoors = false;
		FString ExitDesc;
		FString CoverDesc;
		FString NightsDesc;
	};

	struct FSublevelBucket
	{
		ESublevelId Id = ESublevelId::TerrainRoads;
		TArray<FMeshRec> Meshes;
		TArray<FLightRec> Lights;
		TArray<FDecalRec> Decals;
		TArray<FAnchorRec> Anchors;
	};

	struct FBakedTransientMeshInfo
	{
		FString Sublevel;
		FString AssetPath;
		FString SourceMeshName;
		FString Hash8;
		int32 Vertices = 0;
		int32 Triangles = 0;
		int32 Slots = 0;
	};

	struct FFailedTransientMeshInfo
	{
		FString Sublevel;
		FString SourceMeshName;
		FString ComponentName;
		FString Reason;
	};

	enum class EBakeTransientResult : uint8
	{
		Ok,
		EmptyCut,
		Failed
	};

	struct FBakeTransientContext
	{
		TMap<TPair<const UStaticMesh*, int32>, FString> PtrCache;
		TSet<FString> BakedPackagePaths;
		TArray<FBakedTransientMeshInfo> BakedInfos;
		TArray<FFailedTransientMeshInfo> FailedInfos;
		TSet<TPair<const UStaticMesh*, int32>> EmptyCutPtrs;
		TSet<TPair<const UStaticMesh*, int32>> FailedPtrs;
	};

	bool IsTransientStaticMesh(const UStaticMesh* SM)
	{
		if (!SM) return false;
		if (SM->HasAnyFlags(RF_Transient)) return true;
		const UPackage* Outermost = SM->GetOutermost();
		if (!Outermost || Outermost == GetTransientPackage()) return true;
		const FString OutermostName = Outermost->GetName();
		if (OutermostName.StartsWith(TEXT("/Engine/Transient"))) return true;
		return !OutermostName.StartsWith(TEXT("/Game/")) && !OutermostName.StartsWith(TEXT("/Engine/"));
	}

	EBakeTransientResult BakeTransientStaticMesh(
		UStaticMesh* SM,
		ESublevelId SubId,
		const FString& CompName,
		FBakeTransientContext& Ctx,
		FString& OutAssetPath,
		FString& OutFailReason)
	{
		if (!SM)
		{
			OutFailReason = TEXT("NullStaticMesh");
			return EBakeTransientResult::Failed;
		}
		const TPair<const UStaticMesh*, int32> PtrKey(SM, int32(SubId));
		if (const FString* Cached = Ctx.PtrCache.Find(PtrKey))
		{
			OutAssetPath = *Cached;
			return EBakeTransientResult::Ok;
		}
		if (Ctx.EmptyCutPtrs.Contains(PtrKey))
		{
			OutFailReason = TEXT("EmptyCutMesh");
			return EBakeTransientResult::EmptyCut;
		}
		if (Ctx.FailedPtrs.Contains(PtrKey))
		{
			OutFailReason = TEXT("PreviouslyFailed");
			return EBakeTransientResult::Failed;
		}

		const FString SublevelStem = SublevelFileStem(SubId);
		const FString SourceName = SM->GetName();

		auto RecordEmptyCut = [&](const FString& Reason) -> EBakeTransientResult
		{
			OutFailReason = Reason;
			Ctx.EmptyCutPtrs.Add(PtrKey);
			return EBakeTransientResult::EmptyCut;
		};

		auto RecordFailure = [&](const FString& Reason) -> EBakeTransientResult
		{
			OutFailReason = Reason;
			Ctx.FailedPtrs.Add(PtrKey);
			Ctx.FailedInfos.Add({ SublevelStem, SourceName, CompName, Reason });
			UE_LOG(LogS47WorldSnapshot, Warning,
				TEXT("S47_WORLD_SNAPSHOT_TRANSIENT_BAKE_FAIL sublevel=%s comp=%s mesh=%s reason=%s"),
				*SublevelStem, *CompName, *SourceName, *Reason);
			return EBakeTransientResult::Failed;
		};

#if WITH_EDITOR
		const FStaticMeshRenderData* Data = SM->GetRenderData();
		if (!Data || Data->LODResources.Num() == 0)
		{
			return RecordFailure(TEXT("MissingRenderData"));
		}
		const FStaticMeshLODResources& L = Data->LODResources[0];
		const FStaticMeshVertexBuffers& V = L.VertexBuffers;
		const uint32 NumVerts = V.PositionVertexBuffer.GetNumVertices();
		if (NumVerts == 0 || L.IndexBuffer.GetIndexDataSize() == 0)
		{
			return RecordEmptyCut(TEXT("EmptyCutMesh"));
		}
		if (!V.PositionVertexBuffer.GetVertexData())
		{
			return RecordFailure(TEXT("RenderDataNotCPUReadable"));
		}

		TArray<uint32> Indices;
		L.IndexBuffer.GetCopy(Indices);
		if (Indices.Num() < 3)
		{
			return RecordEmptyCut(TEXT("EmptyIndexBuffer"));
		}

		const bool bHasTangents = (V.StaticMeshVertexBuffer.GetTangentData() != nullptr && V.StaticMeshVertexBuffer.GetNumVertices() == NumVerts);
		const uint32 RawUVChannels = V.StaticMeshVertexBuffer.GetNumTexCoords();
		const bool bHasUVData = (V.StaticMeshVertexBuffer.GetTexCoordData() != nullptr && V.StaticMeshVertexBuffer.GetNumVertices() == NumVerts && RawUVChannels > 0);
		const uint32 NumUVs = bHasUVData ? FMath::Clamp<uint32>(RawUVChannels, 1u, MAX_STATIC_TEXCOORDS) : 1u;
		const bool bHasColors = (V.ColorVertexBuffer.GetVertexData() != nullptr && V.ColorVertexBuffer.GetNumVertices() == NumVerts);

		int32 MaxMatIdx = 0;
		for (const FStaticMeshSection& S : L.Sections)
		{
			MaxMatIdx = FMath::Max(MaxMatIdx, S.MaterialIndex);
		}
		const TArray<FStaticMaterial>& SrcMats = SM->GetStaticMaterials();
		const int32 NumSlots = FMath::Max(SrcMats.Num(), MaxMatIdx + 1);
		TArray<FString> SlotMatPaths;
		TArray<FName> SlotNames;
		SlotMatPaths.Reserve(NumSlots);
		SlotNames.Reserve(NumSlots);
		TSet<FName> UsedSlotNames;
		for (int32 SIdx = 0; SIdx < NumSlots; ++SIdx)
		{
			UMaterialInterface* RawMat = (SIdx < SrcMats.Num()) ? SrcMats[SIdx].MaterialInterface : nullptr;
			const FString PersistentPath = ResolvePersistentMaterialPath(RawMat);
			SlotMatPaths.Add(PersistentPath);

			FName SName = (SIdx < SrcMats.Num() && SrcMats[SIdx].MaterialSlotName != NAME_None)
				? SrcMats[SIdx].MaterialSlotName
				: ((SIdx < SrcMats.Num() && SrcMats[SIdx].ImportedMaterialSlotName != NAME_None)
					? SrcMats[SIdx].ImportedMaterialSlotName
					: FName(*FString::Printf(TEXT("Slot_%d"), SIdx)));
			if (UsedSlotNames.Contains(SName))
			{
				SName = FName(*FString::Printf(TEXT("%s_%d"), *SName.ToString(), SIdx));
			}
			UsedSlotNames.Add(SName);
			SlotNames.Add(SName);
		}

		// Deterministic SHA1 over geometry + resolved material paths
		FSHA1 Sha;
		auto HashString = [&Sha](const FString& Str)
		{
			FTCHARToUTF8 Utf8(*Str);
			const int32 Len = Utf8.Length();
			Sha.Update(reinterpret_cast<const uint8*>(&Len), sizeof(Len));
			if (Len > 0) Sha.Update(reinterpret_cast<const uint8*>(Utf8.Get()), Len);
		};
		Sha.Update(reinterpret_cast<const uint8*>(&NumVerts), sizeof(NumVerts));
		Sha.Update(reinterpret_cast<const uint8*>(&NumUVs), sizeof(NumUVs));
		const uint8 HasColorByte = bHasColors ? 1 : 0;
		Sha.Update(&HasColorByte, 1);

		for (uint32 I = 0; I < NumVerts; ++I)
		{
			const FVector3f P = V.PositionVertexBuffer.VertexPosition(I);
			Sha.Update(reinterpret_cast<const uint8*>(&P), sizeof(P));
			if (bHasTangents)
			{
				const FVector3f TX(V.StaticMeshVertexBuffer.VertexTangentX(I));
				const FVector3f TY(V.StaticMeshVertexBuffer.VertexTangentY(I));
				const FVector3f TZ(V.StaticMeshVertexBuffer.VertexTangentZ(I));
				Sha.Update(reinterpret_cast<const uint8*>(&TX), sizeof(TX));
				Sha.Update(reinterpret_cast<const uint8*>(&TY), sizeof(TY));
				Sha.Update(reinterpret_cast<const uint8*>(&TZ), sizeof(TZ));
			}
			if (bHasUVData)
			{
				for (uint32 U = 0; U < RawUVChannels && U < NumUVs; ++U)
				{
					const FVector2f UV = V.StaticMeshVertexBuffer.GetVertexUV(I, U);
					Sha.Update(reinterpret_cast<const uint8*>(&UV), sizeof(UV));
				}
			}
			if (bHasColors)
			{
				const FColor C = V.ColorVertexBuffer.VertexColor(I);
				Sha.Update(reinterpret_cast<const uint8*>(&C), sizeof(C));
			}
		}

		const int32 NumSections = L.Sections.Num();
		Sha.Update(reinterpret_cast<const uint8*>(&NumSections), sizeof(NumSections));
		if (NumSections > 0)
		{
			for (const FStaticMeshSection& S : L.Sections)
			{
				Sha.Update(reinterpret_cast<const uint8*>(&S.MaterialIndex), sizeof(S.MaterialIndex));
				Sha.Update(reinterpret_cast<const uint8*>(&S.NumTriangles), sizeof(S.NumTriangles));
				for (uint32 K = 0; K < S.NumTriangles * 3; ++K)
				{
					const uint32 IdxPos = S.FirstIndex + K;
					if (IdxPos < uint32(Indices.Num()))
					{
						const uint32 VIdx = Indices[IdxPos];
						Sha.Update(reinterpret_cast<const uint8*>(&VIdx), sizeof(VIdx));
					}
				}
			}
		}
		else
		{
			Sha.Update(reinterpret_cast<const uint8*>(Indices.GetData()), Indices.Num() * sizeof(uint32));
		}

		Sha.Update(reinterpret_cast<const uint8*>(&NumSlots), sizeof(NumSlots));
		for (int32 SIdx = 0; SIdx < NumSlots; ++SIdx)
		{
			HashString(SlotMatPaths[SIdx]);
			HashString(SlotNames[SIdx].ToString());
		}

		Sha.Final();
		uint8 Digest[20];
		Sha.GetHash(Digest);
		const FString Hash8 = BytesToHex(Digest, 4).ToLower();

		const FString AssetName = FString::Printf(TEXT("SM_Baked_%s_%s"), *SublevelStem, *Hash8);
		const FString PkgPath = FString::Printf(TEXT("/Game/Signal47/Baked/%s/%s"), *SublevelStem, *AssetName);
		const FString FullAssetPath = PkgPath + TEXT(".") + AssetName;

		if (Ctx.BakedPackagePaths.Contains(PkgPath))
		{
			Ctx.PtrCache.Add(PtrKey, FullAssetPath);
			OutAssetPath = FullAssetPath;
			return EBakeTransientResult::Ok;
		}

		// Existing packages may contain editor changes. Reuse the persisted asset,
		// never rename it away or overwrite it during a snapshot.
		if (FPackageName::DoesPackageExist(PkgPath))
		{
			if (!LoadObject<UStaticMesh>(nullptr, *FullAssetPath))
			{
				return RecordFailure(TEXT("ExistingMeshUnreadable"));
			}
			Ctx.BakedPackagePaths.Add(PkgPath);
			Ctx.PtrCache.Add(PtrKey, FullAssetPath);
			OutAssetPath = FullAssetPath;
			return EBakeTransientResult::Ok;
		}

		FMeshDescription MeshDesc;
		FStaticMeshAttributes Attrs(MeshDesc);
		Attrs.Register();
		TVertexAttributesRef<FVector3f> Positions = Attrs.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attrs.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector3f> Tangents = Attrs.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> BinormalSigns = Attrs.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector4f> Colors = Attrs.GetVertexInstanceColors();
		TVertexInstanceAttributesRef<FVector2f> UVs = Attrs.GetVertexInstanceUVs();
		TPolygonGroupAttributesRef<FName> PolyGroupSlotNames = Attrs.GetPolygonGroupMaterialSlotNames();
		UVs.SetNumChannels(int32(NumUVs));

		TArray<FPolygonGroupID> PolyGroups;
		PolyGroups.SetNum(NumSlots);
		for (int32 SIdx = 0; SIdx < NumSlots; ++SIdx)
		{
			const FPolygonGroupID PGID(SIdx);
			MeshDesc.CreatePolygonGroupWithID(PGID);
			PolyGroupSlotNames[PGID] = SlotNames[SIdx];
			PolyGroups[SIdx] = PGID;
		}

		TArray<FVertexID> VertexIDs;
		VertexIDs.SetNum(int32(NumVerts));
		for (uint32 I = 0; I < NumVerts; ++I)
		{
			const FVertexID VId = MeshDesc.CreateVertex();
			Positions[VId] = V.PositionVertexBuffer.VertexPosition(I);
			VertexIDs[I] = VId;
		}

		int32 AddedTriangles = 0;
		auto EmitSectionTriangles = [&](uint32 FirstIdx, uint32 NumTris, int32 MatIdx)
		{
			const int32 ClampedMatIdx = FMath::Clamp(MatIdx, 0, NumSlots - 1);
			const FPolygonGroupID PGID = PolyGroups[ClampedMatIdx];
			for (uint32 T = 0; T < NumTris; ++T)
			{
				const uint32 Base = FirstIdx + T * 3;
				if (Base + 2 >= uint32(Indices.Num())) break;
				const uint32 I0 = Indices[Base];
				const uint32 I1 = Indices[Base + 1];
				const uint32 I2 = Indices[Base + 2];
				if (I0 == I1 || I1 == I2 || I2 == I0 || FMath::Max3(I0, I1, I2) >= NumVerts) continue;

				const uint32 TriIdx[3] = { I0, I1, I2 };
				FVertexInstanceID Corners[3];
				for (int32 C = 0; C < 3; ++C)
				{
					const uint32 VIdx = TriIdx[C];
					const FVertexInstanceID InstId = MeshDesc.CreateVertexInstance(VertexIDs[VIdx]);

					FVector3f TanX = bHasTangents ? FVector3f(V.StaticMeshVertexBuffer.VertexTangentX(VIdx)).GetSafeNormal() : FVector3f(1.f, 0.f, 0.f);
					FVector3f TanY = bHasTangents ? FVector3f(V.StaticMeshVertexBuffer.VertexTangentY(VIdx)).GetSafeNormal() : FVector3f(0.f, 1.f, 0.f);
					FVector3f TanZ = bHasTangents ? FVector3f(V.StaticMeshVertexBuffer.VertexTangentZ(VIdx)).GetSafeNormal() : FVector3f(0.f, 0.f, 1.f);
					if (TanZ.IsNearlyZero()) TanZ = FVector3f(0.f, 0.f, 1.f);
					if (TanX.IsNearlyZero()) TanX = FVector3f(1.f, 0.f, 0.f);

					Normals[InstId] = TanZ;
					Tangents[InstId] = TanX;
					BinormalSigns[InstId] = (FVector3f::DotProduct(FVector3f::CrossProduct(TanZ, TanX), TanY) < 0.f) ? -1.f : 1.f;

					const FColor Col = bHasColors ? V.ColorVertexBuffer.VertexColor(VIdx) : FColor::White;
					Colors[InstId] = FVector4f(FLinearColor::FromSRGBColor(Col));

					for (uint32 U = 0; U < NumUVs; ++U)
					{
						const FVector2f UV = (bHasUVData && U < RawUVChannels)
							? V.StaticMeshVertexBuffer.GetVertexUV(VIdx, U)
							: FVector2f::ZeroVector;
						UVs.Set(InstId, int32(U), UV);
					}
					Corners[C] = InstId;
				}
				MeshDesc.CreateTriangle(PGID, Corners);
				++AddedTriangles;
			}
		};

		if (NumSections > 0)
		{
			for (const FStaticMeshSection& S : L.Sections)
			{
				EmitSectionTriangles(S.FirstIndex, S.NumTriangles, S.MaterialIndex);
			}
		}
		else
		{
			EmitSectionTriangles(0, uint32(Indices.Num() / 3), 0);
		}

		if (AddedTriangles == 0)
		{
			return RecordEmptyCut(TEXT("ZeroValidTriangles"));
		}
		MeshDesc.BuildIndexers();

		UPackage* Pkg = CreatePackage(*PkgPath);
		if (!Pkg)
		{
			return RecordFailure(TEXT("CreatePackageFailed"));
		}
		Pkg->FullyLoad();
		if (FindObject<UObject>(Pkg, *AssetName))
		{
			return RecordFailure(TEXT("ExistingUnsavedObject"));
		}

		UStaticMesh* NewMesh = NewObject<UStaticMesh>(Pkg, *AssetName, RF_Public | RF_Standalone);
		if (!NewMesh)
		{
			return RecordFailure(TEXT("NewObjectFailed"));
		}

		TArray<FStaticMaterial>& DstMats = NewMesh->GetStaticMaterials();
		DstMats.Reset();
		for (int32 SIdx = 0; SIdx < NumSlots; ++SIdx)
		{
			UMaterialInterface* LoadedMat = nullptr;
			if (!SlotMatPaths[SIdx].IsEmpty())
			{
				LoadedMat = LoadObject<UMaterialInterface>(nullptr, *SlotMatPaths[SIdx]);
			}
			FStaticMaterial MatEntry(LoadedMat, SlotNames[SIdx]);
			MatEntry.ImportedMaterialSlotName = SlotNames[SIdx];
			DstMats.Add(MatEntry);
		}

		NewMesh->SetNumSourceModels(1);
		FMeshBuildSettings& BS = NewMesh->GetSourceModel(0).BuildSettings;
		BS.BuildScale3D = FVector::OneVector;
		BS.bRecomputeNormals = false;
		BS.bRecomputeTangents = false;
		BS.bRemoveDegenerates = false;
		BS.bGenerateLightmapUVs = false;
		BS.bUseFullPrecisionUVs = true;
		BS.bUseHighPrecisionTangentBasis = true;

		NewMesh->bAllowCPUAccess = SM->bAllowCPUAccess;
		NewMesh->bSupportRayTracing = SM->bSupportRayTracing;
		NewMesh->ComplexCollisionMesh = nullptr;

		UStaticMesh::FBuildMeshDescriptionsParams BuildParams;
		BuildParams.bMarkPackageDirty = true;
		BuildParams.bAllowCpuAccess = SM->bAllowCPUAccess;
		BuildParams.bCommitMeshDescription = true;
		if (!NewMesh->BuildFromMeshDescriptions({ &MeshDesc }, BuildParams))
		{
			return RecordFailure(TEXT("BuildFromMeshDescriptionsFailed"));
		}

		TArray<UStaticMesh*> PendingCompile = { NewMesh };
		FStaticMeshCompilingManager::Get().FinishCompilation(PendingCompile);

		if (const UBodySetup* SrcBody = SM->GetBodySetup())
		{
			UBodySetup* DstBody = DuplicateObject<UBodySetup>(SrcBody, NewMesh);
			if (DstBody)
			{
				DstBody->ClearFlags(RF_Transient);
				NewMesh->SetBodySetup(DstBody);
				DstBody->InvalidatePhysicsData();
				DstBody->CreatePhysicsMeshes();
			}
		}
		else
		{
			NewMesh->CreateBodySetup();
			if (UBodySetup* DstBody = NewMesh->GetBodySetup())
			{
				DstBody->ClearFlags(RF_Transient);
				DstBody->CollisionTraceFlag = CTF_UseComplexAsSimple;
				DstBody->InvalidatePhysicsData();
				DstBody->CreatePhysicsMeshes();
			}
		}

		FAssetRegistryModule::AssetCreated(NewMesh);
		NewMesh->MarkPackageDirty();

		const FString Filename = FPackageName::LongPackageNameToFilename(PkgPath, FPackageName::GetAssetPackageExtension());
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_None;
		SaveArgs.bSlowTask = false;
		SaveArgs.bWarnOfLongFilename = false;
		if (!UPackage::SavePackage(Pkg, NewMesh, *Filename, SaveArgs))
		{
			return RecordFailure(TEXT("SavePackageFailed"));
		}

		Ctx.BakedPackagePaths.Add(PkgPath);
		Ctx.PtrCache.Add(PtrKey, FullAssetPath);
		Ctx.BakedInfos.Add({ SublevelStem, FullAssetPath, SourceName, Hash8, int32(NumVerts), AddedTriangles, NumSlots });
		OutAssetPath = FullAssetPath;
		UE_LOG(LogS47WorldSnapshot, Display,
			TEXT("S47_WORLD_SNAPSHOT_BAKED_TRANSIENT asset=%s verts=%u tris=%d slots=%d source=%s"),
			*FullAssetPath, NumVerts, AddedTriangles, NumSlots, *SourceName);
		return EBakeTransientResult::Ok;
#else
		return RecordFailure(TEXT("NotEditorBuild"));
#endif
	}

	bool IsArtSublevelActor(const AActor* Actor, const AS47Web* Web)
	{
		if (!Actor) return false;
		if (const ULevel* ArtLvl = FS47WorldSnapshotAccess::ArtLevel(Web); ArtLvl && Actor->GetLevel() == ArtLvl) return true;
		if (const ULevel* Lvl = Actor->GetLevel())
		{
			if (const UPackage* Pkg = Lvl->GetOutermost(); Pkg && Pkg->GetName().Contains(TEXT("CalicheWorld_Art"))) return true;
		}
		if (Actor->GetName().Contains(TEXT("CalicheWorld_Art"))) return true;
#if WITH_EDITOR
		if (Actor->GetActorLabel().Contains(TEXT("CalicheWorld_Art"))) return true;
#endif
		for (const FName& T : Actor->Tags)
		{
			if (T.ToString().Contains(TEXT("CalicheWorld_Art"))) return true;
		}
		return false;
	}

	bool IsExcludedActor(const AActor* Actor, const AS47Web* Web, FString& OutReason)
	{
		if (!Actor) { OutReason = TEXT("NullActor"); return true; }
		if (IsArtSublevelActor(Actor, Web)) { OutReason = TEXT("CalicheWorld_Art"); return true; }
		if (const ULevel* Lvl = Actor->GetLevel())
		{
			if (const UPackage* Pkg = Lvl->GetOutermost())
			{
				const FString PkgName = Pkg->GetName();
				if (PkgName.Contains(TEXT("Caliche_TerrainRoads")) || PkgName.Contains(TEXT("Caliche_Outposts")) || PkgName.Contains(TEXT("Caliche_Town")))
				{
					OutReason = TEXT("BakedSublevel");
					return true;
				}
			}
		}
		for (const FName& T : Actor->Tags)
		{
			if (T.ToString().StartsWith(TEXT("S47SaroPart.")))
			{
				OutReason = TEXT("BakedSaroFinish");
				return true;
			}
			if (T.ToString().StartsWith(TEXT("S47Baked.")))
			{
				OutReason = TEXT("S47BakedSentinel");
				return true;
			}
		}
		if (Actor->IsA<AS47Walker>()) { OutReason = TEXT("AS47Walker"); return true; }
		if (Actor->IsA<ACameraActor>() || Actor->IsA<APlayerController>() || Actor->IsA<AGameModeBase>()) { OutReason = Actor->GetClass()->GetName(); return true; }
		if (Actor->IsA<AExponentialHeightFog>() || Actor->IsA<APostProcessVolume>()) { OutReason = Actor->GetClass()->GetName(); return true; }
		const FString Cls = Actor->GetClass()->GetName();
		if (Cls.Contains(TEXT("SkyAtmosphere")) || Cls.Contains(TEXT("VolumetricCloud")) || Cls.Contains(TEXT("Niagara"))
			|| Cls.Contains(TEXT("S47HUD")) || Cls.Contains(TEXT("S47Story")) || Cls.Contains(TEXT("WorldSettings")) || Cls.Contains(TEXT("Navigation")))
		{
			OutReason = Cls;
			return true;
		}
		return false;
	}

	bool IsExcludedComponent(
		const UActorComponent* Comp,
		const AS47Web* Web,
		const TSet<int32>& ExcludedWebNodes,
		const TSet<const UActorComponent*>& ExcludedComps,
		FString& OutReason)
	{
		if (!Comp || !Comp->IsRegistered()) { OutReason = TEXT("Unregistered"); return true; }
		if (ExcludedComps.Contains(Comp)) { OutReason = TEXT("WebExcludedComponent"); return true; }

		const FString Cls = Comp->GetClass()->GetName();
		if (Cls.Contains(TEXT("Niagara"))) { OutReason = TEXT("NiagaraComponent"); return true; }
		if (Comp->IsA<USkeletalMeshComponent>()) { OutReason = TEXT("SkeletalMeshComponent"); return true; }
		if (Comp->IsA<UShapeComponent>()) { OutReason = Cls; return true; }
		if (Comp->IsA<UMaterialBillboardComponent>()) { OutReason = TEXT("MaterialBillboardComponent"); return true; }
		if (Comp->IsA<UTextRenderComponent>()) { OutReason = TEXT("TextRenderComponent"); return true; }
		if (Comp->IsA<UPostProcessComponent>() || Comp->IsA<ULocalFogVolumeComponent>() || Comp->IsA<UExponentialHeightFogComponent>()
			|| Comp->IsA<USkyLightComponent>() || Comp->IsA<USkyAtmosphereComponent>() || Comp->IsA<UVolumetricCloudComponent>())
		{
			OutReason = Cls;
			return true;
		}

		// Sky/sun directional lights are dynamic time-of-day lights, not static baked lights
		if (Comp->IsA<UDirectionalLightComponent>())
		{
			OutReason = TEXT("SkyDirectionalLight");
			return true;
		}

		const UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Comp);
		const ULightComponent* Light = Cast<ULightComponent>(Comp);
		const UDecalComponent* Decal = Cast<UDecalComponent>(Comp);
		if (!Prim && !Light && !Decal) { OutReason = Cls; return true; }

		if (Prim)
		{
			if (Prim->bHiddenInGame || !Prim->IsVisible()) { OutReason = TEXT("HiddenOrInvisible"); return true; }
			if (Prim->ComponentTags.Contains(S47Gaze::LookProxyTag)) { OutReason = TEXT("LookProxy"); return true; }
			if (Prim->ComponentTags.Contains(S47CalicheLift::HiddenOldTag())) { OutReason = TEXT("HiddenOldLiftPart"); return true; }

			if (Web)
			{
				const int32 NodeIdx = Web->NodeOf(Prim);
				if (NodeIdx >= 0 && ExcludedWebNodes.Contains(NodeIdx)) { OutReason = TEXT("ExcludedWebNode"); return true; }
			}
		}

		if (Light && !Light->IsVisible())
		{
			bool bCaptureHiddenOutpostLight = false;
			for (const FName& T : Light->ComponentTags)
			{
				const FString TS = T.ToString();
				if (TS.StartsWith(TEXT("S47Light.motel.")) || TS.StartsWith(TEXT("S47Light.farm."))
					|| TS.StartsWith(TEXT("S47Light.station01.")) || TS.StartsWith(TEXT("S47Light.land.")))
				{
					bCaptureHiddenOutpostLight = true;
					break;
				}
			}
			if (!bCaptureHiddenOutpostLight)
			{
				OutReason = TEXT("HiddenLight");
				return true;
			}
		}
		if (Decal && (Decal->bHiddenInGame || !Decal->IsVisible())) { OutReason = TEXT("HiddenDecal"); return true; }

		const FString CompName = Comp->GetName();
		const FString NodeName = Prim ? FS47WorldSnapshotAccess::NodeNameOf(Web, Prim) : FString();

		const FString BaseName = Comp->GetFName().GetPlainNameString();
		// Dynamic door leaves (not frames; Mesa_Door is baked open static)
		if (BaseName == TEXT("S47ShedDoorLeaf") || BaseName == TEXT("S47CemeteryGateBar")
			|| BaseName == TEXT("EastWing_DoorOpen") || BaseName == TEXT("EastWing_DoorClosed") || BaseName == TEXT("EastWing_GarageClosed")
			|| BaseName == TEXT("EastWingNative_SM_EW_PersonnelDoor") || BaseName == TEXT("EastWingNative_SM_EW_RollUpDoor") || BaseName == TEXT("EastWingNative_SM_EW_ServiceDoor")
			|| BaseName == TEXT("S47GasBayLeaf") || BaseName == TEXT("S47GasBayBar")
			|| BaseName == TEXT("S47GasBayHandle") || BaseName == TEXT("S47GasBayStrap")
			|| CompName.StartsWith(TEXT("S47OldDoor")) || BaseName == TEXT("S47VisitBacaDoor")
			|| NodeName == TEXT("annex.objs.restroomDoor") || NodeName.StartsWith(TEXT("ff:olddoor:")))
		{
			OutReason = TEXT("DynamicDoorLeaf");
			return true;
		}
		if (!Comp->ComponentHasTag(TEXT("S47StaticLand")) && (CompName.StartsWith(TEXT("S47LandCairn_"))
			|| CompName.StartsWith(TEXT("S47LandShack_"))
			|| CompName.StartsWith(TEXT("S47LandMine_"))
			|| CompName.StartsWith(TEXT("S47LandMineCave_"))
			|| CompName.StartsWith(TEXT("S47LandMill_"))
			|| CompName.StartsWith(TEXT("S47Place_"))))
		{
			OutReason = TEXT("DynamicLandPlace");
			return true;
		}
		if (NodeName.StartsWith(TEXT("town-remodel:")) && (NodeName.Contains(TEXT("Leaf")) || NodeName.EndsWith(TEXT("Door"))) && !NodeName.Contains(TEXT("Frame")))
		{
			OutReason = TEXT("DynamicDoorLeaf");
			return true;
		}
		if (CompName == TEXT("TripoBenchRadio") || CompName.StartsWith(TEXT("TripoBenchRadio")))
		{
			OutReason = TEXT("DynamicInteractiveProp");
			return true;
		}
		if (CompName.Contains(TEXT("gasRollUp")) || NodeName.Contains(TEXT("gasRollUp")))
		{
			OutReason = TEXT("DynamicDoorLeaf");
			return true;
		}
		// Outposts dynamic/animated/drifting props & runtime lamps
		if (NodeName == TEXT("motel-v2:live-room6-window") || CompName == TEXT("motel-v2:live-room6-window")
			|| NodeName.StartsWith(TEXT("highway:ranch:")) || NodeName.StartsWith(TEXT("farm:gate:"))
			|| NodeName == TEXT("s1receiverDial") || CompName.Contains(TEXT("SM_FieldKit_ReceiverDial"))
			|| CompName.StartsWith(TEXT("S47StreetLamp_motel_"))
			|| CompName.StartsWith(TEXT("S47TrafoLamp")) || CompName.StartsWith(TEXT("S47FarmLamp")) || CompName.StartsWith(TEXT("S47SignLamp"))
			|| CompName.StartsWith(TEXT("S47LandCairn_"))
			|| CompName == TEXT("S47LandShack_Door") || CompName == TEXT("S47LandShack_Calendar")
			|| CompName == TEXT("S47LandShack_Page") || CompName == TEXT("S47LandShack_Glass") || CompName == TEXT("S47LandShack_LampGlass"))
		{
			OutReason = TEXT("DynamicOutpostProp");
			return true;
		}
		if (CompName.StartsWith(TEXT("S47LandMill_"))
			&& (CompName.EndsWith(TEXT("_Head")) || CompName.EndsWith(TEXT("_Wheel")) || CompName.EndsWith(TEXT("_Rod"))
				|| CompName.EndsWith(TEXT("_Float")) || CompName.EndsWith(TEXT("_Lid")) || CompName.EndsWith(TEXT("_Page"))
				|| CompName.EndsWith(TEXT("_VaneLabel")) || CompName.EndsWith(TEXT("_WireRun"))
				|| CompName.Contains(TEXT("_WireKnot")) || CompName.EndsWith(TEXT("_LidWire")) || CompName.EndsWith(TEXT("_Ground"))))
		{
			OutReason = TEXT("DynamicWindmillPart");
			return true;
		}

		// Dynamic NPCs / creatures / animals / vehicles
		for (const TCHAR* DynPrefix : {
			TEXT("S47Animal"), TEXT("S47WildLife"), TEXT("TripoNPC"), TEXT("TripoHereford"),
			TEXT("S47Figure"), TEXT("PaleBody"), TEXT("S47Creature"), TEXT("S47CraftBody"),
			TEXT("S47Balloon"), TEXT("S47Visitor")
		})
		{
			if (CompName.StartsWith(DynPrefix)) { OutReason = TEXT("DynamicNpcOrCreature"); return true; }
		}

		if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp))
		{
			UStaticMesh* SM = SMC->GetStaticMesh();
			if (!SM) { OutReason = TEXT("NullStaticMesh"); return true; }
			const FString MeshPath = SM->GetPathName();
			if (MeshPath.Contains(TEXT("/TripoFleet/")) || MeshPath.Contains(TEXT("SM_Saro07_"))
				|| MeshPath.Contains(TEXT("SM_Jeep2_")) || MeshPath.Contains(TEXT("SM_TripoJeep_"))
				|| MeshPath.Contains(TEXT("/TripoCreatures/")) || MeshPath.Contains(TEXT("/TripoNPCs/")))
			{
				OutReason = TEXT("DynamicVehicleOrNpcMesh");
				return true;
			}
			if (MeshPath.Contains(TEXT("SM_EW_PersonnelDoor")) || MeshPath.Contains(TEXT("SM_EW_RollUpDoor")) || MeshPath.Contains(TEXT("SM_EW_ServiceDoor"))
				|| MeshPath.Contains(TEXT("gas_station_RollUp")))
			{
				OutReason = TEXT("DynamicDoorLeaf");
				return true;
			}
			// Dynamic RenderTarget screens
			for (int32 Slot = 0; Slot < SMC->GetNumMaterials(); ++Slot)
			{
				if (UsesDynamicRenderTarget(SMC->GetMaterial(Slot)))
				{
					OutReason = TEXT("DynamicRenderTargetScreen");
					return true;
				}
			}
		}

		return false;
	}

	bool MatchesFarmNameOrTag(const FString& Name, const FString& Node, const TArray<FName>& Tags)
	{
		if (Node.StartsWith(TEXT("farm:")) || Node.StartsWith(TEXT("highway:ranch:"))) return true;
		if (Name.StartsWith(TEXT("S47Farm")) || Name.Contains(TEXT("S47FarmWindmill"))
			|| Name.StartsWith(TEXT("FarmGroundPatch")) || Name.StartsWith(TEXT("FarmGroundDecal"))
			|| Name.StartsWith(TEXT("S47Herd")) || Name == TEXT("BarnDay") || Name.StartsWith(TEXT("BarnDay")))
		{
			return true;
		}
		for (const FName& T : Tags)
		{
			const FString TS = T.ToString();
			if (TS.StartsWith(TEXT("farm:")) || TS.Contains(TEXT("S47Farm")) || TS.Contains(TEXT("FarmWorld")) || TS.Contains(TEXT("BarnDay")))
			{
				return true;
			}
		}
		return false;
	}

	bool MatchesFarmAttachChain(
		const UActorComponent* Comp,
		const AS47Web* Web,
		const TMap<const USceneComponent*, FString>& SceneNodeNames)
	{
		const USceneComponent* Cur = Cast<USceneComponent>(Comp);
		for (int32 Guard = 0; Cur && Guard < 32; ++Guard)
		{
			const FString CurName = Cur->GetName();
			FString CurNode;
			if (const FString* Found = SceneNodeNames.Find(Cur))
			{
				CurNode = *Found;
			}
			else if (const UPrimitiveComponent* CurPrim = Cast<UPrimitiveComponent>(Cur))
			{
				CurNode = FS47WorldSnapshotAccess::NodeNameOf(Web, CurPrim);
			}
			if (MatchesFarmNameOrTag(CurName, CurNode, Cur->ComponentTags))
			{
				return true;
			}
			Cur = Cur->GetAttachParent();
		}
		return false;
	}

	bool ClassifyComponent(
		const UActorComponent* Comp,
		const AS47Web* Web,
		const TMap<const USceneComponent*, FString>& SceneNodeNames,
		const FVector& WorldLocUE,
		ESublevelId& OutSublevel,
		FString& OutCategory,
		FString& OutSourceHint)
	{
		const FString CompName = Comp->GetName();
		const UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Comp);
		const int32 NodeIdx = (Web && Prim) ? Web->NodeOf(Prim) : -1;
		FString NodeName = (Web && Prim) ? FS47WorldSnapshotAccess::NodeNameOf(Web, Prim) : FString();
		if (NodeName.IsEmpty())
		{
			if (const USceneComponent* SC = Cast<USceneComponent>(Comp))
			{
				if (const FString* Found = SceneNodeNames.Find(SC)) NodeName = *Found;
			}
		}
		FString MeshPath;
		if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp); SMC && SMC->GetStaticMesh())
		{
			MeshPath = SMC->GetStaticMesh()->GetPathName();
		}
		FString DecalMatPath;
		if (const UDecalComponent* DC = Cast<UDecalComponent>(Comp))
		{
			DecalMatPath = ResolvePersistentMaterialPath(DC->GetDecalMaterial());
		}

		// 1) Farm / HighwayRanch / Land places (Outposts)
		if (CompName.StartsWith(TEXT("S47Place_trough")) || CompName.StartsWith(TEXT("S47Land")) || CompName.StartsWith(TEXT("S47Impact")))
		{
			OutSublevel = ESublevelId::Outposts;
			OutCategory = (CompName.StartsWith(TEXT("S47LandMill_")) && WorldLocUE.X > 400000.0 && FMath::Abs(WorldLocUE.Y - 21300.0) < 12000.0)
				? TEXT("Farm") : TEXT("LandPlaces");
			OutSourceHint = (OutCategory == TEXT("Farm")) ? TEXT("S47FarmWindmill") : TEXT("FS47Places");
			return true;
		}
		const bool bTownOrSiteNotFarm = CompName.StartsWith(TEXT("S47TempSite_"))
			|| CompName.StartsWith(TEXT("TownRemodel"))
			|| CompName.StartsWith(TEXT("S47Homes"))
			|| CompName.StartsWith(TEXT("S47NewHomes"))
			|| CompName.StartsWith(TEXT("S47Place_"))
			|| NodeName.StartsWith(TEXT("town-remodel:"))
			|| WorldLocUE.Y > 180000.0;
		const bool bFarmAssetFallback = !bTownOrSiteNotFarm && (
			MeshPath.Contains(TEXT("/FarmBuildings/")) || MeshPath.Contains(TEXT("/FarmDressing/"))
			|| MeshPath.Contains(TEXT("/AldereteV2/")) || MeshPath.Contains(TEXT("/Lived/Farm"))
			|| MeshPath.Contains(TEXT("/Lived/Farmyard/"))
			|| DecalMatPath.Contains(TEXT("/FarmBuildings/")) || DecalMatPath.Contains(TEXT("/Lived/Farm"))
			|| DecalMatPath.Contains(TEXT("/AldereteV2/")));
		if (MatchesFarmNameOrTag(CompName, NodeName, Comp->ComponentTags)
			|| MatchesFarmAttachChain(Comp, Web, SceneNodeNames)
			|| bFarmAssetFallback)
		{
			OutSublevel = ESublevelId::Outposts;
			OutCategory = TEXT("Farm");
			OutSourceHint = TEXT("S47FarmWorld");
			return true;
		}

		// 2) MotelV2 (Outposts)
		if (NodeName.StartsWith(TEXT("motel-v2:"))
			|| CompName.StartsWith(TEXT("S47Motel"))
			|| MeshPath.Contains(TEXT("/MotelV2/"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.motel.group"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.room6.group")))
		{
			OutSublevel = ESublevelId::Outposts;
			OutCategory = TEXT("Motel");
			OutSourceHint = TEXT("S47MotelV2");
			return true;
		}

		// 3) Station01 (Outposts)
		if (NodeName.StartsWith(TEXT("SM_FieldStation_")) || NodeName.StartsWith(TEXT("SM_FieldKit_"))
			|| NodeName == TEXT("stationGround") || NodeName == TEXT("stationCorridorGround")
			|| CompName.Contains(TEXT("Station01"))
			|| MeshPath.Contains(TEXT("SM_FieldStation_")) || MeshPath.Contains(TEXT("SM_FieldKit_"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.site.group")))
		{
			OutSublevel = ESublevelId::Outposts;
			OutCategory = TEXT("Station01");
			OutSourceHint = TEXT("S47Station01Fix");
			return true;
		}

		// 4) HighwayLandscapeRoot & TerrainRoads (TerrainRoads)
		if ((Web && NodeIdx >= 0 && Web->IsHighwayShared(NodeIdx))
			|| FS47WorldSnapshotAccess::IsHighwayAttached(Web, Comp, SceneNodeNames)
			|| CompName.StartsWith(TEXT("TerrainOwned_")) || CompName.StartsWith(TEXT("PlayaPatch_"))
			|| CompName.StartsWith(TEXT("S47Mesas")) || CompName.StartsWith(TEXT("S47SlopePlants"))
			|| CompName.StartsWith(TEXT("RouteNature_"))
			|| NodeName.StartsWith(TEXT("highway:")) || NodeName.StartsWith(TEXT("nature:"))
			|| NodeName.StartsWith(TEXT("prop:streetGroundNature")) || NodeName == TEXT("prop:streetGroundMesas")
			|| MeshPath.Contains(TEXT("/FreeformTerrain/")) || MeshPath.Contains(TEXT("SM_S47_PowerWireSpan"))
			|| MeshPath.Contains(TEXT("telephone_poles_")))
		{
			OutSublevel = ESublevelId::TerrainRoads;
			if (NodeName.StartsWith(TEXT("highway:power:")) || MeshPath.Contains(TEXT("PowerWire")) || MeshPath.Contains(TEXT("telephone_poles_")))
				OutCategory = TEXT("PowerLines");
			else if (MeshPath.Contains(TEXT("SM_FF_Ground_Road")) || MeshPath.Contains(TEXT("PlayaPatch")) || CompName.StartsWith(TEXT("PlayaPatch_")))
				OutCategory = TEXT("Terrain");
			else if (MeshPath.Contains(TEXT("SM_FF_Range")) || CompName.StartsWith(TEXT("S47Mesas")))
				OutCategory = TEXT("Mesas");
			else if (CompName.StartsWith(TEXT("RouteNature_")) || CompName.StartsWith(TEXT("S47SlopePlants")) || CompName.StartsWith(TEXT("TerrainOwned_")) || NodeName.StartsWith(TEXT("nature:")) || NodeName.StartsWith(TEXT("highway:overlap:")))
				OutCategory = TEXT("Nature");
			else
				OutCategory = TEXT("Roads");
			OutSourceHint = TEXT("HighwayLandscapeRoot");
			return true;
		}
		if (CompName.StartsWith(TEXT("S47StreetLamp")))
		{
			// Street lamps south of Z=1920m belong to Caliche town; others along the highway corridor belong to TerrainRoads
			if (WorldLocUE.Y > 192000.0)
			{
				OutSublevel = ESublevelId::Town;
				OutCategory = TEXT("StreetLamps");
				OutSourceHint = TEXT("S47StreetLamps");
			}
			else
			{
				OutSublevel = ESublevelId::TerrainRoads;
				OutCategory = TEXT("Roads");
				OutSourceHint = TEXT("S47StreetLamps");
			}
			return true;
		}

		// 5) Caliche Town (TownRemodel, TownSites, CalicheHomes, MesaDiner, OneStation/NightShift, Town)
		if (NodeName.StartsWith(TEXT("town-remodel:")) || CompName.StartsWith(TEXT("TownRemodel"))
			|| CompName.StartsWith(TEXT("FabTownDecal_"))
			|| MeshPath.Contains(TEXT("/TownRemodel/")) || MeshPath.Contains(TEXT("/Free/Town/")))
		{
			OutSublevel = ESublevelId::Town;
			OutCategory = TEXT("TownRemodel");
			OutSourceHint = TEXT("S47TownRemodel");
			return true;
		}
		if (CompName.StartsWith(TEXT("S47Site")) || CompName.StartsWith(TEXT("S47Temp")) || CompName.StartsWith(TEXT("S47Cemetery")) || CompName.StartsWith(TEXT("S47Breather")))
		{
			OutSublevel = ESublevelId::Town;
			OutCategory = TEXT("TownSites");
			OutSourceHint = TEXT("S47TownSites");
			return true;
		}
		if (NodeName.StartsWith(TEXT("prop:mesa")) || CompName.StartsWith(TEXT("MesaDinerV2")) || MeshPath.Contains(TEXT("SM_Mesa_")) || MeshPath.Contains(TEXT("/Diner/"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.diner.group")))
		{
			OutSublevel = ESublevelId::Town;
			OutCategory = TEXT("MesaDiner");
			OutSourceHint = TEXT("S47MesaDiner");
			return true;
		}
		if (MeshPath.Contains(TEXT("/CalicheService/")) || CompName.StartsWith(TEXT("Cosmos_")) || CompName.StartsWith(TEXT("Standin_"))
			|| CompName.StartsWith(TEXT("S47Grime_")) || CompName.StartsWith(TEXT("S47Lift")) || CompName.StartsWith(TEXT("PropLit"))
			|| CompName.Contains(TEXT("Midnight")) || NodeName.Contains(TEXT("gasStation")) || NodeName.Contains(TEXT("gasCanopy")) || NodeName.Contains(TEXT("gasSign")))
		{
			OutSublevel = ESublevelId::Town;
			OutCategory = TEXT("GasStation");
			OutSourceHint = TEXT("S47OneStation");
			return true;
		}
		const USceneComponent* AttachParent = Cast<USceneComponent>(Comp) ? Cast<USceneComponent>(Comp)->GetAttachParent() : nullptr;
		const bool bUnderLivedLot = AttachParent && AttachParent->GetName().StartsWith(TEXT("LivedLot_"));
		if (MeshPath.Contains(TEXT("/CalicheHomes/")) || MeshPath.Contains(TEXT("/TownBuildings/"))
			|| CompName.StartsWith(TEXT("S47CalicheStem_")) || CompName.StartsWith(TEXT("LivedHouse")) || CompName.StartsWith(TEXT("LivedLot_"))
			|| bUnderLivedLot
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.town.group"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.oldroad.group")))
		{
			OutSublevel = ESublevelId::Town;
			OutCategory = TEXT("TownBuildings");
			OutSourceHint = TEXT("S47CalicheHomes");
			return true;
		}

		// 6) SARO Observatory (SaroV2, SaroRooms, SaroSite, SaroArrival, SaroBatchB, EastWing, SaroToilet, SARO base)
		if (NodeName.StartsWith(TEXT("saro:v2:")) || MeshPath.Contains(TEXT("/Saro1986/V2/"))
			|| DecalMatPath.Contains(TEXT("M_SaroHero_")))
		{
			OutSublevel = ESublevelId::SARO;
			OutCategory = (MeshPath.Contains(TEXT("MonumentSign")) || DecalMatPath.Contains(TEXT("M_SaroHero_"))) ? TEXT("Arrival") : TEXT("SaroV2");
			OutSourceHint = TEXT("S47SaroV2");
			return true;
		}
		if (NodeName.StartsWith(TEXT("saro:rooms:")) || CompName.StartsWith(TEXT("SaroCorridor")) || CompName.StartsWith(TEXT("SaroControl"))
			|| MeshPath.Contains(TEXT("/SaroInteriors/")))
		{
			OutSublevel = ESublevelId::SARO;
			OutCategory = TEXT("Interiors");
			OutSourceHint = TEXT("S47SaroRooms");
			return true;
		}
		if (MeshPath.Contains(TEXT("/SaroSite/")) || MeshPath.Contains(TEXT("SM_SaroPark_")) || CompName.StartsWith(TEXT("SaroSite")))
		{
			OutSublevel = ESublevelId::SARO;
			OutCategory = TEXT("Site");
			OutSourceHint = TEXT("S47SaroSite");
			return true;
		}
		if (CompName.StartsWith(TEXT("SaroBatchB")))
		{
			OutSublevel = ESublevelId::SARO;
			OutCategory = TEXT("BatchB");
			OutSourceHint = TEXT("S47SaroBatchB");
			return true;
		}
		if (CompName.StartsWith(TEXT("EastWing")) || MeshPath.Contains(TEXT("/EastWing/")))
		{
			OutSublevel = ESublevelId::SARO;
			OutCategory = TEXT("EastWing");
			OutSourceHint = TEXT("S47EastWing");
			return true;
		}
		if (CompName.Contains(TEXT("Toilet")) || MeshPath.Contains(TEXT("/SaroToiletV2/")) || NodeName.StartsWith(TEXT("saro:toilet")))
		{
			OutSublevel = ESublevelId::SARO;
			OutCategory = TEXT("Toilet");
			OutSourceHint = TEXT("S47SaroToilet");
			return true;
		}
		if (CompName.StartsWith(TEXT("S47ArrayFence")) || CompName == TEXT("ArrayGroundFootings")
			|| CompName.StartsWith(TEXT("S47Substation")) || CompName.StartsWith(TEXT("S47Records"))
			|| CompName.StartsWith(TEXT("S47SaroFix")) || CompName.StartsWith(TEXT("S47PhotoLab"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("ext.group"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("room.group"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("annex.group"))
			|| FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("world.grounds.group")))
		{
			OutSublevel = ESublevelId::SARO;
			if (FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("room.group"))) OutCategory = TEXT("ControlRoom");
			else if (FS47WorldSnapshotAccess::IsUnderWebHandle(Web, NodeIdx, TEXT("annex.group")) || CompName.StartsWith(TEXT("S47Records"))) OutCategory = TEXT("Annex");
			else OutCategory = TEXT("Exterior");
			OutSourceHint = TEXT("SARO");
			return true;
		}

		// Spatial fallback by canonical world coordinate bands (cm)
		// Station01: (0, 800000, 0); Motel: (-250, 65000, -218); SARO: |X| < 350000 && |Y| < 50000; Town: X > 750000 && Y > 192000; Road/Land: X > 400000
		if (WorldLocUE.Y > 750000.0 && FMath::Abs(WorldLocUE.X) < 100000.0)
		{
			OutSublevel = ESublevelId::Outposts;
			OutCategory = TEXT("Station01");
			OutSourceHint = TEXT("SpatialStation01");
			return true;
		}
		if (FMath::Abs(WorldLocUE.X) < 50000.0 && WorldLocUE.Y >= 64500.0 && WorldLocUE.Y < 74000.0)
		{
			OutSublevel = ESublevelId::Outposts;
			OutCategory = TEXT("Motel");
			OutSourceHint = TEXT("SpatialMotel");
			return true;
		}
		if (WorldLocUE.X > 450000.0 && WorldLocUE.Y > 192000.0 && WorldLocUE.Y < 245000.0 && FMath::Abs(WorldLocUE.X - 800000.0) < 25000.0)
		{
			OutSublevel = ESublevelId::Town;
			OutCategory = TEXT("TownProps");
			OutSourceHint = TEXT("SpatialTown");
			return true;
		}
		if (WorldLocUE.X > 400000.0)
		{
			OutSublevel = ESublevelId::TerrainRoads;
			OutCategory = TEXT("TerrainProps");
			OutSourceHint = TEXT("SpatialRoad");
			return true;
		}

		OutSublevel = ESublevelId::SARO;
		OutCategory = TEXT("Exterior");
		OutSourceHint = TEXT("SpatialSaro");
		return true;
	}

	void CapturePass(
		UWorld* World,
		const AS47Web* Web,
		const TMap<const USceneComponent*, FString>& SceneNodeNames,
		const TSet<ESublevelId>& AllowedSublevels,
		const TSet<FString>* AllowedOutpostCategories,
		const TSet<int32>& ExcludedWebNodes,
		const TSet<const UActorComponent*>& ExcludedComps,
		TSet<const UActorComponent*>& VisitedComps,
		FSublevelBucket (&Buckets)[int32(ESublevelId::Num)],
		FBakeTransientContext& BakeCtx,
		TMap<FString, int32>& ExcludedByClass,
		TMap<FString, int32>& ExcludedByOwner)
	{
		if (!World) return;

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			const AActor* Actor = *It;
			FString ActorReason;
			if (IsExcludedActor(Actor, Web, ActorReason))
			{
				ExcludedByClass.FindOrAdd(ActorReason) += 1;
				ExcludedByOwner.FindOrAdd(Actor ? Actor->GetName() : TEXT("Null")) += 1;
				continue;
			}

			const FString OwnerName = Actor->GetName();
#if WITH_EDITOR
			const FString ActorLabel = Actor->GetActorLabel();
#else
			const FString ActorLabel = OwnerName;
#endif

			for (UActorComponent* Comp : Actor->GetComponents())
			{
				if (!Comp || VisitedComps.Contains(Comp)) continue;

				const USceneComponent* SceneComp = Cast<USceneComponent>(Comp);
				const FVector WorldLoc = SceneComp ? SceneComp->GetComponentLocation() : Actor->GetActorLocation();

				ESublevelId SubId = ESublevelId::SARO;
				FString Category;
				FString SourceHint;
				if (!ClassifyComponent(Comp, Web, SceneNodeNames, WorldLoc, SubId, Category, SourceHint)) continue;
				if (!AllowedSublevels.Contains(SubId)) continue;
				if (SubId == ESublevelId::Outposts && AllowedOutpostCategories && !AllowedOutpostCategories->Contains(Category)) continue;

				FString CompReason;
				if (IsExcludedComponent(Comp, Web, ExcludedWebNodes, ExcludedComps, CompReason))
				{
					ExcludedByClass.FindOrAdd(CompReason) += 1;
					ExcludedByOwner.FindOrAdd(OwnerName) += 1;
					continue;
				}

				VisitedComps.Add(Comp);
				FSublevelBucket& Bucket = Buckets[int32(SubId)];
				const FString AreaStr = SublevelAreaName(SubId);
				const FString SourceOwnerStr = SourceHint.IsEmpty() ? OwnerName : (OwnerName + TEXT(":") + SourceHint);

				if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp))
				{
					UStaticMesh* SM = SMC->GetStaticMesh();
					if (!SM) continue;

					FMeshRec Rec;
					Rec.Location = SMC->GetComponentLocation();
					Rec.Rotation = SMC->GetComponentRotation();
					Rec.Scale3D = SMC->GetComponentScale();

					const FString RawMeshPath = SM->GetPathName();
					const bool bTrans = IsTransientStaticMesh(SM);
					if (bTrans)
					{
						FString BakedAssetPath, FailReason;
						const EBakeTransientResult BakeRes = BakeTransientStaticMesh(SM, SubId, Comp->GetName(), BakeCtx, BakedAssetPath, FailReason);
						if (BakeRes == EBakeTransientResult::Ok)
						{
							Rec.StaticMesh = BakedAssetPath;
							Rec.bTransientMesh = false;
							Rec.bBakedFromTransient = true;
						}
						else if (BakeRes == EBakeTransientResult::EmptyCut)
						{
							ExcludedByClass.FindOrAdd(TEXT("EmptyCutTransientMesh")) += 1;
							ExcludedByOwner.FindOrAdd(OwnerName) += 1;
							continue;
						}
						else
						{
							Rec.StaticMesh = RawMeshPath;
							Rec.bTransientMesh = true;
							Rec.bBakedFromTransient = false;
							if (Web)
							{
								const int32 N = Web->NodeOf(SMC);
								Rec.FallbackStaticMesh = FS47WorldSnapshotAccess::FallbackGeoPath(Web, N);
							}
						}
					}
					else
					{
						Rec.StaticMesh = RawMeshPath;
						Rec.bTransientMesh = false;
						Rec.bBakedFromTransient = false;
					}

					const int32 NumMats = SMC->GetNumMaterials();
					for (int32 Slot = 0; Slot < NumMats; ++Slot)
					{
						UMaterialInterface* Mat = SMC->GetMaterial(Slot);
						const FString MatPath = ResolvePersistentMaterialPath(Mat);
						if (!MatPath.IsEmpty())
						{
							Rec.MaterialOverrides.Add({ Slot, MatPath });
						}
					}
					if (SubId == ESublevelId::Town)
					{
						for (FName Tag : SMC->ComponentTags)
							if (Tag.ToString().StartsWith(TEXT("S47TownPart."))) Rec.DynamicRoleTag = Tag.ToString();
					}
					Rec.bReceivesDecals = SMC->bReceivesDecals;
					Rec.bCastShadow = SMC->CastShadow != 0;
					Rec.bVisible = SMC->IsVisible() && !SMC->bHiddenInGame;
					Rec.CollisionEnabled = CollisionEnabledStr(SMC->GetCollisionEnabled());
					Rec.CollisionProfile = SMC->GetCollisionProfileName().ToString();
					Rec.VisibilityResponse = CollisionResponseStr(SMC->GetCollisionResponseToChannel(ECC_Visibility));
					Rec.Area = AreaStr;
					Rec.Category = Category;
					Rec.SourceOwner = SourceOwnerStr;
					Rec.ActorLabel = ActorLabel;
					Rec.ComponentName = Comp->GetName();

					if (const UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(SMC))
					{
						Rec.bIsHISM = true;
						Rec.CullStart = ISM->InstanceStartCullDistance;
						Rec.CullEnd = ISM->InstanceEndCullDistance;
						const int32 NumCustom = FMath::Max(0, ISM->NumCustomDataFloats);
						Rec.NumCustomDataFloats = NumCustom;
						const int32 Count = ISM->GetInstanceCount();
						Rec.Instances.Reserve(Count);
						for (int32 K = 0; K < Count; ++K)
						{
							FTransform InstWorld;
							if (!ISM->GetInstanceTransform(K, InstWorld, true)) continue;
							// Skip scaled-to-zero culled instances (MotelV2, TownSites, etc.)
							if (InstWorld.GetScale3D().GetAbsMax() < 1e-4) continue;
							FInstRec IR;
							IR.Location = InstWorld.GetLocation();
							IR.Rotation = InstWorld.Rotator();
							IR.Scale3D = InstWorld.GetScale3D();
							if (NumCustom > 0)
							{
								IR.CustomData.Reserve(NumCustom);
								for (int32 CIdx = 0; CIdx < NumCustom; ++CIdx)
								{
									const int32 FlatIdx = K * NumCustom + CIdx;
									IR.CustomData.Add(ISM->PerInstanceSMCustomData.IsValidIndex(FlatIdx) ? ISM->PerInstanceSMCustomData[FlatIdx] : 0.0f);
								}
							}
							Rec.Instances.Add(MoveTemp(IR));
						}
						if (Rec.Instances.IsEmpty()) continue;
					}

					Bucket.Meshes.Add(MoveTemp(Rec));
				}
				else if (const ULightComponent* LC = Cast<ULightComponent>(Comp))
				{
					FLightRec Rec;
					Rec.Location = LC->GetComponentLocation();
					Rec.Rotation = LC->GetComponentRotation();
					Rec.Scale3D = LC->GetComponentScale();
					Rec.Intensity = LC->Intensity;
					Rec.LightColor = LC->GetLightColor();
					Rec.bCastShadows = LC->CastShadows != 0;
					Rec.bVisible = LC->IsVisible();
					Rec.Area = AreaStr;
					Rec.Category = Category;
					Rec.SourceOwner = SourceOwnerStr;
					Rec.ActorLabel = ActorLabel;
					Rec.ComponentName = Comp->GetName();
					Rec.DynamicRoleTag = FS47WorldSnapshotAccess::FindLightRoleTag(Web, LC, AreaStr, Comp->GetName(), SceneNodeNames);

					if (const USpotLightComponent* Spot = Cast<USpotLightComponent>(LC))
					{
						Rec.LightType = TEXT("Spot");
						Rec.IntensityUnits = LightUnitsStr(Spot->IntensityUnits);
						Rec.AttenuationRadius = Spot->AttenuationRadius;
						Rec.SourceRadius = Spot->SourceRadius;
						Rec.InnerConeAngle = Spot->InnerConeAngle;
						Rec.OuterConeAngle = Spot->OuterConeAngle;
					}
					else if (const UPointLightComponent* Pt = Cast<UPointLightComponent>(LC))
					{
						Rec.LightType = TEXT("Point");
						Rec.IntensityUnits = LightUnitsStr(Pt->IntensityUnits);
						Rec.AttenuationRadius = Pt->AttenuationRadius;
						Rec.SourceRadius = Pt->SourceRadius;
					}
					else if (const URectLightComponent* Rect = Cast<URectLightComponent>(LC))
					{
						Rec.LightType = TEXT("Rect");
						Rec.IntensityUnits = LightUnitsStr(Rect->IntensityUnits);
						Rec.AttenuationRadius = Rect->AttenuationRadius;
						Rec.SourceWidth = Rect->SourceWidth;
						Rec.SourceHeight = Rect->SourceHeight;
					}
					else
					{
						Rec.LightType = TEXT("Point");
						Rec.IntensityUnits = TEXT("Unitless");
					}

					Bucket.Lights.Add(MoveTemp(Rec));
				}
				else if (const UDecalComponent* DC = Cast<UDecalComponent>(Comp))
				{
					const FString MatPath = ResolvePersistentMaterialPath(DC->GetDecalMaterial());
					if (MatPath.IsEmpty()) continue;

					FDecalRec Rec;
					Rec.Location = DC->GetComponentLocation();
					Rec.Rotation = DC->GetComponentRotation();
					Rec.Scale3D = DC->GetComponentScale();
					Rec.DecalMaterial = MatPath;
					Rec.DecalSize = DC->DecalSize;
					Rec.bVisible = DC->IsVisible() && !DC->bHiddenInGame;
					Rec.Area = AreaStr;
					Rec.Category = Category;
					Rec.SourceOwner = SourceOwnerStr;
					Rec.ActorLabel = ActorLabel;
					Rec.ComponentName = Comp->GetName();
					Bucket.Decals.Add(MoveTemp(Rec));
				}
			}
		}
	}

	FString StripAreaPrefix(const FString& FullId)
	{
		int32 Colon = INDEX_NONE;
		if (FullId.FindChar(TEXT(':'), Colon)) return FullId.Mid(Colon + 1);
		return FullId;
	}

	FString FormatRadiusNumber(double R)
	{
		if (FMath::IsNearlyEqual(R, FMath::RoundToDouble(R), 1e-4))
		{
			return FString::Printf(TEXT("%d"), FMath::RoundToInt32(R));
		}
		FString S = FString::Printf(TEXT("%.2f"), R);
		while (S.EndsWith(TEXT("0"))) S.LeftChopInline(1);
		if (S.EndsWith(TEXT("."))) S.LeftChopInline(1);
		return S;
	}

	void BuildAnchorRecords(FSublevelBucket (&Buckets)[int32(ESublevelId::Num)])
	{
		auto AddSeatAndStage = [](
			FSublevelBucket& Bucket,
			const FString& Id,
			const FString& AreaTag,
			const FVector& SeatUE,
			double SeatRadiusM,
			const FVector& StageUE,
			bool bHasStage,
			const FString& GroupName,
			int32 FromNight,
			double NotBeforeHour,
			int32 RestNights,
			double WaitS,
			bool bSeatIndoors,
			const FString& ExitDesc,
			const FString& CoverDesc,
			const FString& NightsDesc)
		{
			const FString Slug = StripAreaPrefix(Id);

			FAnchorRec Seat;
			Seat.Id = Id;
			Seat.Area = AreaTag;
			Seat.Kind = TEXT("seat");
			Seat.Location = SeatUE;
			if (bHasStage)
			{
				const FVector Delta = StageUE - SeatUE;
				Seat.Rotation = Delta.IsNearlyZero(1.0) ? FRotator::ZeroRotator : FRotator(0.0, Delta.Rotation().Yaw, 0.0);
				Seat.LookAtId = Id;
			}
			Seat.RadiusM = SeatRadiusM;
			Seat.Group = GroupName;
			Seat.FromNight = FromNight;
			Seat.NotBeforeHour = NotBeforeHour;
			Seat.RestNights = RestNights;
			Seat.WaitS = WaitS;
			Seat.bIndoors = bSeatIndoors;
			Seat.ExitDesc = ExitDesc;
			Seat.CoverDesc = CoverDesc;
			Seat.NightsDesc = NightsDesc;
			Seat.Tags.Add(FString::Printf(TEXT("S47Anchor.%s.seat.%s"), *AreaTag, *Slug));
			if (SeatRadiusM > 0.0) Seat.Tags.Add(FString::Printf(TEXT("S47Anchor.Radius.%s"), *FormatRadiusNumber(SeatRadiusM)));
			if (bHasStage) Seat.Tags.Add(FString::Printf(TEXT("S47Anchor.LookAt.%s"), *Id));
			if (!GroupName.IsEmpty()) Seat.Tags.Add(FString::Printf(TEXT("S47Anchor.Group.%s"), *GroupName));
			Bucket.Anchors.Add(MoveTemp(Seat));

			if (bHasStage)
			{
				FAnchorRec Stage;
				Stage.Id = Id;
				Stage.Area = AreaTag;
				Stage.Kind = TEXT("stage");
				Stage.Location = StageUE;
				Stage.Group = GroupName;
				Stage.FromNight = FromNight;
				Stage.NotBeforeHour = NotBeforeHour;
				Stage.RestNights = RestNights;
				Stage.WaitS = WaitS;
				Stage.bIndoors = false;
				Stage.ExitDesc = ExitDesc;
				Stage.CoverDesc = CoverDesc;
				Stage.NightsDesc = NightsDesc;
				Stage.Tags.Add(FString::Printf(TEXT("S47Anchor.%s.stage.%s"), *AreaTag, *Slug));
				if (!GroupName.IsEmpty()) Stage.Tags.Add(FString::Printf(TEXT("S47Anchor.Group.%s"), *GroupName));
				Bucket.Anchors.Add(MoveTemp(Stage));
			}
		};

		// 1) S47SaroAnchors (10 anchors -> SARO_Observatory)
		for (const S47SaroAnchors::FDef& D : S47SaroAnchors::All())
		{
			const S47SaroAnchors::FAnchor A = S47SaroAnchors::Get(D.Kind);
			const double SeatGroundY = D.Kind == S47SaroAnchors::EAnchor::RoofWest
				? 3.6
				: (D.bSeatIndoors ? 0.0 : S47GroundCover::SaroLand(A.SeatX, A.SeatZ));
			const bool bIndoorStage = D.Kind == S47SaroAnchors::EAnchor::HallServiceDoor
				|| D.Kind == S47SaroAnchors::EAnchor::DeskHide
				|| D.Kind == S47SaroAnchors::EAnchor::RecordsNook
				|| D.Kind == S47SaroAnchors::EAnchor::PhoneHall;
			const double StageBaseY = bIndoorStage ? 0.0 : S47GroundCover::SaroLand(A.StageX, A.StageZ);

			AddSeatAndStage(
				Buckets[int32(ESublevelId::SARO)],
				D.Id, TEXT("saro"),
				S47Three::ToUE(A.SeatX, SeatGroundY, A.SeatZ), A.SeatM,
				S47Three::ToUE(A.StageX, StageBaseY + A.StageUp, A.StageZ), true,
				S47SaroAnchors::TypeName(D.Type),
				D.FromNight, D.NotBeforeHour, D.RestNights, D.WaitS, D.bSeatIndoors,
				D.Exit ? D.Exit : TEXT(""), D.Cover ? D.Cover : TEXT(""), D.Nights ? D.Nights : TEXT(""));
		}

		// 2) S47FarmAnchors (2 anchors -> Caliche_Outposts, canonical road frame (8000,0,0))
		for (int32 I = 0; I < int32(S47FarmAnchors::EAnchor::Num); ++I)
		{
			const S47FarmAnchors::EAnchor K = static_cast<S47FarmAnchors::EAnchor>(I);
			const S47FarmAnchors::FAnchor A = S47FarmAnchors::Get(K);
			const FString Id = S47FarmAnchors::IdOf(K);
			const double SeatY = S47RoadTerrain::SurfaceY(A.SeatX, A.SeatZ);
			const double StageY = A.bStage ? S47RoadTerrain::SurfaceY(A.StageX, A.StageZ) + A.StageUp : 0.0;
			AddSeatAndStage(
				Buckets[int32(ESublevelId::Outposts)],
				Id, TEXT("farm"),
				S47Three::ToUE(8000.0 + A.SeatX, SeatY, A.SeatZ), A.SeatM,
				S47Three::ToUE(8000.0 + A.StageX, StageY, A.StageZ), A.bStage,
				TEXT("Farm"),
				K == S47FarmAnchors::EAnchor::MesaLight ? 1 : 5,
				K == S47FarmAnchors::EAnchor::MesaLight ? 0.0 : 22.0,
				S47FarmAnchors::RestNights,
				K == S47FarmAnchors::EAnchor::MesaLight ? S47FarmAnchors::MesaWaitS : S47FarmAnchors::LampWaitS,
				false, TEXT(""), TEXT(""), TEXT(""));
		}

		// 3) S47RoadAnchors (7 anchors -> Caliche_TerrainRoads, canonical road frame (8000,0,0))
		for (const S47RoadAnchors::FDef& D : S47RoadAnchors::All())
		{
			const S47RoadAnchors::FAnchor A = S47RoadAnchors::Get(D.Kind);
			const double SeatY = S47RoadTerrain::SurfaceY(A.SeatX, A.SeatZ);
			const bool bMirror = D.Type == S47RoadAnchors::EType::Mirror;
			const double StageX = bMirror ? A.SeatX : A.StageX;
			const double StageZ = bMirror ? (A.SeatZ + A.StageZ) : A.StageZ;
			const double StageY = S47RoadTerrain::SurfaceY(StageX, StageZ) + A.StageUp;
			AddSeatAndStage(
				Buckets[int32(ESublevelId::TerrainRoads)],
				D.Id, TEXT("road"),
				S47Three::ToUE(8000.0 + A.SeatX, SeatY, A.SeatZ), A.SeatM,
				S47Three::ToUE(8000.0 + StageX, StageY, StageZ), true,
				S47RoadAnchors::TypeName(D.Type),
				D.FromNight, D.NotBeforeHour, D.RestNights, D.WaitS, false,
				D.Exit ? D.Exit : TEXT(""), D.Cover ? D.Cover : TEXT(""), D.Nights ? D.Nights : TEXT(""));
		}

		// 4) S47TownAnchors (6 anchors -> Caliche_Town)
		for (const S47TownAnchors::FDef& D : S47TownAnchors::All())
		{
			const S47TownAnchors::FAnchor A = S47TownAnchors::Get(D.Kind);
			const bool bMotel = D.Kind == S47TownAnchors::EAnchor::Room6Window;
			const FVector SeatWorldThree = bMotel
				? (S47OpenLand::FromRoad(TEXT("saro"), A.SeatX, A.SeatZ) + FVector(0.0, S47GroundCover::SaroLand(A.SeatX - S47Geo::SARO_IN_ROAD.X, A.SeatZ - S47Geo::SARO_IN_ROAD.Z), 0.0))
				: FVector(8000.0 + A.SeatX, S47RoadTerrain::SurfaceY(A.SeatX, A.SeatZ), A.SeatZ);
			const FVector StageWorldThree = bMotel
				? (S47OpenLand::FromRoad(TEXT("saro"), A.StageX, A.StageZ) + FVector(0.0, S47Geo::MOTEL_AT().Y + A.StageUp, 0.0))
				: FVector(8000.0 + A.StageX, S47RoadTerrain::SurfaceY(A.StageX, A.StageZ) + A.StageUp, A.StageZ);

			AddSeatAndStage(
				Buckets[int32(ESublevelId::Town)],
				D.Id, TEXT("town"),
				S47Three::ToUE(SeatWorldThree), A.SeatM,
				S47Three::ToUE(StageWorldThree), true,
				S47TownAnchors::TypeName(D.Type),
				D.FromNight, D.FromHour, D.RestNights, D.WaitS, D.bSeatIndoors,
				D.Exit ? D.Exit : TEXT(""), D.Cover ? D.Cover : TEXT(""), D.NightsText ? D.NightsText : TEXT(""));
		}

		// 5) FS47Places lures (Outposts: farm & land places)
		for (const FS47Places::FDef& P : FS47Places::Defs())
		{
			const FString PlaceId(P.Id);
			if (PlaceId == TEXT("motel"))
			{
				const FVector2D Desk = FS47Places::MotelDesk();
				FAnchorRec Lure;
				Lure.Id = TEXT("land:motel");
				Lure.Area = TEXT("land");
				Lure.Kind = TEXT("lure");
				Lure.Location = S47Three::ToUE(Desk.X, S47Geo::MOTEL_AT().Y, Desk.Y);
				Lure.RadiusM = 8.0;
				Lure.Group = TEXT("Place");
				Lure.Tags.Add(TEXT("S47Anchor.land.lure.motel"));
				Lure.Tags.Add(TEXT("S47Anchor.Radius.8"));
				Lure.Tags.Add(TEXT("S47Anchor.Group.Place"));
				Buckets[int32(ESublevelId::Outposts)].Anchors.Add(MoveTemp(Lure));
				continue;
			}

			const bool bFarmPlace = FS47Places::InOldHouse(PlaceId);
			const FString AreaTag = bFarmPlace ? TEXT("farm") : TEXT("land");
			const double GroundY = S47RoadTerrain::SurfaceY(P.X, P.Z);
			FAnchorRec Lure;
			Lure.Id = AreaTag + TEXT(":") + PlaceId;
			Lure.Area = AreaTag;
			Lure.Kind = TEXT("lure");
			Lure.Location = S47Three::ToUE(8000.0 + P.X, GroundY, P.Z);
			Lure.RadiusM = 10.0;
			Lure.Group = TEXT("Place");
			Lure.Tags.Add(FString::Printf(TEXT("S47Anchor.%s.lure.%s"), *AreaTag, *PlaceId));
			Lure.Tags.Add(TEXT("S47Anchor.Radius.10"));
			Lure.Tags.Add(TEXT("S47Anchor.Group.Place"));
			Buckets[int32(ESublevelId::Outposts)].Anchors.Add(MoveTemp(Lure));
		}

		// Additional open land spots from FS47EventPlaces (land:wash_west, land:wash_mine, etc.)
		struct FLandSpot { const TCHAR* Slug; double X, Z, R; };
		static const FLandSpot LandSpots[] = {
			{ TEXT("wash_west"),  -900.0,  1150.0, 30.0 },
			{ TEXT("wash_mine"),  -650.0,  1650.0, 30.0 },
			{ TEXT("wash_east"),   750.0,  1100.0, 30.0 },
			{ TEXT("flat_north"),  250.0, -1100.0, 40.0 },
			{ TEXT("playa"),       900.0,   500.0, 40.0 },
			{ TEXT("far_south"),   300.0,  3000.0, 40.0 },
			{ TEXT("far_west"),  -1800.0,   800.0, 40.0 },
			{ TEXT("far_east"),   1700.0,  2200.0, 40.0 },
		};
		for (const FLandSpot& LS : LandSpots)
		{
			FAnchorRec Lure;
			Lure.Id = FString(TEXT("land:")) + LS.Slug;
			Lure.Area = TEXT("land");
			Lure.Kind = TEXT("lure");
			Lure.Location = S47Three::ToUE(8000.0 + LS.X, S47RoadTerrain::SurfaceY(LS.X, LS.Z), LS.Z);
			Lure.RadiusM = LS.R;
			Lure.Group = TEXT("OpenLand");
			Lure.Tags.Add(FString::Printf(TEXT("S47Anchor.land.lure.%s"), LS.Slug));
			Lure.Tags.Add(FString::Printf(TEXT("S47Anchor.Radius.%s"), *FormatRadiusNumber(LS.R)));
			Lure.Tags.Add(TEXT("S47Anchor.Group.OpenLand"));
			Buckets[int32(ESublevelId::Outposts)].Anchors.Add(MoveTemp(Lure));
		}
	}

	TSharedPtr<FJsonObject> BuildPowerMetadata(const AS47Web* Web)
	{
		TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
		const S47HighwayPower::FStatus Status = S47HighwayPower::Status(Web);
		Root->SetBoolField(TEXT("Ready"), Status.bReady);
		Root->SetBoolField(TEXT("PoleFix"), Status.bPoleFix);
		Root->SetBoolField(TEXT("TrafoPole"), Status.bTrafoPole);
		Root->SetNumberField(TEXT("MainPoles"), Status.MainPoles);
		Root->SetNumberField(TEXT("SpurPoles"), Status.SpurPoles);
		Root->SetNumberField(TEXT("WireSegments"), Status.WireSegments);
		Root->SetNumberField(TEXT("CrossarmTopM"), S47HighwayPower::Top);
		Root->SetNumberField(TEXT("NeutralDropM"), S47HighwayPower::NeutralDrop);

		const TArray<S47HighwayPower::FPole> Poles = S47HighwayPower::BuiltPoles(Web);
		const S47HighwayPower::FLayout Layout = S47HighwayPower::Layout(true, S47HighwayPower::PoleFixWanted());

		TArray<TSharedPtr<FJsonValue>> PoleArr;
		for (const S47HighwayPower::FPole& P : Poles)
		{
			TSharedPtr<FJsonObject> PO = MakeShared<FJsonObject>();
			PO->SetStringField(TEXT("Id"), P.Id);
			PO->SetObjectField(TEXT("FootLocationUE"), MakeVecObj(S47Three::ToUE(8000.0 + P.Foot.X, P.Foot.Y, P.Foot.Z)));
			PO->SetNumberField(TEXT("YawDeg"), CleanZero(P.Yaw));
			PO->SetBoolField(TEXT("bSpurMesh"), P.bSpurMesh);
			PO->SetBoolField(TEXT("bInsulators"), P.bInsulators);
			PO->SetBoolField(TEXT("bEnd"), P.bEnd);
			PO->SetNumberField(TEXT("Links"), P.Links);
			PO->SetNumberField(TEXT("GuyIndex"), P.Guy);

			TArray<TSharedPtr<FJsonValue>> AttachArr;
			const double Rad = FMath::DegreesToRadians(P.Yaw);
			const double CosA = FMath::Cos(Rad), SinA = FMath::Sin(Rad);
			static const double PhaseOffsets[] = { -1.95, -0.95, 0.95, 1.95 };
			for (double Off : PhaseOffsets)
			{
				const double Ax = 8000.0 + P.Foot.X + Off * CosA;
				const double Az = P.Foot.Z + Off * SinA;
				const double Ay = P.Foot.Y + S47HighwayPower::Top;
				AttachArr.Add(MakeShared<FJsonValueObject>(MakeVecObj(S47Three::ToUE(Ax, Ay, Az))));
			}
			// Neutral attachment under crossarm
			{
				const double Nx = 8000.0 + P.Foot.X - 0.17 * CosA;
				const double Nz = P.Foot.Z - 0.17 * SinA;
				const double Ny = P.Foot.Y + S47HighwayPower::Top - S47HighwayPower::NeutralDrop;
				PO->SetObjectField(TEXT("NeutralAttachmentUE"), MakeVecObj(S47Three::ToUE(Nx, Ny, Nz)));
			}
			PO->SetArrayField(TEXT("PhaseAttachmentsUE"), AttachArr);
			PoleArr.Add(MakeShared<FJsonValueObject>(PO));
		}
		Root->SetArrayField(TEXT("Poles"), PoleArr);

		TArray<TSharedPtr<FJsonValue>> GuyArr;
		for (const S47HighwayPower::FGuy& G : Layout.Guys)
		{
			TSharedPtr<FJsonObject> GO = MakeShared<FJsonObject>();
			GO->SetNumberField(TEXT("PoleIndex"), G.Pole);
			GO->SetObjectField(TEXT("FromUE"), MakeVecObj(S47Three::ToUE(8000.0 + G.From.X, G.From.Y, G.From.Z)));
			GO->SetObjectField(TEXT("AnchorUE"), MakeVecObj(S47Three::ToUE(8000.0 + G.Anchor.X, G.Anchor.Y, G.Anchor.Z)));
			GuyArr.Add(MakeShared<FJsonValueObject>(GO));
		}
		Root->SetArrayField(TEXT("Guys"), GuyArr);
		return Root;
	}

	void SortBucketDeterministically(FSublevelBucket& B)
	{
		B.Meshes.Sort([](const FMeshRec& A, const FMeshRec& C)
		{
			if (A.Category != C.Category) return A.Category < C.Category;
			if (A.SourceOwner != C.SourceOwner) return A.SourceOwner < C.SourceOwner;
			if (A.ComponentName != C.ComponentName) return A.ComponentName < C.ComponentName;
			if (A.StaticMesh != C.StaticMesh) return A.StaticMesh < C.StaticMesh;
			if (!FMath::IsNearlyEqual(A.Location.X, C.Location.X, 1e-3)) return A.Location.X < C.Location.X;
			if (!FMath::IsNearlyEqual(A.Location.Y, C.Location.Y, 1e-3)) return A.Location.Y < C.Location.Y;
			return A.Location.Z < C.Location.Z;
		});
		for (FMeshRec& M : B.Meshes)
		{
			M.MaterialOverrides.Sort([](const FMatSlotRec& A, const FMatSlotRec& C) { return A.SlotIndex < C.SlotIndex; });
			M.Instances.Sort([](const FInstRec& A, const FInstRec& C)
			{
				if (!FMath::IsNearlyEqual(A.Location.X, C.Location.X, 1e-3)) return A.Location.X < C.Location.X;
				if (!FMath::IsNearlyEqual(A.Location.Y, C.Location.Y, 1e-3)) return A.Location.Y < C.Location.Y;
				return A.Location.Z < C.Location.Z;
			});
		}
		B.Lights.Sort([](const FLightRec& A, const FLightRec& C)
		{
			if (A.Category != C.Category) return A.Category < C.Category;
			if (A.SourceOwner != C.SourceOwner) return A.SourceOwner < C.SourceOwner;
			if (A.ComponentName != C.ComponentName) return A.ComponentName < C.ComponentName;
			if (!FMath::IsNearlyEqual(A.Location.X, C.Location.X, 1e-3)) return A.Location.X < C.Location.X;
			if (!FMath::IsNearlyEqual(A.Location.Y, C.Location.Y, 1e-3)) return A.Location.Y < C.Location.Y;
			return A.Location.Z < C.Location.Z;
		});
		B.Decals.Sort([](const FDecalRec& A, const FDecalRec& C)
		{
			if (A.Category != C.Category) return A.Category < C.Category;
			if (A.SourceOwner != C.SourceOwner) return A.SourceOwner < C.SourceOwner;
			if (A.ComponentName != C.ComponentName) return A.ComponentName < C.ComponentName;
			if (!FMath::IsNearlyEqual(A.Location.X, C.Location.X, 1e-3)) return A.Location.X < C.Location.X;
			if (!FMath::IsNearlyEqual(A.Location.Y, C.Location.Y, 1e-3)) return A.Location.Y < C.Location.Y;
			return A.Location.Z < C.Location.Z;
		});
		B.Anchors.Sort([](const FAnchorRec& A, const FAnchorRec& C)
		{
			if (A.Area != C.Area) return A.Area < C.Area;
			if (A.Id != C.Id) return A.Id < C.Id;
			return A.Kind < C.Kind;
		});
	}

	bool WriteJsonFile(const FString& Path, const TSharedRef<FJsonObject>& Obj)
	{
		FString OutStr;
		TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&OutStr);
		if (!FJsonSerializer::Serialize(Obj, Writer)) return false;
		return FFileHelper::SaveStringToFile(OutStr, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	TSharedRef<FJsonObject> SerializeSublevel(const FSublevelBucket& B, const AS47Web* Web)
	{
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("SchemaVersion"), 1);
		Root->SetStringField(TEXT("Sublevel"), SublevelFileStem(B.Id));
		Root->SetStringField(TEXT("Area"), SublevelAreaName(B.Id));

		TArray<TSharedPtr<FJsonValue>> MeshArr;
		for (const FMeshRec& M : B.Meshes)
		{
			TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetObjectField(TEXT("Location"), MakeVecObj(M.Location));
			O->SetObjectField(TEXT("Rotation"), MakeRotObj(M.Rotation));
			O->SetObjectField(TEXT("Scale3D"), MakeVecObj(M.Scale3D));
			O->SetStringField(TEXT("StaticMesh"), M.StaticMesh);
			O->SetBoolField(TEXT("bTransientMesh"), M.bTransientMesh);
			if (M.bBakedFromTransient) O->SetBoolField(TEXT("bBakedFromTransient"), true);
			if (!M.FallbackStaticMesh.IsEmpty()) O->SetStringField(TEXT("FallbackStaticMesh"), M.FallbackStaticMesh);

			TArray<TSharedPtr<FJsonValue>> MatArr;
			for (const FMatSlotRec& MS : M.MaterialOverrides)
			{
				TSharedPtr<FJsonObject> MO = MakeShared<FJsonObject>();
				MO->SetNumberField(TEXT("SlotIndex"), MS.SlotIndex);
				MO->SetStringField(TEXT("MaterialPath"), MS.MaterialPath);
				MatArr.Add(MakeShared<FJsonValueObject>(MO));
			}
			O->SetArrayField(TEXT("MaterialOverrides"), MatArr);
			O->SetBoolField(TEXT("ReceivesDecals"), M.bReceivesDecals);
			O->SetBoolField(TEXT("CastShadow"), M.bCastShadow);
			O->SetBoolField(TEXT("bVisible"), M.bVisible);
			O->SetStringField(TEXT("CollisionEnabled"), M.CollisionEnabled);
			O->SetStringField(TEXT("CollisionProfile"), M.CollisionProfile);
			O->SetStringField(TEXT("VisibilityResponse"), M.VisibilityResponse);
			O->SetBoolField(TEXT("IsHISM"), M.bIsHISM);
			if (M.bIsHISM)
			{
				O->SetNumberField(TEXT("CullStartDistance"), M.CullStart);
				O->SetNumberField(TEXT("CullEndDistance"), M.CullEnd);
				if (M.NumCustomDataFloats > 0)
				{
					O->SetNumberField(TEXT("NumCustomDataFloats"), M.NumCustomDataFloats);
				}
				TArray<TSharedPtr<FJsonValue>> InstArr;
				InstArr.Reserve(M.Instances.Num());
				for (const FInstRec& IR : M.Instances)
				{
					TSharedPtr<FJsonObject> IO = MakeShared<FJsonObject>();
					IO->SetObjectField(TEXT("Location"), MakeVecObj(IR.Location));
					IO->SetObjectField(TEXT("Rotation"), MakeRotObj(IR.Rotation));
					IO->SetObjectField(TEXT("Scale3D"), MakeVecObj(IR.Scale3D));
					if (M.NumCustomDataFloats > 0 && IR.CustomData.Num() > 0)
					{
						TArray<TSharedPtr<FJsonValue>> CdArr;
						CdArr.Reserve(IR.CustomData.Num());
						for (float Val : IR.CustomData)
						{
							CdArr.Add(MakeShared<FJsonValueNumber>(CleanZero(double(Val))));
						}
						IO->SetArrayField(TEXT("CustomData"), CdArr);
					}
					InstArr.Add(MakeShared<FJsonValueObject>(IO));
				}
				O->SetArrayField(TEXT("Instances"), InstArr);
			}
			O->SetStringField(TEXT("Area"), M.Area);
			O->SetStringField(TEXT("Category"), M.Category);
			O->SetStringField(TEXT("SourceOwner"), M.SourceOwner);
			O->SetStringField(TEXT("ActorLabel"), M.ActorLabel);
			O->SetStringField(TEXT("ComponentName"), M.ComponentName);
			if (!M.DynamicRoleTag.IsEmpty()) O->SetStringField(TEXT("DynamicRoleTag"), M.DynamicRoleTag);
			MeshArr.Add(MakeShared<FJsonValueObject>(O));
		}
		Root->SetArrayField(TEXT("StaticMeshes"), MeshArr);

		TArray<TSharedPtr<FJsonValue>> LightArr;
		for (const FLightRec& L : B.Lights)
		{
			TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetObjectField(TEXT("Location"), MakeVecObj(L.Location));
			O->SetObjectField(TEXT("Rotation"), MakeRotObj(L.Rotation));
			O->SetObjectField(TEXT("Scale3D"), MakeVecObj(L.Scale3D));
			O->SetStringField(TEXT("LightType"), L.LightType);
			O->SetNumberField(TEXT("Intensity"), CleanZero(L.Intensity));
			O->SetStringField(TEXT("IntensityUnits"), L.IntensityUnits);
			O->SetObjectField(TEXT("LightColor"), MakeColorObj(L.LightColor));
			O->SetNumberField(TEXT("AttenuationRadius"), CleanZero(L.AttenuationRadius));
			O->SetNumberField(TEXT("SourceRadius"), CleanZero(L.SourceRadius));
			if (L.LightType == TEXT("Rect"))
			{
				O->SetNumberField(TEXT("SourceWidth"), CleanZero(L.SourceWidth));
				O->SetNumberField(TEXT("SourceHeight"), CleanZero(L.SourceHeight));
			}
			O->SetNumberField(TEXT("InnerConeAngle"), CleanZero(L.InnerConeAngle));
			O->SetNumberField(TEXT("OuterConeAngle"), CleanZero(L.OuterConeAngle));
			O->SetBoolField(TEXT("CastShadows"), L.bCastShadows);
			O->SetBoolField(TEXT("bVisible"), L.bVisible);
			O->SetStringField(TEXT("Area"), L.Area);
			O->SetStringField(TEXT("Category"), L.Category);
			O->SetStringField(TEXT("SourceOwner"), L.SourceOwner);
			O->SetStringField(TEXT("ActorLabel"), L.ActorLabel);
			O->SetStringField(TEXT("ComponentName"), L.ComponentName);
			if (!L.DynamicRoleTag.IsEmpty()) O->SetStringField(TEXT("DynamicRoleTag"), L.DynamicRoleTag);
			LightArr.Add(MakeShared<FJsonValueObject>(O));
		}
		Root->SetArrayField(TEXT("Lights"), LightArr);

		TArray<TSharedPtr<FJsonValue>> DecalArr;
		for (const FDecalRec& D : B.Decals)
		{
			TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetObjectField(TEXT("Location"), MakeVecObj(D.Location));
			O->SetObjectField(TEXT("Rotation"), MakeRotObj(D.Rotation));
			O->SetObjectField(TEXT("Scale3D"), MakeVecObj(D.Scale3D));
			O->SetStringField(TEXT("DecalMaterial"), D.DecalMaterial);
			O->SetObjectField(TEXT("DecalSize"), MakeVecObj(D.DecalSize));
			O->SetBoolField(TEXT("bVisible"), D.bVisible);
			O->SetStringField(TEXT("Area"), D.Area);
			O->SetStringField(TEXT("Category"), D.Category);
			O->SetStringField(TEXT("SourceOwner"), D.SourceOwner);
			O->SetStringField(TEXT("ActorLabel"), D.ActorLabel);
			O->SetStringField(TEXT("ComponentName"), D.ComponentName);
			if (!D.DynamicRoleTag.IsEmpty()) O->SetStringField(TEXT("DynamicRoleTag"), D.DynamicRoleTag);
			DecalArr.Add(MakeShared<FJsonValueObject>(O));
		}
		Root->SetArrayField(TEXT("Decals"), DecalArr);

		TArray<TSharedPtr<FJsonValue>> AnchorArr;
		for (const FAnchorRec& A : B.Anchors)
		{
			TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetStringField(TEXT("Id"), A.Id);
			O->SetStringField(TEXT("Area"), A.Area);
			O->SetStringField(TEXT("Kind"), A.Kind);
			O->SetObjectField(TEXT("Location"), MakeVecObj(A.Location));
			O->SetObjectField(TEXT("Rotation"), MakeRotObj(A.Rotation));
			if (A.RadiusM > 0.0) O->SetNumberField(TEXT("RadiusM"), CleanZero(A.RadiusM));
			if (!A.LookAtId.IsEmpty()) O->SetStringField(TEXT("LookAtId"), A.LookAtId);
			if (!A.Group.IsEmpty()) O->SetStringField(TEXT("Group"), A.Group);

			TArray<TSharedPtr<FJsonValue>> TagArr;
			for (const FString& T : A.Tags) TagArr.Add(MakeShared<FJsonValueString>(T));
			O->SetArrayField(TEXT("Tags"), TagArr);
			O->SetNumberField(TEXT("FromNight"), A.FromNight);
			O->SetNumberField(TEXT("NotBeforeHour"), CleanZero(A.NotBeforeHour));
			O->SetNumberField(TEXT("RestNights"), A.RestNights);
			O->SetNumberField(TEXT("WaitS"), CleanZero(A.WaitS));
			O->SetBoolField(TEXT("bIndoors"), A.bIndoors);
			if (!A.ExitDesc.IsEmpty()) O->SetStringField(TEXT("Exit"), A.ExitDesc);
			if (!A.CoverDesc.IsEmpty()) O->SetStringField(TEXT("Cover"), A.CoverDesc);
			if (!A.NightsDesc.IsEmpty()) O->SetStringField(TEXT("Nights"), A.NightsDesc);
			AnchorArr.Add(MakeShared<FJsonValueObject>(O));
		}
		Root->SetArrayField(TEXT("Anchors"), AnchorArr);

		if (B.Id == ESublevelId::TerrainRoads)
		{
			Root->SetObjectField(TEXT("PowerPoleMetadata"), BuildPowerMetadata(Web));
		}

		return Root;
	}
}

bool S47WorldSnapshot::Dump(US47Main* Main, const FString& OutDir)
{
	if (!Main || !Main->Web || !Main->Web->IsLoaded())
	{
		UE_LOG(LogS47WorldSnapshot, Error, TEXT("S47_WORLD_SNAPSHOT_FAIL reason=WebNotLoaded"));
		return false;
	}
	AS47Web* Web = Main->Web.Get();
	UWorld* World = Web->GetWorld();
	if (!World)
	{
		UE_LOG(LogS47WorldSnapshot, Error, TEXT("S47_WORLD_SNAPSHOT_FAIL reason=NullWorld"));
		return false;
	}

	// Keep a partial export separate from the original four-level snapshot.
	const bool bOutpostsOnly = FParse::Param(FCommandLine::Get(), TEXT("S47SnapshotOutpostsOnly"));
	const bool bTownBoundOnly = FParse::Param(FCommandLine::Get(), TEXT("S47SnapshotTownBoundOnly"));
	const bool bTownOnly = bTownBoundOnly || FParse::Param(FCommandLine::Get(), TEXT("S47SnapshotTownOnly"));
	const FString FullOutDir = FPaths::ConvertRelativePathToFull(OutDir);
	if (bTownOnly && (bOutpostsOnly || FPackageName::DoesPackageExist(TEXT("/Game/Signal47/Maps/Caliche_Town"))
		|| IFileManager::Get().DirectoryExists(*FullOutDir) || IFileManager::Get().FileExists(*FullOutDir)))
	{
		UE_LOG(LogS47WorldSnapshot, Error, TEXT("S47_WORLD_SNAPSHOT_FAIL reason=TownAlreadyBakedOrConflictingOutputOrScope"));
		return false;
	}
	if (bOutpostsOnly && (Web->HasBakedOutposts() || IFileManager::Get().FileExists(*(FullOutDir / TEXT("manifest_summary.json")))
		|| IFileManager::Get().FileExists(*(FullOutDir / TEXT("Caliche_Outposts.json")))))
	{
		UE_LOG(LogS47WorldSnapshot, Error, TEXT("S47_WORLD_SNAPSHOT_FAIL reason=OutpostsAlreadyBakedOrOutputInUse"));
		return false;
	}
	IFileManager::Get().MakeDirectory(*FullOutDir, true);

	// Ensure Freeform relief is active before capturing
	const bool bReliefActive = S47FreeformTerrain::Reconcile(Main);
	if (!bReliefActive)
	{
		UE_LOG(LogS47WorldSnapshot, Warning, TEXT("S47: Freeform relief is not active during snapshot dump (UsesSharedLandscape=%d)"),
			int32(S47FreeformTerrain::UsesSharedLandscape(Main)));
	}

	TSet<int32> ExcludedWebNodes;
	TSet<const UActorComponent*> ExcludedComps;
	FS47WorldSnapshotAccess::CollectWebExclusions(Web, ExcludedWebNodes, ExcludedComps);
	TMap<const USceneComponent*, FString> SceneNodeNames;
	FS47WorldSnapshotAccess::BuildSceneNodeMap(Web, SceneNodeNames);

	FSublevelBucket Buckets[int32(ESublevelId::Num)];
	for (int32 I = 0; I < int32(ESublevelId::Num); ++I) Buckets[I].Id = static_cast<ESublevelId>(I);

	FBakeTransientContext BakeCtx;
	TSet<ESublevelId> SaroPass = { ESublevelId::Outposts };
	TSet<ESublevelId> RoadPass = { ESublevelId::Outposts };
	if (bTownOnly)
	{
		RoadPass.Reset();
		RoadPass.Add(ESublevelId::Town);
	}
	else if (!bOutpostsOnly)
	{
		SaroPass.Add(ESublevelId::SARO);
		RoadPass.Add(ESublevelId::TerrainRoads);
		RoadPass.Add(ESublevelId::Town);
	}
	TSet<const UActorComponent*> VisitedComps;
	TMap<FString, int32> ExcludedByClass;
	TMap<FString, int32> ExcludedByOwner;

	const FString OrigArea = Main->World ? Main->World->Area : Web->Area();

	auto EnterArea = [&](const TCHAR* Area)
	{
		if (Main->World) Main->World->Enter(Area);
		else Web->Enter(Area);
	};

	if (!bTownOnly)
	{
		// Pass 1: SARO & Motel (captured while "saro" is active and annex.interior is shown)
		// FarmWorld and LandPlaces are filtered out here so Pass 3 ("road") captures them in canonical road frame (8000,0,0).
		EnterArea(TEXT("saro"));
		S47FreeformTerrain::Reconcile(Main);
		S47FreeformTerrain::FollowArea(Web);
		Web->Obj(TEXT("annex.interior")).SetVisible(true);
		FS47SaroRooms::Update(Main, 1.5);
		S47SaroToilet::Update(Main, 1.5);
		{
			const TSet<FString> Pass1OutpostCats = { TEXT("Motel") };
			CapturePass(World, Web, SceneNodeNames, SaroPass, &Pass1OutpostCats, ExcludedWebNodes, ExcludedComps, VisitedComps, Buckets, BakeCtx, ExcludedByClass, ExcludedByOwner);
		}

		// Pass 2: Station01 (captured while "station01" is active)
		EnterArea(TEXT("station01"));
		S47Station01Fix::Step(Web, 1.0);
		S47Station01Fix::Step(Web, 1.0);
		{
			const TSet<FString> Pass2OutpostCats = { TEXT("Station01") };
			CapturePass(World, Web, SceneNodeNames, { ESublevelId::Outposts }, &Pass2OutpostCats, ExcludedWebNodes, ExcludedComps, VisitedComps, Buckets, BakeCtx, ExcludedByClass, ExcludedByOwner);
		}
	}

	// Pass 3: Canonical "road" frame (8000,0,0) for HighwayLandscapeRoot, Caliche_Town, FarmWorld, LandPlaces
	EnterArea(TEXT("road"));
	S47FreeformTerrain::Reconcile(Main);
	S47FreeformTerrain::FollowArea(Web);
	S47FarmWorld::Reconcile(Main);
	S47FarmLights::Update(Main, 0.0);
	S47CalicheAccess::Update();
	S47StationExterior::Step(Main);
	S47StationGrime::Step(Main);
	S47StationShelves::Step(Main);
	S47StationWindow::Step(Main);
	S47CalicheLift::Step(Main);
	S47OneStation::Step(Main);
	if (Main->StationDressing) Main->StationDressing->Step();
	if (Main->StationLook) Main->StationLook->Step();
	if (Main->StationSurfaces) Main->StationSurfaces->Step();
	if (Main->Freeform) Main->Freeform->Step(0.05);

	FS47WorldSnapshotAccess::BuildSceneNodeMap(Web, SceneNodeNames);
	CapturePass(World, Web, SceneNodeNames, RoadPass, nullptr, ExcludedWebNodes, ExcludedComps, VisitedComps, Buckets, BakeCtx, ExcludedByClass, ExcludedByOwner);

	// Populate all 25 field anchors + FS47Places lures
	BuildAnchorRecords(Buckets);

	// Keep the inventory export for diagnostics. The level may only claim
	// geometry for which the builder has supplied a stable binding.
	if (bTownBoundOnly)
	{
		FSublevelBucket& Town = Buckets[int32(ESublevelId::Town)];
		Town.Meshes.RemoveAll([](const FMeshRec& Part) { return !Part.DynamicRoleTag.StartsWith(TEXT("S47TownPart.")); });
		Town.Lights.Reset();
		Town.Decals.Reset();
		TSet<FName> Keys;
		for (const FMeshRec& Part : Town.Meshes) Keys.Add(FName(*Part.DynamicRoleTag));
		if (Town.Meshes.IsEmpty() || Keys.Num() != Town.Meshes.Num())
		{
			UE_LOG(LogS47WorldSnapshot, Error, TEXT("S47_WORLD_SNAPSHOT_FAIL reason=EmptyOrDuplicateTownBindings"));
			return false;
		}
	}

	// Sort all buckets deterministically and serialize
	bool bAllOk = true;
	TSharedRef<FJsonObject> Summary = MakeShared<FJsonObject>();
	Summary->SetNumberField(TEXT("SchemaVersion"), 1);
	Summary->SetBoolField(TEXT("FreeformReliefActive"), S47FreeformTerrain::IsOn(Web));
	Summary->SetBoolField(TEXT("HighwayLandscapeReady"), Web->HighwayLandscapeReady());
	Summary->SetStringField(TEXT("FinalAreaFrame"), Web->Area());

	TSharedPtr<FJsonObject> SublevelStats = MakeShared<FJsonObject>();
	int32 TotalMeshes = 0, TotalHisms = 0, TotalInstances = 0, TotalLights = 0, TotalDecals = 0, TotalAnchors = 0;

	for (int32 I = 0; I < int32(ESublevelId::Num); ++I)
	{
		FSublevelBucket& B = Buckets[I];
		if (bOutpostsOnly && B.Id != ESublevelId::Outposts) continue;
		if (bTownOnly && B.Id != ESublevelId::Town) continue;
		SortBucketDeterministically(B);

		const FString Stem = SublevelFileStem(B.Id);
		const FString FilePath = FullOutDir / (Stem + TEXT(".json"));
		const TSharedRef<FJsonObject> JsonObj = SerializeSublevel(B, Web);
		const bool bOk = WriteJsonFile(FilePath, JsonObj);
		bAllOk &= bOk;

		int32 Hisms = 0, Instances = 0, TransientMeshes = 0;
		for (const FMeshRec& M : B.Meshes)
		{
			if (M.bIsHISM) { ++Hisms; Instances += M.Instances.Num(); }
			if (M.bTransientMesh) ++TransientMeshes;
		}
		TotalMeshes += B.Meshes.Num();
		TotalHisms += Hisms;
		TotalInstances += Instances;
		TotalLights += B.Lights.Num();
		TotalDecals += B.Decals.Num();
		TotalAnchors += B.Anchors.Num();

		TSharedPtr<FJsonObject> Stat = MakeShared<FJsonObject>();
		Stat->SetStringField(TEXT("File"), Stem + TEXT(".json"));
		Stat->SetNumberField(TEXT("StaticMeshes"), B.Meshes.Num());
		Stat->SetNumberField(TEXT("HISMComponents"), Hisms);
		Stat->SetNumberField(TEXT("HISMInstances"), Instances);
		Stat->SetNumberField(TEXT("TransientMeshes"), TransientMeshes);
		Stat->SetNumberField(TEXT("Lights"), B.Lights.Num());
		Stat->SetNumberField(TEXT("Decals"), B.Decals.Num());
		Stat->SetNumberField(TEXT("Anchors"), B.Anchors.Num());
		Stat->SetBoolField(TEXT("Written"), bOk);
		SublevelStats->SetObjectField(Stem, Stat);
	}
	Summary->SetObjectField(TEXT("Sublevels"), SublevelStats);

	TSharedPtr<FJsonObject> Totals = MakeShared<FJsonObject>();
	Totals->SetNumberField(TEXT("StaticMeshes"), TotalMeshes);
	Totals->SetNumberField(TEXT("HISMComponents"), TotalHisms);
	Totals->SetNumberField(TEXT("HISMInstances"), TotalInstances);
	Totals->SetNumberField(TEXT("Lights"), TotalLights);
	Totals->SetNumberField(TEXT("Decals"), TotalDecals);
	Totals->SetNumberField(TEXT("Anchors"), TotalAnchors);
	Totals->SetNumberField(TEXT("BakedTransientMeshes"), BakeCtx.BakedInfos.Num());
	Totals->SetNumberField(TEXT("FailedTransientMeshes"), BakeCtx.FailedInfos.Num());
	Summary->SetObjectField(TEXT("Totals"), Totals);

	BakeCtx.BakedInfos.Sort([](const FBakedTransientMeshInfo& A, const FBakedTransientMeshInfo& C)
	{
		if (A.Sublevel != C.Sublevel) return A.Sublevel < C.Sublevel;
		return A.AssetPath < C.AssetPath;
	});
	TArray<TSharedPtr<FJsonValue>> BakedArr;
	for (const FBakedTransientMeshInfo& BI : BakeCtx.BakedInfos)
	{
		TSharedPtr<FJsonObject> BO = MakeShared<FJsonObject>();
		BO->SetStringField(TEXT("Sublevel"), BI.Sublevel);
		BO->SetStringField(TEXT("AssetPath"), BI.AssetPath);
		BO->SetStringField(TEXT("SourceMeshName"), BI.SourceMeshName);
		BO->SetStringField(TEXT("Hash8"), BI.Hash8);
		BO->SetNumberField(TEXT("Vertices"), BI.Vertices);
		BO->SetNumberField(TEXT("Triangles"), BI.Triangles);
		BO->SetNumberField(TEXT("Slots"), BI.Slots);
		BakedArr.Add(MakeShared<FJsonValueObject>(BO));
	}
	Summary->SetArrayField(TEXT("BakedTransientMeshes"), BakedArr);
	Summary->SetNumberField(TEXT("FailedTransientMeshes"), BakeCtx.FailedInfos.Num());

	BakeCtx.FailedInfos.Sort([](const FFailedTransientMeshInfo& A, const FFailedTransientMeshInfo& C)
	{
		if (A.Sublevel != C.Sublevel) return A.Sublevel < C.Sublevel;
		if (A.ComponentName != C.ComponentName) return A.ComponentName < C.ComponentName;
		return A.SourceMeshName < C.SourceMeshName;
	});
	TArray<TSharedPtr<FJsonValue>> FailedArr;
	for (const FFailedTransientMeshInfo& FI : BakeCtx.FailedInfos)
	{
		TSharedPtr<FJsonObject> FO = MakeShared<FJsonObject>();
		FO->SetStringField(TEXT("Sublevel"), FI.Sublevel);
		FO->SetStringField(TEXT("SourceMeshName"), FI.SourceMeshName);
		FO->SetStringField(TEXT("ComponentName"), FI.ComponentName);
		FO->SetStringField(TEXT("Reason"), FI.Reason);
		FailedArr.Add(MakeShared<FJsonValueObject>(FO));
	}
	Summary->SetArrayField(TEXT("FailedTransientMeshDetails"), FailedArr);

	TArray<FString> ExcludedClassNames;
	ExcludedByClass.GetKeys(ExcludedClassNames);
	ExcludedClassNames.Sort();
	TArray<TSharedPtr<FJsonValue>> ExClassArr;
	TSharedPtr<FJsonObject> ExClassMap = MakeShared<FJsonObject>();
	for (const FString& K : ExcludedClassNames)
	{
		ExClassArr.Add(MakeShared<FJsonValueString>(K));
		ExClassMap->SetNumberField(K, ExcludedByClass[K]);
	}
	Summary->SetArrayField(TEXT("ExcludedClasses"), ExClassArr);
	Summary->SetObjectField(TEXT("ExcludedClassCounts"), ExClassMap);

	TArray<FString> ExcludedOwnerNames;
	ExcludedByOwner.GetKeys(ExcludedOwnerNames);
	ExcludedOwnerNames.Sort();
	TArray<TSharedPtr<FJsonValue>> ExOwnerArr;
	TSharedPtr<FJsonObject> ExOwnerMap = MakeShared<FJsonObject>();
	for (const FString& K : ExcludedOwnerNames)
	{
		ExOwnerArr.Add(MakeShared<FJsonValueString>(K));
		ExOwnerMap->SetNumberField(K, ExcludedByOwner[K]);
	}
	Summary->SetArrayField(TEXT("ExcludedOwners"), ExOwnerArr);
	Summary->SetObjectField(TEXT("ExcludedOwnerCounts"), ExOwnerMap);

	bAllOk &= WriteJsonFile(FullOutDir / TEXT("manifest_summary.json"), Summary);

	if (bAllOk)
	{
		UE_LOG(LogS47WorldSnapshot, Display, TEXT("S47_WORLD_SNAPSHOT_DONE out=%s meshes=%d hism_instances=%d lights=%d decals=%d anchors=%d"),
			*FullOutDir, TotalMeshes, TotalInstances, TotalLights, TotalDecals, TotalAnchors);
	}
	else
	{
		UE_LOG(LogS47WorldSnapshot, Error, TEXT("S47_WORLD_SNAPSHOT_FAIL out=%s"), *FullOutDir);
	}
	(void)OrigArea;
	return bAllOk;
}
