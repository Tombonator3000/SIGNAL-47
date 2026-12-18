#include "S47TownRoad.h"
#include "S47TownMap.h"
#include "S47GroundEdits.h"
#include "S47TownSites.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47Three.h"
#include "S47TownWalls.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "StaticMeshResources.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownRoad, Log, All);

namespace
{
	// T16-15: the Caliche town roads' second edge (asphalt edge darkened, low gravel kerb). On by default (Tom 26 Nov); 0 = as before.
	TAutoConsoleVariable<int32> CvTownRoadEdge(TEXT("s47.look.TownRoadEdge"), 1,
		TEXT("T16-15: 1 (default) the town roads' asphalt edge darkened by tyres and fading into a low gravel kerb (dirt roads without kerb); 0 as before. Read when the roads are built."),
		ECVF_Default);

	// The columns across the ribbon, from the left edge to the right: lateral offset in terms of (Half = Width/2, Shoulder, Curb) and the height over
	// the road's surface. Skirt is the outermost, run down under the ground.
	enum class ECol : uint8 { Skirt, ShoulderOut, CurbFoot, CurbTopOut, CurbTopIn, Edge, Middle };
	constexpr ECol LeftCols[] = { ECol::Skirt, ECol::ShoulderOut, ECol::CurbFoot, ECol::CurbTopOut, ECol::CurbTopIn, ECol::Edge };
	constexpr int32 NumLeft = UE_ARRAY_COUNT(LeftCols);
	constexpr int32 NumCols = NumLeft * 2 + 1;

	FVector2D Across(const FVector2D& Tangent) { return FVector2D(Tangent.Y, -Tangent.X); }   // N = (tz, -tx): up-facing triangles (see BuildRibbon)

	FVector2D TangentAt(const TArray<FVector2D>& L, int32 I)
	{
		const FVector2D D = L[FMath::Min(I + 1, L.Num() - 1)] - L[FMath::Max(I - 1, 0)];
		const FVector2D U = D.GetSafeNormal();
		return U.IsNearlyZero() ? FVector2D(0, 1) : U;
	}

	// ---- profile ----
	// The largest G-Lipschitz function under Y (Low = true: min passes) or over it (max passes), exact in one forward and one backward pass.
	void Envelope(const TArray<double>& S, TArray<double>& Y, double G, bool bLow)
	{
		const int32 N = Y.Num();
		for (int32 I = 1; I < N; ++I)
		{
			const double Reach = G * (S[I] - S[I - 1]);
			Y[I] = bLow ? FMath::Min(Y[I], Y[I - 1] + Reach) : FMath::Max(Y[I], Y[I - 1] - Reach);
		}
		for (int32 I = N - 2; I >= 0; --I)
		{
			const double Reach = G * (S[I + 1] - S[I]);
			Y[I] = bLow ? FMath::Min(Y[I], Y[I + 1] + Reach) : FMath::Max(Y[I], Y[I + 1] - Reach);
		}
	}

	// ---- strips: the part of a convex polygon inside a slab ----
	void ClipHalf(TArray<FVector2D>& Poly, int32 Axis, double Value, bool bKeepGreater)
	{
		TArray<FVector2D> Out;
		const int32 N = Poly.Num();
		for (int32 I = 0; I < N; ++I)
		{
			const FVector2D& A = Poly[I];
			const FVector2D& B = Poly[(I + 1) % N];
			const double Da = (Axis == 0 ? A.X : A.Y) - Value, Db = (Axis == 0 ? B.X : B.Y) - Value;
			const bool InA = bKeepGreater ? Da >= 0 : Da <= 0, InB = bKeepGreater ? Db >= 0 : Db <= 0;
			if (InA) Out.Add(A);
			if (InA != InB) Out.Add(A + (B - A) * (Da / (Da - Db)));
		}
		Poly = MoveTemp(Out);
	}

