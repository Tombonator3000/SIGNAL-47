#include "S47TownLots.h"

#include "S47Fab1116.h"
#include "S47GroundEdits.h"
#include "S47TownSites.h"
#include "S47Fab1123.h"
#include "S47Legs.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47TownMap.h"
#include "S47TownStairs.h"
#include "S47TownWalls.h"
#include "S47Web.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Parse.h"
#include "StaticMeshResources.h"
#include "UObject/UObjectGlobals.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47TownLots, Log, All);

namespace S47TownLotsLocal
{
	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	const TCHAR* const GravelPkg = TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel");
	const TCHAR* const AsphaltPkg = TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphalt");
	constexpr uint32 TerraceTop = 0x9a8a70, GravelTop = 0x9c8f78, AsphaltTop = 0x4a4743, LotBank = 0x8e826d, RailMetal = 0x3d3934;

	// What each kit drew last, by key ("lots:<place>"), taken away when the place is built again.
	TMap<FString, TArray<TWeakObjectPtr<USceneComponent>>>& Drawn()
	{
		static TMap<FString, TArray<TWeakObjectPtr<USceneComponent>>> Map;
		return Map;
	}

	uint32 WallDefault(const FString& Kind)
	{
		if (Kind.Contains(TEXT("stone"))) return 0x8a8277;
		if (Kind.Contains(TEXT("concrete")) || Kind.Contains(TEXT("block"))) return 0x9b978d;
		return 0xa47e5c; // adobe
	}
	bool IsAsphalt(const FString& Surface) { return Surface.Contains(TEXT("asphalt")); }

	// PCG-LOOK2-20261124: the pads' and drives' tops and banks in the ground materials the game ships (styles.json: a terrace's wall kind
	// "top_material", a lot's or drive's surface "ground_material" and "bank_material", the Caliche street's M_CS_*), its retaining wall
	// in the wall kind's world-aligned "surface" (the farm's stucco, tinted by the kind's colour and a little per id). A path this build
	// does not have, or s47.townmap.Surfaces 0: the flat colours, as before. The Caliche maps are painted six metres a tile.
	constexpr double GroundTile = 6.0;
	bool SurfacesOn()
	{
		static IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.townmap.Surfaces"));
		return !V || V->GetInt() != 0;
	}
	UMaterialInterface* GroundMaterial(const FS47MapStyle* S, const TCHAR* Key)
	{
		if (!S || !SurfacesOn()) return nullptr;
		FString Path = S->T(Key).TrimStartAndEnd(), Pkg, Obj;
		if (Path.IsEmpty() || !Path.StartsWith(TEXT("/"))) return nullptr;
		if (Path.Split(TEXT("."), &Pkg, &Obj)) { if (Obj.IsEmpty()) return nullptr; }
		else { Pkg = Path; Path += TEXT(".") + FPackageName::GetShortName(Pkg); }
		if (!FPackageName::IsValidLongPackageName(Pkg) || !FPackageName::DoesPackageExist(Pkg)) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	FVector2f GroundUV(double X, double Z) { return FVector2f(float(X / GroundTile), float(Z / GroundTile)); }

	FVector2D Perp(const FVector2D& U) { return FVector2D(-U.Y, U.X); }

	/** Where the ray C + Dir*t leaves the polygon for the last time: the largest t >= 0 on its edges (0 if it meets none).
	 *  A drive starts here, not at the furthest corner along Dir, which on a turned lot, a triangle or an L lies past the pad's edge. */
	double RayExit(const TArray<FVector2D>& Poly, const FVector2D& C, const FVector2D& Dir)
	{
		double Best = 0;
		for (int32 I = 0, N = Poly.Num(); I < N; ++I)
		{
			const FVector2D P = Poly[I], E = Poly[(I + 1) % N] - P, W = P - C;
			const double Den = FVector2D::CrossProduct(Dir, E);
			if (FMath::Abs(Den) < 1e-12) continue;   // parallel: its ends are met by the edges beside it
			const double T = FVector2D::CrossProduct(W, E) / Den, U = FVector2D::CrossProduct(W, Dir) / Den;
			if (U >= -1e-9 && U <= 1 + 1e-9 && T > Best) Best = T;
		}
		return Best;
	}

	TArray<FVector2D> Clean(const TArray<FVector2D>& Poly)
	{
		TArray<FVector2D> Out;
		Out.Reserve(Poly.Num());
		for (const FVector2D& P : Poly) if (Out.IsEmpty() || FVector2D::DistSquared(Out.Last(), P) > 1e-12) Out.Add(P);
		while (Out.Num() > 1 && FVector2D::DistSquared(Out[0], Out.Last()) <= 1e-12) Out.Pop();
		return Out;
	}

	/** One level pad: a lot or a terrace. */
	struct FPad
	{
		FString Id, Style;               // Style: a lot's surface, a terrace's wall
		TArray<FVector2D> Poly;
		double Top = 0;
		bool bLot = false, bRail = false;
		TArray<TPair<FVector2D, double>> Gaps;   // stair ends on this pad: where no collider or rail goes, and how far round
		// for the drawing: the rail's posts (x, z, drop) on each edge and the highest wall
		TArray<TArray<FVector2D>> RailRuns;
	};
	struct FDecal { FString Name; FVector2D Mid = FVector2D::ZeroVector, Out = FVector2D(1, 0); double HalfAlong = 1, HalfAcross = 1, Y = 0; bool bAsphalt = false; FString Material; };
	struct FDrive { FString Id; FVector2D Low = FVector2D::ZeroVector, Dir = FVector2D(1, 0); double Width = 3, Length = 1, Y0 = 0, Y1 = 0; FString Surface; };

	double DriveY(const FS47TownPlan& Plan, const FDrive& D, double T)
	{
		const FVector2D P = D.Low + D.Dir * T;
		const double K = D.Length > 1e-6 ? FMath::Clamp(T / D.Length, 0.0, 1.0) : 0.0;
		return FMath::Max(FMath::Lerp(D.Y0, D.Y1, K), Plan.GroundY(P.X, P.Y) + 0.02);
	}

	bool NearGap(const FPad& Pad, const FVector2D& P)
	{
		for (const TPair<FVector2D, double>& G : Pad.Gaps) if (FVector2D::Distance(G.Key, P) < G.Value) return true;
		return false;
	}

	FS47PlanBox Box(const FString& Id, const FString& Owner, const FBox2D& B, double MinY = -1e9, double MaxY = 1e9)
	{
		FS47PlanBox R; R.Id = Id; R.Owner = Owner; R.MinX = B.Min.X; R.MaxX = B.Max.X; R.MinZ = B.Min.Y; R.MaxZ = B.Max.Y; R.MinY = MinY; R.MaxY = MaxY;
		return R;
	}

	/** The walk data of one pad: floors, zones, the edge's colliders, a hide; the rail's runs for the drawing. */
	void PlanPad(FS47TownPlan& Plan, FPad& Pad, TArray<FS47PlanFloor>& OutFloors)
	{
		using namespace S47TownLots;
		TArray<FBox2D> Strips;
		BandStrips(Pad.Poly, FLOOR_BAND, Strips);
		for (const FBox2D& B : Strips)
		{
			FS47PlanFloor F; F.Id = Plan.WalkId(Pad.Id); F.Owner = Pad.Id; F.Axis = TEXT("x");
			F.MinX = B.Min.X; F.MaxX = B.Max.X; F.MinZ = B.Min.Y; F.MaxZ = B.Max.Y; F.Y0 = F.Y1 = Pad.Top;
			Plan.AddFloor(F); OutFloors.Add(F);
		}
		Strips.Reset();
		BandStrips(OffsetPolygon(Pad.Poly, 0.6), S47TownMap::STRIP, Strips);
		for (const FBox2D& B : Strips) Plan.AddZone(Box(Plan.WalkId(Pad.Id), Pad.Id, B));
		const double Sign = Area(Pad.Poly) >= 0 ? 1.0 : -1.0;
		double Tallest = 0; FVector2D TallAt = FVector2D::ZeroVector, TallOut = FVector2D::ZeroVector;
		const int32 N = Pad.Poly.Num();
		for (int32 I = 0; I < N; ++I)
		{
			const FVector2D A = Pad.Poly[I], B = Pad.Poly[(I + 1) % N];
			const double L = FVector2D::Distance(A, B);
			if (L < 1e-6) continue;
			const FVector2D U = (B - A) / L, Out = FVector2D(U.Y, -U.X) * Sign;
			const auto Drop = [&](const FVector2D& P) { const FVector2D G = P + Out * 0.3; return Pad.Top - Plan.GroundY(G.X, G.Y); };
			TArray<FBox2D> Pieces;
			EdgeStrips(A + Out * 0.12, B + Out * 0.12, 0.24, Pieces);
			for (const FBox2D& Pc : Pieces)
			{
				const FVector2D C = Pc.GetCenter();
				const double T = FMath::Clamp(FVector2D::DotProduct(C - A, U), 0.0, L);
				const FVector2D On = A + U * T;
				if (NearGap(Pad, On)) continue;
				const double D = Drop(On);
				const bool bRailHere = Pad.bRail && D > RAIL_DROP;
				if (D <= HOLD_UNDER && !bRailHere) continue;
				Plan.AddCollider(Box(Plan.WalkId(Pad.Id), Pad.Id, Pc, -1e9, bRailHere ? 1e9 : Pad.Top - HOLD_UNDER));
			}
			// the rail's posts: at most 1.5 m apart, a run broken where the edge is low or a stair comes up
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(L / S47TownMap::STRIP));
			TArray<FVector2D> Run;
			for (int32 K = 0; K <= Steps; ++K)
			{
				const FVector2D P = A + U * (L * K / Steps);
				const double D = Drop(P);
				if (D > Tallest) { Tallest = D; TallAt = P; TallOut = Out; }
				const bool bPost = Pad.bRail && D > RAIL_DROP && !NearGap(Pad, P);
				if (bPost) Run.Add(P);
				if ((!bPost || K == Steps) && Run.Num() > 0) { if (Run.Num() > 1) Pad.RailRuns.Add(Run); Run.Reset(); }
			}
		}
		// Somewhere to crouch out of sight of the top: at the foot of its highest wall (the building rule's hiding places).
		if (Tallest >= 1.2)
		{
			FS47PlanHide H; H.Id = Plan.WalkId(Pad.Id); H.Owner = Pad.Id; H.Kind = TEXT("wall_corner");
			const FVector2D P = TallAt + TallOut * 0.6;
			H.Pos = FVector(P.X, Plan.GroundY(P.X, P.Y), P.Y);
			Plan.AddHide(H);
		}
	}

