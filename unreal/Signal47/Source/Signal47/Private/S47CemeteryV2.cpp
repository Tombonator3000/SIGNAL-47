#include "S47CemeteryV2.h"
#include "S47TextCritic.h"
#include "HAL/IConsoleManager.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47EventPlaces.h"
#include "S47FarmLights.h"
#include "S47Freeform.h"
#include "S47Inter.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47StreetLamps.h"
#include "S47SaroHero.h"
#include "S47Three.h"
#include "S47TownSites.h"
#include "S47UI.h"
#include "S47Visitors.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CemeteryV2, Log, All);

// CHURCH-CEMETERY-20261113, V2: see the header.
namespace S47CemeteryV2
{
namespace
{
	TAutoConsoleVariable<int32> CVarOn(TEXT("s47.place.CemeteryV2"), 1,
		TEXT("CHURCH-CEMETERY V2: 1 the cemetery behind the church gets its adobe wall, wire fence, wrought-iron gate that opens (E), mercury yard light that hums at night, plastic flowers, a faded flag and a stone-lined path; 0 the plain boxes, as before. Read once, when the town sites are first built: change it before the first Freeform scene."));
	TAutoConsoleVariable<int32> CVarLamp(TEXT("s47.place.CemeteryLamp"), 1,
		TEXT("CHURCH-CEMETERY V2: 1 the yard light by the cemetery gate is lit dusk to dawn and hums; 0 it stands dark and quiet. Live."));
	TAutoConsoleVariable<float> CVarLampCd(TEXT("s47.place.CemeteryLampCd"), 800.f,
		TEXT("CHURCH-CEMETERY V2: the cemetery yard light's spot, candela (the farm's yard lamp is 950). Live."));
	TAutoConsoleVariable<float> CVarHum(TEXT("s47.place.CemeteryHumGain"), .3f,
		TEXT("CHURCH-CEMETERY V2: how loud the yard light's ballast hums near it (0 to 1, before the distance's fall-off; 0: none). Live."));
	TAutoConsoleVariable<int32> CVarShadows(TEXT("s47.place.CemeteryLampShadows"), 1,
		TEXT("CHURCH-CEMETERY V2: 1 the yard light casts shadows (the gate's bars across the path) while the player is within 80 m; 0 never. Live."));
	TAutoConsoleVariable<int32> CVarByItself(TEXT("s47.place.CemeteryGateByItself"), 1,
		TEXT("CHURCH-CEMETERY V2: 1 the cemetery gate is one of the town's doors that something can open with nobody there (S47CalicheAccess::MoveNearestDoor, being taken in town); 0 only the player opens it. Live."));

	const TCHAR* const SiteId = TEXT("cemetery");
	const TCHAR* const GateUse = TEXT("cemetery:gate");
	const TCHAR* const UseFlowers = TEXT("ff:cemetery:flowers");
	const TCHAR* const UseFlag = TEXT("ff:cemetery:flag");
	const TCHAR* const UseLamp = TEXT("ff:cemetery:lamp");
	const TCHAR* const RectIds[3] = { TEXT("cemetery:gate:shut"), TEXT("cemetery:gate:leafN"), TEXT("cemetery:gate:leafS") };
	const TCHAR* const RoadRoot = TEXT("world.legs.road.area.group");

	// What the player reads. Plain 1986 English, no names.
	const TCHAR* const GateText = TEXT("Wrought iron, two leaves between adobe pillars, gone to rust at the feet and the hinges. A drop latch, a cane bolt, and a chain hanging loose with no lock on it.");
	const TCHAR* const FlowersText = S47TextCritic::T(TEXT("Plastic roses and carnations in a coffee can, wired down against the wind. The sun has bleached the red to pink and the blue nearly to white. The can is newer than the flowers. Somebody comes back."),TEXT("Plastic roses and carnations in a coffee can, wired down against the wind. The sun has taken the red to pink and the blue nearly to white. The can is newer than the flowers. Somebody comes back."));
	const TCHAR* const FlowersLook = TEXT("Plastic flowers in a coffee can by the stone, bleached by the sun.");
	const TCHAR* const FlagText = S47TextCritic::T(TEXT("A little flag on a dowel by an upright stone, the kind the veterans' post puts out for Memorial Day. Six months of sun have bleached the red out of it, and it hangs limp."),TEXT("A little flag on a dowel by an upright stone, the kind the veterans' post puts out for Memorial Day. Six months of sun have taken the red out of it, and it hangs limp."));
	const TCHAR* const FlagLook = TEXT("A small flag by a veteran's stone, faded nearly pink and grey.");
	const TCHAR* const LampDay = TEXT("A mercury yard light on a creosoted pole, the kind the co-op puts up for a few dollars a month. The photocell on the head turns it on at dusk.");
	const TCHAR* const LampNight = TEXT("The yard light hums, a steady buzz from the ballast up on the pole. Moths tick against the glass. Its light is cold and a little green.");
	const TCHAR* const LampLook = TEXT("A dusk-to-dawn yard light on a wood pole by the gate.");

	// Colours: mud plaster and its cap, the eroded foot, adobe bricks; black iron, its rust; grey wire, juniper posts; the stones.
	constexpr uint32 Adobe = 0xae9070, AdobeCap = 0xa48a6c, AdobeFoot = 0x8a7158, Brick = 0x8c6d50;
	constexpr uint32 Iron = 0x22201d, Rust = 0x6e3b20, RustBright = 0x8a4b24, RustDark = 0x4b2e1e, Plate = 0x2a2825, Sill = 0x9a958a;
	constexpr uint32 WireGrey = 0x7b7870, WireRust = 0x6a4c36, PostGrey = 0x6d685d, PostDark = 0x57524a;
	constexpr uint32 PoleWood = 0x5a4b3c, Galv = 0x8e918d, BoxGrey = 0x6f746f, Stick = 0x4a3d30;
	constexpr uint32 Stones[] = { 0x8f8574, 0x9d9483, 0x7d7566, 0xa79d8a, 0x6f6a60, 0x958a77 };
	constexpr uint32 Petals[] = { 0xd98aa8, 0xc4565a, 0xe0c96a, 0xe8e2d6, 0x8aa6d6, 0xd99a5a, 0xc77fb8 };
	constexpr uint32 Stem = 0x4f6b3a, CanTin = 0x7b6a55, Jar = 0xa9b6ad, FlagRed = 0xa66a64, FlagWhite = 0xd6cfc0, FlagBlue = 0x55627c;
	// The wire's three strands over the ground; the street lamps' arm reaches this far out from the pole (as on the farm's gable).
	constexpr double Strand[3] = { .30, .62, .94 };
	constexpr double ArmReach = 1.2;
	// The threshold sill (the arch, its sign and the sign's words count from its lowest ground) and the words' height over it.
	constexpr double SillX = -10.95, SillW = .5, SillD = 2.2, WordsUp = 2.05;
	// Mercury vapour at night (as S47FarmLights' yard lamp): blue-green white; just struck, bluer and dim.
	const FLinearColor Mercury(.66f, .86f, 1.f), MercuryCold(.35f, .72f, 1.f);

	struct FState
	{
		TWeakObjectPtr<US47Main> Main;
		TWeakObjectPtr<AS47Web> Scene;
		bool bBuilt = false, bLive = false, bSeated = false;
		double SiteX = 49, SiteZ = 2095.5, SiteYaw = 0;
		FVector Road = FVector::ZeroVector;
		// the gate
		TWeakObjectPtr<USceneComponent> Pivot[2], Latch;
		TArray<TWeakObjectPtr<UPrimitiveComponent>> Bars;       // the leaves' parts (they stop the eye and the use ray)
		FS47Rect Rect[3];                                        // world terms: the shut gateway, the open north leaf, the open south leaf
		int32 Applied[3] = { -1, -1, -1 };
		bool bOpen = false, bByItself = false, bBounceOpen = false;
		double K = 0, LatchK = 0, BounceT = -1, LeafY = 0;
		FVector Hinge[2] = { FVector::ZeroVector, FVector::ZeroVector }, Middle = FVector::ZeroVector;   // three-space
		// the lamp
		TArray<TWeakObjectPtr<UStaticMeshComponent>> LampParts;
		bool bMeshes = false;
		S47StreetLamps::FGlow Glow;
		TWeakObjectPtr<UMaterialInstanceDynamic> LensBox;
		TWeakObjectPtr<USpotLightComponent> Light;
		TWeakObjectPtr<UTextRenderComponent> Words[2];         // the arch's sign: SAN ISIDRO to the church, DESCANSEN EN PAZ inside
		FVector Mount = FVector::ZeroVector, Head = FVector::ZeroVector, SpotAt = FVector::ZeroVector, Aim = FVector::ZeroVector, Out = FVector(0, 0, 1);
		bool bHere = false, bStruck = false, bDark = false, bShadow = false, bLitShown = false;
		double From = -1, Cold = 0, Near = 0, T = 0, SagAt = -1, NextSag = 40, LampTick = 0, DarkTick = 0, Metres = 1e9, ShownK = -1;
		float Cd = 800.f;
	};
	FState St;
	bool bWantOpen = false, bWantSet = false;   // a load's state, come before the gate is built

	bool Live() { return St.bBuilt && St.bLive && St.Main.IsValid() && St.Main->IsFreeform(); }

	double Smooth(double A, double B, double X) { const double T = FMath::Clamp((X - A) / (B - A), 0., 1.); return T * T * (3 - 2 * T); }
	double Hash(int64 N, uint32 Seed)
	{
		uint32 X = uint32(N * 7919) ^ (Seed * 0x9E3779B9u);
		X ^= X >> 16; X *= 0x7feb352du; X ^= X >> 15; X *= 0x846ca68bu; X ^= X >> 16;
		return double(X) / 4294967295. * 2. - 1.;
	}
	double Noise(double T, uint32 Seed)
	{
		const double I = FMath::FloorToDouble(T), F = T - I, U = F * F * (3 - 2 * F);
		return FMath::Lerp(Hash(int64(I), Seed), Hash(int64(I) + 1, Seed), U);
	}

