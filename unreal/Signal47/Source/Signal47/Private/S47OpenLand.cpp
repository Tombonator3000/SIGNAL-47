#include "S47OpenLand.h"
#include "S47Geo.h"
#include "S47Relief.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47OpenLand, Log, All);

namespace
{
	bool bLive = false;
	struct FCoreRect { double X0, X1, Z0, Z1; };
	// SARO's site with the array and 40 m round it (S47GroundCover ARRAY_FLAT in road terms), the farm's yard and the motel. Chosen
	// on the two lands' difference, GridY + HillLift against SaroLand (Off is common to both): up to 53 m at the ring's edge, so the
	// ring must not be driven far. Worst on these lines 2.4 m, west of the array; the eye is put on the new floor at once.
	const FCoreRect SaroRects[] = { { -315, 350, -861, 250 }, { -150, 300, 250, 480 } };
	constexpr double StationCoreR = 110;
	constexpr double FenceOut = 1.5, FenceStep = 5, FencePostH = 1.25, FenceSteepM = 1.5;

	TWeakObjectPtr<AS47Web> FenceWorld;
	TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> PostsC, WiresC;
	int32 PostCount = 0;
	bool bFenceShown = false;

	double WrapAngle(double A) { return FMath::Atan2(FMath::Sin(A), FMath::Cos(A)); }

	// The old fence: one stretch at most in every 420 m of a line, and a few bare posts past it.
	constexpr double FenceCell = 420;
	struct FFenceBit { double WireFrom = 0, WireTo = 0, PostsTo = 0; };
	FFenceBit FenceBitAt(int32 Line, double Along)
	{
		const double Cell = FMath::FloorToDouble(Along / FenceCell);
		const double Line7 = Line * 7. + 1;
		FFenceBit Bit;
		const double Start = Cell * FenceCell + 30 + S47RoadShape::Hash(Cell, Line7) * 280;
		// (about two cells in five have wire; the others only their posts)
		const bool bWire = S47RoadShape::Hash(Cell + .5, Line7) < .4;
		Bit.WireFrom = Start;
		Bit.WireTo = bWire ? Start + 14 + S47RoadShape::Hash(Cell, Line7 + 2) * 26 : Start;
		Bit.PostsTo = Bit.WireTo + 10 + S47RoadShape::Hash(Cell, Line7 + 3) * 24;
		return Bit;
	}
	/** Which line a point is on, and how far along it. False: on none. */
	bool FenceLineOf(double X, double Z, int32& Line, double& Along)
	{
		constexpr double Near = .7, PastureWest = -760, PastureNorth = 440, PastureSouth = 720;
		if (FMath::Abs(X - S47RoadTerrain::HWY.Fence) < Near && Z > -1005 && Z < 2905) { Line = 0; Along = Z; return true; }
		if (FMath::Abs(X + S47RoadTerrain::HWY.Fence) < Near && Z > -1005 && Z < 2905) { Line = 1; Along = Z; return true; }
		if (X > PastureWest - Near && X < -20 && FMath::Abs(Z - PastureNorth) < Near) { Line = 2; Along = X; return true; }
		if (X > PastureWest - Near && X < -20 && FMath::Abs(Z - PastureSouth) < Near) { Line = 3; Along = X; return true; }
		if (FMath::Abs(X - PastureWest) < Near && Z > PastureNorth - Near && Z < PastureSouth + Near) { Line = 4; Along = Z; return true; }
		return false;
	}

