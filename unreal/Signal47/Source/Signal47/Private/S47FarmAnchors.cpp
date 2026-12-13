// ANCHOR-FARM-20261203: the first two anchors at the Alderete place (S47FarmAnchors.h).
#include "S47FarmAnchors.h"
#include "S47DirectorMarks.h"
#include "S47EventPlaces.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTally.h"
#include "S47LoudSlots.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47TownLevel.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "CollisionQueryParams.h"

namespace S47FarmAnchorsLocal
{
	TAutoConsoleVariable<int32> CvAnchorFarm(TEXT("s47.anchor.Farm"), 1, TEXT("ANCHOR-FARM-20261203 (NattForNatt PLAN item 2): 1 the two farm anchors: farm:mesa_light (the lights over the Alderete place stand low in front of the mesa at a fixed distance from the player on the yard, wait up to 20 s for the gaze, then go up) and farm:lamp_edge (a farm visit's Pale One is put at the edge of the lamp's light and stands still there; only its head turns, toward what it perceives, while not looked at); each once a night at most, then two nights' rest; marks with the anchor's id as their note place them, else the farm's own geometry. 0: exactly as before."));
	// Cap and rest, for the game being played (its seed); not saved.
	struct FUse { int32 Seed = 0; int32 Night[int32(S47FarmAnchors::EAnchor::Num)] = { 0, 0 }; };
	FUse& Uses() { static FUse U; return U; }
	// The mesa light's act, for one incident of farm_lights in one game on one night (IncidentSerial starts again at 0 in a new game).
	struct FMesa
	{
		int32 Incident = -1, Seed = 0, Night = 0;
		bool bEngaged = false, bArrived = false, bRose = false, bSeenRise = false;
		S47FarmAnchors::FMesaAct Act;
		S47Gaze::FWatcher Gaze;
		S47Gaze::FSampled Sight;   // GAZE-RATE-20261205 (s47.perf.GazeRate): the lights' sight drawn 10 times a second, held between
		FVector Target = FVector::ZeroVector;
		FString Area;
	};
	FMesa& Mesa() { static FMesa S; return S; }
	// The mesa anchor as placed, read once a session (ResetSession reads again): no marks or strings each frame.
	struct FCached { bool bHave = false; S47FarmAnchors::FAnchor A; };
	FCached& MesaAnchor() { static FCached C; return C; }
	const TCHAR* const MesaKey = TEXT("farm:mesa_light");
	int32& YardIncident() { static int32 I = -1; return I; } // ANCHOR-YARD-20261203 (MesaFromYard)
}

bool S47FarmAnchors::On() { return S47FarmAnchorsLocal::CvAnchorFarm.GetValueOnGameThread() != 0; }

const TCHAR* S47FarmAnchors::IdOf(EAnchor A)
{
	switch (A)
	{
	case EAnchor::MesaLight: return TEXT("farm:mesa_light");
	case EAnchor::LampEdge: return TEXT("farm:lamp_edge");
	default: return TEXT("farm:none");
	}
}

S47FarmAnchors::FAnchor S47FarmAnchors::Resolve(EAnchor A, TArrayView<const FS47DirectorMark> Marks)
{
	FAnchor Out;
	Out.Kind = A;
	// The fallback: the farm's geometry in the code (S47EventPlaces.cpp's "farm" and "land:wash_mine" rows).
	Out.bSeat = true; Out.SeatX = FarmSeatX; Out.SeatZ = FarmSeatZ; Out.SeatM = FarmSeatM;
	if (A == EAnchor::MesaLight) { Out.bStage = true; Out.StageX = MesaX; Out.StageZ = MesaZ; Out.StageUp = MesaUpM; }
	// Marks whose note is the id (the last of each kind wins: a later session's mark corrects an earlier one).
	const FString Id = IdOf(A);
	for (const FS47DirectorMark& K : Marks)
	{
		if (!K.Note.TrimStartAndEnd().StartsWith(Id)) continue;
		if (K.Kind == TEXT("place"))
		{
			const FS47ScriptPoint& P = K.Look.bSet ? K.Look : K.Cam;
			if (!P.bSet) continue;
			Out.bStage = true; Out.StageX = P.X; Out.StageZ = P.Z; Out.StageUp = A == EAnchor::MesaLight ? FMath::Max(P.Up, 8.) : 0.;
			Out.bFromMarks = true;
		}
		else if (K.Kind == TEXT("view") && K.Cam.bSet)
		{
			Out.bSeat = true; Out.SeatX = K.Cam.X; Out.SeatZ = K.Cam.Z; Out.SeatM = 25.; // a Seat marked by eye: where to stand, a few strides round it
			Out.bFromMarks = true;
		}
	}
	return Out;
}

