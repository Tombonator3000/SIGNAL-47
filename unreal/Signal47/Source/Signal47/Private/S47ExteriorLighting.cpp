#include "S47Web.h"
#include "S47SaroHero.h"
#include "S47SaroFixes.h"
#include "S47SaroLight.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Omen.h"

#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "S47Three.h"
#include "S47ExteriorFixtures.h"
#include "S47SaroArrival.h"
#include "S47StreetLamps.h"
#include "S47PassCurve.h"
#include "S47FeltEvents.h"
#include "S47CountyMap.h"

namespace
{
	bool LookdevExterior() { return !FParse::Param(FCommandLine::Get(), TEXT("S47LookdevOff")); }
	FVector WallPackDownlight(const FVector& LensNormal)
	{
		// A wall pack has an asymmetric downlight optic. Its emitting lens tilts only
		// 16.7 degrees below horizontal; using that as the beam aim puts the nearby
		// facade at the outer cone's almost-dark edge instead of washing down it.
		const FVector Out = FVector(LensNormal.X, 0, LensNormal.Z).GetSafeNormal();
		return (Out * .35 + FVector(0, -1, 0)).GetSafeNormal();
	}
	// M6 (Caliche's lamps by day and night): a street head's glint in metres, how much of its colour it shows, and its light's
	// volumetric scattering.
	// Critic round 4: at night a ragged orange cloud hung beside each head (the head's own volumetric shadow cut into the coarse fog
	// froxels, and the glint half behind the bowl). The scattering is off for the heads, the glint smaller and up inside the bowl.
	constexpr float StreetGlint = .16f, StreetGlintGain = .5f, StreetScatter = 0.f;
	// Critic round 4: two soft orange discs stood over Caliche at noon. Every one of the town's runtime glows is a visible node of its
	// own (world.town.runtime.glows[N]), lit day and night in Freeform (the town's timetable does not run there); only the street
	// lamps' were masked. The rest (the radio mast's two red beacons with six-metre halos, signs, windows, the crossing signal) get
	// the night mask here, halos over three metres come down to at most 2.5 m, and the crossing signal (0 and 1, blinking in Story)
	// keeps a lens-sized glint and no halo. Per world: the glow nodes this owns.
	TMap<TWeakObjectPtr<const AS47Web>, TArray<int32>>& TownNightGlows() { static TMap<TWeakObjectPtr<const AS47Web>, TArray<int32>> A; return A; }
	// TOWN-LOOK2-20261119 (critic: the mast beacon a blurry red disc): the radio mast's red obstruction lamps are a small sharp lens
	// that flashes as an L-864 beacon does (30 a minute, a third of the period on, a short rise and fall), dark by day. Per world:
	// (node, point) of each.
	TMap<TWeakObjectPtr<const AS47Web>, TArray<TPair<int32, int32>>>& TownBeacons() { static TMap<TWeakObjectPtr<const AS47Web>, TArray<TPair<int32, int32>>> A; return A; }
	float BeaconFlash(double T, double Phase)
	{
		const double P = FMath::Frac(T / 2.0 + Phase);
		return P < .06 ? float(P / .06) : P < .30 ? 1.f : P < .36 ? float(1 - (P - .30) / .06) : 0.f;
	}
	// SARO-ENTRANCE-20261203 (s47.look.SaroLightB12Fixture): the B-12 comparison vane's reference lamp (S47Exterior_B12Reference) stood in
	// the air 65 cm before the vane with only a glint. Its fixture: a gooseneck from the vane's top edge (the vane, yard.vane, a 34 x 136 cm
	// board centred at (9.9, 2.35, -18.35), facing +z), a small hood round the light and a lens in its mouth lit with the lamp. Built once,
	// shown with the switch (hidden at 0: the light in the air with its glint, as before). The light itself is not moved.
	struct FB12Fixture
	{
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
		TWeakObjectPtr<UMaterialInstanceDynamic> Lens;
		bool bShown = false; float Glint = -1.f;
	};
	TMap<TWeakObjectPtr<const AS47Web>, FB12Fixture>& B12Fixtures() { static TMap<TWeakObjectPtr<const AS47Web>, FB12Fixture> A; return A; }
	constexpr float B12GlintOld = .22f, B12GlintLens = .05f; // (metres: the old glint as S47ExteriorLighting sizes a wall lamp's; inside the hood)
	void BuildB12Fixture(AS47Web* W, const FVector& At, const FVector& Target)
	{
		FB12Fixture& F = B12Fixtures().FindOrAdd(W);
		for (const auto& P : F.Parts) if (UStaticMeshComponent* C = P.Get()) C->DestroyComponent();
		F = FB12Fixture();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
		if (!Cube || !Base) return;
		auto Mat = [W, Base](uint32 Hex, float Rough, float Metal)
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, W);
			M->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); M->SetScalarParameterValue(TEXT("NativeLighting"), 1);
			M->SetScalarParameterValue(TEXT("Roughness"), Rough); M->SetScalarParameterValue(TEXT("Metalness"), Metal);
			M->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black); M->SetScalarParameterValue(TEXT("EmissivePower"), 0.f);
			return M;
		};
		UMaterialInstanceDynamic* Steel = Mat(0x3b3d3a, .55f, .6f), *Lens = Mat(0x5a574e, .35f, 0.f);
		// a box from A to B (three metres), Thick metres square, or centred at A along Dir when Len is given
		auto Bar = [&](const FVector& A, const FVector& Dir, double Len, double Thick, double Wide, UMaterialInterface* M, bool bShadow)
		{
			auto* C = NewObject<UStaticMeshComponent>(W);
			C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Cube); C->SetMaterial(0, M);
			C->SetupAttachment(W->GetRootComponent()); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCastShadow(bShadow); C->SetVisibility(false); C->RegisterComponent();
			const FVector D = S47Three::DirToUE(Dir).GetSafeNormal();
			C->SetWorldLocationAndRotation(S47Three::ToUE(A), FRotationMatrix::MakeFromXZ(D, FVector::UpVector).ToQuat());
			C->SetWorldScale3D(FVector(Len, Wide, Thick));
			F.Parts.Add(C);
			return C;
		};
		const FVector Aim = (Target - At).GetSafeNormal();
		// the hood: 12 cm deep, 11 cm across, its mouth 1 cm past the light (the light's shadow rays start inside its mouth, not in steel)
		const FVector HoodC = At - Aim * .05;
		Bar(HoodC, Aim, .12, .11, .11, Steel, false); // (no shadow of its own: the lamp is inside it)
		// the lens in the hood's mouth, 5 mm proud of it
		Bar(At + Aim * .012, Aim, .006, .085, .085, Lens, false);
		// the gooseneck: from the vane's top edge, behind its face, up a little and out to the hood's back
		const FVector Foot(9.9, 3.04, -18.37), Knee(9.6, 3.12, -17.95), Back = HoodC - Aim * .06;
		Bar((Foot + Knee) * .5, Knee - Foot, (Knee - Foot).Size(), .022, .022, Steel, true);
		Bar((Knee + Back) * .5, Back - Knee, (Back - Knee).Size(), .022, .022, Steel, true);
		F.Lens = Lens;
		UE_LOG(LogTemp, Display, TEXT("S47: B-12 reference lamp fixture: hood, lens and gooseneck from the vane's top (%d parts; s47.look.SaroLightB12Fixture)"), F.Parts.Num());
	}
	// D45-20261110: the cobra heads' candelas times this, for tuning the pools live against the fixed exposure (F10 Looks M6 gives lux).
	TAutoConsoleVariable<float> CVarStreetPoolGain(TEXT("s47.lamps.PoolGain"), 1.f, TEXT("D45-20261110: the cobra heads' light on the ground, times (1: period sodium candelas)."));
}

