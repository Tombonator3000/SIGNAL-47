// Unreal-only original Blender antenna. Existing pointing, stories and beacon positions remain authoritative.
#include "S47AuthoredArray.h"
#include "S47Web.h"
#include "S47GroundCover.h"
#include "S47Three.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"

// ANYMACHINE-20261120 (object 2): a named namespace (unity builds).
namespace S47AuthoredArrayLocal
{
	// The AnyMachine dish (unreal/ArtSource/AnyMachineDish): a reflector on a steel pedestal and concrete foot, with drives, gearboxes
	// and a junction box. TOM-ANSWERS-20261123 (Tom 23 Nov, question 3: «15m»): on by default, about 15 m across like the authored array
	// (s47.look.AnyDishMetres), once its meshes are imported; until then the authored array stays (said in the log). 0 keeps the
	// authored VLA-style array, the look as before. Read when the world is built (Engine.ini [ConsoleVariables], or
	// -ini:Engine:[ConsoleVariables]:s47.look.AnyDish=0).
	TAutoConsoleVariable<int32> CvAnyDish(TEXT("s47.look.AnyDish"), 1,
		TEXT("ANYMACHINE: 1 (default, Tom 23 Nov) draws the array's 27 antennas as the AnyMachine dish (s47.look.AnyDishMetres across, 15 m; the red lamps, floods, follow aim and album framing use its axes) once /Game/RadioArray/AnyDish is imported, else the authored array stays. 0: the authored VLA-style array, as before. Read when the world is built."));
	// TOM-ANSWERS-20261123: the dish's size. The sheet's is 4 m; Tom chose the array's own size. The whole model is scaled about its
	// pivots (the foot on the ground, the axes and the lamp with it), so the drives and the junction box grow too.
	TAutoConsoleVariable<float> CvAnyMetres(TEXT("s47.look.AnyDishMetres"), 15.f,
		TEXT("ANYMACHINE (Tom 23 Nov: «15m»): the AnyMachine dish's reflector across, in metres, for the antennas of scale 0.85 (S-03 at 0.9 is a little larger): 15 (default, about the authored array's 15.3 m), clamped 4..18; 0: the sheet's 4 m, as built. Read when the world is built."));

	// DISH-LADDER-20261124 (Tom 24 Nov, 0.9.198: «leideren ser gigantisk ut ... de står på blokker»): the 15 m dish with its
	// hand-height parts at human size (ArtSource/AnyMachineDish + fix_ladder.py: ladders with 0.29-0.30 m rungs and a cage,
	// a walkway at the bearing, a 2 m door, a 0.6 x 0.8 m junction box) on a pad 0.30 m over the land instead of the
	// 1.75 m block, from /Game/RadioArray/AnyDish15. The same pivots and rig. 0: the d186 meshes, the whole model scaled.
	TAutoConsoleVariable<int32> CvAnyHuman(TEXT("s47.look.AnyDishHuman"), 1,
		TEXT("DISH-LADDER (Tom 24 Nov): 1 (default) draws the 15 m AnyMachine dish with human-size ladders, walkway, door and junction box on a low pad (/Game/RadioArray/AnyDish15, once imported, and only near 15 m: s47.look.AnyDishMetres 13.5..16.5); else the d186 meshes stay. 0: the d186 meshes, the whole 4 m model scaled up, on its block (0.9.186-0.9.198). Read when the world is built."));
	// fix_ladder.py's pad in the model's metres: its bottom (buried) and its top (0.30 m over the land at x3.75)
	constexpr double HumanPadBot = -0.20, HumanPadTop = (-0.62 + 0.30) / 3.75;

	// The build script's contract (anydish.py contract(): metres, pivots on the game's axes), for the sheet's 4 m dish. The meshes
	// are drawn AnySize times their size (S47AuthoredArray::AnySize): 1/0.85 makes the export's scale-0.85 dishes 4.0 m across, 15/3.4
	// makes them 15 m (S-03 at 0.9: 4.2 m and 15.9 m).
	constexpr double AnyAzY = 0.62;                       // azimuth bearing over the ground
	constexpr double AnyElY = 2.62;                       // elevation axle over the ground
	constexpr double AnyBeacon = 2.45;                    // the red lamp on the feed, from the axle
	constexpr double AnyBowl = 0.55 + 2.0 * 2.0 / (4 * 1.52);  // the rim's centre, from the axle
	constexpr double AnyRadius = 2.0;
	constexpr double AnyFootHalf = 0.85;                  // the concrete foot, half its side
	constexpr double AnyFootHeight = 0.30;                // the concrete foot's height
	// README "Tall": the reflector's lowest edge at elevation -5 (the game's lowest, AS47Web::PointDish) is 0.49 m over the ground,
	// about 1.03 m out from the azimuth axis (the boresight's own bowl and the rim's drop at -5 degrees)
	constexpr double AnyLowRim = 0.49, AnyLowOut = 1.03;
	// The export's walk box round each antenna's plinth (Content/WebData/manifest.json, walks.saro.colliders): 3.56 x its scale either
	// side of its middle (3.025 m at 0.85, 3.2 m at 0.9), and the walker's radius (AS47Walker::Radius)
	constexpr double ExportWalkHalf = 3.56, WalkerRadius = 0.27, Head = 1.8;

