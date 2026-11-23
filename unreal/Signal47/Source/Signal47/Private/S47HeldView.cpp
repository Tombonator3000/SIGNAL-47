#include "S47HeldView.h"

#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Handling.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Seen.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Engine/World.h"
#include "S47Three.h"
#include "S47World.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

namespace S47HeldViewLocal
{
	// VISIBLE-GEAR-20261114: the table. The counter's place is the one it had in the lower left (GEIGER-20261108), and the same on the
	// right; a stone and the coffee can where S47Handling held them in the right hand; the mug a little lower and nearer, the cigarette
	// nearer still and higher, as one holds it; the walkie and the lamp on the left, the lamp pointing where the eyes look.
	const S47HeldView::FSpot Spots[] = {
		{ .20, .19, .38, -.25, .35, .10 },  // walkie: upright, its face turned to the eye
		// GEAR-MODELS-20261115: the lens at 25 degrees under the middle of the view (the view is 70 degrees high: 35 to its foot), so
		// that its head and the front of the body show in the lower left and the rest runs out of the picture toward the hand. At
		// .28 down and .36 out (37.9 degrees) the whole lamp was under the picture's foot and nothing of it was seen.
		{ .15, .21, .45, 0, .06, 0 },       // lamp: low, along the view (Flashlight aims its beam itself)
		{ .17, .22, .40, -.45, .30, 0 },    // counter
		{ .17, .21, .52, 0, 0, 0 },         // stone
		{ .17, .21, .52, 0, 0, 0 },         // coffee can
		{ 0, .58, .62, 0, 0, 0 },           // carton (both arms, in front of the belly: S47Handling's own place)
		{ 0, .72, .72, 0, 0, 0 },           // crate (the same)
		{ .19, .23, .45, 0, -.5, 0 },       // mug: upright, the handle toward the hand
		{ .10, .12, .26, 0, 0, 0 },         // cigarette: near, as one holds it up a little
	};
	static_assert(UE_ARRAY_COUNT(Spots) == int32(S47HeldView::EGear::Count), "one place for each thing");
	double SideSign(S47HeldView::ESlot S) { return S == S47HeldView::ESlot::Left ? -1.0 : 1.0; }
	// GEAR-MODELS-20261115
	TAutoConsoleVariable<int32> CvGearModels(TEXT("s47.gear.Models"), 1,
		TEXT("GEAR-MODELS-20261115: 1 (default) the held lamp, cup and cigarette are the Gear20261122 models (the lantern, the enamel cup, the cigarette ")
		TEXT("with its glowing ember) where this build has /Game/Gear20261122; 0, or a build without it: today's free models and basic shapes. ")
		TEXT("Read when each is made: the lamp at its first showing, the cup at SARO's build, the cigarette when it is first lit."));
	const TCHAR* const ModelPackages[] = { TEXT("/Game/Gear20261122/Lantern/SM_Lantern"), TEXT("/Game/Gear20261122/Cup/SM_Cup"),
		TEXT("/Game/Gear20261122/Cigarette/SM_Cigarette") };
	static_assert(UE_ARRAY_COUNT(ModelPackages) == int32(S47HeldView::EModel::Count), "a package for each model");
}

bool S47HeldView::ModelsOn() { return S47HeldViewLocal::CvGearModels.GetValueOnGameThread() != 0; }

const TCHAR* S47HeldView::ModelPackage(EModel Which) { return S47HeldViewLocal::ModelPackages[FMath::Clamp(int32(Which), 0, int32(EModel::Count) - 1)]; }

