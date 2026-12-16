#include "S47WorldLife.h"
#include "S47CountyMap.h"
#include "S47Atmos.h"
#include "S47Freeform.h"
#include "S47Weather.h"
#include "S47FreeformTerrain.h"
#include "S47TownLayer.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "S47Audio.h"
#include "S47Bodycam.h"
#include "S47DevWaves.h"
#include "S47Flora.h"
#include "S47Flow.h"
#include "S47Geo.h"
#include "S47GroundCover.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47MidnightShift.h"
#include "S47Night.h"
#include "S47NightLife.h"
#include "S47OldRoadLayout.h"
#include "S47RoadEdge.h"
#include "S47RoadShape.h"
#include "S47RoadTerrain.h"
#include "S47Seen.h"
#include "S47Sky.h"
#include "S47OrbAscent.h"
#include "S47SkyEventSpec.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47Picture.h"
#include "S47Ultra.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47Wind.h"
#include "S47WindowLight.h"
#include "S47World.h"
#include "UObject/UObjectIterator.h"

#include "HAL/IConsoleManager.h"

// N92-NIGHT-CLOUD-LIGHT-20261205 (S47Clouds.cpp): the way to the moon's disc as drawn, handed to the clouds' moon light each frame.
void S47SetCloudMoonDir(const FVector& ToMoon, bool bUp);
namespace S47WorldLifeMoon
{
	// MOON-20261108, for before-and-after pictures: 0 the night as it was before the moon (the same light every night, no disc).
	TAutoConsoleVariable<int32> CvMoon(TEXT("s47.moon"), 1, TEXT("1: the real moon of the date (its phase, light and disc); 0: the night as before, the same every night."));
}
namespace S47WorldLifeNight
{
	// INVASION-HUD-20261116 (Tom 16 Nov: the night in the ordinary game too dark): Freeform's night minimum, times the night approved at a
	// half moon (S47Sky.h FreeformLift). 1.8 is the level of 8 November where the hills and the ground can just be made out (s47.night.Base's
	// note); INVASION's own is 3.2. 0 or 1: as before.
	TAutoConsoleVariable<float> CvNightFloor(TEXT("s47.night.Floor"), float(FS47Sky::FreeNightFloor), TEXT("Freeform night: the moon's light in the land never under this times the approved half-moon night, whatever the phase (0/1: as before; INVASION's own minimum is 3.2)."));
}

DEFINE_LOG_CATEGORY_STATIC(LogS47Life, Log, All);

namespace
{
	TSharedPtr<FJsonValue> ClonePassageJson(const TSharedPtr<FJsonValue>& Value)
	{
		if (!Value) return nullptr;
		const auto Box = S47J::New(); Box->SetField(TEXT("passage"), Value);
		const auto Copy = S47J::Clone(Box); return Copy ? Copy->TryGetField(TEXT("passage")) : Value;
	}
	// World.ts: the areas' origins, the light in the air, the lit places on the sky, the shared lights
	const FVector ROAD_ORIGIN(8000, 0, 0), STATION_ORIGIN(0, 0, 8000);
	constexpr double AIR_CONES = 0.065, AIR_HAZE = 1;
	constexpr double HEAD_ON_MOTEL = 1.6, HEAD_ON_DINER = 2.5, NEON_REACH = 2, NEON_ON_ROAD = 0.3, HEAD_ON_TOWN = 1.8, TOWN_ON_ROAD = 0.8;
	// main.ts: how much of the sky's haze the far land takes at night and at dawn in the night areas
	constexpr double NIGHT_FOG = 0.36, DAWN_FOG = 0.42;
	// Crossing.ts WEST: where SARO's own ground ends and the road's land begins (site terms)
	constexpr double WEST_Z1 = 64;

	double Smoothstep(double X, double Min, double Max)
	{
		if (X <= Min) return 0;
		if (X >= Max) return 1;
		const double T = (X - Min) / (Max - Min);
		return T * T * (3 - 2 * T);
	}
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double D = 0) { double V = D; if (O) O->TryGetNumberField(K, V); return V; }
	const TArray<TSharedPtr<FJsonValue>>& Arr(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		static const TArray<TSharedPtr<FJsonValue>> Empty;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O && O->TryGetArrayField(K, A) ? *A : Empty;
	}
	TSharedPtr<FJsonObject> Obj(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		const TSharedPtr<FJsonObject>* P = nullptr;
		return O && O->TryGetObjectField(K, P) ? *P : nullptr;
	}
	FVector V3(const TArray<TSharedPtr<FJsonValue>>& A) { return A.Num() >= 3 ? FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()) : FVector::ZeroVector; }
	FS47FloraRect FR(const FS47Rect& R, double Dx = 0, double Dz = 0) { FS47FloraRect O; O.MinX = R.MinX - Dx; O.MaxX = R.MaxX - Dx; O.MinZ = R.MinZ - Dz; O.MaxZ = R.MaxZ - Dz; return O; }
	/** A leg's obstacles (export.js drive: circles [x, z, r], boxes [minX, maxX, minZ, maxZ]; world terms). */
	TArray<S47GroundCover::FObstacle> Obstacles(const AS47Web* W, const TCHAR* Leg)
	{
		TArray<S47GroundCover::FObstacle> Out;
		const TSharedPtr<FJsonObject> L = Obj(Obj(W->DriveData(), TEXT("legs")), Leg);
		for (const TSharedPtr<FJsonValue>& V : Arr(L, TEXT("obstacles")))
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			S47GroundCover::FObstacle O;
			if (A.Num() == 3) { O.bCircle = true; O.X = A[0]->AsNumber(); O.Z = A[1]->AsNumber(); O.R = A[2]->AsNumber(); }
			else if (A.Num() == 4) { O.bCircle = false; O.MinX = A[0]->AsNumber(); O.MaxX = A[1]->AsNumber(); O.MinZ = A[2]->AsNumber(); O.MaxZ = A[3]->AsNumber(); }
			else continue;
			Out.Add(O);
		}
		return Out;
	}
	/** A leg's headlight pools (export.js drive: head {set, slots}). */
	bool Headlights(const AS47Web* W, const FString& Leg, int32& Set, TArray<int32>& Slots)
	{
		const TSharedPtr<FJsonObject> H = Obj(Obj(Obj(W->DriveData(), TEXT("legs")), *Leg), TEXT("head"));
		if (!H) return false;
		Set = int32(Num(H, TEXT("set"), -1));
		Slots.Reset();
		for (const TSharedPtr<FJsonValue>& V : Arr(H, TEXT("slots"))) Slots.Add(int32(V->AsNumber()));
		return Set >= 0;
	}
	TArray<int32> Ints(const TSharedPtr<FJsonObject>& O, const TCHAR* K)
	{
		TArray<int32> Out;
		for (const TSharedPtr<FJsonValue>& V : Arr(O, K)) Out.Add(int32(V->AsNumber()));
		return Out;
	}
	FVector DirToThree(const FVector& U) { return FVector(U.X, U.Z, U.Y); }
	FS47Cam ActiveCam(const US47Main* Main, double FarDist, TOptional<FVector>* OutTitleEyeUE = nullptr)
	{
		if (OutTitleEyeUE) OutTitleEyeUE->Reset();
		FS47Cam Cam = FS47Cam::Of(Main ? Main->Player.Get() : nullptr, FarDist);
		if (!Main || Main->Mode != US47Main::EMode::Title || !Main->Web) return Cam;
		const UWorld* World = Main->Web->GetWorld();
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const AActor* ViewTarget = PC ? PC->GetViewTarget() : nullptr;
		if (!ViewTarget || ViewTarget == Main->Player.Get()) return Cam;
		const FVector EyeUE = ViewTarget->GetActorLocation();
		if (OutTitleEyeUE) *OutTitleEyeUE = EyeUE;
		const FRotationMatrix R(ViewTarget->GetActorRotation());
		Cam.Pos = S47Three::ToThree(EyeUE);
		Cam.Forward = DirToThree(R.GetUnitAxis(EAxis::X)).GetSafeNormal();
		Cam.Right = DirToThree(R.GetUnitAxis(EAxis::Y));
		Cam.Up = DirToThree(R.GetUnitAxis(EAxis::Z));
		FVector2D Size(16, 9);
		if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
		Cam.Aspect = Size.X / FMath::Max(1.0, Size.Y);
		if (const ACameraActor* CamActor = Cast<ACameraActor>(ViewTarget))
		{
			if (const UCameraComponent* CamComp = CamActor->GetCameraComponent())
			{
				const double HalfHorizRad = FMath::DegreesToRadians(CamComp->FieldOfView) * 0.5;
				Cam.Fov = FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(HalfHorizRad) / FMath::Max(0.1, Cam.Aspect)));
			}
		}
		return Cam;
	}
}

// ---------- boot ----------

void US47WorldLife::Init(US47Main* InM)
{
	M = InM;
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W) return;
	const TSharedPtr<FJsonObject>& L = W->LifeData();
	// the sky and the painted horizon (world/Sky.ts, world/backdrop.ts); its thunder after the delay
	// (main.ts: setTimeout, not while the morning holds its breath in the diner)
	Sky = MakeShared<FS47Sky>();
	Sky->Build(W);
	Backdrop = MakeShared<FS47Backdrop>();
	Backdrop->bHold = FParse::Param(FCommandLine::Get(), TEXT("S47NoBand"));   // (tests: the same picture without the painted horizon)
	TWeakObjectPtr<US47WorldLife> Self = this;
	Sky->OnThunder = [Self](double Delay, double Strength)
	{
		if (!Self.IsValid() || !Self->M || !Self->M->Audio || !Self->M->Audio->Ctx.IsValid()) return;
		Self->M->Audio->Ctx->SetTimeout(Delay, [Self, Strength]
		{
			if (!Self.IsValid() || !Self->M || Self->M->Mode != US47Main::EMode::Play || (Self->Hooks.MorningBusy && Self->Hooks.MorningBusy())) return;
			Self->M->Audio->Thunder(float(Strength));
		});
	};
	// the ground cover round the camera (world/flora.ts, groundCover.ts)
	BuildFlora(true);
	// the light in the air (world/airlight.ts): each area's cones, the haze, the lamps that tint it
	if (const TSharedPtr<FJsonObject> Air = Obj(L, TEXT("air")); Air && !S47CountyMap::IsCountyE(W->GetWorld()))
	{
		for (const TSharedPtr<FJsonValue>& V : Arr(Air, TEXT("cones")))
		{
			TSharedPtr<FS47LightCones> C = MakeShared<FS47LightCones>();
			if (C->Build(W, V->AsObject())) Cones.Add(C);
			else Cones.Add(nullptr);
		}
		TownCones = int32(Num(Air, TEXT("town"), -1));
		Haze = MakeShared<FS47GroundHaze>();
		if (!Haze->Build(W, int32(Num(Air, TEXT("haze"), -1)))) Haze.Reset();
		const TSharedPtr<FJsonObject> La = Obj(Air, TEXT("lamps"));
		for (const TPair<const TCHAR*, TArray<FS47HazeLamp>*>& P : { TPair<const TCHAR*, TArray<FS47HazeLamp>*>(TEXT("saro"), &HazeSaro), TPair<const TCHAR*, TArray<FS47HazeLamp>*>(TEXT("road"), &HazeRoad) })
		{
			for (const TSharedPtr<FJsonValue>& V : Arr(La, P.Key))
			{
				const TSharedPtr<FJsonObject> O = V->AsObject();
				FS47HazeLamp H;
				H.P = V3(Arr(O, TEXT("p"))); H.R = Num(O, TEXT("r"), 7); H.K = Num(O, TEXT("k"), 1);
				const FVector C = V3(Arr(O, TEXT("col")));
				H.Col = FLinearColor(C.X, C.Y, C.Z);
				P.Value->Add(H);
			}
		}
	}
	// the windows' light on the ground (world/windowLight.ts)
	for (const TSharedPtr<FJsonValue>& V : Arr(L, TEXT("windows")))
	{
		TSharedPtr<FS47WindowLights> Wl = MakeShared<FS47WindowLights>();
		if (Wl->Build(W, V->AsObject())) Windows.Add(Wl);
	}
	// the PC tier's lamps (core/ultra.ts): the desk lamp in the control room casts shadows too
	Ultra = MakeShared<FS47Ultra>(W);
	Ultra->AddShadowLight(W->Light(TEXT("room.lights.lamps[0]")).Component());
	// the life in the night (world/nightlife.ts)
	Life = MakeShared<FS47NightLife>();
	Life->Build(M);
	FParse::Value(FCommandLine::Get(), TEXT("S47Clock="), ClockTest);
	// -S47Meteor[=seconds]: a shooting star then (three seconds in); with -S47MeteorAim where the camera looks
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47Meteor="), MeteorAt) && FParse::Param(FCommandLine::Get(), TEXT("S47Meteor"))) MeteorAt = 3;
	UE_LOG(LogS47Life, Display, TEXT("S47: the world's own life: live sky %s, %d flora patches, %d cones, haze %s, %d window lights, %d glow sets"),
		Sky->IsLive() ? TEXT("on") : TEXT("off"), Flora.Num(), Cones.Num(), Haze.IsValid() ? TEXT("yes") : TEXT("no"), Windows.Num(), int32(L.IsValid()));
}

