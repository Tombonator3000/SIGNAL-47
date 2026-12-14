// SARO-HERO-20261126: the station's yard as a 1986 photograph at dusk and at night (S47SaroHero.h).
#include "S47SaroHero.h"
#include "S47OptionalMeshPart.h"
#include "S47Atmos.h"
#include "S47SaroLight.h"

#include "Components/MeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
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
#include "S47Geo.h"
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
	// round 11: the dusk's share, and where the eye is (the glows under the lamps are turned to it)
	float DuskK = 0.f;
	FVector EyeAt = FVector::ZeroVector;
	bool bSaid = false, bDumped = false;
	double DumpAt = -1;
	float HeldStart = -1.f;
	// round 8: the dusk's soft shadows (degrees, 0 none), and the shadow rays' length held for them
	float DuskSoftNow = 0.f, HeldRay = -1.f, RayWas = 1.5f;
	// the wall packs' candela this frame and the last, and the most they ever had (the lit window follows them: S47SaroHeroDress.cpp)
	float WallCdNow = 0.f, WallCdLast = 0.f, WallCdPeak = 0.f;
	uint64 WallCdFrame = 0;
	float WallCdGain = -1.f; // the wall packs' gain the peak was taken at (another gain: the peak is taken again)
	// a lamp's own reach and cone as built, to give back
	struct FBuilt { float Reach = 0, Outer = 0, Inner = 0, Source = 0, Soft = 0, Length = 0, K = -1; FQuat Rot = FQuat::Identity; };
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

	// ---- the walls: the painted block skin (SM_Lived_SaroExterior and what copies it, 1.6 m a tile) in the art bible's one family ----
	struct FWallSlot { TWeakObjectPtr<UMeshComponent> Comp; int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; TWeakObjectPtr<UMaterialInstanceDynamic> Now; };
	// (Scans: the look's searches of the world's mesh components since it came on; bMissing: the family's material is not there)
	struct FWalls { TWeakObjectPtr<AS47Web> Web; TArray<FWallSlot> Slots; int32 Kind = 0; double FoundAt = -100; int32 Scans = 0; bool bMissing = false; float ReliefKey = -1, Normal = .7f, Macro = .06f; bool bReliefRead = false, bReliefSet = false; } Walls;
	// round 10: the block scan's joints deeper and its macro stain stronger (the family's own values times 1 + WallRelief)
	void StepWallRelief(const FS47SaroHero::FTable& T)
	{
		const float Relief = FMath::Clamp(T.WallRelief, 0.f, 3.f);
		const float Key = Relief * 100 + Walls.Slots.Num();
		if (Key == Walls.ReliefKey || Walls.Kind != 2) return;
		Walls.ReliefKey = Key;
		// (nothing written at 0 unless a relief was written before, and never when the family's own values could not be read)
		if (!Walls.bReliefRead || (Relief <= 0 && !Walls.bReliefSet)) return;
		Walls.bReliefSet = Relief > 0;
		for (const FWallSlot& S : Walls.Slots) if (UMaterialInstanceDynamic* D = S.Now.Get())
		{
			D->SetScalarParameterValue(TEXT("NormalStrength"), Walls.Normal * (1.f + Relief));
			D->SetScalarParameterValue(TEXT("MacroColor"), FMath::Min(.6f, Walls.Macro + .22f * Relief));
		}
	}
	bool bSaidNoWalls = false, bSaidNoWetCopy = false, bBowlMissing = false;
	void StepWalls(AS47Web* W, int32 Kind, const FS47SaroHero::FTable& T)
	{
		UWorld* World = W->GetWorld();
		if (Walls.Web.Get() != W) { Walls = FWalls(); Walls.Web = W; }
		// back to what they wore, then on again in the kind asked for
		if (Kind != Walls.Kind)
		{
			for (const FWallSlot& S : Walls.Slots) if (UMeshComponent* C = S.Comp.Get()) if (UMaterialInterface* M = S.Was.Get()) if (C->GetMaterial(S.Slot) == S.Now.Get()) C->SetMaterial(S.Slot, M);
			Walls.Slots.Reset(); Walls.Kind = Kind; Walls.FoundAt = -100; Walls.Scans = 0; Walls.bMissing = false;
			UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero walls kind %d"), Kind);
			if (Kind == 0) return;
		}
		if (Kind == 0 || Walls.bMissing) return;
		// the slots are found once as the look comes on (and once more 10 s on, for a part built late), not searched for every few
		// seconds; again only when the world rebuilt the station's parts (their components gone)
		const double Now = World->GetTimeSeconds();
		if (Walls.Slots.RemoveAll([](const FWallSlot& S) { return !S.Comp.IsValid(); }) > 0) Walls.Scans = 0;
		const bool bDue = Walls.Scans == 0 ? Now - Walls.FoundAt >= 5 : Walls.Scans == 1 && Now - Walls.FoundAt >= 10;
		if (!bDue) return;
		Walls.FoundAt = Now; ++Walls.Scans;
		const TCHAR* Path = Kind == 2 ? TEXT("/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_CinderBlocks.MI_Fab1126_CinderBlocks") : TEXT("/Game/Licensed/Fab20261126/Materials/MI_Fab1126_Stucco_Sun.MI_Fab1126_Stucco_Sun");
		UMaterialInterface* New = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))) ? LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!New)
		{
			// (not tried again until the kind changes; the walls keep what they wore)
			Walls.bMissing = true;
			if (!bSaidNoWalls) { bSaidNoWalls = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: SARO hero walls: %s missing, the walls keep their own skin"), Path); }
			return;
		}
		int32 Added = 0;
		{
			const bool bN = New->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("NormalStrength")), Walls.Normal);
			const bool bM = New->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("MacroColor")), Walls.Macro);
			Walls.bReliefRead = bN && bM;
		}
		Walls.ReliefKey = -1;
		for (TObjectIterator<UMeshComponent> It; It; ++It)
		{
			UMeshComponent* C = *It;
			if (C->GetWorld() != World || C->IsTemplate() || !C->IsRegistered()) continue;
			if (FVector::Dist2D(C->Bounds.Origin, S47Three::ToUE(FVector(10, 0, 4))) > 6000.f) continue;
			// The level registers the skin before Lived claims it. A scan here used
			// to replace its authored slots before BindSaroPart could validate them.
			const auto* Part = Cast<AS47OptionalMeshPart>(C->GetOwner());
			const bool bSkin = Part && Part->ActorHasTag(TEXT("S47SaroPart.lived.LivedSaroExterior"));
			if (bSkin && W->NodeOf(C) == INDEX_NONE) continue;
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				if (bSkin && Part->Materials.IsValidIndex(K) && !Part->Materials[K].IsNull()) continue;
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
	// ---- the web version's untextured dark lanes (world.grounds, nodes 640 to 642: one flat brown each) in the asphalt scan's wet copy ----
	struct FLanes { TWeakObjectPtr<AS47Web> Web; TArray<FWallSlot> Slots; bool bOn = false; int32 Serial = 0; } Lanes;
	const TCHAR* WetAsphaltPath = TEXT("/Game/Licensed/Fab20261116/Asphalt/M_SaroHero_AsphaltWet.M_SaroHero_AsphaltWet");
	void StepLanes(AS47Web* W, bool bOn, const FS47SaroHero::FTable& T)
	{
		if (Lanes.Web.Get() != W) { Lanes = FLanes(); Lanes.Web = W; }
		if (bOn == Lanes.bOn) return;
		Lanes.bOn = bOn; ++Lanes.Serial;
		for (const FWallSlot& S : Lanes.Slots) if (UMeshComponent* C = S.Comp.Get()) if (UMaterialInterface* M = S.Was.Get()) if (C->GetMaterial(S.Slot) == S.Now.Get()) C->SetMaterial(S.Slot, M);
		Lanes.Slots.Reset();
		if (!bOn) return;
		UMaterialInterface* New = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(WetAsphaltPath))) ? LoadObject<UMaterialInterface>(nullptr, WetAsphaltPath, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!New)
		{
			if (!bSaidNoWetCopy) { bSaidNoWetCopy = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: SARO hero: %s missing, the lanes stay as they were and standing water is drawn as meshes"), WetAsphaltPath); }
			return;
		}
		for (const int32 Id : { 640, 641, 642 })
		{
			const FS47WebNode* N = W->Node(Id);
			UMeshComponent* C = N ? Cast<UMeshComponent>(N->Comp.Get()) : nullptr;
			// (only what the manifest had there: a lit, untextured, near-black brown)
			if (!C || N->Mats.Num() != 1 || (N->Mats[0] != 302 && N->Mats[0] != 303 && N->Mats[0] != 304)) continue;
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				UMaterialInterface* M = C->GetMaterial(K);
				if (!M) continue;
				UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(New, C);
				D->SetVectorParameterValue(TEXT("Tint"), FLinearColor(T.LaneTint, T.LaneTint * .94f, T.LaneTint * .86f));
				C->SetMaterial(K, D);
				FWallSlot S; S.Comp = C; S.Slot = K; S.Was = M; S.Now = D; Lanes.Slots.Add(S);
			}
		}
		UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero lanes: %d of the web's dark ground slots now the asphalt scan"), Lanes.Slots.Num());
	}

	// ---- the wet ground ----
	// (Comp, Slot, Was: a slot whose material the wet put in, to give back its own when the look goes off or the paving is rebuilt)
	struct FWetMat { TWeakObjectPtr<UMaterialInstanceDynamic> Mid; bool bAsphalt = false, bWetCopy = false, bLane = false, bSlab = false; float Rough = .95f; FLinearColor Colour = FLinearColor::White;
		TWeakObjectPtr<UMeshComponent> Comp; int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; };
	struct FWet
	{
		TWeakObjectPtr<AS47Web> Web;
		TArray<FWetMat> Mats;
		TWeakObjectPtr<UStaticMeshComponent> Puddles[3];
		TWeakObjectPtr<UMaterialInstanceDynamic> Water;
		float Applied = -1, AppliedKey = -1;
		int32 LaneKey = -1;
		float WearOpacity = -1;
		bool bBuilt = false;
		double BuiltAt = -100;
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
		Wet.BuiltAt = World->GetTimeSeconds();
		const TCHAR* WetPath = WetAsphaltPath;
		UMaterialInterface* WetCopy = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(WetPath))) ? LoadObject<UMaterialInterface>(nullptr, WetPath, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!WetCopy && !bSaidNoWetCopy) { bSaidNoWetCopy = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: SARO hero: %s missing, the wet asphalt falls back to a darker tint and standing water as meshes"), WetPath); }
		bool bAnyCopy = false;
		// the paving's own materials (S47SaroArrival, S47SaroFixes): the asphalt scan takes a Tint, the worn concrete a Color and a Roughness
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* C = *It;
			if (C->GetWorld() != World || C->GetOwner() != W || C->IsTemplate() || !C->IsRegistered()) continue;
			if (FVector::Dist2D(C->Bounds.Origin, S47Three::ToUE(FVector(10, 0, 14))) > 3500.f) continue;
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				UMaterialInterface* M = C->GetMaterial(K);
				const UMaterial* Base = M ? M->GetMaterial() : nullptr;
				if (!Base) continue;
				const bool bLane = Base->GetName() == TEXT("M_SaroHero_AsphaltWet") && Cast<UMaterialInstanceDynamic>(M);
				const bool bAsphalt = bLane || Base->GetName() == TEXT("M_Fab1116_Asphalt"), bWalk = Base->GetName() == TEXT("M_CS_WornConcrete");
				if (!bAsphalt && !bWalk) continue;
				if (bLane) continue; // (StepLanes' own, taken in by StepWetGround)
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
					Mat.Comp = C; Mat.Slot = K; Mat.Was = M;
				}
				else if (!D) { D = UMaterialInstanceDynamic::Create(M, C); C->SetMaterial(K, D); Mat.Comp = C; Mat.Slot = K; Mat.Was = M; }
				Mat.Mid = D;
				Wet.Mats.Add(Mat);
			}
		}
		// the yard's own slab (ServiceYard.ts: the truck pad and the walk north of it, node 385, one flat untextured concrete colour): wet
		// as the walk is, by its own material's Color and Roughness (the node's own copy; other nodes with the colour keep theirs)
		if (const FS47WebNode* N = W->Node(385); N && N->Mats.Num() == 1 && N->Mats[0] == 139)
			for (UMaterialInstanceDynamic* D : W->NodeMids(385)) if (D)
			{
				FWetMat Mat; Mat.Mid = D; Mat.bSlab = true;
				D->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), Mat.Colour);
				D->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Roughness")), Mat.Rough);
				Wet.Mats.Add(Mat);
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
	void ApplyWet(AS47Web* W, float K, const FS47SaroHero::FTable& T);
	// the paving's own materials back (the wet's dry state first, for the MIDs it only tuned), the puddle meshes gone
	void RestoreWet(AS47Web* W, const FS47SaroHero::FTable& T)
	{
		ApplyWet(W, 0.f, T);
		int32 Back = 0;
		for (const FWetMat& M : Wet.Mats) if (UMeshComponent* C = M.Comp.Get()) if (UMaterialInterface* Was = M.Was.Get())
			if (C->GetMaterial(M.Slot) == M.Mid.Get()) { C->SetMaterial(M.Slot, Was); ++Back; }
		for (TWeakObjectPtr<UStaticMeshComponent>& P : Wet.Puddles) { if (UStaticMeshComponent* C = P.Get()) C->DestroyComponent(); P.Reset(); }
		UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero wet ground given back: %d paving slots their own material again"), Back);
		Wet.Mats.Reset(); Wet.Water.Reset(); Wet.bBuilt = false; Wet.Applied = -1; Wet.LaneKey = -1;
	}
	// the paving rebuilt under the wet (its components or the MIDs gone): built again (at most every 2 s)
	bool WetStale(UWorld* World)
	{
		if (World->GetTimeSeconds() - Wet.BuiltAt < 2) return false;
		for (const FWetMat& M : Wet.Mats)
		{
			if (M.bLane) continue;
			if (!M.Mid.IsValid() || (M.Was.IsValid() && (!M.Comp.IsValid() || M.Comp->IsBeingDestroyed()))) return true;
		}
		return false;
	}
	// bKeep: the look on and the eye in SARO's area; without it the ground is given back
	void StepWetGround(AS47Web* W, float K, const FS47SaroHero::FTable& T, bool bKeep)
	{
		if (Wet.Web.Get() != W) { Wet = FWet(); Wet.Web = W; }
		if (Wet.bBuilt && (!bKeep || WetStale(W->GetWorld()))) RestoreWet(W, T);
		if (!bKeep) return;
		if (!Wet.bBuilt) { if (!(K > .01f)) return; BuildWet(W); Wet.LaneKey = -1; }
		// the lanes' materials (StepLanes) are the wet's too: taken in again whenever they come or go
		if (Wet.LaneKey != Lanes.Serial)
		{
			Wet.LaneKey = Lanes.Serial; Wet.Applied = -1;
			Wet.Mats.RemoveAll([](const FWetMat& M) { return M.bLane; });
			for (const FWallSlot& S : Lanes.Slots) if (UMaterialInstanceDynamic* D = S.Now.Get()) { FWetMat L; L.bAsphalt = true; L.bWetCopy = true; L.bLane = true; L.Mid = D; Wet.Mats.Add(L); }
			UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero wet ground: %d lane materials taken in, %d in all"), Lanes.Slots.Num(), Wet.Mats.Num());
		}
		ApplyWet(W, K, T);
	}
	void ApplyWet(AS47Web* W, float K, const FS47SaroHero::FTable& T)
	{
		const float Key = T.SlabRough * 29 + T.WearWet * 23 + T.WetDark + T.WalkRough * 3 + T.PuddleRough * 7 + T.PuddleTone * 11 + T.Puddles * 13 + T.WetRough * 17 + T.PuddleMix * 19 + T.PuddleSize * .01f;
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
			if (!M.bAsphalt) D->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(M.Rough, FMath::Min(M.Rough, M.bSlab ? T.SlabRough : T.WalkRough), K));
		}
		// the web version's dust and wear overlay over the lots (world.grounds 'wear', node 657: a lit translucent sheet, matte): rain
		// lays the dust, so the wet tar under it shows and the lamps lie in it
		if (const FS47WebNode* N = W->Node(657); N && N->Name == TEXT("wear"))
			if (UMeshComponent* C = Cast<UMeshComponent>(N->Comp.Get())) for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
				if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(C->GetMaterial(Slot)))
				{
					if (Wet.WearOpacity < 0) { float O = 1.f; D->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Opacity")), O); Wet.WearOpacity = O; }
					D->SetScalarParameterValue(TEXT("Opacity"), Wet.WearOpacity * FMath::Lerp(1.f, FMath::Clamp(T.WearWet, 0.f, 1.f), K));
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


	// ---- the cobra heads' shining bowls ----
	struct FBowl { TWeakObjectPtr<USpotLightComponent> Air; float AirKey = -1; TWeakObjectPtr<UPointLightComponent> Halo; float HaloKey = -1; TWeakObjectPtr<USpotLightComponent> Pool; float PoolKey = -1; TWeakObjectPtr<UPointLightComponent> Streak; float StreakKey = -1; TWeakObjectPtr<UStaticMeshComponent> Comp; TWeakObjectPtr<UMaterialInstanceDynamic> Mid; float Level = -1, Shape = -1; FLinearColor Colour = FLinearColor::Black;
		// round 10: the wisps in the cone, the cone's skirt, the pool under it, the motes in the light
		TArray<TWeakObjectPtr<ULocalFogVolumeComponent>> Wisps; TArray<TWeakObjectPtr<UStaticMeshComponent>> Motes; TWeakObjectPtr<UMaterialInstanceDynamic> MoteMid;
		TWeakObjectPtr<USpotLightComponent> Skirt, Ground; float SkirtKey = -1, GroundKey = -1, MoteKey = -1; bool bSaidAir10 = false;
		// round 11: the glare at the lens (the first) and the cone's soft glows under it
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Glows; TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> GlowMids; float GlowKey = -1; bool bSaidGlow = false;
		// LAMPS-ALL2 (review): a highway head of SARO's set, known once (-1: not yet; its name is not read every frame)
		int8 HighwayHead = -1;
		// SARO-FAR-20261201: the lamp's feed as FarFeed last gave it (and in which frame), and its one far glare card
		float FarFeed = 0.f; uint64 FarFrame = 0; TWeakObjectPtr<const USpotLightComponent> FarLight; int8 FarYard = -1;
		TWeakObjectPtr<UStaticMeshComponent> Far; TWeakObjectPtr<UMaterialInstanceDynamic> FarMid; float FarKey = -1;
		void Drop()
		{
			if (UStaticMeshComponent* P = Far.Get()) P->DestroyComponent();
			Far.Reset(); FarMid.Reset(); FarKey = -1;
			for (const TWeakObjectPtr<UStaticMeshComponent>& M : Glows) if (UStaticMeshComponent* P = M.Get()) P->DestroyComponent();
			Glows.Reset(); GlowMids.Reset(); GlowKey = -1;
			for (const TWeakObjectPtr<ULocalFogVolumeComponent>& F : Wisps) if (ULocalFogVolumeComponent* P = F.Get()) P->DestroyComponent();
			for (const TWeakObjectPtr<UStaticMeshComponent>& M : Motes) if (UStaticMeshComponent* P = M.Get()) P->DestroyComponent();
			if (USpotLightComponent* P = Skirt.Get()) P->DestroyComponent();
			if (USpotLightComponent* P = Ground.Get()) P->DestroyComponent();
			Wisps.Reset(); Motes.Reset();
		}
	};
	TMap<TWeakObjectPtr<UStaticMeshComponent>, FBowl> Bowls;
	// the local fog volumes made under the yard's heads, capped in all (the engine sorts and draws each one a pixel covers)
	constexpr int32 MaxFog = 24;
	int32 FogCount() { int32 N = 0; for (const auto& P : Bowls) for (const TWeakObjectPtr<ULocalFogVolumeComponent>& F : P.Value.Wisps) if (F.IsValid()) ++N; return N; }
	TWeakObjectPtr<AS47Web> SeenWeb;
	FString SeenArea;

	// ---- LAMPS-ALL-20261201 (Tom 1 Dec: «la ALLE gatelys gi samme look som ved SARO») ----
	// SARO's look under its yard heads (the shining bowl, the soft cone of glows in the air under it and the glare at the lens: rounds 6
	// and 11) was made only for the station's own set (AS47Web::UpdateExteriorLighting calls Bowl for the site's heads alone, and Bowl
	// draws the cone for the yard's alone, while the eye is within 260 m of SARO). Every other cobra head gets the same bowl and glows
	// here, within LampsAllReach; no light and no fog volume, so the cost is a small bowl a head in the reach and the glows' small additive
	// cards (eight a head, the nearest LampsAllMax heads). A head Bowl has (SARO's own set) keeps Bowl's one bowl; LAMPS-ALL2 adds
	// the cone to the highway's there (StepCone).
	TAutoConsoleVariable<int32> CvAll(TEXT("s47.look.LampsAll"), 1,
		TEXT("LAMPS-ALL-20261201 (Tom 1 Dec: every street lamp the look of SARO's yard heads): 1 every cobra head outside SARO's own set (Caliche's, the motel lot's, the farm road's by the highway, the farm's yard light, the cemetery's; SARO's highway and array heads with s47.look.LampsAllSaroSet; SARO's yard heads as they were) has the yard heads' shining bowl and, near the eye, their soft cone of glows in the air with the glare at the lens, its near halo and glint as at SARO; 0 as before."));
	TAutoConsoleVariable<float> CvAllReach(TEXT("s47.look.LampsAllReach"), 260.f,
		TEXT("LAMPS-ALL-20261201 (LAMPS-ALL2: 260 m, as far as SARO's yard keeps its cones: NearK out at 180 to 260 m; was 120): metres from the eye within which a head has its bowl (kept 15 % beyond once shown) and its cone of glows (fading out over its last fifth); beyond it the head is as before."));
	TAutoConsoleVariable<int32> CvAllMax(TEXT("s47.look.LampsAllMax"), 24,
		TEXT("LAMPS-ALL-20261201 (LAMPS-ALL2: 24, was 16): at most this many heads, the nearest, have their cone of glows at once (eight small additive cards each)."));
	TMap<TWeakObjectPtr<UStaticMeshComponent>, FBowl> Others;
	// the heads' distances this frame and the cut the last frame's gave (the nearest LampsAllMax within the reach)
	TArray<float> AllDists;
	float AllCut = TNumericLimits<float>::Max();
	uint64 AllFrame = 0;
	// each head's share of the near look now (0..1: its fade at the reach's edge), for its halo (HeadHaloAt)
	TMap<TWeakObjectPtr<const UStaticMeshComponent>, float> AllNear;
	// LAMPS-ALL2 (review): each lit head's distance in metres and when it was last seen (real seconds), for the cut
	TMap<TWeakObjectPtr<const UStaticMeshComponent>, TPair<float, double>> AllSeen;
	// integration review (1 Dec, s47.look.LampsAllNoPocket): the lamps whose head's cone of glows is fed now (StepCone), and when last
	// (real seconds), so that LiftAir gives them no LampLift fog pocket as well (two glows stacked on one head)
	TAutoConsoleVariable<int32> CvAllNoPocket(TEXT("s47.look.LampsAllNoPocket"), 1,
		TEXT("Integration review 1 Dec: 1 a lamp whose head has its LAMPS-ALL cone of glows lit now (StepCone: SARO's highway heads under Bowl, and StreetHead's) gets no LampLift fog pocket as well, wherever the eye is (the highway heads' pocket was dropped only while NearK > 0, which s47.look.SaroNearXZ ends sooner southward); 0 as before."));
	// (review: per lamp when its cone was last fed (under 0: not fed), when its StepCone last ran and the step before that, so a caller
	// that steps less often than every half second (the farm's, the cemetery's) keeps it for two of its own steps: FS47SaroHero::ConeHeld)
	struct FConeLit { double LitAt = -1, LastStep = -1, StepS = 0; };
	TMap<TWeakObjectPtr<const ULocalLightComponent>, FConeLit> ConeLit;
	double PrunedAt = -100;
	// the bowls and cards of heads gone (destroyed, or built again): hidden and destroyed, their keys let go
	void PruneOthers()
	{
		for (auto It = Others.CreateIterator(); It; ++It) if (!It->Key.IsValid())
		{
			for (const TWeakObjectPtr<UStaticMeshComponent>& M : It->Value.Glows) if (UStaticMeshComponent* P = M.Get()) P->SetVisibility(false);
			if (UStaticMeshComponent* C = It->Value.Comp.Get()) { C->SetVisibility(false); C->DestroyComponent(); }
			It->Value.Drop();
			It.RemoveCurrent();
		}
		for (auto It = AllNear.CreateIterator(); It; ++It) if (!It->Key.IsValid()) It.RemoveCurrent();
		for (auto It = AllSeen.CreateIterator(); It; ++It) if (!It->Key.IsValid()) It.RemoveCurrent();
		for (auto It = ConeLit.CreateIterator(); It; ++It) if (!It->Key.IsValid()) It.RemoveCurrent();
	}
	bool AllWanted() { return CvAll.GetValueOnGameThread() != 0 && FS47SaroHero::Amount() > 0; }
	// ---- LAMPS-ALL2-20261201 (Tom 1 Dec: «alle lampene i spillet skal se ut som SARO sine gatelys, langs motorveien og i byen») ----
	// SARO's own set beyond its yard: the highway's eight heads by the turn-off (Highway01..08: their cone added to the bowl Bowl gives
	// them, one shell) and the array field's flood heads (ArrayFlood/ArrayPost, S47StreetLamps::ShineField: StreetHead's bowl and cone)
	TAutoConsoleVariable<int32> CvAllSaroSet(TEXT("s47.look.LampsAllSaroSet"), 1,
		TEXT("LAMPS-ALL2-20261201 (Tom 1 Dec: every lamp in the game as SARO's street lamps, along the highway and in town): 1 SARO's own set beyond its yard heads, the highway's eight heads by the turn-off and the array field's flood heads, have the yard heads' bowl and cone of glows too (with s47.look.LampsAll); 0 they are as before (SARO's yard heads are always as they were)."));
	bool SaroSetWanted() { return AllWanted() && CvAllSaroSet.GetValueOnGameThread() != 0; }
	// a far head's cards turn to the eye every fourth frame (their angle hardly moves out there): the game thread's cost cut there
	constexpr float CardsEveryFrameM = 60.f;
}
namespace SSH = S47SaroHeroLocal;

void FS47SaroHero::ReturnWallMaterials(UStaticMeshComponent* Shell)
{
	// Never restore over a later edit or a different system's material.
	SSH::Walls.Slots.RemoveAll([Shell](const SSH::FWallSlot& Slot)
	{
		if (Slot.Comp.Get() != Shell) return false;
		if (Slot.Was.IsValid() && Slot.Now.IsValid() && Shell->GetMaterial(Slot.Slot) == Slot.Now.Get())
			Shell->SetMaterial(Slot.Slot, Slot.Was.Get());
		return true;
	});
}

namespace S47SaroHeroLocal
{
	// round 9: Gloss is written into the wet's own values (each as it was at Gloss 0)
	FS47SaroHero::FTable Finish(FS47SaroHero::FTable T)
	{
		// round 11: the truck under the lane's head still the frame's brightest thing: that head trimmed and the paint dimmed by this share more
		if (T.TruckTrim > 0)
		{
			const float K = 1.f - FMath::Clamp(T.TruckTrim, 0.f, .9f);
			T.LaneTrim = 1.f - (1.f - FMath::Clamp(T.LaneTrim, 0.f, .9f)) * K; T.PaintDim = 1.f - (1.f - FMath::Clamp(T.PaintDim, 0.f, .9f)) * K;
		}
		const float G = FMath::Clamp(T.Gloss, 0.f, 1.f);
		if (G > 0)
		{
			T.WetRough *= 1.f - .5f * G; T.SlabRough *= 1.f - .5f * G; T.RampRough *= 1.f - .45f * G; T.WalkRough *= 1.f - .4f * G;
			T.WearWet *= 1.f - .5f * G; T.Puddles *= 1.f + .5f * G; T.StreakShare *= 1.f + G;
		}
		return T;
	}
}

namespace S47SaroHeroLocal
{
	// ---- round 10: the cone as air ----
	// A cone drawn in even air is a clean shaft. Under each yard head: a few small local fog volumes that drift slowly through the
	// cone (the air thicker in them, so the cone is uneven and never still); under the lane's head also a wider, softer second cone
	// (no one edge), the lamp's pool on the ground where the cone lands, and dust and moths turning in the light under the bowl.
	// At: the bowl's place; Lamp: the lamp's candela as the air cone has it (0: out).
	void StepAir10(AS47Web* W, FBowl& B, const USpotLightComponent* L, const FVector& At, float Lamp, float PoolCd, bool bLane, const FS47SaroHero::FTable& T)
	{
		UWorld* World = W->GetWorld();
		const double Now = World->GetTimeSeconds();
		const bool bAir = Lamp > .01f && NightK > .02f && NearK > 0 && T.Pocket > 0;
		const int32 Seed = int32(GetTypeHash(L->GetName()) & 0xffff);
		// the wisps
		{
			const int32 Want = bAir && T.AirWisps > 0 && T.AirWispDense > 0 ? FMath::Clamp(FMath::RoundToInt32((bLane ? 6 : 2) * T.AirWisps), 0, 12) : 0;
			for (int32 I = 0; I < B.Wisps.Num(); ++I) if (ULocalFogVolumeComponent* F = B.Wisps[I].Get()) { const bool bShow = I < Want; if (F->IsVisible() != bShow) F->SetVisibility(bShow); }
			while (B.Wisps.Num() < Want && W->GetRootComponent())
			{
				if (FogCount() >= MaxFog) break; // (the yard's local fog volumes capped in all)
				ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W);
				F->SetMobility(EComponentMobility::Movable);
				F->SetupAttachment(W->GetRootComponent()); F->RegisterComponent();
				F->SetFogEmissive(FLinearColor::Black); F->SetFogAlbedo(FLinearColor(.70f, .70f, .74f));
				F->SetHeightFogExtinction(0.f); F->SetFogPhaseG(.6f);
				B.Wisps.Add(F);
			}
			FRandomStream R(Seed + 1027);
			const float Dense = FMath::Clamp(T.AirWispDense, 0.f, 20.f) * NightK * NearK * FS47SaroHero::Amount() * (1.f - FMath::Clamp(T.AirSoft, 0.f, 1.f));
			for (int32 I = 0; I < FMath::Min(Want, B.Wisps.Num()); ++I)
			{
				// (the draws are made for every wisp, lit or not, so each keeps its own place)
				const float Hm = R.FRandRange(.6f, 2.9f), /* (none down at the truck: there they lay over it as a veil) */ Ang = R.FRandRange(0.f, 6.283f), Rm = Hm * .58f * FMath::Sqrt(R.FRand()), Size = R.FRandRange(.7f, 1.5f);
				const float P1 = R.FRandRange(0.f, 6.283f), P2 = R.FRandRange(0.f, 6.283f), P3 = R.FRandRange(0.f, 6.283f), Sp = R.FRandRange(.7f, 1.4f), Own = R.FRandRange(.55f, 1.3f);
				ULocalFogVolumeComponent* F = B.Wisps[I].Get();
				if (!F) continue;
				const FVector Off((Rm * FMath::Cos(Ang) + .55f * FMath::Sin(float(Now) * .11f * Sp + P1)) * 100.f, (Rm * FMath::Sin(Ang) + .55f * FMath::Cos(float(Now) * .083f * Sp + P2)) * 100.f, (-Hm + .3f * FMath::Sin(float(Now) * .06f * Sp + P3)) * 100.f);
				F->SetWorldLocation(At + Off);
				// (the engine's fog sphere is 5 m round at scale 1)
				const FVector Scale(Size / 5.f);
				if (!F->GetComponentScale().Equals(Scale, 1e-3)) F->SetWorldScale3D(Scale);
				const float Ext = Dense * Own * S47Atmos::PocketMaskGain(true); // (FOG-HOTFIX: 1 unless s47.fog.PocketMask.Hero 1)
				if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Ext, .002f)) F->SetRadialFogExtinction(Ext);
				// FOG-MORE4 (s47.fog.PocketMask): radial only, the engine multiplied it by a height coverage of 0 and drew nothing
				float MaskExt, MaskFalloff; S47Atmos::PocketHeightMask(0.f, 1000.f, MaskExt, MaskFalloff, TEXT("SARO hero wisps"), true);
				if (!FMath::IsNearlyEqual(F->HeightFogExtinction, MaskExt, .001f)) F->SetHeightFogExtinction(MaskExt);
				if (!FMath::IsNearlyEqual(F->HeightFogFalloff, MaskFalloff, .5f)) F->SetHeightFogFalloff(MaskFalloff);
			}
		}
		// the skirt: the lane's head alone
		if (bLane)
		{
			const float Air = FMath::Clamp(T.AirCone, 0.f, 40.f) * FMath::Clamp(T.AirSkirt, 0.f, 4.f) * (1.f - FMath::Clamp(T.AirSoft, 0.f, 1.f));
			const bool bLit = Lamp > .01f && Air > 0;
			USpotLightComponent* A = B.Skirt.Get();
			if (!A && bLit && W->GetRootComponent())
			{
				A = NewObject<USpotLightComponent>(W);
				A->SetMobility(EComponentMobility::Movable); A->SetupAttachment(W->GetRootComponent());
				A->SetIntensityUnits(ELightUnits::Candelas); A->bUseInverseSquaredFalloff = true;
				A->SetCastShadows(false); A->SetVolumetricScatteringIntensity(0.f); A->SetIndirectLightingIntensity(0.f); A->SetSpecularScale(0.f);
				A->SetSourceRadius(13.f); A->SetVisibility(false); A->RegisterComponent();
				A->SetWorldLocationAndRotation(At, FVector(0, 0, -1).Rotation());
				B.Skirt = A; B.SkirtKey = -1;
			}
			if (A)
			{
				if (A->IsVisible() != bLit) A->SetVisibility(bLit);
				const float Key = Lamp + Air * 977 + T.AirConeAngle * 131 + T.AirConeReach * 17;
				if (bLit && FMath::Abs(Key - B.SkirtKey) > .01f)
				{
					B.SkirtKey = Key;
					constexpr float Share = .02f;
					A->SetWorldLocation(At);
					A->SetIntensity(Lamp * Share); A->SetLightColor(L->GetLightColor()); A->SetVolumetricScatteringIntensity(Air / Share);
					const float Edge = FMath::Clamp(T.AirConeAngle * 1.55f, 12.f, 78.f);
					A->SetOuterConeAngle(Edge); A->SetInnerConeAngle(Edge * .12f);
					A->SetAttenuationRadius(FMath::Clamp(T.AirConeReach * .85f, 3.f, 30.f) * 100.f);
				}
			}
			// the pool the cone lands in
			const float Cd = PoolCd * FMath::Max(0.f, T.GroundPool);
			const bool bPool = Cd > .01f;
			USpotLightComponent* G = B.Ground.Get();
			if (!G && bPool && W->GetRootComponent())
			{
				G = NewObject<USpotLightComponent>(W);
				G->SetMobility(EComponentMobility::Movable); G->SetupAttachment(W->GetRootComponent());
				G->SetIntensityUnits(ELightUnits::Candelas); G->bUseInverseSquaredFalloff = true;
				G->SetCastShadows(false); G->SetVolumetricScatteringIntensity(0.f); G->SetIndirectLightingIntensity(0.f); G->SetSpecularScale(.35f);
				G->SetSourceRadius(13.f); G->SetSoftSourceRadius(25.f); G->SetVisibility(false); G->RegisterComponent();
				G->SetWorldLocationAndRotation(At, FVector(0, 0, -1).Rotation());
				B.Ground = G; B.GroundKey = -1;
			}
			if (G)
			{
				if (G->IsVisible() != bPool) G->SetVisibility(bPool);
				const float Key = Cd + T.GroundPoolCone * 131;
				if (bPool && FMath::Abs(Key - B.GroundKey) > .01f)
				{
					B.GroundKey = Key;
					G->SetWorldLocation(At);
					G->SetIntensity(Cd); G->SetLightColor(L->GetLightColor());
					const float Edge = FMath::Clamp(T.GroundPoolCone, 10.f, 75.f);
					G->SetOuterConeAngle(Edge); G->SetInnerConeAngle(Edge * .25f); G->SetAttenuationRadius(900.f);
				}
			}
			// the motes
			const int32 Want = bAir && T.AirMotes > 0 ? FMath::Clamp(FMath::RoundToInt32(24 * T.AirMotes), 0, 60) : 0;
			for (int32 I = 0; I < B.Motes.Num(); ++I) if (UStaticMeshComponent* M = B.Motes[I].Get()) { const bool bShow = I < Want; if (M->IsVisible() != bShow) M->SetVisibility(bShow); }
			if (Want > B.Motes.Num() && W->GetRootComponent())
			{
				UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
				UMaterialInterface* Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
				UMaterialInstanceDynamic* D = B.MoteMid.Get();
				if (!D && Unlit) { D = UMaterialInstanceDynamic::Create(Unlit, W); B.MoteMid = D; B.MoteKey = -1; }
				while (Sphere && D && B.Motes.Num() < Want)
				{
					UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(W);
					M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Sphere); M->SetMaterial(0, D);
					M->SetupAttachment(W->GetRootComponent());
					M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCollisionResponseToAllChannels(ECR_Ignore); M->SetCanEverAffectNavigation(false);
					M->SetCastShadow(false); M->bAffectDistanceFieldLighting = false; M->bAffectDynamicIndirectLighting = false;
					M->RegisterComponent();
					B.Motes.Add(M);
				}
			}
			if (Want > 0)
			{
				if (UMaterialInstanceDynamic* D = B.MoteMid.Get())
				{
					const FLinearColor C = L->GetLightColor();
					const float Peak = FMath::Max3(C.R, C.G, C.B);
					const float Key = Peak + C.G * 7 + C.B * 13;
					if (FMath::Abs(Key - B.MoteKey) > .002f)
					{
						B.MoteKey = Key;
						const FLinearColor Tone = Peak > 1e-4f ? FLinearColor(C.R / Peak, C.G / Peak, C.B / Peak) : FLinearColor(1.f, .5f, .2f);
						D->SetVectorParameterValue(TEXT("Color"), FLinearColor(FMath::Lerp(Tone.R, 1.f, .3f), FMath::Lerp(Tone.G, 1.f, .3f), FMath::Lerp(Tone.B, 1.f, .3f)));
						D->SetScalarParameterValue(TEXT("Brightness"), 3.f);
					}
				}
				FRandomStream R(Seed + 86);
				for (int32 I = 0; I < FMath::Min(Want, B.Motes.Num()); ++I)
				{
					// most of them close under the bowl; each turns about the lamp's own axis and bobs
					const float U = R.FRand(), Hm = .18f + 2.3f * U * U, Rad = (.08f + Hm * .5f) * R.FRandRange(.25f, 1.f), Ph = R.FRandRange(0.f, 6.283f);
					const float Turn = R.FRandRange(.5f, 1.7f) * (R.FRand() < .5f ? -1.f : 1.f) / (.5f + Rad), Bob = R.FRandRange(.6f, 2.2f), P2 = R.FRandRange(0.f, 6.283f), Size = R.FRandRange(.011f, .022f);
					UStaticMeshComponent* M = B.Motes[I].Get();
					if (!M) continue;
					const float Arc = Ph + float(Now) * Turn, Rr = Rad * (1.f + .3f * FMath::Sin(float(Now) * Bob * .7f + P2));
					M->SetWorldLocation(At + FVector(Rr * FMath::Cos(Arc), Rr * FMath::Sin(Arc), -Hm + .1f * FMath::Sin(float(Now) * Bob + P2)) * 100.f);
					// (the engine's sphere is 1 m across)
					const FVector Scale(Size);
					if (!M->GetComponentScale().Equals(Scale, 1e-4)) M->SetWorldScale3D(Scale);
				}
			}
		}
		if (!B.bSaidAir10 && bAir)
		{
			B.bSaidAir10 = true;
			UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero round 10 air under %s: %d wisps (density %.2f), skirt %d, ground pool %d (%.0f cd), %d motes"), *L->GetName(), B.Wisps.Num(), T.AirWispDense, B.Skirt.IsValid() ? 1 : 0, B.Ground.IsValid() ? 1 : 0, PoolCd * T.GroundPool, B.Motes.Num());
		}
	}
}