	const TCHAR* const LegacyNames[] = { TEXT("SM_Array_Base"), TEXT("SM_Array_Azimuth"), TEXT("SM_Array_Elevation") };
	const int32 LegacyLevels[] = { 0, 1, 2 };
	const TCHAR* const AnyNames[] = { TEXT("SM_AnyDish_Base"), TEXT("SM_AnyDish_Azimuth"), TEXT("SM_AnyDish_Elevation"), TEXT("SM_AnyDish_Dish") };
	const int32 AnyLevels[] = { 0, 1, 2, 2 };

	FString AnyPath(const TCHAR* Name, bool bHuman = false) { return FString::Printf(TEXT("/Game/RadioArray/%s/%s.%s"), bHuman ? TEXT("AnyDish15") : TEXT("AnyDish"), Name, Name); }
	// DISH-LADDER-20261124: the human-scale set is built for 15 m (x3.75 at 0.85); far from it its rungs would be wrong
	bool WantHuman(double Metres) { return CvAnyHuman.GetValueOnGameThread() == 1 && FMath::Abs(Metres - 15.0) <= 1.5; }
	// The land under a foot of half side H at (X, Z): the lowest and highest of nine points (corners, edge middles and middle)
	void LandUnder(double X, double Z, double H, double& Lo, double& Hi)
	{
		Lo = 1e9; Hi = -1e9;
		for (double Dx : {-H, 0., H}) for (double Dz : {-H, 0., H})
		{
			const double Y = S47GroundCover::SaroLand(X + Dx, Z + Dz);
			Lo = FMath::Min(Lo, Y); Hi = FMath::Max(Hi, Y);
		}
	}
}

double S47AuthoredArray::MetresFor(double CvarValue)
{
	return FMath::IsFinite(CvarValue) && CvarValue > 0 ? FMath::Clamp(CvarValue, 4.0, 18.0) : 4.0;
}

double S47AuthoredArray::AnyMetres()
{
	return MetresFor(double(S47AuthoredArrayLocal::CvAnyMetres.GetValueOnGameThread()));
}

double S47AuthoredArray::AnySize(double Metres)
{
	return Metres / (2 * S47AuthoredArrayLocal::AnyRadius * 0.85);
}

