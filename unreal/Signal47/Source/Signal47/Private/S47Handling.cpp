#include "S47Handling.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Fatigue.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FxPass.h"
#include "S47Gamepad.h"
#include "S47Json.h"
#include "S47Night.h"
#include "S47Seen.h"
#include "S47Sky.h"
#include "S47Stress.h"
#include "S47WorldLife.h"
#include "Dom/JsonObject.h"
#include "S47FreeformWorld.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Noise.h"
#include "S47Props.h"
#include "S47RoswellBrain.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "CollisionShape.h"
#include "NiagaraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#include <limits>
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Handling, Log, All);

namespace
{
	// GEAR-MODELS-20261115: the Gear20261122 cigarette's ember (its Ember slot; the master has no EmissivePower, so the glow is its colour)
	TAutoConsoleVariable<float> CvGearEmber(TEXT("s47.gear.EmberGlow"), 8.f, TEXT("GEAR-MODELS-20261115: the Gear20261122 cigarette's ember (s47.gear.Models): its emissive at a fresh coal at rest; a draw about twice that, the lighter's flame more. 8 as the import rows start it. 0: dark."));
	const FLinearColor GearFlameTint(1.f, 1.4f, 2.f); // the lighter's flame catching: yellower than the coal's own orange (its map)
	// SMOKE-EMBER-20261122
	TAutoConsoleVariable<int32> CvPauseSmoke(TEXT("s47.pause.Smoke"), 1, TEXT("The cigarette's ember (Freeform): 1 at night a small orange light at the coal that flickers and flares at each draw, and outdoors in the dark a little of their attention from week two; 0 neither, as before. The smoke break's pause is the coffee's either way."));
	// N-36
	TAutoConsoleVariable<int32> CvDreadMugPoured(TEXT("s47.dread.MugPoured"), 1, TEXT("N-36: at SARO, out of sight and found later, your own mug stands full on the console desk with the coffee still hot (steam), set there while you were away. A hot mug at rest steams. 1 on, 0 the old behaviour (no such moving, no steam)."));
	const FS47Handling::FKindDef HandKinds[] = {
		// a stone the size of a fist, a coffee can, a cardboard carton, a slatted crate
		{ TEXT("stone"), TEXT("stone"), 0.45, FVector(5.5, 4.5, 3.8), 0x857868, .92f, .30, .45, 1.0, false },
		{ TEXT("can"), TEXT("coffee can"), 0.30, FVector(5.2, 5.2, 6.5), 0x8f908a, .38f, .42, .30, 1.25, false },
		{ TEXT("box"), TEXT("cardboard box"), 2.2, FVector(20, 15, 14), 0xa3865a, .95f, .12, .65, .6, true },
		{ TEXT("crate"), TEXT("wooden crate"), 9.0, FVector(30, 22, 21), 0x7a5f3e, .85f, .10, .70, 1.4, true },
		// VISIBLE-GEAR-20261114: SARO's mug (white, the name in brown), a cigarette, and the glass ashtray on the stoop (never picked up)
		{ TEXT("mug"), TEXT("mug"), 0.35, FVector(4.2, 4.2, 5.0), 0xe8e2d4, .35f, .20, .45, 1.1, false },
		{ TEXT("cigarette"), TEXT("cigarette"), 0.001, FVector(.45, .45, 4.2), 0xf2efe6, .8f, .15, .70, .05, false },
		{ TEXT("ashtray"), TEXT("ashtray"), 1.2, FVector(6.5, 6.5, 1.6), 0x5a4630, .25f, .10, .60, .8, false },
	};
	static_assert(UE_ARRAY_COUNT(HandKinds) == int32(FS47Handling::EKind::Count), "a definition for each kind");
	constexpr double HandGravity = 980.0;   // cm/s^2
	constexpr double HandMaxLoose = 10;      // stones off the ground kept at once; the oldest is the next one picked up
	const TCHAR* const HandPutId = TEXT("phys:put");
	const TCHAR* const HandPocketArea = TEXT("pocket"); // a stone in the pocket is in no area: hidden, and answers nothing
	constexpr double HandKnockEvery = .9;   // metres run between two knocks of the stones in the pocket
	// VISIBLE-GEAR-20261114: the ashtray beside the butt can on the fire exit's stoop (three-space floor point); how near the stoop is
	// a pause there; how far a still player may sway; how long a run spills (seconds); how long after the last run the spilt coffee is
	// emptied in FS47Fatigue (FS47Fatigue::SpillMug).
	// GEAR-MESHES-20261114: against the wall on the stoop's south side, clear of the fire exit's door (its canopy at z 5.7, S47ExteriorFixtures)
	// and across the door from the butt can
	const FVector HandTrayAt(-6.62, 0, 5.08);
	constexpr double HandStoopReach = 3.5, HandStillSway = .25, HandSpillRun = .45, HandSpillSettle = 16;
	// (the coffee lies on the mug's top, inside its rim: a basic cylinder has no hollow to stand in)
	constexpr int32 HandTrayShown = 6; // ends shown in the ashtray at most
	// GEAR-MESHES-20261114: the free models (Content/Free, CC0/CC-BY, Tools/freemodels; not in Git): loaded when this build has them,
	// else the basic shapes stand in as before (S47RecordsRoom's AshtrayPackage). Bounds in their own centimetres, pivot at the
	// middle of the base (Content/Free/free_models.json); their axes are three's mapped as S47Three::ToUE (x, z, y), measured on the
	// prepared glTFs: the mug's rim centre (-1.17, -1.26) with its handle toward 52.6 degrees, the cigarette lying along
	// (0.766, -0.643) and its end along (0.346, 0.938).
	const TCHAR* const HandCupModel = TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup");
	const TCHAR* const HandCigModel = TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Cigarette_Normal_25");
	const TCHAR* const HandStubModel = TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Cigarette_Stub_Straight_29");
	const TCHAR* const HandBentModel = TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Cigarette_Stub_Bent_28");
	const TCHAR* const HandTrayModel = TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Ashtray_27");
	const TCHAR* const HandAshModel = TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_Ashtray_Ash_30");
	const TCHAR* const HandPackModel = TEXT("/Game/Free/Office/office_assets_radio/StaticMeshes/office_assets_radio_CigarettePack_Brown_31");
	// GEAR-MODELS-20261115: in a run from the editor (UnrealEditor -game, as the developer runs and the gear shots are) a mesh just
	// loaded is still being built on a worker; the old `!IsCompiling()` then turned every free model down at SARO's build, once, and
	// the basic shapes stood in for good. Its build is finished here instead (a cooked game has nothing to build).
	UStaticMesh* HandFree(const TCHAR* Package)
	{
		if (!FPackageName::DoesPackageExist(Package)) return nullptr;
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(FString(Package) + TEXT(".") + FPackageName::GetShortName(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
#if WITH_EDITOR
		if (Mesh && Mesh->IsCompiling()) { TArray<UStaticMesh*> Pending = { Mesh }; FStaticMeshCompilingManager::Get().FinishCompilation(Pending); }
#endif
		return IsValid(Mesh) && !Mesh->IsCompiling() ? Mesh : nullptr;
	}
	// one line per thing at SARO's build: which mesh it is drawn with
	const TCHAR* HandWhich(const TCHAR* Package) { return HandFree(Package) ? Package : TEXT("basic shape (no free model in this build)"); }
	const FVector HandCupMin(-5.6, -6.2, 0), HandCupMax(4.1, 5.7, 10.5), HandCupRim(-1.17, -1.26, 9.3);
	constexpr double HandCupHandleDeg = 52.6, HandCupRimCm = 8.2;
	const FVector HandCigAxis(.766, -.643, 0), HandCigMid(0, 0, .6), HandStubAxis(.346, .938, 0), HandStubMid(0, .1, .9);
	const FVector HandTrayHalf(5.5, 5.5, 1.25);
	constexpr double HandEndShort = .6; // an end against a whole cigarette
	bool HandLive(const UObject* O) { return IsValid(O) && !O->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed); }
	// Unreal: X forward, Y right, Z up. The view's right hand.
	FVector HandRight(const FVector& Fwd) { return FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal(); }
	FVector HandFlat(const FVector& V) { const FVector F(V.X, V.Y, 0); return F.IsNearlyZero() ? FVector(1, 0, 0) : F.GetSafeNormal(); }
}

const FS47Handling::FKindDef& FS47Handling::Def(EKind K) { return HandKinds[FMath::Clamp(int32(K), 0, int32(EKind::Count) - 1)]; }

FS47Handling::~FS47Handling() { Life.Reset(); Release(true); }

// ---------- the rules ----------

double FS47Handling::ChargeOf(double HeldSeconds)
{
	if (!FMath::IsFinite(HeldSeconds)) return 0;
	// a tap is a put-down; after that the arm comes back over a second
	return FMath::Clamp((HeldSeconds - 0.18) / 0.95, 0.0, 1.0);
}

double FS47Handling::ThrowSpeed(double Mass, double Charge)
{
	const double C = FMath::Clamp(FMath::IsFinite(Charge) ? Charge : 0.0, 0.0, 1.0);
	// A good arm puts some 14 m/s into a stone; a heavier thing gets the same push, so it leaves slower (about as the square root).
	const double Arm = FMath::Clamp(14.0 / FMath::Sqrt(FMath::Max(Mass, 0.1) / 0.45), 1.6, 15.0);
	return Arm * (0.22 + 0.78 * C);
}

double FS47Handling::FollowRate(double Mass) { return FMath::Clamp(15.0 / FMath::Sqrt(1.0 + FMath::Max(Mass, 0.0)), 3.2, 14.0); }

double FS47Handling::WalkScale(double Mass) { return Mass <= 1.0 ? 1.0 : FMath::Clamp(1.0 - 0.045 * (Mass - 1.0), 0.6, 1.0); }

double FS47Handling::Loudness(EKind Kind, ESurface Surface, double ImpactMps)
{
	if (!FMath::IsFinite(ImpactMps) || ImpactMps <= 0) return 0;
	static const double Surf[] = { 0.85, 1.15, 1.05, 1.5, 0.4 }; // dirt, hard, wood, metal, soft
	const double S = Surf[FMath::Clamp(int32(Surface), 0, 4)];
	return FMath::Clamp(FMath::Min(ImpactMps / 7.0, 1.3) * Def(Kind).Loud * S, 0.0, 2.0);
}

const TCHAR* FS47Handling::SurfaceName(ESurface S)
{
	switch (S) { case ESurface::Hard: return TEXT("concrete"); case ESurface::Wood: return TEXT("wood"); case ESurface::Metal: return TEXT("metal"); case ESurface::Soft: return TEXT("carpet"); default: return TEXT("dirt"); }
}

// ---------- the pocket's rules (STONE-POCKET-20261109) ----------

FS47Handling::EEmpty FS47Handling::EmptyHanded(bool bThingInView, int32 InPocket)
{
	// a loose thing in view is what the hand is reached out for; else the pocket first, the ground after it
	if (bThingInView) return EEmpty::PickUpInView;
	return InPocket > 0 ? EEmpty::FromPocket : EEmpty::OffTheGround;
}

FS47Handling::ETap FS47Handling::Tapped(EKind InHand, int32 InPocket)
{
	return InHand == EKind::Stone && InPocket >= 0 && InPocket < PocketSize ? ETap::IntoPocket : ETap::SetDown;
}

FString FS47Handling::PocketLine(int32 InPocket)
{
	switch (FMath::Clamp(InPocket, 0, PocketSize))
	{
	case 1: return TEXT("A stone in your pocket.");
	case 2: return TEXT("Two stones in your pocket.");
	case 3: return TEXT("Three stones in your pocket. It is full.");
	default: return FString();
	}
}

bool FS47Handling::Rattles(int32 InPocket, double Mps, double WalkMps, bool bInAir)
{
	if (InPocket <= 0) return false;
	if (bInAir) return true;
	return FMath::IsFinite(Mps) && FMath::IsFinite(WalkMps) && WalkMps > 0 && Mps > WalkMps * 1.25;
}

// ---------- VISIBLE-GEAR-20261114: the rules of the mug, the cigarette and what shows ----------

bool FS47Handling::Spills(double Mps, double WalkMps, bool bInAir)
{
	// as the stones knock in the pocket: running or in the air; walking with it is fine
	return bInAir || (FMath::IsFinite(Mps) && FMath::IsFinite(WalkMps) && WalkMps > 0 && Mps > WalkMps * 1.25);
}

double FS47Handling::CoalGlow(double Burn, double DrawLeft)
{
	if (!FMath::IsFinite(Burn) || Burn >= 1 || Burn < 0) return 0;
	// a coal that dulls a little as it goes down, and flares at a draw (DrawLeft: seconds of the draw left, 1.5 at its start)
	const double Base = .45 - .1 * Burn;
	const double Draw = FMath::IsFinite(DrawLeft) && DrawLeft > 0 ? FMath::Sin(FMath::Clamp(DrawLeft / 1.5, 0.0, 1.0) * UE_DOUBLE_PI) : 0.0;
	return FMath::Clamp(Base + .55 * Draw, 0.0, 1.0);
}

S47HeldView::EGear FS47Handling::GearOf(EKind K)
{
	using G = S47HeldView::EGear;
	switch (K)
	{
	case EKind::Stone: return G::Stone;
	case EKind::Can: return G::Can;
	case EKind::Box: return G::Box;
	case EKind::Crate: return G::Crate;
	case EKind::Cup: return G::Cup;
	case EKind::Cigarette: return G::Cigarette;
	default: return G::Count;
	}
}

S47HeldView::EGear FS47Handling::HeldGear() const { return Items.IsValidIndex(Held) ? GearOf(Items[Held].Kind) : S47HeldView::EGear::Count; }

double FS47Handling::Now() const { return M && M->Freeform ? M->Freeform->Clock() : Clock; }

int32 FS47Handling::Coffee() const { return bSpilled ? 0 : FMath::Max(0, MugSeen); }

bool FS47Handling::AtStoop() const
{
	if (!M || !M->Player || !M->Web || M->Web->Area() != TEXT("saro") || M->Space != TEXT("yard") || !Items.IsValidIndex(TrayIndex)) return false;
	if (M->World && M->World->bDriving) return false;
	const FVector T = S47Three::ToThree(Items[TrayIndex].Loc);
	return FVector2D::Distance(FVector2D(T.X, T.Z), FVector2D(M->Player->Pos.X, M->Player->Pos.Z)) < HandStoopReach;
}

// ---------- the world ----------

bool FS47Handling::Live() const
{
	return M && !IsEngineExitRequested() && !IsGarbageCollecting() && HandLive(M) && HandLive(M->Web.Get()) && HandLive(M->Player.Get()) && M->Web->GetWorld();
}

FString FS47Handling::HeldName() const { return Items.IsValidIndex(Held) ? FString(Def(Items[Held].Kind).Name) : FString(); }

FString FS47Handling::PutLabel() const
{
	if (!Items.IsValidIndex(Held)) return FString();
	const FString Key = S47Keys::Label(TEXT("throw"));
	// VISIBLE-GEAR-20261114: Use drinks the coffee or draws on the cigarette; the throw key's tap sets it down
	const EKind K = Items[Held].Kind;
	const TCHAR* First = K == EKind::Cup && Coffee() > 0 ? TEXT("Drink the coffee") : K == EKind::Cigarette && bLit ? TEXT("Take a draw") : nullptr;
	if (First)
	{
		// RT-DRINK-20261115: with the pad the right trigger drinks (the camera down), and the prompt says so
		if (RtDrinks(K, Coffee(), bLit, CameraUp(), S47Gamepad::UsingGamepad()))
		{
			const FString Rt = S47Keys::Label(TEXT("shutter"));
			const FString Line = Rt.IsEmpty() ? FString(First) : FString::Printf(TEXT("%s %s"), *Rt, First);
			return Key.IsEmpty() ? Line : FString::Printf(TEXT("%s / tap %s to set the %s down, hold to throw"), *Line, *Key, *HeldName());
		}
		if (Key.IsEmpty()) return First;
		return FString::Printf(TEXT("%s / tap %s to set the %s down, hold to throw"), First, *Key, *HeldName());
	}
	if (K == EKind::Cigarette && !bLit) return Key.IsEmpty() ? FString(TEXT("Drop the cigarette end")) : FString::Printf(TEXT("Drop the cigarette end / hold %s to flick it away"), *Key);
	if (Key.IsEmpty()) return FString::Printf(TEXT("Set the %s down"), *HeldName());
	// STONE-POCKET-20261109: a stone, with room in the pocket, goes into it with a tap
	if (Tapped(Items[Held].Kind, PocketItems.Num()) == ETap::IntoPocket) return FString::Printf(TEXT("Set the %s down / tap %s to pocket it, hold to throw"), *HeldName(), *Key);
	return FString::Printf(TEXT("Set the %s down / hold %s to throw"), *HeldName(), *Key);
}

FCollisionQueryParams FS47Handling::Query(const FItem* Self) const
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Handling), true);
	if (M && M->Player) Q.AddIgnoredActor(M->Player.Get());
	auto Skip = [&Q](const FItem& It)
	{
		if (UStaticMeshComponent* C = It.Comp.Get()) Q.AddIgnoredComponent(C);
		for (const auto& P : It.Parts) if (P.IsValid()) Q.AddIgnoredComponent(P.Get());
	};
	if (Self) Skip(*Self);
	if (Items.IsValidIndex(Held)) Skip(Items[Held]);
	return Q;
}