	void DrawPad(S47TownLots::Draw::FKit& K, const FS47TownPlan& Plan, const FPad& Pad, const FString& Place)
	{
		using namespace S47TownLots;
		Draw::FMesh M;
		TArray<int32> Tris;
		const double Y = Pad.Top;
		const FVector Up(0, 1, 0);
		if (Triangulate(Pad.Poly, Tris))
			for (int32 I = 0; I + 2 < Tris.Num(); I += 3)
			{
				const FVector2D& A = Pad.Poly[Tris[I]]; const FVector2D& B = Pad.Poly[Tris[I + 1]]; const FVector2D& C = Pad.Poly[Tris[I + 2]];
				M.Tri(0, FVector(A.X, Y, A.Y), FVector(B.X, Y, B.Y), FVector(C.X, Y, C.Y), GroundUV(A.X, A.Y), GroundUV(B.X, B.Y), GroundUV(C.X, C.Y), Up);
			}
		else UE_LOG(LogS47TownLots, Warning, TEXT("S47 townmap lots: %s %s: the polygon would not triangulate; its top is not drawn"), *Place, *Pad.Id);
		// the sides: from the top down into the ground, a metre at a time so the foot follows the land
		const double Sign = Area(Pad.Poly) >= 0 ? 1.0 : -1.0;
		const int32 N = Pad.Poly.Num();
		double Along = 0, Foot = Y;
		for (int32 I = 0; I < N; ++I)
		{
			const FVector2D A = Pad.Poly[I], B = Pad.Poly[(I + 1) % N];
			const double L = FVector2D::Distance(A, B);
			if (L < 1e-6) continue;
			const FVector2D U = (B - A) / L, Out = FVector2D(U.Y, -U.X) * Sign;
			const int32 Segs = FMath::Max(1, FMath::CeilToInt(L));
			for (int32 S = 0; S < Segs; ++S)
			{
				const FVector2D P0 = A + U * (L * S / Segs), P1 = A + U * (L * (S + 1) / Segs);
				const double G0 = FMath::Min(Plan.GroundY(P0.X, P0.Y), Y) - 0.3, G1 = FMath::Min(Plan.GroundY(P1.X, P1.Y), Y) - 0.3;
				Foot = FMath::Min(Foot, FMath::Min(G0, G1) + 0.3);
				const float U0 = float((Along + L * S / Segs) / GroundTile), U1 = float((Along + L * (S + 1) / Segs) / GroundTile);
				M.Quad(1, FVector(P0.X, Y, P0.Y), FVector(P1.X, Y, P1.Y), FVector(P1.X, G1, P1.Y), FVector(P0.X, G0, P0.Y),
					FVector2f(U0, float(-Y / GroundTile)), FVector2f(U1, float(-Y / GroundTile)), FVector2f(U1, float(-G1 / GroundTile)), FVector2f(U0, float(-G0 / GroundTile)), FVector(Out.X, 0, Out.Y));
			}
			Along += L;
		}
		const uint32 TopHex = Pad.bLot ? (IsAsphalt(Pad.Style) ? AsphaltTop : GravelTop) : Draw::StyleColour(Plan, TEXT("walls"), Pad.Style, TEXT("top_colour"), TerraceTop);
		const uint32 SideHex = Pad.bLot ? LotBank : Draw::StyleColour(Plan, TEXT("walls"), Pad.Style, TEXT("colour"), WallDefault(Pad.Style));
		// PCG-LOOK2-20261124: the ground materials and the retaining wall's surface, where the styles name them (GroundMaterial above)
		const FS47MapStyle* Ws = Pad.bLot ? nullptr : Plan.Style(TEXT("walls"), Pad.Style);
		const FS47MapStyle* Ss = Pad.bLot ? Plan.Style(TEXT("surfaces"), Pad.Style) : nullptr;
		UMaterialInterface* TopM = Pad.bLot ? GroundMaterial(Ss, TEXT("ground_material")) : GroundMaterial(Ws, TEXT("top_material"));
		UMaterialInterface* SideM = Pad.bLot ? GroundMaterial(Ss, TEXT("bank_material")) : nullptr;
		if (!Pad.bLot && K.Under)
		{
			const double FootCm = K.Under->GetComponentTransform().TransformPosition(S47Three::ToUE(FVector(0, Foot, 0))).Z;
			SideM = S47TownKit::SurfaceMaterial(K.Web, S47TownKit::SurfaceOf(Ws, TEXT("surface")), S47TownKit::IdTint(SideHex, Pad.Id), FootCm);
		}
		Draw::Mesh(K, FString::Printf(TEXT("TownMap_%s_%s"), *Place, *Pad.Id), M, TopM ? TopM : Draw::Colour(K, TopHex), SideM ? SideM : Draw::Colour(K, SideHex));
		// the rail: posts, a top rail and a mid rail
		for (const TArray<FVector2D>& Run : Pad.RailRuns)
		{
			for (int32 I = 0; I < Run.Num(); ++I)
			{
				Draw::Box(K, RailMetal, FVector(Run[I].X, Y + 0.5, Run[I].Y), FVector(0.06, 0.06, 1.0), 0);
				if (I + 1 < Run.Num()) for (const double H : { 0.95, 0.5 })
					Draw::Bar(K, RailMetal, FVector(Run[I].X, Y + H, Run[I].Y), FVector(Run[I + 1].X, Y + H, Run[I + 1].Y), 0.045);
			}
		}
	}

