#include "S47DinerArcade.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47ArcadeWakes.h"
#include "S47Audio.h"
#include "S47Diner.h"
#include "S47Freeform.h"
#include "S47Image.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47MesaDinerV2.h"
#include "S47Three.h"
#include "S47TownLayer.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	TAutoConsoleVariable<int32> CVarDinerArcade(TEXT("s47.town.DinerArcade"), 1,
		TEXT("DINER-ARCADE-20261122: 1 an upright arcade cabinet on the Mesa Diner's north walk (an original attract loop on its screen, a faint blue light on the ground at night, a use for a thought), 0 nothing added. Read once, when the diner is bound."),
		ECVF_Default);

	const TCHAR* const CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const CylPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const BallPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const LitPath = TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	const TCHAR* const AddPath = TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S");
	const TCHAR* const UseId = TEXT("ff:arcade:cabinet");

	// Plan frame of S47MesaDinerV2 (x along the facade, y out from the front wall): the east wall's outer face is x 18, the walk begins there.
	constexpr double PlanX = 18.04 + .425, PlanY = 2.0;       // the cabinet's middle (back to the wall: 0.85 deep, 0.70 wide)
	constexpr double WalkTop = -.03;                            // the planed walk, under the diner's floor (S47MesaDinerV2 WalkTop)
	constexpr int32 W = 128, H = 96, Frames = 8;                // the attract loop: chunky pixels, 8 frames
	constexpr float FrameSecs = .3f;                            // 3.3 swaps a second, never a strobe
	constexpr double LightLumens = 70.;                         // a pool on the concrete, not a lamp

	// ---- The attract loop, all of it ours: a starfield falling in two layers, two rows of chevron craft swaying side to side, a small delta
	// ship, a bolt, lives as three tiny ships. No letters. Frame K of Frames loops without a seam (the stars move 12 and 24 px of 96).
	void Put(TArray<FColor>& Px, int32 X, int32 Y, FColor C) { if (X >= 0 && X < W && Y >= 0 && Y < H) Px[Y * W + X] = C; }
	void Sprite(TArray<FColor>& Px, int32 X0, int32 Y0, const TCHAR* const* Rows, int32 N, FColor C)
	{
		for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; Rows[Y][X]; ++X) if (Rows[Y][X] == TEXT('#')) Put(Px, X0 + X, Y0 + Y, C);
	}
	TArray<FColor> AttractFrame(int32 K)
	{
		TArray<FColor> Px; Px.Init(FColor(2, 3, 12, 255), W * H);
		// stars
		for (int32 I = 0; I < 44; ++I)
		{
			const bool bFast = I % 4 == 0;
			const int32 X = (I * 37 + 11) % W, Y = ((I * 53 + 7) + K * (bFast ? 24 : 12)) % H;
			Put(Px, X, Y, bFast ? FColor(230, 236, 255, 255) : FColor(90, 104, 160, 255));
			if (bFast) Put(Px, X, (Y + 1) % H, FColor(120, 130, 190, 255));
		}
		const double Ph = UE_DOUBLE_TWO_PI * K / Frames;
		// two rows of chevron craft, a leg flap on odd frames
		static const TCHAR* const CrA[] = { TEXT("#.....#"), TEXT(".#...#."), TEXT(".#####."), TEXT("..###.."), TEXT("...#...") };
		static const TCHAR* const CrB[] = { TEXT("..#.#.."), TEXT(".#####."), TEXT("#.###.#"), TEXT("..###.."), TEXT(".#...#.") };
		for (int32 Row = 0; Row < 2; ++Row) for (int32 Col = 0; Col < 6; ++Col)
		{
			const int32 X = 14 + Col * 16 + FMath::RoundToInt32(7. * FMath::Sin(Ph + Row * 1.9)), Y = 12 + Row * 15;
			Sprite(Px, X, Y, (K + Col) % 2 ? CrA : CrB, 5, Row ? FColor(255, 90, 200, 255) : FColor(255, 190, 60, 255));
		}
		// the player's delta ship and its bolt
		static const TCHAR* const Ship[] = { TEXT("...#..."), TEXT("..###.."), TEXT(".#####."), TEXT("##.#.##"), TEXT("#..#..#") };
		const int32 Sx = 60 + FMath::RoundToInt32(18. * FMath::Sin(Ph + 1.0));
		Sprite(Px, Sx, 78, Ship, 5, FColor(90, 230, 255, 255));
		const int32 By = 76 - (K * 9) % 56;
		for (int32 D = 0; D < 4; ++D) Put(Px, Sx + 3, By + D, FColor(255, 250, 140, 255));
		// lives: three tiny ships bottom left, a score bar of blocks top right (no letters)
		for (int32 L = 0; L < 3; ++L) { Put(Px, 5 + L * 6, 90, FColor(90, 230, 255, 255)); Put(Px, 4 + L * 6, 91, FColor(90, 230, 255, 255)); Put(Px, 5 + L * 6, 91, FColor(90, 230, 255, 255)); Put(Px, 6 + L * 6, 91, FColor(90, 230, 255, 255)); }
		for (int32 B = 0; B < 7; ++B) for (int32 Y = 0; Y < 3; ++Y) Put(Px, 90 + B * 4, 3 + Y, FColor(255, 190, 60, 255));
		// scanlines
		for (int32 Y = 1; Y < H; Y += 2) for (int32 X = 0; X < W; ++X) { FColor& C = Px[Y * W + X]; C.R = uint8(C.R * 7 / 10); C.G = uint8(C.G * 7 / 10); C.B = uint8(C.B * 7 / 10); }
		return Px;
	}
	// the marquee: warm bands round a dark diamond with two chevrons, an emblem of its own and not a word
	UTexture2D* MarqueeTexture()
	{
		constexpr int32 MW = 64, MH = 16;
		TArray<FColor> Px; Px.Init(FColor(200, 90, 20, 255), MW * MH);
		for (int32 Y = 0; Y < MH; ++Y) for (int32 X = 0; X < MW; ++X)
		{
			FColor C(205, 100, 24, 255);
			if (Y < 2 || Y >= MH - 2) C = FColor(255, 214, 120, 255);
			else if (Y == 2 || Y == MH - 3) C = FColor(130, 40, 20, 255);
			const int32 Dx = FMath::Abs(X - MW / 2), Dy = FMath::Abs(Y - MH / 2);
			if (Dx + Dy * 2 <= 12) C = Dx + Dy * 2 <= 9 ? FColor(30, 10, 40, 255) : FColor(255, 214, 120, 255);
			if (Dx + Dy * 2 <= 5) C = FColor(110, 220, 255, 255);
			for (const int32 Off : { 18, 24 }) if (Dx >= Off && Dx < Off + 3 && FMath::Abs(Y - MH / 2 - (Dx - Off)) < 2) C = FColor(255, 214, 120, 255);
			Px[Y * MW + X] = C;
		}
		return S47Image::FromPixels(Px, MW, MH);
	}

	struct FArcade
	{
		TWeakObjectPtr<UMaterialInstanceDynamic> Screen;
		TWeakObjectPtr<UPointLightComponent> Light;
		TArray<TStrongObjectPtr<UTexture2D>> Loop;
		TStrongObjectPtr<UTexture2D> Marquee;
		FTimerHandle Timer;
		FVector At = FVector::ZeroVector;   // Three metres, the cabinet's floor middle
		int32 K = 0, Thought = 0;
		bool bLit = false;
		// ARCADE-WAKES-20261122 (S47ArcadeWakes.h): what the night happening drives, its pictures while it holds the cabinet, and the
		// power at the wall. bWakes: built with s47.town.ArcadeWakes on; bRepower: the power to be set again at the next look.
		FS47ArcadeLive Pub;
		TArray<TStrongObjectPtr<UTexture2D>> Wake;
		bool bWakes = false, bHeld = false, bOff = false, bRepower = false;
	};
	TWeakPtr<FArcade>& Current() { static TWeakPtr<FArcade> C; return C; }
	const FName ColorName(TEXT("Color")), MapName(TEXT("Map"));
	// ARCADE-WAKES-20261122: switched on or off at the wall: the screen (its own loop's frame back on it), the marquee, the coin lamp and the pool
	void Power(FArcade& A, bool bOn)
	{
		if (UMaterialInstanceDynamic* S = A.Screen.Get())
		{
			S->SetVectorParameterValue(ColorName, bOn ? A.Pub.ScreenTint : FLinearColor::Black);
			if (A.Loop.IsValidIndex(A.K)) S->SetTextureParameterValue(MapName, A.Loop[A.K].Get());
		}
		if (UMaterialInstanceDynamic* Mq = A.Pub.MarqueeMid.Get()) Mq->SetVectorParameterValue(ColorName, bOn ? A.Pub.MarqueeTint : FLinearColor::Black);
		if (UMaterialInstanceDynamic* C = A.Pub.CoinMid.Get()) C->SetVectorParameterValue(ColorName, FLinearColor::Black);
		if (UPointLightComponent* L = A.Light.Get()) L->SetIntensity(0.f);
		A.bLit = false; // the hour's rule below lights the pool again when it is night and the cabinet is on
	}
}