	struct FOldPost { TWeakObjectPtr<UInstancedStaticMeshComponent> C; int32 Index = 0; FTransform Original; };
	TArray<FOldPost> OldPosts;
	TWeakObjectPtr<AS47Web> OldPostWorld;
	bool bOldPostsGone = false;
	// The posts are instances with no name of their own: the road's T-posts and wooden posts, and the same on SARO's piece of the road (roadProps.ts fences).
	void ScanOldPosts(AS47Web* W)
	{
		OldPostWorld = W; OldPosts.Reset(); bOldPostsGone = false;
		for (int32 I = 0; I < W->PartCount(); ++I)
		{
			const FS47WebNode* N = W->Node(I);
			if (!N || (N->Geo != 878 && N->Geo != 879 && N->Geo != 667 && N->Geo != 668)) continue;
			auto* C = Cast<UInstancedStaticMeshComponent>(N->Comp.Get());
			if (!C) continue;
			const bool bSaro = N->Geo == 667 || N->Geo == 668;
			for (int32 K = 0; K < C->GetInstanceCount(); ++K)
			{
				FTransform Local, World;
				if (!C->GetInstanceTransform(K, Local, false) || !C->GetInstanceTransform(K, World, true)) continue;
				FVector P = S47Three::ToThree(World.GetLocation());
				if (W->IsHighwayShared(I)) { P = W->HighwayMapEye(P); P.X -= 8000; }
				else if (bSaro) { P.X += S47Geo::SARO_IN_ROAD.X; P.Z += S47Geo::SARO_IN_ROAD.Z; }
				else P.X -= 8000;
				if (S47OpenLand::OnRoadFence(P.X, P.Z) && !S47OpenLand::FencePostStays(P.X, P.Z)) OldPosts.Add({ C, K, Local });
			}
		}
		UE_LOG(LogS47OpenLand, Display, TEXT("S47: the highway's fence: %d posts to take away"), OldPosts.Num());
	}
	void ApplyOldPosts(bool bGone)
	{
		if (bGone == bOldPostsGone) return;
		bOldPostsGone = bGone;
		TSet<UInstancedStaticMeshComponent*> Touched;
		for (const FOldPost& Post : OldPosts) if (auto* C = Post.C.Get())
		{
			FTransform T = Post.Original;
			if (bGone) T.SetScale3D(FVector(.0001));
			C->UpdateInstanceTransform(Post.Index, T, false, false, true);
			Touched.Add(C);
		}
		for (auto* C : Touched) { C->MarkRenderStateDirty(); if (auto* H = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) H->BuildTreeIfOutdated(false, true); }
	}