	void DrawDrive(S47TownLots::Draw::FKit& K, const FS47TownPlan& Plan, const FDrive& D, const FString& Place)
	{
		using namespace S47TownLots;
		Draw::FMesh M;
		const FVector2D Side = Perp(D.Dir) * (D.Width * 0.5);
		const int32 Rows = FMath::Max(1, FMath::CeilToInt(D.Length));
		for (int32 R = 0; R < Rows; ++R)
		{
			const double T0 = D.Length * R / Rows, T1 = D.Length * (R + 1) / Rows;
			const FVector2D C0 = D.Low + D.Dir * T0, C1 = D.Low + D.Dir * T1;
			const double Y0 = DriveY(Plan, D, T0) + 0.01, Y1 = DriveY(Plan, D, T1) + 0.01;
			const FVector A(C0.X - Side.X, Y0, C0.Y - Side.Y), B(C0.X + Side.X, Y0, C0.Y + Side.Y), C(C1.X + Side.X, Y1, C1.Y + Side.Y), E(C1.X - Side.X, Y1, C1.Y - Side.Y);
			M.Quad(0, A, B, C, E, GroundUV(A.X, A.Z), GroundUV(B.X, B.Z), GroundUV(C.X, C.Z), GroundUV(E.X, E.Z), FVector(0, 1, 0));
			for (const double S : { -1.0, 1.0 })
			{
				const FVector2D P0 = C0 + Side * S, P1 = C1 + Side * S;
				const double G0 = FMath::Min(Plan.GroundY(P0.X, P0.Y), Y0) - 0.25, G1 = FMath::Min(Plan.GroundY(P1.X, P1.Y), Y1) - 0.25;
				const FVector2D N = Perp(D.Dir) * S;
				M.Quad(1, FVector(P0.X, Y0, P0.Y), FVector(P1.X, Y1, P1.Y), FVector(P1.X, G1, P1.Y), FVector(P0.X, G0, P0.Y),
					FVector2f(float(T0 / GroundTile), float(-Y0 / GroundTile)), FVector2f(float(T1 / GroundTile), float(-Y1 / GroundTile)), FVector2f(float(T1 / GroundTile), float(-G1 / GroundTile)), FVector2f(float(T0 / GroundTile), float(-G0 / GroundTile)), FVector(N.X, 0, N.Y));
			}
		}
		const uint32 Hex = IsAsphalt(D.Surface) ? AsphaltTop : GravelTop;
		const FS47MapStyle* Ss = Plan.Style(TEXT("surfaces"), D.Surface);
		UMaterialInterface* TopM = GroundMaterial(Ss, TEXT("ground_material"));
		UMaterialInterface* SideM = GroundMaterial(Ss, TEXT("bank_material"));
		Draw::Mesh(K, FString::Printf(TEXT("TownMap_%s_%s_drive"), *Place, *D.Id), M, TopM ? TopM : Draw::Colour(K, Hex), SideM ? SideM : Draw::Colour(K, LotBank));
	}

	// S47Lived's lot: a decal straight down, its local Y across the frontage, its local Z out to the road, gravel or old asphalt, then
	// dressed by FAB as Caliche's lots are (S47Fab1116 the asphalt, S47Fab1123 the gravel; each leaves a lot it does not know alone).
	void DrawDecal(S47TownLots::Draw::FKit& K, const FDecal& Dc)
	{
		const FString Pkg = Dc.Material.IsEmpty() ? FString(Dc.bAsphalt ? AsphaltPkg : GravelPkg) : Dc.Material;
		if (!FPackageName::DoesPackageExist(Pkg)) return;
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *(Pkg + TEXT(".") + FPackageName::GetShortName(Pkg)), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mat) return;
		const FName Name = MakeUniqueObjectName(K.Web, UDecalComponent::StaticClass(), FName(*Dc.Name));
		UDecalComponent* D = NewObject<UDecalComponent>(K.Web, Name);
		D->SetDecalMaterial(Mat); D->SetFadeScreenSize(0.f); D->SortOrder = -1;
		D->DecalSize = FVector(250.f, float(Dc.HalfAcross * 100 + 30), float(Dc.HalfAlong * 100 + 30));
		S47TownLots::Draw::Keep(K, D, Dc.Name);
		const FVector OutUE = S47Three::DirToUE(FVector(Dc.Out.X, 0, Dc.Out.Y));
		D->SetRelativeLocationAndRotation(S47Three::ToUE(FVector(Dc.Mid.X, Dc.Y, Dc.Mid.Y)), FRotationMatrix::MakeFromXZ(FVector(0, 0, -1), OutUE).Rotator());
		if (Dc.bAsphalt) S47Fab1116::DressLot(K.Web, D);
		else S47Fab1123::DressLot(K.Web, D);
	}
}

// ---------------------------------------------------------------- polygons

double S47TownLots::Area(const TArray<FVector2D>& Poly)
{
	double A = 0;
	for (int32 I = 0, N = Poly.Num(); I < N; ++I) { const FVector2D& P = Poly[I]; const FVector2D& Q = Poly[(I + 1) % N]; A += P.X * Q.Y - Q.X * P.Y; }
	return A * 0.5;
}

FVector2D S47TownLots::Centroid(const TArray<FVector2D>& Poly)
{
	const double A = Area(Poly);
	if (FMath::Abs(A) < 1e-9)
	{
		FVector2D S = FVector2D::ZeroVector;
		for (const FVector2D& P : Poly) S += P;
		return Poly.Num() ? S / Poly.Num() : S;
	}
	double Cx = 0, Cz = 0;
	for (int32 I = 0, N = Poly.Num(); I < N; ++I)
	{
		const FVector2D& P = Poly[I]; const FVector2D& Q = Poly[(I + 1) % N];
		const double F = P.X * Q.Y - Q.X * P.Y;
		Cx += (P.X + Q.X) * F; Cz += (P.Y + Q.Y) * F;
	}
	return FVector2D(Cx / (6 * A), Cz / (6 * A));
}

bool S47TownLots::Inside(const TArray<FVector2D>& Poly, double X, double Z)
{
	bool bIn = false;
	for (int32 I = 0, J = Poly.Num() - 1; I < Poly.Num(); J = I++)
	{
		const FVector2D& A = Poly[I]; const FVector2D& B = Poly[J];
		if ((A.Y > Z) != (B.Y > Z) && X < (B.X - A.X) * (Z - A.Y) / (B.Y - A.Y) + A.X) bIn = !bIn;
	}
	return bIn;
}

TArray<FVector2D> S47TownLots::OffsetPolygon(const TArray<FVector2D>& In, double D, double MiterLimit)
{
	const TArray<FVector2D> Poly = S47TownLotsLocal::Clean(In);
	const int32 N = Poly.Num();
	if (N < 3 || D == 0) return Poly;
	const double Sign = Area(Poly) >= 0 ? 1.0 : -1.0;
	const auto Normal = [&](int32 I)
	{
		const FVector2D E = Poly[(I + 1) % N] - Poly[I];
		const double L = E.Size();
		return L > 1e-12 ? FVector2D(E.Y, -E.X) / L * Sign : FVector2D::ZeroVector;   // outward
	};
	TArray<FVector2D> Out;
	Out.Reserve(N);
	const double MaxLen = FMath::Abs(D) * FMath::Max(MiterLimit, 1.0);
	for (int32 I = 0; I < N; ++I)
	{
		const FVector2D N1 = Normal((I + N - 1) % N), N2 = Normal(I);
		const double C = FVector2D::DotProduct(N1, N2);
		FVector2D V = 1 + C < 1e-9 ? N1 * D : (N1 + N2) * (D / (1 + C));
		const double Len = V.Size();
		if (Len > MaxLen) V *= MaxLen / Len;
		Out.Add(Poly[I] + V);
	}
	return Out;
}

