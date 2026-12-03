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
#include "Components/MaterialBillboardComponent.h"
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

	const TCHAR* CraftLitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	int32 GLive = 0;
	int32 GHold = -1;                 // FTestHold: -1 none, else what On() answers
	uint64 GLightFrame = 0; int32 GLightsUsed[2] = { 0, 0 }; // the body lights given out this frame: belly, sheen (Max*LightsPerFrame)

	// ---- geometry: lofted rings round an outline (lathe for circles), hard edges between bands (the panel seams)
	struct FRing { double S; double Z; int32 Slot; bool bFlat; };
	struct FOut
	{
		TArray<FVector3f> P, N;
		TArray<FVector2f> UV;
		TArray<uint32> I[5];            // hull, seam, studs, glow, rim shell (UFO-BODIES2)
		TArray<FVector3f> Sock, SockN;  // the lamps' sockets (centre, outward), for their halos
		TArray<uint8> SockKind;         // 0 amber, 1 warm white
		TArray<FVector4f> SockLook;     // UFO-BODIES3: strength 0..1, pulse period s (0 steady), phase, 1 if it now and then goes out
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
				const int32 Slot = FMath::Clamp(A.Slot, 0, 4);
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
	TArray<FRing> SphereRings(double R, int32 Bands, int32 BottomSlot, bool bSeam, int32 SeamSlot = 1)
	{
		TArray<FRing> Rs;
		for (int32 B = 0; B <= Bands; ++B)
		{
			const double T = PI * B / Bands;
			int32 Slot = 0;
			if (B == Bands - 1) Slot = BottomSlot;
			if (bSeam && B == Bands / 2 - 1) Slot = SeamSlot;
			Rs.Add({ R * FMath::Sin(T), R * FMath::Cos(T), Slot, false });
		}
		return Rs;
	}
	enum : uint8 { Amber = 0, White = 1 };
	void StudLamp(FOut& O, const FVector& At, double R, bool bLow, uint8 Kind = Amber, const FVector& Out = FVector(0, 0, -1), const FVector4f& Look = FVector4f(1, 0, 0, 0))
	{
		TArray<FRing> Rs = SphereRings(R, bLow ? 3 : 4, 2, false);
		for (FRing& Rg : Rs) Rg.Slot = 2;
		Loft(O, Circle(bLow ? 5 : 8), Rs, FTransform(At));
		const FVector N = Out.GetSafeNormal();
		O.Sock.Add(FVector3f(At + N * R)); O.SockN.Add(FVector3f(N)); O.SockKind.Add(Kind); O.SockLook.Add(Look);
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
		// UFO-BODIES3 (Tom's lineup 2: «Christmas lights»): five rim lamps, unevenly spaced, each its own strength and pace, one that lapses;
		// one under the belly, off centre
		struct FRim { double A; uint8 Kind; FVector4f Look; };
		const FRim Rim[5] = { { .30, White, FVector4f(1.f, 0.f, 0.f, 0.f) }, { 1.45, Amber, FVector4f(.55f, 7.3f, 1.1f, 0.f) }, { 2.05, Amber, FVector4f(.7f, 3.4f, 2.7f, 1.f) },
			{ 3.85, White, FVector4f(.8f, 0.f, 0.f, 0.f) }, { 5.20, Amber, FVector4f(.45f, 10.6f, .4f, 0.f) } };
		for (const FRim& Rm : Rim)
			StudLamp(O, FVector(FMath::Cos(Rm.A) * .5, FMath::Sin(Rm.A) * .5, -.004), .02, bLow, Rm.Kind, FVector(FMath::Cos(Rm.A), FMath::Sin(Rm.A), 0), Rm.Look);
		StudLamp(O, FVector(FMath::Cos(2.6) * .17, FMath::Sin(2.6) * .17, -.058), .018, bLow, White, FVector(0, 0, -1), FVector4f(.85f, 8.9f, .9f, 0.f));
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
			// the corner lamps (UFO-BODIES3: the third dimmer, slow, and now and then out)
			const FVector4f Look = K == 2 ? FVector4f(.4f, 6.1f, 1.9f, 1.f) : K == 1 ? FVector4f(.9f, 0.f, 0.f, 0.f) : FVector4f(1.f, 0.f, 0.f, 0.f);
			StudLamp(O, FVector(FMath::Cos(Phi) * .76, FMath::Sin(Phi) * .76, -.030), .04, bLow, White, FVector(0, 0, -1), Look);
		}
	}
	void BuildCigar(FOut& O, bool bLow)
	{
		// Built round local Z, then turned so the axis is +X (local X -> Y, Y -> Z, Z -> X: a rotation).
		const FMatrix Turn(FVector(0, 1, 0), FVector(0, 0, 1), FVector(1, 0, 0), FVector::ZeroVector);
		const FTransform X(Turn);
		const TArray<FRing> Rings = {
			{ 0, 1.0, 0, false }, { .05, .99, 0, false }, { .09, .96, 0, false }, { .115, .91, 0, false },
			{ .128, .85, 1, false }, { .13, .80, 0, true }, { .13, .45, 1, true }, { .128, .44, 0, true },
			{ .13, .43, 0, true }, { .132, .07, 3, true }, { .132, -.07, 0, true }, // UFO-BODIES2: the lit band round its middle
			{ .13, -.45, 1, true }, { .128, -.46, 0, true }, { .13, -.47, 0, true }, { .13, -.80, 1, false },
			{ .128, -.85, 0, false }, { .115, -.91, 0, false }, { .09, -.96, 0, false }, { .05, -.99, 0, false }, { 0, -1.0, 0, false } };
		Loft(O, Circle(bLow ? 8 : 18), Rings, X);
		// UFO-BODIES3: a lamp at each end, nothing along it (the band round its middle is faint)
		StudLamp(O, FVector(1.0, 0, 0), .035, bLow, White, FVector(1, 0, 0), FVector4f(1.f, 0.f, 0.f, 0.f));
		StudLamp(O, FVector(-1.0, 0, 0), .035, bLow, Amber, FVector(-1, 0, 0), FVector4f(.6f, 5.2f, .7f, 1.f));
	}
	void BuildCluster(FOut& O, bool bLow)
	{
		const int32 Seg = bLow ? 10 : 24, Bands = bLow ? 6 : 12;
		for (int32 K = 0; K < 3; ++K)
		{
			const double Phi = 2 * PI * K / 3;
			const FVector C(FMath::Cos(Phi) * .42, FMath::Sin(Phi) * .42, 0);
			// UFO-BODIES2: each sphere's band at its equator glows; a white lamp under it, two amber on its outer side
			Loft(O, Circle(Seg), SphereRings(.30, Bands, 3, true, 3), FTransform(C));
			// UFO-BODIES3: one lamp a sphere, each at its own height on its outer side, each its own strength and pace
			static const double Elev[3] = { -1.05, -.15, .45 };
			static const FVector4f Looks[3] = { FVector4f(1.f, 0.f, 0.f, 0.f), FVector4f(.55f, 4.3f, 2.2f, 0.f), FVector4f(.45f, 9.7f, .3f, 1.f) };
			const FVector Out(FMath::Cos(Phi + .3) * FMath::Cos(Elev[K]), FMath::Sin(Phi + .3) * FMath::Cos(Elev[K]), FMath::Sin(Elev[K]));
			StudLamp(O, C + Out * .30, .03, bLow, K == 0 ? White : Amber, Out, Looks[K]);
		}
		// the hub that joins them: a low drum with a seam and the lamps between the spheres
		const TArray<FRing> Hub = { { 0, .11, 0, false }, { .2, .10, 0, true }, { .26, .06, 1, false }, { .26, -.06, 0, true },
			{ .2, -.10, 3, false }, { .1, -.105, 0, false }, { 0, -.11, 0, false } };
		Loft(O, Circle(bLow ? 9 : 27), Hub, FTransform::Identity);
		// (UFO-BODIES3: the hub has no lamps)
	}

	// Centre and scale to a longest horizontal extent of 100 uu (1 m at scale 1, so the component's scale is the size in metres).
	void Normalise(FOut& O)
	{
		FBox3f B(ForceInit);
		for (const FVector3f& P : O.P) B += P;
		const FVector3f C = B.GetCenter(), E = B.GetExtent();
		const float S = 50.f / FMath::Max(FMath::Max(E.X, E.Y), 1e-6f);
		for (FVector3f& P : O.P) P = (P - C) * S;
		for (FVector3f& P : O.Sock) P = (P - C) * S;
	}
	// UFO-BODIES2: a rim that catches the sky and the ground glow at the silhouette. The material has no fresnel, so the hull is
	// copied a little outward along its normals with its faces turned inside out: only its far side draws, and only where it shows
	// past the body, as a thin edge (slot 4, a faint pale emissive).
	void RimShell(FOut& O, float Thick)
	{
		for (const int32 S : { 0, 1, 3 })
		{
			const TArray<uint32> Src = O.I[S];
			for (int32 T = 0; T + 2 < Src.Num(); T += 3)
			{
				const uint32 V = uint32(O.P.Num());
				for (const int32 K : { 0, 2, 1 })
				{
					// (copies first: an Add given an element of its own array asserts, as it may grow under it)
					const uint32 Idx = Src[T + K];
					const FVector3f P = O.P[Idx], N = O.N[Idx];
					const FVector2f UV = O.UV[Idx];
					O.P.Add(P + N * Thick); O.N.Add(-N); O.UV.Add(UV);
				}
				O.I[4].Append({ V, V + 1, V + 2 });
			}
		}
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
		for (int32 S = 0; S < 5; ++S)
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
		static const TCHAR* Slots[5] = { TEXT("Hull"), TEXT("Seam"), TEXT("Stud"), TEXT("Glow"), TEXT("Rim") };
		for (int32 S = 0; S < 5; ++S)
		{
			FStaticMaterial Slot(Base, FName(Slots[S])); Slot.UVChannelData = FMeshUVChannelInfo(1.f);
			Mesh->GetStaticMaterials().Add(Slot);
		}
		Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds)); Mesh->InitResources();
		return Mesh;
	}

	void BuildOut(S47CraftBody::EKind K, bool bLow, FOut& O)
	{
		switch (K)
		{
		case S47CraftBody::EKind::Disc: BuildDisc(O, bLow); break;
		case S47CraftBody::EKind::Triangle: BuildTriangle(O, bLow); break;
		case S47CraftBody::EKind::Cigar: BuildCigar(O, bLow); break;
		default: BuildCluster(O, bLow); break;
		}
		Normalise(O);
		RimShell(O, bLow ? 1.6f : 1.2f);
	}

	// ---- the belly: the lowest hull height over each cell of a grid across the footprint (local uu, the detailed mesh), and the
	// triangles themselves for the exact check
	constexpr double NoHull = 1e30;
	struct FBelly
	{
		int32 N = 0; double X0 = 0, Y0 = 0, Cell = 1, MinZ = 0;
		TArray<double> Z;
		TArray<FVector3f> P; TArray<uint32> I;
		TArray<FVector3f> Sock, SockN; TArray<uint8> SockKind; TArray<FVector4f> SockLook; // the lamps' sockets (detailed mesh)
		double At(double X, double Y) const
		{
			const int32 Ci = FMath::FloorToInt((X - X0) / Cell), Cj = FMath::FloorToInt((Y - Y0) / Cell);
			double Lo = NoHull;
			for (int32 J = Cj - 1; J <= Cj + 1; ++J) for (int32 Ii = Ci - 1; Ii <= Ci + 1; ++Ii)
				if (Ii >= 0 && J >= 0 && Ii < N && J < N) Lo = FMath::Min(Lo, Z[J * N + Ii]);
			return Lo; // (three by three: the edge of the footprint counts as hull)
		}
	};
	double Cross2(double Ax, double Ay, double Bx, double By) { return Ax * By - Ay * Bx; }
	// Barycentric over the triangle's projection; false off it (or edge-on)
	bool Over(const FVector3f& A, const FVector3f& B, const FVector3f& C, double X, double Y, double& Zo)
	{
		const double D = Cross2(B.X - A.X, B.Y - A.Y, C.X - A.X, C.Y - A.Y);
		if (FMath::Abs(D) < 1e-6) return false;
		const double U = Cross2(B.X - X, B.Y - Y, C.X - X, C.Y - Y) / D, V = Cross2(C.X - X, C.Y - Y, A.X - X, A.Y - Y) / D, Wt = 1 - U - V;
		if (U < -1e-4 || V < -1e-4 || Wt < -1e-4) return false;
		Zo = U * A.Z + V * B.Z + Wt * C.Z;
		return true;
	}
	const FBelly& Belly(S47CraftBody::EKind K)
	{
		static FBelly Bellies[int32(S47CraftBody::EKind::Num)];
		FBelly& B = Bellies[FMath::Clamp(int32(K), 0, int32(S47CraftBody::EKind::Num) - 1)];
		if (B.N) return B;
		FOut O; BuildOut(K, false, O);
		B.P = O.P; for (int32 S = 0; S < 5; ++S) B.I.Append(O.I[S]);
		B.Sock = O.Sock; B.SockN = O.SockN; B.SockKind = O.SockKind; B.SockLook = O.SockLook;
		FBox3f Bx(ForceInit); for (const FVector3f& P : B.P) Bx += P;
		B.MinZ = Bx.Min.Z;
		B.N = 128;
		B.Cell = FMath::Max(double(Bx.Max.X - Bx.Min.X), double(Bx.Max.Y - Bx.Min.Y)) / (B.N - 4);
		B.X0 = Bx.Min.X - 2 * B.Cell; B.Y0 = Bx.Min.Y - 2 * B.Cell;
		B.Z.Init(NoHull, B.N * B.N);
		for (int32 T = 0; T + 2 < B.I.Num(); T += 3)
		{
			const FVector3f& A = B.P[B.I[T]]; const FVector3f& Bv = B.P[B.I[T + 1]]; const FVector3f& C = B.P[B.I[T + 2]];
			const int32 I0 = FMath::Max(0, FMath::FloorToInt((FMath::Min3(A.X, Bv.X, C.X) - B.X0) / B.Cell));
			const int32 I1 = FMath::Min(B.N - 1, FMath::FloorToInt((FMath::Max3(A.X, Bv.X, C.X) - B.X0) / B.Cell));
			const int32 J0 = FMath::Max(0, FMath::FloorToInt((FMath::Min3(A.Y, Bv.Y, C.Y) - B.Y0) / B.Cell));
			const int32 J1 = FMath::Min(B.N - 1, FMath::FloorToInt((FMath::Max3(A.Y, Bv.Y, C.Y) - B.Y0) / B.Cell));
			for (int32 J = J0; J <= J1; ++J) for (int32 Ii = I0; Ii <= I1; ++Ii)
			{
				double Zc;
				if (Over(A, Bv, C, B.X0 + (Ii + .5) * B.Cell, B.Y0 + (J + .5) * B.Cell, Zc)) B.Z[J * B.N + Ii] = FMath::Min(B.Z[J * B.N + Ii], Zc);
			}
		}
		for (int32 Pass = 0; Pass < 2; ++Pass) // the rim's edge-on bands draw nothing: grow the footprint by two cells, at their neighbours' lowest
		{
			TArray<double> Next = B.Z;
			for (int32 J = 0; J < B.N; ++J) for (int32 Ii = 0; Ii < B.N; ++Ii) if (B.Z[J * B.N + Ii] >= NoHull)
			{
				double Lo = NoHull;
				for (int32 Dj = -1; Dj <= 1; ++Dj) for (int32 Di = -1; Di <= 1; ++Di)
				{
					const int32 X = Ii + Di, Y = J + Dj;
					if (X >= 0 && Y >= 0 && X < B.N && Y < B.N) Lo = FMath::Min(Lo, B.Z[Y * B.N + X]);
				}
				Next[J * B.N + Ii] = Lo;
			}
			B.Z = MoveTemp(Next);
		}
		return B;
	}
	// Points round a light's sphere that must stay out of the hull: its middle, top, sides and upper diagonals (world offsets, cm)
	void Samples(const FVector4& L, TArray<FVector>& Out)
	{
		const FVector C(L.X, L.Y, L.Z); const double R = FMath::Max(0., double(L.W));
		Out.Reset();
		Out.Add(C); Out.Add(C + FVector(0, 0, R));
		for (const FVector& D : { FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0) }) { Out.Add(C + D * R); Out.Add(C + (D * .7 + FVector(0, 0, .7)) * R); }
		for (const FVector& D : { FVector(.55, .55, .6), FVector(-.55, .55, .6), FVector(.55, -.55, .6), FVector(-.55, -.55, .6) }) Out.Add(C + D * R);
	}

	struct FCache { TWeakObjectPtr<AS47Web> Web; TWeakObjectPtr<UStaticMesh> Mesh[8]; };
	FCache& Cache() { static FCache C; return C; }

	bool CraftCanTouch(AS47Web* W)
	{
		return !IsEngineExitRequested() && !IsGarbageCollecting() && IsValid(W)
			&& !W->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) && !W->IsActorBeingDestroyed()
			&& IsValid(W->GetWorld()) && !W->GetWorld()->bIsTearingDown;
	}
	bool CraftCameraAt(AS47Web* W, FVector& Out)
	{
		if (!W || !W->GetWorld()) return false;
		if (auto* PC = W->GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) { Out = PC->PlayerCameraManager->GetCameraLocation(); return true; }
		return false;
	}
	bool TakeLight(int32 Which)
	{
		if (GLightFrame != GFrameCounter) { GLightFrame = GFrameCounter; GLightsUsed[0] = GLightsUsed[1] = 0; }
		const int32 Cap = Which == 0 ? S47CraftBody::MaxUnderLightsPerFrame : S47CraftBody::MaxSheenLightsPerFrame;
		if (GLightsUsed[Which] >= Cap) return false;
		++GLightsUsed[Which]; return true;
	}
	const TCHAR* CraftGlowPath = TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow");
	const FLinearColor LampAmber(1.f, .55f, .2f), LampWhite(1.f, .86f, .66f);
}

