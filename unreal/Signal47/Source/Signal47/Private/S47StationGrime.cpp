#include "S47StationGrime.h"
#include "S47CountyMap.h"
#include "S47OneStation.h"

#include "CollisionQueryParams.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectGlobals.h"

#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47StationGrime, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47StationGrimeLocal
{
	using S47StationGrime::EKind;
	using S47StationGrime::EFace;
	using S47StationGrime::FSpot;
	using S47StationGrime::FKindLook;

	FString FilePath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("gas_grime.json"); }
	const FString& StationId() { static const FString Id(TEXT("gasStation")); return Id; }

	// The look plan's master (s47.look.GasPhoto): whichever module declares it first owns it; found, or registered once, at run time.
	IConsoleVariable* Master()
	{
		static IConsoleVariable* Found = nullptr;
		if (!Found)
		{
			Found = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.GasPhoto"));
			if (!Found) Found = IConsoleManager::Get().RegisterConsoleVariable(TEXT("s47.look.GasPhoto"), 1.f,
				TEXT("GAS-PHOTO-20261207 (LOOK-PLAN): the Caliche gas station and shop toward a real 1986 photograph, every item's master, 0..1; 0: exactly d312."), ECVF_Default);
		}
		return Found;
	}
	TAutoConsoleVariable<float> CvGrime(TEXT("s47.look.GasPhoto.Grime"), 1.f,
		TEXT("GAS-PHOTO L-10: wear and grime with a cause at the Caliche gas station (traffic lanes to the till and the cooler, the door's threshold, dust at the skirting and the gondolas' feet, the panelling's foot, scuffs on the counter's plinth, a water stain at the ceiling vent; oil at the pumps and the yard hopper, tyre darkening in the pump lanes), decals over the existing surfaces, Config/Props/gas_grime.json; 0..1 times s47.look.GasPhoto, live; 0: hidden (none made while 0 from the start: exactly d314)."));
	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }

	// The materials: the FAB pack's surface decal (Licensed, always cooked; S47HiveMark::GroundFxDecal) and the EastWing photo pass's
	// three grime decals (in Git, /Game/EastWing always cooked; FS47EastWing::Grime).
	const TCHAR* FabPath = TEXT("/Game/Licensed/Fab20261123/Surfaces/M_Fab1123_SurfaceDecal.M_Fab1123_SurfaceDecal");
	const TCHAR* DustPath = TEXT("/Game/EastWing/Decals/M_EW_FloorEdgeDust.M_EW_FloorEdgeDust");
	const TCHAR* BasePath = TEXT("/Game/EastWing/Decals/M_EW_GrimeWallBase.M_EW_GrimeWallBase");
	const TCHAR* ScuffPath = TEXT("/Game/EastWing/Decals/M_EW_GrimeScuff.M_EW_GrimeScuff");
	// Fab1123's parameters (as S47FarmSite::LayGroundFx sets them); the log lists which this build's material has
	const TCHAR* FabScalars[] = { TEXT("Opacity"), TEXT("SpanM"), TEXT("Turn"), TEXT("Fade"), TEXT("Tear"), TEXT("TearSpan"), TEXT("AOStrength"), TEXT("NormalStrength"), TEXT("RoughnessScale"), TEXT("RoughnessAdd") };
	const TCHAR* FabVectors[] = { TEXT("Tint"), TEXT("Origin"), TEXT("Region") };
	const TCHAR* FabTextures[] = { TEXT("BaseColor"), TEXT("Normal"), TEXT("ORH") };
	constexpr int32 MapSize = 128;
	constexpr uint32 MapSeed = 0x47A10u;
	constexpr int32 SortOrder = -5; // under every other decal (the Night Shift's spill, the farm's marks)

	UMaterialInterface* LoadDecal(const TCHAR* Path)
	{
		UMaterialInterface* Mi = LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		const UMaterial* Root = Mi ? Mi->GetMaterial() : nullptr;
		return Root && Root->MaterialDomain == MD_DeferredDecal ? Mi : nullptr;
	}
	UTexture2D* MakeMap(int32 N, const TArray<FColor>& Px, bool bSrgb, bool bWrap)
	{
		if (N <= 0 || Px.Num() < N * N) return nullptr;
		UTexture2D* T = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8);
		if (!T || !T->GetPlatformData() || T->GetPlatformData()->Mips.Num() == 0) return nullptr;
		T->SRGB = bSrgb;
		T->AddressX = T->AddressY = bWrap ? TA_Wrap : TA_Clamp;
		T->Filter = TF_Bilinear;
		void* Data = T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Data, Px.GetData(), N * N * sizeof(FColor));
		T->GetPlatformData()->Mips[0].BulkData.Unlock();
		T->UpdateResource();
		return T;
	}

	FVector2D Dir(EFace F)
	{
		switch (F)
		{
		case EFace::PosX: return FVector2D(1, 0);
		case EFace::NegX: return FVector2D(-1, 0);
		case EFace::PosZ: return FVector2D(0, 1);
		case EFace::NegZ: return FVector2D(0, -1);
		case EFace::Count: break;
		}
		return FVector2D(1, 0);
	}
	double Yaw(EFace F)
	{
		switch (F)
		{
		case EFace::PosX: return 0;
		case EFace::NegX: return 180;
		case EFace::PosZ: return 90;
		case EFace::NegZ: return -90;
		case EFace::Count: break;
		}
		return 0;
	}
	double TearOf(const FSpot& S, const FKindLook& L) { return S47StationGrime::IsFab(S.Kind) ? FMath::Max(0.0, L.Tear) * FMath::Min(S.R.X, S.R.Y) : 0.0; }
	double FadeOf(const FSpot& S, const FKindLook& L) { return FMath::Max(0.0, L.Fade) * FMath::Min(S.R.X, S.R.Y); }
	// the box's half depth (m): shallow where the surface was found (a customer's shoe, a carried box stay out of it)
	double DepthOf(const FSpot& S, bool bSnapped)
	{
		if (S.Kind == EKind::Dust) return .06;
		if (S.Kind == EKind::WallBase || S.Kind == EKind::Scuff) return .04;
		const double Shallow = S.Kind == EKind::Water ? .12 : S.bOutside ? .15 : .10;
		return bSnapped ? Shallow : FMath::Max(Shallow, S.Window);
	}

	bool In(double V, double Lo, double Hi) { return FMath::IsFinite(V) && V >= Lo && V <= Hi; }
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Default) { double D; return O->TryGetNumberField(K, D) && FMath::IsFinite(D) ? D : Default; }
	bool Pair(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector2D& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || !A || A->Num() != 2) return false;
		const FVector2D V((*A)[0]->AsNumber(), (*A)[1]->AsNumber());
		if (V.ContainsNaN()) return false;
		Out = V;
		return true;
	}
	void Colour(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FLinearColor& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || !A || A->Num() != 3) return;
		const FLinearColor C(float((*A)[0]->AsNumber()), float((*A)[1]->AsNumber()), float((*A)[2]->AsNumber()), 1.f);
		if (FMath::IsFinite(C.R) && FMath::IsFinite(C.G) && FMath::IsFinite(C.B)) Out = C;
	}
	bool KindOf(const FString& Name, EKind& Out)
	{
		for (int32 I = 0; I < int32(EKind::Count); ++I)
			if (Name.Equals(S47StationGrime::KindName(EKind(I)), ESearchCase::IgnoreCase)) { Out = EKind(I); return true; }
		return false;
	}
	bool FaceOf(const FString& Name, EFace& Out)
	{
		for (int32 I = 0; I < int32(EFace::Count); ++I)
			if (Name.Equals(S47StationGrime::FaceName(EFace(I)), ESearchCase::IgnoreCase)) { Out = EFace(I); return true; }
		return false;
	}

	// The periodic value noise of the grime maps: a lattice of Cells per tile, wrapped, smoothstepped
	float Lattice(int32 X, int32 Y, uint32 Seed)
	{
		uint32 H = uint32(X) * 0x8da6b343u ^ uint32(Y) * 0xd8163841u ^ Seed * 0xcb1ab31fu;
		H ^= H >> 13; H *= 0x5bd1e995u; H ^= H >> 15;
		return float(H & 0xffffffu) / float(0xffffffu);
	}
	float Noise(float U, float V, int32 Cells, uint32 Seed)
	{
		const float X = U * Cells, Y = V * Cells;
		const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
		const float Fx = X - X0, Fy = Y - Y0;
		const float Sx = Fx * Fx * (3.f - 2.f * Fx), Sy = Fy * Fy * (3.f - 2.f * Fy);
		auto At = [Cells, Seed](int32 Ix, int32 Iy) { return Lattice(((Ix % Cells) + Cells) % Cells, ((Iy % Cells) + Cells) % Cells, Seed); };
		const float A = FMath::Lerp(At(X0, Y0), At(X0 + 1, Y0), Sx);
		const float B = FMath::Lerp(At(X0, Y0 + 1), At(X0 + 1, Y0 + 1), Sx);
		return FMath::Lerp(A, B, Sy);
	}

	// What a build made: each decal, its instance and its own opacity (times the strength when shown)
	struct FMade
	{
		TWeakObjectPtr<UDecalComponent> Decal;
		TWeakObjectPtr<UMaterialInstanceDynamic> Mid;
		double Opacity = 1;
		bool bOpacity = false; // the material has an Opacity parameter (else shown and hidden only)
	};
	struct FState
	{
		TWeakObjectPtr<AS47Web> Web;
		TWeakObjectPtr<UStaticMeshComponent> Station;
		int32 Mode = 0;        // 0 neither, 1 Freeform, 2 the Night Shift
		bool bBuilt = false;
		double Applied = -1;
		TArray<FMade> Made;
		TWeakObjectPtr<UTexture2D> Colour, Orh, Flat;
		FLinearColor MeanColour = FLinearColor::White;
		double MeanAO = 1;
	};
	FState& State() { static FState S; return S; }

	// A surface along a trace: the first visible hit facing WantNormal (within about 30 degrees), not a pawn; others passed through
	bool Surface(UWorld* World, const AActor* Ignore, const FVector& From, const FVector& To, const FVector& WantNormal, FHitResult& Hit)
	{
		if (!World) return false;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47StationGrime), true, Ignore);
		for (int32 I = 0; I < 8; ++I)
		{
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return false;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C) return false;
			const AActor* A = Hit.GetActor();
			const bool bPawn = A && A->IsA<APawn>();
			if (!bPawn && !Hit.bStartPenetrating && C->IsVisible() && !C->bHiddenInGame && FVector::DotProduct(Hit.ImpactNormal, WantNormal) > .85) return true;
			Q.AddIgnoredComponent(C);
		}
		return false;
	}

	void TearDown(FState& S, const TCHAR* Why)
	{
		int32 N = 0;
		for (FMade& D : S.Made)
			if (UDecalComponent* C = D.Decal.Get()) { C->DestroyComponent(); ++N; }
		if (S.bBuilt && N > 0) UE_LOG(LogS47StationGrime, Display, TEXT("S47 grime: %d decals torn down (%s)"), N, Why);
		S.Made.Reset();
		S.bBuilt = false;
		S.Applied = -1;
	}
}
namespace S47SGrL = S47StationGrimeLocal;