	// ---- runtime mesh (the method of S47RoadEdge's MakeEdgeMesh and EdgeAddRibbon, own copy: that one is private to its file) ----
	UStaticMesh* MakeMesh(AS47Web* W, const FName Name, const S47TownRoad::FRibbon& M, UMaterialInterface* Material)
	{
		const uint32 Count = M.V.Num();
		if (!Count || M.I.IsEmpty()) return nullptr;
		auto Data = MakeUnique<FStaticMeshRenderData>();
		Data->AllocateLODResources(1); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1;
		FStaticMeshLODResources& L = Data->LODResources[0];
		L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
		auto& T = L.VertexBuffers.StaticMeshVertexBuffer;
		T.SetUseFullPrecisionUVs(true);   // metres along a road
		T.Init(Count, 2, true);
		const FVector Up = S47Three::DirToUE(FVector(0, 1, 0)), Along = FVector::CrossProduct(FVector::RightVector, Up).GetSafeNormal(), Cross = FVector::CrossProduct(Up, Along);
		TArray<FColor> Colors;
		Colors.Reserve(Count);
		FBox Bounds(ForceInit);
		for (uint32 I = 0; I < Count; ++I)
		{
			const FVector At = S47Three::ToUE(M.V[I].Pos);
			Bounds += At;
			L.VertexBuffers.PositionVertexBuffer.VertexPosition(I) = FVector3f(At);
			T.SetVertexTangents(I, FVector3f(Along), FVector3f(Cross), FVector3f(Up));
			T.SetVertexUV(I, 0, M.V[I].UV);
			T.SetVertexUV(I, 1, FVector2f(0.f, 0.f));
			Colors.Add(M.V[I].Color.ToFColor(false));
		}
		L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);
		FStaticMeshSection S;
		S.MaterialIndex = 0; S.FirstIndex = 0; S.NumTriangles = M.I.Num() / 3; S.MinVertexIndex = 0; S.MaxVertexIndex = Count - 1; S.bEnableCollision = false; S.bCastShadow = false;
		L.Sections.Add(S);
		L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0; L.SourceMeshBounds = FBoxSphereBounds(Bounds);
		L.IndexBuffer.SetIndices(M.I, EIndexBufferStride::Force32Bit);
		auto* Mesh = NewObject<UStaticMesh>(W, Name, RF_Transient);
		Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
		FStaticMaterial Slot(Material);
		Slot.UVChannelData = FMeshUVChannelInfo(1.f);
		Mesh->GetStaticMaterials().Add(Slot);
		Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		Mesh->SetRenderData(MoveTemp(Data));
		Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));
		Mesh->InitResources();
		return Mesh;
	}
	int32 AddRibbonNode(AS47Web* W, int32 Parent, const FString& Name, const S47TownRoad::FRibbon& M, UMaterialInterface* Material)
	{
		const FS47WebNode* Group = W->Node(Parent);
		USceneComponent* Under = Group ? Group->Comp.Get() : nullptr;
		UStaticMesh* Mesh = Under && Material ? MakeMesh(W, FName(*Name), M, Material) : nullptr;
		if (!Mesh) return -1;
		auto* C = NewObject<UStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetMaterial(0, Material);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // the walk data and the pads carry the walker; the ribbon is only seen
		C->SetCastShadow(false);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->bUseAsOccluder = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false; C->bVisibleInRayTracing = false;
		C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false;
		C->SetupAttachment(Under);
		C->RegisterComponent();
		return W->AdoptNode(C, Parent, Name);
	}

	// ---- what stands between runs: the nodes of a place's roads (hidden when it is built again), and the edges ----
	// PCG-LOOK2-20261124: Lists keeps each pad id's pads, so LiftPads can take them off the land for a rebuild's loader and RestorePads put them back.
	struct FBuilt { TWeakObjectPtr<AS47Web> Web; TArray<int32> Nodes; TArray<FString> Pads; TArray<FString> Bare; TMap<FString, TArray<S47GroundEdits::FPad>> Lists; bool bLifted = false; };
	TMap<FString, FBuilt> BuiltByPlace;
	TMap<FString, S47TownRoad::FEdgeLines> EdgesByRoad;   // "<place>/<road>"

	FLinearColor TintFor(const FS47MapStyle* Style, const FString& Surface)
	{
		FLinearColor C = Surface == TEXT("asphalt") ? FLinearColor(0.42f, 0.42f, 0.44f, 1.f) : Surface == TEXT("dirt") ? FLinearColor(0.62f, 0.5f, 0.38f, 1.f) : FLinearColor(0.72f, 0.66f, 0.56f, 1.f);
		if (Style) { C.R = float(Style->N(TEXT("r"), C.R)); C.G = float(Style->N(TEXT("g"), C.G)); C.B = float(Style->N(TEXT("b"), C.B)); }
		return C;
	}
	// A material path from styles.json, "/Game/A/M_B" or "/Game/A/M_B.M_B": loaded only when this build has the package (a missing one is
	// no warning and no hitch; the next choice is taken).
	UMaterialInterface* LoadMaterial(const FString& In)
	{
		FString Path = In.TrimStartAndEnd(), Pkg, Obj;
		if (Path.IsEmpty() || !Path.StartsWith(TEXT("/"))) return nullptr;
		if (Path.Split(TEXT("."), &Pkg, &Obj)) { if (Obj.IsEmpty()) return nullptr; }
		else { Pkg = Path; Path += TEXT(".") + FPackageName::GetShortName(Pkg); }
		if (!FPackageName::IsValidLongPackageName(Pkg) || !FPackageName::DoesPackageExist(Pkg)) return nullptr;
		return LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");   // the web's own lit material: always in the build
	// The road's surface, the first of: the style's "material", its "fallback_material", the Fab scans (asphalt: S47Fab1116's lot
	// asphalt; else S47Fab1123's stock mud; both only where Content/Licensed has them), and last the web's lit material in the style's
	// "colour" (it is always there, so a map road is never without a surface). Used: which one, for the log.
	UMaterialInterface* MaterialFor(AS47Web* Web, const FS47MapStyle* Style, const FString& Surface, FString& Used)
	{
		for (const TCHAR* Key : { TEXT("material"), TEXT("fallback_material") })
		{
			const FString Path = Style ? Style->T(Key) : FString();
			if (UMaterialInterface* M = LoadMaterial(Path)) { Used = Path; return M; }
		}
		if (UMaterialInterface* M = Surface == TEXT("asphalt") ? S47Fab1116::LotAsphalt() : S47Fab1123::Material(S47Fab1123::EMat::StockMud)) { Used = M->GetPathName(); return M; }
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, LitPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Base) return nullptr;   // the road then has walk data and ground but no ribbon (logged)
		Used = FString(LitPath) + TEXT(" (colour)");
		UMaterialInstanceDynamic* D = Web ? UMaterialInstanceDynamic::Create(Base, Web) : nullptr;
		if (!D) return Base;
		const uint32 Def = Surface == TEXT("asphalt") ? 0x4a4744u : Surface == TEXT("dirt") ? 0x8a7458u : 0x9c8a70u;
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(S47TownKit::StyleColour(Style, TEXT("colour"), Def)));
		D->SetScalarParameterValue(TEXT("Roughness"), .95f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		return D;
	}
}

// ---------------------------------------------------------------- pure parts

void S47TownRoad::FitProfile(const TArray<double>& S, const TArray<double>& Ground, const FFitParams& P, TArray<double>& OutY)
{
	const int32 N = FMath::Min(S.Num(), Ground.Num());
	OutY.Reset();
	if (N <= 0) return;
	const double G = FMath::Max(P.MaxGrade, 1e-4);
	// 1. the ground averaged over +-Window metres (a window that stays inside the line)
	TArray<double> Smooth;
	Smooth.SetNumUninitialized(N);
	int32 Lo = 0, Hi = 0;
	for (int32 I = 0; I < N; ++I)
	{
		while (S[Lo] < S[I] - P.Window) ++Lo;
		while (Hi + 1 < N && S[Hi + 1] <= S[I] + P.Window) ++Hi;
		double Sum = 0;
		for (int32 K = Lo; K <= Hi; ++K) Sum += Ground[K];
		Smooth[I] = Sum / double(Hi - Lo + 1);
	}
	// 2. the middle of the lower and the upper grade envelopes: a profile of at most the grade that stays near the smoothed ground
	TArray<double> Low = Smooth, High = Smooth;
	Envelope(S, Low, G, true);
	Envelope(S, High, G, false);
	OutY.SetNumUninitialized(N);
	for (int32 I = 0; I < N; ++I) OutY[I] = FMath::Max(0.5 * (Low[I] + High[I]), Ground[I] - P.CutMax);   // fill only: not under the land
	// 3. lifting can steepen it; the upper envelope keeps both (it is never lower than what it was given, and it is G-Lipschitz)
	Envelope(S, OutY, G, false);
}