double FS47Handling::FloorUnder(const FVector& AtUE) const
{
	if (!M || !M->Player) return std::numeric_limits<double>::quiet_NaN();
	const FVector P = S47Three::ToThree(AtUE);
	double Y = AS47Props::FloorAt(P.X, P.Z);
	if (FMath::IsNaN(Y) && M->Player->LandFloor) Y = M->Player->LandFloor(P.X, P.Z);
	if (FMath::IsNaN(Y) && M->Player->Floor) Y = M->Player->Floor(P.X, P.Z);
	return FMath::IsFinite(Y) ? Y * 100.0 : std::numeric_limits<double>::quiet_NaN();
}

double FS47Handling::HalfUp(const FItem& It, const FVector& Up) const
{
	const FVector H = It.Half;
	return FMath::Abs(FVector::DotProduct(It.Q.GetAxisX(), Up)) * H.X + FMath::Abs(FVector::DotProduct(It.Q.GetAxisY(), Up)) * H.Y + FMath::Abs(FVector::DotProduct(It.Q.GetAxisZ(), Up)) * H.Z;
}

bool FS47Handling::Walkable(const FVector& AtUE) const
{
	if (!M || !M->Player) return true;
	const FVector P = S47Three::ToThree(AtUE);
	return M->Player->Walkable(P.X, P.Z);
}

// What a thrown thing can meet: what is drawn and solid. A hidden proxy (an interaction box, an invisible wall) or a see-through
// light shaft answers the Visibility channel too, and a stone must neither bounce off nor come to rest on it.
bool FS47Handling::Solid(const UPrimitiveComponent* C)
{
	if (!C) return true;
	if (!C->IsVisible() || C->bHiddenInGame) return false;
	if (const UMaterialInterface* Mat = C->GetMaterial(0))
	{
		const EBlendMode B = Mat->GetBlendMode();
		if (B == BLEND_Translucent || B == BLEND_Additive || B == BLEND_Modulate) return false;
	}
	return true;
}

bool FS47Handling::Trace(FHitResult& H, const FVector& A, const FVector& B, FCollisionQueryParams P) const
{
	UWorld* W = M && M->Web ? M->Web->GetWorld() : nullptr;
	for (int32 I = 0; W && I < 6; ++I)
	{
		if (!W->LineTraceSingleByChannel(H, A, B, ECC_Visibility, P)) return false;
		if (Solid(H.GetComponent())) return true;
		P.AddIgnoredComponent(H.GetComponent());
	}
	return false;
}

bool FS47Handling::Sweep(FHitResult& H, const FVector& A, const FVector& B, const FQuat& Q, const FCollisionShape& S, FCollisionQueryParams P) const
{
	UWorld* W = M && M->Web ? M->Web->GetWorld() : nullptr;
	for (int32 I = 0; W && I < 6; ++I)
	{
		if (!W->SweepSingleByChannel(H, A, B, Q, ECC_Visibility, S, P)) return false;
		if (Solid(H.GetComponent())) return true;
		P.AddIgnoredComponent(H.GetComponent());
	}
	return false;
}

FS47Handling::ESurface FS47Handling::SurfaceOf(const FHitResult* Hit, const FVector& AtUE, const FVector& Normal) const
{
	const UPrimitiveComponent* Part = Hit ? Hit->GetComponent() : nullptr;
	if (Part)
	{
		// one of these things itself
		for (const FItem& It : Items) if (It.Comp.Get() == Part) return It.Kind == EKind::Can ? ESurface::Metal : It.Kind == EKind::Stone || It.Kind == EKind::Cup || It.Kind == EKind::Ashtray ? ESurface::Hard : It.Kind == EKind::Cigarette ? ESurface::Soft : ESurface::Wood;
		FString Name = Part->GetName();
		if (const AActor* Owner = Part->GetOwner()) Name += TEXT(" ") + Owner->GetName();
		if (const UMaterialInterface* Mat = Part->GetMaterial(0)) Name += TEXT(" ") + Mat->GetName();
		if (M && M->Web) Name += TEXT(" ") + M->Web->UsableAt(Part);
		Name = Name.ToLower();
		for (const TCHAR* K : { TEXT("metal"), TEXT("steel"), TEXT("truck"), TEXT("jeep"), TEXT("vehicle"), TEXT("tank"), TEXT("corrug"), TEXT("rack"), TEXT("cabinet"), TEXT("shelving"), TEXT("dish"), TEXT("pump") })
			if (Name.Contains(K)) return ESurface::Metal;
		for (const TCHAR* K : { TEXT("wood"), TEXT("plank"), TEXT("crate"), TEXT("table"), TEXT("desk"), TEXT("bench"), TEXT("cot") })
			if (Name.Contains(K)) return ESurface::Wood;
		for (const TCHAR* K : { TEXT("carpet"), TEXT("bed"), TEXT("mattress"), TEXT("cloth") })
			if (Name.Contains(K)) return ESurface::Soft;
	}
	const FVector P = S47Three::ToThree(AtUE);
	if (Normal.Z < 0.5) return ESurface::Hard; // a wall, a post, the rock
	const FString Area = M && M->Web ? M->Web->Area() : FString();
	if (Area == TEXT("room6")) return ESurface::Soft;
	const double Floor = FloorUnder(AtUE);
	// up on something: a table top, a shelf
	if (FMath::IsFinite(Floor) && AtUE.Z - Floor > 30) return ESurface::Wood;
	if (M && M->World && M->World->Indoors(P)) return Area == TEXT("station01") ? ESurface::Wood : ESurface::Hard;
	// SARO's yard: the pads and the walks are concrete, the ground round them is not (US47Night::SurfaceAt)
	if (Area == TEXT("saro")) return P.Y < -0.3 ? ESurface::Dirt : ESurface::Hard;
	return ESurface::Dirt;
}

// ---------- the things ----------

int32 FS47Handling::Spawn(EKind Kind, const FVector& At, double YawRad, const FString& Area, bool bLoose)
{
	if (!Live()) return -1;
	AS47Web* W = M->Web.Get();
	if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	static const TCHAR* Shapes[] = { TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Cube.Cube"),
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder") };
	static_assert(UE_ARRAY_COUNT(Shapes) == int32(EKind::Count), "a shape for each kind");
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Shapes[FMath::Clamp(int32(Kind), 0, int32(EKind::Count) - 1)]);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!Base || !Mesh || !Cube || !Cyl) return -1;
	const FKindDef& D = Def(Kind);
	FItem It;
	It.Kind = Kind; It.Area = Area; It.bLoose = bLoose;
	It.Id = FString::Printf(TEXT("phys:%d"), Items.Num());
	// each stone its own: a little bigger or smaller, flatter, lighter or darker (the game's own count, so the same each run)
	FRandomStream R(4701 + 31 * Items.Num());
	FVector Scale = D.Half / 50.0;
	uint32 Colour = D.Colour;
	// GEAR-MESHES-20261114: the free model for the mug, the cigarette and the ashtray when this build has it; its box from its bounds.
	// GEAR-MODELS-20261115: before it, the Gear20261122 enamel cup and cigarette (s47.gear.Models), the cup's box from its own bounds
	UStaticMesh* Gear = Kind == EKind::Cup ? S47HeldView::Model(S47HeldView::EModel::Cup) : Kind == EKind::Cigarette ? S47HeldView::Model(S47HeldView::EModel::Cigarette) : nullptr;
	const FBox GearBox = Gear ? Gear->GetBoundingBox() : FBox(ForceInit);
	UStaticMesh* Free = Gear ? Gear : Kind == EKind::Cup ? HandFree(HandCupModel) : Kind == EKind::Cigarette ? HandFree(HandCigModel) : Kind == EKind::Ashtray ? HandFree(HandTrayModel) : nullptr;
	if (Free && Kind == EKind::Cup) Scale = (Gear ? GearBox.GetExtent() : (HandCupMax - HandCupMin) * .5) / 50.0;
	if (Free && Kind == EKind::Ashtray) Scale = HandTrayHalf / 50.0;
	if (Kind == EKind::Stone)
	{
		Scale *= FVector(R.FRandRange(.8f, 1.2f), R.FRandRange(.8f, 1.2f), R.FRandRange(.75f, 1.1f));
		const float K = R.FRandRange(.8f, 1.15f);
		const FLinearColor C = S47Three::Hex(D.Colour) * K;
		Colour = (uint32(FMath::Clamp(C.R, 0.f, 1.f) * 255) << 16) | (uint32(FMath::Clamp(C.G, 0.f, 1.f) * 255) << 8) | uint32(FMath::Clamp(C.B, 0.f, 1.f) * 255);
	}
	auto Mat = [&](uint32 Hex, float Rough)
	{
		auto* Mid = UMaterialInstanceDynamic::Create(Base, W);
		Mid->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex));
		Mid->SetScalarParameterValue(TEXT("Roughness"), Rough);
		Mid->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		Mid->SetScalarParameterValue(TEXT("EmissivePower"), 0);
		return Mid;
	};
	auto* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47Handling_%s_%d"), D.Id, Items.Num()));
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh);
	C->SetMaterial(0, Mat(Colour, D.Rough));
	C->SetupAttachment(W->GetRootComponent());
	C->SetCastShadow(true);
	C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	C->SetCollisionResponseToAllChannels(ECR_Ignore);
	C->RegisterComponent();
	C->SetWorldScale3D(Scale);
	It.Half = Scale * 50.0;
	It.Scale0 = Scale;
	It.bModel = Free != nullptr;
	It.bGear = Gear != nullptr;
	if (Gear) It.GearMid = GearBox.GetCenter();
	if (It.bModel) C->SetHiddenInGame(true); // only its box: for the hand, the throw and the eye's ray
	// the parts that make it read as what it is, riding on it (no collision of their own)
	auto Part = [&](UStaticMesh* PMesh, const FVector& Rel, const FVector& RelScale, uint32 Hex, float Rough)
	{
		auto* P = NewObject<UStaticMeshComponent>(W);
		P->SetMobility(EComponentMobility::Movable);
		P->SetStaticMesh(PMesh);
		P->SetMaterial(0, Mat(Hex, Rough));
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(true);
		P->SetupAttachment(C);
		P->RegisterComponent();
		P->SetRelativeLocation(Rel);
		P->SetRelativeScale3D(RelScale);
		It.Parts.Add(P);
	};
	// GEAR-MESHES-20261114: a part placed in the thing's own centimetres (from its middle) and sized in them, whatever its box's scale
	auto PartCm = [&](UStaticMesh* PMesh, const FVector& OffCm, const FVector& SizeCm, uint32 Hex, float Rough)
	{
		Part(PMesh, OffCm / Scale, SizeCm / 100.0 / Scale, Hex, Rough);
	};
	// a free model riding on it, turned about its up only (so that the box's uneven scale does not shear it)
	auto ModelPart = [&](UStaticMesh* PMesh, const FVector& OffCm, double YawRad)
	{
		auto* P = NewObject<UStaticMeshComponent>(W);
		P->SetMobility(EComponentMobility::Movable);
		P->SetStaticMesh(PMesh);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(true);
		P->SetupAttachment(C);
		P->RegisterComponent();
		P->SetRelativeLocation(OffCm / Scale);
		P->SetRelativeRotation(FQuat(FVector::UpVector, YawRad));
		P->SetRelativeScale3D(FVector::OneVector / Scale);
		It.Parts.Add(P);
	};
	if (Kind == EKind::Crate)
	{
		// two dark bands of slat round it, and the lid's edge
		for (const double Z : { -28.0, 28.0 }) Part(Cube, FVector(0, 0, Z), FVector(1.035, 1.035, .14), 0x4e3b27, .9f);
		Part(Cube, FVector(0, 0, 50), FVector(.92, .9, .02), 0x5d4730, .9f);
		Part(Cube, FVector(0, -51, 0), FVector(.94, .02, .5), 0x5d4730, .9f);
	}
	else if (Kind == EKind::Box)
	{
		Part(Cube, FVector(0, 0, 50.5), FVector(.16, 1.01, .01), 0xc7b48a, .6f);  // the tape over the flaps
		Part(Cube, FVector(0, 50.5, 0), FVector(.16, .01, 1.0), 0xc7b48a, .6f);
	}
	else if (Kind == EKind::Can)
	{
		Part(Cyl, FVector(0, 0, -4), FVector(1.02, 1.02, .55), 0x7d2b22, .7f);    // a plain red paper band, no brand
		Part(Cyl, FVector(0, 0, 50), FVector(.96, .96, .02), 0x5c5c58, .35f);    // the rim of the open top
	}
	else if (Kind == EKind::Cup && Free)
	{
		// the free model (or the Gear20261122 cup), its base on the box's bottom; the coffee in its rim (ShowCoffee)
		const FVector Mid = Gear ? It.GearMid : (HandCupMin + HandCupMax) * .5;
		ModelPart(Free, -Mid, 0);
		CoffeePart = It.Parts.Num();
		if (Gear) PartCm(Cyl, FVector(0, 0, S47HeldView::CupCoffeeUp) - Mid, FVector(S47HeldView::CupCoffeeCm, S47HeldView::CupCoffeeCm, .1), 0x24140a, .12f);
		else PartCm(Cyl, HandCupRim - Mid, FVector(HandCupRimCm, HandCupRimCm, .1), 0x24140a, .12f);
	}
	else if (Kind == EKind::Cup)
	{
		// VISIBLE-GEAR-20261114: SARO's mug, as the web's (ControlRoom.ts): white, SARO in brown round it, the handle on its side,
		// the shadowed cream inside its rim, and the coffee over it (ShowCoffee: shown while there is coffee in it)
		Part(Cyl, FVector(0, 0, 8), FVector(1.015, 1.015, .26), 0x6b3f22, .4f);    // the brown band with the name
		Part(Cube, FVector(0, 62, 0), FVector(.13, .13, .62), 0xe8e2d4, .35f);   // the handle's grip
		for (const double Z : { -24.0, 24.0 }) Part(Cube, FVector(0, 54, Z), FVector(.13, .2, .12), 0xe8e2d4, .35f);
		Part(Cyl, FVector(0, 0, 50.3), FVector(.88, .88, .01), 0xbfb6a4, .4f);
		CoffeePart = It.Parts.Num();
		Part(Cyl, FVector(0, 0, 50.7), FVector(.88, .88, .01), 0x24140a, .12f);
	}
	else if (Kind == EKind::Cigarette)
	{
		// the filter at one end (the basic shape's; the model has its own), the coal at the other: a short glowing piece a little
		// wider than the paper, so that it is seen from the side as well as end on (its glow set by StepSmoke)
		if (!Free) Part(Cyl, FVector(0, 0, -36), FVector(1.04, 1.04, .28), 0xc8965a, .7f);
		auto* P = NewObject<UStaticMeshComponent>(W);
		P->SetMobility(EComponentMobility::Movable); P->SetStaticMesh(Cyl);
		auto* Glow = Mat(0x3a1408, .9f);
		Glow->SetVectorParameterValue(TEXT("Emissive"), S47Three::Hex(0xff4a12));
		P->SetMaterial(0, Glow); CoalPart = P; // (SMOKE-EMBER-20261122: the ember's light hangs on it)
		// GEAR-MODELS-20261115: the Gear20261122 cigarette glows in its own Ember slot (CigaretteModel): the piece only holds the light
		if (Gear) P->SetHiddenInGame(true);
		else Coal = Glow;
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCastShadow(false);
		P->SetupAttachment(C); P->RegisterComponent();
		P->SetRelativeLocation(FVector(0, 0, 45)); P->SetRelativeScale3D(FVector(1.2, 1.2, .12));
		It.Parts.Add(P);
	}
	else if (Kind == EKind::Ashtray && Free)
	{
		// the free ashtray; the ash in it after the first cigarette, the ends (bent and straight), the brown pack beside it while there
		// are cigarettes in it (ShowStubs)
		ModelPart(Free, FVector(0, 0, -HandTrayHalf.Z), 0);
		if (UStaticMesh* Ash = HandFree(HandAshModel)) { TrayAsh = It.Parts.Num(); ModelPart(Ash, FVector(0, 0, -HandTrayHalf.Z + .5), .7); }
		UStaticMesh* Bent = HandFree(HandBentModel);
		UStaticMesh* Straight = HandFree(HandStubModel);
		TrayStub0 = It.Parts.Num();
		for (int32 S = 0; S < HandTrayShown; ++S)
		{
			const double A = S * 2.4;
			UStaticMesh* End = S % 2 ? (Straight ? Straight : Bent) : (Bent ? Bent : Straight);
			if (End) ModelPart(End, FVector(FMath::Cos(A) * 2.3, FMath::Sin(A) * 2.3, -HandTrayHalf.Z + .9), A + 1.2);
			else PartCm(Cube, FVector(FMath::Cos(A) * 2.3, FMath::Sin(A) * 2.3, .2), FVector(.8, 3.2, .8), 0xe8e4da, .8f);
		}
		if (UStaticMesh* Pack = HandFree(HandPackModel)) { TrayPack = It.Parts.Num(); ModelPart(Pack, FVector(10.5, 2.5, -HandTrayHalf.Z), .45); }
	}
	else if (Kind == EKind::Ashtray)
	{
		// a heavy amber glass dish: its well darker, and the ends in it (ShowStubs: as many as there are, up to HandTrayShown)
		Part(Cyl, FVector(0, 0, 46), FVector(.72, .72, .1), 0x2e231a, .2f);
		TrayStub0 = It.Parts.Num();
		for (int32 S = 0; S < HandTrayShown; ++S)
		{
			const double A = S * 2.4;
			Part(Cube, FVector(FMath::Cos(A) * 28, FMath::Sin(A) * 28, 58), FVector(.07, .32, .35), S % 2 ? 0xc8965a : 0xe8e4da, .8f);
		}
	}
	// the cigarette's own model moves with it, turned to lie along its box (Apply): attached to the world, not to the box
	if (Kind == EKind::Cigarette && Free)
	{
		auto* Mdl = NewObject<UStaticMeshComponent>(W);
		Mdl->SetMobility(EComponentMobility::Movable); Mdl->SetStaticMesh(Free);
		Mdl->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mdl->SetCastShadow(false);
		Mdl->SetupAttachment(W->GetRootComponent()); Mdl->RegisterComponent();
		It.Model = Mdl;
		CigaretteModel(It, false);
	}
	It.Comp = C;
	It.Node = W->AdoptNode(C, INDEX_NONE, It.Id);
	if (It.Node >= 0) W->MarkUsable(It.Node, It.Id);
	It.Q = FQuat(FVector::UpVector, -YawRad);
	// set on the ground there: its bottom on the floor or the ground under At
	FVector L = S47Three::ToUE(At);
	{
		FHitResult H;
		const FCollisionQueryParams Q = Query(nullptr);
		if (Trace(H, L + FVector(0, 0, 60), L - FVector(0, 0, 120), Q)) L.Z = H.ImpactPoint.Z;
		else { const double F = FloorUnder(L); if (FMath::IsFinite(F)) L.Z = F; }
	}
	L.Z += HalfUp(It) + 0.15;
	It.Loc = It.HomeLoc = L; It.HomeQ = It.Q;
	It.bWasWalkable = Walkable(L);
	const int32 Index = Items.Add(MoveTemp(It));
	Collide(Items[Index], true);
	Apply(Items[Index]);
	Show(Items[Index]);
	AddUse(Index);
	return Index;
}