const TCHAR* S47StationGrime::KindName(EKind K)
{
	switch (K)
	{
	case EKind::Traffic: return TEXT("traffic");
	case EKind::Threshold: return TEXT("threshold");
	case EKind::Sand: return TEXT("sand");
	case EKind::Oil: return TEXT("oil");
	case EKind::Tyre: return TEXT("tyre");
	case EKind::Water: return TEXT("water");
	case EKind::Dust: return TEXT("dust");
	case EKind::WallBase: return TEXT("wallbase");
	case EKind::Scuff: return TEXT("scuff");
	case EKind::Count: break;
	}
	return TEXT("none");
}

const TCHAR* S47StationGrime::FaceName(EFace F)
{
	switch (F)
	{
	case EFace::PosX: return TEXT("+x");
	case EFace::NegX: return TEXT("-x");
	case EFace::PosZ: return TEXT("+z");
	case EFace::NegZ: return TEXT("-z");
	case EFace::Count: break;
	}
	return TEXT("none");
}

bool S47StationGrime::IsFab(EKind K)
{
	switch (K)
	{
	case EKind::Traffic: case EKind::Threshold: case EKind::Sand: case EKind::Oil: case EKind::Tyre: case EKind::Water: return true;
	case EKind::Dust: case EKind::WallBase: case EKind::Scuff: case EKind::Count: return false;
	}
	return false;
}

bool S47StationGrime::IsWall(EKind K)
{
	switch (K)
	{
	case EKind::Dust: case EKind::WallBase: case EKind::Scuff: return true;
	case EKind::Traffic: case EKind::Threshold: case EKind::Sand: case EKind::Oil: case EKind::Tyre: case EKind::Water: case EKind::Count: return false;
	}
	return false;
}