	// A site-local rectangle in world terms (the walker's list: the road's land at x + 8000).
	FS47Rect WorldRect(const FBox2D& Local, const TCHAR* Id)
	{
		FBox2D B(ForceInit);
		const S47TownSites::FSite* Site = S47TownSites::Find(SiteId);
		for (const FVector2D& K : { FVector2D(Local.Min.X, Local.Min.Y), FVector2D(Local.Max.X, Local.Min.Y), FVector2D(Local.Max.X, Local.Max.Y), FVector2D(Local.Min.X, Local.Max.Y) })
			B += Site ? S47TownSites::ToRoad(*Site, K.X, K.Y) : K + FVector2D(St.SiteX, St.SiteZ);
		FS47Rect R; R.MinX = St.Road.X + B.Min.X; R.MaxX = St.Road.X + B.Max.X; R.MinZ = St.Road.Z + B.Min.Y; R.MaxZ = St.Road.Z + B.Max.Y; R.Id = Id; R.bEnabled = false;
		return R;
	}
	bool PlayerIn(const US47Main* M, const FS47Rect& R)
	{
		if (!M || !M->Player || (M->World && M->World->bDriving)) return false;
		const FVector& P = M->Player->Pos; const double Rad = M->Player->Radius;
		return P.X + Rad > R.MinX && P.X - Rad < R.MaxX && P.Z + Rad > R.MinZ && P.Z - Rad < R.MaxZ;
	}
	// The walk's three locks put in the road's list (or brought up to date there), shut as they are.
	void AddRects(US47Main* M)
	{
		if (!M || !M->Web || !St.bSeated) return;
		TArray<FS47Rect>& Walk = M->Web->CollidersMutable(TEXT("road"));
		for (int32 I = 0; I < 3; ++I)
		{
			FS47Rect* Had = Walk.FindByPredicate([Id = RectIds[I]](const FS47Rect& R) { return R.Id == Id; });
			FS47Rect Want = St.Rect[I];
			if (Had) { Want.bEnabled = Had->bEnabled; *Had = Want; } else Walk.Add(Want);
			St.Applied[I] = -1;
		}
	}
	// Shut: the gateway held; open: each leaf held where it stands against the inside, once nobody stands where it came to rest.
	void ApplyWalk(US47Main* M, bool bAllOff = false)
	{
		if (!M || !M->Web || !St.bSeated) return;
		bool Want[3];
		Want[0] = !bAllOff && !St.bOpen;
		for (int32 L = 0; L < 2; ++L) Want[L + 1] = !bAllOff && St.bOpen && St.K > .5 && !PlayerIn(M, St.Rect[L + 1]);
		if (St.Applied[0] == int32(Want[0]) && St.Applied[1] == int32(Want[1]) && St.Applied[2] == int32(Want[2])) return;
		for (FS47Rect& R : M->Web->CollidersMutable(TEXT("road")))
			for (int32 I = 0; I < 3; ++I) if (R.Id == RectIds[I]) R.bEnabled = Want[I];
		for (int32 I = 0; I < 3; ++I) St.Applied[I] = int32(Want[I]);
	}
	void Sfx(US47Main* M, const FString& Name, const FVector& At, float Gain, float Rate, float When = 0.f)
	{
		if (!M || !M->Audio) return;
		FS47Sound O; O.At = At; O.Gain = Gain; O.Rate = Rate; O.When = When;
		M->Audio->Sfx(Name, O);
	}
	void Pose()
	{
		for (int32 L = 0; L < 2; ++L)
		{
			USceneComponent* P = St.Pivot[L].Get();
			if (!P) continue;
			double A = LeafAngle(L, St.K);
			if (St.BounceT >= 0) A += St.bBounceOpen ? -Bounce(St.BounceT, true) : Bounce(St.BounceT, false);
			P->SetWorldRotation(FRotator(0, St.SiteYaw + (L == 0 ? 90. - A : -90. + A), 0));
		}
		if (USceneComponent* Pin = St.Latch.Get()) Pin->SetRelativeRotation(FRotator(LatchLift * St.LatchK, 0, 0));
	}
	void Arrive(US47Main* M, bool bOpened)
	{
		St.BounceT = 0; St.bBounceOpen = bOpened;
		if (!M || !M->Audio) return;
		const FVector Up(0, 1, 0);
		if (bOpened) { Sfx(M, TEXT("metalTap"), St.Hinge[0] + Up, .35f, .7f); Sfx(M, TEXT("metalTap"), St.Hinge[1] + Up, .25f, .64f, .12f); return; }
		// shut: the leaves meet with a clang, and the latch drops into its keeper
		Sfx(M, M->Audio->Or(TEXT("doorMetal"), TEXT("metalTap")), St.Middle, .6f, .82f);
		Sfx(M, TEXT("doorClose"), St.Middle, .35f, .8f, .05f);
		Sfx(M, M->Audio->Or(TEXT("door_latch"), TEXT("switch")), St.Middle, .5f, .9f, .16f);
	}
	void UseGate(bool bByHand)
	{
		US47Main* M = St.Main.Get();
		if (!Live() || !M) return;
		// (shut only when nobody stands in the gateway, as the town's other doors)
		if (St.bOpen && PlayerIn(M, St.Rect[0])) { if (bByHand && M->UI) M->UI->Toast(TEXT("Step clear of the gateway before closing it."), 3); return; }
		St.bOpen = !St.bOpen; St.bByItself = !bByHand; St.BounceT = -1;
		if (M->Audio)
		{
			const FVector Up(0, 1, 0);
			if (St.bOpen && bByHand)
			{
				Sfx(M, M->Audio->Or(TEXT("door_latch"), TEXT("switch")), St.Middle, .5f, 1.f);
				Sfx(M, TEXT("doorCreak0"), St.Hinge[0] + Up, .75f, .72f, .2f);
				Sfx(M, TEXT("doorCreak1"), St.Hinge[1] + Up, .55f, .82f, .34f);
			}
			else if (St.bOpen)
			{
				// by itself: the latch lifts softly, and a long slow groan from each hinge
				Sfx(M, M->Audio->Or(TEXT("door_latch"), TEXT("switch")), St.Middle, .25f, .8f);
				Sfx(M, TEXT("doorCreak0"), St.Hinge[0] + Up, .6f, .55f, .5f);
				Sfx(M, TEXT("doorCreak1"), St.Hinge[1] + Up, .45f, .6f, .9f);
			}
			else
			{
				Sfx(M, TEXT("doorCreak1"), St.Hinge[0] + Up, .5f, .9f);
				Sfx(M, TEXT("doorCreak0"), St.Hinge[1] + Up, .35f, .95f, .15f);
			}
		}
		ApplyWalk(M);
		if (bByHand) M->RequestAutosave(false);
		UE_LOG(LogS47CemeteryV2, Display, TEXT("S47: cemetery: the gate %s %s"), St.bOpen ? TEXT("opened") : TEXT("shut"), bByHand ? TEXT("by hand") : TEXT("by itself"));
	}
	double Pace() { return St.bByItself ? Swing * 2.4 : Swing; }