void FS47Handling::AddUse(int32 Index)
{
	if (!M || !M->Inter || !Items.IsValidIndex(Index)) return;
	const TWeakPtr<uint8> Guard = Life;
	FS47Interactable I;
	I.Id = Items[Index].Id;
	I.Object = M->Web->ObjAt(Items[Index].Node);
	I.Range = Items[Index].Kind == EKind::Crate ? 2.0 : 2.2;
	I.Label = [this, Guard, Index]() -> FString
	{
		// VISIBLE-GEAR-20261114: the ashtray on the stoop is for a cigarette, lit there, put out there
		if (Guard.IsValid() && M && M->IsFreeform() && Items.IsValidIndex(Index) && Items[Index].Kind == EKind::Ashtray)
		{
			if (M->World && M->World->bDriving) return FString();
			if (Items.IsValidIndex(Held) && Items[Held].Kind == EKind::Cigarette) return bLit ? TEXT("Put the cigarette out in the ashtray") : TEXT("Drop the end in the ashtray");
			const FS47FreeformWorld* Fw = M->Freeform ? M->Freeform->Field.Get() : nullptr;
			if (Holding() && Fw && Fw->InventoryCount(TEXT("cigarettes")) > 0) return TEXT("Set down what you carry to light a cigarette");
			if (!Holding() && Fw && Fw->InventoryCount(TEXT("cigarettes")) > 0) return TEXT("Light a cigarette");
			// DISCOVER-20261114: with no pack the ashtray still says what it is for and where a pack is had (Use: the empty pack's toast)
			if (!Holding() && Fw) return NoPackLabel();
			return FString();
		}
		if (!Guard.IsValid() || !M || !M->IsFreeform() || !Items.IsValidIndex(Index) || Holding() || Items[Index].State != EState::Rest) return FString();
		// (a stone in the pocket, or one gone back to the ground, is not there to be picked up)
		if (!M->Web || Items[Index].Area != M->Web->Area()) return FString();
		if (M->World && M->World->bDriving) return FString();
		if (M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2) return FString();
		if (Items[Index].Kind == EKind::Cup) return Coffee() > 0 ? TEXT("Pick up the mug of coffee") : TEXT("Pick up the SARO mug");
		if (Items[Index].Kind == EKind::Cigarette) return FString(); // an end on the ground stays there
		return FString::Printf(TEXT("Pick up the %s"), Def(Items[Index].Kind).Name);
	};
	I.Use = [this, Guard, Index]
	{
		if (!Guard.IsValid() || !Items.IsValidIndex(Index)) return;
		if (Items[Index].Kind != EKind::Ashtray) { PickUp(Index); return; }
		if (Items.IsValidIndex(Held) && Items[Held].Kind == EKind::Cigarette) StubOut();
		else if (!Holding()) LightCigarette();
	};
	I.Examine = [this, Guard, Index]() -> FString
	{
		if (!Guard.IsValid() || !Items.IsValidIndex(Index)) return FString();
		switch (Items[Index].Kind)
		{
		case EKind::Cup:
			if (Coffee() <= 0) return bSpilled ? TEXT("SARO, in brown on white. Chipped at the handle. Empty: most of it went down my front.") : TEXT("SARO, in brown on white. Chipped at the handle. Empty. The coffee machine is in the corner of the control room.");
			return ColdNow(MugPoured, Now()) ? TEXT("SARO, in brown on white. The coffee in it has gone cold.") : TEXT("SARO, in brown on white. Still hot.");
		case EKind::Cigarette: return bLit ? TEXT("A cigarette, burning down.") : TEXT("A cigarette end.");
		case EKind::Ashtray:
		{
			const FS47FreeformWorld* Fw = M && M->Freeform ? M->Freeform->Field.Get() : nullptr;
			const bool bPack = Fw && Fw->InventoryCount(TEXT("cigarettes")) > 0;
			const TCHAR* Ends = Stubs <= 0 ? TEXT("Empty, rinsed by somebody on the day shift.") : Stubs == 1 ? TEXT("One end in it, mine.") : Stubs < 8 ? TEXT("A few ends in it, mine.") : TEXT("Full of my ends. Somebody will say something.");
			return FString::Printf(TEXT("A heavy glass ashtray on the step by the fire exit. %s %s"), Ends,
				bPack ? TEXT("My pack lies beside it, the lighter on it.") : TEXT("No pack here. The gas station in Caliche sells them."));
		}
		case EKind::Can: return TEXT("A coffee can with the label half off, a few cigarette ends in the bottom. Thrown, it would make a racket.");
		case EKind::Box: return TEXT("A carton of spare chart paper, taped shut. Light enough to carry in both arms.");
		case EKind::Crate: return TEXT("A slatted crate of spare insulators, heavy. Both arms, and slowly.");
		default: return TEXT("A stone off the ground, about the size of a fist.");
		}
	};
	M->Inter->Add(I);
	if (!bPutAdded)
	{
		bPutAdded = true;
		FS47Interactable P;
		P.Id = HandPutId;
		P.Range = 99;
		P.Label = [this, Guard]() -> FString { return Guard.IsValid() ? PutLabel() : FString(); };
		P.Use = [this, Guard] { if (Guard.IsValid()) UseHeld(); };
		M->Inter->Add(P);
	}
}

int32 FS47Handling::IndexOf(const FString& Id) const
{
	for (int32 I = 0; I < Items.Num(); ++I) if (Items[I].Id == Id) return I;
	return -1;
}

FS47Handling::FView FS47Handling::View(int32 Index) const
{
	FView V;
	if (!Items.IsValidIndex(Index)) return V;
	const FItem& It = Items[Index];
	V.Kind = It.Kind; V.Id = It.Id; V.Area = It.Area; V.At = S47Three::ToThree(It.Loc);
	V.bHeld = It.State == EState::Held; V.bFlying = It.State == EState::Fly; V.bResting = It.State == EState::Rest;
	V.Impacts = It.Impacts; V.Speed = It.Vel.Size() / 100.0;
	return V;
}

void FS47Handling::Collide(FItem& It, bool bWorld) const
{
	UStaticMeshComponent* C = It.Comp.Get();
	if (!C) return;
	// In the hand and in the air it answers no trace: the view looks past it and it does not stop itself.
	C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, bWorld ? ECR_Block : ECR_Ignore);
	C->SetCollisionResponseToChannel(ECC_Visibility, bWorld && Def(It.Kind).bBlocksSight ? ECR_Block : ECR_Ignore);
}

void FS47Handling::Apply(FItem& It) const
{
	if (UStaticMeshComponent* C = It.Comp.Get()) C->SetWorldLocationAndRotation(It.Loc, It.Q, false, nullptr, ETeleportType::TeleportPhysics);
	if (UStaticMeshComponent* Mdl = It.Model.Get()) Mdl->SetWorldTransform(It.ModelRel * FTransform(It.Q, It.Loc));
}

// GEAR-MESHES-20261114: the cigarette's model (whole, or its end), lying along the box's up, its middle at the box's middle; the coal
// at the box's top end
void FS47Handling::CigaretteModel(FItem& It, bool bEnd)
{
	UStaticMeshComponent* Mdl = It.Model.Get();
	if (!Mdl) return;
	if (It.bGear)
	{
		// GEAR-MODELS-20261115: the Gear20261122 cigarette lies along its own +X from the filter end, the coal at +X: turned to the box's up,
		// its middle at the box's middle. Its end: the free stub where the build has one, else the same model shortened as the box is.
		UStaticMesh* Stub = bEnd ? HandFree(HandStubModel) : nullptr;
		UStaticMesh* Mesh = Stub ? Stub : S47HeldView::SoftMesh(S47HeldView::ModelPackage(S47HeldView::EModel::Cigarette));
		if (Mesh && Mdl->GetStaticMesh() != Mesh) { Mdl->SetStaticMesh(Mesh); Mdl->EmptyOverrideMaterials(); }
		if (Stub)
		{
			const FQuat Along = FQuat::FindBetweenNormals(HandStubAxis.GetSafeNormal(), FVector::UpVector);
			It.ModelRel = FTransform(Along, -Along.RotateVector(HandStubMid));
		}
		else
		{
			const double K = bEnd ? HandEndShort : 1.0;
			const FQuat Along = FQuat::FindBetweenNormals(FVector::ForwardVector, FVector::UpVector);
			It.ModelRel = FTransform(Along, -Along.RotateVector(It.GearMid * FVector(K, 1, 1)), FVector(K, 1, 1));
			// the coal is the model's Ember slot, in its own instance (StepSmoke sets its glow); made again after the stub had the part
			const int32 Slot = Mdl->GetMaterialIndex(TEXT("Ember"));
			if (Slot != INDEX_NONE)
			{
				UMaterialInstanceDynamic* D = Coal.Get();
				if (!D || !bCoalGear) { D = Mdl->CreateDynamicMaterialInstance(Slot); Coal = D; }
				else if (Mdl->GetMaterial(Slot) != D) Mdl->SetMaterial(Slot, D);
				bCoalGear = D != nullptr;
			}
		}
		Apply(It);
		return;
	}
	UStaticMesh* Mesh = bEnd ? HandFree(HandStubModel) : HandFree(HandCigModel);
	if (Mesh && Mdl->GetStaticMesh() != Mesh) Mdl->SetStaticMesh(Mesh);
	const bool bStub = bEnd && Mesh;
	const FQuat Along = FQuat::FindBetweenNormals((bStub ? HandStubAxis : HandCigAxis).GetSafeNormal(), FVector::UpVector);
	It.ModelRel = FTransform(Along, -Along.RotateVector(bStub ? HandStubMid : HandCigMid));
	Apply(It);
}

