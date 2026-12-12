// ANCHOR-ACTS-20261204: the station's and the road's anchors' own acts (S47AnchorActs.h).
#include "S47AnchorActs.h"
#include "S47ArrayShot.h"
#include "S47Audio.h"
#include "S47Drive.h"
#include "S47FarmAnchors.h"
#include "S47FieldRadio.h"
#include "S47Figures.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hide.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTally.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47RoadAnchors.h"
#include "S47SaroAnchors.h"
#include "S47Three.h"
#include "S47TownAnchors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WindowWarn.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <limits>

namespace S47AnchorActsLocal
{
	using namespace S47AnchorActs;
	using SA = S47SaroAnchors::EAnchor;
	using RA = S47RoadAnchors::EAnchor;

	// ANKERPUNKTER 3.1 and 3.3, the anchors that had no act; NETTENE's nights. Seats and Stages are the anchors' own.
	const FDef Defs[] = {
		{ EAct::Handprint, TEXT("saro:ctrl_glass_high"), TEXT("saro:ctrl_glass_high"), false, int32(SA::CtrlGlassHigh),
			{ 14, 0, 0 }, 29.5, 32, 20, 4, 6, 1, false, false, -1,
			TEXT("14 the handprint high on the control room's glass in the morning") },
		{ EAct::MarkInSky, TEXT("saro:roof_west"), TEXT("saro:roof_west"), false, int32(SA::RoofWest),
			{ 2, 13, 0 }, 22, 27, 20, 3, 5, 1, false, false, -1,
			TEXT("2 second 0 and the column; 13 the mark in the sky: three lights and the fourth that falls") },
		{ EAct::CrabCross, TEXT("saro:archive_window"), TEXT("saro:archive_window"), false, int32(SA::ArchiveWindow),
			{ 23, 0, 0 }, 25, 28, 20, 3, 4, 2, true, false, 0,
			TEXT("23 the crab: its legs at the edge of the light") },
		{ EAct::DoorStand, TEXT("saro:desk_hide"), TEXT("saro:desk_hide"), false, int32(SA::DeskHide),
			{ 17, 21, 25 }, 23, 28, 20, 1.5, 1.2, 3, true, true, 0,
			TEXT("weeks 3-4: hidden under the desk, the tall one in the doorway") },
		{ EAct::NookPass, TEXT("saro:records_nook"), TEXT("saro:records_nook"), false, int32(SA::RecordsNook),
			{ 18, 22, 26 }, 23, 28, 20, 1.5, 2.5, 3, true, true, 0,
			TEXT("weeks 3-4: hidden behind the card index, the tall one passing the way in") },
		{ EAct::WorkLamp, TEXT("saro:array_gap"), TEXT("saro:array_gap"), false, int32(SA::ArrayGap),
			{ 16, 26, 0 }, 22, 27, 20, 3, .8, 2, true, false, 0,
			TEXT("16 the work lamp flickering under the antenna; 26 the dish that stands wrong") },
		{ EAct::Handset, TEXT("saro:phone_hall"), TEXT("saro:phone_hall"), false, int32(SA::PhoneHall),
			{ 19, 27, 0 }, 27, 28.5, 20, 2, 1.5, 1, false, false, -1,
			TEXT("19 the phone at 03:10; 27 the handset in the dark and the hum") },
		{ EAct::GlowBehind, TEXT("road:windmill_view"), TEXT("road:windmill_view"), true, int32(RA::WindmillView),
			{ 2, 6, 0 }, 22, 27, 20, 4, 4, 1, false, false, -1,
			TEXT("2 the windmill; 6 the windmill black against the glow, its blades stiff") },
		{ EAct::WagonSearch, TEXT("road:wagon23"), TEXT("road:wagon23"), true, int32(RA::Wagon23),
			{ 25, 0, 0 }, 23, 27, 20, 3, 3, 1, false, false, -1,
			TEXT("25 the light searching round the wagon") },
		{ EAct::WagonLights, TEXT("road:wagon23"), TEXT("road:wagon23:lights"), true, int32(RA::Wagon23),
			{ 29, 0, 0 }, 23, 28, 20, 2, 1, 2, true, false, 0,
			TEXT("29 the headlights on the wagon light by themselves, the tall one walks out of the dark") },
		{ EAct::LightRises, TEXT("road:mesa_notch"), TEXT("road:mesa_notch"), true, int32(RA::MesaNotch),
			{ 10, 0, 0 }, 22, 26, 20, 3, 5, 1, false, false, -1,
			TEXT("10 the light that holds in front of the mesa") },
		{ EAct::RiseFigure, TEXT("road:cairn_rise"), TEXT("road:cairn_rise"), true, int32(RA::CairnRise),
			{ 28, 0, 0 }, 26, 29, 20, 2, 1.5, 2, true, false, 0,
			TEXT("28 the tall pale one on the rise, nearer than ever, turned away") },
	};
	static_assert(UE_ARRAY_COUNT(Defs) == int32(EAct::Num), "one row per act, in order");

	// (N-41) Hid: the times the tall one has stood at each hide for the player (the desk, the nook), this game's
	// (N-60) South: the night the pale one stood south of the cairn in this game (0: not yet; once a game)
	struct FUse { int32 Seed = 0; int32 Night[int32(EAct::Num)] = {}; int32 Hid[HideSlots] = {}; int32 South = 0; };
	FUse& Uses() { static FUse U; return U; }
	bool& TestOffFlag() { static bool b = false; return b; }
	bool& PrimeFlag() { static bool b = false; return b; } // (N-41, s47.hide.CheckedPrime: the next hide act counts as the second)

	TAutoConsoleVariable<int32> CvChecked(TEXT("s47.hide.Checked"), 1,
		TEXT("N-41: 1 the second time (and after) the tall one stands at the same hide (saro:desk_hide, saro:records_nook), it comes 1.2 m into the room toward it, lowers itself and stands 2 s facing it, then goes; 0 it stays in the way in as before."));
	FAutoConsoleCommand CmdCheckedPrime(TEXT("s47.hide.CheckedPrime"),
		TEXT("N-41 (testing): the next hide act (desk or nook) counts as the second time at that hide, so s47.hide.Checked shows on it."),
		FConsoleCommandDelegate::CreateLambda([] { PrimeFlag() = true; UE_LOG(LogTemp, Display, TEXT("S47: anchor hides: the next hide act counts as the second time (s47.hide.CheckedPrime)")); }));

	constexpr double HideFigureScale = 1.06; // the tall one at the hides (Build), its fold read against it (Pose)
	constexpr double CheckLean = .26;        // radians forward while lowered (with the fold, its head CheckLowM down)
	constexpr double FigureTop = 2.29;       // Figure's head top over its feet, before its scale
	// Its height's fold at Low (0 to 1): with the lean, the head CheckLowM lower at 1, the feet where they stand.
	double FoldAt(double Low)
	{
		const double Full = (1. - CheckLowM / (FigureTop * HideFigureScale)) / FMath::Cos(CheckLean);
		return 1. - (1. - Full) * FMath::Clamp(Low, 0., 1.);
	}

	enum class EPhase : uint8 { None, Pending, Shown, Checks, Going };
	struct FAct
	{
		EAct Kind = EAct::Handprint;
		EPhase Phase = EPhase::None;
		int32 Night = 0;
		double Age = 0, OnSeatFor = 0, GoAge = 0, Walk = 0, HissIn = 0, Swing = 0;
		double OffSeatFor = 0;              // (review: the Seat's edge debounced, DebounceS)
		FVector Hook = FVector(0, 0, 0); // the handset's hook, from the Stage (on the real phone's foot when it was found)
		FS47Obj RealPhone; bool bRealHidden = false; // (review: the records room's own wall phone, hidden while its stand-in hangs)
		FVector Stage = FVector::ZeroVector, Seat = FVector::ZeroVector, Ground = FVector::ZeroVector;
		FVector Drawn = FVector::ZeroVector; // where its body or light is now
		S47TownAnchors::FWait W;
		S47Gaze::FWatcher Gaze;
		TUniquePtr<FS47Group> G;
		TArray<FS47Node*> Parts;            // lights, legs, the handset's swing
		TArray<UMaterialInstanceDynamic*> Glows;
		TWeakObjectPtr<UPointLightComponent> Lamp, Rim;
		FS47Node* Body = nullptr;
		bool bChecks = false;               // (N-41) this time it comes in to check the hide
		int32 CheckTimes = 0;               // the time at this hide this is (2: the second)
		double CheckAge = 0, CheckInM = 0, StepIn = 0, Low = 0;
	};
	FAct& Act() { static FAct A; return A; }
	// N-53: the inspector's car by wagon 23 (s47.anchor.InspectorCar), its parts and where it stands (the scene's terms)
	TAutoConsoleVariable<int32> CvInspectorCar(TEXT("s47.anchor.InspectorCar"), 1,
		TEXT("N-53: 1 the inspector's car stands by wagon 23 from the moment the light searching round it shows on night 25 (door open, cab lit, its radio on, nobody there; the light circles both), and stays there shut, dark and silent on nights 26-28, his notebook open by the door; 0 none of it, as before."));
	struct FCar
	{
		TWeakObjectPtr<AS47Web> Web;
		TWeakObjectPtr<UStaticMeshComponent> Body, Door, Paper;
		TWeakObjectPtr<UTextRenderComponent> His, Other;
		TWeakObjectPtr<UPointLightComponent> Cabin;
		FString Area;
		FVector At = FVector::ZeroVector, Note = FVector::ZeroVector;
		double Heading = 0, PlaceIn = 0, VoiceIn = 0;
		bool bPlaced = false, bGround = false, bShown = false, bRadio = false, bOpenPosed = false, bRects = false;
		int32 SaidNight = 0;
		uint32 Parts = 0;                   // (review) the parts shown now: shown again whenever the mask changes (25 into 26 on the road)
	};
	FCar& Car() { static FCar C; return C; }
	struct FSession
	{
		bool bSaid[int32(EAct::Num)] = {};
		int32 RefusedNight[int32(EAct::Num)] = {};
		double SeatFor[int32(EAct::Num)] = {}; // (review: on the Seat this long, all its rules met, before it is built)
		double IndoorsAt = -1e9; bool bIndoors = false;
	};
	FSession& Session() { static FSession S; return S; }

	double HourOf(double Clock) { return FMath::Fmod(FMath::Max(0., Clock), 86400.) / 3600.; }
	FS47FreeformSession* Live(US47Main* M)
	{
		return M && M->IsFreeform() && M->Freeform.IsValid() && M->Freeform->Active() && M->Web && M->Web->IsLoaded() && M->Player ? M->Freeform.Get() : nullptr;
	}
	bool Driving(US47Main* M) { return M && M->World && M->World->bDriving && M->World->CabDrive(); }
	bool AtSaro(US47Main* M) { return M->Web->Area() == TEXT("saro") && !Driving(M); }

	// The anchor as placed (its table or its marks): Seat and Stage in the anchor's own terms (SARO's scene, or road-local).
	struct FPlace { double SeatX = 0, SeatZ = 0, SeatM = 0, StageX = 0, StageUp = 0, StageZ = 0; bool bFromMarks = false, bLiveStage = false, bStageFromMarks = false; double LiveY = 0; };
	FPlace PlaceOf(const FDef& D)
	{
		FPlace P;
		if (D.bRoad)
		{
			const S47RoadAnchors::FAnchor& A = S47RoadAnchors::Get(RA(D.Anchor));
			P.SeatX = A.SeatX; P.SeatZ = A.SeatZ; P.SeatM = A.SeatM; P.StageX = A.StageX; P.StageUp = A.StageUp; P.StageZ = A.StageZ; P.bFromMarks = A.bFromMarks;
		}
		else
		{
			const S47SaroAnchors::FAnchor& A = S47SaroAnchors::Get(SA(D.Anchor));
			P.bLiveStage = A.bLiveStage; P.bStageFromMarks = A.bStageFromMarks; P.LiveY = A.LiveStageY;
			P.SeatX = A.SeatX; P.SeatZ = A.SeatZ; P.SeatM = A.SeatM; P.StageX = A.StageX; P.StageUp = A.StageUp; P.StageZ = A.StageZ; P.bFromMarks = A.bFromMarks;
		}
		if (D.Up >= 0) P.StageUp = D.Up;
		return P;
	}
	// The player in the anchor's terms: SARO's scene (on foot at the station), or road-local (the truck's place while driving).
	bool PlayerAt(US47Main* M, const FDef& D, double& X, double& Z)
	{
		if (!D.bRoad)
		{
			if (!AtSaro(M)) return false;
			X = M->Player->Pos.X; Z = M->Player->Pos.Z;
			return true;
		}
		const FS47DriveController* Dr = Driving(M) ? M->World->CabDrive() : nullptr;
		const FVector P = Dr ? Dr->Pos : M->Player->Pos;
		return S47OpenLand::RoadOf(M->Web->Area(), P.X, P.Z, X, Z) && FMath::Abs(X) < S47RoadAnchors::HwyHalfM;
	}
	FVector SceneOf(US47Main* M, const FDef& D, double X, double Z)
	{
		return D.bRoad ? S47OpenLand::FromRoad(M->Web->Area(), X, Z) : FVector(X, 0, Z);
	}
	bool IndoorsNow(US47Main* M)
	{
		FSession& S = Session();
		const double Now = FPlatformTime::Seconds();
		if (Now - S.IndoorsAt >= 1.) { S.IndoorsAt = Now; S.bIndoors = FS47FieldRadio::InSaroBuilding(M) || S47FarmAnchors::PlayerIndoors(M); }
		return S.bIndoors;
	}
	bool Hidden(US47Main* M) { return M->Freeform && M->Freeform->Hide && M->Freeform->Hide->Hidden(); }
	// The player where the act wants them: on the Seat (Grow more, once it has shown), indoors or out as the Seat is, hidden for a hide.
	bool OnItsSeat(US47Main* M, const FDef& D, double Grow)
	{
		double X = 0, Z = 0;
		if (!PlayerAt(M, D, X, Z)) return false;
		const FPlace P = PlaceOf(D);
		const double Off = FVector2D::Distance(FVector2D(X, Z), FVector2D(P.SeatX, P.SeatZ));
		if (D.bHide) return Grow > 0 ? true : Hidden(M) && Off <= P.SeatM + HideNearM; // (a hidden player's place is the hide's own)
		if (Off > P.SeatM + Grow) return false;
		if (D.bRoad) return !FS47FieldRadio::InSaroBuilding(M);
		double SeeMin = 0, SeeMax = 0; int32 Rest = 0; bool bIn = false;
		AnchorNumbers(D, SeeMin, SeeMax, Rest, bIn);
		if (IndoorsNow(M) != bIn) return false;
		if (D.Act == EAct::Handprint && !FS47ArrayShot::InControlRoom(M->Player->Pos)) return false;
		if (D.Act == EAct::MarkInSky && !M->Player->OnRoof()) return false; // (review: on the roof itself, not in the yard under it)
		return true;
	}
	bool FarEnough(US47Main* M, const FDef& D)
	{
		double X = 0, Z = 0;
		if (!PlayerAt(M, D, X, Z)) return false;
		double SeeMin = 0, SeeMax = 0; int32 Rest = 0; bool bIn = false;
		AnchorNumbers(D, SeeMin, SeeMax, Rest, bIn);
		const FPlace P = PlaceOf(D);
		return FVector2D::Distance(FVector2D(X, Z), FVector2D(P.StageX, P.StageZ)) >= SeeMin;
	}