void AS47Web::BuildExteriorLighting()
{
	for (FExteriorLight& P : ExteriorLights) if (P.Light.IsValid()) P.Light->DestroyComponent();
	ExteriorLights.Reset();
	const int32 Site = FloodSet(TEXT("site")), Court = FloodSet(TEXT("court"));
	const bool bCountyE = S47CountyMap::IsCountyE(GetWorld());
	const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("S47LightLog"));
	const bool bLookdev = LookdevExterior();
	auto Fixtures = S47ExteriorFixtures::ReplaceLegacy(this);
	// STREETLAMPS-20261108: the highway's cobra heads (S47StreetLamps, built with the world) carry the old feeds' lights.
	Fixtures.Append(S47StreetLamps::Fixtures(this));
	if (Fixtures.Contains(TEXT("FireExit")) && SaroArrival) SaroArrival->RetireCanopyLight();
	// D45-20261110: a cobra head gets period sodium candelas (Head); the old lamps (no models, -S47StreetLampsOff) keep theirs (Old),
	// for before and after.
	const auto HeadOr = [&Fixtures](const FString& Lamp, float Head, float Old) { return Fixtures.Contains(FName(*Lamp)) ? Head : Old; };
	auto Add = [&](const TCHAR* Name, const TCHAR* OwnerPath, int32 Set, int32 Slot, const TCHAR* GlowPath, int32 GlowIndex,
		const FVector& At, const FVector& Target, float Candela, float Reach, float Cone, float Source = 8.f, float SoftSource = 6.f)
	{
		const FS47Obj Owner = Obj(OwnerPath);
		if (!Owner || Set < 0 || Slot < 0 || Slot >= FloodSlots(Set)) return;
		FExteriorLight P;
		P.Node = Owner.I; P.Set = Set; P.Slot = Slot; P.At = At; P.Target = Target; P.Candela = Candela;
		// STREETLAMPS-20261108: the street lamps' lights are high-pressure sodium, whatever the shared pool's tint.
		const FString LightName(Name);
		P.bSodium = LightName.StartsWith(TEXT("Highway")) || LightName.StartsWith(TEXT("Caliche")) || LightName.StartsWith(TEXT("CourtLot")) || LightName.StartsWith(TEXT("Yard"));
		const auto* Fixture = Fixtures.Find(Name);
		if (Fixture && Fixture->bStreetLamp)
		{
			// A cobra head: the source under its bowl, aimed where the old one was (over the road), a small finite source.
			// D45-20261110 (Tom: the head lit, the ground dark): 10.8 cm under the bowl with a 2.5 cm source, wholly outside the
			// opaque bowl and housing (it was 3.8 cm with 5.6 cm, half inside them, and the shadow rays started in the bowl).
			P.At = Fixture->Aperture + Fixture->Normal * S47StreetLamps::SpotBelow;
			P.Diffuser = Fixture->Lens; P.Fixture = Fixture->Mesh; P.bAuthoredLens = true; P.bStreetHead = true;
			Source = 2.5f;
			SoftSource = 1.5f;
		}
		else if (Fixture)
		{
			P.At = Fixture->Aperture;
			// The wall-pack optic spreads down within its broad beam; canopy points straight down.
			const bool bCanopy = FString(Name) == TEXT("FireExit");
			const FVector Aim = bCanopy ? Fixture->Normal : bLookdev ? WallPackDownlight(Fixture->Normal)
				: (Fixture->Normal + FVector(0,-.6,0)).GetSafeNormal();
			if (bLookdev && !bCanopy)
			{
				// The original emitter is 8 mm beyond the lens centre. Its old 9 cm
				// spherical source overlapped the opaque diffuser/casting. Keep a small
				// finite source wholly outside that surface without moving the fitting.
				P.At += Fixture->Normal * .025;
			}
			P.Target = P.At + Aim * 4;
			P.Diffuser = Fixture->Lens; P.Fixture = Fixture->Mesh; P.bAuthoredLens = true;
			Source = FMath::Min(Fixture->Width, Fixture->Height) * (bLookdev && !bCanopy ? .12f : .5f);
			SoftSource = Source * .6f;
		}
		P.Reference = FMath::Max(0.001f, FloodPos(Set, Slot).A * FloodScaleOf(Set));
		P.GlowNode = Handle(GlowPath); P.Glow = GlowIndex;
		if (FS47GlowPoints* G = Glow(P.GlowNode); G && G->Col.IsValidIndex(GlowIndex))
		{
			const FLinearColor C = G->Col[GlowIndex];
			P.GlowReference = FMath::Max(0.001f, FMath::Max3(C.R, C.G, C.B));
			// A glint belongs to the aperture, not a metre-wide additive ball in front of it.
			// The native light and fog supply the pool and the atmospheric halo.
			const bool bPost = (Set == Site && ((Slot >= 5 && Slot <= 7) || (Slot >= 12 && Slot <= 15))) || (Set == Court && Slot >= 10);
			// M6: a cobra head's bowl keeps a small soft glint of its own (a third of a metre, just under the lens), so the
			// lamp reads lit from afar without a ball in the air; the day mask and the feed take it out in daylight.
			G->SetSize(GlowIndex, P.bStreetHead ? StreetGlint : P.bAuthoredLens ? 0.f : bPost ? 0.4f : 0.22f);
			G->SetPosition(GlowIndex, NodeWorldThree(G->Node).InverseTransformPosition(P.bStreetHead ? P.At + FVector(0, .06, 0) /* 3 cm up inside the bowl */ : P.At));
		}
		USpotLightComponent* L = NewObject<USpotLightComponent>(this, FName(*FString::Printf(TEXT("S47Exterior_%s"), Name)));
		if (FCString::Strncmp(Name, TEXT("CourtPorch"), 10) == 0) L->ComponentTags.AddUnique(TEXT("S47Light.motel.porch"));
		else if (FCString::Strncmp(Name, TEXT("Station"), 7) == 0) L->ComponentTags.AddUnique(TEXT("S47Light.station01.exterior"));
		L->SetupAttachment(GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0);
		L->SetWorldLocationAndRotation(S47Three::ToUE(P.At), S47Three::DirToUE(P.Target - P.At).Rotation());
		// A street lamp's refractor spreads its light wide and soft to the edge: the warm cone fades rather than ending in a ring.
		L->SetInnerConeAngle(Cone * (P.bSodium ? 0.4f : 0.65f)); L->SetOuterConeAngle(Cone);
		L->SetAttenuationRadius(Reach * 100.f);
		L->SetSourceRadius(Source); L->SetSoftSourceRadius(SoftSource);
		L->SetCastShadows(true); L->SetCastVolumetricShadow(!P.bStreetHead);
		L->ContactShadowLengthInWS = true; L->ContactShadowLength = 20.f;
		L->ContactShadowCastingIntensity = 0.75f;
		// M6: a street head's scattering is a faint veil under it, not a halo the size of a house (it was .6 for all sodium)
		L->SetVolumetricScatteringIntensity(P.bStreetHead ? StreetScatter : P.bSodium ? 0.6f : 0.35f); L->SetIndirectLightingIntensity(1.f);
		L->SetVisibility(false); L->RegisterComponent();
		P.Light = L;
		ExteriorLights.Add(P);
		// Adjacent material sets can retain a copy at the old pool centre. Retire every copy
		// once so none can create an orphan light after the real source moves to its fixture.
		const FLinearColor Original = FloodPos(Set, Slot);
		const FVector OldAt(Original.R, Original.G, Original.B);
		for (int32 S = 0; S < FloodSets.Num(); ++S) for (int32 I = 0; I < FloodSets[S].Pos.Num(); ++I)
		{
			if (FloodSets[S].Key == TEXT("site") && I < 5) continue;
			const FLinearColor F = FloodSets[S].Pos[I];
			if (FVector(F.R, F.G, F.B).Equals(OldAt, 0.12)) SuppressFloodLight(S, I);
		}
		if (bLog) UE_LOG(LogTemp, Display, TEXT("S47: exterior %s set=%d slot=%d source=%s target=%s cd=%.2f reach=%.2fm sourceRadius=%.2fcm lookdev=%d"),
			Name, Set, Slot, *P.At.ToString(), *P.Target.ToString(), Candela, Reach, Source, bLookdev ? 1 : 0);
	};
	// Exterior.ts: the three old highway pools lie between eight separate armature heads.
	// Fit all eight actual sources to their exported glows, preserving the existing power state.
	if (bCountyE)
	{
		if (FS47GlowPoints* G = Glow(TEXT("ext.glow.points")))
		{
			for (int32 I = 11; I < G->Num(); ++I)
			{
				if (I >= 19 && I <= 22) continue; // WestSouth/WestNorth/WingWest/WingEast belong to SARO
				G->SetSize(I, 0.f); G->SetOutputScale(I, 0.f);
			}
		}
		for (const TCHAR* Path : { TEXT("world.site.glow.points"), TEXT("world.town.glow.points") })
			if (FS47GlowPoints* G = Glow(Path))
				for (int32 I = 0; I < G->Num(); ++I) { G->SetSize(I, 0.f); G->SetOutputScale(I, 0.f); }
		for (int32 N = 0; N < 64; ++N)
			if (FS47GlowPoints* G = Glow(FString::Printf(TEXT("world.town.runtime.glows[%d]"), N)))
				for (int32 K = 0; K < G->Num(); ++K) { G->SetSize(K, 0.f); G->SetOutputScale(K, 0.f); }
	}
	else if (const FS47GlowPoints* G = Glow(TEXT("ext.glow.points")))
	{
		const FTransform T = NodeWorldThree(G->Node);
		for (int32 I = 0; I < 8; ++I)
		{
			const int32 Point = 11 + I;
			if (!G->Pos.IsValidIndex(Point)) continue;
			const FVector At = T.TransformPosition(G->Pos[Point]);
			const FString Name = FString::Printf(TEXT("Highway%02d"), I + 1);
			Add(*Name, TEXT("ext.group"), Site, 5 + FMath::Min(I, 2), TEXT("ext.glow.points"), Point,
				At, FVector(-24, -0.62, At.Z), HeadOr(Name, 2400.f, 480.f), HeadOr(Name, 40.f, 26.f), 70.f); // STREETLAMPS: a 250 W sodium head lights a wide, warm cone on the road (was 90 cd, 16 m, 58 degrees; at 220 cd the pool was still small)
				// (D45-20261110: 2400 cd, about 37 lux under an 8 m head, as a 1986 250 W sodium cobra head; it was 480 cd and 26 m, some 7 lux)
		}
	}
	// Building wall packs: a shared material pool never substitutes for the real housings.
	// Sources sit just outside the metal boxes; their cones point down along the facade.
	Add(TEXT("WestSouth"), TEXT("ext.group"), Site, 8, TEXT("ext.glow.points"), 19,
		FVector(-6.59, 2.47, 2), FVector(-7.8, 0, 2), 35.f, 6.f, 58.f);
	Add(TEXT("WestNorth"), TEXT("ext.group"), Site, 8, TEXT("ext.glow.points"), 22,
		FVector(-6.59, 2.47, -3), FVector(-7.8, 0, -3), 35.f, 6.f, 58.f);
	Add(TEXT("WingWest"), TEXT("ext.group"), Site, 9, TEXT("ext.glow.points"), 20,
		FVector(20.9, 2.665, 5.94), FVector(20.9, 0, 7.1), 35.f, 6.f, 58.f);
	Add(TEXT("WingEast"), TEXT("ext.group"), Site, 9, TEXT("ext.glow.points"), 21,
		FVector(30.4, 2.665, 5.94), FVector(30.4, 0, 7.1), 35.f, 6.f, 58.f);
	// ServiceYard.ts / props.lampPost: the four sodium heads over the walk and truck pad.
	const FVector YardAt[4] = { FVector(10.3, 4.15, 1.6), FVector(10.3, 4.15, -6), FVector(8.7, 4.15, -9.2), FVector(7.8, 4.15, 11.6) };
	const FVector YardTarget[4] = { FVector(9.5, 0, 1.6), FVector(9.5, 0, -6), FVector(9.5, 0, -11), FVector(9.5, 0, 9) };
	for (int32 I = 0; I < 4; ++I)
	{
		const FString Name = FString::Printf(TEXT("Yard%02d"), I + 1);
		// D45-20261110: 700 cd from 4.5 m, some 35 lux on the walk (a 100 W sodium head); it was 65 cd, 9 m, 55 degrees: 3 lux
		Add(*Name, TEXT("yard.group"), Site, 12 + I, TEXT("yard.glow.points"), I, YardAt[I], YardTarget[I], HeadOr(Name, 700.f, 65.f), HeadOr(Name, 16.f, 9.f), HeadOr(Name, 65.f, 55.f));
	}
	Add(TEXT("B12Reference"), TEXT("yard.group"), Site, 16, TEXT("yard.glow.points"), 4,
		FVector(9.42, 2.82, -17.7), FVector(9.9, 2.35, -18.35), 12.f, 3.f, 45.f);
	BuildB12Fixture(this, FVector(9.42, 2.82, -17.7), FVector(9.9, 2.35, -18.35)); // (SARO-ENTRANCE-20261203)
	Add(TEXT("LabDoor"), TEXT("yard.group"), Site, 17, TEXT("yard.glow.points"), 5,
		FVector(12.4, 2.635, -2), FVector(11.2, 0, -1.2), 30.f, 5.f, 58.f);
	Add(TEXT("AnnexSouth"), TEXT("annex.group"), Site, 18, TEXT("annex.glow.points"), 0,
		FVector(-2, 2.265, 11.065), FVector(-2, -0.62, 12.2), 35.f, 6.f, 58.f);
	// Crossing.ts supplies the fire-exit ramp's state; Annex.ts owns the physical canopy.
	Add(TEXT("FireExit"), TEXT("annex.group"), Site, 19, TEXT("annex.glow.points"), 1,
		FVector(-6.45, 2.20, 5.7), FVector(-7.7, 0, 5.7), 25.f, 5.f, 58.f);
	// MotelFront.ts: the lot lamps stand 650 m south, in the court group's own transform.
	const FS47Obj Motel = bCountyE ? FS47Obj() : Obj(TEXT("world.motel.group"));
	if (Motel)
	{
		// Six shader pools used to wash the entire facade. Each of the eight actual porch
		// diffusers now sends a small downward beam; rooms 3/4 and 7/8 share their old feed.
		constexpr int32 PorchSlots[8] = { 2, 3, 4, 4, 5, 6, 7, 7 };
		for (int32 I = 0; I < UE_ARRAY_COUNT(PorchSlots); ++I)
		{
			const double Z = 30 + I * 5;
			const FString Name = FString::Printf(TEXT("CourtPorch%02d"), I + 1);
			Add(*Name, TEXT("world.motel.group"), Court, PorchSlots[I], TEXT("ext.glow.points"), 26 + I,
				Motel.LocalToWorld(FVector(-40.86, 2.1475, Z)), Motel.LocalToWorld(FVector(-40.4, 0, Z)), 10.f, 4.f, 65.f);
		}
		for (int32 I = 0; I < 2; ++I)
		{
			const double Z = I == 0 ? 18 : 47;
			const FString Name = FString::Printf(TEXT("CourtLot%02d"), I + 1);
			Add(*Name, TEXT("world.motel.group"), Court, 10 + I, TEXT("ext.glow.points"), 34 + I,
				Motel.LocalToWorld(FVector(-29.55, 6.235, Z)), Motel.LocalToWorld(FVector(-32, 0, Z)), HeadOr(Name, 900.f, 150.f), HeadOr(Name, 20.f, 12.f), 58.f); // D45-20261110: head 900 cd, 20 m
		}
		// The office doorway's old spill pool has no fixture. The indoor lamp and the real
		// window source already transmit its light; never leave another floating source here.
		const FLinearColor Spill = FloodPos(Court, 1);
		const FVector OldAt(Spill.R, Spill.G, Spill.B);
		for (int32 S = 0; S < FloodSets.Num(); ++S) for (int32 I = 0; I < FloodSets[S].Pos.Num(); ++I)
		{
			if (FloodSets[S].Key == TEXT("site") && I < 5) continue;
			const FLinearColor F = FloodSets[S].Pos[I];
			if (FVector(F.R, F.G, F.B).Equals(OldAt, 0.12)) SuppressFloodLight(S, I);
		}
	}
	// STATION 01: the yard head, gooseneck over the hut, shed cage and survey lamp are
	// actual fittings. Their old broad pools, including the doorway spill, are retired.
	const FS47Obj Station = bCountyE ? FS47Obj() : Obj(TEXT("world.site.group"));
	const int32 Field = FloodSet(TEXT("field"));
	if (Station)
	{
		auto At = [&](double X, double Y, double Z) { return Station.LocalToWorld(FVector(X, Y, Z)); };
		// US47Station locates its glow billboards by their original coordinates on Init.
		// Keep those positions intact; only the native emitter moves outside its opaque bulb.
		Add(TEXT("StationYard"), TEXT("world.site.group"), Field, 2, TEXT(""), -1,
			At(-7.65, 6.01, 6.7), At(-10.5, -0.15, 5.2), 65.f, 15.f, 60.f, 10.f, 7.f);
		Add(TEXT("StationDoor"), TEXT("world.site.group"), Field, 3, TEXT(""), -1,
			At(-9.95, 2.375, 5), At(-9.95, 0, 5.4), 30.f, 6.f, 66.f, 3.5f, 2.f);
		Add(TEXT("StationShed"), TEXT("world.site.group"), Field, 5, TEXT(""), -1,
			At(-14.97, 1.735, -0.4), At(-13.6, -0.15, -0.4), 10.f, 4.5f, 72.f, 4.f, 2.f);
		Add(TEXT("StationSurvey"), TEXT("world.site.group"), Field, 6, TEXT(""), -1,
			At(1.682, 1.830, -2.682), At(3, 1.35, -4), 38.f, 7.f, 38.f, 12.5f, 7.f);
		SuppressFloodLight(Field, 4);
		if (FS47GlowPoints* G = Glow(TEXT("world.site.glow.points")))
			for (const int32 I : { 3, 6, 10, 11 }) if (G->Pos.IsValidIndex(I)) G->SetSize(I, I == 3 ? 0.4f : 0.22f);
	}
	// Caliche's seven cobra heads previously carried seventy-metre point-pool radii.
	// Their real lenses are 36 x 15 cm, 27.5 cm above the old centres. Short cones leave
	// dark gaps between blocks; the original photocell/wave slots still own every on/off.
	const int32 Town = FloodSet(TEXT("town"));
	if (!bCountyE)
	for (int32 I = 1; I <= 7 && I < FloodSlots(Town); ++I)
	{
		const FLinearColor Pool = FloodPos(Town, I);
		const FVector At(Pool.R, Pool.G + 0.255, Pool.B);
		const FString Name = FString::Printf(TEXT("Caliche%02d"), I);
		// M6 (sweep 4: orange balls by day, great halos by night): the sprites that are drawn are not world.town.glow.points
		// (node 1556, hidden at the export) but one node each under town:runtime, world.town.runtime.glows[N]: N = 2I a 2.2 m
		// orange glint and 2I+1 a 13 m halo, both at the old head (x -3.9) and lit day and night, since Freeform does not run
		// the town's timetable (S47Town::GlowColor). The glint becomes this lamp's own: on its bowl, small, under the day mask
		// and the feed; the halo goes (the light's own scattering and the bowl's bloom are the glow in the air).
		const FString GlintPath = FString::Printf(TEXT("world.town.runtime.glows[%d]"), I * 2);
		const bool bNewGlow = Glow(GlintPath) != nullptr;
		Add(*Name, TEXT("world.town.group"), Town, I, bNewGlow ? *GlintPath : TEXT(""), bNewGlow ? 0 : -1,
			At, At + FVector(2.3, -7.5, 0), HeadOr(Name, 1600.f, 200.f), HeadOr(Name, 30.f, 20.f), 64.f, 18.f, 8.f); // STREETLAMPS: was 120 cd, 16 m, 61 degrees (D45-20261110: a head 1600 cd, 30 m)
		if (bNewGlow)
			if (FS47GlowPoints* Halo = Glow(FString::Printf(TEXT("world.town.runtime.glows[%d]"), I * 2 + 1)))
				if (Halo->Num() > 0) { Halo->SetSize(0, 0.f); Halo->SetOutputScale(0, 0.f); }
		if (FS47GlowPoints* G = Glow(TEXT("world.town.glow.points")))
		{
			// The second sprite was a thirteen-metre additive substitute for ground light.
			// Keep only the lens glint; native fog and the shadowed cone make the halo/pool.
			// STREETLAMPS: at .45 m the glint read as an orange ball beside the head at night; a lens-sized glint
			// With a cobra head of S47StreetLamps the bowl itself glows, and the glint (at the old head) goes.
			if (G->Pos.IsValidIndex(I * 2)) G->SetSize(I * 2, Fixtures.Contains(FName(*Name)) ? 0.f : 0.22f);
			if (G->Pos.IsValidIndex(I * 2 + 1)) G->SetSize(I * 2 + 1, 0.f);
		}
	}
	if (!bCountyE)
	{
		TArray<int32>& Night = TownNightGlows().FindOrAdd(this);
		Night.Reset();
		TArray<TPair<int32, int32>>& Beacons = TownBeacons().FindOrAdd(this);
		Beacons.Reset();
		for (int32 N = 0; N < 64; ++N)
		{
			const bool bLamp = N >= 2 && N <= 15; // the seven street lamps' glint and halo, above
			const int32 Node = Handle(FString::Printf(TEXT("world.town.runtime.glows[%d]"), N));
			FS47GlowPoints* G = Glow(Node);
			if (bLamp || !G || G->Num() < 1) continue;
			if (N <= 1) { G->SetSize(0, N == 0 ? .3f : 0.f); continue; } // the crossing signal: a lens, no halo, its own blink
			if (G->Size[0] > 3.f) G->SetSize(0, FMath::Min(2.5f, G->Size[0] * .4f));
			// (red and high: the mast's obstruction lamps; a lens of 45 cm, flashed below, not in the night list)
			bool bBeacon = false;
			for (int32 K = 0; K < G->Num(); ++K)
				if (G->Col.IsValidIndex(K) && G->Col[K].R > .5f && G->Col[K].G < .3f * G->Col[K].R && G->Col[K].B < .3f * G->Col[K].R && G->Pos[K].Y > 12)
				{ G->SetSize(K, .45f); G->SetBlink(K, FVector2D::ZeroVector); Beacons.Emplace(Node, K); bBeacon = true; }
			if (!bBeacon) Night.Add(Node);
		}
		UE_LOG(LogTemp, Display, TEXT("S47: town mast beacons: %d red obstruction lamps flash (L-864, 30 a minute, 45 cm lens)"), Beacons.Num());
	}
	// Only the four exported lamp-bulb faces use this material in the yard. Resolve their
	// material id through Nodes.Mats and then their named GLB slot; never assume slot zero.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	const int32 YardRoot = Handle(TEXT("yard.group"));
	const int32 BulbMaterial = HandleMat(TEXT("world.site.m.lampBulb"));
	for (int32 NodeId = 0; Base && NodeId < Nodes.Num(); ++NodeId)
	{
		const FS47WebNode& N = Nodes[NodeId];
		UStaticMeshComponent* M = N.Root == YardRoot ? Cast<UStaticMeshComponent>(N.Comp.Get()) : nullptr;
		if (!M) continue;
		for (int32 MatSlot = 0; MatSlot < N.Mats.Num(); ++MatSlot)
		{
			const int32 MaterialId = N.Mats[MatSlot];
			FLinearColor ExistingColor;
			UMaterialInterface* Existing = Mat(MaterialId);
			// The older export's site handle addresses a separate copy of the same bulb
			// material. Match the actual yard diffuser colour when its material id differs.
			const bool bBulb = MaterialId == BulbMaterial || (Existing && Existing->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), ExistingColor) && ExistingColor.Equals(S47Three::Hex(0xffd9a0), 0.01f));
			if (!bBulb) continue;
			const int32 MeshSlot = M->GetMaterialIndex(FName(*FString::Printf(TEXT("slot%d"), MatSlot)));
			if (MeshSlot < 0 && N.Mats.Num() != 1) continue;
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, this);
			D->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 0.35f, 0.33f));
			D->SetScalarParameterValue(TEXT("Roughness"), 0.5f);
			if (N.Mats.Num() == 1)
			{
				// Single-material Box GLBs may retain six placeholder primitives.
				for (int32 K = 0; K < M->GetNumMaterials(); ++K) M->SetMaterial(K, D);
			}
			else M->SetMaterial(MeshSlot, D);
			KeepMids.Add(D);
			for (FExteriorLight& P : ExteriorLights) if (P.Set == Site && P.Slot >= 12 && P.Slot <= 15 && !P.bStreetHead) { P.Diffuser = D; P.Material = N.Mats[MatSlot]; } // (M6: a yard post replaced by a cobra head keeps its own lens)
		}
	}
}