void FS47Handling::Show(FItem& It)
{
	UStaticMeshComponent* C = It.Comp.Get();
	if (!C || !M || !M->Web) return;
	const bool bHere = It.State == EState::Held || It.Area == M->Web->Area();
	// VISIBLE-GEAR-20261114: the field camera raised takes what is in the hand out of the picture (S47HeldView); it is still held
	const bool bDrawn = bHere && !(It.State == EState::Held && (bHideHand || bTooClose));
	if (UStaticMeshComponent* Mdl = It.Model.Get(); Mdl && Mdl->IsVisible() != bDrawn) Mdl->SetVisibility(bDrawn);
	if (C->IsVisible() != bDrawn)
	{
		C->SetVisibility(bDrawn, true);
		// (the parts that come and go with it: the coffee, the ends in the ashtray)
		if (It.Kind == EKind::Cup) ShowCoffee();
		if (It.Kind == EKind::Ashtray) ShowStubs();
	}
	C->SetCollisionEnabled(bHere ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void FS47Handling::Build()
{
	if (bBuilt || !Live() || !M->Web->IsLoaded() || M->Web->Area() != TEXT("saro")) return;
	bBuilt = true;
	// SARO's loose things, three-space floor points. Stones by the foot of the ramp from the fire exit, the butt can on the stoop,
	// a carton and a crate at the sides of the garage (clear of the Jeep's lane, x 33.6 to 37.2, and its doors).
	struct FHome { EKind Kind; double X, Z, Yaw; };
	const FHome Homes[] = {
		{ EKind::Stone, -11.6, 5.15, .4 }, { EKind::Stone, -12.15, 6.5, 1.9 }, { EKind::Stone, -11.2, 6.95, 3.0 },
		{ EKind::Can, -6.95, 6.35, 0 },
		{ EKind::Box, 32.55, 4.25, .15 },
		{ EKind::Crate, 37.7, 0.80, 0 },
	};
	for (const FHome& H : Homes) Spawn(H.Kind, FVector(H.X, 0, H.Z), H.Yaw, TEXT("saro"), false);
	BuildGear();
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: %d loose things at SARO"), Items.Num());
}

// VISIBLE-GEAR-20261114: SARO's mug where the web's stood on the control room desk (that one hidden in Freeform from now on), or where
// it was left; the ashtray on the stoop beside the butt can.
void FS47Handling::BuildGear()
{
	AS47Web* W = M->Web.Get();
	MugNode = W->Handle(TEXT("room.mug"));
	if (MugNode >= 0)
	{
		const FVector Home = S47Three::ToThree(W->WorldUE(MugNode));
		HideWebMug(); // first: the new one is set down on the desk, not on top of the old
		CupIndex = Spawn(EKind::Cup, Home, 2.2, TEXT("saro"), false);
		if (Items.IsValidIndex(CupIndex) && SavedMug) Place(Items[CupIndex], FVector(SavedMug->X, SavedMug->Y, SavedMug->Z), SavedMug->W);
	}
	TrayIndex = Spawn(EKind::Ashtray, HandTrayAt, .3, TEXT("saro"), false);
	Stubs = SavedStubs;
	ShowStubs();
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: SARO's mug %s, the ashtray on the stoop with %d ends"), Items.IsValidIndex(CupIndex) ? (SavedMug ? TEXT("where it was left") : TEXT("on the desk")) : TEXT("not found (no web mug)"), Stubs);
	// GEAR-MODELS-20261115: which mesh each thing is drawn with, the free model or the basic shape
	struct FWhich { const TCHAR* What; const TCHAR* Package; };
	const FWhich Which[] = { { TEXT("mug"), HandCupModel }, { TEXT("cigarette"), HandCigModel }, { TEXT("cigarette end"), HandStubModel },
		{ TEXT("bent end"), HandBentModel }, { TEXT("ashtray"), HandTrayModel }, { TEXT("ash"), HandAshModel }, { TEXT("pack"), HandPackModel } };
	for (const FWhich& Wh : Which) UE_LOG(LogS47Handling, Display, TEXT("S47: handling: gear mesh %s: %s"), Wh.What, HandWhich(Wh.Package));
	// GEAR-MODELS-20261115: and the Gear20261122 models, which go before the free ones
	for (const S47HeldView::EModel G : { S47HeldView::EModel::Cup, S47HeldView::EModel::Cigarette })
		UE_LOG(LogS47Handling, Display, TEXT("S47: handling: gear model %s: %s"), G == S47HeldView::EModel::Cup ? TEXT("cup") : TEXT("cigarette"),
			S47HeldView::Model(G) ? S47HeldView::ModelPackage(G) : S47HeldView::ModelsOn() ? TEXT("not in this build (the free model or the basic shape)") : TEXT("switched off (s47.gear.Models 0)"));
}

void FS47Handling::Place(FItem& It, const FVector& Bottom, double YawRad)
{
	// its bottom on what is under that point, upright, turned so
	It.Q = FQuat(FVector::UpVector, -YawRad);
	FVector L = S47Three::ToUE(Bottom);
	FHitResult H;
	if (Trace(H, L + FVector(0, 0, 30), L - FVector(0, 0, 90), Query(&It))) L.Z = H.ImpactPoint.Z;
	else { const double F = FloorUnder(L); if (FMath::IsFinite(F)) L.Z = FMath::Max(F, L.Z - 90); }
	L.Z += HalfUp(It) + .15;
	It.Loc = L; It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Area = TEXT("saro");
	Collide(It, true); Apply(It); Show(It);
}

void FS47Handling::HideWebMug()
{
	if (!M || !M->Web || MugNode < 0 || M->Web->MugAway()) return;
	// hidden with its coffee, and its use gone with it (AS47Web::SetMugAway)
	M->Web->SetMugAway(true);
	bHidMug = true;
}

void FS47Handling::Begin(const TSharedPtr<FJsonObject>& Saved)
{
	// RT-DRINK-20261115: the right trigger, with a mug of coffee or a lit cigarette in the hand and the camera down (the shutter's trigger otherwise)
	if (!bRtBound && M)
	{
		bRtBound = true;
		const TWeakPtr<uint8> Guard = Life;
		M->OnKey(EKeys::Gamepad_RightTrigger, [this, Guard] { return Guard.IsValid() && RtUse(); });
	}
	Release(true);
	// the pocket is empty when a save is opened (its stones go back below with the rest)
	PocketItems.Reset(); PocketDay = -1; bPocketPos = false; KnockDist = 0;
	// VISIBLE-GEAR-20261114: the mug where it was left, the ends in the ashtray; none of the moment's cigarette, spill or pause
	{
		const TArray<double> At = S47J::Nums(Saved, TEXT("mugAt"));
		SavedMug.Reset();
		if (At.Num() == 4 && FMath::IsFinite(At[0]) && FMath::IsFinite(At[1]) && FMath::IsFinite(At[2]) && FMath::IsFinite(At[3])) SavedMug = FVector4(At[0], At[1], At[2], At[3]);
		SavedPoured = S47J::Num(Saved, TEXT("mugPoured"), -1);
		SavedStubs = FMath::Clamp(S47J::Int(Saved, TEXT("ashtray"), 0), 0, 99);
		MugPoured = SavedPoured; Stubs = SavedStubs; MugSeen = -1; MugPoll = 0;
		bSpilled = bSpillReset = bLit = bColdSaid = bHideHand = bPauseFeet = bLastFeet = false;
		LitAt = -1; DrawLeft = FlameLeft = PauseStill = RunFor = 0; SinceRun = 1e9; bDrawBegun = false;
	}
	// a new world (a save opened after the level came back): the old things went with it, and are made again
	if (Items.ContainsByPredicate([](const FItem& It) { return !It.Comp.IsValid(); }))
	{
		Items.Reset(); bBuilt = false; bPutAdded = false; StoneCount = 0;
		CupIndex = CigIndex = TrayIndex = CoffeePart = MugNode = TrayAsh = TrayStub0 = TrayPack = -1; bHidMug = false; Coal.Reset(); CoalPart.Reset(); Ember.Reset(); bCoalGear = false;
	}
	Held = -1; bDown = bPressTaken = false; DownFor = 0;
	// what was moved goes back where it lives; a stone off the ground goes back to being the ground
	for (FItem& It : Items)
	{
		It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Air = It.Far = 0;
		if (It.bLoose) { It.Area = TEXT("none"); }
		else { It.Loc = It.HomeLoc; It.Q = It.HomeQ; It.Area = TEXT("saro"); }
		Collide(It, true); Apply(It); Show(It);
	}
	if (Items.IsValidIndex(CupIndex) && SavedMug) Place(Items[CupIndex], FVector(SavedMug->X, SavedMug->Y, SavedMug->Z), SavedMug->W);
	ShowStubs();
	S47Noise::Clear();
}

void FS47Handling::SaveInto(const TSharedPtr<FJsonObject>& O) const
{
	if (!O.IsValid()) return;
	// the mug: where it is now, at SARO only (anywhere else it is back on the desk); in the hand or in the air, where it would come
	// down (the floor under it); only when it is not on the desk where it lives
	TOptional<FVector4> At = SavedMug;
	if (Items.IsValidIndex(CupIndex))
	{
		const FItem& It = Items[CupIndex];
		const bool bAtSaro = It.Area == TEXT("saro") && (It.State == EState::Rest || (M && M->Web && M->Web->Area() == TEXT("saro")));
		FVector Bottom = It.Loc - FVector(0, 0, HalfUp(It));
		if (It.State != EState::Rest)
		{
			FHitResult H;
			if (Trace(H, It.Loc, It.Loc - FVector(0, 0, 400), Query(&It))) Bottom = H.ImpactPoint;
			else { const double F = FloorUnder(It.Loc); if (FMath::IsFinite(F)) Bottom.Z = F; }
		}
		const FVector B3 = S47Three::ToThree(Bottom);
		const FVector Flat = It.Q.GetAxisX();
		const double Yaw = -FMath::Atan2(Flat.Y, Flat.X);
		At.Reset();
		if (bAtSaro && (FVector::Dist(It.Loc, It.HomeLoc) > 2.0 || It.State != EState::Rest)) At = FVector4(B3.X, B3.Y, B3.Z, Yaw);
	}
	if (At) S47J::Set(O, TEXT("mugAt"), TArray<double>{ At->X, At->Y, At->Z, At->W });
	if (MugPoured >= 0 && Coffee() > 0) S47J::Set(O, TEXT("mugPoured"), MugPoured);
	if (Stubs > 0) S47J::Set(O, TEXT("ashtray"), Stubs);
}

void FS47Handling::Stop()
{
	Release(true);
	Held = -1; bDown = false;
	PocketItems.Reset(); bPocketPos = false;
	bLit = false; PauseStill = 0;
	if (UNiagaraComponent* St = MugSteam.Get()) St->DeactivateImmediate();
	if (!Live()) { bHidMug = false; return; }
	if (UPointLightComponent* L = Ember.Get()) L->SetVisibility(false); // SMOKE-EMBER-20261122
	for (FItem& It : Items)
	{
		if (UStaticMeshComponent* C = It.Comp.Get()) { C->SetVisibility(false, true); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (UStaticMeshComponent* Mdl = It.Model.Get()) Mdl->SetVisibility(false);
	}
	// a Story night after this has the web's mug on the desk again
	if (bHidMug && MugNode >= 0) M->Web->SetMugAway(false);
	bHidMug = false;
}

void FS47Handling::Release(bool bRestoreSpeed)
{
	if (bOwnSpeed && bRestoreSpeed && M && HandLive(M) && HandLive(M->Player.Get()) && FMath::IsNearlyEqual(M->Player->Speed, AppliedSpeed, .001)) M->Player->Speed = BaseSpeed;
	bOwnSpeed = false;
}

bool FS47Handling::PickUp(int32 Index)
{
	if (!Live() || !Items.IsValidIndex(Index) || Holding()) return false;
	FItem& It = Items[Index];
	if (It.Kind == EKind::Ashtray) return false; // VISIBLE-GEAR-20261114: it stays on the step
	if (It.State != EState::Rest || It.Area != M->Web->Area()) return false;
	if (M->World && M->World->bDriving) return false;
	if (M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2) return false;
	if (FVector::Dist(It.Loc, M->Player->EyeUE()) > 320) return false;
	Held = Index; It.State = EState::Held; It.Vel = It.Spin = FVector::ZeroVector; It.Far = 0;
	Collide(It, false);
	const FKindDef& D = Def(It.Kind);
	if (WalkScale(D.Mass) < 1)
	{
		BaseSpeed = M->Player->Speed; AppliedSpeed = BaseSpeed * WalkScale(D.Mass); M->Player->Speed = AppliedSpeed; bOwnSpeed = true;
	}
	if (M->Audio)
	{
		FS47Sound S; S.At = S47Three::ToThree(It.Loc);
		if (It.Kind == EKind::Stone && bFromPocket) { S.At.Reset(); S.Gain = .06f; S.Rate = 2.3f; M->Audio->Sfx(TEXT("stepConcrete1"), S); } // out of the jacket, close
		else if (It.Kind == EKind::Stone) { S.Gain = .14f; S.Rate = 1.35f; M->Audio->Sfx(TEXT("stepGravel2"), S); }
		else if (It.Kind == EKind::Can) { S.Gain = .08f; S.Rate = 2.4f; M->Audio->Sfx(TEXT("doorMetal"), S); }
		else if (It.Kind == EKind::Cup) { S.Gain = .05f; S.Rate = 2.5f; M->Audio->Sfx(TEXT("stepConcrete1"), S); } // china off the desk
		else if (It.Kind == EKind::Cigarette) {}
		else { S.Gain = It.Kind == EKind::Crate ? .22f : .12f; S.Rate = It.Kind == EKind::Crate ? .7f : 1.1f; M->Audio->Sfx(TEXT("thudSoft"), S); }
	}
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: %s %s (%s)"), bFromPocket ? TEXT("out of the pocket:") : TEXT("picked up"), D.Name, *It.Id);
	return true;
}

bool FS47Handling::PickStone()
{
	if (!Live() || Holding() || (M->World && M->World->bDriving)) return false;
	if (M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2) return false;
	const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
	FHitResult H;
	FCollisionQueryParams Q = Query(nullptr);
	for (const FItem& It : Items) if (It.Comp.IsValid()) Q.AddIgnoredComponent(It.Comp.Get());
	if (!Trace(H, Eye, Eye + Fwd * 260, Q) || H.ImpactNormal.Z < .75) return false;
	const FVector P = S47Three::ToThree(H.ImpactPoint);
	// the ground itself: not a table, not a floor under a roof, not concrete
	const double Floor = FloorUnder(H.ImpactPoint);
	if (FMath::IsFinite(Floor) && FMath::Abs(H.ImpactPoint.Z - Floor) > 20) return false;
	if (M->World && M->World->Indoors(P)) return false;
	if (SurfaceOf(&H, H.ImpactPoint, H.ImpactNormal) != ESurface::Dirt) return false;
	// the oldest stone taken off the ground is the one picked up again, once there are enough of them about
	// (never one in the pocket)
	int32 Index = -1, Loose = 0;
	for (int32 I = 0; I < Items.Num(); ++I) if (Items[I].bLoose && Items[I].Kind == EKind::Stone && !PocketItems.Contains(I)) ++Loose;
	if (Loose >= HandMaxLoose)
	{
		int32 Seen = 0;
		for (int32 I = 0; I < Items.Num(); ++I) if (Items[I].bLoose && Items[I].Kind == EKind::Stone && !PocketItems.Contains(I) && Items[I].State == EState::Rest && Seen++ == StoneCount % Loose) { Index = I; break; }
	}
	++StoneCount;
	if (Index >= 0)
	{
		FItem& It = Items[Index];
		It.Area = M->Web->Area(); It.Loc = H.ImpactPoint + FVector(0, 0, HalfUp(It) + .15);
		Apply(It); Show(It);
	}
	else Index = Spawn(EKind::Stone, P, FMath::FRandRange(0.f, 6.28f), M->Web->Area(), true);
	return Index >= 0 && PickUp(Index);
}

bool FS47Handling::PocketHeld()
{
	if (!Live() || !Items.IsValidIndex(Held)) return false;
	FItem& It = Items[Held];
	if (Tapped(It.Kind, PocketItems.Num()) != ETap::IntoPocket) return false;
	PocketItems.Add(Held);
	Held = -1;
	Release(true);
	It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Air = It.Far = 0; It.Area = HandPocketArea;
	Collide(It, true); Show(It);
	if (M->Audio)
	{
		// in among the others: a knock if there is one in there already, a rustle of the jacket if not
		FS47Sound S; S.Gain = PocketItems.Num() > 1 ? .07f : .05f; S.Rate = PocketItems.Num() > 1 ? 2.2f : 1.6f;
		M->Audio->Sfx(PocketItems.Num() > 1 ? FString::Printf(TEXT("stepConcrete%d"), Knocks++ % 5) : FString(TEXT("thudSoft")), S);
	}
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: a stone into the pocket (%s)"), *PocketLine(PocketItems.Num()));
	return true;
}

bool FS47Handling::TakeOut()
{
	if (!Live() || Holding() || PocketItems.IsEmpty() || (M->World && M->World->bDriving)) return false;
	if (M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2) return false;
	const int32 Index = PocketItems.Pop(EAllowShrinking::No);
	if (!Items.IsValidIndex(Index) || !Items[Index].Comp.IsValid()) return false;
	FItem& It = Items[Index];
	// out of the jacket at the side, and up into the hand (StepHeld brings it there, round anything in the way)
	const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
	It.Area = M->Web->Area(); It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Air = It.Far = 0;
	It.Loc = Eye + HandFlat(Fwd) * 8 + HandRight(Fwd) * 16 - FVector(0, 0, 45);
	Apply(It); Show(It);
	bFromPocket = true;
	const bool bOk = PickUp(Index);
	bFromPocket = false;
	if (!bOk) { It.Area = HandPocketArea; Show(It); PocketItems.Add(Index); return false; }
	return true;
}

bool FS47Handling::HasLandStone() const
{
	if (Items.IsValidIndex(Held) && Items[Held].Kind == EKind::Stone && Items[Held].bLoose) return true;
	for (const int32 I : PocketItems) if (Items.IsValidIndex(I) && Items[I].Kind == EKind::Stone && Items[I].bLoose) return true;
	return false;
}

bool FS47Handling::GiveLandStone()
{
	if (!Live()) return false;
	int32 Index = -1;
	if (Items.IsValidIndex(Held) && Items[Held].Kind == EKind::Stone && Items[Held].bLoose) { Index = Held; Held = -1; Release(true); }
	else for (int32 K = PocketItems.Num() - 1; K >= 0 && Index < 0; --K)
	{
		const int32 I = PocketItems[K];
		if (Items.IsValidIndex(I) && Items[I].Kind == EKind::Stone && Items[I].bLoose) { Index = I; PocketItems.RemoveAt(K, EAllowShrinking::No); }
	}
	if (Index < 0) return false;
	// (the shelf draws its own: this one is the ground again, out of the way of the eye's traces, as a stone off the ground left behind)
	FItem& It = Items[Index];
	It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Air = It.Far = 0; It.Area = TEXT("none");
	It.Loc = FVector(0, 0, -1.0e6); Apply(It);
	Collide(It, false); Show(It);
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: a stone off the land given up to the shelf (%s)"), *PocketLine(PocketItems.Num()));
	return true;
}

void FS47Handling::EmptyPocket()
{
	for (const int32 I : PocketItems)
	{
		if (!Items.IsValidIndex(I)) continue;
		FItem& It = Items[I];
		// a stone off the ground goes back to being the ground; one of SARO's goes back by the door
		if (It.bLoose) It.Area = TEXT("none");
		else { It.Loc = It.HomeLoc; It.Q = It.HomeQ; It.Area = TEXT("saro"); }
		It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector;
		Collide(It, true); Apply(It); Show(It);
	}
	PocketItems.Reset();
}

void FS47Handling::StepPocket(double Dt)
{
	// a new day: the pocket is empty, as it is when a save is opened
	const int32 Day = M->Freeform ? M->Freeform->Day() : 0;
	if (Day != PocketDay)
	{
		if (PocketDay >= 0 && !PocketItems.IsEmpty())
		{
			UE_LOG(LogS47Handling, Display, TEXT("S47: handling: day %d, the stones in the pocket are gone (%s)"), Day, *PocketLine(PocketItems.Num()));
			EmptyPocket();
		}
		PocketDay = Day;
	}
	// the stones knock together when the player runs or jumps with them: quietly, close, not placed
	const AS47Walker* P = M->Player.Get();
	const FVector Pos = P->Pos;
	const bool bAir = P->InAir();
	if (!bPocketPos) { bPocketPos = true; PocketPos = Pos; bPocketAir = bAir; return; }
	const double Moved = FVector2D(Pos.X - PocketPos.X, Pos.Z - PocketPos.Z).Size();
	const bool bLeftOrLanded = bAir != bPocketAir;
	PocketPos = Pos; bPocketAir = bAir;
	const int32 N = PocketItems.Num();
	// (more than a metre in a frame is being put somewhere, not running)
	if (N == 0 || (M->World && M->World->bDriving) || Moved > 1.0) { KnockDist = 0; return; }
	bool bKnock = bLeftOrLanded && Rattles(N, 0, P->Speed, true);
	if (!bAir && Rattles(N, Moved / Dt, P->Speed, false))
	{
		KnockDist += Moved;
		if (KnockDist >= HandKnockEvery) { KnockDist = 0; bKnock = true; }
	}
	else if (!bAir) KnockDist = FMath::Min(KnockDist, HandKnockEvery * .5);
	if (!bKnock || !M->Audio) return;
	FS47Sound S;
	S.Gain = float(.028 + .012 * N) * (bLeftOrLanded ? 1.3f : 1.f);
	S.Rate = 2.25f + .15f * float(Knocks % 3);
	M->Audio->Sfx(FString::Printf(TEXT("stepConcrete%d"), Knocks % 5), S);
	++Knocks;
}

bool FS47Handling::ThrowNow(double Charge)
{
	if (!Live() || !Items.IsValidIndex(Held)) return false;
	FItem& It = Items[Held];
	const FKindDef& D = Def(It.Kind);
	const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
	// out of the hand where the hand is, never from the far side of a wall it is pressed to
	{
		FHitResult H;
		if (Sweep(H, Eye, It.Loc, It.Q, FCollisionShape::MakeBox(It.Half * .9), Query(&It)))
			It.Loc = H.bStartPenetrating ? Eye : H.Location;
	}
	const FVector Dir = (Fwd + FVector(0, 0, .1)).GetSafeNormal();
	const double Speed = ThrowSpeed(D.Mass, Charge) * 100.0 * (It.Kind == EKind::Cigarette ? .5 : 1.0); // (an end is flicked, not thrown)
	FRandomStream R(97 + 13 * Hits + 7 * StoneCount + Held);
	It.Vel = Dir * Speed + It.Vel * .25;
	const double SpinK = It.Kind == EKind::Stone ? 9 : It.Kind == EKind::Can ? 12 : 2.5;
	It.Spin = HandRight(Fwd) * SpinK * (.5 + .5 * Charge) + FVector(R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f), R.FRandRange(-1.f, 1.f)) * SpinK * .3;
	It.State = EState::Fly; It.Air = 0; It.bWasWalkable = Walkable(It.Loc);
	Held = -1; ThrowLoud = -1;
	Release(true);
	if (It.Kind == EKind::Cup) Spill(TEXT("thrown")); // VISIBLE-GEAR-20261114: whatever was in it goes with the throw
	if (M->Audio && Charge > .5) { FS47Sound S; S.At = S47Three::ToThree(Eye); S.Gain = .05f + .05f * float(Charge); S.Rate = 1.8f; S.Lp = 1600; M->Audio->Sfx(TEXT("gust"), S); }
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: threw the %s at %.1f m/s (charge %.2f)"), D.Name, Speed / 100.0, Charge);
	return true;
}

bool FS47Handling::Put()
{
	if (!Live() || !Items.IsValidIndex(Held)) return false;
	// VISIBLE-GEAR-20261114: a cigarette set down by the ashtray goes in it
	if (Items[Held].Kind == EKind::Cigarette && Items.IsValidIndex(TrayIndex) && FVector::Dist(Items[TrayIndex].Loc, M->Player->EyeUE()) < 220) return StubOut();
	FItem& It = Items[Held];
	const FKindDef& D = Def(It.Kind);
	UWorld* W = M->Web->GetWorld();
	const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE(), FlatFwd = HandFlat(Fwd);
	const FCollisionQueryParams Q = Query(&It);
	FQuat Upright(FVector::UpVector, FMath::Atan2(FlatFwd.Y, FlatFwd.X) + (It.Kind == EKind::Crate || It.Kind == EKind::Box ? UE_HALF_PI : 0));
	if (It.Kind == EKind::Cigarette) Upright = Upright * FQuat(FVector::RightVector, UE_HALF_PI); // a cigarette lies down
	FItem Probe = It; Probe.Q = Upright;
	const double Up = HalfUp(Probe);
	TArray<FVector> Tries;
	// where the view meets a level surface within reach: a table top, a shelf, the floor in front
	{
		FHitResult H;
		if (Trace(H, Eye, Eye + Fwd * 190, Q) && H.ImpactNormal.Z > .8)
		{
			Tries.Add(H.ImpactPoint);
			// and round it on the same surface, in case something stands right there (a vise on a bench)
			for (const double R : { 15.0, 30.0 }) for (int32 A = 0; A < 8; ++A)
			{
				const FVector Off(FMath::Cos(A * UE_PI / 4) * R, FMath::Sin(A * UE_PI / 4) * R, 0);
				FHitResult Near;
				if (Trace(Near, H.ImpactPoint + Off + FVector(0, 0, 25), H.ImpactPoint + Off - FVector(0, 0, 25), Q) && Near.ImpactNormal.Z > .8 && FMath::Abs(Near.ImpactPoint.Z - H.ImpactPoint.Z) < 3) Tries.Add(Near.ImpactPoint);
			}
		}
	}
	// else the ground a step in front, then closer to the feet
	for (const double Ahead : { 65.0, 45.0, 30.0 })
	{
		FHitResult H;
		const FVector Over = Eye + FlatFwd * Ahead;
		if (Trace(H, Over, Over - FVector(0, 0, 260), Q) && H.ImpactNormal.Z > .8) Tries.Add(H.ImpactPoint);
	}
	for (const FVector& S : Tries)
	{
		const FVector L = S + FVector(0, 0, Up + .2);
		// nothing between the hand and there, room for it there, and on this side of any wall
		FHitResult Block;
		if (Sweep(Block, Eye, L + FVector(0, 0, 4), FQuat::Identity, FCollisionShape::MakeSphere(4), Q)) continue;
		if (W->OverlapBlockingTestByChannel(L + FVector(0, 0, 1.5), Upright, ECC_Visibility, FCollisionShape::MakeBox(It.Half * .95), Q)) continue;
		if (!Walkable(L) && FMath::IsFinite(FloorUnder(L)) && L.Z - FloorUnder(L) < 30) continue;
		It.Loc = L; It.Q = Upright; It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Area = M->Web->Area();
		Held = -1;
		Release(true);
		Collide(It, true); Apply(It);
		const FVector N(0, 0, 1);
		const ESurface Surf = SurfaceOf(nullptr, L - FVector(0, 0, Up), N);
		if (M->Audio && It.Kind == EKind::Cup) { FS47Sound Snd; Snd.At = S47Three::ToThree(L); Snd.Gain = .07f; Snd.Rate = Surf == ESurface::Dirt ? 1.6f : 2.3f; M->Audio->Sfx(Surf == ESurface::Dirt ? TEXT("stepGravel1") : TEXT("stepConcrete2"), Snd); }
		else if (M->Audio && It.Kind != EKind::Cigarette)
		{
			FS47Sound Snd; Snd.At = S47Three::ToThree(L); Snd.Gain = It.Kind == EKind::Crate ? .3f : .1f;
			Snd.Rate = It.Kind == EKind::Crate ? .75f : It.Kind == EKind::Can ? 2.2f : 1.3f;
			M->Audio->Sfx(It.Kind == EKind::Can ? TEXT("doorMetal") : It.Kind == EKind::Crate ? TEXT("stepWood1") : Surf == ESurface::Dirt ? TEXT("stepGravel1") : TEXT("thudSoft"), Snd);
		}
		// set down, not dropped: only a crate's weight is heard, and only close by
		S47Noise::Make(S47Three::ToThree(L), It.Kind == EKind::Crate ? .3 : .08, FString::Printf(TEXT("%s set down"), D.Name), true);
		UE_LOG(LogS47Handling, Display, TEXT("S47: handling: set the %s down at %s"), D.Name, *S47Three::ToThree(L).ToCompactString());
		return true;
	}
	if (M->UI) M->UI->Toast(FString::Printf(TEXT("No room to set the %s down there."), D.Name), 2.5f);
	return false;
}

void FS47Handling::Impact(FItem& It, const FHitResult* Hit, const FVector& Normal, double Mps)
{
	if (Clock - It.LastHitAt < .08) return;
	It.LastHitAt = Clock; ++It.Impacts; ++Hits;
	const FKindDef& D = Def(It.Kind);
	const ESurface S = SurfaceOf(Hit, It.Loc - Normal * HalfUp(It, Normal), Normal);
	const double Loud = Loudness(It.Kind, S, Mps);
	const FVector At3 = S47Three::ToThree(It.Loc);
	if (M && M->Audio)
	{
		const float Gain = float(FMath::Clamp(Mps / 9.0, .05, 1.0));
		const int32 V = Hits % 5;
		auto Play = [&](const FString& Name, float G, float Rate) { FS47Sound Snd; Snd.At = At3; Snd.Gain = G; Snd.Rate = Rate; M->Audio->Sfx(Name, Snd); };
		const FString Step = S == ESurface::Dirt ? FString::Printf(TEXT("stepGravel%d"), V) : S == ESurface::Wood ? FString::Printf(TEXT("stepWood%d"), V) : S == ESurface::Soft ? FString::Printf(TEXT("stepCarpet%d"), V) : FString::Printf(TEXT("stepConcrete%d"), V);
		switch (It.Kind)
		{
		case EKind::Stone:
			if (S == ESurface::Metal) Play(TEXT("doorMetal"), .45f * Gain, 2.1f);
			else Play(Step, .9f * Gain, S == ESurface::Dirt ? 1.3f : 1.75f);
			break;
		case EKind::Can:
			Play(TEXT("doorMetal"), .4f * Gain, 2.6f);
			if (S == ESurface::Dirt) Play(Step, .5f * Gain, 1.5f);
			break;
		case EKind::Box:
			Play(TEXT("thudSoft"), .7f * Gain, 1.05f);
			break;
		case EKind::Cup:
			// VISIBLE-GEAR-20261114: china: a high clack on anything hard, duller on the ground
			Play(S == ESurface::Metal ? FString(TEXT("doorMetal")) : Step, .8f * Gain, S == ESurface::Dirt ? 1.7f : 2.6f);
			if (S != ESurface::Dirt && S != ESurface::Soft) Play(FString::Printf(TEXT("stepConcrete%d"), (V + 2) % 5), .45f * Gain, 3.1f);
			break;
		case EKind::Cigarette:
			break; // nothing anyone hears
		default:
			Play(S == ESurface::Metal ? FString(TEXT("doorMetal")) : FString::Printf(TEXT("stepWood%d"), V), .9f * Gain, S == ESurface::Metal ? 1.1f : .7f);
			Play(TEXT("thudSoft"), Gain, .62f);
			break;
		}
	}
	// the loudest impact since it left the hand is the one F10 reports
	if (Loud >= ThrowLoud)
	{
		ThrowLoud = Loud;
		LastHit = FString::Printf(TEXT("%s on %s at %.1f m/s, heard to %.0f m"), D.Name, SurfaceName(S), Mps, S47Noise::Reach(Loud));
	}
	const UPrimitiveComponent* Part = Hit ? Hit->GetComponent() : nullptr;
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: impact %s on %s (%s) at %.1f m/s"), D.Name, SurfaceName(S), Part ? *Part->GetName() : TEXT("a wall the walk zones keep"), Mps);
	S47Noise::Make(At3, Loud, FString::Printf(TEXT("%s on %s"), D.Name, SurfaceName(S)));
}

void FS47Handling::Settle(FItem& It, const FVector& N)
{
	// down on the face nearest the ground, level with it: it lies as it fell, and still
	const FVector Axes[] = { It.Q.GetAxisX(), It.Q.GetAxisY(), It.Q.GetAxisZ() };
	int32 Best = 2; double Most = -1;
	for (int32 I = 0; I < 3; ++I) { const double D = FMath::Abs(FVector::DotProduct(Axes[I], N)); if (D > Most) { Most = D; Best = I; } }
	const FVector From = Axes[Best] * (FVector::DotProduct(Axes[Best], N) >= 0 ? 1.0 : -1.0);
	It.Q = (FQuat::FindBetweenNormals(From, N) * It.Q).GetNormalized();
	FHitResult H;
	if (Trace(H, It.Loc + N * 2, It.Loc - N * 80, Query(&It))) It.Loc = H.ImpactPoint + N * (HalfUp(It, N) + .15);
	else { const double F = FloorUnder(It.Loc); if (FMath::IsFinite(F)) It.Loc.Z = F + HalfUp(It) + .15; }
	It.State = EState::Rest; It.Vel = It.Spin = FVector::ZeroVector; It.Air = 0;
	It.Area = M->Web->Area();
	Collide(It, true); Apply(It);
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the %s came to rest at %s after %d impacts"), Def(It.Kind).Name, *S47Three::ToThree(It.Loc).ToCompactString(), It.Impacts);
}

void FS47Handling::StepFly(FItem& It, double Dt)
{
	const FKindDef& D = Def(It.Kind);
	const FCollisionShape Shape = FCollisionShape::MakeBox(It.Half);
	const FCollisionQueryParams Q = Query(&It);
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(Dt * 120.0), 1, 24);
	const double H = Dt / Steps;
	for (int32 S = 0; S < Steps; ++S)
	{
		It.Air += H;
		It.Vel.Z -= HandGravity * H;
		It.Vel *= 1.0 - .03 * H;
		const FVector From = It.Loc, To = From + It.Vel * H;
		FHitResult Hit;
		bool bHit = Sweep(Hit, From, To, It.Q, Shape, Q);
		if (bHit && Hit.bStartPenetrating)
		{
			// out of whatever it is in, along the way out, before anything else
			It.Loc = From + Hit.Normal * (Hit.PenetrationDepth + .3);
			if (Hit.Normal.Z > .7 && It.Vel.Z < 0) It.Vel.Z = 0;
			continue;
		}
		FVector Next = bHit ? Hit.Location + Hit.Normal * .15 : To;
		FVector N = bHit ? Hit.Normal : FVector::ZeroVector;
		bool bGuard = false;
		// The walk zones stand in for a wall the sweep did not see: out of them low down is into a wall, so it comes back.
		const double Floor = FloorUnder(Next);
		const bool bWalk = Walkable(Next);
		// (A real wall just ahead is left to the sweep, so the stone strikes the wall itself and not the edge of the floor before it.)
		FHitResult Ahead;
		if (!bHit && It.bWasWalkable && !bWalk && (!FMath::IsFinite(Floor) || Next.Z - Floor < 260)
			&& !Sweep(Ahead, Next, Next + HandFlat(It.Vel) * 90, It.Q, Shape, Q))
		{
			const FVector Along = HandFlat(It.Vel);
			N = -Along; bHit = bGuard = true;
			Next = FVector(From.X, From.Y, Next.Z);
		}
		else if (bWalk) It.bWasWalkable = true;
		// never under the ground
		if (FMath::IsFinite(Floor))
		{
			const double Up = HalfUp(It);
			if (Next.Z - Up < Floor - 1.0) { Next.Z = Floor + Up + .15; if (!bHit || N.Z < .7) { bHit = true; N = FVector::UpVector; } }
		}
		It.Loc = Next;
		const double SpinRate = It.Spin.Size();
		if (SpinRate > 1e-3) It.Q = (FQuat(It.Spin / SpinRate, SpinRate * H) * It.Q).GetNormalized();
		if (!bHit) continue;
		const double Vn = FVector::DotProduct(It.Vel, N);
		if (Vn < 0)
		{
			const FVector Vt = It.Vel - N * Vn;
			const double Mps = -Vn / 100.0;
			// what is heard: the blow straight in, or a share of the whole speed when it comes in glancing (a stone skidding in is not silent)
			const double Heard = FMath::Max(Mps, .6 * It.Vel.Size() / 100.0);
			It.Vel = Vt * (1.0 - D.Grip * FMath::Clamp(Mps / 3.0, .25, 1.0)) - N * Vn * D.Bounce;
			if (Heard > .9) Impact(It, bGuard ? nullptr : &Hit, N, Heard);
			It.Spin = It.Spin * .5 + FVector::CrossProduct(N, Vt) / FMath::Max(3.0, It.Half.GetMin()) * .25;
			if (It.Spin.Size() > 30) It.Spin = It.Spin.GetSafeNormal() * 30;
		}
		if (N.Z > .7)
		{
			// rolling and sliding on the ground take the rest of it
			It.Vel.X *= 1.0 - FMath::Min(1.0, 4.0 * H * (1 + D.Grip * 3));
			It.Vel.Y *= 1.0 - FMath::Min(1.0, 4.0 * H * (1 + D.Grip * 3));
			if (It.Vel.Size() < 45) { Settle(It, N); return; }
		}
	}
	if (It.Air > 8) { Settle(It, FVector::UpVector); return; }
	Apply(It);
}

void FS47Handling::StepHeld(FItem& It, double Dt)
{
	const FKindDef& D = Def(It.Kind);
	const FCollisionQueryParams Q = Query(&It);
	const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE(), FlatFwd = HandFlat(Fwd), Right = HandRight(Fwd);
	const bool bArms = It.Kind == EKind::Box || It.Kind == EKind::Crate;
	const double Charge = Charging() ? ChargeOf(DownFor) : 0;
	// a small thing in the right hand, low in the view (VISIBLE-GEAR-20261114: where S47HeldView's table has it); a big one in both
	// arms in front of the belly
	FVector Target = bArms ? Eye + FlatFwd * (42 + It.Half.Y) - FVector(0, 0, It.Kind == EKind::Crate ? 72 : 58)
	                       : S47Three::ToUE(S47HeldView::At(FS47Cam::Of(M->Player.Get()), GearOf(It.Kind), S47HeldView::ESlot::Right));
	// the throw drawn back
	Target += bArms ? -FlatFwd * 14 * Charge : (-Fwd * 20 + Right * 6 + FVector(0, 0, 9)) * Charge;
	{
		// never held through a wall the player stands against
		FHitResult H;
		if (Sweep(H, Eye, Target, FQuat::Identity, FCollisionShape::MakeSphere(FMath::Max(2.0, It.Half.GetMin() * .8)), Q))
			Target = H.bStartPenetrating ? Eye : H.Location;
	}
	// VISIBLE-GEAR-20261114: pressed that close to the eye it is out of the picture (still held), as S47HeldView::Fit has it
	bTooClose = !bArms && FVector::Dist(Eye, Target) < S47HeldView::MinRoom * 100.0;
	const double W0 = FollowRate(D.Mass), Zeta = .72;
	const FVector Acc = (Target - It.Loc) * W0 * W0 - It.Vel * 2 * Zeta * W0;
	It.Vel += Acc * Dt;
	if (It.Vel.Size() > 900) It.Vel = It.Vel.GetSafeNormal() * 900;
	FVector Next = It.Loc + It.Vel * Dt;
	FHitResult H;
	if (Sweep(H, It.Loc, Next, It.Q, FCollisionShape::MakeBox(It.Half), Q))
	{
		if (H.bStartPenetrating) Next = It.Loc + H.Normal * (H.PenetrationDepth + .3);
		else
		{
			Next = H.Location + H.Normal * .15;
			const double Vn = FVector::DotProduct(It.Vel, H.Normal);
			if (Vn < 0) It.Vel -= H.Normal * Vn;
		}
	}
	It.Loc = Next;
	// it hangs and sways with what the hand does
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(FlatFwd.Y, FlatFwd.X)) + (bArms ? 90.0 : 0.0);
	const double Pitch = FMath::Clamp(-FVector::DotProduct(Acc, FlatFwd) * .0016, -14.0, 14.0);
	const double Roll = FMath::Clamp(FVector::DotProduct(Acc, Right) * .0016, -14.0, 14.0);
	FQuat Want = FRotator(bArms ? Roll : Pitch, Yaw, bArms ? -Pitch : Roll).Quaternion();
	// VISIBLE-GEAR-20261114: the mug upright with its handle toward the hand; a cigarette pointing out ahead and a little in, its coal away
	if (It.Kind == EKind::Cup) Want = FRotator(Pitch, Yaw + (It.bGear ? 120.0 - S47HeldView::CupHandleDeg : It.bModel ? 120.0 - HandCupHandleDeg : 30.0), Roll).Quaternion();
	else if (It.Kind == EKind::Cigarette) Want = FRotator(Pitch - 78.0, Yaw - 18.0, Roll).Quaternion();
	It.Q = FQuat::Slerp(It.Q, Want, float(FMath::Min(1.0, Dt * W0 * .55))).GetNormalized();
	It.Area = M->Web->Area();
	// left behind (a door frame, a corner): it slips out of the hands and falls where it is
	It.Far = FVector::Dist(Target, It.Loc) > 140 ? It.Far + Dt : 0;
	if (It.Far > .45)
	{
		UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the %s slipped out of reach"), D.Name);
		Held = -1; Release(true); It.State = EState::Fly; It.Air = 0; It.bWasWalkable = Walkable(It.Loc);
	}
	Apply(It);
}