S47FarmAnchors::FAnchor S47FarmAnchors::Get(EAnchor A) { return Resolve(A, S47DirectorMarks::Known()); }

bool S47FarmAnchors::OnSeat(const FAnchor& A, double RoadX, double RoadZ)
{
	return A.bSeat && FVector2D::Distance(FVector2D(RoadX, RoadZ), FVector2D(A.SeatX, A.SeatZ)) <= A.SeatM;
}

bool S47FarmAnchors::Free(EAnchor A, int32 Seed, int32 Night)
{
	const S47FarmAnchorsLocal::FUse& U = S47FarmAnchorsLocal::Uses();
	return FreeOn(Night, U.Seed == Seed ? U.Night[int32(A)] : 0);
}

void S47FarmAnchors::Use(EAnchor A, int32 Seed, int32 Night)
{
	S47FarmAnchorsLocal::FUse& U = S47FarmAnchorsLocal::Uses();
	if (U.Seed != Seed) { U = S47FarmAnchorsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(A)] = Night;
}

FVector S47FarmAnchors::MesaStage(const FVector& PlayerFeet, const FVector& StageScene, double KeepM, double UpM)
{
	FVector Dir(StageScene.X - PlayerFeet.X, 0, StageScene.Z - PlayerFeet.Z);
	if (!Dir.Normalize()) Dir = FVector(-1, 0, 0);
	return FVector(PlayerFeet.X + Dir.X * KeepM, PlayerFeet.Y + UpM, PlayerFeet.Z + Dir.Z * KeepM);
}

bool S47FarmAnchors::FMesaAct::Step(double Dt, double SeenSecs)
{
	if (!bOn || bRise || !FMath::IsFinite(Dt) || Dt < 0) return false;
	Wait += Dt;
	if (Shown < 0 && SeenSecs >= S47Gaze::SeenSecs) Shown = 0;
	if (Shown >= 0) Shown += Dt;
	bRise = Shown >= MesaShowS || (Shown < 0 && Wait >= MesaWaitS);
	return bRise;
}

const S47FarmAnchors::FAnchor& S47FarmAnchors::MesaCached()
{
	S47FarmAnchorsLocal::FCached& C = S47FarmAnchorsLocal::MesaAnchor();
	if (!C.bHave) { C.A = Get(EAnchor::MesaLight); C.bHave = true; }
	return C.A;
}

namespace S47FarmAnchorsLocal
{
	// ANCHOR-FIX5-20261203: the ground's height under a point of the scene (a trace straight down from 1.5 km over FallbackY to as far
	// under it, the first visible part not out of the area shown); FallbackY when nothing is met.
	double GroundUnder(US47Main* M, double X, double Z, double FallbackY)
	{
		UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
		if (!World) return FallbackY;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AnchorHoldGround), true);
		const FVector From = S47Three::ToUE(FVector(X, FallbackY + 1500., Z)), To = S47Three::ToUE(FVector(X, FallbackY - 1500., Z));
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return FallbackY;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C || (C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C))) return S47Three::ToThree(Hit.ImpactPoint).Y;
			Q.AddIgnoredComponent(C);
		}
		return FallbackY;
	}
	// MesaStage on the flat, then StageUp over the ground there and never lower than StageUp over the player's eye (MesaHoldY)
	FVector HoldAt(US47Main* M, const FVector& Feet, const FVector& StageScene, double UpM)
	{
		FVector At = S47FarmAnchors::MesaStage(Feet, StageScene, S47FarmAnchors::MesaKeepM, 0.);
		const double Eye = Feet.Y + (M && M->Player ? M->Player->Eye : 1.6);
		At.Y = S47FarmAnchors::MesaHoldY(GroundUnder(M, At.X, At.Z, Feet.Y), Eye, UpM);
		return At;
	}
}