namespace S47CraftBody
{
	bool On() { return S47CraftBodyLocal::GHold >= 0 ? S47CraftBodyLocal::GHold != 0 : S47CraftBodyLocal::CvBodies.GetValueOnGameThread() != 0; }
	FTestHold::FTestHold(int32 Value) : Old(S47CraftBodyLocal::GHold) { S47CraftBodyLocal::GHold = Value; }
	FTestHold::~FTestHold() { S47CraftBodyLocal::GHold = Old; }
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
		if (int32(K) < 0 || K >= EKind::Num) return nullptr;
		S47CraftBodyLocal::FCache& C = S47CraftBodyLocal::Cache();
		if (C.Web.Get() != W) { C = S47CraftBodyLocal::FCache(); C.Web = W; }
		const int32 Key = int32(K) * 2 + (bLow ? 1 : 0);
		if (UStaticMesh* Have = C.Mesh[Key].Get()) return Have;
		S47CraftBodyLocal::FOut O;
		S47CraftBodyLocal::BuildOut(K, bLow, O);
		auto* Base = LoadObject<UMaterialInterface>(nullptr, S47CraftBodyLocal::CraftLitPath);
		UStaticMesh* M = S47CraftBodyLocal::Make(W, O, FString::Printf(TEXT("S47CraftBody_%s%s"), Name(K), bLow ? TEXT("_Low") : TEXT("")), Base);
		C.Mesh[Key] = M;
		return M;
	}
	int32 LiveBodies() { return S47CraftBodyLocal::GLive; }

	FVector FitCentre(EKind Kind, const FQuat& Rot, double SizeM, const FVector& CentreUE, const TArray<FVector4>& Lights, double ClearM)
	{
		if (!Lights.Num()) return CentreUE;
		const S47CraftBodyLocal::FBelly& B = S47CraftBodyLocal::Belly(Kind);
		const double S = FMath::Clamp(SizeM, 6., 40.); // one local uu is S cm
		const FQuat Inv = Rot.Inverse();
		double Mean = 0; for (const FVector4& L : Lights) Mean += L.Z; Mean /= Lights.Num();
		// at least: the belly's lowest point at the lights' mean height (they hang at its belly or by its rim)
		double Z = Mean - B.MinZ * S;
		TArray<FVector> Pts;
		for (int32 Pass = 0; Pass < 6; ++Pass)
		{
			double Need = 0;
			for (const FVector4& L : Lights)
			{
				S47CraftBodyLocal::Samples(L, Pts);
				for (const FVector& P : Pts)
				{
					const FVector Loc = Inv.RotateVector(P - FVector(CentreUE.X, CentreUE.Y, Z)) / S;
					const double Hz = B.At(Loc.X, Loc.Y);
					if (Hz >= S47CraftBodyLocal::NoHull) continue;
					Need = FMath::Max(Need, ClearM * 100. - (Hz - Loc.Z) * S);
				}
			}
			if (Need <= .5) break;
			Z += Need + 1.;
		}
		return FVector(CentreUE.X, CentreUE.Y, Z);
	}
	bool LightsClear(EKind Kind, const FQuat& Rot, double SizeM, const FVector& BodyCentreUE, const TArray<FVector4>& Lights, double MinGapM, FString* Why)
	{
		const S47CraftBodyLocal::FBelly& B = S47CraftBodyLocal::Belly(Kind);
		const double S = FMath::Clamp(SizeM, 6., 40.);
		const FQuat Inv = Rot.Inverse();
		TArray<FVector> Pts;
		for (int32 Li = 0; Li < Lights.Num(); ++Li)
		{
			S47CraftBodyLocal::Samples(Lights[Li], Pts);
			for (const FVector& P : Pts)
			{
				const FVector Loc = Inv.RotateVector(P - BodyCentreUE) / S;
				for (int32 T = 0; T + 2 < B.I.Num(); T += 3)
				{
					double Zt;
					if (!S47CraftBodyLocal::Over(B.P[B.I[T]], B.P[B.I[T + 1]], B.P[B.I[T + 2]], Loc.X, Loc.Y, Zt)) continue;
					if ((Zt - Loc.Z) * S < MinGapM * 100.)
					{
						if (Why) *Why = FString::Printf(TEXT("light %d (r %.1f m) %.2f m under a face at local (%.1f, %.1f)"), Li, Lights[Li].W / 100., (Zt - Loc.Z) * S / 100., Loc.X, Loc.Y);
						return false;
					}
				}
			}
		}
		return true;
	}
}