void FS47Handling::Step(double Dt)
{
	if (!Live() || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active()) return;
	if (!bBuilt) Build();
	FS47FreeformSession* F = M->Freeform.Get();
	// VISIBLE-GEAR-20261114: what the picture shows (S47HeldView), and the lamp told where it is held (also while a menu is open)
	{
		const S47HeldView::FFrame View = S47HeldView::Resolve(S47HeldView::Gather(M));
		bHideHand = Holding() && !View.bHand;
		if (M->Night && M->Night->Flashlight)
		{
			// the lamp's place clear of any wall, or its light at the eye (S47HeldView::Fit)
			const FS47Cam Cam = FS47Cam::Of(M->Player.Get());
			FVector LampAt = S47HeldView::At(Cam, S47HeldView::EGear::Lamp, S47HeldView::ESlot::Left);
			// GEAR-MODELS-20261115: tried a few centimetres past the lens, where S47Flashlight puts the light, so that neither the glass
			// nor the light stands in a wall
			LampAt += (LampAt - Cam.Pos).GetSafeNormal() * .06;
			bool bPulled = false;
			const bool bRoom = S47HeldView::Fit(M, Cam, LampAt, &bPulled);
			M->Night->Flashlight->HoldInView(View.bLamp, bRoom && !bPulled);
		}
	}
	if (F->Held())
	{
		// a menu or a paper: nothing moves, and a throw half drawn is not let go when it closes
		bDown = false; DownFor = 0; bPressTaken = true;
		return;
	}
	if (!FMath::IsFinite(Dt) || Dt <= 0) return;
	Dt = FMath::Min(Dt, .05);
	Clock += Dt;
	// in the truck, or the parcel taken up: what was in the hand is put down by the feet
	if (Holding() && ((M->World && M->World->bDriving) || (F->Field && F->Field->ParcelStage() == 2)))
	{
		FItem& It = Items[Held];
		Held = -1; Release(true); It.State = EState::Fly; It.Vel = FVector::ZeroVector; It.Air = 0; It.bWasWalkable = Walkable(It.Loc);
		if (It.Kind == EKind::Cup) Spill(TEXT("dropped"));
	}
	APlayerController* PC = M->Web->GetWorld()->GetFirstPlayerController();
	const bool bKey = PC && S47Keys::Down(PC, TEXT("throw")) && !M->ModalOpen() && !(M->World && M->World->bDriving);
	if (bKey && !bDown)
	{
		bDown = true; DownFor = 0; bPressTaken = false;
		if (!Holding())
		{
			// empty-handed: what is in view, else a stone out of the pocket, else one off the ground
			bPressTaken = true;
			const FString Focus = M->Player->FocusedId();
			switch (EmptyHanded(Focus.StartsWith(TEXT("phys:")) && Focus != HandPutId, PocketItems.Num()))
			{
			case EEmpty::PickUpInView: PickUp(IndexOf(Focus)); break;
			case EEmpty::FromPocket: if (!TakeOut()) PickStone(); break;
			default: PickStone(); break;
			}
		}
	}
	else if (bKey) DownFor += Dt;
	else if (bDown)
	{
		bDown = false;
		if (!bPressTaken && Holding())
		{
			// a tap: a stone into the pocket while there is room (and, looking at bare ground, the next one up off it), else set down
			if (DownFor >= .18) ThrowNow(ChargeOf(DownFor));
			else if (Tapped(Items[Held].Kind, PocketItems.Num()) == ETap::IntoPocket && PocketHeld()) PickStone();
			else Put();
		}
		bPressTaken = false; DownFor = 0;
	}
	StepPocket(Dt);
	for (int32 I = 0; I < Items.Num(); ++I)
	{
		FItem& It = Items[I];
		It.Age += Dt;
		if (It.State == EState::Held) StepHeld(It, Dt);
		else if (It.State == EState::Fly) StepFly(It, Dt);
		Show(It);
	}
	// VISIBLE-GEAR-20261114
	if (M->Web->Area() == TEXT("saro")) HideWebMug();
	PollMug(Dt);
	StepMugSteam();
	StepSmoke(Dt);
	StepPause(Dt);
}

