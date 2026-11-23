#include "S47Megaplants.h"
// MEGAPLANTS-20261123: Tom's Megaplants from the editor's Fab plugin (S47Megaplants.h has what, where and why).
#include "S47Fab1123.h"
#include "S47FieldLife.h"
#include "S47Freeform.h"
#include "S47GroundCover.h"
#include "S47GroundEdits.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47Relief.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Animation/TransformProviderData.h"
#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"
#include "UObject/SoftObjectPath.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Megaplants, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47MegaplantsLocal
{
	using S47Megaplants::EPlant;
	using S47Megaplants::FFoot;
	using S47Megaplants::FSet;
	using S47Megaplants::FSpot;

	TAutoConsoleVariable<int32> CvLook(TEXT("s47.look.Megaplants"), 0,
		TEXT("MEGAPLANTS-20261123 (Tom's Megascans Megaplants from the editor's Fab plugin, USE_PLAN 3): 1 the greasewood among the creosote round the playa and the arroyo, dry reeds by the stock tank and the trough, Utah junipers on the range's foot and by the windmill (each where the build has it: looked up by name under /Game/Fab, /Game/Megascans and /Game/Licensed/Megaplants20261123); 0 (default, until the GPU cost is measured) as before, and nothing of it is loaded. At once, either way. Low graphics keep the old plants. -S47MegaplantsOff: not even looked up."),
		ECVF_Default);

	const TCHAR* const Roots[] = { TEXT("/Game/Fab"), TEXT("/Game/Megascans"), TEXT("/Game/Licensed/Megaplants20261123") };
	constexpr int32 NRoots = UE_ARRAY_COUNT(Roots);
	constexpr int32 NPlants = int32(EPlant::Count);
	constexpr int32 MaxVariants = 6;

	// Key: in the asset's name with its separators taken out, lower case; Word: or a word of it (or that word and an s). TargetCm: the
	// size at a scale of 1: always for the greasewood (it stands in the creosote's copies, whose models are 1.1-1.6 m at 1), for the
	// others only when the scan is outside MinCm-MaxCm (a scan in other units). CullM: drawn to this far.
	struct FMpDef { const TCHAR* Title; const TCHAR* Key; const TCHAR* Word; double TargetCm, MinCm, MaxCm; bool bAlwaysScale; double CullM; };
	const FMpDef Defs[] = {
		{ TEXT("Greasewood"), TEXT("greasewood"), nullptr, 140, 0, 0, true, S47Megaplants::GreaseReachM + 12 },
		{ TEXT("Dry Common Reed"), TEXT("commonreed"), TEXT("reed"), 260, 80, 450, false, 220 },
		{ TEXT("Utah Juniper"), TEXT("juniper"), nullptr, 450, 150, 1000, false, 1500 },
	};
	static_assert(UE_ARRAY_COUNT(Defs) == NPlants, "one row per plant");
	// A part of a plant, not a plant: a Megaplant's branches and leaves (Shrub_Greasewood_01_Branches), a Nanite assembly's parts, cards.
	const TCHAR* const PartWords[] = { TEXT("branch"), TEXT("branches"), TEXT("leaf"), TEXT("leaves"), TEXT("twig"), TEXT("twigs"), TEXT("bark"),
		TEXT("trunk"), TEXT("part"), TEXT("parts"), TEXT("billboard"), TEXT("impostor"), TEXT("imposter"), TEXT("proxy"), TEXT("card"),
		TEXT("cards"), TEXT("atlas"), TEXT("ucx"), TEXT("collision") };

	// The greasewood's ground (road-local): the playa's rim (S47Fab1123::FPlaya's Reach, 1 its edge) and round the arroyo below the old
	// mine and the west wash (S47EventPlaces: land:wash_mine, land:wash_west; S47Arroyo's places).
	constexpr double RimShare = .85, RimIn[2] = { .84, .98 }, RimOut[2] = { 1.22, 1.55 };
	constexpr double ArroyoShare = .7, ArroyoInM = 55, ArroyoOutM = 120;
	const FVector2D Arroyos[] = { FVector2D(-650, 1650), FVector2D(-900, 1150) };

	bool OffFlag() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("S47MegaplantsOff")); return b; }
	bool bLowNow = false;

	uint32 Mix(uint32 H) { H ^= H >> 15; H *= 0x2c1b3c6du; H ^= H >> 12; H *= 0x297a2d39u; H ^= H >> 15; return H; }
	double Unit01(uint32 Seed, uint32 Salt) { return double(Mix(Seed * 0x9e3779b1u ^ Salt * 0x85ebca6bu) >> 8) / double(1u << 24); }

	// ---- the names ----
	void Words(const FString& Name, TArray<FString>& Out, FString& Joined)
	{
		FString Spaced = Name.ToLower();
		for (TCHAR& Ch : Spaced) if (Ch == TCHAR('-') || Ch == TCHAR(' ') || Ch == TCHAR('.')) Ch = TCHAR('_');
		Spaced.ParseIntoArray(Out, TEXT("_"), true);
		Joined = FString::Join(Out, TEXT(""));
	}
	bool IsPart(const TArray<FString>& W)
	{
		for (const FString& Word : W) for (const TCHAR* P : PartWords) if (Word == P) return true;
		return false;
	}
	bool Matches(int32 P, const TArray<FString>& W, const FString& Joined)
	{
		const FMpDef& D = Defs[P];
		if (Joined.Contains(D.Key)) return true;
		if (!D.Word) return false;
		const FString Plural = FString(D.Word) + TEXT("s");
		for (const FString& Word : W) if (Word == D.Word || Word == Plural) return true;
		return false;
	}

	// ---- what the registry has, once ----
	struct FMpCandidate { FSoftObjectPath Path; FName Name; bool bSkeletal = false; };
	struct FMpVariant { FSoftObjectPath Path; TWeakObjectPtr<UObject> Asset; double HeightCm = 0; bool bSkeletal = false; };
	struct FMpPlant
	{
		TArray<FMpCandidate> Candidates;   // sorted by name, at most MaxVariants: the static meshes, or the skeletal ones when there are none
		int32 Parts = 0, SkeletalLeft = 0; // passed over: parts of a plant, skeletal versions beside static ones
		TArray<FMpVariant> Ready;
		TArray<FString> Refused;
		bool bDone = false;
		double NextTry = 0, FirstTry = 0;
	};
	struct FMpSearch
	{
		bool bDone = false;
		int32 Assets = 0;
		FMpPlant Plants[NPlants];
		TArray<FSoftObjectPath> Winds;   // Dynamic Wind data under the roots
	};
	FMpSearch& Search() { static FMpSearch S; return S; }

	bool RunSearch()
	{
		FMpSearch& S = Search();
		if (S.bDone) return true;
		if (OffFlag()) return false;
		IAssetRegistry* Registry = IAssetRegistry::Get();
		if (!Registry || Registry->IsLoadingAssets()) return false;
		FARFilter Filter;
		for (const TCHAR* R : Roots) Filter.PackagePaths.Add(FName(R));
		Filter.bRecursivePaths = true;
		TArray<FAssetData> Assets;
		Registry->GetAssets(Filter, Assets);
		S.bDone = true;
		S.Assets = Assets.Num();
		static const FName StaticMeshClass(TEXT("StaticMesh")), SkeletalMeshClass(TEXT("SkeletalMesh")), WindClass(TEXT("DynamicWindData"));
		TArray<FString> W;
		FString Joined;
		for (const FAssetData& A : Assets)
		{
			const FName Class = A.AssetClassPath.GetAssetName();
			if (Class == WindClass) { S.Winds.Add(A.GetSoftObjectPath()); continue; }
			const bool bSkeletal = Class == SkeletalMeshClass;
			if (!bSkeletal && Class != StaticMeshClass) continue;
			Words(A.AssetName.ToString(), W, Joined);
			for (int32 P = 0; P < NPlants; ++P)
			{
				if (!Matches(P, W, Joined)) continue;
				if (IsPart(W)) ++S.Plants[P].Parts;
				else S.Plants[P].Candidates.Add({ A.GetSoftObjectPath(), A.AssetName, bSkeletal });
				break;
			}
		}
		FString Line;
		for (int32 P = 0; P < NPlants; ++P)
		{
			FMpPlant& Pl = S.Plants[P];
			Pl.Candidates.Sort([](const FMpCandidate& A, const FMpCandidate& B) { return A.bSkeletal != B.bSkeletal ? !A.bSkeletal : A.Name.Compare(B.Name) < 0; });
			// (a static mesh is drawn as the other plants are; a skeletal version beside it is left: S47Megaplants.h)
			if (!Pl.Candidates.IsEmpty() && !Pl.Candidates[0].bSkeletal)
				Pl.SkeletalLeft = Pl.Candidates.RemoveAll([](const FMpCandidate& C) { return C.bSkeletal; });
			if (Pl.Candidates.Num() > MaxVariants) Pl.Candidates.SetNum(MaxVariants);
			Line += FString::Printf(TEXT("%s%s %d"), P ? TEXT(", ") : TEXT(""), Defs[P].Title, Pl.Candidates.Num());
			if (!Pl.Candidates.IsEmpty()) Line += FString::Printf(TEXT(" (%s, the first %s)"), Pl.Candidates[0].bSkeletal ? TEXT("skeletal") : TEXT("static mesh"), *Pl.Candidates[0].Path.ToString());
			if (Pl.Parts || Pl.SkeletalLeft) Line += FString::Printf(TEXT(" [%d parts, %d skeletal left]"), Pl.Parts, Pl.SkeletalLeft);
		}
		UE_LOG(LogS47Megaplants, Display, TEXT("S47: Megaplants: %d assets under %s, %s, %s: %s; %d Dynamic Wind data; s47.look.Megaplants %d%s"),
			S.Assets, Roots[0], Roots[1], Roots[2], *Line, S.Winds.Num(), CvLook.GetValueOnGameThread(),
			(S.Plants[0].Candidates.Num() + S.Plants[1].Candidates.Num() + S.Plants[2].Candidates.Num()) > 0 ? TEXT("") : TEXT(" (none in this build: the old plants stand)"));
		return true;
	}

	// ---- whole, or refused ----
	// A packaged game cannot set a material's usages, so they are asked of it (D44: a Nanite mesh on an unmarked material draws grey).
	bool Usable(const UMaterialInterface* M, EMaterialUsage Usage)
	{
		const UMaterial* Base = M ? M->GetMaterial() : nullptr;
		return Base && Base->GetUsageByFlag(Usage) && Base->GetUsageByFlag(MATUSAGE_Nanite);
	}
	/** The Dynamic Wind data an instanced skinned plant sways by: the pack's own, or one made of the plugin's class while it is enabled. */
	UTransformProviderData* Wind()
	{
		static TWeakObjectPtr<UTransformProviderData> Had;
		if (UTransformProviderData* D = Had.Get()) return D;
		for (const FSoftObjectPath& P : Search().Winds)
			if (UTransformProviderData* D = Cast<UTransformProviderData>(P.TryLoad())) { Had = D; return D; }
		UClass* Class = FindObject<UClass>(nullptr, TEXT("/Script/DynamicWind.DynamicWindData"));
		if (!Class || !Class->IsChildOf(UTransformProviderData::StaticClass()) || Class->HasAnyClassFlags(CLASS_Abstract)) return nullptr;
		UTransformProviderData* D = NewObject<UTransformProviderData>(GetTransientPackage(), Class, NAME_None, RF_Transient);
		Had = D;
		return D;
	}
	/** Why a loaded plant can not be used (empty: it can), and its height. */
	FString WhyNot(UObject* A, double& OutHeightCm, bool& bOutSkeletal)
	{
		OutHeightCm = 0; bOutSkeletal = false;
		if (UStaticMesh* M = Cast<UStaticMesh>(A))
		{
			if (M->GetNumLODs() < 1 || M->GetStaticMaterials().IsEmpty()) return TEXT("no render data or no material");
			if (!M->HasValidNaniteData()) return TEXT("not Nanite");
			for (const FStaticMaterial& Slot : M->GetStaticMaterials())
				if (!Usable(Slot.MaterialInterface, MATUSAGE_InstancedStaticMeshes))
					return FString::Printf(TEXT("material %s not marked for instanced Nanite meshes"), Slot.MaterialInterface ? *Slot.MaterialInterface->GetName() : TEXT("(none)"));
			const FBox B = M->GetBoundingBox();
			OutHeightCm = B.Max.Z - B.Min.Z;
		}
		else if (USkeletalMesh* K = Cast<USkeletalMesh>(A))
		{
			bOutSkeletal = true;
			const FSkeletalMeshRenderData* Render = K->GetResourceForRendering();
			if (!Render || !Render->HasValidNaniteData()) return TEXT("not Nanite");
			if (K->GetMaterials().IsEmpty()) return TEXT("no material");
			for (const FSkeletalMaterial& Slot : K->GetMaterials())
				if (!Usable(Slot.MaterialInterface, MATUSAGE_InstancedSkinnedMesh))
					return FString::Printf(TEXT("material %s not marked for instanced skinned Nanite meshes"), Slot.MaterialInterface ? *Slot.MaterialInterface->GetName() : TEXT("(none)"));
			if (!Wind()) return TEXT("skeletal, and no Dynamic Wind data to sway it (the Dynamic Wind plugin off?)");
			const FBox B = K->GetBounds().GetBox();
			OutHeightCm = B.Max.Z - B.Min.Z;
		}
		else return A ? FString::Printf(TEXT("a %s, not a mesh"), *A->GetClass()->GetName()) : FString(TEXT("would not load"));
		if (!(OutHeightCm > 5)) return TEXT("flat or empty bounds");
		return FString();
	}
	bool Compiling(const UObject* A)
	{
		if (const UStaticMesh* M = Cast<UStaticMesh>(A)) return M->IsCompiling();
		if (const USkeletalMesh* K = Cast<USkeletalMesh>(A)) return K->IsCompiling();
		return false;
	}

	// ---- the reeds and the junipers, per world ----
	struct FMpWorld
	{
		TWeakObjectPtr<AS47Web> Web;
		FSet Reed, JuniperLand, JuniperFoot;
		bool bLandBuilt = false, bFootBuilt = false, bFootNoted = false;
		int32 Shown = -1;                    // what the three were last shown as (-1: not yet)
		TArray<FFoot> Feet;
		FVector2D Waters[2] = { FVector2D(1e9, 1e9), FVector2D(1e9, 1e9) };   // the tank and the trough the reeds were laid by
		double NextWater = 0;
		int32 Reeds = 0, LandJunipers = 0, FootJunipers = 0;
	};
	FMpWorld& World() { static FMpWorld S; return S; }
	FMpWorld& WorldOf(AS47Web* W)
	{
		FMpWorld& S = World();
		if (S.Web.Get() != W) { S = FMpWorld(); S.Web = W; }
		return S;
	}
	TArray<TWeakPtr<FSet>>& GreaseSets() { static TArray<TWeakPtr<FSet>> S; return S; }

	// The road area's frame on the shared highway landscape (as S47TerrainOwned's rocks and RouteNature's): road-local metres as they are.
	const FTransform& RoadFrame() { static const FTransform T(S47Three::ToUE(8000, 0, 0)); return T; }
	USceneComponent* SharedRoot(AS47Web* W)
	{
		static const FName Name(TEXT("HighwayLandscape"));   // (AS47Web::BuildHighwayLandscape's)
		return W ? FindObjectFast<USceneComponent>(W, Name) : nullptr;
	}
	/** A plant may stand here: not a way, a lot, a site's pad or a graveyard (the road's cover, S47GroundEdits). */
	bool FreeAt(double X, double Z) { return S47GroundCover::RoadCover(X, Z) > .2 && !S47GroundEdits::Clears(X, Z, 1.5); }
	/** On ground nobody climbs (S47TerrainOwned's rocks' rule) and that the table reads exactly. */
	bool Unclimbed(double X, double Z) { const double H = S47Relief::HillAbove(X, Z); return H > S47Relief::HillWalkTopM + .5 && H <= 27; }
	/** The lowest of a spot's middle and four points round it: nothing stands proud of a slope. */
	double GroundAt(double X, double Z)
	{
		double Y = S47RoadTerrain::SurfaceY(X, Z);
		for (const FVector2D& D : { FVector2D(.7, 0), FVector2D(-.7, 0), FVector2D(0, .7), FVector2D(0, -.7) }) Y = FMath::Min(Y, S47RoadTerrain::SurfaceY(X + D.X, Z + D.Y));
		return Y;
	}
	/** Where a place stands today (the trough drifts: FS47Places::Spot), else its definition. */
	bool PlaceAt(AS47Web* W, const FString& Id, FVector2D& Out)
	{
		US47Main* M = W ? US47Main::Get(W) : nullptr;
		double X = 0, Z = 0;
		if (M && M->Freeform && M->Freeform->Places && M->Freeform->Places->Spot(Id, X, Z)) { Out = FVector2D(X, Z); return true; }
		if (const FS47Places::FDef* D = FS47Places::Def(Id)) { Out = FVector2D(D->X, D->Z); return true; }
		return false;
	}
	const FString& TankId() { static const FString S(TEXT("tank")); return S; }
	const FString& TroughId() { static const FString S(TEXT("trough")); return S; }
	const FString& MillId() { static const FString S(TEXT("windmill")); return S; }

	/** The spots into the set's variants (Pick), seated on the land and sunk SinkM; how many stand. */
	int32 Lay(FSet& Set, const TArray<FSpot>& Spots, double SinkM)
	{
		const int32 NV = Set.Num();
		if (!NV) return 0;
		TArray<TArray<FTransform>> Per;
		Per.SetNum(NV);
		for (const FSpot& Sp : Spots)
		{
			const int32 V = FMath::Clamp(int32(Sp.Pick * NV), 0, NV - 1);
			const double Y = GroundAt(Sp.X, Sp.Z) - SinkM;
			Per[V].Add(FTransform(FRotator(0, Sp.Yaw, 0), S47Three::ToUE(Sp.X, Y, Sp.Z), FVector(Sp.Scale * Set.Unit[V])));
		}
		int32 N = 0;
		for (int32 V = 0; V < NV; ++V) { Set.Put(V, Per[V]); N += Per[V].Num(); }
		return N;
	}
	void LayReeds(AS47Web* W, FMpWorld& S)
	{
		FVector2D Waters[2];
		if (!PlaceAt(W, TankId(), Waters[0]) || !PlaceAt(W, TroughId(), Waters[1])) { S.Reed.Clear(); S.Reeds = 0; return; }
		TArray<FSpot> Spots;
		S47Megaplants::ReedSpots(Waters, [](double X, double Z) { return FreeAt(X, Z); }, Spots);
		S.Reeds = Lay(S.Reed, Spots, .06);
		S.Waters[0] = Waters[0]; S.Waters[1] = Waters[1];
	}
	void BuildLand(AS47Web* W, FMpWorld& S)
	{
		const int32 Reeds = S47Megaplants::Prepare(EPlant::Reed), Junipers = S47Megaplants::Prepare(EPlant::Juniper);
		if (Reeds < 0 || Junipers < 0) return;   // (not yet: asked again)
		S.bLandBuilt = true;
		S.Shown = -1;
		if (!Reeds && !Junipers) return;
		USceneComponent* Shared = SharedRoot(W);
		if (!Shared) { UE_LOG(LogS47Megaplants, Warning, TEXT("S47: Megaplants: no shared highway landscape in this world: no reeds or junipers")); return; }
		if (Reeds > 0 && S47Megaplants::Make(EPlant::Reed, W, Shared, RoadFrame(), Defs[int32(EPlant::Reed)].CullM, S.Reed)) LayReeds(W, S);
		if (Junipers > 0 && S47Megaplants::Make(EPlant::Juniper, W, Shared, RoadFrame(), Defs[int32(EPlant::Juniper)].CullM, S.JuniperLand))
		{
			FVector2D Mill;
			TArray<FSpot> Spots;
			if (PlaceAt(W, MillId(), Mill)) S47Megaplants::JuniperSpots(TArray<FFoot>(), &Mill, [](double X, double Z, bool) { return FreeAt(X, Z); }, Spots);
			S.LandJunipers = Lay(S.JuniperLand, Spots, .12);
		}
		UE_LOG(LogS47Megaplants, Display, TEXT("S47: Megaplants: %d dry reeds by the stock tank (%.0f, %.0f) and the trough (%.0f, %.0f) in %d variants, %d Utah junipers by the windmill in %d"),
			S.Reeds, S.Waters[0].X, S.Waters[0].Y, S.Waters[1].X, S.Waters[1].Y, S.Reed.Num(), S.LandJunipers, S.JuniperLand.Num());
	}
	void BuildFoot(AS47Web* W, FMpWorld& S)
	{
		const int32 Junipers = S47Megaplants::Prepare(EPlant::Juniper);
		if (Junipers < 0) return;
		S.bFootBuilt = true;
		S.Shown = -1;
		USceneComponent* Shared = Junipers > 0 ? SharedRoot(W) : nullptr;
		if (!Shared || !S47Megaplants::Make(EPlant::Juniper, W, Shared, RoadFrame(), Defs[int32(EPlant::Juniper)].CullM, S.JuniperFoot)) return;
		TArray<FSpot> Spots;
		S47Megaplants::JuniperSpots(S.Feet, nullptr, [](double X, double Z, bool) { return FreeAt(X, Z) && Unclimbed(X, Z); }, Spots);
		S.FootJunipers = Lay(S.JuniperFoot, Spots, .15);
		UE_LOG(LogS47Megaplants, Display, TEXT("S47: Megaplants: %d Utah junipers on the range's foot beside %d of S47TerrainOwned's rocks"), S.FootJunipers, S.Feet.Num());
	}
}

