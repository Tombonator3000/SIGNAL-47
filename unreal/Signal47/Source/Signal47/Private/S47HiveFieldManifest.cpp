#include "S47HiveFieldManifest.h"

#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "UObject/UObjectGlobals.h"

#include "S47AnchorRegistry.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47Cryptid.h"
#include "S47EventPlaces.h"
#include "S47Places.h"
#include "S47FarmSite.h"
#include "S47FarmWorld.h"
#include "S47FieldFrame.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformTerrain.h"
#include "S47RoadTerrain.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47FreeformDirector.h"
#include "S47FxPass.h"
#include "S47Gaze.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47IndoorDread.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#include "S47Omen.h"
#include "S47PhotoGaze.h"
#include "S47Radio.h"
#include "S47RadioTips.h"
#include "S47SaroMoved.h"
#include "S47Substation.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47Witness.h"
#include "S47World.h"

namespace S47HiveFieldManifestLocal
{
	const TCHAR* const SaucerMeshPath = TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer");
	const TCHAR* const TriangleMeshPath = TEXT("/Game/Licensed/TripoFleet/ufo_triangle/SM_TripoFleet_Triangle.SM_TripoFleet_Triangle");
	const TCHAR* const ShadowMeshPath = TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2.SM_Tripo_shadow_man_v2");
	const TCHAR* const CrawlerMeshPath = TEXT("/Game/Licensed/TripoNPC/SM_Tripo_crawler.SM_Tripo_crawler");
	const TCHAR* const CosmicMeshPath = TEXT("/Game/Licensed/TripoNew/SM_Tripo_Cosmic.SM_Tripo_Cosmic");
	const TCHAR* const OrbFxPath = TEXT("/Game/Signal47/FX/NS_S47_Orb.NS_S47_Orb");
	const TCHAR* const ArcSparksFxPath = TEXT("/Game/Signal47/FX/NS_S47_ArcSparks.NS_S47_ArcSparks");

	constexpr double AerialHeightCm = 750.0;
	constexpr double LeaveRangeM = 160.0;
	constexpr double GroundArriveM = 58.0;
	constexpr double AerialArriveM = 115.0;
	constexpr double AerialRangeM = 320.0;
	constexpr double LureMinimumS = 180.0;

	// Match FxLift: the light ring and the downward beam start at the belly,
	// not the pivot inside the hull. These components only rotate about Z.
	struct FCraftMount
	{
		double BellyZ = 0.;
		double Radius = 230.;
		double Beam(double Bob = 0.) const { return AerialHeightCm + BellyZ + Bob; }
		double DustZ(double Bob = 0.) const { return .5 * Beam(Bob) - AerialHeightCm; }
		double LampZ() const { return Lamp; }
		double Lamp = 0.;
	};

	FCraftMount CraftMount(const FBox& Local, bool bSaucer)
	{
		if (!Local.IsValid) return {};
		const FVector Size = Local.GetSize();
		// The Tripo saucer extends 221 cm below its pivot. At 90% radius its lower
		// rim is only 132 cm down. Keep the ring close to the skin, and light the
		// recessed underside from below the central dome using the existing lamp.
		const double Bottom = FMath::Clamp(Local.Min.Z, -AerialHeightCm + 100., 0.);
		return { bSaucer ? Bottom * .64 : Bottom, .45 * FMath::Max(Size.X, Size.Y),
			Bottom - (bSaucer ? 140. : 60.) };
	}

	struct FActiveManifest
	{
		bool bActive = false;
		bool bFromLure = false;
		int32 Night = 0;
		int32 EmissionSlot = -1;
		S47LoudSlots::ESys Sys = S47LoudSlots::ESys::Light;
		FString TallyWhat;
		FName SourceFName;
		FString SourceId;
		ES47ManifestVisual Visual = ES47ManifestVisual::Orb;
		FS47AnchorEntry Anchor;
		FVector WorldUE = FVector::ZeroVector;
		FVector ThreePos = FVector::ZeroVector;
		double StartClock = 0.0;
		double EndClock = 0.0;
		double Age = 0.0;
		double SeenHoldS = 0.0;
		bool bPlayerArrived = false;
		bool bSpawnAttempted = false;
		bool bUsesGlow = false;
		bool bAppliedCalm = false;
		FString ActiveLeg;
		double SceneYaw = 0.;
		FCraftMount Mount;
		FString AudioHumKey;

		S47Gaze::FWatcher Watcher;
		S47Gaze::FSampled Sight;

		TWeakObjectPtr<US47Main> Main;
		TWeakObjectPtr<UStaticMeshComponent> MeshComp;
		TWeakObjectPtr<UNiagaraComponent> PrimaryFx;
		TWeakObjectPtr<UNiagaraComponent> SecondaryFx;
		TWeakObjectPtr<UPointLightComponent> PointLight;
	};

	struct FStoredState
	{
		TArray<FS47ManifestConsequence> History;
		int32 LastIgnoredNight = 0;
		int32 FollowedTotal = 0;
		int32 IgnoredTotal = 0;
		int32 LastLureNightTriggered = 0;
	};

	FActiveManifest& Act()
	{
		static FActiveManifest* A = new FActiveManifest();
		return *A;
	}

	FStoredState& Store()
	{
		static FStoredState* S = new FStoredState();
		return *S;
	}

