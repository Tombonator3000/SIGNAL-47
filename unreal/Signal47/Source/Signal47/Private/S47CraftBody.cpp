#include "S47CraftBody.h"

#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "StaticMeshResources.h"
#include "UObject/GarbageCollection.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CraftBody, Log, All);

namespace S47CraftBodyLocal
{
	TAutoConsoleVariable<int32> CvBodies(TEXT("s47.craft.Bodies"), 1,
		TEXT("UFO-BODIES-20261203: 1 gives the craft that were only lights (landing lights, the lure pacer, the director's flyover and response "
			"lights, the big night's head and rising lights) a dark procedural body under their lamps (disc, triangle, cigar or cluster by the act's "
			"seed) with rim studs, an underside glow and two small point lights when near; 0 creates no body (as before)."));

	const TCHAR* LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	int32 GLive = 0;

	// ---- geometry: lofted rings round an outline (lathe for circles), hard edges between bands (the panel seams)
	struct FRing { double S; double Z; int32 Slot; bool bFlat; };
	struct FOut
	{
		TArray<FVector3f> P, N;
		TArray<FVector2f> UV;
		TArray<uint32> I[4];
	};
	void Loft(FOut& O, const TArray<FVector2D>& Outline, const TArray<FRing>& Rings, const FTransform& X)
	{
		const int32 N = Outline.Num();
		if (N < 3) return;
		TArray<FVector> Fn; Fn.SetNum(N);
		for (int32 K = 0; K + 1 < Rings.Num(); ++K)
		{
			const FRing& A = Rings[K];
			const FRing& B = Rings[K + 1];
			auto At = [&](const FRing& R, int32 J) { const FVector2D& Q = Outline[J % N]; return FVector(Q.X * R.S, Q.Y * R.S, R.Z); };
			for (int32 J = 0; J < N; ++J)
			{
				const FVector A0 = At(A, J), A1 = At(A, J + 1), B0 = At(B, J), B1 = At(B, J + 1);
				FVector C = FVector::CrossProduct(B1 - A0, A1 - B0); // the diagonals: a quad that is a triangle at a pole still has one
				const FVector Mid = (A0 + A1 + B0 + B1) * .25;
				if (FVector::DotProduct(C, Mid) < 0) C = -C; // outward from the loft's own origin (every shape here is star-shaped about it)
				Fn[J] = C.GetSafeNormal();
			}
			for (int32 J = 0; J < N; ++J)
			{
				if (Fn[J].IsNearlyZero()) continue;
				const FVector Nl = A.bFlat ? Fn[J] : (Fn[(J + N - 1) % N] + Fn[J]).GetSafeNormal();
				const FVector Nr = A.bFlat ? Fn[J] : (Fn[J] + Fn[(J + 1) % N]).GetSafeNormal();
				const FVector Q[4] = { At(A, J), At(A, J + 1), At(B, J + 1), At(B, J) };
				const FVector Qn[4] = { Nl, Nr, Nr, Nl };
				const uint32 V = uint32(O.P.Num());
				for (int32 C = 0; C < 4; ++C)
				{
					O.P.Add(FVector3f(X.TransformPosition(Q[C])));
					O.N.Add(FVector3f(X.TransformVectorNoScale(Qn[C]).GetSafeNormal()));
					O.UV.Add(FVector2f(float(J + (C == 1 || C == 2)) / float(N), float(K + (C >= 2))));
				}
				const int32 Slot = FMath::Clamp(A.Slot, 0, 3);
				static const int32 Tris[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
				for (const auto& T : Tris)
				{
					const FVector Cr = FVector::CrossProduct(Q[T[1]] - Q[T[0]], Q[T[2]] - Q[T[0]]);
					if (Cr.SizeSquared() < 1e-14) continue;
					// the engine draws a triangle whose (B - A) x (C - A) points away from its normal (S47TownWalls)
					if (FVector::DotProduct(Cr, Fn[J]) > 0) O.I[Slot].Append({ V + T[0], V + T[2], V + T[1] });
					else O.I[Slot].Append({ V + T[0], V + T[1], V + T[2] });
				}
			}
		}
	}
	TArray<FVector2D> Circle(int32 N)
	{
		TArray<FVector2D> C;
		for (int32 I = 0; I < N; ++I) { const double A = 2 * PI * I / N; C.Add(FVector2D(FMath::Cos(A), FMath::Sin(A))); }
		return C;
	}
	// Equilateral, nose on +X, circumradius 1, corners rounded with radius R.
	TArray<FVector2D> RoundedTriangle(double R, int32 ArcSeg)
	{
		TArray<FVector2D> C;
		for (int32 K = 0; K < 3; ++K)
		{
			const double Phi = 2 * PI * K / 3;
			const FVector2D Corner(FMath::Cos(Phi), FMath::Sin(Phi));
			const FVector2D Centre = Corner * (1 - 2 * R); // the arc's centre lies 2R in along the bisector (60 degree corner)
			for (int32 S = 0; S <= ArcSeg; ++S)
			{
				const double A = Phi - PI / 3 + (2 * PI / 3) * S / ArcSeg;
				C.Add(Centre + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R);
			}
		}
		return C;
	}
	TArray<FRing> SphereRings(double R, int32 Bands, int32 BottomSlot, bool bSeam)
	{
		TArray<FRing> Rs;
		for (int32 B = 0; B <= Bands; ++B)
		{
			const double T = PI * B / Bands;
			int32 Slot = 0;
			if (B == Bands - 1) Slot = BottomSlot;
			if (bSeam && B == Bands / 2 - 1) Slot = 1;
			Rs.Add({ R * FMath::Sin(T), R * FMath::Cos(T), Slot, false });
		}
		return Rs;
	}
	void StudLamp(FOut& O, const FVector& At, double R, bool bLow)
	{
		TArray<FRing> Rs = SphereRings(R, bLow ? 3 : 4, 2, false);
		for (FRing& Rg : Rs) Rg.Slot = 2;
		Loft(O, Circle(bLow ? 5 : 8), Rs, FTransform(At));
	}

	void BuildDisc(FOut& O, bool bLow)
	{
		const TArray<FRing> Rings = {
			{ 0, .115, 0, false }, { .05, .113, 0, false }, { .09, .104, 0, false }, { .12, .090, 1, false },
			{ .128, .080, 0, false }, { .14, .074, 0, true }, { .26, .055, 1, true }, { .265, .052, 0, true },
			{ .40, .028, 1, true }, { .405, .026, 0, false }, { .48, .009, 0, false }, { .5, 0, 0, false },
			{ .5, -.008, 0, false }, { .48, -.016, 0, true }, { .36, -.034, 1, true }, { .355, -.036, 0, true },
			{ .22, -.050, 1, false }, { .20, -.054, 3, false }, { .12, -.056, 0, false }, { 0, -.057, 0, false } };
		Loft(O, Circle(bLow ? 16 : 48), Rings, FTransform::Identity);
		const int32 Studs = bLow ? 6 : 10;
		for (int32 I = 0; I < Studs; ++I)
		{
			const double A = 2 * PI * (I + .5) / Studs;
			StudLamp(O, FVector(FMath::Cos(A) * .497, FMath::Sin(A) * .497, -.004), .014, bLow);
		}
	}
	void BuildTriangle(FOut& O, bool bLow)
	{
		const TArray<FRing> Rings = {
			{ 0, .070, 0, false }, { .35, .065, 0, true }, { .40, .062, 1, true }, { .42, .060, 0, true },
			{ .80, .035, 1, true }, { .82, .033, 0, true }, { 1.0, .015, 0, false }, { 1.0, -.020, 0, true },
			{ .95, -.030, 0, true }, { .30, -.030, 3, false }, { .22, -.032, 0, false }, { 0, -.033, 0, false } };
		Loft(O, RoundedTriangle(.18, bLow ? 3 : 8), Rings, FTransform::Identity);
		for (int32 K = 0; K < 3; ++K)
		{
			const double Phi = 2 * PI * K / 3;
			StudLamp(O, FVector(FMath::Cos(Phi) * .74, FMath::Sin(Phi) * .74, -.032), .035, bLow);
		}
		if (!bLow) for (int32 K = 0; K < 3; ++K)
		{
			const double Phi = 2 * PI * K / 3 + PI / 3;
			StudLamp(O, FVector(FMath::Cos(Phi) * .42, FMath::Sin(Phi) * .42, -.031), .018, bLow);
		}
	}
	void BuildCigar(FOut& O, bool bLow)
	{
		// Built round local Z, then turned so the axis is +X (local X -> Y, Y -> Z, Z -> X: a rotation).
		const FMatrix Turn(FVector(0, 1, 0), FVector(0, 0, 1), FVector(1, 0, 0), FVector::ZeroVector);
		const FTransform X(Turn);
		const TArray<FRing> Rings = {
			{ 0, 1.0, 0, false }, { .05, .99, 0, false }, { .09, .96, 0, false }, { .115, .91, 0, false },
			{ .128, .85, 3, false }, { .13, .80, 0, true }, { .13, .45, 1, true }, { .128, .44, 0, true },
			{ .13, .43, 0, true }, { .13, .0, 1, true }, { .128, -.01, 0, true }, { .13, -.02, 0, true },
			{ .13, -.45, 1, true }, { .128, -.46, 0, true }, { .13, -.47, 0, true }, { .13, -.80, 3, false },
			{ .128, -.85, 0, false }, { .115, -.91, 0, false }, { .09, -.96, 0, false }, { .05, -.99, 0, false }, { 0, -1.0, 0, false } };
		Loft(O, Circle(bLow ? 8 : 18), Rings, X);
		const int32 Studs = bLow ? 3 : 5;
		for (int32 I = 0; I < Studs; ++I)
			StudLamp(O, FVector(-.6 + 1.2 * I / FMath::Max(1, Studs - 1), 0, -.128), .022, bLow);
	}
	void BuildCluster(FOut& O, bool bLow)
	{
		const int32 Seg = bLow ? 10 : 24, Bands = bLow ? 6 : 12;
		for (int32 K = 0; K < 3; ++K)
		{
			const double Phi = 2 * PI * K / 3;
			Loft(O, Circle(Seg), SphereRings(.30, Bands, 3, true), FTransform(FVector(FMath::Cos(Phi) * .42, FMath::Sin(Phi) * .42, 0)));
		}
		// the hub that joins them: a low drum with a seam and the lamps between the spheres
		const TArray<FRing> Hub = { { 0, .11, 0, false }, { .2, .10, 0, true }, { .26, .06, 1, false }, { .26, -.06, 0, true },
			{ .2, -.10, 3, false }, { .1, -.105, 0, false }, { 0, -.11, 0, false } };
		Loft(O, Circle(bLow ? 9 : 27), Hub, FTransform::Identity);
		for (int32 K = 0; K < 3; ++K)
		{
			const double Phi = 2 * PI * K / 3 + PI / 3;
			StudLamp(O, FVector(FMath::Cos(Phi) * .26, FMath::Sin(Phi) * .26, 0), .03, bLow);
		}
	}

	// Centre and scale to a longest horizontal extent of 100 uu (1 m at scale 1, so the component's scale is the size in metres).
	void Normalise(FOut& O)
	{
		FBox3f B(ForceInit);
		for (const FVector3f& P : O.P) B += P;
		const FVector3f C = B.GetCenter(), E = B.GetExtent();
		const float S = 50.f / FMath::Max(FMath::Max(E.X, E.Y), 1e-6f);
		for (FVector3f& P : O.P) P = (P - C) * S;
	}

	UStaticMesh* Make(AS47Web* W, const FOut& O, const FString& Name, UMaterialInterface* Base)
	{
		const uint32 Count = uint32(O.P.Num());
		if (!Count) return nullptr;
		auto Data = MakeUnique<FStaticMeshRenderData>();
		Data->AllocateLODResources(1); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1;
		auto& L = Data->LODResources[0];
		L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
		auto& T = L.VertexBuffers.StaticMeshVertexBuffer; T.SetUseFullPrecisionUVs(true); T.Init(Count, 1, true);
		FBox Bounds(ForceInit);
		for (uint32 I = 0; I < Count; ++I)
		{
			L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = O.P[I]; Bounds += FVector(O.P[I]);
			const FVector N(O.N[I]);
			FVector Tx = FVector::CrossProduct(FMath::Abs(N.Z) < .9 ? FVector::UpVector : FVector::ForwardVector, N).GetSafeNormal();
			T.SetVertexTangents(I, FVector3f(Tx), FVector3f(FVector::CrossProduct(N, Tx)), FVector3f(N));
			T.SetVertexUV(I, 0, O.UV[I]);
		}
		TArray<FColor> White; White.Init(FColor::White, Count);
		L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(White);
		TArray<uint32> All;
		for (int32 S = 0; S < 4; ++S)
		{
			if (!O.I[S].Num()) continue;
			FStaticMeshSection Sec; Sec.MaterialIndex = S; Sec.FirstIndex = All.Num(); Sec.NumTriangles = uint32(O.I[S].Num() / 3);
			Sec.MinVertexIndex = 0; Sec.MaxVertexIndex = Count - 1; Sec.bEnableCollision = false; Sec.bCastShadow = false;
			L.Sections.Add(Sec); All.Append(O.I[S]);
		}
		L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0; L.SourceMeshBounds = FBoxSphereBounds(Bounds);
		L.IndexBuffer.TrySetAllowCPUAccess(true); L.IndexBuffer.SetIndices(All, EIndexBufferStride::Force32Bit);
		auto* Mesh = NewObject<UStaticMesh>(W ? static_cast<UObject*>(W) : GetTransientPackage(),
			MakeUniqueObjectName(W ? static_cast<UObject*>(W) : GetTransientPackage(), UStaticMesh::StaticClass(), FName(*Name)), RF_Transient);
		Mesh->bAllowCPUAccess = true; Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
		static const TCHAR* Slots[4] = { TEXT("Hull"), TEXT("Seam"), TEXT("Stud"), TEXT("Glow") };
		for (int32 S = 0; S < 4; ++S)
		{
			FStaticMaterial Slot(Base, FName(Slots[S])); Slot.UVChannelData = FMeshUVChannelInfo(1.f);
			Mesh->GetStaticMaterials().Add(Slot);
		}
		Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
		return Mesh;
	}

	struct FCache { TWeakObjectPtr<AS47Web> Web; TWeakObjectPtr<UStaticMesh> Mesh[8]; };
	FCache& Cache() { static FCache C; return C; }

	bool CanTouch(AS47Web* W)
	{
		return !IsEngineExitRequested() && !IsGarbageCollecting() && IsValid(W)
			&& !W->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) && !W->IsActorBeingDestroyed()
			&& IsValid(W->GetWorld()) && !W->GetWorld()->bIsTearingDown;
	}
	bool CameraAt(AS47Web* W, FVector& Out)
	{
		if (!W || !W->GetWorld()) return false;
		if (auto* PC = W->GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) { Out = PC->PlayerCameraManager->GetCameraLocation(); return true; }
		return false;
	}
}