namespace S47SaroHeroLocal
{
	// ---- round 11: the cone as soft glows, the glare at the lens ----
	// The yard's fog is drawn on what stands behind it and not on the star sky, so a cone in the air alone is strong on the dish and
	// the walls behind the lamp and thin on the sky beside them. The cone the eye reads is drawn here instead as the big night's
	// lights are: soft additive glows (M_WebGlow) turned to the eye, one at the bowl (the lens's glare) and seven under it, each wider
	// and fainter than the last, so the lamp's light in the air is a gradient with no edge. Feed: the lamp's feed 0..1 (0: out).
	constexpr int32 GlowParts = 8;
	// (LAMPS-ALL-20261201: NearShare is the eye's nearness share, SARO's NearK for its own heads, a head's own fade for the others)
	void StepAir11(AS47Web* W, FBowl& B, const USpotLightComponent* L, const FVector& At, float Feed, bool bLane, const FS47SaroHero::FTable& T, float NearShare)
	{
		const float Level = Feed * FS47SaroHero::Amount() * NearShare * FMath::Max(NightK, DuskK);
		const float Glare = Level * FMath::Max(0.f, T.LensGlare), Cone = Level * FMath::Max(0.f, T.GlowCone) * (bLane ? 1.f : FMath::Clamp(T.AirBack, 0.f, 2.f));
		const bool bShow = Glare > .0005f || Cone > .0005f;
		if (!bShow)
		{
			for (const TWeakObjectPtr<UStaticMeshComponent>& M : B.Glows) if (UStaticMeshComponent* C = M.Get()) if (C->IsVisible()) C->SetVisibility(false);
			return;
		}
		if (B.Glows.Num() < GlowParts && W->GetRootComponent())
		{
			UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
			UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
			while (Plane && Glow && B.Glows.Num() < GlowParts)
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
				C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Plane);
				UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Glow, C);
				D->SetScalarParameterValue(TEXT("Brightness"), 0.f); C->SetMaterial(0, D);
				C->SetupAttachment(W->GetRootComponent());
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
				C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
				C->SetVisibility(false); C->RegisterComponent();
				B.Glows.Add(C); B.GlowMids.Add(D); B.GlowKey = -1;
			}
		}
		const FLinearColor Lc = L->GetLightColor();
		const float Peak = FMath::Max3(Lc.R, Lc.G, Lc.B);
		const FLinearColor Tone = Peak > 1e-4f ? FLinearColor(Lc.R / Peak, Lc.G / Peak, Lc.B / Peak) : FLinearColor(1.f, .5f, .2f);
		const float Long = FMath::Clamp(T.GlowConeLong, 1.f, 8.f), Half = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(T.AirConeAngle, 8.f, 70.f) * .62f));
		const float Key = Glare * 1000 + Cone * 7000 + T.LensGlareSize * 13 + Long * 17 + Half * 31 + Tone.G * 3 + Tone.B * 5;
		const bool bWrite = FMath::Abs(Key - B.GlowKey) > .0005f;
		B.GlowKey = Key;
		// (turned to the eye: the plane's own +Z toward it)
		const FVector ToEye = (EyeAt - At).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FQuat Face = FRotationMatrix::MakeFromZX(ToEye, FVector::UpVector).ToQuat();
		for (int32 I = 0; I < B.Glows.Num(); ++I)
		{
			UStaticMeshComponent* C = B.Glows[I].Get();
			if (!C) continue;
			// I 0: the glare, a hand toward the eye of the bowl; the rest down the lamp's axis, the first close under the bowl
			const float U = I == 0 ? 0.f : float(I - 1) / float(GlowParts - 2), Hm = I == 0 ? 0.f : .25f + Long * U * (.55f + .45f * U);
			const float Across = I == 0 ? FMath::Max(FMath::Clamp(T.LensGlareSize, .3f, 8.f), FMath::Min(6.f, float(FVector::Dist(EyeAt, At)) * .01f * FMath::Clamp(T.GlareFar, 0.f, .2f))) : 2.6f * (.28f + Hm * Half);
			// (the same light through a wider and wider cone: fainter as its width squared, a little slower so the foot still reads)
			const float Bright = I == 0 ? Glare : Cone * FMath::Pow(.9f / (.28f + Hm * Half), 1.35f) * (1.f - .55f * U * U);
			const bool bOn = Bright > .0004f;
			if (C->IsVisible() != bOn) C->SetVisibility(bOn);
			if (!bOn) continue;
			C->SetWorldTransform(FTransform(Face, At + FVector(0, 0, -Hm * 100.f) + ToEye * (I == 0 ? 22.f : 4.f), FVector(Across, Across * (I == 0 ? 1.f : 1.25f), 1.f)));
			if (bWrite) if (UMaterialInstanceDynamic* D = B.GlowMids[I].Get())
			{
				const float White = I == 0 ? .3f : .08f;
				D->SetVectorParameterValue(TEXT("Color"), FLinearColor(FMath::Lerp(Tone.R, 1.f, White), FMath::Lerp(Tone.G, 1.f, White), FMath::Lerp(Tone.B, 1.f, White)));
				D->SetScalarParameterValue(TEXT("Brightness"), Bright);
			}
		}
		if (!B.bSaidGlow) { B.bSaidGlow = true; UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero round 11 glows under %s: %d soft parts, glare %.3f over %.1f m, cone %.3f over %.1f m"), *L->GetName(), B.Glows.Num(), Glare, T.LensGlareSize, Cone, Long); }
	}

	// ---- round 11: the ground mist ----
	// A low, thin mist after the shower, in five flat local fog volumes (soft all round: densest at the ground in their middle) that
	// drift a little: over the ramp's foot and the lane south of it, the ground before the annex, the lot, and thinly up the lane
	// between the buildings. The lamps that have light in the air draw it; where no lamp reaches it is not seen.
	struct FMist { TWeakObjectPtr<AS47Web> Web; TArray<TWeakObjectPtr<ULocalFogVolumeComponent>> Vols; bool bSaid = false; } MistSt;
	void StepMist(AS47Web* W, bool bSaro, const FS47SaroHero::FTable& T)
	{
		if (MistSt.Web.Get() != W) { for (const TWeakObjectPtr<ULocalFogVolumeComponent>& F : MistSt.Vols) if (ULocalFogVolumeComponent* P = F.Get()) P->DestroyComponent(); MistSt = FMist(); MistSt.Web = W; }
		// X, Z: its middle (Three metres); Rx, Rz: its half size; Share: of the density
		static const struct { double X, Z, Rx, Rz; float Share; } Places[] = { { 9.8, 17.2, 7.5, 5.5, 1.f }, { 0.5, 14.2, 7.5, 4.2, .9f }, { 25., 15., 11., 6.5, .8f }, { 9.7, 6.5, 3.6, 7., .45f }, { 14., 24., 10., 5., .7f } };
		const float Dense = bSaro ? FMath::Clamp(T.MistDense, 0.f, 1.f) * FS47SaroHero::Amount() * NearK * FMath::Max(NightK, DuskK) : 0.f;
		const int32 Want = Dense > .0005f && T.Mist > 0 ? FMath::Clamp(FMath::RoundToInt32(UE_ARRAY_COUNT(Places) * FMath::Min(T.Mist, 1.f)), 0, int32(UE_ARRAY_COUNT(Places))) : 0;
		for (int32 I = 0; I < MistSt.Vols.Num(); ++I) if (ULocalFogVolumeComponent* F = MistSt.Vols[I].Get()) { const bool bShow = I < Want; if (F->IsVisible() != bShow) F->SetVisibility(bShow); }
		while (MistSt.Vols.Num() < Want && W->GetRootComponent())
		{
			ULocalFogVolumeComponent* F = NewObject<ULocalFogVolumeComponent>(W);
			F->SetMobility(EComponentMobility::Movable);
			F->SetupAttachment(W->GetRootComponent()); F->RegisterComponent();
			F->SetFogEmissive(FLinearColor::Black); F->SetFogAlbedo(FLinearColor(.74f, .74f, .78f));
			F->SetHeightFogExtinction(0.f); F->SetFogPhaseG(.35f);
			MistSt.Vols.Add(F);
		}
		const double Now = W->GetWorld()->GetTimeSeconds();
		const float High = FMath::Clamp(T.MistHigh, .4f, 5.f);
		for (int32 I = 0; I < FMath::Min(Want, MistSt.Vols.Num()); ++I)
		{
			ULocalFogVolumeComponent* F = MistSt.Vols[I].Get();
			if (!F) continue;
			const auto& P = Places[I];
			const FVector At = S47Three::ToUE(FVector(P.X + .9 * FMath::Sin(Now * .041 + I * 1.7), -.62, P.Z + .7 * FMath::Cos(Now * .033 + I * 2.3)));
			F->SetWorldLocation(At);
			// (the engine's fog sphere is 5 m round at scale 1; Three x is the engine's X, Three z its Y)
			const FVector Scale(P.Rx / 5., P.Rz / 5., High / 5.);
			if (!F->GetComponentScale().Equals(Scale, 1e-3)) F->SetWorldScale3D(Scale);
			const float Ext = Dense * P.Share * (1.f + .15f * float(FMath::Sin(Now * .07 + I))) * S47Atmos::PocketMaskGain(true); // (FOG-HOTFIX)
			if (!FMath::IsNearlyEqual(F->RadialFogExtinction, Ext, .001f)) F->SetRadialFogExtinction(Ext);
			// FOG-MORE4 (s47.fog.PocketMask): radial only, the engine multiplied it by a height coverage of 0 and drew nothing
			float MaskExt, MaskFalloff; S47Atmos::PocketHeightMask(0.f, 1000.f, MaskExt, MaskFalloff, TEXT("SARO hero ground mist"), true);
			if (!FMath::IsNearlyEqual(F->HeightFogExtinction, MaskExt, .001f)) F->SetHeightFogExtinction(MaskExt);
			if (!FMath::IsNearlyEqual(F->HeightFogFalloff, MaskFalloff, .5f)) F->SetHeightFogFalloff(MaskFalloff);
		}
		if (!MistSt.bSaid && Want > 0) { MistSt.bSaid = true; UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero round 11 ground mist: %d flat fog volumes, density %.3f, %.1f m high"), MistSt.Vols.Num(), Dense, High); }
	}
}