double S47TownRoad::MaxGradeOf(const TArray<double>& S, const TArray<double>& Y)
{
	double Worst = 0;
	for (int32 I = 1; I < FMath::Min(S.Num(), Y.Num()); ++I)
	{
		const double Ds = S[I] - S[I - 1];
		if (Ds > 1e-9) Worst = FMath::Max(Worst, FMath::Abs(Y[I] - Y[I - 1]) / Ds);
	}
	return Worst;
}

int32 S47TownRoad::ColumnCount() { return NumCols; }

void S47TownRoad::BuildRibbon(const TArray<FVector2D>& Line, const TArray<double>& Y, const FRibbonParams& P, TFunctionRef<double(double, double)> Ground, FRibbon& Out)
{
	Out.V.Reset(); Out.I.Reset(); Out.Cols = NumCols; Out.Rows = 0;
	const int32 N = FMath::Min(Line.Num(), Y.Num());
	if (N < 2) return;
	// T16-15 (s47.look.TownRoadEdge): the asphalt's kerb is a low gravel bank (half the height, a long foot) that fades from tyre-dark edge to
	// warm gravel; a dirt road gets no kerb at all. bEdge2 false: the hard kerb as before.
	const bool bE2 = P.bEdge2;
	const double Half = P.Width * 0.5, Curb = FMath::Max(P.Curb, 0.0) * (bE2 ? (P.bAsphalt ? 0.5 : 0.0) : 1.0);
	const double TopOutLat = bE2 ? 0.3 : 0.2, FootLat = bE2 ? FMath::Max(TopOutLat + 0.05, FMath::Min(P.Shoulder, 0.9)) : 0.25;
	const double ShoulderLat = bE2 ? FMath::Max(P.Shoulder, FootLat + 0.02) : P.Shoulder;   // (a shoulder under 0.37 m kept the columns in order)
	const FLinearColor Gravel(0.58f, 0.52f, 0.42f, 1.f);
	Out.V.Reserve(N * NumCols);
	double Run = 0;
	for (int32 R = 0; R < N; ++R)
	{
		if (R > 0) Run += FVector2D::Distance(Line[R], Line[R - 1]);
		const FVector2D Tangent = TangentAt(Line, R), Nrm = Across(Tangent);
		const double Shade = 0.94 + 0.06 * FMath::Sin(Run * 0.31);
		const FLinearColor Color(float(P.Tint.R * Shade), float(P.Tint.G * Shade), float(P.Tint.B * Shade), 1.f);
		for (int32 C = 0; C < NumCols; ++C)
		{
			// column C: left half mirrored, then the middle, then the right half
			const bool bMid = C == NumLeft;
			const int32 K = C < NumLeft ? C : (C > NumLeft ? NumCols - 1 - C : NumLeft - 1);
			const double Side = C < NumLeft ? -1. : 1.;
			const ECol Col = bMid ? ECol::Middle : LeftCols[K];
			double Lat = 0, Dy = 0;
			switch (Col)
			{
			case ECol::Skirt:       Lat = Half + ShoulderLat + P.Skirt; Dy = -0.05; break;
			case ECol::ShoulderOut: Lat = Half + ShoulderLat;          Dy = -0.03; break;
			case ECol::CurbFoot:    Lat = Half + FootLat;              Dy = -0.01; break;
			case ECol::CurbTopOut:  Lat = Half + TopOutLat;            Dy = Curb; break;
			case ECol::CurbTopIn:   Lat = Half;                        Dy = Curb; break;
			case ECol::Edge:        Lat = Half - 0.02;                 Dy = 0; break;
			case ECol::Middle:      Lat = 0;                           Dy = P.Crown; break;
			}
			const double Off = bMid ? 0 : Side * Lat;
			const FVector2D At = Line[R] + Nrm * Off;
			double Yv = Y[R] + Dy;
			if (Col == ECol::Skirt) Yv = FMath::Min(Yv, Ground(At.X, At.Y) - 0.15);   // down under the land it stands on
			FLinearColor Vc = Color;
			if (bE2 && P.bAsphalt && Col != ECol::Middle)
			{
				// edge darkening (tyres, oil, wet) on the driven edge, then fade out over the kerb into gravel colour
				float Dark = 1.f, ToGravel = 0.f;
				switch (Col) { case ECol::Edge: Dark = 0.8f; break; case ECol::CurbTopIn: Dark = 0.86f; ToGravel = 0.25f; break; case ECol::CurbTopOut: ToGravel = 0.6f; break;
					case ECol::CurbFoot: ToGravel = 0.85f; break; default: ToGravel = 1.f; break; }
				Vc = FLinearColor(Color.R * Dark, Color.G * Dark, Color.B * Dark, 1.f);
				Vc = FMath::Lerp(Vc, Gravel * FLinearColor(Shade, Shade, Shade, 1.f), ToGravel);
				Vc.A = 1.f;
			}
			Out.V.Add({ FVector(At.X, Yv, At.Y), FVector2f(float(Off), float(Run)), Vc });
		}
	}
	Out.Rows = N;
	// Rows along the road, columns across along N = (tz, -tx): (Over - A) x (Next - A) points up (three's +Y), as S47RoadEdge's grids do.
	for (int32 R = 0; R + 1 < N; ++R) for (int32 C = 0; C + 1 < NumCols; ++C)
	{
		const uint32 A = R * NumCols + C, Next = A + 1, Over = A + NumCols, Far = Over + 1;
		Out.I.Append({ A, Over, Next, Next, Over, Far });
	}
}

void S47TownRoad::EdgeLines(const TArray<FVector2D>& Line, double Width, double Shoulder, double Curb, FEdgeLines& Out)
{
	Out.Left.Reset(); Out.Right.Reset(); Out.OuterLeft.Reset(); Out.OuterRight.Reset();
	const double Half = Width * 0.5, Outer = Half + FMath::Max(Shoulder, 0.25) + FMath::Max(Curb, 0.0) * 0.0;
	for (int32 I = 0; I < Line.Num(); ++I)
	{
		const FVector2D N = Across(TangentAt(Line, I));
		Out.Left.Add(Line[I] - N * Half); Out.Right.Add(Line[I] + N * Half);
		Out.OuterLeft.Add(Line[I] - N * Outer); Out.OuterRight.Add(Line[I] + N * Outer);
	}
}