namespace S47CraftBody
{
	bool On() { return S47CraftBodyLocal::CvBodies.GetValueOnGameThread() != 0; }
	EKind Pick(uint32 Seed)
	{
		uint32 H = Seed * 2654435761u; H ^= H >> 15; H *= 2246822519u; H ^= H >> 13;
		return EKind(H % uint32(EKind::Num));
	}
	const TCHAR* Name(EKind K)
	{
		switch (K)
		{
		case EKind::Disc: return TEXT("disc");
		case EKind::Triangle: return TEXT("triangle");
		case EKind::Cigar: return TEXT("cigar");
		case EKind::Cluster: return TEXT("cluster");
		default: return TEXT("?");
		}
	}
	UStaticMesh* Mesh(AS47Web* W, EKind K, bool bLow)
	{
		using namespace S47CraftBodyLocal;
		if (int32(K) < 0 || K >= EKind::Num) return nullptr;
		FCache& C = Cache();
		if (C.Web.Get() != W) { C = FCache(); C.Web = W; }
		const int32 Key = int32(K) * 2 + (bLow ? 1 : 0);
		if (UStaticMesh* Have = C.Mesh[Key].Get()) return Have;
		FOut O;
		switch (K)
		{
		case EKind::Disc: BuildDisc(O, bLow); break;
		case EKind::Triangle: BuildTriangle(O, bLow); break;
		case EKind::Cigar: BuildCigar(O, bLow); break;
		default: BuildCluster(O, bLow); break;
		}
		Normalise(O);
		auto* Base = LoadObject<UMaterialInterface>(nullptr, LitPath);
		UStaticMesh* M = Make(W, O, FString::Printf(TEXT("S47CraftBody_%s%s"), Name(K), bLow ? TEXT("_Low") : TEXT("")), Base);
		C.Mesh[Key] = M;
		return M;
	}
	int32 LiveBodies() { return S47CraftBodyLocal::GLive; }
}