bool S47TownLots::Triangulate(const TArray<FVector2D>& Poly, TArray<int32>& OutTris)
{
	OutTris.Reset();
	const int32 N = Poly.Num();
	if (N < 3) return false;
	TArray<int32> V;
	V.Reserve(N);
	const bool bCcw = Area(Poly) >= 0;
	for (int32 I = 0; I < N; ++I) V.Add(bCcw ? I : N - 1 - I);
	const auto Cross = [](const FVector2D& A, const FVector2D& B, const FVector2D& C) { return (B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X); };
	int32 Guard = 0;
	while (V.Num() > 3 && Guard++ < N * N + 8)
	{
		bool bCut = false;
		for (int32 I = 0; I < V.Num(); ++I)
		{
			const int32 Ia = V[(I + V.Num() - 1) % V.Num()], Ib = V[I], Ic = V[(I + 1) % V.Num()];
			const FVector2D& A = Poly[Ia]; const FVector2D& B = Poly[Ib]; const FVector2D& C = Poly[Ic];
			if (Cross(A, B, C) <= 1e-12) continue;   // reflex or flat: not an ear
			bool bEmpty = true;
			for (const int32 J : V)
			{
				if (J == Ia || J == Ib || J == Ic) continue;
				const FVector2D& P = Poly[J];
				if (Cross(A, B, P) >= 0 && Cross(B, C, P) >= 0 && Cross(C, A, P) >= 0) { bEmpty = false; break; }
			}
			if (!bEmpty) continue;
			OutTris.Append({ Ia, Ib, Ic });
			V.RemoveAt(I);
			bCut = true;
			break;
		}
		if (!bCut)
		{
			// only flat corners left (collinear points): drop one and go on; anything else is not simple
			bool bFlat = false;
			for (int32 I = 0; I < V.Num() && !bFlat; ++I)
				if (FMath::Abs(Cross(Poly[V[(I + V.Num() - 1) % V.Num()]], Poly[V[I]], Poly[V[(I + 1) % V.Num()]])) <= 1e-12) { V.RemoveAt(I); bFlat = true; }
			if (!bFlat) return false;
		}
	}
	if (V.Num() == 3 && Cross(Poly[V[0]], Poly[V[1]], Poly[V[2]]) > 1e-12) OutTris.Append({ V[0], V[1], V[2] });
	return OutTris.Num() > 0;
}

void S47TownLots::BandStrips(const TArray<FVector2D>& Poly, double Band, TArray<FBox2D>& Out)
{
	const int32 N = Poly.Num();
	if (N < 3 || Band <= 0) return;
	double Z0 = Poly[0].Y, Z1 = Poly[0].Y;
	for (const FVector2D& P : Poly) { Z0 = FMath::Min(Z0, P.Y); Z1 = FMath::Max(Z1, P.Y); }
	TArray<double> Xs;
	const int32 Bands = FMath::Max(1, FMath::CeilToInt((Z1 - Z0) / Band - 1e-9));
	for (int32 K = 0; K < Bands; ++K)
	{
		const double Za = Z0 + (Z1 - Z0) * K / Bands, Zb = Z0 + (Z1 - Z0) * (K + 1) / Bands, Zc = (Za + Zb) * 0.5;
		Xs.Reset();
		for (int32 I = 0; I < N; ++I)
		{
			const FVector2D& A = Poly[I]; const FVector2D& B = Poly[(I + 1) % N];
			if ((A.Y <= Zc) != (B.Y <= Zc)) Xs.Add(A.X + (Zc - A.Y) / (B.Y - A.Y) * (B.X - A.X));
		}
		Xs.Sort();
		for (int32 I = 0; I + 1 < Xs.Num(); I += 2) if (Xs[I + 1] - Xs[I] > 1e-6) Out.Add(FBox2D(FVector2D(Xs[I], Za), FVector2D(Xs[I + 1], Zb)));
	}
}

void S47TownLots::EdgeStrips(const FVector2D& A, const FVector2D& B, double Thick, TArray<FBox2D>& Out)
{
	const FVector2D D = B - A;
	const double L = D.Size();
	if (L < 1e-6) return;
	const FVector2D U = D / L, Grow(Thick * 0.5, Thick * 0.5);
	const double Minor = FMath::Min(FMath::Abs(U.X), FMath::Abs(U.Y));
	const double Piece = Minor < 0.02 ? S47TownMap::STRIP : FMath::Min(S47TownMap::STRIP, 0.25 / Minor);
	const int32 N = FMath::Max(1, FMath::CeilToInt(L / Piece - 1e-9));
	for (int32 K = 0; K < N; ++K)
	{
		const FVector2D P = A + D * (double(K) / N), Q = A + D * (double(K + 1) / N);
		Out.Add(FBox2D(FVector2D(FMath::Min(P.X, Q.X), FMath::Min(P.Y, Q.Y)) - Grow, FVector2D(FMath::Max(P.X, Q.X), FMath::Max(P.Y, Q.Y)) + Grow));
	}
}

double S47TownLots::TopAuto(const TArray<FVector2D>& Poly, TFunctionRef<double(double, double)> Ground, double Lift, double* OutLow, FVector2D* OutHighAt)
{
	double Hi = -TNumericLimits<double>::Max(), Lo = TNumericLimits<double>::Max();
	FVector2D HiAt = FVector2D::ZeroVector;
	const auto Take = [&](double X, double Z) { const double Y = Ground(X, Z); if (Y > Hi) { Hi = Y; HiAt = FVector2D(X, Z); } Lo = FMath::Min(Lo, Y); };
	const int32 N = Poly.Num();
	if (N == 0) return std::numeric_limits<double>::quiet_NaN();
	FBox2D Bd(ForceInit);
	for (const FVector2D& P : Poly) Bd += P;
	// half a metre apart; on a very big polygon fewer (at most some 40 000 samples inside)
	const double Step = FMath::Max(0.5, FMath::Sqrt(FMath::Max(Bd.GetArea(), 0.0) / 40000.0));
	for (int32 I = 0; I < N; ++I)
	{
		const FVector2D A = Poly[I], B = Poly[(I + 1) % N];
		const int32 K = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(A, B) / Step));
		for (int32 J = 0; J < K; ++J) { const FVector2D P = A + (B - A) * (double(J) / K); Take(P.X, P.Y); }
	}
	for (double X = Bd.Min.X; X <= Bd.Max.X + 1e-9; X += Step)
		for (double Z = Bd.Min.Y; Z <= Bd.Max.Y + 1e-9; Z += Step)
			if (Inside(Poly, X, Z)) Take(X, Z);
	if (OutLow) *OutLow = Lo;
	if (OutHighAt) *OutHighAt = HiAt;
	return Hi + Lift;
}

double S47TownLots::LevelY(const FS47TownPlan& Plan, const FString& Id)
{
	return Plan.HasLevel(Id) ? Plan.LevelY(Id) : std::numeric_limits<double>::quiet_NaN();
}

// ---------------------------------------------------------------- the tool