double S47FarmAnchors::MesaHoldY(double GroundY, double EyeY, double UpM) { return FMath::Max(GroundY + UpM, EyeY + UpM); }

bool S47FarmAnchors::MesaHoldTarget(US47Main* M, FVector& Out)
{
	if (!M || !M->Player || !M->Web) return false;
	const FAnchor& A = MesaCached();
	const FString Area = M->Web->Area();
	Out = S47FarmAnchorsLocal::HoldAt(M, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z), S47OpenLand::FromRoad(Area, A.StageX, A.StageZ), A.StageUp);
	return true;
}

void S47FarmAnchors::MesaFromYard(int32 Incident) { S47FarmAnchorsLocal::YardIncident() = Incident; }

bool S47FarmAnchors::IndoorsAt(US47Main* M, const FVector& FeetScene)
{
	if (!M || !M->Web) return false;
	const FString Area = M->Web->Area();
	double Rx = 0, Rz = 0;
	if (Area == TEXT("saro") && S47OpenLand::RoadOf(Area, FeetScene.X, FeetScene.Z, Rx, Rz))
	{
		if (S47FarmHouseV2::Has() ? (S47FarmHouseV2::TruckBoxes().Num() > 0 && S47FarmHouseV2::TruckBoxes()[0].IsInside(FVector2D(Rx, Rz))) : S47FarmHouse::Inside(Rx, Rz)) return true;
	}
	UWorld* World = M->Web->GetWorld();
	if (!World) return false;
	const FVector From = S47Three::ToUE(FeetScene + FVector(0, 1.6, 0)), To = S47Three::ToUE(FeetScene + FVector(0, 10.6, 0)); // (9 m over the eye, as FS47Taken::Indoors)
	for (const bool bComplex : { true, false })
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AnchorRoof), bComplex);
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) break;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C) return true;
			// A visible Web building or its active level roof. Keep skipping
			// hidden volumes, foliage and unrelated scene geometry.
			const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(C);
			if (Sm && !C->IsA<UInstancedStaticMeshComponent>() && C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C)
				&& (C->GetOwner() == M->Web || (M->Web->TownLevel && M->Web->TownLevel->IsActiveRoof(Sm)))) return true;
			Q.AddIgnoredComponent(C);
		}
	}
	return false;
}

bool S47FarmAnchors::PlayerIndoors(US47Main* M)
{
	return M && M->Player && IndoorsAt(M, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z));
}