void US47WorldLife::BuildFlora(bool bBind)
{
	AS47Web* W = M->Web.Get();
	// Freeform and Caliche share the authored nature; the legacy Story keeps the web version's plants.
	S47FreeformTerrain::Reconcile(M);
	const bool bNaturalNow = S47FreeformTerrain::UsesSharedLandscape(M);
	bNaturalApplied = bNaturalNow;
	// arrayLayout.ts FIELD_ZONES: SARO's walk zones of the antenna field
	TArray<FS47FloraRect> Field, SaroZones, SaroColliders;
	for (const FS47Rect& Z : W->ZonesMutable(TEXT("saro")))
	{
		if (Z.Id.StartsWith(TEXT("fSpine")) || Z.Id.StartsWith(TEXT("fRow")) || Z.Id.StartsWith(TEXT("fApron:")) || Z.Id.StartsWith(TEXT("fSpur:"))) Field.Add(FR(Z));
		if (Z.Id != TEXT("fHighway")) SaroZones.Add(FR(Z));
	}
	for (const FS47Rect& C : W->CollidersMutable(TEXT("saro"))) SaroColliders.Add(FR(C));
	S47GroundCover::SetField(Field);
	// World.ts coverOf: the diner's and the town's walls and walks (the road area's walks without its
	// own stops on the road), moved into a patch's terms
	auto CoverOf = [W](const FVector& O, TArray<FS47FloraRect>& Blocks, TArray<FS47FloraRect>& Walks)
	{
		// (not S47Props' own colliders and zones: the cover grows as the web version's does)
		for (const FS47Rect& C : W->CollidersMutable(TEXT("road"))) if (!C.Id.StartsWith(TEXT("prop:")) && !C.Id.StartsWith(TEXT("door:"))) Blocks.Add(FR(C, O.X, O.Z));
		for (const FS47Rect& Z : W->ZonesMutable(TEXT("road"))) if (!Z.Id.StartsWith(TEXT("rs")) && !Z.Id.StartsWith(TEXT("prop:"))) Walks.Add(FR(Z, O.X, O.Z));
	};
	const TPair<const TCHAR*, int32> Groups[] = { { TEXT("world.flora.patches[0].group"), 0 }, { TEXT("world.flora.patches[1].group"), 1 }, { TEXT("world.flora.patches[2].group"), 2 }, { TEXT("world.oldRoad.flora.group"), 3 } };
	// The exported follow patches sample SaroLand / RoadTerrain, even kilometres
	// from SARO. County E owns ground cover in the level at Landscape elevation.
	// Leave the unbound flora self-test and all reference worlds intact.
	const bool bCountyGroundCover = bBind && S47CountyMap::IsCountyE(W->GetWorld());
	for (const auto& G : Groups)
	{
		const int32 Node = W->Handle(G.Key);
		const FS47WebNode* N = W->Node(Node);
		if (!N) continue;
		if (bCountyGroundCover)
		{
			W->SetVisible(Node, false); // Includes any prefilled web cards, never a level HISM.
			continue;
		}
		const FString Name = N->Name.StartsWith(TEXT("flora:")) ? N->Name.Mid(6) : FString();
		TSharedPtr<FS47Flora> F;
		if (Name == TEXT("saro"))
		{
			FS47FloraSpec SaroSpec = S47GroundCover::SaroFlora(SaroColliders, SaroZones);
			S47GroundCover::Naturalise(SaroSpec, true);
			F = MakeShared<FS47Flora>(SaroSpec);
			// World.initSaro: the posts and poles of SARO's stretch of the highway, as the road's patch has them
			F->Add(S47GroundCover::PostsOf(Obstacles(W, TEXT("saro")), -S47Geo::SARO_IN_ROAD.X, -S47Geo::SARO_IN_ROAD.Z), {});
		}
		else if (Name == TEXT("road"))
		{
			FS47FloraSpec RoadSpec = S47GroundCover::RoadFlora(S47GroundCover::PostsOf(Obstacles(W, TEXT("road")), ROAD_ORIGIN.X, ROAD_ORIGIN.Z));
			S47GroundCover::Naturalise(RoadSpec, true);
			F = MakeShared<FS47Flora>(RoadSpec);
			TArray<FS47FloraRect> B, Wk;
			CoverOf(ROAD_ORIGIN, B, Wk);
			const FS47Obj Road = W->Obj(TEXT("world.legs.road.area.group"));
			if (Road.Find(TEXT("prop:substationGravel")) && Road.Find(TEXT("prop:substationPad")))
			{
				// Native Caliche kit: unlike the web cover, keep its maintained surfaces clear.
				// Road-local bounds from world (7890-bx, 536.2+by). The gravel's 0.6m
				// side/rear shoulder blends into nature; the T02 front is only cleared at its apron.
				const int32 Before = B.Num();
				B.Add(FS47FloraRect{-120.6, -99.4, 528.2, 544.8}); // Bed plus side/rear shoulder.
				B.Add(FS47FloraRect{-115.9, -114.1, 526.95, 528.45}); // Control plinth.
				B.Add(FS47FloraRect{-116.8, -113.2, 522.2, 526.95}); // Control access apron.
				UE_LOG(LogS47Life, Display, TEXT("S47: substation maintained ground: %d native flora exclusion blocks"), B.Num() - Before);
			}
			F->Add(B, Wk);
		}
		else if (Name == TEXT("station01"))
		{
			TArray<FS47FloraRect> Cs, Zs, Posts;
			for (const FS47Rect& C : W->CollidersMutable(TEXT("station01"))) Cs.Add(FR(C));
			for (const FS47Rect& Z : W->ZonesMutable(TEXT("station01"))) Zs.Add(FR(Z));
			// the last of the track's posts, in the road's terms (the station's turned back)
			for (const S47GroundCover::FObstacle& O : Obstacles(W, TEXT("station01")))
			{
				if (!O.bCircle) continue;
				const S47Geo::FXZ Rr = S47Geo::StationToRoad(O.X - STATION_ORIGIN.X, O.Z - STATION_ORIGIN.Z);
				FS47FloraRect P; P.MinX = Rr.X - O.R; P.MaxX = Rr.X + O.R; P.MinZ = Rr.Z - O.R; P.MaxZ = Rr.Z + O.R;
				Posts.Add(P);
			}
			F = MakeShared<FS47Flora>(S47GroundCover::StationFlora(Cs, Zs, STATION_ORIGIN, Posts));
		}
		else if (Name == TEXT("oldroad"))
		{
			// what stands (the posts, the bolts' witness posts, Kessler's gate and things), not long walls, local
			const FVector O = N->Parent >= 0 ? FS47Obj(W, N->Parent).WorldPosition() : FVector::ZeroVector;
			TArray<FS47FloraRect> Posts;
			for (const S47GroundCover::FObstacle& Ob : Obstacles(W, TEXT("roswell")))
			{
				FS47FloraRect P;
				if (Ob.bCircle) { P.MinX = Ob.X - Ob.R - O.X; P.MaxX = Ob.X + Ob.R - O.X; P.MinZ = Ob.Z - Ob.R - O.Z; P.MaxZ = Ob.Z + Ob.R - O.Z; }
				else if (FMath::Max(Ob.MaxX - Ob.MinX, Ob.MaxZ - Ob.MinZ) < 30) { P.MinX = Ob.MinX - O.X; P.MaxX = Ob.MaxX - O.X; P.MinZ = Ob.MinZ - O.Z; P.MaxZ = Ob.MaxZ - O.Z; }
				else continue;
				Posts.Add(P);
			}
			F = MakeShared<FS47Flora>(S47GroundCover::OldRoadFlora(Posts));
			TArray<FS47FloraRect> B, Wk;
			CoverOf(O, B, Wk);
			F->Add(B, Wk);
		}
		if (F && (!bBind || F->Bind(W, Node))) { F->SetNatural(bNaturalNow); Flora.Add(F); }
	}
}

// ---------- every frame ----------

FVector US47WorldLife::CamPos() const { return ActiveCam(M, 5000).Pos; }
FVector US47WorldLife::CamDir() const { return ActiveCam(M, 5000).Forward; }

double US47WorldLife::Dawn() const { return Sky.IsValid() ? Sky->Dawn : 0; }

