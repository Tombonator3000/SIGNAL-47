#include "S47Walker.h"
#include "S47Handling.h"
#include "S47MidnightShift.h"

#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "S47Three.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "S47Web.h"
#include "S47Props.h"
#include "S47Relief.h"
#include "S47SubstationDetail.h"
#include "S47Startup.h"
#include "S47Main.h"
#include "S47World.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Audio.h"
#include "S47Sneak.h"
#include "S47Flow.h"
#include "S47Picture.h"
#include "S47FieldCamera.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "SS47ScreenView.h"
#include "S47Ladders.h"
#include "HAL/IConsoleManager.h"

using namespace S47Three;

DEFINE_LOG_CATEGORY_STATIC(LogS47Walker, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CvCabMegaLightsFix(TEXT("s47.look.CabMegaLightsFix"), 1,
		TEXT("N-93: use standard lighting in the truck eye camera to avoid white windscreen and gauge glass. 0: use the selected renderer in the cab."));
	// the jump: a modest one for a grown man in boots (about 0.45 m up), the eye's dip on landing
	constexpr double GRAVITY = 9.8, JUMP_UP = 0.45, LAND_SECS = 0.28, LAND_DIP = 0.065;
	const double JUMP_V = FMath::Sqrt(2 * GRAVITY * JUMP_UP);
	bool InVehicle(const AS47Walker::FTruckBox& B, double X, double Z, double Radius)
	{
		const double C=FMath::Cos(B.Heading), S=FMath::Sin(B.Heading), Dx=X-B.X, Dz=Z-B.Z;
		const double Lx=Dx*C-Dz*S, Lz=Dx*S+Dz*C;
		const double Ox=FMath::Max(0.0,FMath::Abs(Lx)-B.HalfW), Oz=FMath::Max(0.0,FMath::Abs(Lz)-B.HalfL);
		return Ox*Ox+Oz*Oz < Radius*Radius;
	}
	// First interior hit of a segment against the same rounded vehicle box as
	// InVehicle. Two strips plus the four corner discs are its exact expansion
	// by the player's radius; an enclosing AABB would block open space at turns.
	double VehicleEntry(const AS47Walker::FTruckBox& B, double X, double Z, double EndX, double EndZ, double Radius)
	{
		if (InVehicle(B,X,Z,Radius)) return 1.; // retain escape from an already overlapping parked car
		const double C=FMath::Cos(B.Heading), S=FMath::Sin(B.Heading);
		const double Px=(X-B.X)*C-(Z-B.Z)*S, Pz=(X-B.X)*S+(Z-B.Z)*C;
		const double Dx=(EndX-X)*C-(EndZ-Z)*S, Dz=(EndX-X)*S+(EndZ-Z)*C;
		const double Length2=Dx*Dx+Dz*Dz;
		if (Length2<1e-24) return 1.;
		double First=1.;
		auto Strip=[&](double HalfX,double HalfZ)
		{
			double Enter=0.,Leave=1.;
			auto Slab=[&](double P,double D,double Half)
			{
				if (FMath::Abs(D)<1e-12) return P>-Half&&P<Half;
				const double A=(-Half-P)/D, BTime=(Half-P)/D;
				Enter=FMath::Max(Enter,FMath::Min(A,BTime));
				Leave=FMath::Min(Leave,FMath::Max(A,BTime));
				return Enter<Leave;
			};
			if (Slab(Px,Dx,HalfX)&&Slab(Pz,Dz,HalfZ)&&Leave>0.&&Enter<1.) First=FMath::Min(First,FMath::Max(0.,Enter));
		};
		Strip(B.HalfW,B.HalfL+Radius); Strip(B.HalfW+Radius,B.HalfL);
		for (int32 SideX : {-1,1}) for (int32 SideZ : {-1,1})
		{
			const double Ox=Px-SideX*B.HalfW, Oz=Pz-SideZ*B.HalfL;
			const double Dot=Ox*Dx+Oz*Dz, Cross=Ox*Dz-Oz*Dx;
			const double Disc=Length2*Radius*Radius-Cross*Cross;
			if (Disc<=0.) continue; // touching a rounded corner without entering remains walkable
			const double Root=FMath::Sqrt(Disc), Enter=(-Dot-Root)/Length2, Leave=(-Dot+Root)/Length2;
			if (Leave>0.&&Enter<1.) First=FMath::Min(First,FMath::Max(0.,Enter));
		}
		return First;
	}
}

AS47Walker::AS47Walker()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
	Camera->SetupAttachment(RootComponent);
	Camera->bConstrainAspectRatio = false;
}

void AS47Walker::Place(double X, double Z, double InYaw)
{
	// Player.place: the eye level drops onto the floor at once
	if (Ladders) Ladders->Release(); // (LADDERS-20261126: put down somewhere, off any ladder and its deck)
	Pos = FVector(X, 0, Z);
	FloorY = FloorAt(X, Z);
	FreeFromColliders(1.5); // (put down inside furniture, e.g. beside the OPS chair: out to the nearest free point)
	MoveFrom = Pos;
	Yaw = InYaw;
	Pitch = -0.06;
	FloorY = FloorAt(Pos.X, Pos.Z);
	Settle = 0.5f;
	// (put down somewhere: on its feet, not in the air, and standing)
	bAir = false; Lift = LiftV = 0; LandT = -1;
	bCrouch = false; CrouchK = 0; bHideLock = false; HideK = 0;
	Bank = FS47WalkBank(); // (SLOPE-STOP-20261123: not slipping)
}

void AS47Walker::SetCrouch(bool bOn)
{
	if (bOn == bCrouch || (bOn && bAir)) return;
	bCrouch = bOn;
	UE_LOG(LogS47Walker, Display, TEXT("S47: %s at %.2f %.2f"), bOn ? TEXT("keeping low") : TEXT("standing up"), Pos.X, Pos.Z);
}

double AS47Walker::StepLoudness() const { return FMath::Lerp(1.0, S47Sneak::StepGain, FMath::Clamp(CrouchK, 0.0, 1.0)); }

void AS47Walker::Jump()
{
	if (bAir || (CanJump && !CanJump())) return;
	bAir = true; LiftV = JUMP_V; AirT = 0; Top = 0; LandT = -1;
	UE_LOG(LogS47Walker, Display, TEXT("S47: jump at %.2f %.2f, floor %.3f"), Pos.X, Pos.Z, FloorY);
	if (OnStep) OnStep(); // (the push off: a footstep on what is underfoot)
}

