// SARO-HERO-20261126: the station's yard as a 1986 photograph at dusk and at night (S47SaroHero.h).
#include "S47SaroHero.h"

#include "Components/MeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "S47SaroSurfaces.h"
#include "S47Three.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroHero, Log, All);

// A named namespace (unity builds).
namespace S47SaroHeroLocal
{
	TAutoConsoleVariable<float> CvOn(TEXT("s47.look.SaroHero"), 1.f,
		TEXT("SARO-HERO-20261126: SARO's yard as a 1986 photograph at dusk and at night, 0..1 (1: on, the default; 0: the station exactly as before): ")
		TEXT("each lamp its own kind, the air drawn round the yard lamps, the paved ground wet after a shower. The sky and the exposure are not touched."));
	TAutoConsoleVariable<FString> CvDev(TEXT("s47.look.SaroHero.Dev"), TEXT(""),
		TEXT("SARO-HERO: try values without a rebuild, e.g. \"WallGain=4,Pocket=.6,WetRough=.2\" (the names of FS47SaroHero::FTable)."));
	TAutoConsoleVariable<float> CvWet(TEXT("s47.look.SaroHero.Wet"), -1.f,
		TEXT("SARO-HERO: the ground's wet for pictures, 0..1 (-1, the default: the weather's own; needs the live weather, as in Freeform)."));

	// what Step found this frame
	float NightK = 0.f, NearK = 0.f, WetK = 0.f;
	bool bSaid = false, bDumped = false;
	double DumpAt = -1;
	float HeldStart = -1.f;
	// a lamp's own reach and cone as built, to give back
	struct FBuilt { float Reach = 0, Outer = 0, Inner = 0, K = -1; };
	TMap<TWeakObjectPtr<USpotLightComponent>, FBuilt> Built;

