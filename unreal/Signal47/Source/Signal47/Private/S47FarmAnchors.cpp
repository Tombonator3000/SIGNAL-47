// ANCHOR-FARM-20261203: the first two anchors at the Alderete place (S47FarmAnchors.h).
#include "S47FarmAnchors.h"
#include "S47DirectorMarks.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"

namespace S47FarmAnchorsLocal
{
	TAutoConsoleVariable<int32> CvAnchorFarm(TEXT("s47.anchor.Farm"), 1, TEXT("ANCHOR-FARM-20261203 (NattForNatt PLAN item 2): 1 the two farm anchors: farm:mesa_light (the lights over the Alderete place stand low in front of the mesa at a fixed distance from the player on the yard, wait up to 20 s for the gaze, then go up) and farm:lamp_edge (a farm visit's Pale One first stands at the edge of the lamp's light, closes in and turns its head only while not looked at); each once a night at most, then two nights' rest; marks with the anchor's id as their note place them, else the farm's own geometry. 0: exactly as before."));
	// Cap and rest, for the game being played (its seed); not saved.
	struct FUse { int32 Seed = 0; int32 Night[int32(S47FarmAnchors::EAnchor::Num)] = { 0, 0 }; };
	FUse& Uses() { static FUse U; return U; }
	// The mesa light's act, for one incident of farm_lights.
	struct FMesa
	{
		int32 Incident = -1;
		bool bEngaged = false, bRose = false;
		S47FarmAnchors::FMesaAct Act;
		S47Gaze::FWatcher Gaze;
		FVector Target = FVector::ZeroVector;
		FString Area;
	};
	FMesa& Mesa() { static FMesa S; return S; }
	const TCHAR* const MesaKey = TEXT("farm:mesa_light");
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
	// The fallback: the farm's geometry in the code (S47EventPlaces.cpp's "farm" and "saucer_rock" rows).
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

bool S47FarmAnchors::StepMesaLight(US47Main* M, double Dt, int32 Incident, const FString& LightPlace, FVector& Anchor, double& FleeAge, double& Age, double AgeCap)
{
	using namespace S47FarmAnchorsLocal;
	FMesa& S = Mesa();
	if (S.Incident != Incident)
	{
		S.Gaze.End(); // an act left unfinished (a Continue, a new incident): its line now
		S = FMesa(); S.Incident = Incident;
	}
	if (S.bRose || FleeAge >= 0 || !M || !M->Freeform || !M->Player || !M->Web) return false;
	const FS47EventPlaces* Places = M->Freeform->EventPlaces.Get();
	const FString Area = M->Web->Area();
	const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
	if (!S.bEngaged && (!On() || !Places)) return false; // (off: not even the marks file is read)
	const FAnchor A = Get(EAnchor::MesaLight);
	if (!S.bEngaged)
	{
		// Only over a place of the farm's (the farm itself, its old house, its barn), seen from its own ground, from the Seat, once in a while.
		const FS47EventPlace* P = Places->Find(LightPlace);
		if (!P || P->Region != TEXT("farm") || FS47EventPlaces::AreaOf(*P) != Area) return false;
		double Rx = 0, Rz = 0;
		if (!S47OpenLand::RoadOf(Area, Feet.X, Feet.Z, Rx, Rz) || !OnSeat(A, Rx, Rz)) return false;
		const int32 Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
		if (!Free(EAnchor::MesaLight, M->Freeform->Seed(), Night)) return false;
		Use(EAnchor::MesaLight, M->Freeform->Seed(), Night);
		S.bEngaged = true; S.Area = Area; S.Act.Begin();
		S.Target = MesaStage(Feet, S47OpenLand::FromRoad(Area, A.StageX, A.StageZ), MesaKeepM, A.StageUp);
		S.Gaze.Begin(MesaKey, TEXT("lights"), LightPlace, Night);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the lights over %s stand %.0f m off toward the mesa (%s), waiting up to %.0f s for the gaze"),
			MesaKey, *LightPlace, MesaKeepM, A.bFromMarks ? TEXT("from the marks") : TEXT("the farm's own geometry"), MesaWaitS);
	}
	// Held: they never finish of their age while the anchor waits, and they keep their distance.
	Age = FMath::Min(Age, AgeCap);
	const bool bHere = Area == S.Area;
	if (bHere && (S.Act.Every -= Dt) <= 0)
	{
		S.Act.Every = MesaEveryS;
		S.Target = MesaStage(Feet, S47OpenLand::FromRoad(Area, A.StageX, A.StageZ), MesaKeepM, A.StageUp);
	}
	if (bHere)
	{
		const FVector To = S.Target - Anchor;
		const double Step = MesaGlideMps * Dt;
		Anchor = To.Size() <= Step ? S.Target : Anchor + To.GetSafeNormal() * Step;
	}
	// The gaze: the lights' middle and the two ends of their line (they spread about 22 m either way, S47FreeformDirector's FarmAt).
	// Measured whatever s47.gaze.Log says (the act waits on it); only its line, list and journal are the switch's (FWatcher::End).
	if (bHere)
	{
		const FVector Eye = M->Player->EyeUE(), Fwd = M->Player->ForwardUE();
		const FVector Pts[] = { S47Three::ToUE(Anchor), S47Three::ToUE(Anchor + FVector(-22, 0, 0)), S47Three::ToUE(Anchor + FVector(22, 0, 0)) };
		UWorld* World = M->Web->GetWorld();
		S47Gaze::FSight Sight = S47Gaze::Sees(Eye, Fwd, Pts, S47Gaze::GlanceDeg, MesaKeepM * 100. * 2.,
			[World](const FVector& From, const FVector& At) { return S47Gaze::ClearTo(World, From, At, TArrayView<UPrimitiveComponent* const>(), 500.); });
		Sight.Dist /= 100.; // the log's metres
		S.Gaze.Tick(Dt, Sight);
	}
	if (S.Act.Step(Dt, S.Gaze.Secs))
	{
		S.bRose = true; FleeAge = 0;
		S.Gaze.End();
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the lights go up (%s after %.1f s)"), MesaKey, S.Act.Shown >= 0 ? TEXT("seen") : TEXT("the wait is over"), S.Act.Wait);
		return false;
	}
	return true;
}

