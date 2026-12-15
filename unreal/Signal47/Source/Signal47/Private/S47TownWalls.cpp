#include "S47TownWalls.h"
#include "S47Legs.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "StaticMeshResources.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Containers/Ticker.h"
#include "S47Freeform.h"
#include "S47Main.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownWalls, Log, All);

// PCG-CALICHE-20261123: see S47TownWalls.h. Build time only: nothing here ticks, nothing is saved.

// ================================================================ the kit
namespace S47TownKitLocal
{
	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");   // as S47TownSites' boxes

	struct FComp { TWeakObjectPtr<UInstancedStaticMeshComponent> C; FBox Bounds = FBox(FVector(-50), FVector(50)); };
	struct FLeafRt { FString DoorId; TWeakObjectPtr<UInstancedStaticMeshComponent> C; int32 Index = -1; FTransform Shut, Open; };
	// PCG-LOOK2-20261124: Meshes, the surfaced boxes merged into one code-made mesh per material (see Draw): destroyed and made anew on each draw
	struct FPlaceKit { TWeakObjectPtr<AS47Web> Web; TMap<FString, FComp> Comps; TArray<FLeafRt> Leaves; TArray<TWeakObjectPtr<UStaticMeshComponent>> Meshes; };
	// "<place>|<owner>": what Draw made for it (weak: the Web owns the components)
	TMap<FString, FPlaceKit>& Kits() { static TMap<FString, FPlaceKit> K; return K; }
	TMap<uint32, TWeakObjectPtr<UMaterialInstanceDynamic>>& Mats() { static TMap<uint32, TWeakObjectPtr<UMaterialInstanceDynamic>> M; return M; }
	// a module's own mesh: looked for once per name (a miss is remembered: the cube is used)
	TMap<FName, TWeakObjectPtr<UStaticMesh>>& MeshOf() { static TMap<FName, TWeakObjectPtr<UStaticMesh>> M; return M; }
	TSet<FName>& MeshMissing() { static TSet<FName> S; return S; }

	FString Key(const FString& Place, const TCHAR* Owner) { return Place + TEXT("|") + Owner; }

	// PCG-LOOK-20261123: the world-aligned surfaces (S47TownKit::SurfaceOf) and the place's lamps (S47TownKit::MakeLamps)
	TAutoConsoleVariable<int32> CvSurfaces(TEXT("s47.townmap.Surfaces"), 1,
		TEXT("Town map (PCG-LOOK-20261123): 1 the town tools' walls and facades wear the world-aligned materials their styles name (styles.json \"surface\", \"trim_surface\", \"roof_surface\": the farm's stucco, wood and tin, always cooked), tinted per style and a little per id, with the stucco's splash band from the ground; 0 the flat coloured boxes, as before. Read when a place is built (s47.townmap.Regen)."));
	TAutoConsoleVariable<int32> CvLamps(TEXT("s47.townmap.Lamps"), 1,
		TEXT("Town map (PCG-LOOK-20261123): 1 a place's porch and stair lamps (warm, dim, no shadows, at most s47.townmap.LampBudget point lights) are made and lit by the clock; 0 none (as before). Read when a place is built."));
	// the farm's world materials (Tools/farmbuildings/import_oldhouse.py): the mean colour of each one's map (textures.py), sRGB
	uint32 KnownMean(const FString& Path)
	{
		if (Path.Contains(TEXT("M_Farm_WorldStucco"))) return 0xa48b71;
		if (Path.Contains(TEXT("M_Farm_WorldWood"))) return 0x6c6054;
		if (Path.Contains(TEXT("M_Farm_WorldRoof"))) return 0x827a70;
		if (Path.Contains(TEXT("M_Farm_WorldPaint"))) return 0x5f9c96;
		return 0xa0a0a0;
	}
	TMap<FString, TWeakObjectPtr<UMaterialInterface>>& SurfBase() { static TMap<FString, TWeakObjectPtr<UMaterialInterface>> M; return M; }
	TSet<FString>& SurfMissing() { static TSet<FString> S; return S; }
	TMap<FString, TWeakObjectPtr<UMaterialInstanceDynamic>>& SurfMats() { static TMap<FString, TWeakObjectPtr<UMaterialInstanceDynamic>> M; return M; }
	double FootQ(double Y) { return FMath::RoundToDouble(Y * 4.0) / 4.0; }   // a quarter metre: few instances of a material per place

