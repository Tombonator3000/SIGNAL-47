// SURVEY-01: STATION 01's web-era ground, scatter and early LODs, behind s47.look.Station01Fix (S47Station01Fix.h).
#include "S47Station01Fix.h"

#include "S47Freeform.h"
#include "S47FreeformTerrain.h"
#include "S47Main.h"
#include "S47MesaRock.h"
#include "S47Web.h"
#include "S47WorldLayer.h"
#include "S47Weather.h"
#include "S47WeatherLive.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Station01Fix, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CvStation01Fix(TEXT("s47.look.Station01Fix"), 1,
		TEXT("SURVEY-01: 1 (default, Tom 26 Nov) = STATION 01's sand drawn with SARO's desert ground, the web's low-poly scatter hidden under Freeform's plants, ")
		TEXT("the native hut and instruments held at LOD0. 0 = as before."));

	// The exported nodes, found by name under the station's group (manifest 1103, 1120 under stationCorridor, 1105-1109).
	const TCHAR* const ScatterNames[] = { TEXT("scatter-block"), TEXT("scatter-slab"), TEXT("scatter-creo"), TEXT("scatter-yucca"), TEXT("scatter-grass") };

	struct FPartLease
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UStaticMesh> Mesh;
		bool bOurs = false;
		void Claim(UStaticMeshComponent* Part) { Actor = Part->GetOwner(); Mesh = Part->GetStaticMesh(); bOurs = true; }
		bool SamePart(UStaticMeshComponent* Part) const
		{
			return bOurs && Part && Actor.IsValid() && Part->GetOwner() == Actor.Get()
				&& Mesh.IsValid() && Part->GetStaticMesh() == Mesh.Get();
		}
	};
	struct FGround : FPartLease
	{
		TStrongObjectPtr<UMaterialInterface> Before;
		TWeakObjectPtr<UMaterialInterface> Applied;
		bool StillApplied(UStaticMeshComponent* Part) const
		{
			return SamePart(Part) && Applied.IsValid() && Part->OverrideMaterials.IsValidIndex(0)
				&& Part->OverrideMaterials[0].Get() == Applied.Get();
		}
		void Return()
		{
			auto* Part = C.Get();
			if (StillApplied(Part)) Part->SetMaterial(0, Before.Get());
			Before.Reset(); Applied.Reset(); bOurs = false;
		}
	};
	struct FHidden { TWeakObjectPtr<UStaticMeshComponent> C; bool bOurs = false; ECollisionEnabled::Type WasCollision = ECollisionEnabled::NoCollision; };
	struct FNative : FPartLease
	{
		int32 WasLod = 0;
		void Return()
		{
			auto* Part = C.Get();
			if (SamePart(Part) && Part->ForcedLodModel == 1 && WasLod != 1) Part->SetForcedLodModel(WasLod);
			bOurs = false;
		}
	};
	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		TArray<FGround> Grounds;
		TArray<FHidden> Scatter;
		TArray<FNative> Native;
		bool bFound = false;
		double Wait = 0;
		int32 LastOn = -1;
		// when SARO's own instance is not there (the relief holds the yard and it was collected): one of our own, toned the same way
		TStrongObjectPtr<UMaterialInstanceDynamic> Own;
		FLinearColor OwnNight = FLinearColor::White;
		float OwnStoryGravel = .45f, OwnStoryCrust = .35f;
		float OwnDay = -1.f, OwnWet = 0.f;
		bool bOwnLastReal = false;
	};
	FState S;

	UStaticMeshComponent* MeshOf(const AS47Web* W, int32 I)
	{
		const FS47WebNode* N = W->Node(I);
		return N ? Cast<UStaticMeshComponent>(N->Comp.Get()) : nullptr;
	}

	int32 ChildNamed(const AS47Web* W, int32 Parent, const TCHAR* Name)
	{
		const FS47WebNode* P = W->Node(Parent);
		if (!P) return -1;
		for (int32 Ch : P->Children) if (const FS47WebNode* N = W->Node(Ch); N && N->Name == Name) return Ch;
		return -1;
	}

	// Found again while the station is not whole yet (an area not built): what is already in hand keeps what was done to it.
	template<class T> void Keep(TArray<T>& List, UStaticMeshComponent* C)
	{
		for (const T& Had : List) if (Had.C.Get() == C) return;
		T New; New.C = C; List.Add(New);
	}
	void Find(AS47Web* W)
	{
		S.Web = W;
		const int32 Root = W->Handle(TEXT("world.site.group"));
		if (Root < 0) return;
		const int32 Ground = ChildNamed(W, Root, TEXT("stationGround"));
		const int32 Corridor = ChildNamed(W, ChildNamed(W, Root, TEXT("stationCorridor")), TEXT("stationCorridorGround"));
		if (W->HasBakedOutposts())
		{
			if (ULevel* MainLvl = W->BakedOutpostsMainLevel())
			{
				for (int32 I : { Ground, Corridor })
				{
					UStaticMeshComponent* WebG = MeshOf(W, I);
					if (!WebG) continue;
					const FVector TargetLoc = WebG->GetComponentLocation();
					for (AActor* A : MainLvl->Actors)
					{
						if (!IsValid(A) || !A->ActorHasTag(TEXT("S47Scope.Station01"))) continue;
						auto* SMC = A->FindComponentByClass<UStaticMeshComponent>();
						if (!SMC || !SMC->GetStaticMesh()) continue;
						if (FVector::DistSquared(SMC->GetComponentLocation(), TargetLoc) < 2500.0 && SMC->GetNumMaterials() >= 1)
						{
							if (UMaterialInterface* M0 = SMC->GetMaterial(0); M0 && (M0->GetName().Contains(TEXT("DesertGround")) || M0->GetName().Contains(TEXT("Web"))))
							{
								Keep(S.Grounds, SMC);
								break;
							}
						}
					}
				}
				for (AActor* A : MainLvl->Actors)
				{
					if (!IsValid(A) || !A->ActorHasTag(TEXT("S47Scope.Station01"))) continue;
					auto* SMC = A->FindComponentByClass<UStaticMeshComponent>();
					if (!SMC || !SMC->GetStaticMesh()) continue;
					const FString MN = SMC->GetStaticMesh()->GetName();
					if (MN.StartsWith(TEXT("SM_FieldStation_")) || MN.StartsWith(TEXT("SM_FieldKit_")))
					{
						Keep(S.Native, SMC);
					}
				}
			}
		}
		else
		{
			for (int32 I : { Ground, Corridor }) if (UStaticMeshComponent* C = MeshOf(W, I)) Keep(S.Grounds, C);
		}
		for (const TCHAR* Name : ScatterNames) if (UStaticMeshComponent* C = MeshOf(W, ChildNamed(W, Root, Name))) Keep(S.Scatter, C);
		// the native kit's parts are adopted under their own names (S47FieldModels AdoptNode): only those under the station's group
		// (the archive's SM_ArchiveProps_* stand at SARO under annex.*, and are never touched)
		for (int32 I = 0; const FS47WebNode* N = W->Node(I); ++I)
		{
			if (!N->Name.StartsWith(TEXT("SM_FieldStation_")) && !N->Name.StartsWith(TEXT("SM_FieldKit_"))) continue;
			bool bStation = false;
			for (int32 P = N->Parent; P >= 0 && !bStation; P = W->Node(P) ? W->Node(P)->Parent : -1) bStation = P == Root;
			if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(N->Comp.Get()); C && bStation && !W->IsDetachedBakedOutpostsNode(I)) Keep(S.Native, C);
		}
		S.bFound = S.Grounds.Num() == 2 && S.Scatter.Num() == UE_ARRAY_COUNT(ScatterNames) && S.Native.Num() > 0;
		UE_LOG(LogS47Station01Fix, Display, TEXT("S47: Station01Fix found %d of 2 ground meshes, %d of %d web scatter draws, %d native parts"),
			S.Grounds.Num(), S.Scatter.Num(), int32(UE_ARRAY_COUNT(ScatterNames)), S.Native.Num());
	}

	// S47MesaRock DayAt's: 0 at night, 1 in full day, with an hour and a quarter of dawn and dusk.
	float DayAt(const US47Main* M)
	{
		const double Hour = M && M->Freeform ? FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600. : 12.;
		return float(FMath::Clamp(FMath::Min((Hour - 4.72) / 1.25, (19.25 - Hour) / 1.25), 0., 1.));
	}

	UMaterialInterface* Desert(const US47Main* M)
	{
		if (UMaterialInstanceDynamic* Saro = S47MesaRock::DesertGround()) return Saro;
		if (!S.Own.IsValid())
		{
			UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Backdrop/M_S47_DesertGround.M_S47_DesertGround"));
			if (!Base) return nullptr;
			S.Own.Reset(UMaterialInstanceDynamic::Create(Base, GetTransientPackage()));
			S.Own->GetVectorParameterValue(TEXT("GroundTint"), S.OwnNight);
			S.Own->GetScalarParameterValue(TEXT("GravelAmount"), S.OwnStoryGravel);
			S.Own->GetScalarParameterValue(TEXT("CrustAmount"), S.OwnStoryCrust);
			S.Own->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
			S.OwnDay = -1.f;
		}
		// the same tone S47MesaRock ApplyGround gives SARO's yard in Freeform
		// (and the showers' wet, as S47MesaRock gives the shared one while the fix is on)
		const bool bReal = S47FreeformTerrain::UsesSharedLandscape(M);
		const float Day = DayAt(M);
		const float Wet = bReal ? float(FS47WeatherLive::GroundWet(S47Weather::Live())) : 0.f;
		if (bReal != S.bOwnLastReal || FMath::Abs(Day - S.OwnDay) > .002f || FMath::Abs(Wet - S.OwnWet) > .004f || (Wet == 0.f && S.OwnWet > 0.f))
		{
			S.bOwnLastReal = bReal; S.OwnDay = Day; S.OwnWet = Wet;
			const float D = 1.f - .42f * FMath::Pow(FMath::Clamp(Wet, 0.f, 1.f), 1.3f);
			const FLinearColor Tint = bReal ? FMath::Lerp(S.OwnNight, FLinearColor(.164f, .211f, .240f), Day) : S.OwnNight;
			S.Own->SetVectorParameterValue(TEXT("GroundTint"), Tint * FLinearColor(D, D, D, 1.f));
			S.Own->SetScalarParameterValue(TEXT("GravelAmount"), bReal ? .85f : S.OwnStoryGravel);
			S.Own->SetScalarParameterValue(TEXT("CrustAmount"), bReal ? .75f : S.OwnStoryCrust);
		}
		return S.Own.Get();
	}

	void Apply(const US47Main* M, bool bOn)
	{
		// the sand: wait for S47MesaRock's underfoot instance first, so it never makes its instance from ours
		UMaterialInterface* Want = bOn ? Desert(M) : nullptr;
		for (FGround& G : S.Grounds)
		{
			UStaticMeshComponent* C = G.C.Get();
			if (!C || C->GetNumMaterials() < 1) continue;
			UMaterialInterface* Now = C->GetMaterial(0);
			if (Want && !G.bOurs && (Cast<UMaterialInstanceDynamic>(Now) || (S.Web.IsValid() && S.Web->HasBakedOutposts())))
			{
				// Null means the slot inherited the mesh material.
				G.Before.Reset(C->OverrideMaterials.IsValidIndex(0) ? C->OverrideMaterials[0].Get() : nullptr);
				G.Claim(C); G.Applied = Want; C->SetMaterial(0, Want);
			}
			else if (Want && Now != Want && G.StillApplied(C))
			{
				// SARO's instance came or went. Leave a replacement by a different driver alone.
				G.Applied = Want; C->SetMaterial(0, Want);
			}
			else if (!bOn && G.bOurs) G.Return();
		}
		// the scatter only while Freeform's own plants and rocks stand round the station (S47Flora natural, Freeform only)
		const bool bHide = bOn && M && M->IsFreeform();
		for (FHidden& H : S.Scatter)
		{
			UStaticMeshComponent* C = H.C.Get();
			if (!C) continue;
			// purely visual: no walk collider, hide spot or evidence uses them (the walks are the export's rectangles), so their
			// line-of-sight collision goes with them; given back as it was, and not shown again if the web hid it meanwhile
			if (bHide && !H.bOurs && !C->bHiddenInGame)
			{
				H.WasCollision = C->GetCollisionEnabled(); H.bOurs = true;
				C->SetHiddenInGame(true); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			else if (!bHide && H.bOurs)
			{
				C->SetHiddenInGame(false); C->SetCollisionEnabled(H.WasCollision); H.bOurs = false;
			}
		}
		for (FNative& N : S.Native)
		{
			UStaticMeshComponent* C = N.C.Get();
			if (!C) continue;
			if (bOn && !N.bOurs) { N.WasLod = C->ForcedLodModel; N.Claim(C); if (C->ForcedLodModel != 1) C->SetForcedLodModel(1); }
			else if (!bOn && N.bOurs) N.Return();
		}
	}
}