namespace S47SaroHeroLocal
{
	// ---- SARO-FAR-20261201 (Tom 27 Nov, TOM-1127-08: SARO looked different in the start menu and from the highway) ----
	// The near look is the eye's within 260 m of the yard and in SARO's own area. Three things kept it from the menu and the highway:
	// the title camera is not the walker (the look read the walker's eye, left at the spawn inside the operations room: no lit window,
	// no annex light, the glows turned to a point indoors); past 260 m the walls gave back the block skin and the glows and the lit
	// window went; and in the road's area (past SARO's ground on the highway) the station is not drawn at all. With s47.look.SaroFar 1:
	// the eye is the view's own camera while that is not the walker; the walls keep the block skin in SARO's area
	// (no search of the world's meshes at each 260 m crossing); and out to FarReach the yard heads' lens glare (one soft card a head)
	// and the lit window (the pane and one soft glow) are drawn where the near look is not, in the road's area at the station's own
	// place there. No light, no fog volume, nothing that casts or is cast on. 0: all as before.
	TAutoConsoleVariable<int32> CvFar(TEXT("s47.look.SaroFar"), 1,
		TEXT("SARO-FAR-20261201 (Tom 27 Nov, TOM-1127-08: SARO the same from the highway and in the start menu as up close): 1 the hero look reads the view's own camera when that is not the walker (the title camera), the walls keep their block skin in SARO's area, and from 260 m out to FarReach (2 km) the yard heads' lens glare and the lit window are drawn, from the road's area too, where the station is not; 0 exactly as before."));
	bool FarWanted() { return CvFar.GetValueOnGameThread() != 0 && FS47SaroHero::Amount() > 0; }
	// (review: Three's ground plane is X and Z, Y is up; FVector::Dist2D on Three vectors measured across and up, not south)
	double DistXZ(const FVector& A, const FVector& B) { return FVector2D(A.X - B.X, A.Z - B.Z).Size(); }
	TAutoConsoleVariable<int32> CvNearXZ(TEXT("s47.look.SaroNearXZ"), 1,
		TEXT("SARO-FAR-20261201 (review): 1 the hero look's nearness (NearK, out at 180 to 260 m) is measured over the ground (Three X and Z); 0 as before (X and the height, so the look stayed on all the way south along the highway)."));
	// (review: a camera left as the view target after the title with no walker to give the view back to stops moving: after a second
	// still it is not read, and the walker's eye is, as before)
	TWeakObjectPtr<const AActor> CamSeen; FVector CamAt = FVector(1e12); double CamMovedAt = -100;
	// SARO's world in the road's (and the diner's) area: the road's land is the road-local metres plus 8000 in x (S47OpenLand::FromRoad),
	// SARO's the road-local less SARO_IN_ROAD (heights alike: S47FarmWorld::RoadToArea)
	bool FarOffset(const FString& Area, FVector& Off)
	{
		if (Area == TEXT("saro")) { Off = FVector::ZeroVector; return true; }
		if (Area == TEXT("road") || Area == TEXT("diner")) { Off = FVector(8000.0 + S47Geo::SARO_IN_ROAD.X, 0, S47Geo::SARO_IN_ROAD.Z); return true; }
		return false;
	}
	// the operations room's rear window (S47SaroHeroDress.cpp's, Three metres)
	constexpr double FarWinL = -.55, FarWinR = 1.30, FarWinB = 1.08, FarWinT = 2.40, FarWinPane = 10.60, FarWinOut = 10.8;
	struct FFarWin { TWeakObjectPtr<AS47Web> Web; TWeakObjectPtr<UStaticMeshComponent> Pane, Heart; TWeakObjectPtr<UMaterialInstanceDynamic> PaneMid, HeartMid; float Key = -1, Grow = -1; FVector Off = FVector(1e9); } FarWin;
	FString FarSaidArea; bool bFarMissing = false;
	UStaticMeshComponent* FarCard(AS47Web* W, UMaterialInterface* Mat, TWeakObjectPtr<UMaterialInstanceDynamic>& Mid)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		if (!Plane || !Mat || !W->GetRootComponent()) return nullptr;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Plane);
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mat, C);
		D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); D->SetScalarParameterValue(TEXT("Brightness"), 0.f);
		C->SetMaterial(0, D); Mid = D;
		C->SetupAttachment(W->GetRootComponent());
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
		C->SetVisibility(false); C->RegisterComponent();
		return C;
	}
	void HideFar(UStaticMeshComponent* C) { if (C && C->IsVisible()) C->SetVisibility(false); }
	// once a frame from Step, after NearK: Eye the view's eye in this area's world (Three)
	void StepFar(AS47Web* W, const FVector& Eye, const FS47SaroHero::FTable& T)
	{
		const FString Area = W->Area();
		FVector Off = FVector::ZeroVector;
		const bool bArea = FarOffset(Area, Off);
		const bool bWant = FarWanted() && bArea && W->GetRootComponent() != nullptr;
		const FVector EyeSaro = Eye - Off;
		const float Reach = FMath::Clamp(T.FarReach, 300.f, 6000.f);
		const float Fade = bWant ? 1.f - float(Smooth(Reach * .9, Reach, DistXZ(EyeSaro, FVector(5, 0, 0)))) : 0.f;
		const float Light = FMath::Max(NightK, DuskK);
		// (the near look's share here: the yard's glows and the window are its own while it is on)
		const float Near = Area == TEXT("saro") ? NearK : 0.f;
		const FVector OffUE = S47Three::ToUE(Off);
		float WinFeed = 0.f;
		int32 Cards = 0;
		for (auto& Pair : Bowls)
		{
			FBowl& B = Pair.Value;
			UStaticMeshComponent* Head = Pair.Key.Get();
			// (review: a head gone, its far card with it at once; the entry itself goes at the next prune)
			if (!Head) { if (UStaticMeshComponent* P = B.Far.Get()) P->DestroyComponent(); B.Far.Reset(); B.FarMid.Reset(); B.FarKey = -1; continue; }
			const USpotLightComponent* L = B.FarLight.Get();
			const bool bFresh = L && Head && GFrameCounter - B.FarFrame <= 2;
			if (bFresh && B.FarYard < 0) B.FarYard = KindOf(L) == EKind::Yard ? 1 : 0;
			const float Feed = bFresh && B.FarYard > 0 ? FMath::Clamp(B.FarFeed, 0.f, 1.f) : 0.f;
			WinFeed = FMath::Max(WinFeed, Feed);
			const float Bright = Feed * FS47SaroHero::Amount() * Fade * (1.f - Near) * Light * FMath::Max(0.f, T.LensGlare);
			UStaticMeshComponent* C = B.Far.Get();
			if (!(Bright > .0004f)) { HideFar(C); continue; }
			if (!C)
			{
				if (bFarMissing) continue;
				C = FarCard(W, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow")), B.FarMid);
				if (!C) { bFarMissing = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: SARO far: the plane or the glow material did not load")); continue; }
				B.Far = C; B.FarKey = -1;
			}
			++Cards;
			// (where the near glare is: a hand toward the eye of the bowl; in the road's area at the station's place there)
			const FVector At = (B.Comp.IsValid() ? B.Comp->GetComponentLocation() : Head->GetComponentLocation()) + OffUE;
			const bool bWasShown = C->IsVisible();
			if (!bWasShown) C->SetVisibility(true);
			// (far out the card's angle hardly moves: turned every fourth frame once shown, as LAMPS-ALL's far cards are)
			if (!bWasShown || ((GFrameCounter + uint64(GetTypeHash(Head))) & 3) == 0)
			{
				const FVector ToEye = (EyeAt - At).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
				const FQuat Face = FRotationMatrix::MakeFromZX(ToEye, FVector::UpVector).ToQuat();
				const float Across = FMath::Max(FMath::Clamp(T.LensGlareSize, .3f, 8.f), FMath::Min(6.f, float(FVector::Dist(EyeAt, At)) * .01f * FMath::Clamp(T.GlareFar, 0.f, .2f)));
				C->SetWorldTransform(FTransform(Face, At + ToEye * 22.f, FVector(Across, Across, 1.f)));
			}
			const FLinearColor Lc = L->GetLightColor();
			const float Peak = FMath::Max3(Lc.R, Lc.G, Lc.B);
			const FLinearColor Tone = Peak > 1e-4f ? FLinearColor(Lc.R / Peak, Lc.G / Peak, Lc.B / Peak) : FLinearColor(1.f, .5f, .2f);
			const float Key = Bright * 1000 + Tone.G * 3 + Tone.B * 5;
			if (FMath::Abs(Key - B.FarKey) > .0005f) if (UMaterialInstanceDynamic* D = B.FarMid.Get())
			{
				B.FarKey = Key;
				D->SetVectorParameterValue(TEXT("Color"), FLinearColor(FMath::Lerp(Tone.R, 1.f, .3f), FMath::Lerp(Tone.G, 1.f, .3f), FMath::Lerp(Tone.B, 1.f, .3f)));
				D->SetScalarParameterValue(TEXT("Brightness"), Bright);
			}
		}
		// the lit window: as the near look (S47SaroHeroDress.cpp) goes out, faded in over the same 180 to 260 m, from the south only (the
		// wall's other side), by night as the near window (its NightK over .02; the dusk's own share is not asked there either)
		if (FarWin.Web.Get() != W)
		{
			for (UStaticMeshComponent* C : { FarWin.Pane.Get(), FarWin.Heart.Get() }) if (C) C->DestroyComponent();
			FarWin = FFarWin(); FarWin.Web = W;
		}
		const float Level = EyeSaro.Z > FarWinOut + .05 && NightK > .02f ? WinFeed * FMath::Clamp(T.Window, 0.f, 2.f) * Fade * (1.f - Near) : 0.f;
		const bool bWin = Level > .004f;
		if (!bWin) { HideFar(FarWin.Pane.Get()); HideFar(FarWin.Heart.Get()); }
		else
		{
			if (!FarWin.Pane.IsValid() && !bFarMissing)
			{
				FarWin.Pane = FarCard(W, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add")), FarWin.PaneMid);
				FarWin.Heart = FarCard(W, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow")), FarWin.HeartMid);
				FarWin.Key = -1; FarWin.Grow = -1; FarWin.Off = FVector(1e9);
				if (!FarWin.Pane.IsValid() || !FarWin.Heart.IsValid()) { bFarMissing = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: SARO far: the window's materials did not load")); }
			}
			UStaticMeshComponent* Pane = FarWin.Pane.Get();
			UStaticMeshComponent* Heart = FarWin.Heart.Get();
			if (Pane && Heart)
			{
				// (the pane in the opening as the near one; its soft glow just outside the wall, wider with the distance so the window
				// stays a lit point: 1.5 times the opening to 500 m, four times by 1.3 km)
				const float Grow = FMath::RoundToFloat(FMath::Clamp(float(DistXZ(EyeSaro, FVector(.4, 0, 10.8))) * .003f, 1.5f, 4.f) * 10.f) / 10.f;
				if (Grow != FarWin.Grow || !Off.Equals(FarWin.Off))
				{
					FarWin.Grow = Grow; FarWin.Off = Off;
					// (the plane's face, its +Z, to the south: Three +z is the engine's +Y)
					const FQuat Face = FRotationMatrix::MakeFromXZ(FVector::XAxisVector, FVector::YAxisVector).ToQuat();
					const double Mx = (FarWinL + FarWinR) / 2, My = (FarWinB + FarWinT) / 2;
					Pane->SetWorldTransform(FTransform(Face, S47Three::ToUE(FVector(Mx, My, FarWinPane) + Off), FVector(FarWinR - FarWinL, FarWinT - FarWinB, 1)));
					Heart->SetWorldTransform(FTransform(Face, S47Three::ToUE(FVector(Mx, My, FarWinOut + .15) + Off), FVector((FarWinR - FarWinL) * Grow, (FarWinT - FarWinB) * Grow, 1)));
				}
				if (!Pane->IsVisible()) Pane->SetVisibility(true);
				if (!Heart->IsVisible()) Heart->SetVisibility(true);
				const float Key = Level * 100 + T.WindowPane * 7 + T.WindowCard * 13 + T.FarWindow * 17;
				if (FMath::Abs(Key - FarWin.Key) > .002f)
				{
					FarWin.Key = Key;
					// (as the near window: a tungsten room behind dusty glass)
					if (UMaterialInstanceDynamic* D = FarWin.PaneMid.Get()) { D->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .48f, .15f)); D->SetScalarParameterValue(TEXT("Brightness"), Level * FMath::Max(0.f, T.WindowPane)); }
					if (UMaterialInstanceDynamic* D = FarWin.HeartMid.Get()) { D->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .58f, .24f)); D->SetScalarParameterValue(TEXT("Brightness"), Level * FMath::Max(0.f, T.WindowCard) * FMath::Clamp(T.FarWindow, 0.f, 2.f)); }
				}
			}
		}
		if ((Cards > 0 || bWin) && FarSaidArea != Area)
		{
			FarSaidArea = Area;
			UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO far in %s: %d lens glare cards, window %d, the eye %.0f m from the yard"), *FarSaidArea, Cards, bWin ? 1 : 0, DistXZ(EyeSaro, FVector(5, 0, 0)));
		}
	}
}

