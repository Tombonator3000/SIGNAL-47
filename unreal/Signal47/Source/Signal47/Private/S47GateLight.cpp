// GATE-LIGHT-20261205: the light that follows the truck home and turns at SARO's gate, and night 15 when it does not (S47GateLight.h).
#include "S47GateLight.h"
#include "S47CraftBody.h"
#include "S47Crosstalk.h"
#include "S47Drive.h"
#include "S47Figures.h"
#include "S47Freeform.h"
#include "S47Gaze.h"
#include "S47Geo.h"
#include "S47Happenings.h"
#include "S47Legs.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Mirrors.h"
#include "S47NightLog.h"
#include "S47NightPage.h"
#include "S47NightBudget.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47RoadAnchors.h"
#include "S47RoadTerrain.h"
#include "S47SaroAnchors.h"
#include "S47Three.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace S47GateLightLocal
{
	using namespace S47GateLight;
	TAutoConsoleVariable<int32> CvGateLight(TEXT("s47.night.GateLight"), 1, TEXT("GATE-LIGHT-20261205 (RANKING-2 N-16): 1 on two or three of nights 9-14 (the seed's; never 12 or 13), from 22:00, a light follows the truck home 150-250 m behind and above it and turns at SARO's gate (stands 3-5 s, goes straight up); night 15 it does not turn: it goes over the gate and the fence and stands outside the control room's glass until seen from the console desk, then goes out. A line in the night's sheet only when seen. 0: none of it."));

	TAutoConsoleVariable<int32> CvGateGlass(TEXT("s47.night.GateLightGlass"), 1, TEXT("N-49 (d269 picture): 1 night 15's gate light stands 8 m outside the control room's north glass, centred in the console desk's view, at the desk's eye height (its lamp lights the ground under it and the room through the glass; its body a little smaller, so it sits over the light, not on the ground). 0: it stands at saro:ctrl_window's Stage, 43 m out over the dishes and 5 m up, as before."));

	enum class EPhase : uint8 { None, Follow, Halt, Hold, Rise, Cross, Stand, Out };
	const TCHAR* PhaseText(EPhase P)
	{
		switch (P)
		{
		case EPhase::Follow: return TEXT("follow");
		case EPhase::Halt: return TEXT("halt");
		case EPhase::Hold: return TEXT("hold");
		case EPhase::Rise: return TEXT("rise");
		case EPhase::Cross: return TEXT("cross");
		case EPhase::Stand: return TEXT("stand");
		case EPhase::Out: return TEXT("out");
		default: return nullptr;
		}
	}

	struct FAct
	{
		EPhase Phase = EPhase::None;
		EForm Form = EForm::None;
		int32 Night = 0;
		bool bForced = false, bShown = false, bTurned = false, bLost = false;
		double Age = 0, PhaseAge = 0, Wait = 0, Level = 0, RiseV = 0, StoppedFor = 0, Followed = 0;
		double Back = 200, Side = 50, Up = 45, Hold = 4, ShownAt = 0;
		FVector2D HaltDir = FVector2D(0, -1);
		FVector L = FVector::ZeroVector;   // road-local x, the scene's y (shared by every area), road-local z
		FVector CrossFrom = FVector::ZeroVector, CrossMid = FVector::ZeroVector, Stage = FVector::ZeroVector;
		double InsideSecs = 0, SeenFor = -1;
		S47Gaze::FWatcher Gaze;
		TUniquePtr<FS47Group> G;
		FS47Node* Core = nullptr;
		FS47Node* Halo = nullptr;
		UMaterialInstanceDynamic* Glow = nullptr;
		TUniquePtr<FS47CraftBody> Craft;
		TWeakObjectPtr<UPointLightComponent> Lamp;
	};
	FAct& Act() { static FAct A; return A; }

	struct FRun
	{
		int32 Seed = 0;
		bool bSeeded = false;
		TSet<int32> Done;           // nights given (shown) in this game
		int32 RefusedNight = 0, GuardNight = 0;
		double ApproachFor = 0, LastDist = -1, LastClock = -1, RefY = 0;
		FVector2D Last = FVector2D::ZeroVector, Dir = FVector2D(0, -1);
		bool bLast = false;
		FString Area;
		EForm Forced = EForm::None;
		int32 FormNight = 0;
		EForm FormTonight = EForm::None;
	};
	FRun& Run() { static FRun R; return R; }
	// N-48 (s47.save.NightCaps): the nights given as the save had them, until the run of that game takes them
	struct FCapsIn { bool bPending = false; int32 Seed = 0; TSet<int32> Done; };
	FCapsIn& CapsIn() { static FCapsIn C; return C; }

	uint32 Mix(int32 Seed, int32 Night, uint32 Salt)
	{
		uint32 H = uint32(Seed) * 2654435761u ^ (uint32(Night) * 40503u + 0x9e3779b9u) ^ Salt;
		H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16;
		return H;
	}
	double U01(int32 Seed, int32 Night, uint32 Salt) { return double(Mix(Seed, Night, Salt) & 0xffffffu) / 16777216.; }

	FS47FreeformSession* Live(US47Main* M)
	{
		return M && M->IsFreeform() && M->Freeform.IsValid() && M->Freeform->Active() && M->Web && M->Web->IsLoaded() && M->Player ? M->Freeform.Get() : nullptr;
	}
	bool Driving(US47Main* M) { return M && M->World && M->World->bDriving && M->World->CabDrive(); }

	// The scene's y of the ground under a road-local point, as FS47Happenings::WorldOf has it (without its near floor probe).
	double GroundY(const FString& Area, double Rx, double Rz)
	{
		if ((Area == TEXT("saro") || Area == TEXT("motel")) && S47OpenLand::InSaroCore(Rx, Rz))
		{
			const FVector S = S47OpenLand::FromRoad(Area, Rx, Rz);
			return S47Legs::SaroFloorAt(S.X, S.Z);
		}
		return S47Legs::ORIGINS(TEXT("road")).Y + S47RoadTerrain::SurfaceY(Rx, Rz);
	}
	FVector SceneOf(const FString& Area, const FVector& L)
	{
		FVector S = S47OpenLand::FromRoad(Area, L.X, L.Z);
		S.Y = L.Y;
		return S;
	}
	FVector EyeThree(const AS47Walker* P) { return S47Three::ToThree(P->EyeUE()); }
	FVector FwdThree(const AS47Walker* P) { const FVector E = P->EyeUE(); return S47Three::ToThree(E + P->ForwardUE() * 100.) - S47Three::ToThree(E); }

	// Toward a target with a time constant, no faster than MaxV (m/s).
	void MoveToward(FVector& P, const FVector& T, double Tau, double MaxV, double Dt)
	{
		const FVector D = T - P;
		const double Dist = D.Size();
		if (Dist < 1e-4 || Dt <= 0) return;
		const double Step = FMath::Min(FMath::Min(Dist, Dist * FMath::Min(1., Dt / FMath::Max(.05, Tau))), MaxV * Dt);
		P += D / Dist * Step;
	}

	UPointLightComponent* MakeLamp(US47Main* M)
	{
		AS47Web* W = M ? M->Web.Get() : nullptr;
		if (!W) return nullptr;
		UPointLightComponent* Lp = NewObject<UPointLightComponent>(W);
		Lp->SetupAttachment(W->GetRootComponent());
		Lp->SetMobility(EComponentMobility::Movable);
		Lp->SetIntensityUnits(ELightUnits::Lumens);
		Lp->SetIntensity(0.f);
		Lp->SetLightColor(FLinearColor(1.f, .93f, .82f));
		Lp->SetAttenuationRadius(3500.f);
		Lp->SetCastShadows(true); // (it lights the dishes and the ground under it; never a room through a wall)
		Lp->SetSourceRadius(40.f);
		Lp->SetVisibility(false);
		Lp->RegisterComponent();
		return Lp;
	}

	void Build(US47Main* M, FAct& A)
	{
		A.G = MakeUnique<FS47Group>(M->Web.Get(), TEXT("S47GateLight"));
		FS47Group& G = *A.G;
		const FLinearColor Pale(1.f, .92f, .8f);
		A.Core = G.Group(&G.Root());
		G.Sphere(A.Core, .9, G.Basic(Pale * 6.f), FVector::ZeroVector);
		A.Glow = G.Basic(Pale, TEXT("M_WebGlow"));
		if (A.Glow) { A.Glow->SetScalarParameterValue(TEXT("Brightness"), 0.f); A.Halo = G.Sprite(&G.Root(), A.Glow, FVector::ZeroVector); }
		if (S47CraftBody::On()) A.Craft = MakeUnique<FS47CraftBody>();
		if (A.Form == EForm::Break) A.Lamp = MakeLamp(M); // (only night 15 comes down near SARO)
		G.AddToScene();
		G.SetVisible(false);
	}

	void Clear(FAct& A)
	{
		if (A.Gaze.bActive) A.Gaze.End();
		if (UPointLightComponent* Lp = A.Lamp.Get()) Lp->DestroyComponent();
		A.Lamp.Reset();
		if (A.Craft) { A.Craft->Drop(); A.Craft.Reset(); }
		A.Core = nullptr; A.Halo = nullptr; A.Glow = nullptr;
		A.G.Reset();
		A = FAct();
	}

	// Drawn where it is now, at its level.
	void Pose(US47Main* M, FAct& A, const FString& Area)
	{
		if (!A.G) return;
		const FVector S = SceneOf(Area, A.L) + FVector(0, (A.Phase == EPhase::Stand || A.Phase == EPhase::Hold) ? .35 * FMath::Sin(A.Age * .7) : 0., 0);
		const double Dist = FVector::Dist(S, EyeThree(M->Player));
		const double K = A.bShown ? FMath::Clamp(A.Level, 0., 1.) : 0.;
		FS47Group& G = *A.G;
		G.SetVisible(K > .01);
		G.Root().Position = S;
		G.Root().Apply();
		if (A.Core) { A.Core->Scale = FVector(FMath::Clamp(K * 1.4 - .2, .001, 1.)); A.Core->Apply(); }
		const double Breath = .88 + .12 * FMath::Sin(A.Age * 1.9) * FMath::Sin(A.Age * .53 + 1.);
		if (A.Halo) { const double H = FMath::Clamp(Dist * .03, 3., 12.); G.SpriteSize(A.Halo, H, H); }
		if (A.Glow) A.Glow->SetScalarParameterValue(TEXT("Brightness"), float(1.3 * Breath * K));
		if (A.Craft)
		{
			FS47CraftBody::FFrame Bf;
			// (N-49: at the glass the body is the smallest the craft has, so it hangs over the light at the window, not down on the ground)
			// (review: eased from 8 to 6 m over the last 30 % of the way over, never a jump)
			double GlassK = 0;
			if (GlassOn() && A.Form == EForm::Break)
			{
				if (A.Phase == EPhase::Stand || A.Phase == EPhase::Out) GlassK = 1;
				else if (A.Phase == EPhase::Cross) GlassK = FMath::SmoothStep(.7, 1., A.PhaseAge / CrossS);
			}
			Bf.CentreUE = S47Three::ToUE(S); Bf.ForwardUE = FVector(1, 0, 0); Bf.SizeM = FMath::Lerp(8., 6., GlassK); Bf.Seconds = A.Age;
			Bf.Opacity = K; Bf.Glow = .6 * Breath * K; Bf.BankDeg = 2. * FMath::Sin(A.Age * .3);
			Bf.Lights.Add(FVector4(S47Three::ToUE(S), 110.));
			A.Craft->Show(M->Web.Get(), uint32(A.Night) * 7919u + 1105u, Bf);
		}
		if (UPointLightComponent* Lp = A.Lamp.Get())
		{
			// (only where it comes down near SARO: from halfway over to the glass, and while it stands)
			double Near = 0;
			if (A.Phase == EPhase::Cross) Near = FMath::Clamp((A.PhaseAge / CrossS - .55) / .35, 0., 1.);
			else if (A.Phase == EPhase::Stand || A.Phase == EPhase::Out) Near = 1;
			Lp->SetVisibility(Near * K > .01);
			Lp->SetWorldLocation(S47Three::ToUE(S - FVector(0, GlassOn() ? 1. : 1.5, 0))); // (N-49: at eye height, a metre under it: the ground round it lit, not the floor of the light)
			Lp->SetIntensity(float(3200. * Near * K * Breath));
		}
	}

	// The best sight of it this frame: straight at it (a light far off judged by its size, S47Gaze::SeesLight), or in the truck's mirrors.
	S47Gaze::FSight SightNow(US47Main* M, const FVector& S, double RadiusM)
	{
		const AS47Web* Web = M->Web;
		const FVector Mid = S47Three::ToUE(S);
		const FVector Pts[1] = { Mid };
		S47Gaze::FSight Best = S47Gaze::SeesLight(M->Player->EyeUE(), M->Player->ForwardUE(), Mid, RadiusM, TArrayView<const FVector>(Pts, 1), 1200. * 100., 100.,
			[Web](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(), 150.); });
		if (Best.Dist > 0) Best.Dist /= 100.;
		FS47Truck* T = Driving(M) ? M->World->CabTruck() : nullptr;
		const FS47Mirrors* Mi = T ? T->Mirrors() : nullptr;
		if (T && Mi && Mi->Live())
		{
			const TArrayView<const FVector> Glass = S47RoadAnchors::MirrorGlass();
			const FVector Back = T->LocalToWorld(FVector(0, 0, 1)) - T->LocalToWorld(FVector::ZeroVector);
			const FVector Eye = EyeThree(M->Player), Fwd = FwdThree(M->Player);
			double Off = -1;
			FVector From = FVector::ZeroVector;
			for (const FVector& Gl : Glass)
			{
				const double O = S47Gaze::OffDeg(Eye, Fwd, T->LocalToWorld(Gl));
				if (O >= 0 && (Off < 0 || O < Off)) { Off = O; From = T->LocalToWorld(Gl); }
			}
			if (Off >= 0 && S47RoadAnchors::InMirror(Back, From, S, 30., 12., 1200.))
			{
				S47Gaze::FSight Mr;
				Mr.OffDeg = Off; Mr.Dist = FVector::Dist(From, S); Mr.bInCone = Off <= S47Gaze::GlanceDeg; Mr.bClear = Mr.bInCone; Mr.Point = 0;
				if (Mr.bClear && (!Best.bClear || Mr.OffDeg < Best.OffDeg)) Best = Mr;
			}
		}
		return Best;
	}

	// Why the night's book said no, as it decides: the night's shape (its phase), another loud act in progress, or the points and the count.
	FString RefusalCause(EForm Form, const TCHAR* What)
	{
		using S47NightShape::EPhase;
		if (S47NightShape::On())
		{
			const EPhase P = S47NightShape::Now();
			if (P == EPhase::Quiet || P == EPhase::Afterglow) return FString::Printf(TEXT("the night's shape is in %s"), S47NightShape::PhaseName(P));
			if (P == EPhase::Signs || P == EPhase::Journey)
				return FString::Printf(TEXT("the night's shape is in %s (%s)"), S47NightShape::PhaseName(P), Form == EForm::Break ? TEXT("signs only, and this one costs 2") : TEXT("signs only while the Peak's act is kept"));
		}
		if (S47NightTally::Busy()) return TEXT("another loud act is in progress");
		const S47LoudSlots::FNight& B = S47LoudSlots::Tonight();
		const S47NightBudget::FCost C = S47NightBudget::CostOf(S47LoudSlots::ESys::Glimpse, What);
		return FString::Printf(TEXT("the night's book: it costs %d, %d of %d spent, %d of %d acts"), C.Points, B.Spent, B.Budget, B.Used, S47NightShape::CapOf(B));
	}

	void Note(US47Main* M, const FString& Line)
	{
		FS47FreeformSession* F = M ? M->Freeform.Get() : nullptr;
		if (F && F->NightLog) F->NightLog->Note(S47NightPage::ClockText(F->Clock()) + TEXT(": ") + Line);
	}

	// The act is over: its line, its look gone.
	void End(US47Main* M, FAct& A, const TCHAR* Why)
	{
		if (A.Phase == EPhase::None) return;
		if (A.bShown) S47NightTally::End(S47LoudSlots::ESys::Glimpse, A.Form == EForm::Break ? KeyBreak : Key, Why);
		const double Seen = A.Gaze.bActive ? A.Gaze.Secs : 0.;
		if (A.Form == EForm::Break && A.bTurned)
		{
			const bool bInside = A.SeenFor >= 0;
			UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d did not turn, %s (seen %.1fs; %s)"), A.Night,
				bInside ? TEXT("held at the control room window") : TEXT("stood at the control room window unseen from inside"), Seen, Why);
			if (bInside && M) Note(M, TEXT("the light from the road did not stop at the gate. It came over the fence and stood outside the control room glass until it was looked at. Then it went out where it was."));
		}
		else if (A.bTurned)
		{
			UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d followed %.1f km, turned at the gate (seen %.1fs; %s)"), A.Night, A.Followed / 1000., Seen, Why);
			if (Seen >= S47Gaze::SeenSecs && M) Note(M, TEXT("a light came in behind the truck on the way back. It stopped over the gate, stood there, and went straight up."));
		}
		else
		{
			// N-40 (s47.night.GateLight): night 15's break taken at Begin is not spent by a drive lost before the light was ever shown (once shown it counted, and cost its loud-slot points): the window and the night are given back
			if (A.Form == EForm::Break && !A.bForced && !A.bShown && On() && S47SaroAnchors::Release(S47SaroAnchors::EAnchor::CtrlWindow, Run().Seed, A.Night))
			{
				Run().Done.Remove(A.Night);
				UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d never showed, lost, the window given back"), A.Night);
			}
			UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d %s after %.1f km (seen %.1fs; %s)"), A.Night, A.bShown ? TEXT("went up, the truck lost") : TEXT("never showed"), A.Followed / 1000., Seen, Why);
		}
		Clear(A);
	}

	void Show(FAct& A, const TCHAR* How)
	{
		if (A.bShown) return;
		A.bShown = true;
		A.Wait = 0;
		A.ShownAt = A.Age;
		const TCHAR* What = A.Form == EForm::Break ? KeyBreak : Key;
		if (!A.bForced) S47LoudSlots::Took(S47LoudSlots::ESys::Glimpse, A.Night, false, What);
		Run().Done.Add(A.Night);
		A.Gaze.Begin(Key, TEXT("light"), A.Form == EForm::Break ? TEXT("saro") : TEXT("road"), A.Night);
		UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, %s: shows (%s), %.0f m back, %.0f m to the side, %.0f m up%s"), A.Night, FormName(A.Form), How, A.Back, A.Side, A.Up,
			A.bForced ? TEXT(" (F10)") : TEXT(""));
	}

	// Night 15's way over: from where it is, over the gate, to the control room's Stage (road-local x, z; the scene's y).
	void BeginCross(FAct& A, const FString& Area)
	{
		const FVector2D Gate = GateRoad();
		A.CrossFrom = A.L;
		A.CrossMid = FVector(Gate.X, GroundY(Area, Gate.X, Gate.Y) + 45., Gate.Y);
		// (N-49: StandScene, the same for the night's own drive home and for F10)
		const FVector St = StandScene();
		A.Stage = FVector(St.X + S47Geo::SARO_IN_ROAD.X, St.Y, St.Z + S47Geo::SARO_IN_ROAD.Z);
	}

	void Begin(US47Main* M, EForm Form, int32 Seed, int32 Night, bool bForced, bool bDrive, const FVector2D& Truck, const FVector2D& Dir, const FString& Area, double RefY)
	{
		FAct& A = Act();
		Clear(A);
		A.Form = Form; A.Night = Night; A.bForced = bForced;
		Place(Seed, Night, A.Back, A.Side, A.Up);
		A.Hold = HoldSecs(Seed, Night);
		Build(M, A);
		if (bDrive)
		{
			const FVector2D T = TrailAt(Truck, Dir, A.Back, A.Side);
			A.L = FVector(T.X, RefY + A.Up, T.Y);
			A.Phase = EPhase::Follow;
			// (review: the window is taken now, so nothing else takes it on the way home and the gate finds it gone)
			if (Form == EForm::Break) S47SaroAnchors::Use(S47SaroAnchors::EAnchor::CtrlWindow, Seed, Night);
			UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, %s: the truck is on its way home, %.0f m from the gate; a light takes its place behind it%s"), Night, FormName(Form),
				FVector2D::Distance(Truck, GateRoad()), bForced ? TEXT(" (F10)") : TEXT(""));
		}
		else
		{
			// (F10 on foot: up the highway from the south, as if behind a truck coming home)
			const FVector2D Gate = GateRoad();
			A.L = FVector(0., GroundY(Area, 0., Gate.Y + 320.) + HaltUpM + 6., Gate.Y + 320.);
			A.HaltDir = FVector2D(0, -1);
			A.bTurned = true;
			if (Form == EForm::Break)
			{
				A.Phase = EPhase::Cross;
				BeginCross(A, Area);
				S47SaroAnchors::Use(S47SaroAnchors::EAnchor::CtrlWindow, Seed, Night);
			}
			else A.Phase = EPhase::Halt;
			Show(A, TEXT("F10, coming up the highway from the south"));
		}
	}

}