S47StationGrime::FConfig S47StationGrime::FConfig::Defaults()
{
	// The file's values (Config/Props/gas_grime.json), placed from the station's own layout: town.json's gasStation walking blocks
	// (the shop's walls, counter, gondolas, cooler, the pump island), S47MidnightStation's marks and yard hopper, the capture views.
	FConfig C;
	auto Set = [&C](EKind K, const FLinearColor& Col, double Op, double RoughScale, double RoughAdd, double Fade, double Tear, double Span)
	{
		FKindLook& L = C.Kinds[int32(K)];
		L.Colour = Col; L.Opacity = Op; L.RoughScale = RoughScale; L.RoughAdd = RoughAdd; L.Fade = Fade; L.Tear = Tear; L.SpanM = Span;
	};
		Set(EKind::Traffic, FLinearColor(0.045f, 0.04f, 0.032f), 1, 1, 0.12, 0.45, 0.22, 1.6);
		Set(EKind::Threshold, FLinearColor(0.055f, 0.042f, 0.028f), 1, 1, 0.15, 0.4, 0.25, 1.6);
		Set(EKind::Sand, FLinearColor(0.3f, 0.22f, 0.14f), 1, 1, 0.15, 0.45, 0.3, 1.6);
		Set(EKind::Oil, FLinearColor(0.012f, 0.011f, 0.01f), 1, 0.6, 0, 0.35, 0.3, 1.2);
		Set(EKind::Tyre, FLinearColor(0.035f, 0.034f, 0.032f), 1, 1, 0.05, 0.5, 0.15, 2);
		Set(EKind::Water, FLinearColor(0.26f, 0.17f, 0.07f), 1, 1, 0.1, 0.18, 0.2, 1.2);
		Set(EKind::Dust, FLinearColor(1.f, 1.f, 1.f), 1, 1, 0, 0, 0, 1);
		Set(EKind::WallBase, FLinearColor(1.f, 1.f, 1.f), 1, 1, 0, 0, 0, 1);
		Set(EKind::Scuff, FLinearColor(0.55f, 0.55f, 0.55f), 1, 1, 0, 0, 0, 1);
	struct FRow { const TCHAR* Id; EKind Kind; double X, Z, Y, Rx, Ry, Turn; EFace Face; double Lift, Opacity; bool bOut; double Window; bool bMust; const TCHAR* Cause; };
	static const FRow Rows[] = {
		{ TEXT("door-in"), EKind::Threshold, 7982.28, 2067.2, 5.446, 0.5, 0.62, 0, EFace::PosX, 0, 0.72, false, 0.12, false, TEXT("every customer's first steps off the forecourt: grit and apron oil on the soles") },
		{ TEXT("lane-front-east"), EKind::Traffic, 7980.55, 2067.42, 5.446, 1.75, 0.42, 0, EFace::PosX, 0, 0.58, false, 0.12, false, TEXT("door to the aisles: the main path along the front") },
		{ TEXT("lane-front-west"), EKind::Traffic, 7976.9, 2067.48, 5.446, 2.1, 0.36, 0, EFace::PosX, 0, 0.44, false, 0.12, false, TEXT("on along the front to the cooler, fainter with fewer feet") },
		{ TEXT("lane-till"), EKind::Traffic, 7981.12, 2068.42, 5.446, 0.78, 0.23, 90, EFace::PosX, 0, 0.5, false, 0.12, false, TEXT("door to the till, between the counter's goods and the spill spot") },
		{ TEXT("till-stand"), EKind::Traffic, 7980.95, 2069.2, 5.446, 0.55, 0.22, 0, EFace::PosX, 0, 0.6, false, 0.12, false, TEXT("customers stand here to pay") },
		{ TEXT("lane-cooler"), EKind::Traffic, 7974.62, 2069.7, 5.446, 1.7, 0.36, 90, EFace::PosX, 0, 0.55, false, 0.12, false, TEXT("customers stand at the cooler doors") },
		{ TEXT("lane-counter-aisle"), EKind::Traffic, 7978.45, 2071.1, 5.446, 1.3, 0.3, 90, EFace::PosX, 0, 0.42, false, 0.12, false, TEXT("the aisle between the gondola ends and the counter") },
		{ TEXT("clerk-till"), EKind::Traffic, 7981.35, 2071.05, 5.446, 0.9, 0.34, 0, EFace::PosX, 0, 0.5, false, 0.12, false, TEXT("the clerk's spot behind the register, every night") },
		{ TEXT("vent-stain-outer"), EKind::Water, 7974.6, 2073.7, 8.55, 0.78, 0.6, 25, EFace::PosX, 0, 0.3, false, 0.5, false, TEXT("roof leak round the ceiling vent: the oldest, widest tide ring") },
		{ TEXT("vent-stain-mid"), EKind::Water, 7974.68, 2073.62, 8.55, 0.52, 0.4, 40, EFace::PosX, 0, 0.3, false, 0.5, false, TEXT("roof leak round the ceiling vent: a later ring") },
		{ TEXT("vent-stain-core"), EKind::Water, 7974.75, 2073.55, 8.55, 0.28, 0.22, 10, EFace::PosX, 0, 0.26, false, 0.5, false, TEXT("roof leak round the ceiling vent: the last drip") },
		{ TEXT("door-out"), EKind::Sand, 7983.55, 2067.2, 5.4, 0.42, 0.62, 0, EFace::PosX, 0, 0.62, true, 0.6, true, TEXT("sand off the lot tracked onto the step") },
		{ TEXT("hopper-front"), EKind::Oil, 7980.45, 2063.82, 4.4, 0.88, 0.36, 0, EFace::PosX, 0, 0.62, true, 0.6, false, TEXT("bag juice and oil where refuse is dropped at the yard hopper") },
		{ TEXT("lane-east-drip"), EKind::Oil, 7993.45, 2053.95, 4.4, 0.48, 0.7, 90, EFace::PosX, 0, 0.6, true, 0.35, false, TEXT("cars standing at the east pump drip oil under the engine") },
		{ TEXT("lane-east-drip-small"), EKind::Oil, 7993.15, 2052.75, 4.4, 0.24, 0.2, 30, EFace::PosX, 0, 0.5, true, 0.35, false, TEXT("an older drip in the east lane") },
		{ TEXT("lane-west-drip"), EKind::Oil, 7986.05, 2053.95, 4.4, 0.48, 0.7, 90, EFace::PosX, 0, 0.6, true, 0.35, false, TEXT("cars standing at the west pump drip oil under the engine") },
		{ TEXT("lane-west-drip-small"), EKind::Oil, 7986.3, 2052.7, 4.4, 0.22, 0.18, 60, EFace::PosX, 0, 0.5, true, 0.35, false, TEXT("an older drip in the west lane") },
		{ TEXT("pump-east"), EKind::Oil, 7990.95, 2052.4, 4.4, 0.42, 0.3, 90, EFace::PosX, 0, 0.55, true, 0.35, false, TEXT("nozzle drips at the pump island's east foot") },
		{ TEXT("pump-west"), EKind::Oil, 7988.55, 2052.4, 4.4, 0.42, 0.3, 90, EFace::PosX, 0, 0.55, true, 0.35, false, TEXT("nozzle drips at the pump island's west foot") },
		{ TEXT("east-track-in"), EKind::Tyre, 7992.7, 2053.5, 4.4, 7.5, 0.22, 90, EFace::PosX, 0, 0.34, true, 0.35, false, TEXT("tyres in the east pump lane (inner wheels)") },
		{ TEXT("east-track-out"), EKind::Tyre, 7994.2, 2053.5, 4.4, 7.5, 0.22, 90, EFace::PosX, 0, 0.3, true, 0.35, false, TEXT("tyres in the east pump lane (outer wheels)") },
		{ TEXT("west-track-out"), EKind::Tyre, 7985.3, 2053.5, 4.4, 7.5, 0.22, 90, EFace::PosX, 0, 0.3, true, 0.35, false, TEXT("tyres in the west pump lane (outer wheels)") },
		{ TEXT("west-track-in-south"), EKind::Tyre, 7986.8, 2049.2, 4.4, 3.8, 0.22, 90, EFace::PosX, 0, 0.34, true, 0.35, false, TEXT("tyres in the west pump lane (inner wheels), stopped short of the shift's oil spill") },
		{ TEXT("west-track-in-north"), EKind::Tyre, 7986.8, 2060.4, 4.4, 2.5, 0.22, 90, EFace::PosX, 0, 0.3, true, 0.35, false, TEXT("tyres in the west pump lane (inner wheels), past the shift's oil spill") },
		{ TEXT("skirt-south"), EKind::Dust, 7978, 2066.22, 5.446, 4.7, 0.2, 0, EFace::NegZ, 0, 0.9, false, 0.2, false, TEXT("dust the mop never reaches along the front skirting") },
		{ TEXT("skirt-west"), EKind::Dust, 7973.22, 2072, 5.446, 5.7, 0.2, 0, EFace::NegX, 0, 0.9, false, 0.2, false, TEXT("dust along the west skirting, behind the cooler and wall shelf") },
		{ TEXT("skirt-north-west"), EKind::Dust, 7974.1, 2077.76, 5.446, 0.85, 0.2, 0, EFace::PosZ, 0, 0.9, false, 0.2, false, TEXT("dust in the back corner by the workshop door") },
		{ TEXT("skirt-north"), EKind::Dust, 7977.95, 2077.76, 5.446, 2, 0.2, 0, EFace::PosZ, 0, 0.9, false, 0.2, false, TEXT("dust along the back skirting") },
		{ TEXT("skirt-east-clerk"), EKind::Dust, 7982.75, 2072.05, 5.446, 1.55, 0.2, 0, EFace::PosX, 0, 0.9, false, 0.2, false, TEXT("dust along the skirting behind the counter") },
		{ TEXT("gondola1-south"), EKind::Dust, 7976.5, 2068.27, 5.446, 1.2, 0.13, 0, EFace::PosZ, 0, 0.95, false, 0.2, false, TEXT("dust under the first gondola's feet") },
		{ TEXT("gondola1-north"), EKind::Dust, 7975.85, 2069.23, 5.446, 0.6, 0.13, 0, EFace::NegZ, 0, 0.95, false, 0.2, false, TEXT("dust under the first gondola's feet (stopped short of the token spot)") },
		{ TEXT("gondola2-south"), EKind::Dust, 7976.5, 2070.37, 5.446, 1.2, 0.13, 0, EFace::PosZ, 0, 0.95, false, 0.2, false, TEXT("dust under the second gondola's feet") },
		{ TEXT("gondola2-north"), EKind::Dust, 7976.5, 2071.33, 5.446, 1.2, 0.13, 0, EFace::NegZ, 0, 0.95, false, 0.2, false, TEXT("dust under the second gondola's feet") },
		{ TEXT("gondola3-south"), EKind::Dust, 7976.5, 2072.47, 5.446, 1.2, 0.13, 0, EFace::PosZ, 0, 0.95, false, 0.2, false, TEXT("dust under the third gondola's feet") },
		{ TEXT("gondola3-north"), EKind::Dust, 7976.3, 2073.43, 5.446, 1, 0.13, 0, EFace::NegZ, 0, 0.95, false, 0.2, false, TEXT("dust under the third gondola's feet (stopped short of the open carton)") },
		{ TEXT("base-south"), EKind::WallBase, 7978, 2066.22, 5.446, 4.7, 0.28, 0, EFace::NegZ, 0, 0.8, false, 0.2, false, TEXT("mop water and kicks at the foot of the front panelling") },
		{ TEXT("base-west"), EKind::WallBase, 7973.22, 2072, 5.446, 5.7, 0.28, 0, EFace::NegX, 0, 0.8, false, 0.2, false, TEXT("mop water and kicks at the foot of the west panelling") },
		{ TEXT("base-north"), EKind::WallBase, 7977.95, 2077.76, 5.446, 2, 0.28, 0, EFace::PosZ, 0, 0.8, false, 0.2, false, TEXT("mop water and kicks at the foot of the back panelling") },
		{ TEXT("plinth-till"), EKind::Scuff, 7980.4, 2069.53, 5.446, 0.85, 0.17, 0, EFace::PosZ, 0.02, 0.85, false, 0.2, false, TEXT("shoe scuffs on the counter's kick plinth where customers pay") },
		{ TEXT("plinth-till-east"), EKind::Scuff, 7982.05, 2069.75, 5.446, 0.6, 0.17, 0, EFace::PosZ, 0.02, 0.85, false, 0.2, false, TEXT("shoe scuffs on the plinth by the register") },
		{ TEXT("plinth-aisle"), EKind::Scuff, 7979.03, 2071.6, 5.446, 0.9, 0.17, 0, EFace::PosX, 0.02, 0.8, false, 0.2, false, TEXT("shoe scuffs along the counter's aisle front") },
		{ TEXT("jamb-door"), EKind::Scuff, 7982.75, 2066.43, 5.446, 0.19, 0.4, 0, EFace::PosX, 0.65, 0.8, false, 0.2, false, TEXT("hands and shoulders on the frame beside the door") },
		{ TEXT("bay-center-wear"), EKind::Traffic, 7976.8, 2081.2, 6.158, 2.8, 2.2, 10, EFace::PosX, 0, 0.72, false, 0.35, true, TEXT("heavy mechanic foot traffic and ground-in shop grit across the bright center slab") },
		{ TEXT("bay-lift-apron-wear"), EKind::Traffic, 7979.1, 2082.9, 6.158, 1.85, 1.45, -6, EFace::PosX, 0, 0.56, false, 0.35, true, TEXT("worn concrete drive-in lane between the roll-up door and the two-post lift") },
		{ TEXT("bay-work-grit"), EKind::Threshold, 7975.0, 2082.1, 6.158, 1.55, 1.85, 12, EFace::PosX, 0, 0.64, false, 0.35, true, TEXT("dry brake dust, sand, and tracked-in yard grit along the workbench and lift bay") },
		{ TEXT("bay-sw-slab-patina"), EKind::Threshold, 7974.6, 2080.0, 6.158, 1.7, 1.6, 18, EFace::PosX, 0, 0.68, false, 0.35, true, TEXT("warm-brown workshop grit, dusty footprints, and aged concrete patina across the south-west slab") },
		{ TEXT("bay-sw-traffic-wash"), EKind::Traffic, 7975.6, 2079.8, 6.158, 1.75, 1.15, -14, EFace::PosX, 0, 0.58, false, 0.35, true, TEXT("worn mechanic path between the south-west bench, the oil drums, and the south lift post") },
		{ TEXT("bay-drum-apron-patina"), EKind::Threshold, 7978.1, 2079.6, 6.158, 1.5, 0.95, -8, EFace::PosX, 0, 0.58, false, 0.35, true, TEXT("warm shop dust and drum-handling traffic along the south-east concrete apron") },
		{ TEXT("bay-sw-fixture-wear"), EKind::Traffic, 7977.4, 2080.0, 6.158, 2.1, 1.6, -18, EFace::PosX, 0, 0.68, false, 0.35, true, TEXT("heavy scuffed workshop grime under the south-west fluorescent fixture") },
		{ TEXT("bay-sw-post-patina"), EKind::Traffic, 7975.8, 2080.4, 6.158, 1.9, 1.5, 24, EFace::PosX, 0, 0.64, false, 0.35, true, TEXT("warm dusty scuffing and ground-in shop wear around the south lift post slab") },
		{ TEXT("bay-east-apron-wear"), EKind::Traffic, 7980.4, 2081.2, 6.158, 2.1, 1.85, -8, EFace::PosX, 0, 0.62, false, 0.35, true, TEXT("scuffed mechanic path and dusty concrete wash between the east drums, breaker wall, and bay door apron") },
		{ TEXT("bay-north-lane-wear"), EKind::Threshold, 7977.8, 2085.6, 6.158, 3.2, 1.6, 4, EFace::PosX, 0, 0.56, false, 0.35, true, TEXT("weathered concrete dust and foot traffic along the north lockers, tire rack, and NE drums") },
		{ TEXT("bay-tyre-track-south"), EKind::Tyre, 7978.8, 2082.15, 6.158, 2.6, 0.28, -3, EFace::PosX, 0, 0.48, false, 0.35, true, TEXT("rubber tyre tracks from cars pulling in through the bay door onto the south lift arm") },
		{ TEXT("bay-tyre-track-north"), EKind::Tyre, 7978.8, 2083.85, 6.158, 2.6, 0.28, -3, EFace::PosX, 0, 0.46, false, 0.35, true, TEXT("rubber tyre tracks from cars pulling in through the bay door onto the north lift arm") },
		{ TEXT("bay-lift-oil-sump"), EKind::Oil, 7976.7, 2083.1, 6.158, 0.95, 0.65, 22, EFace::PosX, 0, 0.58, false, 0.35, true, TEXT("darkened oil and transmission fluid soak on the concrete beneath the lift") },
		{ TEXT("bay-sw-oil-smudge"), EKind::Oil, 7975.3, 2080.9, 6.158, 0.72, 0.48, 34, EFace::PosX, 0, 0.48, false, 0.35, true, TEXT("tracked hydraulic fluid and grease smudge southwest of the front lift post") },
		{ TEXT("bay-drum-floor-stain"), EKind::Oil, 7979.0, 2080.1, 6.158, 0.95, 0.62, -28, EFace::PosX, 0, 0.52, false, 0.35, true, TEXT("old spilled motor oil and grease worked into the concrete ahead of the oil drums") },
	};
	for (const FRow& R : Rows)
	{
		FSpot S;
		S.Id = R.Id; S.Kind = R.Kind; S.At = FVector2D(R.X, R.Z); S.Y = R.Y; S.R = FVector2D(R.Rx, R.Ry); S.Turn = R.Turn; S.Face = R.Face;
		S.Lift = R.Lift; S.Opacity = R.Opacity; S.bOutside = R.bOut; S.Window = R.Window; S.bMustSnap = R.bMust; S.Cause = R.Cause;
		C.Spots.Add(S);
	}
	return C;
}