void US47WorldLife::Step(double Dt)
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W || !W->IsLoaded() || !M->Player) return;
	const double T = M->T;
	const FString Area = M->World ? M->World->Area : FString(TEXT("saro"));
	const bool bTitle = M->Mode == US47Main::EMode::Title;
	const double Clock = M->Story ? M->Story->Clock() : 0;
	TOptional<FVector> TitleEyeUE;
	const FS47Cam Cam = ActiveCam(M, Area == TEXT("roswell") ? 12000 : 5000, &TitleEyeUE);
	if (TitleEyeUE.IsSet()) W->SetPlayerEye(*TitleEyeUE);
	TestFlags(Dt);
	// the world is built before the mode is chosen: the rules of nature follow it (the cells are made again, on the ground
	// of the new mode, which is why that comes first)
	const bool bLandscapeOn = S47FreeformTerrain::Reconcile(M);
	// Night Shift ticks the landscape here without running the main world's vehicle and area updates.
	if (M->SessionMode == ES47SessionMode::Midnight) S47RoadEdge::Reconcile(W, bLandscapeOn);
	const bool bSharedLandscape = S47FreeformTerrain::UsesSharedLandscape(M);
	if (bSharedLandscape != bNaturalApplied)
	{
		bNaturalApplied = bSharedLandscape;
		for (const TSharedPtr<FS47Flora>& F : Flora) F->SetNatural(bSharedLandscape);
	}
	// World.update's tail: the light in the air, and the life in it
	AirStep(Dt, T);
	// main.ts step(), at its end: sky.group.rotation.y = world.skyYaw; sky.update(dt, t, camera.position)
	const double Yaw = M->World ? M->World->SkyYaw() : 0;
	Sky->Update(Dt, T);
	// in the truck the player stays where they got in: the lamps that become real lights are the ones round the truck
	const FString Quality = M->Flow ? M->Flow->Quality : FString(TEXT("high"));
	Ultra->Set(Quality == TEXT("ultra"));
	const FVector LampsAt = (TitleEyeUE.IsSet() || (M->World && M->World->bDriving)) ? Cam.Pos : M->Player->Pos;
	bool bRoomLamps = false;
	const TArray<FString> Keys = UltraLamps(LampsAt, bRoomLamps);
	Ultra->Update(Dt, LampsAt, TOptional<TArray<FString>>(Keys), bRoomLamps);
	ShareLights();
	Sky->SetCometClock(Clock);
	// the dawn follows the clock; the night areas are lit for the night, so they show less of it
	const TOptional<double> Lift = Hooks.SkyLift ? Hooks.SkyLift() : TOptional<double>();
	Sky->SetDawnLift(Lift.IsSet() ? *Lift : Area == TEXT("roswell") ? 1 : 0.7);
	// A default EventClock alone cannot arm the hole: actual signal/Turning history is required.
	Sky->HoleFrom = SignalHoleFrom().Get(TNumericLimits<double>::Max());
	const TOptional<double> SunElev = !bTitle && Hooks.SunElev ? Hooks.SunElev() : TOptional<double>();
	// FX-01: the meteor passage follows the graphics menu's Effects (Low: fewer streaks), as the arc does
	Sky->bPassageLow = M->Flow && M->Flow->Graphics.Effects == 0;
	// ATMOS-20261119: the longer rose dusk (s47.dusk.Stretch), the light's clock only; a chapter's own sun height has none
	Sky->DuskStretchMin = SunElev.IsSet() ? 0.0 : S47Atmos::DuskStretchMinutes();
	Sky->SetClock(bTitle ? 0 : Clock, SunElev);
	// ATMOS2: the rose afterglow, by the light's sun and gone on the game's clock before the stars (a chapter's own sun: none)
	S47Atmos::StepRose(W ? W->GetWorld() : nullptr, SunElev.IsSet() || bTitle ? 90.0 : FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Sky->SunDir.Y, -1.0, 1.0))), Sky->ClockOfDay, Sky->Daylight());
	PassageStep(Dt); // presentation time is independent of story-clock jumps
	{
		// The sun under the horizon for the twilight's colour: sunset 18:27, sunrise 05:30, 0.18 degrees a minute (FS47Sky::SetClock).
		// (on the light's clock, as the sky's sun: FS47Sky::LightClock)
		const double Sec = FS47Sky::LightClock(bTitle ? 0 : Clock, Sky->DuskStretchMin);
		const bool bWest = Sec > 12 * 3600;
		W->SetTwilightSun(bWest, float(bWest ? .33 + (Sec - (18 * 3600 + 27 * 60)) / 60 * .18 : .33 + ((5 * 3600 + 30 * 60) - Sec) / 60 * .18));
	}
	// Both nights use the same moon model with their own clock and calendar.
	const FS47FreeformSession* Freeform = M->IsFreeform() ? M->Freeform.Get() : nullptr;
	const FS47MidnightShift* Shift = M->SessionMode == ES47SessionMode::Midnight ? M->Midnight.Get() : nullptr;
	if (!bTitle && (Freeform || Shift) && S47WorldLifeMoon::CvMoon.GetValueOnGameThread() != 0)
	{
		const double MoonClock = Freeform ? Freeform->Clock() : Clock;
		const double Seconds = FMath::Fmod(FMath::Fmod(MoonClock, 86400.0) + 86400.0, 86400.0);
		const FDateTime Date = Freeform ? Freeform->DateOfDay(int32(FMath::FloorToDouble(MoonClock / 86400.0)) + 1)
		                              : Shift->ShiftDate() + FTimespan::FromDays(Seconds < 12 * 3600. ? 1.0 : 0.0);
		const S47Weather::FMoon Mo = S47Weather::Moon(Date, Seconds);
		const FS47Sky::FDevMoon& Dev = FS47Sky::DevMoon;
		if (!Dev.bOn)
		{
			Sky->SetMoon(true, Mo.Az, Mo.El, Mo.Lit, Mo.SunAz, Mo.SunEl);
			W->SetMoonLight(S47Weather::MoonLight(Mo));
		}
		else
		{
			// PT-MOON-20261109, F10 "World fixes (T)": the moon where the line put it, the sun its elongation (cos = 1 - 2 lit) round to the west
			const FVector Dir = S47SkyDir(Dev.Az, Dev.El);
			FVector West = S47SkyDir(270, 0) - Dir * FVector::DotProduct(S47SkyDir(270, 0), Dir);
			if (West.SizeSquared() < 1e-6) West = FVector(0, -1, 0) - Dir * -Dir.Y;
			const double CosE = FMath::Clamp(1 - 2 * Dev.Lit, -1.0, 1.0);
			const FVector Sun = (Dir * CosE + West.GetSafeNormal() * FMath::Sqrt(FMath::Max(0.0, 1 - CosE * CosE))).GetSafeNormal();
			const double SunEl = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Sun.Y, -1.0, 1.0)));
			const double SunAz = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Sun.X, -Sun.Z)) + 360.0, 360.0);
			const S47Weather::FMoon DevMo{ 14.8 * Dev.Lit, Dev.Lit, Dev.Az, Dev.El };
			Sky->SetMoon(true, Dev.Az, Dev.El, Dev.Lit, SunAz, SunEl);
			W->SetMoonLight(S47Weather::MoonLight(DevMo));
		}
	}
	else { Sky->SetMoon(false, 0, -90, 0, 0, -90); W->SetMoonLight(1.f); }
	// WEATHER-20261108: the day's weather on the sky (FS47WeatherLive writes it in a live Freeform game; elsewhere the sky is its own)
	if (!M->IsFreeform() || bTitle) S47Weather::Live().bOn = false;
	const S47Weather::FLive& Weather = S47Weather::Live();
	if (Weather.bOn) Sky->CloudCover = FMath::Clamp(Sky->CloudCover + Weather.CloudBias, 0.0, 0.9);
	if (FS47Sky::DevMoon.CloudCover >= 0) Sky->CloudCover = FS47Sky::DevMoon.CloudCover; // PT-MOON-20261109: F10, the moon behind clouds
	// STRIKE-FIELD-20261116: the storm over Tafoya Flat (FS47StrikeField): the cover over the player near it, a strike's flash
	if (M->IsFreeform() && !bTitle)
	{
		const FS47Sky::FStrikeSky& Strike = FS47Sky::Strike;
		if (Strike.Cover > 0) Sky->CloudCover = FMath::Max(Sky->CloudCover, FMath::Min(0.9, Strike.Cover));
		if (Strike.Flash > Sky->Flash) { Sky->Flash = Strike.Flash; Sky->FlashDir = Strike.FlashDir; }
		if (FS47Sky::InvasionFlash > Sky->Flash) { Sky->Flash = FS47Sky::InvasionFlash; Sky->FlashDir = FS47Sky::InvasionFlashDir; } // INVASION-20261116
		// ORB-FLASH-20261124: the low lights' bang, a flash high where they went (S47OrbAscent.h)
		{ FVector OrbDir; const double OrbFlash = FS47OrbAscent::FlashNow(FPlatformTime::Seconds(), OrbDir); if (OrbFlash > Sky->Flash) { Sky->Flash = OrbFlash; Sky->FlashDir = OrbDir; } }
	}
	// Use the same outdoor night minimum, independently of the shop's local power and hunt lights.
	FS47Sky::FreeformLift = !bTitle && bSharedLandscape ? FS47Sky::FreeformNightLift(W->MoonLightNow(), double(S47WorldLifeNight::CvNightFloor.GetValueOnGameThread())) : 1.0;
	W->SetSkyLighting(float(Sky->Daylight()), Sky->SunDir, float(Sky->Sun), float(Sky->Flash), float(Sky->Evening), float(Sky->Twilight));
	// out in the night areas the haze over the far land stays darker than the dawn sky behind the mesas
	const double DawnK = Smoothstep(Sky->Daylight(), 0, 0.35);
	const double FogK = Area != TEXT("roswell") ? NIGHT_FOG + (DAWN_FOG - NIGHT_FOG) * DawnK : NIGHT_FOG + (1 - NIGHT_FOG) * DawnK;
	FLinearColor FogC = Sky->FogColor * float(FogK);
	// the sand or the haze in the air colours the far air too (and the painted horizon with it)
	if (Weather.bOn && Weather.TintK > 0) FogC = FMath::Lerp(FogC, Weather.Tint, float(Weather.TintK * 0.7));
	W->SetFogColor(FogC);
	// World.update: the dawn's haze on the near mesas (world/horizon.ts), as on the land in front of
	// them, none at night; its colour and density are the fog's (M_WebTone); the day's sand and haze fade them more
	if (Area != TEXT("roswell")) W->SetEnvScalar(TEXT("HorizonHazeK"), float(FMath::Min(0.3, Sky->Daylight()) + (Weather.bOn ? Weather.HorizonK : 0.0)));
	// the painted horizon: the area's air, the land where it ends, the lit places' glow where they are from here
	Backdrop->Update(*Sky, FogC, W->FogDensity, Area == TEXT("roswell"), Cam.Pos.Y - GroundUnder(Cam.Pos), SkyPlaces(), Cam.Pos, Yaw);
	Sky->Draw(Cam.Pos, Yaw);
	// N92-NIGHT-CLOUD-LIGHT-20261205 (s47.clouds.NightLit): the clouds' moon light from the disc as drawn (S47Clouds.cpp; used next frame)
	{ FVector ToMoon = FVector::ZeroVector; const bool bDisc = Sky->MoonWorldDir(ToMoon); S47SetCloudMoonDir(ToMoon, bDisc); }
	// ext.update, yard.update, annex.update ...: the glows' blink (glow.update(t)), on main.ts's t
	W->UpdateGlows(T);
	// room.updateOutside (the control room's windows on the ground, as bright as its ceiling), and the
	// motel's and the town's window lights with their own areas' updates (World.update: motel, town)
	for (const TSharedPtr<FS47WindowLights>& Wl : Windows)
	{
		if (Wl->Name == TEXT("saro"))
		{
			const double C0 = W->Light(TEXT("room.lights.ceiling[0]")).Intensity(), C1 = W->Light(TEXT("room.lights.ceiling[1]")).Intensity();
			Wl->SetLevel(TEXT("room"), (C0 + C1) / 16);
			Wl->Update();
		}
		else if (Wl->Name == TEXT("motel")) { if (Area == TEXT("saro")) Wl->Update(); }
		else if (Area == TEXT("diner") || Area == TEXT("road") || Area == TEXT("roswell")) Wl->Update();
	}
	// room.lights.hemi.intensity = hemiBase * saroDark.adapt + sky.uniforms.uFlash.value * 2.4
	if (Area == TEXT("saro")) W->SetHemiIntensity(float(0.9 * (Hooks.SaroDarkAdapt ? Hooks.SaroDarkAdapt() : 1.0) + Sky->Flash * 2.4));
	// flora.ts followFlora: before each picture the wind moves on, and every patch shown fills round the camera
	static const double Start = FPlatformTime::Seconds();
	S47Wind::WindAt(FPlatformTime::Seconds() - Start);
	// (WEATHER-20261108: a windy afternoon sways it harder, from the day's quarter)
	if (Weather.bOn) S47Wind::Storm(Weather.Wind, FVector2D(Weather.DirX, Weather.DirZ));
	S47Wind::Gusting(); // N-59 DUSK-TRAIL-20261205: a short gust asked from outside (the wind taking the claw prints), none: nothing
	const S47Wind::FWind& Wd = S47Wind::Wind();
	W->SetEnvScalar(TEXT("WindTime"), float(Wd.Time));
	W->SetEnvScalar(TEXT("WindAmp"), float(Wd.Strength));
	// D45-20261110 (D45-19): BODYCAM 1986's lens, turn and burned-in date (MPC_Body, S47Bodycam.h). The stamp is the
	// wall clock as the HUD has it, the calendar date in Freeform and Story's own night; never anything else.
	{
		const bool bBodyPicture = M->Flow && S47Picture::IsBody(S47Picture::Mode(M->Flow->Picture)) && M->Flow->PictureStrength > 0.f;
		FLinearColor BodyStamp(0, 0, 0, 0);
		FLinearColor BodyCam = M->Player->Bodycam.Last().Cam;
		BodyCam.A = 0.f;
		if (bBodyPicture && !bTitle && M->Mode == US47Main::EMode::Play)
		{
			if (M->IsFreeform() && M->Freeform)
			{
				const double FreeClock = M->Freeform->Clock();
				const FDateTime On = M->Freeform->DateOfDay(int32(FMath::FloorToDouble(FreeClock / 86400.0)) + 1);
				BodyStamp = FS47Bodycam::Stamp(On.GetMonth(), On.GetDay(), On.GetYear(), FreeClock);
			}
			else
			{
				const double StorySec = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0);
				BodyStamp = FS47Bodycam::Stamp(4, StorySec >= 12 * 3600 ? 13 : 14, 1986, StorySec);
			}
			// INVASION-HUD-20261116: INVASION has its own screen; the date and the unit line are not burned in there
			BodyCam.A = FS47Bodycam::StampAlpha(true, FS47DevWaves::On(M));
		}
		FS47Bodycam::Write(W->GetWorld(), bBodyPicture ? M->Player->Bodycam.Last().Lens : FLinearColor(0, 0, 0, 0), bBodyPicture ? BodyCam : FLinearColor(0, 0, 0, 0), BodyStamp,
			bBodyPicture ? M->Player->Bodycam.Last().Glow : FLinearColor(0, 0, 0, 0));
	}
	for (const TSharedPtr<FS47Flora>& F : Flora)
	{
		F->SyncVisibility();
		F->SetWind(Wd.Dir);
		F->Follow(Cam.Pos, Quality == TEXT("low"));
	}
}

