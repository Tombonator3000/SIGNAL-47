#pragma once

#include "CoreMinimal.h"
#include "S47Obj.h"

class AS47Web;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture;
namespace S47Megaplants { struct FSet; }

// world/flora.ts: the desert ground cover's streaming. The land is cut into 8 m cells; a cell's
// plants are drawn from its own random numbers (the same seeds as the web version: hash4, mulberry,
// vnoise) the first time the camera comes near it, so the same land draws the very same plants;
// only the cells near the camera, in front of it, are in the meshes, copied in again each time the
// camera has moved 8 m or turned. The shapes, their pictures and the materials are the export's (one
// instanced mesh per kind: the pair's second kind on a mesh of its own, export.js pairGeo); the
// distance fade and the sway are the flora materials' (import_web.py FLORA_WPO). Each outdoor area
// has one patch (S47GroundCover.h says where it grows and how thick).
// Rock: Freeform only, a real stone mesh of its own (S47Flora.cpp EnsureRocks); no copy of it in the web version's rules.
// Yucca, Cholla, Mesquite: Freeform only, the plants of /Game/DesertPlants, one kind to a species and one mesh to each of its
// variants (S47Flora.cpp EnsureDesert). They take the old succulent copies' place; without their assets the succulents stay.
// Creosote: in Freeform the same copies stand in the models SM_DP_Creosote_A, _B, _C (EnsureCreosote); without them, in the old cards.
// MEGAPLANTS-20261123 (s47.look.Megaplants, 0 by default): round the playa and the arroyo a share of those copies stands in Tom's
// Megaplants greasewood instead (EnsureGreasewood, PutGrease; S47Megaplants.h); the cells are the creosote's, unchanged.
enum class ES47FloraKind : uint8 { Grass, Sage, Creosote, Stalks, Succulent, Stones, Stain, Rock, Yucca, Cholla, Mesquite };

struct FS47FloraRect { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0; };

/** FloraSpec: what a patch needs to know about its land, in the patch's own terms. */
struct SIGNAL47_API FS47FloraSpec
{
	FString Name;                 // for the tests
	int32 Seed = 1986;            // the same seed and the same cover give the same plants in two patches
	TFunction<double(double, double)> Ground;   // the ground's height at a point
	TFunction<double(double, double)> Cover;    // how thick: 0 none, 1 the open desert, up to about 2.5
	TArray<FS47FloraRect> Blocks;              // things that stand: nothing inside, thick round their feet
	TArray<FS47FloraRect> Walks;               // where the player walks: only the low kinds, and small
	TMap<ES47FloraKind, double> Mix;            // more or less of a kind here
	TFunction<FString(double, double)> Ways;     // tests: a way the story uses at a point
	TFunction<double(double, double)> Seam;     // in a way's seam: tiny grass and pebbles
	TFunction<double(double, double)> Spill;    // the gravel spilt onto the dirt just off a way
	// Freeform only (S47FarmWorld::Enabled, set by FS47Flora::SetNatural): the newer, more realistic rules
	// of nature. false = the web version's rules exactly (Story, and the tests against its cells).
	bool bNatural = false;
	TArray<FS47FloraRect> NatBlocks;            // natural only: the new buildings' plots (nothing grows)
	TArray<FS47FloraRect> NatWalks;             // natural only: trampled ground (only the low kinds, small)
	TFunction<double(double, double, ES47FloraKind)> Farm;   // natural only: how much of a kind grows at a point (0 none)
};

namespace S47Flora
{
	/** The random numbers (flora.ts hash4, mulberry, vnoise) and a way's ragged edge. */
	SIGNAL47_API uint32 Hash4(int32 A, int32 B, int32 C, int32 D);
	struct FMulberry { uint32 S; explicit FMulberry(uint32 Seed) : S(Seed) {} double operator()(); };
	SIGNAL47_API double VNoise(double X, double Z, double Size, int32 Seed);
	SIGNAL47_API double Ragged(double X, double Z);
}