void AS47Web::BuildAuthoredArray(TFunctionRef<void(bool)> BeforeInstances)
{
	namespace AA = S47AuthoredArrayLocal;
	// Opt-out exists for reproducible before/after captures of the same packaged game.
	if (FParse::Param(FCommandLine::Get(), TEXT("S47LegacyArray")))
	{
		BeforeInstances(true); // validate the marker only; do not touch the legacy rig
		return;
	}
	const int32 Parent = Handle(TEXT("ext.dishArray.group"));
	if (!Nodes.IsValidIndex(Parent) || Dishes.IsEmpty()) return;
	// The AnyMachine dish when asked for and imported; otherwise the authored array as before.
	TArray<UStaticMesh*, TInlineAllocator<4>> Meshes;
	const TCHAR* const* Names = AA::LegacyNames;
	const int32* Levels = AA::LegacyLevels;
	bool bAny = false, bHuman = false;
	// TOM-ANSWERS-20261123: the dish's size (s47.look.AnyDishMetres; the sheet's 4 m at 0) and the meshes' scale for it
	const double AnyM = S47AuthoredArray::AnyMetres(), AnyK = S47AuthoredArray::AnySize(AnyM);
	if (AA::CvAnyDish.GetValueOnGameThread() == 1)
	{
		// (asked first, quietly: on by default, a missing import is one line below, not four loader warnings)
		// DISH-LADDER-20261124: the human-scale set first when asked for and imported, else the d186 set
		for (const bool bTry : { true, false })
		{
			if (bTry && !AA::WantHuman(AnyM)) continue;
			Meshes.Reset();
			for (const TCHAR* Name : AA::AnyNames)
				if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(AA::AnyPath(Name, bTry))))
					if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *AA::AnyPath(Name, bTry), nullptr, LOAD_NoWarn | LOAD_Quiet)) Meshes.Add(M);
			bAny = Meshes.Num() == int32(UE_ARRAY_COUNT(AA::AnyNames));
			if (bAny) { bHuman = bTry; break; }
			if (bTry) UE_LOG(LogTemp, Warning, TEXT("S47: AnyDish15 missing, the d186 dish is drawn (s47.look.AnyDishHuman 1, /Game/RadioArray/AnyDish15 has %d of 4 meshes: not imported or not cooked)"), Meshes.Num());
		}
		if (bAny) { Names = AA::AnyNames; Levels = AA::AnyLevels; }
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("S47: s47.look.AnyDish is 1 but /Game/RadioArray/AnyDish has %d of 4 meshes (not imported yet: unreal/ArtSource/AnyMachineDish/import.sh); the authored array stays"), Meshes.Num());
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
	// No legacy/asset early returns remain. Resolve the axes before seating the feet.
	BeforeInstances(false);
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
		DishRigNow.AzY = AA::AnyAzY * AnyK;
		DishRigNow.ElRise = (AA::AnyElY - AA::AnyAzY) * AnyK;
		DishRigNow.Beacon = AA::AnyBeacon * AnyK;
		DishRigNow.Bowl = AA::AnyBowl * AnyK;
		DishRigNow.Radius = AA::AnyRadius * AnyK;
		DishRigNow.Subject = AA::AnyElY * AnyK;
		DishRigNow.MeshScale = AnyK;
		DishRigNow.bHuman = bHuman;   // (DISH-LADDER-20261124: the self test reads it)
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
			const double HalfWidth = (bAny ? AA::AnyFootHalf * AnyK : .725) * D.Scale;
			double Bottom = S47GroundCover::SaroLand(X, Z);
			for (double Dx : {-HalfWidth, HalfWidth}) for (double Dz : {-HalfWidth, HalfWidth})
				Bottom = FMath::Min(Bottom, S47GroundCover::SaroLand(X + Dx, Z + Dz));
			// (TOM-ANSWERS-20261123: the AnyMachine foot is some 6 m across at 15 m: the edge middles too, so no dip under it is missed)
			if (bAny) { double Lo = 0, Hi = 0; AA::LandUnder(X, Z, HalfWidth, Lo, Hi); Bottom = FMath::Min(Bottom, Lo); }
			Bottom -= .08; // Bury the bottom under the rendered land, including the pad's edge.
			// (DISH-LADDER-20261124: the human-scale pad reaches 0.75 m into the land itself; only a dip under its bottom is filled)
			const double Top = bHuman ? AA::HumanPadBot * AnyK * D.Scale + .04 : .02 * D.Scale;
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
		UE_LOG(LogTemp, Display, TEXT("S47: AnyMachine array (s47.look.AnyDish 1, s47.look.AnyDishHuman %d): %d antennas, 4 instanced parts, reflector %.1f m across at scale 0.85 (s47.look.AnyDishMetres; meshes x%.3f), axes %.2f/%.2f m at scale 1, red lamp %.2f m out, foot %.2f m square"),
			bHuman ? 1 : 0, Dishes.Num(), AnyM, AnyK, DishRigNow.AzY, DishRigNow.AzY + DishRigNow.ElRise, DishRigNow.Beacon, 2 * AA::AnyFootHalf * AnyK);
	}
	else
	{
		UE_LOG(LogTemp, Display, TEXT("S47: original Blender array: %d antennas, 3 instanced assemblies, existing azimuth/elevation and beacons"), Dishes.Num());
	}
}