void S47TownRoad::StripBoxes(const TArray<FVector2D>& Line, double Half, double Strip, TArray<FBox2D>& Out)
{
	if (Line.Num() < 2 || Strip <= 0) return;
	// Segments of about 3 m; each a quad between mitred offsets (shared corners: no gaps at a bend), cut into slabs across its main direction.
	const int32 Stride = 3;
	TArray<int32> Idx;
	for (int32 I = 0; I < Line.Num(); I += Stride) Idx.Add(I);
	if (Idx.Last() != Line.Num() - 1) Idx.Add(Line.Num() - 1);
	for (int32 K = 0; K + 1 < Idx.Num(); ++K)
	{
		const FVector2D A = Line[Idx[K]], B = Line[Idx[K + 1]];
		const FVector2D Na = Across(TangentAt(Line, Idx[K])), Nb = Across(TangentAt(Line, Idx[K + 1]));
		TArray<FVector2D> Quad = { A - Na * Half, B - Nb * Half, B + Nb * Half, A + Na * Half };
		// a quad may come out wound either way; the clip does not care
		const int32 Axis = FMath::Abs(B.X - A.X) >= FMath::Abs(B.Y - A.Y) ? 0 : 1;   // slabs across x when the road runs mostly along x
		double Lo = TNumericLimits<double>::Max(), Hi = TNumericLimits<double>::Lowest();
		for (const FVector2D& Q : Quad) { const double V = Axis == 0 ? Q.X : Q.Y; Lo = FMath::Min(Lo, V); Hi = FMath::Max(Hi, V); }
		for (double S0 = FMath::FloorToDouble(Lo / Strip) * Strip; S0 < Hi; S0 += Strip)   // slabs on a fixed grid, so neighbouring segments meet cleanly
		{
			TArray<FVector2D> Piece = Quad;
			ClipHalf(Piece, Axis, S0, true);
			if (Piece.Num() >= 3) ClipHalf(Piece, Axis, S0 + Strip, false);
			if (Piece.Num() < 3) continue;
			FBox2D Box(ForceInit);
			for (const FVector2D& Q : Piece) Box += Q;
			if (Box.GetSize().X < 1e-6 && Box.GetSize().Y < 1e-6) continue;
			Out.Add(Box);
		}
	}
}

void S47TownRoad::MakePads(const TArray<FVector2D>& Line, const TArray<double>& Y, double Half, double Step, double Bank, double MinFill,
	TFunctionRef<double(double, double)> Ground, TArray<S47GroundEdits::FPad>& Out)
{
	const int32 N = FMath::Min(Line.Num(), Y.Num());
	if (N < 2 || Step <= 0) return;
	// The span of a pad is by arc length along the line (not by point count): the first point at least Step metres on from the pad's start.
	for (int32 I = 0; I + 1 < N;)
	{
		int32 J = I + 1;
		double Arc = (Line[J] - Line[I]).Size();
		while (J + 1 < N && Arc < Step) { Arc += (Line[J + 1] - Line[J]).Size(); ++J; }
		const int32 Next = J;
		const FVector2D A = Line[I], B = Line[J], Mid = (A + B) * 0.5, D = B - A;
		const double Len = D.Size();
		if (Len < 1e-6) { I = Next; continue; }
		const FVector2D T = D / Len, Nrm = Across(T);
		const double Ym = 0.5 * (Y[I] + Y[J]);
		double Fill = Ym - Ground(Mid.X, Mid.Y);
		for (const double Side : { -Half, Half }) { const FVector2D E = Mid + Nrm * Side; Fill = FMath::Max(Fill, Ym - Ground(E.X, E.Y)); }
		if (Fill <= MinFill) { I = Next; continue; }   // the land already carries it
		S47GroundEdits::FPad Pad;
		Pad.R.X = Mid.X; Pad.R.Z = Mid.Y; Pad.R.HalfX = Len * 0.5 + 0.1; Pad.R.HalfZ = Half;
		Pad.R.Yaw = FMath::RadiansToDegrees(FMath::Atan2(T.Y, T.X));   // GroundEdits' U axis is (cos, sin) of Yaw in (x, z)
		Pad.Y = Ym; Pad.Bank = Bank;
		Out.Add(Pad);
		I = Next;
	}
}

void S47TownRoad::BareRects(const TArray<FVector2D>& Line, double Half, double Step, TArray<S47GroundEdits::FRect>& Out)
{
	const int32 N = Line.Num();
	if (N < 2 || Step <= 0) return;
	for (int32 I = 0; I + 1 < N;)
	{
		int32 J = I + 1;
		double Arc = (Line[J] - Line[I]).Size();
		while (J + 1 < N && Arc < Step) { Arc += (Line[J + 1] - Line[J]).Size(); ++J; }
		const FVector2D A = Line[I], B = Line[J], D = B - A;
		const double Len = D.Size();
		if (Len > 1e-6)
		{
			// the chord of a bend leaves the line by at most the sagitta: the rectangle takes it on its half width
			double Sag = 0;
			for (int32 K = I + 1; K < J; ++K) Sag = FMath::Max(Sag, FMath::Abs((Line[K].X - A.X) * D.Y - (Line[K].Y - A.Y) * D.X) / Len);
			S47GroundEdits::FRect R;
			R.X = (A.X + B.X) * 0.5; R.Z = (A.Y + B.Y) * 0.5; R.HalfX = Len * 0.5 + 0.5; R.HalfZ = Half + Sag;
			R.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));   // as MakePads
			Out.Add(R);
		}
		I = J;
	}
}

// ---------------------------------------------------------------- the tool