bool S47FarmAnchors::StepMesaLight(US47Main* M, double Dt, int32 Incident, const FString& LightPlace, FVector& Anchor, double& FleeAge, double& Age, double AgeCap)
{
	using namespace S47FarmAnchorsLocal;
	FMesa& S = Mesa();
	if (!M || !M->Freeform || !M->Player || !M->Web) return false;
	const int32 Seed = M->Freeform->Seed(), Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	// Another act's (another incident, game or night): dropped, its line written if it never was.
	if ((S.bEngaged || S.bRose) && (S.Incident != Incident || S.Seed != Seed || S.Night != Night)) { S.Gaze.End(); S = FMesa(); }
	if (S.bRose || FleeAge >= 0) return false;
	if (!S.bEngaged && !On()) return false; // (off: not even the marks file is read)
	const FAnchor& A = MesaCached();
	const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
	if (!S.bEngaged)
	{
		// Cheap first: the player on the Seat (the farm's ground is SARO's area; one area name, no place lookup), then the place, then free.
		const FString Area = M->Web->Area();
		double Rx = 0, Rz = 0;
		if (!S47OpenLand::RoadOf(Area, Feet.X, Feet.Z, Rx, Rz) || !OnSeat(A, Rx, Rz)) return false;
		if (PlayerIndoors(M)) return false; // (ANCHOR-FIX4: an outdoor anchor; not from inside a building)
		// Only over a place of the farm's (the farm itself, its old house, its barn), seen from its own ground, once in a while.
		const FS47EventPlaces* Places = M->Freeform->EventPlaces.Get();
		const FS47EventPlace* P = Places ? Places->Find(LightPlace) : nullptr;
		if (!P || P->Region != TEXT("farm") || FS47EventPlaces::AreaOf(*P) != Area) return false;
		if (!Free(EAnchor::MesaLight, Seed, Night)) return false;
		Use(EAnchor::MesaLight, Seed, Night);
		S = FMesa(); S.Incident = Incident; S.Seed = Seed; S.Night = Night;
		S.bEngaged = true; S.Area = Area; S.Act.Begin();
		S.Target = HoldAt(M, Feet, S47OpenLand::FromRoad(Area, A.StageX, A.StageZ), A.StageUp); // (ANCHOR-FIX5: StageUp over the ground there)
		// A long way off (over the place the tip named, the player come from the far side): put there at once, not a long slide in view.
		if (FVector::Dist(Anchor, S.Target) > MesaSnapM || YardIncident() == Incident) Anchor = S.Target; // (ANCHOR-YARD-20261203: from the yard's draw, always)
		S.Gaze.Begin(MesaKey, TEXT("lights"), LightPlace, Night);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the lights over %s stand %.0f m off toward the mesa (%s), waiting up to %.0f s for the gaze once there"),
			MesaKey, *LightPlace, MesaKeepM, A.bFromMarks ? TEXT("from the marks") : TEXT("the farm's own geometry"), MesaWaitS);
	}
	// Held: they never finish of their age while the anchor waits, and they keep their distance.
	Age = FMath::Min(Age, AgeCap);
	const bool bHere = M->Web->Area() == S.Area;
	if (bHere && (S.Act.Every -= Dt) <= 0)
	{
		S.Act.Every = MesaEveryS;
		S.Target = HoldAt(M, Feet, S47OpenLand::FromRoad(S.Area, A.StageX, A.StageZ), A.StageUp);
	}
	if (bHere)
	{
		const FVector To = S.Target - Anchor;
		const double Step = MesaGlideMps * Dt;
		Anchor = To.Size() <= Step ? S.Target : Anchor + To.GetSafeNormal() * Step;
		if (!S.bArrived && FVector::Dist(Anchor, S.Target) <= MesaArriveM)
		{
			S.bArrived = true;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the lights are in place, %.0f m off; the wait begins"), MesaKey, FVector::Dist(Anchor, Feet));
		}
	}
	// Not yet where they hold: no wait, no gaze counted (they never go up before they have arrived). Out of the area the wait runs on.
	if (!S.bArrived && bHere) return true;
	// The gaze: the lights' middle and the two ends of their line (they spread about 22 m either way, S47FreeformDirector's FarmAt).
	// Measured whatever s47.gaze.Log says (the act waits on it); only its line, list and journal are the switch's (FWatcher::End).
	if (bHere)
	{
		// GAZE-RATE-20261205 (s47.perf.GazeRate): the traces and the roof check drawn 10 times a second; the seconds counted every frame
		if (S.Sight.Due(Dt))
		{
			const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
			const FVector Pts[] = { S47Three::ToUE(Anchor), S47Three::ToUE(Anchor + FVector(-22, 0, 0)), S47Three::ToUE(Anchor + FVector(22, 0, 0)) };
			const AS47Web* Web = M->Web;
			// GAZE-FAR-20261204 (s47.gaze.FarLights): 320 m off, judged by their size on the screen and seen within 25 degrees; 0 as before
			S47Gaze::FSight Sight = S47Gaze::SeesLight(Eye, Fwd, Pts[0], 30., Pts, MesaKeepM * 100. * 2., 100.,
				[Web](const FVector& From, const FVector& At) { return S47Gaze::ClearTo(Web, From, At, TArrayView<UPrimitiveComponent* const>(), 500.); });
			Sight.Dist /= 100.; // the log's metres
			if (PlayerIndoors(M)) Sight.bClear = false; // (ANCHOR-FIX4: indoors, the outdoor lights are not seen, whatever a trace says)
			S.Sight.Keep(Sight);
		}
		S.Gaze.Tick(Dt, S.Sight.Last);
	}
	else S.Sight.Reset(); // (out of the area: drawn afresh on the way back)
	if (S.Act.Step(Dt, S.Gaze.Secs))
	{
		S.bRose = true; S.bSeenRise = S.Act.Shown >= 0; FleeAge = 0;
		S.Gaze.End();
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the lights go up (%s after %.1f s)"), MesaKey, S.bSeenRise ? TEXT("seen") : TEXT("the wait is over"), S.Act.Wait);
		return false;
	}
	return true;
}