// ---------------------------------------------------------------- one body
FS47CraftBody::~FS47CraftBody() { Drop(); }
UStaticMeshComponent* FS47CraftBody::Component() const { return Body.Get(); }

bool FS47CraftBody::Build(AS47Web* W)
{
	if (Body.IsValid() && Web.Get() == W) return true;
	if (Body.IsValid() || Under.IsValid() || Side.IsValid() || Halos.Num()) Drop();
	if (!S47CraftBodyLocal::CraftCanTouch(W)) return false;
	UStaticMesh* Mesh = S47CraftBody::Mesh(W, Picked, false);
	UStaticMesh* Low = S47CraftBody::Mesh(W, Picked, true);
	auto* Base = LoadObject<UMaterialInterface>(nullptr, S47CraftBodyLocal::CraftLitPath);
	if (!Mesh || !Low || !Base) return false;
	Web = W; HiMesh.Reset(Mesh); LoMesh.Reset(Low);
	auto* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("S47CraftBody"))));
	C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
	C->bVisibleInRayTracing = false;
	// Near-black satin metal with a faint blue-grey sheen; seams darker and rougher; studs and the underside glow lit per frame; the rim
	// shell a pale grey-blue whose faint emissive is the edge catching the night sky.
	const FLinearColor Colors[5] = { FLinearColor(.034f, .038f, .046f), FLinearColor(.010f, .011f, .014f), S47CraftBodyLocal::LampAmber, FLinearColor(1.f, .8f, .6f), FLinearColor(.46f, .52f, .64f) };
	const float Rough[5] = { .32f, .72f, .4f, .4f, .6f }, Metal[5] = { .75f, .3f, 0.f, 0.f, 0.f };
	for (int32 S = 0; S < 5; ++S)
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
		L->SetIndirectLightingIntensity(.5f); L->SetSpecularScale(1.f); L->SetSourceRadius(60);
		L->SetVisibility(false); L->RegisterComponent();
		(I == 0 ? Under : Side) = L;
	}
	// UFO-BODIES2: a soft glow on each lamp (the studs alone are too small to read under the night's exposure past 40 m)
	if (auto* Glow = LoadObject<UMaterialInterface>(nullptr, S47CraftBodyLocal::CraftGlowPath))
	{
		const S47CraftBodyLocal::FBelly& B = S47CraftBodyLocal::Belly(Picked);
		for (int32 I = 0; I < B.Sock.Num(); ++I)
		{
			auto* D = UMaterialInstanceDynamic::Create(Glow, W);
			D->SetVectorParameterValue(TEXT("Color"), B.SockKind[I] ? S47CraftBodyLocal::LampWhite : S47CraftBodyLocal::LampAmber);
			D->SetScalarParameterValue(TEXT("Brightness"), 0.f); HaloMids.Add(D);
			auto* H = NewObject<UMaterialBillboardComponent>(W, MakeUniqueObjectName(W, UMaterialBillboardComponent::StaticClass(), FName(TEXT("S47CraftBodyHalo"))));
			H->SetupAttachment(W->GetRootComponent()); H->SetMobility(EComponentMobility::Movable);
			H->AddElement(D, nullptr, false, 50, 30, nullptr);
			H->SetCollisionEnabled(ECollisionEnabled::NoCollision); H->SetCastShadow(false);
			H->SetVisibility(false); H->RegisterComponent();
			Halos.Add(H); HaloSize.Add(50.f);
		}
	}
	bLowMesh = false;
	++S47CraftBodyLocal::GLive;
	return true;
}