void AS47Web::UpdateExteriorLighting()
{
	const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("S47LightLog"));
	const FVector Camera = S47Three::ToThree(Eye);
	const int32 Court = FloodSet(TEXT("court"));
	const int32 HeroSite = FloodSet(TEXT("site"));
 if (!S47CountyMap::IsCountyE(GetWorld()))
 {
 // These legacy sprites retain their original coordinates for station/town event lookup.
 // Apply an output mask without rebinding them to the displaced native fixture apertures.
 if (FS47GlowPoints* G = Glow(TEXT("world.site.glow.points")))
 {
  const int32 Field = FloodSet(TEXT("field"));
  G->SetOutputScale(3, ExteriorDaylightMask(Field, 2));
  G->SetOutputScale(6, ExteriorDaylightMask(Field, 3));
  G->SetOutputScale(10, ExteriorDaylightMask(Field, 5));
 }
 if (const TArray<int32>* Night = TownNightGlows().Find(this))
 {
  // (the first street lamp's photocell stands for the town's night)
  const float Dark = ExteriorDaylightMask(FloodSet(TEXT("town")), 1);
  for (const int32 Node : *Night) if (FS47GlowPoints* G = Glow(Node)) G->SetOutputScale(0, Dark);
  if (const TArray<TPair<int32, int32>>* Beacons = TownBeacons().Find(this))
  {
   const double T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0;
   for (const TPair<int32, int32>& B : *Beacons) if (FS47GlowPoints* G = Glow(B.Key)) G->SetOutputScale(B.Value, Dark * BeaconFlash(T, B.Value * .5));
  }
 }
 if (FS47GlowPoints* G = Glow(TEXT("world.town.glow.points")))
  for (int32 I = 1; I <= 7; ++I)
  {
   const float Mask = ExteriorDaylightMask(FloodSet(TEXT("town")), I);
   G->SetOutputScale(I * 2, Mask); G->SetOutputScale(I * 2 + 1, Mask);
  }
 }
	TMap<UMaterialInstanceDynamic*, float> Emission;
	// SARO-FAR-20261201: shown but for the area roots Enter hid (in SARO's own area the same as Shown)
	const bool bFarOn = FS47SaroHero::FarOn();
	auto FarShown = [this](int32 N)
	{
		for (; Nodes.IsValidIndex(N); N = Nodes[N].Parent) if (!Nodes[N].bVis && !HiddenAreaRoots.Contains(N)) return false;
		return true;
	};
	// SARO-LIGHT-20261203 (s47.look.SaroLight): the failing pack's spells follow the player's calm flashes
	const US47Main* SaroMain = US47Main::Get(this);
	const bool bSaroCalm = SaroMain && SaroMain->Flow && SaroMain->Flow->bCalmFlash;
	const double SaroNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	// (and hold steady while a real tell drives SARO's lamps: LampsDie / ApproachDie, a passing craft, danger near; a power ramp per lamp below)
	bool bSaroTell = SaroMain && SaroMain->IsFreeform() && SaroMain->Omen && SaroMain->Omen->Level() > .2;
	if (!bSaroTell && HeroSite >= 0 && FS47SaroLight::On())
		for (int32 I = 0; I < ExteriorLights.Num() && !bSaroTell; ++I)
			if (ExteriorLights[I].Set == HeroSite && ExteriorLights[I].Light.IsValid())
				bSaroTell = NightLampK(I) < .999f || S47PassCurve::LampFactor(ExteriorLights[I].Light->GetComponentLocation()) < .999f
					|| S47FeltEvents::LampFactor(ExteriorLights[I].Light->GetComponentLocation()) < .999f; // FELT-EVENTS-20261204
	for (FExteriorLight& P : ExteriorLights)
	{
		USpotLightComponent* L = P.Light.Get();
		if (!L) continue;
		// PASS-CURVE-20261203 (s47.night.PassCurve): a passing craft's curve on this lamp, its light, lens, bowl and glint together (exactly 1 else)
		// FELT-EVENTS-20261204 (s47.events.Felt, S47FeltEvents): a low light passing, the lamp cut out with the flashlight: the same way down (exactly 1 else)
		const float PassF = S47PassCurve::LampFactor(L->GetComponentLocation()) * S47FeltEvents::LampFactor(L->GetComponentLocation());
		// FELT-EVENTS-20261204: the steps on the roof shake the lamp: its cone swings and settles, then is put back exactly as it was
		{
			static TMap<TWeakObjectPtr<USpotLightComponent>, FRotator> SwayBase;
			// REVIEW F5: entries of lights gone (a rebuilt web) dropped
			if (SwayBase.Num() > 0) for (auto It = SwayBase.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
			const FRotator Sway = S47FeltEvents::LampSway(L->GetComponentLocation());
			FRotator* Base = SwayBase.Find(L);
			if (!Sway.IsNearlyZero(1e-3f)) { if (!Base) Base = &SwayBase.Add(L, L->GetComponentRotation()); L->SetWorldRotation(*Base + Sway); }
			else if (Base) { L->SetWorldRotation(*Base); SwayBase.Remove(L); }
		}
		const float DayMask = ExteriorDaylightMask(P.Set, P.Slot);
		float K = FMath::Max(0.f, FloodPos(P.Set, P.Slot).A * FloodScaleOf(P.Set) / P.Reference);
		// SARO-FAR-20261201 (s47.look.SaroFar): a SARO street head's feed as it would be with the station shown (its node hidden only by
		// the area Enter left hidden: the road's area), for its far glare and the far lit window; the same ramp and day mask as K
		const bool bFarHead = bFarOn && HeroSite >= 0 && P.Set == HeroSite && P.bStreetHead;
		float FarK = bFarHead && Nodes.IsValidIndex(P.Node) && FarShown(P.Node) ? K : 0.f;
		if (!ObjAt(P.Node).Shown()) K = 0;
		if (FS47GlowPoints* G = Glow(P.GlowNode); G && G->Pos.IsValidIndex(P.Glow) && G->Col.IsValidIndex(P.Glow))
		{
			G->SetOutputScale(P.Glow, PassF * DayMask * (P.bStreetHead ? StreetGlintGain * (((HeroSite >= 0 && P.Set == HeroSite) || FS47SaroHero::BowlShown(P.Fixture.Get())) ? FS47SaroHero::HeadGlint() : 1.f) : 1.f)); // (SARO-HERO: no point of light pasted in a lit bowl; LAMPS-ALL-20261201: nor in another head's bowl while StreetHead shows it)
			const FLinearColor C = G->Col[P.Glow];
			const float GlowK = FMath::Max3(C.R, C.G, C.B) / P.GlowReference;
			if (NodeWorldThree(G->Node).TransformPosition(G->Pos[P.Glow]).Y < -900) { K = 0; FarK = 0; }
			if (P.Set == Court && P.Slot >= 2 && P.Slot <= 7)
			{
				// MotelFront's distant porch glows were static, even when room 6 went dark.
				// Drive them from the same feed; never read our output back as a power gate.
				const FLinearColor Want = S47Three::Hex(0xffc070) * K;
				if (!C.Equals(Want, 0.0001f)) G->SetColor(P.Glow, Want);
			}
			else
			{
				// Pool and glow carry the same SARO power ramp. Taking their minimum preserves
				// that ramp once, while multiplying would dim the fixture twice.
				K = FMath::Min(K, FMath::Max(0.f, GlowK));
				FarK = FMath::Min(FarK, FMath::Max(0.f, GlowK));
			}
		}
		// Apply after reading/writing power-owned glow colours to avoid feedback or double dimming.
		K *= DayMask;
		FarK *= DayMask;
		// LIGHT-ROOMS-20261203 (s47.lamps.ApproachDie, S47NightLights): while the yard's lamps die toward the player, this one's share (1 else)
		K *= NightLampK(int32(&P - ExteriorLights.GetData()));
		K *= PassF; FarK *= PassF;
		// SARO-LIGHT-20261203 (s47.look.SaroLight): each SARO lamp a little different, the failing pack's spells (1 for any other, and with the switch 0)
		// (the dip is kept out of LastK: S47NightLights' LampsDie reads it as whether the lamp burns)
		float SaroDip = 1.f;
		if (HeroSite >= 0 && P.Set == HeroSite)
		{
			const float Vary = FS47SaroLight::LampVary(L);
			SaroDip = FS47SaroLight::LampDip(L, SaroNow, bSaroCalm, bSaroTell || K < .98f); // (K under .98 here: a power ramp, dusk, an outage)
			FS47SaroLight::NoteFeed(K); // (the control room's window spill: the yard's lamps burn)
			K *= Vary * SaroDip; FarK *= Vary * SaroDip;
		}
		if (UMaterialInstanceDynamic* D = P.Diffuser.Get(); D && !P.bAuthoredLens) Emission.FindOrAdd(D) = FMath::Max(Emission.FindRef(D), K);
		// STREETLAMP-GLOW: the pool on the ground fades in from 300 m to 150 m (it came on at once at 200 m); the lamp's own bowl
		// and halo glow at any distance (S47StreetLamps::Shine, below, from K alone).
		const float Dist = float(FVector::Dist(Camera, P.At));
		const float Near = 1.f - FMath::SmoothStep(150.f, 300.f, Dist);
		const bool bOn = K > 0.0001f && Near > 0.f;
		const bool bToggle = P.bWasOn != bOn;
		if (bToggle) L->SetVisibility(bOn);
		// Critics, round 8: the pool reaches 300 m, its shadows need not. They are drawn within about 110 m and dropped past 130 m
		// (between, as they were: no flicker at the edge), so only the lamps one is among cost shadow maps. The pool, the bowl and
		// its halo are as before at any distance.
		bool bShadow = bOn && (L->CastShadows ? Dist < 130.f : Dist < 110.f);
		// SARO-LIGHT-20261203 (s47.look.SaroLight): SARO's shadows by budget, the key lamps by the doors and paths first (as built with the switch 0)
		if (HeroSite >= 0 && P.Set == HeroSite) bShadow = FS47SaroLight::ExteriorShadow(L, bShadow, bOn, Graphics.Shadows, Graphics.Detail, Dist);
		if (L->CastShadows != bShadow) L->SetCastShadows(bShadow);
		bool bVolumetric = bShadow && !P.bStreetHead; // (as built: all but a new cobra head)
		if (HeroSite >= 0 && P.Set == HeroSite) bVolumetric = FS47SaroLight::ExteriorVolumetric(L, bVolumetric, P.bStreetHead, Graphics.Fog); // (SARO-LIGHT: the key lamps only)
		if (L->bCastVolumetricShadow != bVolumetric) L->SetCastVolumetricShadow(bVolumetric);
		FLinearColor C = FloodCol(P.Set, P.Slot);
		if (P.bSodium)
		{
			// the feed's brightness in sodium's colour
			const FLinearColor S = S47StreetLamps::Sodium();
			C = S * (FMath::Max3(C.R, C.G, C.B) / FMath::Max(0.001f, FMath::Max3(S.R, S.G, S.B)));
		}
		const float Gain = FMath::Max(1.f, FMath::Max3(C.R, C.G, C.B));
		// Unreal's setters ignore unchanged values; colour-only HDR changes still update power.
		const float Pool = P.bStreetHead ? FMath::Max(0.f, CVarStreetPoolGain.GetValueOnGameThread()) : 1.f; // D45-20261110
		// SARO-HERO-20261126: each of SARO's lamps its own kind (s47.look.SaroHero; nothing at 0)
		float HeroCandela = bOn ? P.Candela * K * Gain * Near * Pool : 0.f;
		FLinearColor HeroColour = C / Gain;
		if ((HeroSite >= 0 && P.Set == HeroSite)) FS47SaroHero::Exterior(L, P.bSodium, HeroCandela, HeroColour);
		// SARO-LIGHT-20261203 (s47.look.SaroLight): the lamp as a fixture: a soft cone, a lens-sized source, contact shadows; its colour's variation
		if ((HeroSite >= 0 && P.Set == HeroSite)) FS47SaroLight::Exterior(L, P.Fixture.Get(), HeroColour);
		// RECORDS-BLEED-20261201 (Tom 1 Dec: light bleeding into the records room): the fire exit canopy's tube lights the room's floor and west
		// shelving through the annex's single-faced wall; none of its light while the eye stands in the room (s47.look.RecordsBleed; 0 as before)
		// (eased out and back over .3 s; the name is asked last, of the site's few non-head lamps)
		static const FName FireExitName(TEXT("S47Exterior_FireExit"));
		if (HeroSite >= 0 && P.Set == HeroSite && !P.bStreetHead && L->GetFName() == FireExitName) HeroCandela *= S47RecordsRoom::CanopyShare(Camera, GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0);
		L->SetIntensity(HeroCandela);
		L->SetLightColor(HeroColour);
		if (P.bAuthoredLens)
		{
			if (auto* M = P.Fixture.Get()) M->SetVisibility(ObjAt(P.Node).Shown(), false);
			// a cobra head's bowl glows bright enough to bloom (prosjektbibliotek: bloom over 1 only on lamps)
			if (auto* D = P.Diffuser.Get())
			{
				// SARO-HERO-20261126: the glass itself is the lamp. The feed's colour here is the pool's shader value, far under 1 (the bowl was
				// lit at a few hundredths: a black dome under a lit ground); with the hero look the bowl takes the lamp's own colour at full.
				const float HeroLens = (HeroSite >= 0 && P.Set == HeroSite) ? FS47SaroHero::HeadLens(L) : 1.f;
				// SARO-ENTRANCE-20261203 (s47.look.SaroLightCanopy): the canopy's lens in the same warm-neutral as its light (C as before else)
				const FLinearColor LensC = (HeroSite >= 0 && P.Set == HeroSite) ? FS47SaroLight::LensColour(L, C) : C;
				const float LensPeak = FMath::Max3(LensC.R, LensC.G, LensC.B);
				const FLinearColor LensGlow = (HeroLens > 1.f && LensPeak > 1e-4f ? LensC * (FMath::Lerp(LensPeak, 1.f, FMath::Clamp(HeroLens - 1.f, 0.f, 1.f)) / LensPeak) : LensC) * ((P.bStreetHead ? 6.f : 1.5f) * K * HeroLens);
				// (the authored lens took no light from its EmissiveFactor in the pictures: a bowl of the game's own under it, which does)
				if ((HeroSite >= 0 && P.Set == HeroSite) && P.bStreetHead) FS47SaroHero::Bowl(this, P.Fixture.Get(), L, C, bOn ? K : 0.f);
				// LAMPS-ALL-20261201 (Tom 1 Dec: «la ALLE gatelys gi samme look som ved SARO»): every other cobra head the yard heads' bowl and cone of glows (s47.look.LampsAll; 0 as before; SARO's yard heads are Bowl's alone)
				else if (P.bStreetHead) FS47SaroHero::StreetHead(this, P.Fixture.Get(), L, C, bOn ? K : 0.f);
				if (bFarHead) FS47SaroHero::FarFeed(P.Fixture.Get(), L, FarK); // (SARO-FAR-20261201: after Bowl, which makes its entry)
				if (bToggle && bOn && (HeroSite >= 0 && P.Set == HeroSite) && P.bStreetHead) UE_LOG(LogTemp, Display, TEXT("S47: exterior %s lens glow %.3f,%.3f,%.3f (feed colour peak %.4f, k %.3f, hero lens %.1f)"), *L->GetName(), LensGlow.R, LensGlow.G, LensGlow.B, LensPeak, K, HeroLens);
				// STREETLAMP-GLOW: a cobra head's lens on every LOD and its halo under the bowl, with the feed (dusk, outages, flicker)
				if (!P.bStreetHead || !S47StreetLamps::Shine(this, D, LensGlow, L)) D->SetVectorParameterValue(TEXT("EmissiveFactor"), LensGlow);
			}
		}
		// SARO-ENTRANCE-20261203 (s47.look.SaroLightB12Fixture): the B-12 lamp's fixture shown with the switch and its yard, its lens lit with
		// the lamp, the glint shrunk into the hood (as before at 0)
		static const FName B12Name(TEXT("S47Exterior_B12Reference"));
		if (HeroSite >= 0 && P.Set == HeroSite && !P.bAuthoredLens && L->GetFName() == B12Name)
			if (FB12Fixture* BF = B12Fixtures().Find(this))
			{
				const bool bFix = FS47SaroLight::B12Fixture() && ObjAt(P.Node).Shown();
				if (BF->bShown != bFix) { BF->bShown = bFix; for (const auto& Part : BF->Parts) if (UStaticMeshComponent* PartC = Part.Get()) PartC->SetVisibility(bFix); }
				if (UMaterialInstanceDynamic* D = BF->Lens.Get())
				{
					const FLinearColor Want = bFix && bOn ? HeroColour * (1.5f * K) : FLinearColor::Black;
					if (!D->K2_GetVectorParameterValue(TEXT("Emissive")).Equals(Want, .0005f)) { D->SetVectorParameterValue(TEXT("Emissive"), Want); D->SetScalarParameterValue(TEXT("EmissivePower"), bFix && bOn ? 2.4f : 0.f); }
				}
				const float Glint = FS47SaroLight::B12Fixture() ? B12GlintLens : B12GlintOld;
				if (BF->Glint != Glint) if (FS47GlowPoints* G = Glow(P.GlowNode); G && G->Pos.IsValidIndex(P.Glow)) { G->SetSize(P.Glow, Glint); BF->Glint = Glint; }
			}
		if (bLog && bToggle) UE_LOG(LogTemp, Display, TEXT("S47: exterior %s %s k=%.4f cd=%.2f"), *L->GetName(), bOn ? TEXT("on") : TEXT("off"), K, L->Intensity);
		P.LastK = SaroDip > 0.f ? K / SaroDip : K; P.bWasOn = bOn; // (SARO-LIGHT: undipped)
	}
	for (const auto& Pair : Emission)
	{
		const FLinearColor Want = S47Three::Hex(0xffd9a0) * (1.5f * Pair.Value);
		if (!Pair.Key->K2_GetVectorParameterValue(TEXT("Emissive")).Equals(Want, 0.0001f)) Pair.Key->SetVectorParameterValue(TEXT("Emissive"), Want);
		const float Glass = 0.02f + 0.33f * FMath::Clamp(Pair.Value, 0.f, 1.f);
		const FLinearColor Surface(Glass, Glass, Glass * 0.94f);
		if (!Pair.Key->K2_GetVectorParameterValue(TEXT("Color")).Equals(Surface, 0.0001f)) Pair.Key->SetVectorParameterValue(TEXT("Color"), Surface);
	}
}