	// The height of what is under (X, Z) in the area shown: a trace straight down, the first visible part (as the town's).
	double GroundAt(US47Main* M, double X, double Z, double FromY, double FallbackY, bool& bHit)
	{
		bHit = false;
		UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
		if (!World) return FallbackY;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AnchorActGround), true);
		if (M->Player) Q.AddIgnoredActor(M->Player);
		const FVector From = S47Three::ToUE(FVector(X, FromY, Z)), To = S47Three::ToUE(FVector(X, FromY - 200., Z));
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return FallbackY;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C || (C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C))) { bHit = true; return S47Three::ToThree(Hit.ImpactPoint).Y; }
			Q.AddIgnoredComponent(C);
		}
		return FallbackY;
	}
	// The Stage in the scene: indoors over the player's own floor; SARO's yard and array over its ground (US47Night::SaroFloorAt); the
	// road's over the land traced from high. Ground: what is under it.
	bool StagePoint(US47Main* M, const FDef& D, FVector& Out, FVector& OutGround, bool* bOutFound = nullptr)
	{
		if (!M || !M->Web || !M->Player) return false;
		const FPlace P = PlaceOf(D);
		double SeeMin = 0, SeeMax = 0; int32 Rest = 0; bool bIn = false;
		AnchorNumbers(D, SeeMin, SeeMax, Rest, bIn);
		const FVector S = SceneOf(M, D, P.StageX, P.StageZ);
		bool bFound = true;
		double Y = M->Player->FloorY;
		const bool bIndoorStage = !D.bRoad && bIn && D.Act != EAct::CrabCross;
		if (D.bRoad) Y = GroundAt(M, S.X, S.Z, M->Player->FloorY + 150., M->Player->FloorY, bFound);
		else if (!bIndoorStage) Y = US47Night::SaroFloorAt(M->Web, S.X, S.Z);
		double Z = S.Z;
		// the print on the glass's outer face (the table's Stage is the peek spot outside it), its height over the room's floor
		if (D.Act == EAct::Handprint && P.bLiveStage)
			Z += FS47WindowWarn::GlassZ - .05 - S47SaroAnchors::Def(SA::CtrlGlassHigh).StageZ;
		else if (D.Act == EAct::Handprint && !P.bStageFromMarks) Z = FS47WindowWarn::GlassZ - .05;
		OutGround = FVector(S.X, Y, Z);
		// Keep ground-bound acts on their support and the print at pane height.
		const bool bAbsolute = P.bLiveStage && D.Up < 0 && D.Act != EAct::Handprint;
		Out = FVector(S.X, bAbsolute ? P.LiveY : Y + P.StageUp, Z);
		if (bOutFound) *bOutFound = bFound;
		return true;
	}

	// ---- the pieces, made in code (FS47Group: the engine's basic shapes, the web world's unlit masters) ----
	UMaterialInstanceDynamic* Glow(FS47Group& G, const FLinearColor& C)
	{
		UMaterialInstanceDynamic* Mi = G.Basic(C, TEXT("M_WebGlow"));
		if (Mi) Mi->SetScalarParameterValue(TEXT("Brightness"), 0.f);
		return Mi;
	}
	// A tall one, built facing -z from the feet (as the town's): long legs, a narrow body, long arms, a small head; two glints (bEyes).
	// (N-60) OutHead: the neck, head and glints on their own node at the neck's foot, so the head can turn (null: as before).
	FS47Node* Figure(FS47Group& G, FAct& A, double Scale, const FLinearColor& Skin, bool bEyes, FS47Node** OutHead = nullptr)
	{
		UMaterialInstanceDynamic* Body = G.Basic(Skin);
		FS47Node* B = G.Group(&G.Root(), FVector::ZeroVector, FVector::ZeroVector, FVector(Scale));
		for (int32 K = 0; K < 2; ++K)
		{
			const double Sd = K ? 1 : -1;
			G.Box(B, .11, 1.1, .12, Body, FVector(Sd * .09, .55, 0));
			G.Box(B, .07, .95, .08, Body, FVector(Sd * .25, 1.32, .02), FVector(0, 0, Sd * .06));
		}
		G.Capsule(B, .16, .55, Body, FVector(0, 1.45, 0));
		const FVector Neck = OutHead ? FVector(0, 1.89, 0) : FVector::ZeroVector;
		FS47Node* H = OutHead ? G.Group(B, Neck) : B;
		if (OutHead) *OutHead = H;
		G.Box(H, .06, .18, .06, Body, FVector(0, 1.98, 0) - Neck);
		G.Sphere(H, .12, Body, FVector(0, 2.17, -.01) - Neck, FVector(.9, 1.25, 1));
		if (bEyes)
			if (UMaterialInstanceDynamic* Gl = Glow(G, FLinearColor(1.f, .98f, .95f)))
			{
				A.Glows.Add(Gl);
				for (int32 K = 0; K < 2; ++K)
					if (FS47Node* S = G.Sprite(H, Gl, FVector(K ? .045 : -.045, 2.19, -.12) - Neck)) G.SpriteSize(S, .035, .035);
			}
		return B;
	}
	// A small dark body with a few dim lamps round its rim and a faint glow under it, and (Halo > 0) a soft glow round it that reads far off.
	FS47Node* SmallCraft(FS47Group& G, FAct& A, double R, const FLinearColor& LampC, double Halo)
	{
		UMaterialInstanceDynamic* Black = G.Basic(FLinearColor(.005f, .005f, .007f));
		FS47Node* N = G.Group(&G.Root());
		G.Sphere(N, R, Black, FVector::ZeroVector, FVector(1, .28, .92));
		G.Sphere(N, R * .4, Black, FVector(R * .18, R * .15, -R * .08), FVector(1, .7, .85));
		if (UMaterialInstanceDynamic* Gl = Glow(G, LampC))
		{
			A.Glows.Add(Gl);
			static const double Uneven[] = { .3, 1.6, 2.4, 4.0, 5.2 };
			for (int32 K = 0; K < 5; ++K)
			{
				if (K == 3) continue; // (one out)
				if (FS47Node* S = G.Sprite(N, Gl, FVector(FMath::Cos(Uneven[K]) * R * 1.01, -R * .05, FMath::Sin(Uneven[K]) * R * 1.01))) G.SpriteSize(S, R * .3, R * .3);
			}
			if (Halo > 0)
				if (FS47Node* S = G.Sprite(N, Gl, FVector(0, -R * .1, 0))) G.SpriteSize(S, Halo, Halo);
		}
		if (UMaterialInstanceDynamic* Gu = Glow(G, FLinearColor(.75f, .82f, 1.f)))
		{
			A.Glows.Add(Gu);
			if (FS47Node* S = G.Sprite(N, Gu, FVector(0, -R * .32, 0))) G.SpriteSize(S, R * .8, R * .8);
		}
		A.Parts.Add(N);
		return N;
	}
	UPointLightComponent* MakeLamp(US47Main* M, const FLinearColor& C, double Lumens, double ReachM, bool bShadows)
	{
		AS47Web* W = M ? M->Web.Get() : nullptr;
		if (!W) return nullptr;
		UPointLightComponent* L = NewObject<UPointLightComponent>(W);
		L->SetupAttachment(W->GetRootComponent());
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Lumens);
		L->SetIntensity(float(Lumens));
		L->SetLightColor(C);
		L->SetAttenuationRadius(float(ReachM * 100.));
		L->SetCastShadows(bShadows);
		L->SetSourceRadius(15.f);
		L->RegisterComponent();
		return L;
	}
	void Drop(TWeakObjectPtr<UPointLightComponent>& L) { if (UPointLightComponent* C = L.Get()) C->DestroyComponent(); L.Reset(); }
	void SetBright(FAct& A, double K) { for (UMaterialInstanceDynamic* Gl : A.Glows) if (Gl) Gl->SetScalarParameterValue(TEXT("Brightness"), float(FMath::Max(0., K))); }
	void Clear(FAct& A)
	{
		A.Gaze.End();
		Drop(A.Lamp);
		Drop(A.Rim);
		if (A.bRealHidden && A.RealPhone) A.RealPhone.SetVisible(true);
		A.bRealHidden = false; A.RealPhone = FS47Obj();
		A.Parts.Reset(); A.Glows.Reset(); A.Body = nullptr;
		A.G.Reset();
		A.Phase = EPhase::None;
	}
	void Lit(FAct& A, bool bOn)
	{
		if (UPointLightComponent* L = A.Lamp.Get()) L->SetVisibility(bOn);
		if (UPointLightComponent* L = A.Rim.Get()) L->SetVisibility(bOn);
	}
	FVector Flat(const FVector& V) { return FVector(V.X, 0, V.Z).GetSafeNormal(); }
	double YawTo(const FVector& From, const FVector& To) { return FMath::Atan2(-(To.X - From.X), -(To.Z - From.Z)); } // (a body built facing -z)

	// ---- one act ----
	void Build(US47Main* M, FAct& A)
	{
		const FDef& D = Def(A.Kind);
		A.G = MakeUnique<FS47Group>(M->Web.Get(), FString::Printf(TEXT("S47AnchorAct_%d"), int32(A.Kind)));
		FS47Group& G = *A.G;
		const FLinearColor Cold(.82f, .9f, 1.f), Warm(1.f, .78f, .5f), Black(.004f, .004f, .005f), Pale(.42f, .43f, .45f);
		switch (D.Act)
		{
		case EAct::Handprint:
		{
			// a hand flat on the glass from outside, high up, in the dew: a palm, four fingers a little apart, a thumb; pale on the dark pane
			UMaterialInstanceDynamic* Dew = G.Basic(FLinearColor(.16f, .17f, .18f));
			A.Body = G.Group(&G.Root());
			const auto Bx = [&](double W, double H, double X, double Y, double Roll) { G.Box(A.Body, W, H, .004, Dew, FVector(X, Y, 0), FVector(0, 0, Roll)); };
			Bx(.11, .12, 0, 0, .03);
			Bx(.022, .085, -.042, .105, .08); Bx(.024, .1, -.014, .115, .02); Bx(.024, .095, .014, .112, -.03); Bx(.02, .075, .04, .098, -.1);
			Bx(.024, .07, .072, -.005, -.7);
			Bx(.02, .03, -.03, -.07, .2); // (the heel of the hand dragged a little)
			break;
		}
		case EAct::MarkInSky:
			for (int32 I = 0; I < 3; ++I) SmallCraft(G, A, 3.5, I == 2 ? FLinearColor(1.f, .55f, .22f) : Cold, 22.);
			break;
		case EAct::CrabCross:
		{
			// low and wide, many thin legs; a dim cold lamp over it (the dish's own work light) so its edge reads 80 m out
			UMaterialInstanceDynamic* Dark = G.Basic(Black);
			A.Body = G.Group(&G.Root());
			G.Sphere(A.Body, .9, Dark, FVector(0, .75, 0), FVector(1.5, .45, 1));
			G.Sphere(A.Body, .35, Dark, FVector(0, .85, -1.05), FVector(1.2, .6, .8));
			for (int32 K = 0; K < 6; ++K)
			{
				const double Sd = K % 2 ? 1 : -1, Zk = (K / 2 - 1) * .6;
				FS47Node* Leg = G.Group(A.Body, FVector(Sd * 1.1, .8, Zk), FVector(0, 0, -Sd * .9));
				G.Box(Leg, .07, 1.3, .07, Dark, FVector(0, -.6, 0));
				A.Parts.Add(Leg);
			}
			if (UPointLightComponent* L = MakeLamp(M, Cold, 2600., 14., true)) A.Lamp = L;
			break;
		}
		case EAct::DoorStand:
		case EAct::NookPass:
			A.Body = Figure(G, A, HideFigureScale, Black, true);
			// the corridor's dim light behind it, so its edge reads against the doorway
			if (UPointLightComponent* L = MakeLamp(M, Warm, 140., 2.6, true)) A.Rim = L;
			break;
		case EAct::WorkLamp:
		{
			// a work lamp on a stand (three legs, a pole, a box head), warm and flickering; the pale one at the edge of its light
			UMaterialInstanceDynamic* Steel = G.Basic(FLinearColor(.05f, .05f, .05f));
			FS47Node* Stand = G.Group(&G.Root());
			for (int32 K = 0; K < 3; ++K) G.Box(Stand, .03, .9, .03, Steel, FVector(FMath::Cos(K * 2.1) * .25, .4, FMath::Sin(K * 2.1) * .25), FVector(FMath::Sin(K * 2.1) * .3, 0, -FMath::Cos(K * 2.1) * .3));
			G.Box(Stand, .035, 1.3, .035, Steel, FVector(0, 1.4, 0));
			G.Box(Stand, .3, .22, .18, Steel, FVector(0, 2.05, 0));
			if (UMaterialInstanceDynamic* Gl = Glow(G, FLinearColor(1.f, .82f, .55f)))
			{
				A.Glows.Add(Gl);
				if (FS47Node* S = G.Sprite(Stand, Gl, FVector(0, 2.02, -.1))) G.SpriteSize(S, .5, .4);
			}
			A.Parts.Add(Stand);
			A.Body = Figure(G, A, 1.02, Pale, true);
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(1.f, .84f, .6f), 3800., 11., true)) A.Lamp = L;
			break;
		}
		case EAct::Handset:
		{
			// the handset hanging off its hook on its cord, swinging; dark
			UMaterialInstanceDynamic* Bk = G.Basic(FLinearColor(.02f, .02f, .02f));
			// (review) not a second phone: the records room's own wall phone (annex.objs.recPhoneModel, one model with its handset) is
			// stood in for while the act is up: a dim body of its own size over it (hidden until the act shows, then the real one is
			// hidden), the cord from its foot on the side toward the Seat. Not found: the handset alone at the table's point.
			A.Hook = FVector(0, 0, 0);
			if (FS47Obj Real = M->Web->Obj(TEXT("annex.objs.recPhoneModel")))
			{
				const FBox B = Real.WorldBox();
				if (B.IsValid && B.GetSize().GetMax() < 1.)
				{
					A.RealPhone = Real;
					A.Stage = B.GetCenter();
					const FVector Sz = B.GetSize();
					G.Box(&G.Root(), Sz.X, Sz.Y, Sz.Z, G.Basic(FLinearColor(.06f, .055f, .045f)), FVector::ZeroVector);
					const FVector To = Flat(A.Seat - A.Stage);
					A.Hook = FVector(0, -Sz.Y * .5, 0) + FVector(To.X * Sz.X * .5, 0, To.Z * Sz.Z * .5);
					UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the wall phone found (%.2f x %.2f x %.2f m), stood in for while the handset hangs"), D.Id, Sz.X, Sz.Y, Sz.Z);
				}
			}
			if (!A.RealPhone) UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the wall phone not found by name; the handset alone at the table's point"), D.Id);
			FS47Node* Pivot = G.Group(&G.Root(), A.Hook);
			A.Drawn = A.Stage + A.Hook + FVector(0, -.62, 0); // (the out-of-view rule asks where it will hang)
			G.Box(Pivot, .008, .55, .008, Bk, FVector(0, -.275, 0));
			FS47Node* Hs = G.Group(Pivot, FVector(0, -.62, 0));
			G.Box(Hs, .05, .2, .045, Bk, FVector::ZeroVector);
			G.Box(Hs, .07, .055, .06, Bk, FVector(0, .1, -.02));
			G.Box(Hs, .07, .055, .06, Bk, FVector(0, -.1, -.02));
			A.Parts.Add(Pivot);
			A.Body = Hs;
			break;
		}
		case EAct::GlowBehind:
			if (UMaterialInstanceDynamic* Gl = Glow(G, FLinearColor(.7f, .85f, 1.f)))
			{
				A.Glows.Add(Gl);
				FS47Node* N = G.Group(&G.Root());
				if (FS47Node* S = G.Sprite(N, Gl, FVector::ZeroVector)) G.SpriteSize(S, 70, 40);
				if (FS47Node* S = G.Sprite(N, Gl, FVector(0, 6, 0))) G.SpriteSize(S, 30, 22);
				A.Parts.Add(N);
			}
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(.72f, .86f, 1.f), 150000., 160., true)) A.Lamp = L;
			break;
		case EAct::WagonSearch:
			SmallCraft(G, A, 2.4, FLinearColor(1.f, .55f, .22f), 8.);
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(.86f, .92f, 1.f), 9000., 22., true)) A.Lamp = L;
			break;
		case EAct::WagonLights:
		{
			// two headlights at the wagon's end (warm, low), and the light they throw toward the road
			if (UMaterialInstanceDynamic* Gl = Glow(G, FLinearColor(1.f, .86f, .62f)))
			{
				A.Glows.Add(Gl);
				FS47Node* N = G.Group(&G.Root());
				for (int32 K = 0; K < 2; ++K) if (FS47Node* S = G.Sprite(N, Gl, FVector(K ? .7 : -.7, 0, 0))) G.SpriteSize(S, 1.6, 1.2);
				A.Parts.Add(N);
			}
			A.Body = Figure(G, A, 1.08, Black, true);
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(1.f, .86f, .62f), 12000., 34., true)) A.Lamp = L;
			break;
		}
		case EAct::LightRises:
			SmallCraft(G, A, 4.5, FLinearColor(1.f, .93f, .82f), 26.);
			break;
		case EAct::RiseFigure:
			A.Body = Figure(G, A, 1.15, Pale, false); // (turned away: no glints)
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(.7f, .8f, 1.f), 5000., 9., false)) A.Rim = L;
			break;
		default: break;
		}
		G.AddToScene();
	}

	void Pose(US47Main* M, FAct& A, double Dt)
	{
		if (!A.G) return;
		const FDef& D = Def(A.Kind);
		FS47Group& G = *A.G;
		const double In = FMath::Clamp(A.Age / 2., 0., 1.);
		const double Out = A.Phase == EPhase::Going ? FMath::Clamp(1. - A.GoAge / FMath::Max(.1, D.GoS), 0., 1.) : 1.;
		const double Breath = .85 + .15 * FMath::Sin(A.Age * 1.7) * FMath::Sin(A.Age * .43 + 1.);
		const FVector ToSeat = Flat(A.Seat - A.Stage);
		const FVector Along(ToSeat.Z, 0, -ToSeat.X);
		const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		const bool bSeen = A.W.Shown >= 0;
		switch (D.Act)
		{
		case EAct::Handprint:
			A.Drawn = A.Stage;
			G.Root().Position = A.Stage;
			G.Root().Rotation = FVector(0, FMath::Atan2(ToSeat.X, ToSeat.Z), 0);
			G.Root().Scale = FVector(FMath::Max(.01, Out)); // (drying in from its edges)
			G.Root().Apply();
			break;
		case EAct::MarkInSky:
			for (int32 I = 0; I < A.Parts.Num(); ++I)
			{
				FVector At = A.Stage + Along * ((I - 1) * 28.) + FVector(0, I == 1 ? 22. : 0., 0) + FVector(0, .8 * FMath::Sin(A.Age * .5 + I), 0);
				if (A.Phase == EPhase::Going && I == 2) At.Y -= 9. * A.GoAge * A.GoAge; // (the fourth that falls: the warm one)
				A.Parts[I]->Position = At; A.Parts[I]->Rotation = FVector(0, A.Age * .3 + I, 0); A.Parts[I]->Apply();
				if (I == 0) A.Drawn = At;
			}
			SetBright(A, 1.3 * Breath * In * (A.Phase == EPhase::Going ? FMath::Max(Out, .3) : 1.));
			break;
		case EAct::CrabCross:
		{
			if (!bSeen || A.Phase == EPhase::Going) A.Walk += Dt * CrabSpeed;
			FVector At = A.Ground + Along * (A.Walk - CrabHalfM);
			if (A.Phase == EPhase::Going) At.Y -= FMath::Min(2.2, A.GoAge * .8);
			A.Drawn = At;
			G.Root().Position = At;
			G.Root().Rotation = FVector(0, FMath::Atan2(-Along.X, -Along.Z), 0);
			G.Root().Apply();
			for (int32 I = 0; I < A.Parts.Num(); ++I)
			{
				const double Sd = I % 2 ? 1 : -1;
				const double Step = (!bSeen || A.Phase == EPhase::Going) ? .25 * FMath::Sin(A.Age * 5. + I * 1.3) : 0.;
				A.Parts[I]->Rotation = FVector(Step, 0, -Sd * .9); A.Parts[I]->Apply();
			}
			if (UPointLightComponent* L = A.Lamp.Get()) { L->SetWorldLocation(S47Three::ToUE(A.Ground + FVector(0, 7, 0) - ToSeat * 2.)); L->SetIntensity(float(2600. * In)); }
			break;
		}
		case EAct::DoorStand:
		case EAct::NookPass:
		{
			FVector At = A.Ground;
			double Yaw = D.Act == EAct::DoorStand ? YawTo(At, Feet) : FMath::Atan2(-Along.X, -Along.Z);
			A.Low = 0;
			if (A.CheckInM > 0 && (A.Phase == EPhase::Checks || A.Phase == EPhase::Going))
			{
				// N-41: in toward the hide, turned to it, lowered; going, out the way it came (backing, still facing the hide), rising
				const FVector Inside = A.Ground + ToSeat * A.CheckInM;
				const double Face = YawTo(Inside, A.Seat);
				if (A.Phase == EPhase::Checks)
				{
					At = FMath::Lerp(A.Ground, Inside, FMath::SmoothStep(0., CheckWalkS, A.CheckAge));
					Yaw += FMath::FindDeltaAngleRadians(Yaw, Face) * FMath::Clamp(A.CheckAge / .6, 0., 1.);
					A.Low = FMath::SmoothStep(CheckWalkS, CheckWalkS + CheckLowS, A.CheckAge);
				}
				else
				{
					const double BackS = A.CheckInM / 1.2;
					At = Inside - ToSeat * FMath::Min(A.CheckInM + (D.Act == EAct::DoorStand ? 1.4 : 0.), A.GoAge * 1.2);
					Yaw = Face;
					if (D.Act == EAct::NookPass && A.GoAge > BackS) { At += Along * ((A.GoAge - BackS) * 1.1); Yaw = FMath::Atan2(-Along.X, -Along.Z); }
					A.Low = 1. - FMath::Clamp(A.GoAge / .5, 0., 1.);
				}
			}
			else if (A.Phase == EPhase::Going)
				At += D.Act == EAct::DoorStand ? -ToSeat * FMath::Min(1.4, A.GoAge * 1.2) : Along * (A.GoAge * 1.1);
			A.Drawn = At;
			G.Root().Position = At;
			G.Root().Rotation = FVector(0, Yaw, 0);
			G.Root().Apply();
			if (A.Body && A.CheckInM > 0)
			{
				// bent forward and folded, the feet on the floor: its head CheckLowM lower (2.43 m tall: fold .822, lean .26 rad)
				const double Fold = FoldAt(A.Low);
				A.Body->Rotation = FVector(-CheckLean * A.Low, 0, 0); // (built facing -z: forward is the top toward -z)
				A.Body->Scale = FVector(HideFigureScale, HideFigureScale * Fold, HideFigureScale);
				A.Body->Apply();
			}
			// the corridor's light behind it: once it comes in, the light stays in the doorway, so it stands edged against it
			const FVector LightAt = A.CheckInM > 0 && A.Phase != EPhase::Shown ? A.Ground : At;
			if (UPointLightComponent* L = A.Rim.Get()) L->SetWorldLocation(S47Three::ToUE(LightAt - ToSeat * .6 + FVector(0, 1.9, 0)));
			SetBright(A, .9);
			break;
		}
		case EAct::WorkLamp:
		{
			// the lamp flickers: a steady flutter and now and then a dip; going, it gutters out
			const double Flick = .78 + .14 * FMath::Sin(A.Age * 23.) * FMath::Sin(A.Age * 7.3) + (FMath::Fmod(A.Age, 4.7) < .12 ? -.5 : 0.);
			const double K = A.Phase == EPhase::Going ? 0. : FMath::Max(0., Flick) * In;
			// (the root stays at the scene's origin: the stand at the lamp's foot, the pale one LampEdgeM past it, turned to the player)
			const FVector Edge = A.Ground - ToSeat * LampEdgeM;
			A.Drawn = Edge;
			if (A.Parts.Num()) { A.Parts[0]->Position = A.Ground; A.Parts[0]->Apply(); }
			A.Body->Position = Edge;
			A.Body->Rotation = FVector(0, YawTo(Edge, Feet), 0);
			A.Body->Apply();
			G.Root().Apply();
			SetBright(A, 1.2 * K);
			if (UPointLightComponent* L = A.Lamp.Get()) { L->SetWorldLocation(S47Three::ToUE(A.Ground + FVector(0, 2., 0) - ToSeat * .25)); L->SetIntensity(float(3800. * K)); }
			break;
		}
		case EAct::Handset:
		{
			if (!bSeen && A.Phase != EPhase::Going) A.Swing = SwingAt(A.Age);
			else A.Swing *= FMath::Max(0., 1. - Dt * 3.);
			A.Drawn = A.Stage + A.Hook + FVector(0, -.62, 0);
			G.Root().Position = A.Stage;
			G.Root().Rotation = A.RealPhone ? FVector::ZeroVector : FVector(0, FMath::Atan2(ToSeat.X, ToSeat.Z), 0); // (the stand-in as the real one stands)
			G.Root().Apply();
			if (A.Parts.Num())
			{
				A.Parts[0]->Rotation = FVector(0, 0, A.Swing);
				A.Parts[0]->Scale = FVector(1, A.Phase == EPhase::Going ? FMath::Max(.05, Out) : 1., 1); // (drawn up onto its hook)
				A.Parts[0]->Apply();
			}
			break;
		}
		case EAct::GlowBehind:
		{
			const FVector At = FVector(A.Ground.X, A.Ground.Y + 4., A.Ground.Z) - ToSeat * GlowBehindM;
			A.Drawn = A.Stage;
			if (A.Parts.Num()) { A.Parts[0]->Position = At; A.Parts[0]->Apply(); }
			const double K = In * Out * (.8 + .2 * FMath::Sin(A.Age * .7));
			SetBright(A, 1.1 * K);
			if (UPointLightComponent* L = A.Lamp.Get()) { L->SetWorldLocation(S47Three::ToUE(At + FVector(0, 6, 0))); L->SetIntensity(float(150000. * K)); }
			break;
		}
		case EAct::WagonSearch:
		{
			const double An = A.Age * .35;
			// N-53: with the inspector's car standing, the circle's middle halfway between the two cars (it goes round both)
			const FCar& Cr = Car();
			const FVector Mid = Cr.bShown ? FVector((A.Ground.X + Cr.At.X) * .5, A.Ground.Y, (A.Ground.Z + Cr.At.Z) * .5) : A.Ground;
			FVector At = Mid + FVector(FMath::Cos(An) * CircleM, CircleUpM, FMath::Sin(An) * CircleM);
			if (A.Phase == EPhase::Going) At.Y += 10. * A.GoAge * A.GoAge;
			A.Drawn = At;
			if (A.Parts.Num()) { A.Parts[0]->Position = At; A.Parts[0]->Rotation = FVector(0, A.Age * .4, 0); A.Parts[0]->Apply(); }
			SetBright(A, Breath * In);
			// the lamp under it searching the ground round the wagon, a little inside the craft's circle
			if (UPointLightComponent* L = A.Lamp.Get())
			{
				L->SetWorldLocation(S47Three::ToUE(Mid + FVector(FMath::Cos(An - .3) * CircleM * .6, 3., FMath::Sin(An - .3) * CircleM * .6)));
				L->SetIntensity(float(9000. * In * Out));
			}
			break;
		}
		case EAct::WagonLights:
		{
			const FVector Front = A.Ground + ToSeat * 2.6;
			if (A.Parts.Num()) { A.Parts[0]->Position = Front + FVector(0, .9, 0); A.Parts[0]->Rotation = FVector(0, FMath::Atan2(ToSeat.X, ToSeat.Z), 0); A.Parts[0]->Apply(); }
			const FVector At = WalkIn(Front + ToSeat * 3., Along, 7., A.Age, 4.5);
			A.Drawn = At;
			A.Body->Position = At; A.Body->Rotation = FVector(0, YawTo(At, A.Seat), 0); A.Body->Apply();
			G.Root().Apply();
			SetBright(A, 1.4 * In);
			if (UPointLightComponent* L = A.Lamp.Get()) { L->SetWorldLocation(S47Three::ToUE(Front + ToSeat * 1. + FVector(0, 1.1, 0))); L->SetIntensity(float(12000. * In)); }
			break;
		}
		case EAct::LightRises:
		{
			const double Rise = FMath::SmoothStep(0., RiseS, A.Age);
			FVector At = A.Ground + FVector(0, FMath::Lerp(4., A.Stage.Y - A.Ground.Y, Rise), 0);
			if (A.Phase == EPhase::Going) At += FVector(-25. * A.GoAge, -6. * A.GoAge * A.GoAge, 0);
			A.Drawn = At;
			if (A.Parts.Num()) { A.Parts[0]->Position = At; A.Parts[0]->Rotation = FVector(0, A.Age * .25, 0); A.Parts[0]->Apply(); }
			SetBright(A, 1.3 * Breath * In * Out);
			break;
		}
		case EAct::RiseFigure:
		{
			A.Drawn = A.Ground;
			G.Root().Position = A.Ground;
			G.Root().Rotation = FVector(0, YawTo(A.Ground, A.Seat) + UE_DOUBLE_PI, 0); // (turned away from the road)
			G.Root().Apply();
			if (UPointLightComponent* L = A.Rim.Get()) L->SetWorldLocation(S47Three::ToUE(A.Ground - ToSeat * 1.4 + FVector(0, 2.2, 0)));
			break;
		}
		default: break;
		}
	}

	// The gaze points of what is up now (the scene's terms).
	void Points(const FAct& A, FVector (&Out)[3])
	{
		const FDef& D = Def(A.Kind);
		if (D.bFigure && D.Act != EAct::CrabCross)
		{
			const double H = (D.Act == EAct::RiseFigure ? 2.5 : 2.3) - CheckLowM * A.Low; // (N-41: lowered)
			Out[0] = A.Drawn + FVector(0, .2, 0); Out[1] = A.Drawn + FVector(0, H * .52, 0); Out[2] = A.Drawn + FVector(0, H * .93, 0);
			return;
		}
		switch (D.Act)
		{
		case EAct::Handprint: Out[0] = A.Drawn; Out[1] = A.Drawn + FVector(0, .08, 0); Out[2] = A.Drawn - FVector(0, .05, 0); return;
		case EAct::CrabCross: Out[0] = A.Drawn + FVector(0, .3, 0); Out[1] = A.Drawn + FVector(0, .8, 0); Out[2] = A.Drawn + FVector(0, 1.1, 0); return;
		case EAct::Handset: Out[0] = A.Drawn; Out[1] = A.Drawn + FVector(0, .3, 0); Out[2] = A.Stage + A.Hook; return;
		case EAct::GlowBehind: Out[0] = A.Stage; Out[1] = A.Stage - FVector(0, 6, 0); Out[2] = A.Stage + FVector(0, 4, 0); return;
		default: Out[0] = A.Drawn; Out[1] = A.Drawn + FVector(0, .6, 0); Out[2] = A.Drawn - FVector(0, .6, 0); return;
		}
	}
	S47Gaze::FSight SightOf(US47Main* M, const FVector (&Pts)[3], double ConeDeg, double RangeM)
	{
		const AS47Web* Web = M->Web;
		FVector Ue[3];
		for (int32 I = 0; I < 3; ++I) Ue[I] = S47Three::ToUE(Pts[I]);
		S47Gaze::FSight S = S47Gaze::Sees(M->Player->EyeUE(), M->Player->ForwardUE(), TArrayView<const FVector>(Ue, 3), ConeDeg, RangeM * 100.,
			[Web](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(), 120.); });
		S.Dist /= 100.;
		return S;
	}
	const TCHAR* KindOf(const FDef& D)
	{
		if (D.Act == EAct::Handset) return TEXT("sound");
		if (D.Act == EAct::Handprint) return TEXT("mark");
		return D.bFigure ? TEXT("figure") : TEXT("light");
	}
	bool FarLight(EAct K) { return K == EAct::MarkInSky || K == EAct::GlowBehind || K == EAct::WagonSearch || K == EAct::LightRises; }
	// Gone the first frame it is not looked at, once going (as the town's figure in the doorway).
	bool GoesUnseen(EAct K) { return K == EAct::DoorStand || K == EAct::WagonLights || K == EAct::RiseFigure; }

	// N-41: how far in it may come: CheckInOf by the table, then short of what the room has in the way (knee and chest height,
	// visible parts in the area shown, as GroundAt reads them), keeping CheckBodyM off it.
	double RoomIn(US47Main* M, const FAct& A, FString& OutWhy)
	{
		double SeeMin = 0, SeeMax = 0; int32 Rest = 0; bool bIn = false;
		AnchorNumbers(Def(A.Kind), SeeMin, SeeMax, Rest, bIn);
		double In = CheckInOf(FVector2D(A.Ground.X, A.Ground.Z), FVector2D(A.Seat.X, A.Seat.Z), SeeMin);
		OutWhy = TEXT("the table");
		UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
		if (In <= 0 || !World) return FMath::Max(0., In);
		const FVector ToSeat = Flat(A.Seat - A.Ground);
		for (const double H : { .35, 1.3 })
		{
			FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AnchorActCheck), true);
			if (M->Player) Q.AddIgnoredActor(M->Player);
			const FVector From = S47Three::ToUE(A.Ground + FVector(0, H, 0)), To = S47Three::ToUE(A.Ground + ToSeat * (In + CheckBodyM) + FVector(0, H, 0));
			for (int32 K = 0; K < 8; ++K)
			{
				FHitResult Hit;
				if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) break;
				UPrimitiveComponent* C = Hit.GetComponent();
				if (!C || (C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C)))
				{
					const double Was = In;
					In = FMath::Min(In, Hit.Distance / 100. - CheckBodyM);
					if (In < Was) OutWhy = FString::Printf(TEXT("short of %s at %.1f m high"), C ? *C->GetName() : TEXT("something"), H);
					break;
				}
				Q.AddIgnoredComponent(C);
			}
		}
		return FMath::Max(0., In);
	}
	const TCHAR* Nth(int32 N)
	{
		if (N % 100 >= 11 && N % 100 <= 13) return TEXT("th");
		return N % 10 == 1 ? TEXT("st") : N % 10 == 2 ? TEXT("nd") : N % 10 == 3 ? TEXT("rd") : TEXT("th");
	}

	void SayResolve(US47Main* M, const FDef& D)
	{
		FSession& S = Session();
		const int32 I = int32(D.Act);
		if (S.bSaid[I]) return;
		S.bSaid[I] = true;
		const FPlace P = PlaceOf(D);
		FVector St, Gr;
		bool bFound = false;
		StagePoint(M, D, St, Gr, &bFound);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: act %s: Seat %.1f %.1f r %.0f, Stage %.1f %.1f, %.2f up (%s), %.0f m apart (%s)"), D.Id, ActName(D.Act), P.SeatX, P.SeatZ, P.SeatM,
			P.StageX, P.StageZ, St.Y, bFound ? TEXT("ground found") : TEXT("ground MISSING"), FVector2D::Distance(FVector2D(P.SeatX, P.SeatZ), FVector2D(P.StageX, P.StageZ)),
			P.bFromMarks ? TEXT("from the marks") : D.bRoad ? TEXT("road-local, the road's table") : TEXT("SARO's scene, the station's table"));
	}

	void End(FAct& A, const TCHAR* Why)
	{
		if (A.Phase == EPhase::None) return;
		const FDef& D = Def(A.Kind);
		const bool bShown = A.Phase != EPhase::Pending;
		if (bShown) S47NightTally::End(S47LoudSlots::ESys::Glimpse, D.Key, Why);
		const S47Gaze::EVerdict V = A.Gaze.bActive ? A.Gaze.Verdict() : S47Gaze::EVerdict::Missed;
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: over (%s; %s after %.1f s)"), D.Id, Why, bShown ? S47Gaze::VerdictName(V) : TEXT("never shown"), A.Age);
		Clear(A);
	}

	// The hiss from the handset: a short placed breath of the radio's noise, low, every few seconds while it swings.
	void Hiss(US47Main* M, const FVector& At)
	{
		if (!M || !M->Audio) return;
		FS47Sound O; O.Gain = .12f; O.Rate = .7f; O.Lp = 1500.f; O.At = At; O.Dur = 1.4f;
		M->Audio->Sfx(TEXT("alienRadio"), O);
	}
	void StepSound(US47Main* M, const FVector& At, float Rate)
	{
		if (!M || !M->Audio) return;
		FS47Sound O; O.Gain = .3f; O.Rate = Rate; O.At = At;
		M->Audio->Sfx(TEXT("stepConcrete0"), O);
	}

	// ---- N-53: the inspector's car by wagon 23 ----
	const TCHAR* const CarBodyMesh = TEXT("/Game/Free/Vehicles/fairheaven_sw84/StaticMeshes/fairheaven_sw84_body.fairheaven_sw84_body");
	const TCHAR* const CarDoorMesh = TEXT("/Game/Free/Vehicles/fairheaven_sw84/StaticMeshes/fairheaven_sw84_door_driver.fairheaven_sw84_door_driver");
	const TCHAR* const CarRadioKey = TEXT("s47-inspector-radio");
	const TCHAR* const CarRectId = TEXT("ff:inspector23");
	const TCHAR* const CarAreas[] = { TEXT("road"), TEXT("diner") }; // (the wagon's own, FS47Predecessor::SeatWagon)
	UMaterialInstanceDynamic* Plain(AS47Web* W, uint32 Rgb, float Rough)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		if (!Base || !W) return nullptr;
		UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Base, W);
		Mi->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Rgb));
		Mi->SetScalarParameterValue(TEXT("Roughness"), Rough);
		Mi->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		return Mi;
	}
	UStaticMeshComponent* CarPiece(AS47Web* W, const TCHAR* Asset)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Asset);
		if (!Mesh || !W) return nullptr;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->SetStaticMesh(Mesh);
		C->SetCastShadow(true);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		return C;
	}
	// The district's paint (as the wagon's PaintWhite: only the body's own slots), a dark county blue, not the wagon's white.
	int32 PaintDark(AS47Web* W, UStaticMeshComponent* C)
	{
		int32 N = 0;
		if (!C) return 0;
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
		{
			const UMaterialInterface* Was = C->GetMaterial(I);
			if (!Was || !Was->GetName().Contains(TEXT("Bodymat"))) continue;
			if (UMaterialInstanceDynamic* Mi = Plain(W, 0x26303b, .5f)) { C->SetMaterial(I, Mi); ++N; }
		}
		return N;
	}
	UTextRenderComponent* Ink(AS47Web* W, const FString& Text, const FColor& C)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(W);
		T->SetMobility(EComponentMobility::Movable);
		T->SetupAttachment(W->GetRootComponent());
		T->SetText(FText::FromString(Text));
		T->SetWorldSize(1.25f);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetTextRenderColor(C);
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		T->SetCastShadow(false);
		T->RegisterComponent();
		return T;
	}
	void CarReach(const FCar& C, double& Ex, double& Ez)
	{
		const double CH = FMath::Abs(FMath::Cos(C.Heading)), SH = FMath::Abs(FMath::Sin(C.Heading)), HalfW = .95, HalfL = 2.55;
		Ex = CH * HalfW + SH * HalfL; Ez = SH * HalfW + CH * HalfL;
	}
	// (review) the player inside the car's rect (with a margin): its collider waits until they are clear
	bool InCarRect(const FCar& C, double X, double Z)
	{
		double Ex = 0, Ez = 0;
		CarReach(C, Ex, Ez);
		return FMath::Abs(X - C.At.X) < Ex + .4 && FMath::Abs(Z - C.At.Z) < Ez + .4;
	}
	void CarRects(US47Main* M, const FCar& C, bool bOn)
	{
		if (!M || !M->Web) return;
		double Ex = 0, Ez = 0;
		CarReach(C, Ex, Ez);
		for (const TCHAR* Ar : CarAreas)
		{
			if (!M->Web->HasWalkArea(Ar)) continue;
			TArray<FS47Rect>& Rects = M->Web->CollidersMutable(Ar);
			int32 I = Rects.IndexOfByPredicate([](const FS47Rect& R) { return R.Id == CarRectId; });
			if (I == INDEX_NONE) { if (!bOn) continue; FS47Rect R; R.Id = CarRectId; I = Rects.Add(R); }
			if (bOn) { Rects[I].MinX = C.At.X - Ex; Rects[I].MaxX = C.At.X + Ex; Rects[I].MinZ = C.At.Z - Ez; Rects[I].MaxZ = C.At.Z + Ez; }
			Rects[I].bEnabled = bOn;
		}
	}
	void CarRadioOff(US47Main* M, FCar& C)
	{
		if (!C.bRadio || !M || !IsValid(M->Audio)) return; // (no sound graph to stop it in now: kept, stopped on the next step that has one)
		M->Audio->Stop(CarRadioKey, .3f);
		C.bRadio = false;
	}
	void ShowCarParts(FCar& C, uint32 Parts)
	{
		if (UStaticMeshComponent* B = C.Body.Get()) B->SetVisibility((Parts & CarBody) != 0);
		if (UStaticMeshComponent* D = C.Door.Get()) D->SetVisibility((Parts & (CarDoorOpen | CarDoorShut)) != 0);
		if (UStaticMeshComponent* P = C.Paper.Get()) P->SetVisibility((Parts & CarNote) != 0);
		if (UTextRenderComponent* T = C.His.Get()) T->SetVisibility((Parts & CarNote) != 0);
		if (UTextRenderComponent* T = C.Other.Get()) T->SetVisibility((Parts & CarNote) != 0);
		if (UPointLightComponent* L = C.Cabin.Get()) L->SetVisibility((Parts & CarCabin) != 0);
	}
	void DropCar(US47Main* M)
	{
		FCar& C = Car();
		CarRadioOff(M, C);
		const bool bLeft = C.bRects && !(M && M->Web); // (no world to clear it in now: cleared on the next step that has one)
		if (C.bRects && !bLeft) CarRects(M, C, false);
		for (UStaticMeshComponent* P : { C.Body.Get(), C.Door.Get(), C.Paper.Get() }) if (P) P->DestroyComponent();
		for (UTextRenderComponent* T : { C.His.Get(), C.Other.Get() }) if (T) T->DestroyComponent();
		if (UPointLightComponent* L = C.Cabin.Get()) L->DestroyComponent();
		const int32 Said = C.SaidNight;
		const bool bRadioLeft = C.bRadio;
		C = FCar();
		C.SaidNight = Said;
		C.bRects = bLeft;
		C.bRadio = bRadioLeft;
	}
	void HideCar(US47Main* M)
	{
		FCar& C = Car();
		CarRadioOff(M, C);
		if (C.bRects) { CarRects(M, C, false); C.bRects = false; }
		if (C.bShown) ShowCarParts(C, 0);
		C.bShown = false;
		C.Parts = 0;
	}
	void PoseCarPart(USceneComponent* C, const FVector& Where, const FQuat& Q)
	{
		if (!C) return;
		double E[16];
		S47Three::Compose(Where, Q, FVector::OneVector, E);
		C->SetWorldTransform(S47Three::MatToUE(E));
		C->AddLocalRotation(FRotator(0, -90, 0)); // (the model's own quarter turn, as the wagon's)
	}
	// Where it stands: off the anchor's Stage (the wagon) toward the highway, nose to the wagon, turned CarSlant off square; on the land.
	void PlaceCar(US47Main* M, FCar& C)
	{
		const FDef& D = Def(EAct::WagonSearch);
		const FPlace P = PlaceOf(D);
		double Rx = 0, Rz = 0;
		InspectorCarRoad(Rx, Rz);
		const FVector St = SceneOf(M, D, P.StageX, P.StageZ), Ca = SceneOf(M, D, Rx, Rz);
		bool bHit = false;
		const double Y = GroundAt(M, Ca.X, Ca.Z, M->Player->FloorY + 150., M->Player->FloorY, bHit);
		C.At = FVector(Ca.X, Y, Ca.Z);
		const FVector To = Flat(St - Ca);
		C.Heading = FMath::Atan2(-To.X, -To.Z) + CarSlant; // (built facing -z, as the wagon)
		C.bGround = bHit;
		C.bPlaced = true;
		C.bOpenPosed = false;
		C.Area = M->Web->Area();
		// the notebook on the land outside the driver's door, a little forward of the hinge
		const FQuat Q = S47Three::Euler(0, C.Heading, 0);
		const FVector N = C.At + Q.RotateVector(FVector(-1.45, 0, -.55));
		bool bNoteHit = false;
		const double Ny = GroundAt(M, N.X, N.Z, M->Player->FloorY + 150., Y, bNoteHit);
		C.Note = FVector(N.X, (bNoteHit ? Ny : Y) + .012, N.Z);
	}
	void PoseCar(FCar& C, bool bOpen)
	{
		const FQuat Q = S47Three::Euler(0, C.Heading, 0);
		PoseCarPart(C.Body.Get(), C.At, Q);
		if (bOpen)
		{
			// the driver's door open as he left it (the wagon's own hinge, FS47Predecessor::SeatWagon)
			const FVector Hinge(-.73, .72, -.86);
			const FQuat Leaf = S47Three::Euler(0, -1.05, 0);
			PoseCarPart(C.Door.Get(), C.At + Q.RotateVector(Hinge - Leaf.RotateVector(Hinge)), Q * Leaf);
		}
		else PoseCarPart(C.Door.Get(), C.At, Q);
		C.bOpenPosed = bOpen;
		if (UPointLightComponent* L = C.Cabin.Get()) L->SetWorldLocation(S47Three::ToUE(C.At + FVector(0, 1.15, 0)));
		// the notebook flat on the land, its lines' tops toward the car (read from the door, looking at the car)
		const FVector TowardCar = S47Three::DirToUE(Q.RotateVector(FVector(1, 0, 0))).GetSafeNormal2D();
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(-TowardCar.Y, -TowardCar.X));
		const FVector NoteUE = S47Three::ToUE(C.Note);
		if (UStaticMeshComponent* P = C.Paper.Get())
		{
			P->SetWorldLocation(NoteUE);
			P->SetWorldRotation(FRotator(0, Yaw + 90., 0));
			P->SetWorldScale3D(FVector(.30, .21, .008));
		}
		const FVector Top = TowardCar * 100.; // (UE cm per metre)
		if (UTextRenderComponent* T = C.His.Get()) { T->SetWorldLocation(NoteUE + FVector(0, 0, .6) + Top * .045); T->SetWorldRotation(FRotator(90, Yaw, 0)); }
		if (UTextRenderComponent* T = C.Other.Get()) { T->SetWorldLocation(NoteUE + FVector(0, 0, .6) - Top * .035); T->SetWorldRotation(FRotator(90, Yaw, 0)); }
	}
	bool BuildCar(US47Main* M, FCar& C)
	{
		AS47Web* W = M->Web.Get();
		C.Body = CarPiece(W, CarBodyMesh);
		if (!C.Body.IsValid())
		{
			UE_LOG(LogTemp, Display, TEXT("S47: anchor road:wagon23: the inspector's car's model is not in this build; no car"));
			return false;
		}
		C.Door = CarPiece(W, CarDoorMesh);
		const int32 Painted = PaintDark(W, C.Body.Get()) + PaintDark(W, C.Door.Get());
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(W);
			P->SetMobility(EComponentMobility::Movable);
			P->SetupAttachment(W->GetRootComponent());
			P->SetStaticMesh(Cube);
			P->SetCastShadow(false);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if (UMaterialInstanceDynamic* Mi = Plain(W, 0xd9d1b9, .9f)) P->SetMaterial(0, Mi);
			P->RegisterComponent();
			C.Paper = P;
		}
		FString His, Other;
		InspectorNote(His, Other);
		C.His = Ink(W, His, FColor(22, 30, 70));     // his ballpoint
		C.Other = Ink(W, Other, FColor(84, 36, 24)); // another hand, rust-brown
		if (UPointLightComponent* L = MakeLamp(M, FLinearColor(1.f, .84f, .6f), 260., 3.2, false)) C.Cabin = L; // (one light, no shadow)
		C.Web = W;
		ShowCarParts(C, 0);
		UE_LOG(LogTemp, Display, TEXT("S47: anchor road:wagon23: the inspector's car built (%d body slots painted, door %s, notebook %s)"), Painted,
			C.Door.IsValid() ? TEXT("found") : TEXT("MISSING"), C.Paper.IsValid() ? TEXT("laid") : TEXT("MISSING"));
		return true;
	}
	void StepCar(US47Main* M, FS47FreeformSession* F, double Dt)
	{
		FCar& C = Car();
		const int32 Night = FS47FreeformSession::NightOf(F->Clock());
		const FString Area = M->Web->Area();
		const bool bArea = Area == CarAreas[0] || Area == CarAreas[1];
		const uint32 Parts = bArea && S47RoadAnchors::On() && !TestOffFlag() ? CarParts(InspectorCarOn(), Night, Act25Shown(F->Seed())) : 0u;
		if (!Parts) { HideCar(M); return; }
		if (C.Web.Get() != M->Web.Get())
		{
			DropCar(M);
			if (!BuildCar(M, C)) { C.Web = M->Web.Get(); return; } // (no model: tried once per world)
		}
		if (!C.Body.IsValid()) return;
		const bool bOpen = (Parts & CarDoorOpen) != 0;
		C.PlaceIn -= Dt;
		if (!C.bPlaced || C.Area != Area || (!C.bGround && C.PlaceIn <= 0))
		{
			PlaceCar(M, C); PoseCar(C, bOpen); C.PlaceIn = 1.;
			if (C.bRects) { CarRects(M, C, false); C.bRects = false; } // (set again below at the new place, the player clear of it)
		}
		if (C.bOpenPosed != bOpen) PoseCar(C, bOpen);
		if (!C.bShown || C.Parts != Parts)
		{
			ShowCarParts(C, Parts);
			C.bShown = true;
			C.Parts = Parts;
			if (C.SaidNight != Night)
			{
				C.SaidNight = Night;
				const FPlace P = PlaceOf(Def(EAct::WagonSearch));
				const FVector St = SceneOf(M, Def(EAct::WagonSearch), P.StageX, P.StageZ);
				const double Apart = FVector2D::Distance(FVector2D(C.At.X, C.At.Z), FVector2D(St.X, St.Z));
				if (bOpen)
				{
					UE_LOG(LogTemp, Display, TEXT("S47: anchor road:wagon23: the inspector's car stands at the wagon, its door open, its radio on (night %d, %.1f m from the wagon, ground %s)"),
						Night, Apart, C.bGround ? TEXT("found") : TEXT("MISSING"));
				}
				else
				{
					UE_LOG(LogTemp, Display, TEXT("S47: anchor road:wagon23: the inspector's car still stands at the wagon, its door shut, dark and silent (night %d)"), Night);
				}
			}
		}
		// the collider: only once the player is clear of where the car stands (never shut inside it); moved with a new place
		if (!C.bRects && !InCarRect(C, M->Player->Pos.X, M->Player->Pos.Z)) { CarRects(M, C, true); C.bRects = true; }
		// the radio: the set's static from the car in earshot, and now and then a breath of voice through it (night 25)
		const double Far = FVector2D::Distance(FVector2D(M->Player->Pos.X, M->Player->Pos.Z), FVector2D(C.At.X, C.At.Z));
		const bool bHear = (Parts & CarRadio) != 0 && Far < CarRadioM && IsValid(M->Audio);
		if (bHear && !C.bRadio)
		{
			FS47Sound O; O.Gain = .16f; O.bLoop = true; O.Lp = 2600.f; O.At = C.At + FVector(0, 1., 0);
			M->Audio->LoopSfx(CarRadioKey, TEXT("radio_static"), O);
			C.bRadio = true; C.VoiceIn = 2.5;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor road:wagon23: the inspector's car radio in earshot, %.0f m"), Far);
		}
		else if (!bHear && C.bRadio) CarRadioOff(M, C);
		if (C.bRadio && Far < CarVoiceM && !F->Held() && !M->ModalOpen())
		{
			C.VoiceIn -= Dt;
			if (C.VoiceIn <= 0)
			{
				C.VoiceIn = 6. + 4. * FMath::FRand();
				FS47Sound O; O.Gain = .09f; O.Rate = .85f + .1f * FMath::FRand(); O.Lp = 1900.f; O.At = C.At + FVector(0, 1., 0); O.Dur = 1.6f;
				M->Audio->Sfx(TEXT("alienRadio"), O);
			}
		}
	}

	// ---- N-60: the pale one from the south at the cairn, night 28 (s47.anchor.CairnSouth) ----
	TAutoConsoleVariable<int32> CvCairnSouth(TEXT("s47.anchor.CairnSouth"), 1,
		TEXT("N-60: 1 on night 28, once the tall one on the rise (road:cairn_rise) is over, the player on foot right at the cairn (within 4 m of its Stage) gets the pale one standing 10-14 m south on the slope, facing them, only while not looked at (its head turns after them); 1.5 s in the gaze and it is gone, the lamp flickering. Never nearer than 8 m, no touch, no text; once a game (saved). 0: nothing of it, as before."));
	const TCHAR* const SouthId = TEXT("road:cairn_south");
	const TCHAR* const SouthFlick = TEXT("cairn_south");
	constexpr double SouthScale = 1.12, SouthHeadMax = 1.3, SouthFlickS = 1.4;
	struct FSouth
	{
		ESouth Phase = ESouth::None;
		FAct Fig;                  // its body, glints, rim and gaze watcher (Figure, SetBright, Clear)
		FS47Node* Head = nullptr;
		FVector Feet = FVector::ZeroVector;
		double Along = 0, Looked = 0, Yaw = 0, HeadYaw = 0, FlickFor = 0;
		int32 Night = 0;
		bool bGlanced = false, bGround = false;
	};
	FSouth& South() { static FSouth S; return S; }
	// (Pure, per game) where in the 10-14 m it stands: the game's own seed
	double SouthPick(int32 Seed) { return FMath::Frac(FMath::Abs(double(Seed) * .6180339887 + .37)); }
	void SouthPoints(const FVector& Feet, FVector (&Out)[3])
	{
		const double H = 2.3 * SouthScale;
		Out[0] = Feet + FVector(0, .2, 0); Out[1] = Feet + FVector(0, H * .52, 0); Out[2] = Feet + FVector(0, H * .93, 0);
	}
	FS47Flashlight* HandLamp(US47Main* M) { return M && M->Night && M->Night->Flashlight ? M->Night->Flashlight.Get() : nullptr; }
	void SouthFlickStep(US47Main* M, FSouth& S, double Dt)
	{
		if (S.FlickFor <= 0) return;
		S.FlickFor -= Dt;
		if (S.FlickFor <= 0) { S.FlickFor = 0; if (FS47Flashlight* L = HandLamp(M)) L->Flicker(0, SouthFlick); }
	}
	// Its body down (the gaze line written by Clear's End), and the phase it goes to. bGiveBack: never looked at, so not spent (this
	// game's once given back) and the watcher ended quietly (no "missed" line, so nothing counts the night near).
	void SouthOver(US47Main* M, FSouth& S, ESouth To, const FString& Line, bool bFlicker, bool bGiveBack = false)
	{
		if (bGiveBack) { Uses().South = 0; S.Fig.Gaze.bActive = false; }
		if (!Line.IsEmpty()) UE_LOG(LogTemp, Display, TEXT("S47: anchor road:cairn_rise: %s"), *Line);
		if (bFlicker)
			if (FS47Flashlight* L = HandLamp(M))
			{
				const bool bCalm = M->Flow && M->Flow->bCalmFlash;
				L->Flicker(bCalm ? .45 : .95, SouthFlick);
				if (!bCalm) L->FlickerOut(.45);
				S.FlickFor = SouthFlickS;
			}
		S.Phase = To;
		if (!SouthHasBody(S.Phase)) { Clear(S.Fig); S.Fig = FAct(); S.Head = nullptr; }
	}
	void StepSouth(US47Main* M, FS47FreeformSession* F, double Dt)
	{
		FSouth& S = South();
		SouthFlickStep(M, S, Dt);
		const FDef& D = Def(EAct::RiseFigure);
		if (!CairnSouthOn() || !On(D))
		{
			if (S.Phase == ESouth::Stands)
				SouthOver(M, S, ESouth::None, S.bGlanced ? TEXT("the pale one from the south taken down (s47.anchor.CairnSouth or s47.anchor.Road 0)")
					: TEXT("the pale one from the south taken down, never looked at, given back (s47.anchor.CairnSouth or s47.anchor.Road 0)"), false, !S.bGlanced);
			return;
		}
		if (S.Phase == ESouth::Gone) return;
		const int32 Night = FS47FreeformSession::NightOf(F->Clock()), Seed = F->Seed();
		FUse& U = Uses();
		// the player road-local, on foot (the cairn's Stage is far off the highway: not PlayerAt, which wants the highway)
		double Px = 0, Pz = 0;
		const bool bHere = !Driving(M) && S47OpenLand::RoadOf(M->Web->Area(), M->Player->Pos.X, M->Player->Pos.Z, Px, Pz);
		const FPlace P = PlaceOf(D);
		const double ToStage = bHere ? FVector2D::Distance(FVector2D(Px, Pz), FVector2D(P.StageX, P.StageZ)) : 1e9;
		const bool bRiseOver = U.Seed == Seed && U.Night[int32(EAct::RiseFigure)] == SouthNight && Act().Phase == EPhase::None;
		const bool bDue = bHere && SouthDue(Night, bRiseOver, ToStage);
		const bool bHad = SouthHad(Seed);
		const FVector PFeet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		if (S.Phase == ESouth::None)
		{
			if (!bDue || bHad) return;
			const double Along = SouthAlong(FVector2D(P.StageX, P.StageZ), FVector2D(Px, Pz), SouthPick(Seed));
			const FVector Spot = SceneOf(M, D, P.StageX, P.StageZ + Along); // (road-local +z is south)
			bool bHit = false;
			const double Y = GroundAt(M, Spot.X, Spot.Z, M->Player->FloorY + 150., M->Player->FloorY, bHit);
			const FVector Feet(Spot.X, Y, Spot.Z);
			FVector Pts[3];
			SouthPoints(Feet, Pts);
			const S47Gaze::FSight Hid = SightOf(M, Pts, HiddenDeg, 60.);
			const bool bOut = !(Hid.bInCone && Hid.bClear);
			const double PlayerM = FVector2D::Distance(FVector2D(PFeet.X, PFeet.Z), FVector2D(Feet.X, Feet.Z));
			if (SouthNext(S.Phase, bDue, bHad, bOut, 0, PlayerM, false, false, false) != ESouth::Stands) return;
			S = FSouth();
			S.Fig.Kind = EAct::RiseFigure;
			S.Fig.G = MakeUnique<FS47Group>(M->Web.Get(), TEXT("S47AnchorAct_CairnSouth"));
			S.Fig.Body = Figure(*S.Fig.G, S.Fig, SouthScale, FLinearColor(.42f, .43f, .45f), true, &S.Head);
			if (UPointLightComponent* L = MakeLamp(M, FLinearColor(.7f, .8f, 1.f), 1800., 6., false)) S.Fig.Rim = L; // (the rise's cold edge, fainter)
			S.Fig.G->AddToScene();
			SetBright(S.Fig, 1.2);
			S.Feet = Feet; S.Along = Along; S.Night = Night; S.bGround = bHit;
			S.Yaw = YawTo(Feet, PFeet);
			S.Fig.Gaze.Begin(SouthId, TEXT("figure"), TEXT("road"), Night);
			S.Phase = ESouth::Stands;
			if (U.Seed != Seed) { U = FUse(); U.Seed = Seed; }
			U.South = Night; // (once a game; given back only if the player walks off never glancing at it)
			UE_LOG(LogTemp, Display, TEXT("S47: anchor road:cairn_rise: the pale one stands %.1f m south of the cairn on the slope, %.1f m from the player (%.1f m from the Stage), out of view (%.0f deg off), ground %s"),
				Along, PlayerM, ToStage, Hid.OffDeg, bHit ? TEXT("found") : TEXT("MISSING"));
		}
		// ---- it stands ----
		FVector Pts[3];
		SouthPoints(S.Feet, Pts);
		const S47Gaze::FSight Sg = SightOf(M, Pts, S47Gaze::GlanceDeg, 60.);
		S.Fig.Gaze.Tick(Dt, Sg);
		const bool bLook = Sg.bInCone && Sg.bClear;
		if (bLook) { S.Looked += Dt; S.bGlanced = true; }
		{
			FVector Ue[3];
			for (int32 I = 0; I < 3; ++I) Ue[I] = S47Three::ToUE(Pts[I]);
			S47PhotoGaze::Stands(SouthId, S.Night, TArrayView<const FVector>(Ue, 3), 60. * 100., 120., TArrayView<UPrimitiveComponent* const>(), false);
		}
		// looked away, its head turns after the player (the body stays as it stood); looked at, it is still
		if (!bLook)
		{
			const double Want = FMath::Clamp(FMath::FindDeltaAngleRadians(S.Yaw, YawTo(S.Feet, PFeet)), -SouthHeadMax, SouthHeadMax);
			S.HeadYaw += (Want - S.HeadYaw) * FMath::Min(1., Dt * 2.5);
		}
		if (S.Fig.G)
		{
			S.Fig.G->Root().Position = S.Feet;
			S.Fig.G->Root().Rotation = FVector(0, S.Yaw, 0);
			S.Fig.G->Root().Apply();
			if (S.Head) { S.Head->Rotation = FVector(0, S.HeadYaw, 0); S.Head->Apply(); }
			const FVector ToPlayer = Flat(PFeet - S.Feet);
			if (UPointLightComponent* L = S.Fig.Rim.Get()) L->SetWorldLocation(S47Three::ToUE(S.Feet - ToPlayer * 1.2 + FVector(0, 2.1, 0)));
		}
		S.Fig.Drawn = S.Feet;
		const double PlayerM = FVector2D::Distance(FVector2D(PFeet.X, PFeet.Z), FVector2D(S.Feet.X, S.Feet.Z));
		const bool bLeft = !bHere || ToStage > SouthLeaveM;
		const bool bNightOver = Night != S.Night;
		const ESouth Next = SouthNext(S.Phase, bDue, bHad, false, S.Looked, PlayerM, bNightOver, bLeft, S.bGlanced);
		if (Next == ESouth::Stands) return;
		if (Next == ESouth::None)
		{
			// (never glanced at: given back, it may stand again tonight)
			SouthOver(M, S, ESouth::None, TEXT("the pale one from the south never looked at; the player walked off, given back"), false, U.Seed == Seed);
			return;
		}
		const FString Line = S.Looked >= SouthSeenS ? FString::Printf(TEXT("the pale one from the south (%.1f m, seen %.1fs)"), PlayerM, S.Looked)
			: PlayerM < SouthMinM ? FString::Printf(TEXT("the pale one from the south gone, the player came within %.0f m (%.1f m, seen %.1fs)"), SouthMinM, PlayerM, S.Looked)
			: bNightOver ? FString::Printf(TEXT("the pale one from the south gone, the night is over (seen %.1fs)"), S.Looked)
			: FString::Printf(TEXT("the pale one from the south gone, the player walked off (%.0f m from the cairn, seen %.1fs)"), ToStage, S.Looked);
		SouthOver(M, S, ESouth::Gone, Line, !bNightOver && !bLeft);
	}
}