	void ShowLamp(bool bOn)
	{
		if (USpotLightComponent* L = St.Light.Get()) { if (!bOn) L->SetIntensity(0); if (L->IsVisible() != bOn) L->SetVisibility(bOn); }
		if (St.Glow) S47StreetLamps::Shine(St.Glow, FLinearColor::Black);
		if (UStaticMeshComponent* LampHead = St.Glow.Head.Get()) FS47SaroHero::StreetHead(nullptr, LampHead, St.Light.Get(), FLinearColor::Black, 0.f); // (LAMPS-ALL2-20261201: out with it)
		if (UMaterialInstanceDynamic* D = St.LensBox.Get()) { D->SetScalarParameterValue(TEXT("EmissivePower"), 0.f); D->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black); }
		St.bLitShown = false; St.ShownK = -1;
	}
	void Show(bool bOn)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& W : St.Bars)
			if (UPrimitiveComponent* C = W.Get()) { C->SetHiddenInGame(!bOn); C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
		for (const TWeakObjectPtr<UStaticMeshComponent>& W : St.LampParts) if (UStaticMeshComponent* C = W.Get()) C->SetHiddenInGame(!bOn);
		for (const TWeakObjectPtr<UTextRenderComponent>& W : St.Words) if (UTextRenderComponent* T = W.Get()) T->SetHiddenInGame(!bOn);
		if (!bOn) ShowLamp(false);
	}

	bool Build(US47Main* M, AS47Web* W, const TMap<FString, int32>& Uses)
	{
		const int32 Root = W->Handle(RoadRoot);
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		const S47TownSites::FSite* Site = S47TownSites::Find(SiteId);
		if (Root < 0 || !Cube || !Cyl || !Lit || !Site || !M->Inter) return false;
		St = FState();
		St.Scene = W; St.Main = M; St.SiteX = Site->X; St.SiteZ = Site->Z; St.SiteYaw = Site->Yaw;
		St.Road = S47Legs::ORIGINS(TEXT("road"));
		TMap<uint32, UMaterialInstanceDynamic*> Mats;
		const auto MatOf = [&Mats, Lit, W](uint32 Hex)
		{
			if (UMaterialInstanceDynamic** Had = Mats.Find(Hex)) return *Had;
			// painted iron a little metallic and less rough; rust, mud and wood dull
			const bool bIron = Hex == Iron || Hex == Plate;
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, W);
			D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); D->SetScalarParameterValue(TEXT("Roughness"), bIron ? .62f : .93f);
			D->SetScalarParameterValue(TEXT("Metalness"), bIron ? .35f : 0.f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
			return Mats.Add(Hex, D);
		};
		// ---- the gate: two leaves, each on a pivot at its hinge (moved by Pose), the latch on its own pin ----
		int32 GateNode = -1, Made = 0;
		for (int32 L = 0; L < 2; ++L)
		{
			USceneComponent* Pivot = NewObject<USceneComponent>(W, MakeUniqueObjectName(W, USceneComponent::StaticClass(), FName(L ? TEXT("S47CemeteryGateS") : TEXT("S47CemeteryGateN"))));
			Pivot->SetMobility(EComponentMobility::Movable); Pivot->SetupAttachment(W->GetRootComponent()); Pivot->RegisterComponent();
			St.Pivot[L] = Pivot;
			USceneComponent* Pin = nullptr;
			if (L == 1)
			{
				Pin = NewObject<USceneComponent>(W, MakeUniqueObjectName(W, USceneComponent::StaticClass(), FName(TEXT("S47CemeteryGateLatch"))));
				Pin->SetMobility(EComponentMobility::Movable); Pin->SetupAttachment(Pivot); Pin->RegisterComponent();
				Pin->SetRelativeLocation(FVector(LatchU, 0, LatchW) * 100.);
				St.Latch = Pin;
			}
			// (+v is each leaf's outer face, toward the church, when shut: the south leaf's own y points the other way)
			const double Side = L ? -1. : 1.;
			for (const FBar& B : LeafBars(L))
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("S47CemeteryGateBar"))));
				C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(B.bLatch && Pin ? Pin : Pivot);
				C->SetStaticMesh(B.bRound ? Cyl : Cube); C->SetMaterial(0, MatOf(B.Colour)); C->SetCastShadow(true);
				// as the town sites' parts: the eye, the camera and a use ray stop at it; the walker is held by the gate's own rectangles
				C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
				C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
				C->SetCachedMaxDrawDistance(B.bSmall ? 6000.f : 15000.f);
				C->RegisterComponent();
				C->SetRelativeLocationAndRotation(FVector(B.U, B.V * Side, B.W) * 100., FRotator(B.Pitch, B.Yaw, 0));
				C->SetRelativeScale3D(FVector(B.SU, B.SV, B.SW));
				const int32 Node = W->AdoptNode(C, Root, C->GetName());
				if (Node >= 0) { W->MarkUsable(Node, GateUse); if (GateNode < 0) GateNode = Node; }
				St.Bars.Add(C); ++Made;
			}
		}
		if (GateNode >= 0)
		{
			FS47Interactable It;
			It.Id = GateUse; It.Object = W->ObjAt(GateNode); It.Range = 2.6; It.ExamineRange = 8;
			It.Label = [] { return Live() ? FString(St.bOpen ? TEXT("Close the gate") : TEXT("Open the gate")) : FString(); };
			It.Use = [] { UseGate(true); };
			It.Examine = [] { return Live() ? FString(GateText) : FString(); };
			M->Inter->Add(It);
		}
		// ---- the lived detail's uses (their parts are S47TownSites', each marked with its use) ----
		const auto Look = [&](const TCHAR* Id, const TCHAR* Name, TFunction<FString()> Say, const TCHAR* Seen)
		{
			const int32* Node = Uses.Find(Id);
			if (!Node) return;
			FS47Interactable I;
			I.Id = Id; I.Object = W->ObjAt(*Node); I.Range = 3.0; I.ExamineRange = 9;
			I.Label = [LabelText = FString(Name)] { return Live() ? LabelText : FString(); };
			I.Use = [Said = MoveTemp(Say)] { US47Main* Run = St.Main.Get(); if (Live() && Run && Run->UI && Said) Run->UI->Toast(Said(), 8.f); };
			I.Examine = [SeenText = FString(Seen)] { return Live() ? SeenText : FString(); };
			M->Inter->Add(I);
		};
		Look(UseFlowers, TEXT("Flowers"), [] { return FString(FlowersText); }, FlowersLook);
		Look(UseFlag, TEXT("Flag"), [] { return FString(FlagText); }, FlagLook);
		Look(UseLamp, TEXT("Yard light"), [] { return FString(St.bStruck ? LampNight : LampDay); }, LampLook);
		// ---- the lamp's head: the street lamps' wood arm and cobra head (S47StreetLamps), as on the farm's gable; boxes without them ----
		const auto Part = [W](UStaticMesh* Shape, UMaterialInterface* Material, bool bShadow)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, MakeUniqueObjectName(W, UStaticMeshComponent::StaticClass(), FName(TEXT("S47CemeteryLampPart"))));
			C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent()); C->SetStaticMesh(Shape);
			if (Material) for (int32 I = 0; I < C->GetNumMaterials(); ++I) C->SetMaterial(I, Material);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetGenerateOverlapEvents(false);
			C->SetCanEverAffectNavigation(false); C->SetCastShadow(bShadow);
			C->RegisterComponent();
			return C;
		};
		UStaticMesh* WoodArm = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Signal47/Art/StreetLamps/SM_StreetLamp_WoodArm.SM_StreetLamp_WoodArm"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UStaticMesh* Cobra = WoodArm ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Signal47/Art/StreetLamps/SM_StreetLamp_Head.SM_StreetLamp_Head"), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (WoodArm && Cobra)
		{
			UStaticMeshComponent* A = Part(WoodArm, nullptr, true); S47StreetLamps::MatchLodSlots(A);
			UStaticMeshComponent* H = Part(Cobra, nullptr, true);
			St.Glow = S47StreetLamps::Dress(W, H);   // (STREETLAMP-GLOW: the lens on every LOD and its halo)
			St.LampParts.Add(A); St.LampParts.Add(H); St.bMeshes = true;
		}
		else
		{
			UStaticMeshComponent* A = Part(Cube, MatOf(0x171716), true);
			UStaticMeshComponent* H = Part(Cube, MatOf(0x9a9c98), true);
			UMaterialInstanceDynamic* Lens = UMaterialInstanceDynamic::Create(Lit, W);
			Lens->SetVectorParameterValue(TEXT("Color"), FLinearColor(.5f, .55f, .55f)); Lens->SetScalarParameterValue(TEXT("Roughness"), .3f);
			Lens->SetScalarParameterValue(TEXT("NativeLighting"), 1); Lens->SetScalarParameterValue(TEXT("EmissivePower"), 0.f);
			UStaticMeshComponent* G = Part(Cube, Lens, false);
			St.LensBox = Lens; St.LampParts.Add(A); St.LampParts.Add(H); St.LampParts.Add(G);
		}
		for (const TWeakObjectPtr<UStaticMeshComponent>& P : St.LampParts) if (UStaticMeshComponent* C = P.Get()) W->AdoptNode(C, Root, C->GetName());
		// ---- the sign's words, pale on the dark plate as the town sites' boards are ----
		for (int32 I = 0; I < 2; ++I)
		{
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(W, MakeUniqueObjectName(W, UTextRenderComponent::StaticClass(), FName(TEXT("S47CemeterySign"))));
			T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(W->GetRootComponent());
			T->SetText(FText::FromString(I ? TEXT("DESCANSEN EN PAZ") : TEXT("SAN ISIDRO"))); T->SetWorldSize(I ? 7.5f : 13.f);
			T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
			T->SetTextRenderColor(FColor(236, 232, 214)); T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false);
			T->RegisterComponent();
			W->AdoptNode(T, Root, T->GetName());
			St.Words[I] = T;
		}
		{
			USpotLightComponent* L = NewObject<USpotLightComponent>(W, MakeUniqueObjectName(W, USpotLightComponent::StaticClass(), FName(TEXT("S47CemeteryLampSpot"))));
			L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetLightColor(Mercury);
			L->SetInnerConeAngle(36.f); L->SetOuterConeAngle(68.f); L->SetAttenuationRadius(2600.f); L->SetSourceRadius(6.f);
			L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(.3f); L->SetVisibility(false); L->RegisterComponent();
			St.Light = L;
		}
		St.bBuilt = true;
		St.bOpen = bWantSet ? bWantOpen : false; St.K = St.LatchK = St.bOpen ? 1 : 0;
		UE_LOG(LogS47CemeteryV2, Display, TEXT("S47: cemetery: the gate built (%d parts on two leaves, %s), the yard light's head %s"), Made, St.bOpen ? TEXT("open") : TEXT("shut"),
			St.bMeshes ? TEXT("the street lamps' wood arm and cobra head") : TEXT("boxes (no street lamp meshes in this build)"));
		return true;
	}

	// The lamp: the photocell, the strike and its warming, a dropout and restrike, a sag now and then, the hum.
	void StepLamp(US47Main* M, double Dt)
	{
		FS47FreeformSession* F = M->Freeform.Get();
		if (!F || !St.Light.IsValid()) return;
		St.LampTick -= Dt;
		if (St.LampTick <= 0)
		{
			St.LampTick = .25;
			const FString Area = M->Web->Area();
			St.bHere = Area == TEXT("road") || Area == TEXT("diner");
			const double Clock = F->Clock(), Hour = FMath::Fmod(Clock, 86400.) / 3600.;
			St.DarkTick -= .25;
			if (St.DarkTick <= 0)
			{
				// out the night something big came to the cemetery: nobody switches it on again (as the town sites' lamps)
				St.DarkTick = 1;
				static const FString Id(SiteId);
				St.bDark = F->EventPlaces && F->EventPlaces->LastNight(Id) == FS47FreeformSession::NightOf(Clock) && FS47Visitors::Big(F->EventPlaces->LastKind(Id));
			}
			const double Town = S47CalicheAccess::TownLampLevel();
			St.Near = M->Omen && St.bHere ? M->Omen->SenseAt(St.SpotAt, FS47Omen::SenseWiden, nullptr, nullptr, ES47OmenChannel::Lamp) : 0.;
			const bool bCell = CVarLamp.GetValueOnGameThread() != 0 && S47FarmLights::YardOn(Hour);
			if (!bCell) St.From = -1;
			else
			{
				// when the photocell tripped tonight, from the clock (one already on when the game is opened is warm already), as the farm's
				if (St.From < 0 || Clock < St.From - RestrikeSeconds - 1) St.From = Clock - FMath::Fmod((Hour - 18.8 + 24.) * 3600., 86400.);
				// mercury goes out with a dip in the supply (something near, the town's power) and will not strike again until it has cooled
				if (St.Near > .45 || Town < .2 || St.bDark) St.From = FMath::Max(St.From, Clock + RestrikeSeconds);
			}
			St.bStruck = bCell && Clock >= St.From;
			St.Cold = St.bStruck ? FMath::Clamp((Clock - St.From) / WarmSeconds, 0., 1.) : 0.;
			// the light's colour and shadows four times a second; the hum
			St.Metres = 1e9;
			if (M->Player && St.bHere) St.Metres = FVector::Dist(M->Player->Pos + FVector(0, 1.6, 0), St.Head);
			if (USpotLightComponent* L = St.Light.Get())
			{
				if (St.bStruck) L->SetLightColor(FMath::Lerp(MercuryCold, Mercury, float(St.Cold)));
				const bool bShadow = St.bStruck && St.bHere && CVarShadows.GetValueOnGameThread() != 0 && St.Metres < 80;
				if (L->CastShadows != bShadow) L->SetCastShadows(bShadow);
			}
			St.Cd = FMath::Max(0.f, CVarLampCd.GetValueOnGameThread());
			if (US47Audio* A = IsValid(M->Audio) ? M->Audio.Get() : nullptr; A && A->Ctx.IsValid())
			{
				static const FString HumKey(TEXT("cemetery-yardlight"));
				const bool bOut = St.bHere && M->Space == TEXT("yard") && !(M->World && M->World->bDriving);
				const bool bStrain = St.bStruck && (St.Cold < 1 || St.SagAt >= 0 || St.Near > .15);
				const float Want = bOut ? float(HumLevel(St.Metres, St.bStruck ? Strike(St.Cold) : 0., bStrain, FMath::Clamp(CVarHum.GetValueOnGameThread(), 0.f, 1.f))) : 0.f;
				if (Want > 0 && A->HumGainOf(HumKey) < 0) A->Hum(HumKey, St.Head, 0.f, 120.f);
				if (A->HumGainOf(HumKey) >= 0) A->HumGainTo(HumKey, Want, bStrain ? .12f : .3f);
			}
		}
		if (!St.bHere || !St.bStruck) { if (St.bLitShown) ShowLamp(false); return; }
		St.T += Dt;
		// a sag now and then once it is warm, while someone is near enough to see it: one slow dip, never a strobe
		if (St.SagAt >= 0) { St.SagAt += Dt; if (St.SagAt > SagSecs) St.SagAt = -1; }
		else if (St.Cold >= 1 && St.Metres < 70 && (St.NextSag -= Dt) <= 0) { St.SagAt = 0; St.NextSag = FMath::FRandRange(30.f, 80.f); }
		double K = Strike(St.Cold) * Sag(St.SagAt) * FMath::Clamp(S47CalicheAccess::TownLampLevel(), 0., 1.);
		if (St.Near > .15) K *= 1 - .3 * FMath::Clamp((St.Near - .15) / .3, 0., 1.) * (.5 + .5 * Noise(St.T * 9.1, 47));
		if (FMath::Abs(K - St.ShownK) < .002 && St.bLitShown && !St.Glow) return;
		St.ShownK = K;
		const FLinearColor Colour = FMath::Lerp(MercuryCold, Mercury, float(St.Cold));
		if (USpotLightComponent* L = St.Light.Get()) { L->SetIntensity(float(St.Cd * K)); if (!L->IsVisible()) L->SetVisibility(true); }
		if (St.Glow) S47StreetLamps::Shine(St.Glow, Colour * float(6. * K));
		// LAMPS-ALL2-20261201 (Tom 1 Dec: every lamp as SARO's street lamps): the cobra head the yard heads' bowl and cone of glows (s47.look.LampsAll; 0 as before)
		if (UStaticMeshComponent* LampHead = St.Glow.Head.Get()) FS47SaroHero::StreetHead(nullptr, LampHead, St.Light.Get(), Colour, float(K));
		if (UMaterialInstanceDynamic* D = St.LensBox.Get()) { D->SetScalarParameterValue(TEXT("EmissivePower"), float(2.4 * K)); D->SetVectorParameterValue(TEXT("Emissive"), Colour); }
		St.bLitShown = true;
	}
}