// ---------------------------------------------------------------- one body
FS47CraftBody::~FS47CraftBody() { Drop(); }
UStaticMeshComponent* FS47CraftBody::Component() const { return Body.Get(); }

bool FS47CraftBody::Build(AS47Web* W)
{
	using namespace S47CraftBodyLocal;
	if (Body.IsValid() && Web.Get() == W) return true;
	if (Body.IsValid() || Under.IsValid() || Side.IsValid()) Drop();
	if (!CanTouch(W)) return false;
	UStaticMesh* Mesh = S47CraftBody::Mesh(W, Picked, false);
	auto* Base = LoadObject<UMaterialInterface>(nullptr, LitPath);
	if (!Mesh || !Base) return false;
	Web = W;
	auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("S47CraftBody"))));
	C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
	C->bVisibleInRayTracing = false;
	// Near-black satin metal with a faint blue-grey sheen; seams darker and rougher; studs and the underside glow lit per frame.
	const FLinearColor Colors[4] = { FLinearColor(.030f, .034f, .042f), FLinearColor(.010f, .011f, .014f), FLinearColor(1.f, .2f, .08f), FLinearColor(1.f, .8f, .7f) };
	const float Rough[4] = { .36f, .72f, .4f, .4f }, Metal[4] = { .72f, .3f, 0.f, 0.f };
	for (int32 S = 0; S < 4; ++S)
	{
		auto* Mid = UMaterialInstanceDynamic::Create(Base, W);
		Mid->SetVectorParameterValue(TEXT("Color"), Colors[S]);
		Mid->SetScalarParameterValue(TEXT("Roughness"), Rough[S]);
		Mid->SetScalarParameterValue(TEXT("Metalness"), Metal[S]);
		Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1.f);
		Mid->SetScalarParameterValue(TEXT("EmissivePower"), 0.f);
		C->SetMaterial(S, Mid); Mids[S] = Mid;
	}
	C->SetVisibility(false); C->RegisterComponent(); Body = C;
	for (int32 I = 0; I < 2; ++I)
	{
		auto* L = NewObject<UPointLightComponent>(W, MakeUniqueObjectName(W, UPointLightComponent::StaticClass(), FName(TEXT("S47CraftBodyLight"))));
		L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas); L->SetUseInverseSquaredFalloff(true); L->SetIntensity(0);
		L->SetCastShadows(false); L->SetCastVolumetricShadow(false); L->SetVolumetricScatteringIntensity(0);
		L->SetIndirectLightingIntensity(.4f); L->SetSpecularScale(.6f); L->SetSourceRadius(40);
		L->SetVisibility(false); L->RegisterComponent();
		(I == 0 ? Under : Side) = L;
	}
	bLowMesh = false;
	++GLive;
	return true;
}