const TCHAR* S47AnchorActs::ActName(EAct A)
{
	switch (A)
	{
	case EAct::Handprint: return TEXT("handprint on the glass");
	case EAct::MarkInSky: return TEXT("three lights low in the west");
	case EAct::CrabCross: return TEXT("the low one crossing the array");
	case EAct::DoorStand: return TEXT("figure in the doorway");
	case EAct::NookPass: return TEXT("figure passing the way in");
	case EAct::WorkLamp: return TEXT("work lamp and the pale one at its edge");
	case EAct::Handset: return TEXT("handset off its hook");
	case EAct::GlowBehind: return TEXT("glow behind the windmill");
	case EAct::WagonSearch: return TEXT("light searching round the wagon");
	case EAct::WagonLights: return TEXT("headlights on the wagon");
	case EAct::LightRises: return TEXT("light rising before the mesa");
	case EAct::RiseFigure: return TEXT("tall one on the rise");
	default: return TEXT("?");
	}
}

TArrayView<const S47AnchorActs::FDef> S47AnchorActs::All() { return TArrayView<const FDef>(S47AnchorActsLocal::Defs, int32(EAct::Num)); }
const S47AnchorActs::FDef& S47AnchorActs::Def(EAct A) { return S47AnchorActsLocal::Defs[FMath::Clamp(int32(A), 0, int32(EAct::Num) - 1)]; }
const S47AnchorActs::FDef* S47AnchorActs::FindKey(const FString& Key)
{
	for (const FDef& D : All()) if (Key == D.Key) return &D;
	return nullptr;
}