// ---------- the plants ----------

const TCHAR* S47Megaplants::Title(EPlant Plant)
{
	const int32 P = int32(Plant);
	return P >= 0 && P < S47MegaplantsLocal::NPlants ? S47MegaplantsLocal::Defs[P].Title : TEXT("?");
}

int32 S47Megaplants::RootCount() { return S47MegaplantsLocal::NRoots; }

const TCHAR* S47Megaplants::Root(int32 Index)
{
	return Index >= 0 && Index < S47MegaplantsLocal::NRoots ? S47MegaplantsLocal::Roots[Index] : nullptr;
}

bool S47Megaplants::NameIs(EPlant Plant, const FString& AssetName)
{
	using namespace S47MegaplantsLocal;
	const int32 P = int32(Plant);
	if (P < 0 || P >= NPlants || AssetName.IsEmpty()) return false;
	TArray<FString> W;
	FString Joined;
	Words(AssetName, W, Joined);
	if (IsPart(W)) return false;
	// (the first plant whose name it has, as the search takes it)
	for (int32 Q = 0; Q < NPlants; ++Q) if (Matches(Q, W, Joined)) return Q == P;
	return false;
}

bool S47Megaplants::Off() { return S47MegaplantsLocal::OffFlag(); }

bool S47Megaplants::On() { return !S47MegaplantsLocal::OffFlag() && S47MegaplantsLocal::CvLook.GetValueOnGameThread() != 0; }