// ---------- VISIBLE-GEAR-20261114: the mug, the cigarette, the pause ----------

void FS47Handling::ShowCoffee()
{
	if (!Items.IsValidIndex(CupIndex)) return;
	FItem& It = Items[CupIndex];
	if (!It.Parts.IsValidIndex(CoffeePart)) return;
	UStaticMeshComponent* C = It.Comp.Get();
	UStaticMeshComponent* P = It.Parts[CoffeePart].Get();
	if (!C || !P) return;
	const bool bOn = C->IsVisible() && Coffee() > 0;
	if (P->IsVisible() != bOn) P->SetVisibility(bOn);
}

void FS47Handling::ShowStubs()
{
	if (!Items.IsValidIndex(TrayIndex)) return;
	FItem& It = Items[TrayIndex];
	UStaticMeshComponent* C = It.Comp.Get();
	const bool bShown = C && C->IsVisible();
	// the ends, one each, as many as there are; the ash after the first; the pack beside it while there are cigarettes in SARO's stock
	const FS47FreeformWorld* Fw = M && M->Freeform ? M->Freeform->Field.Get() : nullptr;
	const bool bPack = Fw && Fw->InventoryCount(TEXT("cigarettes")) > 0;
	auto Set = [&It](int32 I, bool bOn) { if (It.Parts.IsValidIndex(I)) if (UStaticMeshComponent* P = It.Parts[I].Get(); P && P->IsVisible() != bOn) P->SetVisibility(bOn); };
	for (int32 S = 0; S < HandTrayShown && TrayStub0 >= 0; ++S) Set(TrayStub0 + S, bShown && S < Stubs);
	Set(TrayAsh, bShown && Stubs > 0);
	Set(TrayPack, bShown && bPack);
}

bool FS47Handling::MugPouredOn() { return CvDreadMugPoured.GetValueOnAnyThread() != 0; }

bool FS47Handling::MugWhere(FVector& Home, FVector& NowAt) const
{
	if (!Live() || !Items.IsValidIndex(CupIndex) || Held == CupIndex) return false;
	const FItem& It = Items[CupIndex];
	Home = S47Three::ToThree(It.HomeLoc - FVector(0, 0, HalfUp(It)));
	NowAt = S47Three::ToThree(It.Loc);
	return true;
}

bool FS47Handling::MugUnseen(const FVector& Bottom, double Yaw)
{
	if (!MugPouredOn() || !Live() || !Items.IsValidIndex(CupIndex) || Held == CupIndex || !M->Freeform || !M->Freeform->Fatigue || Bottom.ContainsNaN() || !FMath::IsFinite(Yaw)) return false;
	FItem& It = Items[CupIndex];
	Place(It, Bottom, Yaw);
	if (M->Freeform->Fatigue->MugLevel() == 0) M->Freeform->Fatigue->FillMug();
	// full and hot, the heat clock held until it is found (a day ahead: ColdNow is false until MugWarm)
	MugSeen = FMath::Clamp(M->Freeform->Fatigue->MugLevel(), 0, 2); bSpilled = bSpillReset = bColdSaid = false; MugPoll = .25;
	MugPoured = Now() + 86400.;
	ShowCoffee();
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the mug set down full and hot at (%.2f %.2f %.2f) while the player was away"), Bottom.X, Bottom.Y, Bottom.Z);
	return true;
}

void FS47Handling::MugWarm()
{
	if (MugPoured > Now()) MugPoured = Now();
}

void FS47Handling::MugCool()
{
	if (MugPoured > Now() - ColdAfter) MugPoured = Now() - ColdAfter - 1.;
}

void FS47Handling::StepMugSteam()
{
	// a hot mug at rest at SARO steams (s47.dread.MugPoured); the project's own smoke system, a thin white rising thread
	bool bWant = false; FVector Top = FVector::ZeroVector;
	if (Items.IsValidIndex(CupIndex) && M && M->Web && M->Web->Area() == TEXT("saro"))
	{
		const FItem& It = Items[CupIndex];
		const UStaticMeshComponent* C = It.Comp.Get();
		bWant = C && C->IsVisible() && It.State == EState::Rest && Held != CupIndex && MugSteams(MugPouredOn(), true, Coffee() > 0, ColdNow(MugPoured, Now()));
		Top = It.Loc + FVector(0, 0, HalfUp(It) + 2);
	}
	UNiagaraComponent* N = MugSteam.Get();
	if (!N)
	{
		if (!bWant || !M->Web || bMugSteamTried) return;
		bMugSteamTried = true; // one try: a missing system is not asked for every frame
		N = S47FxPass::Make(M->Web.Get(), M->Web->GetRootComponent(), S47FxPass::Smoke, TEXT("S47MugSteam"));
		if (!N) return;
		MugSteam = N;
	}
	if (!bWant) { if (N->IsActive()) N->Deactivate(); return; }
	S47FxPass::FSmoke Sm;
	Sm.Rate = float(5 * S47FxPass::Share(S47FxPass::Tier(M))); Sm.Velocity = FVector(0, 0, 16); Sm.Rise = 14; Sm.Spread = 2; Sm.Size = 2.5f; Sm.Grow = 14; Sm.Life = 1.8f; Sm.Color = FLinearColor(1, 1, 1, .16f);
	N->SetWorldLocation(Top);
	S47FxPass::Apply(N, S47FxPass::SmokeFrame(Sm));
	if (!N->IsActive()) N->Activate(true);
}

void FS47Handling::PollMug(double Dt)
{
	// FS47Fatigue keeps the coffee (its "mug": 0 empty, 1 full, 2 half; filled at the machine, drunk by Use("mug")); it is read here
	// (MugLevel) four times a second, never changed but for a spill (below)
	MugPoll -= Dt;
	if (bSpillReset) MugPoll = 0; // (a spill is settled at once)
	if (MugPoll > 0 || !M->Freeform || !M->Freeform->Fatigue) return;
	MugPoll = .25;
	const int32 Level = FMath::Clamp(M->Freeform->Fatigue->MugLevel(), 0, 2);
	if (Level > 0 && MugSeen == 0)
	{
		// poured at the machine just now: hot, and into the hand (the mug is what it is poured into, wherever it was standing)
		MugPoured = Now(); bSpilled = bSpillReset = bColdSaid = false;
		MugInHand();
	}
	else if (Level > 0 && MugSeen < 0 && MugPoured < 0) MugPoured = Now(); // an older save: hot from now
	if (Level == 0 && !bSpillReset) bSpilled = false;
	MugSeen = Level;
	ShowCoffee();
	// a spill empties FS47Fatigue's mug at once (no caffeine from it)
	if (bSpillReset)
	{
		M->Freeform->Fatigue->SpillMug();
		bSpillReset = false; MugSeen = 0;
		UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the spilt coffee: the fatigue's mug is empty"));
	}
}

void FS47Handling::MugInHand()
{
	if (!Live() || !Items.IsValidIndex(CupIndex)) return;
	FItem& It = Items[CupIndex];
	if (Held == CupIndex) return;
	// the hands full (or the parcel in both arms): it stands beside the machine
	const auto ByThePot = [this, &It]
	{
		const FVector Pot = S47Three::ToThree(M->Web->PropLocation(TEXT("coffeePot")));
		if (!Pot.IsNearlyZero()) Place(It, Pot + FVector(.22, .2, 0), 2.2);
	};
	if (Holding() || (M->World && M->World->bDriving) || (M->Freeform && M->Freeform->Field && M->Freeform->Field->ParcelStage() == 2)) { ByThePot(); return; }
	It.State = EState::Rest; It.Area = M->Web->Area(); It.Vel = It.Spin = FVector::ZeroVector;
	It.Loc = S47Three::ToUE(S47HeldView::At(FS47Cam::Of(M->Player.Get()), S47HeldView::EGear::Cup, S47HeldView::ESlot::Right));
	Collide(It, true); Apply(It); Show(It);
	if (!PickUp(CupIndex)) ByThePot();
}