const FS47ArcadeLive* S47DinerArcade::Live()
{
	const TSharedPtr<FArcade> A = Current().Pin();
	return A && A->Screen.IsValid() ? &A->Pub : nullptr;
}

void S47DinerArcade::Hold(bool bHeld)
{
	const TSharedPtr<FArcade> A = Current().Pin();
	if (!A || A->bHeld == bHeld) return;
	A->bHeld = bHeld;
	if (bHeld) return;
	// let go: its own frame back on the screen at once, the power set again at the next look, the night's pictures dropped
	if (UMaterialInstanceDynamic* S = A->Screen.Get()) if (A->Loop.IsValidIndex(A->K)) S->SetTextureParameterValue(MapName, A->Loop[A->K].Get());
	if (UMaterialInstanceDynamic* C = A->Pub.CoinMid.Get()) C->SetVectorParameterValue(ColorName, FLinearColor::Black);
	A->bRepower = true;
	A->Wake.Reset();
}

bool S47DinerArcade::Held()
{
	const TSharedPtr<FArcade> A = Current().Pin();
	return A && A->bHeld;
}

void S47DinerArcade::KeepFrames(const TArray<UTexture2D*>& Pics)
{
	const TSharedPtr<FArcade> A = Current().Pin();
	if (!A) return;
	A->Wake.Reset(Pics.Num());
	for (UTexture2D* T : Pics) A->Wake.Emplace(T);
}