bool On() { static const bool bOn = CVarOn.GetValueOnAnyThread() != 0; return bOn; }

// ---------------------------------------------------------------- the parts on the site

void Shape(S47TownSites::FSite& S)
{
	using namespace S47TownSites;
	const auto Part = [](double X, double Z, double W, double D, double H, uint32 Colour, bool bSolid)
	{
		FPart P; P.X = X; P.Z = Z; P.W = W; P.D = D; P.H = H; P.Colour = Colour; P.bSolid = bSolid; return P;
	};
	const auto Put = [&S](FPart P, const TCHAR* Group, double Cull) { P.Group = Group; P.Cull = float(Cull); return S.Parts.Add(MoveTemp(P)); };
	const TCHAR* const WallG = TEXT("cemetery_wall");
	const TCHAR* const GateG = TEXT("cemetery_gate");
	const TCHAR* const FenceG = TEXT("cemetery_fence");
	const TCHAR* const LampG = TEXT("cemetery_lamp");
	const TCHAR* const FlowersG = TEXT("cemetery_flowers");
	const TCHAR* const FlagG = TEXT("cemetery_flag");
	const TCHAR* const PathG = TEXT("cemetery_path");
	const int32 First = S.Parts.Num();

	// ---- the front: a low adobe wall on the church side (x -11), in pieces that each follow the land, the gate's pillars in it ----
	const auto Wall = [&](double Z0, double Z1, int32 Pieces)
	{
		const double Len = (Z1 - Z0) / Pieces;
		for (int32 I = 0; I < Pieces; ++I)
		{
			const double Zc = Z0 + Len * (I + .5);
			Put(Part(-11.0, Zc, .40, Len + .01, .95, Adobe, true), WallG, 0);
			FPart Cap = Part(-11.0, Zc, .46, Len + .03, .06, AdobeCap, false); Cap.Lift = .95; Put(Cap, WallG, 0);
			Put(Part(-11.0, Zc, .47, Len + .02, .16, AdobeFoot, false), WallG, 0);   // the foot, eroded dark by rain splash
		}
	};
	Wall(-11.2, -1.7, 4); Wall(1.7, 10.2, 4);
	// where the plaster fell: two or three adobe bricks showing, a little proud, on both faces
	struct FBricks { double Face, Z, Up; };
	for (const FBricks& B : { FBricks{ -11.206, -8.4, .38 }, FBricks{ -11.206, -4.9, .55 }, FBricks{ -11.206, 3.6, .30 }, FBricks{ -11.206, 7.9, .62 }, FBricks{ -10.794, -6.6, .45 }, FBricks{ -10.794, 5.3, .34 } })
		for (const FVector& Q : { FVector(0, 0, 0), FVector(0, .37, 0), FVector(0, .18, .11) })
		{
			FPart P = Part(B.Face, B.Z + Q.Y, .012, .34, .10, Brick, false); P.Lift = B.Up + Q.Z; Put(P, WallG, 90);
		}
	// the pillars, 0.6 m square, a cap and a cement pot on each; the iron pintles the leaves hang on
	for (const double Sgn : { -1.0, 1.0 })
	{
		const double Zp = Sgn * 1.4;
		Put(Part(-11.0, Zp, .6, .6, 1.62, Adobe, true), GateG, 0);
		FPart Cap = Part(-11.0, Zp, .70, .70, .08, AdobeCap, false); Cap.Lift = 1.62; Put(Cap, GateG, 0);
		Put(Part(-11.0, Zp, .66, .66, .18, AdobeFoot, false), GateG, 0);
		FPart Pot = Part(-11.0, Zp, .22, .22, .14, AdobeCap, false); Pot.bRound = true; Pot.Lift = 1.70; Put(Pot, GateG, 0);
		for (const double Up : { .33, 1.15 }) { FPart Pin = Part(HingeX, Sgn * 1.08, .03, .04, .025, RustDark, false); Pin.Lift = Up; Put(Pin, GateG, 60); }   // (the leaves' barrels at .28 and 1.10 over their foot, Clear over the ground)
	}
	// the threshold, a concrete sill; the arch over the gate springs from the pillars' caps and holds a sheet-iron sign
	const int32 SillI = Put(Part(SillX, 0, SillW, SillD, .03, Sill, false), GateG, 0);
	{
		constexpr double R = 1.4, Base = 1.70, Rise = .58;
		for (int32 I = 0; I < 8; ++I)
		{
			const double A0 = PI * I / 8, A1 = PI * (I + 1) / 8;
			const double Za = -R * FMath::Cos(A0), Zb = -R * FMath::Cos(A1), Ha = Base + Rise * FMath::Sin(A0), Hb = Base + Rise * FMath::Sin(A1);
			const double Run = Zb - Za, Up = Hb - Ha;
			FPart P = Part(-11.0, (Za + Zb) * .5, FMath::Sqrt(Run * Run + Up * Up) + .015, .035, .035, I % 3 == 1 ? RustDark : Iron, false);
			P.Yaw = 90; P.Pitch = FMath::RadiansToDegrees(FMath::Atan2(Up, Run)); P.Lift = (Ha + Hb) * .5 - .0175; P.LiftFrom = SillI;
			Put(P, GateG, 0);
		}
		FPart Sign = Part(-11.0, 0, .012, 1.44, .26, Plate, false); Sign.Lift = 1.92; Sign.LiftFrom = SillI; Put(Sign, GateG, 0);
		for (const double Hz : { -.42, .42 }) { FPart Hg = Part(-11.0, Hz, .02, .02, .075, Iron, false); Hg.Lift = 2.18; Hg.LiftFrom = SillI; Put(Hg, GateG, 0); }
		// (its words are S47CemeteryV2's own, set on the sill's lowest ground as the plate is: Build, Seat)
	}

	// ---- the wire fence on the other three sides: juniper posts, three strands, a stay in each bay ----
	const auto Wire = [&](double Ax, double Az, double Bx, double Bz, int32 Seed, bool bFirst, bool bHeavyA, bool bHeavyB)
	{
		const bool bAlongX = FMath::Abs(Bx - Ax) > FMath::Abs(Bz - Az);
		const double Len = FMath::Abs(bAlongX ? Bx - Ax : Bz - Az);
		const int32 Bays = FMath::Max(1, FMath::CeilToInt(Len / 3.0));
		FRandomStream Rnd(Seed);
		for (int32 I = 0; I <= Bays; ++I)
		{
			const double T = double(I) / Bays, Px = Ax + (Bx - Ax) * T, Pz = Az + (Bz - Az) * T;
			const bool bHeavy = (I == 0 && bHeavyA) || (I == Bays && bHeavyB);
			const double Lean = Rnd.FRandRange(-3.f, 3.f), Turn = Rnd.FRandRange(0.f, 180.f), Tall = Rnd.FRandRange(-.04f, .04f);
			const bool bDark = Rnd.FRand() < .3f;
			if (I > 0 || bFirst)
			{
				FPart P = Part(Px, Pz, bHeavy ? .16 : .11, bHeavy ? .16 : .11, (bHeavy ? 1.22 : 1.12) + Tall, bDark ? PostDark : PostGrey, false);
				P.bRound = true; P.Pitch = Lean; P.Yaw = Turn; Put(P, FenceG, 140);
			}
			if (I == Bays) break;
			const double Mx = Px + (Bx - Ax) * .5 / Bays, Mz = Pz + (Bz - Az) * .5 / Bays, L = Len / Bays;
			for (int32 K = 0; K < 3; ++K)
			{
				// (the middle strand holds the walker, as the old fence's middle rail did)
				FPart W = Part(Mx, Mz, bAlongX ? L : .01, bAlongX ? .01 : L, .01, K == 0 ? WireRust : WireGrey, K == 1); W.Lift = Strand[K]; Put(W, FenceG, 120);
			}
			FPart Stay = Part(Mx, Mz, .012, .012, .66, WireRust, false); Stay.Lift = .28; Put(Stay, FenceG, 80);
		}
	};
	// a straight piece of wire between two points at two heights (tipped and turned to lie between them), never solid
	const auto Seg = [&](double X0, double Z0, double H0, double X1, double Z1, double H1, uint32 Colour)
	{
		const double Dx = X1 - X0, Dz = Z1 - Z0, Run = FMath::Sqrt(Dx * Dx + Dz * Dz), Up = H1 - H0;
		FPart P = Part((X0 + X1) * .5, (Z0 + Z1) * .5, FMath::Sqrt(Run * Run + Up * Up), .01, .01, Colour, false);
		P.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dz, Dx)); P.Pitch = FMath::RadiansToDegrees(FMath::Atan2(Up, Run)); P.Lift = FMath::Max(.005, (H0 + H1) * .5 - .005);
		Put(P, FenceG, 100);
	};
	// a bay whose wire was pushed down: each strand in two pieces down to its low middle, which is pushed out too
	const auto Sagged = [&](double Ax, double Az, double Bx, double Bz, double OutX, double OutZ, const double (&Low)[3])
	{
		const double Mx = (Ax + Bx) * .5 + OutX, Mz = (Az + Bz) * .5 + OutZ;
		for (int32 K = 0; K < 3; ++K)
		{
			Seg(Ax, Az, Strand[K], Mx, Mz, Low[K], K == 0 ? WireRust : WireGrey);
			Seg(Mx, Mz, Low[K], Bx, Bz, Strand[K], K == 0 ? WireRust : WireGrey);
		}
	};
	// north: from the wall to the gap a panel was cut out of, and on to the north-east corner
	Wire(-10.72, -11, NorthGapX0, -11, 1101, true, true, false);
	Wire(NorthGapX1, -11, 11, -11, 1102, true, false, true);
	for (const double Gx : { NorthGapX0, NorthGapX1 })   // the cut ends, hanging
		for (int32 K = 0; K < 3; ++K) Seg(Gx, -11, Strand[K], Gx + (Gx < 4 ? .13 : -.13), -10.98, Strand[K] - .15, K == 0 ? WireRust : WireGrey);
	// east: the corner to the low place cattle pushed down, and on to the south-east corner
	Wire(11, -11, 11, EastLowZ0, 1103, false, false, false);
	{ const double Low[3] = { .12, .22, .36 }; Sagged(11, EastLowZ0, 11, EastLowZ1, .22, 0, Low); }
	{ FPart Stay = Part(11.38, .3, .66, .012, .012, WireRust, false); Stay.Yaw = 70; Stay.Lift = .01; Put(Stay, FenceG, 80); }   // its stay, down in the grass
	Wire(11, EastLowZ1, 11, 10, 1104, true, false, true);
	// south: the corner to the broken post by the waitress's yard, a stile of flat stones over it, and on to the wall
	Wire(11, 10, SouthLowX1, 10, 1105, false, false, false);
	{ const double Low[3] = { .14, .24, .38 }; Sagged(SouthLowX1, 10, SouthLowX0, 10, 0, .18, Low); }
	{
		const double Mid = (SouthLowX0 + SouthLowX1) * .5;
		FPart Stub = Part(Mid, 10.15, .12, .12, .34, PostDark, false); Stub.bRound = true; Stub.Pitch = 9; Stub.Yaw = 80; Put(Stub, FenceG, 120);
		FPart Top = Part(Mid + .3, 10.65, .8, .1, .1, PostDark, false); Top.Yaw = 20; Top.Lift = .005; Put(Top, FenceG, 100);   // its top, lying where it fell
		FPart In = Part(Mid, 9.45, .48, .36, .07, Stones[2], false); In.Yaw = 8; Put(In, FenceG, 90);
		FPart Outside = Part(Mid - .1, 10.75, .46, .34, .07, Stones[4], false); Outside.Yaw = -12; Put(Outside, FenceG, 90);
	}
	Wire(SouthLowX0, 10, -10.72, 10, 1106, true, false, true);
	// the corner braces (a rail from the corner post to the next, at knee height)
	{
		const double NB = 6.2 / FMath::CeilToInt(6.2 / 3.0), EB = 8.9 / FMath::CeilToInt(8.9 / 3.0);
		FPart N = Part(11 - NB * .5, -11, NB, .08, .08, PostGrey, false); N.Lift = .78; Put(N, FenceG, 120);
		FPart E = Part(11, 10 - EB * .5, .08, EB, .08, PostGrey, false); E.Lift = .78; Put(E, FenceG, 120);
	}

	// ---- the lamp's pole (its arm, head and light are S47CemeteryV2's own): a creosoted pole, a conduit, the disconnect box ----
	{
		FPart P = Part(PoleX, PoleZ, .24, .24, PoleH, PoleWood, true); P.bRound = true; P.Use = UseLamp;
		const int32 PoleI = Put(P, LampG, 0);
		FPart C = Part(PoleX + .13, PoleZ, .03, .03, 5.0, Galv, false); C.Lift = .15; C.LiftFrom = PoleI; Put(C, LampG, 120);
		FPart B = Part(PoleX - .16, PoleZ, .10, .22, .30, BoxGrey, false); B.Lift = 1.45; B.LiftFrom = PoleI; B.Use = UseLamp; Put(B, LampG, 90);
	}

	// ---- plastic flowers in coffee cans and jars, on the east side of five stones (Config/Props/church_cosmos.json) ----
	struct FBunch { double X, Z; int32 Seed; };
	for (const FBunch& B : { FBunch{ -4.68, 2.13, 1 }, FBunch{ -1.80, -4.35, 2 }, FBunch{ 1.52, 2.22, 3 }, FBunch{ 6.90, 4.53, 4 }, FBunch{ 9.62, 2.18, 5 } })
	{
		FRandomStream Rnd(19861113 + B.Seed * 131);
		FPart Can = Part(B.X, B.Z, .11, .11, .15, B.Seed % 2 ? CanTin : Jar, false); Can.bRound = true; Can.Use = UseFlowers;
		const int32 CanI = Put(Can, FlowersG, 55);
		const int32 N = 4 + Rnd.RandRange(0, 2);
		for (int32 K = 0; K < N; ++K)
		{
			const double Tilt = Rnd.FRandRange(6.f, 22.f), Dir = 360. * K / N + Rnd.FRandRange(-25.f, 25.f), H = Rnd.FRandRange(.24f, .40f);
			const double Bx = B.X + Rnd.FRandRange(-.025f, .025f), Bz = B.Z + Rnd.FRandRange(-.025f, .025f);
			const double Th = FMath::DegreesToRadians(Tilt), Ph = FMath::DegreesToRadians(Dir);
			// a box's up axis, pitched Tilt and turned Dir, leans toward -x of its turn: (-sin cos, cos, -sin sin) in (x, up, z)
			const double DX = -FMath::Sin(Th) * FMath::Cos(Ph), DY = FMath::Cos(Th), DZ = -FMath::Sin(Th) * FMath::Sin(Ph);
			FPart St0 = Part(Bx + DX * H * .5, Bz + DZ * H * .5, .007, .007, H, Stem, false); St0.Pitch = Tilt; St0.Yaw = Dir;
			St0.Lift = .05 + DY * H * .5 - H * .5; St0.LiftFrom = CanI; St0.Use = UseFlowers; Put(St0, FlowersG, 45);
			FPart Bloom = Part(Bx + DX * H, Bz + DZ * H, .055, .055, .035, Petals[(B.Seed * 3 + K) % int32(UE_ARRAY_COUNT(Petals))], false); Bloom.bRound = true;
			Bloom.Pitch = Tilt; Bloom.Yaw = Dir; Bloom.Lift = .05 + DY * H - .0175; Bloom.LiftFrom = CanI; Bloom.Use = UseFlowers; Put(Bloom, FlowersG, 50);
		}
	}

	// ---- a faded Memorial Day flag on a dowel by a veteran's upright stone (grave21, x 1.08 z 6.99) ----
	{
		constexpr double Fx = 1.42, Fz = 6.72, StickH = .56, StickLean = 5, StickTurn = 30;
		FPart Dowel = Part(Fx, Fz, .012, .012, StickH, Stick, false); Dowel.Pitch = StickLean; Dowel.Yaw = StickTurn; Dowel.Use = UseFlag;
		const int32 StickI = Put(Dowel, FlagG, 50);
		// the dowel stands from .3 under the ground to StickH over it, tipped about its middle: its top
		const double Half = (StickH + .3) * .5, Lt = FMath::DegreesToRadians(StickLean), Lp = FMath::DegreesToRadians(StickTurn);
		const FVector Top(Fx - Half * FMath::Sin(Lt) * FMath::Cos(Lp), (StickH - .3) * .5 + Half * FMath::Cos(Lt), Fz - Half * FMath::Sin(Lt) * FMath::Sin(Lp));
		// the cloth hangs from it, its fly drooping: pitched Droop, turned Fly; 13 stripes down its hoist, the canton over the top seven
		constexpr double Droop = -14, Fly = 75, Long = .30, Tall = .20;
		const double Dp = FMath::DegreesToRadians(Droop), Fp = FMath::DegreesToRadians(Fly);
		const FVector Along(FMath::Cos(Dp) * FMath::Cos(Fp), FMath::Sin(Dp), FMath::Cos(Dp) * FMath::Sin(Fp));     // (x, up, z)
		const FVector Down(FMath::Sin(Dp) * FMath::Cos(Fp), -FMath::Cos(Dp), FMath::Sin(Dp) * FMath::Sin(Fp));     // the cloth's own "down"
		const double Hs = Tall / 13;
		const auto Cloth = [&](double A, double B, double W, double D, double H, uint32 Colour)
		{
			const FVector C = Top + Along * A + Down * B;
			FPart P = Part(C.X, C.Z, W, D, H, Colour, false); P.Pitch = Droop; P.Yaw = Fly; P.Lift = FMath::Max(.01, C.Y - H * .5); P.LiftFrom = StickI; P.Use = UseFlag;
			Put(P, FlagG, 50);
		};
		for (int32 I = 0; I < 13; ++I) Cloth(Long * .5, (I + .5) * Hs, Long, .003, Hs + .0005, I % 2 ? FlagWhite : FlagRed);
		Cloth(.06, 3.5 * Hs, .12, .005, 7 * Hs, FlagBlue);
	}

	// ---- the path: fieldstones along both edges of the gravel from inside the gate to the east, stepping stones through the gate ----
	{
		FRandomStream Rnd(19860507);
		for (const double Side : { -1.0, 1.0 })
			for (double X = -9.3; X < 10.3; X += Rnd.FRandRange(.45f, .85f))
			{
				const bool bGap = Rnd.FRand() < .18f;
				const double Z = Side * (1.08 + Rnd.FRandRange(-.04f, .10f)), W = Rnd.FRandRange(.16f, .32f), D = Rnd.FRandRange(.12f, .24f), H = Rnd.FRandRange(.05f, .12f), Yaw = Rnd.FRandRange(0.f, 180.f);
				const uint32 Colour = Stones[Rnd.RandRange(0, int32(UE_ARRAY_COUNT(Stones)) - 1)];
				// (a gap where the trodden path from the north gap comes in, and a few stones gone)
				if (bGap || (Side < 0 && FMath::Abs(X - (NorthGapX0 + NorthGapX1) * .5) < .8)) continue;
				FPart P = Part(X, Z, W, D, H, Colour, false); P.Yaw = Yaw; Put(P, PathG, 70);
			}
		int32 K = 0;
		for (const double X : { -12.25, -11.6, -10.25, -9.6 })
		{
			FPart P = Part(X, Rnd.FRandRange(-.12f, .12f), .44, .38, .035, Stones[(K++ * 2) % int32(UE_ARRAY_COUNT(Stones))], false); P.Yaw = Rnd.FRandRange(-15.f, 15.f); Put(P, PathG, 80);
		}
	}
	UE_LOG(LogS47CemeteryV2, Display, TEXT("S47: cemetery: V2 parts on the site: %d (the wall and pillars, the arch, the wire fence with three low places, the lamp's pole, flowers by five stones, a flag, the path's stones)"), S.Parts.Num() - First);
}