	UMaterialInterface* SurfaceBase(const FString& Path)
	{
		if (Path.IsEmpty() || SurfMissing().Contains(Path)) return nullptr;
		if (const TWeakObjectPtr<UMaterialInterface>* Had = SurfBase().Find(Path)) if (Had->IsValid()) return Had->Get();
		const FString Pkg = FPackageName::ObjectPathToPackageName(Path);
		UMaterialInterface* M = FPackageName::DoesPackageExist(Pkg) ? LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!M) { SurfMissing().Add(Path); UE_LOG(LogS47TownWalls, Warning, TEXT("S47 TOWNMAP: surface %s is not in this build: its boxes keep their flat colour"), *Path); return nullptr; }
		SurfBase().Add(Path, M);
		return M;
	}
	// The surface's instance for a tint and a foot: Tint = the colour over the map's mean (linear, per channel), FootCm the foot in world cm.
	UMaterialInterface* SurfaceMat(AS47Web* Web, const FString& Path, uint32 Colour, uint32 Mean, double FootCm)
	{
		UMaterialInterface* Base = SurfaceBase(Path);
		if (!Base) return nullptr;
		const FString K = FString::Printf(TEXT("%s|%06x|%06x|%d"), *Path, Colour & 0xffffff, Mean & 0xffffff, FMath::RoundToInt32(FootCm));
		if (const TWeakObjectPtr<UMaterialInstanceDynamic>* Had = SurfMats().Find(K)) if (Had->IsValid() && Had->Get()->GetOuter() == Web) return Had->Get();
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, Web);
		if (!D) return nullptr;
		const FLinearColor C = S47Three::Hex(Colour), Mn = S47Three::Hex(Mean ? Mean : KnownMean(Path));
		const auto Ch = [](float A, float M) { return FMath::Clamp(A / FMath::Max(M, .004f), .2f, 2.4f); };
		D->SetVectorParameterValue(TEXT("Tint"), FLinearColor(Ch(C.R, Mn.R), Ch(C.G, Mn.G), Ch(C.B, Mn.B), 1.f));
		D->SetScalarParameterValue(TEXT("FootCm"), float(FootCm));
		SurfMats().Add(K, D);
		return D;
	}
	UMaterialInterface* SurfaceMat(AS47Web* Web, const S47TownKit::FKitBox& B, double FootCm) { return SurfaceMat(Web, B.Surface, B.Colour, B.SurfaceMean, FootCm); }

	// PCG-LOOK2-20261124: why the town's adobe read as cold grey concrete. The farm's world materials (M_Farm_WorldStucco/Wood/Roof,
	// Tools/farmbuildings/import_oldhouse.py) were made for the farmhouse's plain static mesh components and are not flagged
	// bUsedWithInstancedStaticMeshes (their uassets carry no such property; M_Web_Lit_Opaque, the flat boxes' material, does). A cooked
	// game has no shader for them on an instanced component, so every surfaced kit box drew with the engine's default material: the
	// grey world grid. The material cannot be rebuilt here (an editor run, and it is the farm's), so the surfaced boxes are drawn as
	// one code-made static mesh per material (the method of S47TownRoad's ribbon and S47TownLots' pads: the local vertex factory,
	// which every surface material has). The instanced cube stays for the boxes' collision only, hidden.
	struct FBoxBatch { UMaterialInterface* Mat = nullptr; bool bShadow = true; TArray<FTransform> At; };
	UStaticMeshComponent* MakeBoxMesh(AS47Web* Web, const FString& Name, const FBoxBatch& B, const FBox& CubeBounds)
	{
		const int32 NB = B.At.Num();
		if (!IsValid(Web) || !B.Mat || NB == 0) return nullptr;
		const uint32 Count = uint32(NB) * 24;
		auto Data = MakeUnique<FStaticMeshRenderData>();
		Data->AllocateLODResources(1); Data->ScreenSize[0].Default = 1; Data->NumInlinedLODs = 1;
		FStaticMeshLODResources& L = Data->LODResources[0];
		L.VertexBuffers.PositionVertexBuffer.Init(Count, true);
		FStaticMeshVertexBuffer& T = L.VertexBuffers.StaticMeshVertexBuffer;
		T.SetUseFullPrecisionUVs(true);
		T.Init(Count, 1, true);
		TArray<FColor> Colors; Colors.Init(FColor::White, Count);
		TArray<uint32> Idx; Idx.Reserve(NB * 36);
		FBox Bounds(ForceInit);
		const FVector Lo = CubeBounds.Min, Hi = CubeBounds.Max;
		uint32 V = 0;
		for (const FTransform& X : B.At)
		{
			// six faces: the local axis out of it, and two axes in its plane
			for (int32 Ax = 0; Ax < 3; ++Ax)
				for (const double Sg : { -1.0, 1.0 })
				{
					const int32 A1 = (Ax + 1) % 3, A2 = (Ax + 2) % 3;
					FVector Nl(0); Nl[Ax] = Sg;
					FVector P[4];
					for (int32 C = 0; C < 4; ++C)
					{
						FVector Q;
						Q[Ax] = Sg > 0 ? Hi[Ax] : Lo[Ax];
						Q[A1] = (C == 1 || C == 2) ? Hi[A1] : Lo[A1];
						Q[A2] = (C >= 2) ? Hi[A2] : Lo[A2];
						P[C] = X.TransformPosition(Q);
					}
					const FVector Nw = X.TransformVectorNoScale(Nl).GetSafeNormal();
					FVector Tx = (P[1] - P[0]).GetSafeNormal();
					if (Tx.IsNearlyZero()) Tx = FVector::CrossProduct(FMath::Abs(Nw.Z) < .9 ? FVector::UpVector : FVector::ForwardVector, Nw).GetSafeNormal();
					const FVector Ty = FVector::CrossProduct(Nw, Tx);
					for (int32 C = 0; C < 4; ++C)
					{
						Bounds += P[C];
						L.VertexBuffers.PositionVertexBuffer.VertexPosition(V + C) = FVector3f(P[C]);
						T.SetVertexTangents(V + C, FVector3f(Tx), FVector3f(Ty), FVector3f(Nw));
						// (the world materials read their maps from world position; a UV in metres for any other)
						T.SetVertexUV(V + C, 0, FVector2f(float(FVector::DotProduct(P[C], Tx) / 100.), float(FVector::DotProduct(P[C], Ty) / 100.)));
					}
					// the engine draws a triangle whose (B - A) x (C - A) points away from its normal (as S47TownLots' Tri)
					const bool bSwap = FVector::DotProduct(FVector::CrossProduct(P[1] - P[0], P[2] - P[0]), Nw) > 0;
					if (bSwap) Idx.Append({ V, V + 2, V + 1, V, V + 3, V + 2 });
					else Idx.Append({ V, V + 1, V + 2, V, V + 2, V + 3 });
					V += 4;
				}
		}
		L.VertexBuffers.ColorVertexBuffer.InitFromColorArray(Colors);
		FStaticMeshSection Sec;
		Sec.MaterialIndex = 0; Sec.FirstIndex = 0; Sec.NumTriangles = uint32(Idx.Num() / 3); Sec.MinVertexIndex = 0; Sec.MaxVertexIndex = Count - 1;
		Sec.bEnableCollision = false; Sec.bCastShadow = B.bShadow;
		L.Sections.Add(Sec);
		L.bHasColorVertexData = true; L.bBuffersInlined = true; L.bIsOptionalLOD = false; L.MaxDeviation = 0; L.SourceMeshBounds = FBoxSphereBounds(Bounds);
		L.IndexBuffer.SetIndices(Idx, EIndexBufferStride::Force32Bit);
		auto* Mesh = NewObject<UStaticMesh>(Web, MakeUniqueObjectName(Web, UStaticMesh::StaticClass(), FName(*(Name + TEXT("_Mesh")))), RF_Transient);
		Mesh->NeverStream = true; Mesh->bSupportRayTracing = false;
		FStaticMaterial Slot(B.Mat);
		Slot.UVChannelData = FMeshUVChannelInfo(1.f);
		Mesh->GetStaticMaterials().Add(Slot);
		Data->Bounds = FBoxSphereBounds(Bounds); Data->CurrentFirstLODIdx = 0; Data->bReadyForStreaming = false;
		Mesh->SetRenderData(MoveTemp(Data));
		Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));
		Mesh->InitResources();
		auto* C = NewObject<UStaticMeshComponent>(Web, MakeUniqueObjectName(Web, UStaticMeshComponent::StaticClass(), FName(*Name)));
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Web->GetRootComponent());
		C->SetStaticMesh(Mesh);
		C->SetMaterial(0, B.Mat);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // the hidden instanced cubes keep the boxes' collision
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(B.bShadow); C->SetCastContactShadow(false);
		C->bVisibleInRayTracing = false;
		C->RegisterComponent();
		C->SetWorldTransform(FTransform::Identity);
		return C;
	}

	// ---- lamps
	struct FLampRt
	{
		TWeakObjectPtr<UPointLightComponent> L;
		TWeakObjectPtr<UMaterialBillboardComponent> Glow;
		double From = 19, To = 25;
	};
	struct FPlaceLamps { TWeakObjectPtr<AS47Web> Web; FString Area; TArray<FLampRt> Lamps; int32 Lit = -1; };
	TMap<FString, FPlaceLamps>& LampSets() { static TMap<FString, FPlaceLamps> M; return M; }
	FTSTicker::FDelegateHandle& LampTick() { static FTSTicker::FDelegateHandle H; return H; }

	bool StepLamps(float)
	{
		bool bAny = false;
		for (TPair<FString, FPlaceLamps>& P : LampSets())
		{
			FPlaceLamps& S = P.Value;
			AS47Web* W = S.Web.Get();
			if (!IsValid(W)) { S.Lamps.Reset(); S.Lit = -1; continue; }
			bAny = true;
			const US47Main* M = US47Main::Get(W);
			const FString Here = W->Area();
			const bool bHere = Here == S.Area || (S.Area == TEXT("road") && Here == TEXT("diner"));
			double H = -1;
			if (M && M->Freeform.IsValid()) { H = FMath::Fmod(M->Freeform->Clock(), 86400.) / 3600.; if (H < 8) H += 24; }   // the night's hours, 19 to 32
			int32 Lit = 0;
			for (const FLampRt& L : S.Lamps)
			{
				const bool bOn = bHere && H >= 0 && H >= L.From && H < L.To;
				Lit += bOn;
				if (UPointLightComponent* C = L.L.Get()) if (C->GetVisibleFlag() != bOn) C->SetVisibility(bOn);
				if (UMaterialBillboardComponent* G = L.Glow.Get()) if (G->GetVisibleFlag() != bOn) G->SetVisibility(bOn);
			}
			S.Lit = Lit;
		}
		if (!bAny) LampTick().Reset();
		return bAny;
	}

	UStaticMesh* ModuleMesh(FName Module, UStaticMesh* Cube)
	{
		if (Module.IsNone() || MeshMissing().Contains(Module)) return Cube;
		if (const TWeakObjectPtr<UStaticMesh>* Had = MeshOf().Find(Module)) if (Had->IsValid()) return Had->Get();
		const FString Name = FString(TEXT("SM_TK_")) + Module.ToString();
		const FString Pkg = FString(TEXT("/Game/Free/TownKit/")) + Name;
		UStaticMesh* M = FPackageName::DoesPackageExist(Pkg) ? LoadObject<UStaticMesh>(nullptr, *(Pkg + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!M) { MeshMissing().Add(Module); return Cube; }
		MeshOf().Add(Module, M);
		return M;
	}

	UMaterialInterface* Mat(AS47Web* Web, uint32 Hex)
	{
		if (const TWeakObjectPtr<UMaterialInstanceDynamic>* Had = Mats().Find(Hex)) if (Had->IsValid()) return Had->Get();
		UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Lit) return nullptr;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, Web);
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); D->SetScalarParameterValue(TEXT("Roughness"), .9f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		Mats().Add(Hex, D);
		return D;
	}

	// A box (road-local three metres) as an instance transform in world centimetres, the mesh's bounds fitted onto it.
	FTransform Place(const S47TownKit::FKitBox& B, const FVector& Origin, const FBox& Bounds)
	{
		const FVector2D D = B.Dir.IsNearlyZero() ? FVector2D(1, 0) : B.Dir.GetSafeNormal();
		// three (x, z) on the ground is Unreal (x, y): the yaw is atan2(z, x); the pitch lifts the along axis
		const FRotator R(B.Pitch, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), 0);
		const FVector BS = Bounds.GetSize().ComponentMax(FVector(1e-3));
		const FVector Scale(B.Size.X * 100.0 / BS.X, B.Size.Z * 100.0 / BS.Y, B.Size.Y * 100.0 / BS.Z);   // Unreal (along, across, up)
		const FQuat Q = R.Quaternion();
		const FVector At = S47Three::ToUE(Origin + B.Mid) - Q.RotateVector(Bounds.GetCenter() * Scale);
		return FTransform(Q, At, Scale);
	}
}

namespace S47TownKit
{
	FKitBox FKitLeaf::Posed(bool bAsOpen) const
	{
		if (!bAsOpen) return Box;
		FKitBox O = Box;
		const FVector2D D = OpenDir.IsNearlyZero() ? FVector2D(0, 1) : OpenDir.GetSafeNormal();
		O.Dir = D;
		O.Mid = FVector(Hinge.X + D.X * Box.Size.X * .5, Box.Mid.Y, Hinge.Z + D.Y * Box.Size.X * .5);
		return O;
	}

	uint32 Seed(const FString& Id, uint32 Salt)
	{
		uint32 H = 2166136261u;
		for (const TCHAR C : Id) { H ^= uint32(C); H *= 16777619u; }
		for (int32 I = 0; I < 4; ++I) { H ^= (Salt >> (I * 8)) & 0xff; H *= 16777619u; }
		return H;
	}

	uint32 Shade(uint32 Colour, uint32 S)
	{
		static const double K[3] = { .9, 1.0, 1.07 };
		const double F = K[(S >> 7) % 3];
		const auto C = [F](uint32 V) { return uint32(FMath::Clamp(FMath::RoundToInt(double(V) * F), 0, 255)); };
		return (C((Colour >> 16) & 0xff) << 16) | (C((Colour >> 8) & 0xff) << 8) | C(Colour & 0xff);
	}

	uint32 StyleColour(const FS47MapStyle* S, const TCHAR* Key, uint32 Def)
	{
		if (!S) return Def;
		FString T = S->T(Key);
		if (!T.IsEmpty())
		{
			T.RemoveFromStart(TEXT("#")); T.RemoveFromStart(TEXT("0x"));
			if (T.Len() == 6) { uint32 V = 0; bool bOk = true; for (const TCHAR C : T) { const int32 Dg = FChar::IsHexDigit(C) ? FParse::HexDigit(C) : -1; bOk &= Dg >= 0; V = V * 16 + uint32(FMath::Max(Dg, 0)); } if (bOk) return V; }
		}
		const double N = S->N(Key, -1);
		return N >= 0 && N <= double(0xffffff) ? uint32(N) : Def;
	}

	FKitSurface SurfaceOf(const FS47MapStyle* S, const TCHAR* Key)
	{
		using namespace S47TownKitLocal;
		FKitSurface Out;
		if (!S || CvSurfaces.GetValueOnAnyThread() == 0) return Out;
		FString P = S->T(Key).TrimStartAndEnd();
		if (P.IsEmpty() || !P.StartsWith(TEXT("/"))) return Out;
		if (!P.Contains(TEXT("."))) P += TEXT(".") + FPackageName::GetShortName(P);   // "/Game/A/M_X" is "/Game/A/M_X.M_X"
		Out.Path = P;
		Out.Mean = StyleColour(S, *(FString(Key) + TEXT("_mean")), KnownMean(P));
		return Out;
	}