void FS47CraftBody::Show(AS47Web* W, uint32 Seed, const FFrame& F)
{
	using namespace S47CraftBodyLocal;
	if (!S47CraftBody::On()) { if (bShown) Hide(); return; } // 0: never a body component
	if (!bSeeded || Seed != Seeded)
	{
		Picked = S47CraftBody::Pick(Seed); Seeded = Seed; bSeeded = true;
		if (auto* C = Body.Get()) if (CanTouch(Web.Get())) C->SetStaticMesh(S47CraftBody::Mesh(Web.Get(), Picked, bLowMesh));
	}
	if (!(F.Opacity >= .02) || F.CentreUE.ContainsNaN() || F.ForwardUE.ContainsNaN() || !FMath::IsFinite(F.SizeM)) { Hide(); return; }
	if (!Build(W)) return;
	auto* C = Body.Get();
	FVector Eye;
	const double Dist = CameraAt(W, Eye) ? FVector::Distance(Eye, F.CentreUE) * .01 : 1e4;
	const bool bLow = Dist > LowLodM;
	if (bLow != bLowMesh || !C->GetStaticMesh())
	{
		bLowMesh = bLow;
		if (UStaticMesh* M = S47CraftBody::Mesh(W, Picked, bLow)) C->SetStaticMesh(M);
	}
	const double Size = FMath::Clamp(F.SizeM, 6., 40.);
	const double HeightCm = C->GetStaticMesh() ? C->GetStaticMesh()->GetBounds().BoxExtent.Z * 2. * Size : Size * 15.;
	FVector Fwd(F.ForwardUE.X, F.ForwardUE.Y, 0); Fwd = Fwd.GetSafeNormal(); if (Fwd.IsNearlyZero()) Fwd = FVector::ForwardVector;
	const FQuat Rot = FQuat(Fwd, FMath::DegreesToRadians(FMath::Clamp(F.BankDeg, -25., 25.))) * FRotationMatrix::MakeFromXZ(Fwd, FVector::UpVector).ToQuat();
	const FVector Centre = F.CentreUE + FVector::UpVector * (FMath::Clamp(F.LiftK, -.5, 1.5) * HeightCm + FMath::Clamp(F.LiftM, -20., 40.) * 100.);
	C->SetWorldLocationAndRotation(Centre, Rot); C->SetWorldScale3D(FVector(Size)); C->SetVisibility(true);
	bShown = true;
	const double Op = FMath::Clamp(F.Opacity, 0., 1.), Glow = FMath::Clamp(F.Glow, 0., 1.);
	// a few slow-pulsing points (about 9 s) and the steady underside glow
	const double Pulse = .55 + .45 * FMath::Sin(F.Seconds * .7);
	const FLinearColor GlowColor = FMath::Lerp(F.Lamp, FLinearColor(1.f, .86f, .78f), .55f);
	if (auto* M = Mids[2].Get()) { M->SetVectorParameterValue(TEXT("Color"), F.Lamp); M->SetScalarParameterValue(TEXT("EmissivePower"), float(Op * Glow * (2.5 + 6. * Pulse))); }
	if (auto* M = Mids[3].Get()) { M->SetVectorParameterValue(TEXT("Color"), GlowColor); M->SetScalarParameterValue(TEXT("EmissivePower"), float(Op * Glow * (3. + .4 * FMath::Sin(F.Seconds * .31)))); }
	// Two small shadowless lamps light the hull from its own lights when near (the flashlight does the rest).
	NearLightsOn = 0;
	const bool bFx = W->GetGraphicsSettings().Effects > 0;
	const double NearK = F.bNearLights && bFx ? 1. - FMath::SmoothStep(NearM * .7, NearM, Dist) : 0.;
	const double S10 = Size / 10.;
	const FVector Right = Rot.GetRightVector();
	struct { UPointLightComponent* L; FVector At; double Cd; FLinearColor Col; double Reach; } Ls[2] = {
		{ Under.Get(), Centre - FVector::UpVector * (HeightCm * .5 + Size * 25.), 18. * S10 * S10, GlowColor, Size * 300. },
		{ Side.Get(), Centre + Right * (Size * 45.) + FVector::UpVector * (HeightCm * .4), 5. * S10 * S10, FLinearColor(.62f, .7f, 1.f), Size * 160. } };
	for (auto& L : Ls)
	{
		if (!L.L) continue;
		const double Cd = FMath::Min(800., Op * Glow * NearK * L.Cd);
		L.L->SetWorldLocation(L.At); L.L->SetLightColor(L.Col); L.L->SetAttenuationRadius(float(L.Reach));
		L.L->SetIntensity(float(Cd)); L.L->SetVisibility(Cd > .01);
		if (Cd > .01) ++NearLightsOn;
	}
}