void US47WorldLife::AirStep(double Dt, double T)
{
	// Optional full-detail effects only, at night, and haze only out in the open of SARO, the road, the diner's
	// lot and the town, and STATION 01
	const bool bFullEffects = !M->Flow || M->Flow->Graphics.Effects > 0;
	const bool bOn = !bAirOff && bFullEffects;
	// Visual night activity follows evening too; Dawn() remains morning-only for story gates.
	const double Light = Sky.IsValid() ? Sky->Daylight() : Dawn();
	const double Night = 1 - Smoothstep(Light, 0.12, 0.5);
	for (const TSharedPtr<FS47LightCones>& C : Cones) if (C) C->Update(bOn, AIR_CONES * Night);
	const FS47Cam Cam = ActiveCam(M, 5000);
	const FVector Cp = Cam.Pos;
	const FString Area = M->World ? M->World->Area : FString(TEXT("saro"));
	// World.airOut (main.ts): the title's view, the cab, outdoors
	const bool bOut = M->Mode != US47Main::EMode::Play || (M->World && M->World->bDriving) || M->Space == TEXT("yard");
	TOptional<double> Ground;
	const TArray<FS47HazeLamp>* Lamps = nullptr;
	TArray<FS47HazeLamp> Road;
	if (bOn && Night > 0 && bOut)
	{
		// SARO's own ground is flat; south of it the land is the road's, and the slabs and floors at 0 stand above the haze
		if (Area == TEXT("saro")) { Ground = Cp.Z > WEST_Z1 ? US47Night::SaroFloorAt(M->Web.Get(), Cp.X, Cp.Z) : -0.62; Lamps = &HazeSaro; }
		else if (Area == TEXT("road") || Area == TEXT("diner"))
		{
			Ground = S47RoadTerrain::SurfaceY(Cp.X - ROAD_ORIGIN.X, Cp.Z - ROAD_ORIGIN.Z) + ROAD_ORIGIN.Y;
			// the town's street lamps tint it as long as their cones burn
			Road = HazeRoad;
			if (Cones.IsValidIndex(TownCones) && Cones[TownCones]) for (int32 i = 0; i < Cones[TownCones]->Lamps.Num() && i < Road.Num(); ++i) Road[i].K = Cones[TownCones]->LampK(i);
			Lamps = &Road;
		}
		else if (Area == TEXT("station01")) Ground = S47Legs::StationGroundAt(Cp.X, Cp.Z);
	}
	static const TArray<FS47HazeLamp> None;
	if (Haze) Haze->Update(Dt, T, Cp, Ground, AIR_HAZE * Night, M->Web->FogColor, Lamps ? *Lamps : None);
	// and the life in it (World.lifeStep)
	if (Life) Life->Update(Dt, T, Cam, Light, Hooks.LifeQuiet ? Hooks.LifeQuiet() : M->Mode != US47Main::EMode::Play || (M->Story && M->Story->IsCinematic()));
}

TArray<FS47SkyPlace> US47WorldLife::SkyPlaces() const
{
	// SARO's lamps and dishes round its site's (0, -80), Caliche's main street with the diner, the motel
	TArray<FS47SkyPlace> Out;
	const FString A = M->World ? M->World->Area : FString(TEXT("saro"));
	if (A == TEXT("roswell") || A == TEXT("room6")) return Out;
	const S47Geo::FXZ& S = S47Geo::SARO_IN_ROAD;
	const double PLACES[3][4] = {
		{ S.X, S.Z - 80, 380, 1 }, { 0, (S47RoadShape::DINER().Z + S47RoadShape::TOWN().Z1) / 2, 200, 0.7 }, { S.X + S47Geo::MOTEL_AT().X - 38, S.Z + S47Geo::MOTEL_AT().Z + 40, 50, 0.18 },
	};
	for (const auto& P : PLACES)
	{
		FS47SkyPlace Q;
		if (A == TEXT("saro")) { Q.X = P[0] - S.X; Q.Z = P[1] - S.Z; }
		else if (A == TEXT("station01")) { const S47Geo::FXZ St = S47Geo::RoadToStation(P[0], P[1]); Q.X = STATION_ORIGIN.X + St.X; Q.Z = STATION_ORIGIN.Z + St.Z; }
		else { Q.X = ROAD_ORIGIN.X + P[0]; Q.Z = ROAD_ORIGIN.Z + P[1]; }
		Q.R = P[2]; Q.K = P[3];
		Out.Add(Q);
	}
	return Out;
}

double US47WorldLife::GroundUnder(const FVector& P) const
{
	const FString A = M->World ? M->World->Area : FString(TEXT("saro"));
	if (A == TEXT("saro")) return P.Z > WEST_Z1 ? US47Night::SaroFloorAt(M->Web.Get(), P.X, P.Z) : -0.62;
	if (A == TEXT("road") || A == TEXT("diner")) return S47RoadTerrain::SurfaceY(P.X - ROAD_ORIGIN.X, P.Z - ROAD_ORIGIN.Z) + ROAD_ORIGIN.Y;
	if (A == TEXT("station01")) return S47Legs::StationGroundAt(P.X, P.Z);
	if (A == TEXT("roswell"))
	{
		// OldRoad.height: its origin puts mile 0 on the road area's highway across from the diner
		const S47OldRoadLayout::FXZ& J = S47OldRoadLayout::J();
		const FVector O = ROAD_ORIGIN + FVector(-J.X, 0, S47RoadShape::DINER().Z - J.Z);
		return O.Y + S47OldRoadLayout::HeightAt(P.X - O.X, P.Z - O.Z);
	}
	return P.Y - 1.6;
}

TArray<FString> US47WorldLife::UltraLamps(const FVector& P, bool& bRoomLamps) const
{
	bRoomLamps = false;
	const FString A = M->World ? M->World->Area : FString(TEXT("saro"));
	AS47Web* W = M->Web.Get();
	if (A == TEXT("saro"))
	{
		if (W->Rect(TEXT("room.bounds")).Contains(P)) { bRoomLamps = true; return {}; }
		for (const TCHAR* Z : { TEXT("annex.zone.corridor"), TEXT("annex.zone.records"), TEXT("annex.zone.recordsDoor"), TEXT("annex.zone.southDoor") }) if (W->Rect(Z).Contains(P)) return { TEXT("annex") };
		if (W->Rect(TEXT("yard.zone.lab")).Contains(P)) return { TEXT("lab") };
		if (W->Rect(TEXT("world.motel.zone.office")).Contains(P)) return { TEXT("court") };
		return { TEXT("site"), TEXT("court") };
	}
	if (A == TEXT("station01")) return { M->World && M->World->Indoors(P) ? TEXT("hut") : TEXT("field") };
	if (A == TEXT("room6")) return { TEXT("motel") };
	if (A == TEXT("diner")) return { TEXT("diner") };
	if (A == TEXT("roswell")) return { TEXT("oldroad") };
	return { TEXT("road") };
}

void US47WorldLife::ShareLights()
{
	AS47Web* W = M->Web.Get();
	const TSharedPtr<FJsonObject> Share = Obj(W->LifeData(), TEXT("share"));
	if (!Share || !M->World) return;
	const FString Area = M->World->Area, Leg = M->World->Leg;
	// Retain shared story slots for queries, but never create another native light for them:
	// the source light already reaches every surface (MotelFront/Diner/Town.shine).
	auto Shine = [W](const TSharedPtr<FJsonObject>& Own, int32 Src, const TArray<int32>& Slots, double K)
	{
		if (!Own) return;
		const int32 Set = int32(Num(Own, TEXT("set"), -1));
		const TArray<int32> Head = Ints(Own, TEXT("head"));
		for (int32 j = 0; j < Head.Num(); ++j)
		{
			const int32 H = Head[j], I = Slots.IsValidIndex(j) ? Slots[j] : -1;
			W->SuppressFloodLight(Set, H);
			if (Src < 0 || I < 0) { W->SetFlood(Set, H, 0); continue; }
			const FLinearColor P = W->FloodPos(Src, I);
			W->SetFloodPool(Set, H, FVector(P.R, P.G, P.B), P.A, W->FloodCol(Src, I) * float(K), false);
		}
		W->FlushFlood(Set);
	};
	// the truck's headlights on the motel when it is driven at SARO (its lamps are its own set)
	int32 Set = -1;
	TArray<int32> Slots;
	if (Area == TEXT("saro") && Leg == TEXT("saro") && Headlights(W, TEXT("saro"), Set, Slots)) Shine(Obj(Share, TEXT("motel")), Set, Slots, HEAD_ON_MOTEL);
	else Shine(Obj(Share, TEXT("motel")), -1, {}, HEAD_ON_MOTEL);
	// the diner, the town and the neon: the town's port keeps their lamps as they are tonight (S47Diner,
	// S47Town: a lamp gone out is not shared), so it shares them
	if (M->TownLayer) { M->TownLayer->ShareLights(); return; }
	const TSharedPtr<FJsonObject> Diner = Obj(Share, TEXT("diner")), Town = Obj(Share, TEXT("town"));
	if (!Diner) return;
	Set = -1; Slots.Reset();
	const bool bHl = Area == TEXT("roswell") ? Headlights(W, TEXT("roswell"), Set, Slots) : (Area == TEXT("road") || Area == TEXT("diner")) ? Headlights(W, TEXT("road"), Set, Slots) : false;
	Shine(Diner, bHl ? Set : -1, Slots, HEAD_ON_DINER);
	Shine(Town, bHl ? Set : -1, Slots, HEAD_ON_TOWN);
	// Town.lampsTo: the street lamps and the canopy nearest the camera, as lamps in the road's set
	int32 RoadSet = -1, OldSet = -1;
	TArray<int32> RoadHead, OldHead;
	Headlights(W, TEXT("road"), RoadSet, RoadHead);
	Headlights(W, TEXT("roswell"), OldSet, OldHead);
	if (Town && RoadSet >= 0)
	{
		const int32 TSet = int32(Num(Town, TEXT("set"), -1));
		TArray<int32> Cand = Ints(Town, TEXT("lamps"));
		Cand.Add(int32(Num(Town, TEXT("canopy"), -1))); Cand.Add(int32(Num(Town, TEXT("blink"), -1)));
		const FVector At = CamPos();
		auto D = [W, TSet, &At](int32 I) { const FLinearColor P = W->FloodPos(TSet, I); return FMath::Square(P.R - At.X) + FMath::Square(P.B - At.Z); };
		TArray<int32> Near;
		for (int32 I : Cand) if (I >= 0 && W->FloodPos(TSet, I).A > 0) Near.Add(I);
		Near.StableSort([&D](int32 A, int32 B) { return D(A) < D(B); });
		const TArray<int32> Out = Ints(Share, TEXT("townSlots"));
		for (int32 j = 0; j < Out.Num(); ++j)
		{
			const int32 O = Out[j];
			if (O < 0) continue;
			W->SuppressFloodLight(RoadSet, O);
			if (!Near.IsValidIndex(j)) { W->SetFlood(RoadSet, O, 0); continue; }
			const FLinearColor P = W->FloodPos(TSet, Near[j]);
			W->SetFloodPool(RoadSet, O, FVector(P.R, P.G, P.B), P.A, W->FloodCol(TSet, Near[j]) * float(TOWN_ON_ROAD), false);
		}
		W->FlushFlood(RoadSet);
	}
	// Diner.neon: the sign's red and cyan as two lamps in the road's set and the old road's
	const TSharedPtr<FJsonObject> Neon = Obj(Share, TEXT("neon"));
	const int32 DSet = int32(Num(Diner, TEXT("set"), -1));
	const int32 Signs[2] = { int32(Num(Diner, TEXT("red"), -1)), int32(Num(Diner, TEXT("cyan"), -1)) };
	for (const TPair<const TCHAR*, int32>& Dst : { TPair<const TCHAR*, int32>(TEXT("road"), RoadSet), TPair<const TCHAR*, int32>(TEXT("old"), OldSet) })
	{
		if (Dst.Value < 0) continue;
		const TArray<int32> Out = Ints(Neon, Dst.Key);
		for (int32 j = 0; j < 2 && j < Out.Num(); ++j)
		{
			const int32 O = Out[j];
			if (O < 0) continue;
			W->SuppressFloodLight(Dst.Value, O);
			if (Signs[j] < 0) continue;
			const FLinearColor P = W->FloodPos(DSet, Signs[j]);
			W->SetFloodPool(Dst.Value, O, FVector(P.R, P.G, P.B), P.A * float(NEON_REACH), W->FloodCol(DSet, Signs[j]) * float(NEON_ON_ROAD), false);
		}
		W->FlushFlood(Dst.Value);
	}
}