UStaticMesh* S47HeldView::SoftMesh(const TCHAR* Package)
{
	// (as S47Handling's free models, GEAR-MODELS-20261115: in an editor run a mesh just loaded may still be building on a worker; its
	// build is finished here, so its bounds are read right; a cooked game has nothing to build)
	if (!Package || !FPackageName::DoesPackageExist(Package)) return nullptr;
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(FString(Package) + TEXT(".") + FPackageName::GetShortName(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet);
#if WITH_EDITOR
	if (Mesh && Mesh->IsCompiling()) { TArray<UStaticMesh*> Pending = { Mesh }; FStaticMeshCompilingManager::Get().FinishCompilation(Pending); }
#endif
	return IsValid(Mesh) && !Mesh->IsCompiling() ? Mesh : nullptr;
}

UStaticMesh* S47HeldView::Model(EModel Which) { return ModelsOn() && Which != EModel::Count ? SoftMesh(ModelPackage(Which)) : nullptr; }

const S47HeldView::FSpot& S47HeldView::Spot(EGear G) { return S47HeldViewLocal::Spots[FMath::Clamp(int32(G), 0, int32(EGear::Count) - 1)]; }

S47HeldView::ESlot S47HeldView::Home(EGear G) { return G == EGear::Walkie || G == EGear::Lamp ? ESlot::Left : G == EGear::Count ? ESlot::None : ESlot::Right; }

S47HeldView::FFrame S47HeldView::Resolve(const FWants& W)
{
	FFrame F;
	if (W.bScene) return F; // a cinematic or being taken: nothing in the picture, not even the counter
	if (W.bDriving || !W.bFreeform)
	{
		// at the wheel: nothing held in the picture; the counter where it always was in the truck, the lower left (it comes up by itself)
		F.Geiger = W.bGeiger ? ESlot::Left : ESlot::None;
		return F;
	}
	// the left hand's one: the walkie while it is used, else the lamp while it is lit (its beam goes on, out of the picture)
	F.bWalkie = W.bWalkie;
	F.bLamp = W.bLamp && !W.bWalkie;
	const bool bLeftTaken = F.bWalkie || F.bLamp;
	const bool bHand = W.HandGear != EGear::Count;
	F.bHand = bHand && !W.bCamera;
	if (W.bGeiger)
	{
		if (!bHand) F.Geiger = W.bCamera ? ESlot::None : ESlot::Right;
		else F.Geiger = bLeftTaken ? ESlot::None : ESlot::Left;
	}
	return F;
}

FVector S47HeldView::At(const FS47Cam& Cam, EGear G, ESlot Side)
{
	const FSpot& S = Spot(G);
	return Cam.Pos + Cam.Forward * S.Forward - Cam.Up * S.Down + Cam.Right * (S.Side * S47HeldViewLocal::SideSign(Side));
}

FQuat S47HeldView::Turn(const FS47Cam& Cam, EGear G, ESlot Side)
{
	const FSpot& S = Spot(G);
	// three's yaw turns toward +X about up; the left side's thing turns toward the middle with +Yaw, the right's with -Yaw
	const double Y = Side == ESlot::Right ? -S.Yaw : S.Yaw, R = Side == ESlot::Right ? -S.Roll : S.Roll;
	return Cam.Quaternion() * S47Three::Euler(S.Pitch, Y, R, TEXT("YXZ"));
}

S47HeldView::FWants S47HeldView::Gather(const US47Main* M, bool bGeiger)
{
	FWants W;
	W.bGeiger = bGeiger;
	W.bFreeform = M && M->IsFreeform();
	if (!W.bFreeform) return W;
	W.bScene = M->Mode != US47Main::EMode::Play || (M->Story && M->Story->IsCinematic()) || (M->Freeform && M->Freeform->Taken && M->Freeform->Taken->Busy());
	W.bDriving = M->World && M->World->bDriving;
	W.bCamera = M->FieldCamera && M->FieldCamera->bRaised;
	W.bWalkie = M->FieldRadio && M->FieldRadio->UpInView();
	const FS47Flashlight* L = M->Night ? M->Night->Flashlight.Get() : nullptr;
	W.bLamp = L && L->bHave && L->bOn && L->Intensity() > 0;
	if (M->Freeform && M->Freeform->Handling) W.HandGear = M->Freeform->Handling->HeldGear();
	return W;
}

double S47HeldView::FitDistance(double Want, double Hit)
{
	if (!FMath::IsFinite(Want) || Want <= 0) return 0;
	if (!FMath::IsFinite(Hit) || Hit < 0) return Want;
	return FMath::Clamp(Hit - WallGap, 0.0, Want);
}

bool S47HeldView::Fit(const US47Main* M, const FS47Cam& Cam, FVector& At, bool* bPulled)
{
	if (bPulled) *bPulled = false;
	UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
	if (!World) return true;
	const FVector From = S47Three::ToUE(Cam.Pos), To = S47Three::ToUE(At);
	const double Want = FVector::Dist(Cam.Pos, At);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47HeldViewFit), true);
	if (M->Player) Q.AddIgnoredActor(M->Player.Get());
	double Hit = -1;
	for (int32 I = 0; I < 6; ++I)
	{
		FHitResult H;
		if (!World->LineTraceSingleByChannel(H, From, To, ECC_Visibility, Q)) break;
		// a hidden proxy, a see-through shaft, a light's glass: no wall (FS47Handling::Solid)
		if (FS47Handling::Solid(H.GetComponent())) { Hit = H.Distance / 100.0; break; }
		Q.AddIgnoredComponent(H.GetComponent());
	}
	const double Room = FitDistance(Want, Hit);
	if (Room < Want - 1e-4)
	{
		if (bPulled) *bPulled = true;
		At = Cam.Pos + (At - Cam.Pos).GetSafeNormal() * Room;
	}
	return Room >= MinRoom;
}