bool S47FarmAnchors::MesaSeenOut(int32 Incident)
{
	const S47FarmAnchorsLocal::FMesa& S = S47FarmAnchorsLocal::Mesa();
	return S.Incident == Incident && S.bRose && S.bSeenRise;
}

void S47FarmAnchors::EndMesaLight()
{
	S47FarmAnchorsLocal::Mesa().Gaze.End();
	S47NightTally::End(S47LoudSlots::ESys::Light, TEXT("farm_lights"), TEXT("finished"));
}
const TCHAR* S47FarmAnchors::HoldingNow() { return S47FarmAnchorsLocal::Mesa().Gaze.bActive ? IdOf(EAnchor::MesaLight) : nullptr; }

void S47FarmAnchors::ResetSession()
{
	S47FarmAnchorsLocal::FMesa& S = S47FarmAnchorsLocal::Mesa();
	S.Gaze.End();
	S = S47FarmAnchorsLocal::FMesa();
	S47FarmAnchorsLocal::MesaAnchor() = S47FarmAnchorsLocal::FCached();
	S47FarmAnchorsLocal::YardIncident() = -1;
	S47FarmAnchorsLocal::Uses() = S47FarmAnchorsLocal::FUse();
}

FVector S47FarmAnchors::LampEdgeSpot(const FVector& PlayerFeet, const FVector& BodyAt, double EdgeM)
{
	FVector Dir(BodyAt.X - PlayerFeet.X, 0, BodyAt.Z - PlayerFeet.Z);
	if (!Dir.Normalize()) Dir = FVector(1, 0, 0);
	return FVector(PlayerFeet.X + Dir.X * EdgeM, BodyAt.Y, PlayerFeet.Z + Dir.Z * EdgeM);
}

double S47FarmAnchors::LampPoolEdgeM(double Cd)
{
	if (!FMath::IsFinite(Cd) || Cd <= 0) return LampPoolFallbackM;
	return FMath::Clamp(FMath::Sqrt(Cd / LampPoolLux), LampPoolMinM, LampPoolMaxM);
}

FVector S47FarmAnchors::LampPoolSpot(const FVector& PlayerFeet, const FVector& AimFlat, double EdgeM, double SideM, double GroundY)
{
	FVector Dir(AimFlat.X, 0, AimFlat.Z);
	if (!Dir.Normalize()) Dir = FVector(1, 0, 0);
	const FVector Across(-Dir.Z, 0, Dir.X);
	return FVector(PlayerFeet.X + Dir.X * EdgeM + Across.X * SideM, GroundY, PlayerFeet.Z + Dir.Z * EdgeM + Across.Z * SideM);
}