bool FS47Handling::DevMugInHand()
{
	if (!Items.IsValidIndex(CupIndex) || Holding()) return false;
	MugInHand();
	return Held == CupIndex;
}

void FS47Handling::Spill(const TCHAR* Why)
{
	if (Coffee() <= 0) return;
	bSpilled = bSpillReset = true;
	ShowCoffee();
	const bool bHand = Why && FCString::Strcmp(Why, TEXT("running")) == 0;
	if (M && M->Audio && Items.IsValidIndex(CupIndex)) M->Audio->Pour(Items[CupIndex].Loc);
	if (bHand && M && M->UI) M->UI->Toast(TEXT("The coffee slops over the rim and down my front. The mug is empty."), 3);
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the coffee spilt (%s)"), Why ? Why : TEXT(""));
}

bool FS47Handling::Drink()
{
	if (!Items.IsValidIndex(Held) || Items[Held].Kind != EKind::Cup || Coffee() <= 0 || !M->Freeform || !M->Freeform->Fatigue) return false;
	const bool bCold = ColdNow(MugPoured, Now());
	// FS47Fatigue's own cup: its caffeine, its count of the day's cups and its words (burnt; another one, hands not steady)
	// (Use("mug") is the desk's mug and only in SARO's area: with the cup in the hand out of it nothing happened. Sip is the hand's)
	if (!M->Freeform->Fatigue->Sip()) return false;
	MugPoll = 0; PollMug(0);
	if (bCold && M->UI) M->UI->Toast(Coffee() > 0 ? TEXT("Gone cold. I drink it anyway.") : TEXT("The last of it, stone cold."), 2.8f);
	return true;
}

bool FS47Handling::RtDrinks(EKind InHand, int32 CoffeeLeft, bool bLitCig, bool bCameraUp, bool bPad)
{
	return bPad && !bCameraUp && ((InHand == EKind::Cup && CoffeeLeft > 0) || (InHand == EKind::Cigarette && bLitCig));
}

bool FS47Handling::CameraUp() const { return M && M->FieldCamera && M->FieldCamera->bRaised; }

bool FS47Handling::RtUse()
{
	if (!Live() || !Items.IsValidIndex(Held) || M->ModalOpen() || !RtDrinks(Items[Held].Kind, Coffee(), bLit, CameraUp(), true)) return false;
	return UseHeld();
}

bool FS47Handling::UseHeld()
{
	if (!Items.IsValidIndex(Held)) return false;
	const EKind K = Items[Held].Kind;
	if (K == EKind::Cup && Coffee() > 0) return Drink();
	if (K == EKind::Cigarette && bLit)
	{
		// a draw: the coal flares in the picture, a breath of smoke out (SMOKE-EMBER-20261122: and its light with it, seen in the dark)
		DrawLeft = 1.5; bDrawBegun = true;
		if (M->Audio) { FS47Sound S; S.Gain = .035f; S.Rate = .7f; S.Lp = 900; M->Audio->Sfx(TEXT("gust"), S); }
		return true;
	}
	return Put();
}

bool FS47Handling::LightCigarette(bool bFree)
{
	if (!Live() || Holding() || !M->IsFreeform() || (M->World && M->World->bDriving)) return false;
	FS47FreeformWorld* Fw = M->Freeform ? M->Freeform->Field.Get() : nullptr;
	if (Fw && Fw->ParcelStage() == 2) return false; // the parcel in both arms (and nothing taken out of the pack for it)
	if (!bFree)
	{
		if (!Fw || Fw->InventoryCount(TEXT("cigarettes")) <= 0)
		{
			if (M->UI) M->UI->Toast(TEXT("The pack is empty. The gas station in Caliche sells them."), 2.6f);
			return false;
		}
		if (!Fw->Consume(TEXT("cigarettes"))) return false;
	}
	const FVector Hand = S47HeldView::At(FS47Cam::Of(M->Player.Get()), S47HeldView::EGear::Cigarette, S47HeldView::ESlot::Right);
	if (!Items.IsValidIndex(CigIndex) || !Items[CigIndex].Comp.IsValid()) CigIndex = Spawn(EKind::Cigarette, Hand, 0, M->Web->Area(), true);
	if (!Items.IsValidIndex(CigIndex)) return false;
	FItem& It = Items[CigIndex];
	// a whole one again (the last was smoked down to its end)
	It.Half = It.Scale0 * 50.0;
	if (UStaticMeshComponent* C = It.Comp.Get()) C->SetWorldScale3D(It.Scale0);
	CigaretteModel(It, false);
	It.State = EState::Rest; It.Area = M->Web->Area(); It.Vel = It.Spin = FVector::ZeroVector; It.Loc = S47Three::ToUE(Hand);
	Collide(It, true); Apply(It); Show(It);
	if (!PickUp(CigIndex)) return false;
	bLit = true; LitAt = Clock; DrawLeft = 1.5; FlameLeft = .7; // (real time: Handling's own clock)
	if (M->Audio)
	{
		// the lighter: its wheel, and the flame catching
		FS47Sound Click; Click.Gain = .13f; Click.Rate = 2.7f; M->Audio->Sfx(TEXT("switch"), Click);
		FS47Sound Flame; Flame.Gain = .03f; Flame.Rate = 2.2f; Flame.Lp = 1400; M->Audio->Sfx(TEXT("gust"), Flame);
	}
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: a cigarette lit%s (%d left)"), bFree ? TEXT(" (F10)") : TEXT(""), Fw ? Fw->InventoryCount(TEXT("cigarettes")) : 0);
	return true;
}

bool FS47Handling::StubOut()
{
	if (!Live() || !Items.IsValidIndex(Held) || Items[Held].Kind != EKind::Cigarette) return false;
	FItem& It = Items[Held];
	const bool bWasLit = bLit;
	Held = -1; Release(true); bLit = false;
	It.State = EState::Rest; It.Area = TEXT("none"); It.Vel = It.Spin = FVector::ZeroVector;
	Collide(It, true); Show(It);
	Stubs = FMath::Min(Stubs + 1, 99);
	ShowStubs();
	if (M->Audio && Items.IsValidIndex(TrayIndex)) { FS47Sound S; S.At = S47Three::ToThree(Items[TrayIndex].Loc); S.Gain = .05f; S.Rate = 2.4f; M->Audio->Sfx(TEXT("stepConcrete3"), S); }
	UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the cigarette %s in the ashtray (%d ends)"), bWasLit ? TEXT("put out") : TEXT("end dropped"), Stubs);
	return true;
}

void FS47Handling::StepSmoke(double Dt)
{
	if (!Items.IsValidIndex(CigIndex)) return;
	FItem& It = Items[CigIndex];
	DrawLeft = FMath::Max(0.0, DrawLeft - Dt);
	FlameLeft = FMath::Max(0.0, FlameLeft - Dt);
	const double Burn = bLit ? Burnt(LitAt, Clock) : 1.0;
	if (bLit && Burn >= 1)
	{
		// smoked down to the filter: an end, shorter, its coal out
		bLit = false;
		const FVector Short = It.Scale0 * FVector(1, 1, HandEndShort);
		It.Half = Short * 50.0;
		if (UStaticMeshComponent* C = It.Comp.Get()) C->SetWorldScale3D(Short);
		CigaretteModel(It, true);
		UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the cigarette is smoked down to its end"));
	}
	if (UMaterialInstanceDynamic* Mid = Coal.Get())
	{
		const double Glow = bLit ? CoalGlow(Burn, DrawLeft) : 0.0;
		const bool bFlame = bLit && FlameLeft > 0;
		// (a coal is small: it must be bright to read in the picture, at a draw brighter still)
		const double Power = bFlame ? 140.0 * FlameLeft / .7 + 60.0 * Glow : 90.0 * Glow;
		if (bCoalGear)
		{
			// GEAR-MODELS-20261115: the model's Ember slot. Its map is the glow's own orange (no tint over it), and the master has no
			// EmissivePower (read 22 Nov): the power goes into the colour, a fresh coal at rest (CoalGlow .45) at s47.gear.EmberGlow
			const float K = float(Power / (90.0 * .45)) * FMath::Max(0.f, CvGearEmber.GetValueOnGameThread());
			Mid->SetVectorParameterValue(TEXT("Emissive"), (bFlame ? GearFlameTint : FLinearColor::White) * K);
		}
		else
		{
			Mid->SetVectorParameterValue(TEXT("Emissive"), S47Three::Hex(bFlame ? 0xffc46a : 0xff4a12));
			Mid->SetScalarParameterValue(TEXT("EmissivePower"), float(Power));
		}
	}
	StepEmber(Dt, Burn);
}

void FS47Handling::StepEmber(double Dt, double Burn)
{
	// SMOKE-EMBER-20261122: the light at the coal, on what is held (its paper, the end), and what is seen of it out there
	const bool bOn = SmokeOn();
	const bool bSky = M->Life && M->Life->Sky.IsValid();
	const double Day = bSky ? M->Life->Sky->Daylight() : 1.0, DayRule = bSky ? M->Life->Sky->DaylightGame : 1.0;
	const UStaticMeshComponent* Root = Items.IsValidIndex(CigIndex) ? Items[CigIndex].Comp.Get() : nullptr;
	const double Lm = bOn && bLit && Root && Root->IsVisible() ? EmberLight(CoalGlow(Burn, DrawLeft), EmberFlicker(Clock), Day) : 0.0;
	UPointLightComponent* L = Ember.Get();
	if (!L && Lm > 0)
		if (UStaticMeshComponent* P = CoalPart.Get())
		{
			AActor* Owner = P->GetOwner();
			UObject* Outer = Owner ? static_cast<UObject*>(Owner) : static_cast<UObject*>(P);
			L = NewObject<UPointLightComponent>(Outer, MakeUniqueObjectName(Outer, UPointLightComponent::StaticClass(), FName(TEXT("S47CigaretteEmber"))));
			L->SetupAttachment(P); L->SetMobility(EComponentMobility::Movable);
			L->SetAbsolute(false, false, true); L->SetRelativeScale3D(FVector::OneVector); // (the coal's piece is scaled flat: not the light)
			L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0); L->SetLightColor(FLinearColor(1.f, .36f, .08f));
			L->SetAttenuationRadius(float(EmberReachM * 100.0)); L->SetSourceRadius(.4f);
			L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0.f); L->SetAffectTranslucentLighting(false);
			L->SetVisibility(false); L->RegisterComponent();
			Ember = L;
			UE_LOG(LogS47Handling, Display, TEXT("S47: handling: the cigarette's ember light made"));
		}
	if (L)
	{
		const bool bShow = Lm > 0;
		if (L->IsVisible() != bShow) L->SetVisibility(bShow);
		if (bShow) { L->SetIntensity(float(Lm)); L->SetAttenuationRadius(float(EmberReach(DrawLeft) * 100.0)); }
	}
	// seen: outdoors in the dark, from week two, into the one number (nobody's kind)
	if (bOn && bLit && M->Freeform && M->Freeform->RulesLive() && M->Freeform->Attention)
	{
		const bool bOut = M->Space == TEXT("yard") && !(M->World && M->World->bDriving);
		const double Pts = EmberSeen(Dt, bDrawBegun, bLit, bOut, DayRule < .25, FS47FreeformSession::NightOf(M->Freeform->Clock()));
		if (Pts > 0) M->Freeform->Attention->Add(Pts, TEXT("a cigarette's ember seen in the dark"));
	}
	bDrawBegun = false;
}

// ---------- SMOKE-EMBER-20261122: the rules ----------

bool FS47Handling::SmokeOn() { return CvPauseSmoke.GetValueOnGameThread() != 0; }

double FS47Handling::EmberSeen(double Dt, bool bDrawBegunNow, bool bLitNow, bool bOutdoors, bool bDark, int32 Night)
{
	if (!bLitNow || !bOutdoors || !bDark || Night < EmberFromNight || !FMath::IsFinite(Dt) || Dt < 0) return 0;
	return EmberPerSec * Dt + (bDrawBegunNow ? EmberDraw : 0.0);
}

double FS47Handling::EmberFlicker(double T)
{
	if (!FMath::IsFinite(T)) return 1;
	return FMath::Clamp(.86 + .09 * FMath::Sin(T * 13.1) + .05 * FMath::Sin(T * 37.7 + 1.3), .7, 1.0);
}

double FS47Handling::EmberLight(double Glow, double Flicker, double Daylight)
{
	if (!FMath::IsFinite(Glow) || Glow <= 0 || !FMath::IsFinite(Daylight) || Daylight >= EmberDark) return 0;
	// in as the light goes, whole by the time it is properly dark
	const double Dark = 1.0 - FMath::Clamp(Daylight / EmberDark, 0.0, 1.0);
	return EmberLumens * FMath::Clamp(Glow, 0.0, 1.0) * FMath::Clamp(FMath::IsFinite(Flicker) ? Flicker : 1.0, 0.0, 1.0) * FMath::SmoothStep(0.0, .4, Dark);
}

double FS47Handling::EmberReach(double DrawLeft)
{
	const double Draw = FMath::IsFinite(DrawLeft) && DrawLeft > 0 ? FMath::Sin(FMath::Clamp(DrawLeft / 1.5, 0.0, 1.0) * UE_DOUBLE_PI) : 0.0;
	return FMath::Lerp(EmberReachM, EmberDrawReachM, Draw);
}

void FS47Handling::StepPause(double Dt)
{
	if (M->Mode != US47Main::EMode::Play) { PauseStill = 0; bPauseFeet = bLastFeet = false; return; }
	const AS47Walker* P = M->Player.Get();
	const FVector Feet = P->Pos;
	const bool bDriving = M->World && M->World->bDriving;
	// running, from how far the feet went this frame: for the coffee, and for when a spill may be settled
	const double Moved = bLastFeet ? FVector2D(Feet.X - LastFeet.X, Feet.Z - LastFeet.Z).Size() : 0.0;
	LastFeet = Feet; bLastFeet = true;
	const bool bRun = !bDriving && Moved < 1.0 && Spills(Moved / FMath::Max(Dt, 1e-3), P->Speed, false);
	SinceRun = bRun ? 0.0 : SinceRun + Dt;
	if (Items.IsValidIndex(Held) && Items[Held].Kind == EKind::Cup && Coffee() > 0 && !bDriving && Moved < 1.0 && Spills(Moved / FMath::Max(Dt, 1e-3), P->Speed, P->InAir()))
	{
		if ((RunFor += Dt) >= HandSpillRun) { RunFor = 0; Spill(TEXT("running")); }
	}
	else RunFor = 0;
	// the pause: still at the stoop, or still with the mug or a cigarette in the hand
	const bool bWith = Items.IsValidIndex(Held) && PausesWith(Items[Held].Kind); // SMOKE-EMBER-20261122: the mug and the cigarette alike
	if (!bPauseFeet) { PauseFeet = Feet; bPauseFeet = true; }
	const double Sway = FVector2D(Feet.X - PauseFeet.X, Feet.Z - PauseFeet.Z).Size();
	if (bDriving || P->InAir() || !(bWith || AtStoop()) || Sway > HandStillSway) { PauseStill = 0; PauseFeet = Feet; }
	else PauseStill += Dt;
}

// ---------- tested without a world ----------