void FS47CraftBody::Show(AS47Web* W, uint32 Seed, const FFrame& F)
{
	if (!S47CraftBody::On()) { if (bShown) Hide(); return; } // 0: never a body component
	if (!bSeeded || Seed != Seeded)
	{
		const S47CraftBody::EKind Was = Picked;
		Picked = S47CraftBody::Pick(Seed); Seeded = Seed; bSeeded = true;
		if (Picked != Was && (Body.IsValid() || Halos.Num())) Drop(); // (another body: its own mesh and lamps, made again below)
	}
	// The hull comes in with the lights at half strength and goes at under .45 (an opaque body cannot fade; never a black pop out of nothing)
	const bool bFinite = !F.CentreUE.ContainsNaN() && !F.ForwardUE.ContainsNaN() && FMath::IsFinite(F.SizeM) && FMath::IsFinite(F.Opacity);
	bHullOn = bFinite && (bHullOn ? F.Opacity >= HideBelow : F.Opacity >= ShowAt);
	if (!bHullOn) { Hide(); return; }
	if (!Build(W)) return;
	bHullOn = true;
	auto* C = Body.Get();
	FVector Eye;
	const bool bEye = S47CraftBodyLocal::CraftCameraAt(W, Eye);
	const double Dist = bEye ? FVector::Distance(Eye, F.CentreUE) * .01 : 1e4;
	const bool bLow = bLowMesh ? Dist > LowLodOutM : Dist > LowLodInM;
	if (bLow != bLowMesh || !C->GetStaticMesh())
	{
		bLowMesh = bLow;
		if (UStaticMesh* M = bLow ? LoMesh.Get() : HiMesh.Get()) C->SetStaticMesh(M);
	}
	const double Size = FMath::Clamp(F.SizeM, 6., 40.);
	const double HalfZ = HiMesh.IsValid() ? HiMesh->GetBounds().BoxExtent.Z * Size : Size * 7.5; // half its height, cm
	const double HeightCm = HalfZ * 2.;
	FVector Fwd(F.ForwardUE.X, F.ForwardUE.Y, 0); Fwd = Fwd.GetSafeNormal(); if (Fwd.IsNearlyZero()) Fwd = FVector::ForwardVector;
	const FQuat Rot = FQuat(Fwd, FMath::DegreesToRadians(FMath::Clamp(F.BankDeg, -25., 25.))) * FRotationMatrix::MakeFromXZ(Fwd, FVector::UpVector).ToQuat();
	// From the act's lights: every one under the belly by ClearM or outside the footprint (S47CraftBody::FitCentre); else LiftK/LiftM.
	const FVector Centre = F.Lights.Num()
		? S47CraftBody::FitCentre(Picked, Rot, Size, F.CentreUE, F.Lights, FMath::Clamp(F.ClearM, .1, 5.))
		: F.CentreUE + FVector::UpVector * (FMath::Clamp(F.LiftK, -.5, 1.5) * HeightCm + FMath::Clamp(F.LiftM, -20., 40.) * 100.);
	C->SetWorldLocationAndRotation(Centre, Rot); C->SetWorldScale3D(FVector(Size)); C->SetVisibility(true);
	bShown = true;
	const double Op = FMath::Clamp(F.Opacity, 0., 1.), Glow = FMath::Clamp(F.Glow, 0., 1.);
	// UFO-BODIES3 (Tom's lineup 2: «Christmas lights»; a horror game): few lamps, each its own strength; the white ones steady, the amber
	// dimmer with slow pulses out of step (3 to 11 s); one on each body now and then goes out for about a second. The studs are only the
	// lamps' lenses (dim); the halos are the light. The belly's glow stays strong (it gives the weight); on the cigar and the cluster the
	// bands are faint. The rim a faint pale edge.
	static const double GlowK[int32(S47CraftBody::EKind::Num)] = { 1., 1., .3, .35 };
	const FLinearColor Amber = FMath::Lerp(S47CraftBodyLocal::LampAmber, F.Lamp, .5f);
	const FLinearColor GlowColor = FMath::Lerp(F.Lamp, FLinearColor(1.f, .84f, .66f), .55f);
	if (auto* M = Mids[2].Get()) { M->SetVectorParameterValue(TEXT("Color"), Amber); M->SetScalarParameterValue(TEXT("EmissivePower"), float(Op * Glow * 4.)); }
	if (auto* M = Mids[3].Get()) { M->SetVectorParameterValue(TEXT("Color"), GlowColor); M->SetScalarParameterValue(TEXT("EmissivePower"), float(Op * Glow * GlowK[FMath::Clamp(int32(Picked), 0, 3)] * (9. + .8 * FMath::Sin(F.Seconds * .31)))); }
	if (auto* M = Mids[4].Get()) M->SetScalarParameterValue(TEXT("EmissivePower"), float(Op * .2));
	// The halos: at each lamp, a little out from it, a soft oval (wider than tall), at least a couple of pixels at the distance so a far
	// craft shows tight points, not blobs
	{
		const S47CraftBodyLocal::FBelly& B = S47CraftBodyLocal::Belly(Picked);
		const FTransform X(Rot, Centre, FVector(Size));
		for (int32 I = 0; I < Halos.Num() && I < B.Sock.Num(); ++I) if (UMaterialBillboardComponent* H = Halos[I].Get())
		{
			const bool bWhite = B.SockKind[I] != 0;
			const FVector4f Look = B.SockLook.IsValidIndex(I) ? B.SockLook[I] : FVector4f(1, 0, 0, 0);
			double Lit = Look.X * (bWhite ? 1. : .7);
			if (Look.Y > .5f) Lit *= .5 + .5 * FMath::Sin(2. * PI * F.Seconds / Look.Y + Look.Z); // its own slow pulse
			if (Look.W > .5f)
			{
				// now and then out for about a second: an uneven draw by the second (about one in nine), never on a body's first seconds
				const uint32 Sec = uint32(FMath::Max(0., F.Seconds + Look.Z * 7.)), Hsh = (Sec * 2654435761u) ^ (Seeded * 2246822519u) ^ uint32(I * 97);
				if (F.Seconds > 3. && ((Hsh >> 7) % 9u) == 0u) Lit = 0.;
			}
			if (UMaterialInstanceDynamic* D = HaloMids.IsValidIndex(I) ? HaloMids[I].Get() : nullptr)
			{
				if (!bWhite) D->SetVectorParameterValue(TEXT("Color"), Amber);
				D->SetScalarParameterValue(TEXT("Brightness"), float(Op * Glow * 1.4 * Lit));
			}
			const double WorldCm = Size * (bWhite ? 5.5 : 4.) * (.6 + .4 * Look.X); // the lamp's own glow, about half of before
			const double FloorCm = Dist * (bWhite ? .24 : .2);                       // about two to three pixels wide at any distance
			const float Half = float(FMath::Max(WorldCm, FloorCm) * .5);
			H->SetWorldLocation(X.TransformPosition(FVector(B.Sock[I])) + Rot.RotateVector(FVector(B.SockN[I])) * (Half * .3));
			if (!FMath::IsNearlyEqual(HaloSize[I], Half, Half * .04f) && H->Elements.Num())
			{
				HaloSize[I] = Half; H->Elements[0].BaseSizeX = Half * 2.4f; H->Elements[0].BaseSizeY = Half * 1.5f; H->MarkRenderStateDirty();
			}
			H->SetVisibility(Lit > .01);
		}
	}
	// Two small shadowless lamps light the hull from its own lights when near: one just under the belly (the hull's underside and the
	// ground), one out toward the viewer for the satin sheen; the flashlight does the rest. All bodies together at most
	// MaxUnderLightsPerFrame and MaxSheenLightsPerFrame in a frame.
	NearLightsOn = 0;
	const bool bFx = W->GetGraphicsSettings().Effects > 0;
	const double NearK = F.bNearLights && bFx ? 1. - FMath::SmoothStep(NearM * .7, NearM, Dist) : 0.;
	FVector ToEye = bEye ? (Eye - Centre).GetSafeNormal() : -FVector::UpVector; if (ToEye.IsNearlyZero()) ToEye = -FVector::UpVector;
	struct { UPointLightComponent* L; FVector At; double Cd; FLinearColor Col; double Reach; } Ls[2] = {
		{ Under.Get(), Centre - FVector::UpVector * (HalfZ + 60.), 1.3 * Size * Size, GlowColor, FMath::Max(Size * 350., 3000.) },
		{ Side.Get(), Centre + ToEye * (Size * 60.) + FVector::UpVector * (HalfZ * .3), .5 * Size * Size, FLinearColor(1.f, .86f, .72f), Size * 200. } }; // (UFO-BODIES3: the sheen a touch weaker)
	for (int32 K = 0; K < 2; ++K)
	{
		auto& L = Ls[K];
		if (!L.L) continue;
		double Cd = FMath::Min(3000., Op * Glow * NearK * L.Cd);
		if (Cd > .01 && !S47CraftBodyLocal::TakeLight(K)) Cd = 0;
		L.L->SetWorldLocation(L.At); L.L->SetLightColor(L.Col); L.L->SetAttenuationRadius(float(L.Reach));
		L.L->SetIntensity(float(Cd)); L.L->SetVisibility(Cd > .01);
		if (Cd > .01) ++NearLightsOn;
	}
}