	int32 Dress(TArray<FKitBox>& Boxes, int32 From, const TArray<FName>& Modules, const FKitSurface& Surface, double FootY, uint32 Tint, bool bTint)
	{
		if (!Surface.IsSet()) return 0;
		int32 N = 0;
		for (int32 I = FMath::Max(From, 0); I < Boxes.Num(); ++I)
		{
			FKitBox& B = Boxes[I];
			if (!Modules.Contains(B.Module)) continue;
			B.Surface = Surface.Path; B.SurfaceMean = Surface.Mean; B.FootY = FootY;
			if (bTint) B.Colour = Tint;
			++N;
		}
		return N;
	}

	uint32 IdTint(uint32 Colour, const FString& Id)
	{
		// PCG-LOOK2-20261124: lighter or darker (seven steps, 0.94 to 1.06) and warmer or cooler (five steps: red up to 4 % more or less, blue
		// the other way half again as much), each by the fixed seed: one mud is ochre, the next pinker, as each house was plastered from its own pit
		const uint32 S = Seed(Id, 0x71);
		const double F = .94 + double((S >> 9) % 7) * .02, W = (double((S >> 17) % 5) - 2.) * .02;
		const auto C = [](uint32 V, double K) { return uint32(FMath::Clamp(FMath::RoundToInt(double(V) * K), 0, 255)); };
		return (C((Colour >> 16) & 0xff, F * (1. + W)) << 16) | (C((Colour >> 8) & 0xff, F) << 8) | C(Colour & 0xff, F * (1. - 1.5 * W));
	}

	UMaterialInterface* SurfaceMaterial(AS47Web* Web, const FKitSurface& Surface, uint32 Colour, double FootCm)
	{
		using namespace S47TownKitLocal;
		if (!IsValid(Web) || !Surface.IsSet()) return nullptr;
		return SurfaceMat(Web, Surface.Path, Colour, Surface.Mean, double(FMath::RoundToInt(FootCm / 25.0)) * 25.0);   // a quarter metre, as FootQ
	}

	int32 MakeLamps(AS47Web* Web, const FS47TownPlan& Plan, const TArray<FKitLamp>& Lamps)
	{
		using namespace S47TownKitLocal;
		FPlaceLamps& S = LampSets().FindOrAdd(Plan.Map.Place);
		// anew: what an earlier build of this place made goes first
		for (const FLampRt& L : S.Lamps)
		{
			if (UPointLightComponent* C = L.L.Get()) C->DestroyComponent();
			if (UMaterialBillboardComponent* G = L.Glow.Get()) G->DestroyComponent();
		}
		S.Lamps.Reset(); S.Lit = -1;
		if (!IsValid(Web) || !S47TownMap::PlaceEnabled(Plan.Map.Place) || CvLamps.GetValueOnAnyThread() == 0 || Lamps.IsEmpty()) return 0;
		S.Web = Web; S.Area = Plan.Map.Area.IsEmpty() ? FString(TEXT("road")) : Plan.Map.Area;
		const FVector Origin = S47Legs::ORIGINS(S.Area);
		// the glow: the street lamps' soft spot (additive, unlit, camera-facing), a warm 2700 K, kept low (a dim 1980s porch, not a flood)
		UMaterialInstanceDynamic* GlowMat = nullptr;
		if (UMaterialInterface* GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			GlowMat = UMaterialInstanceDynamic::Create(GlowBase, Web);
			GlowMat->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0xffc27a) * .9f); GlowMat->SetScalarParameterValue(TEXT("Brightness"), 0.f);
		}
		int32 Made = 0;
		for (const FKitLamp& L : Lamps)
		{
			FLampRt R; R.From = L.From; R.To = L.To;
			const FVector At = S47Three::ToUE(Origin + L.At);
			if (L.bLight)
			{
				UPointLightComponent* C = NewObject<UPointLightComponent>(Web, MakeUniqueObjectName(Web, UPointLightComponent::StaticClass(), FName(*FString::Printf(TEXT("S47TownLamp_%s"), *Plan.Map.Place))));
				C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Web->GetRootComponent());
				C->SetIntensityUnits(ELightUnits::Lumens); C->SetIntensity(L.Lumens); C->SetAttenuationRadius(float(L.Reach * 100.));
				C->SetLightColor(FLinearColor(1.f, .74f, .46f)); C->SetCastShadows(false); C->SetSourceRadius(3.f);
				C->RegisterComponent(); C->SetVisibility(false); C->SetWorldLocation(At);
				R.L = C; ++Made;
			}
			if (GlowMat)
			{
				UMaterialBillboardComponent* B = NewObject<UMaterialBillboardComponent>(Web);
				B->SetupAttachment(Web->GetRootComponent()); B->SetMobility(EComponentMobility::Movable);
				const float Half = L.bLight ? 22.f : 15.f;   // half a width, cm: a bulb's glow, not a flare
				B->AddElement(GlowMat, nullptr, false, Half, Half, nullptr);
				B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false);
				B->bVisibleInRayTracing = false; B->bVisibleInReflectionCaptures = false; B->bVisibleInRealTimeSkyCaptures = false;
				B->SetCachedMaxDrawDistance(12000.f);
				B->RegisterComponent(); B->SetVisibility(false); B->SetWorldLocation(At);
				R.Glow = B;
			}
			S.Lamps.Add(R);
		}
		if (!LampTick().IsValid()) LampTick() = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&StepLamps), 1.f);
		StepLamps(0.f);
		UE_LOG(LogS47TownWalls, Display, TEXT("S47 TOWNMAP: %s lamps: %d, %d with a point light (no shadows)"), *Plan.Map.Place, Lamps.Num(), Made);
		return Made;
	}

	int32 LampsLit(const FString& Place)
	{
		const S47TownKitLocal::FPlaceLamps* S = S47TownKitLocal::LampSets().Find(Place);
		return S ? S->Lit : -1;
	}

	TArray<FBox2D> Strips(const FVector2D& A, const FVector2D& B, double Thick, double Strip)
	{
		TArray<FBox2D> Out;
		const double H = FMath::Max(Thick, .02) * .5;
		const FVector2D AB = B - A;
		const double L = AB.Size();
		if (L < 1e-6) { Out.Add(FBox2D(A - FVector2D(H), A + FVector2D(H))); return Out; }
		const FVector2D D = AB / L, N(-D.Y, D.X);
		const bool bSquare = FMath::Abs(D.X) < 1e-4 || FMath::Abs(D.Y) < 1e-4;
		const int32 Count = bSquare ? 1 : FMath::Max(1, FMath::CeilToInt(L / FMath::Max(Strip, .1)));
		for (int32 I = 0; I < Count; ++I)
		{
			const FVector2D P0 = A + D * (L * I / Count), P1 = A + D * (L * (I + 1) / Count);
			FBox2D Bx(ForceInit);
			for (const FVector2D& P : { P0 + N * H, P0 - N * H, P1 + N * H, P1 - N * H }) Bx += P;
			Out.Add(Bx);
		}
		return Out;
	}

	void Clear(const FString& Place, const TCHAR* Owner)
	{
		using namespace S47TownKitLocal;
		FPlaceKit* K = Kits().Find(Key(Place, Owner));
		if (!K) return;
		for (TPair<FString, FComp>& C : K->Comps) if (UInstancedStaticMeshComponent* I = C.Value.C.Get()) I->ClearInstances();
		K->Leaves.Reset();
		for (const TWeakObjectPtr<UStaticMeshComponent>& M : K->Meshes) if (UStaticMeshComponent* C = M.Get()) C->DestroyComponent();
		K->Meshes.Reset();
	}

	int32 Draw(AS47Web* Web, const FS47TownPlan& Plan, const TCHAR* Owner, const FKitDraw& D)
	{
		using namespace S47TownKitLocal;
		if (!IsValid(Web) || !S47TownMap::PlaceEnabled(Plan.Map.Place)) return 0;
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
		if (!Cube) return 0;
		Clear(Plan.Map.Place, Owner);
		FPlaceKit& K = Kits().FindOrAdd(Key(Plan.Map.Place, Owner));
		if (K.Web.Get() != Web) { K.Comps.Reset(); K.Leaves.Reset(); K.Meshes.Reset(); K.Web = Web; }   // a new world: the old components went with the old Web
		const FString Area = Plan.Map.Area.IsEmpty() ? FString(TEXT("road")) : Plan.Map.Area;
		const FVector Origin = S47Legs::ORIGINS(Area);
		const int32 Group = Web->Handle(FString::Printf(TEXT("world.legs.%s.area.group"), *Area));
		// PCG-LOOK2-20261124: bHidden, a cube that only holds a surfaced box's collision (its look is in the merged mesh, MakeBoxMesh above;
		// hidden in game too, so the Web's node visibility never shows it over the mesh)
		const auto CompFor = [&](const FKitBox& B, bool bLeaf, bool bHidden = false) -> FComp*
		{
			UStaticMesh* Mesh = bHidden ? Cube : ModuleMesh(B.Module, Cube);
			// (PCG-LOOK2-20261124: a surface never goes on an instanced cube, which has no shader for the farm's world materials in a cooked
			// game; a moving leaf keeps its flat colour, a module's own mesh its own materials)
			const FString CK = bHidden ? FString(TEXT("hidden-collider")) : FString::Printf(TEXT("%s|%06x|%d%d%d"), *Mesh->GetPathName(), B.Colour & 0xffffff, B.bSolid ? 1 : 0, B.bShadow ? 1 : 0, bLeaf ? 1 : 0);
			FComp& C = K.Comps.FindOrAdd(CK);
			if (C.C.IsValid()) return &C;
			const FName Name = MakeUniqueObjectName(Web, UInstancedStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("S47TownKit_%s_%s"), *Plan.Map.Place, Owner)));
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Web, Name);
			I->SetMobility(EComponentMobility::Movable); I->SetupAttachment(Web->GetRootComponent()); I->SetStaticMesh(Mesh);
			if (Mesh == Cube)
				if (UMaterialInterface* Mt = Mat(Web, B.Colour)) I->SetMaterial(0, Mt);   // the box fallback: the flat colour
			// the view, the camera's sight and a use ray stop at a wall (as S47TownSites' boxes); the walker is held by the plan's colliders
			const bool bSolid = bHidden || B.bSolid;
			I->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); I->SetCollisionResponseToAllChannels(ECR_Ignore);
			if (bSolid) { I->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); I->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block); }
			I->SetCastShadow(B.bShadow && !bHidden); I->SetCastContactShadow(false);
			if (bHidden) { I->SetVisibility(false); I->SetHiddenInGame(true); I->bAffectDistanceFieldLighting = false; I->bAffectDynamicIndirectLighting = false; }
			I->RegisterComponent();
			I->SetWorldTransform(FTransform::Identity);
			if (Group >= 0) Web->AdoptNode(I, Group, I->GetName());
			C.C = I; C.Bounds = Mesh->GetBoundingBox();
			return &C;
		};
		int32 N = 0;
		const FBox CubeBounds = Cube->GetBoundingBox();
		TMap<FString, FBoxBatch> Batches;   // "<material>|<shadow>"
		for (const FKitBox& B : D.Boxes)
		{
			// a box with a surface and no module mesh of its own: into its material's merged mesh, its collision on a hidden cube
			UMaterialInterface* Sm = nullptr;
			if (!B.Surface.IsEmpty() && ModuleMesh(B.Module, Cube) == Cube && SurfaceBase(B.Surface) != nullptr)
				Sm = SurfaceMat(Web, B, S47Three::ToUE(Origin + FVector(0, FootQ(B.FootY), 0)).Z);
			if (Sm)
			{
				FBoxBatch& Bt = Batches.FindOrAdd(FString::Printf(TEXT("%s|%d"), *Sm->GetPathName(), B.bShadow ? 1 : 0));
				Bt.Mat = Sm; Bt.bShadow = B.bShadow;
				Bt.At.Add(Place(B, Origin, CubeBounds));
				if (B.bSolid) if (FComp* C = CompFor(B, false, true)) C->C->AddInstance(Place(B, Origin, C->Bounds), true);
				++N;
				continue;
			}
			if (FComp* C = CompFor(B, false)) { C->C->AddInstance(Place(B, Origin, C->Bounds), true); ++N; }
		}
		int32 Mi = 0;
		for (const TPair<FString, FBoxBatch>& Bt : Batches)
			if (UStaticMeshComponent* M = MakeBoxMesh(Web, FString::Printf(TEXT("S47TownKitMesh_%s_%s_%d"), *Plan.Map.Place, Owner, Mi++), Bt.Value, CubeBounds))
			{
				if (Group >= 0) Web->AdoptNode(M, Group, M->GetName());
				K.Meshes.Add(M);
			}
		for (const FKitLeaf& L : D.Leaves)
		{
			FComp* C = CompFor(L.Box, true);
			if (!C) continue;
			FLeafRt R; R.DoorId = L.DoorId; R.C = C->C;
			R.Shut = Place(L.Posed(false), Origin, C->Bounds); R.Open = Place(L.Posed(true), Origin, C->Bounds);
			// the door's state is the plan's (its collider), so a regen keeps an opened gate open
			R.Index = C->C->AddInstance(S47TownKit::IsOpen(Plan, L.DoorId) ? R.Open : R.Shut, true);
			K.Leaves.Add(R); ++N;
		}
		return N;
	}

	bool IsOpen(const FS47TownPlan& Plan, const FString& DoorId)
	{
		const FS47PlanDoor* Dr = Plan.Doors.FindByPredicate([&DoorId](const FS47PlanDoor& X) { return X.Id == DoorId; });
		if (!Dr) return false;
		if (Dr->ColliderId.IsEmpty()) return true;
		for (const FS47PlanBox& C : Plan.Colliders) if (C.Id == Dr->ColliderId) return !C.bEnabled;
		return true;
	}

	bool SetOpen(FS47TownPlan& Plan, AS47Web* Web, const FString& DoorId, bool bOpen)
	{
		using namespace S47TownKitLocal;
		const FS47PlanDoor* Dr = Plan.Doors.FindByPredicate([&DoorId](const FS47PlanDoor& X) { return X.Id == DoorId; });
		if (!Dr || Dr->ColliderId.IsEmpty()) return false;
		const FString Cid = Dr->ColliderId;
		bool bAny = false;
		for (FS47PlanBox& C : Plan.Colliders) if (C.Id == Cid) { C.bEnabled = !bOpen; bAny = true; }
		// the walk tool's copies (same id) in the Web's lists: as S47TownRemodel's SyncDoor
		if (IsValid(Web))
		{
			const FString Area = Plan.Map.Area.IsEmpty() ? FString(TEXT("road")) : Plan.Map.Area;
			for (FS47Rect& C : Web->CollidersMutable(Area)) if (C.Id == Cid) C.bEnabled = !bOpen;
		}
		for (TPair<FString, FPlaceKit>& K : Kits())
		{
			if (!K.Key.StartsWith(Plan.Map.Place + TEXT("|"))) continue;
			for (const FLeafRt& L : K.Value.Leaves)
				if (L.DoorId == DoorId) if (UInstancedStaticMeshComponent* I = L.C.Get()) I->UpdateInstanceTransform(L.Index, bOpen ? L.Open : L.Shut, true, true, true);
		}
		return bAny;
	}
}