bool S47TownLots::Run(FS47TownPlan& Plan, AS47Web* Web)
{
	using namespace S47TownLotsLocal;
	bool bOk = true;
	const FString& Place = Plan.Map.Place;
	const auto Ground = [&Plan](double X, double Z) { return Plan.GroundY(X, Z); };
	TArray<FPad> Pads;
	const auto GapsFor = [&Plan](FPad& Pad)
	{
		for (const FS47MapStair& S : Plan.Map.Stairs)
		{
			const double R = FMath::Max(S.Width, 0.9) * 0.5 + 0.4;
			if (S.FromOn == Pad.Id) Pad.Gaps.Add({ S.From, R });
			if (S.ToOn == Pad.Id) Pad.Gaps.Add({ S.To, R });
		}
	};
	for (const FS47MapLot& L : Plan.Map.Lots)
	{
		FPad Pad; Pad.Id = L.Id; Pad.Style = L.Surface; Pad.bLot = true; Pad.Poly = Clean(L.Polygon);
		if (Pad.Poly.Num() < 3) { Plan.Fail(L.Id, TEXT("lot polygon has fewer than 3 points")); bOk = false; continue; }
		// FILL ONLY: the pad lies over the highest ground under it, never cut into the land
		Pad.Top = TopAuto(Pad.Poly, Ground, S47TownLots::LOT_LIFT);
		Plan.SetLevel(L.Id, Pad.Top);
		GapsFor(Pad);
		Pads.Add(MoveTemp(Pad));
	}
	for (const FS47MapTerrace& T : Plan.Map.Terraces)
	{
		FPad Pad; Pad.Id = T.Id; Pad.Style = T.Wall; Pad.bRail = T.bRail; Pad.Poly = Clean(T.Polygon);
		if (Pad.Poly.Num() < 3) { Plan.Fail(T.Id, TEXT("terrace polygon has fewer than 3 points")); bOk = false; continue; }
		const double Auto = TopAuto(Pad.Poly, Ground, S47TownLots::TERRACE_LIFT);
		if (T.bTopAuto)
		{
			// (the loader may have resolved it first; the higher of the two, so it still never cuts)
			const double Had = Plan.HasLevel(T.Id) ? Plan.LevelY(T.Id) : -TNumericLimits<double>::Max();
			Pad.Top = FMath::Max(Auto, FMath::IsNaN(Had) ? Auto : Had);
		}
		else if (T.Top < Auto - S47TownLots::TERRACE_LIFT - 1e-3)
		{
			Plan.Fail(T.Id, FString::Printf(TEXT("top %.2f is under the ground's %.2f: the tools fill, never cut; raised to %.2f"), T.Top, Auto - S47TownLots::TERRACE_LIFT, Auto));
			bOk = false;
			Pad.Top = Auto;
		}
		else Pad.Top = T.Top;
		Plan.SetLevel(T.Id, Pad.Top);
		GapsFor(Pad);
		Pads.Add(MoveTemp(Pad));
	}
	TArray<FS47PlanFloor> Floors;
	for (FPad& Pad : Pads) PlanPad(Plan, Pad, Floors);

	// Each lot on a road: a decal over the lot, and a drive from its side towards the road out to the road's edge.
	TArray<FDecal> Decals;
	TArray<FDrive> Drives;
	for (const FPad& Pad : Pads)
	{
		if (!Pad.bLot) continue;
		const FS47MapLot* L = Plan.FindLot(Pad.Id);
		const FVector2D C = Centroid(Pad.Poly);
		FVector2D Out(1, 0);
		double NearDist = -1, NearS = 0;
		if (L && !L->Road.IsEmpty())
		{
			if (!Plan.FindRoad(L->Road)) { Plan.Fail(Pad.Id, FString::Printf(TEXT("road \"%s\" is not in the map"), *L->Road)); bOk = false; }
			else
			{
				const FS47TownPlan::FNear Nr = Plan.RoadNearest(L->Road, C.X, C.Y);
				const FVector2D P = Plan.RoadAt(L->Road, Nr.S);
				if (FVector2D::Distance(P, C) > 1e-3) { Out = (P - C).GetSafeNormal(); NearDist = Nr.Dist; NearS = Nr.S; }
				else { Plan.Fail(Pad.Id, FString::Printf(TEXT("the lot stands on road \"%s\""), *L->Road)); bOk = false; }
			}
		}
		const FVector2D Across = Perp(Out);
		double A0 = TNumericLimits<double>::Max(), A1 = -A0, B0 = A0, B1 = -A0;
		for (const FVector2D& P : Pad.Poly) { const double A = FVector2D::DotProduct(P - C, Out), B = FVector2D::DotProduct(P - C, Across); A0 = FMath::Min(A0, A); A1 = FMath::Max(A1, A); B0 = FMath::Min(B0, B); B1 = FMath::Max(B1, B); }
		const FString Mat = Plan.Style(TEXT("surfaces"), Pad.Style) ? Plan.Style(TEXT("surfaces"), Pad.Style)->T(TEXT("decal")) : FString();
		FDecal Dc; Dc.Name = FString::Printf(TEXT("TownMapLot_%s_%s"), *Place, *Pad.Id); Dc.Out = Out; Dc.Mid = C + Out * ((A0 + A1) * 0.5) + Across * ((B0 + B1) * 0.5);
		Dc.HalfAlong = (A1 - A0) * 0.5; Dc.HalfAcross = (B1 - B0) * 0.5; Dc.Y = Pad.Top; Dc.bAsphalt = IsAsphalt(Pad.Style); Dc.Material = Mat;
		Decals.Add(Dc);
		if (NearDist < 0) continue;
		// the centre line's own exit from the pad (A1, the furthest corner, overshoots it on a turned lot, a triangle or an L)
		const double Exit = RayExit(Pad.Poly, C, Out);
		const double Edge = NearDist - Plan.RoadHalf(L->Road), Gap = Edge - Exit;
		if (Gap < -1.0) { Plan.Fail(Pad.Id, FString::Printf(TEXT("the lot reaches %.1f m into road \"%s\""), -Gap, *L->Road)); bOk = false; }
		Plan.AddLink({ Pad.Id, L->Road, Pad.Id + TEXT(":drive") });
		if (Gap <= 0.3) continue;
		FDrive D; D.Id = Pad.Id; D.Dir = Out; D.Surface = Pad.Style;
		D.Low = C + Out * (Exit - 0.3); D.Length = Gap + 0.6; D.Width = FMath::Clamp(B1 - B0, 3.0, 5.0);
		D.Y0 = Pad.Top; D.Y1 = Plan.RoadY(L->Road, NearS);
		if (FMath::IsNaN(D.Y1)) D.Y1 = Plan.GroundY(D.Low.X + Out.X * D.Length, D.Low.Y + Out.Y * D.Length);
		TArray<S47TownStairs::FCell> Cells;
		const TArray<double> Ends = { 0.0, D.Length };
		S47TownStairs::RampCells(D.Low, D.Dir, D.Width, D.Length, [&Plan, &D](double T) { return DriveY(Plan, D, T); }, Ends, Cells);
		for (const S47TownStairs::FCell& Cl : Cells)
		{
			FS47PlanFloor F; F.Id = Plan.WalkId(Pad.Id); F.Owner = Pad.Id; F.Axis = Cl.bAxisZ ? TEXT("z") : TEXT("x");
			F.MinX = Cl.Box.Min.X; F.MaxX = Cl.Box.Max.X; F.MinZ = Cl.Box.Min.Y; F.MaxZ = Cl.Box.Max.Y; F.Y0 = Cl.Y0; F.Y1 = Cl.Y1;
			Plan.AddFloor(F); Floors.Add(F);
		}
		FDecal Dd = Dc; Dd.Name += TEXT("_drive"); Dd.Mid = D.Low + Out * (D.Length * 0.5); Dd.HalfAlong = D.Length * 0.5; Dd.HalfAcross = D.Width * 0.5;
		Dd.Y = (D.Y0 + D.Y1) * 0.5;
		Decals.Add(Dd);
		Drives.Add(D);
	}

	// Bare ground: no desert plant on a lot, a terrace or a drive (a metre round them), whether or not the land is under them
	if (Web)
	{
		TArray<S47GroundEdits::FRect> LotBare, TerraceBare;
		const auto Add = [](const TArray<FVector2D>& Poly, TArray<S47GroundEdits::FRect>& Out)
		{
			TArray<FBox2D> Bands;
			S47TownLots::BandStrips(Poly, 4.0, Bands);   // the polygon as boxes (a lot may be an L or a triangle)
			for (const FBox2D& B : Bands)
			{
				S47GroundEdits::FRect R;
				R.X = B.GetCenter().X; R.Z = B.GetCenter().Y; R.HalfX = B.GetExtent().X + 1.0; R.HalfZ = B.GetExtent().Y + 1.0;
				Out.Add(R);
			}
		};
		for (const FPad& Pad : Pads) Add(Pad.Poly, Pad.bLot ? LotBare : TerraceBare);
		for (const FDrive& D : Drives)
		{
			S47GroundEdits::FRect R;
			const FVector2D M = D.Low + D.Dir * (D.Length * 0.5);
			R.X = M.X; R.Z = M.Y; R.HalfX = D.Length * 0.5 + 1.0; R.HalfZ = D.Width * 0.5 + 1.0;
			R.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Dir.Y, D.Dir.X));
			LotBare.Add(R);
		}
		S47GroundEdits::SetBare(FString::Printf(TEXT("tm:%s:lots:bare"), *Place), LotBare);   // (a place built again replaces its own)
		S47GroundEdits::SetBare(FString::Printf(TEXT("tm:%s:terraces:bare"), *Place), TerraceBare);
		S47TownSites::PlantsStale();
	}

	// The walker's floors, in world terms (the walk tool takes the plan's boxes; the floors are laid here, once, under one tag).
	const FString Tag = FString::Printf(TEXT("tm:%s:lots"), *Place);
	if (Web)
	{
		const FVector O = S47Legs::ORIGINS(Plan.Map.Area);
		AS47Props::RemoveFloors(Tag);
		for (const FS47PlanFloor& F : Floors) AS47Props::AddFloor(O.X + F.MinX, O.X + F.MaxX, O.Z + F.MinZ, O.Z + F.MaxZ, O.Y + F.Y0, O.Y + F.Y1, F.Axis, true, Tag);
		Draw::FKit K;
		if (Draw::Begin(Web, Plan.Map.Area, TEXT("lots:") + Place, K))
		{
			for (const FPad& Pad : Pads) DrawPad(K, Plan, Pad, Place);
			for (const FDrive& D : Drives) DrawDrive(K, Plan, D, Place);
			for (const FDecal& Dc : Decals) DrawDecal(K, Dc);
			Draw::Finish(K);
		}
		else Plan.Note(FString::Printf(TEXT("lots: %s: nothing drawn (no area group, cube or lit material); the walk data stands"), *Place));
	}
	UE_LOG(LogS47TownLots, Display, TEXT("S47 townmap lots: %s: %d lots, %d terraces, %d drives, %d floors%s"), *Place, Plan.Map.Lots.Num(), Plan.Map.Terraces.Num(), Drives.Num(), Floors.Num(), bOk ? TEXT("") : TEXT(" (FAIL, see S47 TOWNMAP FAIL)"));
	return bOk;
}