// ---------------------------------------------------------------- the pure rules

double TopAt(double U) { return 1.10 + .26 * FMath::Sin(HALF_PI * FMath::Clamp(U / LeafLen, 0., 1.)); }

TArray<FBar> LeafBars(int32 Leaf)
{
	TArray<FBar> Out;
	const auto Bar = [&Out](double U, double V, double W, double SU, double SV, double SW, uint32 Colour) -> FBar&
	{
		FBar B; B.U = U; B.V = V; B.W = W; B.SU = SU; B.SV = SV; B.SW = SW; B.Colour = Colour; return Out.Add_GetRef(B);
	};
	constexpr double L = LeafLen;
	// the stiles: at the hinge to the top rail, at the meeting end a little over it with a knob
	Bar(.02, 0, (TopAt(0) + .01) * .5, .04, .04, TopAt(0) + .01, Iron);
	Bar(L - .02, 0, (TopAt(L) + .06) * .5, .04, .04, TopAt(L) + .06, Iron);
	{ FBar& Knob = Bar(L - .02, 0, TopAt(L) + .085, .05, .05, .05, Iron); Knob.Yaw = 45; Knob.bSmall = true; }
	// the bottom rail, flat bar rusted through its paint; the band of two rails with a zig-zag between them
	Bar(L * .5, 0, .06, L, .03, .05, Rust);
	Bar(L * .5, 0, .30, L - .02, .022, .022, Iron);
	Bar(L * .5, 0, .44, L - .02, .022, .022, Iron);
	Bar(L * .62, 0, .44, L * .4, .026, .026, Rust);   // (rust along the upper band rail, where the water stands)
	// eight square pickets under the arched top, each with a spear point
	constexpr int32 N = 8;
	double Us[N];
	for (int32 I = 0; I < N; ++I) Us[I] = .02 + (I + 1) * (L - .04) / (N + 1);
	for (int32 I = 0; I < N; ++I)
	{
		const double Top = TopAt(Us[I]) + .08;
		Bar(Us[I], 0, (Top + .06) * .5, .016, .016, Top - .06, (I * 5 + Leaf * 3) % 7 == 0 ? RustDark : Iron);
		FBar& Spear = Bar(Us[I], 0, Top + .035, .03, .03, .07, Iron); Spear.Yaw = 45; Spear.bSmall = true;
	}
	{
		double Edge[N + 2]; Edge[0] = .02; Edge[N + 1] = L - .02;
		for (int32 I = 0; I < N; ++I) Edge[I + 1] = Us[I];
		for (int32 I = 0; I <= N; ++I)
		{
			const double A = Edge[I], B = Edge[I + 1], Rise = (I % 2 ? -.14 : .14);
			FBar& Z = Bar((A + B) * .5, 0, .37, FMath::Sqrt((B - A) * (B - A) + .14 * .14), .012, .012, Iron);
			Z.Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, B - A));
		}
	}
	// the top rail in three pieces along the arch
	for (int32 I = 0; I < 3; ++I)
	{
		const double U0 = L * I / 3, U1 = L * (I + 1) / 3, H0 = TopAt(U0), H1 = TopAt(U1);
		FBar& T = Bar((U0 + U1) * .5, 0, (H0 + H1) * .5, FMath::Sqrt((U1 - U0) * (U1 - U0) + (H1 - H0) * (H1 - H0)) + .01, .03, .022, Iron);
		T.Pitch = FMath::RadiansToDegrees(FMath::Atan2(H1 - H0, U1 - U0));
	}
	// the hinges' barrels on the pintles, rust creeping up the pickets' feet and the stiles
	for (const double W : { .28, 1.10 }) { FBar& H = Bar(0, 0, W, .035, .035, .09, RustDark); H.bRound = true; }
	for (const int32 I : { 0, 2, 3, 5, 7 }) Bar(Us[(I + Leaf) % N], 0, .14, .019, .019, .14, I % 2 ? Rust : RustBright);
	Bar(.02, 0, .17, .046, .046, .24, Rust);
	Bar(L - .02, 0, .21, .046, .046, .30, RustBright);
	if (Leaf == 0)
	{
		// the keeper the south leaf's latch drops into, on the meeting stile's outer face; the cane bolt in its guides on the inner one;
		// and a chain hanging from the stile under the keeper, with no lock on it
		Bar(L + .005, .035, LatchW - .01, .05, .03, .08, RustDark);
		Bar(L - .075, -.03, .30, .014, .014, .52, Iron);
		Bar(L - .075, -.03, .54, .06, .014, .014, Iron);
		for (const double W : { .20, .45 }) Bar(L - .075, -.026, W, .03, .02, .03, RustDark);
		for (int32 I = 0; I < 7; ++I)
		{
			FBar& C = Bar(L - .03, .04, LatchW - .06 - I * .045, I % 2 ? .012 : .034, I % 2 ? .034 : .012, .05, I % 3 ? Rust : RustBright); C.bSmall = true;
		}
	}
	else
	{
		// the drop latch: the boss of its pin on the outer face, and the flat bar on the pin (in the pin's terms) reaching over the gap
		// into the north leaf's keeper, with its thumb tab
		Bar(LatchU, .03, LatchW, .03, .02, .03, RustDark);
		{ FBar& B = Bar(.07, .036, 0, .15, .012, .03, Iron); B.bLatch = true; }
		{ FBar& Tab = Bar(.135, .036, .035, .02, .012, .05, Rust); Tab.bLatch = true; Tab.bSmall = true; }
	}
	return Out;
}