	// PT-FARM-GROUND: the rim's fence draws on UHierarchicalInstancedStaticMeshComponent, so a material without
	// MATUSAGE_InstancedStaticMeshes falls back to the engine's grey default grid in cooked builds. Verify instancing
	// usage before binding M_Town_DarkWood / M_Town_Metal, and fall back to a tinted M_Web_Lit_Opaque MID if missing
	// or unflagged.
	bool InstancedMaterialReady(const UMaterialInterface* Material)
	{
		const UMaterial* Base = Material ? Material->GetMaterial() : nullptr;
		const EBlendMode Blend = Material ? Material->GetBlendMode() : BLEND_Translucent;
		return Base && Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)
			&& Material->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)
			&& Material->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)
			&& (Blend == BLEND_Opaque || Blend == BLEND_Masked);
	}

	UMaterialInterface* LoadPackageMaterial(const TCHAR* Package)
	{
		if (!Package || !FPackageName::DoesPackageExist(Package)) return nullptr;
		const FString ObjectPath = FString(Package) + TEXT(".") + FPaths::GetBaseFilename(Package);
		return LoadObject<UMaterialInterface>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	UMaterialInterface* ResolveFenceMaterial(UObject* Outer, const TCHAR* Package, const TCHAR* Role, uint32 FallbackHex, float Roughness, float Metalness, bool* bOutUsedFallback = nullptr, bool bWarn = true)
	{
		if (bOutUsedFallback) *bOutUsedFallback = false;
		if (UMaterialInterface* Mat = LoadPackageMaterial(Package); InstancedMaterialReady(Mat)) return Mat;
		if (bWarn)
		{
			UE_LOG(LogS47OpenLand, Warning, TEXT("S47: rim fence %s material (%s) is missing or lacks MATUSAGE_InstancedStaticMeshes; using lit instanced fallback"),
				Role ? Role : TEXT("fence"), Package ? Package : TEXT("null"));
		}
		UMaterialInterface* Base = LoadPackageMaterial(TEXT("/Game/Web/Base/M_Web_Lit_Opaque"));
		if (!InstancedMaterialReady(Base)) return nullptr;
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Outer ? Outer : GetTransientPackage());
		if (!Mid) return nullptr;
		Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(FallbackHex));
		Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1.f);
		Mid->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		Mid->SetScalarParameterValue(TEXT("Metalness"), Metalness);
		Mid->SetScalarParameterValue(TEXT("EmissivePower"), 0.f);
		if (bOutUsedFallback) *bOutUsedFallback = true;
		return Mid;
	}

	UHierarchicalInstancedStaticMeshComponent* NewFencePart(AS47Web* W, UStaticMesh* Cube, UMaterialInterface* Material, int32 Cull)
	{
		auto* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Cube);
		if (Material) C->SetMaterial(0, Material);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetCullDistances(int32(Cull * .85), Cull);
		C->bAutoRebuildTreeOnInstanceChanges = false;
		C->SetupAttachment(W->GetRootComponent());
		C->RegisterComponent();
		return C;
	}

	void BuildFence(AS47Web* W)
	{
		FenceWorld = W;
		PostCount = 0;
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Cube) { UE_LOG(LogS47OpenLand, Warning, TEXT("S47: no cube for the rim's fence: it is not drawn")); return; }
		UMaterialInterface* Wood = ResolveFenceMaterial(W, TEXT("/Game/TownBuildings/Materials/M_Town_DarkWood"), TEXT("post"), 0x4b3828, .85f, 0.f);
		UMaterialInterface* Metal = ResolveFenceMaterial(W, TEXT("/Game/TownBuildings/Materials/M_Town_Metal"), TEXT("wire"), 0x6f7376, .45f, .85f);
		if (!Wood || !Metal)
		{
			UE_LOG(LogS47OpenLand, Warning, TEXT("S47: rim fence skipped: no instancing-ready material for posts or wires"));
			return;
		}
		UHierarchicalInstancedStaticMeshComponent* Posts = NewFencePart(W, Cube, Wood, 130000), * Wires = NewFencePart(W, Cube, Metal, 45000);
		using namespace S47OpenLand;
		const double X0 = RimX0 - FenceOut, X1 = RimX1 + FenceOut, Z0 = RimZ0 - FenceOut, Z1 = RimZ1 + FenceOut;
		const FVector2D Corners[] = { { X0, Z0 }, { X1, Z0 }, { X1, Z1 }, { X0, Z1 }, { X0, Z0 } };
		const auto Stands = [](double X, double Z) { return S47Relief::HillAbove(X, Z) < FenceSteepM; };
		const auto Top = [](double X, double Z, double H) { return S47Three::ToUE(X + 8000, S47RoadTerrain::SurfaceY(X, Z) + H, Z); };
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FVector2D A = Corners[Side], B = Corners[Side + 1];
			const int32 Count = FMath::CeilToInt((B - A).Size() / FenceStep);
			for (int32 I = 0; I < Count; ++I)
			{
				const FVector2D P = FMath::Lerp(A, B, double(I) / Count), Q = FMath::Lerp(A, B, double(I + 1) / Count);
				if (!Stands(P.X, P.Y)) continue;
				const double Lean = FMath::Sin(P.X * .37 + P.Y * .29) * 1.6;
				Posts->AddInstance(FTransform(FRotator(Lean, P.X + P.Y, -Lean * .6), Top(P.X, P.Y, FencePostH * .5 - .05), FVector(.09, .09, FencePostH)), true);
				++PostCount;
				if (!Stands(Q.X, Q.Y)) continue;
				for (const double H : { .55, 1.05 })
				{
					const FVector From = Top(P.X, P.Y, H), To = Top(Q.X, Q.Y, H);
					const FVector Along = To - From;
					Wires->AddInstance(FTransform(FRotationMatrix::MakeFromX(Along.GetSafeNormal()).ToQuat(), (From + To) * .5, FVector(Along.Size() / 100, .012, .012)), true);
				}
			}
		}
		Posts->BuildTreeIfOutdated(false, true);
		Wires->BuildTreeIfOutdated(false, true);
		PostsC = Posts; WiresC = Wires;
		bFenceShown = true;
		UE_LOG(LogS47OpenLand, Display, TEXT("S47: the rim's fence: %d posts, %d wires"), PostCount, Wires->GetInstanceCount());
	}
}