TArrayView<const S47StationGrime::FKeep> S47StationGrime::KeepOuts()
{
	// S47MidnightStation.cpp's S47MidnightYard marks (ShopFloor 5.446) where the shift lays something to be picked up or used, the
	// shop's light switch (S47MidnightBackrooms LightSwitches), the yard hopper's footprint (YardCentre, its panels) and the forecourt's
	// oil spill, given a wide berth so no old stain is taken for it. Copied values: keep them in step with those files.
	constexpr double F = 5.446;
	static const FKeep Keeps[] = {
		{ TEXT("Litter (the cups)"), FVector(7978.2, F, 2068.45), .40 },
		{ TEXT("TokenShop"), FVector(7979.0, F, 2068.35), .25 },
		{ TEXT("TokenShelf"), FVector(7976.9, F, 2069.55), .25 },
		{ TEXT("TokenCarton"), FVector(7980.5, F, 2075.6), .25 },
		{ TEXT("TokenBin"), FVector(7977.4, F, 2076.7), .25 },
		{ TEXT("IncidentParcel"), FVector(7980.53, F, 2068.61), .30 },
		{ TEXT("IncidentSpill"), FVector(7981.76, F, 2068.79), .35 },
		{ TEXT("OpenCartonFloor"), FVector(7977.98, F, 2073.52), .30 },
		{ TEXT("Carton"), FVector(7981.05, F, 2075.7), .30 },
		{ TEXT("Bin"), FVector(7981.24, F, 2076.86), .30 },
		{ TEXT("PrizeWheel"), FVector(7979.2, 7.13, 2077.59), .20 },
		{ TEXT("LightShop switch"), FVector(7981.70, F + 1.24, 2066.235), .30 },
		{ TEXT("Spill (the shift's oil)"), FVector(7987.3, 4.385, 2055.85), 1.2 },
		{ TEXT("TokenPump"), FVector(7991.7, 4.5, 2055.05), .30 },
		{ TEXT("TokenApron"), FVector(7987.95, 4.7, 2062.45), .30 },
		{ TEXT("Yard hopper west"), FVector(7979.66, 4.4, 2064.40), .05 },
		{ TEXT("Yard hopper middle"), FVector(7980.45, 4.4, 2064.40), .05 },
		{ TEXT("Yard hopper east"), FVector(7981.24, 4.4, 2064.40), .05 },
	};
	return TArrayView<const FKeep>(Keeps, UE_ARRAY_COUNT(Keeps));
}

bool S47StationGrime::ReadFile(FConfig& Out, FString* Error)
{
	auto Fail = [&](const FString& Why) { if (Error) *Error = Why; return false; };
	Out = FConfig::Defaults();
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *S47SGrL::FilePath())) return Fail(TEXT("no Config/Props/gas_grime.json"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("gas_grime.json does not read"));
	const TSharedPtr<FJsonObject>* G = nullptr;
	if (!J->TryGetObjectField(TEXT("grime"), G) || !G || !G->IsValid()) return Fail(TEXT("gas_grime.json has no \"grime\" block"));
	const TSharedPtr<FJsonObject>* Ks = nullptr;
	if ((*G)->TryGetObjectField(TEXT("kinds"), Ks) && Ks && Ks->IsValid())
		for (int32 I = 0; I < int32(EKind::Count); ++I)
		{
			const TSharedPtr<FJsonObject>* O = nullptr;
			if (!(*Ks)->TryGetObjectField(KindName(EKind(I)), O) || !O || !O->IsValid()) continue;
			FKindLook& L = Out.Kinds[I];
			S47SGrL::Colour(*O, TEXT("colour"), L.Colour);
			L.Opacity = S47SGrL::Num(*O, TEXT("opacity"), L.Opacity);
			L.RoughScale = S47SGrL::Num(*O, TEXT("rough_scale"), L.RoughScale);
			L.RoughAdd = S47SGrL::Num(*O, TEXT("rough_add"), L.RoughAdd);
			L.Fade = S47SGrL::Num(*O, TEXT("fade"), L.Fade);
			L.Tear = S47SGrL::Num(*O, TEXT("tear"), L.Tear);
			L.SpanM = S47SGrL::Num(*O, TEXT("span_m"), L.SpanM);
		}
	// "spots", when there, replaces the whole list (a spot without a known kind or a position is left out)
	const TArray<TSharedPtr<FJsonValue>>* Spots = nullptr;
	if ((*G)->TryGetArrayField(TEXT("spots"), Spots) && Spots)
	{
		TArray<FSpot> Read;
		for (const TSharedPtr<FJsonValue>& V : *Spots)
		{
			const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
			if (!O.IsValid()) continue;
			FSpot S;
			FString Kind, Face;
			if (!O->TryGetStringField(TEXT("kind"), Kind) || !S47SGrL::KindOf(Kind, S.Kind) || !S47SGrL::Pair(O, TEXT("at"), S.At)) continue;
			O->TryGetStringField(TEXT("id"), S.Id);
			O->TryGetStringField(TEXT("cause"), S.Cause);
			S.Y = S47SGrL::Num(O, TEXT("y"), 5.446);
			S47SGrL::Pair(O, TEXT("r"), S.R);
			S.Turn = S47SGrL::Num(O, TEXT("turn"), 0);
			if (O->TryGetStringField(TEXT("face"), Face)) S47SGrL::FaceOf(Face, S.Face);
			S.Lift = S47SGrL::Num(O, TEXT("lift"), 0);
			S.Opacity = S47SGrL::Num(O, TEXT("opacity"), S.Opacity);
			O->TryGetBoolField(TEXT("outside"), S.bOutside);
			S.Window = S47SGrL::Num(O, TEXT("window"), S.bOutside ? .35 : .12);
			O->TryGetBoolField(TEXT("must_snap"), S.bMustSnap);
			Read.Add(S);
		}
		Out.Spots = Read;
	}
	return true;
}

double S47StationGrime::StrengthOf(float InMaster, float InGrime)
{
	return S47SGrL::Unit(InMaster) * S47SGrL::Unit(InGrime);
}

double S47StationGrime::Strength()
{
	const IConsoleVariable* V = S47SGrL::Master();
	return StrengthOf(V ? V->GetFloat() : 1.f, S47SGrL::CvGrime.GetValueOnGameThread());
}