void AS47Walker::Land(bool bSilent)
{
	const double Hit = FMath::Max(0.0, -LiftV);
	bAir = false; Lift = LiftV = 0;
	if (bSilent) return;
	LandT = 0; LandK = FMath::Clamp(Hit / JUMP_V, 0.5, 1.3);
	UE_LOG(LogS47Walker, Display, TEXT("S47: landed at %.2f %.2f after %.2f s, %.3f m up at the top, floor %.3f"), Pos.X, Pos.Z, AirT, Top, FloorY);
	if (OnStep) OnStep();
}

void AS47Walker::Look(double DX, double DY)
{
	Yaw -= DX;
	Pitch = FMath::Clamp(Pitch - DY, -1.35, 1.25);
}

bool AS47Walker::Inside(double MinX, double MaxX, double MinZ, double MaxZ, double X, double Z) const
{
	const double R = Radius, E = 1e-6;
	return X >= MinX + R - E && X <= MaxX - R + E && Z >= MinZ + R - E && Z <= MaxZ - R + E;
}

bool AS47Walker::Walkable(double X, double Z) const
{
	if (Ladders && Ladders->OnDeck()) return Ladders->DeckWalkable(X, Z, Radius); // LADDERS-20261126: up there, the deck and its edges only
	if (!Web.IsValid()) return true;
	for (const FS47Rect& B : Web->Zones()) if (B.bEnabled && Inside(B.MinX, B.MaxX, B.MinZ, B.MaxZ, X, Z)) return true;
	// (and the area's open land, and the ground round the truck in its own area)
	if (OpenLand && OpenLand(X, Z)) return true;
	return Ground && GroundArea == Web->Area() && Ground(X, Z);
}

void AS47Walker::Resolve(bool bX, double Old)
{
	// Unlike the original web push-out loop, clip only the requested axis segment.
	// Sequential minimum translations could push through an earlier obstacle and
	// add movement the player never requested, depending on collider order.
	if (!Web.IsValid()) return;
	const double R = Radius, E = 1e-8;
	double& Axis=bX?Pos.X:Pos.Z;
	const double Requested=Axis;
	if (Requested==Old) return;
	// LADDERS-20261126: on a deck (the loft, the roof) its edges and posts hold, as far as they let the step go; the building's
	// colliders under it are not up there
	if (Ladders && Ladders->OnDeck())
	{
		if (Walkable(Pos.X,Pos.Z)) return;
		double Good=Old,Bad=Requested;
		for (int32 I=0;I<10;++I){const double Mid=(Good+Bad)*.5;Axis=Mid;if(Walkable(Pos.X,Pos.Z))Good=Mid;else Bad=Mid;}
		Axis=Good;
		return;
	}
	auto ClipZone=[&]()
	{
		if (Walkable(Pos.X,Pos.Z)) return;
		const double Want=Axis;
		double Best = Old;
		for (const FS47Rect& B : Web->Zones())
		{
			if (!B.bEnabled) continue;
			const double Ox = bX ? Old : Pos.X, Oz = bX ? Pos.Z : Old;
			if (!Inside(B.MinX, B.MaxX, B.MinZ, B.MaxZ, Ox, Oz)) continue;
			const double V = bX ? FMath::Clamp(Want, B.MinX + R, B.MaxX - R) : FMath::Clamp(Want, B.MinZ + R, B.MaxZ - R);
			if (FMath::Abs(V - Want) < FMath::Abs(Best - Want)) Best = V;
		}
		// The zone tolerance must never move farther than this requested segment.
		Axis=FMath::Clamp(Best,FMath::Min(Old,Want),FMath::Max(Old,Want));
	};
	ClipZone();
	// (the truck here as it is turned, not the box round it)
	const bool bTruck = TruckBox && TruckBox->Area == Web->Area();
	const bool bPersonal = PersonalCarBox && PersonalCarBox->Area == Web->Area();
	const double Want=Axis, Other=bX?Pos.Z:Pos.X;
	double Limit=Want;
	for (const FS47Rect& C : Web->Colliders())
	{
		if (bTruck && C.Id == TEXT("truck")) continue;
		if (bPersonal && C.Id == TEXT("personalCar")) continue;
		if (!C.bEnabled) continue; // (S47Props unblock: a building walked into now)
		if (FloorY < C.MinY || FloorY > C.MaxY) continue; // (SCHOOL-V2: a wall of another floor of the building)
		const double CrossMin=(bX?C.MinZ:C.MinX)-R, CrossMax=(bX?C.MaxZ:C.MaxX)+R;
		if (Other<=CrossMin+E||Other>=CrossMax-E) continue;
		const double Low=(bX?C.MinX:C.MinZ)-R, High=(bX?C.MaxX:C.MaxZ)+R;
		if (Want>Old)
		{
			if (Old<=Low+E&&Want>Low) Limit=FMath::Min(Limit,FMath::Max(Old,Low));
			else if (Old>Low+E&&Old<High-E&&Old-Low<High-Old-E) Limit=Old;
		}
		else if (Want<Old)
		{
			if (Old>=High-E&&Want<High) Limit=FMath::Max(Limit,FMath::Min(Old,High));
			else if (Old>Low+E&&Old<High-E&&High-Old<Old-Low-E) Limit=Old;
		}
	}
	// Overlapping starts are never teleported: only a requested step towards
	// the nearer exit on this axis is admitted. Office save recovery handles old
	// positions inside furniture; ordinary motion does not rewrite the case.
	Axis=Limit;
	// The SARO truck ramp has exposed sides, not invisible full-height walls.
	// Only entering across a side needs a step-height check; the front remains a
	// continuous slope. A jump supplies real foot clearance over the raised edge.
	if(bX&&Web->Area()==TEXT("saro")&&Pos.Z>=12.4&&Pos.Z<=16.6)
	{
		const double Left=6.6-R,Right=13.0+R;
		const bool FromLeft=Old<=Left+E&&Axis>Left;
		const bool FromRight=Old>=Right-E&&Axis<Right;
		if((FromLeft||FromRight)&&FloorAt(FromLeft?6.6:13.0,Pos.Z)>FloorY+Lift+.3+E)
			Axis=Limit=FromLeft?Left:Right;
	}
	const double StartX=bX?Old:Pos.X, StartZ=bX?Pos.Z:Old;
	double First=1.;
	if (bTruck) First=FMath::Min(First,VehicleEntry(*TruckBox,StartX,StartZ,Pos.X,Pos.Z,R));
	if (bPersonal) First=FMath::Min(First,VehicleEntry(*PersonalCarBox,StartX,StartZ,Pos.X,Pos.Z,R));
	// Keep a contact outside despite the rotated quadratic's final rounding;
	// otherwise the next frame could mistake it for an old overlapping save.
	if (First<1.&&Limit!=Old) First=FMath::Max(0.,First-E/FMath::Abs(Limit-Old));
	Axis=Old+(Limit-Old)*First;
	// A valid destination beyond a doorway does not make every intermediate
	// point walkable. A collider can stop us in a gap between enabled zones;
	// clip back within this already swept segment, never past a cleared obstacle.
	ClipZone();
}