bool S47AuthoredArray::SelfTest(TArray<FString>& Lines, AS47Web* Web)
{
	namespace AA = S47AuthoredArrayLocal;
	bool bOk = true;
	auto Check = [&](bool bPass, const FString& What) { Lines.Add(FString::Printf(TEXT("%s anydish: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= bPass; };
	// The size: Tom's 15 m at the export's 0.85, the sheet's 4 m at 0 (as built), the switch on
	const double M = AnyMetres(), K = AnySize(M), S = .85;
	Check(FMath::IsNearlyEqual(2 * AA::AnyRadius * AnySize(MetresFor(15)) * S, 15.0, 1e-9) && FMath::IsNearlyEqual(AnySize(MetresFor(0)), 1 / .85, 1e-9)
		&& MetresFor(-1) == 4 && MetresFor(99) == 18 && FMath::IsNearlyEqual(2 * AA::AnyRadius * K * S, M, 1e-9),
		FString::Printf(TEXT("the reflector %.1f m across at scale 0.85 (%.1f m for S-03 at 0.9), meshes x%.3f; s47.look.AnyDishMetres %.1f (15 by default, 0 the sheet's 4 m), s47.look.AnyDish %d (1 by default, 0 the authored array)"),
			M, 2 * AA::AnyRadius * K * .9, K, AA::CvAnyMetres.GetValueOnGameThread(), AA::CvAnyDish.GetValueOnGameThread()));
	// The foot inside the export's walk box round the antenna, so no one walks into the concrete (the walker's radius kept off it)
	const double Foot = AA::AnyFootHalf * K * S, Box = AA::ExportWalkHalf * S;
	Check(Foot <= Box + AA::WalkerRadius, FString::Printf(TEXT("the foot %.2f m either side of the middle, the walk box %.2f m and the walker %.2f m round: %.2f m to spare"),
		Foot, Box, AA::WalkerRadius, Box + AA::WalkerRadius - Foot));
	// The reflector's lowest edge (elevation -5) over a head where one can stand: over 1.8 m, or inside the walk box where no one stands
	const double Low = AA::AnyLowRim * K * S, Out = AA::AnyLowOut * K * S;
	Check(Low >= AA::Head || Out <= Box, FString::Printf(TEXT("at elevation -5 the rim's lowest point is %.2f m up, %.2f m out from the axis (a head is %.1f m; the walk box %.2f m)"), Low, Out, AA::Head, Box));
	// DISH-LADDER-20261124: the human-scale pad (s47.look.AnyDishHuman 1) at most 0.35 m over the graded land (three Y -0.62) at this
	// size, for the antennas of 0.85 and S-03's 0.9 (a pure function of the model's pad and the scale; the world check is below)
	if (AA::WantHuman(M))
	{
		const double Over85 = AA::HumanPadTop * K * S + .62, Over90 = AA::HumanPadTop * K * .9 + .62;
		Check(FMath::Max(Over85, Over90) <= .35 && FMath::Min(Over85, Over90) >= .15, FString::Printf(TEXT("the AnyDish15 pad's top %.2f m over the graded land at scale 0.85, %.2f m at 0.9 (0.15..0.35 m; s47.look.AnyDishHuman 1)"), Over85, Over90));
	}
	if (!Web || Web->DishCount() == 0) { Lines.Add(TEXT("SKIP anydish: no array in this world (its dishes, their spacing and their footing are checked where one is built)")); return bOk; }
	// In the world, with the dish drawn: its own rig (the authored array's if the AnyMachine meshes are not imported)
	const AS47Web::FDishRig& R = Web->DishRig();
	const bool bAny = R.MeshScale != 1;
	if (!bAny) Lines.Add(FString::Printf(TEXT("SKIP anydish: the authored array is drawn (s47.look.AnyDish %d; /Game/RadioArray/AnyDish not imported, or switched off); its spacing below"), AA::CvAnyDish.GetValueOnGameThread()));
	// Clear of the others however each points: the furthest the reflector's rim or the red lamp reaches from its azimuth axis
	const double Reach = FMath::Max(R.Beacon, FMath::Sqrt(R.Bowl * R.Bowl + R.Radius * R.Radius));
	double Worst = 1e9; int32 WA = -1, WB = -1;
	for (int32 A = 0; A < Web->DishCount(); ++A) for (int32 B = A + 1; B < Web->DishCount(); ++B)
	{
		const double Gap = FVector2D::Distance(FVector2D(Web->DishX(A), Web->DishZ(A)), FVector2D(Web->DishX(B), Web->DishZ(B))) - Reach * (Web->DishScale(A) + Web->DishScale(B));
		if (Gap < Worst) { Worst = Gap; WA = A; WB = B; }
	}
	Check(Worst > 1, FString::Printf(TEXT("%d antennas, %s: each clear of the others at any pointing (reach %.2f m x scale from the axis; the closest pair %s and %s, %.1f m to spare)"),
		Web->DishCount(), bAny ? TEXT("the AnyMachine dish") : TEXT("the authored array"), Reach, *Web->DishId(WA), *Web->DishId(WB), Worst));
	if (!bAny) return bOk;
	// Each AnyMachine foot inside its own walk box (the export's colliders on SARO's walk), and seated: the land under it no higher than
	// half the foot's height above its bottom (the root's Y 0; the extension goes down to the lowest land)
	TArray<FS47Rect> NoWalk;
	const TArray<FS47Rect>& Walk = Web->HasWalkArea(TEXT("saro")) ? Web->CollidersMutable(TEXT("saro")) : NoWalk;
	int32 Boxed = 0, Seated = 0, LowPads = 0; double WorstBox = 1e9, WorstSeat = 1e9, HighestPad = -1e9; FString BadBox, BadSeat, BadPad;
	for (int32 I = 0; I < Web->DishCount(); ++I)
	{
		const double X = Web->DishX(I), Z = Web->DishZ(I), Half = AA::AnyFootHalf * R.MeshScale * Web->DishScale(I);
		// (its plinth's box: the largest under 12 m across that holds its middle)
		const FS47Rect* Own = nullptr;
		for (const FS47Rect& C : Walk)
			if (C.bEnabled && X > C.MinX && X < C.MaxX && Z > C.MinZ && Z < C.MaxZ && C.MaxX - C.MinX < 12 && C.MaxZ - C.MinZ < 12
				&& (!Own || (C.MaxX - C.MinX) * (C.MaxZ - C.MinZ) > (Own->MaxX - Own->MinX) * (Own->MaxZ - Own->MinZ))) Own = &C;
		const double Spare = Own ? FMath::Min(FMath::Min(X - Own->MinX, Own->MaxX - X), FMath::Min(Z - Own->MinZ, Own->MaxZ - Z)) + AA::WalkerRadius - Half : -1;
		if (Spare >= 0) ++Boxed; else if (BadBox.IsEmpty()) BadBox = Web->DishId(I);
		WorstBox = FMath::Min(WorstBox, Spare);
		double Lo = 0, Hi = 0;
		AA::LandUnder(X, Z, Half, Lo, Hi);
		double SeatSpare;
		if (R.bHuman)
		{
			// DISH-LADDER-20261124: the pad shows 0.15..0.45 m over the land all round (one step up to the ladder, no block)
			const double PadTop = AA::HumanPadTop * R.MeshScale * Web->DishScale(I);
			SeatSpare = FMath::Min((PadTop - .15) - Hi, Lo - (PadTop - .45));
			// and its top at most 0.35 m over the land at the dish's middle (the ladder's foot is one low step up)
			const double PadOver = PadTop - S47GroundCover::SaroLand(X, Z);
			if (PadOver <= .35) ++LowPads; else if (BadPad.IsEmpty()) BadPad = Web->DishId(I);
			HighestPad = FMath::Max(HighestPad, PadOver);
		}
		else
			SeatSpare = .5 * AA::AnyFootHeight * R.MeshScale * Web->DishScale(I) - (Hi - .02 * Web->DishScale(I));
		if (SeatSpare >= 0) ++Seated; else if (BadSeat.IsEmpty()) BadSeat = Web->DishId(I);
		WorstSeat = FMath::Min(WorstSeat, SeatSpare);
	}
	Check(Boxed == Web->DishCount(), FString::Printf(TEXT("%d of %d AnyMachine feet inside their walk box with the walker's radius (%.2f m to spare at the tightest)%s"),
		Boxed, Web->DishCount(), WorstBox, BadBox.IsEmpty() ? TEXT("") : *(TEXT("; not: ") + BadBox)));
	Check(Seated == Web->DishCount(), FString::Printf(TEXT("%d of %d AnyMachine feet seated: the land under each no higher than half the foot over its bottom (%.2f m to spare at the worst)%s"),
		Seated, Web->DishCount(), WorstSeat, BadSeat.IsEmpty() ? TEXT("") : *(TEXT("; not: ") + BadSeat)));
	if (R.bHuman)
		Check(LowPads == Web->DishCount(), FString::Printf(TEXT("%d of %d AnyDish15 pads at most 0.35 m over the land at the dish's middle (%.2f m at the highest)%s"),
			LowPads, Web->DishCount(), HighestPad, BadPad.IsEmpty() ? TEXT("") : *(TEXT("; not: ") + BadPad)));
	else if (AA::WantHuman(M))
		Lines.Add(TEXT("SKIP anydish: s47.look.AnyDishHuman is 1 but the d186 dish is drawn (/Game/RadioArray/AnyDish15 not imported or not cooked); its pad height is checked where it is drawn"));
	return bOk;
}