	bool CanTouchScene(US47Main* M)
	{
		return !IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting()
			&& IsValid(M) && !M->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed)
			&& IsValid(M->Web) && !M->Web->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed);
	}

	bool IsAerialVisual(ES47ManifestVisual V)
	{
		return V == ES47ManifestVisual::CraftSaucer || V == ES47ManifestVisual::CraftTriangle || V == ES47ManifestVisual::Orb;
	}

	const TCHAR* VisualGazeKind(ES47ManifestVisual V)
	{
		return IsAerialVisual(V) ? TEXT("light") : TEXT("figure");
	}

	ES47ManifestVisual VisualForTicker(const FS47FieldTickerDef& Def)
	{
		if (Def.Id == TEXT("ft_outpost_horizon_light") || Def.Id == TEXT("ft_yard_cable_snap"))
			return ES47ManifestVisual::CraftSaucer;
		if (Def.Id == TEXT("ft_road_df_bearing"))
			return ES47ManifestVisual::CraftTriangle;
		if (Def.Id == TEXT("ft_saro_fence_watcher"))
			return ES47ManifestVisual::ShadowFigure;
		if (Def.Id == TEXT("ft_farm_crawler"))
			return ES47ManifestVisual::Crawler;
		if (Def.Id == TEXT("ft_deep_arroyo_signal"))
			return ES47ManifestVisual::Cosmic;
		if (Def.Sys == S47LoudSlots::ESys::Dread)
			return ES47ManifestVisual::ShadowFigure;
		if (Def.Sys == S47LoudSlots::ESys::Hook)
			return ES47ManifestVisual::CraftTriangle;
		return ES47ManifestVisual::Orb;
	}

	ES47ManifestVisual VisualForLure(const TCHAR* VariantName, int32 Night)
	{
		const FString V = VariantName ? FString(VariantName).ToLower() : FString();
		if (V.Contains(TEXT("truck"))) return ES47ManifestVisual::ShadowFigure;
		if (V.Contains(TEXT("open"))) return ES47ManifestVisual::Crawler;
		if (V.Contains(TEXT("report"))) return (Night % 2 == 0) ? ES47ManifestVisual::CraftTriangle : ES47ManifestVisual::Orb;
		return (Night >= 15) ? ES47ManifestVisual::CraftSaucer : ES47ManifestVisual::Orb;
	}

	FString BuildOmenSourceId(bool bFromLure, ES47ManifestVisual Visual, const FString& BaseId)
	{
		if (bFromLure) return FString::Printf(TEXT("lure:%s"), *BaseId);
		return IsAerialVisual(Visual)
			? FString::Printf(TEXT("ufo:%s"), *BaseId)
			: FString::Printf(TEXT("body:%s"), *BaseId);
	}

	void CleanupVisuals()
	{
		FActiveManifest& A = Act();
		if (UStaticMeshComponent* Mesh = A.MeshComp.Get())
		{
			if (!IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting() && IsValid(Mesh))
			{
				Mesh->DestroyComponent();
			}
		}
		if (UNiagaraComponent* Fx1 = A.PrimaryFx.Get())
		{
			if (!IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting() && IsValid(Fx1))
			{
				Fx1->DeactivateImmediate();
				Fx1->DestroyComponent();
			}
		}
		if (UNiagaraComponent* Fx2 = A.SecondaryFx.Get())
		{
			if (!IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting() && IsValid(Fx2))
			{
				Fx2->DeactivateImmediate();
				Fx2->DestroyComponent();
			}
		}
		if (UPointLightComponent* Light = A.PointLight.Get())
		{
			if (!IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting() && IsValid(Light))
			{
				Light->DestroyComponent();
			}
		}
		A.MeshComp.Reset();
		A.PrimaryFx.Reset();
		A.SecondaryFx.Reset();
		A.PointLight.Reset();

		if (US47Main* M = A.Main.Get())
		{
			if (!IsEngineExitRequested() && !GExitPurge && !IsGarbageCollecting() && IsValid(M))
			{
				if (M->Audio && !A.AudioHumKey.IsEmpty())
				{
					M->Audio->Stop(A.AudioHumKey, 0.35f);
				}
				if (M->Omen && !A.SourceId.IsEmpty())
				{
					FS47OmenSource Clear;
					Clear.Id = A.SourceId;
					M->Omen->Post(Clear, 0.0);
				}
			}
		}
		A.AudioHumKey.Reset();
	}

	bool Shown(const UPrimitiveComponent* C)
	{
		return IsValid(C) && C->IsRegistered() && C->IsVisible() && !C->bHiddenInGame
			&& IsValid(C->GetOwner()) && !C->GetOwner()->IsHidden();
	}

	// The lamp, dust and sparks alone are not the subject of a photograph.
	bool Presented(const FActiveManifest& A)
	{
		if (A.ActiveLeg.IsEmpty()) return false;
		if (A.Visual == ES47ManifestVisual::Orb)
		{
			const auto* Orb = A.PrimaryFx.Get();
			return Shown(Orb) && Orb->GetAsset() && Orb->IsActive() && !Orb->IsComplete();
		}
		const auto* Body = A.MeshComp.Get();
		return Shown(Body) && Body->GetStaticMesh();
	}

	bool Terrain(const AS47Web* Web, const UPrimitiveComponent* C)
	{
		const auto* SM = Cast<UStaticMeshComponent>(C);
		if (!SM || !SM->GetStaticMesh()) return false;
		if (S47FreeformTerrain::IsRelief(Web, SM->GetStaticMesh())
			|| SM->GetStaticMesh()->GetPathName() == S47FreeformTerrain::RoadMeshPath()) return true;
		const auto* Soil = SM->GetMaterial(0);
		return Soil && S47FreeformTerrain::HoldsMaterial(Web, SM)
			&& (Soil == S47FreeformTerrain::GroundMid(Web) || Soil == S47FreeformTerrain::CorridorMid(Web));
	}

	TOptional<FVector> ResolveGroundUE(AS47Web* Web, const FString& Leg, const FVector& BaseUE, ES47ManifestVisual Visual)
	{
		const bool Flying = IsAerialVisual(Visual);
		double Z = BaseUE.Z;
		if (!Flying)
		{
			// A high scene anchor is not a floor. Use the same vertical band as World::GroundUnder.
			const FVector Canonical = S47HighwayLandscape::ToCanonical(Leg, S47Three::ToThree(BaseUE));
			Z = S47RoadTerrain::SurfaceY(Canonical.X - 8000., Canonical.Z) * 100.
				+ S47HighwayLandscape::AreaTransform(Leg).GetTranslation().Z;
		}
		if (!FMath::IsFinite(Z) || BaseUE.ContainsNaN()) return {};
		const FVector From(BaseUE.X, BaseUE.Y, Z + (Flying ? 500. : 300.));
		const FVector To(BaseUE.X, BaseUE.Y, Z - (Flying ? 900. : 600.));
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47ManifestGround), !Flying);
		FHitResult Hit;
		for (int32 I = 0; I < 8 && Web->GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q); ++I)
		{
			auto* C = Hit.GetComponent();
			if (!C) break;
			if (Web->OutOfArea(C) || !Shown(C)) { Q.AddIgnoredComponent(C); continue; }
			// Keep the first visible obstruction. The SARO farm yard covers the relief but has no collision.
			const bool Soil = !Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0. && Terrain(Web, C);
			if (!Flying && !Soil) return {};
			FVector Ground(Hit.ImpactPoint);
			if (Soil && Leg == TEXT("saro"))
			{
				const auto Yard = S47FarmWorld::VisibleYardZ(Web, Ground);
				if (Yard.IsSet()) Ground.Z = FMath::Max(Ground.Z, Yard.GetValue());
			}
			if (Flying) Ground.Z += AerialHeightCm;
			return Ground;
		}
		if (Flying) return BaseUE + FVector(0., 0., AerialHeightCm);
		return {};
	}

	// Also refresh an existing effect after a change in Options. Never replay a burst here.
	void ApplyFlashSettings(const US47Main* M, FActiveManifest& A)
	{
		const bool bCalm = M->Flow && M->Flow->bCalmFlash;
		A.bAppliedCalm = bCalm;
		const auto Tier = S47FxPass::Tier(M);
		const bool bLow = Tier == S47FxPass::ETier::Low;
		if (A.Visual == ES47ManifestVisual::Orb)
		{
			if (auto* Sparks = A.SecondaryFx.Get())
				Sparks->SetVariableInt(TEXT("User.SparkCount"), FS47Substation::ArcSparks(bLow, bCalm));
		}

		auto* Fx = A.PrimaryFx.Get();
		if (!Fx) return;
		// Glow serves both the orb and the Cosmic fallback. Original Orb has no Glint parameter.
		if (A.bUsesGlow)
			S47FxPass::Apply(Fx, S47FxPass::GlowExtra(0.75, 0.80, 0.65, bLow, bCalm));
		else if (A.Visual == ES47ManifestVisual::CraftSaucer || A.Visual == ES47ManifestVisual::CraftTriangle)
			S47FxPass::Apply(Fx, S47FxPass::UfoFrame(A.Mount.Radius, A.Mount.Beam(), 0.72, 0.0, 1.0, Tier, bCalm));
		else if (A.Visual == ES47ManifestVisual::Cosmic)
			S47FxPass::Apply(Fx, S47FxPass::CosmicFrame(195.0, 0.5, 1.0, Tier, bCalm));
		else if (A.Visual != ES47ManifestVisual::Orb)
			S47FxPass::Apply(Fx, S47FxPass::RiftFire(true, 180.0, Tier, bCalm));
	}

	void SpawnVisuals(US47Main* M, FActiveManifest& A)
	{
		if (!CanTouchScene(M) || !M->Web->GetRootComponent()) return;
		A.bSpawnAttempted = true;
		AS47Web* Web = M->Web.Get();
		USceneComponent* Root = Web->GetRootComponent();

		const TCHAR* MeshPath = nullptr;
		switch (A.Visual)
		{
		case ES47ManifestVisual::CraftSaucer: MeshPath = SaucerMeshPath; break;
		case ES47ManifestVisual::CraftTriangle: MeshPath = TriangleMeshPath; break;
		case ES47ManifestVisual::ShadowFigure: MeshPath = ShadowMeshPath; break;
		case ES47ManifestVisual::Crawler: MeshPath = CrawlerMeshPath; break;
		case ES47ManifestVisual::Cosmic: MeshPath = CosmicMeshPath; break;
		case ES47ManifestVisual::Orb: MeshPath = nullptr; break;
		}

		if (MeshPath)
		{
			if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Web);
				Comp->SetStaticMesh(Mesh);
				Comp->SetMobility(EComponentMobility::Movable);
				Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Comp->SetCastShadow(true);
				Comp->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
				Comp->SetWorldLocation(A.WorldUE);
				Comp->SetWorldRotation(FRotator(0.0, A.SceneYaw, 0.0));
				Comp->RegisterComponent();
				A.MeshComp = Comp;
				if (IsAerialVisual(A.Visual)) A.Mount = CraftMount(Mesh->GetBoundingBox(), A.Visual == ES47ManifestVisual::CraftSaucer);
			}
		}

		const S47FxPass::ETier Tier = S47FxPass::Tier(M);
		if (A.Visual == ES47ManifestVisual::CraftSaucer || A.Visual == ES47ManifestVisual::CraftTriangle)
		{
			if (UNiagaraComponent* UfoFx = S47FxPass::Make(Web, Root, S47FxPass::Ufo, TEXT("S47ManifestUfoFx")))
			{
				UfoFx->SetWorldLocation(A.WorldUE + FVector(0., 0., A.Mount.BellyZ));
				A.PrimaryFx = UfoFx;
			}
			if (UNiagaraComponent* DustFx = S47FxPass::Make(Web, Root, S47FxPass::BeamDust, TEXT("S47ManifestBeamDust")))
			{
				DustFx->SetWorldLocation(A.WorldUE + FVector(0., 0., A.Mount.DustZ()));
				S47FxPass::Apply(DustFx, S47FxPass::BeamFrame(A.Mount.Beam(), 180.0, 0.75, 0.35, FVector::ZeroVector, Tier, FLinearColor(0.95f, 0.85f, 0.65f, 1.f)));
				A.SecondaryFx = DustFx;
			}
		}
		else if (A.Visual == ES47ManifestVisual::Orb)
		{
			UNiagaraComponent* OrbFx = S47FxPass::Make(Web, Root, S47FxPass::Glow, TEXT("S47ManifestOrbGlowFx"));
			A.bUsesGlow = OrbFx != nullptr;
			if (!OrbFx) OrbFx = S47FxPass::Make(Web, Root, OrbFxPath, TEXT("S47ManifestOrbFx"));
			if (OrbFx)
			{
				OrbFx->SetWorldLocation(A.WorldUE);
				A.PrimaryFx = OrbFx;
			}
			if (UNiagaraComponent* SparkFx = S47FxPass::Make(Web, Root, ArcSparksFxPath, TEXT("S47ManifestSparksFx")))
			{
				SparkFx->SetWorldLocation(A.WorldUE);
				A.SecondaryFx = SparkFx;
			}
		}
		else if (A.Visual == ES47ManifestVisual::Cosmic)
		{
			UNiagaraComponent* CosFx = S47FxPass::Make(Web, Root, S47FxPass::Cosmic, TEXT("S47ManifestCosmicFx"));
			if (!CosFx)
			{
				CosFx = S47FxPass::Make(Web, Root, S47FxPass::Glow, TEXT("S47ManifestCosmicGlowFx"));
				A.bUsesGlow = CosFx != nullptr;
			}
			if (CosFx)
			{
				CosFx->SetWorldLocation(A.WorldUE + FVector(0.0, 0.0, 95.0));
				A.PrimaryFx = CosFx;
			}
		}
		else
		{
			if (UNiagaraComponent* RiftFx = S47FxPass::Make(Web, Root, S47FxPass::Rift, TEXT("S47ManifestRiftFx")))
			{
				RiftFx->SetWorldLocation(A.WorldUE);
				A.PrimaryFx = RiftFx;
			}
		}

		ApplyFlashSettings(M, A);
		if (auto* Fx = A.PrimaryFx.Get()) Fx->Activate(true);
		if (auto* Fx = A.SecondaryFx.Get()) Fx->Activate(true);

		if (IsAerialVisual(A.Visual))
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(Web);
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetIntensityUnits(ELightUnits::Lumens);
			Light->SetIntensity(A.Visual == ES47ManifestVisual::Orb ? 1400.f :
				A.Visual == ES47ManifestVisual::CraftSaucer ? 8800.f : 2200.f);
			Light->SetAttenuationRadius(2600.f);
			Light->SetLightColor(A.Visual == ES47ManifestVisual::CraftTriangle ? FLinearColor(0.95f, 0.42f, 0.25f) : FLinearColor(1.f, 0.88f, 0.68f));
			Light->SetCastShadows(false);
			Light->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
			Light->SetWorldLocation(A.WorldUE + FVector(0., 0., A.Mount.LampZ()));
			Light->RegisterComponent();
			A.PointLight = Light;
		}

	}

	bool SyncScene(US47Main* M, FActiveManifest& A, bool bHeld = false)
	{
		if (!CanTouchScene(M) || !M->Web->GetWorld() || M->Web->GetWorld()->bIsTearingDown) return false;
		if (A.bSpawnAttempted && A.bAppliedCalm != (M->Flow && M->Flow->bCalmFlash))
			ApplyFlashSettings(M, A);
		FString Leg = S47FieldFrame::ActiveLeg(M);
		if (A.ActiveLeg == Leg)
		{
			if (Leg.IsEmpty() || Presented(A)) return true;
			if (!bHeld) return false;
			// While paused, retire stale samples and retry the existing components on resume.
		}
		// Release the previous scene immediately, even if travel has paused the clock.
		// Wait to trace and restart spatial audio until the destination is playable.
		if (bHeld) Leg.Reset();
		if (A.ActiveLeg == Leg) return true;
		S47PhotoGaze::Withdraw(A.SourceId);
		A.Sight.Reset();
		if (M->Audio && !A.AudioHumKey.IsEmpty()) M->Audio->Stop(A.AudioHumKey, 0.f);
		A.AudioHumKey.Reset();
		A.ActiveLeg = Leg;
		const bool bShow = !Leg.IsEmpty();
		if (!bShow && M->Omen)
		{
			FS47OmenSource Clear;
			Clear.Id = A.SourceId;
			M->Omen->Post(Clear, 0.);
		}
		if (bShow)
		{
			const FVector Base = S47Three::ToUE(S47FieldFrame::Scene(A.Anchor, Leg));
			const auto At = ResolveGroundUE(M->Web.Get(), Leg, Base, A.Visual);
			if (!At.IsSet())
			{
				UE_LOG(LogTemp, Warning, TEXT("S47: manifest %s no verified terrain in %s at %s"),
					*A.SourceId, *Leg, *Base.ToString());
				return false;
			}
			A.WorldUE = At.GetValue();
			A.ThreePos = S47Three::ToThree(A.WorldUE);
			A.SceneYaw = A.Anchor.YawDeg + S47FieldFrame::Yaw(Leg);
		}

		const bool bFirst = !A.bSpawnAttempted;
		if (bFirst)
		{
			if (!bShow) return true;
			SpawnVisuals(M, A);
			if (!A.bSpawnAttempted) return false;
		}
		else
		{
			if (auto* Mesh = A.MeshComp.Get())
			{
				Mesh->SetWorldLocationAndRotation(A.WorldUE, FRotator(0., A.SceneYaw, 0.));
				Mesh->SetVisibility(bShow);
			}
			if (auto* Light = A.PointLight.Get())
			{
				Light->SetWorldLocation(A.WorldUE + FVector(0., 0., A.Mount.LampZ()));
				Light->SetVisibility(bShow);
			}
			const auto MoveFx = [&](UNiagaraComponent* FX, double Offset)
			{
				if (!FX) return;
				FX->DeactivateImmediate();
				FX->SetWorldLocation(A.WorldUE + FVector(0., 0., Offset));
				FX->SetVisibility(bShow);
				if (bShow) FX->Activate(true);
			};
			MoveFx(A.PrimaryFx.Get(), A.Visual == ES47ManifestVisual::Cosmic ? 95. : A.Mount.BellyZ);
			MoveFx(A.SecondaryFx.Get(), A.Visual == ES47ManifestVisual::Orb ? 0. : A.Mount.DustZ());
			if (!bShow) return true;
		}

		if (!Presented(A)) return false;
		if (M->Audio)
		{
			A.AudioHumKey = FString::Printf(TEXT("manifest_%s"), *A.SourceFName.ToString());
			FS47Sound LoopOpt;
			LoopOpt.At = A.ThreePos;
			LoopOpt.Gain = IsAerialVisual(A.Visual) ? 0.24f : 0.16f;
			LoopOpt.bLoop = true;
			const FString ClipName = M->Audio->Recorded(TEXT("hum"), TEXT("hum"));
			if (!ClipName.IsEmpty())
			{
				M->Audio->LoopSfx(A.AudioHumKey, ClipName, LoopOpt);
			}
			if (bFirst) M->Audio->Far(TEXT("dog0"), A.ThreePos + FVector(12.0, 2.0, -8.0), 0.22f, 0.94f);
		}
		return true;
	}

	// The receiver and the field can resolve the same slot in different orders.
	// A missed manifestation must not erase receiver or bearing evidence.
	bool AlreadyFollowed(const FS47HiveEmission& E, int32 Night, int32 Slot)
	{
		return E.bLure && E.Night == Night && Slot >= 0 && E.Slot == Slot && E.Heard == ES47HiveHeard::Followed;
	}

	bool MayRecord(const FS47HiveEmission& E, int32 Night, int32 Slot, bool bFollowed)
	{
		if (!E.bLure || E.Night != Night || Slot < 0 || E.Slot != Slot) return false;
		return bFollowed ? E.Heard != ES47HiveHeard::Followed : E.Heard == ES47HiveHeard::None;
	}

	// World seconds. On the night clock the original three minutes last only 12.3 s.
	// A distant Carrier may stay while its own unresolved signal is on the air.
	double CarrierWindow(const FS47HiveEmission& E, int32 Night, int32 Slot, double Clock)
	{
		if (!E.bLure || E.Night != Night || Slot < 0 || E.Slot != Slot
			|| !(E.StartClock <= Clock && Clock < E.EndClock)
			|| (E.Heard != ES47HiveHeard::None && E.Heard != ES47HiveHeard::Caught)) return LureMinimumS;
		const double Limit = FS47FreeformSession::AdvanceClock(Clock, 180.);
		return FMath::Max(LureMinimumS, FMath::Min(E.EndClock, Limit) - Clock);
	}

	void RecordOutcome(const FActiveManifest& Finished, bool bFollowed)
	{
		if (Finished.EmissionSlot < 0) return;
		for (const auto& E : S47Hive::TonightEmissions())
		{
			if (!MayRecord(E, Finished.Night, Finished.EmissionSlot, bFollowed)) continue;
			S47Hive::NoteEmission(E.Slot, bFollowed ? ES47HiveHeard::Followed : ES47HiveHeard::Ignored);
			return;
		}
	}

	void ApplyConsequences(US47Main* M, FS47FreeformSession& S, const FActiveManifest& Finished, bool bFollowed, const TCHAR* Reason)
	{
		// A bearing can settle this same lure while the manifestation is live.
		// A timeout then awards neither a sighting nor a penalty for ignoring it.
		if (!bFollowed && Finished.EmissionSlot >= 0)
		{
			for (const auto& E : S47Hive::TonightEmissions())
			{
				if (AlreadyFollowed(E, Finished.Night, Finished.EmissionSlot)) return;
			}
		}

		FStoredState& St = Store();
		FS47ManifestConsequence C;
		C.Night = Finished.Night;
		C.bFollowed = bFollowed;
		C.AnchorId = Finished.Anchor.Id;
		C.Area = Finished.Anchor.Area;
		C.SourceId = Finished.SourceId;
		C.bNextNightAtSaro = !bFollowed;

		const FString AnchorTitle = Finished.Anchor.Id.IsNone()
			? Finished.Anchor.Area.ToString()
			: Finished.Anchor.Id.ToString().Replace(TEXT("_"), TEXT(" "));

		if (bFollowed)
		{
			++St.FollowedTotal;
			C.OutcomeText = FString::Printf(TEXT("Night %d: followed and logged %s at %s"),
				Finished.Night, *Finished.SourceId, *AnchorTitle);

			// 1. Registrer bevis + HiveAuthor + HiveEmission
			const FString EvKey = FString::Printf(TEXT("field_manifest_d%d_%s"), Finished.Night, *Finished.Anchor.Id.ToString());
			if (!S.HasFinding(EvKey))
			{
				S.RecordEvidence(EvKey, FString::Printf(
					TEXT("At %s near %s, something held just off the ground under clear night air until the beam broke and left ozone behind."),
					*FS47FreeformCases::Clock(S.Clock()), *AnchorTitle));
			}
			S47HiveAuthor::NoteShownId(Finished.SourceFName, Finished.Night);
			RecordOutcome(Finished, true);

			// 2. Fysisk / PC-merke på SARO
			if (S.IndoorDread.IsValid() && S.IndoorDread->Moved())
			{
				S.IndoorDread->Moved()->NoteExternalOwed(Finished.Night);
			}
			if (S.FarmSite.IsValid())
			{
				S47Crosstalk::GroundMark(M, S.FarmSite.Get(), Finished.Night, S.Seed());
				if (!S.FarmSite->Armed())
				{
					S.FarmSite->Arm(S.Clock(), Finished.Anchor.Area.ToString(), AnchorTitle,
						Finished.ActiveLeg, Finished.ThreePos);
				}
			}

			// 3. 1420 AM-kommentar (tørr Night Vale-tone) + vitne / beboerreaksjon
			const FString RadioText = FString::Printf(
				TEXT("Caliche listeners, the county road office reminds everyone that low amber flares near %s are scheduled weather balloons, even the ones that hum at sixty cycles and refuse to drift with the wind."),
				*AnchorTitle);
			if (M && M->Radio)
			{
				if (TSharedPtr<FS47Station>* Caliche = M->Radio->Stations.Find(TEXT("caliche")))
				{
					if (Caliche->IsValid())
					{
						TArray<FS47RadioLine> RadioLines;
						RadioLines.Add(FS47RadioLine(RadioText, TEXT("host")));
						(*Caliche)->Slot(RadioLines, S.Clock());
					}
				}
			}

			// Townsfolk listen to the event catalogue, not area names. Use the frozen
			// manifestation site in road metres, including when viewed from SARO.
			double RoadX = 0., RoadZ = 0.;
			const FS47EventPlace* Site = S.EventPlaces && S47OpenLand::RoadOf(
				Finished.ActiveLeg, Finished.ThreePos.X, Finished.ThreePos.Z, RoadX, RoadZ)
				? S.EventPlaces->NearestTo(FVector2D(RoadX, RoadZ), 45.) : nullptr;
			if (Site)
			{
				const FString PlaceId = Site->Id;
				S.EventPlaces->Used(PlaceId, IsAerialVisual(Finished.Visual) ? TEXT("lights") : TEXT("figure"));
				// Photo corroboration has its own, smaller catalogue. A local rumour
				// must not pay for a photograph of some other place.
				if (S.Tips.IsValid() && FS47Places::Def(PlaceId) && !FS47Places::AtSaro(PlaceId))
				{
					FS47Witness::FRec Rec;
					Rec.Id = FString::Printf(TEXT("manifest_%d_%s"), Finished.Night, *Finished.Anchor.Id.ToString());
					Rec.Who = TEXT("1420 caller");
					Rec.PlaceId = PlaceId;
					Rec.Clock = S.Clock();
					Rec.Text = FString::Printf(TEXT("Someone parked off %s watching a low light hold still past midnight."), *AnchorTitle);
					S.Tips->Witness().Add(Rec);
				}
			}
		}
		else
		{
			++St.IgnoredTotal;
			St.LastIgnoredNight = FMath::Max(St.LastIgnoredNight, Finished.Night);
			C.OutcomeText = FString::Printf(TEXT("Night %d: ignored %s at %s (%s); next night shifts toward SARO"),
				Finished.Night, *Finished.SourceId, *AnchorTitle, Reason ? Reason : TEXT("left unanswered"));

			RecordOutcome(Finished, false);

			const FString LeakText = FString::Printf(
				TEXT("An unlogged tone crossed the midnight relay near %s with nobody out to meet it. Tomorrow night the station lights at SARO may look a little closer to home."),
				*AnchorTitle);
			if (M && M->Radio)
			{
				if (TSharedPtr<FS47Station>* Caliche = M->Radio->Stations.Find(TEXT("caliche")))
				{
					if (Caliche->IsValid())
					{
						TArray<FS47RadioLine> RadioLines;
						RadioLines.Add(FS47RadioLine(LeakText, TEXT("host")));
						(*Caliche)->Slot(RadioLines, S.Clock());
					}
				}
			}
			if (S.EventPlaces.IsValid() && S.EventPlaces->Find(TEXT("caliche")))
			{
				S.EventPlaces->Used(TEXT("caliche"), TEXT("doors"));
			}
		}

		St.History.Add(MoveTemp(C));
		if (St.History.Num() > 32)
		{
			St.History.RemoveAt(0, St.History.Num() - 32);
		}
		if (M) M->RequestAutosave();
	}

	void FinishManifest(US47Main* M, FS47FreeformSession* S, bool bFollowed, bool bApplyConsequences, const TCHAR* Reason)
	{
		FActiveManifest& A = Act();
		if (!A.bActive) return;

		A.Watcher.End();
		S47PhotoGaze::Withdraw(A.SourceId);
		CleanupVisuals();

		const FActiveManifest Finished = A;
		A = FActiveManifest();

		if (bApplyConsequences && S)
		{
			ApplyConsequences(M, *S, Finished, bFollowed, Reason);
		}

		if (S47NightTally::Owns(Finished.Sys, Finished.TallyWhat))
			S47NightTally::End(Finished.Sys, Finished.TallyWhat, Reason ? Reason : TEXT("manifest over"));
		UE_LOG(LogTemp, Display, TEXT("S47: hive manifest %s ended on night %d (%s)"),
			*Finished.TallyWhat, Finished.Night, Reason ? Reason : TEXT("done"));
	}

	void AbortPresentation(US47Main* M, FActiveManifest& A)
	{
		// Technical failure is neither an ignored lure nor a gaze verdict. Keep the
		// existing once-per-night attempt guard so a missing asset cannot spin.
		UE_LOG(LogTemp, Warning, TEXT("S47: manifest %s presentation unavailable in %s"), *A.SourceId, *A.ActiveLeg);
		A.Watcher.bActive = false;
		// Only a failed initial spawn gives back the pending claim. A later
		// scene loss cannot undo an already presented, committed act.
		if (A.Watcher.BeganAt < 0) S47LoudSlots::Untake(A.Sys, A.Night, A.TallyWhat);
		FinishManifest(M, nullptr, false, false, TEXT("presentation unavailable"));
	}
}