bool AS47Walker::FreeFromColliders(double MaxMove)
{
	// OPS-CHAIR-20261115: never stay inside a collider (a panel closed, a place put down, a wedge between chair and desk).
	// The office keeps its own recovery (FS47Office::RecoverRestoredChairPose), so only a non-office collider starts this;
	// the free point is still clear of every collider and walkable. Nothing moves when the player is already free.
	if (!Web.IsValid() || OnLadderOrDeck()) return false; // (LADDERS-20261126: over the building's colliders, not in them)
	const double R = Radius, E = 1e-6, Clr = .002;
	const bool bTruck = TruckBox && TruckBox->Area == Web->Area();
	const bool bPersonal = PersonalCarBox && PersonalCarBox->Area == Web->Area();
	auto Counts = [&](const FS47Rect& C)
	{
		if (!C.bEnabled || (bTruck && C.Id == TEXT("truck")) || (bPersonal && C.Id == TEXT("personalCar"))) return false;
		return FloorY >= C.MinY && FloorY <= C.MaxY;
	};
	auto Overlaps = [&](const FS47Rect& C, double X, double Z)
	{ return X + R > C.MinX + E && X - R < C.MaxX - E && Z + R > C.MinZ + E && Z - R < C.MaxZ - E; };
	bool bTrigger = false;
	for (const FS47Rect& C : Web->Colliders())
		if (Counts(C) && !C.Id.StartsWith(TEXT("office:")) && Overlaps(C, Pos.X, Pos.Z)) bTrigger = true;
	if (!bTrigger) return false;
	TArray<double> Xs, Zs;
	Xs.Add(Pos.X); Zs.Add(Pos.Z);
	for (const FS47Rect& C : Web->Colliders())
	{
		if (!Counts(C) || C.MaxX + R < Pos.X - MaxMove || C.MinX - R > Pos.X + MaxMove || C.MaxZ + R < Pos.Z - MaxMove || C.MinZ - R > Pos.Z + MaxMove) continue;
		Xs.Add(C.MinX - R - Clr); Xs.Add(C.MaxX + R + Clr); Zs.Add(C.MinZ - R - Clr); Zs.Add(C.MaxZ + R + Clr);
	}
	double Best = MaxMove * MaxMove; bool bFound = false; FVector2D At(Pos.X, Pos.Z);
	for (double X : Xs) for (double Z : Zs)
	{
		const double D = FMath::Square(X - Pos.X) + FMath::Square(Z - Pos.Z);
		if (D >= Best || !Walkable(X, Z)) continue;
		bool bFree = true;
		for (const FS47Rect& C : Web->Colliders()) if (Counts(C) && Overlaps(C, X, Z)) { bFree = false; break; }
		if (bFree) { Best = D; At = FVector2D(X, Z); bFound = true; }
	}
	if (!bFound) return false;
	UE_LOG(LogS47Walker, Display, TEXT("S47: out of a collider: %.2f %.2f to %.2f %.2f"), Pos.X, Pos.Z, At.X, At.Y);
	Pos.X = At.X; Pos.Z = At.Y;
	return true;
}

void AS47Walker::MoveBy(double DeltaX,double DeltaZ)
{
	if (!FMath::IsFinite(DeltaX)||!FMath::IsFinite(DeltaZ)) return;
	// (stuck inside a collider: out to the nearest free point first, then the requested step slides along it)
	FreeFromColliders(.6);
	const FVector Before=Pos;
	MoveFrom=Before;
	Pos.X+=DeltaX; Resolve(true,Before.X);
	Pos.Z+=DeltaZ; Resolve(false,Before.Z);
}

bool AS47Walker::InTruck(double X, double Z) const
{
	if (!TruckBox) return false;
	// into the truck's terms (World.ts AboutUp turned back), and the distance from its box
	return InVehicle(*TruckBox, X, Z, Radius);
}

double AS47Walker::FloorAt(double X, double Z) const
{
	// LADDERS-20261126: on a deck its own floor
	if (Ladders) { double Y; if (Ladders->DeckFloor(X, Z, Y)) return Y; }
	return FloorFrom(X, Z, FloorY, 4.0);
}

double AS47Walker::GroundAt(double X, double Z, double FromY) const { return FloorFrom(X, Z, FromY, 8.0); }

bool AS47Walker::OnLadder() const { return Ladders && Ladders->Attached(); }
bool AS47Walker::OnLadderOrDeck() const { return Ladders && Ladders->Engaged(); }
bool AS47Walker::OnRoof() const { return Ladders && Ladders->Outside(); }

void AS47Walker::Drop(double Height)
{
	bAir = true; Lift = FMath::Max(0.0, Height); LiftV = 0; AirT = 0; Top = Lift; LandT = -1;
	UE_LOG(LogS47Walker, Display, TEXT("S47: dropping %.2f m at %.2f %.2f onto %.3f"), Lift, Pos.X, Pos.Z, FloorY);
}

void AS47Walker::SavePoint(double& X, double& Z, double& Y) const
{
	X = Pos.X; Z = Pos.Z; Y = FloorY;
	if (Ladders) Ladders->SafeSpot(X, Z, Y);
}