using namespace S47GateLightLocal;

bool S47GateLight::On() { return CvGateLight.GetValueOnGameThread() != 0; }
bool S47GateLight::GlassOn() { return CvGateGlass.GetValueOnGameThread() != 0; }

FVector S47GateLight::StandAt(bool bGlass, double SeatX, double StageX, double StageUp, double StageZ)
{
	if (bGlass) { const double Z = GlassZ - StandOutM; return FVector(SeatX, S47Legs::SaroFloorAt(SeatX, Z) + StandEyeM, Z); }
	return FVector(StageX, S47Legs::SaroFloorAt(StageX, StageZ) + StageUp, StageZ);
}

FVector S47GateLight::StandScene()
{
	const S47SaroAnchors::FAnchor& W = S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow);
	return StandAt(GlassOn(), W.SeatX, W.StageX, W.StageUp, W.StageZ);
}

const TCHAR* S47GateLight::FormName(EForm F)
{
	switch (F)
	{
	case EForm::Learn: return TEXT("learn");
	case EForm::Break: return TEXT("break");
	default: return TEXT("none");
	}
}

S47J::FObj S47GateLight::Save()
{
	if (!S47Crosstalk::NightCapsOn()) return S47J::FObj();
	const FRun& R = Run(); const FCapsIn& Ci = CapsIn();
	const bool bPend = Ci.bPending;
	const int32 Seed = bPend ? Ci.Seed : R.Seed;
	TArray<int32> Nights = (bPend ? Ci.Done : R.Done).Array();
	if ((!bPend && !R.bSeeded) || Nights.IsEmpty()) return S47J::FObj();
	Nights.Sort();
	TArray<double> D; for (const int32 N : Nights) D.Add(N);
	S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("seed"), Seed);
	TArray<TSharedPtr<FJsonValue>> A; for (const double V : D) A.Add(MakeShared<FJsonValueNumber>(V));
	O->SetArrayField(TEXT("done"), A);
	return O;
}
void S47GateLight::Load(const S47J::FObj& O)
{
	FCapsIn& Ci = CapsIn();
	Ci = FCapsIn();
	if (!S47Crosstalk::NightCapsOn() || !O.IsValid() || !S47J::Has(O, TEXT("done"))) return; // (an older save has none: as before)
	Ci.bPending = true; Ci.Seed = S47J::Int(O, TEXT("seed"));
	for (const double V : S47J::Nums(O, TEXT("done"))) if (V >= 1 && V <= 99) Ci.Done.Add(int32(V));
	Run().bSeeded = false; // (the next step takes the run up afresh, from this)
}