bool FS47Handling::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s handling: %s"), b ? TEXT("PASS") : TEXT("FAIL"), What)); bOk &= b; };
	{
		// GEAR-MODELS-20261115: the free models' packages (Content/Free is not in Git: a build without it has the basic shapes, and says
		// so; a build with the office set has every one of them, each loadable)
		const TCHAR* const Packages[] = { HandCupModel, HandCigModel, HandStubModel, HandBentModel, HandTrayModel, HandAshModel, HandPackModel };
		bool bNamed = true, bAll = true, bAny = false;
		for (const TCHAR* const P : Packages)
		{
			bNamed &= FString(P).StartsWith(TEXT("/Game/Free/Office/")) && FPackageName::IsValidLongPackageName(P) && FString(P).Contains(TEXT("/StaticMeshes/"));
			const bool bHere = FPackageName::DoesPackageExist(P);
			bAll &= bHere; bAny |= bHere;
		}
		Check(bNamed, TEXT("the mug's, the cigarette's and the ashtray's free models are named as packages under /Game/Free/Office"));
		if (!bAny) Lines.Add(TEXT("ok handling: no office models in this build (the basic shapes stand in)"));
		else
		{
			bool bLoads = bAll;
			for (const TCHAR* const P : Packages) bLoads &= HandFree(P) != nullptr;
			Check(bLoads, TEXT("with the office set in the build every one of the gear's free models is there and loads (none left to the basic shape)"));
		}
	}
	const double Stone = Def(EKind::Stone).Mass, Can = Def(EKind::Can).Mass, Box = Def(EKind::Box).Mass, Crate = Def(EKind::Crate).Mass;
	Check(Can < Stone && Stone < Box && Box < Crate && Crate >= 6 && Def(EKind::Crate).bBlocksSight && !Def(EKind::Stone).bBlocksSight, TEXT("a can, a stone, a carton and a crate, lightest to heaviest; only the big ones stand in a line of sight"));
	Check(ChargeOf(0.1) == 0 && ChargeOf(0.6) > 0 && ChargeOf(0.6) < ChargeOf(0.9) && ChargeOf(1.2) == 1 && ChargeOf(9) == 1 && ChargeOf(std::numeric_limits<double>::quiet_NaN()) == 0, TEXT("a tap is no throw; the longer the key is held, the harder, to a full throw at about a second"));
	Check(ThrowSpeed(Stone, 1) > 11 && ThrowSpeed(Stone, 1) < 15.5 && ThrowSpeed(Stone, 0) < ThrowSpeed(Stone, 1) * .4 && ThrowSpeed(Stone, 0) > 2, TEXT("a stone: a lob of a few metres a second to some fourteen"));
	Check(ThrowSpeed(Crate, 1) < 5 && ThrowSpeed(Box, 1) < ThrowSpeed(Stone, 1) * .6 && ThrowSpeed(Can, 1) <= 15, TEXT("heavier leaves the hand slower: a crate is only heaved"));
	Check(FollowRate(Stone) > 2 * FollowRate(Crate) && FollowRate(Crate) >= 3.2 && FollowRate(Stone) <= 14, TEXT("a stone follows the hand at once, a crate hangs behind it"));
	Check(WalkScale(Stone) == 1 && WalkScale(Can) == 1 && WalkScale(Crate) < .75 && WalkScale(Crate) >= .6 && WalkScale(Box) < 1 && WalkScale(Box) > WalkScale(Crate), TEXT("a crate in the arms slows the walk; a stone does not"));
	Check(Loudness(EKind::Stone, ESurface::Metal, 8) > Loudness(EKind::Stone, ESurface::Hard, 8) && Loudness(EKind::Stone, ESurface::Hard, 8) > Loudness(EKind::Stone, ESurface::Dirt, 8)
		&& Loudness(EKind::Stone, ESurface::Dirt, 8) > Loudness(EKind::Stone, ESurface::Soft, 8), TEXT("metal rings louder than concrete, concrete than dirt, dirt than carpet"));
	Check(S47Noise::Reach(Loudness(EKind::Stone, ESurface::Dirt, 9)) >= 9 && S47Noise::Reach(Loudness(EKind::Stone, ESurface::Metal, 9)) >= 15 && S47Noise::Reach(Loudness(EKind::Stone, ESurface::Dirt, 1)) < 2.5 && Loudness(EKind::Box, ESurface::Dirt, 9) < Loudness(EKind::Stone, ESurface::Dirt, 9),
		TEXT("a hard-thrown stone on dirt carries some ten metres, on metal fifteen or more; a tap a metre or two; a carton less than a stone"));
	Check(Loudness(EKind::Stone, ESurface::Dirt, 0) == 0 && Loudness(EKind::Stone, ESurface::Dirt, std::numeric_limits<double>::quiet_NaN()) == 0 && Loudness(EKind::Crate, ESurface::Metal, 100) <= 2, TEXT("still is silent, and nothing is louder than the listeners' scale"));
	// the noise board: posted, read as the loudest fresh one, counted once each
	S47Noise::Clear();
	const int32 Before = S47Noise::Count();
	S47Noise::Make(FVector(1, 0, 1), .02, TEXT("nothing"));
	S47Noise::Make(FVector(2, 0, 2), .6, TEXT("quiet"));
	S47Noise::Make(FVector(3, 0, 3), 1.1, TEXT("loud"));
	const TOptional<S47Noise::FNoise> L = S47Noise::Latest(1.0);
	Check(S47Noise::Count() == Before + 2 && L && L->What == TEXT("loud") && S47Noise::Last() && S47Noise::Last()->Serial == L->Serial, TEXT("a noise too quiet to hear is not posted; the loudest fresh one is what the listeners get"));
	S47Noise::Clear();
	Check(!S47Noise::Latest(1.0), TEXT("cleared, nothing is heard"));
	// The lure: a small one hunting, the player far off and still, a stone landing to its side. It goes to the stone.
	{
		FS47RoswellBrain::FWorld World;
		World.CanStand = [](const FVector& P) { return !P.ContainsNaN(); };
		World.CanMove = [](const FVector&, const FVector&) { return true; };
		World.FindPath = [](const FVector&, const FVector& To) { return TArray<FVector>{ To }; };
		World.Sight = [](const FVector&, const FVector&) { return true; };
		FS47RoswellBrain::FInput In; In.PlayerFeet = FVector(0, 0, 40); In.PlayerEye = In.PlayerFeet + FVector(0, 1.62, 0); In.PlayerSpeed = 0;
		const FVector StoneAt(7, 0, -3);
		FS47RoswellBrain Hunter; Hunter.Start(FS47RoswellBrain::EMode::Hunt, FVector::ZeroVector, 0, 11);
		Hunter.Tick(.1, In, World);
		const bool bNoMemory = !Hunter.bHasPlayerMemory;
		In.Noise = FS47RoswellBrain::FNoise{ StoneAt, Loudness(EKind::Stone, ESurface::Dirt, 9) };
		Hunter.Tick(.1, In, World);
		In.Noise.Reset();
		const double Start = FVector::Dist(Hunter.Pos, StoneAt);
		for (int32 I = 0; I < 40; ++I) Hunter.Tick(.1, In, World);
		Check(bNoMemory && Hunter.LastKnownPlayer.Equals(StoneAt) && FVector::Dist(Hunter.Pos, StoneAt) < Start - 1.5 && FVector::Dist(Hunter.Pos, In.PlayerFeet) > 30,
			TEXT("a hunting one that has not found the player goes to where the stone landed, away from the player"));
		FS47RoswellBrain Deaf; Deaf.Start(FS47RoswellBrain::EMode::Hunt, FVector::ZeroVector, 0, 11);
		In.Noise = FS47RoswellBrain::FNoise{ StoneAt, Loudness(EKind::Stone, ESurface::Dirt, 1) };
		Deaf.Tick(.1, In, World);
		Check(!Deaf.bHasPlayerMemory, TEXT("a stone dropped at the feet, eight metres from it, is not heard"));
	}
	// STONE-POCKET-20261109: the pocket
	{
		Check(PocketSize == 3, TEXT("pocket: three stones fit"));
		Check(EmptyHanded(true, 2) == EEmpty::PickUpInView && EmptyHanded(false, 2) == EEmpty::FromPocket && EmptyHanded(false, 0) == EEmpty::OffTheGround,
			TEXT("pocket: empty-handed, the key takes a loose thing in view first, else a stone out of the pocket, else one off the ground"));
		Check(Tapped(EKind::Stone, 0) == ETap::IntoPocket && Tapped(EKind::Stone, 2) == ETap::IntoPocket && Tapped(EKind::Stone, 3) == ETap::SetDown
			&& Tapped(EKind::Can, 0) == ETap::SetDown && Tapped(EKind::Crate, 0) == ETap::SetDown,
			TEXT("pocket: a tap puts a stone in while there is room; full, or anything but a stone, it is set down as before"));
		// one round as the player has it: a stone up, tapped in three times (each time the next one up off the ground), the fourth tap
		// sets it down; three presses bring the three out to be thrown, and the fourth finds the pocket empty and goes to the ground
		int32 In = 0, Thrown = 0, Downs = 0;
		bool bHand = true;
		for (int32 Tap = 0; Tap < 4; ++Tap)
		{
			if (Tapped(EKind::Stone, In) == ETap::IntoPocket) { ++In; bHand = true; }
			else { ++Downs; bHand = false; }
		}
		for (int32 Press = 0; Press < 4; ++Press)
		{
			if (!bHand && EmptyHanded(false, In) == EEmpty::FromPocket) { --In; bHand = true; }
			if (bHand) { ++Thrown; bHand = false; }
		}
		Check(Downs == 1 && In == 0 && Thrown == 3 && EmptyHanded(false, In) == EEmpty::OffTheGround, TEXT("pocket: filled to three by tapping, the fourth tap sets the stone down; three throws empty it, then the ground again"));
		bool bNoDigits = PocketLine(0).IsEmpty();
		for (int32 K = 1; K <= PocketSize; ++K) for (const TCHAR Ch : PocketLine(K)) bNoDigits &= !FChar::IsDigit(Ch);
		Check(bNoDigits && PocketLine(2) == TEXT("Two stones in your pocket.") && PocketLine(1) == TEXT("A stone in your pocket.") && PocketLine(9) == PocketLine(3),
			TEXT("pocket: the kit says it in words (Two stones in your pocket.), no number; none, no line"));
		Check(!Rattles(0, 3.5, 1.9, true) && !Rattles(2, 1.9, 1.9, false) && !Rattles(2, 0, 1.9, false) && Rattles(2, 3.0, 1.9, false) && Rattles(1, 0, 1.9, true)
			&& !Rattles(3, std::numeric_limits<double>::quiet_NaN(), 1.9, false),
			TEXT("pocket: the stones knock running or jumping, not walking or standing, and not with an empty pocket"));
	}
	// VISIBLE-GEAR-20261114: the mug, the cigarette, the ashtray, and what shows in the picture
	{
		const double Mug = Def(EKind::Cup).Mass, Cig = Def(EKind::Cigarette).Mass;
		Check(Cig < Can && Mug < Box && WalkScale(Mug) == 1 && !Def(EKind::Cup).bBlocksSight && !Def(EKind::Ashtray).bBlocksSight && ThrowSpeed(Mug, 1) > 8,
			TEXT("mug: light, it slows no walk and stands in no line of sight; thrown, it goes as far as a can"));
		Check(S47Noise::Reach(Loudness(EKind::Cup, ESurface::Hard, 9)) >= S47Noise::Reach(Loudness(EKind::Stone, ESurface::Hard, 9)) && Loudness(EKind::Cigarette, ESurface::Hard, 9) < .1,
			TEXT("mug: thrown on concrete it is heard as far as a stone or further; a cigarette end is heard by nothing"));
		Check(GearOf(EKind::Cup) == S47HeldView::EGear::Cup && GearOf(EKind::Cigarette) == S47HeldView::EGear::Cigarette && GearOf(EKind::Stone) == S47HeldView::EGear::Stone && GearOf(EKind::Ashtray) == S47HeldView::EGear::Count,
			TEXT("each thing in the hand has its place in the table; the ashtray is never in the hand"));
		Check(!Spills(1.9, 1.9, false) && !Spills(0, 1.9, false) && Spills(3.0, 1.9, false) && Spills(0, 1.9, true) && !Spills(std::numeric_limits<double>::quiet_NaN(), 1.9, false),
			TEXT("mug: walking with it is fine; running or jumping, the coffee goes"));
		Check(!ColdNow(100, 100 + 599) && ColdNow(100, 100 + 600) && !ColdNow(-1, 1e6) && ColdAfter == 600, TEXT("mug: the coffee is cold ten minutes of the clock after it was poured"));
		Check(MugSteams(true, true, true, false) && !MugSteams(false, true, true, false) && !MugSteams(true, false, true, false) && !MugSteams(true, true, false, false) && !MugSteams(true, true, true, true) && !ColdNow(1000 + 86400., 1000),
			TEXT("mug (N-36): a hot full mug at rest steams; off, held, empty or cold it does not; a mug poured ahead of the clock is not cold"));
		Check(SmokeFor == 180 && SmokeFor > 4 * PauseAfter && Burnt(0, 0) == 0 && FMath::IsNearlyEqual(Burnt(0, 90), .5) && Burnt(0, 180) == 1 && Burnt(-1, 5) == 1,
			TEXT("cigarette: some three minutes of real time from lit to its end, long enough for the twenty-second pause while it burns"));
		Check(CoalGlow(.1, 0) > .2 && CoalGlow(.1, .75) > CoalGlow(.1, 0) + .3 && CoalGlow(1, 0) == 0 && CoalGlow(.9, 0) < CoalGlow(.1, 0) && CoalGlow(.5, 0) <= 1,
			TEXT("cigarette: the coal glows while it burns, flares at a draw, dulls toward the end and is out at it"));
		Check(PauseAfter >= 15 && PauseAfter <= 30, TEXT("pause: some twenty seconds standing still"));
		// SMOKE-EMBER-20261122: the smoke break eases as the coffee does; the ember's light at night; seen out there from week two, a little
		{
			FS47StressIn In; In.PauseSeconds = PauseAfter + 1;
			const double To = .1, Ease = FS47Stress::PauseEase(In, To);
			const double Coffee = FS47Stress::Advance(.6, To, 30, false, 0, PausesWith(EKind::Cup) ? Ease : 1), Smoke = FS47Stress::Advance(.6, To, 30, false, 0, PausesWith(EKind::Cigarette) ? Ease : 1);
			Check(PausesWith(EKind::Cup) && PausesWith(EKind::Cigarette) && !PausesWith(EKind::Stone) && !PausesWith(EKind::Crate) && Ease > 1 && Coffee == Smoke && Smoke < FS47Stress::Advance(.6, To, 30, false, 0, 1),
				TEXT("smoke break: a cigarette on the steps takes the strain down as the coffee does, the same pause"));
			const double Week1 = EmberSeen(1, true, true, true, true, EmberFromNight - 1), Week2 = EmberSeen(1, false, true, true, true, EmberFromNight);
			const double Drawn = EmberSeen(1, true, true, true, true, EmberFromNight);
			const bool bNot = EmberSeen(1, true, true, false, true, 12) == 0 && EmberSeen(1, true, true, true, false, 12) == 0 && EmberSeen(1, true, false, true, true, 12) == 0;
			// a whole cigarette with a draw every twenty seconds or so
			const double Whole = EmberSeen(SmokeFor, false, true, true, true, 12) + 9 * EmberDraw;
			Check(Week1 == 0 && FMath::IsNearlyEqual(Week2, EmberPerSec) && FMath::IsNearlyEqual(Drawn, EmberPerSec + EmberDraw) && bNot && EmberPerSec < FS47Attention::GenPerSec
				&& Whole < FS47Attention::GenPerSec * SmokeFor && Whole < FS47Attention::TellAt / 3,
				TEXT("ember: seen only lit, outdoors, in the dark and from week two; a draw a little more; a whole cigarette well under the generator in the dark and under a third of the first tell"));
			double Least = 2, Most = 0; for (int32 K = 0; K < 400; ++K) { const double F = EmberFlicker(K * .037); Least = FMath::Min(Least, F); Most = FMath::Max(Most, F); }
			const double Idle = EmberLight(CoalGlow(.1, 0), 1, 0), AtDraw = EmberLight(CoalGlow(.1, .75), 1, 0);
			Check(Least >= .7 && Most <= 1 && Most - Least > .15 && Idle > 2 && AtDraw > Idle * 1.8 && EmberLight(CoalGlow(.1, 0), 1, .6) == 0 && EmberLight(0, 1, 0) == 0 && EmberLight(CoalGlow(1, 0), 1, 0) == 0
				&& FMath::IsNearlyEqual(EmberReach(0), EmberReachM) && EmberReach(.75) > .4 && EmberReach(.75) <= EmberDrawReachM + 1e-9 && FMath::IsNearlyEqual(EmberReachM, .3),
				TEXT("ember: a small orange light at the coal by night, about 0.3 m, that flickers and flares at each draw; none by day, none unlit or smoked down"));
		}
		// RT-DRINK-20261115: the trigger drinks with the pad, a mug with coffee in it or a lit cigarette in the hand, the camera down; up, it is the shutter
		Check(RtDrinks(EKind::Cup, 1, false, false, true) && RtDrinks(EKind::Cigarette, 0, true, false, true) && !RtDrinks(EKind::Cup, 1, false, true, true) && !RtDrinks(EKind::Cigarette, 0, true, true, true)
			&& !RtDrinks(EKind::Cup, 0, false, false, true) && !RtDrinks(EKind::Cigarette, 0, false, false, true) && !RtDrinks(EKind::Stone, 1, true, false, true) && !RtDrinks(EKind::Cup, 1, false, false, false),
			TEXT("RT drinks (mug with coffee, lit cigarette) when the camera is down, and is the shutter when it is up; an empty mug, a stone or the keyboard leave it alone"));
		bOk &= S47HeldView::SelfTest(Lines);
	}
	return bOk;
}