/** One patch of ground cover (flora.ts Flora), filling the export's meshes under its group. */
class SIGNAL47_API FS47Flora
{
public:
	struct FKind;
	/** A kind's copies made in a cell: matrices (three's, sixteen floats each), colours, ranks, seams. */
	struct FKindCell { TArray<float> M, C, Rank; TArray<uint8> Seam, Part; int32 N = 0; };

	FS47FloraSpec Spec;
	FS47Flora(const FS47FloraSpec& InSpec);
	/** More things that stand, or more ground walked (an area built later): the cells round them are made again. */
	void Add(const TArray<FS47FloraRect>& Blocks, const TArray<FS47FloraRect>& Walks);

	/** The patch's group in the export ("flora:<name>") and its meshes, drawn from here. */
	bool Bind(AS47Web* W, int32 GroupNode);
	/** Keep a bounded circle of plants around the eye; refill after movement or quality changes.
	 *  CamPos is in world terms, three's; bLow: the Low tier. Camera turns retain the same plants. */
	void Follow(const FVector& CamPos, bool bLow);
	/** IMPACT-SITE-20261117: nothing grows on a square of ground (its middle in world terms, three's; HalfM either way in the
	 *  patch's own axes): burnt off. Its cells are made again; it stays bare until the patch itself is made again. */
	void Burn(const FVector& WorldAt, double HalfM);
	/** A temporary building over this patch. Empty footprints restore the next normal fill. */
	void SetIndoorFootprint(TConstArrayView<FBox2D> WorldXZ);
	/** The wind's way in this patch's terms, on its materials (world/wind.ts, turned with the group). */
	void SetWind(const FVector2D& Dir);
	/** Freeform's rules of nature on or off; the cells are made again when it changes. */
	void SetNatural(bool bOn);
	/** The second kind of a pair is drawn when the first is (its mesh is shown and hidden with the area's). */
	void SyncVisibility();
	/** SARO-BATCHB-20261126 (S47SaroBatchB): a uniform scale put before every copy's own matrix on one of the meshes, for a real
	 *  model in place of a card of another size (1: none, the default). The copies already in the mesh are the caller's to rescale. */
	static void SetPreScale(UInstancedStaticMeshComponent* Mesh, double Scale);
	static double PreScaleOf(const UInstancedStaticMeshComponent* Mesh);