namespace
{
	bool RunRoad(FS47TownPlan& Plan, AS47Web* Web, bool bMesh, bool bGround)
	{
		using namespace S47TownRoad;
		const FString Place = Plan.Map.Place;
		bool bOk = true;
		// A place built again: the old ribbons go out of sight, the old pads go, the old edges are forgotten.
		if (FBuilt* Old = BuiltByPlace.Find(Place))
		{
			if (AS47Web* W = Old->Web.Get()) for (const int32 Node : Old->Nodes) W->SetVisible(Node, false);
			if (bGround) for (const FString& Id : Old->Pads) S47GroundEdits::Set(Id, {}, {});
			if (bGround) for (const FString& Id : Old->Bare) S47GroundEdits::SetBare(Id, {});
			BuiltByPlace.Remove(Place);
		}
		FBuilt Built; Built.Web = Web;
		const int32 Parent = Web ? Web->Handle(FString::Printf(TEXT("world.legs.%s.area.group"), *Plan.Map.Area)) : -1;
		int32 Ribbons = 0, Pads = 0, Strips = 0;
		for (const FS47MapRoad& Road : Plan.Map.Roads)
		{
			if (Road.Line.Num() < 2 || Road.S.Num() != Road.Line.Num() || Road.GroundY.Num() != Road.Line.Num() || Road.Length < 1.0)
			{
				Plan.Fail(Road.Id, TEXT("road tool: the road has no centreline (fewer than two points or no length)"));
				bOk = false;
				continue;
			}
			const FS47MapStyle* Style = Plan.Style(TEXT("roads"), Road.Kind);
			const FString Surface = Style ? Style->T(TEXT("surface"), Road.Kind) : Road.Kind;
			// ---- the profile ----
			FFitParams Fit; Fit.MaxGrade = Road.MaxGrade;
			TArray<double> Y;
			FitProfile(Road.S, Road.GroundY, Fit, Y);
			Plan.SetRoadProfile(Road.Id, Road.S, Y);
			const double Worst = MaxGradeOf(Road.S, Y);
			if (Worst > Road.MaxGrade + 1e-6) { Plan.Fail(Road.Id, FString::Printf(TEXT("road tool: the profile climbs %.3f, over the grade %.3f"), Worst, Road.MaxGrade)); bOk = false; }
			// ---- edges ----
			FEdgeLines Edge;
			EdgeLines(Road.Line, Road.Width, Road.Shoulder, Road.Curb, Edge);
			EdgesByRoad.Add(Place + TEXT("/") + Road.Id, MoveTemp(Edge));
			const double Half = Road.Width * 0.5 + Road.Shoulder + Road.Curb;
			const auto GroundFn = [&Plan](double X, double Z) { return Plan.GroundY(X, Z); };
			// ---- the ribbon (the land under it read before this road's own pads are put on it: the baked ground is what shows) ----
			if (bMesh && Web && Parent >= 0)
			{
				FString Used;
				UMaterialInterface* Material = MaterialFor(Web, Style, Surface, Used);
				UE_LOG(LogS47TownRoad, Display, TEXT("S47 TOWNROAD: %s road %s (%s): material %s"), *Place, *Road.Id, *Surface, Material ? *Used : TEXT("none (no ribbon)"));
				if (!Material) Plan.Note(FString::Printf(TEXT("road %s: no material for %s (road is without a ribbon)"), *Road.Id, *Surface));
				else
				{
					FRibbonParams Rp; Rp.Width = Road.Width; Rp.Shoulder = Road.Shoulder; Rp.Curb = Road.Curb; Rp.Tint = TintFor(Style, Surface);
					{ Rp.bEdge2 = CvTownRoadEdge.GetValueOnGameThread() != 0; Rp.bAsphalt = Surface == TEXT("asphalt"); }
					if (Style) Rp.Crown = Style->N(TEXT("crown"), Rp.Crown);
					FRibbon Ribbon;
					BuildRibbon(Road.Line, Y, Rp, GroundFn, Ribbon);
					const int32 Node = AddRibbonNode(Web, Parent, FString::Printf(TEXT("townroad:%s:%s"), *Place, *Road.Id), Ribbon, Material);
					if (Node >= 0) { Built.Nodes.Add(Node); ++Ribbons; }
					else Plan.Note(FString::Printf(TEXT("road %s: ribbon not built (no node or mesh)"), *Road.Id));
				}
			}
			// ---- ground pads: a level bed per metre; fill where the land is low, levelled across the road on a cross slope ----
			if (bGround)
			{
				const FString PadId = FString::Printf(TEXT("tm:%s:%s:pads"), *Place, *Road.Id);
				S47GroundEdits::Set(PadId, {}, {});   // ... so the pads read below are the land without this road's own
				TArray<S47GroundEdits::FPad> List;
				// Short pads (1 m of arc) and a small bank (at most 0.5 m): each pad is level, the road a slope, so a wide bank would let every pad
				// pull the land inside its neighbours toward its own height. The pad is also level across the road, so on a cross slope it levels
				// both ways (the high side is cut too): that is the road's bed, not fill only.
				MakePads(Road.Line, Y, Half, 1.0, FMath::Min(0.5, Style ? Style->N(TEXT("bank"), 0.5) : 0.5), 0.03, GroundFn, List);
				if (!List.IsEmpty()) { S47GroundEdits::Set(PadId, List, {}); Built.Pads.Add(PadId); Pads += List.Num(); Built.Lists.Add(PadId, List); }
			}
			// ---- bare ground: no desert plant on the road's footprint (a pad exists only where the road is above the land, so most of it has none) ----
			if (bGround)
			{
				const FString BareId = FString::Printf(TEXT("tm:%s:%s:bare"), *Place, *Road.Id);
				TArray<S47GroundEdits::FRect> Bare;
				BareRects(Road.Line, Half + 1.0, 8.0, Bare);
				S47GroundEdits::SetBare(BareId, Bare);
				if (!Bare.IsEmpty()) { Built.Bare.Add(BareId); }
			}
			// ---- walk zones: strips of 1.5 m ----
			TArray<FBox2D> Boxes;
			StripBoxes(Road.Line, Half, S47TownMap::STRIP, Boxes);
			for (const FBox2D& B : Boxes)
			{
				FS47PlanBox Zone;
				Zone.Id = Plan.WalkId(Road.Id); Zone.Owner = Road.Id;
				Zone.MinX = B.Min.X; Zone.MaxX = B.Max.X; Zone.MinZ = B.Min.Y; Zone.MaxZ = B.Max.Y;
				Plan.AddZone(Zone);
			}
			Strips += Boxes.Num();
		}
		BuiltByPlace.Add(Place, MoveTemp(Built));
		if (bGround) S47TownSites::PlantsStale();   // (also after a rebuild: plants hidden under the old footprint come back, the new one's go)
		Plan.Note(FString::Printf(TEXT("road tool: %d roads, %d ribbons, %d pads, %d strips"), Plan.Map.Roads.Num(), Ribbons, Pads, Strips));
		UE_LOG(LogS47TownRoad, Display, TEXT("S47 TOWNROAD: %s %d roads, %d ribbons, %d pads, %d strips"), *Place, Plan.Map.Roads.Num(), Ribbons, Pads, Strips);
		return bOk;
	}