// The registry has already applied LiveActor > marks.json > DefaultDef per key.
// An unrelated lure in this area must not mask the intended stage.
static bool S47PickFieldAnchor(const FS47AnchorRegistry& Registry, FName Area, FName Kind, FName Id, FS47AnchorEntry& Out)
{
	if (Area.IsNone()) return false;
	TArray<FName, TInlineAllocator<3>> Kinds;
	Kinds.Add(TEXT("lure"));
	Kinds.AddUnique(Kind.IsNone() ? FName(TEXT("stage")) : Kind);
	Kinds.AddUnique(TEXT("stage"));
	if (!Id.IsNone())
	{
		if (!Kind.IsNone())
			if (const auto* Exact = Registry.Find(Area, Kind, Id)) { Out = *Exact; return true; }
		for (FName Candidate : Kinds)
			if (Candidate != Kind)
				if (const auto* Named = Registry.Find(Area, Candidate, Id)) { Out = *Named; return true; }
	}
	// EventPlaces::barn is Farm|Open. Use its authored stage for unnamed farm lures
	// only when registered. Never substitute a building pivot or a guessed position.
	if (Id.IsNone() && Area == TEXT("farm") && Kind == TEXT("lure"))
		if (const auto* Yard = Registry.Find(Area, TEXT("stage"), TEXT("barn_yard")))
		{
			Out = *Yard;
			return true;
		}
	for (FName Candidate : Kinds)
	{
		const auto List = Registry.List(Area, Candidate);
		// Keep the existing SARO fallback order when a flight-only apron is added.
		// An exact request for the apron was already handled above.
		for (const auto& Entry : List)
		{
			if (Area == TEXT("saro") && Candidate == TEXT("lure") && Entry.Id == TEXT("array_apron")) continue;
			Out = Entry;
			return true;
		}
	}
	return false;
}