void FS47CraftBody::Hide()
{
	bShown = false; bHullOn = false; NearLightsOn = 0;
	if (!S47CraftBodyLocal::CraftCanTouch(Web.Get())) return;
	if (auto* C = Body.Get()) C->SetVisibility(false);
	for (auto* L : { Under.Get(), Side.Get() }) if (L) { L->SetIntensity(0); L->SetVisibility(false); }
	for (auto& H : Halos) if (auto* C = H.Get()) C->SetVisibility(false);
}

void FS47CraftBody::Drop()
{
	const bool bHad = Body.IsValid() || Under.IsValid() || Side.IsValid();
	Hide();
	if (S47CraftBodyLocal::CraftCanTouch(Web.Get()))
	{
		if (auto* C = Body.Get()) C->DestroyComponent();
		for (auto* L : { Under.Get(), Side.Get() }) if (L) L->DestroyComponent();
		for (auto& H : Halos) if (auto* C = H.Get()) C->DestroyComponent();
	}
	if (bHad) S47CraftBodyLocal::GLive = FMath::Max(0, S47CraftBodyLocal::GLive - 1);
	Body.Reset(); Under.Reset(); Side.Reset(); Halos.Reset(); HaloSize.Reset();
	for (auto& M : Mids) M.Reset();
	HaloMids.Reset();
	// (the strong holds go with the body; at engine exit they are let go without touching the objects' state)
	if (!IsEngineExitRequested()) { HiMesh.Reset(); LoMesh.Reset(); }
}