bool S47StationGrime::Toggle()
{
	const bool bOn = S47SGrL::CvGrime.GetValueOnGameThread() < .5f;
	S47SGrL::CvGrime->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

bool S47StationGrime::Conflicts(const FSpot& S, const FKindLook& L, const FKeep& Keep)
{
	const double Kr = FMath::Max(0.0, Keep.Radius);
	const double Kx = Keep.At.X, Ky = Keep.At.Y, Kz = Keep.At.Z;
	if (IsWall(S.Kind))
	{
		// the strip or band as a box in three space: along the face R.X each way; Dust from the face 2 R.Y into the room at the floor,
		// WallBase and Scuff a few cm either side of the face from Lift to Lift + 2 R.Y
		const FVector2D D = S47SGrL::Dir(S.Face);
		const bool bAlongZ = FMath::Abs(D.X) > .5; // a face square to X runs along Z
		double Out0, Out1, H0, H1;
		if (S.Kind == EKind::Dust) { Out0 = -2 * S.R.Y; Out1 = 0; H0 = S.Y - .06; H1 = S.Y + .06; }
		else { Out0 = -.04; Out1 = .04; H0 = S.Y + S.Lift; H1 = S.Y + S.Lift + 2 * S.R.Y; }
		// Out is measured along D from the face (negative: into the room)
		const double Sg = bAlongZ ? D.X : D.Y;
		const double FaceAt = bAlongZ ? S.At.X : S.At.Y, AlongAt = bAlongZ ? S.At.Y : S.At.X;
		const double A0 = FaceAt + Sg * Out0, A1 = FaceAt + Sg * Out1;
		const double Across0 = FMath::Min(A0, A1), Across1 = FMath::Max(A0, A1);
		const double KAcross = bAlongZ ? Kx : Kz, KAlong = bAlongZ ? Kz : Kx;
		return KAcross >= Across0 - Kr && KAcross <= Across1 + Kr && KAlong >= AlongAt - S.R.X - Kr && KAlong <= AlongAt + S.R.X + Kr
			&& Ky >= H0 - Kr && Ky <= H1 + Kr;
	}
	if (FMath::Abs(Ky - S.Y) > S47SGrL::DepthOf(S, true) + Kr) return false;
	const double Tear = S47SGrL::TearOf(S, L), A = FMath::DegreesToRadians(S.Turn);
	const double Dx = Kx - S.At.X, Dz = Kz - S.At.Y;
	const double U = Dx * FMath::Cos(A) + Dz * FMath::Sin(A), V = -Dx * FMath::Sin(A) + Dz * FMath::Cos(A);
	return FMath::Square(U / (S.R.X + Tear + Kr)) + FMath::Square(V / (S.R.Y + Tear + Kr)) <= 1.0;
}

void S47StationGrime::Box(const FSpot& S, const FKindLook& L, bool bSnapped, FVector& OutCentre, FRotator& OutRotation, FVector& OutHalf)
{
	const double Depth = S47SGrL::DepthOf(S, bSnapped) * 100.;
	if (IsWall(S.Kind))
	{
		const FVector2D D = S47SGrL::Dir(S.Face);
		const double Yw = S47SGrL::Yaw(S.Face);
		if (S.Kind == EKind::Dust)
		{
			// as FS47EastWing::Grime's floor strips: projected straight down, rolled so the texture runs along the wall
			OutCentre = S47Three::ToUE(S.At.X - D.X * S.R.Y, S.Y, S.At.Y - D.Y * S.R.Y);
			OutRotation = FRotator(-90, Yw, 90);
			OutHalf = FVector(Depth, S.R.Y * 100., S.R.X * 100.);
		}
		else
		{
			// as its wall bands and jamb scuffs: projected into the face, rolled 90 so texture-up is world-up (depth, half-height, half-length)
			OutCentre = S47Three::ToUE(S.At.X, S.Y + S.Lift + S.R.Y, S.At.Y);
			OutRotation = FRotator(0, Yw, 90);
			OutHalf = FVector(Depth, S.R.Y * 100., S.R.X * 100.);
		}
		return;
	}
	// Fab1123: the box square to the world (the material's region carries the turn), big enough for the turned ellipse and its tear
	const double Half = (FMath::Max(S.R.X, S.R.Y) + S47SGrL::TearOf(S, L) + .05) * 100.;
	OutCentre = S47Three::ToUE(S.At.X, S.Y, S.At.Y);
	OutRotation = S.Kind == EKind::Water ? FRotator(90, 0, 0) : FRotator(-90, 0, 0);
	OutHalf = FVector(Depth, Half, Half);
}

void S47StationGrime::Region(const FSpot& S, const FKindLook& L, FLinearColor& OutOrigin, FLinearColor& OutRegion)
{
	// the material reads the engine's world X, Y in metres: three X and three Z. Origin on the map tile's corner under the spot (so
	// neighbouring marks share the grain), the region's centre given from it (as S47FarmSite's imprint: Origin + Region.xy)
	const double Span = FMath::Max(.1, L.SpanM);
	const double Cx = S.At.X, Cy = S.At.Y;
	const double Ox = FMath::FloorToDouble(Cx / Span) * Span, Oy = FMath::FloorToDouble(Cy / Span) * Span;
	OutOrigin = FLinearColor(float(Ox), float(Oy), 0.f, 0.f);
	OutRegion = FLinearColor(float(Cx - Ox), float(Cy - Oy), float(S.R.X), float(S.R.Y));
}

void S47StationGrime::GrimeMaps(int32 N, uint32 Seed, TArray<FColor>& OutColour, TArray<FColor>& OutOrh)
{
	OutColour.Reset(); OutOrh.Reset();
	if (N <= 0) return;
	TArray<float> Value, Mark;
	Value.SetNumZeroed(N * N); Mark.SetNumZeroed(N * N);
	for (int32 Y = 0; Y < N; ++Y)
		for (int32 X = 0; X < N; ++X)
		{
			const float U = (X + .5f) / N, V = (Y + .5f) / N;
			const float Nv = .5f * S47SGrL::Noise(U, V, 4, Seed) + .25f * S47SGrL::Noise(U, V, 8, Seed + 1) + .15f * S47SGrL::Noise(U, V, 16, Seed + 2) + .10f * S47SGrL::Noise(U, V, 32, Seed + 3);
			Value[Y * N + X] = FMath::Clamp((Nv - .5f) * 1.7f + .5f, 0.f, 1.f);
		}
	// heel and sole scuffs (short dark dashes, any way round) and grit, wrapped so the tile repeats seamlessly
	FRandomStream R(static_cast<int32>(Seed));
	auto Put = [&](float Fx, float Fy, float Strength)
	{
		const int32 Ix = ((FMath::RoundToInt(Fx) % N) + N) % N, Iy = ((FMath::RoundToInt(Fy) % N) + N) % N;
		Mark[Iy * N + Ix] = FMath::Max(Mark[Iy * N + Ix], Strength);
	};
	const int32 Strokes = FMath::Max(1, N * 28 / 128), Grit = FMath::Max(1, N * 90 / 128);
	for (int32 I = 0; I < Strokes; ++I)
	{
		const float X0 = R.FRandRange(0.f, float(N)), Y0 = R.FRandRange(0.f, float(N)), A = R.FRandRange(0.f, 2.f * PI);
		const float Len = R.FRandRange(5.f, 16.f) * N / 128.f, Str = R.FRandRange(.5f, 1.f);
		const bool bWide = R.FRand() < .4f;
		for (float T = 0; T <= Len; T += .5f)
		{
			const float Px = X0 + FMath::Cos(A) * T, Py = Y0 + FMath::Sin(A) * T;
			const float Taper = Str * (1.f - .6f * FMath::Abs(2.f * T / FMath::Max(Len, 1.f) - 1.f));
			Put(Px, Py, Taper);
			if (bWide) Put(Px - FMath::Sin(A), Py + FMath::Cos(A), Taper * .7f);
		}
	}
	for (int32 I = 0; I < Grit; ++I) Put(R.FRandRange(0.f, float(N)), R.FRandRange(0.f, float(N)), R.FRandRange(.3f, .7f));
	OutColour.SetNumUninitialized(N * N);
	OutOrh.SetNumUninitialized(N * N);
	for (int32 I = 0; I < N * N; ++I)
	{
		const float V = Value[I], Mk = Mark[I];
		const float C = (.42f + .58f * V) * (1.f - .6f * Mk);
		FColor Px = FLinearColor(C, C * .97f, C * .92f, 1.f).ToFColor(true);
		Px.A = uint8(FMath::RoundToInt(255.f * FMath::Clamp(1.2f - V + .5f * Mk, .2f, 1.f))); // the dirt, for a material that reads it
		OutColour[I] = Px;
		const float Ao = FMath::Clamp(.55f + .45f * V - .35f * Mk, .3f, 1.f);
		const float Rough = FMath::Clamp(.70f + .22f * (1.f - V) + .08f * Mk, 0.f, 1.f);
		OutOrh[I] = FColor(uint8(FMath::RoundToInt(255.f * Ao)), uint8(FMath::RoundToInt(255.f * Rough)), 0, 255);
	}
}

void S47StationGrime::MapMeans(const TArray<FColor>& InColour, const TArray<FColor>& InOrh, FLinearColor& OutColour, double& OutAO)
{
	FLinearColor Sum(0, 0, 0, 0);
	for (const FColor& C : InColour) Sum += FLinearColor(C); // (sRGB decoded)
	const float Nc = float(FMath::Max(1, InColour.Num()));
	OutColour = FLinearColor(Sum.R / Nc, Sum.G / Nc, Sum.B / Nc, 1.f);
	double Ao = 0;
	for (const FColor& C : InOrh) Ao += C.R / 255.0;
	OutAO = InOrh.Num() ? Ao / InOrh.Num() : 1.0;
}

FLinearColor S47StationGrime::TintFor(const FLinearColor& Want, const FLinearColor& Mean, double MeanAO)
{
	auto One = [MeanAO](float W, float M) { const double D = double(M) * MeanAO; return float(FMath::Clamp(D > 1e-4 ? W / D : 12.0, 0.0, 12.0)); };
	return FLinearColor(One(Want.R, Mean.R), One(Want.G, Mean.G), One(Want.B, Mean.B), 1.f);
}

void S47StationGrime::Step(US47Main* M)
{
	if (!M) return;
	S47SGrL::FState& S = S47SGrL::State();
	AS47Web* W = M->Web.Get();
	if (!W || !S47CountyMap::IsFuelOrigin(W->GetWorld()))
	{
		if (S.bBuilt || S.Made.Num()) S47SGrL::TearDown(S, TEXT("not Fuel origin"));
		S.Web.Reset();
		S.Station.Reset();
		S.Mode = 0;
		return;
	}
	// ONE-STATION-20261208 (s47.look.OneStation.Gate): one build for every mode (1 wherever the station stands: no teardown when the mode
	// changes); 0 as before, 2 the Night Shift, 1 Freeform, 0 neither
	const int32 Mode = S47OneStation::Wants(S47OneStation::EPart::Gate) ? 1 : M->Midnight.IsValid() ? 2 : M->IsFreeform() ? 1 : 0;
	UStaticMeshComponent* Station = Mode ? AS47Props::PlacedMesh(S47SGrL::StationId()) : nullptr;
	if (S.bBuilt || S.Made.Num())
	{
		const TCHAR* Why = Mode != S.Mode ? TEXT("the mode changed") : S.Web.Get() != W ? TEXT("a new world") : S.Station.Get() != Station ? TEXT("the station changed") : nullptr;
		if (Why) S47SGrL::TearDown(S, Why);
	}
	S.Mode = Mode;
	if (!Mode || !W || !Station) return;
	const double K = Strength();
	if (!S.bBuilt)
	{
		if (K <= 0) return; // nothing made at 0: exactly d314
		// Wait until the town leg is actually drawn (e.g., after Freeform leaves SARO) and Freeform backrooms exist, so must_snap traces find surfaces.
		const FString Area = W->Area();
		const bool bTownDrawn = (Area == TEXT("road") || Area == TEXT("diner")) && Station->IsVisible() && !Station->bHiddenInGame;
		const bool bBackroomsReady = !M->IsFreeform() || (M->Freeform && M->Freeform->Field && M->Freeform->Field->CalicheRooms());
		if (!bTownDrawn || !bBackroomsReady) return;
		S.bBuilt = true;
		S.Web = W;
		S.Station = Station;
		FConfig Cfg;
		FString Error;
		const bool bFile = ReadFile(Cfg, &Error);

		// the materials, and which of the parameters each has (the log says, so the first game proves them)
		UMaterialInterface* Fab = S47SGrL::LoadDecal(S47SGrL::FabPath);
		UMaterialInterface* Ew[3] = { S47SGrL::LoadDecal(S47SGrL::DustPath), S47SGrL::LoadDecal(S47SGrL::BasePath), S47SGrL::LoadDecal(S47SGrL::ScuffPath) };
		TArray<FString> FabHas, FabMissing;
		if (Fab)
		{
			float F = 0.f; FLinearColor C; UTexture* T = nullptr;
			for (const TCHAR* P : S47SGrL::FabScalars) (Fab->GetScalarParameterValue(FHashedMaterialParameterInfo(P), F) ? FabHas : FabMissing).Add(P);
			for (const TCHAR* P : S47SGrL::FabVectors) (Fab->GetVectorParameterValue(FHashedMaterialParameterInfo(P), C) ? FabHas : FabMissing).Add(P);
			for (const TCHAR* P : S47SGrL::FabTextures) (Fab->GetTextureParameterValue(FHashedMaterialParameterInfo(P), T) ? FabHas : FabMissing).Add(P);
		}
		bool bEwOpacity[3] = { false, false, false }, bEwTint[3] = { false, false, false };
		FLinearColor EwTint[3] = { FLinearColor::White, FLinearColor::White, FLinearColor::White };
		for (int32 I = 0; I < 3; ++I)
			if (Ew[I])
			{
				float F = 0.f;
				bEwOpacity[I] = Ew[I]->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Opacity")), F);
				bEwTint[I] = Ew[I]->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Tint")), EwTint[I]);
			}
		const bool bFabOk = Fab && !FabMissing.Contains(TEXT("Region")) && !FabMissing.Contains(TEXT("Origin")) && !FabMissing.Contains(TEXT("BaseColor"));

		// the maps, made once (kept while a decal's instance holds them)
		if (bFabOk && (!S.Colour.IsValid() || !S.Orh.IsValid() || !S.Flat.IsValid()))
		{
			TArray<FColor> Col, Orh;
			GrimeMaps(S47SGrL::MapSize, S47SGrL::MapSeed, Col, Orh);
			MapMeans(Col, Orh, S.MeanColour, S.MeanAO);
			TArray<FColor> FlatPx;
			FlatPx.Init(FColor(128, 128, 255, 255), 16);
			S.Colour = S47SGrL::MakeMap(S47SGrL::MapSize, Col, true, true);
			S.Orh = S47SGrL::MakeMap(S47SGrL::MapSize, Orh, false, true);
			S.Flat = S47SGrL::MakeMap(4, FlatPx, false, true);
		}
		const bool bMaps = S.Colour.IsValid() && S.Orh.IsValid() && S.Flat.IsValid();

		UWorld* World = W->GetWorld();
		const AActor* Ignore = M->Player.Get();
		int32 NFab = 0, NEw = 0, NSnapped = 0, NKept = 0, NNoMat = 0, NNoSurface = 0;
		TArray<FString> Said, Skipped;
		for (const FSpot& Sp0 : Cfg.Spots)
		{
			const FKindLook& L = Cfg.Kinds[FMath::Clamp(int32(Sp0.Kind), 0, int32(EKind::Count) - 1)];
			const FKeep* Hit = nullptr;
			for (const FKeep& Kp : KeepOuts()) if (Conflicts(Sp0, L, Kp)) { Hit = &Kp; break; }
			if (Hit) { ++NKept; Skipped.Add(FString::Printf(TEXT("%s (by %s)"), *Sp0.Id, Hit->Name)); continue; }
			const int32 EwI = Sp0.Kind == EKind::Dust ? 0 : Sp0.Kind == EKind::WallBase ? 1 : 2;
			UMaterialInterface* Mat = IsFab(Sp0.Kind) ? (bFabOk && bMaps ? Fab : nullptr) : Ew[EwI];
			if (!Mat) { ++NNoMat; Skipped.Add(FString::Printf(TEXT("%s (no material)"), *Sp0.Id)); continue; }

			// find the surface: the floor (or ceiling) under the spot, and a wall kind's face
			FSpot Sp = Sp0;
			bool bSnapped = false;
			FHitResult Hr;
			if (IsWall(Sp.Kind))
			{
				const FVector2D D = S47SGrL::Dir(Sp.Face);
				const double Win = FMath::Max(.02, Sp.Window);
				const double H = Sp.Kind == EKind::Dust ? Sp.Y + .25 : Sp.Y + Sp.Lift + Sp.R.Y;
				const FVector From = S47Three::ToUE(Sp.At.X - D.X * (Win + .3), H, Sp.At.Y - D.Y * (Win + .3));
				const FVector To = S47Three::ToUE(Sp.At.X + D.X * Win, H, Sp.At.Y + D.Y * Win);
				bool bFace = false;
				if (S47SGrL::Surface(World, Ignore, From, To, S47Three::DirToUE(FVector(-D.X, 0, -D.Y)), Hr))
				{
					const double Got = FMath::Abs(D.X) > .5 ? Hr.ImpactPoint.X * .01 : Hr.ImpactPoint.Y * .01;
					const double Was = FMath::Abs(D.X) > .5 ? Sp.At.X : Sp.At.Y;
					if (FMath::Abs(Got - Was) <= Win) { (FMath::Abs(D.X) > .5 ? Sp.At.X : Sp.At.Y) = Got; bFace = true; }
				}
				// and the floor a little into the room
				const double Px = Sp.At.X - D.X * .35, Pz = Sp.At.Y - D.Y * .35;
				bool bFloor = false;
				if (S47SGrL::Surface(World, Ignore, S47Three::ToUE(Px, Sp.Y + .12, Pz), S47Three::ToUE(Px, Sp.Y - .12, Pz), FVector::UpVector, Hr))
				{
					Sp.Y = Hr.ImpactPoint.Z * .01;
					bFloor = true;
				}
				bSnapped = bFace && bFloor;
			}
			else
			{
				const bool bUp = Sp.Kind == EKind::Water;
				const double Win = FMath::Max(.02, Sp.Window);
				const FVector From = S47Three::ToUE(Sp.At.X, bUp ? Sp.Y - Win : Sp.Y + Win, Sp.At.Y);
				const FVector To = S47Three::ToUE(Sp.At.X, bUp ? Sp.Y + Win : Sp.Y - Win, Sp.At.Y);
				if (S47SGrL::Surface(World, Ignore, From, To, bUp ? -FVector::UpVector : FVector::UpVector, Hr))
				{
					Sp.Y = Hr.ImpactPoint.Z * .01;
					bSnapped = true;
				}
			}
			if (!bSnapped && Sp.bMustSnap) { ++NNoSurface; Skipped.Add(FString::Printf(TEXT("%s (no surface)"), *Sp.Id)); continue; }
			NSnapped += bSnapped ? 1 : 0;

			FVector Centre, Half;
			FRotator Rot;
			Box(Sp, L, bSnapped, Centre, Rot, Half);
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Mat, W);
			if (!Mid) { ++NNoMat; continue; }
			S47SGrL::FMade Made;
			Made.Opacity = FMath::Clamp(Sp.Opacity * L.Opacity, 0.0, 1.0);
			if (IsFab(Sp.Kind))
			{
				FLinearColor Origin, Reg;
				Region(Sp, L, Origin, Reg);
				Mid->SetTextureParameterValue(TEXT("BaseColor"), S.Colour.Get());
				Mid->SetTextureParameterValue(TEXT("Normal"), S.Flat.Get());
				Mid->SetTextureParameterValue(TEXT("ORH"), S.Orh.Get());
				Mid->SetVectorParameterValue(TEXT("Origin"), Origin);
				Mid->SetScalarParameterValue(TEXT("SpanM"), float(FMath::Max(.1, L.SpanM)));
				Mid->SetVectorParameterValue(TEXT("Region"), Reg);
				Mid->SetScalarParameterValue(TEXT("Turn"), float(FMath::DegreesToRadians(Sp.Turn)));
				Mid->SetScalarParameterValue(TEXT("Fade"), float(S47SGrL::FadeOf(Sp, L)));
				Mid->SetScalarParameterValue(TEXT("Tear"), float(S47SGrL::TearOf(Sp, L)));
				Mid->SetScalarParameterValue(TEXT("TearSpan"), 1.f);
				Mid->SetVectorParameterValue(TEXT("Tint"), TintFor(L.Colour, S.MeanColour, S.MeanAO));
				Mid->SetScalarParameterValue(TEXT("NormalStrength"), 0.f);
				Mid->SetScalarParameterValue(TEXT("AOStrength"), 1.f);
				Mid->SetScalarParameterValue(TEXT("RoughnessScale"), float(L.RoughScale));
				Mid->SetScalarParameterValue(TEXT("RoughnessAdd"), float(L.RoughAdd));
				Made.bOpacity = !FabMissing.Contains(TEXT("Opacity"));
				++NFab;
			}
			else
			{
				if (bEwTint[EwI]) Mid->SetVectorParameterValue(TEXT("Tint"), FLinearColor(EwTint[EwI].R * L.Colour.R, EwTint[EwI].G * L.Colour.G, EwTint[EwI].B * L.Colour.B, EwTint[EwI].A));
				Made.bOpacity = bEwOpacity[EwI];
				++NEw;
			}
			UDecalComponent* D = NewObject<UDecalComponent>(W, MakeUniqueObjectName(W, UDecalComponent::StaticClass(), FName(*FString::Printf(TEXT("S47Grime_%s"), *Sp.Id.Replace(TEXT("-"), TEXT("_"))))));
			D->SetDecalMaterial(Mid);
			D->DecalSize = Half;
			D->SortOrder = S47SGrL::SortOrder;
			D->SetFadeScreenSize(.001f);
			D->SetCanEverAffectNavigation(false);
			D->SetupAttachment(W->GetRootComponent());
			D->RegisterComponent();
			D->SetWorldLocationAndRotation(Centre, Rot);
			Made.Decal = D;
			Made.Mid = Mid;
			S.Made.Add(Made);
			Said.Add(FString::Printf(TEXT("%s %s %s y %.3f"), *Sp.Id, KindName(Sp.Kind), bSnapped ? TEXT("found") : TEXT("authored"), Sp.Y));
		}
		UE_LOG(LogS47StationGrime, Display, TEXT("S47: station look: grime (L-10, s47.look.GasPhoto.Grime, k %.2f, %s): %d decals placed of %d spots (%d on M_Fab1123_SurfaceDecal %s with maps made here %dpx mean colour %.3f %.3f %.3f AO %.3f%s; %d on the EastWing decals: FloorEdgeDust %s, GrimeWallBase %s, GrimeScuff %s), %d on a found surface, %d kept off the shift's things, %d without a material, %d without a surface; Fab1123 parameters found: %s; missing: %s"),
			K, bFile ? TEXT("gas_grime.json") : *FString::Printf(TEXT("%s, the defaults"), *Error), S.Made.Num(), Cfg.Spots.Num(), NFab,
			Fab ? (bFabOk ? TEXT("(a deferred decal)") : TEXT("(LACKS Region/Origin/BaseColor: not used)")) : TEXT("(NOT in this build)"),
			S47SGrL::MapSize, S.MeanColour.R, S.MeanColour.G, S.MeanColour.B, S.MeanAO, bMaps ? TEXT("") : TEXT(", MAPS NOT MADE"), NEw,
			Ew[0] ? (bEwOpacity[0] ? (bEwTint[0] ? TEXT("Opacity+Tint") : TEXT("Opacity")) : TEXT("no Opacity")) : TEXT("MISSING"),
			Ew[1] ? (bEwOpacity[1] ? (bEwTint[1] ? TEXT("Opacity+Tint") : TEXT("Opacity")) : TEXT("no Opacity")) : TEXT("MISSING"),
			Ew[2] ? (bEwOpacity[2] ? (bEwTint[2] ? TEXT("Opacity+Tint") : TEXT("Opacity")) : TEXT("no Opacity")) : TEXT("MISSING"),
			NSnapped, NKept, NNoMat, NNoSurface, FabHas.Num() ? *FString::Join(FabHas, TEXT(" ")) : TEXT("none"), FabMissing.Num() ? *FString::Join(FabMissing, TEXT(" ")) : TEXT("none"));
		UE_LOG(LogS47StationGrime, Display, TEXT("S47 grime: placed %s%s%s"), *FString::Join(Said, TEXT(", ")), Skipped.Num() ? TEXT("; skipped ") : TEXT(""), *FString::Join(Skipped, TEXT(", ")));
	}
	if (K == S.Applied) return;
	// live: each decal's opacity times the strength; hidden at 0
	int32 NShown = 0;
	for (S47SGrL::FMade& Md : S.Made)
	{
		UDecalComponent* D = Md.Decal.Get();
		if (!D) continue;
		const bool bShow = K > 0;
		if (bShow && Md.bOpacity)
			if (UMaterialInstanceDynamic* Mid = Md.Mid.Get()) Mid->SetScalarParameterValue(TEXT("Opacity"), float(Md.Opacity * K));
		D->SetVisibility(bShow);
		D->SetHiddenInGame(!bShow);
		NShown += bShow ? 1 : 0;
	}
	if (S.Applied >= 0) UE_LOG(LogS47StationGrime, Display, TEXT("S47 grime: strength %.2f, %d of %d decals shown"), K, NShown, S.Made.Num());
	S.Applied = K;
}