FS47AnchorEntry FS47HiveFieldManifest::ResolveAnchorFor(US47Main* M, FName PreferredArea, FName PreferredKind, FName PreferredId, bool bPreferSaro)
{
	FS47AnchorRegistry& Reg = FS47AnchorRegistry::Get();
	if (M && M->Web && M->Web->GetWorld())
	{
		Reg.RefreshIfNeeded(M->Web->GetWorld());
	}

	const FName AreaSaro(TEXT("saro"));
	const FName KindLure(TEXT("lure"));

	FS47AnchorEntry Pick;
	if (bPreferSaro && S47PickFieldAnchor(Reg, AreaSaro, PreferredKind, PreferredId, Pick)) return Pick;
	if (S47PickFieldAnchor(Reg, PreferredArea, PreferredKind, PreferredId, Pick)) return Pick;
	if (!bPreferSaro && PreferredArea != AreaSaro && S47PickFieldAnchor(Reg, AreaSaro, KindLure, PreferredId, Pick)) return Pick;

	// Siste skanse hvis ingen ankre er lastet i en ren enhetstest: gyldig SARO-posisjon i three-space.
	Pick.Area = PreferredArea.IsNone() ? AreaSaro : PreferredArea;
	Pick.Kind = PreferredKind.IsNone() ? KindLure : PreferredKind;
	Pick.Id = PreferredId.IsNone() ? FName(TEXT("saro_fallback")) : PreferredId;
	Pick.PosThree = (M && M->Player) ? (M->Player->Pos + FVector(48.0, 0.0, -32.0)) : FVector(48.0, 0.0, -32.0);
	Pick.WorldUE = FS47AnchorRegistry::ThreeToWorldUE(Pick.PosThree);
	Pick.bHasPosThree = true;
	Pick.bHasWorldUE = true;
	Pick.RadiusM = 30.0;
	return Pick;
}