double LeafAngle(int32 Leaf, double K)
{
	const double Kk = FMath::Clamp(K * 1.12 - .12 * (Leaf ? 1 : 0), 0., 1.);
	return (Leaf ? OpenSouth : OpenNorth) * Kk * Kk * (3 - 2 * Kk);
}

double Bounce(double Since, bool bOpened)
{
	if (Since < 0 || Since > .7) return 0;
	return (bOpened ? 2.6 : 1.4) * FMath::Exp(-7. * Since) * FMath::Abs(FMath::Sin(2. * PI * 2.6 * Since));
}

FBox2D ShutRect() { return FBox2D(FVector2D(HingeX - .04, -1.1), FVector2D(HingeX + .04, 1.1)); }

FBox2D OpenRect(int32 Leaf)
{
	// (the open leaf lies just inside its pillar's inner face, from its hinge east along the wall)
	// (from just past the pillar's inner face, x -10.7: the pillar holds the walker at the hinge end)
	return Leaf ? FBox2D(FVector2D(HingeX + .06, 1.0), FVector2D(HingeX + LeafLen + .03, 1.13)) : FBox2D(FVector2D(HingeX + .06, -1.13), FVector2D(HingeX + LeafLen + .03, -1.0));
}

double Strike(double Cold) { return .12 + .88 * FMath::SmoothStep(0., 1., FMath::Clamp(Cold, 0., 1.)); }

double Sag(double Since)
{
	if (Since < 0 || Since > SagSecs) return 1;
	const double S = FMath::Sin(PI * Since / SagSecs);
	return 1 - .6 * S * S;
}

double HumLevel(double Metres, double Lit, bool bStrain, double Gain)
{
	if (Lit <= 0 || Gain <= 0 || !FMath::IsFinite(Metres) || Metres >= 42) return 0;
	const double Near = 1 - Smooth(16, 42, FMath::Max(0., Metres));
	return FMath::Clamp(Gain * Near * (bStrain ? 1.5 : 1.) * FMath::Clamp(.5 + .5 * Lit, 0., 1.), 0., 1.);
}

// ---------------------------------------------------------------- in the world

void Begin(US47Main* M, const TMap<FString, int32>& Uses)
{
	if (!On() || !M || !M->IsFreeform() || !IsValid(M->Web.Get())) return;
	AS47Web* W = M->Web.Get();
	if ((!St.bBuilt || St.Scene.Get() != W) && !Build(M, W, Uses)) return;
	St.Main = M; St.bLive = true;
	Show(true);
	AddRects(M); ApplyWalk(M);
}