bool S47AnchorActs::On(const FDef& D)
{
	if (S47AnchorActsLocal::TestOffFlag()) return false;
	return D.bRoad ? S47RoadAnchors::On() : S47SaroAnchors::On();
}
void S47AnchorActs::TestOff(bool bOff) { S47AnchorActsLocal::TestOffFlag() = bOff; }

void S47AnchorActs::AnchorNumbers(const FDef& D, double& OutSeeMin, double& OutSeeMax, int32& OutRest, bool& bOutIndoors)
{
	if (D.bRoad)
	{
		const S47RoadAnchors::FDef& R = S47RoadAnchors::Def(S47RoadAnchors::EAnchor(D.Anchor));
		OutSeeMin = R.SeeMin; OutSeeMax = R.SeeMax; OutRest = R.RestNights; bOutIndoors = false;
		return;
	}
	const S47SaroAnchors::FDef& S = S47SaroAnchors::Def(S47SaroAnchors::EAnchor(D.Anchor));
	OutSeeMin = S.SeeMin; OutSeeMax = S.SeeMax; OutRest = S.RestNights; bOutIndoors = S.bSeatIndoors;
}

double S47AnchorActs::NightHourOf(double HourOfDay) { return HourOfDay < 8 ? HourOfDay + 24 : HourOfDay; }