bool FS47HiveFieldManifest::TriggerFromTicker(US47Main* M, FS47FreeformSession& S, const FS47FieldTickerDef& Def, const FS47AnchorEntry* PreferredAnchor)
{
	using namespace S47HiveFieldManifestLocal;
	if (!M || !S.Active() || !S.RulesLive() || S.InTutorial() || S.Held() || S47FieldFrame::ActiveLeg(M).IsEmpty()) return false;
	if (S.Director && S.Director->IsHushed()) return false;
	if (Active()) return false;

	const double Clock = S.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	if (FS47WeekCase::Holds(M) || FS47WeekCase::WeekCaseNightHolds(M) || S47Cryptid::Quiet()
		|| S47LoudSlots::StoryNight(Night) || (S.Happenings && (S.Happenings->BigOwns(Night) || S.Happenings->BigLive())))
	{
		return false;
	}

	const bool bPreferSaro = ShouldPrioritizeSaro(Night);
	const FS47AnchorEntry Anchor = PreferredAnchor
		? (bPreferSaro && PreferredAnchor->Area != TEXT("saro") ? ResolveAnchorFor(M, Def.Area, Def.Kind, Def.AnchorId, true) : *PreferredAnchor)
		: ResolveAnchorFor(M, Def.Area, Def.Kind, Def.AnchorId, bPreferSaro);

	FActiveManifest& A = Act();
	A = FActiveManifest();
	A.bActive = true;
	A.bFromLure = false;
	A.Night = Night;
	A.EmissionSlot = -1;
	A.Sys = Def.Sys;
	A.TallyWhat = Def.Id.ToString();
	A.SourceFName = Def.Id;
	A.Visual = VisualForTicker(Def);
	A.SourceId = BuildOmenSourceId(false, A.Visual, A.TallyWhat);
	A.Anchor = Anchor;
	A.StartClock = Clock;
	A.EndClock = Clock + FMath::Max(30.0, Def.HoldS);
	A.Main = M;

	const double HoldDuration = FMath::Max(30.0, Def.HoldS);
	S47NightTally::Keep(A.Sys, Night, A.TallyWhat, false, HoldDuration + 5.0);

	S47FieldFrame::Freeze(A.Anchor, S47FieldFrame::ActiveLeg(M));
	if (!SyncScene(M, A) || !Presented(A))
	{
		AbortPresentation(M, A);
		return false;
	}
	S47LoudSlots::ConfirmSight(A.Sys, A.Night, A.TallyWhat);
	A.Watcher.Begin(A.SourceId, VisualGazeKind(A.Visual), A.Anchor.Area.ToString(), Night);
	A.Sight.Reset();

	if (M->Omen)
	{
		FS47OmenSource Src;
		Src.Id = A.SourceId;
		Src.At = A.ThreePos;
		Src.Severity = IsAerialVisual(A.Visual) ? 0.65 : 0.78;
		Src.Reach = IsAerialVisual(A.Visual) ? 220.0 : 150.0;
		Src.bComing = false;
		M->Omen->Post(Src, HoldDuration);
	}

	UE_LOG(LogTemp, Display, TEXT("S47: hive manifest started from ticker %s at %s.%s (night %d)"),
		*A.TallyWhat, *A.Anchor.Area.ToString(), *A.Anchor.Id.ToString(), Night);
	return true;
}

bool FS47HiveFieldManifest::TriggerFromLure(US47Main* M, FS47FreeformSession& S, const TCHAR* LureVariantName, int32 Night, int32 EmissionSlot)
{
	using namespace S47HiveFieldManifestLocal;
	if (!M || !S.Active() || !S.RulesLive() || S.InTutorial() || S.Held() || S47FieldFrame::ActiveLeg(M).IsEmpty()) return false;
	if (S.Director && S.Director->IsHushed()) return false;
	if (!M->Web || !M->Web->IsLoaded() || !M->Player || !M->World) return false;
	if (Active() || S47NightTally::Busy() || M->OneAtATime()) return false;
	if (FS47WeekCase::Holds(M) || FS47WeekCase::WeekCaseNightHolds(M) || S47Cryptid::Quiet()
		|| S47LoudSlots::StoryNight(Night) || (S.Happenings && (S.Happenings->BigOwns(Night) || S.Happenings->BigLive())))
	{
		return false;
	}
	if (Store().LastLureNightTriggered == Night) return false;

	const double Clock = S.Clock();
	const double NightHour = FS47Happenings::NightHour(Clock);
	const FString VariantStr = LureVariantName ? FString(LureVariantName).ToLower().Replace(TEXT(" "), TEXT("_")) : TEXT("carrier");
	const FString What = FString::Printf(TEXT("lure_%s_n%d"), *VariantStr, Night);

	if (S47LoudSlots::On() && S47LoudSlots::Had(S47LoudSlots::ESys::Hook, Night, What)) return false;
	if (!S47LoudSlots::May(S47LoudSlots::ESys::Hook, Night, NightHour, false, What))
	{
		return false;
	}

	const bool bPreferSaro = ShouldPrioritizeSaro(Night);
	const FS47AnchorEntry Anchor = ResolveAnchorFor(M, bPreferSaro ? FName(TEXT("saro")) : FName(TEXT("farm")), FName(TEXT("lure")), NAME_None, bPreferSaro);

	Store().LastLureNightTriggered = Night;
	S47LoudSlots::Took(S47LoudSlots::ESys::Hook, Night, false, What, true);
	double LureHoldS = LureMinimumS;
	if (VariantStr == TEXT("carrier") && Anchor.Area == TEXT("farm") && Anchor.bHasAreaPosThree
		&& S47FieldFrame::ActiveLeg(M) == TEXT("saro"))
	{
		const FVector Target = S47FieldFrame::Scene(Anchor, TEXT("saro"));
		const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
		if (FVector2D::Distance({Eye.X, Eye.Z}, {Target.X, Target.Z}) > AerialRangeM)
		{
			for (const auto& E : S47Hive::TonightEmissions())
				LureHoldS = FMath::Max(LureHoldS, CarrierWindow(E, Night, EmissionSlot, Clock));
		}
	}
	S47NightTally::Keep(S47LoudSlots::ESys::Hook, Night, What, false, LureHoldS + 5.0);

	FActiveManifest& A = Act();
	A = FActiveManifest();
	A.bActive = true;
	A.bFromLure = true;
	A.Night = Night;
	A.EmissionSlot = EmissionSlot;
	A.Sys = S47LoudSlots::ESys::Hook;
	A.TallyWhat = What;
	A.SourceFName = FName(*What);
	A.Visual = VisualForLure(LureVariantName, Night);
	A.SourceId = BuildOmenSourceId(true, A.Visual, Anchor.Id.ToString());
	A.Anchor = Anchor;
	A.StartClock = Clock;
	A.EndClock = Clock + LureHoldS;
	A.Main = M;

	S47FieldFrame::Freeze(A.Anchor, S47FieldFrame::ActiveLeg(M));
	if (!SyncScene(M, A) || !Presented(A))
	{
		AbortPresentation(M, A);
		return false;
	}
	S47LoudSlots::ConfirmSight(A.Sys, A.Night, A.TallyWhat);
	S47NightTally::NoteLureGaze(A.Night, A.TallyWhat, A.SourceId);
	A.Watcher.Begin(A.SourceId, VisualGazeKind(A.Visual), A.Anchor.Area.ToString(), Night);
	A.Sight.Reset();

	if (M->Omen)
	{
		FS47OmenSource Src;
		Src.Id = A.SourceId;
		Src.At = A.ThreePos;
		Src.Severity = 0.72;
		Src.Reach = 210.0;
		Src.bComing = false;
		M->Omen->Post(Src, LureHoldS);
	}

	UE_LOG(LogTemp, Display, TEXT("S47: hive lure 3D manifest (%s) started at %s.%s on night %d"),
		*VariantStr, *A.Anchor.Area.ToString(), *A.Anchor.Id.ToString(), Night);
	return true;
}

void FS47HiveFieldManifest::NoteLureIgnored(US47Main* M, FS47FreeformSession& S, int32 Night, const TCHAR* LureVariantName)
{
	using namespace S47HiveFieldManifestLocal;
	FStoredState& St = Store();
	if (St.LastIgnoredNight == Night) return;

	FActiveManifest Dummy;
	Dummy.Night = Night;
	Dummy.bFromLure = true;
	Dummy.Visual = VisualForLure(LureVariantName, Night);
	Dummy.Anchor = ResolveAnchorFor(M, FName(TEXT("saro")), FName(TEXT("lure")), NAME_None, true);
	Dummy.SourceId = FString::Printf(TEXT("lure:%s"), LureVariantName ? LureVariantName : TEXT("lure"));
	ApplyConsequences(M, S, Dummy, false, TEXT("lure ignored"));
}