TArray<int32> S47GateLight::LearnNights(int32 Seed)
{
	int32 Pool[4] = { 9, 10, 11, 14 };
	for (int32 I = 3; I > 0; --I) Swap(Pool[I], Pool[int32(Mix(Seed, I, 0x47a7e001u) % uint32(I + 1))]);
	const int32 Count = U01(Seed, 0, 0x47a7e002u) < .5 ? 2 : 3;
	TArray<int32> Out;
	for (int32 I = 0; I < Count; ++I) Out.Add(Pool[I]);
	Out.Sort();
	if (Out[0] > LearnedBy) Out[0] = 9 + int32(Mix(Seed, 0, 0x47a7e003u) % 3u); // (two of four always hold one of 9-11; kept as a guard)
	Out.Sort();
	return Out;
}

S47GateLight::EForm S47GateLight::FormFor(int32 Seed, int32 Night)
{
	if (Night == BreakNight) return EForm::Break;
	if (Night < FirstNight || Night > LastLearnNight) return EForm::None;
	return LearnNights(Seed).Contains(Night) ? EForm::Learn : EForm::None;
}

bool S47GateLight::HourOpen(double NightHour) { return NightHour >= FromHour && NightHour < UntilHour; }

void S47GateLight::Place(int32 Seed, int32 Night, double& OutBack, double& OutSide, double& OutUp)
{
	OutBack = FMath::Lerp(BackMinM, BackMaxM, U01(Seed, Night, 0x47a7e011u));
	OutSide = FMath::Lerp(SideMinM, SideMaxM, U01(Seed, Night, 0x47a7e012u)) * (U01(Seed, Night, 0x47a7e013u) < .5 ? -1. : 1.);
	OutUp = FMath::Lerp(UpMinM, UpMaxM, U01(Seed, Night, 0x47a7e014u));
}