// ---------------------------------------------------------------- self test
namespace S47CraftBodyLocal
{
	// The acts' light layouts as the acts place them (UE cm, Z up; w the light's radius), with the body size and heading they give it
	struct FLayout { const TCHAR* Name; TArray<FVector4> Lights; double SizeM; FVector Fwd; double Bank; };
	TArray<FLayout> Layouts()
	{
		TArray<FLayout> Out;
		for (int32 N = 2; N <= 3; ++N) for (int32 Near = 0; Near < 2; ++Near)
		{
			// S47UfoTropes StepPacer: 16 m back and 6 m to the side per light, 3 m of slow bob; size 2.6 m (1.1 near)
			FLayout L; L.Name = Near ? TEXT("pacer near") : TEXT("pacer");
			for (int32 I = 0; I < N; ++I) L.Lights.Add(FVector4(-1600. * I, 600. * I, 300. * FMath::Sin(I * 2.1), Near ? 55. : 130.));
			const FVector Span(L.Lights[0].X - L.Lights[N - 1].X, L.Lights[0].Y - L.Lights[N - 1].Y, 0);
			L.SizeM = Span.Size() / 100. + (Near ? 7. : 10.); L.Fwd = Span; L.Bank = 4; Out.Add(L);
		}
		{
			// S47FreeformDirector: the response and flyover lamps, five metres apart, .6 m of drift
			FLayout L; L.Name = TEXT("flyover");
			for (int32 I = 1; I <= 3; ++I) L.Lights.Add(FVector4((I - 2) * 500., 0, 60. * FMath::Sin(I * 1.3), 40.));
			L.SizeM = 17; L.Fwd = FVector(1, 0, 0); L.Bank = 3; Out.Add(L);
		}
		{
			// S47Happenings "lander": three glow balls of 10.5 m (twinkle up to 1.35) on a 7 m ring
			FLayout L; L.Name = TEXT("lander");
			for (int32 I = 0; I < 3; ++I) { const double A = I * 2. * PI / 3; L.Lights.Add(FVector4(FMath::Cos(A) * 700., FMath::Sin(A) * 700., 0, 525. * 1.35)); }
			L.SizeM = 26; L.Fwd = FVector(1, 0, 0); L.Bank = 0; Out.Add(L);
		}
		{
			// S47BigNight variant 2: the rising points (worst bob), each its sprite's half width
			FLayout L; L.Name = TEXT("big night rising");
			for (int32 I = 0; I < 9; ++I)
			{
				const double A = I * 2.39996 + .4, R = 6 + (I % 3) * 7 + (I % 2) * 3.5, Dy = double((I * 37) % 9 - 4) * 6. + 2.;
				L.Lights.Add(FVector4(FMath::Cos(A) * R * 100., FMath::Sin(A) * R * 100., Dy * 100., (6. + (I % 4) * 1.5) * 50.));
			}
			L.SizeM = 40; L.Fwd = FVector(1, 0, 0); L.Bank = 0; Out.Add(L);
		}
		{
			FLayout L; L.Name = TEXT("big night head"); L.Lights.Add(FVector4(0, 0, 0, 1500.)); L.SizeM = 40; L.Fwd = FVector(1, .3, 0); L.Bank = 8; Out.Add(L);
		}
		return Out;
	}
}