	const S47TownMap::FRegistrar RoadToolRegistrar(S47TownMap::Road, TEXT("road"), [](FS47TownPlan& Plan, AS47Web* Web) { return RunRoad(Plan, Web, true, true); });
}

bool S47TownRoad::Run(FS47TownPlan& Plan, AS47Web* Web) { return RunRoad(Plan, Web, Web != nullptr, Web != nullptr); }

int32 S47TownRoad::LiftPads(const FString& Place)
{
	FBuilt* B = BuiltByPlace.Find(Place);
	if (!B || B->bLifted) return 0;
	int32 N = 0;
	for (const TPair<FString, TArray<S47GroundEdits::FPad>>& L : B->Lists) { S47GroundEdits::Set(L.Key, {}, {}); N += L.Value.Num(); }
	B->bLifted = N > 0;
	return N;
}

void S47TownRoad::RestorePads(const FString& Place)
{
	FBuilt* B = BuiltByPlace.Find(Place);
	if (!B || !B->bLifted) return;
	for (const TPair<FString, TArray<S47GroundEdits::FPad>>& L : B->Lists) S47GroundEdits::Set(L.Key, L.Value, {});
	B->bLifted = false;
}

const S47TownRoad::FEdgeLines* S47TownRoad::Edges(const FString& Place, const FString& RoadId)
{
	return EdgesByRoad.Find(Place + TEXT("/") + RoadId);
}

// ---------------------------------------------------------------- self-tests (pure: no feature switch, no meshes, no world)