double S47GateLight::HoldSecs(int32 Seed, int32 Night) { return FMath::Lerp(HoldMinS, HoldMaxS, U01(Seed, Night, 0x47a7e021u)); }

FVector2D S47GateLight::GateRoad() { return FVector2D(GateSiteX + S47Geo::SARO_IN_ROAD.X, GateSiteZ + S47Geo::SARO_IN_ROAD.Z); }

FVector2D S47GateLight::TrailAt(const FVector2D& Truck, const FVector2D& Dir, double Back, double Side)
{
	const FVector2D D = Dir.GetSafeNormal();
	const FVector2D Right(-D.Y, D.X); // (x east, z south: facing north (0, -1), the right is east (1, 0))
	return Truck - D * Back + Right * Side;
}

const TCHAR* S47GateLight::WhyNot(const FAsk& A)
{
	if (!A.bOn) return TEXT("s47.night.GateLight 0");
	if (A.Form == EForm::None) return TEXT("not one of its nights");
	if (A.bDoneTonight) return TEXT("given tonight already");
	if (!HourOpen(A.NightHour)) return TEXT("not its hours (22:00 to 05:30)");
	if (!A.bDriving || A.Speed < MinSpeed) return TEXT("the truck is not being driven");
	if (A.GateM < StartFromM || A.GateM > StartToM) return TEXT("not on the way home (too near or too far from the gate)");
	if (A.ApproachFor < ApproachS) return TEXT("not yet driving toward the gate");
	if (A.bWeekCase) return TEXT("the week's case holds the night");
	if (A.bBigNight) return TEXT("the big night holds the night");
	if (A.bEventOn) return TEXT("an event is on the ground");
	if (A.Form == EForm::Break && !A.bWindowFree) return TEXT("the control room window was used tonight");
	return nullptr;
}