double AS47Walker::FloorFrom(double X, double Z, double RefY, double Reach) const
{
	// The narrow gravel shoulder uses the same measured triangles as its rendered surface.
	{ double Y; if (S47SubstationDetail::FloorAt(X, Z, Y)) return Y; }
	// a prop's own floor first (Unreal only: the gas station one walks into, S47Props), then the open
	// land's ground (US47World), then Player.floor, supplied by World.enter for SARO and Caliche
	{ const double Y = AS47Props::FloorAt(X, Z, RefY); if (!FMath::IsNaN(Y)) return Y; }
	if (LandFloor) { const double Y = LandFloor(X, Z); if (!FMath::IsNaN(Y)) return Y; }
	if (Floor) { const double Y = Floor(X, Z); if (!FMath::IsNaN(Y)) return Y; }
	// the highest surface under the player, up to a stair step over the current floor (a desk
	// or a crate is higher: the web version's floor is a height per area, not the furniture)
	FHitResult Hit;
	FCollisionQueryParams P(SCENE_QUERY_STAT(S47Floor), true, this);
	const FVector From = ToUE(X, RefY + 0.3, Z), To = ToUE(X, RefY - Reach, Z);
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, P)) return Hit.ImpactPoint.Z / 100.0;
	// (Unreal only) Only a test stands in the drive's own area: it has no land and no floor of its own. On Freeform's relief one Place
	// can be metres from the last floor, past this reach, and the floor would stay where it was: the eye 9 cm off the ground or under it.
	if (S47Relief::Active() && Web.IsValid() && Web->Area() == TEXT("road") && GetWorld()
		&& GetWorld()->LineTraceSingleByChannel(Hit, ToUE(X, RefY + 50.0, Z), ToUE(X, RefY - 50.0, Z), ECC_Visibility, P)) return Hit.ImpactPoint.Z / 100.0;
	return RefY;
}

FVector AS47Walker::EyeUE() const { return Camera->GetComponentLocation(); }

float AS47Walker::StepBodycam(double Dt, bool bHeld, double Turn, double Tilt, double Strafe, bool bRunning, bool bStepped)
{
	// D45-20261110 (D45-19): the chest camera. Mode 5 with its shader present (else the VHS fallback,
	// and no mount either), strength above zero. The view, the crosshair and the line of sight all come
	// from the camera component, so what is picked is what is seen.
	const US47Main* BodyMain = US47Main::Get(this);
	const US47Flow* BodyFlow = BodyMain ? BodyMain->Flow.Get() : nullptr;
	FS47Bodycam::FIn In;
	In.bOn = BodyFlow && S47Picture::IsBody(S47Picture::Mode(BodyFlow->Picture)) && BodyFlow->PictureStrength > 0.f && FS47Bodycam::HasShader();
	In.bHeadMotion = bHeadMotion;
	In.bCalm = BodyFlow && (BodyFlow->bCalmFlash || BodyFlow->bStillShots);
	In.bRaised = BodyMain && BodyMain->FieldCamera && BodyMain->FieldCamera->bRaised;
	In.bScreen = SS47ScreenView::AnyWorldScreenActive();
	In.bHeld = bHeld;
	In.bLamp = BodyMain && BodyMain->Night && BodyMain->Night->Flashlight && BodyMain->Night->Flashlight->bOn;
	In.bRun = bRunning; In.bStep = bStepped;
	In.Dt = Dt; In.Turn = Turn; In.Tilt = Tilt; In.Strafe = Strafe; In.Bob = Bob;
	const FS47Bodycam::FOut& O = Bodycam.Step(In);
	// D45-20261115: the tube's light bleed (bloom and lens flare on this camera, weighted by the lens gate). Only with the
	// rebuilt M_WebTone (BodyGlow), which is what draws them; older content sets nothing. Low (Detail 0): smaller kernel.
	if (FS47Bodycam::HasGlow()) FS47Bodycam::Bleed(Camera->PostProcessSettings, O.Gate, O.Surge, Web.IsValid() && Web->GetGraphicsSettings().Detail == 0);
	if (O.Mount <= 0)
	{
		// every other picture mode, and while the camera is held: exactly the camera as it always was
		Camera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
		return O.Fov;
	}
	// down along the world's up and ahead along the level heading, whatever the look's pitch
	const FRotator Facing = GetActorRotation();
	const FRotator Heading(0, Facing.Yaw, 0);
	const FVector Shift = (Heading.Vector() * O.Offset.Z + FRotationMatrix(Heading).GetUnitAxis(EAxis::Y) * O.Offset.X + FVector::UpVector * O.Offset.Y) * 100.0 * O.Mount;
	Camera->SetRelativeLocationAndRotation(Facing.UnrotateVector(Shift), FRotator(-O.DownDeg, O.YawDeg, O.RollDeg) * O.Mount);
	return O.Fov;
}
FVector AS47Walker::ForwardUE() const { return Camera->GetForwardVector(); }