bool S47AnchorActs::ItsNight(const FDef& D, int32 Night)
{
	for (int32 I = 0; I < MaxNights && D.Nights[I] > 0; ++I) if (D.Nights[I] == Night) return true;
	return false;
}

bool S47AnchorActs::OpenOn(const FDef& D, int32 Night, double HourOfDay)
{
	if (!ItsNight(D, Night)) return false;
	const double H = NightHourOf(HourOfDay);
	if (H < D.FromHour || H >= D.UntilHour) return false;
	if (D.bFigure && (Night < 5 || H < 22)) return false; // (Tom 17 and 22 Nov: near contact never before night 5 nor 22:00)
	return true;
}

bool S47AnchorActs::Free(EAct A, int32 Seed, int32 Night)
{
	const FDef& D = Def(A);
	const S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	if (U.Seed == Seed && U.Night[int32(A)] == Night && Night > 0) return false;
	return D.bRoad ? S47RoadAnchors::Free(S47RoadAnchors::EAnchor(D.Anchor), Seed, Night) : S47SaroAnchors::Free(S47SaroAnchors::EAnchor(D.Anchor), Seed, Night);
}

void S47AnchorActs::Use(EAct A, int32 Seed, int32 Night)
{
	const FDef& D = Def(A);
	S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	if (U.Seed != Seed) { U = S47AnchorActsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(A)] = Night;
	if (D.bRoad) S47RoadAnchors::Use(S47RoadAnchors::EAnchor(D.Anchor), Seed, Night);
	else S47SaroAnchors::Use(S47SaroAnchors::EAnchor(D.Anchor), Seed, Night);
}