void S47Megaplants::NoteLow(bool bLow) { S47MegaplantsLocal::bLowNow = bLow; }

bool S47Megaplants::Low() { return S47MegaplantsLocal::bLowNow; }

int32 S47Megaplants::Found(EPlant Plant)
{
	using namespace S47MegaplantsLocal;
	const int32 P = int32(Plant);
	if (P < 0 || P >= NPlants || !RunSearch()) return 0;
	return Search().Plants[P].Candidates.Num();
}

int32 S47Megaplants::Prepare(EPlant Plant)
{
	using namespace S47MegaplantsLocal;
	const int32 P = int32(Plant);
	if (P < 0 || P >= NPlants || OffFlag()) return 0;
	if (!RunSearch()) return -1;
	FMpPlant& Pl = Search().Plants[P];
	if (Pl.bDone) return Pl.Ready.Num();
	if (Pl.Candidates.IsEmpty()) { Pl.bDone = true; return 0; }
	const double Now = FPlatformTime::Seconds();
	if (Now < Pl.NextTry) return -1;
	if (Pl.FirstTry <= 0) Pl.FirstTry = Now;
	Pl.NextTry = Now + 2;
	TArray<FMpVariant> Ready;
	TArray<FString> Refused;
	bool bWait = false;
	for (const FMpCandidate& C : Pl.Candidates)
	{
		UObject* A = C.Path.TryLoad();
		// (the editor builds a mesh's render data after it loads: asked again for up to two minutes)
		if (A && Compiling(A)) { bWait = true; continue; }
		FMpVariant V;
		const FString Why = WhyNot(A, V.HeightCm, V.bSkeletal);
		if (!Why.IsEmpty()) { Refused.Add(FString::Printf(TEXT("%s: %s"), *C.Name.ToString(), *Why)); continue; }
		V.Path = C.Path; V.Asset = A;
		Ready.Add(V);
	}
	if (bWait && Now - Pl.FirstTry < 120) return -1;
	Pl.Ready = MoveTemp(Ready);
	Pl.Refused = MoveTemp(Refused);
	Pl.bDone = true;
	UE_LOG(LogS47Megaplants, Display, TEXT("S47: Megaplants: %s: %d of %d ready%s%s"), Defs[P].Title, Pl.Ready.Num(), Pl.Candidates.Num(),
		Pl.Refused.IsEmpty() ? TEXT("") : TEXT("; refused: "), *FString::Join(Pl.Refused, TEXT("; ")));
	return Pl.Ready.Num();
}