bool S47HeldView::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s held view: %s"), b ? TEXT("PASS") : TEXT("FAIL"), What)); bOk &= b; };
	FWants W;
	FFrame F = Resolve(W);
	Check(!F.bWalkie && !F.bLamp && !F.bHand && F.Geiger == ESlot::None, TEXT("nothing in use, nothing in the picture"));
	W.bGeiger = true; F = Resolve(W);
	Check(F.Geiger == ESlot::Right && !F.bLamp, TEXT("the counter alone: on the right"));
	W.bWalkie = true; F = Resolve(W);
	Check(F.bWalkie && F.Geiger == ESlot::Right, TEXT("the walkie on the left, the counter on the right"));
	W.bLamp = true; F = Resolve(W);
	Check(F.bWalkie && !F.bLamp, TEXT("the walkie and the lamp: only one on the left, the walkie while it is used"));
	W.bWalkie = false; F = Resolve(W);
	Check(F.bLamp && F.Geiger == ESlot::Right, TEXT("the lamp on the left, the counter on the right"));
	W.HandGear = EGear::Cup; F = Resolve(W);
	Check(F.bHand && F.bLamp && F.Geiger == ESlot::None, TEXT("the mug in the hand and the lamp lit: the counter is out of the picture"));
	W.bLamp = false; F = Resolve(W);
	Check(F.bHand && F.Geiger == ESlot::Left, TEXT("the mug in the hand and the left free: the counter goes to the left"));
	W.bCamera = true; F = Resolve(W);
	Check(!F.bHand && F.Geiger == ESlot::Left, TEXT("the camera raised hides the right-hand thing; the left stays"));
	W.HandGear = EGear::Count; F = Resolve(W);
	Check(F.Geiger == ESlot::None, TEXT("the camera raised hides the counter on the right"));
	W = FWants(); W.bDriving = true; W.bWalkie = W.bLamp = true; W.HandGear = EGear::Stone; F = Resolve(W);
	Check(!F.bWalkie && !F.bLamp && !F.bHand, TEXT("at the wheel nothing is held in the picture"));
	W = FWants(); W.bFreeform = false; W.bGeiger = W.bLamp = true; F = Resolve(W);
	Check(!F.bLamp && F.Geiger == ESlot::Left, TEXT("outside Freeform the picture is as it was: the counter lower left, no lamp drawn"));
	W = FWants(); W.bScene = true; W.bGeiger = W.bWalkie = true; W.HandGear = EGear::Cup; F = Resolve(W);
	Check(!F.bWalkie && !F.bHand && F.Geiger == ESlot::None, TEXT("in a cinematic or being taken nothing is held in the picture"));
	Check(FitDistance(.45, -1) == .45 && FMath::IsNearlyEqual(FitDistance(.45, .30), .26) && FitDistance(.45, .10) < MinRoom && FitDistance(.45, 2) == .45 && FitDistance(.45, .02) == 0,
		TEXT("near a wall the thing comes back toward the eye, a few centimetres short of it; too close, it is not drawn"));
	Check(Home(EGear::Walkie) == ESlot::Left && Home(EGear::Lamp) == ESlot::Left && Home(EGear::Geiger) == ESlot::Right && Home(EGear::Cigarette) == ESlot::Right && Home(EGear::Cup) == ESlot::Right,
		TEXT("the walkie and the lamp are the left's, the counter, the mug and the cigarette the right's"));
	FS47Cam Cam;
	const FVector Le = At(Cam, EGear::Geiger, ESlot::Left), Ri = At(Cam, EGear::Geiger, ESlot::Right);
	// three: the camera looks down -Z, +X is its right; the counter's left place is the one it always had
	Check(Le.X < -.1 && Ri.X > .1 && FMath::IsNearlyEqual(Le.Y, -.22, 1e-6) && FMath::IsNearlyEqual(Le.Z, -.40, 1e-6) && FMath::IsNearlyEqual(Le.X, -.17, 1e-6),
		TEXT("the counter's place on the left is the old lower left, and the right mirrors it"));
	bool bInView = true;
	for (int32 G = 0; G < int32(EGear::Count); ++G)
	{
		const FSpot& S = Spot(EGear(G));
		// low and in front: under the eye, never more than half a metre to the side, inside a 70 degree view's lower half
		bInView &= S.Forward > .2 && S.Down > .1 && S.Side <= .25 && FMath::Atan2(S.Down, S.Forward) < FMath::DegreesToRadians(52.0);
	}
	Check(bInView, TEXT("every place is low in the picture, in front of the eye and inside the view"));
	{
		// GEAR-MODELS-20261115: the lamp's lens and its head (the 4 cm behind the lens, S47Flashlight::PoseLamp) inside the picture's
		// lower half with a margin: under 31 degrees down (the view's half height is 35) and within its side; far enough from the eye
		// that the near clip and Fit's least room leave it drawn
		const FSpot& L = Spot(EGear::Lamp);
		bool bLamp = Home(EGear::Lamp) == ESlot::Left && FMath::Sqrt(L.Side * L.Side + L.Down * L.Down + L.Forward * L.Forward) > MinRoom + WallGap;
		for (const double Back : { 0.0, .02, .04 })
		{
			const double Fwd = L.Forward - Back;
			bLamp &= Fwd > .2 && FMath::RadiansToDegrees(FMath::Atan2(L.Down, Fwd)) < 31.0 && FMath::RadiansToDegrees(FMath::Atan2(L.Down, Fwd)) > 8.0
				&& FMath::RadiansToDegrees(FMath::Atan2(L.Side, Fwd)) < 40.0;
		}
		Check(bLamp, TEXT("the lamp has a place in the picture: its lens and head in the lower left, inside the view, clear of the near clip"));
	}
	{
		// GEAR-MODELS-20261115: the three models are the Gear20261122 import's meshes (import_rows.py), one each; the lantern's globe sits
		// above its body, and the coffee inside the cup's rim (8 cm across, 8.5 tall)
		bool bPk = true;
		for (int32 I = 0; I < int32(EModel::Count); ++I)
		{
			const FString P = ModelPackage(EModel(I));
			bPk &= P.StartsWith(TEXT("/Game/Gear20261122/")) && FPackageName::GetShortName(P).StartsWith(TEXT("SM_"));
		}
		Check(bPk && FString(ModelPackage(EModel::Cup)) != ModelPackage(EModel::Cigarette) && LanternGlobeUp > 10 && LanternGlobeUp < 20 && LanternGlobeHalf < 5
			&& CupCoffeeUp < 8.5 && CupCoffeeCm < 8.0, TEXT("the gear models are the Gear20261122 meshes, the lantern's globe and the cup's coffee where the models have them"));
	}
	return bOk;
}