namespace
{
	S47TownMap::FRegistrar GS47TownLotsTool(S47TownMap::Lots, TEXT("lots"), [](FS47TownPlan& Plan, AS47Web* Web) { return S47TownLots::Run(Plan, Web); });
}

// ---------------------------------------------------------------- drawing

bool S47TownLots::Draw::Begin(AS47Web* Web, const FString& Area, const FString& Key, FKit& Out)
{
	using namespace S47TownLotsLocal;
	if (TArray<TWeakObjectPtr<USceneComponent>>* Had = Drawn().Find(Key))
	{
		for (const TWeakObjectPtr<USceneComponent>& C : *Had) if (USceneComponent* S = C.Get()) S->DestroyComponent();
		Had->Reset();
	}
	if (!Web || !Web->GetWorld()) return false;
	Out.Web = Web; Out.Key = Key;
	Out.Root = Web->Handle(FString::Printf(TEXT("world.legs.%s.area.group"), *Area));
	const FS47WebNode* Node = Web->Node(Out.Root);
	Out.Under = Node ? Node->Comp.Get() : nullptr;
	Out.Cube = LoadObject<UStaticMesh>(nullptr, CubePath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	Out.Lit = LoadObject<UMaterialInterface>(nullptr, LitPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	return Out.Under && Out.Cube && Out.Lit;
}

UMaterialInterface* S47TownLots::Draw::Colour(FKit& K, uint32 Hex)
{
	if (UMaterialInterface** Had = K.Mats.Find(Hex)) return *Had;
	UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(K.Lit, K.Web);
	if (D)
	{
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); D->SetScalarParameterValue(TEXT("Roughness"), .9f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
	}
	UMaterialInterface* M = D ? static_cast<UMaterialInterface*>(D) : K.Lit;
	K.Mats.Add(Hex, M);
	return M;
}

void S47TownLots::Draw::Keep(FKit& K, USceneComponent* C, const FString& Name)
{
	if (!C || !K.Under) return;
	C->SetupAttachment(K.Under);
	K.Web->AddInstanceComponent(C);
	C->RegisterComponent();
	if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C)) K.Web->AdoptNode(P, K.Root, Name);
	S47TownLotsLocal::Drawn().FindOrAdd(K.Key).Add(C);
}

void S47TownLots::Draw::Box(FKit& K, uint32 Hex, const FVector& Mid, const FVector& Size, double YawDeg, double PitchDeg)
{
	UInstancedStaticMeshComponent** Had = K.Boxes.Find(Hex);
	UInstancedStaticMeshComponent* C = Had ? *Had : nullptr;
	if (!C)
	{
		const FString Name = FString::Printf(TEXT("TownMapBoxes_%s_%06x"), *K.Key.Replace(TEXT(":"), TEXT("_")), Hex);
		C = NewObject<UInstancedStaticMeshComponent>(K.Web, MakeUniqueObjectName(K.Web, UInstancedStaticMeshComponent::StaticClass(), FName(*Name)));
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(K.Cube);
		C->SetMaterial(0, Colour(K, Hex));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(true);
		Keep(K, C, Name);
		K.Boxes.Add(Hex, C);
	}
	// three's yaw from +x towards +z is the engine's from +X towards +Y (three z is the engine's Y)
	C->AddInstance(FTransform(FRotator(PitchDeg, YawDeg, 0), S47Three::ToUE(Mid), Size), false);
}

void S47TownLots::Draw::Bar(FKit& K, uint32 Hex, const FVector& A, const FVector& B, double Thick)
{
	const FVector Ua = S47Three::ToUE(A), Ub = S47Three::ToUE(B), D = Ub - Ua;
	const double Len = D.Size() / 100.0;
	if (Len < 1e-4) return;
	const FRotator R = D.Rotation();
	Box(K, Hex, (A + B) * 0.5, FVector(Len, Thick, Thick), R.Yaw, R.Pitch);
}

void S47TownLots::Draw::Finish(FKit& K)
{
	for (const TPair<uint32, UInstancedStaticMeshComponent*>& B : K.Boxes) if (B.Value) B.Value->MarkRenderStateDirty();
}

void S47TownLots::Draw::FMesh::Tri(int32 Section, const FVector& A, const FVector& B, const FVector& C, const FVector2f& UA, const FVector2f& UB, const FVector2f& UC, const FVector& Normal)
{
	// The engine draws a triangle whose (B - A) x (C - A) points away from its normal (S47RoadEdge's grid, in the engine's terms).
	const FVector Ua = S47Three::ToUE(A), Ub = S47Three::ToUE(B), Uc = S47Three::ToUE(C), Nu = S47Three::DirToUE(Normal);
	const bool bSwap = FVector::DotProduct(FVector::CrossProduct(Ub - Ua, Uc - Ua), Nu) > 0;
	const uint32 Base = P.Num();
	P.Add(A); P.Add(bSwap ? C : B); P.Add(bSwap ? B : C);
	UV.Add(UA); UV.Add(bSwap ? UC : UB); UV.Add(bSwap ? UB : UC);
	for (int32 I = 0; I < 3; ++I) N.Add(Normal);
	Idx[Section & 1].Append({ Base, Base + 1, Base + 2 });
}

