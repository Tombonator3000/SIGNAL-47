// Unreal-only original Blender antenna. Existing pointing, stories and beacon positions remain authoritative.
#include "S47Web.h"
#include "S47GroundCover.h"
#include "S47Three.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"

// ANYMACHINE-20261120 (object 2): a named namespace (unity builds).
namespace S47AuthoredArrayLocal
{
	// The AnyMachine dish (unreal/ArtSource/AnyMachineDish): a 4 m reflector on a steel pedestal and
	// concrete foot, the drives, gearboxes and junction box at hand height. 0 keeps the authored
	// VLA-style array, the look Tom has seen; switch on after the import has been seen. Read when the
	// world is built (Engine.ini [ConsoleVariables], or -ini:Engine:[ConsoleVariables]:s47.look.AnyDish=1).
	TAutoConsoleVariable<int32> CvAnyDish(TEXT("s47.look.AnyDish"), 0,
		TEXT("ANYMACHINE: 1 draws the array's 27 antennas as the AnyMachine dish (4 m, drives and junction box at hand height; the red lamps, floods, follow aim and album framing use its axes). 0: the authored VLA-style array (default). Read when the world is built."));

	// The build script's contract (anydish.py contract(): metres, pivots on the game's axes). The
	// meshes are drawn 1/0.85 times their size so the export's scale-0.85 dishes are 4.0 m across
	// (S-03 at 0.9: 4.2 m).
	constexpr double AnySize = 1.0 / 0.85;
	constexpr double AnyAzY = 0.62;                       // azimuth bearing over the ground
	constexpr double AnyElY = 2.62;                       // elevation axle over the ground
	constexpr double AnyBeacon = 2.45;                    // the red lamp on the feed, from the axle
	constexpr double AnyBowl = 0.55 + 2.0 * 2.0 / (4 * 1.52);  // the rim's centre, from the axle
	constexpr double AnyRadius = 2.0;
	constexpr double AnyFootHalf = 0.85;                  // the concrete foot, half its side

	const TCHAR* const LegacyNames[] = { TEXT("SM_Array_Base"), TEXT("SM_Array_Azimuth"), TEXT("SM_Array_Elevation") };
	const int32 LegacyLevels[] = { 0, 1, 2 };
	const TCHAR* const AnyNames[] = { TEXT("SM_AnyDish_Base"), TEXT("SM_AnyDish_Azimuth"), TEXT("SM_AnyDish_Elevation"), TEXT("SM_AnyDish_Dish") };
	const int32 AnyLevels[] = { 0, 1, 2, 2 };
}