void S47Megaplants::FSet::Put(int32 V, const TArray<FTransform>& Local)
{
	UPrimitiveComponent* C = Parts.IsValidIndex(V) ? Parts[V].Get() : nullptr;
	if (!C) return;
	if (UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C))
	{
		if (I->GetInstanceCount() == Local.Num()) { if (Local.Num()) I->BatchUpdateInstancesTransforms(0, Local, false, true, true); }
		else
		{
			I->ClearInstances();
			if (Local.Num()) I->AddInstances(Local, false, false, false);
			I->MarkRenderStateDirty();
		}
		return;
	}
	if (UInstancedSkinnedMeshComponent* K = Cast<UInstancedSkinnedMeshComponent>(C))
	{
		K->ClearInstances();
		if (Local.Num())
		{
			Zeros.SetNumZeroed(Local.Num(), EAllowShrinking::No);
			K->AddInstances(Local, Zeros, false, false);
		}
	}
}

void S47Megaplants::FSet::Clear()
{
	const TArray<FTransform> None;
	for (int32 V = 0; V < Parts.Num(); ++V) Put(V, None);
}

void S47Megaplants::FSet::Show(bool bShown)
{
	for (const TWeakObjectPtr<UPrimitiveComponent>& Weak : Parts)
		if (UPrimitiveComponent* C = Weak.Get())
		{
			if (C->IsVisible() != bShown) C->SetVisibility(bShown);
			if (C->bHiddenInGame == bShown) C->SetHiddenInGame(!bShown);
		}
}