void S47TownLots::Draw::FMesh::Quad(int32 Section, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector2f& UA, const FVector2f& UB, const FVector2f& UC, const FVector2f& UD, const FVector& Normal)
{
	Tri(Section, A, B, C, UA, UB, UC, Normal);
	Tri(Section, A, C, D, UA, UC, UD, Normal);
}

bool S47TownLots::Draw::Mesh(FKit& K, const FString& Name, const FMesh& M, UMaterialInterface* M0, UMaterialInterface* M1)
{
	const uint32 Count = M.P.Num();
	if (!K.Under || !Count || (M.Idx[0].IsEmpty() && M.Idx[1].IsEmpty())) return false;
	auto Data = MakeUnique<FStaticMeshRenderData>();
	Data->AllocateLODResources(1); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1;
	FStaticMeshLODResources& L = Data->LODResources[0];
	L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
	FStaticMeshVertexBuffer& T = L.VertexBuffers.StaticMeshVertexBuffer;
	T.SetUseFullPrecisionUVs(true);
	T.Init(Count, 1, true);
	TArray<FColor> Colors;
	Colors.Init(FColor::White, Count);
	FBox Bounds(ForceInit);
	for (uint32 I = 0; I < Count; ++I)
	{
		const FVector At = S47Three::ToUE(M.P[I]);
		Bounds += At;
		L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(At);
		const FVector Nz = S47Three::DirToUE(M.N[I]).GetSafeNormal();
		const FVector Tx = (FMath::Abs(Nz.Z) < 0.9 ? FVector::CrossProduct(FVector::UpVector, Nz) : FVector::CrossProduct(Nz, FVector::RightVector)).GetSafeNormal();
		const FVector Ty = FVector::CrossProduct(Nz, Tx);
		T.SetVertexTangents(I, FVector3f(Tx), FVector3f(Ty), FVector3f(Nz));
		T.SetVertexUV(I, 0, M.UV[I]);
	}
	L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);
	TArray<uint32> All;
	All.Reserve(M.Idx[0].Num() + M.Idx[1].Num());
	auto* Mesh = NewObject<UStaticMesh>(K.Web, MakeUniqueObjectName(K.Web, UStaticMesh::StaticClass(), FName(*(Name + TEXT("_Mesh")))), RF_Transient);
	UMaterialInterface* Mats[2] = { M0, M1 };
	int32 Slot = 0;
	for (int32 S = 0; S < 2; ++S)
	{
		if (M.Idx[S].IsEmpty()) continue;
		FStaticMeshSection Sec;
		Sec.MaterialIndex = Slot++; Sec.FirstIndex = All.Num(); Sec.NumTriangles = M.Idx[S].Num() / 3; Sec.MinVertexIndex = 0; Sec.MaxVertexIndex = Count - 1;
		Sec.bEnableCollision = false; Sec.bCastShadow = true;
		L.Sections.Add(Sec);
		All.Append(M.Idx[S]);
		FStaticMaterial Mat(Mats[S]);
		Mat.UVChannelData = FMeshUVChannelInfo(1.f);
		Mesh->GetStaticMaterials().Add(Mat);
	}
	L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0; L.SourceMeshBounds = FBoxSphereBounds(Bounds);
	L.IndexBuffer.SetIndices(All, EIndexBufferStride::Force32Bit);
	Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
	Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
	Mesh->SetRenderData(MoveTemp(Data));
	Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));
	Mesh->InitResources();
	auto* C = NewObject<UStaticMeshComponent>(K.Web, MakeUniqueObjectName(K.Web, UStaticMeshComponent::StaticClass(), FName(*Name)));
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh);
	for (int32 S = 0, Si = 0; S < 2; ++S) if (!M.Idx[S].IsEmpty()) C->SetMaterial(Si++, Mats[S]);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(true);
	C->bVisibleInRayTracing = false;
	Keep(K, C, Name);
	return true;
}

uint32 S47TownLots::Draw::StyleColour(const FS47TownPlan& Plan, const FString& Group, const FString& Id, const TCHAR* Key, uint32 Def)
{
	const FS47MapStyle* S = Plan.Style(Group, Id);
	if (!S) return Def;
	if (const double* V = S->Num.Find(Key)) return uint32(FMath::Clamp(*V, 0.0, double(0xffffff)));
	FString T = S->T(Key);
	if (T.IsEmpty()) return Def;
	T.RemoveFromStart(TEXT("#")); T.RemoveFromStart(TEXT("0x")); T.RemoveFromStart(TEXT("0X"));
	if (T.Len() != 6) return Def;
	for (const TCHAR Ch : T) if (!FChar::IsHexDigit(Ch)) return Def;
	return uint32(FParse::HexNumber(*T));
}

// ---------------------------------------------------------------- self-tests