void AS47Web::BuildAuthoredArray()
{
	namespace AA = S47AuthoredArrayLocal;
	// Opt-out exists for reproducible before/after captures of the same packaged game.
	if (FParse::Param(FCommandLine::Get(), TEXT("S47LegacyArray"))) return;
	const int32 Parent = Handle(TEXT("ext.dishArray.group"));
	if (!Nodes.IsValidIndex(Parent) || Dishes.IsEmpty()) return;
	// The AnyMachine dish when asked for and imported; otherwise the authored array as before.
	TArray<UStaticMesh*, TInlineAllocator<4>> Meshes;
	const TCHAR* const* Names = AA::LegacyNames;
	const int32* Levels = AA::LegacyLevels;
	bool bAny = false;
	if (AA::CvAnyDish.GetValueOnGameThread() == 1)
	{
		for (const TCHAR* Name : AA::AnyNames)
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/RadioArray/AnyDish/%s.%s"), Name, Name))) Meshes.Add(M);
		bAny = Meshes.Num() == int32(UE_ARRAY_COUNT(AA::AnyNames));
		if (bAny) { Names = AA::AnyNames; Levels = AA::AnyLevels; }
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("S47: s47.look.AnyDish is 1 but /Game/RadioArray/AnyDish has %d of 4 meshes; the authored array stays"), Meshes.Num());
			Meshes.Reset();
		}
	}
	const int32 Parts = int32(bAny ? UE_ARRAY_COUNT(AA::AnyNames) : UE_ARRAY_COUNT(AA::LegacyNames));
	if (!bAny)
	{
		for (int32 Level = 0; Level < Parts; ++Level)
		{
			UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/RadioArray/Dish/%s.%s"), Names[Level], Names[Level]));
			if (!M)
			{
				UE_LOG(LogTemp, Error, TEXT("S47: original array asset missing: %s; retaining complete legacy array"), Names[Level]);
				return;
			}
			Meshes.Add(M);
		}
	}
	// Hide only the nine original instanced parts; beacons and all gameplay handles stay in place.
	for (const FDishPart& Part : DishParts)
	{
		if (!Nodes.IsValidIndex(Part.Node)) continue;
		SetVisible(Part.Node, false);
		if (UPrimitiveComponent* Old = Cast<UPrimitiveComponent>(Nodes[Part.Node].Comp.Get()))
			Old->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	DishParts.Reset();
	for (int32 K = 0; K < Parts; ++K)
	{
		UInstancedStaticMeshComponent* Instances = NewObject<UInstancedStaticMeshComponent>(this, Names[K]);
		Instances->SetupAttachment(Nodes[Parent].Comp.Get());
		Instances->SetMobility(EComponentMobility::Movable);
		Instances->SetStaticMesh(Meshes[K]);
		Instances->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Instances->SetCollisionResponseToAllChannels(ECR_Ignore);
		Instances->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Instances->SetCastShadow(true);
		Instances->RegisterComponent();
		FDishPart Part;
		Part.Node = AdoptNode(Instances, Parent, Names[K]);
		Part.Level = Levels[K];
		for (int32 I = 0; I < Dishes.Num(); ++I)
		{
			Instances->AddInstance(FTransform::Identity);
			Part.DishIdx.Add(I);
		}
		DishParts.Add(MoveTemp(Part));
	}
	// The AnyMachine dish turns on its own axes: DrawDishes, the red lamps, the floods' aim, the
	// follow aim and the album read them from here (the defaults are the authored array's).
	if (bAny)
	{
		DishRigNow.AzY = AA::AnyAzY * AA::AnySize;
		DishRigNow.ElRise = (AA::AnyElY - AA::AnyAzY) * AA::AnySize;
		DishRigNow.Beacon = AA::AnyBeacon * AA::AnySize;
		DishRigNow.Bowl = AA::AnyBowl * AA::AnySize;
		DishRigNow.Radius = AA::AnyRadius * AA::AnySize;
		DishRigNow.Subject = AA::AnyElY * AA::AnySize;
		DishRigNow.MeshScale = AA::AnySize;
	}
	// The authored plinths end at root Y=0, while the graded array ground is
	// Y=-0.62. Extend only their concrete below grade: the moving assemblies,
	// feed/beacon coordinates and story sight lines keep their established pivots.
	UMaterialInterface* Concrete = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RadioArray/Dish/Materials/M_Array_Concrete.M_Array_Concrete"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube && Concrete)
	{
		UInstancedStaticMeshComponent* Footings = NewObject<UInstancedStaticMeshComponent>(this, TEXT("ArrayGroundFootings"));
		Footings->SetupAttachment(Nodes[Parent].Comp.Get());
		Footings->SetMobility(EComponentMobility::Movable);
		Footings->SetStaticMesh(Cube);
		Footings->SetMaterial(0, Concrete); // FBX compresses unused slots; resolve the original by asset identity.
		Footings->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Footings->SetCollisionResponseToAllChannels(ECR_Ignore);
		Footings->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Footings->SetCastShadow(true);
		Footings->RegisterComponent();
		AdoptNode(Footings, Parent, TEXT("ArrayGroundFootings"));
		for (const FDish& D : Dishes) for (double SideX : {-1., 1.}) for (double SideZ : {-1., 1.})
		{
			// (the AnyMachine dish stands on one centred foot: one extension, under it)
			if (bAny && (SideX > 0 || SideZ > 0)) continue;
			const double Off = bAny ? 0. : 2.35 * D.Scale;
			const double X = D.X + SideX * Off, Z = D.Z + SideZ * Off;
			const double HalfWidth = (bAny ? AA::AnyFootHalf * AA::AnySize : .725) * D.Scale;
			double Bottom = S47GroundCover::SaroLand(X, Z);
			for (double Dx : {-HalfWidth, HalfWidth}) for (double Dz : {-HalfWidth, HalfWidth})
				Bottom = FMath::Min(Bottom, S47GroundCover::SaroLand(X + Dx, Z + Dz));
			Bottom -= .08; // Bury the bottom under the rendered land, including the pad's edge.
			const double Top = .02 * D.Scale;
			if (Bottom >= Top) continue;
			Footings->AddInstance(FTransform(FQuat::Identity,
				S47Three::ToUE(FVector(X, (Top + Bottom) * .5, Z)),
				FVector(HalfWidth * 2, HalfWidth * 2, Top - Bottom)));
		}
		UE_LOG(LogTemp, Display, TEXT("S47: array foundations seated: %d concrete extensions on terrain"), Footings->GetInstanceCount());
	}

	DrawDishes();
	if (bAny)
	{
		UE_LOG(LogTemp, Display, TEXT("S47: AnyMachine array (s47.look.AnyDish 1): %d antennas, 4 instanced parts, axes %.2f/%.2f m at scale 1, red lamp %.2f m out"),
			Dishes.Num(), DishRigNow.AzY, DishRigNow.AzY + DishRigNow.ElRise, DishRigNow.Beacon);
	}
	else
	{
		UE_LOG(LogTemp, Display, TEXT("S47: original Blender array: %d antennas, 3 instanced assemblies, existing azimuth/elevation and beacons"), Dishes.Num());
	}
}