bool S47CraftBody::SelfTest(TArray<FString>& Lines, AS47Web* W)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& Text) { Lines.Add(FString(bPass ? TEXT("ok  craft bodies: ") : TEXT("FAIL craft bodies: ")) + Text); bOk &= bPass; };
	// The fit, from geometry alone: every act's lights clear of every body (exact, every face of the detailed mesh)
	for (const S47CraftBodyLocal::FLayout& L : S47CraftBodyLocal::Layouts())
		for (int32 K = 0; K < int32(EKind::Num); ++K)
		{
			FVector Fwd = FVector(L.Fwd.X, L.Fwd.Y, 0).GetSafeNormal(); if (Fwd.IsNearlyZero()) Fwd = FVector::ForwardVector;
			const FQuat Rot = FQuat(Fwd, FMath::DegreesToRadians(L.Bank)) * FRotationMatrix::MakeFromXZ(Fwd, FVector::UpVector).ToQuat();
			FVector Mid = FVector::ZeroVector; for (const FVector4& P : L.Lights) Mid += FVector(P.X, P.Y, P.Z); Mid /= L.Lights.Num();
			const double Size = FMath::Clamp(L.SizeM, 6., 40.);
			const FVector At = FitCentre(EKind(K), Rot, Size, Mid, L.Lights, .45);
			FString Why;
			Check(LightsClear(EKind(K), Rot, Size, At, L.Lights, .2, &Why),
				FString::Printf(TEXT("%s lights clear of the %s (%.0f m)%s%s"), L.Name, Name(EKind(K)), Size, Why.IsEmpty() ? TEXT("") : TEXT(": "), *Why));
		}
	if (!W) { Lines.Add(TEXT("SKIP craft bodies: no web")); return bOk; }
	for (int32 K = 0; K < int32(EKind::Num); ++K)
	{
		int32 Verts[2] = { 0, 0 };
		for (int32 Lo = 0; Lo < 2; ++Lo)
		{
			UStaticMesh* M = Mesh(W, EKind(K), Lo != 0);
			const FStaticMeshRenderData* R = M ? M->GetRenderData() : nullptr;
			const bool bHas = R && R->LODResources.Num() > 0;
			Verts[Lo] = bHas ? int32(R->LODResources[0].GetNumVertices()) : 0;
			int32 Tris[5] = { 0, 0, 0, 0, 0 };
			if (bHas) for (const FStaticMeshSection& S : R->LODResources[0].Sections) if (S.MaterialIndex >= 0 && S.MaterialIndex < 5) Tris[S.MaterialIndex] += S.NumTriangles;
			const FBoxSphereBounds B = M ? M->GetBounds() : FBoxSphereBounds(ForceInit);
			const double Long = FMath::Max(B.BoxExtent.X, B.BoxExtent.Y) * 2;
			Check(bHas && Verts[Lo] > 0 && Tris[0] > 0 && Tris[2] > 0 && Tris[3] > 0 && Tris[4] > 0,
				FString::Printf(TEXT("%s%s built: %d vertices, hull %d, seam %d, studs %d, glow %d, rim %d triangles"), Name(EKind(K)), Lo ? TEXT(" (low)") : TEXT(""), Verts[Lo], Tris[0], Tris[1], Tris[2], Tris[3], Tris[4]));
			// 1 m longest at scale 1 (and the rim shell's 1.2 to 1.6 uu each side), so 6..40 m at the act's scale stays within 4 % of its
			// size; flat craft, never taller than wide
			Check(Long >= 99. && Long <= 104. && B.BoxExtent.Z * 2 > 2 && B.BoxExtent.Z * 2 < 74 && B.Origin.Size() < 2.,
				FString::Printf(TEXT("%s%s bounds: longest %.1f uu, height %.1f uu (1 m = 100 at scale 1)"), Name(EKind(K)), Lo ? TEXT(" (low)") : TEXT(""), Long, B.BoxExtent.Z * 2));
		}
		{
			const S47CraftBodyLocal::FBelly& Bl = S47CraftBodyLocal::Belly(EKind(K));
			int32 Whites = 0; for (uint8 Kd : Bl.SockKind) Whites += Kd ? 1 : 0;
			int32 Lapses = 0; for (const FVector4f& Lk : Bl.SockLook) Lapses += Lk.W > .5f ? 1 : 0;
			// (UFO-BODIES3: two to six lamps, at least one warm white, one that lapses; a look for each)
			Check(Bl.Sock.Num() >= 2 && Bl.Sock.Num() <= 6 && Whites >= 1 && Lapses == 1 && Bl.Sock.Num() == Bl.SockN.Num() && Bl.Sock.Num() == Bl.SockLook.Num(),
				FString::Printf(TEXT("%s has %d lamps for halos (%d warm white, %d amber)"), Name(EKind(K)), Bl.Sock.Num(), Whites, Bl.Sock.Num() - Whites));
		}
		Check(Verts[1] > 0 && Verts[1] < Verts[0], FString::Printf(TEXT("%s low detail has fewer vertices (%d < %d)"), Name(EKind(K)), Verts[1], Verts[0]));
	}
	int32 Seen[4] = { 0, 0, 0, 0 };
	for (uint32 S = 0; S < 400; ++S) ++Seen[int32(Pick(S))];
	Check(Seen[0] > 40 && Seen[1] > 40 && Seen[2] > 40 && Seen[3] > 40, FString::Printf(TEXT("seed picks all four (%d/%d/%d/%d of 400)"), Seen[0], Seen[1], Seen[2], Seen[3]));
	const int32 Before = LiveBodies();
	FS47CraftBody::FFrame F; F.CentreUE = W->GetActorLocation() + FVector(0, 0, 50000); F.SizeM = 14;
	{
		const FTestHold Off(0); // (a hold, not the cvar: what -ExecCmds or the ini set cannot change the test)
		FS47CraftBody B; B.Show(W, 7, F); B.Show(W, 8, F);
		Check(!B.Component() && LiveBodies() == Before && !B.Shown(), TEXT("s47.craft.Bodies 0: no body component created"));
	}
	{
		const FTestHold On1(1);
		FS47CraftBody B;
		F.Opacity = .3; B.Show(W, 7, F);
		Check(!B.Shown(), TEXT("no hull while the lights are under half strength"));
		F.Opacity = 1;
		for (int32 I = 0; I < 5; ++I) { F.Seconds = I; F.CentreUE.X += 1000; B.Show(W, 7, F); }
		Check(B.Component() && LiveBodies() == Before + 1 && B.Shown() && B.Kind() == Pick(7),
			FString::Printf(TEXT("one body per act: five frames, %d component (%s)"), LiveBodies() - Before, Name(B.Kind())));
		const UStaticMeshComponent* C = B.Component();
		Check(C && FMath::IsNearlyEqual(C->GetComponentScale().X, 14., .01), TEXT("body scaled to the act's size in metres"));
		F.Opacity = .47; B.Show(W, 7, F);
		Check(B.Shown(), TEXT("fading out, the hull holds to .45 (no flicker at the threshold)"));
		B.Hide(); Check(C && !C->IsVisible(), TEXT("hide hides the body"));
	}
	Check(LiveBodies() == Before, TEXT("dropped with the act"));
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
		TUniquePtr<S47CraftBody::FTestHold> Hold;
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
	FString Dir;
	if (!M || !FParse::Value(FCommandLine::Get(), TEXT("S47CraftLineup="), Dir) || Dir.IsEmpty() || S47CraftBodyLocal::Lineup()) return;
	Dir = FPaths::ConvertRelativePathToFull(Dir); FPaths::CollapseRelativeDirectories(Dir);
	IFileManager::Get().MakeDirectory(*Dir, true);
	auto L = MakeUnique<S47CraftBodyLocal::FLineup>();
	L->Hold = MakeUnique<FTestHold>(1);
	L->M = M; L->Root = Dir; L->WallStart = L->StageAt = FPlatformTime::Seconds();
	FParse::Value(FCommandLine::Get(), TEXT("S47CraftLineupYaw="), L->YawDeg);
	for (int32 K = 0; K < 4; ++K) for (uint32 S = 0; S < 1000; ++S) if (int32(Pick(S)) == K) { L->Seeds[K] = S; break; }
	S47CraftBodyLocal::FLineup* Raw = L.Get();
	L->Handle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Raw](float Dt) { return Raw->Step(Dt); }));
	S47CraftBodyLocal::Lineup() = MoveTemp(L);
	UE_LOG(LogS47CraftBody, Display, TEXT("S47: craft lineup to %s"), *Dir);
}