	double Smooth(double A, double B, double X) { X = FMath::Clamp((X - A) / (B - A), 0.0, 1.0); return X * X * (3 - 2 * X); }
	// the lamp's kind from its component's name (S47Exterior_<Name>, AS47Web::BuildExteriorLighting)
	enum class EKind : uint8 { None, Yard, Wall, Door, Highway };
	EKind KindOf(const USpotLightComponent* L)
	{
		FString N = L->GetName();
		if (!N.RemoveFromStart(TEXT("S47Exterior_"))) return EKind::None;
		if (N.StartsWith(TEXT("Yard0"))) return EKind::Yard;
		if (N.StartsWith(TEXT("WestSouth")) || N.StartsWith(TEXT("WestNorth")) || N.StartsWith(TEXT("WingWest")) || N.StartsWith(TEXT("WingEast")) || N.StartsWith(TEXT("AnnexSouth")) || N.StartsWith(TEXT("LabDoor"))) return EKind::Wall;
		// (one cool accent, the entrance canopy's tube; every other lamp of the station is warm)
		if (N.StartsWith(TEXT("FireExit"))) return EKind::Door;
		if (N.StartsWith(TEXT("Highway0"))) return EKind::Highway;
		return EKind::None;
	}
	void Dump(UWorld* World)
	{
		const FVector Centre = S47Three::ToUE(FVector(5, 0, 4));
		int32 N = 0;
		for (TObjectIterator<UMeshComponent> It; It; ++It)
		{
			UMeshComponent* C = *It;
			if (C->GetWorld() != World || C->IsTemplate() || !C->IsVisible() || !C->IsRegistered()) continue;
			const FBoxSphereBounds B = C->Bounds;
			if (FVector::Dist2D(B.Origin, Centre) > 6000.f || B.SphereRadius > 30000.f) continue;
			FString Mats;
			for (int32 K = 0; K < FMath::Min(C->GetNumMaterials(), 6); ++K)
			{
				UMaterialInterface* M = C->GetMaterial(K);
				if (!M) continue;
				float R = -1, V = -1, S = -1; FLinearColor Col(-1, -1, -1);
				M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Roughness")), R);
				M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("MacroRoughnessVariation")), V);
				M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("MacroWorldSize")), S);
				M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), Col);
				const UMaterialInterface* Base = M;
				while (const UMaterialInstance* I = Cast<UMaterialInstance>(Base)) { if (!I->Parent || !Cast<UMaterialInstanceDynamic>(I)) break; Base = I->Parent; }
				Mats += FString::Printf(TEXT(" [%d %s <%s> of %s r=%.2f mv=%.2f ms=%.0f col=%.2f,%.2f,%.2f]"), K, *M->GetName(), *Base->GetName(), M->GetMaterial() ? *M->GetMaterial()->GetName() : TEXT("?"), R, V, S, Col.R, Col.G, Col.B);
			}
			const FVector O = S47Three::ToThree(B.Origin), E = S47Three::ToThree(B.BoxExtent);
			UE_LOG(LogS47SaroHero, Display, TEXT("S47: hero dump %s at %.1f,%.1f,%.1f half %.1f,%.1f,%.1f%s"), *C->GetName(), O.X, O.Y, O.Z, E.X, E.Y, E.Z, *Mats);
			++N;
		}
		UE_LOG(LogS47SaroHero, Display, TEXT("S47: hero dump done, %d mesh components within 60 m of SARO's yard"), N);
	}

	// ---- the wet ground ----
	struct FWetMat { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; bool bAsphalt = false, bWetCopy = false; float Rough = .95f; FLinearColor Colour = FLinearColor::White; };
	struct FWet
	{
		TWeakObjectPtr<AS47Web> Web;
		TArray<FWetMat> Mats;
		TWeakObjectPtr<UStaticMeshComponent> Puddles[3];
		TWeakObjectPtr<UMaterialInstanceDynamic> Water;
		float Applied = -1, AppliedKey = -1;
		bool bBuilt = false;
	} Wet;
	// The standing water: seeded blobs wholly on the asphalt (S47SaroSurfaces::OnAsphalt), in three sets by how long they last.
	TArray<FVector2D> PuddleTriangles(int32 Set)
	{
		FRandomStream R(4711 + Set * 97);
		const int32 Want = Set == 0 ? 16 : Set == 1 ? 16 : 14;
		const float RMin = Set == 0 ? .55f : Set == 1 ? .4f : .3f, RMax = Set == 0 ? 1.7f : Set == 1 ? 1.2f : .85f;
		TArray<FVector2D> Out;
		int32 Have = 0;
		for (int32 Try = 0; Try < 4000 && Have < Want; ++Try)
		{
			const FVector2D C(R.FRandRange(-20.f, 40.f), R.FRandRange(6.6f, 27.f));
			const float Rad = R.FRandRange(RMin, RMax), Long = R.FRandRange(1.f, 1.9f), Turn = R.FRandRange(0.f, UE_PI);
			const float P1 = R.FRandRange(0.f, 6.28f), P2 = R.FRandRange(0.f, 6.28f), P3 = R.FRandRange(0.f, 6.28f);
			constexpr int32 N = 22;
			FVector2D Rim[N];
			bool bOn = S47SaroSurfaces::OnAsphalt(C.X, C.Y);
			for (int32 I = 0; I < N && bOn; ++I)
			{
				const float A = I * 2 * UE_PI / N;
				const float Rr = Rad * (1 + .26f * FMath::Sin(A * 2 + P1) + .17f * FMath::Sin(A * 3 + P2) + .09f * FMath::Sin(A * 5 + P3));
				const FVector2D L(FMath::Cos(A) * Rr * Long, FMath::Sin(A) * Rr);
				Rim[I] = C + FVector2D(L.X * FMath::Cos(Turn) - L.Y * FMath::Sin(Turn), L.X * FMath::Sin(Turn) + L.Y * FMath::Cos(Turn));
				// (a hand's width inside the asphalt's edge)
				const FVector2D Out2 = C + (Rim[I] - C) * 1.12f;
				bOn = S47SaroSurfaces::OnAsphalt(Out2.X, Out2.Y);
			}
			if (!bOn) continue;
			for (int32 I = 0; I < N; ++I) { Out.Add(C); Out.Add(Rim[I]); Out.Add(Rim[(I + 1) % N]); }
			++Have;
		}
		return Out;
	}
	void BuildWet(AS47Web* W)
	{
		Wet = FWet(); Wet.Web = W; Wet.bBuilt = true;
		UWorld* World = W->GetWorld();
		const TCHAR* WetPath = TEXT("/Game/Licensed/Fab20261116/Asphalt/M_SaroHero_AsphaltWet.M_SaroHero_AsphaltWet");
		UMaterialInterface* WetCopy = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(WetPath))) ? LoadObject<UMaterialInterface>(nullptr, WetPath, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		bool bAnyCopy = false;
		// the paving's own materials (S47SaroArrival, S47SaroFixes): the asphalt scan takes a Tint, the worn concrete a Color and a Roughness
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* C = *It;
			if (C->GetWorld() != World || C->GetOwner() != W || C->IsTemplate() || !C->IsRegistered()) continue;
			if (FVector::Dist2D(C->Bounds.Origin, S47Three::ToUE(FVector(10, 0, 14))) > 2500.f) continue;
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				UMaterialInterface* M = C->GetMaterial(K);
				const UMaterial* Base = M ? M->GetMaterial() : nullptr;
				if (!Base) continue;
				const bool bAsphalt = Base->GetName() == TEXT("M_Fab1116_Asphalt"), bWalk = Base->GetName() == TEXT("M_CS_WornConcrete");
				if (!bAsphalt && !bWalk) continue;
				FWetMat Mat; Mat.bAsphalt = bAsphalt;
				M->GetVectorParameterValue(FHashedMaterialParameterInfo(bAsphalt ? TEXT("Tint") : TEXT("Color")), Mat.Colour);
				if (bWalk) M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Roughness")), Mat.Rough);
				UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(M);
				if (bAsphalt && WetCopy)
				{
					// the scan's wet copy (Tools/sarohero/make_wet_asphalt.py): at Wet 0 it draws as the original does
					D = UMaterialInstanceDynamic::Create(WetCopy, C);
					D->SetVectorParameterValue(TEXT("Tint"), Mat.Colour);
					float Strength = .8f;
					if (M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("NormalStrength")), Strength)) D->SetScalarParameterValue(TEXT("NormalStrength"), Strength);
					C->SetMaterial(K, D);
					Mat.bWetCopy = true; bAnyCopy = true;
				}
				else if (!D) { D = UMaterialInstanceDynamic::Create(M, C); C->SetMaterial(K, D); }
				Mat.Mid = D;
				Wet.Mats.Add(Mat);
			}
		}
		UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		// (standing water as meshes only where the asphalt has no wet copy to draw it in)
		if (Lit && W->GetRootComponent() && !bAnyCopy)
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, W);
			D->SetScalarParameterValue(TEXT("NativeLighting"), 1); D->SetScalarParameterValue(TEXT("EmissivePower"), 0);
			D->SetScalarParameterValue(TEXT("Metallic"), 0); D->SetScalarParameterValue(TEXT("Specular"), .5f);
			Wet.Water = D;
			for (int32 Set = 0; Set < 3; ++Set)
			{
				UStaticMesh* Mesh = S47SaroSurfaces::Flat(W, D, PuddleTriangles(Set), S47SaroSurfaces::Height + .006);
				if (!Mesh) continue;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, FName(*FString::Printf(TEXT("S47SaroHeroPuddles_%d"), Set)));
				C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetMaterial(0, D);
				C->SetupAttachment(W->GetRootComponent());
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
				C->SetCastShadow(false); C->bAffectDynamicIndirectLighting = false; C->bAffectDistanceFieldLighting = false;
				C->SetVisibility(false); C->RegisterComponent();
				C->SetWorldTransform(FTransform::Identity);
				Wet.Puddles[Set] = C;
			}
		}
		UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero wet ground built: %d paving materials, wet asphalt copy %d, puddle sets %d %d %d"), Wet.Mats.Num(), bAnyCopy ? 1 : 0, Wet.Puddles[0].IsValid() ? 1 : 0, Wet.Puddles[1].IsValid() ? 1 : 0, Wet.Puddles[2].IsValid() ? 1 : 0);
	}
	void StepWetGround(AS47Web* W, float K, const FS47SaroHero::FTable& T)
	{
		if (Wet.Web.Get() != W) { Wet = FWet(); Wet.Web = W; }
		if (!Wet.bBuilt) { if (!(K > .01f)) return; BuildWet(W); }
		const float Key = T.WetDark + T.WalkRough * 3 + T.PuddleRough * 7 + T.PuddleTone * 11 + T.Puddles * 13 + T.WetRough * 17 + T.PuddleMix * 19 + T.PuddleSize * .01f;
		if (FMath::Abs(K - Wet.Applied) < .004f && Key == Wet.AppliedKey && !(K == 0 && Wet.Applied > 0)) return;
		Wet.Applied = K; Wet.AppliedKey = Key;
		const float Dark = FMath::Lerp(1.f, FMath::Clamp(T.WetDark, .2f, 1.f), K);
		for (const FWetMat& M : Wet.Mats) if (UMaterialInstanceDynamic* D = M.Mid.Get())
		{
			if (M.bWetCopy)
			{
				D->SetScalarParameterValue(TEXT("Wet"), K);
				D->SetScalarParameterValue(TEXT("WetDark"), FMath::Clamp(T.WetDark, .2f, 1.f));
				D->SetScalarParameterValue(TEXT("WetRough"), FMath::Clamp(T.WetRough, .05f, 1.f));
				D->SetScalarParameterValue(TEXT("PuddleRough"), FMath::Clamp(T.PuddleRough, .01f, 1.f));
				D->SetScalarParameterValue(TEXT("PuddleTone"), FMath::Clamp(T.PuddleMix, 0.f, 1.f));
				D->SetScalarParameterValue(TEXT("PuddleSize"), FMath::Max(20.f, T.PuddleSize));
				D->SetScalarParameterValue(TEXT("PuddleAmount"), FMath::Clamp(T.Puddles * .5f, 0.f, 1.f));
				continue;
			}
			const FLinearColor C(M.Colour.R * Dark, M.Colour.G * Dark, M.Colour.B * Dark, M.Colour.A);
			D->SetVectorParameterValue(M.bAsphalt ? TEXT("Tint") : TEXT("Color"), C);
			if (!M.bAsphalt) D->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(M.Rough, FMath::Min(M.Rough, T.WalkRough), K));
		}
		if (UMaterialInstanceDynamic* D = Wet.Water.Get())
		{
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(T.PuddleTone, T.PuddleTone * .95f, T.PuddleTone * .9f));
			D->SetScalarParameterValue(TEXT("Roughness"), FMath::Clamp(T.PuddleRough, .01f, 1.f));
		}
		// the smallest water dries first: all three sets while the ground is soaked, the largest alone to the last
		const float From[3] = { .12f, .45f, .78f };
		for (int32 Set = 0; Set < 3; ++Set) if (UStaticMeshComponent* C = Wet.Puddles[Set].Get())
		{
			const bool bShow = T.Puddles > 0 && K > From[Set];
			if (C->IsVisible() != bShow) C->SetVisibility(bShow);
		}
	}

	// ---- the walls: the painted block skin (SM_Lived_SaroExterior and what copies it, 1.6 m a tile) in the art bible's one family ----
	struct FWallSlot { TWeakObjectPtr<UMeshComponent> Comp; int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; TWeakObjectPtr<UMaterialInstanceDynamic> Now; };
	struct FWalls { TWeakObjectPtr<AS47Web> Web; TArray<FWallSlot> Slots; int32 Kind = 0; double FoundAt = -100; } Walls;
	void StepWalls(AS47Web* W, int32 Kind, const FS47SaroHero::FTable& T)
	{
		UWorld* World = W->GetWorld();
		if (Walls.Web.Get() != W) { Walls = FWalls(); Walls.Web = W; }
		if (Kind == Walls.Kind && (Kind == 0 || World->GetTimeSeconds() - Walls.FoundAt < 5)) return;
		// back to what they wore, then on again in the kind asked for (a slot found later, as a part is built, joins at the next look)
		if (Kind != Walls.Kind)
		{
			for (const FWallSlot& S : Walls.Slots) if (UMeshComponent* C = S.Comp.Get()) if (UMaterialInterface* M = S.Was.Get()) if (C->GetMaterial(S.Slot) == S.Now.Get()) C->SetMaterial(S.Slot, M);
			Walls.Slots.Reset(); Walls.Kind = Kind;
			UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero walls kind %d"), Kind);
			if (Kind == 0) return;
		}
		Walls.FoundAt = World->GetTimeSeconds();
		const TCHAR* Path = Kind == 2 ? TEXT("/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_CinderBlocks.MI_Fab1126_CinderBlocks") : TEXT("/Game/Licensed/Fab20261126/Materials/MI_Fab1126_Stucco_Sun.MI_Fab1126_Stucco_Sun");
		UMaterialInterface* New = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))) ? LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!New) return;
		int32 Added = 0;
		for (TObjectIterator<UMeshComponent> It; It; ++It)
		{
			UMeshComponent* C = *It;
			if (C->GetWorld() != World || C->IsTemplate() || !C->IsRegistered()) continue;
			if (FVector::Dist2D(C->Bounds.Origin, S47Three::ToUE(FVector(10, 0, 4))) > 6000.f) continue;
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				UMaterialInterface* M = C->GetMaterial(K);
				const UMaterial* Base = M ? M->GetMaterial() : nullptr;
				if (!Base || (Base->GetName() != TEXT("M_Lived_BlockSaro") && Base->GetName() != TEXT("M_Lived_BlockWing"))) continue;
				UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(New, C);
				// the skin's UVs are 1.6 m a tile; the family's are metres
				if (Kind == 2) D->SetScalarParameterValue(TEXT("UVScale"), .5f * 1.6f * T.WallTile);
				else { D->SetScalarParameterValue(TEXT("UVScale"), .25f * 1.6f * T.WallTile); D->SetScalarParameterValue(TEXT("DetailScale"), 2.9f * 1.6f * T.WallTile); }
				C->SetMaterial(K, D);
				FWallSlot S; S.Comp = C; S.Slot = K; S.Was = M; S.Now = D; Walls.Slots.Add(S); ++Added;
			}
		}
		if (Added) UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero walls: %d block slots now %s (%d in all)"), Added, *New->GetName(), Walls.Slots.Num());
	}
}
namespace SSH = S47SaroHeroLocal;