void FS47CraftBody::Hide()
{
	bShown = false; NearLightsOn = 0;
	if (!S47CraftBodyLocal::CanTouch(Web.Get())) return;
	if (auto* C = Body.Get()) C->SetVisibility(false);
	for (auto* L : { Under.Get(), Side.Get() }) if (L) { L->SetIntensity(0); L->SetVisibility(false); }
}

void FS47CraftBody::Drop()
{
	const bool bHad = Body.IsValid() || Under.IsValid() || Side.IsValid();
	Hide();
	if (S47CraftBodyLocal::CanTouch(Web.Get()))
	{
		if (auto* C = Body.Get()) C->DestroyComponent();
		for (auto* L : { Under.Get(), Side.Get() }) if (L) L->DestroyComponent();
	}
	if (bHad) S47CraftBodyLocal::GLive = FMath::Max(0, S47CraftBodyLocal::GLive - 1);
	Body.Reset(); Under.Reset(); Side.Reset();
	for (auto& M : Mids) M.Reset();
}

// ---------------------------------------------------------------- self test
bool S47CraftBody::SelfTest(TArray<FString>& Lines, AS47Web* W)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& Text) { Lines.Add(FString(bPass ? TEXT("ok  craft bodies: ") : TEXT("FAIL craft bodies: ")) + Text); bOk &= bPass; };
	if (!W) { Lines.Add(TEXT("SKIP craft bodies: no web")); return true; }
	for (int32 K = 0; K < int32(EKind::Num); ++K)
	{
		int32 Verts[2] = { 0, 0 };
		for (int32 Lo = 0; Lo < 2; ++Lo)
		{
			UStaticMesh* M = Mesh(W, EKind(K), Lo != 0);
			const FStaticMeshRenderData* R = M ? M->GetRenderData() : nullptr;
			const bool bHas = R && R->LODResources.Num() > 0;
			Verts[Lo] = bHas ? int32(R->LODResources[0].GetNumVertices()) : 0;
			int32 Tris[4] = { 0, 0, 0, 0 };
			if (bHas) for (const FStaticMeshSection& S : R->LODResources[0].Sections) if (S.MaterialIndex >= 0 && S.MaterialIndex < 4) Tris[S.MaterialIndex] += S.NumTriangles;
			const FBoxSphereBounds B = M ? M->GetBounds() : FBoxSphereBounds(ForceInit);
			const double Long = FMath::Max(B.BoxExtent.X, B.BoxExtent.Y) * 2;
			Check(bHas && Verts[Lo] > 0 && Tris[0] > 0 && Tris[2] > 0 && (K == int32(EKind::Cigar) || Tris[3] > 0),
				FString::Printf(TEXT("%s%s built: %d vertices, hull %d, seam %d, studs %d, glow %d triangles"), Name(EKind(K)), Lo ? TEXT(" (low)") : TEXT(""), Verts[Lo], Tris[0], Tris[1], Tris[2], Tris[3]));
			// 1 m longest at scale 1, so 6..40 m at the act's scale stays inside its size; flat craft, never taller than wide
			Check(FMath::IsNearlyEqual(Long, 100., 1.) && B.BoxExtent.Z * 2 > 2 && B.BoxExtent.Z * 2 < 70 && B.Origin.Size() < 1.,
				FString::Printf(TEXT("%s%s bounds: longest %.1f uu, height %.1f uu (1 m = 100 at scale 1)"), Name(EKind(K)), Lo ? TEXT(" (low)") : TEXT(""), Long, B.BoxExtent.Z * 2));
		}
		Check(Verts[1] > 0 && Verts[1] < Verts[0], FString::Printf(TEXT("%s low detail has fewer vertices (%d < %d)"), Name(EKind(K)), Verts[1], Verts[0]));
	}
	int32 Seen[4] = { 0, 0, 0, 0 };
	for (uint32 S = 0; S < 400; ++S) ++Seen[int32(Pick(S))];
	Check(Seen[0] > 40 && Seen[1] > 40 && Seen[2] > 40 && Seen[3] > 40, FString::Printf(TEXT("seed picks all four (%d/%d/%d/%d of 400)"), Seen[0], Seen[1], Seen[2], Seen[3]));
	IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.craft.Bodies"));
	const int32 Old = Cv ? Cv->GetInt() : 1;
	const int32 Before = LiveBodies();
	FS47CraftBody::FFrame F; F.CentreUE = W->GetActorLocation() + FVector(0, 0, 50000); F.SizeM = 14;
	if (Cv)
	{
		Cv->Set(0, ECVF_SetByCode);
		{
			FS47CraftBody B; B.Show(W, 7, F); B.Show(W, 8, F);
			Check(!B.Component() && LiveBodies() == Before && !B.Shown(), TEXT("s47.craft.Bodies 0: no body component created"));
		}
		Cv->Set(1, ECVF_SetByCode);
		{
			FS47CraftBody B;
			for (int32 I = 0; I < 5; ++I) { F.Seconds = I; F.CentreUE.X += 1000; B.Show(W, 7, F); }
			Check(B.Component() && LiveBodies() == Before + 1 && B.Shown() && B.Kind() == Pick(7),
				FString::Printf(TEXT("one body per act: five frames, %d component (%s)"), LiveBodies() - Before, Name(B.Kind())));
			const UStaticMeshComponent* C = B.Component();
			Check(C && FMath::IsNearlyEqual(C->GetComponentScale().X, 14., .01), TEXT("body scaled to the act's size in metres"));
			B.Hide(); Check(C && !C->IsVisible(), TEXT("hide hides the body"));
		}
		Check(LiveBodies() == Before, TEXT("dropped with the act"));
		Cv->Set(Old, ECVF_SetByCode);
	}
	else Check(false, TEXT("s47.craft.Bodies registered"));
	return bOk;
}