bool S47GateLight::StandOver(double SeenFor, double NightHour) { return (SeenFor >= 0 && SeenFor >= ShowS) || NightHour >= UntilHour; }

bool S47GateLight::IsKey(const FString& What) { return What == Key || What == KeyBreak; }

bool S47GateLight::CostFor(const FString& What, int32& OutPoints, int32& OutEarliest)
{
	if (What == KeyBreak) { OutPoints = 2; OutEarliest = BreakNight; return true; }
	if (What == Key) { OutPoints = 1; OutEarliest = FirstNight; return true; }
	return false;
}

const TCHAR* S47GateLight::PhaseNow() { return PhaseText(Act().Phase); }

bool S47GateLight::DevForce(US47Main* M, EForm Form, FString& OutWhy)
{
	if (!On()) { OutWhy = TEXT("s47.night.GateLight is 0"); return false; }
	if (!Live(M)) { OutWhy = TEXT("no Freeform game"); return false; }
	if (Form == EForm::None) { OutWhy = TEXT("no form"); return false; }
	Run().Forced = Form;
	UE_LOG(LogTemp, Display, TEXT("S47: gate light: F10 asks for the %s form now"), FormName(Form));
	return true;
}

void S47GateLight::StepFrame(US47Main* M, double Dt)
{
	FAct& A = Act();
	FRun& R = Run();
	FS47FreeformSession* F = Live(M);
	if (!On() || !F)
	{
		if (A.Phase != EPhase::None) End(M, A, !On() ? TEXT("s47.night.GateLight 0") : TEXT("not in play"));
		R.Forced = EForm::None;
		return;
	}
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	const double Clock = F->Clock();
	const int32 Seed = F->Seed(), Night = FS47FreeformSession::NightOf(Clock);
	const double NightHour = FS47Happenings::NightHour(Clock);
	if (!R.bSeeded || R.Seed != Seed)
	{
		if (A.Phase != EPhase::None) End(M, A, TEXT("another game (seed)"));
		R = FRun(); R.Seed = Seed; R.bSeeded = true;
		FCapsIn& Ci = CapsIn();
		if (Ci.bPending && Ci.Seed == Seed && S47Crosstalk::NightCapsOn()) { R.Done = Ci.Done; UE_LOG(LogTemp, Display, TEXT("S47: gate light: %d nights given kept over Continue"), R.Done.Num()); }
		Ci = FCapsIn();
	}
	// (a Continue, or a load: the clock went back; whatever stood is dropped)
	if (R.LastClock >= 0 && Clock < R.LastClock - 1.) { if (A.Phase != EPhase::None) End(M, A, TEXT("the clock went back (Continue)")); R.bLast = false; R.ApproachFor = 0; }
	R.LastClock = Clock;
	if (F->Held() || M->ModalOpen()) Dt = 0; // (a pause, a menu or a paper stops its clocks)

	const FString Area = M->Web->Area();
	const bool bDrive = Driving(M);
	const FS47DriveController* Dr = bDrive ? M->World->CabDrive() : nullptr;
	const FVector Here = Dr ? Dr->Pos : M->Player->Pos;
	const double RefY = Dr ? Dr->Pos.Y : M->Player->FloorY;
	double Rx = 0, Rz = 0;
	if (!S47OpenLand::RoadOf(Area, Here.X, Here.Z, Rx, Rz))
	{
		if (A.Phase != EPhase::None) End(M, A, TEXT("off the county's map"));
		R.bLast = false; R.ApproachFor = 0; R.Area = Area;
		return;
	}
	// (an area handed over: the scene's y is shared, but keep the light where it was against the truck if the ground's y moved)
	if (!R.Area.IsEmpty() && R.Area != Area && A.Phase != EPhase::None) A.L.Y += RefY - R.RefY;
	R.Area = Area; R.RefY = RefY;

	// ---- the way home: driven toward the gate (no jump: F10 and the trip's hand-overs are not driving) ----
	const FVector2D Truck(Rx, Rz), Gate = GateRoad();
	const double GateM = FVector2D::Distance(Truck, Gate);
	const double Speed = Dr ? FMath::Abs(Dr->Speed) : 0.;
	if (R.bLast && Dt > 0)
	{
		const FVector2D Step = Truck - R.Last;
		const double Moved = Step.Size();
		if (Moved > FMath::Max(60., Speed * Dt * 3. + 10.)) R.ApproachFor = 0; // (a jump)
		else
		{
			if (Moved > .05) R.Dir = (R.Dir + (Step / Moved - R.Dir) * FMath::Min(1., Dt * 1.5)).GetSafeNormal();
			if (bDrive && Speed >= MinSpeed && GateM < R.LastDist) R.ApproachFor += Dt;
			else R.ApproachFor = FMath::Max(0., R.ApproachFor - 2. * Dt);
			if (A.Phase == EPhase::Follow) A.Followed += Moved;
		}
	}
	else if (!bDrive) R.ApproachFor = 0;
	R.Last = Truck; R.bLast = true; R.LastDist = GateM;

	// ---- none up: may it begin ----
	if (A.Phase == EPhase::None)
	{
		if (R.Forced != EForm::None)
		{
			const EForm Fm = R.Forced;
			R.Forced = EForm::None;
			const bool bFollow = bDrive && GateM > TurnAtM * 1.5;
			Begin(M, Fm, Seed, Night, true, bFollow, Truck, R.Dir, Area, RefY);
		}
		else
		{
			if (Night < FirstNight || Night > BreakNight || !bDrive || !HourOpen(NightHour)) return; // (the cheap refusals first, nothing made)
			if (R.FormNight != Night) { R.FormNight = Night; R.FormTonight = FormFor(Seed, Night); }
			FAsk Ask;
			Ask.Form = R.FormTonight; Ask.bDoneTonight = R.Done.Contains(Night); Ask.NightHour = NightHour;
			Ask.bDriving = bDrive; Ask.Speed = Speed; Ask.GateM = GateM; Ask.ApproachFor = R.ApproachFor;
			if (Ask.Form == EForm::None || Ask.bDoneTonight || !HourOpen(NightHour) || !bDrive) return; // (the cheap refusals, quietly)
			Ask.bWeekCase = FS47WeekCase::WeekCaseNightHolds(M);
			Ask.bBigNight = F->Happenings && F->Happenings->BigOwns(Night);
			Ask.bEventOn = F->Happenings && F->Happenings->EventOn();
			Ask.bWindowFree = S47SaroAnchors::Free(S47SaroAnchors::EAnchor::CtrlWindow, Seed, Night);
			if (const TCHAR* Why = WhyNot(Ask))
			{
				// (said once a night, for the guards that hold a whole night: the case, the big night, the window)
				if ((Ask.bWeekCase || Ask.bBigNight || (Ask.Form == EForm::Break && !Ask.bWindowFree)) && R.GuardNight != Night)
				{
					R.GuardNight = Night;
					UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d (%s) yields: %s"), Night, FormName(Ask.Form), Why);
				}
				return;
			}
			const TCHAR* What = Ask.Form == EForm::Break ? KeyBreak : Key;
			if (!S47LoudSlots::May(S47LoudSlots::ESys::Glimpse, Night, NightHour, false, What))
			{
				if (R.RefusedNight != Night) { R.RefusedNight = Night; UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, on the way home, refused: %s (%s)"), Night, *RefusalCause(Ask.Form, What), *S47LoudSlots::Readout()); }
				return;
			}
			Begin(M, Ask.Form, Seed, Night, false, true, Truck, R.Dir, Area, RefY);
		}
		if (A.Phase == EPhase::None) return;
	}

	if (A.Night != Night) { End(M, A, TEXT("the night is over")); return; }
	A.Age += Dt;
	A.PhaseAge += Dt;
	const auto Go = [&A](EPhase P) { A.Phase = P; A.PhaseAge = 0; };

	switch (A.Phase)
	{
	case EPhase::Follow:
	{
		const FVector2D T = TrailAt(Truck, R.Dir, A.Back, A.Side);
		MoveToward(A.L, FVector(T.X, RefY + A.Up, T.Y), 2.5, 70., Dt);
		if (!A.bShown)
		{
			// takes its place only out of view (or after a while, coming up slowly)
			A.Wait += Dt;
			const double Off = S47Gaze::OffDeg(EyeThree(M->Player), FwdThree(M->Player), SceneOf(Area, A.L));
			if (Off < 0 || Off >= HiddenDeg) Show(A, TEXT("out of view"));
			else if (A.Wait >= ShowAnywayS) Show(A, TEXT("in view, coming up slowly"));
		}
		// lost: the truck stood long away from the gate, turned far off, or the night's hours are over
		A.StoppedFor = (bDrive && Speed >= 1.) ? 0. : A.StoppedFor + Dt;
		if (A.StoppedFor >= LostAfterS || GateM > StartToM + 1000. || NightHour >= UntilHour)
		{
			A.bLost = true; A.RiseV = 2;
			Go(EPhase::Rise);
			UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, the truck %s; it goes up"), A.Night, A.StoppedFor >= LostAfterS ? TEXT("stopped away from the gate") : TEXT("went the other way"));
			break;
		}
		const bool bAtGate = GateM <= TurnAtM || ((Area == TEXT("saro") || Area == TEXT("motel")) && S47OpenLand::InSaroCore(Rx, Rz) && GateM <= TurnAtM * 2.);
		if (bAtGate)
		{
			if (!A.bShown) Show(A, TEXT("at the gate"));
			A.bTurned = true;
			A.HaltDir = R.Dir.GetSafeNormal();
			if (A.Form == EForm::Break)
			{
				BeginCross(A, Area);
				Go(EPhase::Cross);
				UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, the truck at the gate; the light does not stop (%.1f km followed)"), A.Night, A.Followed / 1000.);
			}
			else
			{
				Go(EPhase::Halt);
				UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, the truck at the gate; the light stops over the road outside it (%.1f km followed)"), A.Night, A.Followed / 1000.);
			}
		}
		break;
	}
	case EPhase::Halt:
	{
		const FVector2D H = Gate - A.HaltDir * HaltOutM;
		const FVector T(H.X, GroundY(Area, H.X, H.Y) + HaltUpM, H.Y);
		MoveToward(A.L, T, 1.6, 32., Dt);
		if (FVector::Dist(A.L, T) < 4. || A.PhaseAge >= 20.) Go(EPhase::Hold);
		break;
	}
	case EPhase::Hold:
		if (A.PhaseAge >= A.Hold) { A.RiseV = 1.5; Go(EPhase::Rise); }
		break;
	case EPhase::Rise:
		A.RiseV += 5. * Dt;
		A.L.Y += A.RiseV * Dt;
		if (A.PhaseAge >= RiseS) { End(M, A, A.bLost ? TEXT("lost the truck") : TEXT("gone up")); return; }
		break;
	case EPhase::Cross:
	{
		if (A.Stage.IsZero()) BeginCross(A, Area);
		const double T = FMath::SmoothStep(0., 1., FMath::Clamp(A.PhaseAge / CrossS, 0., 1.));
		const double U = 1. - T;
		A.L = A.CrossFrom * (U * U) + A.CrossMid * (2. * U * T) + A.Stage * (T * T);
		if (A.PhaseAge >= CrossS) { Go(EPhase::Stand); UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, it stands outside the control room window, waiting to be seen from the desk"), A.Night); }
		break;
	}
	case EPhase::Stand:
	{
		A.L = A.Stage;
		bool bLeft = false;
		if (!(Area == TEXT("saro") || Area == TEXT("motel")) || (bDrive && GateM > 400.)) bLeft = true; // (driven away from SARO)
		if (A.SeenFor >= 0) A.SeenFor += Dt;
		if (StandOver(A.SeenFor, NightHour) || bLeft)
		{
			Go(EPhase::Out);
			UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, it goes out where it stands (%s)"), A.Night, A.SeenFor >= 0 ? TEXT("seen from the desk") : bLeft ? TEXT("the player drove away") : TEXT("dawn"));
		}
		break;
	}
	case EPhase::Out:
		if (A.PhaseAge >= OutS) { End(M, A, TEXT("gone out")); return; }
		break;
	default: break;
	}

	// ---- its level: up over 3 s once shown; the rise fades from 3 s, the going out over OutS ----
	double Level = A.bShown ? FMath::Clamp((A.Age - A.ShownAt) / 3., 0., 1.) : 0.;
	if (A.Phase == EPhase::Rise) Level *= FMath::Clamp(1. - (A.PhaseAge - 3.) / (RiseS - 3.), 0., 1.);
	if (A.Phase == EPhase::Out) Level *= FMath::Clamp(1. - A.PhaseAge / OutS, 0., 1.);
	A.Level = Level;
	Pose(M, A, Area);

	// ---- watched: the whole act (one gaze line), and from the desk on night 15 ----
	if (A.bShown && A.Gaze.bActive)
	{
		const FVector S = SceneOf(Area, A.L);
		const S47Gaze::FSight Sight = A.Level > .2 ? SightNow(M, S, 3.) : S47Gaze::FSight();
		A.Gaze.Tick(Dt, Sight);
		if (A.Level > .2 && A.Phase != EPhase::Rise && A.Phase != EPhase::Out)
		{
			const FVector Ue[1] = { S47Three::ToUE(S) };
			S47PhotoGaze::Stands(Key, A.Night, TArrayView<const FVector>(Ue, 1), 900. * 100., 150., TArrayView<UPrimitiveComponent* const>(), false);
		}
		if (A.Phase == EPhase::Stand && A.SeenFor < 0 && Area == TEXT("saro"))
		{
			const bool bDesk = S47SaroAnchors::OnSeat(S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow), M->Player->Pos.X, M->Player->Pos.Z) && !bDrive;
			const double Within = Sight.SeenWithin > 0 ? Sight.SeenWithin : S47Gaze::SeenDeg;
			if (bDesk && Sight.bClear && Sight.OffDeg >= 0 && Sight.OffDeg <= Within) A.InsideSecs += FMath::Min(Dt, S47Gaze::MaxStep);
			if (A.InsideSecs >= S47Gaze::SeenSecs)
			{
				A.SeenFor = 0;
				UE_LOG(LogTemp, Display, TEXT("S47: gate light: night %d, seen from the control room desk (%.1fs); it stands %.0f s more"), A.Night, A.InsideSecs, ShowS);
			}
		}
	}
}

bool S47GateLight::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s gate light: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };

	// 1. the nights: two or three of 9, 10, 11 and 14, at least one by 11; never 12 or 13; 15 breaks; nothing else
	{
		bool bNights = true, bTwoThree = true, bEarly = true, bNever = true, bOthers = true;
		int32 Twos = 0, Threes = 0;
		FString Bad;
		for (int32 Sd = 1; Sd <= 400; ++Sd)
		{
			const int32 Seed = Sd * 7919 + 13;
			const TArray<int32> N = LearnNights(Seed);
			bTwoThree &= N.Num() == 2 || N.Num() == 3;
			(N.Num() == 2 ? Twos : Threes)++;
			for (int32 X : N) bNights &= X == 9 || X == 10 || X == 11 || X == 14;
			bEarly &= N.Num() > 0 && N[0] <= LearnedBy;
			bNever &= FormFor(Seed, 12) == EForm::None && FormFor(Seed, 13) == EForm::None;
			bOthers &= FormFor(Seed, 15) == EForm::Break && FormFor(Seed, 8) == EForm::None && FormFor(Seed, 16) == EForm::None && FormFor(Seed, 4) == EForm::None;
			int32 Learn = 0;
			for (int32 Nt = 1; Nt <= 30; ++Nt) Learn += FormFor(Seed, Nt) == EForm::Learn ? 1 : 0;
			bTwoThree &= Learn == N.Num();
			if ((!bNights || !bEarly) && Bad.IsEmpty()) Bad = FString::Printf(TEXT(" (seed %d)"), Seed);
		}
		Check(bNights && bTwoThree && bEarly && Twos > 0 && Threes > 0, FString::Printf(TEXT("learning nights are two or three of 9, 10, 11, 14, one no later than 11 (400 seeds: %d with two, %d with three)%s"), Twos, Threes, *Bad));
		Check(bNever && bOthers, TEXT("never on 12 (the week's case) or 13 (the big night); night 15 is the break; nothing before 9 or after 15"));
		Check(LearnNights(4242) == LearnNights(4242), TEXT("the same seed gives the same nights (Continue)"));
	}
	// 2. the hours and the guards
	{
		FAsk Ok; Ok.Form = EForm::Learn;
		const auto With = [&Ok](TFunctionRef<void(FAsk&)> Fn) { FAsk X = Ok; Fn(X); return WhyNot(X) != nullptr; };
		const bool bBase = WhyNot(Ok) == nullptr;
		const bool bHours = !HourOpen(21.99) && HourOpen(22.) && HourOpen(26.5) && !HourOpen(29.5) && With([](FAsk& X) { X.NightHour = 21.5; });
		const bool bGuards = With([](FAsk& X) { X.bOn = false; }) && With([](FAsk& X) { X.Form = EForm::None; }) && With([](FAsk& X) { X.bDoneTonight = true; })
			&& With([](FAsk& X) { X.bDriving = false; }) && With([](FAsk& X) { X.Speed = 2; }) && With([](FAsk& X) { X.GateM = 200; }) && With([](FAsk& X) { X.GateM = 9000; })
			&& With([](FAsk& X) { X.ApproachFor = 1; }) && With([](FAsk& X) { X.bWeekCase = true; }) && With([](FAsk& X) { X.bBigNight = true; }) && With([](FAsk& X) { X.bEventOn = true; });
		const bool bWindow = !With([](FAsk& X) { X.bWindowFree = false; }) && With([](FAsk& X) { X.Form = EForm::Break; X.bWindowFree = false; });
		Check(bBase && bHours, TEXT("from 22:00 to 05:30 only (never before 22:00)"));
		Check(bGuards, TEXT("waits for the player: only on the drive home (driven, toward the gate from 450 m to 4 km out, not a jump), not with the week's case, the big night or an event on the ground, once a night"));
		Check(bWindow, TEXT("night 15 needs saro:ctrl_window free tonight; the learning nights do not"));
		// N-40: a break lost on the way (a 45 s stop) gives the window and the night back: Begin takes it, the lost End releases it, a new Begin is allowed ("did not turn")
		{
			using S47SaroAnchors::EAnchor;
			const int32 Sd = 90412, Nt = 15;
			const S47J::FObj AnchorsWas = S47SaroAnchors::Save(); // (the global anchor table is put back after)
			S47SaroAnchors::Use(EAnchor::CtrlWindow, Sd, Nt);
			const bool bTaken = !S47SaroAnchors::Free(EAnchor::CtrlWindow, Sd, Nt);
			const bool bWrongNight = !S47SaroAnchors::Release(EAnchor::CtrlWindow, Sd, Nt + 1);
			const bool bGiven = S47SaroAnchors::Release(EAnchor::CtrlWindow, Sd, Nt) && S47SaroAnchors::Free(EAnchor::CtrlWindow, Sd, Nt);
			FAsk Again = Ok; Again.Form = EForm::Break; Again.bWindowFree = S47SaroAnchors::Free(EAnchor::CtrlWindow, Sd, Nt); Again.bDoneTonight = false;
			Check(bTaken && bWrongNight && bGiven && WhyNot(Again) == nullptr, TEXT("N-40: night 15's break lost before the light was shown gives saro:ctrl_window and the night back, so it can start once more"));
			S47SaroAnchors::Load(AnchorsWas);
		}
		// N-48 (s47.save.NightCaps): the nights given survive a Continue; a save without the key loads as it was
		{
			const FRun RunWas = Run(); const FCapsIn CapsWas = CapsIn();
			Run() = FRun(); CapsIn() = FCapsIn();
			const bool bNone = !Save().IsValid();
			Run().Seed = 4242; Run().bSeeded = true; Run().Done.Add(11); Run().Done.Add(15);
			const S47J::FObj Kept = Save();
			Run() = FRun(); CapsIn() = FCapsIn();
			Load(Kept);
			const bool bPend = CapsIn().bPending && CapsIn().Seed == 4242 && CapsIn().Done.Contains(11) && CapsIn().Done.Contains(15) && !Run().bSeeded;
			const S47J::FObj Again = Save(); // (before the run is taken up, the load is saved as it came)
			Load(S47J::FObj());
			const bool bOld = !CapsIn().bPending;
			Check(bNone && Kept.IsValid() && bPend && Again.IsValid() && S47J::Nums(Again, TEXT("done")).Num() == 2 && bOld, TEXT("N-48: night 11 and 15 given in the gate light's run are saved and loaded again; a save without the key changes nothing"));
			Run() = RunWas; CapsIn() = CapsWas;
		}
	}
	// 3. its place behind the truck, and its stand at the gate
	{
		bool bPlace = true, bHold = true, bTrail = true;
		for (int32 Nt = 9; Nt <= 15; ++Nt)
			for (int32 Sd = 1; Sd <= 50; ++Sd)
			{
				double B = 0, S = 0, U = 0;
				Place(Sd * 31, Nt, B, S, U);
				bPlace &= B >= BackMinM && B <= BackMaxM && FMath::Abs(S) >= SideMinM && FMath::Abs(S) <= SideMaxM && U >= UpMinM && U <= UpMaxM;
				const double H = HoldSecs(Sd * 31, Nt);
				bHold &= H >= HoldMinS && H <= HoldMaxS;
				// behind the truck: the trail point is Back along -Dir and Side across, 150 to 250 m (flat) plus the side
				const FVector2D Truck(10, -1200), Dir = FVector2D(.2, -1).GetSafeNormal();
				const FVector2D T = TrailAt(Truck, Dir, B, S);
				const double Along = FVector2D::DotProduct(T - Truck, Dir), Across = FVector2D::CrossProduct(Dir, T - Truck);
				bTrail &= FMath::IsNearlyEqual(Along, -B, 1e-6) && FMath::IsNearlyEqual(FMath::Abs(Across), FMath::Abs(S), 1e-6);
			}
		// facing north the right is east
		const FVector2D R = TrailAt(FVector2D::ZeroVector, FVector2D(0, -1), 0, 10);
		Check(bPlace && bTrail && R.X > 9.9 && FMath::Abs(R.Y) < 1e-6, TEXT("its place is 150-250 m behind the truck, 35-70 m to one side, 35-55 m up (in the side window and the mirrors)"));
		Check(bHold, TEXT("at the gate it stands 3 to 5 s before it goes up"));
	}
	// 4. the gate is on the truck's way in, beside the visitors' lot
	{
		const FVector2D G = GateRoad();
		const bool bLot = GateSiteX >= -20 && GateSiteX <= -7 && GateSiteZ >= 18 && GateSiteZ <= 30;
		Check(bLot && S47OpenLand::InSaroCore(G.X, G.Y, 30.), FString::Printf(TEXT("the gate is SARO's service road mouth by the lot (road %.1f, %.1f), on SARO's ground"), G.X, G.Y));
	}
	// 5. night 15's stand: until seen from the desk and ShowS more, or dawn
	{
		Check(!StandOver(-1, 24.) && !StandOver(1., 25.) && StandOver(ShowS, 25.) && StandOver(-1, UntilHour) && !StandOver(-1, 28.9),
			TEXT("night 15 stands at the window until seen from the desk (then 3 s and out) or until 05:30 unseen"));
	}
	// 5b. N-49: night 15 stands outside the north glass, at the desk's eye height, in the middle of the desk's view (the old Stage kept for 0)
	{
		const S47SaroAnchors::FAnchor& W = S47SaroAnchors::Get(S47SaroAnchors::EAnchor::CtrlWindow);
		const FVector Eye(W.SeatX, S47Legs::SaroFloorAt(W.SeatX, W.SeatZ) + StandEyeM, W.SeatZ);
		const FVector G = StandAt(true, W.SeatX, W.StageX, W.StageUp, W.StageZ);
		const FVector D = G - Eye;
		const double Flat = FVector2D(D.X, D.Z).Size();
		const double YawOff = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(D.X), -D.Z)), Pitch = FMath::RadiansToDegrees(FMath::Atan2(D.Y, Flat));
		const bool bOutside = G.Z < GlassZ - 1. && D.Z < 0, bNear = Flat >= 4. && Flat <= 15.;
		Check(bOutside && bNear && YawOff <= 3. && FMath::Abs(Pitch) <= 3.,
			FString::Printf(TEXT("N-49: night 15 stands %.1f m out from the desk's eye, %.1f m beyond the north glass, %.1f deg off the desk's view, %.1f deg up or down (in the middle of the window)"), Flat, GlassZ - G.Z, YawOff, Pitch));
		const FVector Old = StandAt(false, W.SeatX, W.StageX, W.StageUp, W.StageZ);
		Check(FVector::Dist(Old, FVector(W.StageX, S47Legs::SaroFloorAt(W.StageX, W.StageZ) + W.StageUp, W.StageZ)) < 1e-6,
			TEXT("N-49: s47.night.GateLightGlass 0 stands at saro:ctrl_window's Stage over the dishes, as before"));
		IConsoleVariable* Cg = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.night.GateLightGlass"));
		Check(Cg && FCString::Atoi(*Cg->GetDefaultValue()) == 1, TEXT("N-49: s47.night.GateLightGlass is there, 1 by default"));
	}
	// 6b. the night's shape lets both keys through on the way home (Home), whatever the Peak was, and they never make the night a chase
	{
		using S47NightShape::EPhase;
		S47NightShape::FCtx Cx; // (bChase false: the Peak's act was not a chase)
		const auto Lets = [&Cx](EPhase P, const TCHAR* What) { return S47NightShape::Permits(true, P, S47LoudSlots::ESys::Glimpse, What, false, Cx); };
		const bool bHome = Lets(EPhase::Home, Key) && Lets(EPhase::Home, KeyBreak);
		const bool bPeak = Lets(EPhase::Peak, Key) && Lets(EPhase::Peak, KeyBreak);
		const bool bQuiet = !Lets(EPhase::Quiet, Key) && !Lets(EPhase::Afterglow, KeyBreak);
		const bool bOthers = !Lets(EPhase::Home, TEXT("town:gas_forecourt")) && !Lets(EPhase::Home, TEXT("night:gate_light_other"));
		Check(bHome && bPeak && bQuiet && bOthers && S47NightShape::Chase(S47LoudSlots::ESys::Glimpse, Key) && IsKey(KeyBreak) && !IsKey(TEXT("night:gate_light")),
			FString::Printf(TEXT("the night's shape lets %s and %s through in Home (and the Peak), not in Quiet or the Afterglow; no other glimpse in Home"), Key, KeyBreak));
	}
	// 6. its cost in the night's book: 1 far off, 2 over SARO
	{
		int32 P = 0, E = 0, P2 = 0, E2 = 0, P3 = 0, E3 = 0;
		const bool bA = CostFor(Key, P, E), bB = CostFor(KeyBreak, P2, E2), bC = CostFor(TEXT("town:gas_forecourt"), P3, E3);
		Check(bA && bB && !bC && P == 1 && E == FirstNight && P2 == 2 && E2 == BreakNight, TEXT("it costs 1 point on the way home and 2 the night it comes over SARO"));
	}
	return bOk;
}