namespace S47HiveFieldManifestLocal
{
	// Never reopen an expired scene for a new trace or photo. Missing presentation
	// is not player neglect, except for a deliberate departure to a different map.
	void Expire(US47Main* M, FS47FreeformSession& S, FActiveManifest& A)
	{
		if (Presented(A) || (CanTouchScene(M) && M->Web->IsLoaded() && !M->Web->Area().IsEmpty()
			&& S47FieldFrame::Frame(M->Web->Area()).IsEmpty()))
			FinishManifest(M, &S, false, true, TEXT("manifest timeout"));
		else AbortPresentation(M, A);
	}
}

void FS47HiveFieldManifest::BeforeClockSkip(US47Main* M, FS47FreeformSession& S, double To)
{
	using namespace S47HiveFieldManifestLocal;
	FActiveManifest& A = Act();
	if (!M || !A.bActive || A.Main.Get() != M || To <= S.Clock()) return;
	if (A.Night != FS47FreeformSession::NightOf(S.Clock())) CancelForTest();
	else if (To >= A.EndClock || A.Night != FS47FreeformSession::NightOf(To)) Expire(M, S, A);
}

void FS47HiveFieldManifest::Step(US47Main* M, FS47FreeformSession& S, double Dt)
{
	using namespace S47HiveFieldManifestLocal;
	FActiveManifest& A = Act();
	if (!A.bActive) return;

	if (!M || !S.Active() || !S.RulesLive() || S.InTutorial() || (S.Director && S.Director->IsHushed()))
	{
		CancelForTest();
		return;
	}
	const double Clock = S.Clock();
	if (A.Night != FS47FreeformSession::NightOf(Clock))
	{
		CancelForTest();
		return;
	}
	const bool bHeld = S.Held();
	if (!bHeld && Clock >= A.EndClock)
	{
		Expire(M, S, A);
		return;
	}
	if (!SyncScene(M, A, bHeld))
	{
		AbortPresentation(M, A);
		return;
	}
	if (bHeld) return;

	const double SafeDt = FMath::Clamp(Dt, 0.0, 0.1);
	A.Age += SafeDt;

	S47NightTally::Keep(A.Sys, A.Night, A.TallyWhat, false, FMath::Max(10.0, (A.EndClock - Clock) + 5.0));

	if (A.ActiveLeg.IsEmpty()) return;

	if (UStaticMeshComponent* Mesh = A.MeshComp.Get())
	{
		if (IsValid(Mesh) && IsAerialVisual(A.Visual))
		{
			const float BobCm = float(FMath::Sin(A.Age * 1.3) * 32.0);
			Mesh->SetWorldLocation(A.WorldUE + FVector(0.0, 0.0, BobCm));
			Mesh->SetWorldRotation(FRotator(0.0, A.SceneYaw + A.Age * 24.0, 0.0));
			if (UNiagaraComponent* UfoFx = A.PrimaryFx.Get())
			{
				UfoFx->SetWorldLocation(A.WorldUE + FVector(0., 0., BobCm + A.Mount.BellyZ));
				UfoFx->SetVariableFloat(TEXT("User.Beam"), float(A.Mount.Beam(BobCm)));
			}
			if (UNiagaraComponent* Dust = A.SecondaryFx.Get())
			{
				Dust->SetWorldLocation(A.WorldUE + FVector(0., 0., A.Mount.DustZ(BobCm)));
				Dust->SetVariableFloat(TEXT("User.Length"), float(A.Mount.Beam(BobCm)));
			}
			if (UPointLightComponent* Light = A.PointLight.Get())
			{
				Light->SetWorldLocation(A.WorldUE + FVector(0., 0., BobCm + A.Mount.LampZ()));
			}
		}
	}

	// Omen oppdatert
	if (M->Omen)
	{
		FS47OmenSource Src;
		Src.Id = A.SourceId;
		Src.At = A.ThreePos;
		Src.Severity = IsAerialVisual(A.Visual) ? 0.65 : 0.78;
		Src.Reach = IsAerialVisual(A.Visual) ? 220.0 : 150.0;
		M->Omen->Post(Src, FMath::Max(2.0, A.EndClock - Clock));
	}

	// Only a visible registered body or live orb can own a gaze/photo sample.
	if (!Presented(A))
	{
		AbortPresentation(M, A);
		return;
	}
	if (M->Player && M->Web)
	{
		const FVector PlayerThree = M->World && M->World->bDriving
			? S47Three::ToThree(M->Player->EyeUE()) : M->Player->Pos;
		const double DistM = FVector2D::Distance(FVector2D(PlayerThree.X, PlayerThree.Z), FVector2D(A.ThreePos.X, A.ThreePos.Z));
		const double ArriveM = IsAerialVisual(A.Visual) ? AerialArriveM : GroundArriveM;
		if (DistM <= ArriveM)
		{
			A.bPlayerArrived = true;
		}

		const FVector EyeUE = M->Player->EyeUE();
		const FVector FwdUE = M->Player->ForwardUE();
		const FVector BaseUE = A.MeshComp.IsValid() ? A.MeshComp->GetComponentLocation() : A.WorldUE;
		const FVector PtsUE[3] = { BaseUE - FVector(0, 0, 50), BaseUE, BaseUE + FVector(0, 0, 75) };

		TArray<UPrimitiveComponent*> IgnoreComps;
		if (UStaticMeshComponent* Mesh = A.MeshComp.Get())
		{
			if (IsValid(Mesh)) IgnoreComps.Add(Mesh);
		}
		const AS47Web* Web = M->Web.Get();
		const double RangeUE = (IsAerialVisual(A.Visual) ? AerialRangeM : 180.0) * 100.0;

		if (A.Sight.Due(SafeDt))
		{
			auto ClearFn = [Web, &IgnoreComps](const FVector& From, const FVector& To)
			{
				return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(IgnoreComps), 90.0);
			};
			S47Gaze::FSight Measured = IsAerialVisual(A.Visual)
				? S47Gaze::SeesLight(EyeUE, FwdUE, BaseUE, 2.2, TArrayView<const FVector>(PtsUE, 3), RangeUE, 100.0, ClearFn)
				: S47Gaze::Sees(EyeUE, FwdUE, TArrayView<const FVector>(PtsUE, 3), S47Gaze::GlanceDeg, RangeUE, ClearFn);
			Measured.Dist /= 100.0;
			A.Sight.Keep(Measured);
		}

		A.Watcher.Tick(SafeDt, A.Sight.Last);

		const bool bIndoors = FS47FieldRadio::InSaroBuilding(M);
		S47PhotoGaze::Stands(A.SourceId, A.Night, TArrayView<const FVector>(PtsUE, 3), RangeUE, 90.0,
			TArrayView<UPrimitiveComponent* const>(IgnoreComps), bIndoors, true);

		const bool bPhoto = A.Watcher.BeganAt >= 0 && S47Gaze::PhotoSeenDuring(A.SourceId, A.Night, A.Watcher.BeganAt, 1e300);
		const bool bSeen = A.Watcher.Verdict() == S47Gaze::EVerdict::Seen;
		if (bSeen || bPhoto)
		{
			A.SeenHoldS += SafeDt;
			if (bPhoto || A.SeenHoldS >= 2.0)
			{
				FinishManifest(M, &S, true, true, bPhoto ? TEXT("photographed") : TEXT("seen"));
				return;
			}
		}

		if (A.bPlayerArrived && DistM > LeaveRangeM)
		{
			FinishManifest(M, &S, false, true, TEXT("player left anchor"));
			return;
		}
	}

}

bool FS47HiveFieldManifest::Active()
{
	return S47HiveFieldManifestLocal::Act().bActive;
}

FName FS47HiveFieldManifest::ActiveAnchorId()
{
	return S47HiveFieldManifestLocal::Act().Anchor.Id;
}

const UPrimitiveComponent* FS47HiveFieldManifest::PhotoBody(US47Main* M, bool& bOrb)
{
	using namespace S47HiveFieldManifestLocal;
	bOrb = false;
	const auto& A = Act();
	if (!A.bActive || A.Main.Get() != M || !CanTouchScene(M) || !M->Freeform || !A.Watcher.bActive
		|| !Presented(A) || A.ActiveLeg != S47FieldFrame::ActiveLeg(M) || FS47FieldRadio::InSaroBuilding(M)) return nullptr;
	auto& S = *M->Freeform;
	if (!S.Active() || !S.RulesLive() || S.InTutorial() || (S.Director && S.Director->IsHushed())
		|| S.Clock() < A.StartClock || S.Clock() >= A.EndClock || FS47FreeformSession::NightOf(S.Clock()) != A.Night) return nullptr;
	bOrb = A.Visual == ES47ManifestVisual::Orb;
	if (bOrb) return A.PrimaryFx.Get();
	return A.MeshComp.Get();
}

FString FS47HiveFieldManifest::ActiveSourceId()
{
	return S47HiveFieldManifestLocal::Act().SourceId;
}

bool FS47HiveFieldManifest::ShouldPrioritizeSaro(int32 Night)
{
	const int32 LastIgn = S47HiveFieldManifestLocal::Store().LastIgnoredNight;
	return LastIgn > 0 && Night > LastIgn && Night <= LastIgn + 2;
}

int32 FS47HiveFieldManifest::FollowedCount()
{
	return S47HiveFieldManifestLocal::Store().FollowedTotal;
}

int32 FS47HiveFieldManifest::IgnoredCount()
{
	return S47HiveFieldManifestLocal::Store().IgnoredTotal;
}