bool S47StationGrime::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s station grime: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// the switches: the master times .Grime, clamped, 0 at either 0
	const double Nan = StrengthOf(std::numeric_limits<float>::quiet_NaN(), 1.f);
	Check(StrengthOf(1, 1) == 1 && StrengthOf(0, 1) == 0 && StrengthOf(1, 0) == 0 && FMath::IsNearlyEqual(StrengthOf(.5f, .5f), .25) && Nan == 0 && StrengthOf(2, -1) == 0 && StrengthOf(2, 2) == 1,
		TEXT("switches: s47.look.GasPhoto times s47.look.GasPhoto.Grime, 0 at either 0, NaN and out of range clamped"));
	// names round trip; Fab and wall kinds split every kind
	bool bNames = true;
	for (int32 I = 0; I < int32(EKind::Count); ++I)
	{
		EKind Back = EKind::Count;
		bNames &= S47SGrL::KindOf(KindName(EKind(I)), Back) && Back == EKind(I) && IsFab(EKind(I)) != IsWall(EKind(I));
	}
	for (int32 I = 0; I < int32(EFace::Count); ++I) { EFace Back = EFace::Count; bNames &= S47SGrL::FaceOf(FaceName(EFace(I)), Back) && Back == EFace(I); }
	Check(bNames && !IsFab(EKind::Count) && !IsWall(EKind::Count), TEXT("kind and face names read back; every kind is either a Fab1123 or an EastWing decal"));

	FConfig File;
	FString Error;
	const bool bFile = ReadFile(File, &Error);
	Lines.Add(FString::Printf(TEXT("PASS station grime: %s"), bFile ? TEXT("gas_grime.json read") : *FString::Printf(TEXT("%s, the defaults stand"), *Error)));
	const FConfig Def = FConfig::Defaults();
	const FConfig* Sets[] = { &Def, &File };
	for (const FConfig* Set : Sets)
	{
		const TCHAR* Which = Set == &Def ? TEXT("defaults") : TEXT("file");
		bool bKinds = true;
		for (int32 I = 0; I < int32(EKind::Count); ++I)
		{
			const FKindLook& L = Set->Kinds[I];
			bKinds &= S47SGrL::In(L.Colour.R, 0, 1.5) && S47SGrL::In(L.Colour.G, 0, 1.5) && S47SGrL::In(L.Colour.B, 0, 1.5) && S47SGrL::In(L.Opacity, 0, 1.5)
				&& S47SGrL::In(L.RoughScale, 0, 2) && S47SGrL::In(L.RoughAdd, -.5, .5) && S47SGrL::In(L.Fade, 0, 1) && S47SGrL::In(L.Tear, 0, 1) && S47SGrL::In(L.SpanM, .1, 10);
			// grime darkens: the Fab kinds' colours are dirt (under the cream tiles and the ceiling), never a light paint over the room
			if (IsFab(EKind(I))) bKinds &= FMath::Max3(L.Colour.R, L.Colour.G, L.Colour.B) <= .45f; // not GetMax: that counts alpha, which is 1
		}
		Check(bKinds, FString::Printf(TEXT("%s: every kind's colour, opacity, roughness, fade, tear and tile in range; the floor and ground kinds dark (no channel over .45)"), Which));
		TSet<FString> Ids;
		int32 NBad = 0, NHit = 0, NIn = 0, NOut = 0, NWater = 0, NBay = 0;
		TArray<FString> Bad;
		for (const FSpot& Sp : Set->Spots)
		{
			const FKindLook& L = Set->Kinds[FMath::Clamp(int32(Sp.Kind), 0, int32(EKind::Count) - 1)];
			bool bSpot = Sp.Kind != EKind::Count && !Sp.Id.IsEmpty() && !Ids.Contains(Sp.Id) && !Sp.Cause.IsEmpty()
				&& S47SGrL::In(Sp.R.X, .05, 9) && S47SGrL::In(Sp.R.Y, .05, 3) && S47SGrL::In(Sp.Opacity, .05, 1) && S47SGrL::In(Sp.Window, 0, 1)
				&& S47SGrL::In(Sp.Lift, 0, 2) && S47SGrL::In(Sp.Turn, -360, 360) && Sp.Face != EFace::Count;
			Ids.Add(Sp.Id);
			// the shop's inside (town.json gasStation's walls) and the service bay (floor 6.158, x 7973.0..7982.65, z 2078.0..2088.0):
			// inside spots in them, outside ones out of them; the ceiling's above the tubes
			const bool bInShop = Sp.At.X >= 7973.2 && Sp.At.X <= 7982.8 && Sp.At.Y >= 2066.2 && Sp.At.Y <= 2077.8;
			const bool bInBay = Sp.At.X >= 7973.0 && Sp.At.X <= 7982.65 && Sp.At.Y >= 2078.0 && Sp.At.Y <= 2088.0;
			const bool bInStation = bInShop || bInBay;
			bSpot &= Sp.bOutside ? (!bInStation || Sp.At.X > 7983.0) : bInStation;
			if (Sp.Kind == EKind::Water) { bSpot &= Sp.Y > 8.0 && !Sp.bOutside; ++NWater; }
			else if (bInBay && !Sp.bOutside) { bSpot &= Sp.Y > 6.0 && Sp.Y < 6.4; ++NBay; }
			else bSpot &= Sp.Y < 6.0;
			if (!bSpot) { ++NBad; Bad.Add(Sp.Id); }
			for (const FKeep& Kp : KeepOuts()) if (Conflicts(Sp, L, Kp)) { ++NHit; Bad.Add(FString::Printf(TEXT("%s by %s"), *Sp.Id, Kp.Name)); }
			(Sp.bOutside ? NOut : NIn) += 1;
		}
		Check(NBad == 0 && Set->Spots.Num() >= 30 && NIn >= 20 && NBay >= 5 && NOut >= 8 && NWater >= 1,
			FString::Printf(TEXT("%s: %d spots (%d inside, %d in bay, %d outside, %d at the ceiling vent), ids unique, each with a cause, sizes and opacities in range, inside the shop/bay or out of it as marked%s%s"),
				Which, Set->Spots.Num(), NIn, NBay, NOut, NWater, NBad ? TEXT("; bad: ") : TEXT(""), *FString::Join(Bad, TEXT(", "))));
		Check(NHit == 0, FString::Printf(TEXT("%s: no mark over a place the Night Shift lays something to pick up, the shop's light switch, the yard hopper or within 1.2 m of the shift's oil spill (%d keep-outs)"), Which, KeepOuts().Num()));
	}
	// the keep-out test itself: a lane over the cups conflicts, one a metre off does not; a wall band at the switch conflicts, below it not
	{
		FSpot Lane; Lane.Kind = EKind::Traffic; Lane.At = FVector2D(7978.2, 2068.45); Lane.Y = 5.446; Lane.R = FVector2D(1, .3);
		FSpot Off = Lane; Off.At.Y += 1.2;
		FSpot Band; Band.Kind = EKind::Scuff; Band.Face = EFace::NegZ; Band.At = FVector2D(7981.7, 2066.22); Band.Y = 5.446; Band.R = FVector2D(.3, .3); Band.Lift = 1.0;
		FSpot Low = Band; Low.Lift = 0;
		const FKindLook L = Def.Kinds[int32(EKind::Traffic)];
		const FKeep Cups = KeepOuts()[0];
		FKeep Switch = { TEXT("switch"), FVector(7981.70, 5.446 + 1.24, 2066.235), .3 };
		Check(Conflicts(Lane, L, Cups) && !Conflicts(Off, L, Cups) && Conflicts(Band, L, Switch) && !Conflicts(Low, L, Switch),
			TEXT("keep-out: a lane over the cups is caught, one 1.2 m off is not; a scuff at the switch's height is caught, one at the floor is not"));
	}
	// the decal boxes: a floor mark's box holds its turned ellipse and tear and is shallow; a wall band is rolled as EastWing's
	{
		FSpot Sp; Sp.Kind = EKind::Traffic; Sp.At = FVector2D(7980, 2067); Sp.Y = 5.446; Sp.R = FVector2D(1.7, .4); Sp.Turn = 30;
		const FKindLook& L = Def.Kinds[int32(EKind::Traffic)];
		FVector C, H; FRotator Rt;
		Box(Sp, L, true, C, Rt, H);
		const double A = FMath::DegreesToRadians(Sp.Turn);
		const double Ex = FMath::Sqrt(FMath::Square(Sp.R.X * FMath::Cos(A)) + FMath::Square(Sp.R.Y * FMath::Sin(A))) * 100.;
		const double Ey = FMath::Sqrt(FMath::Square(Sp.R.X * FMath::Sin(A)) + FMath::Square(Sp.R.Y * FMath::Cos(A))) * 100.;
		const bool bFloor = H.Y >= Ex && H.Z >= Ey && H.Y >= Ey && H.Z >= Ex && H.X <= 15. && Rt.Pitch == -90 && FVector::Dist(C, S47Three::ToUE(7980, 5.446, 2067)) < .01;
		FSpot Up = Sp; Up.Kind = EKind::Water; Up.Y = 8.5; Up.Window = .5;
		FVector Cu, Hu; FRotator Ru;
		Box(Up, Def.Kinds[int32(EKind::Water)], false, Cu, Ru, Hu);
		FSpot Wb; Wb.Kind = EKind::WallBase; Wb.Face = EFace::NegZ; Wb.At = FVector2D(7978, 2066.22); Wb.Y = 5.446; Wb.R = FVector2D(4.7, .28);
		FVector Cw, Hw; FRotator Rw;
		Box(Wb, Def.Kinds[int32(EKind::WallBase)], true, Cw, Rw, Hw);
		FSpot Ds = Wb; Ds.Kind = EKind::Dust; Ds.R = FVector2D(4.7, .2);
		FVector Cd, Hd; FRotator Rd;
		Box(Ds, Def.Kinds[int32(EKind::Dust)], true, Cd, Rd, Hd);
		Check(bFloor && Ru.Pitch == 90 && Hu.X >= 50. - 1e-6 && Rw.Yaw == -90 && Rw.Roll == 90 && FMath::IsNearlyEqual(Cw.Z, (5.446 + .28) * 100., 1e-6) && FMath::IsNearlyEqual(Hw.Z, 470., 1e-6)
			&& Rd.Pitch == -90 && Rd.Roll == 90 && FMath::IsNearlyEqual(Cd.Y, (2066.22 + .2) * 100., 1e-6),
			FString::Printf(TEXT("boxes: a turned lane's box %.0f x %.0f cm holds its ellipse (%.0f x %.0f), %.0f cm deep; the ceiling's projects up and reaches its window when not found; the wall band rolled 90 at %.0f cm, the dust strip 20 cm into the room"),
				H.Y, H.Z, Ex, Ey, H.X, Cw.Z - 5.446 * 100.));
	}
	// the region: Origin on the tile's corner, the centre back from it, the radii as given
	{
		FSpot Sp; Sp.Kind = EKind::Oil; Sp.At = FVector2D(7993.45, 2053.95); Sp.R = FVector2D(.48, .7);
		const FKindLook& L = Def.Kinds[int32(EKind::Oil)];
		FLinearColor O, Rg;
		Region(Sp, L, O, Rg);
		const double Span = L.SpanM;
		Check(FMath::IsNearlyEqual(double(O.R) + Rg.R, Sp.At.X, 1e-2) && FMath::IsNearlyEqual(double(O.G) + Rg.G, Sp.At.Y, 1e-2) && Rg.R >= 0 && Rg.R < Span + 1e-3 && Rg.G >= 0 && Rg.G < Span + 1e-3
			&& FMath::IsNearlyEqual(double(Rg.B), Sp.R.X, 1e-5) && FMath::IsNearlyEqual(double(Rg.A), Sp.R.Y, 1e-5) && (FMath::Fmod(double(O.R), Span) < 1e-2 || Span - FMath::Fmod(double(O.R), Span) < 1e-2),
			FString::Printf(TEXT("region: Origin %.2f %.2f on the %.1f m tile, the centre %.3f %.3f from it, radii %.2f %.2f"), O.R, O.G, Span, Rg.R, Rg.G, Rg.B, Rg.A));
	}
	// the maps: the same for a seed, tiling (the wrap no harder than the inside), never black, the dirt in the alpha
	{
		TArray<FColor> C1, O1, C2, O2;
		GrimeMaps(64, 7, C1, O1);
		GrimeMaps(64, 7, C2, O2);
		auto Lum = [](const FColor& C) { return (C.R * .2126 + C.G * .7152 + C.B * .0722) / 255.0; };
		constexpr int32 N = 64;
		double In = 0, Wrap = 0;
		for (int32 Y = 0; Y < N; ++Y)
		{
			for (int32 X = 0; X + 1 < N; ++X) In += FMath::Abs(Lum(C1[Y * N + X]) - Lum(C1[Y * N + X + 1]));
			Wrap += FMath::Abs(Lum(C1[Y * N + N - 1]) - Lum(C1[Y * N]));
			for (int32 X = 0; X < N; ++X) if (Y + 1 < N) In += FMath::Abs(Lum(C1[Y * N + X]) - Lum(C1[(Y + 1) * N + X]));
		}
		for (int32 X = 0; X < N; ++X) Wrap += FMath::Abs(Lum(C1[(N - 1) * N + X]) - Lum(C1[X]));
		In /= 2.0 * N * (N - 1); Wrap /= 2.0 * N;
		uint8 MinAo = 255, MinA = 255, MaxA = 0;
		for (const FColor& C : O1) MinAo = FMath::Min(MinAo, C.R);
		for (const FColor& C : C1) { MinA = FMath::Min(MinA, C.A); MaxA = FMath::Max(MaxA, C.A); }
		FLinearColor Mean; double MeanAo = 1;
		MapMeans(C1, O1, Mean, MeanAo);
		const FLinearColor Tint = TintFor(FLinearColor(.045f, .04f, .032f), Mean, MeanAo);
		const FLinearColor Back(Mean.R * float(MeanAo) * Tint.R, Mean.G * float(MeanAo) * Tint.G, Mean.B * float(MeanAo) * Tint.B, 1.f);
		Check(C1 == C2 && O1 == O2 && C1.Num() == N * N && Wrap <= 2.5 * In + .01 && MinAo >= uint8(.3f * 255.f) - 1 && MaxA > MinA + 60 && MinA >= 50
			&& FMath::IsNearlyEqual(Back.R, .045f, 1e-3f) && FMath::IsNearlyEqual(Back.B, .032f, 1e-3f) && Mean.R > .05f && Mean.R < .8f,
			FString::Printf(TEXT("maps: the same for a seed, tiling (wrap step %.4f against %.4f inside), AO never under .3 (%d/255), the dirt in alpha %d..%d; mean colour %.3f AO %.3f, the tint brings it to the colour wanted (%.4f %.4f %.4f)"),
				Wrap, In, MinAo, MinA, MaxA, Mean.R, MeanAo, Back.R, Back.G, Back.B));
	}
	Lines.Add(FString::Printf(TEXT("PASS station grime: drawn now at %.2f"), Strength()));
	return bOk;
}