// ---------------------------------------------------------------- picture check
namespace S47CraftBodyLocal
{
	struct FLineup
	{
		TWeakObjectPtr<US47Main> M;
		FString Root;
		int32 Stage = 0, Shot = 0;
		double StageAt = 0, WallStart = 0, Seconds = 0, YawDeg = 0;
		FS47CraftBody Bodies[4];
		uint32 Seeds[4] = { 0, 0, 0, 0 };
		FTSTicker::FDelegateHandle Handle;

		void Go(int32 Next) { Stage = Next; StageAt = FPlatformTime::Seconds(); }
		void Quit(int32 Code, const TCHAR* Why)
		{
			UE_LOG(LogS47CraftBody, Display, TEXT("S47: craft lineup %s: %s"), Code == 0 ? TEXT("done") : TEXT("FAIL"), Why);
			for (auto& B : Bodies) B.Drop();
			Stage = 99;
			FPlatformMisc::RequestExitWithStatus(false, Code);
		}
		void Place(int32 Which)
		{
			US47Main* Main = M.Get();
			static const double Dist[3] = { 40, 150, 600 }, Up[3] = { 10, 35, 110 }, Size[3] = { 9, 22, 36 }, Gap[3] = { 13, 34, 70 };
			const FVector Eye = S47Three::ToThree(Main->Player->EyeUE());
			const double A = FMath::DegreesToRadians(YawDeg);
			const FVector Dir(FMath::Cos(A), 0, FMath::Sin(A)), Right(-Dir.Z, 0, Dir.X);
			const FVector Mid = Eye + Dir * Dist[Which] + FVector(0, Up[Which], 0);
			const FVector Aim = Mid - Eye;
			Main->Player->Yaw = FMath::Atan2(-Aim.X, -Aim.Z); Main->Player->Pitch = FMath::Atan2(Aim.Y, FVector2D(Aim.X, Aim.Z).Size());
			for (int32 I = 0; I < 4; ++I)
			{
				FS47CraftBody::FFrame F;
				F.CentreUE = S47Three::ToUE(Mid + Right * (Gap[Which] * (I - 1.5)));
				F.ForwardUE = S47Three::DirToUE(Right + Dir * .4); F.SizeM = Size[Which]; F.Seconds = Seconds; F.LiftK = 0;
				Bodies[I].Show(Main->Web, Seeds[I], F);
			}
		}
		bool Step(float Dt)
		{
			if (Stage == 99) return false;
			Seconds += Dt;
			US47Main* Main = M.Get();
			const double Now = FPlatformTime::Seconds();
			if (Now - WallStart > 180) { Quit(1, TEXT("timeout")); return false; }
			if (!Main || !Main->Flow || Main->Flow->bStarting || !Main->Web || !Main->Web->IsLoaded() || !Main->Player || !Main->World || !Main->UI || S47Startup::Blocking()) return true;
			if (Stage == 0)
			{
				US47Flow::FStart Start; Start.bDev = true; Start.bFreeform = true; Start.CaseId = 0;
				Main->Flow->StartGame(Start); Go(1); return true;
			}
			if (!Main->IsFreeform() || !Main->Freeform || !Main->Freeform->Active()) return true;
			auto& F = *Main->Freeform;
			if (Stage == 1)
			{
				if (Now - StageAt < 2 || Main->World->bBusy) return true;
				const double Hour = FMath::Fmod(F.Clock(), 86400.);
				F.TestAdvance(FMath::Fmod(22 * 3600. - Hour + 86400., 86400.));
				Main->UI->Close(true); Main->Player->Place(32, 28, 0); // the SARO yard (as S47UfoVisualTest)
				Go(2); return true;
			}
			if (Stage == 2) { if (Now - StageAt < .5) return true; Shot = 0; Go(3); return true; }
			if (Stage == 3)
			{
				Place(Shot);
				if (Now - StageAt < 2.5) return true;
				static const TCHAR* Names[3] = { TEXT("lineup_near.png"), TEXT("lineup_mid.png"), TEXT("lineup_far.png") };
				FScreenshotRequest::RequestScreenshot(Root / Names[Shot], false, false);
				UE_LOG(LogS47CraftBody, Display, TEXT("S47: craft lineup shot %s (%s, %s, %s, %s)"), Names[Shot], S47CraftBody::Name(Bodies[0].Kind()), S47CraftBody::Name(Bodies[1].Kind()), S47CraftBody::Name(Bodies[2].Kind()), S47CraftBody::Name(Bodies[3].Kind()));
				Go(4); return true;
			}
			if (Stage == 4)
			{
				Place(Shot);
				if (Now - StageAt < 1) return true;
				if (++Shot < 3) { Go(3); return true; }
				Quit(0, *Root); return false;
			}
			return true;
		}
	};
	TUniquePtr<FLineup>& Lineup() { static TUniquePtr<FLineup> L; return L; }
}