// ================================================================ the walls tool
namespace S47TownWallsLocal
{
	using namespace S47TownWalls;
	using S47TownKit::FKitBox;

	constexpr double MinOpening = .3, MinSpan = .05, Sink = .15;

	FKitBox Box(const FVector2D& A, const FVector2D& B, double Y0, double Y1, double Thick, uint32 Colour, const TCHAR* Module, double ExtA = 0, double ExtB = 0)
	{
		FKitBox K;
		const FVector2D AB = B - A; const double L = AB.Size();
		K.Dir = L > 1e-6 ? AB / L : FVector2D(1, 0);
		const FVector2D A2 = A - K.Dir * ExtA, B2 = B + K.Dir * ExtB, M = (A2 + B2) * .5;
		K.Mid = FVector(M.X, (Y0 + Y1) * .5, M.Y);
		K.Size = FVector(FMath::Max(L + ExtA + ExtB, .01), FMath::Max(Y1 - Y0, .01), Thick);
		K.Colour = Colour; K.Module = Module;
		return K;
	}
	// a thin part from (A, Ya) to (B, Yb) that follows the slope (a rail, a strand)
	FKitBox Slanted(const FVector2D& A, double Ya, const FVector2D& B, double Yb, double High, double Thick, uint32 Colour, const TCHAR* Module)
	{
		FKitBox K;
		const FVector2D AB = B - A; const double L = AB.Size();
		K.Dir = L > 1e-6 ? AB / L : FVector2D(1, 0);
		const FVector2D M = (A + B) * .5;
		K.Mid = FVector(M.X, (Ya + Yb) * .5, M.Y);
		K.Size = FVector(FMath::Max(FMath::Sqrt(L * L + FMath::Square(Yb - Ya)), .01), High, Thick);
		K.Pitch = FMath::RadiansToDegrees(FMath::Atan2(Yb - Ya, FMath::Max(L, 1e-6)));
		K.Colour = Colour; K.Module = Module;
		return K;
	}
}

namespace S47TownWalls
{
	FKind Kind(const FS47TownPlan& Plan, const FString& KindId)
	{
		FKind K; K.Id = KindId.IsEmpty() ? FString(TEXT("adobe")) : KindId.ToLower();
		if (K.Id == TEXT("stone")) { K.Module = 1.5; K.Thick = .45; K.Cap = .06; K.Post = 0; K.Colour = 0x8a8170; K.CapColour = 0x9a907e; }
		else if (K.Id == TEXT("picket")) { K.Module = 2.4; K.Thick = .06; K.Cap = 0; K.Post = .1; K.Colour = 0xcfc6b2; K.PostColour = 0xb9b09c; K.bSolid = false; K.bSeeThrough = true; }
		else if (K.Id == TEXT("wire")) { K.Module = 3.0; K.Thick = .03; K.Cap = 0; K.Post = .1; K.Colour = 0x6d6d68; K.PostColour = 0x7a6c58; K.bSolid = false; K.bSeeThrough = true; }
		else if (K.Id != TEXT("adobe")) K.Id = TEXT("adobe");   // an unknown kind stands as adobe (check_map.py names it)
		if (const FS47MapStyle* S = Plan.Style(TEXT("walls"), KindId))
		{
			K.Module = FMath::Max(S->N(TEXT("module"), K.Module), .5);
			K.Thick = FMath::Max(S->N(TEXT("thick"), K.Thick), .02);
			K.Cap = FMath::Max(S->N(TEXT("height_cap"), K.Cap), 0.);
			K.Post = FMath::Max(S->N(TEXT("post"), K.Post), 0.);
			K.Colour = S47TownKit::StyleColour(S, TEXT("colour"), K.Colour);
			K.CapColour = S47TownKit::StyleColour(S, TEXT("cap_colour"), K.CapColour);
			K.PostColour = S47TownKit::StyleColour(S, TEXT("post_colour"), K.PostColour);
		}
		return K;
	}