int32 S47Megaplants::FSet::Instances() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<UPrimitiveComponent>& Weak : Parts)
	{
		if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(Weak.Get())) N += I->GetInstanceCount();
		else if (const UInstancedSkinnedMeshComponent* K = Cast<UInstancedSkinnedMeshComponent>(Weak.Get())) N += K->GetInstanceCount();
	}
	return N;
}

bool S47Megaplants::Make(EPlant Plant, UObject* Outer, USceneComponent* Attach, const FTransform& Relative, double CullM, FSet& Out)
{
	using namespace S47MegaplantsLocal;
	Out = FSet();
	Out.Plant = Plant;
	const int32 P = int32(Plant);
	if (P < 0 || P >= NPlants || !Outer || !Attach || Prepare(Plant) <= 0) return false;
	FMpPlant& Pl = Search().Plants[P];
	const FMpDef& D = Defs[P];
	const int32 Cull = FMath::Max(100, FMath::RoundToInt32(CullM * 100));
	for (FMpVariant& V : Pl.Ready)
	{
		UObject* A = V.Asset.Get();
		if (!A) { A = V.Path.TryLoad(); V.Asset = A; }
		UPrimitiveComponent* C = nullptr;
		if (UStaticMesh* M = Cast<UStaticMesh>(A))
		{
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Outer);
			I->SetStaticMesh(M);
			I->SetCullDistances(FMath::RoundToInt32(Cull * .85), Cull);
			I->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(WpoM * 100));
			C = I;
		}
		else if (USkeletalMesh* K = Cast<USkeletalMesh>(A))
		{
			UTransformProviderData* Sway = Wind();
			if (!Sway) continue;
			UInstancedSkinnedMeshComponent* I = NewObject<UInstancedSkinnedMeshComponent>(Outer);
			I->SetSkinnedAssetAndUpdate(K);
			I->SetTransformProvider(Sway);
			I->SetCullDistances(FMath::RoundToInt32(Cull * .85), Cull);
			C = I;
		}
		if (!C) continue;
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(true);
		// (USE_PLAN 3.6: the sway must not empty the virtual shadow maps' cache every frame; the shadows of the plants stay still)
		C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
		C->SetVisibleInRayTracing(false);
		C->bAffectDistanceFieldLighting = false;
		C->SetupAttachment(Attach);
		C->RegisterComponent();
		C->SetRelativeTransform(Relative);
		C->SetVisibility(false);
		C->SetHiddenInGame(true);
		Out.Parts.Add(C);
		const double H = V.HeightCm;
		const double Scale = D.bAlwaysScale || H < D.MinCm || H > D.MaxCm ? D.TargetCm / H : 1.;
		Out.Unit.Add(FMath::Clamp(Scale, .05, 20.));
	}
	return Out.Num() > 0;
}

// ---------- where ----------

double S47Megaplants::GreasewoodShare(double RoadX, double RoadZ)
{
	using namespace S47MegaplantsLocal;
	double Share = 0;
	const S47Fab1123::FPlaya P = S47Fab1123::Playa();
	const double Most = FMath::Max(P.RadiusX, P.RadiusZ) * RimOut[1] + 1;
	if (FMath::Square(RoadX - P.X) + FMath::Square(RoadZ - P.Z) < Most * Most)
	{
		const double R = P.Reach(RoadX, RoadZ);
		Share = RimShare * FMath::SmoothStep(RimIn[0], RimIn[1], R) * (1 - FMath::SmoothStep(RimOut[0], RimOut[1], R));
	}
	for (const FVector2D& A : Arroyos)
	{
		const double D2 = FMath::Square(RoadX - A.X) + FMath::Square(RoadZ - A.Y);
		if (D2 >= ArroyoOutM * ArroyoOutM) continue;
		Share = FMath::Max(Share, ArroyoShare * (1 - FMath::SmoothStep(ArroyoInM, ArroyoOutM, FMath::Sqrt(D2))));
	}
	return Share;
}

void S47Megaplants::NoteGreaseSet(const TSharedPtr<FSet>& Set)
{
	TArray<TWeakPtr<FSet>>& All = S47MegaplantsLocal::GreaseSets();
	All.RemoveAll([](const TWeakPtr<FSet>& W) { return !W.IsValid(); });
	if (Set.IsValid()) All.Add(Set);
}