void Seat(TFunctionRef<double(double, double)> GroundAt)
{
	US47Main* M = St.Main.Get();
	const S47TownSites::FSite* Site = S47TownSites::Find(SiteId);
	if (!St.bBuilt || !M || !M->Web || St.Scene.Get() != M->Web.Get() || !Site) return;
	const FVector Rd = St.Road;
	// the leaves on one level line (they latch to each other) over the highest ground under their hinges, their ends shut and open, and halfway
	double Hi = -TNumericLimits<double>::Max();
	FVector2D HingeRoad[2];
	for (int32 L = 0; L < 2; ++L)
	{
		const double Sgn = L ? 1. : -1., Open = FMath::DegreesToRadians(L ? OpenSouth : OpenNorth), Half = FMath::DegreesToRadians(45.);
		HingeRoad[L] = S47TownSites::ToRoad(*Site, HingeX, Sgn * HingeZ);
		for (const FVector2D& Q : { FVector2D(HingeX, Sgn * HingeZ), FVector2D(HingeX, Sgn * (HingeZ - LeafLen)), FVector2D(HingeX + LeafLen * FMath::Sin(Half), Sgn * (HingeZ - LeafLen * FMath::Cos(Half))),
			FVector2D(HingeX + LeafLen * FMath::Sin(Open), Sgn * (HingeZ - LeafLen * FMath::Cos(Open))) })
		{
			const FVector2D R = S47TownSites::ToRoad(*Site, Q.X, Q.Y);
			Hi = FMath::Max(Hi, GroundAt(R.X, R.Y));
		}
	}
	St.LeafY = Hi + Clear;
	for (int32 L = 0; L < 2; ++L)
	{
		St.Hinge[L] = FVector(Rd.X + HingeRoad[L].X, St.LeafY, Rd.Z + HingeRoad[L].Y);
		if (USceneComponent* P = St.Pivot[L].Get()) P->SetWorldLocation(S47Three::ToUE(St.Hinge[L]));
	}
	const FVector2D Mid = S47TownSites::ToRoad(*Site, HingeX, 0);
	St.Middle = FVector(Rd.X + Mid.X, St.LeafY + 1, Rd.Z + Mid.Y);
	Pose();
	// the sign's words on the sill's lowest ground, as S47TownSites seats the plate (its five points: the middle and the corners)
	{
		double Low = TNumericLimits<double>::Max();
		for (const FVector2D& K : { FVector2D(0, 0), FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1) })
		{
			const FVector2D R = S47TownSites::ToRoad(*Site, SillX + K.X * SillW * .5, K.Y * SillD * .5);
			Low = FMath::Min(Low, GroundAt(R.X, R.Y));
		}
		for (int32 I = 0; I < 2; ++I)
			if (UTextRenderComponent* T = St.Words[I].Get())
			{
				const FVector2D R = S47TownSites::ToRoad(*Site, I ? -10.987 : -11.013, 0);
				// (a text faces its own +x: west to the church, east inside)
				T->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Rd.X + R.X, Low + WordsUp, Rd.Z + R.Y)), FRotator(0, St.SiteYaw + (I ? 0. : 180.), 0));
			}
	}
	St.Rect[0] = WorldRect(ShutRect(), RectIds[0]);
	for (int32 L = 0; L < 2; ++L) St.Rect[L + 1] = WorldRect(OpenRect(L), RectIds[L + 1]);
	// the lamp: the arm fixed to the pole's side toward the gate, MountUp over the pole's foot, the head out at the arm's end
	const FVector2D Pole = S47TownSites::ToRoad(*Site, PoleX, PoleZ), Gate = S47TownSites::ToRoad(*Site, HingeX, 0), Aim = S47TownSites::ToRoad(*Site, HingeX + .55, -.2);
	const FVector2D Dir = (Gate - Pole).GetSafeNormal();
	const double PoleY = GroundAt(Pole.X, Pole.Y);
	St.Out = FVector(Dir.X, 0, Dir.Y);
	St.Mount = FVector(Rd.X + Pole.X + Dir.X * .12, PoleY + MountUp, Rd.Z + Pole.Y + Dir.Y * .12);
	St.Head = St.Mount + St.Out * ArmReach;
	const FQuat Q(FVector(0, 1, 0), FMath::Atan2(-St.Out.Z, St.Out.X));
	if (St.bMeshes && St.LampParts.Num() >= 2)
	{
		double Mx[16];
		if (UStaticMeshComponent* A = St.LampParts[0].Get()) { S47Three::Compose(St.Mount, Q, FVector::OneVector, Mx); A->SetWorldTransform(S47Three::MatToUE(Mx)); }
		if (UStaticMeshComponent* H = St.LampParts[1].Get()) { S47Three::Compose(St.Head, Q, FVector::OneVector, Mx); H->SetWorldTransform(S47Three::MatToUE(Mx)); }
		St.SpotAt = St.Head + Q.RotateVector(S47StreetLamps::SpotLocal());
	}
	else if (St.LampParts.Num() >= 3)
	{
		// (boxes: the arm, the head and its lens, turned along the arm)
		const FRotator Along(0, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0);
		const auto Place = [&Along](UStaticMeshComponent* C, const FVector& At, const FVector& Size) { if (C) { C->SetWorldLocationAndRotation(S47Three::ToUE(At), Along); C->SetWorldScale3D(Size); } };
		Place(St.LampParts[0].Get(), St.Mount + St.Out * (ArmReach * .5), FVector(ArmReach, .06, .06));
		Place(St.LampParts[1].Get(), St.Head + St.Out * .3 + FVector(0, -.05, 0), FVector(.62, .32, .14));
		Place(St.LampParts[2].Get(), St.Head + St.Out * .32 + FVector(0, -.13, 0), FVector(.42, .24, .03));
		St.SpotAt = St.Head + St.Out * .32 + FVector(0, -.17, 0);
	}
	St.Aim = FVector(Rd.X + Aim.X, GroundAt(Aim.X, Aim.Y), Rd.Z + Aim.Y);
	if (USpotLightComponent* L = St.Light.Get()) L->SetWorldLocationAndRotation(S47Three::ToUE(St.SpotAt), S47Three::DirToUE(St.Aim - St.SpotAt).Rotation());
	St.bSeated = true;
	AddRects(M); ApplyWalk(M);
	UE_LOG(LogS47CemeteryV2, Display, TEXT("S47: cemetery: the gate seated at road %.2f %.2f, its leaves' foot %.2f over the road's origin; the yard light's head at %.2f %.2f, %.2f up, aimed at %.2f %.2f"),
		St.Middle.X - Rd.X, St.Middle.Z - Rd.Z, St.LeafY - Rd.Y, St.Head.X - Rd.X, St.Head.Z - Rd.Z, St.Head.Y - PoleY, St.Aim.X - Rd.X, St.Aim.Z - Rd.Z);
}

void Step(US47Main* M, double Dt)
{
	if (!St.bBuilt || !St.bLive || !M || St.Main.Get() != M || !M->Web || St.Scene.Get() != M->Web.Get()) return;
	// ---- the swing: the latch up first, then both leaves (the south a beat behind), the knock on the stop and its bounce ----
	bool bMoved = false;
	if (St.bOpen)
	{
		if (St.LatchK < 1) { St.LatchK = FMath::Min(1., St.LatchK + Dt / (St.bByItself ? .5 : .18)); bMoved = true; }
		else if (St.K < 1) { St.K = FMath::Min(1., St.K + Dt / Pace()); bMoved = true; if (St.K >= 1) Arrive(M, true); }
	}
	else if (St.K > 0) { St.K = FMath::Max(0., St.K - Dt / Pace()); bMoved = true; if (St.K <= 0) Arrive(M, false); }
	else if (St.LatchK > 0) { St.LatchK = FMath::Max(0., St.LatchK - Dt / .12); bMoved = true; }
	if (St.BounceT >= 0) { St.BounceT += Dt; bMoved = true; if (St.BounceT > .7) St.BounceT = -1; }
	if (bMoved && St.bSeated) Pose();
	ApplyWalk(M);
	StepLamp(M, Dt);
}

void Stop(US47Main* M)
{
	if (!St.bBuilt) return;
	St.bLive = false;
	Show(false);
	ApplyWalk(M ? M : St.Main.Get(), true);
	US47Main* Run = M ? M : St.Main.Get();
	static const FString HumKey(TEXT("cemetery-yardlight"));
	if (Run && IsValid(Run->Audio) && Run->Audio->HumGainOf(HumKey) >= 0) Run->Audio->HumGainTo(HumKey, 0.f, .3f);
}

bool Built() { return St.bBuilt && St.Scene.IsValid(); }
bool GateOpen() { return Built() ? St.bOpen : bWantOpen; }

void SetGateOpen(bool bOpen, bool bQuiet)
{
	bWantOpen = bOpen; bWantSet = true;
	if (!Built()) return;
	St.bOpen = bOpen; St.bByItself = false;
	if (bQuiet) { St.K = St.LatchK = bOpen ? 1 : 0; St.BounceT = -1; if (St.bSeated) Pose(); }
	for (int32& A : St.Applied) A = -1;
	ApplyWalk(St.Main.Get());
}

bool GateShut(FVector& OutThree)
{
	if (!On() || !Live() || St.bOpen || St.K > 0 || !St.bSeated || CVarByItself.GetValueOnGameThread() == 0) return false;
	OutThree = St.Middle;
	return true;
}

void OpenByItself() { if (Live() && !St.bOpen) UseGate(false); }

FString DevState()
{
	if (!On()) return TEXT("cemetery V2 is off (s47.place.CemeteryV2 0)");
	if (!Built()) return TEXT("cemetery V2: not built (Freeform, Caliche)");
	return FString::Printf(TEXT("cemetery: gate %s (%.2f open, latch %.2f); yard light %s, warm %.2f, something near %.2f%s, %.0f m off"),
		St.bOpen ? TEXT("open") : TEXT("shut"), St.K, St.LatchK, St.bStruck ? TEXT("lit") : St.bDark ? TEXT("dark tonight (something big came)") : TEXT("off"),
		St.Cold, St.Near, St.SagAt >= 0 ? TEXT(", sagging") : TEXT(""), St.Metres > 1e8 ? -1. : St.Metres);
}

// ---------------------------------------------------------------- tests