	TArray<FSpan> Split(double Length, const TArray<double>& Corners, const TArray<FS47MapOpening>& Openings, TArray<FString>* Warn)
	{
		using namespace S47TownWallsLocal;
		TArray<FSpan> Out;
		if (Length <= 0) return Out;
		const auto Say = [Warn](const FString& S) { if (Warn) Warn->Add(S); };
		struct FOp { double A, B; int32 I; };
		TArray<FOp> Ops;
		for (int32 I = 0; I < Openings.Num(); ++I)
		{
			const FS47MapOpening& O = Openings[I];
			if (O.Width < MinOpening) { Say(FString::Printf(TEXT("opening %d is %.2f m wide (under %.1f m): left out"), I, O.Width, MinOpening)); continue; }
			double A = O.At - O.Width * .5, B = O.At + O.Width * .5;
			if (B <= 0 || A >= Length) { Say(FString::Printf(TEXT("opening %d at %.2f m is off the wall (%.2f m long): left out"), I, O.At, Length)); continue; }
			A = FMath::Max(A, 0.); B = FMath::Min(B, Length);
			if (B - A < MinOpening) { Say(FString::Printf(TEXT("opening %d at %.2f m is cut to %.2f m by the wall's end: left out"), I, O.At, B - A)); continue; }
			Ops.Add({ A, B, I });
		}
		Ops.StableSort([](const FOp& X, const FOp& Y) { return X.A < Y.A; });
		TArray<FOp> Kept;
		for (const FOp& O : Ops)
		{
			if (Kept.Num() && O.A < Kept.Last().B - 1e-6) { Say(FString::Printf(TEXT("opening %d overlaps opening %d: left out"), O.I, Kept.Last().I)); continue; }
			Kept.Add(O);
		}
		// the solid stretch [A, B] cut at the corners inside it; a piece under 5 cm is not made (its corner cut is dropped)
		const auto Solid = [&Out, &Corners](double A, double B)
		{
			if (B - A <= 1e-9) return;
			TArray<double> Cut; Cut.Add(A);
			for (const double C : Corners) if (C > A + MinSpan && C < B - MinSpan && C > Cut.Last() + MinSpan) Cut.Add(C);
			Cut.Add(B);
			for (int32 I = 0; I + 1 < Cut.Num(); ++I) { FSpan S; S.S0 = Cut[I]; S.S1 = Cut[I + 1]; Out.Add(S); }
		};
		double At = 0;
		for (const FOp& O : Kept)
		{
			// a sliver between the wall's start or the last opening and this one goes to the opening
			const double A = O.A - At < MinSpan ? At : O.A;
			Solid(At, A);
			FSpan S; S.S0 = A; S.S1 = O.B; S.Opening = O.I; Out.Add(S);
			At = O.B;
		}
		if (Length - At < MinSpan && Out.Num()) Out.Last().S1 = Length; else Solid(At, Length);
		return Out;
	}

	TArray<double> Modules(double S0, double S1, double Module)
	{
		TArray<double> B;
		const double L = FMath::Max(S1 - S0, 0.);
		const int32 N = FMath::Max(1, FMath::RoundToInt(L / FMath::Max(Module, .1)));
		for (int32 I = 0; I <= N; ++I) B.Add(I == N ? S1 : S0 + L * I / N);
		return B;
	}