UTexture2D* S47DinerArcade::Frame(int32 I)
{
	const TSharedPtr<FArcade> A = Current().Pin();
	return A && A->Wake.IsValidIndex(I) ? A->Wake[I].Get() : nullptr;
}

bool S47DinerArcade::Off()
{
	const TSharedPtr<FArcade> A = Current().Pin();
	return A && A->bOff;
}

FVector S47DinerArcade::PlanAt(US47Main* M, bool bBackEdge)
{
	// F10 can run without a live cabinet. Use this Web's approved V2 translation, never a previous Web's Current().
	FVector Origin = S47MesaDinerV2::RootOrigin();
	if (IsValid(M) && IsValid(M->Web.Get()) && M->Web->MesaDinerV2())
	{
		const FS47Obj Group = M->Web->Obj(TEXT("world.diner.group"));
		if (Group) Origin = Group.WorldPosition();
	}
	return Origin + S47MesaDinerV2::ThreeLocal(bBackEdge ? 18.04 : PlanX, PlanY, WalkTop);
}

void S47DinerArcade::Build(US47Main* M, FS47Diner& Dn)
{
	if (CVarDinerArcade.GetValueOnGameThread() == 0) return;
	if (!M || !M->Web || !M->Inter || !M->UI || !M->TownLayer || !Dn.Group) return;
	AS47Web* Web = M->Web.Get();
	if (!Web->MesaDinerV2()) return; // the plan frame is V2's; the old kit's diner has no such walk
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, CylPath);
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, BallPath);
	UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInterface* Add = LoadObject<UMaterialInterface>(nullptr, AddPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Cube || !Cyl || !Ball || !Lit || !Add) return;

	const TSharedRef<FArcade> A = MakeShared<FArcade>();
	A->bWakes = S47ArcadeWakes::On(); // ARCADE-WAKES-20261122: 0 builds it as before (no coin-door lamp, never switched off)
	const FVector O = Dn.Group.WorldPosition();
	A->At = O + S47MesaDinerV2::ThreeLocal(PlanX, PlanY, WalkTop);
	// the cabinet's frame: forward (+X) out of the wall toward the north (Three -z, Unreal -y: yaw -90), side +Y, up +Z; metres from the floor middle
	const FTransform Base(FRotator(0, -90, 0), S47Three::ToUE(A->At));
	const int32 Parent = Dn.Group.I;

	auto Mat = [&](uint32 Rgb, float Rough)
	{
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, Web);
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Rgb)); D->SetScalarParameterValue(TEXT("Roughness"), Rough); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		return D;
	};
	auto Glow = [&](UTexture2D* Tex, const FLinearColor& Tint)
	{
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Add, Web);
		D->SetVectorParameterValue(TEXT("Color"), Tint);
		D->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0)); D->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, 1, 0, 0));
		D->SetScalarParameterValue(TEXT("UseMap"), 1.f); D->SetTextureParameterValue(TEXT("Map"), Tex); D->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		return D;
	};
	int32 Body = -1, Pieces = 0;
	// one piece: its middle (forward, side, up) and size (deep, wide, high) in metres, a pitch in degrees (screen faces tilt back), a material
	auto Piece = [&](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Material, const FVector& Mid, const FVector& Size, double Pitch, bool bShadow = true)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Web, *FString::Printf(TEXT("S47DinerArcade_%s"), Name));
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Web->GetRootComponent());
		C->SetStaticMesh(Mesh); C->SetMaterial(0, Material); C->SetCastShadow(bShadow);
		C->SetWorldTransform(FTransform(FRotator(Pitch, 0, 0).Quaternion(), Mid * 100., Size) * Base);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		C->RegisterComponent();
		const int32 Node = Web->AdoptNode(C, Parent, FString::Printf(TEXT("ff:arcade:%s"), Name));
		Web->MarkUsable(Node, UseId);
		if (Body < 0) Body = Node;
		++Pieces;
		return C;
	};
	UMaterialInterface* Wood = Mat(0x2e1a10, .62f);       // dark brown wood-grain look, plain colour
	UMaterialInterface* Black = Mat(0x0c0c0e, .45f);
	UMaterialInterface* Steel = Mat(0x9a9d9a, .35f);
	UMaterialInterface* Panel = Mat(0x1b1b22, .5f);
	// lower body between the side panels, the head over it (set back: the screen leans out of its front), the side panels over both
	Piece(TEXT("lower"), Cube, Black, FVector(-.05, 0, .45), FVector(.75, .58, .90), 0);
	Piece(TEXT("head"), Cube, Black, FVector(-.2125, 0, 1.35), FVector(.425, .58, .90), 0);
	Piece(TEXT("sideL"), Cube, Wood, FVector(-.425 + .425, -.31, .45), FVector(.85, .04, .90), 0);
	Piece(TEXT("sideR"), Cube, Wood, FVector(-.425 + .425, .31, .45), FVector(.85, .04, .90), 0);
	Piece(TEXT("headL"), Cube, Wood, FVector(-.1625, -.31, 1.35), FVector(.525, .04, .90), 0);
	Piece(TEXT("headR"), Cube, Wood, FVector(-.1625, .31, 1.35), FVector(.525, .04, .90), 0);
	// the slanted front: a board leaning back from the control panel up to just under the screen (positive pitch = top back)
	Piece(TEXT("slant"), Cube, Panel, FVector(.20, 0, 1.07), FVector(.04, .58, .30), 40);
	// control panel: a shelf out over the lower body, a stick and two buttons
	Piece(TEXT("shelf"), Cube, Panel, FVector(.33, 0, .93), FVector(.22, .62, .05), 0);
	Piece(TEXT("stickShaft"), Cyl, Steel, FVector(.30, -.14, .995), FVector(.016, .016, .09), 0, false);
	Piece(TEXT("stickBall"), Ball, Mat(0xb01818, .3f), FVector(.30, -.14, 1.065), FVector(.046, .046, .046), 0, false);
	Piece(TEXT("buttonA"), Cyl, Mat(0xd8c020, .3f), FVector(.34, .06, .96), FVector(.036, .036, .02), 0, false);
	Piece(TEXT("buttonB"), Cyl, Mat(0xc02424, .3f), FVector(.34, .14, .96), FVector(.036, .036, .02), 0, false);
	// coin door on the lower front, with two slots and a dim red return
	Piece(TEXT("coinDoor"), Cube, Steel, FVector(.3315, 0, .50), FVector(.012, .15, .22), 0, false);
	Piece(TEXT("coinSlotA"), Cube, Mat(0x050505, .6f), FVector(.3405, -.035, .55), FVector(.006, .02, .06), 0, false);
	Piece(TEXT("coinSlotB"), Cube, Mat(0x050505, .6f), FVector(.3405, .035, .55), FVector(.006, .02, .06), 0, false);
	Piece(TEXT("coinReturn"), Cube, Mat(0x601010, .5f), FVector(.3405, 0, .43), FVector(.006, .06, .04), 0, false);
	// the screen: a black bezel and the attract loop in front of it, both leaning back 12 degrees, set in at 1.38 m between the wood cheeks, behind the cheeks' front edge (x .1)
	const FVector ScreenAt(.02, 0, 1.38);
	const FQuat Lean = FRotator(12, 0, 0).Quaternion();
	Piece(TEXT("bezel"), Cube, Black, ScreenAt, FVector(.045, .54, .40), 12);
	for (int32 K = 0; K < Frames; ++K) A->Loop.Add(TStrongObjectPtr<UTexture2D>(S47Image::FromPixels(AttractFrame(K), W, H)));
	if (A->Loop.Num() != Frames || !A->Loop[0].IsValid()) return;
	UMaterialInstanceDynamic* Screen = Glow(A->Loop[0].Get(), FLinearColor(.9f, .9f, .9f));
	Piece(TEXT("screen"), Cube, Screen, ScreenAt + Lean.RotateVector(FVector(.0245, 0, 0)), FVector(.004, .46, .345), 12, false);
	A->Screen = Screen;
	// the marquee over the head: a lit stripe with its own emblem
	A->Marquee.Reset(MarqueeTexture());
	const FLinearColor MarqueeTint(.8f, .6f, .35f);
	if (A->Marquee.IsValid())
	{
		UMaterialInstanceDynamic* MarqueeMid = Glow(A->Marquee.Get(), MarqueeTint);
		Piece(TEXT("marquee"), Cube, MarqueeMid, FVector(.13, 0, 1.71), FVector(.04, .60, .15), 0, false);
		A->Pub.MarqueeMid = MarqueeMid;
	}
	else Piece(TEXT("marquee"), Cube, Mat(0xc86418, .5f), FVector(.13, 0, 1.71), FVector(.04, .60, .15), 0, false);
	// ARCADE-WAKES-20261122: a coin-door lamp on the coin return, dark (additive black adds nothing) until the night happening blinks it
	if (A->bWakes)
	{
		UMaterialInstanceDynamic* Coin = UMaterialInstanceDynamic::Create(Add, Web);
		Coin->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); Coin->SetScalarParameterValue(TEXT("UseMap"), 0.f); Coin->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		Piece(TEXT("coinLamp"), Cube, Coin, FVector(.3445, 0, .43), FVector(.002, .052, .032), 0, false);
		A->Pub.CoinMid = Coin;
	}

	// the walker's box (the pad it stands on is the diner's east walk; the planter stands off at y 6.6)
	{
		const S47MesaDinerV2::FPlanRect R = [] { S47MesaDinerV2::FPlanRect P; P.X0 = 18.04; P.X1 = 18.89; P.Y0 = PlanY - .35; P.Y1 = PlanY + .35; P.Id = TEXT("dress:arcade"); return P; }();
		FS47Rect Box = S47MesaDinerV2::ToWorld(R, O); Box.Id = TEXT("mesaDiner:arcade");
		for (const TCHAR* Walk : { TEXT("road"), TEXT("diner") }) Web->CollidersMutable(Walk).Add(Box);
	}
	// the cool light on the ground in front: one small point light, no shadows, on at night only (changed by the timer below)
	UPointLightComponent* L = NewObject<UPointLightComponent>(Web, TEXT("S47DinerArcade_light"));
	L->SetupAttachment(Web->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
	L->SetWorldLocation(Base.TransformPosition(FVector(.75, 0, 1.15) * 100.));
	L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0); L->SetLightColor(FLinearColor(.35f, .55f, 1.f)); L->SetAttenuationRadius(420); L->SetCastShadows(false);
	L->RegisterComponent();
	A->Light = L;

	// ARCADE-WAKES-20261122: what the night happening drives (S47ArcadeWakes), in Three: the floor middle, the screen's face and the way it looks
	{
		const FVector Face = ScreenAt + Lean.RotateVector(FVector(.0245, 0, 0));
		A->Pub.At = A->At;
		A->Pub.Screen = S47Three::ToThree(Base.TransformPosition(Face * 100.));
		A->Pub.Out = (S47Three::ToThree(Base.TransformPosition(FVector(100., 0, 0))) - S47Three::ToThree(Base.GetLocation())).GetSafeNormal();
		A->Pub.ScreenMid = Screen; A->Pub.Light = L;
		A->Pub.ScreenTint = FLinearColor(.9f, .9f, .9f); A->Pub.MarqueeTint = MarqueeTint; A->Pub.PoolLumens = float(LightLumens);
		Current() = A;
	}

	// E on it: a coin-drop, a bleep or two, and a thought
	FS47Interactable I; I.Id = UseId; I.Object = Web->ObjAt(Body); I.Range = 2.4; I.ExamineRange = 8;
	const TWeakObjectPtr<US47Main> Wm = M;
	I.Label = [] { return FString(TEXT("Arcade cabinet")); };
	I.Examine = [A]
	{
		// ARCADE-WAKES-20261122: awake in the night, or switched off at the wall
		if (A->bHeld) return FString(TEXT("An upright arcade cabinet on the diner's north walk, lit up at this hour. What it is running is not the attract loop it runs by day."));
		if (A->bOff) return FString(TEXT("An upright arcade cabinet on the diner's north walk, switched off at the wall for the night. The screen is dark glass."));
		return FString(TEXT("An upright arcade cabinet on the diner's north walk, wood-grain sides, the attract loop running for nobody. The coin door is dull from hands."));
	};
	I.Use = [Wm, A]
	{
		US47Main* Mn = Wm.Get();
		if (!Mn || !Mn->UI) return;
		// ARCADE-WAKES-20261122: awake in the night, E is the happening's (its high-score table and a thought); switched off, a dead click
		if (S47ArcadeWakes::Use(Mn)) return;
		if (A->bOff && !A->bHeld)
		{
			if (Mn->Audio) { FS47Sound Dead; Dead.Gain = .35f; Dead.Rate = .7f; Dead.At = A->At + FVector(0, 1.0, 0); Mn->Audio->Sfx(TEXT("click"), Dead); }
			Mn->UI->Toast(TEXT("Switched off at the wall for the night. The glass is dark and cold."), 3.6f);
			return;
		}
		if (Mn->Audio)
		{
			FS47Sound Drop; Drop.Gain = .5f; Drop.Rate = .8f; Drop.At = A->At + FVector(0, 1.0, 0); Mn->Audio->Sfx(TEXT("click"), Drop);
			FS47Sound Bleep = Drop; Bleep.Gain = .28f; Bleep.Rate = 2.6f; Bleep.When = .16f; Mn->Audio->Sfx(TEXT("click"), Bleep);
			Bleep.Rate = 3.2f; Bleep.When = .26f; Mn->Audio->Sfx(TEXT("click"), Bleep);
		}
		static const TCHAR* const Thoughts[] = {
			TEXT("The high score has stood since last summer. Nobody in Caliche has beaten it."),
			TEXT("The same ten seconds, over and over, for nobody. Wave after wave."),
			TEXT("A quarter would wake it. You haven't got one, and the ships keep coming down anyway.") };
		Mn->UI->Toast(Thoughts[A->Thought++ % UE_ARRAY_COUNT(Thoughts)], 3.6f);
	};
	M->Inter->Add(I);

	// the loop: swap the screen's frame 3 times a second while the player is near (no allocation: the textures are kept), and the light by the hour
	const TWeakObjectPtr<AS47Web> Ww = Web;
	Web->GetWorldTimerManager().SetTimer(A->Timer, FTimerDelegate::CreateLambda([Wm, Ww, A]
	{
		US47Main* Mn = Wm.Get(); AS47Web* Wb = Ww.Get();
		if (!Mn || !Wb || !A->Screen.IsValid()) { if (Wb) Wb->GetWorldTimerManager().ClearTimer(A->Timer); return; }
		// ARCADE-WAKES-20261122: held by the night happening, the screen, the marquee and the light are its; from one until six (with
		// s47.town.ArcadeWakes) the cabinet is switched off at the wall, set once each time that changes, wherever the player is
		if (A->bHeld) return;
		const double Hour = Mn->Freeform ? FMath::Fmod(Mn->Freeform->Clock(), 86400.) / 3600. : 12.;
		const bool bOff = A->bWakes && S47ArcadeWakes::On() && Mn->Freeform && S47ArcadeWakes::OffAt(Hour);
		if (bOff != A->bOff || A->bRepower) { A->bOff = bOff; A->bRepower = false; Power(*A, !bOff); }
		if (bOff) return;
		if (Mn->Player && FVector::Dist(Mn->Player->Pos, A->At) > 60.) return;
		A->K = (A->K + 1) % Frames;
		A->Screen->SetTextureParameterValue(TEXT("Map"), A->Loop[A->K].Get());
		const bool bNight = Hour < 6.5 || Hour >= 19.;
		if (bNight != A->bLit) { A->bLit = bNight; if (UPointLightComponent* Lt = A->Light.Get()) Lt->SetIntensity(bNight ? float(LightLumens) : 0.f); }
	}), FrameSecs, true);
	UE_LOG(LogTemp, Display, TEXT("S47: diner arcade cabinet: %d pieces, %d-frame attract loop"), Pieces, Frames);
}