// ---------- the test flags ----------

void US47WorldLife::TestFlags(double Dt)
{
	// -S47Clock=05:20: the night's clock set there once the story runs (the dawn's runs) or in Freeform
	if (!ClockTest.IsEmpty() && !bClockSet && M->Mode == US47Main::EMode::Play && M->T > 2)
	{
		TArray<FString> P;
		ClockTest.ParseIntoArray(P, TEXT(":"));
		if (P.Num() >= 2)
		{
			const double Want = FCString::Atod(*P[0]) * 3600.0 + FCString::Atod(*P[1]) * 60.0;
			if (M->IsFreeform() && M->Freeform)
			{
				const double Cur = FMath::Fmod(FMath::Max(0.0, M->Freeform->Clock()), 86400.0);
				M->Freeform->TestAdvance(FMath::Fmod(Want - Cur + 86400.0, 86400.0));
			}
			if (M->Story) M->Story->SetClock(Want);
			UE_LOG(LogS47Life, Display, TEXT("S47: clock set to %s"), *ClockTest);
		}
		bClockSet = true;
	}
	// -S47Meteor: the developer menu's shooting star, three seconds in
	if (MeteorAt > 0 && M->T > MeteorAt)
	{
		MeteorAt = -1;
		Sky->MeteorNow();
		if (FParse::Param(FCommandLine::Get(), TEXT("S47MeteorAim")))
		{
			// the camera's way in the sky's own terms (the sky turned back by the area's yaw), a little up
			const FVector F = CamDir();
			const double Yw = M->World ? -M->World->SkyYaw() : 0;
			Sky->MeteorFrom(FVector(F.X * FMath::Cos(Yw) + F.Z * FMath::Sin(Yw), F.Y + 0.1, -F.X * FMath::Sin(Yw) + F.Z * FMath::Cos(Yw)));
		}
		UE_LOG(LogS47Life, Display, TEXT("S47: shooting star now (%d)"), Sky->Meteors);
	}
	// -S47LifeLog: what the world's life is doing, every two seconds
	if (FParse::Param(FCommandLine::Get(), TEXT("S47LifeLog")) && (FloraLogT -= Dt) <= 0)
	{
		FloraLogT = 2;
		AS47Web* W = M->Web.Get();
		FString Fl;
		for (const TSharedPtr<FS47Flora>& F : Flora)
		{
			int32 N = 0;
			for (const auto& KV : F->Drawn()) N += KV.Value;
			Fl += FString::Printf(TEXT(" %s%s:%d"), *F->Spec.Name, F->Shown() ? TEXT("") : TEXT("(hidden)"), N);
		}
		const FS47GlowPoints* B = W ? W->Glow(TEXT("ext.dishArray.beacons.points")) : nullptr;
		const double Bk = B && B->Num() ? FS47GlowPoints::Factor(B->Time, B->Blink[0], B->Hold, B->Level) : -1;
		int32 ConesOn = 0;
		for (const TSharedPtr<FS47LightCones>& C : Cones) ConesOn += C && C->Visible() ? 1 : 0;
		UE_LOG(LogS47Life, Display, TEXT("S47: life clock %s dawn %.3f evening %.3f sun %.3f hole %.3f flash %.2f meteor %s | beacon %.3f | flora%s | cones %d haze %s | ultra %d"),
			M->Story ? *M->Story->ClockText(false) : TEXT("-"), Sky->Dawn, Sky->Evening, Sky->Sun, Sky->HoleK, Sky->Flash, Sky->MeteorVisible() ? TEXT("on") : TEXT("off"), Bk, *Fl,
			ConesOn, Haze.IsValid() && Haze->Visible() ? TEXT("on") : TEXT("off"), Ultra->Held().Num());
	}
}

// ---------- the self test ----------

TOptional<double> US47WorldLife::SignalHoleFrom() const
{
	if (!M || !M->Story || M->IsFreeform() || !M->Story->At(ES47Phase::Turning)) return {};
	double Event = M->Story->EventClockSec();
	return FMath::IsFinite(Event) && Event >= 0 && Event < 86400 ? TOptional<double>(Event + STAR_HOLE.After) : TOptional<double>();
}

bool US47WorldLife::PassageDone() const { return PassageState == EPassage::Done; }
double US47WorldLife::HoleNow() const { return Sky.IsValid() ? Sky->HoleK : 0; }
FString US47WorldLife::PassagePhase() const
{
	switch (PassageState)
	{
	case EPassage::Pending: return TEXT("pending");
	case EPassage::Running: return TEXT("running");
	case EPassage::Done: return TEXT("done");
	default: return TEXT("idle");
	}
}
void US47WorldLife::PassageReset(bool bDone)
{
	PassageState = bDone ? EPassage::Done : EPassage::Idle;
	PassageSeconds = bDone ? S47SkyEvent::PassageLength + S47SkyEvent::PassageTail : 0;
	bPassageExitReady = bPassageZoneSeeded = bPassageWasInside = false; PassageArea.Empty(); PassageUnknown.Reset();
	if (Sky.IsValid()) { Sky->PassageReset(bDone); Sky->SetPassageTime(-1, bDone); Sky->HoleK = 0; }
}
void US47WorldLife::SetPassagePhase(EPassage Next)
{
	if (PassageState == Next) return;
	PassageState = Next;
	if (Next != EPassage::Pending) bPassageExitReady = false;
	if (M) M->RequestAutosave(false);
	UE_LOG(LogS47Life, Display, TEXT("S47: meteor passage %s at %.3f s"), *PassagePhase(), PassageSeconds);
}
TSharedPtr<FJsonValue> US47WorldLife::PassageSave() const
{
	if (PassageUnknown) return ClonePassageJson(PassageUnknown);
	const auto O = S47J::New(); S47J::Set(O, TEXT("v"), 2); S47J::Set(O, TEXT("phase"), PassagePhase());
	S47J::Set(O, TEXT("elapsed"), PassageSeconds); S47J::Set(O, TEXT("exitReady"), bPassageExitReady);
	return MakeShared<FJsonValueObject>(O);
}
void US47WorldLife::PassageLoad(const TSharedPtr<FJsonValue>& Raw)
{
	PassageReset(false);
	const auto Saved = Raw && Raw->Type == EJson::Object ? Raw->AsObject() : S47J::FObj();
	// Missing is legacy; a present null/scalar/array is malformed and must not become a fresh event.
	if (Raw && !Saved) { PassageReset(true); PassageUnknown = ClonePassageJson(Raw); return; }
	const auto Version = Saved ? Saved->TryGetField(TEXT("v")) : nullptr;
	const bool V1 = Version && Version->Type == EJson::Number && Version->AsNumber() == 1;
	if (!Saved || V1)
	{
		const auto Done = Saved ? Saved->TryGetField(TEXT("done")) : nullptr;
		if (Done && Done->Type == EJson::Boolean && Done->AsBool()) { PassageReset(true); return; }
		if (!Saved || (Done && Done->Type == EJson::Boolean))
		{
			// Flow has restored the story before calling us. Seed geography only on its first free frame.
			// Retain the old spent-window rule; never infer an event from the default clock alone.
			if (const auto From = SignalHoleFrom())
			{
				const double Clock = FMath::Fmod(FMath::Fmod(M->Story->Clock(), 86400.) + 86400., 86400.);
				const double OldAge = Clock - (*From - STAR_HOLE.After + S47SkyEvent::LegacyPassageStartAfter);
				if (OldAge > S47SkyEvent::LegacyPassageWindow) PassageReset(true);
				else PassageState = EPassage::Pending;
			}
			return;
		}
	}
	if (Version && Version->Type == EJson::Number && Version->AsNumber() == 2)
	{
		FString Phase; double Elapsed = 0; bool Exit = false;
		const auto PhaseValue = Saved->TryGetField(TEXT("phase")), TimeValue = Saved->TryGetField(TEXT("elapsed")), ExitValue = Saved->TryGetField(TEXT("exitReady"));
		bool Valid = PhaseValue && PhaseValue->Type == EJson::String && TimeValue && TimeValue->Type == EJson::Number && ExitValue && ExitValue->Type == EJson::Boolean;
		if (Valid)
		{
			Phase = PhaseValue->AsString(); Elapsed = TimeValue->AsNumber(); Exit = ExitValue->AsBool();
			Valid = FMath::IsFinite(Elapsed) && Elapsed >= 0;
		}
		if (Valid && (Phase == TEXT("idle") || Phase == TEXT("pending") || Phase == TEXT("running") || Phase == TEXT("done")))
		{
			const double End = S47SkyEvent::PassageLength + S47SkyEvent::PassageTail;
			PassageState = Phase == TEXT("running") ? EPassage::Running : Phase == TEXT("pending") ? EPassage::Pending : Phase == TEXT("done") ? EPassage::Done : EPassage::Idle;
			PassageSeconds = FMath::Clamp(Elapsed, 0., End);
			if (PassageState == EPassage::Running && PassageSeconds >= End) PassageState = EPassage::Done;
			if (PassageState == EPassage::Idle || PassageState == EPassage::Pending) PassageSeconds = 0;
			if (PassageState == EPassage::Done) PassageSeconds = End;
			bPassageExitReady = PassageState == EPassage::Pending && Exit;
			if (Sky.IsValid()) Sky->SetPassageTime(-1, PassageDone()); // wait for restored spatial eligibility
			return;
		}
	}
	// Unsupported/malformed state is retained verbatim, with playback disabled rather than replayed.
	PassageReset(true); PassageUnknown = ClonePassageJson(Raw);
}
void US47WorldLife::PassageStep(double Dt)
{
	if (!M || !Sky.IsValid()) return;
	const bool Play = M->Mode == US47Main::EMode::Play && !M->IsFreeform();
	const bool Starting = (M->Flow && M->Flow->bStarting) || S47Startup::Blocking();
	const bool Cinematic = M->Story && M->Story->IsCinematic();
	const bool Spatial = Play && !Starting && !Cinematic && M->World && !M->World->bBusy && !M->World->bDriving;
	const FString Area = M->World ? M->World->Area : FString();
	const bool Inside = M->Space == TEXT("room") || M->Space == TEXT("lab");
	const bool Outside = M->Space == TEXT("yard");
	const bool Signal = SignalHoleFrom().IsSet();
	const bool WasRunning = PassageState == EPassage::Running;
	if (Play && !Starting && Signal && PassageState == EPassage::Idle) SetPassagePhase(EPassage::Pending);
	if (Spatial && Area == TEXT("saro") && (Inside || Outside))
	{
		if (PassageState == EPassage::Pending && Signal && bPassageZoneSeeded && PassageArea == Area && bPassageWasInside && Outside)
		{
			bPassageExitReady = true; M->RequestAutosave(false);
		}
		// A restored pose or an area/cab/cinematic transition is a seed, never a fabricated door crossing.
		bPassageZoneSeeded = true; bPassageWasInside = Inside; PassageArea = Area;
	}
	else { bPassageZoneSeeded = false; PassageArea.Empty(); }
	const bool Free = Spatial && Area == TEXT("saro") && Outside && !M->ModalOpen() && !M->bPausedByMenu && M->Story && !M->Story->IsPaused();
	if (PassageState == EPassage::Pending && bPassageExitReady && Signal && Free && HoleNow() >= .9)
	{
		PassageSeconds = 0; SetPassagePhase(EPassage::Running);
	}
	if (WasRunning && PassageState == EPassage::Running && Signal && Free && FMath::IsFinite(Dt) && Dt > 0)
	{
		const double End = S47SkyEvent::PassageLength + S47SkyEvent::PassageTail;
		PassageSeconds = FMath::Min(End, PassageSeconds + Dt);
		if (PassageSeconds >= End) SetPassagePhase(EPassage::Done);
	}
	// Hide indoors, away or during travel without resetting time. An outdoor menu holds the image.
	const bool Visible = Play && Signal && PassageState == EPassage::Running && Spatial && Area == TEXT("saro") && Outside;
	Sky->SetPassageTime(Visible ? PassageSeconds : -1, PassageDone());
}