	/** The copies in the meshes now, by kind (tests). */
	TMap<ES47FloraKind, int32> Drawn() const;
	/** Opt-in highway audit: last fill candidates, omitted invisible copies and actual GPU upload. */
	void AuditDrawCounts(TArray<FString>& Lines) const;
	/** A cell's copies of a kind (tests): made as the web version makes them. */
	const FKindCell& CellOf(int32 I, int32 J, int32 Ki) { return Cell(I, J, Ki); }
	bool Shown() const;
	/** Tests: how many of the eight desert meshes this patch has in use (0 until it has first been shown in Freeform; then 8 or 0). */
	int32 DesertInUse() const { return bDesertOn ? DesertMeshes() : 0; }
	/** Tests: whether the creosote stands in its models (only once it has first been shown in Freeform). */
	bool CreosoteModelsInUse() const { return bCreosoteOn; }
	/** Tests: one copy of each desert plant, and of each creosote model, on an arc before an eye (world terms, three's); how many stand. They stay until the end of the run. */
	int32 TestDesertArc(const FVector& Eye, const FVector& Look, double Radius);

private:
	TMap<int64, TArray<TOptional<FKindCell>>> Cells;
	FVector2D At = FVector2D(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
	int32 Q = -1; // the tier the meshes were filled for (0 high, 1 low)
	bool bDirty = true;
	TArray<FBox2D> Indoor;
	FBox2D IndoorExtent=FBox2D(ForceInit);
	uint16 IndoorSeen=0;
	struct FBucket { TArray<FS47FloraRect> B, W; };
	TMap<int64, FBucket> Bucket;
	bool bWalked = false, bSeamed = false, bSpilt = false;
	struct FNext { int32 Kind = 0, At = 0; } Next;
	bool bPending = false;
	// where the last fill was (patch terms) and whether the near plants cast shadows (not in Low)
	double FillX = 0, FillZ = 0;
	bool bShadowNear = false;
	// Freeform's rocks: whether their mesh was looked for, its scale for a metre across and where its foot is (metres per unit of scale)
	bool bRockTried = false;
	double RockUnit = 0, RockFoot = 0;
	// Freeform's desert plants: whether their meshes were looked for, and whether they are in use (all eight, or the old succulents stay)
	bool bDesertTried = false, bDesertOn = false;
	// Freeform's creosote: the same, for its three models apart from the eight (with one of them missing the old cards stay)
	bool bCreosoteTried = false, bCreosoteOn = false;
	uint32 BushStamp = 0;   // NATURE-20261201: S47Nature::BushTint's stamp the cells were made with
	// NATURE-20261201 round 8: the creosote MID's Map as last set (the MID, the atlas wanted and s47.look.Nature then): set again only on a change
	TWeakObjectPtr<UMaterialInstanceDynamic> CreosoteMapMid;
	TWeakObjectPtr<UTexture> CreosoteMapWant;
	int8 CreosoteMapOn = -1;
	// MEGAPLANTS-20261123: the greasewood among the creosote (S47Megaplants.h): its meshes beside the creosote's once wanted, whether they
	// were looked for and are in use now; whether this patch is in the road's terms (the road's and SARO's: -1 not asked yet); and each
	// variant's copies of a fill, kept so that a fill allocates nothing new.
	TSharedPtr<S47Megaplants::FSet> Grease;
	bool bGreaseTried = false, bGreaseOn = false;
	int8 GreaseTerms = -1;
	TArray<TArray<FTransform>> GreaseT;
	void EnsureGreasewood();
	/** A fill's creosote copies (M, Cc, Pt, N as Fill has them): those in greasewood out to the greasewood's meshes, the rest kept. */
	void PutGrease(TArray<float>& M, TArray<float>& Cc, TArray<uint8>& Pt, int32& N);
	static int32 DesertMeshes();
	/** Tests only: copies put in with a kind's own at each fill (TestDesertArc). */
	struct FTestCopy { int32 Ki = 0; uint8 Part = 0; float M[16] = {}; float Cl[3] = {}; };
	TArray<FTestCopy> TestCopies;

	int64 Key(int32 I, int32 J) const { return int64(I + 40000) * 80000 + int64(J + 40000); }
	double NoiseAt(double X, double Z, int32 Ki, double Terrain = 1) const;
	double CoverAt(double X, double Z, int32 Ki, double Noise);
	const FKindCell& Cell(int32 I, int32 J, int32 Ki);
	TArray<float> Nurses(int32 I, int32 J, const TArray<int32>& Kinds);
	FKindCell Make(int32 I, int32 J, int32 Ki);
	bool Ahead(double Px, double Pz);
	void Fill(double Px, double Pz, bool bLow, bool bAll = false);

	// ---------- Unreal ----------
	TWeakObjectPtr<AS47Web> Web;
	int32 Group = -1;
	/** a kind's mesh: the export's for the first of a pair, one of its own for the second */
	struct FLayerPart { TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh, Shadow; };
	/** Parts: a desert species' meshes, one to a variant, under one Mid; its copies go to them by FKindCell::Part.
	 *  PartMid: the creosote's models' one, beside Mid, which stays the old cards' (Story's). */
	struct FLayer { TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh, Shadow; TWeakObjectPtr<UMaterialInstanceDynamic> Mid, PartMid; double Reach = 0; int32 N = 0, Candidates = 0, Omitted = 0, EndCull = 0; TArray<FLayerPart> Parts; };
	TArray<FLayer> Layers;
	void Put(int32 Ki, const TArray<float>& M, const TArray<float>& C, const TArray<uint8>& Pt, int32 N);
	void PutMesh(const FLayer& L, UInstancedStaticMeshComponent* I, UInstancedStaticMeshComponent* Sh, int32 Ki, const TArray<float>& M, const TArray<float>& C, int32 N);
	void DropShadows();
	void EnsureRocks();
	void EnsureDesert();
	void EnsureCreosote();
	/** Whether a kind's copies go to its Parts now, not its Mesh. */
	bool UsesParts(int32 Ki) const;
};