double S47FarmAnchors::LampEdgeNow(US47Main* M, FVector& OutAim, bool& bLit)
{
	bLit = false; OutAim = FVector(1, 0, 0);
	if (!M || !M->Player) return LampPoolFallbackM;
	const FVector EyeUE = M->Player->EyeUE();
	OutAim = S47Three::ToThree(EyeUE + M->Player->ForwardUE() * 100.) - S47Three::ToThree(EyeUE);
	const FS47Flashlight* Fl = M->Night ? M->Night->Flashlight.Get() : nullptr;
	if (!Fl || !Fl->bHave || !Fl->bOn) return LampPoolFallbackM;
	bLit = true;
	if (const USpotLightComponent* L = Fl->Light())
	{
		const FVector At = L->GetComponentLocation();
		OutAim = S47Three::ToThree(At + L->GetForwardVector() * 100.) - S47Three::ToThree(At);
	}
	float Cd = 0, Range = 0, Cone = 0;
	FS47Flashlight::BeamFor(FS47Flashlight::FlashlightOn(), Fl->Grade, Cd, Range, Cone);
	return LampPoolEdgeM(Cd);
}

FVector S47FarmAnchors::LampOffViewDir(const FVector& ViewFlat, double Sign, double Deg)
{
	FVector Dir(ViewFlat.X, 0, ViewFlat.Z);
	if (!Dir.Normalize()) Dir = FVector(1, 0, 0);
	const FVector Across(-Dir.Z, 0, Dir.X);
	const double R = FMath::DegreesToRadians(Deg);
	return (Dir * FMath::Cos(R) + Across * ((Sign < 0 ? -1. : 1.) * FMath::Sin(R))).GetSafeNormal();
}

double S47FarmAnchors::LampBodyYaw(const FVector& BodyAt, const FVector& PlayerFeet, double Sign)
{
	const double Face = FMath::Atan2(PlayerFeet.Z - BodyAt.Z, PlayerFeet.X - BodyAt.X);
	return FMath::UnwindRadians(Face + (Sign < 0 ? -1. : 1.) * FMath::DegreesToRadians(LampBodyOffDeg));
}

S47FarmAnchors::FLampDo S47FarmAnchors::LampStep(const FLampIn& In)
{
	FLampDo Do; // it stands, watched or not
	Do.bHeadFollows = !In.bWatched && In.bPerceives; // looked at: its head is still too
	return Do;
}