bool SelfTest(TArray<FString>& Lines)
{
	using namespace S47TownSites;
	bool bAll = true;
	const auto Check = [&](bool bOk, const FString& What) { bAll &= bOk; Lines.Add(FString(bOk ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("cemetery V2: ") + What); };
	if (!On()) { Check(true, TEXT("off (s47.place.CemeteryV2 0): the plain boxes stand, the town sites' own test holds them")); return bAll; }
	const FSite* C = Find(SiteId);
	if (!C) { Check(false, TEXT("the cemetery is not in the town sites' table")); return false; }
	// The routes: four ways through with the gate open (the gate and three low places a walker steps over), three with it shut; the rest held.
	TArray<FBox2D> Solid;
	for (const FPart& P : C->Parts) if (P.bSolid) Solid.Append(Footprint(*C, P));
	const FBox2D Shut = ShutRect();
	const auto Through = [&](double X, double Z, bool bShut)
	{
		const FVector2D At = ToRoad(*C, X, Z);
		if (bShut && Shut.ExpandBy(.3).IsInside(FVector2D(X, Z))) return false;
		return !Solid.ContainsByPredicate([&At](const FBox2D& B) { return B.ExpandBy(.3).IsInside(At); });
	};
	const FVector2D Ways[4] = { FVector2D(HingeX, 0), FVector2D(11, 0), FVector2D((NorthGapX0 + NorthGapX1) * .5, -11), FVector2D((SouthLowX0 + SouthLowX1) * .5, 10) };
	int32 Open = 0, ShutWays = 0;
	for (const FVector2D& Wy : Ways) { Open += Through(Wy.X, Wy.Y, false) ? 1 : 0; ShutWays += Through(Wy.X, Wy.Y, true) ? 1 : 0; }
	const FVector2D Held[] = { { -11, -6 }, { -11, 5 }, { -11, -1.4 }, { 11, -6 }, { 11, 6 }, { -4, -11 }, { 8, -11 }, { 0, 10 }, { -8, 10 }, { 10, 10 }, { -11, -11 }, { 11, -11 }, { 11, 10 }, { -11, 10 } };
	int32 Leaks = 0;
	for (const FVector2D& H : Held) Leaks += Through(H.X, H.Y, true) ? 1 : 0;
	Check(Open == 4 && ShutWays == 3 && Leaks == 0, FString::Printf(TEXT("in at the gate and out over the low fence: %d ways through with the gate open (the gate, the east, north and south low places), %d with it shut, %d of %d fence points let a walker through"),
		Open, ShutWays, Leaks, int32(UE_ARRAY_COUNT(Held))));
	// The gate: the shut lock reaches pillar to pillar; open, the leaves lie clear of the pillars, the path between them, and every stone.
	FBox2D Pillars[2] = { FBox2D(ForceInit), FBox2D(ForceInit) };
	for (const FPart& P : C->Parts) if (P.bSolid && FMath::IsNearlyEqual(P.W, .6) && FMath::IsNearlyEqual(P.D, .6)) Pillars[P.Z > 0 ? 1 : 0] = FBox2D(FVector2D(P.X - .3, P.Z - .3), FVector2D(P.X + .3, P.Z + .3));
	const bool bReach = Pillars[0].bIsValid && Pillars[1].bIsValid && Shut.Min.Y <= Pillars[0].Max.Y + 1e-6 && Shut.Max.Y >= Pillars[1].Min.Y - 1e-6 && Shut.Min.X >= Pillars[0].Min.X && Shut.Max.X <= Pillars[0].Max.X;
	TArray<FSite::FDress> Dress;
	const bool bDress = ReadDress(C->DressFile, Dress);
	const auto DressBox = [](const FSite::FDress& D)
	{
		const bool bQuarter = FMath::IsNearlyEqual(FMath::Fmod(FMath::Abs(D.Yaw), 180.), 90., 20.);
		const double HX = (bQuarter ? D.BoxD : D.BoxW) * .5 * D.Scale, HZ = (bQuarter ? D.BoxW : D.BoxD) * .5 * D.Scale;
		return FBox2D(FVector2D(D.X - HX, D.Z - HZ), FVector2D(D.X + HX, D.Z + HZ));
	};
	bool bClear = bDress;
	for (int32 L = 0; L < 2; ++L)
	{
		const FBox2D R = OpenRect(L);
		bClear &= !R.Intersect(Pillars[0].ExpandBy(-.005)) && !R.Intersect(Pillars[1].ExpandBy(-.005));
		for (const FSite::FDress& D : Dress) bClear &= !R.Intersect(DressBox(D));
	}
	const double Between = OpenRect(1).Min.Y - OpenRect(0).Max.Y;
	Check(bReach && bClear && Between >= 1.9 && FMath::IsNearlyEqual(2 * HingeZ, 2 * LeafLen + .02, .005),
		FString::Printf(TEXT("the gate: shut, its lock reaches pillar to pillar; open, both leaves lie clear of the pillars and of all %d stones and benches, %.2f m of path between them; two leaves of %.2f m fill the opening"), Dress.Num(), Between, LeafLen));
	// The leaves: inside their own length and under 1.6 m, eight pickets each, the latch on the south one, the keeper and chain on the north.
	bool bBars = true; int32 Pickets[2] = { 0, 0 }, Latch = 0;
	for (int32 L = 0; L < 2; ++L)
		for (const FBar& B : LeafBars(L))
		{
			const double U = B.bLatch ? LatchU + B.U : B.U, W = B.bLatch ? LatchW + B.W : B.W;
			bBars &= U > -.05 && U < LeafLen + .1 && FMath::Abs(B.V) <= .06 && W >= 0 && W + B.SW * .5 < 1.6 && B.SU > 0 && B.SV > 0 && B.SW > 0;
			Pickets[L] += B.SU < .02 && B.SV < .02 && B.SW > .9 ? 1 : 0;
			Latch += B.bLatch ? (L == 1 ? 1 : 100) : 0;
		}
	Check(bBars && Pickets[0] == 8 && Pickets[1] == 8 && Latch == 2,
		FString::Printf(TEXT("the leaves: every bar within the leaf and under 1.6 m, %d and %d pickets, the drop latch on the south leaf (%d bars)"), Pickets[0], Pickets[1], Latch));
	// The swing: shut at 0, open at 1, never back the way it came, the south leaf behind the north; the bounce small and over in 0.7 s.
	bool bSwing = LeafAngle(0, 0) == 0 && LeafAngle(1, 0) == 0 && FMath::IsNearlyEqual(LeafAngle(0, 1), OpenNorth) && FMath::IsNearlyEqual(LeafAngle(1, 1), OpenSouth);
	for (int32 I = 1; I <= 50; ++I) { const double K = I / 50.; bSwing &= LeafAngle(0, K) >= LeafAngle(0, K - .02) && LeafAngle(1, K) >= LeafAngle(1, K - .02) && LeafAngle(1, K) <= LeafAngle(0, K) + 1e-9; }
	double Most = 0; for (int32 I = 0; I <= 70; ++I) Most = FMath::Max(Most, Bounce(I * .01, true));
	bSwing &= Most > .5 && Most < 3 && Bounce(.75, true) == 0 && Bounce(-1, false) == 0;
	Check(bSwing, FString::Printf(TEXT("the swing: %.0f and %.0f degrees open, eased, the south leaf a beat behind; it knocks on its stop and bounces back %.1f degrees"), OpenNorth, OpenSouth, Most));
	// The lamp: struck dim and blue, warming steadily; a sag is one slow dip (never a strobe); the hum only near, louder while it strains.
	bool bLamp = FMath::IsNearlyEqual(Strike(0), .12) && FMath::IsNearlyEqual(Strike(1), 1.) && Sag(-1) == 1 && Sag(SagSecs + .1) == 1 && Sag(SagSecs * .5) < .45 && Sag(SagSecs * .5) > .35;
	int32 Turns = 0;
	for (int32 I = 1; I < 100; ++I) { bLamp &= Strike(I / 100.) >= Strike((I - 1) / 100.); const double A = Sag(SagSecs * (I - 1) / 100.), B = Sag(SagSecs * I / 100.), Cn = Sag(SagSecs * (I + 1) / 100.); Turns += (B < A && B <= Cn) ? 1 : 0; }
	bLamp &= Turns == 1;
	bLamp &= HumLevel(5, 1, false, .3) > HumLevel(30, 1, false, .3) && HumLevel(30, 1, false, .3) > 0 && HumLevel(42, 1, false, .3) == 0 && HumLevel(5, 0, false, .3) == 0
		&& HumLevel(5, 1, true, .3) > HumLevel(5, 1, false, .3) && HumLevel(5, 1, true, 1) <= 1;
	bLamp &= S47FarmLights::YardOn(22) && S47FarmLights::YardOn(3) && !S47FarmLights::YardOn(13);
	Check(bLamp, FString::Printf(TEXT("the yard light: struck at %.0f%%, warm over %.0f game seconds, a sag one dip of %.1f s down to %.0f%%, dusk to dawn as the farm's, the hum gone past 42 m"), Strike(0) * 100, WarmSeconds, SagSecs, Sag(SagSecs * .5) * 100));
	// The lived detail: flowers by five stones, none on the path; the flag by an upright stone; the path's stones off the walk and clear
	// of the open leaves; the pole off the path and out of the back door's way.
	TMap<FString, int32> Groups;
	bool bLived = true;
	const auto NearStone = [&Dress](double X, double Z, double Within) { return Dress.ContainsByPredicate([&](const FSite::FDress& D) { return D.Id.StartsWith(TEXT("grave")) && FVector2D::Distance(FVector2D(D.X, D.Z), FVector2D(X, Z)) < Within; }); };
	for (const FPart& P : C->Parts)
	{
		if (P.Group.StartsWith(TEXT("cemetery_"))) ++Groups.FindOrAdd(P.Group);
		if (P.Group == TEXT("cemetery_flowers") && P.bRound && P.LiftFrom < 0) bLived &= NearStone(P.X, P.Z, .8) && FMath::Abs(P.Z) > 1.2 && !Dress.ContainsByPredicate([&](const FSite::FDress& D) { return DressBox(D).IsInside(FVector2D(P.X, P.Z)); });
		if (P.Group == TEXT("cemetery_flag") && P.LiftFrom < 0) bLived &= Dress.ContainsByPredicate([&P](const FSite::FDress& D) { return D.Asset.Contains(TEXT("SM_Cemetery04")) && FVector2D::Distance(FVector2D(D.X, D.Z), FVector2D(P.X, P.Z)) < .6; });
		if (P.Group == TEXT("cemetery_path") && P.H > .04) bLived &= FMath::Abs(P.Z) >= .95 && !OpenRect(0).ExpandBy(.15).IsInside(FVector2D(P.X, P.Z)) && !OpenRect(1).ExpandBy(.15).IsInside(FVector2D(P.X, P.Z));
		if (P.Group == TEXT("cemetery_lamp") && P.bSolid) bLived &= FMath::Abs(P.Z) > 1.5 && P.X < -11.3;
		bLived &= P.Group != TEXT("cemetery_flowers") || !P.bSolid;
	}
	int32 Cans = 0; for (const FPart& P : C->Parts) Cans += P.Group == TEXT("cemetery_flowers") && P.LiftFrom < 0 ? 1 : 0;
	Check(bLived && bDress && Cans == 5 && Groups.FindRef(TEXT("cemetery_flag")) == 15 && Groups.FindRef(TEXT("cemetery_path")) > 30 && Groups.FindRef(TEXT("cemetery_wall")) > 20 && Groups.FindRef(TEXT("cemetery_fence")) > 60,
		FString::Printf(TEXT("the lived detail: flowers in %d cans by five stones, a flag of %d parts by an upright stone, %d path stones, wall %d and fence %d parts; none on the path, none solid but the wall, fence and pole"),
			Cans, Groups.FindRef(TEXT("cemetery_flag")), Groups.FindRef(TEXT("cemetery_path")), Groups.FindRef(TEXT("cemetery_wall")), Groups.FindRef(TEXT("cemetery_fence"))));
	return bAll;
}
}