FS47SaroHero::FTable FS47SaroHero::Table()
{
	FTable T;
	const FString Dev = SSH::CvDev.GetValueOnGameThread();
	if (Dev.IsEmpty()) return T;
	TArray<FString> Parts;
	Dev.ParseIntoArray(Parts, TEXT(","));
	for (const FString& Part : Parts)
	{
		FString Key, Value;
		if (!Part.Split(TEXT("="), &Key, &Value)) continue;
		Key.TrimStartAndEndInline();
		const float V = FCString::Atof(*Value);
		if (!FMath::IsFinite(V)) continue;
#define S47_HERO_KEY(Name) if (Key == TEXT(#Name)) { T.Name = V; continue; }
		S47_HERO_KEY(YardGain) S47_HERO_KEY(YardReach) S47_HERO_KEY(YardCone) S47_HERO_KEY(WallGain) S47_HERO_KEY(WallReach)
		S47_HERO_KEY(DoorGain) S47_HERO_KEY(DoorReach) S47_HERO_KEY(HighwayGain) S47_HERO_KEY(Bounce) S47_HERO_KEY(Pocket) S47_HERO_KEY(StartCm)
		S47_HERO_KEY(WetDark) S47_HERO_KEY(WalkRough) S47_HERO_KEY(PuddleRough) S47_HERO_KEY(PuddleTone) S47_HERO_KEY(Puddles) S47_HERO_KEY(WetRough) S47_HERO_KEY(PuddleMix) S47_HERO_KEY(PuddleSize) S47_HERO_KEY(Walls) S47_HERO_KEY(WallTile)
#undef S47_HERO_KEY
	}
	return T;
}