	bool BuildWall(FS47TownPlan& Plan, const FS47MapWall& W, S47TownKit::FKitDraw* Draw)
	{
		using namespace S47TownWallsLocal;
		TArray<FVector2D> Line; TArray<FS47MapPt> Pts = W.Points;
		for (const FS47MapPt& P : W.Points) Line.Add(P.XZ());
		if (W.bClosed && Line.Num() >= 3 && !Line[0].Equals(Line.Last(), 1e-6)) { const FVector2D First = Line[0]; Line.Add(First); Pts.Add(W.Points[0]); }   // (a copy: Add of its own element is refused when the array grows)
		if (Line.Num() < 2) { Plan.Fail(W.Id, TEXT("wall: fewer than two points")); return false; }
		const TArray<double> S = S47TownMap::ArcLengths(Line);
		const double L = S.Last();
		if (L < .1) { Plan.Fail(W.Id, TEXT("wall: shorter than 10 cm")); return false; }
		const FKind K = Kind(Plan, W.Kind);
		const double H = FMath::Max(W.Height, .3);

		// the foot of the wall at arc length At: the level it stands on, the heights the map gives (between two given points), or the ground
		// round a ring the spans may run past L (see Off below): arc length At taken back into [0, L]
		const auto Wrap = [&W, L](double At) { return W.bClosed && At > L ? At - L : At; };
		const auto Foot = [&](double At0) -> double
		{
			const double At = Wrap(At0);
			FVector2D T; const FVector2D P = S47TownMap::LineAt(Line, S, At, &T);
			if (!W.On.IsEmpty()) { const double Y = Plan.OnY(W.On, P.X, P.Y); if (FMath::IsFinite(Y)) return Y; }
			int32 I = 0; while (I + 2 < S.Num() && S[I + 1] < At) ++I;
			if (Pts.IsValidIndex(I + 1) && Pts[I].bHasY && Pts[I + 1].bHasY)
			{
				const double K01 = S[I + 1] > S[I] ? FMath::Clamp((At - S[I]) / (S[I + 1] - S[I]), 0., 1.) : 0.;
				return FMath::Lerp(Pts[I].Y, Pts[I + 1].Y, K01);
			}
			return Plan.GroundY(P.X, P.Y);
		};
		const auto At2 = [&](double At, FVector2D* T = nullptr) { return S47TownMap::LineAt(Line, S, Wrap(At), T); };

		// openings round a ring: "at" is taken round it. An opening over the ring's seam (at 0, the first point) is not cut by it:
		// the ring is split from Off, the middle of its longest solid stretch, and the spans run on from Off to Off + L (Wrap above)
		TArray<FS47MapOpening> Ops = W.Openings;
		double Off = 0;
		if (W.bClosed)
		{
			const auto Round = [L](double X) { return FMath::Fmod(FMath::Fmod(X, L) + L, L); };
			for (FS47MapOpening& O : Ops) O.At = Round(O.At);
			TArray<FVector2D> Iv;   // (start, end) of each opening Split keeps, before the seam
			bool bSeam = false;
			for (const FS47MapOpening& O : Ops)
				if (O.Width >= MinOpening) { Iv.Add(FVector2D(O.At - O.Width * .5, O.At + O.Width * .5)); bSeam |= Iv.Last().X < 0 || Iv.Last().Y > L; }
			if (bSeam)
			{
				Iv.Sort([](const FVector2D& X, const FVector2D& Y) { return X.X < Y.X; });
				double Best = -TNumericLimits<double>::Max();
				for (int32 I = 0; I < Iv.Num(); ++I)
				{
					const double G0 = Iv[I].Y, G1 = I + 1 < Iv.Num() ? Iv[I + 1].X : Iv[0].X + L;
					if (G1 - G0 > Best) { Best = G1 - G0; Off = Round((G0 + G1) * .5); }
				}
				for (FS47MapOpening& O : Ops) O.At = Round(O.At - Off);
			}
		}
		TArray<double> Corners = S;
		if (Off > 0)
		{
			for (double& C : Corners) C = FMath::Fmod(C - Off + L, L);
			Corners.Add(L); Corners.Sort();
		}
		TArray<FString> Warn;
		TArray<FSpan> Spans = Split(L, Corners, Ops, &Warn);
		for (FSpan& Sp : Spans) { Sp.S0 += Off; Sp.S1 += Off; }
		for (const FString& Wn : Warn) Plan.Fail(W.Id, TEXT("wall: ") + Wn);

		// a span's end is a corner (the wall turns there, or a ring closes) when it is not the wall's free end and not an opening's side
		const auto CornerEnd = [&](int32 Si, bool bStart) -> bool
		{
			const int32 Nb = bStart ? Si - 1 : Si + 1;
			if (Spans.IsValidIndex(Nb)) return Spans[Nb].Opening < 0;
			return W.bClosed && Spans.Num() > 1 && Spans[bStart ? Spans.Num() - 1 : 0].Opening < 0;
		};
		int32 ModuleCount = 0, Gates = 0, Gaps = 0;
		for (int32 Si = 0; Si < Spans.Num(); ++Si)
		{
			const FSpan& Sp = Spans[Si];
			FVector2D T0; const FVector2D A = At2(Sp.S0, &T0), B = At2(Sp.S1);
			if (Sp.Opening < 0)
			{
				// ---- a solid run: colliders in strips, modules drawn
				const double ExtA = CornerEnd(Si, true) ? K.Thick * .5 : 0, ExtB = CornerEnd(Si, false) ? K.Thick * .5 : 0;
				double Lo = TNumericLimits<double>::Max(), Hi = -TNumericLimits<double>::Max();
				const TArray<double> Mb = Modules(Sp.S0, Sp.S1, K.Module);
				for (const double M : Mb) { const double Y = Foot(M); Lo = FMath::Min(Lo, Y); Hi = FMath::Max(Hi, Y); }
				const FVector2D Dir = (B - A).GetSafeNormal();
				for (const FBox2D& Bx : S47TownKit::Strips(A - Dir * ExtA, B + Dir * ExtB, FMath::Max(K.Thick, .15)))
				{
					FS47PlanBox C; C.Id = Plan.WalkId(W.Id); C.Owner = W.Id;
					C.MinX = Bx.Min.X; C.MaxX = Bx.Max.X; C.MinZ = Bx.Min.Y; C.MaxZ = Bx.Max.Y;
					C.MinY = Lo - 2; C.MaxY = Hi + H - .1;   // feet over the wall's top (a terrace above) pass
					Plan.AddCollider(C);
				}
				for (int32 Mi = 0; Mi + 1 < Mb.Num(); ++Mi, ++ModuleCount)
				{
					const FVector2D Ma = At2(Mb[Mi]), Mbb = At2(Mb[Mi + 1]);
					const double Ya = Foot(Mb[Mi]), Yb = Foot(Mb[Mi + 1]), Ym = Foot((Mb[Mi] + Mb[Mi + 1]) * .5);
					const double MLo = FMath::Min3(Ya, Yb, Ym), MHi = FMath::Max3(Ya, Yb, Ym);
					const uint32 Sd = S47TownKit::Seed(W.Id, uint32(ModuleCount));
					if (!Draw) continue;
					const double EA = Mi == 0 ? ExtA : 0, EB = Mi + 2 == Mb.Num() ? ExtB : 0;
					if (K.bSolid)
					{
						// stepped courses: as deep as the lowest ground under the module, its height over the highest; stone a little uneven
						const double Jit = K.Id == TEXT("stone") ? (double((Sd >> 3) % 13) - 6) * .01 : (double((Sd >> 3) % 5) - 2) * .01;
						const double Top = MHi + H + Jit;
						FKitBox Bd = Box(Ma, Mbb, MLo - Sink, Top, K.Thick, S47TownKit::Shade(K.Colour, Sd), K.Id == TEXT("stone") ? TEXT("StoneWall") : TEXT("AdobeWall"), EA, EB);
						Draw->Add(Bd);
						if (K.Cap > 0) Draw->Add(Box(Ma, Mbb, Top, Top + K.Cap, K.Thick + .06, K.CapColour, K.Id == TEXT("stone") ? TEXT("StoneCap") : TEXT("AdobeCap"), EA, EB));
					}
					else if (K.Id == TEXT("picket"))
					{
						// rails that follow the slope, pickets each on its own ground
						for (const double Up : { .3, H - .25 })
						{
							FKitBox R = Slanted(Ma, Ya + Up, Mbb, Yb + Up, .07, .04, K.PostColour, TEXT("PicketRail"));
							R.bSolid = false; Draw->Add(R);
						}
						const double Ml = (Mbb - Ma).Size();
						const int32 Np = FMath::Max(1, FMath::FloorToInt(Ml / .14));
						const FVector2D D = (Mbb - Ma).GetSafeNormal(), N(-D.Y, D.X);
						for (int32 Pi = 0; Pi < Np; ++Pi)
						{
							const double Sa = Mb[Mi] + (Pi + .5) * (Mb[Mi + 1] - Mb[Mi]) / Np;
							const FVector2D P = At2(Sa) + N * .03;
							const double G = Foot(Sa), Hh = H - .05 + ((S47TownKit::Seed(W.Id, uint32(ModuleCount * 64 + Pi)) >> 5) % 5) * .01;
							FKitBox Pk = Box(P - D * .04, P + D * .04, G - .05, G + Hh, .025, S47TownKit::Shade(K.Colour, Sd + Pi), TEXT("Picket"));
							Pk.bSolid = false; Draw->Add(Pk);
						}
					}
					else
					{
						// wire: four strands from post to post
						for (const double F : { .25, .5, .75, .97 })
						{
							FKitBox St = Slanted(Ma, Ya + H * F, Mbb, Yb + H * F, .012, .012, K.Colour, TEXT("WireStrand"));
							St.bSolid = false; St.bShadow = false; Draw->Add(St);
						}
					}
					// posts at the module's start (and the run's end after the last)
					if (K.Post > 0)
						for (const double Ps : (Mi + 2 == Mb.Num()) ? TArray<double>{ Mb[Mi], Mb[Mi + 1] } : TArray<double>{ Mb[Mi] })
						{
							const FVector2D P = At2(Ps); const double G = Foot(Ps);
							const bool bEnd = Ps == Sp.S0 || Ps == Sp.S1;
							const double Ph = bEnd ? K.Post * 1.4 : K.Post;
							FKitBox Po = Box(P - Dir * Ph * .5, P + Dir * Ph * .5, G - .3, G + H + .05, Ph, K.PostColour, K.Id == TEXT("wire") ? TEXT("WirePost") : TEXT("PicketPost"));
							Draw->Add(Po);
						}
				}
				continue;
			}
			// ---- an opening: a gate (leaf + door-state collider), a gap or a breach (always open)
			const FS47MapOpening& O = Ops[Sp.Opening];
			const FString OKind = O.Kind.IsEmpty() ? FString(TEXT("gate")) : O.Kind.ToLower();
			const double Mid = (Sp.S0 + Sp.S1) * .5, Wd = Sp.S1 - Sp.S0;
			FVector2D T; const FVector2D P = At2(Mid, &T);
			const FVector2D D = (B - A).Size() > 1e-6 ? (B - A).GetSafeNormal() : T, N(-D.Y, D.X);
			const double Y = Foot(Mid);
			FS47PlanDoor Dr; Dr.Id = Plan.WalkId(W.Id); Dr.Owner = W.Id; Dr.Kind = OKind; Dr.At = P; Dr.Out = N; Dr.Y = Y; Dr.Width = Wd; Dr.bExterior = true;
			if (OKind == TEXT("gate"))
			{
				++Gates;
				Dr.ColliderId = Plan.WalkId(W.Id);
				for (const FBox2D& Bx : S47TownKit::Strips(A, B, FMath::Max(K.Thick, .15)))
				{
					FS47PlanBox C; C.Id = Dr.ColliderId; C.Owner = W.Id;
					C.MinX = Bx.Min.X; C.MaxX = Bx.Max.X; C.MinZ = Bx.Min.Y; C.MaxZ = Bx.Max.Y; C.MinY = Y - 2; C.MaxY = Y + H - .1;
					C.bEnabled = false;   // the gate stands open (an escape route) until something shuts it (S47TownKit::SetOpen)
					Plan.AddCollider(C);
				}
				if (Draw)
				{
					const double LeafH = K.bSolid ? FMath::Max(H - .15, .9) : FMath::Min(H, 1.4);
					S47TownKit::FKitLeaf Lf; Lf.DoorId = Dr.Id;
					Lf.Box = Box(A + D * .03, B - D * .03, Y + .05, Y + LeafH, .05, K.bSolid ? 0x6b5640 : K.PostColour, K.Id == TEXT("wire") ? TEXT("WireGate") : TEXT("GateLeaf"));
					Lf.Hinge = FVector(A.X + D.X * .03, Y, A.Y + D.Y * .03); Lf.OpenDir = N;
					Draw->Leaves.Add(Lf);
				}
			}
			else
			{
				++Gaps;
				if (OKind == TEXT("breach") && Draw)
					for (int32 R = 0; R < 3; ++R)
					{
						// fallen blocks in the breach (walked over: not solid, no collider)
						const uint32 Sd = S47TownKit::Seed(W.Id, 9000u + uint32(Sp.Opening * 8 + R));
						const FVector2D Q = P + D * ((double(Sd % 7) - 3) * .12 * Wd / 2) + N * ((double((Sd >> 4) % 5) - 2) * .15);
						const double Sz = .2 + ((Sd >> 8) % 4) * .06;
						FKitBox Rb = Box(Q - D * Sz * .5, Q + D * Sz * .5, Foot(Mid) - .05, Foot(Mid) + Sz * .6, Sz, S47TownKit::Shade(K.Colour, Sd), TEXT("Rubble"));
						Rb.Dir = FVector2D(FMath::Cos(Sd * .001), FMath::Sin(Sd * .001)); Rb.bSolid = false; Draw->Add(Rb);
					}
			}
			Plan.AddDoor(Dr);
			// the opening's walk zone, 1.5 m out to each side, and its link: a way through the wall, a possible escape route
			for (const FBox2D& Bx : S47TownKit::Strips(A, B, K.Thick + 3.0))
			{
				FS47PlanBox Z; Z.Id = Plan.WalkId(W.Id); Z.Owner = W.Id;
				Z.MinX = Bx.Min.X; Z.MaxX = Bx.Max.X; Z.MinZ = Bx.Min.Y; Z.MaxZ = Bx.Max.Y; Z.MinY = Y - 2; Z.MaxY = Y + 3;
				Plan.AddZone(Z);
			}
			FS47PlanLink Lk; Lk.From = W.Id; Lk.To = W.On.IsEmpty() ? FString(TEXT("ground")) : W.On; Lk.Via = Dr.Id;
			Plan.AddLink(Lk);
			// hide: tight beside the opening behind the solid wall (not behind a fence one sees through)
			if (K.bSolid)
			{
				FS47PlanHide Hd; Hd.Id = Plan.WalkId(W.Id); Hd.Owner = W.Id; Hd.Kind = TEXT("gate");
				const FVector2D Q = B + D * .6 - N * (K.Thick * .5 + .45);
				Hd.Pos = FVector(Q.X, Foot(W.bClosed ? Sp.S1 + .6 : FMath::Min(Sp.S1 + .6, L)), Q.Y);
				Plan.AddHide(Hd);
			}
		}
		// hides in the sharp corners of a solid wall (the inside of the bend)
		if (K.bSolid)
		{
			const int32 NP = Line.Num();
			for (int32 I = 0; I < NP; ++I)
			{
				const bool bRingEnd = W.bClosed && (I == 0 || I == NP - 1);
				if (I == NP - 1 && W.bClosed) continue;   // the ring's closing point is its first
				if (!bRingEnd && (I == 0 || I == NP - 1)) continue;
				const FVector2D Prev = I == 0 ? Line[NP - 2] : Line[I - 1], Next = Line[I + 1];
				const FVector2D D1 = (Line[I] - Prev).GetSafeNormal(), D2 = (Next - Line[I]).GetSafeNormal();
				if (FVector2D::DotProduct(D1, D2) > .5) continue;   // turns less than 60 degrees
				const FVector2D Bis = (D2 - D1).GetSafeNormal();
				if (Bis.IsNearlyZero()) continue;
				FS47PlanHide Hd; Hd.Id = Plan.WalkId(W.Id); Hd.Owner = W.Id; Hd.Kind = TEXT("wall_corner");
				const FVector2D Q = Line[I] + Bis * (K.Thick * .5 + .6);
				Hd.Pos = FVector(Q.X, Foot(S[I]), Q.Y);
				Plan.AddHide(Hd);
			}
		}
		Plan.Note(FString::Printf(TEXT("walls: %s (%s) %.1f m, %d modules, %d gates, %d gaps"), *W.Id, *K.Id, L, ModuleCount, Gates, Gaps));
		return true;
	}