bool S47AnchorActs::CostFor(const FString& What, int32& OutPoints, int32& OutEarliest)
{
	const FDef* D = FindKey(What);
	if (!D) return false;
	OutPoints = D->Cost;
	OutEarliest = D->Nights[0];
	return true;
}

FVector S47AnchorActs::WalkIn(const FVector& Front, const FVector& Along, double SideM, double T, double WalkS)
{
	const double K = FMath::SmoothStep(0., FMath::Max(.1, WalkS), T);
	return Front + Along * (SideM * (1. - K));
}

double S47AnchorActs::SwingAt(double T) { return .32 * FMath::Sin(T * 2.3) + .05 * FMath::Sin(T * 5.1 + 1.); }

bool S47AnchorActs::MayArrive(US47Main* M, EAct K, int32 Night, double HourOfDay)
{
	using namespace S47AnchorActsLocal;
	const FDef& D = Def(K);
	if (!M || !M->Freeform || !M->Player || !M->Web || !On(D) || !OpenOn(D, Night, HourOfDay) || !Free(K, M->Freeform->Seed(), Night)) return false;
	if (!OnItsSeat(M, D, 0) || !FarEnough(M, D)) return false;
	const S47LoudSlots::FNight& B = S47LoudSlots::Tonight();
	return !S47LoudSlots::On() || B.Night != Night || B.May(S47LoudSlots::ESys::Glimpse, D.Key, NightHourOf(HourOfDay), false);
}

bool S47AnchorActs::StageScene(US47Main* M, EAct A, FVector& Out)
{
	using namespace S47AnchorActsLocal;
	if (!M || !M->Web || !M->Player) return false;
	const FDef& D = Def(A);
	if (D.bRoad ? !S47OpenLand::RoadOf(M->Web->Area(), M->Player->Pos.X, M->Player->Pos.Z, Out.X, Out.Z) : M->Web->Area() != TEXT("saro")) return false;
	FVector Ground;
	return StagePoint(M, D, Out, Ground);
}

const TCHAR* S47AnchorActs::HoldingNow()
{
	const S47AnchorActsLocal::FAct& A = S47AnchorActsLocal::Act();
	return A.Phase == S47AnchorActsLocal::EPhase::None ? nullptr : Def(A.Kind).Id;
}

bool S47AnchorActs::ShownAt(FVector& Out)
{
	EAct Kind = EAct::Handprint;
	return ShownAct(Kind, Out);
}

bool S47AnchorActs::ShownAct(EAct& OutAct, FVector& OutAt)
{
	const S47AnchorActsLocal::FAct& A = S47AnchorActsLocal::Act();
	if (A.Phase != S47AnchorActsLocal::EPhase::Shown && A.Phase != S47AnchorActsLocal::EPhase::Checks && A.Phase != S47AnchorActsLocal::EPhase::Going)
	{
		// N-60: the pale one south of the cairn while it stands (a body to S47OneNear, so the gear feels it)
		const S47AnchorActsLocal::FSouth& S = S47AnchorActsLocal::South();
		if (S.Phase != ESouth::Stands) return false;
		OutAct = EAct::RiseFigure;
		OutAt = S.Feet + FVector(0, 1.25, 0);
		return true;
	}
	OutAt = A.Drawn;
	if (Def(A.Kind).bFigure && A.Kind != EAct::CrabCross) OutAt.Y += 1.25;
	OutAct = A.Kind;
	return true;
}

void S47AnchorActs::StepFrame(US47Main* M, double Dt)
{
	using namespace S47AnchorActsLocal;
	S47RoadAnchors::StepStartMirror(M, Dt); // N-42 (s47.road.MirrorStart): the pale one in the mirror when the engine starts
	FAct& A = Act();
	FS47FreeformSession* F = Live(M);
	if (!F)
	{
		if (A.Phase != EPhase::None) End(A, TEXT("not in play"));
		if (Car().Body.IsValid() || Car().bRadio || Car().bRects) DropCar(M);
		// N-60: the pale one south of the cairn down quietly, and the lamp's flicker it left given back
		if (South().Phase == ESouth::Stands)
			SouthOver(M, South(), ESouth::None, South().bGlanced ? TEXT("the pale one from the south taken down (not in play)")
				: TEXT("the pale one from the south taken down (not in play), never looked at, given back"), false, !South().bGlanced);
		if (South().FlickFor > 0) { South().FlickFor = 0; if (FS47Flashlight* L = HandLamp(M)) L->Flicker(0, SouthFlick); }
		return;
	}
	if (A.Phase != EPhase::None && !On(Def(A.Kind))) { End(A, Def(A.Kind).bRoad ? TEXT("s47.anchor.Road 0") : TEXT("s47.anchor.Saro 0")); return; }
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	if (F->Held() || M->ModalOpen()) Dt = 0; // (a pause, a menu or a paper stops its clocks; it never lets an act go)
	const int32 Night = FS47FreeformSession::NightOf(F->Clock()), Seed = F->Seed();
	const double Hour = HourOf(F->Clock());
	const double LoudHour = FS47Happenings::NightHour(F->Clock());
	StepCar(M, F, Dt); // N-53 (s47.anchor.InspectorCar): before the acts, so the searching light finds the car standing
	StepSouth(M, F, Dt); // N-60 (s47.anchor.CairnSouth): night 28 at the cairn, once the act on the rise is over

	// ---- no act up: the Seats ----
	if (A.Phase == EPhase::None)
	{
		for (const FDef& D : All())
		{
			if (!On(D)) continue;
			double Px = 0, Pz = 0;
			if (!PlayerAt(M, D, Px, Pz)) continue;
			SayResolve(M, D);
			FSession& Sd = Session();
			if (!OpenOn(D, Night, Hour) || !Free(D.Act, Seed, Night) || !OnItsSeat(M, D, 0) || !FarEnough(M, D)) { Sd.SeatFor[int32(D.Act)] = 0; continue; }
			// (review) on the Seat DebounceS before anything is built: no build and teardown at its edge
			Sd.SeatFor[int32(D.Act)] += FMath::Max(Dt, 0.);
			if (Sd.SeatFor[int32(D.Act)] < DebounceS) continue;
			if (!S47LoudSlots::May(S47LoudSlots::ESys::Glimpse, Night, LoudHour, false, D.Key))
			{
				FSession& Ss = Session();
				if (Ss.RefusedNight[int32(D.Act)] != Night) { Ss.RefusedNight[int32(D.Act)] = Night; UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: waits on its Seat, the night's loud book says not now (%s)"), D.Id, *S47LoudSlots::Readout()); }
				continue;
			}
			Sd.SeatFor[int32(D.Act)] = 0;
			A = FAct();
			A.Kind = D.Act; A.Phase = EPhase::Pending; A.Night = Night;
			const FPlace P = PlaceOf(D);
			const FVector Se = SceneOf(M, D, P.SeatX, P.SeatZ);
			A.Seat = FVector(Se.X, M->Player->FloorY, Se.Z);
			if (!StagePoint(M, D, A.Stage, A.Ground)) { A = FAct(); return; }
			A.Drawn = A.Stage;
			Build(M, A);
			A.G->SetVisible(false);
			Lit(A, false); // (nothing lit before it shows)
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the player is on the Seat, night %d %02d:%02d; its %s waits to show out of view (%s)"), D.Id, Night,
				int32(Hour), int32(FMath::Fmod(Hour * 60., 60.)), ActName(D.Act), P.bFromMarks ? TEXT("from the marks") : TEXT("the anchor's own table"));
			break;
		}
		if (A.Phase == EPhase::None) return;
	}

	const FDef& D = Def(A.Kind);
	double SeeMin = 0, SeeMax = 0; int32 Rest = 0; bool bIn = false;
	AnchorNumbers(D, SeeMin, SeeMax, Rest, bIn);
	const bool bPending = A.Phase == EPhase::Pending;
	const bool bOnSeat = OnItsSeat(M, D, bPending ? 0. : D.bRoad ? LeaveRoadM : LeaveSaroM);
	// (review) off the Seat a moment before it showed: kept DebounceS, nothing drawn, before it is dropped
	if (bPending && !bOnSeat)
	{
		A.OffSeatFor += FMath::Max(Dt, 0.);
		if (A.OffSeatFor < DebounceS) return;
	}
	if (bOnSeat) A.OffSeatFor = 0;
	if (!bOnSeat)
	{
		End(A, bPending ? TEXT("the player left the Seat before it showed; nothing spent") : TEXT("the player left the Seat"));
		return;
	}
	if (A.Night != Night) { End(A, TEXT("the night is over")); return; }

	FVector Pts[3];
	if (bPending)
	{
		if (!OpenOn(D, Night, Hour)) { End(A, TEXT("its hours are over before it showed; nothing spent")); return; }
		A.OnSeatFor += Dt;
		if (!FarEnough(M, D)) return;
		Points(A, Pts);
		const S47Gaze::FSight Hid = SightOf(M, Pts, HiddenDeg, SeeMax * 1.6);
		const bool bOut = !(Hid.bInCone && Hid.bClear);
		const bool bNow = bOut || (FarLight(D.Act) && A.OnSeatFor >= FarLightS);
		if (!bNow) return;
		if (!S47LoudSlots::May(S47LoudSlots::ESys::Glimpse, Night, LoudHour, false, D.Key)) return; // (asked again: the book may have changed)
		S47LoudSlots::Took(S47LoudSlots::ESys::Glimpse, Night, false, D.Key);
		Use(A.Kind, Seed, Night);
		// N-41: the hide counted (this game's, saved with the acts); the second time at the same hide it will come in
		if (const int32 Slot = HideSlot(A.Kind); Slot >= 0)
		{
			FUse& U = Uses();
			int32 Before[HideSlots];
			for (int32 I = 0; I < HideSlots; ++I) Before[I] = U.Hid[I];
			// (review) s47.hide.Checked 0: nothing counted and a prime kept; the prime never goes into the saved count
			if (CheckedOn())
			{
				if (PrimeFlag()) { Before[Slot] = FMath::Max(1, Before[Slot]); PrimeFlag() = false; }
				U.Hid[Slot] = FMath::Min(U.Hid[Slot] + 1, 99);
			}
			A.CheckTimes = Before[Slot] + 1;
			A.bChecks = CheckedOn() && ChecksHide(TArrayView<const int32>(Before, HideSlots), Slot, Night);
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the %d%s time the tall one stands at this hide%s"), D.Id, A.CheckTimes, Nth(A.CheckTimes),
				A.bChecks ? TEXT("; it will come in to it") : CheckedOn() ? TEXT("") : TEXT(" (s47.hide.Checked 0)"));
		}
		A.Phase = EPhase::Shown; A.Age = 0;
		A.W.Begin();
		A.Gaze.Begin(D.Id, KindOf(D), D.bRoad ? TEXT("road") : TEXT("saro"), Night);
		A.G->SetVisible(true);
		Lit(A, true);
		if (A.RealPhone && !A.bRealHidden) { A.RealPhone.SetVisible(false); A.bRealHidden = true; } // (its stand-in takes its place, out of view)
		if (D.Act == EAct::DoorStand || D.Act == EAct::NookPass) StepSound(M, A.Ground, .55f);
		if (D.Act == EAct::WagonSearch) StepCar(M, F, 0.); // N-53 (review): the car on the act's own frame, so the circle starts round both
		UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: shows (%s, %.0f deg off the view%s), %.0f m from the player, waiting up to %.0f s for the gaze"), D.Id, ActName(D.Act),
			Hid.OffDeg, bOut ? TEXT(", out of it") : TEXT(", coming up slowly"), FVector::Dist(S47Three::ToThree(M->Player->EyeUE()), A.Stage), D.WaitS);
	}

	// ---- shown, going ----
	A.Age += Dt;
	if (A.Phase == EPhase::Going) A.GoAge += Dt;
	Pose(M, A, Dt);
	Points(A, Pts);
	const S47Gaze::FSight S = SightOf(M, Pts, S47Gaze::GlanceDeg, SeeMax * 1.6);
	A.Gaze.Tick(Dt, S);
	if (A.Phase == EPhase::Shown || A.Phase == EPhase::Checks)
	{
		FVector Ue[3];
		for (int32 I = 0; I < 3; ++I) Ue[I] = S47Three::ToUE(Pts[I]);
		S47PhotoGaze::Stands(D.Id, A.Night, TArrayView<const FVector>(Ue, 3), SeeMax * 160., 120., TArrayView<UPrimitiveComponent* const>(), !D.bRoad && !bIn && IndoorsNow(M));
	}
	if (A.Phase == EPhase::Checks)
	{
		// N-41: in toward the hide, lowered, standing; out of hiding, it goes as before
		A.CheckAge += Dt;
		if (A.CheckAge < CheckWalkS)
		{
			A.StepIn -= Dt;
			if (A.StepIn <= 0) { A.StepIn = .85; StepSound(M, A.Drawn, .5f); }
		}
		if (!Hidden(M))
		{
			A.Phase = EPhase::Going; A.GoAge = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (the player came out of hiding while it came in, %.1f s)"), D.Id, A.CheckAge);
			return;
		}
		if (A.CheckAge >= CheckWalkS + CheckLowS + CheckHoldS)
		{
			A.Phase = EPhase::Going; A.GoAge = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (it has looked at the hide %.1f s)"), D.Id, CheckHoldS);
		}
		return;
	}
	if (A.Phase == EPhase::Shown)
	{
		if (D.Act == EAct::Handset && A.W.Shown < 0)
		{
			A.HissIn -= Dt;
			if (A.HissIn <= 0) { A.HissIn = 5.; Hiss(M, A.Drawn); }
		}
		if (D.bHide && !Hidden(M))
		{
			A.Phase = EPhase::Going; A.GoAge = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (the player came out of hiding)"), D.Id);
			return;
		}
		if (!FarEnough(M, D))
		{
			A.Phase = EPhase::Going; A.GoAge = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (the player came nearer than %.0f m)"), D.Id, SeeMin);
			return;
		}
		if (A.W.Step(Dt, A.Gaze.Secs, D.WaitS, D.ShowS))
		{
			if (A.bChecks)
			{
				FString Why;
				A.CheckInM = RoomIn(M, A, Why);
				if (A.CheckInM >= .3)
				{
					A.Phase = EPhase::Checks; A.CheckAge = 0; A.StepIn = 0;
					UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: the tall one comes in to the hide it found before (%d%s time, %.1f m in, %.1f s)%s"), D.Id, A.CheckTimes, Nth(A.CheckTimes),
						A.CheckInM, CheckHoldS, A.CheckInM < CheckInM - .01 ? *FString::Printf(TEXT(" (%s)"), *Why) : TEXT(""));
					return;
				}
				UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: no room to come in to the hide (%.2f m, %s); it goes as before"), D.Id, A.CheckInM, *Why);
				A.CheckInM = 0;
			}
			A.Phase = EPhase::Going; A.GoAge = 0;
			if (D.Act == EAct::NookPass) StepSound(M, A.Drawn, .6f);
			UE_LOG(LogTemp, Display, TEXT("S47: anchor %s: goes (%s after %.1f s)"), D.Id, A.W.Shown >= 0 ? TEXT("seen") : TEXT("the wait is over"), A.W.Wait);
		}
		return;
	}
	bool bGone = A.GoAge >= D.GoS;
	if (GoesUnseen(D.Act)) bGone |= !(S.bInCone && S.bClear);
	// (review) the phone's stand-in gives the real phone back only out of view, as it came
	if (bGone && D.Act == EAct::Handset)
	{
		const S47Gaze::FSight Hid = SightOf(M, Pts, HiddenDeg, SeeMax * 1.6);
		bGone = !(Hid.bInCone && Hid.bClear);
	}
	if (bGone) End(A, TEXT("gone"));
}

void S47AnchorActs::ResetSession()
{
	using namespace S47AnchorActsLocal;
	End(Act(), TEXT("session start or Continue"));
	Act() = FAct();
	DropCar(nullptr); // N-53: the car is built again from the game's own saved night
	Car().SaidNight = 0;
	Session() = FSession();
	PrimeFlag() = false; // (N-41: a prime is for the game it was given in)
	// N-60: the pale one south of the cairn down (its gaze line written); a flicker it left is given back on the next frame of play
	{
		FSouth& S = South();
		const bool bFlick = S.FlickFor > 0;
		Clear(S.Fig);
		S = FSouth();
		S.FlickFor = bFlick ? 1e-3 : 0.;
	}
}