bool S47TownRoad::SelfTest(TArray<FString>& Errs)
{
	const int32 Before = Errs.Num();
	const auto Check = [&Errs](bool bOk, const FString& What) { if (!bOk) Errs.Add(What); };
	const auto Straight = [](double X0, double Z0, double X1, double Z1, double Step)
	{
		TArray<FVector2D> L;
		const double Len = FVector2D::Distance(FVector2D(X0, Z0), FVector2D(X1, Z1));
		const int32 N = FMath::Max(2, FMath::CeilToInt32(Len / Step) + 1);
		for (int32 I = 0; I < N; ++I) L.Add(FMath::Lerp(FVector2D(X0, Z0), FVector2D(X1, Z1), double(I) / double(N - 1)));
		return L;
	};
	const auto Arc = [](const TArray<FVector2D>& L)
	{
		TArray<double> S; S.Add(0);
		for (int32 I = 1; I < L.Num(); ++I) S.Add(S.Last() + FVector2D::Distance(L[I], L[I - 1]));
		return S;
	};

	// ---- 1. the profile fit ----
	{
		const TArray<FVector2D> L = Straight(0, 0, 0, 200, 1.0);
		const TArray<double> S = Arc(L);
		FFitParams P; P.MaxGrade = 0.10;
		TArray<double> Ground, Y;
		// flat ground stays flat
		Ground.Init(5.0, S.Num());
		FitProfile(S, Ground, P, Y);
		Check(Y.Num() == S.Num(), TEXT("profile: one height per point"));
		double Dev = 0; for (int32 I = 0; I < Y.Num(); ++I) Dev = FMath::Max(Dev, FMath::Abs(Y[I] - 5.0));
		Check(Dev < 1e-9, TEXT("profile: flat ground gives a flat road"));
		// a 30 % wall and a bump: the grade holds, the road is not under the land by more than CutMax
		Ground.Reset();
		for (int32 I = 0; I < S.Num(); ++I) Ground.Add(S[I] < 80 ? 0.0 : (S[I] < 110 ? (S[I] - 80) * 0.3 : 9.0) + (FMath::Abs(S[I] - 150) < 3 ? 1.5 : 0.0));
		FitProfile(S, Ground, P, Y);
		Check(MaxGradeOf(S, Y) <= P.MaxGrade + 1e-6, FString::Printf(TEXT("profile: grade %.4f over the maximum %.2f"), MaxGradeOf(S, Y), P.MaxGrade));
		double Under = 0; for (int32 I = 0; I < Y.Num(); ++I) Under = FMath::Max(Under, Ground[I] - Y[I]);
		Check(Under <= P.CutMax + 1e-9, FString::Printf(TEXT("profile: road %.3f m under the land (a cut), most %.2f"), Under, P.CutMax));
		// a gentle slope under the maximum is followed (within the smoothing)
		Ground.Reset();
		for (int32 I = 0; I < S.Num(); ++I) Ground.Add(S[I] * 0.05);
		FitProfile(S, Ground, P, Y);
		double Off = 0; for (int32 I = 0; I < Y.Num(); ++I) Off = FMath::Max(Off, FMath::Abs(Y[I] - Ground[I]));
		Check(Off <= P.CutMax + 0.5 * P.Window * 0.05 + 1e-6 || Off < 0.6, FString::Printf(TEXT("profile: a gentle slope drifts %.3f m from the land"), Off));
		// degenerate input
		FitProfile({}, {}, P, Y);
		Check(Y.IsEmpty(), TEXT("profile: no points, no heights"));
		TArray<double> One = { 3.0 }, OneY;
		FitProfile({ 0.0 }, One, P, OneY);
		Check(OneY.Num() == 1, TEXT("profile: one point stays one"));
	}
	// ---- 2. the ribbon: up-facing, one vertex per column and row, the skirt under the land ----
	{
		TArray<FVector2D> L;
		for (int32 I = 0; I < 60; ++I) { const double A = I * 0.05; L.Add(FVector2D(30 * FMath::Sin(A), 30 * (1 - FMath::Cos(A)) - 10 * A)); }
		TArray<double> Y; for (int32 I = 0; I < L.Num(); ++I) Y.Add(2.0 + 0.01 * I);
		FRibbonParams P; P.Width = 6; P.Shoulder = 1.5; P.Curb = 0.15;
		FRibbon R;
		const auto Land = [](double, double) { return 1.0; };
		BuildRibbon(L, Y, P, Land, R);
		Check(R.V.Num() == L.Num() * ColumnCount() && R.Rows == L.Num(), TEXT("ribbon: a vertex for each row and column"));
		Check(R.I.Num() == (L.Num() - 1) * (ColumnCount() - 1) * 6, TEXT("ribbon: two triangles for each cell"));
		int32 Down = 0, Bad = 0;
		for (int32 T = 0; T + 2 < R.I.Num(); T += 3)
		{
			const FVector A = R.V[R.I[T]].Pos, B = R.V[R.I[T + 1]].Pos, C = R.V[R.I[T + 2]].Pos;
			const FVector Nrm = FVector::CrossProduct(B - A, C - A);
			if (Nrm.SizeSquared() < 1e-12) continue;   // a vertical step (the curb's face) may be thin
			if (Nrm.Y <= 0) ++Down;
		}
		for (const FRibbonVertex& V : R.V) if (!FMath::IsFinite(V.Pos.X) || !FMath::IsFinite(V.Pos.Y) || !FMath::IsFinite(V.Pos.Z)) ++Bad;
		Check(Down == 0, FString::Printf(TEXT("ribbon: %d triangles face down"), Down));
		Check(Bad == 0, TEXT("ribbon: a vertex is not a number"));
		// row 0: the middle is crowned, the curb stands Curb over the surface, the skirt is under the land
		const int32 Mid = ColumnCount() / 2;
		Check(FMath::IsNearlyEqual(R.V[Mid].Pos.Y, Y[0] + P.Crown, 1e-9), TEXT("ribbon: the middle has the crown"));
		double Top = -1e9, Skirt = 1e9;
		for (int32 C = 0; C < ColumnCount(); ++C) { Top = FMath::Max(Top, R.V[C].Pos.Y); Skirt = FMath::Min(Skirt, R.V[C].Pos.Y); }
		Check(FMath::IsNearlyEqual(Top, Y[0] + P.Curb, 1e-9), TEXT("ribbon: the curb's top is Curb over the road"));
		Check(Skirt <= 1.0 - 0.15 + 1e-9, TEXT("ribbon: the skirt goes under the land"));
		// the ribbon is as wide as asked (row 0, curb top inner columns): half width from the line
		const FVector2D Here = L[0];
		double Reach = 0; for (int32 C = 0; C < ColumnCount(); ++C) Reach = FMath::Max(Reach, FVector2D::Distance(Here, FVector2D(R.V[C].Pos.X, R.V[C].Pos.Z)));
		Check(FMath::IsNearlyEqual(Reach, P.Width * 0.5 + P.Shoulder + P.Skirt, 1e-6), TEXT("ribbon: reaches half width plus shoulder plus skirt"));
		BuildRibbon({ FVector2D(0, 0) }, { 0.0 }, P, Land, R);
		Check(R.V.IsEmpty() && R.I.IsEmpty(), TEXT("ribbon: one point makes none"));
	}
	// ---- 3. edges ----
	{
		const TArray<FVector2D> L = Straight(10, 10, 10, 50, 1.0);
		FEdgeLines E;
		EdgeLines(L, 6, 1.5, 0.15, E);
		Check(E.Left.Num() == L.Num() && E.Right.Num() == L.Num() && E.OuterLeft.Num() == L.Num() && E.OuterRight.Num() == L.Num(), TEXT("edges: a point per centreline point"));
		Check(FMath::IsNearlyEqual(FVector2D::Distance(E.Left[5], E.Right[5]), 6.0, 1e-9), TEXT("edges: the driven edges are Width apart"));
		Check(FVector2D::Distance(E.OuterLeft[5], E.OuterRight[5]) > 6.0 + 2.0, TEXT("edges: the outer edges stand outside the shoulders"));
		Check(E.Left[5].X * E.Right[5].X <= 0 || FMath::Sign(E.Left[5].X - 10) != FMath::Sign(E.Right[5].X - 10), TEXT("edges: left and right on different sides"));
	}
	// ---- 4. strips: slanted road in 1.5 m strips that cover it ----
	for (int32 Case = 0; Case < 3; ++Case)
	{
		const TArray<FVector2D> L = Case == 0 ? Straight(0, 0, 80, 80, 1.0) : Case == 1 ? Straight(5, 0, 5, 60, 1.0) : Straight(-30, 12, 30, 7, 1.0);
		const double Half = 4.65;
		TArray<FBox2D> Boxes;
		StripBoxes(L, Half, S47TownMap::STRIP, Boxes);
		Check(Boxes.Num() > 10, FString::Printf(TEXT("strips: case %d made only %d"), Case, Boxes.Num()));
		int32 Missed = 0, Wide = 0;
		for (const FBox2D& B : Boxes) if (FMath::Min(B.GetSize().X, B.GetSize().Y) > S47TownMap::STRIP + 1e-6 && FMath::Max(B.GetSize().X, B.GetSize().Y) > S47TownMap::STRIP + 1e-6) ++Wide;
		for (int32 I = 1; I + 1 < L.Num(); ++I)
		{
			const FVector2D N = Across(TangentAt(L, I));
			for (const double Off : { -0.95, -0.5, 0.0, 0.5, 0.95 })
			{
				const FVector2D P = L[I] + N * (Half * Off);
				bool bIn = false;
				for (const FBox2D& B : Boxes) if (B.ExpandBy(1e-6).IsInside(P)) { bIn = true; break; }
				if (!bIn) ++Missed;
			}
		}
		Check(Missed == 0, FString::Printf(TEXT("strips: case %d leaves %d road points uncovered"), Case, Missed));
		Check(Wide == 0, FString::Printf(TEXT("strips: case %d has %d boxes wider than a strip both ways"), Case, Wide));
		// a box does not stand much outside the road (a strip, plus what the slant adds across 1.5 m)
		int32 Stray = 0;
		for (const FBox2D& B : Boxes)
		{
			const FVector2D C = (B.Min + B.Max) * 0.5;
			double Best = 1e9;
			for (const FVector2D& P : L) Best = FMath::Min(Best, FVector2D::Distance(P, C));
			if (Best > Half + 3.0) ++Stray;
		}
		Check(Stray == 0, FString::Printf(TEXT("strips: case %d has %d boxes away from the road"), Case, Stray));
	}
	{
		TArray<FBox2D> None;
		StripBoxes({ FVector2D(0, 0) }, 4, S47TownMap::STRIP, None);
		Check(None.IsEmpty(), TEXT("strips: one point makes none"));
	}
	// ---- 5. pads ----
	{
		const TArray<FVector2D> L = Straight(0, 0, 60, 0, 1.0);
		TArray<double> Y; Y.Init(10.0, L.Num());
		TArray<S47GroundEdits::FPad> Pads;
		MakePads(L, Y, 4.65, 1.0, 0.5, 0.03, [](double, double) { return 10.0; }, Pads);
		Check(Pads.IsEmpty(), TEXT("pads: none where the land carries the road"));
		MakePads(L, Y, 4.65, 1.0, 0.5, 0.03, [](double X, double) { return X < 30 ? 9.0 : 10.0; }, Pads);
		Check(Pads.Num() > 25 && Pads.Num() < 40, FString::Printf(TEXT("pads: %d pads on 30 m of fill"), Pads.Num()));
		bool bAllLevel = true, bAllOnFill = true;
		for (const S47GroundEdits::FPad& P : Pads) { bAllLevel &= FMath::IsNearlyEqual(P.Y, 10.0, 1e-9); bAllOnFill &= P.R.X < 31.5; }
		Check(bAllLevel && bAllOnFill, TEXT("pads: at the road's height and only over the fill"));
		// by arc length: about 1 m long on a 1 m line, and on a 10 % grade neighbours differ by about 0.1 m, not more
		TArray<FVector2D> L2 = Straight(0, 0, 40, 0, 0.5);   // points every 0.5 m: a count-based span would give 0.5 or 1 m
		TArray<double> Y2; for (int32 K = 0; K < L2.Num(); ++K) Y2.Add(0.1 * L2[K].X);
		TArray<S47GroundEdits::FPad> P2;
		MakePads(L2, Y2, 4.65, 1.0, 0.5, 0.03, [](double, double) { return -5.0; }, P2);
		bool bLen = P2.Num() > 30, bStep = true;
		for (int32 K = 0; K < P2.Num(); ++K)
		{
			bLen &= FMath::IsNearlyEqual(2.0 * (P2[K].R.HalfX - 0.1), 1.0, 0.01);
			if (K > 0) bStep &= FMath::Abs(P2[K].Y - P2[K - 1].Y) < 0.1 * 1.0 + 1e-6 && P2[K].Bank <= 0.5;
		}
		Check(bLen && bStep, FString::Printf(TEXT("pads: %d pads of 1 m on a 10 %% grade, steps within 0.1 m"), P2.Num()));
	}
	// ---- 6. the plan: ids, profile, zones (no world, no pads, no mesh) ----
	{
		FS47TownPlan Plan;
		Plan.Map.Place = TEXT("selftest");
		Plan.TestGround = [](double X, double) { return 0.02 * X; };
		FS47MapRoad R;
		R.Id = TEXT("r1"); R.Width = 6; R.Shoulder = 1.5; R.Curb = 0.15; R.MaxGrade = 0.12;
		R.Line = Straight(0, 0, 100, 40, 1.0);
		R.S = Arc(R.Line);
		for (const FVector2D& P : R.Line) R.GroundY.Add(Plan.GroundY(P.X, P.Y));
		R.Length = R.S.Last();
		Plan.Map.Roads.Add(R);
		const bool bOk = Run(Plan, nullptr);
		Check(bOk && Plan.Fails.IsEmpty(), TEXT("plan: a plain road runs without a fail"));
		const double Y0 = Plan.RoadY(TEXT("r1"), 0), Y1 = Plan.RoadY(TEXT("r1"), R.Length * 0.5);
		Check(FMath::IsFinite(Y0) && FMath::IsFinite(Y1) && Y1 > Y0, TEXT("plan: RoadY follows the climb"));
		Check(Plan.Zones.Num() > 20, FString::Printf(TEXT("plan: %d zones for a 108 m road"), Plan.Zones.Num()));
		bool bIds = !Plan.Zones.IsEmpty();
		for (const FS47PlanBox& Z : Plan.Zones) bIds &= Z.Id.StartsWith(TEXT("tm:selftest:r1:")) && Z.Owner == TEXT("r1");
		Check(bIds, TEXT("plan: zone ids are tm:<place>:<road>:<n>"));
		Check(Plan.Colliders.IsEmpty(), TEXT("plan: a road gives no colliders"));
		const FEdgeLines* E = Edges(TEXT("selftest"), TEXT("r1"));
		Check(E && E->Left.Num() == R.Line.Num(), TEXT("plan: the edges are kept"));
		BuiltByPlace.Remove(TEXT("selftest"));
		EdgesByRoad.Remove(TEXT("selftest/r1"));
	}
	const bool bPass = Errs.Num() == Before;
	if (bPass) { UE_LOG(LogS47TownRoad, Display, TEXT("S47 TOWNROAD SELFTEST PASS")); }
	else { for (int32 I = Before; I < Errs.Num(); ++I) { UE_LOG(LogS47TownRoad, Error, TEXT("S47 TOWNROAD SELFTEST FAIL: %s"), *Errs[I]); } }
	return bPass;
}

static FAutoConsoleCommand S47TownRoadSelfTestCmd(TEXT("s47.townroad.SelfTest"), TEXT("PCG-CALICHE-20261123: the road tool's pure self-tests (profile fit, ribbon, edges, strips, pads, plan)."),
	FConsoleCommandDelegate::CreateLambda([]() { TArray<FString> Errs; S47TownRoad::SelfTest(Errs); }));

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47TownRoadTest, "S47.TownMap.Road", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FS47TownRoadTest::RunTest(const FString&)
{
	TArray<FString> Errs;
	const bool bOk = S47TownRoad::SelfTest(Errs);
	for (const FString& E : Errs) AddError(E);
	return bOk;
}
#endif