namespace S47OpenLand
{
	bool Off() { static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("S47OpenLandOff")); return bOff; }
	bool Live() { return bLive; }
	void SetLive(bool bOn) { bLive = bOn && !Off(); }
	FSuspend::FSuspend() : bWas(bLive) { bLive = false; }
	FSuspend::~FSuspend() { bLive = bWas; }

	bool InRim(double RoadX, double RoadZ, double Inset)
	{
		return RoadX >= RimX0 + Inset && RoadX <= RimX1 - Inset && RoadZ >= RimZ0 + Inset && RoadZ <= RimZ1 - Inset;
	}
	bool InSaroCore(double RoadX, double RoadZ, double Grow)
	{
		if (Grow >= 0)
		{
			for (const FCoreRect& R : SaroRects) if (RoadX >= R.X0 - Grow && RoadX <= R.X1 + Grow && RoadZ >= R.Z0 - Grow && RoadZ <= R.Z1 + Grow) return true;
			return false;
		}
		// Shrunk: in by that much from every edge of the two rectangles together, which share the line z 250 from x -150 to 300.
		const double In = -Grow;
		for (const FCoreRect& R : SaroRects)
		{
			if (RoadX < R.X0 || RoadX > R.X1 || RoadZ < R.Z0 || RoadZ > R.Z1) continue;
			bool bClear = true;
			for (const FVector2D& D : { FVector2D(-In, 0), FVector2D(In, 0), FVector2D(0, -In), FVector2D(0, In) }) bClear &= InSaroCore(RoadX + D.X, RoadZ + D.Y, 0);
			if (bClear) return true;
		}
		return false;
	}
	bool InStationCore(double RoadX, double RoadZ, double Grow)
	{
		const S47Geo::FXZ At = S47Geo::StationToRoad(0, 0);
		return FMath::Square(RoadX - At.X) + FMath::Square(RoadZ - At.Z) <= FMath::Square(StationCoreR + Grow);
	}
	bool IsBoundaryLine(double MinX, double MaxX, double MinZ, double MaxZ)
	{
		const double Wide = MaxX - MinX, Deep = MaxZ - MinZ;
		return (Wide <= .6 && Deep >= 25) || (Deep <= 1.1 && Wide >= 25);
	}
	bool TruckRampSide(double MinX, double MaxX, double MinZ, double MaxZ)
	{
		// The ramp's sides in SARO's terms: x 6.6 and 13.0 (S47Legs::SARO_PAD's), from the pad's edge at z 12.4 down to the foot at 16.6.
		const bool bLine = FMath::Abs(MaxX - MinX) < .01 && (FMath::Abs(MinX - 6.6) < .01 || FMath::Abs(MinX - 13.0) < .01);
		return bLine && MinZ >= 12.4 - .01 && MaxZ <= 16.6 + .01 && MaxZ - MinZ > 1;
	}

	bool RoadOf(const FString& Leg, double X, double Z, double& OutRoadX, double& OutRoadZ)
	{
		if (Leg == TEXT("saro") || Leg == TEXT("motel")) { OutRoadX = X + S47Geo::SARO_IN_ROAD.X; OutRoadZ = Z + S47Geo::SARO_IN_ROAD.Z; return true; }
		if (Leg == TEXT("road") || Leg == TEXT("diner")) { OutRoadX = X - 8000; OutRoadZ = Z; return true; }
		if (Leg == TEXT("station01"))
		{
			const S47Geo::FXZ R = S47Geo::StationToRoad(X, Z - 8000);
			OutRoadX = R.X; OutRoadZ = R.Z;
			return true;
		}
		return false;
	}
	FVector FromRoad(const FString& Leg, double RoadX, double RoadZ)
	{
		if (Leg == TEXT("saro") || Leg == TEXT("motel")) return FVector(RoadX - S47Geo::SARO_IN_ROAD.X, 0, RoadZ - S47Geo::SARO_IN_ROAD.Z);
		if (Leg == TEXT("station01")) { const S47Geo::FXZ S = S47Geo::RoadToStation(RoadX, RoadZ); return FVector(S.X, 0, S.Z + 8000); }
		return FVector(RoadX + 8000, 0, RoadZ);
	}
	double Turned(const FString& FromLeg, const FString& ToLeg, double Heading)
	{
		const double Turn = (ToLeg == TEXT("station01") ? 1 : 0) - (FromLeg == TEXT("station01") ? 1 : 0);
		return Turn == 0 ? Heading : WrapAngle(Heading + Turn * S47Geo::STATION_TURN());
	}
	FString LegFor(const FString& FromLeg, double RoadX, double RoadZ)
	{
		if (FromLeg == TEXT("saro")) return InSaroCore(RoadX, RoadZ, HandOverM) ? FromLeg : FString(TEXT("road"));
		if (FromLeg == TEXT("station01")) return InStationCore(RoadX, RoadZ, HandOverM) ? FromLeg : FString(TEXT("road"));
		if (FromLeg == TEXT("road"))
		{
			if (InSaroCore(RoadX, RoadZ, -HandOverM)) return TEXT("saro");
			if (InStationCore(RoadX, RoadZ, -HandOverM)) return TEXT("station01");
		}
		return FromLeg;
	}
	TOptional<S47Legs::FExit> Exit(const FString& Leg, double X, double Z, double Heading)
	{
		double Rx = 0, Rz = 0;
		if (Leg == TEXT("roswell") || !RoadOf(Leg, X, Z, Rx, Rz)) return {};
		const FString To = LegFor(Leg, Rx, Rz);
		if (To == Leg) return {};
		const FVector P = FromRoad(To, Rx, Rz);
		return S47Legs::FExit{ To, P.X, P.Z, Turned(Leg, To, Heading) };
	}

	bool OnRoadFence(double RoadX, double RoadZ)
	{
		int32 Line = 0; double Along = 0;
		return FenceLineOf(RoadX, RoadZ, Line, Along);
	}
	// HWY-FENCE-GONE-20261113 (Tom, 13 November, after d65: "Fjern gjerdet som går langs motorveien på sidene, det har ikke funksjon
	// lenger"): of the highway's two lines (0 and 1, road x -21 and 21) nothing stays, neither wire nor post. They have held no one in
	// Freeform since 7 November (IsBoundaryLine, US47World::ReconcileFarm; the walk's lines, bFencesOpen): what holds one there is a hill
	// or the rim's fence. The old pasture's three lines (2-4) keep their worn stretches; the ranch's open pipe gate (S47HighwayRanch) stays.
	static bool OnHighwayLine(int32 Line) { return Line == 0 || Line == 1; }
	bool FenceWireStays(double RoadX, double RoadZ)
	{
		int32 Line = 0; double Along = 0;
		if (!FenceLineOf(RoadX, RoadZ, Line, Along) || OnHighwayLine(Line)) return false;
		const FFenceBit Bit = FenceBitAt(Line, Along);
		return Along >= Bit.WireFrom && Along <= Bit.WireTo;
	}
	bool FencePostStays(double RoadX, double RoadZ)
	{
		int32 Line = 0; double Along = 0;
		if (!FenceLineOf(RoadX, RoadZ, Line, Along) || OnHighwayLine(Line)) return false;
		const FFenceBit Bit = FenceBitAt(Line, Along);
		if (Along < Bit.WireFrom || Along > Bit.PostsTo) return false;
		return Along <= Bit.WireTo || S47RoadShape::Hash(RoadX * 3, RoadZ) < .55;
	}

	void ReconcileFence(AS47Web* Web, bool bOn, const FString& Area)
	{
		if (!Web) return;
		if (Web->HasBakedTerrainRoads())
		{
			bFenceShown = false;
			if (auto* C = PostsC.Get()) { C->SetVisibility(false); C->SetHiddenInGame(true); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
			if (auto* C = WiresC.Get()) { C->SetVisibility(false); C->SetHiddenInGame(true); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
			return;
		}
		// (only with the relief on: its copy of the wires is the one that has them cut, S47FreeformTerrain)
		if (bOn && S47Relief::Active() && OldPostWorld.Get() != Web) ScanOldPosts(Web);
		if (OldPostWorld.Get() == Web) ApplyOldPosts(bOn && S47Relief::Active());
		// (it reads the land: after the relief is on, or when it never will be)
		if (bOn && FenceWorld.Get() != Web && (S47Relief::Active() || !S47Relief::Ready())) BuildFence(Web);
		if (FenceWorld.Get() != Web) return;
		const bool bShow = bOn && (Area == TEXT("road") || Area == TEXT("diner"));
		if (bShow == bFenceShown) return;
		bFenceShown = bShow;
		if (auto* C = PostsC.Get()) C->SetVisibility(bShow);
		if (auto* C = WiresC.Get()) C->SetVisibility(bShow);
	}
	int32 FencePosts() { return PostCount; }

	bool SelfTest(TArray<FString>& Lines)
	{
		// HWY-FENCE-GONE-20261113: along both of the highway's lines no wire and no post stays; the lines are still found (so the cut
		// and the scan take them all), and they are long and thin (so they hold no one). The pasture's remnants are only counted (by hash).
		const double F = S47RoadTerrain::HWY.Fence;
		int32 Found = 0, Kept = 0;
		for (double Z = -1000; Z <= 2900; Z += .5)
			for (const double X : { -F, F })
			{
				Found += OnRoadFence(X, Z) ? 1 : 0;
				Kept += FenceWireStays(X, Z) || FencePostStays(X, Z) ? 1 : 0;
			}
		int32 Pasture = 0;
		for (double X = -755; X < -25; X += .5) Pasture += FencePostStays(X, S47RoadTerrain::PASTURE.North) || FencePostStays(X, S47RoadTerrain::PASTURE.South) ? 1 : 0;
		const bool bThin = IsBoundaryLine(-45, -45, 100, 640) && IsBoundaryLine(-3, -3, 100, 860) && IsBoundaryLine(F - .1, F + .1, -1000, 2900);
		const bool bOk = Found == 2 * 7801 && Kept == 0 && bThin;
		Lines.Add(FString::Printf(TEXT("%s highway fence gone: %d of %d points on its two lines keep wire or post (want 0); the pasture's keep %d (counted only); long and thin %d"),
			bOk ? TEXT("PASS") : TEXT("FAIL"), Kept, Found, Pasture, bThin ? 1 : 0));

		// PT-FARM-GROUND: rim fence HISM materials must be instancing-ready or fall back to an instancing-ready lit MID.
		bool bMatOk = !InstancedMaterialReady(nullptr) && LoadPackageMaterial(TEXT("/Game/DoesNotExist/M_Missing_RimFence")) == nullptr;
		if (UMaterialInterface* Trans = LoadPackageMaterial(TEXT("/Game/Web/Base/M_Web_Unlit_Trans")))
			bMatOk &= !InstancedMaterialReady(Trans);
		const bool bLitBase = FPackageName::DoesPackageExist(TEXT("/Game/Web/Base/M_Web_Lit_Opaque"));
		auto CheckMat = [&](const TCHAR* Package, const TCHAR* Role, uint32 Hex, float Rough, float Metalness)
		{
			bool bFallback = false;
			UMaterialInterface* Resolved = ResolveFenceMaterial(GetTransientPackage(), Package, Role, Hex, Rough, Metalness, &bFallback);
			if (FPackageName::DoesPackageExist(Package))
			{
				UMaterialInterface* Loaded = LoadPackageMaterial(Package);
				bMatOk &= Loaded && InstancedMaterialReady(Loaded) && Resolved == Loaded && !bFallback;
			}
			else if (bLitBase) bMatOk &= Resolved && InstancedMaterialReady(Resolved) && bFallback;
			else bMatOk &= Resolved == nullptr && !bFallback;
		};
		CheckMat(TEXT("/Game/TownBuildings/Materials/M_Town_DarkWood"), TEXT("post"), 0x4b3828, .85f, 0.f);
		CheckMat(TEXT("/Game/TownBuildings/Materials/M_Town_Metal"), TEXT("wire"), 0x6f7376, .45f, .85f);
		bool bMissingFallback = false;
		UMaterialInterface* Missing = ResolveFenceMaterial(GetTransientPackage(), TEXT("/Game/DoesNotExist/M_Missing_RimFence"), TEXT("test"), 0x4b3828, .85f, 0.f, &bMissingFallback, false);
		if (bLitBase) bMatOk &= Missing && InstancedMaterialReady(Missing) && bMissingFallback;
		else bMatOk &= Missing == nullptr && !bMissingFallback;
		Lines.Add(FString::Printf(TEXT("%s rim fence HISM materials: instanced usage check and lit fallback verified (missing fallback=%d)"),
			bMatOk ? TEXT("PASS") : TEXT("FAIL"), bMissingFallback ? 1 : 0));
		return bOk && bMatOk;
	}
}