bool S47FarmAnchors::MesaPlayedOut(int32 Incident)
{
	const S47FarmAnchorsLocal::FMesa& S = S47FarmAnchorsLocal::Mesa();
	return S.Incident == Incident && S.bRose;
}

S47FarmAnchors::FLampDo S47FarmAnchors::LampStep(const FLampIn& In)
{
	FLampDo Do;
	if (In.bWatched) return Do; // looked at: still, its head too
	Do.bHeadFollows = true;
	if (In.ToGoal > .5 && In.Legs > 0) { Do.Speed = FMath::Min(In.Legs, LampCloseMps); Do.bBodyTurns = true; }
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
			TEXT("no marks: the yard is the Seat, the flat-top rock the mesa light's Stage, the lamp edge has none"));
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
	Check(FreeOn(5, 0) && !FreeOn(5, 5) && !FreeOn(6, 5) && !FreeOn(7, 5) && FreeOn(8, 5), TEXT("once a night, then two nights' rest"));
	{
		const S47FarmAnchorsLocal::FUse Was = S47FarmAnchorsLocal::Uses();
		Use(EAnchor::LampEdge, 4711, 9);
		const bool bCap = !Free(EAnchor::LampEdge, 4711, 9) && Free(EAnchor::MesaLight, 4711, 9) && Free(EAnchor::LampEdge, 4712, 9) && Free(EAnchor::LampEdge, 4711, 12);
		S47FarmAnchorsLocal::Uses() = Was;
		Check(bCap, TEXT("each anchor its own cap, for its own game"));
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
		FLampIn Watched; Watched.bWatched = true; Watched.ToGoal = 10; Watched.Legs = 3;
		FLampIn Free2; Free2.ToGoal = 10; Free2.Legs = 3;
		FLampIn There; There.ToGoal = .2; There.Legs = 3;
		const FLampDo W = LampStep(Watched), U = LampStep(Free2), T = LampStep(There);
		Check(W.Speed == 0 && !W.bHeadFollows && !W.bBodyTurns && U.Speed > 0 && U.Speed <= LampCloseMps && U.bHeadFollows && T.Speed == 0 && T.bHeadFollows,
			TEXT("looked at, the Pale One is still, head too; not looked at, it closes in slowly to the lamp's edge and turns its head"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.anchor.Farm"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("s47.anchor.Farm is there, 1 by default"));
	}
	return bOk;
}