bool S47TownLots::SelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS") : TEXT("FAIL")) + TEXT(" townmap lots: ") + What); };
	const auto Near = [](double A, double B, double E = 1e-6) { return FMath::Abs(A - B) <= E; };
	const TArray<FVector2D> Sq = { {0, 0}, {10, 0}, {10, 10}, {0, 10} };
	const TArray<FVector2D> SqCw = { {0, 0}, {0, 10}, {10, 10}, {10, 0} };
	const TArray<FVector2D> Ell = { {0, 0}, {10, 0}, {10, 4}, {4, 4}, {4, 10}, {0, 10} };

	// polygon offset
	Check(Near(Area(Sq), 100) && Near(Area(SqCw), -100) && Near(Area(Ell), 64), TEXT("signed area: square 100 (counter-clockwise), -100 (clockwise), L 64"));
	Check(Near(FMath::Abs(Area(OffsetPolygon(Sq, 1))), 144) && Near(FMath::Abs(Area(OffsetPolygon(SqCw, 1))), 144), TEXT("offset +1 m grows a 10 m square to 12 m whichever way it winds"));
	Check(Near(FMath::Abs(Area(OffsetPolygon(Sq, -1))), 64) && Near(FMath::Abs(Area(OffsetPolygon(SqCw, -1))), 64), TEXT("offset -1 m shrinks it to 8 m"));
	{
		const TArray<FVector2D> Grown = OffsetPolygon(Ell, 0.5);
		bool bOut = Grown.Num() == Ell.Num();
		for (const FVector2D& P : Grown) bOut &= !Inside(Ell, P.X, P.Y);
		Check(bOut && Near(FMath::Abs(Area(Grown)), 64 + 40 * 0.5 + 4 * 0.25), TEXT("offset +0.5 m of an L: area + perimeter x d + 4 d^2 (85), every corner outside the L"));
		Check(FVector2D::Distance(Grown[3], FVector2D(4.5, 4.5)) < 1e-6, TEXT("the L's inner corner moves in along its bisector (4.5, 4.5)"));
	}
	{
		const TArray<FVector2D> Spike = { {0, 0}, {10, 0}, {0, 0.5} };
		const TArray<FVector2D> G = OffsetPolygon(Spike, 0.2, 4.0);
		bool bLimited = G.Num() == 3;
		for (int32 I = 0; I < G.Num(); ++I) bLimited &= FVector2D::Distance(G[I], Spike[I]) <= 0.8 + 1e-9;
		Check(bLimited, TEXT("a sharp corner's miter is cut at 4 x the offset"));
	}
	Check(OffsetPolygon({ {0, 0}, {0, 0}, {10, 0}, {10, 10}, {0, 10}, {0, 0} }, 1).Num() == 4, TEXT("repeated and closing points are dropped"));

	// triangulation and bands
	{
		TArray<int32> Tris;
		const bool bTri = Triangulate(Ell, Tris);
		double Sum = 0;
		for (int32 I = 0; I + 2 < Tris.Num(); I += 3) Sum += Area({ Ell[Tris[I]], Ell[Tris[I + 1]], Ell[Tris[I + 2]] });
		Check(bTri && Tris.Num() == 12 && Near(Sum, 64), TEXT("ear clipping: an L is 4 counter-clockwise triangles of 64 m^2 in all"));
		TArray<int32> Tc;
		Check(Triangulate(SqCw, Tc) && Tc.Num() == 6, TEXT("ear clipping takes a clockwise polygon too"));
	}
	{
		TArray<FBox2D> B;
		BandStrips(Sq, 0.5, B);
		double Cover = 0; bool bIn = true;
		for (const FBox2D& X : B) { Cover += X.GetArea(); bIn &= X.Min.X >= -1e-9 && X.Max.X <= 10 + 1e-9 && X.Min.Y >= -1e-9 && X.Max.Y <= 10 + 1e-9; }
		Check(B.Num() == 20 && Near(Cover, 100) && bIn, TEXT("a 10 m square is 20 floor bands of 0.5 m, exactly covering it"));
		B.Reset();
		BandStrips(Ell, 0.5, B);
		Cover = 0;
		for (const FBox2D& X : B) Cover += X.GetArea();
		Check(Near(Cover, 64), TEXT("the L's bands cover its 64 m^2"));
	}
	{
		TArray<FBox2D> E;
		EdgeStrips({ 0, 0 }, { 10, 0 }, 0.24, E);
		bool bOne = E.Num() == 7;
		for (const FBox2D& X : E) bOne &= Near(X.Min.Y, -0.12) && Near(X.Max.Y, 0.12) && X.GetSize().X <= S47TownMap::STRIP + 0.24 + 1e-9;
		E.Reset();
		EdgeStrips({ 0, 0 }, { 10, 10 }, 0.24, E);
		bool bTight = E.Num() > 1;
		for (const FBox2D& X : E) bTight &= X.GetSize().X <= 0.25 * FMath::Sqrt(2.0) + 0.24 + 1e-6;
		Check(bOne && bTight, TEXT("an edge square to x is pieces of 1.5 m; a slanted one shorter pieces that stand no more than ~0.25 m off it"));
	}

	// a drive starts where the centre line leaves the pad, not at the furthest corner
	{
		const double R = FMath::DegreesToRadians(15.0);
		const FVector2D Dir(FMath::Cos(R), FMath::Sin(R)), C(5, 5);
		double A1 = -TNumericLimits<double>::Max();
		for (const FVector2D& P : Sq) A1 = FMath::Max(A1, FVector2D::DotProduct(P - C, Dir));
		const double Ex = S47TownLotsLocal::RayExit(Sq, C, Dir);
		Check(Near(Ex, 5.0 / FMath::Cos(R), 1e-6) && Ex < A1 - 0.9 && Near(S47TownLotsLocal::RayExit(Ell, FVector2D(2, 2), FVector2D(1, 0)), 8, 1e-6),
			TEXT("drive start: a lot turned 15 deg to its road is left at 5.18 m along the line, not at its far corner (6.12 m); the L at its far edge"));
	}

	// top: auto
	{
		const auto Plane = [](double X, double Z) { return 0.1 * X + 0.02 * Z; };
		double Low = 0; FVector2D At;
		const double Top = TopAuto(Sq, Plane, TERRACE_LIFT, &Low, &At);
		bool bFill = true;
		for (double X = 0.05; X < 10; X += 0.1) for (double Z = 0.05; Z < 10; Z += 0.1) bFill &= Top >= Plane(X, Z) + TERRACE_LIFT - 1e-9;
		Check(Near(Top, 1.25) && Near(Low, 0) && At.Equals(FVector2D(10, 10)), TEXT("top: auto on a slope is its highest corner + 5 cm (1.25)"));
		Check(bFill, TEXT("top: auto never lies under the ground anywhere inside (fill only)"));
		const auto Hill = [](double X, double Z) { return FMath::Max(0.0, 3.0 - FVector2D::Distance(FVector2D(X, Z), FVector2D(5, 5))); };
		Check(Near(TopAuto(Sq, Hill), 3.05), TEXT("top: auto finds a hump inside the polygon, not only its corners (3.05)"));
		// the L comes within 1 m of the peak at (5,4) and (4,5): 2.05, where its bounding box would give 3.05
		Check(Near(TopAuto(Ell, Hill, TERRACE_LIFT), Hill(5, 4) + TERRACE_LIFT) && Near(Hill(5, 4) + TERRACE_LIFT, 2.05), TEXT("top: auto on the L takes the hill where the L is, not its bounding box (2.05, not 3.05)"));
	}

	// a small plan on test ground: levels, floors, colliders where the edge falls, ids
	{
		FS47TownPlan Plan;
		Plan.Map.Place = TEXT("selftest_ground");
		Plan.TestGround = [](double X, double Z) { return 0.12 * X; };   // falls to the west: 1.2 m over 10 m
		FS47MapTerrace T; T.Id = TEXT("t_test"); T.Polygon = Sq; T.bTopAuto = true; T.bRail = true;
		Plan.Map.Terraces.Add(T);
		FS47MapLot L; L.Id = TEXT("lot_test"); L.Polygon = { {20, 0}, {26, 0}, {26, 6}, {20, 6} }; L.Surface = TEXT("gravel");
		Plan.Map.Lots.Add(L);
		const bool bRan = Run(Plan, nullptr);
		const double Top = LevelY(Plan, TEXT("t_test"));
		Check(bRan && Plan.Fails.IsEmpty(), TEXT("a terrace and a lot on test ground build with no fail"));
		Check(Near(Top, 1.25, 1e-6) && Near(LevelY(Plan, TEXT("lot_test")), 26 * 0.12 + LOT_LIFT, 1e-6), TEXT("LevelY: the terrace at its highest ground + 5 cm, the lot + 3 cm"));
		int32 Fl = 0, Low = 0, High = 0, Railed = 0, Hides = 0, Count = 0; bool bIds = true;
		TSet<FString> Ids;
		const auto Id = [&](const FString& X) { bIds &= X.StartsWith(TEXT("tm:selftest_ground:")); Ids.Add(X); ++Count; };
		for (const FS47PlanFloor& F : Plan.Floors) { Id(F.Id); if (F.Owner == TEXT("t_test")) { ++Fl; bIds &= Near(F.Y0, Top) && Near(F.Y1, Top); } }
		for (const FS47PlanBox& B : Plan.Zones) Id(B.Id);
		for (const FS47PlanBox& B : Plan.Colliders)
		{
			Id(B.Id);
			if (B.Owner != TEXT("t_test")) continue;
			if (B.MaxX < 0.5) ++Low;
			if (B.MinX > 9.5) ++High;
			if (B.MaxY > 1e8) ++Railed;
		}
		for (const FS47PlanHide& H : Plan.Hides) { Id(H.Id); Hides += H.Owner == TEXT("t_test") && H.Kind == TEXT("wall_corner") && H.Pos.X < 0 ? 1 : 0; }
		Check(Fl == 20, TEXT("the terrace's top is 20 flat floors at its level"));
		Check(Low > 0 && High == 0 && Railed > 0, TEXT("colliders along the low (west) side, railed where it falls over 0.5 m; none on the high (east) side"));
		Check(Hides == 1, TEXT("one hide at the foot of the terrace's highest wall"));
		Check(bIds && Ids.Num() == Count, TEXT("every walk id is tm:<place>:<element>:<n> and unique"));
	}
	return bAll;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47TownLotsTest, "S47.TownMap.Lots", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FS47TownLotsTest::RunTest(const FString&)
{
	TArray<FString> Lines;
	const bool bOk = S47TownLots::SelfTest(Lines);
	for (const FString& L : Lines) if (L.StartsWith(TEXT("FAIL"))) AddError(L); else AddInfo(L);
	return bOk;
}
#endif