void AS47Walker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Dt = DeltaSeconds;
	APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bInput = bActive && !S47Startup::Blocking();
	Focused.Reset();
	// the keys and the look, as Input.ts gives them
	double LookX = 0, LookY = 0, Mx = 0, Mz = 0;
	FVector2D VehicleMove = FVector2D::ZeroVector;
	if (PC && bInput)
	{
		float DX = 0, DY = 0;
		PC->GetInputMouseDelta(DX, DY);
		if (Settle > 0.f) { Settle -= DeltaSeconds; DX = DY = 0.f; }
		// Input.ts: 0.0022 rad per pixel; Unreal's mouse delta is in pixels times its own scale,
		// and up is positive, where the browser's movementY grows downwards
		// (the settings' look speed and invert, main.ts step: player.look(look.x, invertY ? -look.y : look.y))
		LookX = FMath::Clamp(DX, -200.f, 200.f) * 0.0022 * 4.0 * Sensitivity;
		LookY = (bInvertY ? 1.0 : -1.0) * FMath::Clamp(DY, -200.f, 200.f) * 0.0022 * 4.0 * Sensitivity;
		const FVector2D PadLook = S47Gamepad::Look(Dt, PadLookSpeed, bPadInvertY);
		LookX += PadLook.X; LookY += PadLook.Y;
		const FVector2D PadMove = S47Gamepad::Move();
		// (the keys as bound in Settings > Controls: S47Keys, W A S D and the arrows unless changed)
		if (S47Keys::Down(PC, TEXT("forward"))) Mz -= 1;
		if (S47Keys::Down(PC, TEXT("back"))) Mz += 1;
		if (S47Keys::Down(PC, TEXT("left"))) Mx -= 1;
		if (S47Keys::Down(PC, TEXT("right"))) Mx += 1;
		// Keep car controls separate before radial normalization of walking input.
		const FVector2D PadDrive = S47Gamepad::Drive();
		VehicleMove = FVector2D(Mx + PadDrive.X, Mz - PadDrive.Y);
		Mx += PadMove.X; Mz += PadMove.Y;
		if (TestMove) { Mx = TestMove->X; Mz = TestMove->Y; VehicleMove = *TestMove; }
		const double L = FMath::Sqrt(Mx * Mx + Mz * Mz);
		if (L > 1) { Mx /= L; Mz /= L; }
	}
	// the camera held by something else (the truck's cab): its eye, no walking and no picking
	FS47View View;
	bCameraHeld = CameraOverride && CameraOverride(Dt, VehicleMove, FVector2D(LookX, LookY), View);
	// N-93: the moving cab's lit glass washes out with MegaLights, including with the front-layer feature disabled.
	// Scope the fallback to the eye camera so the graphics preference and other views keep their normal lighting.
	const US47Main* CabMain = bCameraHeld && CvCabMegaLightsFix.GetValueOnGameThread() != 0 ? US47Main::Get(this) : nullptr;
	const bool bCabLighting = CabMain && CabMain->World && CabMain->World->bDriving;
	if (Camera->PostProcessSettings.bOverride_bMegaLights != bCabLighting)
	{
		Camera->PostProcessSettings.bOverride_bMegaLights = bCabLighting;
		Camera->PostProcessSettings.bMegaLights = false;
		UE_LOG(LogS47Walker, Display, TEXT("S47: N-93 cab camera lighting: %s"), bCabLighting ? TEXT("standard") : TEXT("graphics preference"));
	}
	if (bCameraHeld)
	{
		if (bAir) Land(true); // (no jump goes on in the truck)
		bCrouch = false; CrouchK = 0; bHideLock = false; HideK = 0; // (nor keeping low)
		if (US47Main* AudioMain = US47Main::Get(this); AudioMain && AudioMain->Audio) AudioMain->Audio->StepScale = 1.f;
		SetActorLocationAndRotation(ToUE(View.Eye), CameraRotation(View.Yaw, View.Pitch, View.Roll));
		// D45-20261110 (D45-19): the cab or the screen holds the camera: no chest offset, the lens fades out
		const float CabBodyFov = StepBodycam(Dt, true, 0, 0, 0, false, false);
		FVector2D Size(16, 9);
		if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
		Camera->SetFieldOfView(HorizontalFov(Fov * FovScale * CabBodyFov, float(Size.X / FMath::Max(1.0, Size.Y))));
		if (Web.IsValid()) Web->SetPlayerEye(ToUE(View.Eye));
		return;
	}
	bool bChestRun = false, bChestStep = false; // D45-20261110 (D45-19): for the chest camera's sway
	// LADDERS-20261126 (S47Ladders.h): on a ladder the climb holds the walker: the look turns the head, Forward and Back climb, Jump lets go
	bool bLooked = false;
	// (s47.play.Ladders 0: nothing of it runs, unless the player is still up there)
	const bool bLadders = FS47Ladders::Enabled() || (Ladders && Ladders->Engaged());
	if (bLadders)
	{
		if (!Ladders) Ladders = MakeShared<FS47Ladders>();
		Ladders->Refresh(*this);
	}
	if (bLadders && Ladders->Attached())
	{
		if (bAir) Land(true);
		bCrouch = false; CrouchK = 0; bHideLock = false; HideK = 0; Lift = 0; Bank = FS47WalkBank();
		if (PC && bInput) Look(LookX * LookFine, LookY * LookFine);
		bLooked = true;
		const bool bLetGo = PC && bInput && S47Keys::Pressed(PC, TEXT("jump")) && (!CanJump || CanJump());
		FVector ClimbEye = FVector::ZeroVector;
		if (Ladders->Step(*this, Dt, (PC && bInput) ? -Mz : 0.0, bLetGo, ClimbEye))
		{
			if (US47Main* LadderMain = US47Main::Get(this); LadderMain && LadderMain->Audio) LadderMain->Audio->StepScale = 1.f;
			Shake = FMath::Max(0.0, Shake - Dt * 1.4);
			SetActorLocationAndRotation(ToUE(ClimbEye), CameraRotation(Yaw, Pitch, 0));
			const float LadderBodyFov = StepBodycam(Dt, false, (PC && bInput) ? LookX * LookFine : 0.0, (PC && bInput) ? LookY * LookFine : 0.0, 0, false, false);
			FVector2D LadderSize(16, 9);
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(LadderSize);
			Camera->SetFieldOfView(HorizontalFov(Fov * FovScale * LadderBodyFov, float(LadderSize.X / FMath::Max(1.0, LadderSize.Y))));
			if (Web.IsValid()) Web->SetPlayerEye(ToUE(ClimbEye));
			return; // (nothing is picked from a ladder)
		}
		// let go or stepped off this frame: the walker goes on as itself, its look already taken
	}
	if (PC && bInput)
	{
		if (!bLooked) Look(LookX * LookFine, LookY * LookFine);
		const bool bRun = S47Keys::Down(PC, TEXT("run")) || (TestMove && bTestRun);
		if (bHideLock) { Mx = 0; Mz = 0; } // N1110: under a table, still (S47Hide.h)
		bChestRun = bRun && !bCrouch && Mx * Mx + Mz * Mz > 0.01;
		// SNEAK-20261108: the Crouch key keeps low, or stands up again; setting off at a run stands up first
		if (!bHideLock && S47Keys::Pressed(PC, TEXT("crouch"))) SetCrouch(!bCrouch);
		if (bCrouch && bRun && Mx * Mx + Mz * Mz > 0.01) SetCrouch(false);
		// Player.update
		const double Sp = Speed * (bRun && !bCrouch ? 1.0 + 0.6 * FMath::Clamp(RunScale, 0.0, 1.0) : 1.0) * MoveScale * TiredWalk * FMath::Lerp(1.0, S47Sneak::Pace, CrouchK);
		const double S = FMath::Sin(Yaw), C = FMath::Cos(Yaw);
		// FARM-V2-JUMP-20261115: the step is taken over at most a tenth of a second. The frame after a hitch (a screenshot,
		// streaming, a GC) carries the whole stall in DeltaSeconds, and Speed x Dt moved the player 0.76 m in one picture in
		// Alderete's stue; below 10 fps the walk slows down instead of jumping.
		const double MoveDt = FMath::Min(Dt, 0.1);
		const double Vx = (Mx * C + Mz * S) * Sp * MoveDt, Vz = (-Mx * S + Mz * C) * Sp * MoveDt;
		// SLOPE-STOP-20261123 (s47.drive.SlopeFeel 2): towards a bank too steep to climb the walk slows over its last metres, and where it
		// cannot go on it slips back a little with a dip of the eye and a scuffed step, then tries again; without a bank, as before
		const double Asked = FMath::Sqrt(Vx * Vx + Vz * Vz);
		const double BankDist = BankAhead && Asked > 1e-9 && !bAir ? BankAhead(Pos.X, Pos.Z, Vx / Asked, Vz / Asked) : 1e9;
		const double BankK = Bank.Pace(BankDist);
		const FVector Before = Pos;
		MoveBy(Vx * BankK, Vz * BankK);
		const double Moved = FMath::Sqrt(FMath::Square(Pos.X - Before.X) + FMath::Square(Pos.Z - Before.Z));
		if (Bank.Stepped(BankDist, Asked * BankK, Moved))
		{
			BankBack = FVector2D(-Vx / Asked, -Vz / Asked);
			LandT = 0; LandK = 0.6;
			bChestStep = true;
			if (OnStep) OnStep();
			UE_LOG(LogS47Walker, Display, TEXT("S47: slipped at the foot of a bank too steep to climb at %.2f %.2f"), Pos.X, Pos.Z);
		}
		if (const double Back = Bank.Slip(MoveDt); Back > 0) MoveBy(BankBack.X * Back, BankBack.Y * Back);
		if (!bHideLock && bLadders && Ladders) Ladders->WalkInto(*this, Mx, Mz); // LADDERS-20261126: walking into a ladder facing it takes hold
		// (no bob and no footsteps in the air)
		if (Moved > 0.0005 && !bAir)
		{
			Bob += Moved * 7.2;
			StepDist += Moved;
			// (low, the steps are shorter and softer: US47Audio::StepScale)
			if (StepDist > FMath::Lerp(0.8, S47Sneak::StepEvery, CrouchK)) { StepDist = 0; bChestStep = true; if (OnStep) OnStep(); }
		}
		else if (!bAir) Bob *= 0.9;
		// the Jump key as bound (Space unless changed); with the camera raised Space is the shutter
		// and CanJump says no. Kept low, it stands the player up instead, but not as the shutter.
		if (!bHideLock && S47Keys::Pressed(PC, TEXT("jump"))) { if (!bCrouch) Jump(); else if (!CanJump || CanJump()) SetCrouch(false); }
	}
	// down or up over a moment, as a body does it
	{
		const double Want = bCrouch ? 1.0 : 0.0;
		CrouchK += (Want - CrouchK) * FMath::Min(1.0, Dt * 7.0);
		if (FMath::Abs(Want - CrouchK) < 0.002) CrouchK = Want;
		const double WantHide = bHideLock ? 1.0 : 0.0; // N1110: in under the table over about a second, out again as fast
		HideK += (WantHide - HideK) * FMath::Min(1.0, Dt * 4.0);
		if (FMath::Abs(WantHide - HideK) < 0.002) HideK = WantHide;
	}
	if (US47Main* StepMain = US47Main::Get(this); StepMain && StepMain->Audio) StepMain->Audio->StepScale = float(StepLoudness());
	const double Fy = FloorAt(Pos.X, Pos.Z);
	FloorY += (Fy - FloorY) * FMath::Min(1.0, Dt * 14.0);
	// the jump's arc over the floor (the floor under the player as on the ground: a step up or down
	// in the air is the floor's), and down on it again
	if (bAir)
	{
		AirT += Dt;
		LiftV -= GRAVITY * Dt;
		Lift += LiftV * Dt;
		Top = FMath::Max(Top, Lift);
		if (Lift <= 0) Land(false);
	}
	// the eye gives a little on landing, and comes back up
	double Dip = 0;
	if (LandT >= 0)
	{
		LandT += Dt;
		if (LandT >= LAND_SECS) LandT = -1;
		else Dip = -LAND_DIP * LandK * FMath::Sin(UE_DOUBLE_PI * LandT / LAND_SECS);
	}
	Shake = FMath::Max(0.0, Shake - Dt * 1.4);
	const double Sh = bHeadMotion ? Shake * Shake : 0;
	// N1110 (N1110-3): a camera moment may turn what is rendered and close the view in for a moment (ViewLayer); the look stays the player's
	double ViewYaw = Yaw, ViewPitch = Pitch; float ViewFovK = 1.f;
	if (ViewLayer && !ViewLayer(Dt, ViewYaw, ViewPitch, ViewFovK)) { ViewYaw = Yaw; ViewPitch = Pitch; ViewFovK = 1.f; }
	const FVector EyeThree(Pos.X + (FMath::FRand() - 0.5) * Sh * 0.08, FloorY + Lift + Eye - S47Sneak::EyeDrop * CrouchK - S47Sneak::HideEyeDrop * HideK + (bHeadMotion ? Dip + FMath::Sin(Bob) * 0.018 * (1.0 - 0.5 * CrouchK) : 0) + (FMath::FRand() - 0.5) * Sh * 0.06, Pos.Z + (FMath::FRand() - 0.5) * Sh * 0.08);
	SetActorLocationAndRotation(ToUE(EyeThree), CameraRotation(ViewYaw, ViewPitch + (FMath::FRand() - 0.5) * Sh * 0.02, bHeadMotion ? FMath::Sin(Bob * 0.5) * 0.004 : 0));
	// D45-20261110 (D45-19): the chest camera under the eye (BODYCAM 1986 only; exactly zero otherwise)
	const float BodyFov = StepBodycam(Dt, false, (PC && bInput) ? LookX * LookFine : 0.0, (PC && bInput) ? LookY * LookFine : 0.0, Mx, bChestRun, bChestStep);
	FVector2D Size(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
	Camera->SetFieldOfView(HorizontalFov(Fov * FovScale * BodyFov * FMath::Clamp(ViewFovK, 0.2f, 1.5f), float(Size.X / FMath::Max(1.0, Size.Y))));
	if (Web.IsValid())
	{
		FVector PlayerEyeUE = ToUE(EyeThree);
		if (const US47Main* TitleMain = US47Main::Get(this); TitleMain && TitleMain->Mode == US47Main::EMode::Title)
		{
			const APlayerController* ViewPC = PC ? PC : (GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
			if (const AActor* ViewTarget = ViewPC ? ViewPC->GetViewTarget() : nullptr; ViewTarget && ViewTarget != this)
			{
				PlayerEyeUE = ViewTarget->GetActorLocation();
			}
		}
		Web->SetPlayerEye(PlayerEyeUE);
	}

	// Interaction.update: what the line of sight picks, within its range, with something to offer
	if (!bInput || !Inter.IsValid()) return;
	if (const US47Main* Main = US47Main::Get(this); Main && Main->Midnight)
	{
		if (PC)
		{
			const bool Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
			const bool Trigger=S47Gamepad::Pressed(EKeys::Gamepad_RightTrigger);
			if(PC->WasInputKeyJustPressed(EKeys::One) || S47Gamepad::Pressed(EKeys::Gamepad_DPad_Left))
				if(Main->Midnight->SelectBelt(false)) return;
			if(PC->WasInputKeyJustPressed(EKeys::Two) || S47Gamepad::Pressed(EKeys::Gamepad_DPad_Right))
				if(Main->Midnight->SelectBelt(true)) return;
			if ((PC->WasInputKeyJustPressed(EKeys::R) || S47Gamepad::Pressed(EKeys::Gamepad_LeftShoulder)) && Main->Midnight->Reload()) return;
			if (PC->WasInputKeyJustPressed(EKeys::U) && Main->Midnight->ToggleUvFilter()) return;
			if ((Click || Trigger) && Main->Midnight->Fire()) return;
			if (OnUse && (S47Keys::Pressed(PC,TEXT("use")) || Click)) OnUse(Main->Midnight->UseGateId()); // EASY-USE: held or not
		}
		return;
	}
	Focused = Inter->Update(Camera->GetComponentLocation(), Camera->GetForwardVector());
 if(US47Main* M=US47Main::Get(this); M && M->IsFreeform() && M->Freeform && M->Freeform->Field
  && !M->Freeform->Field->CalicheRearPrompt().IsEmpty())
  Focused=TEXT("ff:caliche-rear");
	// LADDERS-20261126: a ladder that leads somewhere, looked at within reach (its prompt and its Use through the interaction list)
	if (bLadders && Ladders)
	{
		Ladders->Register(*this, Inter.Get());
		if (Focused.IsEmpty() && !Inter->Holds.ContainsByPredicate([](const TFunction<bool()>& H){return H&&H();}))
		{
			const FVector F = Camera->GetForwardVector();
			Focused = Ladders->Aim(*this, ToThree(Camera->GetComponentLocation()), FVector(F.X, F.Z, F.Y));
		}
	}
	// A held parcel stays usable when looking at clear ground. Existing object
	// interactions (cargo rack, bench, doors) continue to take priority.
	if (Focused.IsEmpty() && !Inter->Holds.ContainsByPredicate([](const TFunction<bool()>& H){return H&&H();})) if (US47Main* M=US47Main::Get(this); M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Field&&M->Freeform->Field->ParcelStage()==2) Focused=TEXT("ff:carry");
	// PHYSICS-20261108: a loose thing in the hand, likewise: Use sets it down where you look (S47Handling)
	if (Focused.IsEmpty() && !Inter->Holds.ContainsByPredicate([](const TFunction<bool()>& H){return H&&H();})) if (US47Main* M=US47Main::Get(this); M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Handling&&M->Freeform->Handling->Holding()) Focused=TEXT("phys:put");
	if (!Focused.IsEmpty() && OnUse && PC && (S47Keys::Pressed(PC, TEXT("use")) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)))
	{
		OnUse(Focused);
	}
}