S47J::FObj S47AnchorActs::Save()
{
	const S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	S47J::FObj O;
	for (int32 I = 0; I < int32(EAct::Num); ++I)
	{
		if (U.Night[I] <= 0) continue;
		if (!O.IsValid()) { O = S47J::New(); S47J::Set(O, TEXT("seed"), U.Seed); }
		S47J::Set(O, Def(EAct(I)).Key, U.Night[I]);
	}
	// N-41: the hides' counts, by the act's key ("hid:saro:desk_hide")
	for (int32 I = 0; I < int32(EAct::Num); ++I)
	{
		const int32 Slot = HideSlot(EAct(I));
		if (Slot < 0 || U.Hid[Slot] <= 0) continue;
		if (!O.IsValid()) { O = S47J::New(); S47J::Set(O, TEXT("seed"), U.Seed); }
		S47J::Set(O, *(FString(TEXT("hid:")) + Def(EAct(I)).Key), U.Hid[Slot]);
	}
	// N-60: the night the pale one stood south of the cairn (once a game)
	if (U.South > 0)
	{
		if (!O.IsValid()) { O = S47J::New(); S47J::Set(O, TEXT("seed"), U.Seed); }
		S47J::Set(O, S47AnchorActsLocal::SouthId, U.South);
	}
	return O;
}

void S47AnchorActs::Load(const S47J::FObj& O)
{
	S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	U = S47AnchorActsLocal::FUse();
	if (!O.IsValid()) return;
	U.Seed = S47J::Int(O, TEXT("seed"));
	for (int32 I = 0; I < int32(EAct::Num); ++I) U.Night[I] = FMath::Max(0, S47J::Int(O, Def(EAct(I)).Key));
	for (int32 I = 0; I < int32(EAct::Num); ++I)
		if (const int32 Slot = HideSlot(EAct(I)); Slot >= 0) U.Hid[Slot] = FMath::Clamp(S47J::Int(O, *(FString(TEXT("hid:")) + Def(EAct(I)).Key)), 0, 99);
	U.South = FMath::Max(0, S47J::Int(O, S47AnchorActsLocal::SouthId)); // N-60 (an older save: none)
}

bool S47AnchorActs::CheckedOn() { return S47AnchorActsLocal::CvChecked.GetValueOnGameThread() != 0; }
int32 S47AnchorActs::HideSlot(EAct A) { return A == EAct::DoorStand ? 0 : A == EAct::NookPass ? 1 : -1; }
bool S47AnchorActs::ChecksHide(TArrayView<const int32> UsedBefore, int32 SpotNow, int32 Night)
{
	return Night >= 17 && UsedBefore.IsValidIndex(SpotNow) && UsedBefore[SpotNow] >= 1; // (the hides' nights are 17-26; its hours are OpenOn's, 23:00 on)
}
double S47AnchorActs::CheckInOf(const FVector2D& Stage, const FVector2D& Seat, double SeeMin)
{
	return FMath::Clamp(FVector2D::Distance(Stage, Seat) - FMath::Max(CheckClearM, FMath::IsFinite(SeeMin) ? SeeMin : CheckClearM), 0., CheckInM);
}
int32 S47AnchorActs::HidCount(int32 Slot) { return Slot >= 0 && Slot < HideSlots ? S47AnchorActsLocal::Uses().Hid[Slot] : 0; }

// ---- N-53: the inspector's car by wagon 23 ----
bool S47AnchorActs::InspectorCarOn() { return S47AnchorActsLocal::CvInspectorCar.GetValueOnGameThread() != 0; }
bool S47AnchorActs::CarShown(int32 Night, bool bAct25Shown)
{
	return bAct25Shown && Night >= InspectorNight && Night <= InspectorLastNight;
}
bool S47AnchorActs::CarDoorIsOpen(int32 Night) { return Night == InspectorNight; }
uint32 S47AnchorActs::CarParts(bool bOn, int32 Night, bool bAct25Shown)
{
	if (!bOn || !CarShown(Night, bAct25Shown)) return 0u;
	return CarDoorIsOpen(Night) ? uint32(CarBody | CarDoorOpen | CarCabin | CarRadio | CarNote) : uint32(CarBody | CarDoorShut | CarNote);
}
bool S47AnchorActs::Act25Shown(int32 Seed)
{
	const S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	return U.Seed == Seed && U.Night[int32(EAct::WagonSearch)] == InspectorNight;
}
void S47AnchorActs::InspectorNote(FString& OutHis, FString& OutOther)
{
	// His two lines, then four in another hand, about him; the last one about the player. English; none of the banned words; no digits
	// that make the station's number.
	OutHis = TEXT("11:05. Light low over the flat.\nGoing to look. Radio on.");
	OutOther = TEXT("He came alone.\nHe left the door open.\nHe asked if the array moves.\nNext: the operator.");
}
bool S47AnchorActs::InspectorCarRoad(double& OutX, double& OutZ)
{
	const S47RoadAnchors::FAnchor& A = S47RoadAnchors::Get(S47RoadAnchors::EAnchor::Wagon23);
	const double Side = A.StageX < 0 ? 1. : -1.; // (toward the highway, x 0)
	OutX = A.StageX + Side * CarSideM;
	OutZ = A.StageZ + CarAlongM;
	return true;
}
void S47AnchorActs::MarkAct25Shown(int32 Seed)
{
	S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	if (U.Seed != Seed) { U = S47AnchorActsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(EAct::WagonSearch)] = InspectorNight;
}

bool S47AnchorActs::InspectorCarSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s inspector car: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// its nights: 25 only with the act, 26-28 standing, never 24 nor 29 on
	{
		bool bNights = CarShown(25, true) && !CarShown(25, false) && !CarShown(24, true) && !CarShown(29, true) && !CarShown(30, true);
		for (int32 N = 26; N <= 28; ++N) bNights &= CarShown(N, true) && !CarShown(N, false);
		for (int32 N = 1; N <= 24; ++N) bNights &= !CarShown(N, true);
		Check(bNights, TEXT("night 25 only once the light at the wagon has shown, 26-28 still standing, never 24 nor 29 and after, never without the act"));
	}
	// the door: open only on 25
	{
		bool bDoor = CarDoorIsOpen(25);
		for (int32 N = 1; N <= 30; ++N) if (N != 25) bDoor &= !CarDoorIsOpen(N);
		Check(bDoor, TEXT("the driver's door open only on night 25"));
	}
	// the parts, and the switch
	{
		const uint32 P25 = CarParts(true, 25, true), P27 = CarParts(true, 27, true);
		const bool b25 = (P25 & CarBody) && (P25 & CarDoorOpen) && !(P25 & CarDoorShut) && (P25 & CarCabin) && (P25 & CarRadio) && (P25 & CarNote);
		const bool b27 = (P27 & CarBody) && (P27 & CarDoorShut) && !(P27 & CarDoorOpen) && !(P27 & CarCabin) && !(P27 & CarRadio) && (P27 & CarNote);
		Check(b25 && b27, TEXT("25: body, door open, the cab lit, the radio, the notebook; 26-28: body, door shut, the notebook, no light, no sound"));
		bool bOff = true;
		for (int32 N = 1; N <= 30; ++N) bOff &= CarParts(false, N, true) == 0u && CarParts(false, N, false) == 0u;
		Check(bOff && CarParts(true, 24, true) == 0u && CarParts(true, 29, true) == 0u && CarParts(true, 26, false) == 0u,
			TEXT("s47.anchor.InspectorCar 0: no parts on any night; on: none on 24 nor 29, none without the act"));
	}
	// the notebook's words (player text): English, none of the banned words, never the station's number
	{
		FString His, Other;
		InspectorNote(His, Other);
		const FString All = (His + TEXT(" ") + Other).ToLower();
		static const TCHAR* const Banned[] = { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour"), TEXT("silhouette"), TEXT("alien"), TEXT("ufo"),
			TEXT("saucer"), TEXT("abduct"), TEXT("cable"), TEXT("thermos"), TEXT("47") };
		bool bClean = !His.IsEmpty() && !Other.IsEmpty();
		for (const TCHAR* W : Banned) bClean &= !All.Contains(W);
		bool bAscii = true;
		for (const TCHAR Ch : All) bAscii &= Ch == TEXT('\n') || (Ch >= 32 && Ch < 127);
		Check(bClean && bAscii && Other.Contains(TEXT("operator")), TEXT("the notebook: his two lines and four in another hand ending on the operator; plain English, no banned word, no 47"));
	}
	// where it stands: off the wagon toward the highway, clear of the wagon's own collider, the searching light going round both
	{
		double X = 0, Z = 0;
		InspectorCarRoad(X, Z);
		const S47RoadAnchors::FAnchor& A = S47RoadAnchors::Get(S47RoadAnchors::EAnchor::Wagon23);
		const double Apart = FVector2D::Distance(FVector2D(X, Z), FVector2D(A.StageX, A.StageZ));
		const double WagonReach = 2.72, CarReach = 2.75; // (the wagon's rect at its heading 1.15, half; the car's longest half, turned)
		Check(Apart - WagonReach - CarReach >= 1. && FMath::Abs(X) < FMath::Abs(A.StageX) && Apart * .5 < CircleM * .6 && Apart * .5 + CarReach < CircleM,
			FString::Printf(TEXT("the car %.1f m from the wagon toward the highway, a metre or more clear of it; the circle (%.0f m, its lamp at %.0f m) round both"), Apart, CircleM, CircleM * .6));
	}
	// the act's own saved night carries it (Continue): nothing new is saved
	{
		const S47AnchorActsLocal::FUse Was = S47AnchorActsLocal::Uses();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		const bool bNone = !Act25Shown(4711);
		MarkAct25Shown(4711);
		const S47J::FObj O = Save();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		Load(O);
		const bool bBack = Act25Shown(4711) && !Act25Shown(4712);
		Load(S47J::FObj());
		const bool bOld = !Act25Shown(4711);
		S47AnchorActsLocal::Uses() = Was;
		Check(bNone && bBack && bOld, TEXT("standing on 26-28 from the act's own saved night (road:wagon23 = 25, this game's seed); an older save without it: no car"));
	}
	return bOk;
}

// ---- N-60: the pale one from the south at the cairn ----
bool S47AnchorActs::CairnSouthOn() { return S47AnchorActsLocal::CvCairnSouth.GetValueOnGameThread() != 0; }
bool S47AnchorActs::SouthDue(int32 Night, bool bRiseOver, double DistToStage)
{
	return Night == SouthNight && bRiseOver && FMath::IsFinite(DistToStage) && DistToStage >= 0 && DistToStage <= SouthReachM;
}
double S47AnchorActs::SouthAlong(const FVector2D& Stage, const FVector2D& Player, double Pick01)
{
	double Along = SouthNearM + (SouthFarM - SouthNearM) * FMath::Clamp(FMath::IsFinite(Pick01) ? Pick01 : 0., 0., 1.);
	// (road-local +z is south) pushed farther till it is SouthMinM off the player, never past SouthFarM
	while (Along < SouthFarM && FVector2D::Distance(Stage + FVector2D(0, Along), Player) < SouthMinM) Along = FMath::Min(SouthFarM, Along + .25);
	return Along;
}
S47AnchorActs::ESouth S47AnchorActs::SouthNext(ESouth Now, bool bDue, bool bHad, bool bOutOfView, double LookedS, double PlayerM, bool bNightOver, bool bLeft, bool bGlanced)
{
	switch (Now)
	{
	case ESouth::None: return bDue && !bHad && bOutOfView && PlayerM >= SouthMinM ? ESouth::Stands : ESouth::None;
	case ESouth::Stands:
		if (LookedS >= SouthSeenS || PlayerM < SouthMinM || bNightOver) return ESouth::Gone;
		if (bLeft) return bGlanced ? ESouth::Gone : ESouth::None;
		return ESouth::Stands;
	default: return ESouth::Gone;
	}
}
bool S47AnchorActs::SouthHasBody(ESouth Now) { return Now == ESouth::Stands; }
bool S47AnchorActs::SouthHad(int32 Seed)
{
	const S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	return U.Seed == Seed && U.South > 0;
}
void S47AnchorActs::MarkRiseShown(int32 Seed, bool bForgetSouth)
{
	S47AnchorActsLocal::FUse& U = S47AnchorActsLocal::Uses();
	if (U.Seed != Seed) { U = S47AnchorActsLocal::FUse(); U.Seed = Seed; }
	U.Night[int32(EAct::RiseFigure)] = SouthNight;
	if (bForgetSouth)
	{
		U.South = 0;
		S47AnchorActsLocal::FSouth& S = S47AnchorActsLocal::South();
		if (S.Phase == ESouth::Gone) S.Phase = ESouth::None; // (F10: again in this session)
	}
}

bool S47AnchorActs::CairnSouthSelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s cairn south: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// due: night 28 only, only after the act on the rise, only right at the cairn
	{
		bool bNights = SouthDue(28, true, 2.);
		for (int32 N = 1; N <= 30; ++N) if (N != 28) bNights &= !SouthDue(N, true, 2.);
		Check(bNights && !SouthDue(28, false, 2.) && SouthDue(28, true, 4.) && SouthDue(28, true, 0.) && !SouthDue(28, true, 4.1) && !SouthDue(28, true, 40.)
			&& !SouthDue(28, true, -1.) && Def(EAct::RiseFigure).Nights[0] == SouthNight && Def(EAct::RiseFigure).Nights[1] == 0,
			TEXT("due on night 28 only (the rise's own night), only once the act on the rise is over, only within 4 m of the cairn's Stage"));
	}
	// the place: 10 to 14 m south of the Stage, never under 8 m from a player anywhere within the reach
	{
		const FVector2D St(-320, 430);
		bool bSpan = true, bFar = true;
		double Least = 1e9;
		for (double Pick = 0; Pick <= 1.0001; Pick += .125)
			for (int32 K = 0; K < 32; ++K)
				for (const double R : { 0., 2., 4. })
				{
					const FVector2D Pl = St + FVector2D(FMath::Cos(K * UE_DOUBLE_PI / 16.), FMath::Sin(K * UE_DOUBLE_PI / 16.)) * R;
					const double A = SouthAlong(St, Pl, Pick);
					const double D = FVector2D::Distance(St + FVector2D(0, A), Pl);
					bSpan &= A >= SouthNearM - 1e-9 && A <= SouthFarM + 1e-9;
					bFar &= D >= SouthMinM;
					Least = FMath::Min(Least, D);
				}
		Check(bSpan && bFar && FMath::IsNearlyEqual(SouthAlong(St, St, 0.), SouthNearM) && FMath::IsNearlyEqual(SouthAlong(St, St, 1.), SouthFarM)
			&& FMath::IsNearlyEqual(SouthAlong(St, St + FVector2D(0, 4), 0.), 12.) && SouthAlong(St, St, std::numeric_limits<double>::quiet_NaN()) == SouthNearM,
			FString::Printf(TEXT("it stands 10-14 m south of the Stage (road-local +z), pushed farther from a player near its line; never under 8 m (least %.1f m)"), Least));
		Check(S47AnchorActsLocal::SouthPick(4711) >= 0 && S47AnchorActsLocal::SouthPick(4711) < 1 && S47AnchorActsLocal::SouthPick(-4711) < 1 && S47AnchorActsLocal::SouthPick(4711) == S47AnchorActsLocal::SouthPick(4711),
			TEXT("where in the span: the game's own seed, the same each time"));
	}
	// the phases: comes only due, not had, out of view; 1.5 s in the gaze, or nearer than 8 m, and it is gone; gone stays gone
	{
		using E = ESouth;
		const bool bCome = SouthNext(E::None, true, false, true, 0, 11, false, false, false) == E::Stands
			&& SouthNext(E::None, true, false, false, 0, 11, false, false, false) == E::None   // in view: it waits
			&& SouthNext(E::None, false, false, true, 0, 11, false, false, false) == E::None   // not due
			&& SouthNext(E::None, true, true, true, 0, 11, false, false, false) == E::None     // had this game
			&& SouthNext(E::None, true, false, true, 0, 7.9, false, false, false) == E::None;  // never placed under 8 m
		Check(bCome, TEXT("it comes only when due, not yet had in this game, its spot out of the view, 8 m or more off"));
		const bool bStand = SouthNext(E::Stands, true, true, false, 1.4, 11, false, false, true) == E::Stands
			&& SouthNext(E::Stands, true, true, false, 1.5, 11, false, false, true) == E::Gone
			&& SouthNext(E::Stands, true, true, false, 0, 7.9, false, false, false) == E::Gone
			&& SouthNext(E::Stands, true, true, false, 0, 11, true, false, false) == E::Gone
			&& SouthNext(E::Stands, false, true, false, 0, 30, false, true, true) == E::Gone
			&& SouthNext(E::Stands, false, true, false, 0, 30, false, true, false) == E::None;
		Check(bStand, TEXT("it stands till 1.5 s in the gaze, then is gone; gone too the moment the player is under 8 m, or the night is over; walked off never glancing at it: given back"));
		bool bOnce = true;
		for (int32 I = 0; I < 16; ++I) bOnce &= SouthNext(E::Gone, (I & 1) != 0, false, (I & 2) != 0, 0, 11, false, (I & 4) != 0, (I & 8) != 0) == E::Gone;
		Check(bOnce && SouthHasBody(E::Stands) && !SouthHasBody(E::Gone) && !SouthHasBody(E::None),
			TEXT("gone stays gone; no body before it stands nor after it is gone"));
	}
	// once a game: saved with the acts, Continue keeps it; another game's seed or an older save has not had it
	{
		const S47AnchorActsLocal::FUse Was = S47AnchorActsLocal::Uses();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		const bool bNone = !SouthHad(4711);
		MarkRiseShown(4711, true);
		const bool bRise = S47AnchorActsLocal::Uses().Night[int32(EAct::RiseFigure)] == SouthNight && !SouthHad(4711);
		S47AnchorActsLocal::Uses().South = SouthNight;
		const S47J::FObj O = Save();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		Load(O);
		const bool bBack = SouthHad(4711) && !SouthHad(4712) && S47AnchorActsLocal::Uses().Night[int32(EAct::RiseFigure)] == SouthNight;
		Load(S47J::FObj());
		const bool bOld = !SouthHad(4711);
		S47AnchorActsLocal::Uses() = Was;
		Check(bNone && bRise && bBack && bOld, TEXT("once a game: the night it stood is saved with the acts by the game's seed and loaded back (Continue); an older save: not had"));
	}
	// its gaze line counts the night a near one (N-42): a figure's, within 40 m
	{
		const double Farthest = FVector2D(SouthReachM, SouthFarM).Size();
		Check(FCString::Strcmp(S47AnchorActsLocal::SouthId, TEXT("road:cairn_south")) == 0 && Farthest <= 40. && SouthMinM >= 8. && SouthSeenS > S47Gaze::SeenSecs,
			FString::Printf(TEXT("its gaze line road:cairn_south is a figure's at most %.1f m off (40 m or under, so the mirror at the engine start reads it), and 1.5 s in the gaze can make it seen"), Farthest));
	}
	return bOk;
}

