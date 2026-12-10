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
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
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

	FVector ResolveGroundUE(UWorld* World, const FVector& BaseUE, ES47ManifestVisual Visual)
	{
		FVector Out = BaseUE;
		if (World && !World->bIsTearingDown)
		{
			FHitResult Hit;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(S47ManifestGround), false);
			const FVector From(BaseUE.X, BaseUE.Y, BaseUE.Z + 500.0);
			const FVector To(BaseUE.X, BaseUE.Y, BaseUE.Z - 900.0);
			if (World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q))
			{
				Out = Hit.ImpactPoint;
			}
		}
		if (IsAerialVisual(Visual))
		{
			Out.Z += AerialHeightCm;
		}
		return Out;
	}

	void SpawnVisuals(US47Main* M, FActiveManifest& A)
	{
		if (!CanTouchScene(M) || !M->Web->GetRootComponent()) return;
		A.bSpawnAttempted = true;
		AS47Web* Web = M->Web.Get();
		USceneComponent* Root = Web->GetRootComponent();
		UWorld* World = Web->GetWorld();

		A.WorldUE = ResolveGroundUE(World, A.Anchor.bHasWorldUE ? A.Anchor.WorldUE : FS47AnchorRegistry::ThreeToWorldUE(A.Anchor.PosThree), A.Visual);
		A.ThreePos = FS47AnchorRegistry::WorldUEToThree(A.WorldUE);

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
				Comp->SetWorldRotation(FRotator(0.0, A.Anchor.YawDeg, 0.0));
				Comp->RegisterComponent();
				A.MeshComp = Comp;
			}
		}

		const S47FxPass::ETier Tier = S47FxPass::Tier(M);
		const bool bCalm = false;
		if (A.Visual == ES47ManifestVisual::CraftSaucer || A.Visual == ES47ManifestVisual::CraftTriangle)
		{
			if (UNiagaraComponent* UfoFx = S47FxPass::Make(Web, Root, S47FxPass::Ufo, TEXT("S47ManifestUfoFx")))
			{
				UfoFx->SetWorldLocation(A.WorldUE);
				S47FxPass::Apply(UfoFx, S47FxPass::UfoFrame(230.0, AerialHeightCm, 0.72, 0.0, 1.0, Tier, bCalm));
				UfoFx->Activate(true);
				A.PrimaryFx = UfoFx;
			}
			if (UNiagaraComponent* DustFx = S47FxPass::Make(Web, Root, S47FxPass::BeamDust, TEXT("S47ManifestBeamDust")))
			{
				DustFx->SetWorldLocation(A.WorldUE - FVector(0.0, 0.0, AerialHeightCm * 0.5));
				S47FxPass::Apply(DustFx, S47FxPass::BeamFrame(AerialHeightCm, 180.0, 0.75, 0.35, FVector::ZeroVector, Tier, FLinearColor(0.95f, 0.85f, 0.65f, 1.f)));
				DustFx->Activate(true);
				A.SecondaryFx = DustFx;
			}
		}
		else if (A.Visual == ES47ManifestVisual::Orb)
		{
			if (UNiagaraComponent* OrbFx = S47FxPass::Make(Web, Root, OrbFxPath, TEXT("S47ManifestOrbFx")))
			{
				OrbFx->SetWorldLocation(A.WorldUE);
				S47FxPass::Apply(OrbFx, S47FxPass::GlowExtra(0.75, 0.80, 0.65, Tier == S47FxPass::ETier::Low, bCalm));
				OrbFx->Activate(true);
				A.PrimaryFx = OrbFx;
			}
			if (UNiagaraComponent* SparkFx = S47FxPass::Make(Web, Root, ArcSparksFxPath, TEXT("S47ManifestSparksFx")))
			{
				SparkFx->SetWorldLocation(A.WorldUE);
				SparkFx->Activate(true);
				A.SecondaryFx = SparkFx;
			}
		}
		else if (A.Visual == ES47ManifestVisual::Cosmic)
		{
			UNiagaraComponent* CosFx = S47FxPass::Make(Web, Root, S47FxPass::Cosmic, TEXT("S47ManifestCosmicFx"));
			if (!CosFx) CosFx = S47FxPass::Make(Web, Root, S47FxPass::Glow, TEXT("S47ManifestCosmicGlowFx"));
			if (CosFx)
			{
				CosFx->SetWorldLocation(A.WorldUE + FVector(0.0, 0.0, 95.0));
				S47FxPass::Apply(CosFx, S47FxPass::CosmicFrame(195.0, 0.5, 1.0, Tier, bCalm));
				CosFx->Activate(true);
				A.PrimaryFx = CosFx;
			}
		}
		else
		{
			if (UNiagaraComponent* RiftFx = S47FxPass::Make(Web, Root, S47FxPass::Rift, TEXT("S47ManifestRiftFx")))
			{
				RiftFx->SetWorldLocation(A.WorldUE);
				S47FxPass::Apply(RiftFx, S47FxPass::RiftFire(true, 180.0, Tier, bCalm));
				RiftFx->Activate(true);
				A.PrimaryFx = RiftFx;
			}
		}

		if (IsAerialVisual(A.Visual))
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(Web);
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetIntensityUnits(ELightUnits::Lumens);
			Light->SetIntensity(A.Visual == ES47ManifestVisual::Orb ? 1400.f : 2200.f);
			Light->SetAttenuationRadius(2600.f);
			Light->SetLightColor(A.Visual == ES47ManifestVisual::CraftTriangle ? FLinearColor(0.95f, 0.42f, 0.25f) : FLinearColor(1.f, 0.88f, 0.68f));
			Light->SetCastShadows(false);
			Light->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
			Light->SetWorldLocation(A.WorldUE);
			Light->RegisterComponent();
			A.PointLight = Light;
		}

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
			M->Audio->Far(TEXT("dog0"), A.ThreePos + FVector(12.0, 2.0, -8.0), 0.22f, 0.94f);
		}
	}

	void ApplyConsequences(US47Main* M, FS47FreeformSession& S, const FActiveManifest& Finished, bool bFollowed, const TCHAR* Reason)
	{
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
			if (Finished.EmissionSlot >= 0)
			{
				S47Hive::NoteEmission(Finished.EmissionSlot, ES47HiveHeard::Followed);
			}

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
						Finished.Anchor.Area.ToString(), Finished.ThreePos);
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

			const FString PlaceId = Finished.Anchor.Area == TEXT("farm") ? TEXT("alderete")
				: Finished.Anchor.Area == TEXT("town") ? TEXT("caliche")
				: TEXT("highway");
			if (S.EventPlaces.IsValid() && S.EventPlaces->Find(PlaceId))
			{
				S.EventPlaces->Used(PlaceId, IsAerialVisual(Finished.Visual) ? TEXT("lights") : TEXT("figure"));
				if (S.Tips.IsValid())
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

			if (Finished.EmissionSlot >= 0)
			{
				S47Hive::NoteEmission(Finished.EmissionSlot, ES47HiveHeard::Ignored);
			}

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
		CleanupVisuals();

		const FActiveManifest Finished = A;
		A = FActiveManifest();

		if (bApplyConsequences && S)
		{
			ApplyConsequences(M, *S, Finished, bFollowed, Reason);
		}

		S47NightTally::End(Finished.Sys, Finished.TallyWhat, Reason ? Reason : TEXT("manifest over"));
		UE_LOG(LogTemp, Display, TEXT("S47: hive manifest %s ended on night %d (%s)"),
			*Finished.TallyWhat, Finished.Night, Reason ? Reason : TEXT("done"));
	}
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
	const FName KindStage(TEXT("stage"));

	auto TryPickList = [&](FName Area, FName Kind, FName MatchId, FS47AnchorEntry& Out) -> bool
	{
		if (!MatchId.IsNone())
		{
			if (const FS47AnchorEntry* Direct = Reg.Find(Area, Kind, MatchId))
			{
				Out = *Direct;
				return true;
			}
		}
		const TArray<FS47AnchorEntry> List = Reg.List(Area, Kind);
		if (!List.IsEmpty())
		{
			Out = List[0];
			return true;
		}
		return false;
	};

	FS47AnchorEntry Pick;
	if (bPreferSaro)
	{
		if (TryPickList(AreaSaro, KindLure, PreferredId, Pick)) return Pick;
		if (TryPickList(AreaSaro, KindStage, PreferredId, Pick)) return Pick;
	}

	if (!PreferredArea.IsNone())
	{
		if (TryPickList(PreferredArea, KindLure, PreferredId, Pick)) return Pick;
		if (TryPickList(PreferredArea, PreferredKind.IsNone() ? KindStage : PreferredKind, PreferredId, Pick)) return Pick;
		if (TryPickList(PreferredArea, KindStage, PreferredId, Pick)) return Pick;
	}

	if (TryPickList(AreaSaro, KindLure, PreferredId, Pick)) return Pick;
	if (TryPickList(AreaSaro, KindStage, PreferredId, Pick)) return Pick;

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
	if (!M || !S.Active() || !S.RulesLive() || S.InTutorial() || S.Held()) return false;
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

	SpawnVisuals(M, A);
	if (A.WorldUE.IsZero() && A.Anchor.bHasPosThree)
	{
		A.ThreePos = A.Anchor.PosThree;
		A.WorldUE = FS47AnchorRegistry::ThreeToWorldUE(A.ThreePos);
	}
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
	if (!M || !S.Active() || !S.RulesLive() || S.InTutorial() || S.Held()) return false;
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

	if (!S47LoudSlots::May(S47LoudSlots::ESys::Hook, Night, NightHour, false, What))
	{
		return false;
	}

	const bool bPreferSaro = ShouldPrioritizeSaro(Night);
	const FS47AnchorEntry Anchor = ResolveAnchorFor(M, bPreferSaro ? FName(TEXT("saro")) : FName(TEXT("farm")), FName(TEXT("lure")), NAME_None, bPreferSaro);

	Store().LastLureNightTriggered = Night;
	S47LoudSlots::Took(S47LoudSlots::ESys::Hook, Night, false, What, false);
	constexpr double LureHoldS = 180.0;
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

	SpawnVisuals(M, A);
	if (A.WorldUE.IsZero() && A.Anchor.bHasPosThree)
	{
		A.ThreePos = A.Anchor.PosThree;
		A.WorldUE = FS47AnchorRegistry::ThreeToWorldUE(A.ThreePos);
	}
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
	if (S.Held()) return;

	if (!A.bSpawnAttempted && CanTouchScene(M))
	{
		SpawnVisuals(M, A);
	}

	const double SafeDt = FMath::Clamp(Dt, 0.0, 0.1);
	A.Age += SafeDt;
	const double Clock = S.Clock();

	S47NightTally::Keep(A.Sys, A.Night, A.TallyWhat, false, FMath::Max(10.0, (A.EndClock - Clock) + 5.0));

	if (UStaticMeshComponent* Mesh = A.MeshComp.Get())
	{
		if (IsValid(Mesh) && IsAerialVisual(A.Visual))
		{
			const float BobCm = float(FMath::Sin(A.Age * 1.3) * 32.0);
			Mesh->SetWorldLocation(A.WorldUE + FVector(0.0, 0.0, BobCm));
			Mesh->SetWorldRotation(FRotator(0.0, A.Anchor.YawDeg + A.Age * 24.0, 0.0));
			if (UNiagaraComponent* UfoFx = A.PrimaryFx.Get())
			{
				UfoFx->SetWorldLocation(A.WorldUE + FVector(0.0, 0.0, BobCm));
			}
			if (UPointLightComponent* Light = A.PointLight.Get())
			{
				Light->SetWorldLocation(A.WorldUE + FVector(0.0, 0.0, BobCm));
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

	// Gaze 10 Hz + S47PhotoGaze::Stands
	if (M->Player && M->Web)
	{
		const FVector PlayerThree(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		const double DistM = FVector2D::Distance(FVector2D(PlayerThree.X, PlayerThree.Z), FVector2D(A.ThreePos.X, A.ThreePos.Z));
		const double ArriveM = IsAerialVisual(A.Visual) ? AerialArriveM : GroundArriveM;
		if (DistM <= ArriveM)
		{
			A.bPlayerArrived = true;
		}

		const FVector EyeUE = M->Player->EyeUE();
		const FVector FwdUE = M->Player->ForwardUE();
		const FVector BaseUE = A.WorldUE;
		const FVector PtsUE[3] = { BaseUE - FVector(0, 0, 50), BaseUE, BaseUE + FVector(0, 0, 75) };

		TArray<UPrimitiveComponent*> IgnoreComps;
		if (UStaticMeshComponent* Mesh = A.MeshComp.Get())
		{
			if (IsValid(Mesh)) IgnoreComps.Add(Mesh);
		}
		const AS47Web* Web = M->Web.Get();
		const double RangeUE = (IsAerialVisual(A.Visual) ? 320.0 : 180.0) * 100.0;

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
			TArrayView<UPrimitiveComponent* const>(IgnoreComps), bIndoors);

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

	if (Clock >= A.EndClock)
	{
		FinishManifest(M, &S, false, true, TEXT("manifest timeout"));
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

S47J::FObj FS47HiveFieldManifest::Save()
{
	using namespace S47HiveFieldManifestLocal;
	const FStoredState& St = Store();
	if (St.History.IsEmpty() && St.LastIgnoredNight <= 0 && St.FollowedTotal == 0 && St.IgnoredTotal == 0)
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

	const FStoredState SavedStore = Store();
	const bool bWasActive = Act().bActive;
	Reset();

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

	Reset();
	Store() = SavedStore;
	(void)bWasActive;
	return bOk;
}