	int32 DressWall(const FS47TownPlan& Plan, const FS47MapWall& W, S47TownKit::FKitDraw& Draw, int32 From, int32 LeafFrom)
	{
		using namespace S47TownKit;
		const FS47MapStyle* St = Plan.Style(TEXT("walls"), W.Kind);
		const FKitSurface Body = SurfaceOf(St, TEXT("surface"));
		FKitSurface Trim = SurfaceOf(St, TEXT("trim_surface"));
		if (!Trim.IsSet()) Trim = SurfaceOf(Plan.Style(TEXT("walls"), TEXT("gate")), TEXT("surface"));
		if (!Body.IsSet() && !Trim.IsSet()) return 0;
		const FKind K = Kind(Plan, W.Kind);
		// the splash band from the wall's own foot: its level, else the lowest ground under its points
		double Foot = TNumericLimits<double>::Max();
		for (const FS47MapPt& P : W.Points)
		{
			double Y = !W.On.IsEmpty() ? Plan.OnY(W.On, P.X, P.Z) : (P.bHasY ? P.Y : Plan.GroundY(P.X, P.Z));
			if (!FMath::IsFinite(Y)) Y = Plan.GroundY(P.X, P.Z);
			Foot = FMath::Min(Foot, Y);
		}
		if (!FMath::IsFinite(Foot) || Foot > 1e8) Foot = 0;
		int32 N = 0;
		if (K.bSolid)
		{
			// one tint for the whole wall (a little apart per id); the courses' own shades would read as patches on a textured wall
			N += Dress(Draw.Boxes, From, { TEXT("AdobeWall"), TEXT("StoneWall") }, Body, Foot, IdTint(K.Colour, W.Id), true);
			N += Dress(Draw.Boxes, From, { TEXT("AdobeCap"), TEXT("StoneCap"), TEXT("Rubble") }, Body, Foot, IdTint(K.CapColour, W.Id), true);
		}
		else if (K.Id == TEXT("picket"))
			N += Dress(Draw.Boxes, From, { TEXT("Picket"), TEXT("PicketRail"), TEXT("PicketPost") }, Body.IsSet() ? Body : Trim, Foot);
		// a gate's leaf: the wall's wood (a picket's own, an adobe or stone wall's plank gate)
		const FKitSurface Leaf = K.Id == TEXT("picket") && Body.IsSet() ? Body : Trim;
		if (Leaf.IsSet())
			for (int32 I = FMath::Max(LeafFrom, 0); I < Draw.Leaves.Num(); ++I)
			{
				FKitBox& B = Draw.Leaves[I].Box;
				if (B.Module != FName(TEXT("GateLeaf"))) continue;
				B.Surface = Leaf.Path; B.SurfaceMean = Leaf.Mean; B.FootY = Foot; ++N;
			}
		return N;
	}

	bool Run(FS47TownPlan& Plan, AS47Web* Web)
	{
		S47TownKit::FKitDraw Draw;
		bool bOk = true;
		int32 Dressed = 0;
		for (const FS47MapWall& W : Plan.Map.Walls)
		{
			const int32 From = Draw.Boxes.Num(), LeafFrom = Draw.Leaves.Num();
			bOk &= BuildWall(Plan, W, &Draw);
			Dressed += DressWall(Plan, W, Draw, From, LeafFrom);
		}
		const int32 N = S47TownKit::Draw(Web, Plan, TEXT("walls"), Draw);
		if (Dressed) UE_LOG(LogS47TownWalls, Display, TEXT("S47 TOWNMAP: %s walls: %d parts wear their style's surface"), *Plan.Map.Place, Dressed);
		UE_LOG(LogS47TownWalls, Display, TEXT("S47 TOWNMAP: %s walls: %d walls, %d parts and %d leaves planned, %d drawn%s"), *Plan.Map.Place, Plan.Map.Walls.Num(),
			Draw.Boxes.Num(), Draw.Leaves.Num(), N, bOk ? TEXT("") : TEXT(" (FAIL: see above)"));
		return bOk;
	}