// N51-CLOUD-NIGHT-20261205 (S47Clouds.cpp; declared here, not in S47Web.h, whose generated header counts its lines): the set or rising sun's
// glow on the clouds, 0..1, held off at night with bNightGate (s47.clouds.NightGlowFix); the clouds' moon light at full night against the old 0.3.
float S47CloudGlowAt(const FVector& SunDirection, float Daylight, float Evening, float Sun, bool bNightGate);
float S47CloudMoonPhase(float SkyMoon, float Daylight, float Evening, bool bOn);
// N92-NIGHT-CLOUD-LIGHT-20261205 (S47Clouds.cpp, s47.clouds.NightLit): how far into the night, the clouds' night floor and moon-lit body as
// multiples of the night's own ambient, the way the moon's light travels from the way to its disc (S47SetCloudMoonDir: at the top).
float S47NightCloudNightK(float Dawn);
float S47NightCloudFloorK(float Dawn, bool bOn);
float S47NightCloudMoonBodyK(float SkyMoon, float Dawn, float Deck, bool bOn);
FVector S47NightCloudMoonTravel(const FVector& ToMoon);

bool US47WorldLife::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What)
	{
		Lines.Add((bCond ? TEXT("ok   worldlife: ") : TEXT("FAIL worldlife: ")) + What); bOk &= bCond;
		UE_LOG(LogS47Life, Display, TEXT("S47: %s"), *Lines.Last());
	};
	// world/glow.ts: the blink (0.55 + 0.45 max(0, sin(t rate + phase))), held, steady
	Check(FMath::IsNearlyEqual(FS47GlowPoints::Factor(1.0, FVector2D(1.6, 0.3), 0, 1), 0.55 + 0.45 * FMath::Max(0.0, FMath::Sin(1.9)), 1e-6), TEXT("glow: a beacon's blink at t 1"));
	Check(FMath::IsNearlyEqual(FS47GlowPoints::Factor(2.5, FVector2D(1.6, 0.3), 0, 1), 0.55f, 1e-6f), TEXT("glow: at the bottom of its blink, 0.55"));
	Check(FMath::IsNearlyEqual(FS47GlowPoints::Factor(2.5, FVector2D(1.6, 0.3), 1, 0.2f), 0.2f, 1e-6f) && FS47GlowPoints::Factor(7, FVector2D::ZeroVector, 0, 1) == 1.f, TEXT("glow: held at a level; a steady one at 1"));
	// world/wind.ts
	S47Wind::WindAt(100);
	Check(FMath::IsNearlyEqual(S47Wind::Wind().Strength, 0.07 * (0.75 + 0.2 * FMath::Sin(11.0) + 0.15 * FMath::Sin(37.0 + 1.3)), 1e-12) && FMath::IsNearlyEqual(S47Wind::Wind().Dir.X, FMath::Cos(0.64 + 0.18 * FMath::Sin(2.3)), 1e-12), TEXT("wind at t 100"));
	// world/backdrop.ts horizonDip; Sky.ts starHoleAt
	Check(FMath::IsNearlyEqual(S47Backdrop::HorizonDip(100), FMath::Atan(100.0 / 20000) * 180 / UE_DOUBLE_PI, 1e-12) && S47Backdrop::HorizonDip(-5) == 0, TEXT("backdrop: the horizon's dip"));
	Check(STAR_HOLE.Fade == 8 && S47StarHoleAt(2 * 3600, 8122) == 0 && S47StarHoleAt(8122 + STAR_HOLE.Fade, 8122) == 1 && FMath::IsNearlyEqual(S47StarHoleAt(8122 + 2, 8122), 0.15625, 1e-12) && FMath::IsNearlyEqual(S47StarHoleAt(8122 + 4, 8122), 0.5, 1e-12) && FMath::IsNearlyEqual(S47StarHoleAt(8122 + 6, 8122), 0.84375, 1e-12) && S47StarHoleAt(23 * 3600, 8122) == 0, TEXT("sky: the authored eight-second star-hole fade has quarter/mid/three-quarter samples, none in the evening"));
	// EveningShift's sky is continuous across sunset and midnight without changing morning story gates.
	FS47Sky EveningSky;
	EveningSky.SetClock(17 * 3600 + 20 * 60);
	Check(EveningSky.Dawn == 0 && EveningSky.Daylight() == 1 && EveningSky.Sun > 0.99 && EveningSky.SunDir.X < -0.8 && EveningSky.SunDir.Y > 0,
		TEXT("evening sky: commute has a western afternoon sun, no morning dawn"));
	double PreviousLight = EveningSky.Daylight();
	bool bEveningContinuous = true;
	for (int32 Minute = 17 * 60 + 21; Minute <= 19 * 60 + 7; ++Minute)
	{
		EveningSky.SetClock(Minute * 60);
		const double Light = EveningSky.Daylight();
		bEveningContinuous &= Light <= PreviousLight && PreviousLight - Light < 0.03 && EveningSky.Dawn == 0;
		PreviousLight = Light;
	}
	Check(bEveningContinuous && EveningSky.Daylight() == 0 && EveningSky.Sun == 0,
		TEXT("evening sky: sunset and blue hour fade monotonically to night without per-minute jumps"));
	EveningSky.SetClock(18 * 3600);
	Check(EveningSky.Daylight() == 1 && EveningSky.StarDimming() == 1 && EveningSky.SunDir.Y > 0 && EveningSky.Sun > 0,
		TEXT("evening sky: 18:00 handover keeps the sunlit palette, no stars, and real sun shadows"));
	int32 EveningThunder = 0;
	EveningSky.OnThunder = [&](double, double) { ++EveningThunder; };
	EveningSky.Update(60, 60);
	Check(EveningThunder == 0 && EveningSky.Flash == 0 && !EveningSky.MeteorVisible(),
		TEXT("evening sky: cheerful arrival has no forced thunder, flash or daytime meteor"));
	EveningSky.SetClock(18 * 3600 + 27 * 60);
	Check(EveningSky.Daylight() > 0.5 && EveningSky.Daylight() < 0.6 && EveningSky.StarDimming() == 1,
		TEXT("evening sky: sunset retains warm twilight while stars are still absent"));
	EveningSky.SetClock(18 * 3600 + 35 * 60);
	Check(EveningSky.Daylight() > 0.3 && EveningSky.StarDimming() == 1 && EveningSky.Sun == 0,
		TEXT("evening sky: 18:35 dusk has no rendered stars despite the old HDR star palette"));
	EveningSky.SetClock(18 * 3600 + 53 * 60);
	Check(EveningSky.Daylight() > 0 && EveningSky.Daylight() < 0.1 && EveningSky.StarDimming() > 0.9 && EveningSky.StarDimming() < 1 && EveningSky.Sun == 0 && EveningSky.SunDir.Y < 0,
		TEXT("evening sky: civil twilight keeps stars nearly fully dimmed with sun below western horizon"));
	EveningSky.SetClock(19 * 3600);
	Check(EveningSky.StarDimming() > 0.9 && EveningSky.StarDimming() < 1,
		TEXT("evening sky: stars still nearly gone at 19:00, the sun only 6 degrees below the horizon"));
	EveningSky.SetClock(20 * 3600);
	Check(EveningSky.StarDimming() == 0, TEXT("evening sky: full stars by 20:00 (Tom, 15 November)"));
	EveningSky.SetClock(19 * 3600 + 30 * 60);
	Check(EveningSky.StarDimming() > 0.3 && EveningSky.StarDimming() < 0.7, TEXT("evening sky: half the stars out at 19:30"));
	EveningSky.SetClock(21 * 3600 + 30 * 60);
	Check(EveningSky.StarDimming() == 0,
		TEXT("evening sky: full star night once the sun is 18 degrees down"));
	{
		// SELFTEST-STARS-20261115: star strength by sun height, falling to nothing by day
		const double S18 = FS47Sky::StarStrengthAtSunElev(-18), S8 = FS47Sky::StarStrengthAtSunElev(-8), S3 = FS47Sky::StarStrengthAtSunElev(-3), P5 = FS47Sky::StarStrengthAtSunElev(5);
		UE_LOG(LogTemp, Display, TEXT("S47: star strength by sun height: -18 %.3f, -8 %.3f, -3 %.3f, +5 %.3f"), S18, S8, S3, P5);
		Check(S18 == 1 && S18 > S8 && S8 > S3 && S3 >= 0 && S3 < 0.01 && P5 == 0 && FS47Sky::StarStrengthAtSunElev(-12) < 0.5,
			TEXT("stars by sun height: -18 whole, then falling through -8 and -3, none at +5"));
		FS47Sky DawnSky; DawnSky.SetClock(5 * 3600 + 15 * 60);
		Check(DawnSky.StarDimming() > 0.99, TEXT("dawn 05:15, the sun below the horizon but the sky bright: the stars are gone"));
	}
	EveningSky.SetClock(24 * 3600);
	const FVector MidnightSun = EveningSky.SunDir;
	EveningSky.SetClock(0);
	Check(EveningSky.Evening == 0 && EveningSky.Dawn == 0 && EveningSky.Sun == 0 && EveningSky.SunDir.Equals(MidnightSun, 1e-12),
		TEXT("evening sky: midnight wrap retains the same night state"));
	EveningSky.SetDawnLift(0.7);
	EveningSky.SetClock(5 * 3600 + 30 * 60);
	Check(EveningSky.Evening == 0 && EveningSky.Dawn == 0.7 && EveningSky.Daylight() == 0.7 && EveningSky.Sun == 0.7,
		TEXT("evening sky: existing 05:30 sunrise and per-area dawn lift retained"));
	EveningSky.SetClock(5 * 3600 + 29 * 60, 2.0);
	Check(EveningSky.Evening == 0 && EveningSky.Sun == 1 && FMath::IsNearlyEqual(EveningSky.SunDir.Y, FMath::Sin(FMath::DegreesToRadians(2.0)), 1e-12),
		TEXT("evening sky: finale sun elevation override retained"));
	{
		// N51-CLOUD-NIGHT-20261205 (s47.sky.NightSunFix, s47.clouds.NightGlowFix): the night's sun stays well under the horizon, the
		// clouds get no false sunset at 22:30, and every minute outside 19:07-24:00 (the dawn, the day, the dusk) is exactly as before.
		IConsoleVariable* SunFix = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.sky.NightSunFix"));
		// (what it was, value and who set it, given back after)
		const FString SunFixWas = SunFix ? SunFix->GetString() : FString();
		const uint32 SunFixSetBy = SunFix ? uint32(SunFix->GetFlags()) & uint32(ECVF_SetByMask) : 0u;
		const auto GiveBack = [SunFix, SunFixWas, SunFixSetBy]
		{
			if (!SunFix) return;
			SunFix->Set(*SunFixWas, ECVF_SetByConsole);
			SunFix->SetFlags(EConsoleVariableFlags((uint32(SunFix->GetFlags()) & ~uint32(ECVF_SetByMask)) | SunFixSetBy));
		};
		auto Elev = [](const FS47Sky& K) { return FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(K.SunDir.Y, -1.0, 1.0))); };
		FS47Sky New, Old;
		bool bSame = true; FString FirstDiff;
		double Highest = -90; int32 HighestAt = -1;
		for (int32 Minute = 0; Minute < 24 * 60; ++Minute)
		{
			if (SunFix) SunFix->Set(1, ECVF_SetByConsole);
			New.SetClock(Minute * 60.0);
			if (SunFix) SunFix->Set(0, ECVF_SetByConsole);
			Old.SetClock(Minute * 60.0);
			// the night, 22:00 to 04:30: under -10 degrees
			if ((Minute >= 22 * 60 || Minute <= 4 * 60 + 30) && Elev(New) > Highest) { Highest = Elev(New); HighestAt = Minute; }
			if (Minute < 19 * 60 + 7)
			{
				const bool bEq = New.SunDir == Old.SunDir && New.Sun == Old.Sun && New.Daylight() == Old.Daylight() && New.SunElevNow == Old.SunElevNow
					&& New.Twilight == Old.Twilight && New.FogColor == Old.FogColor && New.StarDimming() == Old.StarDimming();
				if (!bEq && FirstDiff.IsEmpty()) FirstDiff = FString::Printf(TEXT("first at %02d:%02d"), Minute / 60, Minute % 60);
				bSame &= bEq;
			}
		}
		GiveBack();
		Check(Highest < -10.0, FString::Printf(TEXT("night sun: under -10 degrees all night, 22:00 to 04:30 (highest %.1f at %02d:%02d)"), Highest, HighestAt / 60, HighestAt % 60));
		Check(bSame, FString::Printf(TEXT("night sun: the dawn (05:26 on), the day and the dusk (18:27-19:07) are exactly as with s47.sky.NightSunFix 0%s%s"), FirstDiff.IsEmpty() ? TEXT("") : TEXT(": "), *FirstDiff));
		// the clouds' glow at 22:30: none with both fixes and with either alone; as before (both 0) the false sunset, logged
		const auto GlowAt2230 = [SunFix](int32 SunFixOn, bool bGate)
		{
			if (SunFix) SunFix->Set(SunFixOn, ECVF_SetByConsole);
			FS47Sky G; G.SetClock(22 * 3600 + 30 * 60);
			return S47CloudGlowAt(G.SunDir, float(G.Daylight()), float(G.Evening), float(G.Sun), bGate);
		};
		const float GlowNew = GlowAt2230(1, true), GlowGateOnly = GlowAt2230(0, true), GlowSunFixOnly = GlowAt2230(1, false), GlowOld = GlowAt2230(0, false);
		GiveBack();
		FS47Sky K;
		bool bEnds = true;
		for (const double At : { 18 * 3600 + 27 * 60.0, 18 * 3600 + 40 * 60.0, 19 * 3600 + 0.0, 19 * 3600 + 6 * 60.0, 5 * 3600 + 15 * 60.0, 5 * 3600 + 26 * 60.0, 5 * 3600 + 40 * 60.0 })
		{
			K.SetClock(At);
			bEnds &= S47CloudGlowAt(K.SunDir, float(K.Daylight()), float(K.Evening), float(K.Sun), true) == S47CloudGlowAt(K.SunDir, float(K.Daylight()), float(K.Evening), float(K.Sun), false);
		}
		UE_LOG(LogS47Life, Display, TEXT("S47: night clouds self test: glow at 22:30 %.3f (both fixes), %.3f (s47.sky.NightSunFix alone), %.3f (as before); night sun highest %.1f"),
			GlowNew, GlowSunFixOnly, GlowOld, Highest);
		Check(GlowNew == 0.f && GlowGateOnly == 0.f && GlowSunFixOnly == 0.f, FString::Printf(TEXT("night clouds: no set-sun glow at 22:30, either fix alone holds it off (as before %.2f)"), GlowOld));
		Check(bEnds, TEXT("night clouds: the glow at the dusk (18:27-19:06) and the dawn (05:15-05:40) is the same with s47.clouds.NightGlowFix 0 and 1"));
		// the clouds' moon at full night: a half moon as before, none with no moon, a full one brighter; the evening and the day as before
		const float NoMoon = S47Weather::MoonLight(S47Weather::FMoon{ 0, 0, 0, -30 }), FullHigh = S47Weather::MoonLight(S47Weather::FMoon{ 14.8, 1, 180, 60 });
		const IConsoleVariable* MaxCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.clouds.MoonNightMax"));
		const float MoonMax = FMath::Max(1.f, MaxCv ? MaxCv->GetFloat() : 1.3f);
		const float Ramp = S47CloudMoonPhase(NoMoon, .1f, 0.f, true);
		Check(S47CloudMoonPhase(NoMoon, 0.f, 0.f, true) == 0.f && FMath::IsNearlyEqual(S47CloudMoonPhase(FullHigh, 0.f, 0.f, true), MoonMax, 1e-4f)
			&& S47CloudMoonPhase(1.f, 0.f, 0.f, true) == 1.f && Ramp > .4f && Ramp < .6f
			&& S47CloudMoonPhase(NoMoon, .25f, 0.f, true) == 1.f && S47CloudMoonPhase(NoMoon, .3f, .3f, true) == 1.f && S47CloudMoonPhase(NoMoon, 0.f, 0.f, false) == 1.f,
			FString::Printf(TEXT("night clouds: the moon light follows the moon at night (none %.2f -> 0, full high %.2f -> %.2f, a half moon 1), ramped in from the dusk (%.2f at daylight .1), as before by day"), NoMoon, FullHigh, MoonMax, Ramp));
		// N92-NIGHT-CLOUD-LIGHT-20261205 (s47.clouds.NightLit): the pure mapping, in named parts. The values are the cvars' (defaults: floor 10,
		// body 6); each check holds for any non-negative setting.
		{
			const IConsoleVariable* FloorCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.clouds.NightFloor"));
			const IConsoleVariable* BodyCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.clouds.NightMoonBody"));
			const float FloorWant = FMath::Max(0.f, FloorCv ? FloorCv->GetFloat() : 10.f), BodyWant = FMath::Max(0.f, BodyCv ? BodyCv->GetFloat() : 6.f);
			const float HalfHigh = S47Weather::MoonLight(S47Weather::FMoon{ 7.4, .5, 180, 60 }), Crescent = S47Weather::MoonLight(S47Weather::FMoon{ 3.7, .25, 180, 60 });
			const float FullLow = S47Weather::MoonLight(S47Weather::FMoon{ 14.8, 1, 180, 5 });
			// a: the floor: whole at full night, none from daylight .2, half way at .1, none with the switch off
			Check(FMath::IsNearlyEqual(S47NightCloudFloorK(0.f, true), FloorWant, 1e-4f) && S47NightCloudFloorK(.2f, true) == 0.f && S47NightCloudFloorK(1.f, true) == 0.f
				&& FMath::IsNearlyEqual(S47NightCloudFloorK(.1f, true), FloorWant * .5f, 1e-4f) && S47NightCloudFloorK(0.f, false) == 0.f,
				FString::Printf(TEXT("night clouds lit a: the skyglow floor x%.1f at full night, %.1f at daylight .1, none by day or switched off"), S47NightCloudFloorK(0.f, true), S47NightCloudFloorK(.1f, true)));
			// b: the moon-lit body by phase: none with no moon, rising crescent < half < full, the whole at a full moon high, none on the deck
			const float BNone = S47NightCloudMoonBodyK(NoMoon, 0.f, 0.f, true), BCres = S47NightCloudMoonBodyK(Crescent, 0.f, 0.f, true);
			const float BHalf = S47NightCloudMoonBodyK(HalfHigh, 0.f, 0.f, true), BFull = S47NightCloudMoonBodyK(FullHigh, 0.f, 0.f, true);
			Check(BNone == 0.f && FMath::IsNearlyEqual(BFull, BodyWant, 1e-3f) && (BodyWant == 0.f || (BCres > 0.f && BCres < BHalf && BHalf < BFull))
				&& FMath::IsNearlyEqual(BHalf, BodyWant / MoonMax, 1e-3f) && S47NightCloudMoonBodyK(FullHigh, 0.f, 1.f, true) == 0.f && S47NightCloudMoonBodyK(FullHigh, 0.f, 0.f, false) == 0.f,
				FString::Printf(TEXT("night clouds lit b: the moon-lit body by phase: none %.2f, crescent %.2f, half %.2f, full high %.2f (want %.2f), none on the evening deck or switched off"), BNone, BCres, BHalf, BFull, BodyWant));
			// c: by height: a full moon low gives less than high, below the horizon none; by day none
			const float BLow = S47NightCloudMoonBodyK(FullLow, 0.f, 0.f, true), BDown = S47NightCloudMoonBodyK(S47Weather::MoonLight(S47Weather::FMoon{ 14.8, 1, 180, -10 }), 0.f, 0.f, true);
			Check(BLow < BFull && BDown == 0.f && S47NightCloudMoonBodyK(FullHigh, .2f, 0.f, true) == 0.f,
				FString::Printf(TEXT("night clouds lit c: the moon-lit body by height: full high %.2f, at 5 degrees %.2f, under the horizon %.2f, none by day"), BFull, BLow, BDown));
			// d: the light travels from the disc: down and away from it when high, held at 2 degrees when low, nothing with no disc
			const FVector High = S47NightCloudMoonTravel(FVector(0.f, .6f, .8f)), Low = S47NightCloudMoonTravel(FVector(1.f, 0.f, -.2f));
			Check(High.Equals(FVector(0.f, -.6f, -.8f), 1e-4f) && FMath::IsNearlyEqual(float(Low.Z), -FMath::Sin(FMath::DegreesToRadians(2.f)), 1e-4f) && Low.X < -.99f
				&& FMath::IsNearlyEqual(float(Low.Size()), 1.f, 1e-4f) && S47NightCloudMoonTravel(FVector::ZeroVector).IsZero() && S47NightCloudMoonTravel(FVector(0.f, 0.f, -1.f)).IsZero(),
				FString::Printf(TEXT("night clouds lit d: the moon light travels from the disc (high %s, low %s, held at 2 degrees)"), *High.ToCompactString(), *Low.ToCompactString()));
		}
	}
	{
		// The land's light with the sun down: rising and falling without a jump, whole at dusk, and nothing at all by day or at night.
		bool bSmooth = true;
		double Last = FS47Sky::TwilightAt(0);
		for (int32 Minute = 1; Minute <= 24 * 60; ++Minute)
		{
			const double Now = FS47Sky::TwilightAt(Minute * 60);
			bSmooth &= FMath::Abs(Now - Last) < 0.07;
			Last = Now;
		}
		const auto At = [](int32 H, int32 Mi) { return FS47Sky::TwilightAt((H * 60 + Mi) * 60); };
		Check(bSmooth && At(12, 0) == 0 && At(17, 55) == 0 && At(18, 30) == 1 && At(18, 40) > .8 && At(19, 0) > .2 && At(19, 0) < .3 && At(19, 30) == 0 && At(23, 0) == 0 && At(2, 0) == 0 && At(4, 27) == 0 && At(5, 27) == 1 && At(6, 5) == 0,
			TEXT("twilight: the land's light past sunset and before sunrise is continuous, and the night and the day are as they were"));
		FS47Sky Set; Set.SetClock(18 * 3600 + 40 * 60); const double Free = Set.Twilight; Set.SetClock(5 * 3600 + 29 * 60, 2.0);
		Check(Free > .8 && Set.Twilight == 0, TEXT("twilight: a chapter that sets the sun's height keeps its own ground light"));
	}
	// SKY.md: volumetric cloud cover follows the clock, continuously, without hiding the night.
	{
		bool bBroken = true, bSparse = true, bSmooth = true;
		double Prev = FS47Sky::CloudCoverAt(0), MaxNight = 0, MinDay = 1, MaxDay = 0, MaxStep = 0;
		for (int32 Minute = 1; Minute <= 24 * 60; ++Minute)
		{
			const double Cover = FS47Sky::CloudCoverAt(Minute * 60.0), H = Minute / 60.0;
			bSmooth &= FMath::Abs(Cover - Prev) < 0.01; MaxStep = FMath::Max(MaxStep, FMath::Abs(Cover - Prev));
			if (H >= 7 && H <= 18.8) { bBroken &= Cover >= 0.399 && Cover <= 0.7; MinDay = FMath::Min(MinDay, Cover); MaxDay = FMath::Max(MaxDay, Cover); }
			if (H >= 21 || H <= 4.5) { bSparse &= Cover <= 0.2; MaxNight = FMath::Max(MaxNight, Cover); }
			Prev = Cover;
		}
		Check(bBroken && bSparse && bSmooth && FS47Sky::CloudCoverAt(-5.5 * 3600) >= 0.4 && FMath::Abs(FS47Sky::CloudCoverAt(-86400 + 18.5 * 3600) - FS47Sky::CloudCoverAt(18.5 * 3600)) < 1e-9,
			*FString::Printf(TEXT("clouds: broken 40-70 %% layer by day and dusk (%.3f-%.3f), at most %.2f at night, per-minute step %.4f, evening clock wraps (%.3f)"), MinDay, MaxDay, MaxNight, MaxStep, FS47Sky::CloudCoverAt(-5.5 * 3600)));
		Check(FS47Sky::CloudCoverAt(5 * 3600 + 30 * 60) > FS47Sky::CloudCoverAt(4 * 3600) && FS47Sky::CloudCoverAt(6 * 3600 + 30 * 60) >= 0.4 && FS47Sky::CirrusAt(18.5 * 3600) > FS47Sky::CirrusAt(2 * 3600 + 15 * 60),
			TEXT("clouds: dawn builds the layer back; cirrus thins at night"));
		bOk &= FS47Sky::PassageSelfTest(Lines);
		// INVASION-HUD-20261116: Freeform's night minimum: over the threshold where the land reads, milder than INVASION's, under dusk
		{
			const double Floor = FS47Sky::FreeNightFloor;
			bool bFloor = true, bNoDay = true, bNoDim = true;
			for (double Moon = .2; Moon <= 2.5 + 1e-9; Moon += .05)
			{
				const double L = FS47Sky::FreeformNightLift(Moon, Floor);
				bFloor &= Moon * L >= Floor - 1e-6; bNoDay &= L >= 1 && L <= FS47Sky::FreeMostLift; bNoDim &= Moon * L >= Moon - 1e-9;
				bNoDay &= Moon * L <= FMath::Max(Moon, Floor) + 1e-6; // (never more than the floor or the moon's own)
			}
			// the moon's light at the floor (0.055 the approved half moon) against a quarter of the dusk glow (s47.dusk.Fill 2.2): far under
			const bool bUnderDusk = .055 * Floor < .25 * 2.2 && Floor < S47DevWaves::MinNight;
			Check(bFloor && bNoDay && bNoDim && Floor >= 1.5 && bUnderDusk && FS47Sky::FreeformNightLift(1.0, 0.0) == 1.0 && FS47Sky::FreeformNightLift(2.5, Floor) == 1.0,
				*FString::Printf(TEXT("Freeform night: never under %.1f times the approved half-moon night, moon or none (none lifted %.1f times), under INVASION's %.1f and far under dusk; 0: as before"),
					Floor, FS47Sky::FreeformNightLift(.2, Floor), S47DevWaves::MinNight));
		}
		FS47Sky Holes; Holes.SetClock(2 * 3600 + 15 * 60 + 12 + STAR_HOLE.After + 200);
		Check(Holes.HoleK == 1 && Holes.CloudCover < 0.2, TEXT("clouds: the star hole after 02:15 opens in a sparse night sky (Draw clears its direction)"));
	}
	// the web version's own numbers (export.js lifeOf: tests), when the world is there
	AS47Web* W = nullptr;
	for (TObjectIterator<AS47Web> It; It; ++It) if (It->IsLoaded()) { W = *It; break; }
	const TSharedPtr<FJsonObject> Tests = W ? Obj(W->LifeData(), TEXT("tests")) : nullptr;
	if (!Tests) { Lines.Add(TEXT("ok   worldlife: (no world or no exported tests: the web version's numbers not compared)")); return bOk; }
	// Sky.setClock at six clocks
	if (const TSharedPtr<FJsonObject> Sk = Obj(Tests, TEXT("sky")))
	{
		FS47Sky S;
		S.SetDawnLift(Num(Sk, TEXT("lift"), 0.7));
		S.HoleFrom = Num(Sk, TEXT("holeFrom"), 0);
		int32 Good = 0, All = 0;
		for (const TSharedPtr<FJsonValue>& V : Arr(Sk, TEXT("at")))
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			const double Clock = Num(O, TEXT("clock"));
			S.SetClock(Clock);
			// The legacy export used a 100 s fade. These six fixtures now lie outside
			// the authored 8 s transition; intermediate samples are checked above.
			const bool OutsideFade = Clock <= S.HoleFrom || Clock >= S.HoleFrom + STAR_HOLE.Fade;
			const double ExpectedHole = Clock < S.HoleFrom ? 0. : 1.;
			const FVector Sd = V3(Arr(O, TEXT("sunDir"))), Fg = V3(Arr(O, TEXT("fog")));
			const bool bSame = FMath::IsNearlyEqual(S.Dawn, Num(O, TEXT("dawn")), 1e-9) && FMath::IsNearlyEqual(S.Sun, Num(O, TEXT("sun")), 1e-9) && S.SunDir.Equals(Sd, 1e-9)
				&& OutsideFade && Clock <= 12 * 3600 && FMath::IsNearlyEqual(S.HoleK, ExpectedHole, 1e-9) && FVector(S.FogColor.R, S.FogColor.G, S.FogColor.B).Equals(Fg, 1e-6);
			Good += bSame ? 1 : 0; ++All;
			if (!bSame) Lines.Add(FString::Printf(TEXT("     sky at %.0f: dawn %.6f/%.6f sun %.6f/%.6f hole %.6f/%.6f"), Num(O, TEXT("clock")), S.Dawn, Num(O, TEXT("dawn")), S.Sun, Num(O, TEXT("sun")), S.HoleK, ExpectedHole));
		}
		Check(All > 0 && Good == All, FString::Printf(TEXT("sky: %d of %d legacy clocks retain dawn/sun/haze with the revised hole fade"), Good, All));
	}
	// Flora.make: cells of each patch, drawn from the same seeds and cover rules (the specs built as Init builds them)
	US47Main* Mn = NewObject<US47Main>();
	Mn->Web = W;
	US47WorldLife* L = NewObject<US47WorldLife>();
	L->M = Mn;
	L->BuildFlora(false);
	for (const TSharedPtr<FJsonValue>& V : Arr(Tests, TEXT("flora")))
	{
		const TSharedPtr<FJsonObject> P = V->AsObject();
		FString Name;
		P->TryGetStringField(TEXT("name"), Name);
		const TSharedPtr<FS47Flora>* F = L->Flora.FindByPredicate([&Name](const TSharedPtr<FS47Flora>& X) { return X->Spec.Name == Name; });
		if (!F) { Check(false, FString::Printf(TEXT("flora: no patch %s"), *Name)); continue; }
		int32 Good = 0, All = 0;
		for (const TSharedPtr<FJsonValue>& Cv : Arr(P, TEXT("cells")))
		{
			const TSharedPtr<FJsonObject> C = Cv->AsObject();
			const int32 I = int32(Num(C, TEXT("i"))), J = int32(Num(C, TEXT("j"))), Ki = int32(Num(C, TEXT("ki"))), N = int32(Num(C, TEXT("n")));
			const FS47Flora::FKindCell& Mine = (*F)->CellOf(I, J, Ki);
			bool bSame = Mine.N == N;
			for (const TPair<const TCHAR*, int32>& Which : { TPair<const TCHAR*, int32>(TEXT("first"), 0), TPair<const TCHAR*, int32>(TEXT("last"), N - 1) })
			{
				const TArray<TSharedPtr<FJsonValue>>& Mx = Arr(C, Which.Key);
				if (!bSame || Mx.Num() != 16) continue;
				for (int32 k = 0; k < 16; ++k) bSame &= FMath::Abs(Mine.M[Which.Value * 16 + k] - Mx[k]->AsNumber()) < 1e-4;
			}
			const TArray<TSharedPtr<FJsonValue>>& Cl = Arr(C, TEXT("c"));
			if (bSame && Cl.Num() == 3) for (int32 k = 0; k < 3; ++k) bSame &= FMath::Abs(Mine.C[k] - Cl[k]->AsNumber()) < 1e-5;
			Good += bSame ? 1 : 0; ++All;
			if (!bSame) Lines.Add(FString::Printf(TEXT("     flora %s cell %d,%d kind %d: %d copies here, %d in the web version"), *Name, I, J, Ki, Mine.N, N));
		}
		Check(All > 0 && Good == All, FString::Printf(TEXT("flora %s: %d of %d cells as the web version draws them"), *Name, Good, All));
	}
	return bOk;
}