namespace S47Station01Fix
{
	void ReturnBaked(AS47Web* Web, const FS47WorldLayer* Layer)
	{
		if (!S.Web.HasSameIndexAndSerialNumber(TWeakObjectPtr<AS47Web>(Web))) return;
		// Scatter is owned by Web. Only the two ground slots and native LODs can outlive it.
		if (Layer)
		{
			for (FGround& G : S.Grounds) if (Layer->Borrows(G.Actor.Get())) G.Return();
			for (FNative& N : S.Native) if (Layer->Borrows(N.Actor.Get())) N.Return();
		}
		S = FState{};
	}
}

void S47Station01Fix::Step(AS47Web* Web, double Dt)
{
	if (!Web) return;
	const int32 On = CvStation01Fix.GetValueOnGameThread() != 0 ? 1 : 0;
	// nothing to do while it has never been on
	if (On == 0 && S.LastOn <= 0) return;
	if ((S.Wait -= Dt) > 0 && On == S.LastOn) return;
	// a new world: nothing of ours is in it; the same one not yet whole (an area not loaded): look again while nothing is changed
	if (S.Web.Get() != Web) { S.Grounds.Reset(); S.Scatter.Reset(); S.Native.Reset(); S.LastOn = -1; Find(Web); }
	else if (!S.bFound) Find(Web);
	Apply(US47Main::Get(Web), On != 0);
	const bool bPendingGround = On != 0 && S.Grounds.ContainsByPredicate([](const FGround& G) { return G.C.IsValid() && !G.bOurs; });
	S.Wait = bPendingGround ? 0. : .5;
	if (On != S.LastOn) UE_LOG(LogS47Station01Fix, Display, TEXT("S47: %s"), *Describe());
	S.LastOn = On;
}

bool S47Station01Fix::On() { return CvStation01Fix.GetValueOnGameThread() != 0; }

FString S47Station01Fix::Describe()
{
	int32 Sand = 0, Hidden = 0, Lod0 = 0;
	for (const FGround& G : S.Grounds) Sand += G.bOurs ? 1 : 0;
	for (const FHidden& H : S.Scatter) Hidden += H.bOurs ? 1 : 0;
	for (const FNative& N : S.Native) Lod0 += N.bOurs && N.C.IsValid() ? 1 : 0;
	return FString::Printf(TEXT("s47.look.Station01Fix %d: desert ground on %d of %d station sand meshes (%s), %d of %d web scatter draws hidden, %d of %d native parts held at LOD0"),
		CvStation01Fix.GetValueOnGameThread(), Sand, S.Grounds.Num(), S47MesaRock::DesertGround() ? TEXT("SARO's instance") : S.Own.IsValid() ? TEXT("own instance") : TEXT("none"),
		Hidden, S.Scatter.Num(), Lod0, S.Native.Num());
}