	bool SelfTest(TArray<FString>& Lines)
	{
		bool bOk = true;
		const auto Check = [&Lines, &bOk](bool bPass, const FString& What) { Lines.Add(FString::Printf(TEXT("%s townwalls: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bPass; };
		const auto Covers = [](const TArray<FSpan>& Sp, double L)
		{
			if (Sp.IsEmpty() || FMath::Abs(Sp[0].S0) > 1e-9 || FMath::Abs(Sp.Last().S1 - L) > 1e-9) return false;
			for (int32 I = 0; I < Sp.Num(); ++I) { if (Sp[I].S1 - Sp[I].S0 < S47TownWallsLocal::MinSpan - 1e-9) return false; if (I && FMath::Abs(Sp[I].S0 - Sp[I - 1].S1) > 1e-9) return false; }
			return true;
		};
		const auto Op = [](double At, double W, const TCHAR* K = TEXT("gate")) { FS47MapOpening O; O.At = At; O.Width = W; O.Kind = K; return O; };
		{
			TArray<FString> Wn;
			const TArray<FSpan> Sp = Split(20, { 0, 8, 20 }, { Op(12, 1.2) }, &Wn);
			const bool bShape = Sp.Num() == 4 && FMath::IsNearlyEqual(Sp[0].S1, 8.) && FMath::IsNearlyEqual(Sp[1].S1, 11.4) && Sp[2].Opening == 0
				&& FMath::IsNearlyEqual(Sp[2].S0, 11.4) && FMath::IsNearlyEqual(Sp[2].S1, 12.6) && Sp[3].Opening < 0;
			Check(bShape && Covers(Sp, 20) && Wn.IsEmpty(), FString::Printf(TEXT("a 20 m wall turned at 8 m with a 1.2 m gate at 12 m: 4 spans [0,8] [8,11.4] gate [11.4,12.6] [12.6,20] (got %d)"), Sp.Num()));
		}
		{
			TArray<FString> Wn;
			const TArray<FSpan> Sp = Split(20, { 0, 20 }, { Op(12, 1.2), Op(25, 1), Op(12.5, 1), Op(5, .2) }, &Wn);
			int32 Open = 0; for (const FSpan& S : Sp) Open += S.Opening >= 0;
			Check(Open == 1 && Wn.Num() == 3 && Covers(Sp, 20), FString::Printf(TEXT("off the wall, overlapping and too narrow openings are left out and named (%d warnings, %d openings)"), Wn.Num(), Open));
		}
		{
			const TArray<FSpan> Sp = Split(20, { 0, 20 }, { Op(19.8, 1.2), Op(.1, 1.0, TEXT("gap")) });
			Check(Covers(Sp, 20) && Sp.Num() == 3 && Sp[0].Opening == 1 && FMath::IsNearlyEqual(Sp[0].S1, .6) && Sp.Last().Opening == 0 && FMath::IsNearlyEqual(Sp.Last().S0, 19.2),
				TEXT("openings at the wall's ends are clamped to it ([0,0.6] and [19.2,20])"));
		}
		{
			const TArray<FSpan> Sp = Split(20, { 0, 11.38, 20 }, { Op(12, 1.2) });
			Check(Covers(Sp, 20) && Sp.Num() == 3, TEXT("a corner 2 cm before an opening makes no sliver: the spans stay over 5 cm and cover the wall"));
		}
		{
			const TArray<FSpan> Sp = Split(10, { 0, 10 }, {});
			Check(Sp.Num() == 1 && Covers(Sp, 10), TEXT("a straight wall without openings is one span"));
		}
		{
			const TArray<double> A = Modules(0, 8, 2), B = Modules(8, 11.4, 2), C = Modules(0, .5, 2);
			Check(A.Num() == 5 && FMath::IsNearlyEqual(A[1], 2.) && B.Num() == 3 && FMath::IsNearlyEqual(B[1], 9.7) && C.Num() == 2 && C.Last() == .5,
				TEXT("modules: 8 m in four of 2 m, 3.4 m in two of 1.7 m, 0.5 m in one"));
		}
		{
			const TArray<FBox2D> Sq = S47TownKit::Strips(FVector2D(0, 0), FVector2D(10, 0), .4);
			const TArray<FBox2D> Dg = S47TownKit::Strips(FVector2D(0, 0), FVector2D(3, 3), .3);
			bool bMid = false; for (const FBox2D& B : Dg) bMid |= B.IsInside(FVector2D(1.5, 1.5));
			Check(Sq.Num() == 1 && FMath::IsNearlyEqual(Sq[0].Min.Y, -.2) && FMath::IsNearlyEqual(Sq[0].Max.X, 10.) && Dg.Num() == 3 && bMid,
				TEXT("walk strips: one exact box along x, three 1.5 m strips on a diagonal that cover it"));
		}
		{
			// a yard wall on a slope (test ground: y = 0.1 x), corner at (10, 0), a gate at 4 m and a gap at 13 m
			FS47TownPlan Plan; Plan.Map.Place = TEXT("selftest"); Plan.TestGround = [](double X, double) { return .1 * X; };
			FS47MapWall W; W.Id = TEXT("w_test"); W.Kind = TEXT("adobe"); W.Height = 1.6;
			for (const FVector2D& P : { FVector2D(0, 0), FVector2D(10, 0), FVector2D(10, 6) }) { FS47MapPt Q; Q.X = P.X; Q.Z = P.Y; W.Points.Add(Q); }
			W.Openings = { Op(4, 1.2), Op(13, 1.0, TEXT("gap")) };
			S47TownKit::FKitDraw D;
			const bool bBuilt = BuildWall(Plan, W, &D);
			const FS47PlanDoor* Gate = Plan.Doors.FindByPredicate([](const FS47PlanDoor& X) { return X.Kind == TEXT("gate"); });
			const FS47PlanDoor* Gap = Plan.Doors.FindByPredicate([](const FS47PlanDoor& X) { return X.Kind == TEXT("gap"); });
			Check(bBuilt && Plan.Fails.IsEmpty() && Plan.Doors.Num() == 2 && Gate && Gap && !Gate->ColliderId.IsEmpty() && Gap->ColliderId.IsEmpty() && Plan.Links.Num() == 2,
				FString::Printf(TEXT("the wall stands: 2 openings as plan doors (the gate with a collider, the gap without) and 2 links (%d doors, %d fails)"), Plan.Doors.Num(), Plan.Fails.Num()));
			const auto Held = [&Plan](double X, double Z) { for (const FS47PlanBox& C : Plan.Colliders) if (C.bEnabled && X >= C.MinX && X <= C.MaxX && Z >= C.MinZ && Z <= C.MaxZ) return true; return false; };
			Check(Held(2, 0) && Held(10, 5) && Held(10, 0) && !Held(4, 0) && !Held(10, 3),
				TEXT("colliders hold the runs and the corner; the open gate (4, 0) and the gap (10, 3) let one through"));
			bool bIds = true; for (const FS47PlanBox& C : Plan.Colliders) bIds &= C.Id.Contains(W.Id) && C.Owner == W.Id;
			Check(bIds && Plan.Colliders.Num() >= 3, FString::Printf(TEXT("every collider carries the wall's id (%d colliders)"), Plan.Colliders.Num()));
			bool bFoot = true; int32 Walls = 0;
			for (const S47TownKit::FKitBox& B : D.Boxes)
			{
				if (B.Module != FName(TEXT("AdobeWall"))) continue;
				++Walls;
				const FVector2D M(B.Mid.X, B.Mid.Z), A = M - B.Dir * B.Size.X * .5, E = M + B.Dir * B.Size.X * .5;
				const double G0 = .1 * A.X, G1 = .1 * E.X, Bot = B.Mid.Y - B.Size.Y * .5, Top = B.Mid.Y + B.Size.Y * .5;
				bFoot &= Bot <= FMath::Min(G0, G1) + .05 && Top >= FMath::Max(G0, G1) + 1.6 - .05;
			}
			Check(bFoot && Walls > 0, FString::Printf(TEXT("every adobe module stands in the ground at its low end and is 1.6 m over its high end (%d modules)"), Walls));
			int32 Corners = 0; for (const FS47PlanHide& H : Plan.Hides) Corners += H.Kind == TEXT("wall_corner");
			Check(Corners == 1 && D.Leaves.Num() == 1, FString::Printf(TEXT("one corner hide and one gate leaf (%d, %d)"), Corners, D.Leaves.Num()));
			const FString GateId = Gate ? Gate->Id : FString(), GapId = Gap ? Gap->Id : FString();
			const bool bShut = S47TownKit::SetOpen(Plan, nullptr, GateId, false) && !S47TownKit::IsOpen(Plan, GateId) && Held(4, 0);
			const bool bOpen = S47TownKit::SetOpen(Plan, nullptr, GateId, true) && S47TownKit::IsOpen(Plan, GateId) && !Held(4, 0);
			const bool bGap = !GapId.IsEmpty() && !S47TownKit::SetOpen(Plan, nullptr, GapId, false) && S47TownKit::IsOpen(Plan, GapId);
			Check(bShut && bOpen && bGap, TEXT("the gate shuts and opens by its door state (its collider); the gap cannot be shut"));
			FS47TownPlan Again; Again.Map.Place = TEXT("selftest"); Again.TestGround = Plan.TestGround;
			S47TownKit::FKitDraw D2; BuildWall(Again, W, &D2);
			bool bSame = D2.Boxes.Num() == D.Boxes.Num();
			for (int32 I = 0; bSame && I < D.Boxes.Num(); ++I) bSame &= D.Boxes[I].Colour == D2.Boxes[I].Colour && D.Boxes[I].Mid.Equals(D2.Boxes[I].Mid, 1e-9);
			Check(bSame, TEXT("the same wall builds the same parts and wear again (fixed seed per id)"));
		}
		{
			FS47TownPlan Plan; Plan.Map.Place = TEXT("selftest"); Plan.TestGround = [](double, double) { return 0.; };
			FS47MapWall W; W.Id = TEXT("w_ring"); W.Kind = TEXT("picket"); W.Height = 1.0; W.bClosed = true;
			for (const FVector2D& P : { FVector2D(0, 0), FVector2D(6, 0), FVector2D(6, 4), FVector2D(0, 4) }) { FS47MapPt Q; Q.X = P.X; Q.Z = P.Y; W.Points.Add(Q); }
			W.Openings = { Op(-1, 1.0) };   // round the ring: 19 m along it
			S47TownKit::FKitDraw D;
			const bool bBuilt = BuildWall(Plan, W, &D);
			int32 Pickets = 0; for (const S47TownKit::FKitBox& B : D.Boxes) Pickets += B.Module == FName(TEXT("Picket"));
			Check(bBuilt && Plan.Doors.Num() == 1 && FMath::IsNearlyEqual(Plan.Doors[0].At.X, 0.) && FMath::IsNearlyEqual(Plan.Doors[0].At.Y, 1.) && Pickets > 100 && Plan.Hides.IsEmpty(),
				FString::Printf(TEXT("a picket ring: its gate taken round the ring (at 0, 1), %d pickets, no hides behind a fence one sees through"), Pickets));
			// a gate on the ring's seam (at 0, the first point, or just under L) keeps its whole width: the ring is not cut there
			for (const double At : { 0., 19.9 })
			{
				FS47TownPlan Ps; Ps.Map.Place = TEXT("selftest"); Ps.TestGround = Plan.TestGround;
				FS47MapWall Ws = W; Ws.Id = TEXT("w_seam"); Ws.Kind = TEXT("adobe"); Ws.Openings = { Op(At, 1.2) };
				const bool bSeamBuilt = BuildWall(Ps, Ws, nullptr);
				const bool bWide = Ps.Doors.Num() == 1 && FMath::IsNearlyEqual(Ps.Doors[0].Width, 1.2, 1e-6) && Ps.Fails.IsEmpty();
				const FVector2D Want = At == 0. ? FVector2D(0, 0) : FVector2D(0, .1);
				Check(bSeamBuilt && bWide && Ps.Doors[0].At.Equals(Want, 1e-6),
					FString::Printf(TEXT("a 1.2 m gate at %.1f m on a 20 m ring's seam stays 1.2 m wide (got %.2f m, %d fails)"), At, Ps.Doors.Num() ? Ps.Doors[0].Width : 0., Ps.Fails.Num()));
			}
			// PCG-LOOK-20261123: a style's surface (the short path made whole, the farm stucco's mean known), dressing and the id's tint
			{
				FS47MapStyle Sty; Sty.Id = TEXT("adobe"); Sty.Group = TEXT("walls");
				Sty.Str.Add(TEXT("surface"), TEXT("/Game/FarmBuildings/Materials/M_Farm_WorldStucco"));
				const S47TownKit::FKitSurface Sf = S47TownKit::SurfaceOf(&Sty, TEXT("surface")), None = S47TownKit::SurfaceOf(&Sty, TEXT("trim_surface"));
				const bool bOn = S47TownKitLocal::CvSurfaces.GetValueOnAnyThread() != 0;
				const bool bPath = !bOn || (Sf.Path == TEXT("/Game/FarmBuildings/Materials/M_Farm_WorldStucco.M_Farm_WorldStucco") && Sf.Mean == 0xa48b71);
				TArray<S47TownKit::FKitBox> Bx; Bx.SetNum(3); Bx[0].Module = TEXT("AdobeWall"); Bx[1].Module = TEXT("Glass"); Bx[2].Module = TEXT("AdobeWall");
				const int32 Nd = S47TownKit::Dress(Bx, 1, { TEXT("AdobeWall") }, Sf, 2.5, 0x123456, true);
				const bool bDress = !bOn || (Nd == 1 && Bx[0].Surface.IsEmpty() && Bx[1].Surface.IsEmpty() && Bx[2].Surface == Sf.Path && Bx[2].Colour == 0x123456 && FMath::IsNearlyEqual(Bx[2].FootY, 2.5));
				const uint32 T1 = S47TownKit::IdTint(0xb48a64, TEXT("b_church")), T2 = S47TownKit::IdTint(0xb48a64, TEXT("b_church"));
				const double R = double((T1 >> 16) & 0xff) / double(0xb4), Bl = double(T1 & 0xff) / double(0x64);
				Check(bPath && bDress && !None.IsSet() && T1 == T2 && R > .89 && R < 1.11 && Bl > .85 && Bl < 1.15,
					FString::Printf(TEXT("surfaces: a style's material path made whole with its mean, only the named modules from the given index dressed, one fixed tint per id within 11 %% red, 15 %% blue (%s)"), bOn ? TEXT("on") : TEXT("s47.townmap.Surfaces 0: not set")));
			}
			const FKind Wk = Kind(Plan, TEXT("wire")), Uk = Kind(Plan, TEXT("nonsense"));
			Check(Wk.bSeeThrough && !Wk.bSolid && FMath::IsNearlyEqual(Wk.Module, 3.) && Uk.Id == TEXT("adobe"), TEXT("kinds without styles.json: wire 3 m and see-through, an unknown kind stands as adobe"));
		}
		return bOk;
	}
}

namespace
{
	const S47TownMap::FRegistrar GWallsTool(S47TownMap::Walls, TEXT("walls"), [](FS47TownPlan& Plan, AS47Web* Web) { return S47TownWalls::Run(Plan, Web); });

	FAutoConsoleCommand GWallsSelfTest(TEXT("s47.townmap.SelfTestWalls"), TEXT("PCG-CALICHE-20261123: the walls tool's self-test (segmentation, modules, a wall on a slope)."),
		FConsoleCommandDelegate::CreateLambda([]
		{
			TArray<FString> Lines;
			const bool bOk = S47TownWalls::SelfTest(Lines);
			for (const FString& L : Lines) UE_LOG(LogS47TownWalls, Display, TEXT("S47 TOWNMAP SELFTEST %s"), *L);
			UE_LOG(LogS47TownWalls, Display, TEXT("S47 TOWNMAP SELFTEST townwalls: %s (%d lines)"), bOk ? TEXT("ALL PASS") : TEXT("FAILED"), Lines.Num());
		}));
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47TownWallsTest, "S47.TownMap.Walls", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FS47TownWallsTest::RunTest(const FString&)
{
	TArray<FString> Lines;
	const bool bOk = S47TownWalls::SelfTest(Lines);
	for (const FString& L : Lines) { if (L.StartsWith(TEXT("FAIL"))) AddError(L); else AddInfo(L); }
	return bOk;
}
#endif