void S47Megaplants::ReedSpots(const FVector2D Waters[2], TFunctionRef<bool(double, double)> Free, TArray<FSpot>& Out)
{
	using namespace S47MegaplantsLocal;
	// The clumps: which water, the bearing from its middle (degrees, road-local x toward z), how far, how many stems. The tank's two stand
	// across the line from the highway (+x, where one comes from) to the grade (-x, where it runs west and stops); the trough's past it from
	// the highway. So the mud lies between whoever comes and the reeds.
	struct FClump { int32 Water; double Deg, AtM; int32 Stems; };
	static const FClump Clumps[] = { { 0, 100, 18.5, 10 }, { 0, 262, 18, 9 }, { 1, 8, 16, 9 } };
	constexpr double ClumpM = 3;
	if (!Waters) return;
	for (int32 Ci = 0; Ci < int32(UE_ARRAY_COUNT(Clumps)); ++Ci)
	{
		const FClump& C = Clumps[Ci];
		const FVector2D& W = Waters[C.Water];
		const double A = FMath::DegreesToRadians(C.Deg);
		const double Cx = W.X + FMath::Cos(A) * C.AtM, Cz = W.Y + FMath::Sin(A) * C.AtM;
		for (int32 N = 0; N < C.Stems; ++N)
		{
			const uint32 Seed = Mix(uint32(Ci * 131 + N * 7919) ^ 0x4eedu);
			const double R = ClumpM * FMath::Sqrt(Unit01(Seed, 1)), B = Unit01(Seed, 2) * 2 * UE_DOUBLE_PI;
			FSpot S;
			S.X = Cx + FMath::Cos(B) * R; S.Z = Cz + FMath::Sin(B) * R;
			// (never into the mud, whatever the jitter)
			if (FMath::Sqrt(FMath::Square(S.X - W.X) + FMath::Square(S.Z - W.Y)) < ReedClearM[C.Water]) continue;
			S.Yaw = Unit01(Seed, 3) * 360; S.Scale = .82 + .36 * Unit01(Seed, 4); S.Pick = Unit01(Seed, 5);
			if (Free(S.X, S.Z)) Out.Add(S);
		}
	}
}

void S47Megaplants::JuniperSpots(const TArray<FFoot>& Feet, const FVector2D* Windmill, TFunctionRef<bool(double, double, bool)> Free, TArray<FSpot>& Out)
{
	using namespace S47MegaplantsLocal;
	constexpr double ApartM = 7;
	const int32 First = Out.Num();
	const auto Clear = [&Out, &Feet, First](double X, double Z)
	{
		for (int32 I = First; I < Out.Num(); ++I) if (FMath::Square(Out[I].X - X) + FMath::Square(Out[I].Z - Z) < ApartM * ApartM) return false;
		for (const FFoot& F : Feet) if (FMath::Square(F.X - X) + FMath::Square(F.Z - Z) < FMath::Square(F.Radius + 1.5)) return false;
		return true;
	};
	// Beside the rocks of the range's foot, a little way out from each: three tries at a big one, one at half of the small ones.
	int32 Foot = 0;
	for (int32 I = 0; I < Feet.Num() && Foot < FootJunipers; ++I)
	{
		const FFoot& F = Feet[I];
		for (int32 T = 0; T < (F.bBig ? 3 : 1) && Foot < FootJunipers; ++T)
		{
			const uint32 Seed = Mix(uint32(I * 977 + T * 131) ^ 0x1a5eu);
			if (!F.bBig && Unit01(Seed, 9) < .5) continue;
			const double A = Unit01(Seed, 1) * 2 * UE_DOUBLE_PI, D = F.Radius + 2 + 6 * Unit01(Seed, 2);
			FSpot S;
			S.X = F.X + FMath::Cos(A) * D; S.Z = F.Z + FMath::Sin(A) * D;
			if (!Clear(S.X, S.Z) || !Free(S.X, S.Z, true)) continue;
			S.Yaw = Unit01(Seed, 3) * 360; S.Scale = .8 + .45 * Unit01(Seed, 4); S.Pick = Unit01(Seed, 5);
			Out.Add(S);
			++Foot;
		}
	}
	// By the windmill: four, 30-46 m out on the side away from SARO's track and the highway (road-local +x, +z).
	if (!Windmill) return;
	static const double Mill[4][2] = { { 12, 30 }, { 38, 41 }, { 61, 34 }, { 84, 46 } };
	for (int32 I = 0; I < 4; ++I)
	{
		const uint32 Seed = Mix(uint32(I * 613) ^ 0x3111u);
		const double A = FMath::DegreesToRadians(Mill[I][0]);
		FSpot S;
		S.X = Windmill->X + FMath::Cos(A) * Mill[I][1]; S.Z = Windmill->Y + FMath::Sin(A) * Mill[I][1];
		if (!Clear(S.X, S.Z) || !Free(S.X, S.Z, false)) continue;
		S.Yaw = Unit01(Seed, 3) * 360; S.Scale = .85 + .35 * Unit01(Seed, 4); S.Pick = Unit01(Seed, 5);
		Out.Add(S);
	}
}

void S47Megaplants::NoteFoot(AS47Web* W, const TArray<FFoot>& Feet)
{
	using namespace S47MegaplantsLocal;
	if (!W || OffFlag()) return;
	FMpWorld& S = WorldOf(W);
	if (S.bFootBuilt) return;   // (S47TerrainOwned stands its rocks once a world)
	S.Feet = Feet;
	S.bFootNoted = true;
}

void S47Megaplants::Reconcile(AS47Web* W, bool bLand)
{
	using namespace S47MegaplantsLocal;
	if (!W || OffFlag()) return;
	FMpWorld& S = WorldOf(W);
	if (!Search().bDone) RunSearch();   // (once, when the registry has loaded: logs what is there; loads nothing)
	const bool bWant = bLand && On() && !bLowNow;
	if (bWant && !S.bLandBuilt) BuildLand(W, S);
	if (bWant && S.bFootNoted && !S.bFootBuilt) BuildFoot(W, S);
	const int32 Want = bWant ? 1 : 0;
	if (Want != S.Shown)
	{
		S.Shown = Want;
		S.Reed.Show(bWant); S.JuniperLand.Show(bWant); S.JuniperFoot.Show(bWant);
		if (S.Reed.Num() + S.JuniperLand.Num() + S.JuniperFoot.Num())
			UE_LOG(LogS47Megaplants, Display, TEXT("S47: Megaplants: the reeds and the junipers %s"), bWant ? TEXT("shown") : TEXT("hidden (s47.look.Megaplants 0, low graphics or indoors)"));
	}
	// The trough drifts with the days (FS47Places::Drifts): its reeds go with it, looked at every 5 s while they are shown.
	if (!bWant || !S.Reed.Num()) return;
	const double Now = FPlatformTime::Seconds();
	if (Now < S.NextWater) return;
	S.NextWater = Now + 5;
	FVector2D Trough;
	if (PlaceAt(W, TroughId(), Trough) && FVector2D::DistSquared(Trough, S.Waters[1]) > 1) LayReeds(W, S);
}

// ---------- the report and the test ----------