bool S47AnchorActs::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s anchor acts: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the list: every anchor that was data only has an act; keys unique; ranges
	{
		bool bKeys = true, bRanges = true, bOrder = true, bNear = true, bAnchor = true;
		TSet<FString> Keys;
		TSet<FString> Ids;
		for (int32 I = 0; I < All().Num(); ++I)
		{
			const FDef& D = All()[I];
			bOrder &= int32(D.Act) == I;
			bKeys &= !Keys.Contains(D.Key) && FindKey(D.Key) == &D && FString(D.Key).StartsWith(D.Id);
			Keys.Add(D.Key); Ids.Add(D.Id);
			double SeeMin = 0, SeeMax = 0; int32 Rest = 0; bool bIn = false;
			AnchorNumbers(D, SeeMin, SeeMax, Rest, bIn);
			const TCHAR* AnchorId = D.bRoad ? S47RoadAnchors::Def(S47RoadAnchors::EAnchor(D.Anchor)).Id : S47SaroAnchors::Def(S47SaroAnchors::EAnchor(D.Anchor)).Id;
			const int32 FromNight = D.bRoad ? S47RoadAnchors::Def(S47RoadAnchors::EAnchor(D.Anchor)).FromNight : S47SaroAnchors::Def(S47SaroAnchors::EAnchor(D.Anchor)).FromNight;
			const bool bWired = D.bRoad ? S47RoadAnchors::Def(S47RoadAnchors::EAnchor(D.Anchor)).bWired : S47SaroAnchors::Def(S47SaroAnchors::EAnchor(D.Anchor)).bWired;
			bAnchor &= FString(AnchorId) == D.Id && !bWired && D.Nights[0] >= FromNight;
			bRanges &= D.Nights[0] >= 1 && D.FromHour >= 19 && D.UntilHour > D.FromHour && D.UntilHour <= 32 && D.WaitS > 0 && D.WaitS <= 20 && D.ShowS > 0 && D.GoS > 0
				&& D.Cost >= 1 && D.Cost <= 4 && D.Text && SeeMin < SeeMax;
			for (int32 N = 1; N < MaxNights && D.Nights[N] > 0; ++N) bRanges &= D.Nights[N] - D.Nights[N - 1] > Rest; // (its own nights never in its rest)
			if (D.bFigure) bNear &= D.FromHour >= 22 && D.Nights[0] >= 5 && D.Cost >= 2;
		}
		Check(All().Num() == 12 && bOrder && bKeys && Ids.Num() == 11, TEXT("eleven anchors that were data only (seven of SARO's, four of the road's) each have an act, wagon 23 two; keys unique"));
		Check(bAnchor, TEXT("each act on an anchor not wired before, from the anchor's own first night"));
		Check(bRanges, TEXT("their nights, hours (19:00 to 08:00), a wait of at most 20 s, a cost 1-4; an anchor's nights never inside its own rest"));
		Check(bNear, TEXT("the bodies from 22:00 and night 5 at the earliest, priced 2 or more"));
		uint32 SaroN = 0, RoadN = 0;
		for (const FDef& D : All()) (D.bRoad ? RoadN : SaroN) |= 1u << D.Anchor;
		Check(SaroN == ((1u << int32(S47SaroAnchors::EAnchor::Num)) - 1) - (1u << int32(S47SaroAnchors::EAnchor::CtrlWindow)) - (1u << int32(S47SaroAnchors::EAnchor::YardLampEdge)) - (1u << int32(S47SaroAnchors::EAnchor::HallServiceDoor))
			&& RoadN == ((1u << int32(S47RoadAnchors::EAnchor::Num)) - 1) - (1u << int32(S47RoadAnchors::EAnchor::CountyBend)) - (1u << int32(S47RoadAnchors::EAnchor::Rearview)) - (1u << int32(S47RoadAnchors::EAnchor::StartMirror)),
			TEXT("with the wired five, every one of SARO's ten and the road's six anchors plays"));
	}
	// the nights and the hours
	{
		const FDef& Hp = Def(EAct::Handprint);
		const FDef& Dk = Def(EAct::DoorStand);
		const FDef& Wl = Def(EAct::WagonLights);
		const FDef& Ph = Def(EAct::Handset);
		const FDef& Mk = Def(EAct::MarkInSky);
		Check(OpenOn(Hp, 14, 6.) && !OpenOn(Hp, 14, 5.) && !OpenOn(Hp, 14, 23) && !OpenOn(Hp, 13, 6), TEXT("the handprint on night 14's morning, 05:30 to 08:00"));
		Check(OpenOn(Dk, 17, 23.5) && OpenOn(Dk, 21, 3.5) && !OpenOn(Dk, 17, 22.5) && !OpenOn(Dk, 18, 23.5) && !OpenOn(Dk, 17, 4.5), TEXT("the desk's tall one on nights 17, 21, 25, 23:00 to 04:00"));
		Check(OpenOn(Wl, 29, 23.2) && !OpenOn(Wl, 25, 23.2) && OpenOn(Def(EAct::WagonSearch), 25, 23.2) && !OpenOn(Def(EAct::WagonSearch), 29, 23.2),
			TEXT("wagon 23: the light searching on 25, the headlights on 29"));
		Check(OpenOn(Ph, 19, 3.2) && OpenOn(Ph, 27, 4.2) && !OpenOn(Ph, 19, 4.6) && !OpenOn(Ph, 19, 2.9), TEXT("the handset on nights 19 and 27, 03:00 to 04:30"));
		Check(OpenOn(Mk, 2, 22.5) && OpenOn(Mk, 13, 2.5) && !OpenOn(Mk, 13, 3.5) && !OpenOn(Mk, 3, 23), TEXT("the three lights in the west on nights 2 and 13, 22:00 to 03:00"));
		FDef Early = Dk; Early.Nights[0] = 3; Early.Nights[1] = 0; Early.FromHour = 20;
		Check(!OpenOn(Early, 3, 23) && ItsNight(Early, 3), TEXT("a body is never open before night 5, whatever its row says"));
		FDef Late = Dk; Late.FromHour = 20;
		Check(!OpenOn(Late, 17, 21.5) && OpenOn(Late, 17, 22.1), TEXT("... nor before 22:00 on its night"));
	}
	// cap and rest (this row once a night, the anchor's own after), save and load
	{
		const S47AnchorActsLocal::FUse Was = S47AnchorActsLocal::Uses();
		const S47J::FObj SaroWas = S47SaroAnchors::Save();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		S47SaroAnchors::Load(S47J::FObj());
		Use(EAct::DoorStand, 4711, 17);
		const bool bCap = !Free(EAct::DoorStand, 4711, 17) && !Free(EAct::DoorStand, 4711, 20) && Free(EAct::DoorStand, 4711, 21) && Free(EAct::NookPass, 4711, 17) && Free(EAct::DoorStand, 4712, 17);
		const S47J::FObj O = Save();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		const bool bEmpty = !Save().IsValid();
		Load(O);
		const bool bBack = S47AnchorActsLocal::Uses().Seed == 4711 && S47AnchorActsLocal::Uses().Night[int32(EAct::DoorStand)] == 17;
		Load(S47J::FObj());
		const bool bOld = S47AnchorActsLocal::Uses().Night[int32(EAct::DoorStand)] == 0;
		S47AnchorActsLocal::Uses() = Was;
		S47SaroAnchors::Load(SaroWas);
		Check(bCap, TEXT("once a night, then the anchor's own rest (shared with the anchor's other uses), for its own game"));
		Check(O.IsValid() && bEmpty && bBack && bOld, TEXT("saved by key and the game's seed; loaded back; an older save (none) frees them"));
		int32 Pts = 0, Earliest = 0;
		Check(CostFor(TEXT("road:wagon23:lights"), Pts, Earliest) && Pts == 2 && Earliest == 29 && CostFor(TEXT("saro:roof_west"), Pts, Earliest) && Pts == 1 && Earliest == 2
			&& !CostFor(TEXT("saro:ctrl_window"), Pts, Earliest) && !CostFor(TEXT("town:church_tower"), Pts, Earliest),
			TEXT("their cost in the night's budget by key (a light far off or a sound 1, a body 2, a body at SARO while hiding 3); not the wired anchors' nor the town's"));
	}
	// the walk into the headlights, the handset's swing
	{
		const FVector Front(10, 0, 20), Along(1, 0, 0);
		const bool bWalk = WalkIn(Front, Along, 7, 0, 4.5).Equals(FVector(17, 0, 20)) && WalkIn(Front, Along, 7, 4.5, 4.5).Equals(Front) && WalkIn(Front, Along, 7, 9, 4.5).Equals(Front)
			&& FVector::Dist(WalkIn(Front, Along, 7, 2, 4.5), Front) < 7.;
		bool bSwing = true;
		for (double T = 0; T < 30; T += .25) bSwing &= FMath::Abs(SwingAt(T)) <= .4;
		Check(bWalk && bSwing && FMath::Abs(SwingAt(.7)) > .1, TEXT("the tall one walks from the side into the headlights and stops there; the handset swings at most 23 degrees"));
	}
	// N-41: the hide that saved the player is checked the second time (s47.hide.Checked)
	{
		const int32 None[HideSlots] = { 0, 0 }, Desk1[HideSlots] = { 1, 0 }, Nook2[HideSlots] = { 0, 2 };
		const auto V = [](const int32 (&C)[HideSlots]) { return TArrayView<const int32>(C, HideSlots); };
		Check(!ChecksHide(V(None), 0, 21) && ChecksHide(V(Desk1), 0, 21) && !ChecksHide(V(Desk1), 1, 22) && ChecksHide(V(Nook2), 1, 26) && !ChecksHide(V(Desk1), -1, 21),
			TEXT("checked: the first time at a hide never, the second time at the same hide yes, the other hide no (its own count)"));
		Check(!ChecksHide(V(Desk1), 0, 16) && !ChecksHide(V(Nook2), 1, 4) && OpenOn(Def(EAct::DoorStand), 21, 23.5) && !OpenOn(Def(EAct::DoorStand), 21, 22.5),
			TEXT("checked: never before night 17, and only in the hide acts' own hours (23:00 on)"));
		Check(HideSlot(EAct::DoorStand) == 0 && HideSlot(EAct::NookPass) == 1 && HideSlot(EAct::Handset) == -1 && Def(EAct::DoorStand).bHide && Def(EAct::NookPass).bHide,
			TEXT("checked: the desk and the nook counted apart, nothing else counted"));
		const S47SaroAnchors::FAnchor& Dk = S47SaroAnchors::Get(S47SaroAnchors::EAnchor::DeskHide);
		const S47SaroAnchors::FAnchor& Nk = S47SaroAnchors::Get(S47SaroAnchors::EAnchor::RecordsNook);
		const double DkMin = S47SaroAnchors::Def(S47SaroAnchors::EAnchor::DeskHide).SeeMin, NkMin = S47SaroAnchors::Def(S47SaroAnchors::EAnchor::RecordsNook).SeeMin;
		const double DkIn = CheckInOf(FVector2D(Dk.StageX, Dk.StageZ), FVector2D(Dk.SeatX, Dk.SeatZ), DkMin), NkIn = CheckInOf(FVector2D(Nk.StageX, Nk.StageZ), FVector2D(Nk.SeatX, Nk.SeatZ), NkMin);
		Check(FMath::IsNearlyEqual(CheckInOf(FVector2D(0, 0), FVector2D(0, 5), 0), CheckInM) && FMath::IsNearlyEqual(CheckInOf(FVector2D(0, 0), FVector2D(0, 1.8), 0), .8)
			&& CheckInOf(FVector2D(0, 0), FVector2D(0, .5), 0) == 0 && FMath::IsNearlyEqual(CheckInOf(FVector2D(0, 0), FVector2D(0, 2.5), 2), .5) && DkIn >= .9 && NkIn >= .9,
			FString::Printf(TEXT("checked: 1.2 m in, never nearer the hide than 1 m nor the anchor's SeeMin (desk %.2f m in, nook %.2f m in, by the tables)"), DkIn, NkIn));
		Check(FCString::Strcmp(S47AnchorActsLocal::Nth(2), TEXT("nd")) == 0 && FCString::Strcmp(S47AnchorActsLocal::Nth(11), TEXT("th")) == 0 && FCString::Strcmp(S47AnchorActsLocal::Nth(21), TEXT("st")) == 0
			&& FCString::Strcmp(S47AnchorActsLocal::Nth(22), TEXT("nd")) == 0 && FCString::Strcmp(S47AnchorActsLocal::Nth(23), TEXT("rd")) == 0 && FCString::Strcmp(S47AnchorActsLocal::Nth(13), TEXT("th")) == 0,
			TEXT("checked: the log's ordinals (2nd, 11th, 13th, 21st, 22nd, 23rd)"));
		// save and load keep the counts (Continue)
		const S47AnchorActsLocal::FUse Was = S47AnchorActsLocal::Uses();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		S47AnchorActsLocal::Uses().Seed = 4711; S47AnchorActsLocal::Uses().Night[int32(EAct::DoorStand)] = 17; S47AnchorActsLocal::Uses().Hid[0] = 1;
		const S47J::FObj O = Save();
		S47AnchorActsLocal::Uses() = S47AnchorActsLocal::FUse();
		Load(O);
		const bool bBack = HidCount(0) == 1 && HidCount(1) == 0 && S47AnchorActsLocal::Uses().Seed == 4711;
		Load(S47J::FObj());
		const bool bOld = HidCount(0) == 0;
		S47AnchorActsLocal::Uses() = Was;
		Check(bBack && bOld, TEXT("checked: the hides' counts are saved with the acts and loaded back (an older save: none)"));
		// the fold: its head CheckLowM lower at full
		const double Top = S47AnchorActsLocal::FigureTop * S47AnchorActsLocal::HideFigureScale;
		const double Head = Top * S47AnchorActsLocal::FoldAt(1.) * FMath::Cos(S47AnchorActsLocal::CheckLean);
		Check(FMath::IsNearlyEqual(Top - Head, CheckLowM, .001) && S47AnchorActsLocal::FoldAt(0.) == 1. && S47AnchorActsLocal::FoldAt(1.) > .7,
			FString::Printf(TEXT("checked: lowered, its head %.2f m down (folded to %.2f, leaning), the feet on the floor"), Top - Head, S47AnchorActsLocal::FoldAt(1.)));
	}
	{
		const bool bWas = S47AnchorActsLocal::TestOffFlag();
		TestOff(true); const bool bHeldOff = !On(Def(EAct::Handprint)) && !On(Def(EAct::GlowBehind)); TestOff(bWas);
		Check(bHeldOff, TEXT("a test holds the acts off; s47.anchor.Saro and s47.anchor.Road switch them as their anchors"));
	}
	return bOk;
}