const TArray<FS47ManifestConsequence>& FS47HiveFieldManifest::Consequences()
{
	return S47HiveFieldManifestLocal::Store().History;
}

namespace S47HiveFieldManifestLocal
{
	FName LoggedLure(const TArray<FS47ManifestConsequence>& History, int32 Tonight, TFunctionRef<bool(const FString&)> Logged)
	{
		if (Tonight <= 1) return NAME_None;
		for (int32 I = History.Num() - 1; I >= 0; --I)
		{
			const auto& C = History[I];
			if (C.Night != Tonight - 1 || !C.bFollowed || C.bNextNightAtSaro || C.AnchorId.IsNone()) continue;
			const FString Anchor = C.AnchorId.ToString();
			if (C.SourceId == TEXT("lure:") + Anchor && Logged(FString::Printf(TEXT("field_manifest_d%d_%s"), C.Night, *Anchor)))
				return C.AnchorId;
		}
		return NAME_None;
	}
}

FName FS47HiveFieldManifest::LastNightLure(const FS47FreeformSession& Session)
{
	return S47HiveFieldManifestLocal::LoggedLure(Consequences(), Session.Day(),
		[&Session](const FString& Key) { return Session.HasFinding(Key); });
}

S47J::FObj FS47HiveFieldManifest::Save()
{
	using namespace S47HiveFieldManifestLocal;
	const FStoredState& St = Store();
	// A first lure is spent before it has a Followed/Ignored result, including on Continue.
	if (St.History.IsEmpty() && St.LastIgnoredNight <= 0 && St.LastLureNightTriggered <= 0
		&& St.FollowedTotal == 0 && St.IgnoredTotal == 0)
	{
		return S47J::FObj();
	}
	auto O = S47J::New();
	S47J::Set(O, TEXT("lastIgnoredNight"), St.LastIgnoredNight);
	S47J::Set(O, TEXT("followed"), St.FollowedTotal);
	S47J::Set(O, TEXT("ignored"), St.IgnoredTotal);
	S47J::Set(O, TEXT("lastLureNight"), St.LastLureNightTriggered);
	TArray<TSharedPtr<FJsonValue>> Arr;
	for (const FS47ManifestConsequence& C : St.History)
	{
		auto Item = S47J::New();
		S47J::Set(Item, TEXT("night"), C.Night);
		S47J::Set(Item, TEXT("followed"), C.bFollowed);
		S47J::Set(Item, TEXT("anchor"), C.AnchorId.ToString());
		S47J::Set(Item, TEXT("area"), C.Area.ToString());
		S47J::Set(Item, TEXT("source"), C.SourceId);
		S47J::Set(Item, TEXT("text"), C.OutcomeText);
		S47J::Set(Item, TEXT("nextSaro"), C.bNextNightAtSaro);
		Arr.Add(MakeShared<FJsonValueObject>(Item));
	}
	O->SetArrayField(TEXT("consequences"), Arr);
	return O;
}

void FS47HiveFieldManifest::Load(const S47J::FObj& Saved)
{
	using namespace S47HiveFieldManifestLocal;
	CancelForTest();
	Store() = FStoredState();
	if (!Saved.IsValid()) return;

	FStoredState& St = Store();
	St.LastIgnoredNight = FMath::Clamp(S47J::Int(Saved, TEXT("lastIgnoredNight")), 0, 1000000);
	St.FollowedTotal = FMath::Clamp(S47J::Int(Saved, TEXT("followed")), 0, 1000000);
	St.IgnoredTotal = FMath::Clamp(S47J::Int(Saved, TEXT("ignored")), 0, 1000000);
	St.LastLureNightTriggered = FMath::Clamp(S47J::Int(Saved, TEXT("lastLureNight")), 0, 1000000);
	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (Saved->TryGetArrayField(TEXT("consequences"), Arr) && Arr)
	{
		for (const TSharedPtr<FJsonValue>& V : *Arr)
		{
			const S47J::FObj Item = V.IsValid() ? V->AsObject() : nullptr;
			if (!Item.IsValid()) continue;
			FS47ManifestConsequence C;
			C.Night = FMath::Clamp(S47J::Int(Item, TEXT("night")), 0, 1000000);
			C.bFollowed = S47J::Bool(Item, TEXT("followed"));
			C.AnchorId = FName(*S47J::Str(Item, TEXT("anchor")));
			C.Area = FName(*S47J::Str(Item, TEXT("area")));
			C.SourceId = S47J::Str(Item, TEXT("source"));
			C.OutcomeText = S47J::Str(Item, TEXT("text"));
			C.bNextNightAtSaro = S47J::Bool(Item, TEXT("nextSaro"));
			St.History.Add(MoveTemp(C));
		}
	}
}

void FS47HiveFieldManifest::Reset()
{
	using namespace S47HiveFieldManifestLocal;
	CancelForTest();
	Store() = FStoredState();
}

void FS47HiveFieldManifest::CancelForTest()
{
	using namespace S47HiveFieldManifestLocal;
	if (!Act().bActive) return;
	FinishManifest(Act().Main.Get(), nullptr, false, false, TEXT("cancelled"));
}