void S47Megaplants::Report(TArray<FString>& Lines)
{
	using namespace S47MegaplantsLocal;
	const FMpSearch& Se = Search();
	Lines.Add(FString::Printf(TEXT("Megaplants (s47.look.Megaplants %d%s): %s"), CvLook.GetValueOnGameThread(), OffFlag() ? TEXT(", -S47MegaplantsOff") : TEXT(""),
		Se.bDone ? *FString::Printf(TEXT("%d assets under %s, %s, %s; %d Dynamic Wind data"), Se.Assets, Roots[0], Roots[1], Roots[2], Se.Winds.Num())
			: TEXT("not looked up yet (no Freeform land yet, or the asset registry still loading)")));
	for (int32 P = 0; P < NPlants; ++P)
	{
		const FMpPlant& Pl = Se.Plants[P];
		const FString State = !Pl.bDone ? FString(TEXT("not loaded (only once it is wanted)"))
			: FString::Printf(TEXT("%d ready%s%s"), Pl.Ready.Num(), Pl.Refused.IsEmpty() ? TEXT("") : TEXT(", refused: "), *FString::Join(Pl.Refused, TEXT("; ")));
		Lines.Add(FString::Printf(TEXT("  %s: %d found%s, %d parts passed over; %s"), Defs[P].Title, Pl.Candidates.Num(),
			Pl.Candidates.IsEmpty() ? TEXT("") : Pl.Candidates[0].bSkeletal ? TEXT(" (skeletal)") : TEXT(" (static meshes)"), Pl.Parts, *State));
	}
	int32 Sets = 0, Copies = 0;
	for (const TWeakPtr<FSet>& Weak : GreaseSets()) if (const TSharedPtr<FSet> Set = Weak.Pin()) { ++Sets; Copies += Set->Instances(); }
	const FMpWorld& S = World();
	Lines.Add(FString::Printf(TEXT("  greasewood among the creosote: %d patches, %d copies now; reeds by the tank and the trough %d; junipers by the windmill %d, on the range's foot %d%s; shown %d%s"),
		Sets, Copies, S.Reeds, S.LandJunipers, S.FootJunipers, S.bFootNoted ? TEXT("") : TEXT(" (no rocks noted yet)"), S.Shown == 1 ? 1 : 0, bLowNow ? TEXT(" (low graphics: the old plants)") : TEXT("")));
}