void S47CraftBody::StartLineup(US47Main* M)
{
	using namespace S47CraftBodyLocal;
	FString Dir;
	if (!M || !FParse::Value(FCommandLine::Get(), TEXT("S47CraftLineup="), Dir) || Dir.IsEmpty() || Lineup()) return;
	Dir = FPaths::ConvertRelativePathToFull(Dir); FPaths::CollapseRelativeDirectories(Dir);
	IFileManager::Get().MakeDirectory(*Dir, true);
	IConsoleManager::Get().FindConsoleVariable(TEXT("s47.craft.Bodies"))->Set(1, ECVF_SetByCode);
	auto L = MakeUnique<FLineup>();
	L->M = M; L->Root = Dir; L->WallStart = L->StageAt = FPlatformTime::Seconds();
	FParse::Value(FCommandLine::Get(), TEXT("S47CraftLineupYaw="), L->YawDeg);
	for (int32 K = 0; K < 4; ++K) for (uint32 S = 0; S < 1000; ++S) if (int32(Pick(S)) == K) { L->Seeds[K] = S; break; }
	FLineup* Raw = L.Get();
	L->Handle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Raw](float Dt) { return Raw->Step(Dt); }));
	Lineup() = MoveTemp(L);
	UE_LOG(LogS47CraftBody, Display, TEXT("S47: craft lineup to %s"), *Dir);
}