bool FS47HiveFieldManifest::SelfTest(TArray<FString>& Lines)
{
	using namespace S47HiveFieldManifestLocal;
	bool bOk = true;
	const auto Check = [&](bool bCond, const TCHAR* What)
	{
		bOk &= bCond;
		Lines.Add(FString::Printf(TEXT("%s hive manifest: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What));
	};

	{
		const FCraftMount Saucer = CraftMount(FBox(FVector(-600., -599., -221.), FVector(600., 599., 221.)), true);
		Check(Saucer.LampZ() < -221. && Saucer.BellyZ < -132. && Saucer.BellyZ > -150. && Saucer.Radius == 540.
			&& Saucer.Beam() == AerialHeightCm + Saucer.BellyZ && Saucer.DustZ() - .5 * Saucer.Beam() == -AerialHeightCm,
			TEXT("the lamp clears the saucer and the beam still reaches the anchor plane"));
		for (double Bob : {-32., 32.})
		{
			Check(Saucer.DustZ(Bob) - .5 * Saucer.Beam(Bob) == -AerialHeightCm
				&& FMath::IsNearlyEqual(Saucer.DustZ(Bob) + .5 * Saucer.Beam(Bob), Saucer.BellyZ + Bob, 1.e-6),
				TEXT("the dust column ends at the surface as the craft bobs"));
		}
		const FCraftMount Orb;
		Check(Orb.LampZ() == 0. && Orb.BellyZ == 0., TEXT("a glow without a hull stays centred"));
	}
	{
		FS47HiveEmission Test;
		Test.Night = 9; Test.Slot = 2; Test.bLure = true;
		const double Start = 8.*86400. + 23.*3600.;
		Test.StartClock = Start; Test.EndClock = Start + 2000.;
		Check(CarrierWindow(Test, 9, 2, Start) == 2000. && CarrierWindow(Test, 9, 2, Start + 1900.) == 180.
			&& CarrierWindow(Test, 9, 2, Start - 1.) == 180. && CarrierWindow(Test, 9, 3, Start) == 180.
			&& CarrierWindow(Test, 10, 2, Start) == 180., TEXT("only the current Carrier can extend the field window while on air"));
		Test.Heard = ES47HiveHeard::Caught;
		Test.EndClock = Start + 4200.;
		const double Longest = CarrierWindow(Test, 9, 2, Start);
		Test.Heard = ES47HiveHeard::Followed;
		const bool bClosed = CarrierWindow(Test, 9, 2, Start) == 180.;
		Test.Heard = ES47HiveHeard::Ignored;
		Check(Longest == 2640. && bClosed && CarrierWindow(Test, 9, 2, Start) == 180.,
			TEXT("a caught Carrier may wait up to three active minutes, a resolved one gets no extra time"));
		Test.Heard = ES47HiveHeard::None;
		Check(MayRecord(Test, 9, 2, false) && !MayRecord(Test, 10, 2, true) && !MayRecord(Test, 9, 3, true),
			TEXT("a missed signal belongs to a single night and lure slot"));
		Test.Heard = ES47HiveHeard::Caught;
		Check(!AlreadyFollowed(Test, 9, 2) && !MayRecord(Test, 9, 2, false) && MayRecord(Test, 9, 2, true), TEXT("a caught emission can only advance"));
		Test.Heard = ES47HiveHeard::Followed;
		Check(AlreadyFollowed(Test, 9, 2) && !AlreadyFollowed(Test, 10, 2) && !AlreadyFollowed(Test, 9, -1)
			&& !AlreadyFollowed(Test, 9, 3), TEXT("a bearing settles only its own lure before field timeout"));
		Check(!MayRecord(Test, 9, 2, false) && !MayRecord(Test, 9, 2, true), TEXT("a followed emission cannot be downgraded or counted twice"));
	}

	{
		FS47AnchorEntry Probe;
		Probe.Area = TEXT("farm");
		Probe.bHasAreaPosThree = true;
		Probe.AreaPosThree = FVector(146., 4., 214.);
		const FVector Road = S47FieldFrame::Scene(Probe, TEXT("road"));
		const FVector Saro = S47FieldFrame::Scene(Probe, TEXT("saro"));
		const FVector Station = S47FieldFrame::Scene(Probe, TEXT("station01"));
		Check(Road.Equals(FVector(8146., 4., 214.)) && Saro.Equals(FVector(122., 4., 514.)) &&
			S47HighwayLandscape::ToCanonical(TEXT("saro"), Saro).Equals(Road) &&
			S47HighwayLandscape::ToCanonical(TEXT("station01"), Station).Equals(Road) &&
			FMath::IsNearlyEqual(S47FieldFrame::Yaw(TEXT("station01")), 90., .001),
			TEXT("field stages preserve one county point across all three exterior frames"));
		Probe.Area = TEXT("saro");
		Probe.AreaPosThree = Saro;
		Check(S47FieldFrame::Scene(Probe, TEXT("saro")).Equals(Saro) &&
			S47FieldFrame::Scene(Probe, TEXT("road")).Equals(Road),
			TEXT("SARO scene anchors are not offset twice"));
		Probe.Area = TEXT("land");
		Probe.Id = TEXT("motel");
		Probe.Kind = TEXT("lure");
		Probe.Source = S47AnchorRegistry::ESource::LiveActor;
		Probe.PosThree = Saro;
		Probe.bHasPosThree = true;
		Check(S47FieldFrame::Scene(Probe, TEXT("road")).Equals(Road)
			&& S47FieldFrame::Frame(TEXT("roswell")).IsEmpty()
			&& S47FieldFrame::Frame(TEXT("diner")) == TEXT("road")
			&& S47FieldFrame::Frame(TEXT("motel")) == TEXT("saro"),
			TEXT("live desk and area aliases use their real frames, old road has none"));
	}

	{
		FActiveManifest Empty;
		Empty.ActiveLeg = TEXT("road");
		Empty.bSpawnAttempted = true;
		Empty.Visual = ES47ManifestVisual::ShadowFigure;
		const bool bNoBody = !Presented(Empty);
		Empty.Visual = ES47ManifestVisual::Orb;
		Check(bNoBody && !Presented(Empty), TEXT("a spawn attempt alone cannot prove a body or an orb"));
	}

	const FStoredState SavedStore = Store();
	const bool bWasActive = Act().bActive;
	Reset();

	{
		const bool bEmpty = !Save().IsValid();
		Store().LastLureNightTriggered = 3;
		const S47J::FObj Spent = Save();
		Reset();
		if (Spent.IsValid()) Load(S47J::Read(S47J::Write(Spent)));
		Check(bEmpty && Store().LastLureNightTriggered == 3 && Consequences().IsEmpty()
			&& FollowedCount() == 0 && IgnoredCount() == 0 && !ShouldPrioritizeSaro(4),
			TEXT("Continue preserves the first spent lure before any result without inventing a consequence"));
		Load(S47J::New());
		Check(Store().LastLureNightTriggered == 0 && !Save().IsValid(),
			TEXT("older saves without lastLureNight leave the first lure available"));
	}

	// 1. AnchorRegistry live lookup (saro vs farm preference ved Ignored).
	FS47AnchorRegistry& Reg = FS47AnchorRegistry::Get();
	const bool bHadLive = Reg.HasLiveAnchors();
	if (!bHadLive)
	{
		FS47AnchorEntry SaroTest;
		SaroTest.Area = FName(TEXT("saro"));
		SaroTest.Kind = FName(TEXT("lure"));
		SaroTest.Id = FName(TEXT("test_gate"));
		SaroTest.PosThree = FVector(38.0, 0.0, -24.0);
		SaroTest.bHasPosThree = true;
		Reg.RegisterLiveEntry(SaroTest);
	}

	const FS47AnchorEntry NormalPick = ResolveAnchorFor(nullptr, FName(TEXT("farm")), FName(TEXT("lure")), FName(TEXT("windmill_pad")), false);
	Store().LastIgnoredNight = 4;
	const bool bPrioritizesSaro = ShouldPrioritizeSaro(5) && !ShouldPrioritizeSaro(4) && !ShouldPrioritizeSaro(8);
	const FS47AnchorEntry SaroPick = ResolveAnchorFor(nullptr, FName(TEXT("farm")), FName(TEXT("lure")), FName(TEXT("windmill_pad")), ShouldPrioritizeSaro(5));
	if (!bHadLive)
	{
		Reg.ClearLiveWorld();
	}
	Check(!NormalPick.Id.IsNone() && bPrioritizesSaro && SaroPick.Area == FName(TEXT("saro")),
		TEXT("ResolveAnchorFor uses AnchorRegistry and shifts to saro on night after Ignored"));

	{
		FS47AnchorRegistry Local;
		Local.ClearAll();
		FS47AnchorEntry Entry;
		Entry.Area = TEXT("farm");
		Entry.Kind = TEXT("lure");
		Entry.Id = TEXT("backroom");
		Entry.PosThree = FVector(1., 0., 3.);
		Entry.bHasPosThree = true;
		Local.RegisterLiveEntry(Entry);
		FS47AnchorEntry Result;
		Check(S47PickFieldAnchor(Local, TEXT("farm"), TEXT("lure"), NAME_None, Result)
			&& Result.Id == TEXT("backroom"), TEXT("unnamed farm lure retains the original fallback without the yard"));
		const bool bFallback = S47PickFieldAnchor(Local, TEXT("farm"), TEXT("stage"), TEXT("barn_yard"), Result)
			&& Result.Id == TEXT("backroom");
		Entry.Id = TEXT("barn_yard");
		Local.RegisterLiveEntry(Entry);
		Entry.Kind = TEXT("stage");
		Local.RegisterFallbackDef(Entry);
		Entry.PosThree.X = 9.;
		Local.RegisterLiveEntry(Entry);
		Check(S47PickFieldAnchor(Local, TEXT("farm"), TEXT("lure"), NAME_None, Result)
			&& Result.Id == Entry.Id && Result.Kind == Entry.Kind && Result.PosThree.Equals(Entry.PosThree)
			&& Result.Source == S47AnchorRegistry::ESource::LiveActor,
			TEXT("unnamed farm lure follows the live outdoor yard when available"));
		Check(bFallback && S47PickFieldAnchor(Local, TEXT("farm"), TEXT("stage"), TEXT("barn_yard"), Result)
			&& Result.Kind == Entry.Kind && Result.Id == Entry.Id && Result.PosThree.Equals(Entry.PosThree),
			TEXT("ft_farm_crawler prefers its exact live barn_yard stage over other lures and the default"));
		Entry.Area = TEXT("saro");
		Entry.Kind = TEXT("lure");
		Entry.Id = TEXT("gate_west");
		Local.RegisterLiveEntry(Entry);
		Entry.Id = TEXT("array_apron");
		Local.RegisterLiveEntry(Entry);
		Check(S47PickFieldAnchor(Local, Entry.Area, Entry.Kind, Entry.Id, Result) && Result.Id == Entry.Id
			&& S47PickFieldAnchor(Local, Entry.Area, Entry.Kind, NAME_None, Result) && Result.Id == TEXT("gate_west")
			&& S47PickFieldAnchor(Local, Entry.Area, Entry.Kind, TEXT("windmill_pad"), Result) && Result.Id == TEXT("gate_west"),
			TEXT("the flight-only SARO apron preserves the earlier ground fallback for redirects and unnamed events"));
	}

	// 2. Save / Load av NextNight-konsekvenser.
	Store().FollowedTotal = 2;
	Store().IgnoredTotal = 1;
	FS47ManifestConsequence C1;
	C1.Night = 4;
	C1.bFollowed = false;
	C1.AnchorId = FName(TEXT("windmill_pad"));
	C1.Area = FName(TEXT("farm"));
	C1.SourceId = TEXT("ufo:ft_farm_df_hum");
	C1.OutcomeText = TEXT("ignored on night 4");
	C1.bNextNightAtSaro = true;
	Store().History.Add(C1);

	const S47J::FObj Saved = Save();
	Reset();
	Check(FollowedCount() == 0 && IgnoredCount() == 0 && Consequences().IsEmpty(),
		TEXT("Reset clears manifest state and consequences"));
	Load(Saved);
	Check(FollowedCount() == 2 && IgnoredCount() == 1 && Consequences().Num() == 1 && ShouldPrioritizeSaro(5),
		TEXT("Save/Load preserves Followed/Ignored counts, consequences and next-night saro priority"));

	FS47ManifestConsequence Lure;
	Lure.Night = 4;
	Lure.AnchorId = TEXT("barn_yard");
	Lure.SourceId = TEXT("lure:barn_yard");
	const auto Logged = [](const FString& Key) { return Key == TEXT("field_manifest_d4_barn_yard"); };
	Store().History.Add(Lure);
	Check(LoggedLure(Consequences(), 5, Logged).IsNone(), TEXT("an ignored lure is never reported as followed"));
	Store().History.Last().bFollowed = true;
	const auto SavedLure = Save();
	Reset();
	Load(SavedLure);
	Check(LoggedLure(Consequences(), 5, Logged) == TEXT("barn_yard")
		&& LoggedLure(Consequences(), 4, Logged).IsNone() && LoggedLure(Consequences(), 6, Logged).IsNone()
		&& LoggedLure(Consequences(), 5, [](const FString&) { return false; }).IsNone(),
		TEXT("only the next night and matching finding return a completed lure after reload"));
	Store().History.Last().SourceId = TEXT("ufo:barn_yard");
	Check(LoggedLure(Consequences(), 5, Logged).IsNone(), TEXT("a regular ticker at the same anchor is not a lure"));
	Reset();
	Store() = SavedStore;
	(void)bWasActive;
	return bOk;
}