const FS47SaroHero::FTable& FS47SaroHero::Table()
{
	// (integration review 1 Dec, perf: the dev string parsed once a frame, not on every call; StreetHead and Bowl ask it per head)
	static FTable Cached;
	static uint64 CachedFrame = TNumericLimits<uint64>::Max();
	if (CachedFrame != GFrameCounter) { CachedFrame = GFrameCounter; Cached = TableParsed(); }
	return Cached;
}

FS47SaroHero::FTable FS47SaroHero::TableParsed()
{
	FTable T;
	const FString Dev = SSH::CvDev.GetValueOnGameThread();
	if (Dev.IsEmpty()) return SSH::Finish(T);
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
		S47_HERO_KEY(WetDark) S47_HERO_KEY(WalkRough) S47_HERO_KEY(PuddleRough) S47_HERO_KEY(PuddleTone) S47_HERO_KEY(Puddles) S47_HERO_KEY(WetRough) S47_HERO_KEY(PuddleMix) S47_HERO_KEY(PuddleSize) S47_HERO_KEY(Walls) S47_HERO_KEY(WallTile) S47_HERO_KEY(Lanes) S47_HERO_KEY(LaneTint) S47_HERO_KEY(HeadLens) S47_HERO_KEY(HeadHalo) S47_HERO_KEY(HeadHaloSize) S47_HERO_KEY(HeadSource) S47_HERO_KEY(HeadLength) S47_HERO_KEY(HeadBowl) S47_HERO_KEY(HeadBowlSize) S47_HERO_KEY(HeadBowlDrop) S47_HERO_KEY(WearWet) S47_HERO_KEY(SlabRough) S47_HERO_KEY(StreakShare) S47_HERO_KEY(StreakSpec) S47_HERO_KEY(StreakReach)
		S47_HERO_KEY(Window) S47_HERO_KEY(WindowPane) S47_HERO_KEY(WindowCard) S47_HERO_KEY(WindowSpill) S47_HERO_KEY(SandShade) S47_HERO_KEY(SandWet) S47_HERO_KEY(SandRough) S47_HERO_KEY(EdgeDust) S47_HERO_KEY(EdgeSize) S47_HERO_KEY(EdgeStep) S47_HERO_KEY(DustTone) S47_HERO_KEY(EdgeStones) S47_HERO_KEY(Props)
		S47_HERO_KEY(Ramp) S47_HERO_KEY(RampLift) S47_HERO_KEY(RampDark) S47_HERO_KEY(RampRough) S47_HERO_KEY(RampPatch) S47_HERO_KEY(RampDust) S47_HERO_KEY(Ochre) S47_HERO_KEY(OchreTone) S47_HERO_KEY(OchreShade) S47_HERO_KEY(OchreNight) S47_HERO_KEY(OchreVary) S47_HERO_KEY(RampStains) S47_HERO_KEY(RampBank) S47_HERO_KEY(Shrubs) S47_HERO_KEY(ShrubShade) S47_HERO_KEY(Grit) S47_HERO_KEY(Roof) S47_HERO_KEY(RampPool) S47_HERO_KEY(RampPoolCone) S47_HERO_KEY(RampPoolReach)
		S47_HERO_KEY(WallTight) S47_HERO_KEY(WallWarm) S47_HERO_KEY(WallAir) S47_HERO_KEY(WallTrim) S47_HERO_KEY(AnnexWash) S47_HERO_KEY(AnnexFill) S47_HERO_KEY(FarCalm) S47_HERO_KEY(PaintDim) S47_HERO_KEY(PaintGrey) S47_HERO_KEY(DuskSoft) S47_HERO_KEY(DuskRay) S47_HERO_KEY(DuskDay) S47_HERO_KEY(RampSoil) S47_HERO_KEY(RampSoilTone) S47_HERO_KEY(LaneTrim) S47_HERO_KEY(AnnexEast) S47_HERO_KEY(WallDown)
		S47_HERO_KEY(AirCone) S47_HERO_KEY(AirBack) S47_HERO_KEY(AirConeAngle) S47_HERO_KEY(AirConeReach) S47_HERO_KEY(AirEven) S47_HERO_KEY(LensHalo) S47_HERO_KEY(LensHaloReach) S47_HERO_KEY(Gloss)
		S47_HERO_KEY(AirConeTrim) S47_HERO_KEY(AirWisps) S47_HERO_KEY(AirWispDense) S47_HERO_KEY(AirSkirt) S47_HERO_KEY(AirMotes) S47_HERO_KEY(GroundPool) S47_HERO_KEY(GroundPoolCone) S47_HERO_KEY(WallRelief) S47_HERO_KEY(WallStain) S47_HERO_KEY(WallFoot) S47_HERO_KEY(RampTracks) S47_HERO_KEY(RampWetPatch) S47_HERO_KEY(RampDry) S47_HERO_KEY(SoilTex) S47_HERO_KEY(SoilLump) S47_HERO_KEY(SoilStones) S47_HERO_KEY(FillWalls) S47_HERO_KEY(GenDim)
		S47_HERO_KEY(AirSoft) S47_HERO_KEY(PocketTrim) S47_HERO_KEY(GlowCone) S47_HERO_KEY(GlowConeLong) S47_HERO_KEY(LensGlare) S47_HERO_KEY(LensGlareSize) S47_HERO_KEY(Mist) S47_HERO_KEY(MistDense) S47_HERO_KEY(MistHigh) S47_HERO_KEY(MistLit) S47_HERO_KEY(WallStreak) S47_HERO_KEY(TrackMud) S47_HERO_KEY(LowFill) S47_HERO_KEY(LedgeDim) S47_HERO_KEY(DuskSky) S47_HERO_KEY(NightSky) S47_HERO_KEY(DuskGround) S47_HERO_KEY(Fore) S47_HERO_KEY(EdgeBreak) S47_HERO_KEY(TruckTrim) S47_HERO_KEY(SkyWall) S47_HERO_KEY(GlareFar)
		S47_HERO_KEY(FarReach) S47_HERO_KEY(FarWindow)
#undef S47_HERO_KEY
	}
	return SSH::Finish(T);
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

