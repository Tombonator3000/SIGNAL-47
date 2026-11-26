// SURVEY-01: STATION 01's web-era ground, scatter and early LODs, behind s47.look.Station01Fix (S47Station01Fix.h).
#include "S47Station01Fix.h"

#include "S47Freeform.h"
#include "S47Main.h"
#include "S47MesaRock.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Station01Fix, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CvStation01Fix(TEXT("s47.look.Station01Fix"), 0,
		TEXT("SURVEY-01: 1 = STATION 01's sand drawn with SARO's desert ground, the web's low-poly scatter hidden under Freeform's plants, ")
		TEXT("the native hut and instruments held at LOD0. 0 = as before (default)."));

	// The exported nodes, found by name under the station's group (manifest 1103, 1120 under stationCorridor, 1105-1109).
	const TCHAR* const ScatterNames[] = { TEXT("scatter-block"), TEXT("scatter-slab"), TEXT("scatter-creo"), TEXT("scatter-yucca"), TEXT("scatter-grass") };

	struct FGround { TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInterface> Was; bool bOurs = false; };
	struct FHidden { TWeakObjectPtr<UStaticMeshComponent> C; bool bOurs = false; };
	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		TArray<FGround> Grounds;
		TArray<FHidden> Scatter;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Native;
		bool bFound = false;
		double Wait = 0;
		int32 LastOn = -1;
		// when SARO's own instance is not there (the relief holds the yard and it was collected): one of our own, toned the same way
		TStrongObjectPtr<UMaterialInstanceDynamic> Own;
		FLinearColor OwnNight = FLinearColor::White;
		float OwnDay = -1.f;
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

	void Find(AS47Web* W)
	{
		S.Grounds.Reset(); S.Scatter.Reset(); S.Native.Reset();
		S.Web = W;
		const int32 Root = W->Handle(TEXT("world.site.group"));
		if (Root < 0) return;
		const int32 Ground = ChildNamed(W, Root, TEXT("stationGround"));
		const int32 Corridor = ChildNamed(W, ChildNamed(W, Root, TEXT("stationCorridor")), TEXT("stationCorridorGround"));
		for (int32 I : { Ground, Corridor }) if (UStaticMeshComponent* C = MeshOf(W, I)) S.Grounds.Add({ C });
		for (const TCHAR* Name : ScatterNames) if (UStaticMeshComponent* C = MeshOf(W, ChildNamed(W, Root, Name))) S.Scatter.Add({ C });
		// the native kit's parts are adopted under their own names (S47FieldModels AdoptNode); the archive's stay at SARO
		for (int32 I = 0; const FS47WebNode* N = W->Node(I); ++I)
		{
			if (!N->Name.StartsWith(TEXT("SM_FieldStation_")) && !N->Name.StartsWith(TEXT("SM_FieldKit_"))) continue;
			if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(N->Comp.Get())) S.Native.Add(C);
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
			S.Own->SetForceMipLevelsToBeResident(true, true, -1.f, 0, true);
			S.OwnDay = -1.f;
		}
		// the same tone S47MesaRock ApplyGround gives SARO's yard in Freeform
		const float Day = DayAt(M);
		if (FMath::Abs(Day - S.OwnDay) > .002f)
		{
			S.OwnDay = Day;
			S.Own->SetVectorParameterValue(TEXT("GroundTint"), FMath::Lerp(S.OwnNight, FLinearColor(.164f, .211f, .240f), Day));
			S.Own->SetScalarParameterValue(TEXT("GravelAmount"), .85f);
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
			if (Want && !G.bOurs && Cast<UMaterialInstanceDynamic>(Now))
			{
				G.Was = Now; G.bOurs = true; C->SetMaterial(0, Want);
			}
			else if (Want && G.bOurs && Now != Want) C->SetMaterial(0, Want);   // SARO's instance came (or went) since
			else if (!bOn && G.bOurs)
			{
				if (UMaterialInterface* Was = G.Was.Get()) C->SetMaterial(0, Was);
				G.bOurs = false;
			}
		}
		// the scatter only while Freeform's own plants and rocks stand round the station (S47Flora natural, Freeform only)
		const bool bHide = bOn && M && M->IsFreeform();
		for (FHidden& H : S.Scatter)
		{
			UStaticMeshComponent* C = H.C.Get();
			if (!C) continue;
			if (bHide && !H.bOurs && !C->bHiddenInGame) { C->SetHiddenInGame(true); H.bOurs = true; }
			else if (!bHide && H.bOurs) { C->SetHiddenInGame(false); H.bOurs = false; }
		}
		for (const TWeakObjectPtr<UStaticMeshComponent>& N : S.Native)
		{
			if (UStaticMeshComponent* C = N.Get(); C && C->ForcedLodModel != (bOn ? 1 : 0)) C->SetForcedLodModel(bOn ? 1 : 0);
		}
	}
}

void S47Station01Fix::Step(AS47Web* Web, double Dt)
{
	if (!Web) return;
	const int32 On = CvStation01Fix.GetValueOnGameThread() != 0 ? 1 : 0;
	// nothing to do while it has never been on
	if (On == 0 && S.LastOn <= 0) return;
	if ((S.Wait -= Dt) > 0 && On == S.LastOn) return;
	S.Wait = .5;
	// a new world: nothing of ours is in it; the same one not yet whole (an area not loaded): look again while nothing is changed
	if (S.Web.Get() != Web) { S.LastOn = -1; Find(Web); }
	else if (!S.bFound && S.LastOn != 1) Find(Web);
	Apply(US47Main::Get(Web), On != 0);
	if (On != S.LastOn) UE_LOG(LogS47Station01Fix, Display, TEXT("S47: %s"), *Describe());
	S.LastOn = On;
}

FString S47Station01Fix::Describe()
{
	int32 Sand = 0, Hidden = 0, Lod0 = 0;
	for (const FGround& G : S.Grounds) Sand += G.bOurs ? 1 : 0;
	for (const FHidden& H : S.Scatter) Hidden += H.bOurs ? 1 : 0;
	for (const TWeakObjectPtr<UStaticMeshComponent>& N : S.Native) Lod0 += N.IsValid() && N->ForcedLodModel == 1 ? 1 : 0;
	return FString::Printf(TEXT("s47.look.Station01Fix %d: desert ground on %d of %d station sand meshes (%s), %d of %d web scatter draws hidden, %d of %d native parts held at LOD0"),
		CvStation01Fix.GetValueOnGameThread(), Sand, S.Grounds.Num(), S47MesaRock::DesertGround() ? TEXT("SARO's instance") : S.Own.IsValid() ? TEXT("own instance") : TEXT("none"),
		Hidden, S.Scatter.Num(), Lod0, S.Native.Num());
}