float FS47SaroHero::Amount()
{
	const float V = SSH::CvOn.GetValueOnGameThread();
	return FMath::IsFinite(V) ? FMath::Clamp(V, 0.f, 1.f) : 0.f;
}

float FS47SaroHero::ForcedWet()
{
	const float V = SSH::CvWet.GetValueOnGameThread();
	return FMath::IsFinite(V) ? FMath::Clamp(V, 0.f, 1.f) : 0.f;
}

void FS47SaroHero::Step(AS47Web* W, double Daylight, const FVector& EyeUE)
{
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	const float On = Amount();
	// the same night as the fog pockets (in as the dusk deepens, whole by full dark)
	SSH::NightK = 1.f - float(SSH::Smooth(.05, .45, FMath::Clamp(Daylight, 0.0, 1.0)));
	const FVector Eye = S47Three::ToThree(EyeUE);
	SSH::NearK = 1.f - float(SSH::Smooth(180, 260, FVector::Dist2D(Eye, FVector(5, 0, 0))));
	const S47Weather::FLive& L = S47Weather::Live();
	SSH::WetK = FMath::Max(L.bOn ? float(FMath::Clamp(L.Wet, 0.0, 1.0)) : 0.f, ForcedWet());
	// the yard's air from close by while the pockets are drawn (the engine's 10 m would keep the pocket one stands in away)
	if (IConsoleVariable* Start = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance")))
	{
		const bool bHold = On > 0 && SSH::NightK > .01f && SSH::NearK > 0 && Table().Pocket > 0;
		if (bHold)
		{
			const float Want = FMath::Max(100.f, Table().StartCm);
			if (Start->GetFloat() > Want) { Start->Set(Want, ECVF_SetByGameOverride); SSH::HeldStart = Want; }
		}
		else if (SSH::HeldStart > 0)
		{
			if (FMath::IsNearlyEqual(Start->GetFloat(), SSH::HeldStart)) Start->Set(1000.f, ECVF_SetByGameOverride);
			SSH::HeldStart = -1;
		}
	}
	SSH::StepWalls(W, On > .5f && SSH::NearK > 0 ? FMath::Clamp(FMath::RoundToInt(Table().Walls), 0, 2) : 0, Table());
	SSH::StepWetGround(W, On * SSH::WetK * (SSH::NearK > 0 ? 1.f : 0.f), Table());
	if (!SSH::bSaid && On > 0 && SSH::NearK > 0)
	{
		SSH::bSaid = true;
		UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero look on (amount %.2f, night %.2f, wet %.2f, dev \"%s\")"), On, SSH::NightK, SSH::WetK, *SSH::CvDev.GetValueOnGameThread());
	}
	if (!SSH::bDumped && SSH::NearK > .99f && FParse::Param(FCommandLine::Get(), TEXT("S47SaroHeroDump")))
	{
		const double Now = World->GetTimeSeconds();
		if (SSH::DumpAt < 0 || Now < SSH::DumpAt - 20) SSH::DumpAt = Now + 6;
		else if (Now > SSH::DumpAt) { SSH::bDumped = true; SSH::Dump(World); }
	}
}