bool S47FarmAnchors::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s farm anchors: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// marks and the fallback
	{
		const FAnchor Fb = Resolve(EAnchor::MesaLight, TArrayView<const FS47DirectorMark>());
		const FAnchor Lb = Resolve(EAnchor::LampEdge, TArrayView<const FS47DirectorMark>());
		Check(!Fb.bFromMarks && Fb.bStage && Fb.StageX == MesaX && Fb.StageZ == MesaZ && Fb.bSeat && Fb.SeatX == FarmSeatX && !Lb.bStage && Lb.bSeat,
			TEXT("no marks: the yard is the Seat, the mesa face over the mine's arroyo the mesa light's way, the lamp edge has none"));
		TArray<FS47DirectorMark> Marks;
		FS47DirectorMark Stage; Stage.Kind = TEXT("place"); Stage.Note = TEXT("farm:mesa_light"); Stage.Look.bSet = true; Stage.Look.X = -300; Stage.Look.Z = 900; Stage.Look.Up = 2;
		FS47DirectorMark Seat; Seat.Kind = TEXT("view"); Seat.Note = TEXT("farm:mesa_light seat"); Seat.Cam.bSet = true; Seat.Cam.X = 90; Seat.Cam.Z = 220;
		FS47DirectorMark Other; Other.Kind = TEXT("place"); Other.Note = TEXT("farm:lamp_edge"); Other.Cam.bSet = true; Other.Cam.X = 1; Other.Cam.Z = 1;
		Marks.Add(Stage); Marks.Add(Seat); Marks.Add(Other);
		const FAnchor Mk = Resolve(EAnchor::MesaLight, Marks);
		const FAnchor Le = Resolve(EAnchor::LampEdge, Marks);
		Check(Mk.bFromMarks && Mk.StageX == -300 && Mk.StageZ == 900 && Mk.StageUp >= 8 && Mk.SeatX == 90 && Mk.SeatM == 25 && Le.bStage && Le.StageX == 1 && Le.SeatX == FarmSeatX,
			TEXT("marks with the anchor's id as their note place its Stage and Seat; another anchor's marks are not its own"));
		Check(OnSeat(Mk, 100, 220) && !OnSeat(Mk, 200, 220) && OnSeat(Fb, FarmSeatX + 200, FarmSeatZ) && !OnSeat(Fb, FarmSeatX + 300, FarmSeatZ), TEXT("on the Seat by its radius"));
	}
	// cap and rest
	Check(FreeOn(5, 0) && !FreeOn(5, 5) && !FreeOn(6, 5) && !FreeOn(7, 5) && FreeOn(8, 5) && FreeOn(3, 5) && FreeOn(1, 9),
		TEXT("once a night, then two nights' rest; earlier-night reload treats last night as stale"));
	{
		const S47FarmAnchorsLocal::FUse Was = S47FarmAnchorsLocal::Uses();
		const S47FarmAnchorsLocal::FMesa WasMesa = S47FarmAnchorsLocal::Mesa();
		const S47FarmAnchorsLocal::FCached WasAnchor = S47FarmAnchorsLocal::MesaAnchor();
		const int32 WasYard = S47FarmAnchorsLocal::YardIncident();
		Use(EAnchor::LampEdge, 4711, 9);
		const bool bCap = !Free(EAnchor::LampEdge, 4711, 9) && Free(EAnchor::MesaLight, 4711, 9) && Free(EAnchor::LampEdge, 4712, 9) && Free(EAnchor::LampEdge, 4711, 12);
		ResetSession();
		const bool bReset = Free(EAnchor::LampEdge, 4711, 9);
		S47FarmAnchorsLocal::Uses() = Was;
		S47FarmAnchorsLocal::Mesa() = WasMesa;
		S47FarmAnchorsLocal::MesaAnchor() = WasAnchor;
		S47FarmAnchorsLocal::YardIncident() = WasYard;
		Check(bCap && bReset, TEXT("each anchor its own cap, for its own game; ResetSession clears cooldowns"));
	}
	// the mesa light keeps its distance and its height, wherever the player stands
	{
		const FVector Rock(-800, 0, 2000);
		bool bKeeps = true;
		for (const FVector& P : { FVector(0, 0, 0), FVector(50, 3, -40), FVector(-200, -2, 300) })
		{
			const FVector At = MesaStage(P, Rock, MesaKeepM, MesaUpM);
			const FVector2D Flat(At.X - P.X, At.Z - P.Z), ToRock(Rock.X - P.X, Rock.Z - P.Z);
			bKeeps &= FMath::IsNearlyEqual(Flat.Size(), MesaKeepM, 1e-6) && FMath::IsNearlyEqual(At.Y, P.Y + MesaUpM, 1e-9) && FVector2D::DotProduct(Flat.GetSafeNormal(), ToRock.GetSafeNormal()) > .9999;
		}
		Check(MesaHoldY(100, 50, 30) == 130 && MesaHoldY(10, 50, 30) == 80, TEXT("the mesa light holds StageUp over the ground where it stands, never lower than StageUp over the player's eye (ANCHOR-FIX5)"));
		Check(bKeeps && MesaKeepM > 130, TEXT("the mesa light stands MesaKeepM off toward the mesa, MesaUpM up, past the lights' 130 m flee range"));
		FMesaAct Missed; Missed.Begin();
		bool bEarly = false;
		for (double T = 0; T < MesaWaitS - .2; T += .1) bEarly |= Missed.Step(.1, 0);
		bool bLate = false;
		for (int32 K = 0; K < 4; ++K) bLate |= Missed.Step(.1, 0);
		FMesaAct Seen; Seen.Begin();
		bool bSeenRise = false; double RiseAt = -1;
		for (double T = 0; T < 12 && !bSeenRise; T += .1) { bSeenRise = Seen.Step(.1, T >= 2. ? S47Gaze::SeenSecs : 0.); if (bSeenRise) RiseAt = T; }
		Check(!bEarly && bLate && bSeenRise && RiseAt > 2. + MesaShowS - .3 && RiseAt < 2. + MesaShowS + .3,
			TEXT("unseen it waits 20 s, then goes up; seen, it hangs MesaShowS more, then goes up"));
	}
	// the lamp edge
	{
		FLampIn Watched; Watched.bWatched = true; Watched.bPerceives = true;
		FLampIn Unwatched; Unwatched.bPerceives = true;
		FLampIn Blind;
		const FLampDo W = LampStep(Watched), U = LampStep(Unwatched), B = LampStep(Blind);
		const FVector Spot = LampEdgeSpot(FVector(0, 2, 0), FVector(30, 1, 40), LampEdgeM);
		Check(W.Speed == 0 && !W.bHeadFollows && U.Speed == 0 && U.bHeadFollows && B.Speed == 0 && !B.bHeadFollows
			&& FMath::IsNearlyEqual(FVector2D(Spot.X, Spot.Z).Size(), LampEdgeM, 1e-6) && Spot.X > 0 && Spot.Z > 0,
			TEXT("the Pale One stands at the lamp's edge, on the line to where it came out; its head turns only unwatched, and only to what it perceives"));
		const FVector Pool = LampPoolSpot(FVector(0, 2, 0), FVector(0, -3, 5), 10, LampPoolSideM, 1.5);
		const double Yaw = LampBodyYaw(Pool, FVector(0, 2, 0), 1);
		const double Off = FMath::RadiansToDegrees(FMath::Abs(FMath::UnwindRadians(Yaw - FMath::Atan2(-Pool.Z, -Pool.X))));
		Check(FMath::IsNearlyEqual(LampPoolEdgeM(520), 10., .05) && LampPoolEdgeM(1e6) == LampPoolMaxM && LampPoolEdgeM(1) == LampPoolMinM && LampPoolEdgeM(0) == LampPoolFallbackM
			&& FMath::IsNearlyEqual(Pool.Z, 10., 1e-9) && FMath::IsNearlyEqual(FMath::Abs(Pool.X), LampPoolSideM, 1e-9) && Pool.Y == 1.5 && FMath::IsNearlyEqual(Off, LampBodyOffDeg, 1e-6),
			TEXT("the pool's edge: about 10 m for the two-cell flashlight, along the aim and a little across, the body turned 80 degrees off the player"));
		const FVector OffL = LampOffViewDir(FVector(0, -1, 3), -1, LampOffViewDeg), OffR = LampOffViewDir(FVector(0, -1, 3), 1, LampOffViewDeg);
		Check(FMath::IsNearlyEqual(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(OffL.Z, -1., 1.))), LampOffViewDeg, 1e-6) && OffL.X > 0 && OffR.X < 0 && OffL.Y == 0
			&& LampOffViewDeg > LampHiddenDeg && LampHiddenDeg > S47Gaze::GlanceDeg,
			TEXT("the lamp edge's spot: 70 degrees off the view on the side it came out on, taken only when more than 55 degrees off (out of the picture)"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.anchor.Farm"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.anchor.Farm is there, 1 by default"));
	}
	return bOk;
}