namespace S47SneakLocal
{
	TAutoConsoleVariable<int32> CvStare(TEXT("s47.sneak.Stare"), 1, TEXT("Sneaking (PHOTO-SNEAK-20261130): 1 crouched with the lamp off, the figure on the open ground stands 2 s of being seen (0.6), a small one at a window stands 2 s of being looked at (1.15), is not sent off by the long lens and stays up to 24 s (12); 0 as before."));
}
bool S47Sneak::StareOn() { return S47SneakLocal::CvStare.GetValueOnAnyThread() != 0; }
namespace S47SneakLocal
{
	TAutoConsoleVariable<int32> CvScen(TEXT("s47.scen.Sneak"), 1, TEXT("Sneaking (SCEN-SNEAK-20261201): 1 the scenario figures that notice the player by a distance or a time (J the grade's held legs, L the siege's watchers, N the haul road's feel for movement, H the lights that count, G the feed store's Pale One) take it through the shared eyes and ears (S47Sneak::ScenSeen, ScenHeard): crouched with the lamp off at a creep, seen from 0.6 as far or that much later, feet heard from 0.4 as far; 0 as before."));
}
bool S47Sneak::ScenOn() { return S47SneakLocal::CvScen.GetValueOnAnyThread() != 0; }

bool S47Sneak::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s sneak: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	Check(SightReach(0) == 24.0 && SightReach(1) > 12.0 && SightReach(1) < 16.0 && SightReach(-3) == 24.0 && SightReach(7) == SightReach(2),
		TEXT("the small ones see a crouching player from less far, and still from well over ten metres"));
	Check(StepReach(1.9, 0) == 9.0 && StepReach(4.0, 0) == 18.0 && StepReach(0.2, 0) == 0.0 && StepReach(1.9 * Pace, 1) > 2.5 && StepReach(1.9 * Pace, 1) < 4.5,
		TEXT("feet: nine metres walking, eighteen running, under five crouching, and still heard close by"));
	Check(HuntPace(1, true) == 1.0 && HuntPace(0, false) == 1.0 && HuntPace(1, false) > 0.3 && HuntPace(1, false) < 1.0,
		TEXT("a visit's interest grows slower while low and dark, never not at all; a lamp gives the player away"));
	Check(ApproachPace(1, false) >= 0.7 && ApproachPace(1, false) < 1.0 && ApproachPace(1, true) == 1.0, TEXT("a visitor comes on only a little slower"));
	Check(ChestHeight(0) == 1.25 && ChestHeight(1) > 0.6 && ChestHeight(1) < 1.0 && TrackPace(1) >= 0.75 && TrackPace(0) == 1.0,
		TEXT("the light looks lower for a crouching chest, and only a little slower"));
	Check(!DoorGoesAway(DoorStillSeconds - 0.1, 0) && DoorGoesAway(DoorStillSeconds, 0) && !DoorGoesAway(60, 0.99) && DoorGiveUp < 1.0,
		TEXT("a door is given up on only after the room has kept still a while, and not always"));
	Check(StillInRoom(1, false, 0) && !StillInRoom(1, true, 0) && !StillInRoom(0.2, false, 0) && !StillInRoom(1, false, 1.0),
		TEXT("still is low, dark and not walking"));
	{
		// SNEAK-20261108 (13 November): the figure out on the open ground. Its waits (45, 9, 35, 6 and 7 s) low and dark, and one
		// of them summed a frame at a time the way FS47Happenings::StepFigure moves its stage's start, against its 300 s.
		const double Waits = 45.0 + 9.0 + 35.0 + 6.0 + 7.0;
		double Clock = 0, Start = 0;
		for (int32 I = 0; I < 60 * 90; ++I) { Clock += 1.0 / 60; Start += FigureShift(1.0 / 60, 1, false); }
		Check(FigureWait(45, 0, false) == 45.0 && FigureWait(45, 1, true) == 45.0 && FigureWait(45, 1, false) > 80.0 && FigureWait(45, 1, false) < 100.0
			&& FMath::IsNearlyEqual(Clock - Start, 45.0, 0.05) && FigureShift(-1, 1, false) == 0.0 && FigureShift(0.1, 0, false) == 0.0,
			TEXT("the figure on the open ground waits about twice as long for a player low with the lamp off; standing or lit, as before"));
		Check(FigureWait(Waits, 1, false) < 300.0 - 20.0, TEXT("low and dark it still comes in the end: all its waits stay inside its 300 s"));
	}
	// PHOTO-SNEAK-20261130 (2): s47.sneak.Stare
	Check(StareOn(), TEXT("PHOTO-SNEAK: s47.sneak.Stare is 1 as shipped (Tom 30 Nov)"));
	Check(LowAndDark(1, false) && !LowAndDark(1, true) && !LowAndDark(0.3, false) && LowAndDark(2, false) && !LowAndDark(std::numeric_limits<double>::quiet_NaN(), false),
		TEXT("PHOTO-SNEAK (2): low and dark is crouched (or hidden) with the lamp off"));
	Check(FigureLookFor(1, false, true) == StareSeconds && StareSeconds == 2.0 && FigureLookFor(1, true, true) == 0.6 && FigureLookFor(0, false, true) == 0.6 && FigureLookFor(1, false, false) == 0.6,
		TEXT("PHOTO-SNEAK (2): the figure on the open ground stands 2 s of being seen low and dark (Stare 1); standing, lit, or Stare 0, 0.6 s as before"));
	Check(GlimpseLookFor(1, false, true) == 2.0 && GlimpseLookFor(1, false, false) == 1.15 && GlimpseLookFor(0, false, true) == 1.15
		&& !ZoomScares(1, false, true) && ZoomScares(1, false, false) && ZoomScares(1, true, true) && ZoomScares(0, false, true)
		&& GlimpseCapFor(1, false, true) == 24.0 && GlimpseCapFor(1, false, false) == 12.0 && GlimpseCapFor(0, false, true) == 12.0,
		TEXT("PHOTO-SNEAK (2): a small one at a window, low and dark: 2 s of being looked at, the long lens does not send it off, up to 24 s; otherwise 1.15 s, the lens, 12 s as before"));
	// SCEN-SNEAK-20261201: s47.scen.Sneak, the scenario figures' share of the shared eyes and ears.
	Check(ScenOn(), TEXT("SCEN-SNEAK: s47.scen.Sneak is 1 as shipped"));
	{
		const double Creep = 1.9 * Pace, NaN = std::numeric_limits<double>::quiet_NaN();
		const double Low = ScenSeen(1, false, Creep, true);
		Check(FMath::IsNearlyEqual(Low, SightReach(1) / SightReach(0)) && Low > 0.5 && Low < 0.7 && ScenSeen(0, false, 0, true) == 1.0
			&& ScenSeen(1, true, Creep, true) == 1.0 && ScenSeen(1, false, 2.0, true) == 1.0 && ScenSeen(1, false, NaN, true) == 1.0
			&& ScenSeen(1, false, Creep, false) == 1.0 && ScenSeen(2, false, 0, true) == ScenSeenMin && ScenSeen(NaN, false, 0, true) == 1.0,
			TEXT("SCEN-SNEAK: a scenario figure makes out a player crouched with the lamp off at a creep as the small ones' eyes do (SightReach, 0.6), never under half; standing, lit, faster than a creep, or s47.scen.Sneak 0: 1, as before"));
		const double Heard = ScenHeard(1, Creep, true);
		Check(FMath::IsNearlyEqual(Heard, StepReach(Creep, 1) / StepReach(Creep, 0)) && Heard < 0.5 && Heard >= ScenHeardMin && ScenHeard(0, 1.9, true) == 1.0
			&& ScenHeard(1, Creep, false) == 1.0 && ScenHeard(1, 0, true) == 1.0,
			TEXT("SCEN-SNEAK: and hears its feet as the shared ears do (StepReach, 0.4); standing still, standing up, or the rule off: as before"));
		Check(ScenNearM(25, 1.0) == 25.0 && ScenNearM(25, NaN) == 25.0 && ScenNearM(25, Low) < 25.0 && ScenNearM(25, 0.01) == 25 * ScenHeardMin
			&& ScenNoticeDt(0.1, 1.0) == 0.1 && ScenNoticeDt(0.1, Low) < 0.1 && ScenNoticeDt(0.1, Low) > 0.0,
			TEXT("SCEN-SNEAK: a share of 1 leaves a scenario's distance and time to the bit; low and dark it notices nearer and later"));
	}
	// SNEAK-REST-20261204: s47.scen.SneakRest (A, B, D) ships on, and the feet's pace it reads is the player's own
	{
		FFeetPace F;
		F.Step(FVector2D(0, 0), 0.1, true);
		for (int32 I = 1; I <= 30; ++I) F.Step(FVector2D(0.095 * I, 0), 0.1, true);
		const double Creep = F.Mps;
		const double Gone = F.Step(FVector2D(5, 5), 0.1, false);
		Check(RestOn() && FMath::Abs(Creep - 0.95) < 0.05 && ScenSeen(1, false, Creep, true) < 0.7 && FMath::IsFinite(Gone) && F.Was.X > 1e8,
			*FString::Printf(TEXT("SNEAK-REST: s47.scen.SneakRest is 1 as shipped; a creep measures %.2f m/s, so a crouched dark player at it is made out at %.2f"), Creep, ScenSeen(1, false, Creep, true)));
	}
	Check(EyeDrop > 0.4 && EyeDrop < 0.8 && Pace > 0.3 && Pace < 0.8 && StepGain > 0.1 && StepGain < 0.6 && StepEvery < 0.8,
		TEXT("low: the eye about sixty centimetres down, half pace, softer and shorter steps"));
	return bOk;
}