bool S47Megaplants::SelfTest(TArray<FString>& Lines)
{
	using namespace S47MegaplantsLocal;
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { Lines.Add(FString::Printf(TEXT("%s Megaplants: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What)); bAll &= bOk; };
	// Where they are looked for: Fab's two folders and the one Claude moves them to, all ignored by Git; /Game/Licensed is cooked whole.
	bool bRoots = RootCount() == 3 && !Root(3) && !Root(-1) && FString(Root(2)) == TEXT("/Game/Licensed/Megaplants20261123");
	for (int32 I = 0; I < RootCount(); ++I) bRoots &= Root(I) && FString(Root(I)).StartsWith(TEXT("/Game/"));
	Check(bRoots, TEXT("looked for under /Game/Fab, /Game/Megascans and /Game/Licensed/Megaplants20261123"));
	// The names: a plant's variants are its own, a branch or a leaf of it is not, nor another word that has the letters.
	const bool bNames = NameIs(EPlant::Greasewood, TEXT("Shrub_Greasewood_01_A")) && NameIs(EPlant::Greasewood, TEXT("SM_Greasewood_D"))
		&& !NameIs(EPlant::Greasewood, TEXT("Shrub_Greasewood_01_Branches")) && !NameIs(EPlant::Reed, TEXT("Shrub_Greasewood_01_A"))
		&& NameIs(EPlant::Reed, TEXT("SM_Dry_Common_Reed_01_A")) && NameIs(EPlant::Reed, TEXT("DryCommonReed_B")) && NameIs(EPlant::Reed, TEXT("Reeds_Dry_C"))
		&& !NameIs(EPlant::Reed, TEXT("SM_Breed_Box")) && !NameIs(EPlant::Reed, TEXT("Dry_Common_Reed_Leaves"))
		&& NameIs(EPlant::Juniper, TEXT("Utah_Juniper_A")) && NameIs(EPlant::Juniper, TEXT("SK_UtahJuniper_02")) && !NameIs(EPlant::Juniper, TEXT("Utah_Juniper_Trunk"))
		&& !NameIs(EPlant::Juniper, TEXT("")) && !NameIs(EPlant::Count, TEXT("Utah_Juniper_A"));
	Check(bNames, TEXT("a plant's variants are found by its name; its branches, leaves and parts, and other names, are not"));
	// The greasewood: on the playa's rim and round the arroyo, nowhere else; never on the cracked mud itself.
	const S47Fab1123::FPlaya Pl = S47Fab1123::Playa();
	const double Cx = FMath::Cos(FMath::DegreesToRadians(Pl.TurnDeg)), Sx = FMath::Sin(FMath::DegreesToRadians(Pl.TurnDeg));
	const double Rim = GreasewoodShare(Pl.X + Cx * Pl.RadiusX * 1.1, Pl.Z + Sx * Pl.RadiusX * 1.1);
	const bool bShare = GreasewoodShare(Pl.X, Pl.Z) == 0 && GreasewoodShare(Pl.X + Cx * Pl.RadiusX * .6, Pl.Z + Sx * Pl.RadiusX * .6) == 0
		&& Rim > .5 && Rim <= RimShare && GreasewoodShare(Pl.X + Cx * Pl.RadiusX * 2, Pl.Z + Sx * Pl.RadiusX * 2) == 0
		&& GreasewoodShare(-650, 1650) > .6 && GreasewoodShare(-900, 1150) > .6 && GreasewoodShare(-650, 1900) == 0 && GreasewoodShare(0, 0) == 0
		&& GreasewoodShare(-190, 1010) == 0 && GreasewoodShare(0, 2100) == 0;
	Check(bShare, FString::Printf(TEXT("the greasewood stands for %.0f %% of the creosote on the playa's rim and up to %.0f %% round the arroyo, none on the playa, in town or by the tank"), Rim * 100, ArroyoShare * 100));
	// The reeds: the same each time, by the tank and the trough, every one outside the mud the truck sinks in.
	const FVector2D Waters[2] = { FVector2D(-190, 1010), FVector2D(240, 1740) };
	TArray<FSpot> R1, R2, R0;
	ReedSpots(Waters, [](double, double) { return true; }, R1);
	ReedSpots(Waters, [](double, double) { return true; }, R2);
	ReedSpots(Waters, [](double, double) { return false; }, R0);
	bool bReeds = R1.Num() == R2.Num() && R1.Num() >= 20 && R1.Num() <= 40 && R0.IsEmpty();
	int32 AtTank = 0, AtTrough = 0;
	double Nearest[2] = { 1e9, 1e9 };
	for (int32 I = 0; I < R1.Num() && bReeds; ++I)
	{
		const FSpot& S = R1[I];
		bReeds &= S.X == R2[I].X && S.Z == R2[I].Z && S.Yaw == R2[I].Yaw && S.Scale >= .8 && S.Scale <= 1.2 && S.Pick >= 0 && S.Pick < 1;
		const double D0 = FVector2D::Distance(FVector2D(S.X, S.Z), Waters[0]), D1 = FVector2D::Distance(FVector2D(S.X, S.Z), Waters[1]);
		Nearest[0] = FMath::Min(Nearest[0], D0); Nearest[1] = FMath::Min(Nearest[1], D1);
		if (D0 < 25) { ++AtTank; bReeds &= D0 >= ReedClearM[0] && S.X - Waters[0].X < 6; }   // (never between the highway and the tank)
		else if (D1 < 25) { ++AtTrough; bReeds &= D1 >= ReedClearM[1]; }
		else bReeds = false;
		bReeds &= FS47TruckCare::MudAtFor(S.X, S.Z, Waters, true) < .3;
	}
	Check(bReeds && AtTank >= 12 && AtTrough >= 6, FString::Printf(TEXT("the reeds: %d by the tank and %d by the trough, the same each time, the nearest %.1f and %.1f m from the water: outside the mud, none where a plant may not stand"),
		AtTank, AtTrough, Nearest[0], Nearest[1]));
	// The junipers: beside the rocks, clear of them and of each other, a few at most; four by the windmill on its far side.
	TArray<FFoot> Feet;
	Feet.Add({ 1000, 3000, 12, true }); Feet.Add({ 1040, 3010, 4, false }); Feet.Add({ 1300, 3200, 15, true });
	const FVector2D Mill(170, 720);
	TArray<FSpot> J1, J2, JM, JF;
	JuniperSpots(Feet, &Mill, [](double, double, bool) { return true; }, J1);
	JuniperSpots(Feet, &Mill, [](double, double, bool) { return true; }, J2);
	JuniperSpots(TArray<FFoot>(), &Mill, [](double, double, bool) { return true; }, JM);
	JuniperSpots(Feet, nullptr, [](double, double, bool bFoot) { return bFoot; }, JF);
	bool bJunipers = J1.Num() == J2.Num() && JM.Num() == 4 && JF.Num() >= 3 && JF.Num() <= 7 && J1.Num() == JF.Num() + JM.Num();
	for (int32 I = 0; I < J1.Num() && bJunipers; ++I) bJunipers &= J1[I].X == J2[I].X && J1[I].Z == J2[I].Z;
	for (const FSpot& S : JM)
	{
		const double D = FVector2D::Distance(FVector2D(S.X, S.Z), Mill);
		bJunipers &= D >= 28 && D <= 48 && S.X >= Mill.X - 1 && S.Z >= Mill.Y - 1;
	}
	for (int32 I = 0; I < JF.Num(); ++I)
	{
		double Beside = 1e9;
		for (const FFoot& F : Feet)
		{
			const double D = FVector2D::Distance(FVector2D(JF[I].X, JF[I].Z), FVector2D(F.X, F.Z));
			bJunipers &= D >= F.Radius + 1.5;
			Beside = FMath::Min(Beside, D - F.Radius);
		}
		bJunipers &= Beside <= 8.01;
		for (int32 K = 0; K < I; ++K) bJunipers &= FVector2D::Distance(FVector2D(JF[I].X, JF[I].Z), FVector2D(JF[K].X, JF[K].Z)) >= 7;
	}
	TArray<FFoot> Many;
	for (int32 I = 0; I < 200; ++I) Many.Add({ 1000. + I * 60., 3000, 10, true });
	TArray<FSpot> JMany;
	JuniperSpots(Many, nullptr, [](double, double, bool) { return true; }, JMany);
	bJunipers &= JMany.Num() == FootJunipers;
	Check(bJunipers, FString::Printf(TEXT("the junipers: %d beside three rocks (clear of them and 7 m apart, never more than %d on the range's foot), %d by the windmill on its far side"), JF.Num(), FootJunipers, JM.Num()));
	// Without a world, a place to stand or a plant nothing is made, and nothing breaks.
	Reconcile(nullptr, true);
	NoteFoot(nullptr, Feet);
	FSet Empty;
	const bool bNone = !Make(EPlant::Greasewood, nullptr, nullptr, FTransform::Identity, 100, Empty) && Empty.Num() == 0 && Empty.Instances() == 0
		&& !Make(EPlant::Count, GetTransientPackage(), nullptr, FTransform::Identity, 100, Empty) && Prepare(EPlant::Count) == 0 && Found(EPlant::Count) == 0;
	Empty.Put(0, TArray<FTransform>()); Empty.Show(true); Empty.Clear();
	Check(bNone, TEXT("nothing is made without a world, a place to stand or a ready plant"));
	// Here or not, a pass that says which. With s47.look.Megaplants 1 what is here must be whole (a refused plant leaves the old ones,
	// which only the log would say); with 0 nothing of it is loaded, so nothing is asked.
	const bool bLooked = RunSearch();
	int32 Here[NPlants] = {};
	TArray<FString> Broken;
	for (int32 P = 0; P < NPlants; ++P)
	{
		Here[P] = Found(EPlant(P));
		if (!Here[P] || !On()) continue;
		const int32 Ready = Prepare(EPlant(P));
		if (Ready == 0) Broken.Add(FString::Printf(TEXT("%s (%s)"), Defs[P].Title, *FString::Join(Search().Plants[P].Refused, TEXT("; "))));
	}
	Check(Broken.IsEmpty(), !bLooked ? FString(OffFlag() ? TEXT("-S47MegaplantsOff: not looked up; the old plants stand") : TEXT("the asset registry is still loading: not looked up yet; the old plants stand"))
		: FString::Printf(TEXT("%d greasewood, %d reed and %d juniper variants in this build%s%s"), Here[0], Here[1], Here[2],
			(Here[0] + Here[1] + Here[2]) == 0 ? TEXT(" (none: the old plants stand)") : (On() ? TEXT(", s47.look.Megaplants 1") : TEXT(", s47.look.Megaplants 0: not loaded")),
			Broken.IsEmpty() ? TEXT("") : *(TEXT("; refused (none of it drawn): ") + FString::Join(Broken, TEXT(", ")))));
	return bAll;
}