void FS47SaroHero::Step(AS47Web* W, double Daylight, const FVector& WalkerEyeUE)
{
	UWorld* World = W ? W->GetWorld() : nullptr;
	if (!World) return;
	const float On = Amount();
	// SARO-FAR-20261201: the view's own camera while it is not the walker (the title camera looks at the yard from the highway while
	// the walker stands at the spawn inside the operations room); the walker's eye as before otherwise, and at s47.look.SaroFar 0
	// (review: only a camera actor that is not the controller's pawn and has moved within the last second; the title camera drifts all
	// the time. Anything else, or a camera left behind still, gives the walker's eye.)
	FVector EyeUE = WalkerEyeUE;
	if (SSH::FarWanted())
		if (const APlayerController* PC = World->GetFirstPlayerController())
			if (const ACameraActor* Cam = Cast<ACameraActor>(PC->GetViewTarget()); Cam && static_cast<const AActor*>(Cam) != static_cast<const AActor*>(PC->GetPawn()))
			{
				const double NowS = FPlatformTime::Seconds();
				const FVector At = Cam->GetActorLocation();
				if (SSH::CamSeen.Get() != Cam || !At.Equals(SSH::CamAt, .01)) { SSH::CamSeen = Cam; SSH::CamAt = At; SSH::CamMovedAt = NowS; }
				if (NowS - SSH::CamMovedAt <= 1.0 && NowS >= SSH::CamMovedAt) EyeUE = At;
			}
	// the same night as the fog pockets (in as the dusk deepens, whole by full dark)
	SSH::NightK = 1.f - float(SSH::Smooth(.05, .45, FMath::Clamp(Daylight, 0.0, 1.0)));
	const FVector Eye = S47Three::ToThree(EyeUE);
	SSH::EyeAt = EyeUE;
	{
		const double Day = FMath::Clamp(Daylight, 0.0, 1.0);
		SSH::DuskK = float(SSH::Smooth(.02, .08, Day) * (1.0 - SSH::Smooth(.25, .5, Day)));
	}
	// (only in SARO's own area: the other areas' ground may lie at the same coordinates)
	const bool bSaro = W->Area() == TEXT("saro");
	SSH::NearK = bSaro ? 1.f - float(SSH::Smooth(180, 260, SSH::CvNearXZ.GetValueOnGameThread() != 0 ? SSH::DistXZ(Eye, FVector(5, 0, 0)) : FVector::Dist2D(Eye, FVector(5, 0, 0)))) : 0.f;
	// a new web world or another area: the lamps and bowls of destroyed lamps let go
	if (SSH::SeenWeb.Get() != W || SSH::SeenArea != W->Area())
	{
		SSH::SeenWeb = W; SSH::SeenArea = W->Area();
		for (auto It = SSH::Bowls.CreateIterator(); It; ++It) if (!It->Key.IsValid())
		{
			if (UStaticMeshComponent* C = It->Value.Comp.Get()) C->DestroyComponent();
			if (UPointLightComponent* P = It->Value.Streak.Get()) P->DestroyComponent();
			if (USpotLightComponent* P = It->Value.Pool.Get()) P->DestroyComponent();
			if (USpotLightComponent* P = It->Value.Air.Get()) P->DestroyComponent();
			if (UPointLightComponent* P = It->Value.Halo.Get()) P->DestroyComponent();
			It->Value.Drop();
			It.RemoveCurrent();
		}
		for (auto It = SSH::Built.CreateIterator(); It; ++It) if (!It->Key.IsValid()) It.RemoveCurrent();
		SSH::PruneOthers(); // (LAMPS-ALL-20261201: the other heads' bowls and glows the same way)
	}
	// LAMPS-ALL-20261201: a head built again within the area (its old one destroyed) leaves no bowl or cards behind: looked over every 2 s
	if (const double NowS = FPlatformTime::Seconds(); NowS - SSH::PrunedAt >= 2.0 || NowS < SSH::PrunedAt) { SSH::PrunedAt = NowS; SSH::PruneOthers(); }
	const S47Weather::FLive& L = S47Weather::Live();
	SSH::WetK = FMath::Max(L.bOn ? float(FMath::Clamp(L.Wet, 0.0, 1.0)) : 0.f, ForcedWet());
	// the yard's air from close by while the pockets are drawn (the engine's 10 m would keep the pocket one stands in away)
	const bool bHoldStart = On > 0 && SSH::NightK > .01f && SSH::NearK > 0 && Table().Pocket > 0;
	static IConsoleVariable* StartCv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LocalFogVolume.GlobalStartDistance"));
	if (S47Atmos::StartOwnerOn())
	{
		if (bHoldStart) S47Atmos::ClaimStart(TEXT("SARO yard"), FMath::Max(100.f, Table().StartCm));
		else S47Atmos::ReleaseStart(TEXT("SARO yard"));
	}
	else if (IConsoleVariable* Start = StartCv)
	{
		if (bHoldStart)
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
	// round 8: the dusk's long shadows soft (the utility pole's hard L across the hero frame). The sun's and the glow's source angle
	// is raised in S47Lighting by DuskSoft(); the virtual shadow maps' rays are held longer here while it is, or the penumbra is cut.
	{
		const FTable& TD = Table();
		const float Day = float(FMath::Clamp(Daylight, 0.0, 1.0));
		const float DuskK = On * SSH::NearK * float(SSH::Smooth(.004, .05, Day)) * (1.f - float(SSH::Smooth(FMath::Max(.05f, TD.DuskDay - .3f), FMath::Max(.06f, TD.DuskDay), Day)));
		// (in quarter degrees: the lights' source angle, and with it their shadow cache, changes in steps and not every frame of the fade)
		SSH::DuskSoftNow = FMath::RoundToFloat(FMath::Clamp(TD.DuskSoft, 0.f, 20.f) * DuskK * 4.f) / 4.f;
		static IConsoleVariable* RayCv=nullptr; if(!RayCv)RayCv=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.SMRT.RayLengthScaleDirectional")); // PLAY-1127-D: once, not every frame
		if (IConsoleVariable* Ray = RayCv)
		{
			const bool bHold = SSH::DuskSoftNow > .6f && TD.DuskRay > 0;
			if (bHold)
			{
				if (SSH::HeldRay < 0) SSH::RayWas = Ray->GetFloat();
				const float Want = SSH::RayWas * FMath::Clamp(TD.DuskRay, 1.f, 8.f);
				if (!FMath::IsNearlyEqual(Ray->GetFloat(), Want, .01f)) Ray->Set(Want, ECVF_SetByGameOverride);
				SSH::HeldRay = Want;
			}
			else if (SSH::HeldRay > 0)
			{
				if (FMath::IsNearlyEqual(Ray->GetFloat(), SSH::HeldRay, .01f)) Ray->Set(SSH::RayWas, ECVF_SetByGameOverride);
				SSH::HeldRay = -1;
			}
		}
		static float SaidDay = -1.f;
		if (On > 0 && SSH::NearK > 0 && FMath::Abs(Day - SaidDay) > .05f) { SaidDay = Day; UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero daylight %.3f, night %.2f, dusk soft %.1f degrees"), Day, SSH::NightK, SSH::DuskSoftNow); }
	}
	SSH::StepMist(W, bSaro && On > 0, Table());
	SSH::StepLanes(W, On > .5f && SSH::NearK > 0 && Table().Lanes > 0, Table());
	// (SARO-FAR-20261201: in SARO's area the walls keep the block skin past 260 m: seen from the highway as up close, and the world's
	// meshes are not searched again at each 260 m crossing; with s47.look.SaroFar 0 within 260 m only, as before)
	{
		// (review: SARO's area only: in the road's and the diner's the station is hidden and the skin there would only cost a search)
		const bool bFarWalls = SSH::FarWanted() && bSaro;
		SSH::StepWalls(W, On > .5f && (SSH::NearK > 0 || bFarWalls) ? FMath::Clamp(FMath::RoundToInt(Table().Walls), 0, 2) : 0, Table());
	}
	SSH::StepWallRelief(Table());
	SSH::StepWetGround(W, On * SSH::WetK * (SSH::NearK > 0 ? 1.f : 0.f), Table(), On > 0 && bSaro);
	{
		// (two frames without a wall pack written: they are gone or out)
		const float Cd = GFrameCounter - SSH::WallCdFrame > 2 ? 0.f : FMath::Max(SSH::WallCdNow, SSH::WallCdLast);
		Dress(W, On > .5f && SSH::NearK > 0 && bSaro, SSH::NightK, On * SSH::WetK, SSH::WallCdPeak > 0 ? FMath::Clamp(Cd / SSH::WallCdPeak, 0.f, 1.f) : 0.f, SSH::WallCdPeak, Eye, Table());
	}
	SSH::StepFar(W, Eye, Table());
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
		// (SARO-LIGHT-20261203: the cone's inner angle and the source as built, not as s47.look.SaroLight has them, when the hero look comes on later)
		B->Reach = L->AttenuationRadius; B->Outer = FS47SaroLight::Built(L, FS47SaroLight::EBuilt::Outer, L->OuterConeAngle); B->Length = L->SourceLength;
		B->Inner = FS47SaroLight::Built(L, FS47SaroLight::EBuilt::Inner, L->InnerConeAngle);
		B->Source = FS47SaroLight::Built(L, FS47SaroLight::EBuilt::Source, L->SourceRadius);
		B->Soft = FS47SaroLight::Built(L, FS47SaroLight::EBuilt::Soft, L->SoftSourceRadius);
		B->Rot = L->GetComponentQuat();
	}
	const FTable& T = Table();
	float Gain = 1, Reach = 1, Cone = 1;
	FLinearColor Tint = Colour;
	const float Peak = FMath::Max3(Colour.R, Colour.G, Colour.B);
	switch (Kind)
	{
	// (the lane's own head, Yard04 at the pad's south edge, throws as a cobra head does, so its light lies down the wet lane; the three
	// between the buildings keep their built cone: four wide shadowed cones cost 1.2 ms at 1440p, one costs a quarter of that)
	case SSH::EKind::Yard: Gain = T.YardGain; if (L->GetName().EndsWith(TEXT("Yard04"))) { Reach = T.YardReach; Cone = T.YardCone; Gain *= 1.f - FMath::Clamp(T.LaneTrim, 0.f, .9f); } else Reach = 1.25f; break;
	case SSH::EKind::Highway: Gain = T.HighwayGain; break;
	// a wall pack: a warm incandescent-white work light ("varmt arbeidslys", FARGEDESIGN #E1AF69), strong enough to draw its wall
	// (round 8: tighter, deeper in colour, less of it in the air: the cone read wide and pale, a veil over the wall it should draw)
	case SSH::EKind::Wall: Gain = T.WallGain * (1.f - FMath::Clamp(T.WallTrim, 0.f, .9f)); Reach = T.WallReach; Cone = 1.f - FMath::Clamp(T.WallTight, 0.f, .5f);
		Tint = FMath::Lerp(FLinearColor(1.f, .62f, .27f), FLinearColor(1.f, .40f, .10f), FMath::Clamp(T.WallWarm, 0.f, 1.f)) * Peak; break;
	// a door lamp: a fluorescent tube's green-white (the station's own tubes; not the cold white of the sky's search light)
	case SSH::EKind::Door: Gain = T.DoorGain; Reach = T.DoorReach; Tint = FLinearColor(.80f, 1.f, .62f) * Peak; break;
	default: break;
	}
	Candela *= FMath::Lerp(1.f, FMath::Max(0.f, Gain), On);
	if (Kind == SSH::EKind::Wall)
	{
		if (SSH::WallCdFrame != GFrameCounter) { SSH::WallCdFrame = GFrameCounter; SSH::WallCdLast = SSH::WallCdNow; SSH::WallCdNow = 0.f; }
		const float GainNow = FMath::Lerp(1.f, FMath::Max(0.f, Gain), On);
		if (GainNow != SSH::WallCdGain) { SSH::WallCdGain = GainNow; SSH::WallCdPeak = 0.f; }
		SSH::WallCdNow = FMath::Max(SSH::WallCdNow, Candela);
		SSH::WallCdPeak = FMath::Max(SSH::WallCdPeak, Candela);
	}
	Colour = FMath::Lerp(Colour, Tint, On);
	const float Down = Kind == SSH::EKind::Wall ? FMath::Clamp(T.WallDown, 0.f, 1.f) * On : 0.f;
	const float K = On * 1000.f + Reach + Cone * 10.f + T.Bounce * 100.f + T.HeadSource * .37f + T.HeadLength * .011f + Down * 5.3f;
	if (B->K != K)
	{
		B->K = K;
		L->SetAttenuationRadius(B->Reach * FMath::Lerp(1.f, FMath::Clamp(Reach, .25f, 4.f), On));
		const float C = FMath::Lerp(1.f, FMath::Clamp(Cone, .5f, 1.3f), On);
		if (Kind == SSH::EKind::Yard || Kind == SSH::EKind::Highway)
		{
			// the source as wide as the lens (a cobra head's bowl is some 50 by 28 cm)
			L->SetSourceRadius(FMath::Lerp(B->Source, FMath::Max(B->Source, T.HeadSource), On));
			L->SetSoftSourceRadius(FMath::Lerp(B->Soft, FMath::Max(B->Soft, T.HeadSource * 1.5f), On));
			L->SetSourceLength(FMath::Lerp(B->Length, FMath::Max(B->Length, T.HeadLength), On));
		}
		L->SetOuterConeAngle(FMath::Min(80.f, B->Outer * C)); L->SetInnerConeAngle(FMath::Min(70.f, B->Inner * C));
		if (Kind == SSH::EKind::Wall)
		{
			// round 8: a wall pack throws down its wall. As built the cone leaves the lens 31 degrees under the horizontal, out into
			// the yard, and the wall under the pack had the lamp only through the air; turned toward straight down, the cone's edge
			// lies on the blocks as a scallop under the housing and its pool at the wall's foot.
			const FVector Was = B->Rot.GetForwardVector();
			const FVector Aim = FMath::Lerp(Was, FVector(0, 0, -1), Down).GetSafeNormal(UE_SMALL_NUMBER, Was);
			const FQuat Want = Down > 0 ? Aim.Rotation().Quaternion() : B->Rot;
			if (!L->GetComponentQuat().Equals(Want, 1e-4f)) L->SetWorldRotation(Want);
		}

	}
}

float FS47SaroHero::PocketBase(const TCHAR* Spec)
{
	if (!Spec || FCString::Strcmp(Spec, TEXT("yard")) != 0) return 0.f;
	return Amount() * FMath::Clamp(Table().Pocket, 0.f, 2.f) * (1.f - FMath::Clamp(Table().PocketTrim, 0.f, 1.f)) * SSH::NearK;
}

float FS47SaroHero::PocketFalloff(const TCHAR* Spec)
{
	if (!Spec || FCString::Strcmp(Spec, TEXT("yard")) != 0) return 1.f;
	return FMath::Lerp(1.f, 1.f - .75f * FMath::Clamp(Table().AirEven, 0.f, 1.f), Amount() * SSH::NearK);
}

float FS47SaroHero::Bounce(const USpotLightComponent* L)
{
	const float On = Amount();
	if (!L || !(On > 0) || SSH::KindOf(L) == SSH::EKind::None || SSH::KindOf(L) == SSH::EKind::Highway) return 1.f;
	return FMath::Lerp(1.f, FMath::Clamp(Table().Bounce, 0.f, 8.f), On);
}

float FS47SaroHero::HeadLens(const USpotLightComponent* L)
{
	const float On = Amount();
	if (!L || !(On > 0)) return 1.f;
	const SSH::EKind Kind = SSH::KindOf(L);
	if (Kind != SSH::EKind::Yard && Kind != SSH::EKind::Highway) return 1.f;
	return FMath::Lerp(1.f, FMath::Clamp(Table().HeadLens, 0.f, 400.f), On);
}

float FS47SaroHero::DuskSoft() { return SSH::DuskSoftNow; }
float FS47SaroHero::Dusk() { return SSH::DuskK; }
float FS47SaroHero::LampAir(const ULightComponent* L)
{
	// (a wall pack's scattering is written every frame by S47Lighting through S47LampLift::Scatter: the factor is applied there)
	const USpotLightComponent* S = Cast<USpotLightComponent>(L);
	const float On = Amount();
	if (!S || !(On > 0) || SSH::KindOf(S) != SSH::EKind::Wall) return 1.f;
	return FMath::Lerp(1.f, 1.f - FMath::Clamp(Table().WallAir, 0.f, 1.f), On);
}
bool FS47SaroHero::LiftAir(const ULocalLightComponent* L)
{
	const USpotLightComponent* S = Cast<USpotLightComponent>(L);
	if (!S) return true;
	const float On = Amount();
	// integration review (1 Dec, s47.look.LampsAllNoPocket): a head with its LAMPS-ALL cone of glows lit has no pocket as well
	bool bCone = false;
	if (On > 0 && SSH::CvAllNoPocket.GetValueOnGameThread() != 0)
		if (const SSH::FConeLit* C = SSH::ConeLit.Find(TWeakObjectPtr<const ULocalLightComponent>(L))) bCone = ConeHeld(C->LitAt, FPlatformTime::Seconds(), C->StepS);
	const bool bHighway = On > 0 && SSH::NearK > 0 && SSH::KindOf(S) == SSH::EKind::Highway; // (KindOf only when it can matter, as before)
	return LiftAirFor(On, bCone, SSH::NearK, bHighway, bHighway ? Table().FarCalm : 0.f);
}
bool FS47SaroHero::ConeHeld(double LitAt, double NowS, double StepS)
{
	const double Hold = FMath::Max(.5, 2. * FMath::Clamp(FMath::IsFinite(StepS) ? StepS : 0., 0., 10.));
	return LitAt >= 0 && FMath::IsFinite(NowS) && NowS >= LitAt && NowS - LitAt <= Hold;
}
bool FS47SaroHero::LiftAirFor(float On, bool bConeHeld, float NearK, bool bHighway, float FarCalm)
{
	if (!(On > 0)) return true;
	if (bConeHeld) return false;
	if (!(NearK > 0) || !bHighway) return true;
	return !(FarCalm > 0);
}
float FS47SaroHero::HeadHalo() { return FMath::Lerp(1.f, FMath::Clamp(Table().HeadHalo, 0.f, 30.f), Amount() * SSH::NearK); }
float FS47SaroHero::HeadHaloSize() { return FMath::Lerp(1.f, FMath::Clamp(Table().HeadHaloSize, .2f, 3.f), Amount() * SSH::NearK); }
float FS47SaroHero::HeadGlint() { return Table().HeadLens > 1.f ? 1.f - Amount() : 1.f; }

// LAMPS-ALL-20261201 (Tom 1 Dec: «la ALLE gatelys gi samme look som ved SARO»): the other cobra heads as SARO's yard heads
bool FS47SaroHero::AllOn() { return SSH::AllWanted(); }
bool FS47SaroHero::FarOn() { return SSH::FarWanted(); }
void FS47SaroHero::FarFeed(const UStaticMeshComponent* Head, const USpotLightComponent* L, float Feed)
{
	SSH::FBowl* B = Head ? SSH::Bowls.Find(TWeakObjectPtr<UStaticMeshComponent>(const_cast<UStaticMeshComponent*>(Head))) : nullptr;
	if (!B) return;
	B->FarFeed = FMath::IsFinite(Feed) ? Feed : 0.f; B->FarFrame = GFrameCounter;
	if (B->FarLight.Get() != L) { B->FarLight = L; B->FarYard = -1; }
}
float FS47SaroHero::HeadHaloAt(const UStaticMeshComponent* Head)
{
	const float* Share = Head ? SSH::AllNear.Find(TWeakObjectPtr<const UStaticMeshComponent>(Head)) : nullptr;
	if (!Share || !SSH::AllWanted()) return HeadHalo();
	return FMath::Lerp(1.f, FMath::Clamp(Table().HeadHalo, 0.f, 30.f), Amount() * FMath::Max(SSH::NearK, FMath::Clamp(*Share, 0.f, 1.f)));
}
float FS47SaroHero::HeadHaloSizeAt(const UStaticMeshComponent* Head)
{
	const float* Share = Head ? SSH::AllNear.Find(TWeakObjectPtr<const UStaticMeshComponent>(Head)) : nullptr;
	if (!Share || !SSH::AllWanted()) return HeadHaloSize();
	return FMath::Lerp(1.f, FMath::Clamp(Table().HeadHaloSize, .2f, 3.f), Amount() * FMath::Max(SSH::NearK, FMath::Clamp(*Share, 0.f, 1.f)));
}
namespace S47SaroHeroLocal
{
	// LAMPS-ALL2-20261201: one head's cone of glows (StreetHead's heads, and the highway's in SARO's set under Bowl's own bowl): the nearest
	// LampsAllMax heads within LampsAllReach (the cut from the frame before; a head that has its cone keeps it 5 % further, so two heads
	// near the cut do not trade it every frame), its fade over the reach's last fifth, its share for its halo (HeadHaloAt); a head over
	// CardsEveryFrameM away turns its cards to the eye every fourth frame only. BowlComp: where the light leaves (the bowl).
	void StepCone(AS47Web* W, FBowl& B, const UStaticMeshComponent* Head, const USpotLightComponent* L, float K, const UStaticMeshComponent* BowlComp, const FS47SaroHero::FTable& T, bool bWant)
	{
		// (review: the cut from every lit head's last distance, kept while it was seen within the last half second, so a caller that does
		// not step every frame (the farm's, the cemetery's) neither drops out of the count nor makes the cap swing)
		const double NowS = FPlatformTime::Seconds();
		if (AllFrame != GFrameCounter)
		{
			AllFrame = GFrameCounter;
			const int32 MaxHeads = FMath::Clamp(CvAllMax.GetValueOnGameThread(), 0, 64);
			AllDists.Reset();
			for (auto It = AllSeen.CreateIterator(); It; ++It)
			{
				if (!It->Key.IsValid() || NowS - It->Value.Value > .5 || NowS < It->Value.Value) { It.RemoveCurrent(); continue; }
				AllDists.Add(It->Value.Key);
			}
			AllDists.Sort();
			AllCut = MaxHeads <= 0 ? -1.f : AllDists.Num() > MaxHeads ? AllDists[MaxHeads - 1] : TNumericLimits<float>::Max();
		}
		const float Reach = FMath::Max(10.f, CvAllReach.GetValueOnGameThread());
		const float Dist = float(FVector::Dist(EyeAt, Head->GetComponentLocation()) / 100.0);
		const bool bLit = bWant && W && L && K > 0 && Head->IsVisible() && BowlComp && BowlComp->IsVisible();
		const TWeakObjectPtr<const UStaticMeshComponent> Key(Head);
		if (bLit && Dist < Reach) AllSeen.Add(Key, TPair<float, double>(Dist, NowS)); else AllSeen.Remove(Key);
		const bool bHad = AllNear.Contains(Key);
		const bool bIn = AllCut >= TNumericLimits<float>::Max() || Dist <= AllCut * (bHad ? 1.05f : 1.f);
		const float NearShare = bLit && bIn ? 1.f - float(Smooth(Reach * .8, Reach, Dist)) : 0.f;
		if (NearShare > 0) AllNear.FindOrAdd(Key) = NearShare; else if (bHad) AllNear.Remove(Key);
		if (L)
		{
			FConeLit& C = ConeLit.FindOrAdd(TWeakObjectPtr<const ULocalLightComponent>(L));
			C.StepS = C.LastStep >= 0 && NowS >= C.LastStep ? NowS - C.LastStep : 0.;
			C.LastStep = NowS;
			C.LitAt = NearShare > 0 ? NowS : -1.;
		}
		// (review: no lamp or no bowl to draw from: its cards put out, not left as they were)
		if (!W || !L || !BowlComp) { for (const TWeakObjectPtr<UStaticMeshComponent>& G : B.Glows) if (UStaticMeshComponent* Card = G.Get(); Card && Card->IsVisible()) Card->SetVisibility(false); return; }
		const float Feed = NearShare > 0 ? FMath::Clamp(K, 0.f, 1.f) : 0.f;
		bool bShown = false;
		for (const TWeakObjectPtr<UStaticMeshComponent>& G : B.Glows) if (const UStaticMeshComponent* Card = G.Get(); Card && Card->IsVisible()) { bShown = true; break; }
		if (Feed > 0 && bShown && Dist > CardsEveryFrameM && ((GFrameCounter + uint64(GetTypeHash(Head))) & 3) != 0) return;
		StepAir11(W, B, L, BowlComp->GetComponentLocation(), Feed, true, T, NearShare);
	}
}

bool FS47SaroHero::BowlShown(const UStaticMeshComponent* Head)
{
	const SSH::FBowl* B = Head ? SSH::Others.Find(TWeakObjectPtr<UStaticMeshComponent>(const_cast<UStaticMeshComponent*>(Head))) : nullptr;
	const UStaticMeshComponent* C = B ? B->Comp.Get() : nullptr;
	return C && C->IsVisible() && SSH::AllWanted();
}
void FS47SaroHero::StreetHead(AS47Web* W, UStaticMeshComponent* Head, const USpotLightComponent* L, const FLinearColor& Colour, float K, bool bSaroSet)
{
	if (!Head) return;
	// (LAMPS-ALL2: a lamp built outside AS47Web's own code (the farm's yard light, the cemetery's) hangs its head on the web: its owner)
	if (!W) W = Cast<AS47Web>(Head->GetOwner());
	if (!W) return;
	// (SARO's own heads that Bowl has are Bowl's alone: a head is never given a second bowl)
	if (SSH::Bowls.Contains(Head)) return;
	const bool bWant = bSaroSet ? SSH::SaroSetWanted() : SSH::AllWanted();
	const float Reach = FMath::Max(10.f, SSH::CvAllReach.GetValueOnGameThread());
	const float Dist = float(FVector::Dist(SSH::EyeAt, Head->GetComponentLocation()) / 100.0);
	SSH::FBowl* B = SSH::Others.Find(Head);
	if (!B)
	{
		// (made only for a lit head within the reach: the bowls' draws are capped with the cones')
		if (!bWant || !(K > 0) || Dist > Reach || SSH::bBowlMissing) return;
		UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
		if (!Sphere || !Unlit) { SSH::bBowlMissing = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: lamps all: the sphere or the unlit material did not load")); return; }
		B = &SSH::Others.Add(Head);
		// the bowl as Bowl makes it for SARO's heads (no streak, no pool, no air lights: those are the yard's own)
		UStaticMeshComponent* Shell = NewObject<UStaticMeshComponent>(W);
		Shell->SetMobility(EComponentMobility::Movable); Shell->SetStaticMesh(Sphere);
		UMaterialInstanceDynamic* Glass = UMaterialInstanceDynamic::Create(Unlit, Shell);
		Shell->SetMaterial(0, Glass);
		Shell->SetupAttachment(Head);
		Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision); Shell->SetCollisionResponseToAllChannels(ECR_Ignore);
		Shell->SetCastShadow(false); Shell->bAffectDistanceFieldLighting = false;
		Shell->SetVisibility(false); Shell->RegisterComponent();
		B->Comp = Shell; B->Mid = Glass;
		if (SSH::Others.Num() == 1) UE_LOG(LogS47SaroHero, Display, TEXT("S47: lamps all: the yard heads' look on the other cobra heads (first %s; bowl and cone within %.0f m, cone on at most %d)"), *Head->GetName(), SSH::CvAllReach.GetValueOnGameThread(), SSH::CvAllMax.GetValueOnGameThread());
	}
	const FTable& T = Table();
	// the bowl: shining with the lamp's feed within the reach (a shown one kept to 15 % beyond it, so it does not flicker at the edge;
	// beyond, the head is as before, its glint back)
	UStaticMeshComponent* C = B->Comp.Get();
	UMaterialInstanceDynamic* D = B->Mid.Get();
	if (C && D)
	{
		const bool bNear = Dist <= Reach * (C->IsVisible() ? 1.15f : 1.f);
		const float Level = bWant && bNear && Head->IsVisible() ? FMath::Max(0.f, K) * Amount() * FMath::Max(0.f, T.HeadBowl) : 0.f;
		const bool bShow = Level > .001f;
		if (C->IsVisible() != bShow) C->SetVisibility(bShow);
		if (bShow)
		{
			const float Shape = T.HeadBowlSize * 10 + T.HeadBowlDrop;
			if (Shape != B->Shape)
			{
				B->Shape = Shape;
				const float S = FMath::Clamp(T.HeadBowlSize, .5f, 2.f);
				C->SetRelativeLocation(S47Three::ToUE(FVector(.42, -.075 - .09 * (FMath::Clamp(T.HeadBowlDrop, 0.f, 2.f) - 1.f) * .5, 0)));
				C->SetRelativeScale3D(FVector(.50f * S, .28f * S, .18f * S * FMath::Clamp(T.HeadBowlDrop, .2f, 2.f)));
			}
			const float Peak = FMath::Max3(Colour.R, Colour.G, Colour.B);
			const FLinearColor Tone = Peak > 1e-4f ? FLinearColor(Colour.R / Peak, Colour.G / Peak, Colour.B / Peak) : FLinearColor(1.f, .376f, .084f);
			const FLinearColor Frost(FMath::Lerp(Tone.R, 1.f, .18f), FMath::Lerp(Tone.G, 1.f, .18f), FMath::Lerp(Tone.B, 1.f, .18f));
			if (FMath::Abs(Level - B->Level) > .01f * FMath::Max(1.f, Level) || !Frost.Equals(B->Colour, .002f))
			{
				B->Level = Level; B->Colour = Frost;
				D->SetVectorParameterValue(TEXT("Color"), Frost);
				D->SetScalarParameterValue(TEXT("Brightness"), Level);
			}
		}
		else B->Level = 0;
	}
	SSH::StepCone(W, *B, Head, L, K, C, T, bWant);
}

void FS47SaroHero::Bowl(AS47Web* W, UStaticMeshComponent* Head, const USpotLightComponent* L, const FLinearColor& Colour, float K)
{
	if (!W || !Head) return;
	const float On = Amount();
	SSH::FBowl* B = SSH::Bowls.Find(Head);
	if (!B)
	{
		if (!(On > 0)) return;
		if (SSH::bBowlMissing) return;
		// (a head gone without an area change: what hung under it on the web's root goes with it)
		for (auto It = SSH::Bowls.CreateIterator(); It; ++It) if (!It->Key.IsValid()) { It->Value.Drop(); It.RemoveCurrent(); }
		UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* Unlit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
		// (a failed load is not tried again every tick for every lamp)
		if (!Sphere || !Unlit) { SSH::bBowlMissing = true; UE_LOG(LogS47SaroHero, Warning, TEXT("S47: SARO hero bowls off: the sphere or the unlit material did not load")); return; }
		B = &SSH::Bowls.Add(Head);
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Sphere);
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Unlit, C);
		C->SetMaterial(0, D);
		C->SetupAttachment(Head);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false;
		C->SetVisibility(false); C->RegisterComponent();
		B->Comp = C; B->Mid = D;
		// the lamp's streak in wet ground: the spot's own highlight ends with its cone, so the tar between the pool and the eye had
		// nothing of the lamp in it. A shadowless point light at the bowl that is nearly all highlight (a few hundredths of the lamp's
		// light, its specular many times up) lays the long streak toward the eye; lit only while the ground is wet.
		UPointLightComponent* P = NewObject<UPointLightComponent>(W);
		P->SetMobility(EComponentMobility::Movable); P->SetupAttachment(C);
		P->SetIntensityUnits(ELightUnits::Candelas); P->bUseInverseSquaredFalloff = true;
		P->SetCastShadows(false); P->SetVolumetricScatteringIntensity(0.f); P->SetIndirectLightingIntensity(0.f);
		P->SetSourceRadius(12.f); P->SetVisibility(false); P->RegisterComponent();
		B->Streak = P;
		// round 7: the lane's own head (Yard04, at the pad's south edge) is aimed up the lane, so the truck ramp south of it lay
		// outside its cone, a dark slab under a burning lamp. A cobra head throws both ways: a shadowless cone from the same bowl,
		// down and to the south, lays the lamp's pool on the ramp and the ground at its foot.
		// round 9: the lamp's cone in the air and the glow round its lens. Both are air light only (a fiftieth of the lamp on the
		// ground, no highlight, no bounce), so the lamp's pool and the truck under it are as they were; the yard's heads alone.
		if (L && SSH::KindOf(L) == SSH::EKind::Yard)
		{
			USpotLightComponent* A = NewObject<USpotLightComponent>(W);
			A->SetMobility(EComponentMobility::Movable); A->SetupAttachment(C);
			A->SetIntensityUnits(ELightUnits::Candelas); A->bUseInverseSquaredFalloff = true;
			A->SetCastShadows(false); A->SetVolumetricScatteringIntensity(0.f); A->SetIndirectLightingIntensity(0.f); A->SetSpecularScale(0.f);
			A->SetSourceRadius(13.f); A->SetVisibility(false); A->RegisterComponent();
			A->SetUsingAbsoluteRotation(true); A->SetUsingAbsoluteScale(true);
			A->SetWorldRotation(FVector(0, 0, -1).Rotation());
			B->Air = A;
			UPointLightComponent* H = NewObject<UPointLightComponent>(W);
			H->SetMobility(EComponentMobility::Movable); H->SetupAttachment(C);
			H->SetIntensityUnits(ELightUnits::Candelas); H->bUseInverseSquaredFalloff = true;
			H->SetCastShadows(false); H->SetVolumetricScatteringIntensity(0.f); H->SetIndirectLightingIntensity(0.f); H->SetSpecularScale(0.f);
			H->SetSourceRadius(12.f); H->SetVisibility(false); H->RegisterComponent();
			B->Halo = H;
		}
		if (L && L->GetName().EndsWith(TEXT("Yard04")))
		{
			USpotLightComponent* S = NewObject<USpotLightComponent>(W);
			S->SetMobility(EComponentMobility::Movable); S->SetupAttachment(C);
			S->SetIntensityUnits(ELightUnits::Candelas); S->bUseInverseSquaredFalloff = true;
			S->SetCastShadows(false); S->SetVolumetricScatteringIntensity(0.f); S->SetIndirectLightingIntensity(0.f);
			S->SetSourceRadius(13.f); S->SetSoftSourceRadius(20.f); S->SetSpecularScale(.6f);
			S->SetVisibility(false); S->RegisterComponent();
			S->SetUsingAbsoluteRotation(true);
			S->SetWorldRotation(S47Three::DirToUE(FVector(0, -1, .62)).Rotation());
			B->Pool = S;
		}
	}
	// LAMPS-ALL2-20261201 (Tom 1 Dec: every lamp as SARO's street lamps): the highway's heads in SARO's set (no cone of their own here) get
	// the yard heads' cone of glows under this same bowl (s47.look.LampsAllSaroSet; 0 as before)
	if (B->HighwayHead < 0 && L) B->HighwayHead = SSH::KindOf(L) == SSH::EKind::Highway ? 1 : 0;
	if (B->HighwayHead > 0 && !B->Air.IsValid() && !B->Halo.IsValid())
		SSH::StepCone(W, *B, Head, L, Head->IsVisible() ? K : 0.f, B->Comp.Get(), Table(), SSH::SaroSetWanted());
	if (B->Air.IsValid() || B->Halo.IsValid())
	{
		const FTable& TA = Table();
		constexpr float Share = .02f; // (of the lamp's candela: what the two give the ground)
		// (the lane's head is trimmed for the truck's white nose under it: its cone in the air is as its neighbours')
		const bool bLane = L && L->GetName().EndsWith(TEXT("Yard04"));
		const float Untrim = bLane ? 1.f / FMath::Lerp(1.f, 1.f - FMath::Clamp(TA.LaneTrim, 0.f, .9f), On) : 1.f;
		const float Lamp = L && Head->IsVisible() && K > 0 ? L->Intensity * Untrim * On : 0.f;
		// round 10: the cone's wisps, skirt and motes, and the pool it lands in (the bowl's own place: the lamp's light leaves from there)
		if (L && B->Comp.IsValid()) SSH::StepAir10(W, *B, L, B->Comp->GetComponentLocation(), Lamp, L && Head->IsVisible() && K > 0 ? L->Intensity * On : 0.f, bLane, TA);
		if (L && B->Comp.IsValid()) SSH::StepAir11(W, *B, L, B->Comp->GetComponentLocation(), Head->IsVisible() && Lamp > .01f ? FMath::Clamp(K, 0.f, 1.f) : 0.f, bLane, TA, SSH::NearK);
		if (USpotLightComponent* A = B->Air.Get())
		{
			const float Air = FMath::Clamp(TA.AirCone, 0.f, 40.f) * (bLane ? 1.f : FMath::Clamp(TA.AirBack, 0.f, 8.f)) * (1.f - FMath::Clamp(TA.AirConeTrim, 0.f, 1.f)) * (1.f - FMath::Clamp(TA.AirSoft, 0.f, 1.f));
			const bool bLit = Lamp > .01f && Air > 0;
			if (A->IsVisible() != bLit) A->SetVisibility(bLit);
			const float Key = Lamp + Air * 977 + TA.AirConeAngle * 131 + TA.AirConeReach * 17;
			if (bLit && FMath::Abs(Key - B->AirKey) > .01f)
			{
				if (B->AirKey < 0) UE_LOG(LogS47SaroHero, Display, TEXT("S47: SARO hero air cone under %s: %.0f cd times %.2f in the air, %.0f degrees, %.0f m; lens halo %.2f"), *L->GetName(), Lamp, Air, TA.AirConeAngle, TA.AirConeReach, TA.LensHalo);
				B->AirKey = Key;
				A->SetIntensity(Lamp * Share); A->SetLightColor(L->GetLightColor()); A->SetVolumetricScatteringIntensity(Air / Share);
				const float Edge = FMath::Clamp(TA.AirConeAngle, 8.f, 70.f);
				A->SetOuterConeAngle(Edge); A->SetInnerConeAngle(Edge * (TA.AirConeTrim > 0 ? .08f : .3f)); // (a soft edge: the critic read the .55 cone as a card; round 10: softer still, its edge was a line beside the dish)
				A->SetAttenuationRadius(FMath::Clamp(TA.AirConeReach, 3.f, 30.f) * 100.f);
			}
		}
		if (UPointLightComponent* H = B->Halo.Get())
		{
			// (round 11: thinner with AirSoft too: the three heads behind the lane's stand before the dish, and their halos in the yard's air lay on it as one bright disc; the glare is drawn by StepAir11)
			const float Air = FMath::Clamp(TA.LensHalo, 0.f, 40.f) * (1.f - FMath::Clamp(TA.AirSoft, 0.f, 1.f));
			const bool bLit = Lamp > .01f && Air > 0;
			if (H->IsVisible() != bLit) H->SetVisibility(bLit);
			const float Key = Lamp + Air * 977 + TA.LensHaloReach * 17;
			if (bLit && FMath::Abs(Key - B->HaloKey) > .01f)
			{
				B->HaloKey = Key;
				H->SetIntensity(Lamp * Share); H->SetLightColor(L->GetLightColor()); H->SetVolumetricScatteringIntensity(Air / Share);
				H->SetAttenuationRadius(FMath::Clamp(TA.LensHaloReach, 1.f, 12.f) * 100.f);
			}
		}
	}
	if (USpotLightComponent* S = B->Pool.Get())
	{
		const FTable& TP = Table();
		const float Cd = L && Head->IsVisible() && K > 0 && TP.Ramp > 0 ? L->Intensity * FMath::Max(0.f, TP.RampPool) * On : 0.f;
		const bool bLit = Cd > .01f;
		if (S->IsVisible() != bLit) S->SetVisibility(bLit);
		const float Key = Cd + TP.RampPoolCone * 131 + TP.RampPoolReach * 17 + TP.MistLit * 57;
		if (bLit && FMath::Abs(Key - B->PoolKey) > .01f)
		{
			B->PoolKey = Key;
			S->SetVolumetricScatteringIntensity(FMath::Clamp(TP.MistLit, 0.f, 40.f)); // (round 11: the pool lights the mist over the ramp)
			S->SetIntensity(Cd); S->SetLightColor(L->GetLightColor());
			S->SetOuterConeAngle(FMath::Clamp(TP.RampPoolCone, 10.f, 80.f)); S->SetInnerConeAngle(FMath::Clamp(TP.RampPoolCone * .45f, 5.f, 70.f));
			S->SetAttenuationRadius(FMath::Clamp(TP.RampPoolReach, 4.f, 40.f) * 100.f);
		}
	}
	if (UPointLightComponent* P = B->Streak.Get())
	{
		const FTable& TS = Table();
		const float Wet = SSH::WetK * SSH::NightK * On;
		// (round 8: the highway's heads have no streak; theirs stood as an orange blob at the horizon)
		const bool bFar = L && TS.FarCalm > 0 && On > 0 && SSH::KindOf(L) != SSH::EKind::Yard;
		const float Cd = L && Head->IsVisible() && K > 0 && !bFar ? L->Intensity * FMath::Max(0.f, TS.StreakShare) * Wet : 0.f;
		const bool bLit = Cd > .01f && TS.StreakSpec > 0;
		if (P->IsVisible() != bLit) P->SetVisibility(bLit);
		const float Key = Cd + TS.StreakSpec * 1000 + TS.StreakReach * 31;
		if (bLit && FMath::Abs(Key - B->StreakKey) > .01f)
		{
			B->StreakKey = Key;
			P->SetIntensity(Cd); P->SetLightColor(L->GetLightColor()); P->SetSpecularScale(TS.StreakSpec);
			P->SetAttenuationRadius(FMath::Clamp(TS.StreakReach, 5.f, 80.f) * 100.f);
		}
	}
	UStaticMeshComponent* C = B->Comp.Get();
	UMaterialInstanceDynamic* D = B->Mid.Get();
	if (!C || !D) return;
	const FTable& T = Table();
	const float Level = On > 0 && Head->IsVisible() ? FMath::Max(0.f, K) * On * FMath::Max(0.f, T.HeadBowl) : 0.f;
	const bool bShow = Level > .001f;
	if (C->IsVisible() != bShow) C->SetVisibility(bShow);
	if (!bShow) { B->Level = 0; return; }
	// the authored refractor (ArtSource/StreetLamps/build_streetlamps.py): its rim's centre .42 m out along the head and .075 under the
	// pivot, half axes .25 by .14, .09 deep; an ellipsoid a little over that, its upper half inside the housing
	const float Shape = T.HeadBowlSize * 10 + T.HeadBowlDrop;
	if (Shape != B->Shape)
	{
		B->Shape = Shape;
		const float S = FMath::Clamp(T.HeadBowlSize, .5f, 2.f);
		C->SetRelativeLocation(S47Three::ToUE(FVector(.42, -.075 - .09 * (FMath::Clamp(T.HeadBowlDrop, 0.f, 2.f) - 1.f) * .5, 0)));
		// (the engine's sphere is 1 m across)
		C->SetRelativeScale3D(FVector(.50f * S, .28f * S, .18f * S * FMath::Clamp(T.HeadBowlDrop, .2f, 2.f)));
	}
	const float Peak = FMath::Max3(Colour.R, Colour.G, Colour.B);
	const FLinearColor Tone = Peak > 1e-4f ? FLinearColor(Colour.R / Peak, Colour.G / Peak, Colour.B / Peak) : FLinearColor(1.f, .376f, .084f);
	// (a sodium arc behind frosted prisms: the glass reads paler than the pool it throws)
	const FLinearColor Glass(FMath::Lerp(Tone.R, 1.f, .18f), FMath::Lerp(Tone.G, 1.f, .18f), FMath::Lerp(Tone.B, 1.f, .18f));
	if (FMath::Abs(Level - B->Level) > .01f * FMath::Max(1.f, Level) || !Glass.Equals(B->Colour, .002f))
	{
		B->Level = Level; B->Colour = Glass;
		D->SetVectorParameterValue(TEXT("Color"), Glass);
		D->SetScalarParameterValue(TEXT("Brightness"), Level);
	}
}