void FS47SaroHero::Exterior(USpotLightComponent* L, bool bSodium, float& Candela, FLinearColor& Colour)
{
	if (!L) return;
	const SSH::EKind Kind = SSH::KindOf(L);
	if (Kind == SSH::EKind::None) return;
	const float On = Amount();
	SSH::FBuilt* B = SSH::Built.Find(L);
	if (!B)
	{
		if (!(On > 0)) return;
		B = &SSH::Built.Add(L);
		B->Reach = L->AttenuationRadius; B->Outer = L->OuterConeAngle; B->Inner = L->InnerConeAngle;
	}
	const FTable T = Table();
	float Gain = 1, Reach = 1, Cone = 1;
	FLinearColor Tint = Colour;
	const float Peak = FMath::Max3(Colour.R, Colour.G, Colour.B);
	switch (Kind)
	{
	case SSH::EKind::Yard: Gain = T.YardGain; Reach = T.YardReach; Cone = T.YardCone; break;
	case SSH::EKind::Highway: Gain = T.HighwayGain; break;
	// a wall pack: a warm incandescent-white work light ("varmt arbeidslys", FARGEDESIGN #E1AF69), strong enough to draw its wall
	case SSH::EKind::Wall: Gain = T.WallGain; Reach = T.WallReach; Tint = FLinearColor(1.f, .62f, .27f) * Peak; break;
	// a door lamp: a fluorescent tube's green-white (the station's own tubes; not the cold white of the sky's search light)
	case SSH::EKind::Door: Gain = T.DoorGain; Reach = T.DoorReach; Tint = FLinearColor(.80f, 1.f, .62f) * Peak; break;
	default: break;
	}
	Candela *= FMath::Lerp(1.f, FMath::Max(0.f, Gain), On);
	Colour = FMath::Lerp(Colour, Tint, On);
	const float K = On * 1000.f + Reach + Cone * 10.f + T.Bounce * 100.f;
	if (B->K != K)
	{
		B->K = K;
		L->SetAttenuationRadius(B->Reach * FMath::Lerp(1.f, FMath::Clamp(Reach, .25f, 4.f), On));
		const float C = FMath::Lerp(1.f, FMath::Clamp(Cone, .5f, 1.3f), On);
		L->SetOuterConeAngle(FMath::Min(80.f, B->Outer * C)); L->SetInnerConeAngle(FMath::Min(70.f, B->Inner * C));
	}
}

float FS47SaroHero::PocketBase(const TCHAR* Spec)
{
	if (!Spec || FCString::Strcmp(Spec, TEXT("yard")) != 0) return 0.f;
	return Amount() * FMath::Clamp(Table().Pocket, 0.f, 2.f) * SSH::NearK;
}

float FS47SaroHero::Bounce(const USpotLightComponent* L)
{
	const float On = Amount();
	if (!L || !(On > 0) || SSH::KindOf(L) == SSH::EKind::None) return 1.f;
	return FMath::Lerp(1.f, FMath::Clamp(Table().Bounce, 0.f, 8.f), On);
}
